"""Detector continuo con enteros: lo mismo que MSP430/detector/src/detector.c, bit a bit.

Cada 100 muestras (0,5 s) se analizan las ultimas 400 (2 s). Caracteristicas de
la ventana, todas enteras: 30 de |D4 x D5| en Q15, desviacion tipica x 16 y pico
de la banda de 1 a 3 Hz.
"""
import re

import numpy as np

import detector as d

N, SALTO = d.VENTANA, 100
UMBRAL_P, SEGUIDAS = 0.8, 2       # confianza minima y ventanas seguidas para dar la alarma
# Paso banda de 1 a 3 Hz (Butterworth, orden 2, 200 Hz): b0 en Q29 (b1 = 0, b2 = -b0); a1 y a2 en Q28.
BIQUADS = ((7031000, -529506040, 261404456), (38726908, -518843480, 252218184))
EXTRA = 12                        # bits de mas en el estado del filtro
ORIGEN = 0.5                      # valor de la senal que se guarda como 0
HOJA = 4096                       # escala de la puntuacion


def a_muestras(x):
    """Senal en la escala del modelo -> muestras Q15, como las que dara el ADC.

    Hay senales que pasan de 1: se guardan desplazadas para no recortarlas. El
    desplazamiento no influye, porque a cada ventana se le resta la media."""
    q = np.round((np.asarray(x, float) - ORIGEN) * 32768).astype(np.int64)
    if q.min() < -32768 or q.max() > 32767:
        raise ValueError("La senal no cabe en 16 bits")
    return q


def centrar(W):
    """Resta la media de la ventana, redondeando al entero mas cercano."""
    return np.clip((W * N - W.sum(1, keepdims=True) + N // 2) // N, -32768, 32767)


def pico_banda(C):
    u = C << EXTRA
    for b, a1, a2 in BIQUADS:
        y = np.zeros_like(u)
        x1 = x2 = u[:, 0]
        y1 = y2 = np.zeros(len(u), np.int64)
        for n in range(N):
            v = ((b * (u[:, n] - x2) >> 1) - a1 * y1 - a2 * y2) >> 28
            x2, x1, y2, y1 = x1, u[:, n], y1, v
            y[:, n] = v
        u = y
    return np.minimum((np.abs(u).max(1) + (1 << EXTRA - 1)) >> EXTRA, 32767)


def raiz(v):
    """Raiz cuadrada entera por defecto."""
    r = np.floor(np.sqrt(v.astype(float))).astype(np.int64)
    r -= r * r > v
    return r + ((r + 1) ** 2 <= v)


def caracteristicas(W):
    """W: ventanas (k, 400) de muestras Q15 sin centrar. Devuelve (k, 32) enteros."""
    C = centrar(np.atleast_2d(W))
    ccw = np.round(np.array([d.caract_q15(c) for c in C]) * 32768).astype(np.int64)
    var = 256 * (N * (C * C).sum(1) - C.sum(1) ** 2) // (N * N)
    return np.column_stack([ccw, raiz(var), pico_banda(C)])


def analizar(x):
    """(inicio de cada ventana, caracteristicas) de una senal Q15 entera."""
    i = np.arange(0, len(x) - N + 1, SALTO)
    return i, caracteristicas(np.stack([x[k:k + N] for k in i]))


def alarmas(supera):
    """Ventanas en las que hay alarma: las ultimas SEGUIDAS superan el umbral."""
    s = np.asarray(supera, int)
    return np.convolve(s, np.ones(SEGUIDAS, int))[:len(s)] >= SEGUIDAS


class Arboles:
    """Gradient boosting de profundidad 2 con umbrales y hojas enteros."""

    def __init__(self, modelo):
        self.car, self.umb, self.hoja = [], [], []
        for (arbol,) in modelo.estimators_:
            t = arbol.tree_
            valor = np.round(t.value[:, 0, 0] * modelo.learning_rate * HOJA).astype(int)
            nodos, hojas = [(t.feature[0], t.threshold[0])], []
            for h in (t.children_left[0], t.children_right[0]):
                if t.children_left[h] < 0:         # hoja a profundidad 1: se repite
                    nodos.append((0, 0))
                    hojas += [valor[h], valor[h]]
                else:
                    nodos.append((t.feature[h], t.threshold[h]))
                    hojas += [valor[t.children_left[h]], valor[t.children_right[h]]]
            self.car.append([int(c) for c, _ in nodos])
            self.umb.append([int(np.floor(u)) for _, u in nodos])
            self.hoja.append([int(h) for h in hojas])
        self.car, self.umb, self.hoja = map(np.array, (self.car, self.umb, self.hoja))
        p = modelo.init_.class_prior_[1]
        self.base = round(float(np.log(p / (1 - p))) * HOJA)
        self.umbral = round(float(np.log(UMBRAL_P / (1 - UMBRAL_P))) * HOJA)

    @classmethod
    def leer(cls, cabecera):
        """Modelo que usa el firmware, leido de arboles_modelo.h."""
        txt, m = cabecera.read_text(), cls.__new__(cls)
        for campo, nombre in (("car", "CARACT"), ("umb", "CORTE"), ("hoja", "HOJA")):
            filas = re.findall(r"\{([^{}]+)\}", txt.split(f"ARBOLES_{nombre}[")[1].split("};")[0])
            setattr(m, campo, np.array([[int(v) for v in f.split(",")] for f in filas]))
        m.base = int(re.search(r"ARBOLES_BASE\s+\((-?\d+)", txt)[1])
        m.umbral = int(re.search(r"ARBOLES_UMBRAL\s+(\d+)", txt)[1])
        return m

    def puntuar(self, X):
        s = np.full(len(X), self.base)
        for c, u, h in zip(self.car, self.umb, self.hoja):
            a = (X[:, c[0]] > u[0]).astype(int)
            b = np.where(a, X[:, c[2]] > u[2], X[:, c[1]] > u[1]).astype(int)
            s += h[2 * a + b]
        return s
