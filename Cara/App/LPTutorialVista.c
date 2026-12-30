#include "LPTutorialVista.h"
#include "../Piel/lp_piel_tutorial.h"

#include <string.h>

/* [TXT-trad], menos para qué sirve: esa frase es la de la fuente en español (docs/fuentes/candidatos.md, C1). */
#define TXT_TITULO  "Menú rápido"
#define TXT_PARA    "Ve al menú rápido para cambiar la configuración fácilmente."
#define TXT_ABRIR   "Para abrir el menú rápido, pulsa el botón naranja del Backbone."
#define TXT_RESERVA "Si no responde, desliza el dedo desde el borde izquierdo de la pantalla, o pulsa a la vez el botón de las tres rayas, el de los tres puntos (···), L1 y R1."
#define TXT_CERRAR  "Para cerrarlo, pulsa el botón naranja o el B (o el círculo), o toca fuera del menú rápido."

lp_tu_paso lp_tu_sigue(lp_tu_paso paso, lp_tu_suceso suceso)
{
    switch (paso) {
    case LP_TU_ABRIR:
    case LP_TU_RESERVA:
        if (lp_tu_sabe(suceso) || suceso == LP_TU_MENU)
            return LP_TU_CERRAR;
        if (paso == LP_TU_ABRIR)
            return suceso == LP_TU_TARDA ? LP_TU_RESERVA : paso;
        /* Sin esto, si nada de lo anterior llegara, no se podría entrar en la app. */
        return suceso == LP_TU_TOCAR ? LP_TU_CERRAR : paso;
    case LP_TU_CERRAR:
        return suceso == LP_TU_CENTRAL || suceso == LP_TU_ATRAS ? LP_TU_FIN : paso;
    case LP_TU_FIN:
    default:
        return paso;
    }
}

bool lp_tu_sabe(lp_tu_suceso suceso)
{
    return suceso == LP_TU_CENTRAL || suceso == LP_TU_OTRA;
}

static lp_pieza *poner(lp_escena *e, lp_es_grupo grupo, const char *que, double x, double base, double mayuscula)
{
    lp_pieza *p = &e->piezas[e->n++];

    memset(p, 0, sizeof *p);
    p->que = LP_PZ_TEXTO;
    p->grupo = grupo;
    p->x = x;
    p->y = base;
    p->alfa = 1;
    p->color = 0xffffff;
    strncpy(p->texto, que, LP_ES_TEXTO - 1);
    p->mayuscula = mayuscula;
    p->letra = LP_LETRA_FINA;
    p->ancla = -1;
    return p;
}

void lp_tu_componer(lp_tu_paso paso, const lp_es_datos *d, const lp_lienzo *l, lp_escena *e)
{
    const bool con_menu = paso == LP_TU_CERRAR || paso == LP_TU_FIN;
    const char *const textos[] = { con_menu ? TXT_CERRAR : TXT_PARA, TXT_ABRIR, TXT_RESERVA };
    const int n = con_menu ? 1 : paso == LP_TU_RESERVA ? 3 : 2;
    double dx, dy;

    lp_escena_barra(d, l, e, &dx, &dy);
    if (paso == LP_TU_CERRAR)
        e->n = 0;
    poner(e, LP_GR_PESTANAS, TXT_TITULO, LP_PIEL_TUTORIAL_TITULO_X + dx, LP_PIEL_TUTORIAL_TITULO_BASE + dy,
          LP_PIEL_TUTORIAL_TITULO_MAYUSCULA);
    /* A la misma distancia del centro que en la fuente. */
    const double base = LP_PIEL_TUTORIAL_TEXTO_BASE - LP_LIENZO_ALTO / 2 + l->seguro.y + l->seguro.alto / 2;
    for (int i = 0; i < n; i++) {
        lp_pieza *p = poner(e, con_menu ? LP_GR_ENTRANTE : LP_GR_CUERPO, textos[i], LP_PIEL_TUTORIAL_TEXTO_X + dx,
                            base + i * LP_PIEL_TUTORIAL_PARRAFO, LP_PIEL_TUTORIAL_TEXTO_MAYUSCULA);
        p->ancho = con_menu ? LP_PIEL_TUTORIAL_ANCHO_CON_MENU : LP_PIEL_TUTORIAL_ANCHO;
        p->linea = LP_PIEL_TUTORIAL_LINEA;
    }
}

void lp_tu_cuando(lp_tu_cambio cambio, double *desde, double *hasta)
{
    static const double tramos[][2] = { LP_PIEL_TUTORIAL_BARRA_SALE, LP_PIEL_TUTORIAL_PASO_1_SALE,
                                        LP_PIEL_TUTORIAL_PASO_2_ENTRA, LP_PIEL_TUTORIAL_BARRA_VUELVE,
                                        LP_PIEL_TUTORIAL_PAGINA_SALE };
    *desde = tramos[cambio][0];
    *hasta = tramos[cambio][1];
}
