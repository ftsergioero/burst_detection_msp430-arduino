"""Interfaz local: senal, extraccion de caracteristicas, entrenamiento en vivo y pruebas.

Uso: make interfaz (o python MODEL/interfaz.py [--puerto N]). El puerto tambien se puede poner en .env

- Solo escucha en este ordenador (127.0.0.1); por eso no pide usuario.
- Usa DATA/entrenamiento y DATA/prueba con el mismo reparto que comparar_modelos.py.
- Cada entrenamiento terminado se guarda en MODEL/ejecuciones/ (no se sube a GitHub).
"""
import argparse
import csv
import errno
import json
import os
import re
import threading
import time
from collections import deque
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

import numpy as np
from scipy import signal
from sklearn import metrics
from sklearn.discriminant_analysis import LinearDiscriminantAnalysis
from sklearn.ensemble import GradientBoostingClassifier, RandomForestClassifier
from sklearn.linear_model import LogisticRegression
from sklearn.naive_bayes import GaussianNB
from sklearn.neighbors import KNeighborsClassifier
from sklearn.neural_network import MLPClassifier
from sklearn.preprocessing import StandardScaler
from sklearn.svm import SVC
from sklearn.tree import DecisionTreeClassifier

import comparar_modelos as cm
import detector as d
import entrenar_svm as e

AQUI = Path(__file__).resolve().parent
EJECUCIONES = AQUI / "ejecuciones"
CLASES = np.array([-1.0, 1.0])
FRACCIONES = (0.2, 0.4, 0.6, 0.8, 1.0)
MAX_COLA, MAX_CUERPO, MAX_ERRORES = 20, 20_000, 200

# Parametro: (etiqueta, valor inicial, minimo, maximo, es entero)
_ARBOLES = ("Árboles", 100, 1, 300, True)
MODELOS = {
    "Gradient boosting": {"arboles": _ARBOLES, "profundidad": ("Profundidad", 2, 1, 6, True),
                          "tasa": ("Tasa de aprendizaje", 0.1, 0.001, 1, False)},
    "Random forest": {"arboles": ("Árboles", 40, 1, 300, True), "profundidad": ("Profundidad", 5, 1, 20, True),
                      "hoja": ("Mínimo por hoja", 3, 1, 100, True)},
    "Red neuronal": {"capa1": ("Neuronas, capa 1", 16, 1, 64, True),
                     "capa2": ("Neuronas, capa 2 (0 = sin capa)", 8, 0, 64, True),
                     "alfa": ("Regularización", 1, 0, 100, False), "epocas": ("Épocas", 300, 1, 2000, True)},
    "SVM RBF": {"C": ("C", 1000, 0.001, 100000, False), "gamma": ("Gamma", 0.01, 0.00001, 100, False)},
    "SVM lineal": {"C": ("C", 10, 0.001, 1000, False)},
    "Regresion logistica": {"C": ("C", 100, 0.001, 100000, False)},
    "Arbol": {"profundidad": ("Profundidad", 8, 1, 20, True), "hoja": ("Mínimo por hoja", 5, 1, 100, True)},
    "KNN": {"k": ("Vecinos", 3, 1, 51, True)},
    "LDA": {},
    "Bayes ingenuo": {},
}
CARACTERISTICAS = ("wavelet+std", "wavelet+std+pico", "wavelet", "log(wavelet+std)")
BANDA_HZ, FRECUENCIA = (1, 3), 200
FILTRO = signal.butter(2, BANDA_HZ, "bandpass", fs=FRECUENCIA, output="sos")
ITERATIVOS = {"Gradient boosting": "Árboles", "Random forest": "Árboles", "Red neuronal": "Épocas"}


def etapas(w):
    """Pasos de d.caract_float, uno a uno, para dibujarlos."""
    a, aprox, det = np.asarray(w, float), [], []
    for _ in range(5):
        det.append(np.convolve(a, d.HI)[::2])
        a = np.convolve(a, d.LO)[::2]
        aprox.append(a)
    d4, d5 = det[3], det[4]
    d5i = np.interp(np.arange(len(d4)) * (len(d5) - 1) / (len(d4) - 1), np.arange(len(d5)), d5)
    return {"detalles": [v.tolist() for v in det], "aproximacion": aprox[4].tolist(),
            "d5_interpolado": d5i.tolist()}


def filtrar_banda(w):
    """Senal entre 1 y 3 Hz. Filtro causal, como lo haria el micro, y sin escalon al empezar."""
    x = d.a_q15(w) / 32768
    return signal.sosfilt(FILTRO, x, zi=signal.sosfilt_zi(FILTRO) * x[0])[0]


def pico(banda):
    """Mayor valor absoluto, redondeado a Q15. El filtro trabaja en coma flotante."""
    return float(np.round(np.abs(banda).max() * 32768) / 32768)


class Detenido(Exception):
    pass


def crear(modelo, p):
    if modelo == "Gradient boosting":
        return GradientBoostingClassifier(n_estimators=1, max_depth=p["profundidad"], learning_rate=p["tasa"],
                                          warm_start=True, random_state=0)
    if modelo == "Random forest":
        return RandomForestClassifier(1, max_depth=p["profundidad"], min_samples_leaf=p["hoja"],
                                      warm_start=True, random_state=0)
    if modelo == "Red neuronal":
        capas = (p["capa1"], p["capa2"]) if p["capa2"] else (p["capa1"],)
        return MLPClassifier(capas, alpha=p["alfa"], random_state=0)
    if modelo == "Arbol":
        return DecisionTreeClassifier(max_depth=p["profundidad"], min_samples_leaf=p["hoja"], random_state=0)
    return {"SVM RBF": lambda: SVC(C=p["C"], gamma=p["gamma"]),
            "SVM lineal": lambda: SVC(kernel="linear", C=p["C"]),
            "Regresion logistica": lambda: LogisticRegression(alpha=1 / p["C"], max_iter=5000),
            "KNN": lambda: KNeighborsClassifier(p["k"]),
            "LDA": LinearDiscriminantAnalysis, "Bayes ingenuo": GaussianNB}[modelo]()


def avanzar(m, paso, X, y):
    """Un arbol o una epoca mas."""
    if isinstance(m, MLPClassifier):
        m.partial_fit(X, y, classes=CLASES)
    else:
        m.n_estimators = paso
        m.fit(X, y)


def puntuar(m, X):
    """Mayor que 0 es rotura. Con probabilidades, 0 equivale al 50 %."""
    return m.predict_proba(X)[:, 1] - 0.5 if hasattr(m, "predict_proba") else m.decision_function(X)


def perdida(m, y, s):
    return float(metrics.log_loss(y > 0, np.clip(s + 0.5, 1e-6, 1 - 1e-6))) if hasattr(m, "predict_proba") else None


def acierto(y, grupo, s):
    return cm.nota(y, grupo, np.where(s > 0, 1, -1))


def resumir(y, s, c, filas):
    """Todas las metricas de un conjunto de ventanas."""
    r, p = y > 0, s > 0
    vp, fn, fp, vn = (int(v.sum()) for v in (r & p, r & ~p, ~r & p, ~r & ~p))
    fpr, tpr, _ = metrics.roc_curve(r, s)
    grupos = []
    for g in ("g1", "g2", "largo"):
        a, b = r & (c["grupo"] == g), ~r & (c["grupo"] == g)
        gr = np.unique(c["grabacion"][a])
        grupos.append({"grupo": g, "roturas": int(a.sum()), "detectadas": int((a & p).sum()),
                       "grabaciones": len(gr), "ruido": int(b.sum()), "falsas": int((b & p).sum()),
                       "grabaciones_detectadas": len(np.unique(c["grabacion"][a & p]))})
    borde = np.histogram_bin_edges(s, 24)
    mal = np.flatnonzero(r != p)
    mal = mal[np.argsort(-np.abs(s[mal]))]
    return {
        "vp": vp, "fn": fn, "fp": fp, "vn": vn,
        "acierto_grupos": cm.nota(y, c["grupo"], np.where(p, 1, -1)),
        "sensibilidad": vp / (vp + fn), "especificidad": vn / (vn + fp),
        "precision": vp / (vp + fp) if vp + fp else None,
        "f1": float(metrics.f1_score(r, p, zero_division=0)),
        "exactitud": (vp + vn) / len(y), "exactitud_equilibrada": (vp / (vp + fn) + vn / (vn + fp)) / 2,
        "mcc": float(metrics.matthews_corrcoef(r, p)), "auc": float(metrics.roc_auc_score(r, s)),
        "ap": float(metrics.average_precision_score(r, s)),
        "roc": np.column_stack([fpr, tpr]).round(5).tolist(), "grupos": grupos,
        "histograma": {"bordes": borde.tolist(),
                       "ruido": (np.histogram(s[~r], borde)[0] / (~r).sum()).tolist(),
                       "ruptura": (np.histogram(s[r], borde)[0] / r.sum()).tolist()},
        "total_errores": len(mal),
        "errores": [{"ventana": int(filas[i]), "tipo": "Rotura no detectada" if r[i] else "Falsa alarma",
                     "grupo": str(c["grupo"][i]), "grabacion": str(c["grabacion"][i]),
                     "inicio": float(c["inicio"][i]), "puntuacion": float(s[i])} for i in mal[:MAX_ERRORES]],
    }


class Entrenador:
    """Cola de entrenamientos que se ejecutan de uno en uno en un hilo."""

    def __init__(self):
        X, c = e.cargar()
        with open(e.DATOS / "indice.csv", newline="") as f:
            self.filas = list(csv.DictReader(f))
        self.datos = cm.conjuntos(X["Q15"], c["std"])
        picos = [pico(filtrar_banda(self._leer(r))) for r in self.filas]
        self.datos["wavelet+std+pico"] = np.column_stack([self.datos["wavelet+std"], picos])
        self.en, self.pr = np.flatnonzero(~c["prueba"]), np.flatnonzero(c["prueba"])
        self.ce, self.cp = ({k: v[i] for k, v in c.items()} for i in (self.en, self.pr))
        self.caract = {"float": X["float"], "q15": X["Q15"], "std": c["std"]}
        self.grupo = c["grupo"]
        self.pliegue = e.pliegues(self.ce["campana"], self.ce["grabacion"], self.ce["inicio"])
        self.cerrojo = threading.Condition()
        self.cola, self.parar = deque(), threading.Event()
        self.actual = {"fase": "espera"}
        self.historial, self.fallos = {}, []
        for f in sorted(EJECUCIONES.glob("*.json")):
            try:
                r = json.loads(f.read_text())
                self.historial[r["id"]] = r
            except (ValueError, KeyError) as err:
                print(f"Se ignora {f.name}: {err}")
        threading.Thread(target=self._trabajar, daemon=True).start()

    @staticmethod
    def _leer(r):
        return np.array((e.DATOS / r["conjunto"] / r["clase"] / r["fichero"]).read_text().split(), float)

    def encolar(self, configs):
        with self.cerrojo:
            if len(self.cola) + len(configs) > MAX_COLA:
                raise ValueError(f"No caben más de {MAX_COLA} entrenamientos en cola")
            if not self.cola and self.actual["fase"] not in ("validacion", "final"):
                self.fallos = []
            self.cola.extend(configs)
            self.cerrojo.notify()

    def detener(self):
        with self.cerrojo:
            self.cola.clear()
            if self.actual["fase"] in ("validacion", "final"):
                self.parar.set()

    def estado(self):
        with self.cerrojo:
            return {**self.actual, "curva": list(self.actual.get("curva", [])), "cola": len(self.cola),
                    "fallos": list(self.fallos),
                    "ejecuciones": len(self.historial)}

    def _trabajar(self):
        while True:
            with self.cerrojo:
                while not self.cola:
                    self.cerrojo.wait()
                cfg = self.cola.popleft()
                self.parar.clear()
                self.actual = {"fase": "validacion", "config": cfg, "curva": [], "paso": 0, "pasos": 1,
                               "eje": ITERATIVOS.get(cfg["modelo"], "% de grabaciones de entrenamiento")}
            try:
                r = self._entrenar(cfg)
                EJECUCIONES.mkdir(exist_ok=True)
                (EJECUCIONES / f"{r['id']}.json").write_text(json.dumps(r))
                with self.cerrojo:
                    self.historial[r["id"]] = r
                    self.actual.update(fase="terminado", id=r["id"])
            except Detenido:
                with self.cerrojo:
                    self.actual["fase"] = "detenido"
            except Exception as err:  # el hilo debe seguir vivo: el error se muestra en la pagina
                with self.cerrojo:
                    self.actual["fase"] = "error"
                    self.fallos.append(f"{cfg['modelo']}: {err}")

    def _paso(self, **cambios):
        if self.parar.is_set():
            raise Detenido
        with self.cerrojo:
            punto = cambios.pop("punto", None)
            self.actual.update(cambios)
            if punto:
                self.actual["curva"].append(punto)

    def _entrenar(self, cfg):
        t0, modelo, p = time.time(), cfg["modelo"], cfg["parametros"]
        X, y, grupo = self.datos[cfg["caracteristicas"]], self.ce["y"], self.ce["grupo"]
        A = X[self.en]
        partes = []
        for k in range(e.PLIEGUES):
            dentro, v = np.flatnonzero(self.pliegue != k), np.flatnonzero(self.pliegue == k)
            esc = StandardScaler().fit(A[dentro])
            partes.append((dentro, v, esc.transform(A[dentro]), esc.transform(A[v])))
        iterativo = modelo in ITERATIVOS
        pasos = p.get("arboles", p.get("epocas")) if iterativo else len(FRACCIONES)
        self._paso(pasos=pasos)

        # Validacion cruzada: los 5 modelos avanzan a la vez y la curva los resume.
        ms = [crear(modelo, p) for _ in partes]
        for paso in range(1, pasos + 1):
            s, sm, ent, per = np.zeros(len(y)), None, [], []
            for k, (dentro, v, Zd, Zv) in enumerate(partes):
                self._paso()
                usa = np.arange(len(dentro))
                if iterativo:
                    avanzar(ms[k], paso, Zd, y[dentro])
                else:
                    usa = self._fraccion(dentro, FRACCIONES[paso - 1])
                    esc = StandardScaler().fit(A[dentro[usa]])
                    Zd, Zv = esc.transform(A[dentro]), esc.transform(A[v])
                    ms[k] = crear(modelo, p).fit(Zd[usa], y[dentro[usa]])
                sm = ms[k]
                a = puntuar(sm, Zd[usa])
                s[v] = puntuar(sm, Zv)
                ent.append(acierto(y[dentro[usa]], grupo[dentro[usa]], a))
                per.append(perdida(sm, y[dentro[usa]], a))
            self._paso(paso=paso, punto={
                "x": paso if iterativo else round(100 * FRACCIONES[paso - 1]),
                "acierto_ent": float(np.mean(ent)), "acierto_val": acierto(y, grupo, s),
                "perdida_ent": None if per[0] is None else float(np.mean(per)), "perdida_val": perdida(sm, y, s)})

        # Modelo final, con todo el entrenamiento.
        self._paso(fase="final")
        esc = StandardScaler().fit(A)
        m = crear(modelo, p)
        for paso in range(1, pasos + 1) if iterativo else ():
            self._paso()
            avanzar(m, paso, esc.transform(A), y)
        if not iterativo:
            m.fit(esc.transform(A), y)
        memoria, ops = cm.coste((esc, m), A.shape[1])
        sp, todas = puntuar(m, esc.transform(X[self.pr])), np.zeros(len(X))
        todas[self.en], todas[self.pr] = s, sp
        with self.cerrojo:
            curva = list(self.actual["curva"])
        return {
            "id": f"{time.strftime('%Y%m%d-%H%M%S')}-{time.time_ns() % 10 ** 6:06d}",
            "fecha": time.strftime("%Y-%m-%d %H:%M"), "config": cfg, "segundos": time.time() - t0,
            "eje": ITERATIVOS.get(modelo, "% de grabaciones de entrenamiento"), "curva": curva,
            "memoria": int(memoria), "operaciones": int(ops),
            "validacion": resumir(y, s, self.ce, self.en),
            "prueba": resumir(self.cp["y"], sp, self.cp, self.pr),
            "puntuaciones": todas.round(4).tolist(),
        }

    def _fraccion(self, dentro, f):
        """Una parte de las grabaciones de cada campana; la larga se recorta por tramos."""
        if f == 1:
            return np.arange(len(dentro))
        sal = []
        for c in np.unique(self.ce["campana"][dentro]):
            i = np.flatnonzero(self.ce["campana"][dentro] == c)
            g = np.unique(self.ce["grabacion"][dentro[i]])
            if len(g) == 1:
                sal.append(i[:max(1, round(f * len(i)))])
            else:
                g = np.random.default_rng(e.SEMILLA).permutation(g)[:max(1, round(f * len(g)))]
                sal.append(i[np.isin(self.ce["grabacion"][dentro[i]], g)])
        return np.sort(np.concatenate(sal))

    def senal(self, i):
        r = self.filas[i]
        w = self._leer(r)
        banda = filtrar_banda(w)
        return {"fichero": f"{r['conjunto']}/{r['clase']}/{r['fichero']}", "media": float(r["media"]),
                "rotura": float(r["rotura_en_s"]) if r["rotura_en_s"] else None,
                "valores": w.tolist(), **etapas(w), "std": float(self.caract["std"][i]),
                "banda": banda.tolist(), "pico": pico(banda),
                "float": self.caract["float"][i].tolist(), "q15": self.caract["q15"][i].tolist()}

    def ventanas(self):
        """[prueba, ruptura, grupo, grabacion, inicio] de cada ventana, en el orden de indice.csv."""
        return [[int(r["conjunto"] == "prueba"), int(r["clase"] == "ruptura"), str(g), r["grabacion"],
                 float(r["inicio_s"])] for r, g in zip(self.filas, self.grupo)]


def validar_config(c):
    """Comprueba lo que llega de la pagina y devuelve una configuracion limpia."""
    if not isinstance(c, dict) or c.get("modelo") not in MODELOS or c.get("caracteristicas") not in CARACTERISTICAS:
        raise ValueError("Modelo o características no válidos")
    dados = c.get("parametros")
    if not isinstance(dados, dict):
        raise ValueError("Faltan los parámetros")
    p = {}
    for n, (etiqueta, _, a, b, entero) in MODELOS[c["modelo"]].items():
        v = dados.get(n)
        if isinstance(v, bool) or not isinstance(v, (int, float)) or not a <= v <= b or (entero and v != int(v)):
            raise ValueError(f"{etiqueta}: debe ser un número {'entero ' if entero else ''}entre {a} y {b}")
        p[n] = int(v) if entero else float(v)
    return {"modelo": c["modelo"], "caracteristicas": c["caracteristicas"], "parametros": p}


def crear_manejador(ent, puerto):
    hosts = {f"localhost:{puerto}", f"127.0.0.1:{puerto}"}

    class Manejador(BaseHTTPRequestHandler):
        def _enviar(self, codigo, cuerpo, tipo="application/json; charset=utf-8"):
            datos = cuerpo if isinstance(cuerpo, bytes) else json.dumps(cuerpo).encode()
            self.send_response(codigo)
            self.send_header("Content-Type", tipo)
            self.send_header("Content-Length", str(len(datos)))
            self.send_header("Cache-Control", "no-store")
            self.send_header("X-Content-Type-Options", "nosniff")
            self.send_header("Content-Security-Policy", "default-src 'self'; style-src 'unsafe-inline'; "
                             "script-src 'unsafe-inline'; frame-ancestors 'none'")
            self.end_headers()
            self.wfile.write(datos)

        def _permitido(self):
            # Evita que otra pagina abierta en el navegador use esta interfaz.
            origen = self.headers.get("Origin")
            if self.headers.get("Host") in hosts and (origen is None or origen.removeprefix("http://") in hosts):
                return True
            self._enviar(403, {"error": "Origen no permitido"})
            return False

        def do_GET(self):
            if not self._permitido():
                return
            ruta = self.path.split("?")[0]
            if ruta == "/":
                self._enviar(200, (AQUI / "interfaz.html").read_bytes(), "text/html; charset=utf-8")
            elif ruta == "/api/opciones":
                self._enviar(200, {
                    "modelos": {n: [{"id": k, "etiqueta": v[0], "valor": v[1], "min": v[2], "max": v[3], "entero": v[4]}
                                    for k, v in ps.items()] for n, ps in MODELOS.items()},
                    "caracteristicas": CARACTERISTICAS})
            elif ruta == "/api/ventanas":  # sin paginar: lista fija y local para el selector
                self._enviar(200, ent.ventanas())
            elif ruta == "/api/estado":
                self._enviar(200, ent.estado())
            elif ruta == "/api/ejecuciones":  # sin paginar: es un historial local y resumido
                with ent.cerrojo:
                    rs = list(ent.historial.values())
                self._enviar(200, [{**{k: r[k] for k in ("id", "fecha", "config", "segundos", "memoria", "operaciones")},
                                    **{c: {k: r[c][k] for k in ("acierto_grupos", "sensibilidad", "especificidad",
                                                               "auc", "fp", "fn")} for c in ("validacion", "prueba")}}
                                   for r in rs])
            elif (m := re.fullmatch(r"/api/ejecuciones/([\d-]+)", ruta)) and m[1] in ent.historial:
                self._enviar(200, ent.historial[m[1]])
            elif (m := re.fullmatch(r"/api/senal/(\d{1,6})", ruta)) and int(m[1]) < len(ent.filas):
                self._enviar(200, ent.senal(int(m[1])))
            else:
                self._enviar(404, {"error": "No existe"})

        def do_POST(self):
            if not self._permitido():
                return
            try:
                n = int(self.headers.get("Content-Length", 0))
                if not 0 <= n <= MAX_CUERPO:
                    raise ValueError("Petición demasiado grande")
                cuerpo = json.loads(self.rfile.read(n) or b"{}")
                if self.path == "/api/detener":
                    ent.detener()
                elif self.path == "/api/entrenar":
                    configs = cuerpo.get("configs") if isinstance(cuerpo, dict) else None
                    if not isinstance(configs, list) or not configs:
                        raise ValueError("No hay nada que entrenar")
                    ent.encolar([validar_config(c) for c in configs])
                else:
                    return self._enviar(404, {"error": "No existe"})
                self._enviar(200, {"ok": True})
            except ValueError as err:
                self._enviar(400, {"error": str(err)})

        def log_message(self, *args):
            """Sin registro por peticion: la pagina consulta el estado varias veces por segundo."""

    return Manejador


def main():
    a = argparse.ArgumentParser(description="Interfaz local de entrenamiento")
    a.add_argument("--puerto", type=int, default=os.environ.get("PUERTO", "8765"))
    puerto = a.parse_args().puerto
    print("Cargando señales...", flush=True)
    try:
        servidor = ThreadingHTTPServer(("127.0.0.1", puerto), crear_manejador(Entrenador(), puerto))
    except OSError as err:
        if err.errno != errno.EADDRINUSE:
            raise
        raise SystemExit(f"El puerto {puerto} ya está en uso. Puede que la interfaz ya esté abierta: "
                         f"prueba http://localhost:{puerto} o usa --puerto {puerto + 1}") from err
    print(f"Listo: http://localhost:{puerto}  (Ctrl+C para cerrar)", flush=True)
    try:
        servidor.serve_forever()
    except KeyboardInterrupt:
        print("Cerrado")


if __name__ == "__main__":
    main()
