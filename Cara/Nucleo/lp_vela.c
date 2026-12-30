#include "lp_vela.h"

void lp_vela_pulsado(lp_vela *v, double ahora)
{
    v->hasta = ahora + LP_VELA;
}

void lp_vela_mientras(lp_vela *v, lp_vela_motivo motivo, bool si)
{
    if (si)
        v->motivos |= (unsigned)motivo;
    else
        v->motivos &= ~(unsigned)motivo;
}

void lp_vela_soltar(lp_vela *v)
{
    v->hasta = 0;
    v->motivos = 0;
}

bool lp_vela_encendida(const lp_vela *v, double ahora)
{
    return v->motivos != 0 || ahora < v->hasta;
}

bool lp_vela_decir(lp_vela *v, double ahora)
{
    const bool antes = v->puesta;
    v->puesta = lp_vela_encendida(v, ahora);
    return v->puesta || antes;
}
