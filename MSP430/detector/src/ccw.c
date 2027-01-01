/* Descomposicion wavelet en cascada (Coiflet 1) y modulo del CCW entre los
 * detalles 4 y 5. Reorganizado a partir de modular.c (tesis); mismo resultado.
 *
 * msp_fir_q15() entrega la convolucion retrasada una muestra porque la lectura
 * empieza en 2*BLOQUE - TAPS. Por eso se toman las salidas IMPARES (canal 1),
 * que corresponden a las muestras pares de la convolucion. */
#include <string.h>
#include "ccw.h"

#define BLOQUE     64                        /* potencia de 2 (buffer circular) */
#define TAPS       6
#define NIVELES    4
#define CONV_MAX   (7 * BLOQUE)              /* 448 >= 405 */

/* Salidas de cada nivel. DSPLib trabaja con longitudes pares: si la real es
 * impar se procesa una mas y se descarta (N_UTIL). */
static const uint16_t CONV_APROX[NIVELES] = {405, 207, 108, 59};
static const uint16_t N_APROX[NIVELES]    = {202, 104, 54, 30};
static const uint16_t N_UTIL[NIVELES]     = {202, 103, 54, 29};

#define N_A3       54
#define N_A4       29
#define CONV_DET   60
#define N_D4       30                        /* 29 utiles */
#define N_D5       18                        /* 17 utiles */
#define N_D4_UTIL  29
#define N_D5_UTIL  17

static const _q15 COIF1_LO[TAPS] = {
    _Q15(-0.015655728), _Q15(-0.07273262), _Q15(+0.384864847),
    _Q15(+0.85257202),  _Q15(+0.337897662), _Q15(-0.07273262)
};
static const _q15 COIF1_HI[TAPS] = {
    _Q15(+0.07273262),  _Q15(+0.337897662), _Q15(-0.85257202),
    _Q15(+0.384864847), _Q15(+0.07273262),  _Q15(-0.015655728)
};

/* Buffers en la RAM compartida con el LEA. */
DSPLIB_DATA(circular, MSP_ALIGN_FIR_Q15(BLOQUE))
static _q15 circular[2 * BLOQUE];
DSPLIB_DATA(coefs, 4)
static _q15 coefs[TAPS];
DSPLIB_DATA(entrada, 4)
static _q15 entrada[CONV_MAX];               /* con ceros al final: el FIR lee bloques enteros */
DSPLIB_DATA(filtrada, 4)
static _q15 filtrada[CONV_MAX];
DSPLIB_DATA(diezmada, 4)
static _q15 diezmada[202];
DSPLIB_DATA(d4, 4)
static _q15 d4[CCW_NUM_CARACT];
DSPLIB_DATA(d5i, 4)
static _q15 d5i[CCW_NUM_CARACT];
DSPLIB_DATA(ccw, 4)
static _q15 ccw[CCW_NUM_CARACT];

static _q15 a3[N_A3];
static _q15 a4[N_A4];
static _q15 d5[N_D5_UTIL];

static void cargar_entrada(const _q15 *src, uint16_t n)
{
    memcpy(entrada, src, n * sizeof(_q15));
    memset(&entrada[n], 0, (CONV_MAX - n) * sizeof(_q15));
}

/* entrada -> FIR (n_conv muestras) -> submuestreo por 2 -> diezmada (n_sal). */
static void filtrar_y_diezmar(const _q15 *h, uint16_t n_conv, uint16_t n_sal)
{
    msp_fir_q15_params fir;
    msp_copy_q15_params copia;
    msp_deinterleave_q15_params dei;
    uint16_t n = 0;
    uint16_t i_copia = 0;
    uint16_t i_fir = 2 * BLOQUE - TAPS;

    memcpy(coefs, h, sizeof(coefs));
    memset(circular, 0, sizeof(circular));

    copia.length = BLOQUE;
    fir.length = BLOQUE;
    fir.tapLength = TAPS;
    fir.coeffs = coefs;
    fir.enableCircularBuffer = true;

    while (n < n_conv) {
        msp_checkStatus(msp_copy_q15(&copia, &entrada[n], &circular[i_copia]));
        msp_checkStatus(msp_fir_q15(&fir, &circular[i_fir], &filtrada[n]));
        i_copia ^= BLOQUE;
        i_fir ^= BLOQUE;
        n += BLOQUE;
    }

    dei.length = n_sal;
    dei.channel = 1;
    dei.numChannels = 2;
    msp_checkStatus(msp_deinterleave_q15(&dei, filtrada, diezmada));
}

/* Interpolacion lineal en punto fijo (fraccion de 8 bits). */
static void interpolar(const _q15 *x, uint16_t n_x, _q15 *y, uint16_t n_y)
{
    uint16_t i;
    for (i = 0; i < n_y; i++) {
        uint32_t pos = ((uint32_t)i * (n_x - 1) << 8) / (n_y - 1);
        uint16_t k = (uint16_t)(pos >> 8);
        int16_t frac = (int16_t)(pos & 0xFF);
        if (k >= n_x - 1) {
            y[i] = x[n_x - 1];
        } else {
            int32_t dif = (int32_t)x[k + 1] - x[k];
            y[i] = (_q15)(x[k] + ((dif * frac) >> 8));
        }
    }
}

void ccw_extraer_q15(const _q15 *ventana, _q15 *caract)
{
    msp_mpy_q15_params mpy;
    msp_abs_q15_params mod;
    uint16_t i;

    cargar_entrada(ventana, CCW_VENTANA);
    for (i = 0; i < NIVELES; i++) {
        filtrar_y_diezmar(COIF1_LO, CONV_APROX[i], N_APROX[i]);
        if (i == 2) memcpy(a3, diezmada, sizeof(a3));
        if (i == 3) memcpy(a4, diezmada, sizeof(a4));
        cargar_entrada(diezmada, N_UTIL[i]);
    }

    memset(d4, 0, sizeof(d4));
    memset(d5i, 0, sizeof(d5i));

    cargar_entrada(a3, N_A3);
    filtrar_y_diezmar(COIF1_HI, CONV_DET, N_D4);
    memcpy(d4, diezmada, N_D4_UTIL * sizeof(_q15));

    cargar_entrada(a4, N_A4);
    filtrar_y_diezmar(COIF1_HI, CONV_DET, N_D5);
    memcpy(d5, diezmada, sizeof(d5));
    interpolar(d5, N_D5_UTIL, d5i, N_D4_UTIL);

    mpy.length = CCW_NUM_CARACT;
    msp_checkStatus(msp_mpy_q15(&mpy, d5i, d4, ccw));
    mod.length = CCW_NUM_CARACT;
    msp_checkStatus(msp_abs_q15(&mod, ccw, ccw));

    memcpy(caract, ccw, sizeof(ccw));
}

void ccw_extraer(const _q15 *ventana, float *caract)
{
    _q15 q[CCW_NUM_CARACT];
    uint16_t i;

    ccw_extraer_q15(ventana, q);
    for (i = 0; i < CCW_NUM_CARACT; i++) {
        caract[i] = (float)q[i] / 32768.0f;
    }
}
