#include <string.h>
#include "detector.h"
#include "arboles.h"
#include "banda.h"
#include "ccw.h"

static int16_t anillo[DETECTOR_VENTANA];
DSPLIB_DATA(ventana_actual, 4)          /* en la RAM del LEA, que es donde sobra sitio */
static int16_t ventana_actual[DETECTOR_VENTANA];
static volatile uint16_t pos;   /* siguiente hueco, que es la muestra mas antigua */
static uint16_t faltan;         /* muestras hasta el siguiente analisis */
static uint16_t seguidas;
static int32_t ultima;

static int32_t dividir_suelo(int32_t a, int32_t b)
{
    int32_t q = a / b;
    return a % b < 0 ? q - 1 : q;
}

/* Resta la media, redondeando al entero mas cercano. */
static void centrar(int16_t *v)
{
    int32_t suma = 0;
    uint16_t i;

    for (i = 0; i < DETECTOR_VENTANA; i++) suma += v[i];
    for (i = 0; i < DETECTOR_VENTANA; i++) {
        int32_t x = dividir_suelo((int32_t)v[i] * DETECTOR_VENTANA - suma + DETECTOR_VENTANA / 2, DETECTOR_VENTANA);
        v[i] = x > INT16_MAX ? INT16_MAX : x < INT16_MIN ? INT16_MIN : (int16_t)x;
    }
}

static uint32_t raiz(uint64_t v)
{
    uint64_t r = 0, bit = (uint64_t)1 << 40;

    while (bit > v) bit >>= 2;
    while (bit) {
        if (v >= r + bit) {
            v -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return (uint32_t)r;
}

/* Desviacion tipica x 16. */
static int32_t desviacion(const int16_t *v)
{
    int64_t cuadrados = 0;
    int32_t suma = 0;
    uint16_t i;

    for (i = 0; i < DETECTOR_VENTANA; i++) {
        suma += v[i];
        cuadrados += (int32_t)v[i] * v[i];
    }
    cuadrados = cuadrados * DETECTOR_VENTANA - (int64_t)suma * suma;
    return (int32_t)raiz((uint64_t)cuadrados * 256 / ((uint32_t)DETECTOR_VENTANA * DETECTOR_VENTANA));
}

int32_t detector_puntuar(int16_t *ventana)
{
    _q15 ccw[CCW_NUM_CARACT];
    int32_t caract[ARBOLES_NUM_CARACT];
    uint16_t i;

    centrar(ventana);
    ccw_extraer_q15(ventana, ccw);
    for (i = 0; i < CCW_NUM_CARACT; i++) caract[i] = ccw[i];
    caract[CCW_NUM_CARACT] = desviacion(ventana);
    caract[CCW_NUM_CARACT + 1] = banda_pico(ventana, DETECTOR_VENTANA);
    return arboles_puntuar(caract);
}

void detector_iniciar(void)
{
    pos = 0;
    faltan = DETECTOR_VENTANA;
    seguidas = 0;
}

void detector_olvidar(void)
{
    seguidas = 0;
}

int detector_muestra(int16_t x)
{
    uint16_t p = pos;

    anillo[p] = x;
    pos = p + 1 == DETECTOR_VENTANA ? 0 : p + 1;
    if (--faltan) return 0;
    faltan = DETECTOR_SALTO;
    return 1;
}

int detector_analizar(void)
{
    uint16_t p;

    do {                        /* si entra una muestra a mitad de la copia, se repite */
        p = pos;
        memcpy(ventana_actual, &anillo[p], (DETECTOR_VENTANA - p) * sizeof(int16_t));
        memcpy(&ventana_actual[DETECTOR_VENTANA - p], anillo, p * sizeof(int16_t));
    } while (p != pos);

    ultima = detector_puntuar(ventana_actual);
    if (!arboles_es_rotura(ultima)) {
        seguidas = 0;
    } else if (seguidas < DETECTOR_SEGUIDAS) {
        seguidas++;
    }
    return seguidas == DETECTOR_SEGUIDAS;
}

int32_t detector_ultima(void)
{
    return ultima;
}
