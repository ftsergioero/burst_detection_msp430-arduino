/* Logica de la valvula, sin Arduino.h para poder probarla en el PC. */
#ifndef CONTROL_H
#define CONTROL_H

#include <stdint.h>

enum Estado { ABIERTA, CERRANDO, CERRADA, ABRIENDO, ATASCADA };

struct Entradas {
    uint32_t ms;
    bool alarma;            /* linea del MSP430 */
    bool latido;            /* linea del MSP430: cambia cada 0,5 s */
    bool boton;
    int posicion;           /* potenciometro */
};

class Control {
public:
    static const int TOLERANCIA = 6;            /* se para a esta distancia del objetivo */
    static const int HOLGURA = 15;              /* y no se vuelve a mover hasta esta otra */
    static const uint32_t ATASCO_MS = 6000;
    static const uint32_t SIN_LATIDO_MS = 2000;
    static const uint32_t REBOTE_MS = 50;

    Estado estado;
    int8_t giro;            /* -1, 0 o 1: hacia donde debe moverse la posicion */
    bool pedir_rearme;      /* poner a masa la linea de rearme */
    bool hay_latido;
    bool cerrar;            /* rotura sin rearmar */

    /* Al arrancar, si la valvula estaba cerrada, sigue cerrada hasta que se rearme. */
    Control(int abierta, int cerrada) :
        estado(ABIERTA), giro(0), pedir_rearme(false), hay_latido(false), cerrar(false),
        abierta_(abierta), cerrada_(cerrada), t_latido_(0), t_mueve_(0), t_alarma_(0), t_boton_(0),
        latido_(false), primera_(true) {}

    void actualizar(const Entradas &e)
    {
        if (primera_) {
            cerrar = lejos(e.posicion, abierta_) > lejos(e.posicion, cerrada_);
            latido_ = e.latido;
            t_latido_ = e.ms - SIN_LATIDO_MS;
            t_alarma_ = t_boton_ = e.ms;
            primera_ = false;
        }
        if (e.latido != latido_) {
            latido_ = e.latido;
            t_latido_ = e.ms;
        }
        hay_latido = e.ms - t_latido_ < SIN_LATIDO_MS;

        if (!e.alarma) t_alarma_ = e.ms;
        if (!e.boton) t_boton_ = e.ms;
        bool alarma = e.ms - t_alarma_ >= REBOTE_MS;
        bool boton = e.ms - t_boton_ >= REBOTE_MS;

        if (alarma && !pedir_rearme) cerrar = true;
        if (boton && (cerrar || estado == ATASCADA)) {
            pedir_rearme = true;
            if (estado == ATASCADA) parar(cerrar ? CERRADA : ABIERTA);
        }
        /* Solo se abre cuando el MSP430 ha retirado la alarma. */
        if (pedir_rearme && !e.alarma && !boton) {
            pedir_rearme = false;
            cerrar = false;
        }
        mover(e);
    }

private:
    int abierta_, cerrada_;
    uint32_t t_latido_, t_mueve_, t_alarma_, t_boton_;
    bool latido_, primera_;

    static int lejos(int a, int b) { return a > b ? a - b : b - a; }

    void parar(Estado e)
    {
        giro = 0;
        estado = e;
    }

    void mover(const Entradas &e)
    {
        int objetivo = cerrar ? cerrada_ : abierta_;
        Estado moviendo = cerrar ? CERRANDO : ABRIENDO;

        if (estado == ATASCADA) return;
        if (lejos(e.posicion, objetivo) <= (giro ? TOLERANCIA : HOLGURA)) {
            parar(cerrar ? CERRADA : ABIERTA);
            return;
        }
        if (estado != moviendo) {
            estado = moviendo;
            t_mueve_ = e.ms;
        }
        giro = e.posicion < objetivo ? 1 : -1;
        if (e.ms - t_mueve_ > ATASCO_MS) parar(ATASCADA);
    }
};

#endif
