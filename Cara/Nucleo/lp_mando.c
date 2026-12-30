#include "lp_mando.h"

bool lp_bm_menu(bool menu, bool opciones, bool l1, bool r1)
{
    return menu && !opciones && !l1 && !r1;
}

bool lp_bm_opciones(bool menu, bool opciones, bool l1, bool r1)
{
    return opciones && !menu && !l1 && !r1;
}

bool lp_bm_suelta_menu(lp_bm_rayas *estado, bool menu, bool otros)
{
    const bool soltado = estado->pulsado && !menu;
    if (menu && !estado->pulsado)
        estado->solo = true;
    estado->pulsado = menu;
    estado->solo = estado->solo && !otros;
    return soltado && estado->solo;
}
