/* Reloj y LED del LaunchPad MSP-EXP430FR5994. */
#ifndef PLACA_H
#define PLACA_H

#include <msp430.h>

#define LED_ROJO  BIT0   /* P1.0: rotura */
#define LED_VERDE BIT1   /* P1.1: normal */

void placa_iniciar(void);

#endif
