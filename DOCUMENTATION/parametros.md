# Parámetros del detector

| Parámetro | Valor |
|---|---|
| Frecuencia de muestreo | 200 Hz |
| Ventana | 400 muestras (2 s), con la media restada |
| Wavelet | Coiflet 1, 6 coeficientes |
| Características | 30 valores de \|detalle 4 × detalle 5 interpolado\| |
| Clasificador | SVM RBF, C = 10, gamma = 1, 152 vectores de soporte |
| Decisión | `>= 0` es rotura |
| Tiempo de cálculo (tesis) | 21,1 ms: 7,9 de wavelet y 13,2 de SVM |
| Memoria (tesis) | 27,48 KB de FRAM y 3,47 KB de SRAM |

## Para el simulador

Valores en la escala del modelo, donde 1,0 es el fondo de escala Q15.

| Señal | Desviación típica en 2 s |
|---|---|
| Ruido con el que el modelo funciona | 0,004 aprox. |
| Ruido del grupo 2 (el modelo lo toma por rotura) | 0,026 aprox. |

La rotura es una caída brusca de menos de medio segundo seguida de un rebote y una oscilación que se apaga.

La señal es muy pequeña: un escalón de PWM de 8 bits a fondo de escala vale 0,0039, casi lo mismo que el ruido. Hay que amplificarla en el simulador y dividir las características por la ganancia al cuadrado (ver `revision.md`).
