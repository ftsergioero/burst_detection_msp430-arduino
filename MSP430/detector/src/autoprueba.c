#include <stddef.h>
#include "autoprueba.h"
#include "detector.h"
#include "grabaciones.h"
#include "serie.h"

/* Mensaje: prueba,nombre,analisis,distintos,alarma */
static int pasar(const grabacion *g)
{
    uint16_t i, analisis = 0, distintos = 0, alarma = 0;

    detector_iniciar();
    for (i = 0; i < g->n; i++) {
        if (!detector_muestra(g->muestras[i])) continue;
        if (detector_analizar()) alarma = 1;
        if (detector_ultima() != g->puntos[analisis]) distintos++;
        analisis++;
    }
    serie_texto("prueba,");
    serie_texto(g->nombre);
    serie_texto(",");
    serie_numero(analisis);
    serie_texto(",");
    serie_numero(distintos);
    serie_texto(",");
    serie_numero(alarma);
    serie_texto("\r\n");
    return distintos;
}

int autoprueba(void)
{
    uint16_t i;
    int distintos = 0;

    if (&grabaciones == NULL) return -1;
    for (i = 0; i < grabaciones.num; i++) distintos += pasar(&grabaciones.lista[i]);
    return distintos;
}
