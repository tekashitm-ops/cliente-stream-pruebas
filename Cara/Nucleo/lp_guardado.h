/* La biblioteca, guardada en un archivo propio con versión. C portable.
 * Se guarda lo que hay en lp_juego y nada más: no existe campo de ruta.
 *
 * Formato 1 (números con el byte bajo primero):
 *   "LPBB" · versión (2) · cuántos juegos (2)
 *   por juego: número (4) · jugado (8) · marcas (1: favorito, 2: oculto)
 *              · largo del nombre (2) · nombre sin el cero final
 *   suma de todo lo anterior (4, FNV-1a) */
#ifndef LP_GUARDADO_H
#define LP_GUARDADO_H

#include "lp_biblioteca.h"

#define LP_GUARDADO_VERSION 1
/* Lo que ocupa como mucho: cabecera, juegos y suma. */
#define LP_GUARDADO_MAX (8 + LP_JUEGOS_MAX * (15 + LP_NOMBRE_MAX - 1) + 4)

typedef enum {
    LP_GUARDADO_BIEN,
    LP_GUARDADO_NO_HAY,    /* aún no existe el archivo */
    LP_GUARDADO_ROTO,      /* no se entiende: se puede escribir encima */
    LP_GUARDADO_MAS_NUEVO, /* de una versión posterior: no escribir encima */
    LP_GUARDADO_FALLO      /* disco, memoria o biblioteca imposible */
} lp_guardado_fin;

/* Devuelve cuántos bytes ha escrito; 0 si no caben o si la biblioteca tiene
 * algo que luego no se podría leer. */
size_t lp_guardado_escribir(const lp_biblioteca *b, uint8_t *destino, size_t cabe);

/* Todo o nada: si no devuelve LP_GUARDADO_BIEN, `b` no cambia. */
lp_guardado_fin lp_guardado_leer(lp_biblioteca *b, const uint8_t *datos, size_t n);

/* Guarda escribiendo antes en «<archivo>.tmp»: si se corta a medias, queda el
 * archivo anterior. */
lp_guardado_fin lp_guardado_guardar(const lp_biblioteca *b, const char *archivo);

/* Como lp_guardado_leer, desde un archivo. */
lp_guardado_fin lp_guardado_cargar(lp_biblioteca *b, const char *archivo);

#endif
