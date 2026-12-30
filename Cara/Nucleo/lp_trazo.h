/* Dibujos de líneas escritos como texto: de la cadena a los pasos con que se pinta. C portable.
 * Órdenes, con los números separados por espacios:
 *   M x y              empieza un trazo
 *   L x y              línea
 *   C x1 y1 x2 y2 x y  curva de Bézier
 *   Z                  cierra
 *   O x y r            círculo entero
 *   R x y ancho alto r rectángulo de esquinas redondas */
#ifndef LP_TRAZO_H
#define LP_TRAZO_H

#include <stddef.h>
#include <stdint.h>

typedef enum { LP_TRAZO_MUEVE, LP_TRAZO_LINEA, LP_TRAZO_CURVA, LP_TRAZO_CIERRA } lp_trazo_que;

typedef struct {
    lp_trazo_que que;
    double p[6]; /* mueve y línea usan dos; curva, seis */
} lp_trazo_paso;

#define LP_TRAZO_MAX 128

/* Cuántos pasos salen; 0 si la cadena está mal escrita o no caben en «max». */
size_t lp_trazo_leer(const char *cadena, lp_trazo_paso *pasos, size_t max);

/* Una capa de un dibujo. Lo que queda dentro de dos contornos del mismo relleno es un agujero. */
typedef struct {
    const char *trazo;
    double grosor;  /* 0 = relleno */
    uint32_t color; /* 0xRRGGBB */
    double alfa;
} lp_dibujo_capa;

#define LP_DIBUJO_CAPAS 6

typedef struct {
    double ancho, alto;
    lp_dibujo_capa capas[LP_DIBUJO_CAPAS]; /* acaban en la primera sin trazo */
} lp_dibujo;

#endif
