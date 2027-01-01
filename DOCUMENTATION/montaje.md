# Montaje y puesta en marcha

Pines del LaunchPad comprobados en su guía (SLAU678C, figura 2-10 y esquemas). Todavía no se ha montado.

## Material

- LaunchPad MSP-EXP430FR5994 y 2 Arduino Uno, con sus cables USB.
- Resistencias: 1 de 1 kΩ, 1 de 2 kΩ (o dos de 1 kΩ en serie) y 3 de 220 Ω para el LED.
- Motor 28BYJ-48 con placa ULN2003, potenciómetro (10 kΩ) unido al eje y fuente MB-102.
- Pantalla LCD 16x2 I2C, LED RGB de cátodo común, zumbador activo y pulsador.
- Condensador de 47 µF para la alimentación del motor.
- Opcional: condensador de 100 nF a 1 µF para la señal. **No uses ahí el de 47 µF:** deformaría la señal de la rotura.

## Antes de conectar

- Conecta los cables con todo apagado.
- **Carga antes los programas de los dos Arduinos**, por si llevan otro que ponga un pin a 5 V.
- **El MSP430 no aguanta 5 V.** Ninguna salida de Arduino va directa a sus pines, salvo D4 del Arduino 2, que solo se pone a masa.

## Paso 1. Masas

Lleva a la misma línea azul (−) de la protoboard:

1. GND del LaunchPad (J3.22, segundo pin de J3).
2. GND del Arduino 1.
3. GND del Arduino 2.
4. GND de la fuente MB-102.

Une solo las masas. **No unas los 5 V** de los Arduinos, la MB-102 y el LaunchPad entre sí.

## Paso 2. Arduino 1 → MSP430 (señal de presión)

```
Arduino 1 D9 ──[1 kΩ]──┬── P3.0 del LaunchPad (J3.23)
                       └──[2 kΩ]── GND
```

1. Resistencia de 1 kΩ: de D9 a una fila libre de la protoboard.
2. Resistencia de 2 kΩ: de esa misma fila a GND.
3. Con el simulador cargado y el Arduino encendido, mide esa fila con el multímetro: unos 1,7 V, y nunca más de 3,3 V.
4. Apaga y lleva un cable de esa fila a P3.0 (J3.23, tercer pin de J3).

Si tienes el condensador opcional, va de esa fila a GND. En la simulación funciona igual sin él.

## Paso 3. Arduino 2 → motor

1. IN1, IN2, IN3 e IN4 del ULN2003 a D8, D9, D10 y D11.
2. Conector del motor a la placa ULN2003.
3. Jumper de la MB-102 en 5 V. Sus 5 V y su GND, a + y − del ULN2003. El motor no se alimenta del Arduino.
4. Condensador de 47 µF entre + y − del ULN2003. **Tiene polaridad:** la pata marcada con la franja va a −.

## Paso 4. Arduino 2 → potenciómetro

1. Un extremo a 5 V del Arduino 2 y el otro a GND.
2. Cursor (pata central) a A0.

No lo unas al eje del motor hasta haber calibrado.

## Paso 5. Arduino 2 → pantalla, LED, zumbador y pulsador

| Componente | Conexión |
|---|---|
| Pantalla VCC, GND | 5 V y GND del Arduino 2 |
| Pantalla SDA, SCL | A4, A5 |
| LED rojo, verde, azul | D7, D12, D13, cada uno con su resistencia de 220 Ω |
| LED pata común (la más larga) | GND |
| Zumbador + y − | D6 y GND |
| Pulsador | D5 y GND |

## Paso 6. MSP430 → Arduino 2

Al final, cuando cada parte funcione por separado.

| LaunchPad | Arduino 2 | Para qué |
|---|---|---|
| P4.1 (J4.31, último pin de J4) | A2 | Latido: cambia cada 0,5 s si todo va bien |
| P4.2 (J4.32, penúltimo) | A1 | Alarma: 3,3 V mientras hay una rotura sin rearmar |
| P4.3 (J4.33, antepenúltimo) | D4 | Rearme |

## Puesta en marcha

Haz los pasos en orden; cada uno comprueba una parte.

1. **MSP430 solo.** Ejecuta `make grabaciones`. En CCS, *Project → Import CCS Projects*, elige `MSP430/detector`, compila y carga.
2. **Autoprueba.** Mantén pulsado S2 y pulsa RESET. Tarda 1 o 2 minutos (estimado), con los dos LED encendidos. Al acabar, verde: la placa calcula lo mismo que el PC en 33 grabaciones que el modelo no vio. Rojo: algo no coincide. S1 para continuar.
3. **Simulador.** Carga `ARDUINO1/simulador` en el Arduino 1 y haz los pasos 1 y 2 de las conexiones. El LED verde del LaunchPad debe encenderse a los 2 o 3 segundos.
4. **Pruebas.** Con los dos conectados por USB:

   ```bash
   make placas ARDUINO=/dev/ttyUSB0 MSP=/dev/ttyACM1
   ```

   Pasa 54 grabaciones en unos 15 minutos y guarda el resultado en `TESTS/resultados_placa.csv`. Con `OPCIONES="--max 3"` es una prueba corta. El LaunchPad crea dos puertos `ttyACM`; el de los mensajes suele ser el segundo.
5. **Válvula**, con los pasos 3 a 5 de las conexiones. Instala la biblioteca *LiquidCrystal I2C* (Frank de Brabander) y carga `ARDUINO2/valvula`. Antes de unir el potenciómetro al motor, calibra: abre el monitor serie a 115200, gira el eje a mano y apunta la lectura con la válvula abierta y cerrada. Ponlas en `config.h`.
6. **Paso 6 de las conexiones** y prueba completa.

Si el motor se aleja de la posición pedida, cambia `SENTIDO` a `-1` en `config.h`. Si la pantalla no muestra nada, prueba la dirección `0x3F`.

## Mensajes del MSP430

Por el USB del LaunchPad, a 115200 baudios.

| Mensaje | Significado |
|---|---|
| `inicio` | Ha arrancado |
| `sensor,1` / `sensor,0` | Sensor conectado / desconectado |
| `ventana,puntuación,µs` | Un análisis y lo que ha tardado |
| `rotura,puntuación` | Rotura confirmada |
| `rearme` | Alarma retirada |
| `prueba,nombre,análisis,distintos,alarma` | Una grabación de la autoprueba |
| `autoprueba,n` | Análisis distintos en total; `-1` si faltan las grabaciones |

Si recibe una `r`, rearma.

## Qué hace cada parte si algo falla

- **Se suelta el cable del sensor:** el MSP430 deja de analizar y de latir; la válvula muestra «Sin señal» y no se mueve.
- **Se cuelga el MSP430:** se reinicia solo en 1 segundo.
- **Se atasca la válvula:** el motor para a los 6 segundos y avisa. Se reintenta con el pulsador.
- **Se va la luz con la válvula cerrada:** al volver sigue cerrada hasta que se pulse el rearme.
