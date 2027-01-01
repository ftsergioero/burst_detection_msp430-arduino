/* Simula el montaje: PWM del Arduino 1 -> divisor con condensador -> ADC -> firmware.
 * Uso: cadena_pc <nF> <error de reloj en ppm> < senal   (uint16 a 200 Hz)
 * Salida: "puntuacion alarma" por analisis. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "decimador.h"
#include "detector.h"
#include "modulador.h"

#define F_PWM      15625.0
#define F_ADC      20000.0
#define OHMIOS     667.0            /* 1k en paralelo con 2k */
#define V_FONDO    (5.0 * 2 / 3)
#define V_REF      3.3
#define RUIDO_LSB  0.7              /* ruido propio del ADC */

static double azar(void)            /* normal aproximada */
{
    double s = -6;
    for (int i = 0; i < 12; i++) s += rand() / (RAND_MAX + 1.0);
    return s;
}

int main(int argc, char **argv)
{
    double tau = (argc > 1 ? atof(argv[1]) : 100) * 1e-9 * OHMIOS;
    double paso_adc = (1 + (argc > 2 ? atof(argv[2]) : 0) * 1e-6) / F_ADC;
    double v = V_FONDO / 2, t_adc = 0;
    long periodo = 0, fase = 0, lecturas = 0;
    uint16_t x, valor = 32768;
    uint8_t resto = 0;
    decimador d = {0};

    detector_iniciar();
    for (;;) {
        double t = periodo++ / F_PWM, corte = t + (modular(valor, &resto) + 1) / 1024.0 / F_PWM;
        double fin = periodo / F_PWM;

        while (t < fin) {           /* tramos con tension constante hasta la siguiente lectura */
            double nivel = t < corte ? V_FONDO : 0, hasta = t < corte ? corte : fin;
            int leer = t_adc < hasta;
            if (leer) hasta = t_adc > t ? t_adc : t;
            v = tau > 0 ? nivel + (v - nivel) * exp((t - hasta) / tau) : nivel;
            t = hasta;
            if (!leer) continue;
            t_adc += paso_adc;
            double codigo = floor(v / V_REF * 4096 + RUIDO_LSB * azar());
            decimador_meter(&d, codigo < 0 ? 0 : codigo > 4095 ? 4095 : (uint16_t)codigo);
            if (++lecturas % DECIMADOR_N) continue;
            uint32_t media = decimador_sacar(&d);
            if (lecturas > 2 * DECIMADOR_N && !decimador_hay_sensor(media)) return 2;
            if (detector_muestra(decimador_a_muestra(media))) {
                int alarma = detector_analizar();
                printf("%ld %d\n", (long)detector_ultima(), alarma);
            }
        }
        fase += 200;
        if (fase < F_PWM) continue;
        fase -= F_PWM;
        if (fread(&x, sizeof(x), 1, stdin) != 1) return 0;
        valor = x;
    }
}
