"""Comprueba que el firmware (compilado para el PC) y MODEL/detector_continuo.py
dan la misma puntuacion y las mismas alarmas. Uso: comparar_detector.py <ejecutable>"""
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "MODEL"))
import numpy as np
import detector as d
import detector_continuo as dc

ORIGEN = d.RAIZ / "DATA/signals/tesis"


def senales():
    """Grabaciones reales y casos extremos."""
    for f in sorted(ORIGEN.rglob("*.txt")):
        if "pressure" in f.parts:          # en otra escala
            continue
        x = np.array(f.read_text().split(), float)
        yield "/".join(f.parts[-2:]), dc.a_muestras(x[::2] if "split" in f.parts else x)[:30000]
    t, azar = np.arange(2000), np.random.default_rng(0)
    for v in (-32768, 0, 32767):
        yield f"constante {v}", np.full(2000, v)
    for hz in (0.5, 1, 1.7, 2.5, 3, 10, 50):
        yield f"cuadrada {hz} Hz a tope", np.where(np.sin(2 * np.pi * hz * t / 200 + 0.1) > 0, 32767, -32768)
    yield "azar a tope", azar.choice([-32768, 32767], 2000)
    yield "azar", azar.integers(-32768, 32768, 2000)
    yield "escalon", np.where(t < 1000, -32768, 32767)


def main():
    m = dc.Arboles.leer(d.RAIZ / "MSP430/detector/src/arboles_modelo.h")

    def una(s):
        nombre, x = s
        r = subprocess.run([sys.argv[1]], input=x.astype("<i2").tobytes(), capture_output=True, check=True)
        c = np.array(r.stdout.split(), int).reshape(-1, 2)
        p = m.puntuar(dc.analizar(x)[1])
        return nombre, len(p), not (np.array_equal(c[:, 0], p) and np.array_equal(c[:, 1], dc.alarmas(p > m.umbral))), \
            int(c[:, 1].any())

    with ThreadPoolExecutor() as ex:
        r = list(ex.map(una, senales()))
    for nombre, _, mal, _ in r:
        if mal:
            print("distinto:", nombre)
    malas = sum(f[2] for f in r)
    print(f"{len(r)} senales, {sum(f[1] for f in r)} analisis, {sum(f[3] for f in r)} con alarma, {malas} distintas")
    sys.exit(malas > 0 or not r)


if __name__ == "__main__":
    main()
