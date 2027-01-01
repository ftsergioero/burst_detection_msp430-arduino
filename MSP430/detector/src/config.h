/* Valores que dependen del montaje. */
#ifndef CONFIG_H
#define CONFIG_H

/* Entrada: 5 V del Arduino por el divisor de 1k y 2k, y referencia del ADC (AVCC).
 * Un PWM al 100 % vale 1,0 en la escala del modelo. */
#define FONDO_MV            3333L
#define REFERENCIA_MV       3300L

/* Fuera de estos limites (en % de la referencia) se considera que no hay sensor. */
#define SENSOR_MIN_PCT      5L
#define SENSOR_MAX_PCT      95L

#endif
