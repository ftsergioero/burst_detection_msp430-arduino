/* Mensajes al PC por el USB de la placa: 115200 baudios, campos separados por comas. */
#ifndef SERIE_H
#define SERIE_H

#include <stdint.h>

void serie_iniciar(void);
void serie_texto(const char *s);
void serie_numero(int32_t n);

/* Ultima letra recibida, o 0 si no hay. */
char serie_leer(void);

#endif
