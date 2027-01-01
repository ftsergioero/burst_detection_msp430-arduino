#include "decimador.h"
#include "config.h"

#define FONDO_ADC ((uint32_t)4096 * DECIMADOR_N * DECIMADOR_N)

/* (media / FONDO_ADC) * (REFERENCIA / FONDO) * 32768, con 24 bits de fraccion. */
#define ESCALA ((int32_t)(((int64_t)REFERENCIA_MV << 39) / ((int64_t)FONDO_MV * FONDO_ADC)))

uint32_t decimador_sacar(decimador *d)
{
    uint32_t dif = d->suma2 - d->antes1;
    uint32_t media = dif - d->antes2;

    d->antes1 = d->suma2;
    d->antes2 = dif;
    return media;
}

int16_t decimador_a_muestra(uint32_t media)
{
    int32_t x = (int32_t)(((int64_t)media * ESCALA + (1L << 23)) >> 24) - 16384;

    return x > INT16_MAX ? INT16_MAX : (int16_t)x;
}

int decimador_hay_sensor(uint32_t media)
{
    return media > FONDO_ADC / 100 * SENSOR_MIN_PCT && media < FONDO_ADC / 100 * SENSOR_MAX_PCT;
}
