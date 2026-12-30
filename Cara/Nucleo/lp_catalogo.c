#include "lp_catalogo.h"
#include "lp_nube.h"

#include <string.h>

bool lp_ct_es_escritorio(const char *nombre)
{
    return nombre != NULL && (strcmp(nombre, "Escritorio") == 0 || strcmp(nombre, "Desktop") == 0);
}

bool lp_ct_es_de_relleno(double ancho, double alto)
{
    return ancho == 130 && alto == 180;
}

static bool anadir(lp_catalogo *c, uint32_t numero, const char *nombre, size_t largo, bool nube, lp_ct_caratula caratula)
{
    if (c->n >= LP_CT_MAX || numero == 0 || largo == 0 || largo >= LP_NOMBRE_MAX)
        return false;
    lp_ct_juego *j = &c->juegos[c->n++];
    j->numero = numero;
    j->nube = nube;
    j->caratula = caratula;
    memcpy(j->nombre, nombre, largo);
    j->nombre[largo] = '\0';
    j->codigo[0] = '\0';
    return true;
}

bool lp_ct_anadir(lp_catalogo *c, uint32_t numero, const char *nombre, lp_ct_caratula caratula)
{
    const size_t entero = nombre != NULL ? strlen(nombre) : 0, sin_marca = lp_nube_largo(nombre);

    return !lp_ct_es_escritorio(nombre) &&
           anadir(c, numero, nombre, sin_marca > 0 ? sin_marca : entero, sin_marca > 0, caratula);
}

bool lp_ct_anadir_web(lp_catalogo *c, uint32_t numero, const char *nombre, lp_ct_caratula caratula)
{
    return anadir(c, numero, nombre, nombre != NULL ? strlen(nombre) : 0, true, caratula);
}

/* Al buscar, la ñ y la n son la misma: no todos los teclados la tienen a mano. */
static unsigned letra(const char **s)
{
    const unsigned l = lp_biblioteca_letra(s);
    return l == 'n' * 2 + 1 ? 'n' * 2 : l;
}

bool lp_ct_empieza(const char *nombre, const char *busca)
{
    for (;;) {
        const unsigned b = letra(&busca);
        if (b == 0)
            return true;
        if (letra(&nombre) != b)
            return false;
    }
}

bool lp_ct_lleva(const char *nombre, const char *busca)
{
    do {
        if (lp_ct_empieza(nombre, busca))
            return true;
    } while (letra(&nombre) != 0);
    return false;
}

size_t lp_ct_lista(const lp_catalogo *c, lp_ct_peticion que, size_t *indices, size_t max)
{
    size_t orden[LP_CT_MAX], n = 0;

    for (size_t i = 0; i < c->n; i++) {
        const lp_ct_juego *j = &c->juegos[i];
        if ((que.cuales == LP_CT_DEL_PC && j->nube) || (que.cuales == LP_CT_DE_NUBE && !j->nube) ||
            (que.busca != NULL && !lp_ct_lleva(j->nombre, que.busca)))
            continue;
        size_t k = n++;
        if (que.orden == LP_CT_POR_NOMBRE) {
            for (; k > 0 && lp_biblioteca_comparar(j->nombre, c->juegos[orden[k - 1]].nombre) < 0; k--)
                orden[k] = orden[k - 1];
        }
        orden[k] = i;
    }
    if (n > max)
        n = max;
    if (n > 0)
        memcpy(indices, orden, n * sizeof *orden);
    return n;
}

void lp_ct_escribir(char texto[LP_CT_BUSCA], const char *letra_nueva)
{
    const size_t n = strlen(texto), m = strlen(letra_nueva);

    if (n + m >= LP_CT_BUSCA || (letra_nueva[0] == ' ' && (n == 0 || texto[n - 1] == ' ')))
        return;
    memcpy(texto + n, letra_nueva, m + 1);
}

void lp_ct_borrar(char texto[LP_CT_BUSCA])
{
    size_t n = strlen(texto);

    if (n == 0)
        return;
    do {
        n--;
    } while (n > 0 && ((unsigned char)texto[n] & 0xc0) == 0x80);
    texto[n] = '\0';
}
