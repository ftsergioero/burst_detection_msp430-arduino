/* Sustituto minimo de msp430.h para compilar en el PC la rama generica (sin LEA)
 * de DSPLib y el firmware. No simula perifericos. */
#ifndef STUB_MSP430_H
#define STUB_MSP430_H
#include <stdint.h>
#include <stddef.h>
#define __even_in_range(x, y) (x)
#define __no_operation() ((void)0)
#define __bis_SR_register(x) ((void)0)
#define __delay_cycles(x) ((void)0)
#define __get_interrupt_state() 0
#define __set_interrupt_state(x) ((void)(x))
#define __disable_interrupt() ((void)0)
#define __enable_interrupt() ((void)0)
#endif
