/* Pines y calibracion de la valvula. */
#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>

/* Calibracion: lectura del potenciometro (0 a 1023) en cada extremo. Se ve por
 * el puerto serie al mover el eje a mano. */
const int POS_ABIERTA = 682;
const int POS_CERRADA = 341;
/* Cambiar a -1 si el motor se aleja de la posicion pedida. */
const int SENTIDO = 1;

const uint8_t PIN_POSICION = A0;
const uint8_t PIN_ALARMA = A1;        /* MSP430 P4.2: se lee en analogico porque son 3,3 V */
const uint8_t PIN_LATIDO = A2;        /* MSP430 P4.1 */
const uint8_t PIN_REARME = 4;         /* MSP430 P4.3: solo a masa o suelto, nunca 5 V */
const uint8_t PIN_BOTON = 5;          /* a masa */
const uint8_t PIN_ZUMBADOR = 6;       /* activo */
const uint8_t PIN_ROJO = 7, PIN_VERDE = 12, PIN_AZUL = 13;     /* LED de catodo comun */
const uint8_t PIN_MOTOR[4] = {8, 9, 10, 11};                   /* IN1 a IN4 del ULN2003 */
const uint8_t LCD_DIRECCION = 0x27;   /* algunos modulos usan 0x3F */

#endif
