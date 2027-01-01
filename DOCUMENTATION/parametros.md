# Parámetros del detector

| Parámetro | Valor |
|---|---|
| Frecuencia de muestreo | 200 Hz |
| Ventana | 400 muestras (2 s), con la media restada |
| Wavelet | Coiflet 1, 6 coeficientes |
| Características | 30 valores de \|detalle 4 × detalle 5 interpolado\| |
| Otras características | Desviación típica × 16 y pico de la banda de 1 a 3 Hz (Butterworth, 32 bits) |
| Clasificador | Gradient boosting: 100 árboles de profundidad 2, con enteros |
| Análisis | Cada 0,5 s, los últimos 2 s |
| Decisión | 2 ventanas seguidas con más del 80 % de confianza |
| Memoria | 9,6 KB de FRAM con el compilador de TI, sin la adquisición |
| Tiempo de cálculo | Sin medir en la placa |

## Resultados del detector continuo en el PC

| Grabaciones de prueba | Roturas | Falsas alarmas |
|---|---|---|
| Grupo 1 | 22/24 | 0 en 0,9 min |
| Grupo 2 | 19/22 | 0 en 2,4 min |
| Ruido largo | – | 0 en 105,1 min |

Retraso mediano: 0,9 s. Del ruido fuerte (grupo 2) hay muy pocos minutos: en validación cruzada hubo 1 falsa alarma en 9,5 min.

## Detector de la tesis

SVM RBF, C = 10, gamma = 1, 152 vectores de soporte; `>= 0` es rotura. 21,1 ms (7,9 de wavelet y 13,2 de SVM), 27,48 KB de FRAM y 3,47 KB de SRAM.

## Para el simulador

Valores en la escala del modelo, donde 1,0 es el fondo de escala Q15.

| Señal | Desviación típica en 2 s |
|---|---|
| Ruido con el que el modelo funciona | 0,004 aprox. |
| Ruido del grupo 2 (el modelo lo toma por rotura) | 0,026 aprox. |

La rotura es una caída brusca de menos de medio segundo seguida de un rebote y una oscilación que se apaga.

La señal es muy pequeña: un escalón de PWM de 8 bits a fondo de escala vale 0,0039, casi lo mismo que el ruido. Hay que amplificarla en el simulador y dividir las características por la ganancia al cuadrado (ver `revision.md`).
