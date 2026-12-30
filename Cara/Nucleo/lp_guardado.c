#define _POSIX_C_SOURCE 200809L /* fileno y fsync */
#include "lp_guardado.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const uint8_t MARCA[4] = {'L', 'P', 'B', 'B'};

enum { CABECERA = 8, SUMA = 4, FIJO = 15, FAVORITO = 1, OCULTO = 2 };

static void pon(uint8_t *d, uint64_t valor, size_t bytes) {
    for (size_t i = 0; i < bytes; i++) d[i] = (uint8_t)(valor >> (8 * i));
}

static uint64_t saca(const uint8_t *d, size_t bytes) {
    uint64_t valor = 0;
    for (size_t i = 0; i < bytes; i++) valor |= (uint64_t)d[i] << (8 * i);
    return valor;
}

static uint32_t suma(const uint8_t *d, size_t n) {
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++) h = (h ^ d[i]) * 16777619u;
    return h;
}

size_t lp_guardado_escribir(const lp_biblioteca *b, uint8_t *destino, size_t cabe) {
    if (b->n > LP_JUEGOS_MAX || cabe < CABECERA + SUMA) return 0;
    size_t usado = CABECERA;
    for (size_t i = 0; i < b->n; i++) {
        const lp_juego *j = &b->juegos[i];
        const char *fin = memchr(j->nombre, '\0', LP_NOMBRE_MAX);
        size_t largo = fin ? (size_t)(fin - j->nombre) : 0;
        if (j->numero == 0 || largo == 0 || j->jugado < 0) return 0;
        if (lp_biblioteca_buscar(b, j->numero) != j) return 0; /* repetido */
        if (cabe - usado < FIJO + largo + SUMA) return 0;
        uint8_t *d = destino + usado;
        pon(d, j->numero, 4);
        pon(d + 4, (uint64_t)j->jugado, 8);
        d[12] = (uint8_t)((j->favorito ? FAVORITO : 0) | (j->oculto ? OCULTO : 0));
        pon(d + 13, largo, 2);
        memcpy(d + FIJO, j->nombre, largo);
        usado += FIJO + largo;
    }
    memcpy(destino, MARCA, sizeof MARCA);
    pon(destino + 4, LP_GUARDADO_VERSION, 2);
    pon(destino + 6, b->n, 2);
    pon(destino + usado, suma(destino, usado), SUMA);
    return usado + SUMA;
}

/* Rellena `b`, que llega vacía, con lo que hay entre la cabecera y la suma. */
static bool lee_juegos(lp_biblioteca *b, const uint8_t *d, size_t n, size_t cuantos) {
    if (cuantos > LP_JUEGOS_MAX) return false;
    size_t leido = 0;
    for (size_t i = 0; i < cuantos; i++) {
        if (n - leido < FIJO) return false;
        const uint8_t *p = d + leido;
        uint32_t numero = (uint32_t)saca(p, 4);
        uint64_t jugado = saca(p + 4, 8);
        uint8_t marcas = p[12];
        size_t largo = (size_t)saca(p + 13, 2);
        if (numero == 0 || lp_biblioteca_buscar(b, numero)) return false;
        if (jugado > INT64_MAX || (marcas & ~(FAVORITO | OCULTO))) return false;
        if (largo == 0 || largo >= LP_NOMBRE_MAX || largo > n - leido - FIJO) return false;
        if (memchr(p + FIJO, '\0', largo)) return false;
        lp_juego *j = &b->juegos[b->n++];
        j->numero = numero;
        j->jugado = (int64_t)jugado;
        j->favorito = marcas & FAVORITO;
        j->oculto = marcas & OCULTO;
        memcpy(j->nombre, p + FIJO, largo);
        leido += FIJO + largo;
    }
    return leido == n;
}

lp_guardado_fin lp_guardado_leer(lp_biblioteca *b, const uint8_t *datos, size_t n) {
    if (n < CABECERA + SUMA || memcmp(datos, MARCA, sizeof MARCA)) return LP_GUARDADO_ROTO;
    /* La versión se mira antes que nada: otra puede sumar y medir distinto. */
    uint64_t version = saca(datos + 4, 2);
    if (version > LP_GUARDADO_VERSION) return LP_GUARDADO_MAS_NUEVO;
    if (version != LP_GUARDADO_VERSION || n > LP_GUARDADO_MAX) return LP_GUARDADO_ROTO;
    if (saca(datos + n - SUMA, SUMA) != suma(datos, n - SUMA)) return LP_GUARDADO_ROTO;

    lp_biblioteca *nueva = calloc(1, sizeof *nueva);
    if (!nueva) return LP_GUARDADO_FALLO;
    lp_guardado_fin fin = LP_GUARDADO_ROTO;
    if (lee_juegos(nueva, datos + CABECERA, n - CABECERA - SUMA, (size_t)saca(datos + 6, 2))) {
        *b = *nueva;
        fin = LP_GUARDADO_BIEN;
    }
    free(nueva);
    return fin;
}

lp_guardado_fin lp_guardado_guardar(const lp_biblioteca *b, const char *archivo) {
    size_t largo = strlen(archivo) + sizeof ".tmp";
    char *temporal = malloc(largo);
    uint8_t *datos = malloc(LP_GUARDADO_MAX);
    lp_guardado_fin fin = LP_GUARDADO_FALLO;
    size_t n = datos ? lp_guardado_escribir(b, datos, LP_GUARDADO_MAX) : 0;
    if (temporal && n) {
        snprintf(temporal, largo, "%s.tmp", archivo);
        FILE *f = fopen(temporal, "wb");
        if (f) {
            bool bien = fwrite(datos, 1, n, f) == n && fflush(f) == 0 && fsync(fileno(f)) == 0;
            if (fclose(f) != 0) bien = false;
            if (bien && rename(temporal, archivo) == 0) fin = LP_GUARDADO_BIEN;
            else remove(temporal);
        }
    }
    free(temporal);
    free(datos);
    return fin;
}

lp_guardado_fin lp_guardado_cargar(lp_biblioteca *b, const char *archivo) {
    FILE *f = fopen(archivo, "rb");
    if (!f) return errno == ENOENT ? LP_GUARDADO_NO_HAY : LP_GUARDADO_FALLO;
    /* Un byte de más para saber que no cabe. */
    uint8_t *datos = malloc(LP_GUARDADO_MAX + 1);
    lp_guardado_fin fin = LP_GUARDADO_FALLO;
    if (datos) {
        size_t n = fread(datos, 1, LP_GUARDADO_MAX + 1, f);
        if (!ferror(f)) fin = lp_guardado_leer(b, datos, n);
    }
    free(datos);
    fclose(f);
    return fin;
}
