# Plan

Objetivo: proyecto terminado y medido para el CV de la solicitud EU4M (plazo, 15 de enero de 2027; envío, el 13).

## Arquitectura

- **MSP430FR5994:** ADC12 + DMA, filtrado y diezmado con LEA hasta 200 Hz, y detector.
- **Arduino Uno 1:** simulador de presión por PWM.
- **Arduino Uno 2:** válvula en lazo cerrado, con 28BYJ-48 + ULN2003 y potenciómetro en el eje.
- **Interfaz:** LCD 16x2 I2C, LED RGB, zumbador y pulsador de rearme.
- **Plan B para la señal:** enviar las muestras por UART.

## Conexiones

- Uno → MSP430: divisor de 1 kΩ arriba y 2 kΩ abajo, con tierras comunes.
- Motor alimentado desde el MB-102, con 47 µF entre 5 V y GND.
- Muestrear el ADC a 190 ksps, no a 200: a 200 ksps el PWM de 31,37 kHz deja una oscilación lenta.
- Limitar el PWM al 10–90 %.
- Pendiente de definir: líneas de alarma y de "estoy vivo" entre el MSP430 y el Uno 2.

## Calendario

| Fechas | Tarea |
|---|---|
| 1–3 ene | Compilar el detector en CCS, simulador y recepción en el MSP430 |
| 4–6 ene | Ganancia, ventana deslizante y reentrenamiento |
| 7–9 ene | Válvula |
| 10–11 ene | Unas 50 pruebas |
| 12 ene | Esquema, fotos, resultados y vídeo |
| 13 ene | CV y envío |

En el CV solo va lo que funcione y esté medido, indicando que la presión es simulada.
