/* Extraccion de caracteristicas |CCW4| con wavelet Coiflet 1 en Q15 (DSPLib/LEA). */
#ifndef CCW_H
#define CCW_H

#include "DSPLib.h"

#define CCW_FS_HZ      200   /* frecuencia de muestreo del modelo */
#define CCW_VENTANA    400   /* 2 s */
#define CCW_NUM_CARACT 30

/* ventana: CCW_VENTANA muestras en Q15 CON MEDIA CERO, en la misma escala del
 * entrenamiento. caract: CCW_NUM_CARACT valores en [0, 1). */
void ccw_extraer(const _q15 *ventana, float *caract);

/* Lo mismo, con los valores en Q15 sin convertir. */
void ccw_extraer_q15(const _q15 *ventana, _q15 *caract);

#endif
