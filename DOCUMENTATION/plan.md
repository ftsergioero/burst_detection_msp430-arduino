# Plan

Objetivo: proyecto terminado y medido para el CV de la solicitud EU4M (plazo, 15 de enero de 2027; envío, el 13).

## Arquitectura

- **MSP430FR5994:** ADC12 a 20 kHz, reducción a 200 Hz y detector, con la wavelet en el LEA.
- **Arduino Uno 1:** simulador de presión por PWM; recibe las grabaciones del PC.
- **Arduino Uno 2:** válvula en lazo cerrado, con 28BYJ-48 + ULN2003 y potenciómetro en el eje.
- **Interfaz (en el Uno 2):** LCD 16x2 I2C, LED RGB, zumbador y pulsador de rearme.
- **Plan B para la señal:** enviar las muestras por UART.

## Conexiones

Ver [montaje.md](montaje.md).

## Detector

- **Modelo:** gradient boosting, 100 árboles de profundidad 2, con wavelet, desviación estándar y pico de 1–3 Hz. Sustituye a la SVM.
- **Ventanas solapadas:** búfer circular con las últimas 400 muestras (2 s), que se analiza cada 100 muestras nuevas (0,5 s). Cada instante pasa por 4 ventanas, así que una rotura entre dos ventanas no se pierde.
- **Por decidir en el PC:** cuántas ventanas seguidas confirman una rotura y si hay que reentrenar con la rotura en posiciones aleatorias.

## Localización (ampliación)

Dos sensores, uno en cada extremo de la tubería. Al detectar una rotura, la correlación cruzada da el retardo entre las dos señales:

`distancia al sensor A = (L − v · retardo) / 2`, con retardo = llegada a B − llegada a A.

- **Simulación en el PC**, con L = 65,2 m y v = 300 m/s supuesta: error mediano de 0,3 m en el grupo 1 y 0,8 m en el grupo 2; más del 90 % queda a menos de 3 m. No incluye reflexiones ni cambios de forma de la onda.
- **Resolución:** una muestra a 200 Hz son 0,75 m. El retardo máximo es de 217 ms (43 muestras).
- **El ruido de las dos señales debe ser distinto.** Si se copia la misma grabación en ambas, el error sale casi nulo y es engañoso.
- **Estado:** aplazada. Se hará si sobra tiempo cuando funcione el plan inicial. El Arduino 1 generaría las dos señales, para no tener que sincronizar dos relojes.

## Lo que queda

Las conexiones y los pasos, en [montaje.md](montaje.md).

- [ ] Guardar el trabajo en Git (ramas y PR)
- [ ] Cargar el MSP430 y pasar la autoprueba
- [ ] Apuntar el tiempo real de cada análisis
- [ ] Montar el simulador (Arduino 1) y pasar las 54 grabaciones
- [ ] Montar y calibrar la válvula (Arduino 2)
- [ ] Unir MSP430 y válvula, y unas 50 pruebas completas
- [ ] Esquema, fotos, resultados y vídeo
- [ ] CV y envío (13 de enero)
- [ ] Si sobra tiempo: localización

## Calendario

| Fechas | Tarea |
|---|---|
| 31 dic | Hecho: todo el código, probado en el PC |
| 2 ene | Cargar el MSP430, autoprueba y medir el tiempo |
| 3–4 ene | Montar el simulador y pasar las pruebas |
| 5–7 ene | Montar y calibrar la válvula |
| 8–9 ene | Pruebas completas. Si sobra tiempo, localización |
| 10 ene | Esquema, fotos, resultados y vídeo |
| 11–12 ene | Margen |
| 13 ene | CV y envío |

En el CV solo va lo que funcione y esté medido, indicando que la presión es simulada y, si se incluye, que la localización también.
