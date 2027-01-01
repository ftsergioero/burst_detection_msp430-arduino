"""Entrena la SVM (RBF) con DATA/entrenamiento y la evalua por grupo con DATA/prueba.

Uso: python3 entrenar_svm.py [salida.npz]

- C y gamma se eligen con validacion cruzada por grabacion, solo con entrenamiento.
- Caracteristicas: Coiflet 1, |D4 * D5| con D5 interpolado a la longitud de D4, en
  coma flotante y en Q15 (las del firmware).
- Se compara con la SVM del firmware, que no se modifica.
Solo usa numpy: resuelve el mismo problema que SVC de scikit-learn.
"""
import csv
import sys
from concurrent.futures import ProcessPoolExecutor
from itertools import product

import numpy as np

import detector as d

DATOS = d.RAIZ / "DATA"
CS = (1, 10, 100)
GAMMAS = (0.01, 0.03, 0.1, 0.3, 1)
PLIEGUES = 5
SEMILLA = 2027
TOL = 1e-3
MAX_ITER = 300_000
PROCESOS = 4


def nucleo(a, b, gamma):
    d2 = (a ** 2).sum(1)[:, None] + (b ** 2).sum(1)[None] - 2 * a @ b.T
    return np.exp(-gamma * np.maximum(d2, 0))


def resolver(K, y, C):
    """SMO con seleccion de segundo orden (como libsvm). Devuelve alfa*y, b y si converge."""
    a, g = np.zeros(len(y)), -np.ones(len(y))
    for _ in range(MAX_ITER):
        v = -y * g
        sube = np.where(y > 0, a < C, a > 0)
        baja = np.where(y > 0, a > 0, a < C)
        i = int(np.argmax(np.where(sube, v, -np.inf)))
        dif = v[i] - v
        if dif[baja].max() < TOL:
            break
        curva = np.maximum(2 - 2 * K[i], 1e-12)
        j = int(np.argmax(np.where(baja & (dif > 0), dif ** 2 / curva, -np.inf)))
        paso = min(dif[j] / curva[j],
                   C - a[i] if y[i] > 0 else a[i],
                   a[j] if y[j] > 0 else C - a[j])
        a[i] = np.clip(a[i] + y[i] * paso, 0, C)
        a[j] = np.clip(a[j] - y[j] * paso, 0, C)
        g += y * paso * (K[i] - K[j])
    else:
        return a * y, 0.0, False
    libres = (a > 0) & (a < C)
    b = v[libres].mean() if libres.any() else (v[sube].max() + v[baja].min()) / 2
    return a * y, b, True


def entrenar(X, y, C, gamma):
    media, escala = X.mean(0), X.std(0)
    escala[escala == 0] = 1
    Z = (X - media) / escala
    coef, b, ok = resolver(nucleo(Z, Z, gamma), y, C)
    s = coef != 0
    return {"sv": Z[s], "dual": coef[s], "b": b, "media": media, "escala": escala,
            "C": C, "gamma": gamma, "converge": ok}


def decidir(m, X):
    """>= 0 es rotura."""
    return nucleo((X - m["media"]) / m["escala"], m["sv"], m["gamma"]) @ m["dual"] + m["b"]


def cargar():
    with open(DATOS / "indice.csv", newline="") as f:
        filas = list(csv.DictReader(f))
    W = np.array([np.array((DATOS / r["conjunto"] / r["clase"] / r["fichero"]).read_text().split(), float)
                  for r in filas])
    X = {"float": np.array([d.caract_float(w) for w in W]),
         "Q15": np.array([d.caract_q15(d.a_q15(w)) for w in W])}
    col = {
        "y": np.array([1.0 if r["clase"] == "ruptura" else -1.0 for r in filas]),
        "prueba": np.array([r["conjunto"] == "prueba" for r in filas]),
        "grupo": np.array(["largo" if r["campana"] == "largo" else r["campana"][:2] for r in filas]),
        "grabacion": np.array([r["grabacion"] for r in filas]),
        "campana": np.array([r["campana"] for r in filas]),
        "inicio": np.array([float(r["inicio_s"]) for r in filas]),
        "std": d.a_q15(W).std(1) / 32768,
    }
    return X, col


def pliegues(campana, grabacion, inicio, semilla=SEMILLA):
    """Pliegue de cada ventana: por grabacion y repartido por campana. La
    grabacion larga es una sola y se parte en tramos seguidos."""
    azar, p = np.random.default_rng(semilla), np.zeros(len(grabacion), int)
    for c in np.unique(campana):
        if c == "largo":
            i = np.flatnonzero(campana == c)
            p[i[np.argsort(inicio[i])]] = np.arange(len(i)) * PLIEGUES // len(i)
            continue
        for j, n in enumerate(azar.permutation(np.unique(grabacion[campana == c]))):
            p[grabacion == n] = j % PLIEGUES
    return p


def aciertos(y, grupo, pred):
    """Fraccion de aciertos en cada (clase, grupo): todos pesan igual al elegir."""
    return {(c, g): float(np.mean((pred[s] >= 0) == (c > 0)))
            for c in (1, -1) for g in np.unique(grupo) if (s := (y == c) & (grupo == g)).any()}


def validar(X, y, p, C, gamma):
    """Decision de cada ventana con el modelo que no ha visto su pliegue."""
    pred, ok = np.zeros(len(y)), True
    for k in range(PLIEGUES):
        m = entrenar(X[p != k], y[p != k], C, gamma)
        ok &= m["converge"]
        pred[p == k] = decidir(m, X[p == k])
    return pred if ok else None


def _nota(arg):
    X, y, grupo, p, C, gamma = arg
    pred = validar(X, y, p, C, gamma)
    return -1.0 if pred is None else float(np.mean(list(aciertos(y, grupo, pred).values())))


def informe(nombre, dec, c):
    print(f"\n{nombre}")
    for g in ("g1", "g2", "largo"):
        r, n = (c["grupo"] == g) & (c["y"] > 0), (c["grupo"] == g) & (c["y"] < 0)
        txt = f"  {g:6s}"
        if r.any():
            gr = np.unique(c["grabacion"][r])
            det = sum((dec[r & (c["grabacion"] == q)] >= 0).any() for q in gr)
            txt += f" roturas: {(dec[r] >= 0).sum():3d}/{r.sum():3d} ventanas, {det:2d}/{len(gr):2d} grabaciones |"
        print(txt + f" falsas alarmas: {(dec[n] >= 0).sum():3d}/{n.sum()}")


def main():
    X, c = cargar()
    e, t = ~c["prueba"], c["prueba"]
    ce, ct = ({k: v[s] for k, v in c.items()} for s in (e, t))
    p = pliegues(ce["campana"], ce["grabacion"], ce["inicio"])
    print(f"entrenamiento: {(ce['y'] > 0).sum()} rupturas y {(ce['y'] < 0).sum()} ruidos")
    combos = list(product(X, CS, GAMMAS))
    with ProcessPoolExecutor(PROCESOS) as ex:
        notas = list(ex.map(_nota, [(X[f][e], ce["y"], ce["grupo"], p, C, g) for f, C, g in combos]))
    guardar = {}
    for f in X:
        print(f"\nvalidacion cruzada, {f} (acierto medio por clase y grupo; -1 = no converge)")
        cand = [(n, -C, -g) for n, (q, C, g) in zip(notas, combos) if q == f]
        for n, C, g in cand:
            print(f"  C={-C:<4} gamma={-g:<5} {n:.4f}")
        n, C, g = max(cand)
        m = entrenar(X[f][e], ce["y"], -C, -g)
        assert m["converge"]
        informe(f"VALIDACION CRUZADA, {f}", validar(X[f][e], ce["y"], p, -C, -g), ce)
        informe(f"PRUEBA, SVM nueva {f}: C={-C}, gamma={-g}, {len(m['dual'])} vectores soporte",
                decidir(m, X[f][t]), ct)
        guardar.update({f"{f}_{k}": v for k, v in m.items()})
    for f in X:
        informe(f"PRUEBA, SVM del firmware con caracteristicas {f}: {len(d.DUAL)} vectores soporte",
                d.decision(X[f][t]), ct)
    if len(sys.argv) > 1:
        np.savez(sys.argv[1], **guardar)


if __name__ == "__main__":
    main()
