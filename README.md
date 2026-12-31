# burst_detection_msp430-arduino

Válvula inteligente: un MSP430FR5994 detecta roturas en una tubería a partir de la presión y un Arduino cierra la válvula. Otro Arduino simula la señal de presión.

El detector viene de mi tesis: transformada wavelet (Coiflet 1) en Q15 con el acelerador LEA, y un clasificador SVM.

**Estado:** detector de la tesis portado y comprobado en el PC. Falta compilarlo en CCS, la adquisición, el simulador y la válvula.

## Estructura

| Carpeta | Contenido |
|---|---|
| `MSP430/detector/` | Proyecto de Code Composer Studio: `src/` (código) y `dsplib/` (solo las funciones de TI que se usan) |
| `MSP430/original_tesis/` | Código de la tesis sin tocar, como referencia |
| `ARDUINO1/` | Simulador de presión (pendiente) |
| `MODEL/` | Entrenamiento, características, preprocesado en MATLAB y `detector.py` (el detector en Python) |
| `DATA/` | Grabaciones de presión para las pruebas (no se suben a GitHub) |
| `TESTS/` | Comparación del firmware original con el nuevo y evaluación con ventana deslizante |
| `DOCUMENTATION/` | Parámetros, revisión del detector y plan |

## Firmware

En CCS: *Project → Import CCS Projects* y elegir `MSP430/detector`. Con `SENAL` en `main.c` se elige la ventana de prueba: LED rojo, rotura; LED verde, normal.

## Pruebas en el PC

```bash
cd TESTS
make           # el firmware nuevo da lo mismo que el original
make evaluar   # detector sobre grabaciones reales
```

Requiere gcc, make y Python 3 con numpy.

## Licencias

`dsplib/` es de Texas Instruments (licencia BSD, en la cabecera de cada fichero).
