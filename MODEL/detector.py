"""Detector de la tesis en Python: referencia en coma flotante, emulacion del
firmware en Q15 y SVM (parametros leidos de svm_modelo.h). Solo usa numpy."""
import re
from pathlib import Path

import numpy as np

RAIZ = Path(__file__).resolve().parent.parent
FS, VENTANA, N_CARACT = 200, 400, 30
LO = np.array([-0.015655728, -0.07273262, 0.384864847, 0.85257202, 0.337897662, -0.07273262])
HI = np.array([0.07273262, 0.337897662, -0.85257202, 0.384864847, 0.07273262, -0.015655728])


def a_q15(x):
    # Trunca como la macro _Q15 de DSPLib.
    return np.clip(np.trunc(np.asarray(x, float) * 32768), -32768, 32767).astype(np.int64)


def leer_senal(ruta):
    """Senal a 200 Hz. Los ficheros g2_* estan a 400 Hz: se toma 1 de cada 2, como en la tesis."""
    x = np.array(Path(ruta).read_text().split(), float)
    return x[::2] if Path(ruta).name.startswith("g2_") else x


def ventanas(x, paso):
    for i in range(0, len(x) - VENTANA + 1, paso):
        w = x[i:i + VENTANA]
        yield i, w - w.mean()


def caract_float(w):
    a, det = np.asarray(w, float), []
    for _ in range(5):
        det.append(np.convolve(a, HI)[::2])
        a = np.convolve(a, LO)[::2]
    d4, d5 = det[3], det[4]
    d5i = np.interp(np.arange(len(d4)) * (len(d5) - 1) / (len(d4) - 1), np.arange(len(d5)), d5)
    return np.abs(d4 * d5i)[:N_CARACT]


def _fir(x, h, n):
    # msp_fir_q15: convolucion truncada a Q15 y retrasada una muestra.
    y = np.convolve(np.concatenate([x, np.zeros(64, np.int64)]), a_q15(h)) >> 15
    return np.clip(np.concatenate([[0], y]), -32768, 32767)[:n]


def caract_q15(w_q15):
    """Igual que ccw_extraer() del firmware, bit a bit."""
    a = np.asarray(w_q15, np.int64)
    for i, (conv, n) in enumerate(zip((405, 207, 108, 59), (202, 103, 54, 29))):
        a = _fir(a, LO, conv + 3)[1::2][:n]
        if i == 2:
            a3 = a
    d4 = _fir(a3, HI, 60)[1::2][:29]
    d5 = _fir(a, HI, 60)[1::2][:17]
    pos = (np.arange(29) * 16 << 8) // 28
    k, frac = pos >> 8, pos & 255
    sig = d5[np.minimum(k + 1, 16)]
    d5i = d5[k] + ((sig - d5[k]) * frac >> 8)
    ccw = np.minimum(np.abs(d5i * d4 >> 15), 32767)
    return np.append(ccw, 0) / 32768.0


def _modelo():
    txt = (RAIZ / "MSP430/detector/src/svm_modelo.h").read_text()

    def arr(nombre):
        cuerpo = re.search(nombre + r"\[[^=]*=\s*\{(.*?)\};", txt, re.S).group(1)
        return np.array([float(v) for v in re.findall(r"[-+]?\d+\.\d+", cuerpo)])

    b = float(re.search(r"svm_intercept = ([-\d.]+)", txt).group(1))
    return arr("svm_support_vectors").reshape(-1, N_CARACT), arr("svm_dual_coefs"), b, \
        arr("svm_scaler_mean"), arr("svm_scaler_scale")


SV, DUAL, B, MEDIA, ESCALA = _modelo()


def decision(caract):
    """>= 0 es rotura."""
    z = (np.atleast_2d(caract) - MEDIA) / ESCALA
    return B + np.exp(-((z[:, None] - SV[None]) ** 2).sum(-1)) @ DUAL
