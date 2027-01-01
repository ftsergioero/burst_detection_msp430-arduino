"""Crea DATA/entrenamiento y DATA/prueba (ruido/ y ruptura/) con ventanas de 2 s a
200 Hz a partir de las grabaciones de la tesis en DATA/signals/tesis.

Uso: python3 preparar_datos.py [carpeta_origen] [carpeta_destino]

- El reparto 80/20 es por grabacion: ninguna aparece en los dos lados.
- Cada fichero: 400 valores en la escala del modelo, sin la media.
- DATA/indice.csv: grabacion, campana e instante de cada ventana.
"""
import csv
import re
import shutil
import sys
from pathlib import Path

import numpy as np

RAIZ = Path(__file__).resolve().parent.parent
FS, N = 200, 400
POSICIONES = (0.3, 0.7, 1.1, 1.5)     # s desde el inicio de la ventana hasta la rotura
MARGEN_ANTES = int(0.1 * FS)          # ruido: termina al menos 0,1 s antes de la rotura
ESPERA = 4 * FS                       # ruido: empieza al menos 4 s despues
PRUEBA = 0.2
SEMILLA = 2027
# Inicios corregidos a mano tras revisar las 228 graficas (indice a 200 Hz).
CORREGIDOS = {"g2_0.5Ls_x62": 1110}


def leer(f):
    return np.array(Path(f).read_text().split(), float)


def numero(f):
    return int(re.search(r"\d+", Path(f).stem).group())


def grabaciones(origen):
    """(nombre, campana, senal a 200 Hz) de las grabaciones con rotura."""
    sal = []
    for d in sorted((origen / "My_signals/mediciones 2/presion").iterdir()):
        nodo = re.search(r"ruptura (?:nodo )?(\d+)", d.name).group(1)
        v = "cerrada" if "cerrada" in d.name else re.search(r"valvula (\d)", d.name).group(1) + "v"
        for f in sorted(d.glob("*.txt"), key=numero):
            sal.append((f"g1_n{nodo}_{v}_{numero(f):02d}", f"g1_n{nodo}_{v}", leer(f)))
    split = origen / "All_signals/fugas/split"
    for m, q in (("01-caudal de la fuga 0", "0.8Ls"), ("02-caudal de la fuga 0", "0.5Ls"),
                 ("03-maxdistancia-1", "1.5Ls")):
        for f in sorted((split / f"SCENFOLD-trutie-MEAS-{m}/TEST-4000").glob("*.txt"), key=numero):
            sal.append((f"g2_{q}_{numero(f):02d}", f"g2_{q}", leer(f)[::2]))
    # 18 grabaciones extra guardadas en unidades de presion. La recta sale de
    # comparar grabaciones que estan en las dos escalas (r > 0,99999).
    pres = origen / "All_signals/fugas/pressure"
    for m, q in (("02-caudal de la fuga 0.51L por s", "0.5Ls"),
                 ("03-maxdistancia-1.5ls este es el bueno", "1.5Ls")):
        for f in sorted((pres / f"trutie-MEAS-{m}/02-extra").glob("*.txt"), key=numero):
            sal.append((f"g2_{q}_x{numero(f)}", f"g2_{q}", (0.36897 * leer(f) - 2.57698)[::2]))
    # Las primeras muestras del grupo 1 traen a veces un pico de arranque.
    return [(n, g, x[3:]) for n, g, x in sal]


def suave(x, m):
    return np.convolve(np.pad(x, (m // 2, m - 1 - m // 2), "edge"), np.ones(m) / m, "valid")


def primer_descenso(x):
    c = np.concatenate([[0], np.cumsum(x)])
    d = np.full(len(x), -1.0)
    t = np.arange(30, len(x) - 30)
    d[t] = (c[t] - c[t - 30]) / 30 - (c[t + 30] - c[t + 10]) / 20
    k = int(np.argmax(d >= 0.6 * d.max()))
    return k + int(np.argmax(d[k:k + 30]))


def inicios(gr):
    """Muestra en la que empieza cada rotura. En el grupo 2 se afina comparando
    con la forma media de la rotura de su caudal, porque el ruido la tapa."""
    k = {n: primer_descenso(x) for n, _, x in gr}
    a, b = 30, 110
    for q in ("g2_0.8Ls", "g2_0.5Ls", "g2_1.5Ls"):
        s = [(n, suave(x - x.mean(), 9)) for n, g, x in gr if g == q]
        for _ in range(8):
            t = np.median([y[k[n] - a:k[n] + b] for n, y in s if a <= k[n] <= len(y) - b], axis=0)
            t = t - t.mean()
            for n, y in s:
                k[n] = int(np.correlate(y, t, "valid").argmax()) + a
    k.update(CORREGIDOS)
    return k


def ventanas_ruptura(x, k):
    validas = [k - int(p * FS) for p in POSICIONES if 0 <= k - int(p * FS) <= len(x) - N]
    return validas or [0]             # rotura casi al empezar: la primera ventana


def ventanas_ruido(x, k):
    yield from range(k - MARGEN_ANTES - N, -1, -N)
    y = suave(x, 9)
    golpe = np.ptp(y[max(0, k - 20):k + FS])
    for i in range(k + ESPERA, len(x) - N + 1, N):
        # Con la valvula cerrada la oscilacion dura mas: se descarta mientras se note.
        if np.ptp(y[i:i + N]) < 0.4 * golpe or not cerrada(x, k):
            yield i


def cerrada(x, k):
    """True si antes de la rotura la senal es casi plana (sin caudal)."""
    return x[max(0, k - N):max(1, k - MARGEN_ANTES)].std() < 0.002


def main():
    origen = Path(sys.argv[1]) if len(sys.argv) > 1 else RAIZ / "DATA/signals/tesis"
    destino = Path(sys.argv[2]) if len(sys.argv) > 2 else RAIZ / "DATA"
    if not origen.is_dir():
        sys.exit(f"No encuentro {origen}")
    azar = np.random.default_rng(SEMILLA)
    gr = grabaciones(origen)
    k = inicios(gr)
    ruido_g2 = [(f"g2_ruido_{t}{numero(f):02d}", "g2_ruido", leer(f)[::2])
                for t, d in (("a", "TEST-4000-01-probar"), ("b", "TRAIN-4000-02-entrenar"))
                for f in sorted((origen / "All_signals/ruido/split/SCENFOLD-trutie-MEAS-01-caudal de la fuga 0.8"
                                 / d).glob("*.txt"), key=numero)]

    # Reparto por grabacion, estratificado por campana.
    lado = {}
    camp = {}
    for n, g, _ in gr + ruido_g2:
        camp.setdefault(g, []).append(n)
    for g, ns in sorted(camp.items()):
        ns = [ns[i] for i in azar.permutation(len(ns))]
        c = round(PRUEBA * len(ns))
        lado.update({n: "prueba" if i < c else "entrenamiento" for i, n in enumerate(ns)})

    filas = []                                    # (lado, clase, grabacion, campana, i, pos, datos)
    for n, g, x in gr:
        filas += [(lado[n], "ruptura", n, g, i, (k[n] - i) / FS, x[i:i + N]) for i in ventanas_ruptura(x, k[n])]
        filas += [(lado[n], "ruido", n, g, i, "", x[i:i + N]) for i in ventanas_ruido(x, k[n])]
    for n, g, x in ruido_g2:
        filas += [(lado[n], "ruido", n, g, i, "", x[i:i + N]) for i in range(0, len(x) - N + 1, N)]

    # Ruido largo: TEST-1..5 a prueba; de TRAIN-6, lo que falte para equilibrar.
    largo = {}
    for f in sorted((origen / "All_signals/ruido/split/SCENFOLD-Jaime_Test-FS400").rglob("*.txt")):
        x = leer(f)[::2]
        largo[f.parent.name] = [(i, x[i:i + N]) for i in range(0, len(x) - N + 1, N)]
    cuenta = lambda l, c: sum(f[0] == l and f[1] == c for f in filas)
    falta = cuenta("entrenamiento", "ruptura") - cuenta("entrenamiento", "ruido")
    t6 = largo.pop("TRAIN-6")
    assert 0 <= falta <= len(t6), falta
    for j in np.linspace(0, len(t6) - 1, falta).round().astype(int):
        filas.append(("entrenamiento", "ruido", "largo_6", "largo", t6[j][0], "", t6[j][1]))
    for nombre, w in largo.items():
        filas += [("prueba", "ruido", f"largo_{nombre[-1]}", "largo", i, "", v) for i, v in w]

    for l in ("entrenamiento", "prueba"):
        shutil.rmtree(destino / l, ignore_errors=True)
        for c in ("ruido", "ruptura"):
            (destino / l / c).mkdir(parents=True)
    with open(destino / "indice.csv", "w", newline="") as fi:
        w = csv.writer(fi)
        w.writerow(["conjunto", "clase", "fichero", "grabacion", "campana", "inicio_s", "rotura_en_s", "media"])
        for l, c, n, g, i, p, v in sorted(filas, key=lambda f: (f[0], f[1], f[2], f[4])):
            fich = f"{n}_{round(i / FS * 1000):07d}ms.txt"
            assert len(v) == N
            (destino / l / c / fich).write_text("".join(f"{a:.6f}\n" for a in v - v.mean()))
            w.writerow([l, c, fich, n, g, f"{i / FS:.3f}", p, f"{v.mean():.6f}"])
    for l in ("entrenamiento", "prueba"):
        for c in ("ruido", "ruptura"):
            s = [f for f in filas if f[0] == l and f[1] == c]
            por = {}
            for f in s:
                t = "largo" if f[3] == "largo" else f[3][:2]
                por[t] = por.get(t, 0) + 1
            print(f"{l:14s} {c:8s} {len(s):5d} ventanas de {len({f[2] for f in s}):4d} grabaciones  {por}")
    print("sin usar de TRAIN-6:", len(t6) - falta)


if __name__ == "__main__":
    main()
