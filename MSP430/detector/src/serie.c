#include <msp430.h>
#include "serie.h"

void serie_iniciar(void)
{
    P2SEL1 |= BIT0 | BIT1;                  /* UCA0TXD y UCA0RXD */
    P2SEL0 &= ~(BIT0 | BIT1);
    UCA0CTLW0 = UCSWRST | UCSSEL__SMCLK;
    UCA0BRW = 8;                            /* 16 MHz -> 115200 (tabla 30-5 de SLAU367) */
    UCA0MCTLW = 0xF700 | (10 << 4) | UCOS16;
    UCA0CTLW0 &= ~UCSWRST;
}

static void letra(char c)
{
    while (!(UCA0IFG & UCTXIFG));
    UCA0TXBUF = c;
}

void serie_texto(const char *s)
{
    while (*s) letra(*s++);
}

void serie_numero(int32_t n)
{
    char t[11];
    uint16_t i = 0;
    uint32_t u = n < 0 ? 0UL - (uint32_t)n : (uint32_t)n;

    if (n < 0) letra('-');
    do {
        t[i++] = '0' + u % 10;
        u /= 10;
    } while (u);
    while (i) letra(t[--i]);
}

char serie_leer(void)
{
    return UCA0IFG & UCRXIFG ? (char)UCA0RXBUF : 0;
}
