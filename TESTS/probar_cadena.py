"""Pasa las grabaciones no vistas por el montaje simulado. Uso: probar_cadena.py <ejecutable>"""
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

import numpy as np

import senales as s

CASOS = (("100 nF", 100, 0), ("1 uF, relojes con un 1 % de diferencia", 1000, 10000), ("sin condensador", 0, 3000))


def pasar(nombre, x, k, nf, ppm):
    r = subprocess.run([sys.argv[1], str(nf), str(ppm)], input=x.tobytes(), capture_output=True, check=True)
    a = np.array(r.stdout.split(), int).reshape(-1, 2)[:, 1]
    fin = (s.dc.N + s.dc.SALTO * np.arange(len(a))) * (1 + ppm * 1e-6)
    nuevas = np.flatnonzero(a & ~np.r_[0, a[:-1]].astype(bool))
    return nombre, k, [f for f in fin[nuevas] if f > s.ASENTADA], len(x)


def main():
    todas = s.todas()
    for titulo, nf, ppm in CASOS:
        with ThreadPoolExecutor() as ex:
            res = list(ex.map(lambda n: pasar(n, *todas[n], nf, ppm), todas))
        print(titulo + ":")
        s.resumir(res)
        detectadas = sum(k is not None and any(k < a <= k + 2 * s.d.FS for a in al) for _, k, al, _ in res)
        if detectadas < 0.8 * sum(k is not None for _, k, _, _ in res):
            sys.exit("Se detectan muy pocas roturas")


if __name__ == "__main__":
    main()
