#include "lp_biblioteca.h"

#include <stdlib.h>
#include <string.h>

/* Copia `de` cortando, si no cabe, entre dos letras de UTF-8. La marca de nube se conserva:
 * sin ella el juego acabaría en la pestaña que no es. */
static void copia_nombre(char destino[LP_NOMBRE_MAX], const char *de) {
    static const char nube[] = " (nube)";
    const size_t marca = sizeof nube - 1;
    size_t n = strlen(de);
    if (n < LP_NOMBRE_MAX) {
        memcpy(destino, de, n + 1);
        return;
    }
    const char *cola = strcmp(de + n - marca, nube) == 0 ? nube : "";
    n = LP_NOMBRE_MAX - 1 - strlen(cola);
    while (n > 0 && ((unsigned char)de[n] & 0xC0) == 0x80) n--;
    memcpy(destino, de, n);
    strcpy(destino + n, cola);
}

static lp_juego *busca(lp_biblioteca *b, uint32_t numero) {
    for (size_t i = 0; i < b->n; i++)
        if (b->juegos[i].numero == numero) return &b->juegos[i];
    return NULL;
}

enum pasada { NUMERO_Y_NOMBRE, NOMBRE, NUMERO, PASADAS };

static bool es_el_mismo(const lp_juego *viejo, const lp_juego *nuevo, enum pasada p) {
    bool numero = viejo->numero == nuevo->numero;
    bool nombre = strcmp(viejo->nombre, nuevo->nombre) == 0;
    if (p == NUMERO_Y_NOMBRE) return numero && nombre;
    return p == NOMBRE ? nombre : numero;
}

void lp_biblioteca_origen(const lp_biblioteca *antes, const lp_biblioteca *despues,
                          uint32_t origen[LP_JUEGOS_MAX]) {
    /* Cada recuerdo se reparte una sola vez, empezando por lo más seguro. */
    bool repartido[LP_JUEGOS_MAX] = {false};
    for (size_t i = 0; i < LP_JUEGOS_MAX; i++) origen[i] = 0;
    for (int p = NUMERO_Y_NOMBRE; p < PASADAS; p++) {
        for (size_t i = 0; i < despues->n; i++) {
            if (origen[i]) continue;
            for (size_t v = 0; v < antes->n; v++) {
                const lp_juego *viejo = &antes->juegos[v];
                if (repartido[v] || !es_el_mismo(viejo, &despues->juegos[i], (enum pasada)p))
                    continue;
                origen[i] = viejo->numero;
                repartido[v] = true;
                break;
            }
        }
    }
}

bool lp_biblioteca_unir(lp_biblioteca *b, const lp_juego_pc *lista, size_t n) {
    if (!lista || n == 0) return true;
    lp_biblioteca *nueva = calloc(1, sizeof *nueva);
    if (!nueva) return false;

    for (size_t i = 0; i < n && nueva->n < LP_JUEGOS_MAX; i++) {
        const lp_juego_pc *pc = &lista[i];
        if (pc->numero == 0 || !pc->nombre || !pc->nombre[0]) continue;
        if (busca(nueva, pc->numero)) continue;
        lp_juego *j = &nueva->juegos[nueva->n++];
        j->numero = pc->numero;
        copia_nombre(j->nombre, pc->nombre);
    }
    if (nueva->n == 0) {
        free(nueva);
        return true;
    }

    uint32_t origen[LP_JUEGOS_MAX];
    lp_biblioteca_origen(b, nueva, origen);
    for (size_t i = 0; i < nueva->n; i++) {
        const lp_juego *viejo = origen[i] ? lp_biblioteca_buscar(b, origen[i]) : NULL;
        if (!viejo) continue;
        nueva->juegos[i].jugado = viejo->jugado;
        nueva->juegos[i].favorito = viejo->favorito;
        nueva->juegos[i].oculto = viejo->oculto;
    }

    *b = *nueva;
    free(nueva);
    return true;
}

bool lp_biblioteca_jugado(lp_biblioteca *b, uint32_t numero, int64_t cuando) {
    lp_juego *j = busca(b, numero);
    if (j) j->jugado = cuando > 0 ? cuando : 0;
    return j != NULL;
}

bool lp_biblioteca_ocultar(lp_biblioteca *b, uint32_t numero, bool oculto) {
    lp_juego *j = busca(b, numero);
    if (j) j->oculto = oculto;
    return j != NULL;
}

const lp_juego *lp_biblioteca_buscar(const lp_biblioteca *b, uint32_t numero) {
    for (size_t i = 0; i < b->n; i++)
        if (b->juegos[i].numero == numero) return &b->juegos[i];
    return NULL;
}

/* La letra siguiente, en minúscula y sin tilde (ASCII y las latinas de UTF-8
 * que empiezan por 0xC3). La ñ queda entre la n y la o. */
unsigned lp_biblioteca_letra(const char **s) {
    const unsigned char *p = (const unsigned char *)*s;
    unsigned c = p[0];
    if (c == 0xC3 && p[1] >= 0x80 && p[1] <= 0xBF) {
        unsigned l = p[1] | 0x20u; /* 0xA0..0xBF: las minúsculas */
        *s += 2;
        if (l == 0xB1) return 'n' * 2 + 1;
        if (l >= 0xA0 && l <= 0xA5) return 'a' * 2;
        if (l == 0xA7) return 'c' * 2;
        if (l >= 0xA8 && l <= 0xAB) return 'e' * 2;
        if (l >= 0xAC && l <= 0xAF) return 'i' * 2;
        if (l >= 0xB2 && l <= 0xB6) return 'o' * 2;
        if (l >= 0xB9 && l <= 0xBC) return 'u' * 2;
        return (0xC300u | l) * 2;
    }
    if (c) *s += 1;
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return c * 2;
}

int lp_biblioteca_comparar(const char *a, const char *b) {
    for (;;) {
        unsigned x = lp_biblioteca_letra(&a), y = lp_biblioteca_letra(&b);
        if (x != y) return x < y ? -1 : 1;
        if (!x) return 0;
    }
}

static int compara(const lp_juego *a, const lp_juego *b) {
    if (a->jugado != b->jugado) return a->jugado > b->jugado ? -1 : 1;
    int r = lp_biblioteca_comparar(a->nombre, b->nombre);
    if (r) return r;
    return a->numero < b->numero ? -1 : a->numero > b->numero;
}

size_t lp_biblioteca_vista(const lp_biblioteca *b, size_t *indices, size_t max) {
    size_t orden[LP_JUEGOS_MAX];
    size_t n = 0;
    for (size_t i = 0; i < b->n; i++) {
        size_t k = n++;
        while (k > 0 && compara(&b->juegos[i], &b->juegos[orden[k - 1]]) < 0) {
            orden[k] = orden[k - 1];
            k--;
        }
        orden[k] = i;
    }
    if (n > max) n = max;
    if (n) memcpy(indices, orden, n * sizeof *orden);
    return n;
}
