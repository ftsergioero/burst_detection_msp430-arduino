#include "arboles.h"
#include "arboles_modelo.h"

int32_t arboles_puntuar(const int32_t caract[ARBOLES_NUM_CARACT])
{
    int32_t suma = ARBOLES_BASE;
    uint16_t i;

    for (i = 0; i < ARBOLES_NUM; i++) {
        const uint8_t *c = ARBOLES_CARACT[i];
        const int32_t *corte = ARBOLES_CORTE[i];
        uint16_t lado = caract[c[0]] > corte[0];
        uint16_t nodo = 1 + lado;
        suma += ARBOLES_HOJA[i][2 * lado + (caract[c[nodo]] > corte[nodo])];
    }
    return suma;
}

int arboles_es_rotura(int32_t puntuacion)
{
    return puntuacion > ARBOLES_UMBRAL;
}
