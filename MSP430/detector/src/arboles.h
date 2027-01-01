/* Clasificador gradient boosting: arboles de profundidad 2 con enteros. */
#ifndef ARBOLES_H
#define ARBOLES_H

#include <stdint.h>

#define ARBOLES_NUM_CARACT 32

/* Puntuacion de la ventana: cuanto mayor, mas seguro que es una rotura. */
int32_t arboles_puntuar(const int32_t caract[ARBOLES_NUM_CARACT]);

/* 1 si la puntuacion supera la confianza minima del modelo. */
int arboles_es_rotura(int32_t puntuacion);

#endif
