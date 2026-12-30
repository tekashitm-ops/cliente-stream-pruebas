#include "lp_caratula.h"
#include "lp_web.h"

#include <string.h>

typedef struct {
    const char *s, *fin;
} tramo;

static size_t largo(tramo t)
{
    return (size_t)(t.fin - t.s);
}

static char minuscula(char c)
{
    return c >= 'A' && c <= 'Z' ? (char)(c + 'a' - 'A') : c;
}

static bool blanco(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f';
}

/* Si «t» empieza por «que» (en minúsculas), sin mirar mayúsculas. */
static bool empieza(tramo t, const char *que)
{
    const size_t n = strlen(que);
    if (largo(t) < n)
        return false;
    for (size_t i = 0; i < n; i++)
        if (minuscula(t.s[i]) != que[i])
            return false;
    return true;
}

static bool igual(tramo t, const char *que)
{
    return largo(t) == strlen(que) && empieza(t, que);
}

/* Tal cual, con sus mayúsculas. */
static bool sigue(tramo t, const char *que)
{
    return largo(t) >= strlen(que) && memcmp(t.s, que, strlen(que)) == 0;
}

static int cifra(char c)
{
    c = minuscula(c);
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

/* Una letra escrita de otra forma: en HTML («&amp;», «&#38;», «&#x26;») o en los datos («\/», «\u002F»). Devuelve la letra y
 * avanza; 0 si no es de las que lleva una dirección. */
static char letra_html(tramo *t)
{
    if (*t->s != '&')
        return *t->s++;
    if (empieza(*t, "&amp;")) {
        t->s += 5;
        return '&';
    }
    if (!empieza(*t, "&#"))
        return *t->s++; /* un «&» suelto: muchas páginas lo dejan así */
    t->s += 2;
    const int base = t->s < t->fin && minuscula(*t->s) == 'x' ? 16 : 10;
    int valor = 0;
    if (base == 16)
        t->s++;
    while (t->s < t->fin && *t->s != ';') {
        const int c = cifra(*t->s++);
        if (c < 0 || c >= base || valor > 0x7f)
            return 0;
        valor = valor * base + c;
    }
    if (t->s == t->fin || valor > 0x7f)
        return 0;
    t->s++;
    return (char)valor;
}

static char letra_datos(tramo *t)
{
    if (*t->s != '\\')
        return *t->s++;
    if (largo(*t) >= 2 && t->s[1] == '/') {
        t->s += 2;
        return '/';
    }
    int valor = 0;
    if (largo(*t) < 6 || t->s[1] != 'u')
        return 0;
    for (int i = 2; i < 6; i++) {
        const int c = cifra(t->s[i]);
        if (c < 0)
            return 0;
        valor = valor * 16 + c;
    }
    t->s += 6;
    return valor <= 0x7f ? (char)valor : 0;
}

/* La dirección ya entera y cifrada, o falso. Sin el esquema delante («//sitio/…») es la de siempre. */
static bool direccion(tramo t, char (*letra)(tramo *), char fin[LP_CU_DIR])
{
    static const char esquema[] = { 'h', 't', 't', 'p', 's', ':', '\0' };
    size_t n = 0;

    while (t.s < t.fin && blanco(*t.s))
        t.s++;
    while (t.s < t.fin && blanco(t.fin[-1]))
        t.fin--;
    while (t.s < t.fin) {
        const char c = letra(&t);
        if (c == '\0' || n + sizeof esquema >= LP_CU_DIR)
            return false;
        fin[n++] = c;
    }
    fin[n] = '\0';
    if (fin[0] == '/' && fin[1] == '/') {
        memmove(fin + strlen(esquema), fin, n + 1);
        memcpy(fin, esquema, strlen(esquema));
    }
    return lp_wb_se_pide(fin);
}

/* --- Las etiquetas «meta» --- */

/* La siguiente pareja de una etiqueta, y avanza. Falso al acabar la etiqueta. */
static bool pareja(tramo *t, tramo *clave, tramo *valor)
{
    while (t->s < t->fin && (blanco(*t->s) || *t->s == '/'))
        t->s++;
    if (t->s == t->fin || *t->s == '>')
        return false;
    clave->s = t->s;
    while (t->s < t->fin && !blanco(*t->s) && *t->s != '=' && *t->s != '>' && *t->s != '/')
        t->s++;
    clave->fin = t->s;
    if (t->s == clave->s)
        t->s++; /* un «=» suelto: que no se quede aquí */
    while (t->s < t->fin && blanco(*t->s))
        t->s++;
    *valor = (tramo){ t->s, t->s };
    if (t->s == t->fin || *t->s != '=')
        return true;
    t->s++;
    while (t->s < t->fin && blanco(*t->s))
        t->s++;
    if (t->s == t->fin)
        return true;
    const char comillas = *t->s == '"' || *t->s == '\'' ? *t->s++ : '\0';
    valor->s = t->s;
    while (t->s < t->fin && (comillas != '\0' ? *t->s != comillas : !blanco(*t->s) && *t->s != '>'))
        t->s++;
    valor->fin = t->s;
    if (comillas != '\0' && t->s < t->fin)
        t->s++;
    return true;
}

bool lp_cu_previa(const char *pagina, size_t n, char fin[LP_CU_DIR])
{
    char otra[LP_CU_DIR] = "";
    tramo t = { pagina, pagina + n };

    fin[0] = '\0';
    while ((t.s = largo(t) > 0 ? memchr(t.s, '<', largo(t)) : NULL) != NULL) {
        if (!empieza(t, "<meta") || largo(t) < 6 || !(blanco(t.s[5]) || t.s[5] == '/')) {
            t.s++;
            continue;
        }
        t.s += 5;
        tramo clave, valor, contenido = { t.s, t.s };
        int cual = 0; /* 1: og:image, que manda; 2: la de la otra costumbre */
        while (pareja(&t, &clave, &valor)) {
            if (igual(clave, "content"))
                contenido = valor;
            else if (!igual(clave, "property") && !igual(clave, "name"))
                continue;
            else if (igual(valor, "og:image") || igual(valor, "og:image:url") || igual(valor, "og:image:secure_url"))
                cual = 1;
            else if (igual(valor, "twitter:image") || igual(valor, "twitter:image:src"))
                cual = 2;
        }
        if (cual == 1 && direccion(contenido, letra_html, fin))
            return true;
        if (cual == 2 && otra[0] == '\0' && !direccion(contenido, letra_html, otra))
            otra[0] = '\0';
    }
    memcpy(fin, otra, sizeof otra);
    return fin[0] != '\0';
}

/* --- El título --- */

/* Una letra escrita de otra forma, la que sea. Devuelve su número y avanza; 0 si no se entiende y se quita. */
static unsigned long letra_escrita(tramo *t)
{
    static const struct { const char *que; char letra; } nombres[] = {
        { "&amp;", '&' }, { "&quot;", '"' }, { "&apos;", '\'' }, { "&lt;", '<' }, { "&gt;", '>' }, { "&nbsp;", ' ' },
    };
    for (size_t i = 0; i < sizeof nombres / sizeof nombres[0]; i++)
        if (empieza(*t, nombres[i].que)) {
            t->s += strlen(nombres[i].que);
            return (unsigned char)nombres[i].letra;
        }
    if (!empieza(*t, "&#"))
        return (unsigned char)*t->s++;
    t->s += 2;
    const unsigned base = t->s < t->fin && minuscula(*t->s) == 'x' ? 16 : 10;
    unsigned long valor = 0;
    if (base == 16)
        t->s++;
    while (t->s < t->fin && *t->s != ';') {
        const int c = cifra(*t->s++);
        valor = c < 0 || (unsigned)c >= base || valor > 0x10ffff ? 0x110000 : valor * base + (unsigned)c;
    }
    if (t->s < t->fin)
        t->s++;
    return valor > 0x10ffff || (valor >= 0xd800 && valor < 0xe000) ? 0 : valor;
}

static bool escrito(tramo t, char fin[LP_CU_TITULO])
{
    size_t n = 0;

    while (t.s < t.fin) {
        char letra[4];
        size_t m = 1;
        const bool cruda = *t.s != '&'; /* las de más de un byte ya vienen puestas */
        const unsigned long c = letra_escrita(&t);
        if (c <= ' ') {
            if (n == 0 || fin[n - 1] == ' ')
                continue;
            letra[0] = ' ';
        } else if (cruda || c < 0x80) {
            letra[0] = (char)c;
        } else if (c < 0x800) {
            letra[0] = (char)(0xc0 | c >> 6);
            letra[1] = (char)(0x80 | (c & 0x3f));
            m = 2;
        } else if (c < 0x10000) {
            letra[0] = (char)(0xe0 | c >> 12);
            letra[1] = (char)(0x80 | (c >> 6 & 0x3f));
            letra[2] = (char)(0x80 | (c & 0x3f));
            m = 3;
        } else {
            letra[0] = (char)(0xf0 | c >> 18);
            letra[1] = (char)(0x80 | (c >> 12 & 0x3f));
            letra[2] = (char)(0x80 | (c >> 6 & 0x3f));
            letra[3] = (char)(0x80 | (c & 0x3f));
            m = 4;
        }
        if (n + m >= LP_CU_TITULO) { /* cortado, sin partir la última */
            while (n > 0 && ((unsigned char)fin[n - 1] & 0xc0) == 0x80)
                n--;
            n -= n > 0 && (unsigned char)fin[n - 1] >= 0xc0;
            break;
        }
        memcpy(fin + n, letra, m);
        n += m;
    }
    while (n > 0 && fin[n - 1] == ' ')
        n--;
    fin[n] = '\0';
    return n > 0;
}

bool lp_cu_titulo(const char *pagina, size_t n, char fin[LP_CU_TITULO])
{
    char suyo[LP_CU_TITULO] = "";
    tramo t = { pagina, pagina + n };

    fin[0] = '\0';
    while ((t.s = largo(t) > 0 ? memchr(t.s, '<', largo(t)) : NULL) != NULL) {
        if (suyo[0] == '\0' && empieza(t, "<title") && largo(t) > 6 && (t.s[6] == '>' || blanco(t.s[6]))) {
            const char *desde = memchr(t.s, '>', largo(t));
            const char *hasta = desde != NULL ? memchr(desde, '<', (size_t)(t.fin - desde)) : NULL;
            if (hasta == NULL)
                break;
            escrito((tramo){ desde + 1, hasta }, suyo);
            t.s = hasta;
            continue;
        }
        if (!empieza(t, "<meta") || largo(t) < 6 || !(blanco(t.s[5]) || t.s[5] == '/')) {
            t.s++;
            continue;
        }
        t.s += 5;
        tramo clave, valor, contenido = { t.s, t.s };
        bool es = false;
        while (pareja(&t, &clave, &valor)) {
            if (igual(clave, "content"))
                contenido = valor;
            else if (igual(clave, "property") || igual(clave, "name"))
                es = es || igual(valor, "og:title");
        }
        if (es && escrito(contenido, fin))
            return true;
    }
    memcpy(fin, suyo, sizeof suyo);
    return fin[0] != '\0';
}

/* --- La cuadrada --- */

/* Las dos son del mismo juego si comparten un trozo largo de su nombre. */
#define PARECIDO 12
static bool mismo_juego(const char *una, const char *otra)
{
    const char *a = strchr(una + strcspn(una, ":") + 3, '/'), *b = strchr(otra + strcspn(otra, ":") + 3, '/');

    while (a != NULL && b != NULL && *a != '\0') {
        const size_t n = strcspn(++a, "./?&=");
        if (n >= PARECIDO)
            for (const char *c = b; *c != '\0';) {
                const size_t m = strcspn(++c, "./?&=");
                if (m == n && memcmp(a, c, n) == 0)
                    return true;
                c += m;
            }
        a += n;
    }
    return false;
}

/* Donde los datos de la página dicen la carátula: las dos formas comprobadas (docs/estudio/11-juegos-nube.md, 11.10). */
static bool cuadrada(const char *pagina, size_t n, const char *previa, char fin[LP_CU_DIR])
{
    static const char *const antes[] = { "\"Image_Tile\":{\"URL\":\"", "\"tileImageUrl\":\"" };

    for (tramo t = { pagina, pagina + n }; (t.s = largo(t) > 0 ? memchr(t.s, '"', largo(t)) : NULL) != NULL; t.s++)
        for (size_t i = 0; i < sizeof antes / sizeof antes[0]; i++) {
            if (!sigue(t, antes[i]))
                continue;
            tramo valor = { t.s + strlen(antes[i]), NULL };
            valor.fin = memchr(valor.s, '"', (size_t)(t.fin - valor.s));
            if (valor.fin != NULL && direccion(valor, letra_datos, fin) && mismo_juego(fin, previa))
                return true;
        }
    return false;
}

lp_cu_que lp_cu_buscar(const char *pagina, size_t n, char fin[LP_CU_DIR])
{
    char previa[LP_CU_DIR];

    if (!lp_cu_previa(pagina, n, previa)) {
        fin[0] = '\0';
        return LP_CU_NO;
    }
    if (cuadrada(pagina, n, previa, fin))
        return LP_CU_CUADRADA;
    memcpy(fin, previa, sizeof previa);
    return LP_CU_PREVIA;
}

bool lp_cu_vale(double ancho, double alto)
{
    const double menor = ancho < alto ? ancho : alto, mayor = ancho < alto ? alto : ancho;
    return menor >= 200 && mayor <= 3 * menor;
}
