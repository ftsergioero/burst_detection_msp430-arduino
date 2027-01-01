"""Entrena el modelo del firmware (gradient boosting, analisis continuo), lo mide
y escribe MSP430/detector/src/arboles_modelo.h.

Uso: make entrenar

- Rotura: todas las posiciones de 0,1 a 1,7 s dentro de la ventana.
- Ruido: ventanas solapadas (cada 0,5 s) de las grabaciones y el ruido largo de DATA/entrenamiento.
- Los dos lados pesan igual. Las grabaciones de prueba solo se usan para medir.
"""
import csv
from concurrent.futures import ProcessPoolExecutor

import numpy as np
from sklearn.ensemble import GradientBoostingClassifier

import detector as d
import detector_continuo as dc
import entrenar_svm as e
import preparar_datos as pd

ORIGEN = d.RAIZ / "DATA/signals/tesis"
SALIDA = d.RAIZ / "MSP430/detector/src/arboles_modelo.h"
RUIDO = ORIGEN / "All_signals/ruido/split"
POSICIONES = np.arange(2, 35, 2) * 10          # 0,1 a 1,7 s, en muestras
ESPERA = pd.ESPERA                             # ruido: 4 s despues de la rotura


def grabaciones():
    """{nombre: (senal Q15, muestra de la rotura o None)}"""
    gr = pd.grabaciones(ORIGEN)
    k = pd.inicios(gr)
    sal = {n: (dc.a_muestras(x), k[n]) for n, _, x in gr}
    for t, c in (("a", "TEST-4000-01-probar"), ("b", "TRAIN-4000-02-entrenar")):
        for f in (RUIDO / "SCENFOLD-trutie-MEAS-01-caudal de la fuga 0.8" / c).glob("*.txt"):
            sal[f"g2_ruido_{t}{pd.numero(f):02d}"] = (dc.a_muestras(pd.leer(f)[::2]), None)
    for f in (RUIDO / "SCENFOLD-Jaime_Test-FS400").rglob("*.txt"):
        sal[f"largo_{f.parent.name[-1]}"] = (dc.a_muestras(pd.leer(f)[::2]), None)
    return sal


def _analizar(arg):
    nombre, x, k = arg
    i, c = dc.analizar(x)
    roturas = [x[k - p:k - p + dc.N] for p in POSICIONES if k is not None and 0 <= k - p <= len(x) - dc.N]
    return nombre, i, c, dc.caracteristicas(np.array(roturas)) if roturas else np.empty((0, 32), int)


def es_ruido(i, k):
    return np.ones(len(i), bool) if k is None else (i + dc.N <= k - 20) | (i >= k + ESPERA)


def entrenar(ruido, rotura):
    X = np.vstack([ruido, rotura])
    y = np.r_[np.zeros(len(ruido)), np.ones(len(rotura))]
    peso = np.r_[np.full(len(ruido), len(rotura) / len(ruido)), np.ones(len(rotura))]
    m = GradientBoostingClassifier(n_estimators=100, max_depth=2, random_state=0)
    return dc.Arboles(m.fit(X, y, sample_weight=peso))


def medir(nombres, datos, puntos):
    """Por grupo: roturas detectadas antes de 2 s, retraso y falsas alarmas."""
    res = {}
    for n in nombres:
        (i, _, _, k), a = datos[n], dc.alarmas(puntos[n])
        nuevas = a & ~np.r_[False, a[:-1]]
        r = res.setdefault(n.split("_")[0], {"roturas": 0, "retrasos": [], "falsas": 0, "minutos": 0.0})
        quieto = np.ones(len(i), bool) if k is None else (i + dc.N <= k) | (i >= k + ESPERA)
        r["falsas"] += int((nuevas & quieto).sum())
        r["minutos"] += quieto.sum() * dc.SALTO / 200 / 60
        if k is not None:
            bien = a & (i + dc.N > k) & (i < k)
            r["roturas"] += 1
            r["retrasos"] += [(i[bien][0] + dc.N - k) / 200] if bien.any() else []
    for g, r in sorted(res.items()):
        t = f"{len(r['retrasos'])}/{r['roturas']} roturas, retraso mediano {np.median(r['retrasos']):.2f} s, " \
            if r["roturas"] else ""
        print(f"  {g:6s} {t}{r['falsas']} falsas alarmas en {r['minutos']:.1f} min")


def escribir(m):
    def filas(a):
        return ",\n".join("    {" + ", ".join(map(str, f)) + "}" for f in a)

    SALIDA.write_text(f"""/* Generado por MODEL/entrenar_final.py: no editar a mano. */
#ifndef ARBOLES_MODELO_H
#define ARBOLES_MODELO_H

#define ARBOLES_NUM     {len(m.car)}
#define ARBOLES_BASE    ({m.base}L)
#define ARBOLES_UMBRAL  {m.umbral}L   /* {100 * dc.UMBRAL_P:.0f} % de confianza; escala {dc.HOJA} */

/* Por arbol: nodo raiz, nodo izquierdo y nodo derecho. Se va a la derecha si valor > umbral. */
static const uint8_t ARBOLES_CARACT[ARBOLES_NUM][3] = {{
{filas(m.car)}
}};
static const int32_t ARBOLES_CORTE[ARBOLES_NUM][3] = {{
{filas(m.umb)}
}};
static const int16_t ARBOLES_HOJA[ARBOLES_NUM][4] = {{
{filas(m.hoja)}
}};

#endif
""")


def main():
    gr = grabaciones()
    with ProcessPoolExecutor() as ex:
        datos = {n: (i, c, r, gr[n][1]) for n, i, c, r in ex.map(_analizar, [(n, *v) for n, v in gr.items()])}
    with open(e.DATOS / "indice.csv", newline="") as f:
        filas = list(csv.DictReader(f))
    ent = [f for f in filas if f["conjunto"] == "entrenamiento"]
    col = [np.array([f[k] for f in ent]) for k in ("campana", "grabacion")]
    inicio = np.array([float(f["inicio_s"]) for f in ent])
    pliegue = e.pliegues(*col, inicio)
    de = {n: pliegue[col[1] == n][0] for n in np.unique(col[1]) if n != "largo_6"}
    largo = col[1] == "largo_6"
    x6 = gr["largo_6"][0]
    c6 = dc.caracteristicas(np.stack([x6[i:i + dc.N] for i in np.round(inicio[largo] * 200).astype(int)]))

    def conjunto(fuera):
        ns = [n for n in de if de[n] != fuera]
        ruido = [datos[n][1][es_ruido(datos[n][0], datos[n][3])] for n in ns] + [c6[pliegue[largo] != fuera]]
        return np.vstack(ruido), np.vstack([datos[n][2] for n in ns])

    puntos = {}
    for k in range(e.PLIEGUES):
        m = entrenar(*conjunto(k))
        puntos.update({n: m.puntuar(datos[n][1]) > m.umbral for n in de if de[n] == k})
    print("Validacion cruzada, grabaciones de entrenamiento:")
    medir(de, datos, puntos)

    ruido, rotura = conjunto(None)
    m = entrenar(ruido, rotura)
    prueba = sorted({f["grabacion"] for f in filas if f["conjunto"] == "prueba"})
    puntos = {n: m.puntuar(datos[n][1]) > m.umbral for n in prueba}
    print("Prueba:")
    medir(prueba, datos, puntos)
    escribir(m)
    print(f"Modelo final: {len(ruido)} ventanas de ruido y {len(rotura)} de rotura -> {SALIDA.relative_to(d.RAIZ)}")


if __name__ == "__main__":
    main()
