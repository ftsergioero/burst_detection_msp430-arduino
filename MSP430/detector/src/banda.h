/* Pico de la senal entre 1 y 3 Hz (Butterworth de orden 2, enteros de 32 bits). */
#ifndef BANDA_H
#define BANDA_H

#include <stdint.h>

/* Mayor valor absoluto, en Q15, de la senal filtrada. x: n muestras a 200 Hz. */
int16_t banda_pico(const int16_t *x, uint16_t n);

#endif
