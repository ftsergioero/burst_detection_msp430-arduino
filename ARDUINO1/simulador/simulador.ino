/* Simulador del sensor de presion (Arduino Uno).
 *
 * Recibe del PC la senal a 200 Hz y la saca como PWM de 15,6 kHz por D9, que va
 * al MSP430 por un divisor de 1k y 2k con un condensador (ver DOCUMENTATION/montaje.md).
 *
 * Serie a 115200 baudios. El PC manda cada muestra en 2 bytes (primero el bajo),
 * de 0 a 65535. El Arduino contesta 'L' al arrancar y 'K' cada 20 muestras
 * reproducidas, para que el PC mande otras 20. Si se queda sin datos, mantiene
 * el ultimo valor. */
#include "modulador.h"

const uint8_t PIN_SALIDA = 9;        // OC1A
const uint16_t FRECUENCIA_PWM = 15625;
const uint8_t FS = 200;
const uint8_t BLOQUE = 20;
const uint8_t COLA = 128;            // potencia de 2

volatile uint16_t cola[COLA];
volatile uint8_t entra, sale;        // posiciones en la cola
volatile uint8_t reproducidas;

ISR(TIMER1_OVF_vect)
{
    static uint16_t valor = 32768, fase;
    static uint8_t resto;

    OCR1A = modular(valor, &resto);
    fase += FS;
    if (fase < FRECUENCIA_PWM) return;
    fase -= FRECUENCIA_PWM;
    if (sale != entra) {
        valor = cola[sale];
        sale = (sale + 1) % COLA;
        reproducidas++;
    }
}

void setup()
{
    pinMode(PIN_SALIDA, OUTPUT);
    TCCR1A = _BV(COM1A1) | _BV(WGM11) | _BV(WGM10);   // PWM rapido de 10 bits
    TCCR1B = _BV(WGM12) | _BV(CS10);                  // 16 MHz / 1024 = 15625 Hz
    OCR1A = 512;
    TIMSK1 = _BV(TOIE1);
    Serial.begin(115200);
    Serial.write('L');
}

void loop()
{
    uint8_t siguiente = (entra + 1) % COLA;

    if (Serial.available() >= 2 && siguiente != sale) {
        uint8_t bajo = Serial.read();
        cola[entra] = bajo | (uint16_t)Serial.read() << 8;
        entra = siguiente;
    }

    noInterrupts();
    bool bloque = reproducidas >= BLOQUE;
    if (bloque) reproducidas -= BLOQUE;
    interrupts();
    if (bloque) Serial.write('K');
}
