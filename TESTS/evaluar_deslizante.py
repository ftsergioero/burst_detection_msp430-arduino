"""Pasa el detector con ventana deslizante sobre grabaciones reales, como
funcionara en continuo. '#' = rotura, '.' = normal; un simbolo cada 0,25 s."""
import sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent.parent / "MODEL"))
import numpy as np
import detector as d

fs = sorted((d.RAIZ / "DATA/signals").glob("g*.txt"))
if not fs:
    sys.exit("No hay grabaciones en DATA/signals (ver DATA/README.md)")
for f in fs:
    W = [w for _, w in d.ventanas(d.leer_senal(f), 50)]
    for nombre, C in (("float", [d.caract_float(w) for w in W]),
                      ("Q15  ", [d.caract_q15(d.a_q15(w)) for w in W])):
        r = d.decision(np.array(C)) >= 0
        print(f"{f.stem:26s} {nombre} {''.join('#' if v else '.' for v in r)} {100 * r.mean():4.0f} %")
