/* Los juegos tal como los enseña la app: del PC o de la nube, en su orden, y buscados por su nombre. C portable. */
#ifndef LP_CATALOGO_H
#define LP_CATALOGO_H

#include "lp_web.h"

typedef enum {
    LP_CT_CARGANDO, /* aún puede llegar */
    LP_CT_PUESTA,
    LP_CT_SIN       /* no hay o no se abre: en su hueco va el nombre */
} lp_ct_caratula;

typedef struct {
    uint32_t numero;
    bool nube;
    lp_ct_caratula caratula;
    char nombre[LP_NOMBRE_MAX]; /* sin la marca de nube */
    char codigo[LP_WB_CODIGO];  /* el de su dirección, en los guardados de la web que lo dicen (lp_wb_codigo); o vacío */
} lp_ct_juego;

/* Los del PC y, además, los de nube guardados. */
#define LP_CT_MAX (LP_JUEGOS_MAX + LP_WB_MAX)

/* Vacío = todo a cero. */
typedef struct {
    size_t n;
    lp_ct_juego juegos[LP_CT_MAX]; /* el jugado más reciente, primero */
} lp_catalogo;

/* La entrada del escritorio del PC, la única que se reconoce por el nombre. No es un juego: la abre «Conectar». */
bool lp_ct_es_escritorio(const char *nombre);

/* La imagen que da el PC de un juego sin carátula: una mancha gris sin nombre, siempre de estas medidas. No vale de carátula;
 * la app original la reconoce igual (UIAppView). */
bool lp_ct_es_de_relleno(double ancho, double alto);

/* Se añaden en el orden de lp_biblioteca_vista. Falso si no cabe, no tiene nombre o es el escritorio: ese no se enseña. */
bool lp_ct_anadir(lp_catalogo *c, uint32_t numero, const char *nombre, lp_ct_caratula caratula);
/* Uno de los que se abren en una web (lp_web.h): siempre es de nube, sin marca y se llame como se llame. */
bool lp_ct_anadir_web(lp_catalogo *c, uint32_t numero, const char *nombre, lp_ct_caratula caratula);

typedef enum { LP_CT_TODOS, LP_CT_DEL_PC, LP_CT_DE_NUBE } lp_ct_cuales;
typedef enum { LP_CT_RECIENTES, LP_CT_POR_NOMBRE } lp_ct_orden;

/* Qué se pide: con «busca», solo los que lo llevan en el nombre (NULL o vacío = da igual). */
typedef struct {
    lp_ct_cuales cuales;
    lp_ct_orden orden;
    const char *busca;
} lp_ct_peticion;

/* Escribe en «indices» las posiciones de c->juegos y devuelve cuántas (como mucho «max»). */
size_t lp_ct_lista(const lp_catalogo *c, lp_ct_peticion que, size_t *indices, size_t max);

/* Si el nombre lleva «busca», sin mirar mayúsculas ni tildes (la ñ, como la n), y si además empieza por ello. */
bool lp_ct_lleva(const char *nombre, const char *busca);
bool lp_ct_empieza(const char *nombre, const char *busca);

/* Lo escrito en el buscador. Sin espacios al principio ni dos seguidos. */
#define LP_CT_BUSCA 48 /* bytes, con el cero */
void lp_ct_escribir(char texto[LP_CT_BUSCA], const char *letra);
void lp_ct_borrar(char texto[LP_CT_BUSCA]); /* la última letra, entera */

#endif
