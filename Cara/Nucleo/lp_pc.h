/* Lo que el puente decide sobre el PC. Aquí no se habla con nadie: se le pasa lo que se sabe
 * y contesta. Así se prueba en Linux. */
#ifndef LP_PC_H
#define LP_PC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "lp_biblioteca.h"
#include "lp_decision.h"
#include "lp_textos.h"

/* ---- Qué PC se usa ---- */

#define LP_DIRECCIONES 3
#define LP_NINGUN_PC ((size_t)-1)

typedef struct {
    bool recordado;  /* el que se guardó como suyo */
    bool emparejado;
    bool encendido;
    bool apagado;    /* ni encendido ni apagado = aún no se sabe */
    bool olvidado;   /* el usuario lo quitó y la red lo ha vuelto a encontrar */
    bool apartado;   /* el de ahora, mientras se empareja otro */
    /* Con o sin puerto; NULL = no hay. Solo las de casa: la de fuera la comparten todos los de la red.
     * La primera es la que se está usando. */
    const char *direcciones[LP_DIRECCIONES];
} lp_candidato;

/* El recordado. Si está apagado y en su misma dirección contesta otro, ese otro: es el mismo
 * PC con el programa reinstalado. Sin recordado: emparejado antes que sin emparejar, encendido
 * antes que apagado, y lo olvidado al final. Con uno apartado se busca otro para emparejarlo: ese no
 * cuenta, y gana el encendido y sin emparejar. Tampoco cuenta entonces el que ya está listo, salvo que sea el
 * recordado: a ese solo se cambia si lo elige el usuario. LP_NINGUN_PC si no hay ninguno. */
size_t lp_elegir_pc(const lp_candidato *pcs, size_t n);

/* Los que contestan ahora mismo, para enseñarlos al emparejar y que elija el usuario: primero los que están sin
 * emparejar y al final los olvidados; el apartado, no. En «cuales», su sitio en «pcs». Devuelve cuántos ha puesto. */
size_t lp_pcs_a_la_vista(const lp_candidato *pcs, size_t n, size_t *cuales, size_t caben);

/* El que responde en la dirección que ha escrito el usuario. LP_NINGUN_PC si no está. */
size_t lp_pc_de_direccion(const lp_candidato *pcs, size_t n, const char *direccion);

/* ---- Cómo está ---- */

typedef enum { LP_NO_SE_SABE, LP_SI, LP_NO } lp_dato;

lp_pc lp_como_esta(lp_dato encendido, lp_dato emparejado);

/* Si con esa dirección de la tarjeta de red se puede encender. Admite NULL. */
bool lp_mac_vale(const char *mac);

/* ---- Qué ha pasado con una petición ---- */

typedef enum {
    LP_R_BIEN,
    LP_R_CORTADA,  /* la cortamos nosotros: no dice nada del PC */
    LP_R_CONTESTA, /* está encendido, pero contesta con un error */
    LP_R_OTRO_PC,  /* en esa dirección hay otro */
    LP_R_NADIE
} lp_respuesta;

/* codigo: el de HTTP, o el de error del sistema. mensaje: lo que dice el motor; admite NULL. */
lp_respuesta lp_leer_respuesta(long codigo, const char *mensaje);

/* Lo que se enseña de esa petición; LP_T_NINGUNO si fue bien. */
LPClave lp_error_respuesta(long codigo, const char *mensaje);

/* Lo que se enseña cuando falla el emparejado. segundos: desde que se enseñó el PIN; negativo = no
 * se llegó a enseñar. El motor dice lo mismo si el PC guarda aún la petición anterior (contesta al
 * momento) que si alguien la cancela o caduca (tarda): solo se distinguen por el tiempo. */
LPClave lp_error_emparejar(const char *mensaje, double segundos);

/* ---- Cuándo se busca ---- */

typedef struct {
    bool pedida;      /* las pantallas la quieren */
    bool emparejando; /* buscar a mitad lo estropea */
    bool jugando;     /* nada de red que no sea el juego */
    bool en_el_fondo;
} lp_busqueda;

bool lp_toca_buscar(lp_busqueda b);

/* Tras este tiempo sin mirar, lo que se sabía del PC ya no vale. */
bool lp_estado_caducado(double segundos);

/* Segundos hasta volver a pedir la lista de juegos que ha fallado «seguidos» veces (1 = la primera).
 * 0 = no hace falta: cuando deje de pasar lo que la ha cortado, el puente avisa y se pide otra vez. */
double lp_espera_lista(LPClave error, unsigned seguidos);

/* ---- El juego tocado ---- */

/* El número de hoy del juego que tocó el usuario: el PC lo cambia con el nombre o la carátula.
 * Se reconoce como en lp_biblioteca_unir: por nombre y, si no, por número. 0 = ya no está: no se
 * abre nada. Sin lista, o vacía, no cambia. `nombre` admite NULL. */
uint32_t lp_entrada_al_dia(uint32_t numero, const char *nombre, const lp_juego_pc *lista, size_t n);

#endif
