#include "lp_lienzo.h"

#include <math.h>

/* Escrito así para que un NaN tampoco pase. */
static bool margen_vale(double margen)
{
    return margen >= 0;
}

bool lp_lienzo_calcular(double ancho, double alto, lp_margenes margenes, lp_modo_lienzo modo, lp_lienzo *lienzo)
{
    if (!(ancho > 0 && alto > 0 && isfinite(ancho) && isfinite(alto)))
        return false;
    if (!(margen_vale(margenes.izquierda) && margen_vale(margenes.arriba) &&
          margen_vale(margenes.derecha) && margen_vale(margenes.abajo) &&
          margenes.izquierda + margenes.derecha < ancho && margenes.arriba + margenes.abajo < alto))
        return false;

    lp_lienzo l;
    l.escala = fmin(ancho / LP_LIENZO_ANCHO, alto / LP_LIENZO_ALTO);
    l.ancho = modo == LP_LIENZO_LLENAR ? ancho / l.escala : LP_LIENZO_ANCHO;
    l.alto = modo == LP_LIENZO_LLENAR ? alto / l.escala : LP_LIENZO_ALTO;
    l.x = (ancho - l.ancho * l.escala) / 2;
    l.y = (alto - l.alto * l.escala) / 2;

    /* La zona segura de la pantalla, pasada al lienzo y recortada a él. */
    double izquierda = fmax((margenes.izquierda - l.x) / l.escala, 0);
    double arriba = fmax((margenes.arriba - l.y) / l.escala, 0);
    double derecha = fmin((ancho - margenes.derecha - l.x) / l.escala, l.ancho);
    double abajo = fmin((alto - margenes.abajo - l.y) / l.escala, l.alto);
    l.seguro = (lp_rect){ izquierda, arriba, fmax(derecha - izquierda, 0), fmax(abajo - arriba, 0) };

    *lienzo = l;
    return true;
}

void lp_lienzo_agrandar(lp_lienzo *l, double factor)
{
    if (!(factor > 0 && isfinite(factor)))
        return;
    l->escala *= factor;
    l->ancho /= factor;
    l->alto /= factor;
    l->seguro = (lp_rect){ l->seguro.x / factor, l->seguro.y / factor, l->seguro.ancho / factor, l->seguro.alto / factor };
}

void lp_lienzo_a_pantalla(const lp_lienzo *lienzo, double *x, double *y)
{
    *x = lienzo->x + *x * lienzo->escala;
    *y = lienzo->y + *y * lienzo->escala;
}

void lp_lienzo_desde_pantalla(const lp_lienzo *lienzo, double *x, double *y)
{
    *x = (*x - lienzo->x) / lienzo->escala;
    *y = (*y - lienzo->y) / lienzo->escala;
}
