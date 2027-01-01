/* Detector de roturas en MSP430FR5994.
 *
 * Lee el sensor de presion, analiza los ultimos 2 s cada 0,5 s y, si hay una
 * rotura, activa la alarma, que se queda activa hasta que se rearma (S1, P4.3 o una
 * 'r' desde el PC). Con S2 pulsado al encender se pasa la autoprueba. */
#include "placa.h"
#include "adquisicion.h"
#include "autoprueba.h"
#include "detector.h"
#include "serie.h"

static void mensaje(const char *tipo, int32_t valor)
{
    serie_texto(tipo);
    serie_numero(valor);
    serie_texto("\r\n");
}

static void hacer_autoprueba(void)
{
    int distintos;

    placa_leds(LED_ROJO | LED_VERDE);
    distintos = autoprueba();
    mensaje("autoprueba,", distintos);
    placa_leds(distintos == 0 ? LED_VERDE : LED_ROJO);
    while (!placa_rearme());                /* S1 para empezar a medir */
}

/* Mensaje: ventana,puntuacion,duracion en microsegundos (reloj de 32768 Hz) */
static int analizar(void)
{
    int rotura;

    TA1CTL = TASSEL__ACLK | MC__CONTINUOUS | TACLR;
    rotura = detector_analizar();
    TA1CTL &= ~MC_3;
    serie_texto("ventana,");
    serie_numero(detector_ultima());
    mensaje(",", (int32_t)TA1R * 15625 / 512);
    return rotura;
}

int main(void)
{
    int alarma = 0, habia_sensor = 0;

    placa_iniciar();
    serie_iniciar();
    serie_texto("inicio\r\n");
    if (placa_autoprueba()) hacer_autoprueba();

    adquisicion_iniciar();
    for (;;) {
        int hay_sensor, rearmar;

        adquisicion_esperar();
        placa_vigilante();          /* despues de esperar: la primera ventana tarda 2 s */
        rearmar = placa_rearme() | (serie_leer() == 'r');

        hay_sensor = adquisicion_hay_sensor();
        if (hay_sensor != habia_sensor) mensaje("sensor,", hay_sensor);
        habia_sensor = hay_sensor;
        if (hay_sensor) placa_latido();     /* sin latido, la valvula sabe que algo falla */

        if (alarma) {
            if (!rearmar) continue;
            alarma = 0;
            placa_alarma(0);
            detector_olvidar();
            serie_texto("rearme\r\n");
        } else if (!hay_sensor) {
            placa_leds(0);
            detector_olvidar();
        } else if (analizar()) {
            alarma = 1;
            placa_alarma(1);
            placa_leds(LED_ROJO);
            mensaje("rotura,", detector_ultima());
        } else {
            placa_leds(LED_VERDE);
        }
    }
}
