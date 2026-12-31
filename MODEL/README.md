# Modelo

| Fichero | Contenido |
|---|---|
| `detector.py` | Detector en Python: coma flotante, emulación bit a bit del firmware y SVM |
| `entrenamiento_svm_rna.ipynb` | Entrenamiento de la SVM usada y de una red neuronal (Colab) |
| `entrenamiento_regresion_logistica.ipynb` | Entrenamiento de la regresión logística |
| `caracteristicas_205ruido_205rotura.csv` | 410 filas: clase (1 = rotura) y 30 características. No tiene cabecera |
| `ccw_referencia_pc.c` | Extracción de características en C para PC |
| `preprocesado_matlab/` | Recorte, submuestreo, media cero y creación del CSV |

Orden del preprocesado: `pica_Dinamico.m` o `seconds_Signal2s.m` (ventanas de 2 s) → `submuestrear.m` (400 a 200 Hz, si hace falta) → `normalizar_senales_media0.m` → características en C → `leetxxGeneraCSV.m`.

El cuaderno lee el CSV con `pd.read_csv` sin `header=None`, así que pierde la primera fila: entrena con 409 señales, no con 410.
