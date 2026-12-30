#include "lp_pulsar.h"

void lp_pulsar_cambio(lp_pulsar *p, double ahora)
{
    p->hasta = ahora + LP_REPOSO_CAMBIO;
}

bool lp_pulsar_cuenta(lp_pulsar *p, bool aceptar, bool cambiando, double ahora)
{
    if (cambiando)
        return false;
    p->escribiendo = false;
    if (!aceptar) {
        p->hasta = 0;
        return true;
    }
    if (ahora < p->hasta)
        return false;
    p->hasta = ahora + LP_REPOSO;
    return true;
}

bool lp_pulsar_tecla(lp_pulsar *p, double ahora)
{
    if (!p->escribiendo && !lp_pulsar_cuenta(p, true, false, ahora))
        return false;
    p->escribiendo = true;
    p->hasta = ahora + LP_REPOSO;
    return true;
}

void lp_seguido_lee(lp_seguido *s, unsigned pulsadas, double ahora)
{
    const unsigned nuevas = pulsadas & ~s->pulsadas;

    s->pulsadas = pulsadas;
    if (nuevas != 0) {
        s->cual = nuevas & (~nuevas + 1); /* una: si llegan dos a la vez, la primera de lp_dir */
        s->toca = ahora + LP_SEGUIDO_PRIMERA;
    } else if ((s->cual & pulsadas) == 0) {
        s->cual = 0;
    }
}

void lp_seguido_para(lp_seguido *s)
{
    s->cual = 0;
}

int lp_seguido_toca(lp_seguido *s, double ahora)
{
    int direccion = 0;

    if (s->cual == 0 || ahora < s->toca)
        return 0;
    s->toca += LP_SEGUIDO_RESTO;
    if (s->toca <= ahora)
        s->toca = ahora + LP_SEGUIDO_RESTO;
    while (s->cual >> direccion != 1)
        direccion++;
    return direccion;
}
