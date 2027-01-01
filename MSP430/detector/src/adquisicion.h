/* Lectura continua del sensor de presion en P3.0 (A12, J3.23). */
#ifndef ADQUISICION_H
#define ADQUISICION_H

void adquisicion_iniciar(void);

/* Duerme hasta que hay 0,5 s de senal nueva. */
void adquisicion_esperar(void);

/* 1 si el sensor ha estado conectado durante los ultimos 2 s. */
int adquisicion_hay_sensor(void);

#endif
