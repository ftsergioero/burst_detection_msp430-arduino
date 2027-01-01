/* Prueba la logica de la valvula (ARDUINO2/valvula/control.h) con un motor simulado. */
#include <cstdio>
#include "control.h"

static int fallos;
#define COMPROBAR(c) do { if (!(c)) { printf("falla linea %d: %s\n", __LINE__, #c); fallos++; } } while (0)

struct Banco {
    Control c{682, 341};
    Entradas e{0, false, false, false, 682};
    double eje = 682;
    bool motor = true, msp = true;      /* msp: retira la alarma si se le pide el rearme */

    explicit Banco(int posicion) : eje(posicion) {}

    void correr(uint32_t ms)
    {
        for (uint32_t i = 0; i < ms; i++) {
            e.ms++;
            if (msp && e.ms % 500 == 0) {
                e.latido = !e.latido;
                if (c.pedir_rearme) e.alarma = false;
            }
            if (motor) eje += c.giro * 0.28;    /* 341 cuentas en 1,2 s */
            e.posicion = (int)eje + (int)(e.ms % 3) - 1;
            c.actualizar(e);
        }
    }
};

int main()
{
    {   /* rotura, cierre y rearme */
        Banco b(682);
        b.correr(1000);
        COMPROBAR(b.c.estado == ABIERTA && b.c.hay_latido && !b.c.cerrar);
        b.e.alarma = true;
        b.correr(200);
        COMPROBAR(b.c.estado == CERRANDO && b.c.giro == -1);
        b.correr(2000);
        COMPROBAR(b.c.estado == CERRADA && b.c.giro == 0 && b.eje > 330 && b.eje < 352);
        b.correr(5000);
        COMPROBAR(b.c.estado == CERRADA);
        b.e.boton = true;
        b.correr(200);
        COMPROBAR(b.c.pedir_rearme && b.c.estado == CERRADA);
        b.e.boton = false;
        b.correr(3000);
        COMPROBAR(!b.c.pedir_rearme && !b.e.alarma && b.c.estado == ABIERTA);
    }
    {   /* si el MSP430 no retira la alarma, no se abre */
        Banco b(682);
        b.msp = false;
        b.e.alarma = true;
        b.correr(3000);
        b.e.boton = true;
        b.correr(200);
        b.e.boton = false;
        b.correr(5000);
        COMPROBAR(b.c.estado == CERRADA && b.c.cerrar && !b.c.hay_latido);
    }
    {   /* arranca cerrada: sigue cerrada hasta rearmar */
        Banco b(341);
        b.correr(4000);
        COMPROBAR(b.c.estado == CERRADA);
        b.e.boton = true;
        b.correr(100);
        b.e.boton = false;
        b.correr(3000);
        COMPROBAR(b.c.estado == ABIERTA);
    }
    {   /* un pico corto en la linea de alarma no cierra */
        Banco b(682);
        b.correr(100);
        b.e.alarma = true;
        b.correr(30);
        b.e.alarma = false;
        b.correr(500);
        COMPROBAR(b.c.estado == ABIERTA && !b.c.cerrar);
    }
    {   /* motor atascado: para, avisa y se recupera al rearmar */
        Banco b(682);
        b.motor = false;
        b.e.alarma = true;
        b.correr(7000);
        COMPROBAR(b.c.estado == ATASCADA && b.c.giro == 0);
        b.motor = true;
        b.e.boton = true;
        b.correr(100);
        b.e.boton = false;
        b.correr(4000);
        COMPROBAR(b.c.estado == ABIERTA);
    }
    printf("valvula: %s\n", fallos ? "FALLA" : "bien");
    return fallos != 0;
}
