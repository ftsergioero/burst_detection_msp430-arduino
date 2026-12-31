# Revisión del detector de la tesis

Hecha el 31-12-2026 emulando el firmware en el PC. No se ha compilado con el compilador de TI ni probado en la placa.

## 0. Resultado de la tesis

El 62 de 62 de la tesis se reproduce: con el mismo CSV, la misma división y el mismo modelo salen 0 falsos positivos y 0 falsos negativos en coma flotante. En las 347 señales de entrenamiento hay 1 falso positivo y 22 roturas no detectadas.

El preprocesado de la tesis es: submuestreo de 400 a 200 Hz (solo grupo 2), ventana de 2 s y resta de la media. Las pruebas de esta revisión aplican lo mismo.

## 1. Falsas alarmas con el ruido del grupo 2

Las cuatro grabaciones de ruido del grupo 2 (caudal de 2 m/s) dan rotura en el 100 % de las ventanas, también en coma flotante. No es un fallo del firmware.

- **Causa:** las 205 señales de la clase "ruido" son más silenciosas que cualquiera de las ventanas probadas del grupo 2. La suma de características llega como máximo a 0,0047 en esa clase y empieza en 0,0073 en el ruido del grupo 2. Las roturas de entrenamiento sí incluyen el grupo 2.
- **Agravante:** con gamma = 1, cualquier señal alejada de los vectores de soporte recibe el término independiente (+0,97), es decir, "rotura".
- **Consecuencia:** un cambio de consumo normal puede cerrar la válvula.
- **Solución:** reentrenar con ruido del grupo 2 y con consumos, separando entrenamiento y prueba por grabación.

Con el ruido silencioso funciona: 0 falsas alarmas en 750 ventanas (25 min) en coma flotante.

## 2. Pérdida de precisión en Q15

La señal ocupa muy poco del rango Q15 y las características se quedan en unas pocas unidades. En esos mismos 25 min, la versión Q15 da un 20,9 % de falsas alarmas **en la emulación, sin confirmar en la placa**. Hay una discrepancia sin explicar: una ventana del conjunto de prueba (`g1_rotura_n2_cerrada_2`, de 2 a 4 s) da falsa alarma en la emulación, y en la tabla 3.3 de la tesis la placa no tuvo ninguna.

**Solución:** multiplicar la ventana por una ganancia G y dividir las características por G².

| Ganancia | Falsas alarmas, 25 min de ruido | Desacuerdo con coma flotante, grupo 1 |
|---|---|---|
| 1 (actual) | 20,9 % | 20,0 % |
| 2 | 0 % | 4,6 % |
| 4 | 0 % | 2,7 % |
| 8 | 0 % | 3,0 % |
| 16 | 0 % | 5,5 % (satura) |

Conviene usar 4. Aún no está aplicada en `ccw.c`, que da el mismo resultado que el original.

## 3. Errores de memoria en `modular.c`

Corregidos en `MSP430/detector/src/`:

- `process_detail_levels()` usa `fillParams.value` sin inicializar y rellena la entrada con un valor cualquiera. En el PC cambió 66 de 282 decisiones. En la placa depende de lo que haya en la pila.
- `interpolar_senal_q15_opt()` reserva memoria con `malloc` y no la libera. Con 160 bytes de heap falla a las pocas ventanas si se ejecuta en bucle.
- `ccw` y `d5int` tienen 29 elementos, pero se procesan 30.
- El FIR lee 48 muestras más allá del final de `input`.

Con `fillParams.value = 0` en el original, ambas versiones dan características idénticas en 282 ventanas (`make` en `TESTS/`).

La pila pasa de 160 a 512 bytes, porque el SVM ya usa 120 en una sola variable.

## 4. Latencia

La ventana dura 2 s, pero se puede evaluar cada menos tiempo solapando ventanas: el cálculo tarda 21 ms. El tiempo de detección hay que medirlo.
