/* Compara, bit a bit, las caracteristicas del firmware original de la tesis
 * (modular.c, con fillParams.value = 0) con las del reorganizado (ccw.c), y ambas decisiones del SVM.
 * Uso: comparar_firmware < ventanas.txt   (400 valores Q15 enteros por linea) */
#include <stdio.h>
#include <string.h>

/* --- firmware original: se incluye entero, con main y el hardware anulados --- */
#define main main_original
#define initSystemClocks() ((void)0)
#define CLOCKLIB_H_
#include "registros_stub.h"
#define interrupt(v) unused      /* la ISR del original no se usa aqui */
#include "modular_corregido.c"
#undef main

extern void ccw_extraer(const _q15 *ventana, float *caract);
extern float svm_decision(const float *caract);

int main(void)
{
    static _q15 v[400];
    static float f_nuevo[30], f_orig[30], x[30];
    int n = 0, dif_f = 0, dif_d = 0, i, tmp;

    for (;;) {
        for (i = 0; i < 400; i++) {
            if (scanf("%d", &tmp) != 1) goto fin;
            v[i] = (_q15)tmp;
        }
        memcpy(input, v, sizeof(v));
        memcpy(filterCoeffs, FILTER_COEFFS_Lo_D_COIFF, sizeof(filterCoeffs));
        process_approximation_levels();
        process_detail_levels();
        process_interpolation_and_multiplication();
        free(inter);
        memset(f_orig, 0, sizeof(f_orig));
        q15_to_float(ccw, 29, f_orig);
        preprocess_sample(f_orig, x);
        ccw_extraer(v, f_nuevo);
        if (memcmp(f_orig, f_nuevo, sizeof(f_orig))) dif_f++;
        if ((svm_predict(x) >= 0) != (svm_decision(f_nuevo) >= 0)) dif_d++;
        printf("%.6f", svm_decision(f_nuevo));
        for (i = 0; i < 30; i++) printf(" %d", (int)(f_nuevo[i] * 32768.0f));
        printf("\n");
        n++;
    }
fin:
    fprintf(stderr, "ventanas: %d | caracteristicas distintas: %d | decisiones distintas: %d\n", n, dif_f, dif_d);
    return n == 0 || dif_f || dif_d;
}
