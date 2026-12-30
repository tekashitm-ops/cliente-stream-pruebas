/* Biblioteca de juegos: lo que da el PC unido a lo recordado. C portable.
 * De cada juego solo hay número, nombre y cuándo se jugó. La ruta de
 * instalación no tiene campo aquí a propósito: no se recibe ni se guarda.
 * La carátula se localiza por el número del juego. */
#ifndef LP_BIBLIOTECA_H
#define LP_BIBLIOTECA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define LP_JUEGOS_MAX 256
#define LP_NOMBRE_MAX 256 /* bytes en UTF-8, contando el cero final */

/* Un juego tal como lo da el PC. */
typedef struct {
    uint32_t numero; /* 0 no vale */
    const char *nombre;
} lp_juego_pc;

/* Un juego recordado. */
typedef struct {
    uint32_t numero;
    char nombre[LP_NOMBRE_MAX];
    int64_t jugado; /* segundos; 0 = nunca */
    bool favorito; /* ya no se usa: la fuente no los tiene. Se guarda tal cual para no perder lo que hubiera */
    bool oculto;   /* no sale en «Juegos» (usuario, 29/12); se vuelve a mostrar desde los ajustes */
} lp_juego;

/* Vacía = todo a cero. */
typedef struct {
    size_t n;
    lp_juego juegos[LP_JUEGOS_MAX];
} lp_biblioteca;

/* Une la lista del PC con lo recordado.
 * - lista == NULL (PC apagado o sin respuesta) o sin ningún juego válido:
 *   no cambia nada. Una respuesta vacía no borra lo recordado.
 * - Lo que ya no está en la lista se olvida.
 * - Se reconoce un juego por número y nombre; si no, por nombre (cambió el
 *   número); si no, por número (cambió el nombre).
 * - Números repetidos o a 0 y nombres vacíos se saltan.
 * Devuelve false solo si falta memoria, y entonces no cambia nada. */
bool lp_biblioteca_unir(lp_biblioteca *b, const lp_juego_pc *lista, size_t n);

/* Qué juego de `antes` es cada uno de `despues`, con la regla de arriba:
 * origen[i] es su número de entonces, o 0 si es nuevo. Sirve para que cada
 * carátula (que va por número) siga a su juego cuando el PC los cambia. */
void lp_biblioteca_origen(const lp_biblioteca *antes, const lp_biblioteca *despues,
                          uint32_t origen[LP_JUEGOS_MAX]);

/* Devuelve false si no hay juego con ese número. */
bool lp_biblioteca_jugado(lp_biblioteca *b, uint32_t numero, int64_t cuando);

/* Lo esconde o lo vuelve a enseñar. Falso si no hay juego con ese número. */
bool lp_biblioteca_ocultar(lp_biblioteca *b, uint32_t numero, bool oculto);

/* NULL si no está. */
const lp_juego *lp_biblioteca_buscar(const lp_biblioteca *b, uint32_t numero);

/* Escribe en `indices` las posiciones de b->juegos en el orden de pantalla:
 * el jugado más reciente primero; los nunca jugados, por nombre. Salen todos,
 * también los ocultos: quien los enseña los salta.
 * Devuelve cuántas ha escrito (como mucho `max`). */
size_t lp_biblioteca_vista(const lp_biblioteca *b, size_t *indices, size_t max);

/* Por nombre, sin mirar mayúsculas ni tildes: negativo si `a` va antes. */
int lp_biblioteca_comparar(const char *a, const char *b);

/* La letra siguiente de un nombre, en minúscula y sin tilde, y avanza; 0 al acabar.
 * La ñ queda entre la n y la o. */
unsigned lp_biblioteca_letra(const char **s);

#endif
