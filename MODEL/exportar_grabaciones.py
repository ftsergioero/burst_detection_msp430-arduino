"""Guarda en el firmware grabaciones que el modelo no vio al entrenar, con la
puntuacion que debe dar cada analisis, para la autoprueba de la placa.

Uso: make grabaciones. Genera MSP430/detector/src/grabaciones.c, que no se sube a GitHub.
"""
import csv

import numpy as np

import detector as d
import detector_continuo as dc
import entrenar_final as f
import entrenar_svm as e

SALIDA = d.RAIZ / "MSP430/detector/src/grabaciones.c"
POR_GRUPO, LARGO_S = 12, 60       # roturas de cada grupo y segundos de ruido largo: lo que cabe en la FRAM


def no_vistas():
    """{nombre: (senal Q15, muestra de la rotura o None)} de las grabaciones de prueba."""
    with open(e.DATOS / "indice.csv", newline="") as fi:
        prueba = {r["grabacion"] for r in csv.DictReader(fi) if r["conjunto"] == "prueba"}
    return {n: v for n, v in sorted(f.grabaciones().items()) if n in prueba}


def elegir(gr):
    sal = []
    for g in ("g1", "g2"):
        rot = [n for n, (_, k) in gr.items() if n.startswith(g) and k is not None]
        sal += [rot[i] for i in np.linspace(0, len(rot) - 1, POR_GRUPO).round().astype(int)]
    sal += [n for n, (_, k) in gr.items() if n.startswith("g2") and k is None]
    return [(n, gr[n][0]) for n in sal] + [("largo_1", gr["largo_1"][0][:LARGO_S * d.FS])]


def lista(v):
    v = [str(int(x)) for x in v]
    return ",\n".join("    " + ", ".join(v[i:i + 16]) for i in range(0, len(v), 16))


def main():
    m = dc.Arboles.leer(f.SALIDA)
    partes, filas, total = [], [], 0
    for i, (n, x) in enumerate(elegir(no_vistas())):
        p = m.puntuar(dc.analizar(x)[1])
        partes.append(f"EN_FRAM2 static const int16_t X{i}[] = {{\n{lista(x)}\n}};\nEN_FRAM2 static const int32_t P{i}[] = {{\n{lista(p)}\n}};")
        filas.append(f'    {{"{n}", {len(x)}, X{i}, P{i}}}')
        total += 2 * len(x) + 4 * len(p)
    SALIDA.write_text("/* Generado por `make grabaciones`. No subir a GitHub (ver DATA/README.md). */\n#include \"grabaciones.h\"\n\n"
                      "#define EN_FRAM2 __attribute__((section(\".grabaciones\")))\n\n"
                      + "\n".join(partes) + "\n\nstatic const grabacion LISTA[] = {\n" + ",\n".join(filas)
                      + f"\n}};\n\nconst grabaciones_t grabaciones = {{{len(filas)}, LISTA}};\n")
    print(f"{len(filas)} grabaciones, {total / 1024:.0f} KB -> {SALIDA.relative_to(d.RAIZ)}")


if __name__ == "__main__":
    main()
