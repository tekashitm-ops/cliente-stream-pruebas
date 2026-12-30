/* Lienzo: de las medidas de 1920x1080 a la pantalla del iPhone. C portable.
 * La escala es la misma a lo ancho y a lo alto: nada se deforma ni se recorta.
 * La pantalla y los márgenes van en la misma unidad (píxeles o puntos). */
#ifndef LP_LIENZO_H
#define LP_LIENZO_H

#include <stdbool.h>

#define LP_LIENZO_ANCHO 1920.0
#define LP_LIENZO_ALTO 1080.0

typedef enum {
    LP_LIENZO_16_9,   /* 1920x1080 centrado, con franjas donde sobre */
    LP_LIENZO_LLENAR  /* el lienzo crece hasta cubrir la pantalla: hay que recolocar */
} lp_modo_lienzo;

/* Zona segura: lo que el sistema pide dejar libre por cada lado de la pantalla. */
typedef struct {
    double izquierda, arriba, derecha, abajo;
} lp_margenes;

typedef struct {
    double x, y, ancho, alto;
} lp_rect;

typedef struct {
    double escala;      /* unidades de pantalla por cada unidad de lienzo */
    double x, y;        /* esquina superior izquierda del lienzo, en la pantalla */
    double ancho, alto; /* tamaño del lienzo en sus unidades; en 16:9 es 1920x1080 */
    lp_rect seguro;     /* la parte del lienzo que queda dentro de la zona segura, en sus unidades */
} lp_lienzo;

/* Falso, sin tocar «lienzo», si la pantalla o los márgenes no tienen sentido.
 * La zona segura no encoge ni mueve el lienzo: solo dice dónde poner lo que no puede taparse. */
bool lp_lienzo_calcular(double ancho, double alto, lp_margenes margenes, lp_modo_lienzo modo, lp_lienzo *lienzo);

/* Todo «factor» veces más grande sin mover la pantalla: el lienzo cubre lo mismo con menos puntos. */
void lp_lienzo_agrandar(lp_lienzo *lienzo, double factor);

/* Cambian el punto en el sitio. */
void lp_lienzo_a_pantalla(const lp_lienzo *lienzo, double *x, double *y);
void lp_lienzo_desde_pantalla(const lp_lienzo *lienzo, double *x, double *y);

#endif
