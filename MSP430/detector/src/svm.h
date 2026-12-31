/* Clasificador SVM con kernel RBF. */
#ifndef SVM_H
#define SVM_H

/* Valor de decision para 30 caracteristicas sin escalar: >= 0 es rotura. */
float svm_decision(const float *caract);

/* 1 = rotura, 0 = normal. */
int svm_es_rotura(const float *caract);

#endif
