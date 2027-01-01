/* Reloj: DCO a 16 MHz (MCLK y SMCLK) y cristal de 32 kHz (ACLK).
 * Secuencia de reloj tomada de clocklib.c (tesis; autor: TPNX), opcion F_CPU 16. */
#include "placa.h"

#define LATIDO BIT1     /* P4.1 */
#define ALARMA BIT2     /* P4.2 */
#define REARME BIT3     /* P4.3 */
#define S1     BIT6     /* P5.6 */
#define S2     BIT5     /* P5.5 */

static void reloj_16mhz(void)
{
    FRCTL0 = FRCTLPW | NWAITS_1;            /* FRAM: 1 estado de espera por encima de 8 MHz */

    CSCTL0_H = CSKEY_H;
    CSCTL1 = DCOFSEL_0;
    CSCTL2 = SELA__LFXTCLK | SELS__DCOCLK | SELM__DCOCLK;
    CSCTL3 = DIVA__4 | DIVS__4 | DIVM__4;   /* errata: dividir antes de subir el DCO */
    CSCTL1 = DCOFSEL_4 | DCORSEL;
    __delay_cycles(60);
    CSCTL3 = DIVA__1 | DIVS__1 | DIVM__1;

    CSCTL4 |= LFXTDRIVE_3;
    CSCTL4 &= ~(LFXTOFF);
    do {
        CSCTL5 &= ~LFXTOFFG;
        SFRIFG1 &= ~OFIFG;
    } while (SFRIFG1 & OFIFG);
    CSCTL0_H = 0;
}

void placa_iniciar(void)
{
    WDTCTL = WDTPW | WDTHOLD;

    /* Todos los pines como salida a 0 para no gastar corriente. */
    P1OUT = 0; P1DIR = 0xFF;
    P2OUT = 0; P2DIR = 0xFF;
    P3OUT = 0; P3DIR = 0xFF;
    P4OUT = 0; P4DIR = 0xFF;
    P5OUT = 0; P5DIR = 0xFF;
    P6OUT = 0; P6DIR = 0xFF;
    P7OUT = 0; P7DIR = 0xFF;
    P8OUT = 0; P8DIR = 0xFF;
    P4DIR &= ~REARME;  P4REN |= REARME;  P4OUT |= REARME;       /* entradas con pull-up */
    P5DIR &= ~(S1 | S2); P5REN |= S1 | S2; P5OUT |= S1 | S2;
    PJSEL0 |= BIT4 | BIT5;                  /* cristal LFXT */
    PM5CTL0 &= ~LOCKLPM5;

    reloj_16mhz();
}

void placa_leds(uint8_t leds)
{
    P1OUT = (P1OUT & ~(LED_ROJO | LED_VERDE)) | leds;
}

void placa_alarma(int activa)
{
    if (activa) P4OUT |= ALARMA; else P4OUT &= ~ALARMA;
}

void placa_latido(void)
{
    P4OUT ^= LATIDO;
}

int placa_rearme(void)
{
    return !(P5IN & S1) || !(P4IN & REARME);
}

int placa_autoprueba(void)
{
    return !(P5IN & S2);
}

void placa_vigilante(void)
{
    WDTCTL = WDTPW | WDTSSEL__ACLK | WDTCNTCL | WDTIS__32K;
}
