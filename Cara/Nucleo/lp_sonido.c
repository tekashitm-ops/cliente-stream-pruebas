#include "lp_sonido.h"

#include <math.h>
#include <stddef.h>

static const struct {
    const char *archivo;
    int voces;
} SONIDOS[LP_SO_CUANTOS] = {
    [LP_SO_MOVER] = { "lp_so_mover", 3 },
    [LP_SO_TECLA_MOVER] = { "lp_so_tecla_mover", 3 },
    [LP_SO_DESLIZA] = { "lp_so_desliza", 3 },
    [LP_SO_TECLA] = { "lp_so_tecla", 3 },
    [LP_SO_BORRA] = { "lp_so_borra", 3 },
    [LP_SO_VOLVER] = { "lp_so_volver", 1 },
    [LP_SO_ACEPTAR] = { "lp_so_aceptar", 1 },
    [LP_SO_PESTANA] = { "lp_so_pestana", 1 },
    [LP_SO_ENCIENDE] = { "lp_so_enciende", 1 },
    [LP_SO_APAGA] = { "lp_so_apaga", 1 },
    [LP_SO_NO] = { "lp_so_no", 1 },
    [LP_SO_SI] = { "lp_so_si", 1 },
    [LP_SO_MENU_CIERRA] = { "lp_so_menu_cierra", 1 },
    [LP_SO_MENU_ABRE] = { "lp_so_menu_abre", 1 },
    [LP_SO_TECLADO] = { "lp_so_teclado", 1 },
    [LP_SO_DIALOGO] = { "lp_so_dialogo", 1 },
    [LP_SO_ERROR] = { "lp_so_error", 1 },
    [LP_SO_ARRANQUE] = { "lp_so_arranque", 1 },
};

static bool hay(lp_so_cual cual)
{
    return cual > LP_SO_NADA && cual < LP_SO_CUANTOS;
}

const char *lp_so_archivo(lp_so_cual cual)
{
    return hay(cual) ? SONIDOS[cual].archivo : NULL;
}

int lp_so_voces(lp_so_cual cual)
{
    return hay(cual) ? SONIDOS[cual].voces : 0;
}

bool lp_so_toca(lp_so_turno *t, lp_so_cual cual, double ahora, lp_so_cual *corta)
{
    const bool juntos = t->ultimo != LP_SO_NADA && ahora - t->cuando < LP_SO_JUNTOS;

    *corta = LP_SO_NADA;
    if (!hay(cual) || (juntos && cual <= t->ultimo))
        return false;
    if (juntos)
        *corta = t->ultimo;
    t->ultimo = cual;
    t->cuando = ahora;
    return true;
}

lp_so_cual lp_so_barra(double antes, double ahora)
{
    return floor(antes * LP_SO_PASOS_BARRA + 0.5) != floor(ahora * LP_SO_PASOS_BARRA + 0.5) ? LP_SO_DESLIZA : LP_SO_NADA;
}
