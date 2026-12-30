/* Qué hay dibujado en los ajustes y dónde: cabecera, casillas, filas, listas, texto de las licencias y diálogo.
 * Qué filas hay y qué hacen lo decide LPAjustesPasos. En C para probarlo en Linux (tests/test_ajustes_escena.py) y
 * verlo sin simulador (tools/fidelidad/maqueta_ajustes.py). Todo va en puntos del lienzo de lp_es_lienzo, el mismo de
 * la pantalla de inicio. LPAjustesVista solo pinta lo que sale de aquí; los números son de la piel. */
#ifndef LP_AJUSTES_ESCENA_H
#define LP_AJUSTES_ESCENA_H

#include "LPAjustesPasos.h"
#include "LPEscena.h"

typedef struct {
    double x, y, ancho, alto;
} lp_ae_caja;

#define LP_AE_VOLVER ((size_t)-1) /* el círculo de la cabecera */

typedef struct {
    size_t indice;      /* de las filas, de los botones del diálogo, o LP_AE_VOLVER */
    lp_ae_caja caja;    /* nunca menos de 44 puntos de pantalla */
    bool fijo;          /* no sube con la lista */
} lp_ae_toque;

#define LP_AE_SIN ((size_t)-1)

#define LP_AE_CIRCULO 3
#define LP_AE_PIEZAS 720 /* tres por fila, y lo de la página */
#define LP_AE_DIALOGO 8
#define LP_AE_TOQUES (LP_AJ_FILAS + 1)

typedef struct {
    lp_pieza circulo[LP_AE_CIRCULO], titulo; /* la cabecera, en grande */
    double izquierda;                        /* lo que se corre la cabecera en este lienzo */
    double banda, banda_alfa;                /* por encima de «banda» la lista no se ve */
    /* Lo de la página, sin subir. */
    lp_pieza piezas[LP_AE_PIEZAS];
    size_t n;
    bool hay_foco;
    lp_pieza foco;                           /* el anillo */
    double sube, tope;                       /* cuánto sube la lista para que se vea el foco, y cuánto puede como mucho */
    lp_ae_caja brillo;                       /* la barra, para moverla con el dedo; ancho 0 = no hay */
    double brillo_tirador;
    lp_ae_toque toques[LP_AE_TOQUES];
    size_t toques_n;
    /* El diálogo, ya en su sitio. */
    bool dialogo;
    double franja;                           /* dónde empieza; llega hasta el borde de abajo */
    uint32_t franja_colores[3];              /* de izquierda a derecha */
    double velo;
    lp_pieza suyas[LP_AE_DIALOGO];
    size_t suyas_n;
    lp_pieza suyo_foco;
    size_t marca; /* de «piezas», la de lo elegido en la lista, o LP_AE_SIN */
} lp_ae_escena;

/* «puntos»: cuántos puntos de pantalla mide uno del lienzo. */
void lp_ae_componer(const lp_aj_vista *vista, const lp_lienzo *lienzo, double puntos, lp_es_medidor medir, void *quien,
                    lp_ae_escena *escena);

/* Si lo pintado es lo mismo. El foco va aparte. */
bool lp_ae_igual(const lp_ae_escena *a, const lp_ae_escena *b);

/* La cabecera con la lista subida «sube»: cuánto se mueve cada cosa desde su sitio en grande. */
typedef struct {
    double circulo_y;
    double titulo_x, titulo_y, titulo_escala; /* se encoge desde titulo.x y el centro de sus mayúsculas */
    double banda;                             /* opacidad del velo blanco */
} lp_ae_cabecera;
lp_ae_cabecera lp_ae_cabecera_en(const lp_ae_escena *escena, double sube);

/* La barra de desplazamiento con la lista subida «sube». La opacidad es la de su tope; cuándo se ve, lp_barra_luz. */
lp_pieza lp_ae_rollo(const lp_lienzo *lienzo, double sube, double tope);

/* Lo que vale la barra del brillo con el dedo en «x». */
double lp_ae_brillo_en(const lp_ae_escena *escena, double x);

/* El texto de las licencias. */
typedef struct {
    double x, ancho;     /* la columna */
    double primera;      /* centro de la primera línea */
    double linea, mayuscula;
    uint32_t color;
} lp_ae_parrafo;
lp_ae_parrafo lp_ae_parrafo_en(const lp_lienzo *lienzo);

/* El fondo entero en RGBA, «ancho» x «alto» píxeles. */
void lp_ae_fondo_pintar(uint8_t *rgba, size_t ancho, size_t alto, const lp_lienzo *lienzo);

#endif
