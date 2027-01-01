/* Con 16 bits el filtro no es fiable: sus polos estan muy cerca del circulo
 * unidad. Estado en Q27 (entrada Q15 << EXTRA), b0 en Q29, a1 y a2 en Q28. */
#include "banda.h"

#define SECCIONES 2
#define EXTRA     12

typedef struct { int32_t b0, a1, a2; } biquad;      /* b1 = 0, b2 = -b0 */

static const biquad FILTRO[SECCIONES] = {
    { 7031000, -529506040, 261404456},
    {38726908, -518843480, 252218184}
};

int16_t banda_pico(const int16_t *x, uint16_t n)
{
    int32_t x1[SECCIONES], x2[SECCIONES], y1[SECCIONES] = {0}, y2[SECCIONES] = {0};
    int32_t max = 0;
    uint16_t i, k;

    /* Como si la primera muestra llevara ahi desde siempre: sin escalon inicial. */
    x1[0] = x2[0] = (int32_t)x[0] * (1L << EXTRA);
    x1[1] = x2[1] = 0;

    for (i = 0; i < n; i++) {
        int32_t v = (int32_t)x[i] * (1L << EXTRA);
        for (k = 0; k < SECCIONES; k++) {
            int64_t ac = ((int64_t)FILTRO[k].b0 * (v - x2[k])) >> 1;
            ac -= (int64_t)FILTRO[k].a1 * y1[k];
            ac -= (int64_t)FILTRO[k].a2 * y2[k];
            x2[k] = x1[k];
            x1[k] = v;
            v = (int32_t)(ac >> 28);
            y2[k] = y1[k];
            y1[k] = v;
        }
        if (v < 0) v = -v;
        if (v > max) max = v;
    }
    max = (max + (1L << (EXTRA - 1))) >> EXTRA;
    return max > INT16_MAX ? INT16_MAX : (int16_t)max;
}
