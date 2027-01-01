/* Media ponderada que baja de 20 kHz a 200 Hz (CIC de orden 2). Elimina el PWM
 * del simulador y el ruido por encima de la banda util. */
#ifndef DECIMADOR_H
#define DECIMADOR_H

#include <stdint.h>

#define DECIMADOR_N 100

typedef struct {
    uint32_t suma1, suma2;      /* integradores: se desbordan a proposito */
    uint32_t antes1, antes2;    /* valores anteriores de los restadores */
} decimador;

/* Anade una lectura del ADC. Se llama 20000 veces por segundo. */
static inline void decimador_meter(decimador *d, uint16_t codigo)
{
    d->suma1 += codigo;
    d->suma2 += d->suma1;
}

/* Cada DECIMADOR_N lecturas: media de los codigos x DECIMADOR_N^2. */
uint32_t decimador_sacar(decimador *d);

/* Esa media en la escala del modelo, Q15 con el cero en 0,5. */
int16_t decimador_a_muestra(uint32_t media);

/* 1 si la media esta dentro de los limites de un sensor conectado. */
int decimador_hay_sensor(uint32_t media);

#endif
