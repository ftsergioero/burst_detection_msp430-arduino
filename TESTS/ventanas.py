"""Escribe en stdout ventanas de 2 s en Q15 (400 enteros por linea) de DATA/signals."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "MODEL"))
import detector as d

for f in sorted((d.RAIZ / "DATA/signals").glob("g*.txt")):
    for _, w in d.ventanas(d.leer_senal(f), 100):
        print(*d.a_q15(w))
