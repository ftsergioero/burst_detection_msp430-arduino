/* PWM de 10 bits con los 6 bits restantes repartidos en el tiempo: la media tiene
 * 16 bits. Hace falta porque el ruido de la senal es menor que un escalon del PWM.
 * Sin Arduino.h, para poder probarlo en el PC. */
#ifndef MODULADOR_H
#define MODULADOR_H

#include <stdint.h>

/* Siguiente valor del PWM (0 a 1023) para una salida de 0 a 65535. */
static inline uint16_t modular(uint16_t valor, uint8_t *resto)
{
    uint8_t r = *resto + (valor & 63);
    uint16_t pwm = (valor >> 6) + (r >> 6);

    *resto = r & 63;
    return pwm > 1023 ? 1023 : pwm;
}

#endif
