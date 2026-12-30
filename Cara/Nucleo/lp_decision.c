#include "lp_decision.h"

static lp_decision decision(lp_accion accion, uint32_t juego, uint32_t cerrar)
{
    lp_decision d = { accion, juego, cerrar };
    return d;
}

bool lp_falta_permiso(const lp_estado *estado)
{
    /* Si el PC contesta es que se llega a él (por ejemplo, por una VPN): entonces no falta nada. */
    return estado->sin_permiso && (estado->pc == LP_PC_APAGADO || estado->pc == LP_PC_BUSCANDO);
}

/* Lo que hay que resolver antes de poder abrir nada; false si el PC ya está listo. */
static bool falta_algo(const lp_estado *estado, uint32_t juego, lp_decision *d)
{
    if (lp_falta_permiso(estado)) {
        *d = decision(LP_SIN_PERMISO, juego, 0);
        return true;
    }
    switch (estado->pc) {
    case LP_PC_LISTO:
        if (!estado->cerrando)
            return false;
        *d = decision(LP_ESPERAR, juego, 0); /* lo abierto está a punto de dejar de estarlo */
        return true;
    case LP_PC_APAGADO:
        *d = decision(estado->puede_encender ? LP_ENCENDER : LP_NO_SE_ENCIENDE, juego, 0);
        return true;
    case LP_PC_SIN_EMPAREJAR:
        *d = decision(LP_EMPAREJAR, juego, 0);
        return true;
    case LP_PC_BUSCANDO:
    default:
        *d = decision(LP_ESPERAR, juego, 0);
        return true;
    }
}

lp_decision lp_decidir_juego(const lp_estado *estado, uint32_t juego)
{
    lp_decision d;

    if (juego == 0)
        return decision(LP_NADA, 0, 0);
    if (falta_algo(estado, juego, &d))
        return d;
    if (estado->abierto == 0)
        return decision(LP_LANZAR, juego, 0);
    if (estado->abierto == juego)
        return decision(LP_REANUDAR, juego, 0);
    /* En el escritorio no hay partida que perder. */
    if (estado->abierto == estado->escritorio)
        return decision(LP_CERRAR_Y_LANZAR, juego, estado->abierto);
    return decision(LP_PREGUNTAR, juego, estado->abierto);
}

lp_decision lp_decidir_conectar(const lp_estado *estado)
{
    lp_decision d;

    if (falta_algo(estado, 0, &d))
        return d;
    if (estado->abierto != 0)
        return decision(LP_REANUDAR, estado->abierto, 0);
    if (estado->escritorio == 0)
        return decision(LP_PEDIR_LISTA, 0, 0);
    return decision(LP_LANZAR, estado->escritorio, 0);
}
