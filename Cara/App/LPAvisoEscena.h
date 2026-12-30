/* El aviso de la fuente cuando se corta la partida: lo de detrás se oscurece y sube una franja con el texto y uno o dos
 * botones (D1, 1:07-1:16). Qué se dice y qué hace cada botón, LPMenuPasos; aquí, dónde va cada cosa.
 * En C para probarlo en Linux (tests/test_aviso.py) y verlo sin simulador (tools/fidelidad/maqueta_aviso.py). */
#ifndef LP_AVISO_ESCENA_H
#define LP_AVISO_ESCENA_H

#include "LPEscena.h"
#include "LPMenuPasos.h"

#define LP_AV_LINEAS 4
#define LP_AV_BOTONES 2
#define LP_AV_PIEZAS (1 + LP_AV_LINEAS + 2 * LP_AV_BOTONES)

typedef struct {
    double velo;                    /* cuánto negro lleva lo de detrás */
    double franja;                  /* dónde empieza; llega hasta el borde de abajo */
    lp_pieza piezas[LP_AV_PIEZAS];  /* la franja y lo suyo */
    size_t n;
    lp_pieza foco;                  /* el anillo */
    lp_toque toques[LP_AV_BOTONES]; /* por el orden de los botones de la vista */
    size_t toques_n;
} lp_av_escena;

/* El primer botón de «vista» va a la derecha, en blanco. «puntos»: cuántos puntos de pantalla mide uno del lienzo. */
void lp_av_componer(const lp_mn_vista *vista, size_t foco, const lp_lienzo *lienzo, double puntos, lp_es_medidor medir,
                    void *quien, lp_av_escena *escena);

/* Un mensaje sin título, para los avisos que van dentro de otra escena («Emparejar» y «Juegos»): crece hacia arriba, con la
 * última línea siempre a la misma altura. */
typedef struct {
    double franja;     /* dónde empieza */
    double base;       /* la de la última línea */
    double linea, ancho, mayuscula;
} lp_av_solo;
size_t lp_av_lineas(const char *mensaje, lp_es_medidor medir, void *quien);
/* «lineas»: 0 vale como 1. «abajo»: cuánto corre lo de abajo en esa pantalla (lp_es_correr). */
lp_av_solo lp_av_sin_titulo(size_t lineas, double abajo);

/* A qué botón va el foco de los «n»; si no hay más por ahí, se queda. */
size_t lp_av_mover(size_t foco, size_t n, lp_dir direccion);

#endif
