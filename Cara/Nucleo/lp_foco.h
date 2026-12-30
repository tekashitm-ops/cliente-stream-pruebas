/* Foco con la cruceta o el stick: a qué elemento se salta. C portable.
 * Los elementos se numeran desde 0, por filas y de izquierda a derecha.
 * Una lista vertical es una cuadrícula de 1 columna; una fila, una de n
 * columnas. Solo la última fila puede quedar a medias. */
#ifndef LP_FOCO_H
#define LP_FOCO_H

#include <stddef.h>
#include <stdint.h>

#define LP_SIN_FOCO SIZE_MAX

typedef enum {
    LP_DIR_NINGUNA,
    LP_DIR_ARRIBA,
    LP_DIR_ABAJO,
    LP_DIR_IZQUIERDA,
    LP_DIR_DERECHA
} lp_dir;

/* Devuelve el elemento que queda con el foco.
 * - En un borde se queda donde está: no da la vuelta ni cambia de fila.
 * - Al bajar a un hueco de la última fila, va al último elemento.
 * - n == 0: LP_SIN_FOCO.
 * - Sin foco (LP_SIN_FOCO): va al primero. Si el foco quedó fuera porque hay
 *   menos elementos, va al último. En los dos casos no avanza además.
 * - columnas == 0 cuenta como 1. */
size_t lp_foco_mover(size_t actual, size_t n, size_t columnas, lp_dir dir);

/* Qué dirección marca el stick. x, y van de -1 a 1; y positiva = arriba.
 * `antes` es lo que devolvió la llamada anterior: cuesta más entrar en una
 * dirección que mantenerla, para que no tiemble. Solo hay un salto cuando el
 * resultado cambia a algo distinto de LP_DIR_NINGUNA. */
lp_dir lp_foco_stick(float x, float y, lp_dir antes);

#endif
