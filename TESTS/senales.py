"""Senales de las grabaciones que el modelo no vio, listas para el simulador."""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "MODEL"))
import numpy as np
import detector as d
import detector_continuo as dc
import exportar_grabaciones as ex

PREVIA = 5 * d.FS                 # ruido antes de la grabacion, para que el detector se asiente
ASENTADA = int(0.7 * PREVIA)     # hasta aqui no cuentan las alarmas: es el salto inicial
MIN, MAX = 0.10, 0.90             # limites del PWM
LARGO = 120 * d.FS                # del ruido largo solo se usa este trozo


def preparar(x, k):
    """(valores de 0 a 65535, muestra de la rotura o None). Delante se pone el propio
    ruido previo a la rotura, de ida y vuelta para que no haya saltos."""
    x = x[:LARGO] / 32768
    ruido = x[:len(x) if k is None else max(k - 10, 2)]
    ida_y_vuelta = np.concatenate([ruido, ruido[::-1]])
    previa = np.tile(ida_y_vuelta, PREVIA // len(ida_y_vuelta) + 1)[-PREVIA:]
    y = np.concatenate([previa, x]) - np.median(ruido) + 0.5
    return np.round(np.clip(y, MIN, MAX) * 65535).astype("<u2"), None if k is None else k + PREVIA


def todas():
    return {n: preparar(x, k) for n, (x, k) in ex.no_vistas().items()}


def resumir(res):
    """res: [(nombre, muestra de la rotura o None, muestras en las que salta la alarma, duracion)]"""
    for g in ("g1", "g2", "largo"):
        f = [r for r in res if r[0].startswith(g)]
        rot = [(k, [a for a in al if k < a <= k + 2 * d.FS]) for _, k, al, _ in f if k is not None]
        ret = [(a[0] - k) / d.FS for k, a in rot if a]
        falsas = sum(sum(a <= k if k is not None else True for a in al) for _, k, al, _ in f)
        seg = sum((n if k is None else k) - ASENTADA for _, k, _, n in f) / d.FS
        t = f"{len(ret)}/{len(rot)} roturas, retraso mediano {np.median(ret):.2f} s, " if ret else ""
        print(f"  {g:6s} {t}{falsas} falsas alarmas en {seg / 60:.1f} min")
