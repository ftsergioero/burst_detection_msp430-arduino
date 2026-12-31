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
#define AP2                  104  //En realidad son 103
#define AP3                   54
#define AP4                   30 // En realidad son 29

#define D4                    30 // 29
#define D5                    18 // 17
const uint16_t CONV_LENGTH[5]={
       CONV1,
       CONV2,
       CONV3,
       CONV4,
       CONV5
};
const uint16_t APROX_LENGTH[NIVELES]={
         AP1,
         AP2,
         AP3,
         AP4
};

const uint16_t DET_LENGTH[2]={
         D4,
         D5
};
/* APROXIMATION */
const _q15 FILTER_COEFFS_Lo_D_COIFF[6] = {
        _Q15(-0.015655728), _Q15(-0.07273262), _Q15(+0.384864847), _Q15(+0.85257202),
        _Q15(+0.337897662), _Q15(-0.07273262)
};
/*DETAILS*/
const _q15 FILTER_COEFFS_Hi_D_COIFF[6] = {
        _Q15(+0.07273262), _Q15(+0.337897662), _Q15(-0.85257202), _Q15(+0.384864847),
        _Q15(+0.07273262), _Q15(-0.015655728)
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
_q15 temp[405];   // Cantidad arbitraria siempre que sea mayor que el resultado de las operaciones
/* Filter result */
DSPLIB_DATA(result,4)
_q15 result[450];   // Cantidad arbitraria siempre que sea mayor que el resultado de las operaciones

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
 int16_t* inter;


 DSPLIB_DATA(ccw,4)
 _q15 ccw[29];
/* Benchmark cycle counts */
volatile uint32_t cycleCount = 0;
/* Function prototypes */


int16_t* interpolar_senal_q15_opt(const int16_t* senal_original, int len_original, int nueva_longitud);
int16_t* interpolar_senal_q15(const int16_t* senal_original, int len_original, int nueva_longitud);
void initialize_system(void);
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
void main(void)
{   initialize_system();
    PM5CTL0 &= ~LOCKLPM5;
    P1DIR |=BIT0 | BIT1;
    P1OUT &= ~(BIT0 | BIT1);


    TA0CCTL0 = CCIE;                        // TACCR0 interrupt enabled
                  TA0CCR0 = 0;
                  TA0CTL = TASSEL__SMCLK | MC__CONTINOUS ; // SMCLK, continuous mode
    uint16_t samples;
    uint16_t copyindex;
    uint16_t filterIndex;
    msp_status status;
    msp_fir_q15_params firParams;
    msp_fill_q15_params fillParams;
    msp_copy_q15_params copyParams;
    msp_deinterleave_q15_params  deintParams;
    /* Disable WDT. */
    WDTCTL = WDTPW + WDTHOLD;
#ifdef __MSP430_HAS_PMM__
    /* Disable GPIO power-on default high-impedance mode for FRAM devices */
    PM5CTL0 &= ~LOCKLPM5;
#endif
    /* Initialize input signal */


    /* Initialize filter coefficients. */
    memcpy(filterCoeffs, FILTER_COEFFS_Lo_D_COIFF, sizeof(filterCoeffs));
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


    uint16_t i=0;
    for (i=0;i<NIVELES;i++){
    fillParams.length = FIR_LENGTH*2;
    msp_fill_q15(&fillParams, circularBuffer);
    /* Initialize counters. */
    samples = 0;
    copyindex = 0;
    filterIndex = 2*FIR_LENGTH - COEFF_LENGTH;
    /* Run FIR filter with 128 sample circular buffer. */
    while (samples < CONV_LENGTH[i]) {
        /* Copy FIR_LENGTH samples to filter input. */
        status = msp_copy_q15(&copyParams, &input[samples], &circularBuffer[copyindex]);
        msp_checkStatus(status);
        /* Invoke the msp_fir_q15 function. */
        msp_benchmarkStart(MSP_BENCHMARK_BASE, 16);
        status = msp_fir_q15(&firParams, &circularBuffer[filterIndex], &result[samples]);
        cycleCount += msp_benchmarkStop(MSP_BENCHMARK_BASE);
        msp_checkStatus(status);
        /* Update counters. */
        copyindex ^= FIR_LENGTH;
        filterIndex ^= FIR_LENGTH;
        samples += FIR_LENGTH;
    }

    memcpy(temp,result, CONV_LENGTH[i]*sizeof(_q15));

        deintParams.length = APROX_LENGTH[i];
        deintParams.channel=1;
        deintParams.numChannels=2;
        fillParams.length= sizeof(result)/sizeof(result[0]) - APROX_LENGTH[i] ;
      msp_deinterleave_q15(&deintParams,temp,result);
      fillParams.value = 0;
      msp_fill_q15(&fillParams,&result[APROX_LENGTH[i]]);
      switch(APROX_LENGTH[i]){ // Manejar el caso de valor a submuestrear impar
      case 104:
          result[APROX_LENGTH[i]-1]= 0;
          break;
      case 30:
          result[APROX_LENGTH[i]-1]= 0;
          break;
      }
      memcpy(input,result, sizeof(input));
      switch(i){ // Quedarme con A3 y A4
            case 2:
          memcpy(ap3,result, APROX_LENGTH[i]*sizeof(_q15));
                break;
            case 3:
            memcpy(ap4,result, (APROX_LENGTH[i]-1)*sizeof(_q15));
            TA0CTL = MC_0;// Quitar el ultimo valor que es corrupto
                break;
            }} //Todo: Coeficientes de detalles de nivel 4 y 5
               // Todo: interpolar coeficiente 5 para obtener misma cantidad de coeficientes 4
      //DETALLES
      memcpy(filterCoeffs, FILTER_COEFFS_Hi_D_COIFF, sizeof(filterCoeffs)); // para detalle
      uint16_t j;
      for (j=0;j<2;j++){
      fillParams.length = FIR_LENGTH*2;
      fillParams.value = 0;
      status = msp_fill_q15(&fillParams, circularBuffer);
      samples = 0;
      copyindex = 0;
      filterIndex = 2*FIR_LENGTH - COEFF_LENGTH;
      if (j==0){
      memcpy(input,ap3, sizeof(ap3));}
      else{ memcpy(input,ap4, sizeof(ap4));
            input[AP4-1]=0;}
      fillParams.length= sizeof(input)/sizeof(input[0]) - APROX_LENGTH[j+2] ;
      msp_fill_q15(&fillParams,&input[APROX_LENGTH[j+2]]);
      while (samples < 60) {
            /* Copy FIR_LENGTH samples to filter input. */
            status = msp_copy_q15(&copyParams, &input[samples], &circularBuffer[copyindex]);
            msp_checkStatus(status);
            /* Invoke the msp_fir_q15 function. */
            msp_benchmarkStart(MSP_BENCHMARK_BASE, 16);
            status = msp_fir_q15(&firParams, &circularBuffer[filterIndex], &result[samples]);
            cycleCount += msp_benchmarkStop(MSP_BENCHMARK_BASE);
            msp_checkStatus(status);
            /* Update counters. */
            copyindex ^= FIR_LENGTH;
            filterIndex ^= FIR_LENGTH;
            samples += FIR_LENGTH;
        }

      memcpy(temp,result, 60*sizeof(_q15));

      deintParams.length = DET_LENGTH[j];
      deintParams.channel=1;
      deintParams.numChannels=2;
      fillParams.length= sizeof(result)/sizeof(result[0]) - DET_LENGTH[j] ;
      msp_deinterleave_q15(&deintParams,temp,result);
      fillParams.value = 0;
      msp_fill_q15(&fillParams,&result[DET_LENGTH[j]]);
           switch(DET_LENGTH[j]){ // Manejar el caso de valor a submuestrear impar
           case 30:
               result[DET_LENGTH[j]-1]= 0;
             memcpy(d4,result, (DET_LENGTH[j]-1)*sizeof(_q15));
               break;
           case 18:
               result[DET_LENGTH[j]-1]= 0;
               memcpy(d5,result, (DET_LENGTH[j]-1)*sizeof(_q15));
               break;
           }}
    /* End of program. */
    __no_operation();
     inter = interpolar_senal_q15_opt( d5,17, 29);
     memcpy(d5int,inter,sizeof(d5int));
     msp_mpy_q15_params mpyParams ;
     mpyParams.length = 30;
     msp_mpy_q15(&mpyParams, d5int,d4, ccw);
      msp_checkStatus(status);
      __no_operation();

      msp_abs_q15_params absParams;

      absParams.length        = D4;
      msp_abs_q15(&absParams,  ccw,  ccw);
      msp_checkStatus(status);
      __no_operation();
      __bis_SR_register(LPM3_bits);
}
_q15 input[] = {
                _Q15(0.010126), _Q15(0.007726), _Q15(0.007726), _Q15(0.011426), _Q15(0.011426),
                _Q15(0.013826), _Q15(0.013826), _Q15(0.011426), _Q15(0.011426), _Q15(0.010126),
                _Q15(0.010126), _Q15(0.013826), _Q15(0.013826), _Q15(0.011426), _Q15(0.011426),
                _Q15(0.011426), _Q15(0.011426), _Q15(0.011426), _Q15(0.011426), _Q15(0.011426),
                _Q15(0.011426), _Q15(0.010126), _Q15(0.010126), _Q15(0.011426), _Q15(0.011426),
                _Q15(0.011426), _Q15(0.011426), _Q15(0.013826), _Q15(0.013826), _Q15(0.011426),
                _Q15(0.011426), _Q15(0.011426), _Q15(0.011426), _Q15(0.011426), _Q15(0.011426),
                _Q15(0.011426), _Q15(0.011426), _Q15(0.013826), _Q15(0.013826), _Q15(0.016226),
                _Q15(0.016226), _Q15(0.016226), _Q15(0.016226), _Q15(0.013826), _Q15(0.013826),
                _Q15(0.011426), _Q15(0.011426), _Q15(0.010126), _Q15(0.010126), _Q15(0.010126),
                _Q15(0.010126), _Q15(0.010126), _Q15(0.010126), _Q15(0.010126), _Q15(0.010126),
                _Q15(0.007726), _Q15(0.007726), _Q15(0.007726), _Q15(0.007726), _Q15(0.005326),
                _Q15(0.005326), _Q15(0.004026), _Q15(0.004026), _Q15(0.004026), _Q15(0.004026),
                _Q15(0.001626), _Q15(0.001626), _Q15(0.004026), _Q15(0.004026), _Q15(0.001626),
                _Q15(0.001626), _Q15(0.001626), _Q15(0.001626), _Q15(0.005326), _Q15(0.005326),
                _Q15(0.007726), _Q15(0.007726), _Q15(0.007726), _Q15(0.007726), _Q15(0.007726),
                _Q15(0.007726), _Q15(0.007726), _Q15(0.007726), _Q15(0.010126), _Q15(0.010126),
                _Q15(0.010126), _Q15(0.010126), _Q15(0.010126), _Q15(0.010126), _Q15(0.010126),
                _Q15(0.010126), _Q15(0.011426), _Q15(0.011426), _Q15(0.011426), _Q15(0.011426),
                _Q15(0.013826), _Q15(0.013826), _Q15(0.013826), _Q15(0.013826), _Q15(0.013826),
                _Q15(0.013826), _Q15(0.013826), _Q15(0.013826), _Q15(0.013826), _Q15(0.013826),
                _Q15(0.013826), _Q15(0.013826), _Q15(0.013826), _Q15(0.013826), _Q15(0.013826),
                _Q15(0.010126), _Q15(0.010126), _Q15(0.010126), _Q15(0.010126), _Q15(0.010126),
                _Q15(0.010126), _Q15(0.010126), _Q15(0.010126), _Q15(0.011426), _Q15(0.011426),
                _Q15(0.011426), _Q15(0.011426), _Q15(0.011426), _Q15(0.011426), _Q15(0.010126),
                _Q15(0.010126), _Q15(0.011426), _Q15(0.011426), _Q15(0.010126), _Q15(0.010126),
                _Q15(0.011426), _Q15(0.011426), _Q15(0.011426), _Q15(0.011426), _Q15(0.010126),
                _Q15(0.010126), _Q15(0.010126), _Q15(0.010126), _Q15(0.007726), _Q15(0.007726),
                _Q15(0.007726), _Q15(0.007726), _Q15(0.007726), _Q15(0.007726), _Q15(0.005326),
                _Q15(0.005326), _Q15(0.004026), _Q15(0.004026), _Q15(0.004026), _Q15(0.004026),
                _Q15(-0.002074), _Q15(-0.002074), _Q15(-0.002074), _Q15(-0.002074), _Q15(-0.002074),
                _Q15(-0.002074), _Q15(0.000426), _Q15(0.000426), _Q15(-0.002074), _Q15(-0.002074),
                _Q15(0.000426), _Q15(0.000426), _Q15(0.000426), _Q15(0.000426), _Q15(-0.004474),
                _Q15(-0.004474), _Q15(-0.008174), _Q15(-0.008174), _Q15(-0.008174), _Q15(-0.008174),
                _Q15(-0.014274), _Q15(-0.014274), _Q15(-0.023974), _Q15(-0.023974), _Q15(-0.027674),
                _Q15(-0.027674), _Q15(-0.033774), _Q15(-0.033774), _Q15(-0.036174), _Q15(-0.036174),
                _Q15(-0.041074), _Q15(-0.041074), _Q15(-0.047174), _Q15(-0.047174), _Q15(-0.045974),
                _Q15(-0.045974), _Q15(-0.043574), _Q15(-0.043574), _Q15(-0.041074), _Q15(-0.041074),
                _Q15(-0.037474), _Q15(-0.037474), _Q15(-0.036174), _Q15(-0.036174), _Q15(-0.033774),
                _Q15(-0.033774), _Q15(-0.027674), _Q15(-0.027674), _Q15(-0.023974), _Q15(-0.023974),
                _Q15(-0.020374), _Q15(-0.020374), _Q15(-0.011774), _Q15(-0.011774), _Q15(-0.005674),
                _Q15(-0.005674), _Q15(-0.002074), _Q15(-0.002074), _Q15(0.001626), _Q15(0.001626),
                _Q15(0.005326), _Q15(0.005326), _Q15(0.005326), _Q15(0.005326), _Q15(0.007726),
                _Q15(0.007726), _Q15(0.005326), _Q15(0.005326), _Q15(0.007726), _Q15(0.007726),
                _Q15(0.007726), _Q15(0.007726), _Q15(0.013826), _Q15(0.013826), _Q15(0.016226),
                _Q15(0.016226), _Q15(0.019926), _Q15(0.019926), _Q15(0.021126), _Q15(0.021126),
                _Q15(0.023626), _Q15(0.023626), _Q15(0.023626), _Q15(0.023626), _Q15(0.027226),
                _Q15(0.027226), _Q15(0.027226), _Q15(0.027226), _Q15(0.029726), _Q15(0.029726),
                _Q15(0.029726), _Q15(0.029726), _Q15(0.023626), _Q15(0.023626), _Q15(0.021126),
                _Q15(0.021126), _Q15(0.017526), _Q15(0.017526), _Q15(0.011426), _Q15(0.011426),
                _Q15(0.005326), _Q15(0.005326), _Q15(0.004026), _Q15(0.004026), _Q15(0.001626),
                _Q15(0.001626), _Q15(-0.004474), _Q15(-0.004474), _Q15(-0.005674), _Q15(-0.005674),
                _Q15(-0.010574), _Q15(-0.010574), _Q15(-0.014274), _Q15(-0.014274), _Q15(-0.015474),
                _Q15(-0.015474), _Q15(-0.021574), _Q15(-0.021574), _Q15(-0.021574), _Q15(-0.021574),
                _Q15(-0.021574), _Q15(-0.021574), _Q15(-0.025274), _Q15(-0.025274), _Q15(-0.027674),
                _Q15(-0.027674), _Q15(-0.030074), _Q15(-0.030074), _Q15(-0.030074), _Q15(-0.030074),
                _Q15(-0.027674), _Q15(-0.027674), _Q15(-0.030074), _Q15(-0.030074), _Q15(-0.025274),
                _Q15(-0.025274), _Q15(-0.023974), _Q15(-0.023974), _Q15(-0.021574), _Q15(-0.021574),
                _Q15(-0.017874), _Q15(-0.017874), _Q15(-0.011774), _Q15(-0.011774), _Q15(-0.010574),
                _Q15(-0.010574), _Q15(-0.008174), _Q15(-0.008174), _Q15(-0.005674), _Q15(-0.005674),
                _Q15(-0.002074), _Q15(-0.002074), _Q15(0.000426), _Q15(0.000426), _Q15(0.000426),
                _Q15(0.000426), _Q15(0.000426), _Q15(0.000426), _Q15(0.004026), _Q15(0.004026),
                _Q15(0.007726), _Q15(0.007726), _Q15(0.007726), _Q15(0.007726), _Q15(0.010126),
                _Q15(0.010126), _Q15(0.011426), _Q15(0.011426), _Q15(0.013826), _Q15(0.013826),
                _Q15(0.013826), _Q15(0.013826), _Q15(0.013826), _Q15(0.013826), _Q15(0.013826),
                _Q15(0.013826), _Q15(0.011426), _Q15(0.011426), _Q15(0.010126), _Q15(0.010126),
                _Q15(0.010126), _Q15(0.010126), _Q15(0.005326), _Q15(0.005326), _Q15(0.005326),
                _Q15(0.005326), _Q15(0.005326), _Q15(0.005326), _Q15(0.004026), _Q15(0.004026),
                _Q15(0.000426), _Q15(0.000426), _Q15(-0.005674), _Q15(-0.005674), _Q15(-0.005674),
                _Q15(-0.005674), _Q15(-0.010574), _Q15(-0.010574), _Q15(-0.014274), _Q15(-0.014274),
                _Q15(-0.014274), _Q15(-0.014274), _Q15(-0.015474), _Q15(-0.015474), _Q15(-0.015474),
                _Q15(-0.015474), _Q15(-0.015474), _Q15(-0.015474), _Q15(-0.017874), _Q15(-0.017874),
                _Q15(-0.015474), _Q15(-0.015474), _Q15(-0.020374), _Q15(-0.020374), _Q15(-0.017874),
                _Q15(-0.017874), _Q15(-0.015474), _Q15(-0.015474), _Q15(-0.017874), _Q15(-0.017874),
                _Q15(-0.014274), _Q15(-0.014274), _Q15(-0.011774), _Q15(-0.011774), _Q15(-0.011774),
                _Q15(-0.011774), _Q15(-0.008174), _Q15(-0.008174), _Q15(-0.008174), _Q15(-0.008174),
                _Q15(-0.004474), _Q15(-0.004474), _Q15(-0.004474), _Q15(-0.004474), _Q15(-0.002074),
                _Q15(-0.002074), _Q15(-0.002074), _Q15(-0.002074), _Q15(-0.002074), _Q15(-0.002074),
                _Q15(-0.002074), _Q15(-0.002074), _Q15(0.000426), _Q15(0.000426), _Q15(0.000426),
                _Q15(0.000426), _Q15(0.001626), _Q15(0.001626), _Q15(0.000426)
};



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
    for ( i = 0; i < nueva_longitud; i++) {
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



