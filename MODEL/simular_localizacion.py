"""Simula la localizacion de una rotura con dos sensores, uno en cada extremo.

La correlacion cruzada da el retardo entre las dos senales:
    distancia al sensor A = (L - v * retardo) / 2
Cada sensor recibe la misma rotura, sin ruido, con su retardo, y un ruido real
distinto. No incluye reflexiones ni cambios de forma de la onda.
"""
import csv

import numpy as np
from scipy import signal

import entrenar_svm as e

LARGO_M, VELOCIDAD, FS, N = 65.2, 300.0, 200, 400      # la velocidad es supuesta
ATENUACION, REPETICIONES, SEMILLA = 0.9, 3, 0
SUAVIZAR = signal.butter(2, 10, fs=FS, output="sos")


def leer(f):
    return np.array((e.DATOS / f["conjunto"] / f["clase"] / f["fichero"]).read_text().split(), float)


def sin_ruido(w, rotura_s):
    """Forma de la rotura: suavizada y a cero antes de empezar."""
    k = round(rotura_s * FS) - 4
    s = signal.sosfiltfilt(SUAVIZAR, w)
    s -= s[max(0, k - 20):k + 1].mean()
    s[:k] = 0
    return s


def retardo(a, b):
    """Muestras que b llega despues que a: maximo de la correlacion normalizada."""
    a, b = (np.diff(signal.sosfilt(SUAVIZAR, x - x[0])) for x in (a, b))
    a, b, n = a - a.mean(), b - b.mean(), len(a)
    m = int(np.ceil(LARGO_M / VELOCIDAD * FS)) + 1
    r = []
    for k in range(-m, m + 1):
        u, v = a[max(0, -k):n - max(0, k)], b[max(0, k):n - max(0, -k)]
        r.append(u @ v / np.sqrt((u @ u) * (v @ v)))
    i, ajuste = int(np.argmax(r)), 0.0
    if 0 < i < 2 * m:                                   # parabola: afina por debajo de una muestra
        ajuste = (r[i - 1] - r[i + 1]) / (2 * (r[i - 1] - 2 * r[i] + r[i + 1]))
    return i - m + ajuste


def main():
    with open(e.DATOS / "indice.csv", newline="") as f:
        filas = [x for x in csv.DictReader(f) if x["conjunto"] == "entrenamiento"]
    azar, t = np.random.default_rng(SEMILLA), np.arange(N)
    print(f"Tuberia de {LARGO_M} m, onda a {VELOCIDAD:.0f} m/s: una muestra son {VELOCIDAD / FS / 2:.2f} m")
    for grupo in ("g1", "g2"):
        ruido = [leer(f) for f in filas if f["clase"] == "ruido" and f["campana"].startswith(grupo)]
        error = []
        for f in filas:
            if not (f["clase"] == "ruptura" and f["campana"].startswith(grupo)
                    and abs(float(f["rotura_en_s"]) - 0.7) < 0.02):
                continue
            s = sin_ruido(leer(f), float(f["rotura_en_s"]))
            for x in azar.uniform(5, LARGO_M - 5, REPETICIONES):
                dif = (LARGO_M - 2 * x) / VELOCIDAD * FS
                na, nb = (ruido[i] for i in azar.choice(len(ruido), 2, False))
                a = np.interp(t - max(0, -dif), t, s) + na
                b = ATENUACION * np.interp(t - max(0, dif), t, s) + nb
                error.append(abs((LARGO_M - VELOCIDAD * retardo(a, b) / FS) / 2 - x))
        print(f"{grupo}: error mediano {np.median(error):.1f} m, {100 * np.mean(np.array(error) < 3):.0f} % "
              f"a menos de 3 m ({len(error)} casos)")


if __name__ == "__main__":
    main()
