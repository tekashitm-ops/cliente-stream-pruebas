#include "LPSonidoPasos.h"

#include <string.h>

lp_so_cual lp_so_menu(const lp_mn_estado *antes, const lp_mn_estado *ahora, lp_mn_suceso suceso)
{
    const bool otra = antes->fase != ahora->fase;

    switch (suceso) {
    case LP_MN_ETAPA:
    case LP_MN_IMAGEN:
    case LP_MN_NADA:
    case LP_MN_ENTENDIDO: /* la ayuda no es el menú, y ya se ve el juego detrás */
    case LP_MN_ACABA:
    case LP_MN_FIN:
        return LP_SO_NADA;
    case LP_MN_FALLO:
        return otra && ahora->fase == LP_MN_AVISO ? LP_SO_ERROR : LP_SO_NADA;
    case LP_MN_DECIR:
        return otra ? LP_SO_ERROR : LP_SO_NADA;
    case LP_MN_AVISAR_WEB:
    case LP_MN_PREGUNTAR_WEB:
        return otra ? LP_SO_DIALOGO : LP_SO_NADA;
    case LP_MN_WEB_SI:
        return otra ? LP_SO_SI : LP_SO_NADA;
    case LP_MN_RED:
        return antes->red == ahora->red ? LP_SO_NADA : ahora->red ? LP_SO_ENCIENDE : LP_SO_APAGA;
    case LP_MN_MARCAR_ALTA:
    case LP_MN_MARCAR_ESTANDAR:
        return ahora->fase == LP_MN_RESOLUCION ? LP_SO_ACEPTAR : LP_SO_NADA;
    case LP_MN_GUARDAR:
        return antes->tarjetas != ahora->tarjetas ? LP_SO_ACEPTAR : LP_SO_NADA;
    case LP_MN_BOTON:
    case LP_MN_PEDIR:
        return !otra ? LP_SO_NADA : ahora->fase == LP_MN_MENU ? LP_SO_MENU_ABRE : LP_SO_MENU_CIERRA;
    case LP_MN_ATRAS:
        if (!otra || antes->fase == LP_MN_AYUDA || antes->fase == LP_MN_AJUSTANDO) /* los ajustes ya lo han dicho */
            return LP_SO_NADA;
        return antes->fase == LP_MN_MENU ? LP_SO_MENU_CIERRA : LP_SO_VOLVER;
    default:
        if (!otra)
            return LP_SO_NADA;
        return antes->fase == LP_MN_CONECTANDO ? LP_SO_VOLVER : LP_SO_ACEPTAR; /* conectando solo hay «Cancelar» */
    }
}

lp_so_como lp_so_como_ajustes(lp_aj_boton boton)
{
    return boton == LP_AJ_ACEPTAR ? LP_SO_AL_ACEPTAR : boton == LP_AJ_VOLVER ? LP_SO_AL_VOLVER : LP_SO_AL_MOVER;
}

lp_so_cual lp_so_ajustes(const lp_aj_estado *antes, const lp_aj_estado *ahora, lp_aj_orden orden, double brillo,
                         lp_so_como como)
{
    if (orden.que == LP_AJ_SALIR)
        return LP_SO_VOLVER;
    if (orden.que == LP_AJ_PONER_BRILLO)
        return orden.valor != brillo ? LP_SO_DESLIZA : LP_SO_NADA;
    if (antes->pregunta == LP_AJ_SIN_PREGUNTA && ahora->pregunta != LP_AJ_SIN_PREGUNTA)
        return LP_SO_DIALOGO;
    if (antes->pregunta != LP_AJ_SIN_PREGUNTA) {
        if (ahora->pregunta == LP_AJ_SIN_PREGUNTA)
            return orden.que != LP_AJ_NADA ? LP_SO_SI : LP_SO_NO;
        return antes->foco_boton != ahora->foco_boton ? LP_SO_MOVER : LP_SO_NADA;
    }
    if (orden.que != LP_AJ_NADA || ahora->n > antes->n)
        return LP_SO_ACEPTAR; /* elegir en una lista también vuelve atrás, pero es elegir */
    if (ahora->n < antes->n)
        return LP_SO_VOLVER;
    if (antes->pila[antes->n - 1].foco == ahora->pila[ahora->n - 1].foco)
        return LP_SO_NADA;
    return como == LP_SO_AL_ACEPTAR ? LP_SO_ACEPTAR : LP_SO_MOVER;
}

/* Lo escrito. Borrar es quitar un trozo; cambiar una palabra por la que se sugiere, aunque sea más corta, es escribir. */
static lp_so_cual escrito(const char *antes, const char *ahora)
{
    const size_t eran = strlen(antes), son = strlen(ahora);
    size_t igual = 0;

    if (strcmp(antes, ahora) == 0)
        return LP_SO_NADA;
    while (igual < son && antes[igual] == ahora[igual])
        igual++;
    return son < eran && strcmp(antes + eran - (son - igual), ahora + igual) == 0 ? LP_SO_BORRA : LP_SO_TECLA;
}

/* Mantener una tecla quita la letra que acaba de poner: no es borrar. */
static bool desplegado(const lp_te_estado *antes, const lp_te_estado *ahora)
{
    return antes->abierta == 0 && ahora->abierta != 0;
}

/* Las teclas que no escriben: ⇧, SYM, AB12 y las flechas del cursor suenan a tecla. Ir por las opciones de una o por las
 * páginas de sugerencias, a moverse. [APROX]: en la fuente no se oye ninguna de ellas. */
static lp_so_cual tecleado(const lp_te_estado *antes, const lp_te_estado *ahora)
{
    if (antes->capa != ahora->capa || antes->detras != ahora->detras)
        return LP_SO_TECLA;
    return antes->abierta != ahora->abierta || antes->opcion != ahora->opcion || antes->pagina != ahora->pagina ? LP_SO_TECLA_MOVER
                                                                                                               : LP_SO_NADA;
}

lp_so_cual lp_so_hoja(const lp_pm_datos *antes, const lp_pm_datos *ahora, bool hay, lp_em_accion accion, lp_so_como como)
{
    if (antes->vista.aviso) {
        if (hay) /* con un solo botón, «Aceptar» es que sí */
            return como == LP_SO_AL_VOLVER || (accion == LP_EM_LEIDO && antes->vista.n > 1) ? LP_SO_NO : LP_SO_SI;
        return antes->foco_aviso != ahora->foco_aviso ? LP_SO_MOVER : LP_SO_NADA;
    }
    const lp_so_cual letra = desplegado(&antes->teclado, &ahora->teclado) ? LP_SO_TECLA_MOVER : escrito(antes->texto, ahora->texto);
    if (letra != LP_SO_NADA)
        return letra;
    if (hay)
        return accion == LP_EM_VOLVER || accion == LP_EM_CANCELAR ? LP_SO_VOLVER : LP_SO_ACEPTAR;
    if (ahora->vista.pagina == LP_EM_TECLADO && tecleado(&antes->teclado, &ahora->teclado) != LP_SO_NADA)
        return tecleado(&antes->teclado, &ahora->teclado);
    if (antes->foco == ahora->foco && antes->foco_pegar == ahora->foco_pegar)
        return LP_SO_NADA;
    return ahora->vista.pagina == LP_EM_TECLADO ? LP_SO_TECLA_MOVER : LP_SO_MOVER;
}

lp_so_cual lp_so_hoja_sale(const lp_em_vista *antes, const lp_em_vista *ahora)
{
    if (ahora->aviso)
        return !antes->aviso || antes->mensaje != ahora->mensaje ? LP_SO_ERROR : LP_SO_NADA;
    if (ahora->pagina == LP_EM_TECLADO && (antes->titulo == NULL || antes->pagina != LP_EM_TECLADO))
        return LP_SO_TECLADO;
    return LP_SO_NADA;
}

lp_so_cual lp_so_juegos(const lp_je_datos *antes, const lp_je_datos *ahora, lp_so_como como)
{
    if (antes->ventana.n > 0) {
        if (como == LP_SO_AL_VOLVER)
            return LP_SO_NO;
        return antes->foco_ventana != ahora->foco_ventana ? LP_SO_MOVER : LP_SO_NADA;
    }
    if (antes->pagina != ahora->pagina || antes->escribiendo != ahora->escribiendo || antes->orden != ahora->orden) {
        if (como == LP_SO_AL_VOLVER)
            return LP_SO_VOLVER;
        return ahora->escribiendo && !antes->escribiendo ? LP_SO_TECLADO : LP_SO_ACEPTAR;
    }
    const lp_so_cual letra = desplegado(&antes->teclado, &ahora->teclado) ? LP_SO_TECLA_MOVER : escrito(antes->busca, ahora->busca);
    if (letra != LP_SO_NADA)
        return letra;
    if (ahora->escribiendo && tecleado(&antes->teclado, &ahora->teclado) != LP_SO_NADA)
        return tecleado(&antes->teclado, &ahora->teclado);
    if (antes->foco.que == ahora->foco.que && antes->foco.indice == ahora->foco.indice)
        return LP_SO_NADA;
    return ahora->foco.que == LP_JE_TECLA ? LP_SO_TECLA_MOVER : LP_SO_MOVER;
}

lp_so_cual lp_so_juegos_acepta(const lp_je_datos *antes, const lp_je_datos *ahora, lp_je_sitio sitio, lp_je_fin fin,
                               size_t cual)
{
    if (fin == LP_JE_JUEGO || fin == LP_JE_JUGAR)
        return LP_SO_ACEPTAR;
    if (fin == LP_JE_CONTESTA) /* con un solo botón, es haberlo leído */
        return antes->ventana.n == 1 || antes->ventana.botones[cual].accion != LP_JU_VOLVER ? LP_SO_SI : LP_SO_NO;
    return lp_so_juegos(antes, ahora, sitio.que == LP_JE_ATRAS ? LP_SO_AL_VOLVER : LP_SO_AL_ACEPTAR);
}

lp_so_cual lp_so_fallo(LPClave error)
{
    return error != LP_T_NINGUNO ? LP_SO_ERROR : LP_SO_NADA;
}
