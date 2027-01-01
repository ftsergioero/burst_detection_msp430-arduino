/* Pasa una senal por el detector del firmware, muestra a muestra.
 * Entrada: muestras int16 en binario. Salida: "puntuacion alarma" por analisis. */
#include <stdio.h>
#include <string.h>
#include "detector.h"

int main(void)
{
    static int16_t ultimas[DETECTOR_VENTANA], copia[DETECTOR_VENTANA];
    int16_t x;

    detector_iniciar();
    while (fread(&x, sizeof(x), 1, stdin) == 1) {
        memmove(ultimas, ultimas + 1, sizeof(ultimas) - sizeof(x));
        ultimas[DETECTOR_VENTANA - 1] = x;
        if (detector_muestra(x)) {
            memcpy(copia, ultimas, sizeof(copia));
            printf("%ld %d\n", (long)detector_puntuar(copia), detector_analizar());
        }
    }
    return 0;
}
