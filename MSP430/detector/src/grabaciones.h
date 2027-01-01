/* Grabaciones reales que el modelo no vio al entrenar. grabaciones.c lo genera
 * `make grabaciones` y no se sube a GitHub; sin el, la autoprueba no hace nada. */
#ifndef GRABACIONES_H
#define GRABACIONES_H

#include <stdint.h>

typedef struct {
    const char *nombre;
    uint16_t n;                 /* muestras */
    const int16_t *muestras;
    const int32_t *puntos;      /* puntuacion de cada analisis, calculada en el PC */
} grabacion;

typedef struct {
    uint16_t num;
    const grabacion *lista;
} grabaciones_t;

extern const grabaciones_t grabaciones __attribute__((weak));

#endif
