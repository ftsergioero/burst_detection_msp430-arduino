/* Detector continuo: cada 0,5 s analiza los ultimos 2 s de presion. */
#ifndef DETECTOR_H
#define DETECTOR_H

#include <stdint.h>

#define DETECTOR_VENTANA  400   /* 2 s a 200 Hz */
#define DETECTOR_SALTO    100   /* 0,5 s */
#define DETECTOR_SEGUIDAS 2     /* ventanas seguidas que confirman la rotura */

void detector_iniciar(void);

/* Guarda una muestra Q15, a 200 Hz. Se puede llamar desde una interrupcion.
 * Devuelve 1 cuando toca llamar a detector_analizar(). */
int detector_muestra(int16_t x);

/* Empieza a contar de nuevo las ventanas seguidas. */
void detector_olvidar(void);

/* Analiza los ultimos 2 s. Devuelve 1 si hay rotura confirmada. */
int detector_analizar(void);

/* Puntuacion del ultimo analisis. */
int32_t detector_ultima(void);

/* Puntuacion de una ventana suelta de DETECTOR_VENTANA muestras; la modifica. */
int32_t detector_puntuar(int16_t *ventana);

#endif
