# burst_detection_msp430-arduino

Válvula inteligente: un MSP430FR5994 detecta roturas en una tubería a partir de la presión y un Arduino cierra la válvula. Otro Arduino simula la señal de presión.

El detector parte de mi tesis: transformada wavelet (Coiflet 1) en Q15 con el acelerador LEA. El clasificador SVM se ha sustituido por gradient boosting con enteros, que analiza la señal de forma continua.

**Estado:** todo el código está escrito, compila y está probado en el PC. Falta montarlo y probarlo con las placas: [guía de montaje](DOCUMENTATION/montaje.md).

## Empezar

Hace falta [uv](https://docs.astral.sh/uv), que instala solo Python y las librerías la primera vez.

```bash
make interfaz
```

Abre <http://localhost:8765>: señal, características, entrenamiento en vivo y pruebas. Se cierra con Ctrl+C y guarda los entrenamientos en `MODEL/ejecuciones/`.

| Comando | Qué hace |
|---|---|
| `make interfaz` | Panel de entrenamiento |
| `make entrenar` | Entrena el modelo final y genera `arboles_modelo.h` para el firmware |
| `make comparar` | Compara los 10 tipos de modelo |
| `make probar` | Comprueba el firmware en el PC (requiere gcc) |
| `make grabaciones` | Guarda en el firmware grabaciones que el modelo no vio, para la autoprueba |
| `make placas` | Pasa las pruebas con las placas reales |
| `make localizacion` | Simula la localización con dos sensores |
| `make datos` | Vuelve a crear las ventanas de entrenamiento y prueba |

Todos usan las grabaciones de `DATA/`, que no están en GitHub (ver `DATA/README.md`). Para cambiar el puerto, copia `.env.example` como `.env`.

## Estructura

| Carpeta | Contenido |
|---|---|
| `MSP430/detector/` | Proyecto de Code Composer Studio: `src/` (código) y `dsplib/` (solo las funciones de TI que se usan) |
| `MSP430/original_tesis/` | Código de la tesis sin tocar, como referencia |
| `ARDUINO1/simulador/` | Simulador del sensor de presión |
| `ARDUINO2/valvula/` | Válvula, pantalla, zumbador y rearme |
| `MODEL/` | Entrenamiento, panel, detector en Python y material de la tesis |
| `DATA/` | Grabaciones y ventanas de presión (no se suben a GitHub) |
| `TESTS/` | Pruebas del firmware en el PC |
| `DOCUMENTATION/` | Parámetros, resultados, montaje, revisión del detector de la tesis y plan |

## Firmware

| Fichero de `src/` | Contenido |
|---|---|
| `main.c` | Programa principal: alarma, rearme y mensajes |
| `adquisicion.c`, `decimador.c` | Lectura del sensor a 20 kHz y reducción a 200 Hz |
| `detector.c` | Últimos 2 s de señal, análisis cada 0,5 s y confirmación |
| `ccw.c` | Wavelet y 30 características, con el LEA |
| `banda.c` | Pico de la banda de 1 a 3 Hz |
| `arboles.c`, `arboles_modelo.h` | Clasificador; el segundo lo genera `make entrenar` |
| `svm.c`, `svm_modelo.h` | SVM de la tesis, solo para comparar en el PC |
| `autoprueba.c`, `grabaciones.h` | Comprueba en la placa que calcula lo mismo que el PC |
| `placa.c`, `serie.c` | Reloj, LED, pulsadores y mensajes por USB |
| `config.h` | Valores del montaje |

En CCS: *Project → Import CCS Projects* y elegir `MSP430/detector`. LED verde, presión normal; LED rojo, rotura; apagados, sin sensor.

## Pruebas en el PC

`make probar` comprueba que el detector da lo mismo en C y en Python, que la wavelet da lo mismo que el código de la tesis, que se detectan las roturas con el montaje simulado (PWM, divisor y ADC) y que la válvula cierra y rearma bien. No prueba el LEA ni los periféricos: eso solo se ve en la placa.

## Licencias

`dsplib/` es de Texas Instruments (licencia BSD, en la cabecera de cada fichero).
