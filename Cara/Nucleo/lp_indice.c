#include "lp_indice.h"
#include "lp_catalogo.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void lp_in_vaciar(lp_in_indice *x)
{
    free(x->juegos);
    *x = (lp_in_indice){ 0 };
}

static bool es_codigo(const char *id)
{
    size_t n = 0;
    if (id == NULL)
        return false;
    for (; id[n] != '\0' && n < LP_WB_CODIGO; n++)
        if (!((id[n] >= 'A' && id[n] <= 'Z') || (id[n] >= '0' && id[n] <= '9')))
            return false;
    return n == LP_WB_CODIGO - 1;
}

void lp_in_copiar(char *fin, size_t cabe, const char *que)
{
    while (*que == ' ')
        que++;
    size_t n = strlen(que);
    if (n >= cabe) {
        n = cabe - 1;
        while (n > 0 && ((unsigned char)que[n] & 0xc0) == 0x80)
            n--;
    }
    while (n > 0 && (unsigned char)que[n - 1] <= ' ')
        n--;
    memcpy(fin, que, n);
    fin[n] = '\0';
}

static lp_in_juego *nuevo(lp_in_indice *x)
{
    if (x->n >= LP_IN_MAX)
        return NULL;
    if (x->n == x->cabe) {
        const size_t cabe = x->cabe > 0 ? x->cabe * 2 : 256;
        lp_in_juego *mas = realloc(x->juegos, cabe * sizeof *mas);
        if (mas == NULL)
            return NULL;
        x->juegos = mas;
        x->cabe = cabe;
    }
    memset(&x->juegos[x->n], 0, sizeof *x->juegos);
    return &x->juegos[x->n];
}

bool lp_in_anadir(lp_in_indice *x, const char *id, const char *nube, const char *nombre, const char *imagen, bool suscripcion)
{
    char bueno[LP_WB_NOMBRE];

    if (!es_codigo(id) || nube == NULL || nube[0] == '\0' || nombre == NULL)
        return false;
    lp_in_copiar(bueno, sizeof bueno, nombre);
    lp_in_juego *j = bueno[0] != '\0' ? nuevo(x) : NULL;
    if (j == NULL)
        return false;
    memcpy(j->id, id, LP_WB_CODIGO);
    memcpy(j->nombre, bueno, strlen(bueno) + 1);
    if (imagen != NULL && strlen(imagen) < sizeof j->imagen)
        strcpy(j->imagen, imagen); /* cortada no valdría: mejor sin ella */
    j->suscripcion = suscripcion;
    x->n++;
    return true;
}

static int antes(const void *a, const void *b)
{
    const lp_in_juego *x = a, *y = b;
    const int por_nombre = lp_biblioteca_comparar(x->nombre, y->nombre);
    return por_nombre != 0 ? por_nombre : strcmp(x->id, y->id);
}

void lp_in_ordenar(lp_in_indice *x)
{
    if (x->n > 1)
        qsort(x->juegos, x->n, sizeof *x->juegos, antes);
}

size_t lp_in_posicion(const lp_in_indice *x, const char *id)
{
    for (size_t i = 0; i < x->n; i++)
        if (strcmp(x->juegos[i].id, id) == 0)
            return i;
    return (size_t)-1;
}

static bool esta_fuera(const char *id, const char (*fuera)[LP_WB_CODIGO], size_t n)
{
    for (size_t i = 0; i < n; i++)
        if (strcmp(fuera[i], id) == 0)
            return true;
    return false;
}

size_t lp_in_buscar(const lp_in_indice *x, const char *texto, bool suscripcion, const char (*fuera)[LP_WB_CODIGO],
                    size_t fuera_n, uint16_t *posiciones, size_t max)
{
    size_t n = 0;

    if (x == NULL || texto == NULL || texto[0] == '\0')
        return 0;
    /* Dos vueltas sobre lo ya ordenado: primero los que empiezan por ello. */
    for (int vuelta = 0; vuelta < 2; vuelta++)
        for (size_t i = 0; i < x->n && n < max; i++) {
            const lp_in_juego *j = &x->juegos[i];
            if (j->suscripcion != suscripcion)
                continue;
            const bool empieza = lp_ct_empieza(j->nombre, texto);
            if ((vuelta == 0 ? empieza : !empieza && lp_ct_lleva(j->nombre, texto)) && !esta_fuera(j->id, fuera, fuera_n))
                posiciones[n++] = (uint16_t)i;
        }
    return n;
}

void lp_in_nombre_direccion(const char *nombre, char fin[LP_IN_TROZO])
{
    size_t n = 0;
    bool hueco = false;

    for (const char *s = nombre != NULL ? nombre : ""; *s != '\0';) {
        const unsigned v = lp_biblioteca_letra(&s);
        const unsigned l = v == 'n' * 2 + 1 ? 'n' : v / 2;
        if ((l >= 'a' && l <= 'z') || (l >= '0' && l <= '9')) {
            if (n + (hueco && n > 0) + 1 >= LP_IN_TROZO)
                break;
            if (hueco && n > 0)
                fin[n++] = '-';
            fin[n++] = (char)l;
            hueco = false;
        } else {
            hueco = true;
        }
    }
    fin[n] = '\0';
    if (n == 0)
        strcpy(fin, "juego");
}

static bool montar(const char *plantilla, const char *nombre, const char *id, char fin[LP_WB_DIR])
{
    char entera[LP_WB_DIR];
    size_t n = 0;

    for (const char *s = plantilla; *s != '\0';) {
        const char *que = s;
        size_t largo = 1, salta = 1;
        if (strncmp(s, "{nombre}", 8) == 0) {
            que = nombre;
            largo = strlen(nombre);
            salta = 8;
        } else if (strncmp(s, "{id}", 4) == 0) {
            que = id;
            largo = strlen(id);
            salta = 4;
        }
        if (largo >= sizeof entera - n)
            return false;
        memcpy(entera + n, que, largo);
        n += largo;
        s += salta;
    }
    entera[n] = '\0';
    return lp_wb_guardable(entera, fin) == LP_WB_BIEN && strcmp(entera, fin) == 0;
}

bool lp_in_direccion(const char *plantilla, const char *nombre, const char *id, char fin[LP_WB_DIR])
{
    char trozo[LP_IN_TROZO];

    fin[0] = '\0';
    if (plantilla == NULL || !es_codigo(id))
        return false;
    lp_in_nombre_direccion(nombre, trozo);
    if (montar(plantilla, trozo, id, fin) || montar(plantilla, "juego", id, fin))
        return true;
    fin[0] = '\0';
    return false;
}

bool lp_in_url(const char *imagen, unsigned ancho, unsigned alto, char fin[LP_WB_DIR])
{
    char de_alto[16] = "";

    fin[0] = '\0';
    if (imagen == NULL || imagen[0] == '\0')
        return false;
    if (alto > 0)
        snprintf(de_alto, sizeof de_alto, "&h=%u", alto);
    const int n = snprintf(fin, LP_WB_DIR, "%s%s?w=%u%s&q=90", strncmp(imagen, "//", 2) == 0 ? "https:" : "", imagen, ancho,
                           de_alto);
    if (n > 0 && n < LP_WB_DIR && lp_wb_se_pide(fin))
        return true;
    fin[0] = '\0';
    return false;
}

/* --- El archivo: "LPIN" · versión (2) · cuántos (4) · por juego: marcas (1: suscripción) · id · nombre · imagen · y la suma
 * de todo lo anterior (4, FNV-1a). Cada texto, con su largo delante (2). Números con el byte bajo primero. --- */

static const uint8_t MARCA[4] = { 'L', 'P', 'I', 'N' };
#define VERSION 1

static void pon(uint8_t *d, uint32_t valor, size_t bytes)
{
    for (size_t i = 0; i < bytes; i++)
        d[i] = (uint8_t)(valor >> (8 * i));
}

static uint32_t saca(const uint8_t *d, size_t bytes)
{
    uint32_t valor = 0;
    for (size_t i = 0; i < bytes; i++)
        valor |= (uint32_t)d[i] << (8 * i);
    return valor;
}

static uint32_t suma(const uint8_t *d, size_t n)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++)
        h = (h ^ d[i]) * 16777619u;
    return h;
}

size_t lp_in_escribir(const lp_in_indice *x, uint8_t *destino, size_t cabe)
{
    size_t total = 4 + 2 + 4 + 4;

    for (size_t i = 0; i < x->n; i++)
        total += 1 + 3 * 2 + strlen(x->juegos[i].id) + strlen(x->juegos[i].nombre) + strlen(x->juegos[i].imagen);
    if (destino == NULL)
        return total;
    if (cabe < total)
        return 0;
    memcpy(destino, MARCA, sizeof MARCA);
    pon(destino + 4, VERSION, 2);
    pon(destino + 6, (uint32_t)x->n, 4);
    size_t n = 10;
    for (size_t i = 0; i < x->n; i++) {
        const lp_in_juego *j = &x->juegos[i];
        const char *textos[3] = { j->id, j->nombre, j->imagen };
        destino[n++] = j->suscripcion ? 1 : 0;
        for (int k = 0; k < 3; k++) {
            const size_t largo = strlen(textos[k]);
            pon(destino + n, (uint32_t)largo, 2);
            memcpy(destino + n + 2, textos[k], largo);
            n += 2 + largo;
        }
    }
    pon(destino + n, suma(destino, n), 4);
    return n + 4;
}

bool lp_in_leer(lp_in_indice *x, const uint8_t *datos, size_t n)
{
    lp_in_vaciar(x);
    if (datos == NULL || n < 14 || memcmp(datos, MARCA, sizeof MARCA) != 0 || saca(datos + 4, 2) != VERSION ||
        saca(datos + n - 4, 4) != suma(datos, n - 4))
        return false;
    const size_t cuantos = saca(datos + 6, 4), fin = n - 4;
    size_t i = 10;
    bool bien = cuantos <= LP_IN_MAX;
    for (size_t k = 0; bien && k < cuantos; k++) {
        lp_in_juego *j = nuevo(x);
        bien = j != NULL && i < fin && datos[i] <= 1;
        if (!bien)
            break;
        j->suscripcion = datos[i++] == 1;
        char *textos[3] = { j->id, j->nombre, j->imagen };
        const size_t caben[3] = { sizeof j->id, sizeof j->nombre, sizeof j->imagen };
        for (int t = 0; bien && t < 3; t++) {
            const size_t largo = fin - i >= 2 ? saca(datos + i, 2) : fin;
            bien = fin - i >= 2 && largo < caben[t] && largo <= fin - i - 2 && memchr(datos + i + 2, '\0', largo) == NULL;
            if (bien) {
                memcpy(textos[t], datos + i + 2, largo);
                i += 2 + largo;
            }
        }
        bien = bien && es_codigo(j->id) && j->nombre[0] != '\0';
        if (bien)
            x->n++;
    }
    if (!bien || i != fin) {
        lp_in_vaciar(x);
        return false;
    }
    return true;
}

uint32_t lp_in_usar(lp_in_usadas *u, uint32_t numero)
{
    uint32_t fuera = 0;
    size_t i = 0;

    while (i < u->n && u->numeros[i] != numero)
        i++;
    if (i == u->n && u->n == LP_IN_CARATULAS) {
        fuera = u->numeros[0];
        i = 0;
    }
    if (i < u->n) {
        memmove(u->numeros + i, u->numeros + i + 1, (u->n - i - 1) * sizeof u->numeros[0]);
        u->n--;
    }
    u->numeros[u->n++] = numero;
    return fuera;
}
