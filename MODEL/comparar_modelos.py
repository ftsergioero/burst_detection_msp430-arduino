"""Compara modelos de scikit-learn para el MSP430FR5994 con las caracteristicas Q15.

Uso: make comparar

- Los parametros de cada modelo se eligen con validacion cruzada por grabacion.
- El orden sale de repetirla con otros repartos; la prueba solo se informa.
- "campana nueva": cada campana se predice con un modelo que no la ha visto.
- Memoria y operaciones se cuentan a partir del modelo (float de 4 bytes), no se miden.
"""
import warnings
from concurrent.futures import ProcessPoolExecutor

import numpy as np
from sklearn.discriminant_analysis import LinearDiscriminantAnalysis
from sklearn.ensemble import GradientBoostingClassifier, RandomForestClassifier
from sklearn.exceptions import ConvergenceWarning
from sklearn.linear_model import LogisticRegression
from sklearn.naive_bayes import GaussianNB
from sklearn.neighbors import KNeighborsClassifier
from sklearn.neural_network import MLPClassifier
from sklearn.pipeline import make_pipeline
from sklearn.preprocessing import StandardScaler
from sklearn.svm import SVC
from sklearn.tree import DecisionTreeClassifier

import entrenar_svm as e

REPARTOS = (1, 2, 3, 4, 5)
PROCESOS = 6
MODELOS = {
    "Regresion logistica": [lambda a=a: LogisticRegression(alpha=a, max_iter=5000) for a in (10, 1, 0.1, 0.01)],
    "LDA": [lambda: LinearDiscriminantAnalysis()],
    "Bayes ingenuo": [lambda: GaussianNB()],
    "SVM lineal": [lambda C=C: SVC(kernel="linear", C=C) for C in (0.1, 1, 10)],
    "SVM RBF": [lambda C=C, g=g: SVC(C=C, gamma=g) for C in (1, 10, 100, 1000) for g in (0.01, 0.03, 0.1, 0.3)],
    "KNN": [lambda k=k: KNeighborsClassifier(k) for k in (3, 5, 9)],
    "Arbol": [lambda p=p, h=h: DecisionTreeClassifier(max_depth=p, min_samples_leaf=h, random_state=0)
              for p in (3, 5, 8) for h in (5, 20)],
    "Random forest": [lambda n=n, p=p: RandomForestClassifier(n, max_depth=p, min_samples_leaf=3, random_state=0)
                      for n in (15, 40) for p in (5, 8)],
    "Gradient boosting": [lambda n=n, p=p: GradientBoostingClassifier(n_estimators=n, max_depth=p, random_state=0)
                          for n in (30, 100) for p in (2, 3)],
    "Red neuronal": [lambda c=c, a=a: MLPClassifier(c, alpha=a, max_iter=1500, random_state=0)
                     for c in ((8,), (16,), (16, 8)) for a in (0.01, 1)],
}


def conjuntos(X, std):
    junto = np.column_stack([X, std])
    return {"wavelet": X, "wavelet+std": junto, "log(wavelet+std)": np.log2(junto + 2 ** -15)}


def ajustar(nombre, i, X, y):
    return make_pipeline(StandardScaler(), MODELOS[nombre][i]()).fit(X, y)


def fuera_de_pliegue(nombre, i, X, y, p):
    pred = np.zeros(len(y))
    for k in np.unique(p):
        pred[p == k] = ajustar(nombre, i, X[p != k], y[p != k]).predict(X[p == k])
    return pred


def nota(y, grupo, pred):
    return float(np.mean(list(e.aciertos(y, grupo, pred).values())))


def _tarea(arg):
    nombre, i, X, y, grupo, p = arg
    with warnings.catch_warnings(record=True) as avisos:
        warnings.simplefilter("always", ConvergenceWarning)
        pred = fuera_de_pliegue(nombre, i, X, y, p)
    return nota(y, grupo, pred), pred, any(issubclass(a.category, ConvergenceWarning) for a in avisos)


def coste(m, n):
    """(bytes de parametros, operaciones aproximadas por ventana), con el escalado."""
    c, esc = m[-1], 2 * n
    if isinstance(c, (LogisticRegression, LinearDiscriminantAnalysis)) or getattr(c, "kernel", "") == "linear":
        return 4 * (esc + n + 1), esc + 2 * n
    if isinstance(c, GaussianNB):
        return 4 * (esc + 4 * n + 2), esc + 8 * n
    if isinstance(c, SVC):
        s = len(c.support_vectors_)
        return 4 * (esc + s * (n + 1) + 1), esc + s * (3 * n + 3)
    if isinstance(c, KNeighborsClassifier):
        return 4 * (esc + c.n_samples_fit_ * n) + c.n_samples_fit_, esc + 3 * n * c.n_samples_fit_
    if isinstance(c, MLPClassifier):
        w = sum(a.size for a in c.coefs_)
        return 4 * (esc + w + sum(a.size for a in c.intercepts_)), esc + 2 * w
    arboles = [c] if isinstance(c, DecisionTreeClassifier) else list(np.ravel(c.estimators_))
    # Umbral (4), caracteristica (1), hijos (4). Un arbol no necesita escalado.
    return 9 * sum(a.tree_.node_count for a in arboles), sum(2 * a.tree_.max_depth + 1 for a in arboles)


def por_grupo(c, pred):
    v = []
    for g in ("g1", "g2", "largo"):
        for clase in (1, -1):
            s = (c["grupo"] == g) & (c["y"] == clase)
            if s.any():
                v.append(f"{int((pred[s] > 0).sum()):4d}/{s.sum():<4d}")
    return " ".join(v)


def main():
    X, c = e.cargar()
    en, t = ~c["prueba"], c["prueba"]
    ce, ct = ({k: v[s] for k, v in c.items()} for s in (en, t))
    datos = conjuntos(X["Q15"], c["std"])
    p0 = e.pliegues(ce["campana"], ce["grabacion"], ce["inicio"])
    combos = [(f, n, i) for f in datos for n in MODELOS for i in range(len(MODELOS[n]))]
    fijo = (ce["y"], ce["grupo"])
    with ProcessPoolExecutor(PROCESOS) as ex:
        r = list(ex.map(_tarea, [(n, i, datos[f][en], *fijo, p0) for f, n, i in combos]))
        elegidos = {}
        for (f, n, i), (v, _, _) in zip(combos, r):
            if v > elegidos.get((f, n), (-1, 0))[0]:
                elegidos[f, n] = (v, i)
        claves = [(f, n, i) for (f, n), (_, i) in elegidos.items()]
        ps = [e.pliegues(ce["campana"], ce["grabacion"], ce["inicio"], s) for s in REPARTOS]
        rep = list(ex.map(_tarea, [(n, i, datos[f][en], *fijo, p) for f, n, i in claves for p in ps]))
        nueva = list(ex.map(_tarea, [(n, i, datos[f][en], *fijo, ce["campana"]) for f, n, i in claves]))
    tabla = []
    for j, (f, n, i) in enumerate(claves):
        q = rep[j * len(ps):(j + 1) * len(ps)]
        m = ajustar(n, i, datos[f][en], ce["y"])
        tabla.append((np.mean([a[0] for a in q]), np.std([a[0] for a in q]), nueva[j][0], n, f, m,
                      q[0][1], m.predict(datos[f][t]), nueva[j][1], any(a[2] for a in q)))
    tabla.sort(key=lambda a: -a[0])
    print("columnas por grupo: roturas g1, falsas g1, roturas g2, falsas g2, falsas largo")
    for v, s, nv, n, f, m, cv, pr, cn, aviso in tabla:
        b, ops = coste(m, datos[f].shape[1])
        print(f"\n{n} | {f} | {m[-1]}{' | NO CONVERGE' if aviso else ''}")
        print(f"  cv {v:.3f} +- {s:.3f} | campana nueva {nv:.3f} | prueba {nota(ct['y'], ct['grupo'], pr):.3f}"
              f" | {b / 1024:.1f} KB | {ops} operaciones")
        print(f"  cv      {por_grupo(ce, cv)}\n  campana {por_grupo(ce, cn)}\n  prueba  {por_grupo(ct, pr)}")


if __name__ == "__main__":
    main()
