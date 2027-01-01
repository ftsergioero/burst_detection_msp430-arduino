/* TA0 dispara el ADC a 20 kHz. Se usa interrupcion y no DMA porque cada lectura
 * entra directamente en el decimador y a este ritmo la CPU va sobrada. */
#include <msp430.h>
#include <stdint.h>
#include "adquisicion.h"
#include "decimador.h"
#include "detector.h"

#define PERIODO (16000000UL / 20000UL)

static decimador canal;
static uint16_t lecturas;
static volatile uint16_t buenas;            /* muestras seguidas con sensor */
static volatile uint8_t hay_ventana, esperando;

void adquisicion_iniciar(void)
{
    detector_iniciar();

    P3SEL0 |= BIT0;                         /* A12 */
    P3SEL1 |= BIT0;

    /* 16 ciclos de muestreo y 14 de conversion a 4 MHz: 7,5 us por lectura. */
    ADC12CTL0 = ADC12SHT0_2 | ADC12ON;
    ADC12CTL1 = ADC12SHS_1 | ADC12SHP | ADC12DIV_3 | ADC12SSEL_3 | ADC12CONSEQ_2;
    ADC12CTL2 = ADC12RES_2;
    ADC12MCTL0 = ADC12INCH_12 | ADC12VRSEL_0;       /* referencia: AVCC */
    ADC12IFGR0 = 0;
    ADC12IER0 = ADC12IE0;
    ADC12CTL0 |= ADC12ENC;

    TA0CCR0 = PERIODO - 1;
    TA0CCR1 = PERIODO / 2;
    TA0CCTL1 = OUTMOD_7;
    TA0CTL = TASSEL__SMCLK | MC__UP | TACLR;
    __enable_interrupt();
}

void adquisicion_esperar(void)
{
    __disable_interrupt();
    while (!hay_ventana) {
        /* Solo se despierta a la CPU aqui: el LEA tambien duerme en LPM0. */
        esperando = 1;
        __bis_SR_register(LPM0_bits | GIE);
        __disable_interrupt();
    }
    esperando = 0;
    hay_ventana = 0;
    __enable_interrupt();
}

int adquisicion_hay_sensor(void)
{
    return buenas >= DETECTOR_VENTANA;
}

#if defined(__TI_COMPILER_VERSION__)
#pragma vector = ADC12_B_VECTOR
__interrupt void adquisicion_isr(void)
#else
void __attribute__((interrupt(ADC12_B_VECTOR))) adquisicion_isr(void)
#endif
{
    uint32_t media;

    decimador_meter(&canal, ADC12MEM0);     /* leer MEM0 borra el aviso */
    if (++lecturas < DECIMADOR_N) return;
    lecturas = 0;

    media = decimador_sacar(&canal);
    if (!decimador_hay_sensor(media)) buenas = 0;
    else if (buenas < DETECTOR_VENTANA) buenas++;
    if (detector_muestra(decimador_a_muestra(media))) {
        hay_ventana = 1;
        if (esperando) __bic_SR_register_on_exit(LPM0_bits);
    }
}
