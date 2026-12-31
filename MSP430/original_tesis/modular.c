//******************************************************************************
// Real 16-bit FIR filter.
//
// Brent Peterson, Jeremy Friesenhahn
// Texas Instruments Inc.
// April 2016
//******************************************************************************
//******************************************************************************
// Real 16-bit FIR filter.
//
// Brent Peterson, Jeremy Friesenhahn
// Texas Instruments Inc.
// April 2016
//******************************************************************************
#include "msp430.h"
#include <math.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "DSPLib.h"
#include <stdlib.h>
#include <DSPLib_vector.h>
#include "svm_msp430fr5994.h"
#include <clocklib.h>
/* Include header generated from DSPLib GUI here (optional). */
//#include "myCoeffs_ex1.h"

/* Input signal parameters */
#define SIGNAL_LENGTH       400
#define NIVELES               4
#define CONV1               405
#define CONV2               207
#define CONV3               108
#define CONV4                59
#define CONV5                34

#define AP1                  202
#define AP2                  104  // En realidad son 103
#define AP3                   54
#define AP4                   30  // En realidad son 29

#define D4                    30  // 29
#define D5                    18  // 17

const uint16_t CONV_LENGTH[5] = {
       CONV1, CONV2, CONV3, CONV4, CONV5
};

const uint16_t APROX_LENGTH[NIVELES] = {
         AP1, AP2, AP3, AP4
};

const uint16_t DET_LENGTH[2] = {
         D4, D5
};

/* APROXIMATION */
const _q15 FILTER_COEFFS_Lo_D_COIFF[6] = {
        _Q15(-0.015655728), _Q15(-0.07273262), _Q15(+0.384864847), _Q15(+0.85257202),
        _Q15(+0.337897662), _Q15(-0.07273262)
};

/* DETAILS */
const _q15 FILTER_COEFFS_Hi_D_COIFF[6] = {
        _Q15(+0.07273262), _Q15(+0.337897662), _Q15(-0.85257202), _Q15(+0.384864847),
        _Q15(+0.07273262), _Q15(-0.015655728)
};

float input_sampleF[NUM_FEATURES] = {
                                     0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                     0.0f, 0.0f, 0.0f, 0.0f, 0.0f


};
/* Filter parameters */
#define FIR_LENGTH     64
#define COEFF_LENGTH     sizeof(FILTER_COEFFS_Lo_D_COIFF)/sizeof(FILTER_COEFFS_Lo_D_COIFF[0])

/*
 * Circular buffer of size 2*FIR_LENGTH, aligned to 4*FIR_LENGTH in order to
 * use the circular buffer feature.
 */
DSPLIB_DATA(circularBuffer,MSP_ALIGN_FIR_Q15(FIR_LENGTH))
_q15 circularBuffer[2*FIR_LENGTH];

/* Filter coefficients */
DSPLIB_DATA(filterCoeffs,4)
_q15 filterCoeffs[COEFF_LENGTH];

/* Generated input signal */
DSPLIB_DATA(input,4)
_q15 input[SIGNAL_LENGTH];

/* Temporary data array for processing */
DSPLIB_DATA(temp,4)
_q15 temp[405];

/* Filter result */
DSPLIB_DATA(result,4)
_q15 result[450];

DSPLIB_DATA(ap3,4)
_q15 ap3[AP3];

DSPLIB_DATA(ap4,4)
_q15 ap4[AP4-1];

DSPLIB_DATA(d4,4)
_q15 d4[29];

DSPLIB_DATA(d5,4)
_q15 d5[17];

DSPLIB_DATA(d5int,4)
_q15 d5int[29];

DSPLIB_DATA(ccw,4)
_q15 ccw[29];

int16_t* inter;
int itCount=0;
/* Benchmark cycle counts */
volatile uint32_t cycleCount = 0;

/* Function prototypes */
int16_t* interpolar_senal_q15_opt(const int16_t* senal_original, int len_original, int nueva_longitud);
void initialize_system(void);
void process_approximation_levels(void);
void process_detail_levels(void);
void process_interpolation_and_multiplication(void);
void apply_fir_filter_approximation(uint16_t conv_length);
void apply_fir_filter_detail(uint16_t level);
void deinterleave_signal(uint16_t input_length, uint16_t output_length, bool is_approximation);
void q15_to_float(const _q15* q15_array, uint16_t length, float* float_array);

/* System initialization */
void initialize_system(void)
{
    /* Disable WDT. */
    WDTCTL = WDTPW + WDTHOLD;

#ifdef __MSP430_HAS_PMM__
    /* Disable GPIO power-on default high-impedance mode for FRAM devices */
    PM5CTL0 &= ~LOCKLPM5;
#endif
      P1OUT &= ~(BIT0 | BIT1);
      P1DIR |= BIT0 | BIT1;

      P2OUT = 0;
      P2DIR = 0xFF;

      P3OUT = 0;
      P3DIR = 0xFF;

      P4OUT = 0;
      P4DIR = 0xFF;

      P5OUT = 0;
      P5DIR = 0xFF;

      P6OUT = 0;
      P6DIR = 0xFF;

      P7OUT = 0;
      P7DIR = 0xFF;

      P8DIR = 0xFF;
      P8OUT = 0;

      P2SEL1 |= BIT2;                 //SCLK
      P2SEL0 &= ~BIT2;
         //

         //
     PJSEL0 |= BIT4 | BIT5;          // For XT1
    /* Initialize filter coefficients. */
    memcpy(filterCoeffs, FILTER_COEFFS_Lo_D_COIFF, sizeof(filterCoeffs));
    initSystemClocks();


}

/* Apply FIR filter for approximation levels */
void apply_fir_filter_approximation(uint16_t conv_length)
{
    msp_status status;
    msp_fir_q15_params firParams;
    msp_fill_q15_params fillParams;
    msp_copy_q15_params copyParams;
    uint16_t samples = 0;
    uint16_t copyindex = 0;
    uint16_t filterIndex = 2*FIR_LENGTH - COEFF_LENGTH;

    /* Zero initialize FIR input for use with circular buffer. */
    fillParams.length = FIR_LENGTH*2;
    fillParams.value = 0;
    status = msp_fill_q15(&fillParams, circularBuffer);
    msp_checkStatus(status);

    /* Initialize the copy parameter structure. */
    copyParams.length = FIR_LENGTH;

    /* Initialize the FIR parameter structure. */
    firParams.length = FIR_LENGTH;
    firParams.tapLength = COEFF_LENGTH;
    firParams.coeffs = filterCoeffs;
    firParams.enableCircularBuffer = true;

    /* Run FIR filter with 128 sample circular buffer. */
    while (samples < conv_length) {
        /* Copy FIR_LENGTH samples to filter input. */
        status = msp_copy_q15(&copyParams, &input[samples], &circularBuffer[copyindex]);
        msp_checkStatus(status);

        /* Invoke the msp_fir_q15 function. */
       // msp_benchmarkStart(MSP_BENCHMARK_BASE, 16);
        status = msp_fir_q15(&firParams, &circularBuffer[filterIndex], &result[samples]);
       // cycleCount += msp_benchmarkStop(MSP_BENCHMARK_BASE);
        msp_checkStatus(status);

        /* Update counters. */
        copyindex ^= FIR_LENGTH;
        filterIndex ^= FIR_LENGTH;
        samples += FIR_LENGTH;
    }
}

/* Apply FIR filter for detail levels */
void apply_fir_filter_detail(uint16_t level)
{
    msp_status status;
    msp_fir_q15_params firParams;
    msp_fill_q15_params fillParams;
    msp_copy_q15_params copyParams;
    uint16_t samples = 0;
    uint16_t copyindex = 0;
    uint16_t filterIndex = 2*FIR_LENGTH - COEFF_LENGTH;

    /* Zero initialize FIR input for use with circular buffer. */
    fillParams.length = FIR_LENGTH*2;
    fillParams.value = 0;
    status = msp_fill_q15(&fillParams, circularBuffer);
    msp_checkStatus(status);

    /* Initialize the copy parameter structure. */
    copyParams.length = FIR_LENGTH;

    /* Initialize the FIR parameter structure. */
    firParams.length = FIR_LENGTH;
    firParams.tapLength = COEFF_LENGTH;
    firParams.coeffs = filterCoeffs;
    firParams.enableCircularBuffer = true;

    /* Run FIR filter */
    while (samples < 60) {
        /* Copy FIR_LENGTH samples to filter input. */
        status = msp_copy_q15(&copyParams, &input[samples], &circularBuffer[copyindex]);
        msp_checkStatus(status);

        /* Invoke the msp_fir_q15 function. */
       // msp_benchmarkStart(MSP_BENCHMARK_BASE, 16);
        status = msp_fir_q15(&firParams, &circularBuffer[filterIndex], &result[samples]);
      //  cycleCount += msp_benchmarkStop(MSP_BENCHMARK_BASE);
        msp_checkStatus(status);

        /* Update counters. */
        copyindex ^= FIR_LENGTH;
        filterIndex ^= FIR_LENGTH;
        samples += FIR_LENGTH;
    }
}

/* Deinterleave signal */
void deinterleave_signal(uint16_t input_length, uint16_t output_length, bool is_approximation)
{
    msp_status status;
    msp_deinterleave_q15_params deintParams;
    msp_fill_q15_params fillParams;

    if (is_approximation) {
        memcpy(temp, result, input_length * sizeof(_q15));
    } else {
        memcpy(temp, result, 60 * sizeof(_q15));
    }

    deintParams.length = output_length;
    deintParams.channel = 1;
    deintParams.numChannels = 2;

    if (is_approximation) {
        fillParams.length = sizeof(result)/sizeof(result[0]) - output_length;
    } else {
        fillParams.length = sizeof(result)/sizeof(result[0]) - output_length;
    }

    status = msp_deinterleave_q15(&deintParams, temp, result);
    msp_checkStatus(status);

    fillParams.value = 0;
    status = msp_fill_q15(&fillParams, &result[output_length]);
    msp_checkStatus(status);

    /* Manejar el caso de valor a submuestrear impar */
    switch(output_length) {
        case 104:
            result[output_length-1] = 0;
            break;
        case 30:
            result[output_length-1] = 0;
            break;
        case 18:
            result[output_length-1] = 0;
            break;
    }
}

/* Process approximation levels */
void process_approximation_levels(void)
{
    uint16_t i;
    msp_fill_q15_params fillParams;

    for (i = 0; i < NIVELES; i++) {
        /* Apply FIR filter */
        apply_fir_filter_approximation(CONV_LENGTH[i]);

        /* Deinterleave signal */
        deinterleave_signal(CONV_LENGTH[i], APROX_LENGTH[i], true);

        /* Copy result to input for next level */
        memcpy(input, result, sizeof(input));

        /* Store A3 and A4 coefficients */
        switch(i) {
            case 2:
                memcpy(ap3, result, APROX_LENGTH[i] * sizeof(_q15));
                break;
            case 3:
                memcpy(ap4, result, (APROX_LENGTH[i]-1) * sizeof(_q15));
                break;
        }
    }
}

/* Process detail levels */
void process_detail_levels(void)
{
    uint16_t j;
    msp_fill_q15_params fillParams;

    /* Switch to detail coefficients */
    memcpy(filterCoeffs, FILTER_COEFFS_Hi_D_COIFF, sizeof(filterCoeffs));

    for (j = 0; j < 2; j++) {
        /* Select input signal based on level */
        if (j == 0) {
            memcpy(input, ap3, sizeof(ap3));
        } else {
            memcpy(input, ap4, sizeof(ap4));
            input[AP4-1] = 0;  // Corrección importante detectada
        }

        /* Fill remaining input with zeros */
        fillParams.length = sizeof(input)/sizeof(input[0]) - APROX_LENGTH[j+2];
        msp_fill_q15(&fillParams, &input[APROX_LENGTH[j+2]]);

        /* Apply FIR filter */
        apply_fir_filter_detail(j);

        /* Deinterleave signal */
        deinterleave_signal(60, DET_LENGTH[j], false);

        /* Store detail coefficients */
        switch(DET_LENGTH[j]) {
            case 30:
                memcpy(d4, result, (DET_LENGTH[j]-1) * sizeof(_q15));
                break;
            case 18:
                memcpy(d5, result, (DET_LENGTH[j]-1) * sizeof(_q15));
                break;
        }
    }
}

/* Process interpolation and multiplication */
void process_interpolation_and_multiplication(void)
{
    msp_status status;
    msp_mpy_q15_params mpyParams;
    msp_abs_q15_params absParams;

    /* Interpolate d5 signal */
    inter = interpolar_senal_q15_opt(d5, 17, 29);
    memcpy(d5int, inter, sizeof(d5int));

    /* Multiply signals */
    mpyParams.length = 30;
    status = msp_mpy_q15(&mpyParams, d5int, d4, ccw);
    msp_checkStatus(status);

    __no_operation();

    /* Compute absolute value */
    absParams.length = D4;
    status = msp_abs_q15(&absParams, ccw, ccw);
    msp_checkStatus(status);

    __no_operation();
}

/* Main function */
void main(void)
{
    /* Initialize system */
    initialize_system();

    /* Process approximation levels */
    process_approximation_levels();

    /* Process detail levels */

    process_detail_levels();


    /* Process interpolation and multiplication */
    process_interpolation_and_multiplication();
    q15_to_float(ccw,29,input_sampleF);

    WDTCTL = WDTPW | WDTHOLD;            // Stop watchdog timer
       PM5CTL0 &= ~LOCKLPM5;
       P1DIR |=BIT0 | BIT1;
       P1OUT &= ~(BIT0 | BIT1);

       TA0CCTL0 = CCIE;                        // TACCR0 interrupt enabled
                                     TA0CCR0 = 0;
                                     TA0CTL = TASSEL__SMCLK | MC__CONTINOUS ; // SMCLK, continuous mode

           // Realizar predicciÃ³n
           int result = svm_predict_full(input_sampleF);


           //int result1 = svm_predict_full(input_sampleR);
           // Indicar resultado con LED
           if (result== 1) {
               P1OUT |= BIT0;               // Encender LED - RUPTURA DETECTADA
           } else {
               P1OUT |= BIT1;            // Apagar LED - NO RUPTURA
           }
           TA0CTL = MC_0;
           __bis_SR_register(LPM0_bits| GIE);

           // O usar modo bajo consumo
           // __bis_SR_register(LPM3_bits | GIE);


}

/* Interpolation function (unchanged) */
int16_t* interpolar_senal_q15_opt(const int16_t* senal_original, int len_original, int nueva_longitud) {
    if (len_original <= 0 || nueva_longitud <= 0) return NULL;

    int16_t* senal_interp = (int16_t*)malloc(nueva_longitud * sizeof(int16_t));
    if (senal_interp == NULL) return NULL;

    int shift_bits = 0;
    int temp = nueva_longitud - 1;
    while (temp > 0) {
        temp >>= 1;
        shift_bits++;
    }

    int i;
    for (i = 0; i < nueva_longitud; i++) {
        // Calcular posición usando desplazamientos
        uint32_t pos = ((uint32_t)i * (len_original - 1) << 8) / (nueva_longitud - 1);
        int idx1 = pos >> 8;          // Parte entera
        int frac = pos & 0xFF;        // Parte fraccional

        if (idx1 >= len_original - 1) {
            senal_interp[i] = senal_original[len_original - 1];
        } else {
            int32_t y0 = senal_original[idx1];
            int32_t y1 = senal_original[idx1 + 1];
            int32_t diff = y1 - y0;

            // Multiplicación por fracción de 8 bits
            int32_t interpolado = y0 + ((diff * frac) >> 8);

            // Saturación
            if (interpolado > 32767) interpolado = 32767;
            if (interpolado < -32768) interpolado = -32768;

            senal_interp[i] = (int16_t)interpolado;
        }
    }

    return senal_interp;
}



void q15_to_float(const _q15* q15_array, uint16_t length, float* float_array) {
    uint16_t i;
    for (i = 0; i < length; i++) {
        // Convertir Q15 a float dividiendo por 32768.0f (2^15)
        float_array[i] = (float)q15_array[i] / 32768.0f;
    }
}

_q15 input[] = {

                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.005009),
                _Q15(-0.005009),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.004791),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.005009),
                _Q15(-0.005009),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.003709),
                _Q15(-0.003709),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(-0.001309),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.002391),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(0.001091),
                _Q15(-0.001309),
                _Q15(-0.001309),



};


// Timer0_A0 interrupt service routine
#if defined(__TI_COMPILER_VERSION__) || defined(__IAR_SYSTEMS_ICC__)
#pragma vector = TIMER0_A0_VECTOR
__interrupt void Timer0_A0_ISR (void)
#elif defined(__GNUC__)
void __attribute__ ((interrupt(TIMER0_A0_VECTOR))) Timer0_A0_ISR (void)
#else
#error Compiler not supported!
#endif
{
 itCount++;
 //P1OUT^=BIT1;
}
