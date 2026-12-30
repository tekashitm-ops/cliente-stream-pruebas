/* El índice de los juegos que se pueden jugar en la nube: el catálogo público, sin cuenta, guardado en el iPhone y buscado
 * aquí mientras se escribe, así que lo escrito no sale del teléfono (docs/diseno/buscar-nube.md). C portable, sin red: las
 * direcciones las trae quien baja, de un archivo que no está en Cara/. */
#ifndef LP_INDICE_H
#define LP_INDICE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "lp_web.h"

#define LP_IN_IMAGEN 200
#define LP_IN_MAX 8192  /* [APROX] el 30/12/2026 eran 3776 */
/* Los números de sus carátulas: no chocan con los del PC (hasta 0x80000000) ni con los de la web (LP_WB_NUMERO). */
#define LP_IN_NUMERO 0xE0000000u

typedef struct {
    char id[LP_WB_CODIGO];
    bool suscripcion;  /* va con la suscripción */
    uint8_t caratula;  /* un lp_ct_caratula, de quien baja las imágenes; no se guarda */
    char nombre[LP_WB_NOMBRE];
    char imagen[LP_IN_IMAGEN]; /* tal como la da el catálogo, o vacía */
} lp_in_juego;

/* Vacío = todo a cero. */
typedef struct {
    size_t n, cabe;
    lp_in_juego *juegos; /* por nombre, tras lp_in_ordenar */
} lp_in_indice;

/* Copia lo que quepa sin partir una letra ni dejar espacios a los lados. «cabe», 1 o más. */
void lp_in_copiar(char *fin, size_t cabe, const char *que);
void lp_in_vaciar(lp_in_indice *x);
/* Falso, y no entra, sin id de nube («nube» NULL o vacío: no se puede jugar), con un código que no lo es o sin nombre. */
bool lp_in_anadir(lp_in_indice *x, const char *id, const char *nube, const char *nombre, const char *imagen, bool suscripcion);
void lp_in_ordenar(lp_in_indice *x); /* después de añadir y antes de buscar */
/* Su posición, o (size_t)-1. */
size_t lp_in_posicion(const lp_in_indice *x, const char *id);

/* Los que llevan «texto» en el nombre, sin mirar mayúsculas ni tildes: primero los que empiezan por él, y luego por nombre.
 * Solo los de la suscripción o solo los que no, según «suscripcion»; sin los de «fuera» (los ya guardados). Con «texto»
 * vacío, ninguno. Devuelve cuántas posiciones ha escrito. */
size_t lp_in_buscar(const lp_in_indice *x, const char *texto, bool suscripcion, const char (*fuera)[LP_WB_CODIGO],
                    size_t fuera_n, uint16_t *posiciones, size_t max);

/* El nombre como va en una dirección: minúsculas sin tildes y guiones. Nunca vacío. */
#define LP_IN_TROZO 81
void lp_in_nombre_direccion(const char *nombre, char fin[LP_IN_TROZO]);
/* La dirección para jugar: «plantilla» con {nombre} y {id}, ya reducida como la guardaría lp_web. Si el nombre hace que no
 * se pueda guardar («profile» parece una página de la cuenta), va sin él. Falso si aun así no. */
bool lp_in_direccion(const char *plantilla, const char *nombre, const char *id, char fin[LP_WB_DIR]);
/* La de una imagen del catálogo, pedida de ese tamaño («alto» 0 = el que salga). Falso si no es una dirección cifrada. */
bool lp_in_url(const char *imagen, unsigned ancho, unsigned alto, char fin[LP_WB_DIR]);

/* El archivo de la caché. «escribir» devuelve lo que ocupa; con «destino» NULL, lo que haría falta. */
size_t lp_in_escribir(const lp_in_indice *x, uint8_t *destino, size_t cabe);
/* Todo o nada: «x» vacío al entrar. */
bool lp_in_leer(lp_in_indice *x, const uint8_t *datos, size_t n);

/* Las carátulas decodificadas que se guardan en memoria: las últimas usadas. Una pantalla no llega a pintar tantas, así que no
 * se suelta ninguna de las que se ven. [APROX] cuántas: a 444 píxeles de lado son unos 76 MB. */
#define LP_IN_CARATULAS 96
typedef struct {
    size_t n;
    uint32_t numeros[LP_IN_CARATULAS]; /* la primera, la que hace más que no se usa. Vacía = todo a cero. */
} lp_in_usadas;
/* Se usa esa (nunca 0). Devuelve la que hay que soltar para que quepa, o 0. */
uint32_t lp_in_usar(lp_in_usadas *u, uint32_t numero);

#endif
