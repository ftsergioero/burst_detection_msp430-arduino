"""Pasa las grabaciones no vistas por las placas reales: el PC las manda al
Arduino 1 y escucha al MSP430. Guarda cada prueba en TESTS/resultados_placa.csv.

Uso: probar_placas.py <puerto Arduino 1> <puerto MSP430> [--ruido] [--max N]
Por ejemplo: make placas ARDUINO=/dev/ttyUSB0 MSP=/dev/ttyACM1
"""
import argparse
import csv
import os
import select
import sys
import termios
import time
import tty
from pathlib import Path

import numpy as np

import senales as s

SALIDA = Path(__file__).resolve().parent / "resultados_placa.csv"
BLOQUE, ADELANTO = 20, 100       # muestras por 'K' y muestras que se mandan por adelantado


class Puerto:
    def __init__(self, ruta):
        try:
            self.fd = os.open(ruta, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
            tty.setraw(self.fd)
        except (OSError, termios.error) as err:
            sys.exit(f"No se puede abrir {ruta}: {err}")
        a = termios.tcgetattr(self.fd)
        a[2] |= termios.CLOCAL | termios.CREAD
        a[4] = a[5] = termios.B115200
        termios.tcsetattr(self.fd, termios.TCSANOW, a)
        self.resto = b""

    def leer(self):
        try:
            return os.read(self.fd, 4096)
        except BlockingIOError:
            return b""

    def lineas(self):
        *completas, self.resto = (self.resto + self.leer()).split(b"\n")
        return [c.decode("ascii", "replace").strip() for c in completas]

    def escribir(self, datos):
        while datos:
            select.select([], [self.fd], [], 1)
            try:
                datos = datos[os.write(self.fd, datos):]
            except BlockingIOError:
                pass


def esperar_listo(arduino, segundos=5):
    inicio, preguntado = time.monotonic(), False
    while time.monotonic() < inicio + segundos:
        if set(arduino.leer()) & set(b"LK"):
            return
        # Lo normal es que se reinicie al abrir el puerto y mande 'L'; si no, se le pregunta.
        if not preguntado and time.monotonic() > inicio + 3:
            arduino.escribir(b"\x00\x80" * BLOQUE)
            preguntado = True
        time.sleep(0.05)
    sys.exit("El Arduino 1 no contesta: revisa el puerto y que tenga cargado el simulador")


def pasar(arduino, msp, senales):
    """Manda todas las senales seguidas, como un solo flujo: el Arduino pide datos a
    medida que los gasta y su cola nunca se llena. Por cada una devuelve (muestras
    en las que salta la alarma, analisis recibidos, duracion maxima en us)."""
    datos = np.concatenate([*senales, np.full(2 * ADELANTO, senales[-1][-1], "<u2")]).tobytes()
    limites = np.cumsum([len(x) for x in senales])
    enviadas, tocadas, base = ADELANTO, 0, 0
    arduino.escribir(datos[:2 * enviadas])
    ultimo = time.monotonic()
    for x, fin in zip(senales, limites):
        alarmas, analisis, maximo, rearmado = [], 0, 0, False
        while tocadas < fin:
            select.select([arduino.fd, msp.fd], [], [], 0.5)
            k = arduino.leer().count(b"K")
            if k:
                ultimo = time.monotonic()
                tocadas += k * BLOQUE
                arduino.escribir(datos[2 * enviadas:2 * (enviadas + k * BLOQUE)])
                enviadas += k * BLOQUE
            elif time.monotonic() - ultimo > 3:
                sys.exit("El Arduino 1 ha dejado de contestar")
            aqui = tocadas - base
            if not rearmado and aqui > 0.6 * s.PREVIA:      # olvida el salto entre grabaciones
                msp.escribir(b"r")
                rearmado = True
            for linea in msp.lineas():
                tipo, *v = linea.split(",")
                if tipo == "ventana" and len(v) == 2:
                    analisis, maximo = analisis + 1, max(maximo, int(v[1]))
                elif tipo == "rotura" and aqui > s.ASENTADA:
                    alarmas.append(aqui)
                elif tipo == "inicio":
                    print("  aviso: el MSP430 se ha reiniciado")
        base = fin
        yield alarmas, analisis, maximo


def main():
    a = argparse.ArgumentParser(description="Pruebas con las placas reales")
    a.add_argument("arduino")
    a.add_argument("msp")
    a.add_argument("--ruido", action="store_true", help="incluye el ruido largo (10 minutos mas)")
    a.add_argument("--max", type=int, help="numero de grabaciones, para una prueba corta")
    o = a.parse_args()
    todas = [(n, *v) for n, v in s.todas().items() if o.ruido or not n.startswith("largo")][:o.max]
    print(f"{len(todas)} grabaciones, unos {sum(len(x) for _, x, _ in todas) / s.d.FS / 60:.0f} minutos")
    arduino, msp = Puerto(o.arduino), Puerto(o.msp)
    esperar_listo(arduino)
    res = []
    with open(SALIDA, "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["grabacion", "rotura_s", "alarmas_s", "analisis", "duracion_max_us"])
        pruebas = pasar(arduino, msp, [x for _, x, _ in todas])
        for i, ((n, x, k), (al, analisis, maximo)) in enumerate(zip(todas, pruebas), 1):
            if not analisis:
                sys.exit("El MSP430 no manda analisis: revisa su puerto, la tierra comun y el cable a P3.0")
            res.append((n, k, al, len(x)))
            w.writerow([n, "" if k is None else k / s.d.FS, " ".join(f"{v / s.d.FS:.1f}" for v in al), analisis, maximo])
            f.flush()
            falsa = any(k is None or v <= k for v in al)
            bien = not falsa and (k is None or any(k < v <= k + 2 * s.d.FS for v in al))
            print(f"{i:3d}/{len(todas)} {n:20s} {'bien' if bien else 'FALSA ALARMA' if falsa else 'no detectada a tiempo'}")
    s.resumir(res)
    print(f"Detalle en {SALIDA.relative_to(s.d.RAIZ)}")


if __name__ == "__main__":
    main()
