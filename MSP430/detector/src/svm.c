#include <math.h>
#include <stdint.h>
#include "svm.h"

#if defined(__TI_COMPILER_VERSION__)
#define SVM_PRAGMA(x) _Pragma(#x)
#define SVM_FRAM(var) SVM_PRAGMA(PERSISTENT(var))
#else
#define SVM_FRAM(var)
#endif
#include "svm_modelo.h"

float svm_decision(const float *caract)
{
    float x[NUM_FEATURES];
    float decision = svm_intercept;
    uint16_t i, j;

    for (j = 0; j < NUM_FEATURES; j++) {
        x[j] = (caract[j] - svm_scaler_mean[j]) / svm_scaler_scale[j];
    }
    for (i = 0; i < NUM_SV; i++) {
        float dist2 = 0.0f;
        for (j = 0; j < NUM_FEATURES; j++) {
            float dif = x[j] - svm_support_vectors[i][j];
            dist2 += dif * dif;
        }
        decision += svm_dual_coefs[i] * expf(-GAMMA * dist2);
    }
    return decision;
}

int svm_es_rotura(const float *caract)
{
    return svm_decision(caract) >= 0.0f;
}
