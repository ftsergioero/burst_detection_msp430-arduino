/* Reloj, LED, pulsadores y lineas hacia la valvula del LaunchPad MSP-EXP430FR5994. */
#ifndef PLACA_H
#define PLACA_H

#include <stdint.h>
#include <msp430.h>

#define LED_ROJO   BIT0   /* P1.0: rotura */
#define LED_VERDE  BIT1   /* P1.1: normal */

void placa_iniciar(void);

/* LED: combinacion de LED_ROJO y LED_VERDE. */
void placa_leds(uint8_t leds);

/* P4.2 (J4.32): 1 mientras haya una rotura sin rearmar. */
void placa_alarma(int activa);

/* P4.1 (J4.31): cambia cada 0,5 s mientras todo funciona. */
void placa_latido(void);

/* S1 (P5.6) o P4.3 (J4.33) a masa. */
int placa_rearme(void);

/* S2 (P5.5), mantenido al encender: autoprueba. */
int placa_autoprueba(void);

/* Arranca o refresca el vigilante: si pasa 1 s sin llamarla, el micro se reinicia. */
void placa_vigilante(void);

#endif
