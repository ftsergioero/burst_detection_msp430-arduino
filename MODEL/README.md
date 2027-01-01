# Modelo

Los comandos están en el [README principal](../README.md).

## En uso

| Fichero | Contenido |
|---|---|
| `detector.py` | Detector en Python: coma flotante, emulación bit a bit del firmware y SVM |
| `preparar_datos.py` | Crea `DATA/entrenamiento` y `DATA/prueba` a partir de las grabaciones |
| `entrenar_svm.py` | Entrena la SVM con `DATA/entrenamiento`, la evalúa por grupo y la compara con la del firmware |
| `comparar_modelos.py` | Compara 10 tipos de modelo con scikit-learn y estima memoria y operaciones en el MSP430 |
| `detector_continuo.py` | Detector del firmware con enteros, bit a bit: ventanas solapadas, características y árboles |
| `entrenar_final.py` | Entrena el modelo del firmware, lo mide en continuo y genera `arboles_modelo.h` |
| `interfaz.py`, `interfaz.html` | Página local: señal, características, entrenamiento en vivo y pruebas |
| `exportar_grabaciones.py` | Guarda en el firmware grabaciones que el modelo no vio |
| `simular_localizacion.py` | Simula la localización con dos sensores y correlación cruzada |
| `requirements.txt` | Versiones de las librerías |

Orden: `preparar_datos.py` → `comparar_modelos.py` o `interfaz.py` (explorar) → `entrenar_final.py` (firmware).

## De la tesis

| Fichero | Contenido |
|---|---|
| `entrenamiento_svm_rna.ipynb` | Entrenamiento de la SVM usada y de una red neuronal (Colab) |
| `entrenamiento_regresion_logistica.ipynb` | Entrenamiento de la regresión logística |
| `caracteristicas_205ruido_205rotura.csv` | 410 filas: clase (1 = rotura) y 30 características. No tiene cabecera |
| `ccw_referencia_pc.c` | Extracción de características en C para PC |
| `preprocesado_matlab/` | Recorte, submuestreo, media cero y creación del CSV |

Orden del preprocesado: `pica_Dinamico.m` o `seconds_Signal2s.m` (ventanas de 2 s) → `submuestrear.m` (400 a 200 Hz, si hace falta) → `normalizar_senales_media0.m` → características en C → `leetxxGeneraCSV.m`.

El cuaderno lee el CSV con `pd.read_csv` sin `header=None`, así que pierde la primera fila: entrena con 409 señales, no con 410.
