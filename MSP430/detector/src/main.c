/* Detector de roturas en MSP430FR5994.
 *
 * De momento clasifica una ventana guardada en memoria, igual que el firmware
 * de la tesis: LED rojo = rotura, LED verde = normal.
 * Pendiente: adquisicion con ADC12 + DMA y ventana deslizante. */
#include "placa.h"
#include "ccw.h"
#include "svm.h"
#include "senales_prueba.h"

#define SENAL senal_rotura   /* o senal_normal */

static float caract[CCW_NUM_CARACT];

int main(void)
{
    placa_iniciar();

    ccw_extraer(SENAL, caract);
    if (svm_es_rotura(caract)) {
        P1OUT |= LED_ROJO;
    } else {
        P1OUT |= LED_VERDE;
    }

    __bis_SR_register(LPM3_bits);
    return 0;
}
