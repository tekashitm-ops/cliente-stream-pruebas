#include "LPJuegosEscena.h"
#include "../Piel/lp_piel_juegos.h"
/* Los iconos de las pestañas y el foco de los botones son los mismos. */
#include "../Piel/lp_piel_inicio.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEDO 44.0 /* puntos de pantalla: lo mínimo para tocar sin fallar */

/* Textos propios, todos [TXT-trad]. «Ordenar por: …» sí es de la fuente; los dos órdenes, nuestros. */
#define TXT_RECIENTES  "Ordenar por: Jugados recientemente"
#define TXT_POR_NOMBRE "Ordenar por: Nombre (A-Z)"
#define TXT_NADA       "No se ha encontrado ningún juego."

static const lp_dibujo FLECHA = LP_PIEL_JU_DIBUJO_FLECHA, ORDEN = LP_PIEL_JU_DIBUJO_ORDEN,
                       BUSCADOR = LP_PIEL_DIBUJO_PESTANA_2;
static const lp_dibujo TARJETA[2] = { LP_PIEL_JU_DIBUJO_TARJETA_1, LP_PIEL_JU_DIBUJO_TARJETA_2 };
static const double TARJETA_X[2] = { LP_PIEL_JU_TARJETA_1_X, LP_PIEL_JU_TARJETA_2_X };
static const LPClave TARJETA_NOMBRE[2] = { LP_T_JUEGOS_BIBLIOTECA, LP_T_JUEGOS_NUBE };

/* En una línea: si no cabe acaba en «…», sin dejar a medias ninguna letra. */
static void recortar(char fin[LP_ES_TEXTO], const char *que, double mayuscula, double ancho, lp_es_medidor medir, void *quien)
{
    static const char puntos[] = "…";
    size_t n = strlen(que);

    if (n < LP_ES_TEXTO) {
        memcpy(fin, que, n + 1);
        if (medir(quien, fin, mayuscula, LP_LETRA_FINA) <= ancho)
            return;
    }
    n = n < LP_ES_TEXTO - sizeof puntos ? n : LP_ES_TEXTO - sizeof puntos;
    for (; n > 0; n--) {
        if (((unsigned char)que[n] & 0xc0) == 0x80 || que[n - 1] == ' ')
            continue;
        memcpy(fin, que, n);
        memcpy(fin + n, puntos, sizeof puntos);
        if (medir(quien, fin, mayuscula, LP_LETRA_FINA) <= ancho)
            return;
    }
    fin[0] = '\0';
}

void lp_je_medir(lp_je_datos *d, lp_es_medidor medir, void *quien)
{
    size_t desde;

    lp_te_palabra(&d->teclado, d->busca, &desde);
    d->ancho_palabra = lp_te_ancho(d->busca, desde, LP_PIEL_JU_CAMPO_MAYUSCULA, medir, quien);
    d->ancho_busca = lp_te_ancho(d->busca, lp_te_delante(&d->teclado, d->busca), LP_PIEL_JU_CAMPO_MAYUSCULA, medir, quien);
    d->ancho_ayuda = medir(quien, lp_texto(LP_T_CAMBIAR_PESTANAS), LP_PIEL_AYUDA_TEXTO_MAYUSCULA, LP_LETRA_FINA);
    d->ventana_lineas = d->ventana.n > 0 && d->ventana.titulo == NULL ? lp_av_lineas(d->ventana.mensaje, medir, quien) : 0;
    d->ventana_titulo[0] = '\0';
    if (d->ventana.n > 0 && d->ventana.titulo != NULL)
        recortar(d->ventana_titulo, d->ventana.titulo, LP_PIEL_JU_VENTANA_TITULO_MAYUSCULA, LP_PIEL_JU_VENTANA_ANCHO, medir, quien);
}

/* --- Los juegos de cada página --- */

static bool es_cuadricula(lp_je_pagina p)
{
    return p == LP_JE_BIBLIOTECA || p == LP_JE_NUBE || p == LP_JE_HALLADOS;
}

static size_t todos(const lp_je_datos *d, size_t *indices)
{
    lp_ct_peticion que = { LP_CT_TODOS, LP_CT_RECIENTES, NULL };

    if (es_cuadricula(d->pagina))
        que.orden = d->orden;
    if (d->pagina == LP_JE_BIBLIOTECA)
        que.cuales = LP_CT_DEL_PC;
    else if (d->pagina == LP_JE_NUBE)
        que.cuales = LP_CT_DE_NUBE;
    else if (d->pagina == LP_JE_BUSCAR || d->pagina == LP_JE_HALLADOS)
        que.busca = d->busca;
    if (d->pagina == LP_JE_BUSCAR && (d->escribiendo || d->busca[0] == '\0'))
        return 0;
    size_t n = lp_ct_lista(d->catalogo, que, indices, LP_CT_MAX);

    /* Uno guardado puede llamarse distinto que en el catálogo: también sale, en su fila, si allí es el nombre el que vale. */
    if (que.busca != NULL && que.busca[0] != '\0' && d->indice != NULL)
        for (size_t i = 0; i < d->catalogo->n && n < LP_CT_MAX; i++) {
            const lp_ct_juego *j = &d->catalogo->juegos[i];
            if (j->codigo[0] == '\0' || lp_ct_lleva(j->nombre, que.busca))
                continue;
            const size_t p = lp_in_posicion(d->indice, j->codigo);
            if (p != (size_t)-1 && lp_ct_lleva(d->indice->juegos[p].nombre, que.busca))
                indices[n++] = i;
        }
    return n;
}

/* Si en esta página los juegos van en filas por su origen. */
static bool en_filas(const lp_je_datos *d)
{
    return d->pagina == LP_JE_BUSCAR && !d->escribiendo && d->busca[0] != '\0';
}

/* Cuál de las tres filas se mira: en la cuadrícula de lo encontrado, la elegida; en las demás, la de los guardados. */
static size_t grupo_de_pagina(const lp_je_datos *d)
{
    return d->pagina == LP_JE_HALLADOS ? d->grupo : LP_JE_MIAS;
}

static size_t cuantos_hay(const lp_je_datos *d, size_t grupo)
{
    static size_t indices[LP_CT_MAX]; /* grande para la pila; todo esto va en el hilo principal */

    if (grupo == LP_JE_MIAS)
        return todos(d, indices);
    return grupo < LP_JE_GRUPOS_BUSCAR && d->indice != NULL && d->busca[0] != '\0' ? d->hallado.n[grupo - 1] : 0;
}

/* Si no caben en la fila, el último sitio es para «Ver todo». */
static bool con_ver_todo(const lp_je_datos *d, size_t cuantos)
{
    return d->pagina == LP_JE_BUSCAR && cuantos > LP_JE_FILA;
}

/* Cuántos se ven de una fila, o de la página. */
static size_t a_la_vista(const lp_je_datos *d, size_t cuantos)
{
    if (es_cuadricula(d->pagina) || cuantos <= LP_JE_FILA)
        return cuantos;
    return con_ver_todo(d, cuantos) ? LP_JE_FILA - 1 : LP_JE_FILA;
}

size_t lp_je_lista(const lp_je_datos *d, size_t *indices)
{
    return a_la_vista(d, todos(d, indices));
}

/* Un juego de una fila: guardado o del catálogo. */
typedef struct {
    const lp_ct_juego *mio;
    const lp_in_juego *suyo;
    uint32_t numero;
    lp_ct_caratula caratula;
    const char *nombre;
} juego;

/* El «puesto» de esa fila, contado entre todos los suyos. */
static bool de_fila(const lp_je_datos *d, size_t grupo, size_t puesto, juego *j)
{
    static size_t indices[LP_CT_MAX];

    *j = (juego){ 0 };
    if (grupo == LP_JE_MIAS) {
        if (puesto >= todos(d, indices))
            return false;
        j->mio = &d->catalogo->juegos[indices[puesto]];
        j->numero = j->mio->numero;
        j->caratula = j->mio->caratula;
        j->nombre = j->mio->nombre;
        return true;
    }
    if (puesto >= cuantos_hay(d, grupo))
        return false;
    const size_t p = d->hallado.de[grupo - 1][puesto];
    if (p >= d->indice->n)
        return false;
    j->suyo = &d->indice->juegos[p];
    j->numero = LP_IN_NUMERO + (uint32_t)p;
    j->caratula = (lp_ct_caratula)j->suyo->caratula;
    j->nombre = j->suyo->nombre;
    return true;
}

/* El juego que hay en una carátula de la página. */
static bool en_sitio(const lp_je_datos *d, lp_je_sitio s, juego *j)
{
    if (s.que != LP_JE_CARATULA || d->pagina == LP_JE_FICHA)
        return false;
    if (en_filas(d)) {
        const size_t grupo = s.indice / LP_JE_FILA, col = s.indice % LP_JE_FILA;
        return grupo < LP_JE_GRUPOS_BUSCAR && col < a_la_vista(d, cuantos_hay(d, grupo)) && de_fila(d, grupo, col, j);
    }
    if (d->pagina == LP_JE_HALLADOS)
        return de_fila(d, d->grupo, s.indice, j);
    static size_t indices[LP_CT_MAX];
    if (s.indice >= lp_je_lista(d, indices))
        return false;
    return de_fila(d, LP_JE_MIAS, s.indice, j);
}

void lp_je_buscar(lp_je_datos *d)
{
    static char fuera[LP_WB_MAX][LP_WB_CODIGO];
    size_t n = 0;

    memset(&d->hallado, 0, sizeof d->hallado);
    if (d->indice == NULL)
        return;
    for (size_t i = 0; d->catalogo != NULL && i < d->catalogo->n && n < LP_WB_MAX; i++)
        if (d->catalogo->juegos[i].codigo[0] != '\0')
            memcpy(fuera[n++], d->catalogo->juegos[i].codigo, LP_WB_CODIGO);
    for (int g = 0; g < 2; g++)
        d->hallado.n[g] = lp_in_buscar(d->indice, d->busca, g == 1, (const char (*)[LP_WB_CODIGO])fuera, n,
                                       d->hallado.de[g], LP_JE_TOPE);
}

bool lp_je_existe(const lp_je_datos *d, lp_je_sitio s)
{
    juego j;

    switch (s.que) {
    case LP_JE_CARATULA: return en_sitio(d, s, &j);
    case LP_JE_TARJETA:  return d->pagina == LP_JE_INICIO && s.indice < 2;
    case LP_JE_VER_TODO: return s.indice < LP_JE_GRUPOS_BUSCAR && en_filas(d) && con_ver_todo(d, cuantos_hay(d, s.indice));
    case LP_JE_ATRAS:    return es_cuadricula(d->pagina) || d->pagina == LP_JE_FICHA;
    case LP_JE_ORDEN:    return es_cuadricula(d->pagina) && grupo_de_pagina(d) == LP_JE_MIAS &&
                                cuantos_hay(d, LP_JE_MIAS) > 1;
    case LP_JE_CAMPO:    return d->pagina == LP_JE_BUSCAR;
    case LP_JE_TECLA:    return d->pagina == LP_JE_BUSCAR && d->escribiendo && lp_te_existe(&d->teclado, s.indice);
    case LP_JE_BOTON:    return s.indice < d->ventana.n;
    case LP_JE_TRANSMITIR: return d->pagina == LP_JE_FICHA && d->ficha.llegada;
    }
    return false;
}

lp_je_sitio lp_je_al_abrir(const lp_je_datos *d)
{
    if (d->pagina == LP_JE_FICHA)
        return (lp_je_sitio){ d->ficha.llegada ? LP_JE_TRANSMITIR : LP_JE_ATRAS, 0 };
    if (d->pagina == LP_JE_BUSCAR && d->escribiendo)
        return (lp_je_sitio){ LP_JE_TECLA, lp_te_primera(false) };
    for (size_t g = 0; g < (en_filas(d) ? LP_JE_GRUPOS_BUSCAR : 1); g++) {
        const lp_je_sitio primera = { LP_JE_CARATULA, g * LP_JE_FILA };
        if (lp_je_existe(d, primera))
            return primera;
    }
    return (lp_je_sitio){ d->pagina == LP_JE_INICIO ? LP_JE_TARJETA : d->pagina == LP_JE_BUSCAR ? LP_JE_CAMPO : LP_JE_ATRAS, 0 };
}

/* --- Ir y venir --- */

static void poner_teclado(lp_je_datos *d)
{
    if (!d->escribiendo)
        d->teclado = (lp_te_estado){ .sugiere = true };
    d->escribiendo = true;
}

void lp_je_abrir(lp_je_datos *d, lp_je_pagina pagina)
{
    d->pagina = pagina;
    d->escribiendo = false;
    if (pagina == LP_JE_INICIO || pagina == LP_JE_BUSCAR) {
        d->busca[0] = '\0';
        lp_je_buscar(d);
    }
    if (pagina == LP_JE_BUSCAR)
        poner_teclado(d); /* la Portal lo saca nada más entrar (7.0.0) */
    d->foco = lp_je_al_abrir(d);
}

bool lp_je_dentro(const lp_je_datos *d)
{
    return es_cuadricula(d->pagina) || d->pagina == LP_JE_FICHA;
}

bool lp_je_volver(lp_je_datos *d)
{
    if (d->pagina == LP_JE_FICHA) {
        d->pagina = d->ficha_de;
        d->foco = d->ficha_foco;
        if (!lp_je_existe(d, d->foco))
            d->foco = lp_je_al_abrir(d);
    } else if (d->pagina == LP_JE_HALLADOS) {
        d->pagina = LP_JE_BUSCAR;
        d->foco = (lp_je_sitio){ LP_JE_VER_TODO, d->grupo };
        if (!lp_je_existe(d, d->foco))
            d->foco = lp_je_al_abrir(d);
    } else if (es_cuadricula(d->pagina)) {
        d->foco = (lp_je_sitio){ LP_JE_TARJETA, d->pagina == LP_JE_NUBE };
        d->pagina = LP_JE_INICIO;
    } else if (d->escribiendo && !lp_te_recoger(&d->teclado)) {
        d->escribiendo = false;
        d->foco = (lp_je_sitio){ LP_JE_CAMPO, 0 };
    } else {
        return d->escribiendo; /* solo se han recogido las opciones de una tecla */
    }
    return true;
}

/* La ficha de «j», con lo que ya dice el índice. */
static void abrir_ficha(lp_je_datos *d, const lp_in_juego *j)
{
    memset(&d->ficha, 0, sizeof d->ficha);
    memcpy(d->ficha.id, j->id, sizeof d->ficha.id);
    memcpy(d->ficha.nombre, j->nombre, sizeof d->ficha.nombre);
    d->ficha.suscripcion = j->suscripcion;
    d->ficha_de = d->pagina;
    d->ficha_foco = d->foco;
    d->pagina = LP_JE_FICHA;
    d->foco = lp_je_al_abrir(d);
}

void lp_je_ficha_llegada(lp_je_datos *d)
{
    if (d->ficha.llegada)
        return;
    d->ficha.llegada = true;
    if (d->pagina == LP_JE_FICHA)
        d->foco = lp_je_al_abrir(d);
}

bool lp_je_tecleando(const lp_je_datos *d)
{
    return d->pagina == LP_JE_BUSCAR && d->escribiendo && d->ventana.n == 0 && d->foco.que == LP_JE_TECLA;
}

lp_je_sitio lp_je_elegido(const lp_je_datos *d)
{
    if (d->ventana.n > 0)
        return (lp_je_sitio){ LP_JE_BOTON, d->foco_ventana };
    if (lp_je_tecleando(d))
        return (lp_je_sitio){ LP_JE_TECLA, lp_te_enfocada(&d->teclado, d->foco.indice) };
    return d->foco;
}

static void teclear(lp_je_datos *d, size_t tecla)
{
    size_t foco = d->foco.que == LP_JE_TECLA ? d->foco.indice : LP_TE_NADIE;
    char antes[sizeof d->busca];
    memcpy(antes, d->busca, sizeof antes);
    const bool listo = lp_te_pulsar(&d->teclado, d->busca, sizeof d->busca, tecla, &foco);
    if (strcmp(antes, d->busca) != 0)
        lp_je_buscar(d);

    if (listo) {
        d->escribiendo = false;
        d->foco = lp_je_al_abrir(d); /* lo primero que se ha encontrado */
    } else if (d->foco.que == LP_JE_TECLA) {
        d->foco.indice = foco;
    }
}

bool lp_je_atajo(lp_je_datos *d, lp_te_boton boton)
{
    if (!lp_je_tecleando(d))
        return false;
    teclear(d, lp_te_atajo(boton));
    return true;
}

size_t lp_je_palabra(const lp_je_datos *d, size_t *desde)
{
    *desde = 0;
    return d->escribiendo ? lp_te_palabra(&d->teclado, d->busca, desde) : 0;
}

void lp_je_sugerir(lp_je_datos *d, const char *const *palabras, size_t n)
{
    size_t otro = 0;

    lp_te_sugerir(&d->teclado, palabras, n, d->foco.que == LP_JE_TECLA ? &d->foco.indice : &otro);
}

bool lp_je_mantener(lp_je_datos *d, lp_je_sitio s, bool escrita)
{
    if (d->pagina != LP_JE_BUSCAR || !d->escribiendo || d->ventana.n != 0 || s.que != LP_JE_TECLA ||
        !lp_te_mantener(&d->teclado, d->busca, s.indice, escrita))
        return false;
    lp_je_buscar(d);
    return true;
}

lp_je_fin lp_je_aceptar(lp_je_datos *d, lp_je_sitio s, size_t *cual)
{
    juego j;

    if (d->ventana.n > 0) {
        if (s.que != LP_JE_BOTON || s.indice >= d->ventana.n)
            return LP_JE_HECHO;
        *cual = d->foco_ventana = s.indice;
        return LP_JE_CONTESTA;
    }
    if (!lp_je_existe(d, s))
        return LP_JE_HECHO;
    if (s.que != LP_JE_TECLA)
        d->foco = s;
    switch (s.que) {
    case LP_JE_CARATULA:
        en_sitio(d, s, &j);
        if (j.mio != NULL) {
            *cual = (size_t)(j.mio - d->catalogo->juegos);
            return LP_JE_JUEGO;
        }
        *cual = (size_t)(j.suyo - d->indice->juegos);
        abrir_ficha(d, j.suyo);
        return LP_JE_FICHA_NUEVA;
    case LP_JE_TARJETA:
        lp_je_abrir(d, s.indice == 1 ? LP_JE_NUBE : LP_JE_BIBLIOTECA);
        break;
    case LP_JE_VER_TODO:
        d->grupo = s.indice;
        lp_je_abrir(d, LP_JE_HALLADOS);
        break;
    case LP_JE_ATRAS:
        lp_je_volver(d);
        break;
    case LP_JE_ORDEN:
        d->orden = d->orden == LP_CT_RECIENTES ? LP_CT_POR_NOMBRE : LP_CT_RECIENTES;
        break;
    case LP_JE_CAMPO:
        poner_teclado(d);
        d->foco = lp_je_al_abrir(d);
        break;
    case LP_JE_TECLA:
        teclear(d, s.indice);
        break;
    case LP_JE_TRANSMITIR:
        return LP_JE_JUGAR;
    case LP_JE_BOTON:
        break;
    }
    return LP_JE_HECHO;
}

const lp_ct_juego *lp_je_con_opciones(lp_je_datos *d, lp_je_sitio s)
{
    juego j;

    if (d->ventana.n > 0 || !en_sitio(d, s, &j) || j.mio == NULL)
        return NULL;
    d->foco = s;
    return j.mio;
}

const lp_in_juego *lp_je_resultado(lp_je_datos *d, lp_je_sitio s)
{
    juego j;

    if (d->ventana.n > 0 || !en_sitio(d, s, &j) || j.suyo == NULL)
        return NULL;
    d->foco = s;
    return j.suyo;
}

uint32_t lp_je_enfocado(const lp_je_datos *d)
{
    juego j;
    return en_sitio(d, d->foco, &j) ? j.numero : 0;
}

void lp_je_reenfocar(lp_je_datos *d, uint32_t numero)
{
    static size_t indices[LP_CT_MAX];
    juego j;

    if (numero != 0) {
        const size_t n = en_filas(d) ? LP_JE_GRUPOS_BUSCAR * LP_JE_FILA
                         : d->pagina == LP_JE_HALLADOS ? cuantos_hay(d, d->grupo) : lp_je_lista(d, indices);
        for (size_t i = 0; i < n; i++)
            if (en_sitio(d, (lp_je_sitio){ LP_JE_CARATULA, i }, &j) && j.numero == numero)
                d->foco = (lp_je_sitio){ LP_JE_CARATULA, i };
    }
    if (!lp_je_existe(d, d->foco))
        d->foco = lp_je_al_abrir(d);
}

/* --- Poner piezas --- */

typedef struct {
    lp_je_escena *e;
    const lp_je_datos *d;
    const lp_lienzo *l;
    double puntos;
    lp_corrido c;
} hoja;

static lp_pieza *nueva(const hoja *h, lp_pz_que que, lp_je_grupo grupo, double x, double y)
{
    lp_pieza *p = &h->e->piezas[h->e->n < LP_JE_PIEZAS ? h->e->n++ : LP_JE_PIEZAS - 1];

    memset(p, 0, sizeof *p);
    p->que = que;
    p->grupo = (lp_es_grupo)grupo;
    p->x = x;
    p->y = y;
    p->alfa = 1;
    return p;
}

static lp_pieza *caja(const hoja *h, lp_pz_que que, lp_je_grupo grupo, double x, double y, double ancho, double alto,
                      double radio, uint32_t color)
{
    lp_pieza *p = nueva(h, que, grupo, x, y);
    p->ancho = ancho;
    p->alto = alto;
    p->radio = radio;
    p->color = color;
    return p;
}

static lp_pieza *dibujo(const hoja *h, lp_je_grupo grupo, const lp_dibujo *que, double x, double y)
{
    lp_pieza *p = nueva(h, LP_PZ_DIBUJO, grupo, x, y);
    p->dibujo = que;
    p->ancho = que->ancho;
    p->alto = que->alto;
    return p;
}

static void centrado(const hoja *h, lp_je_grupo grupo, const lp_dibujo *que, double x, double y)
{
    dibujo(h, grupo, que, x - que->ancho / 2, y - que->alto / 2);
}

/* Si no cabe en la pieza, se corta por una letra entera. */
static void escribir(lp_pieza *p, const char *que)
{
    size_t n = strlen(que);

    if (n >= LP_ES_TEXTO) {
        n = LP_ES_TEXTO - 1;
        while (n > 0 && ((unsigned char)que[n] & 0xc0) == 0x80)
            n--;
    }
    memcpy(p->texto, que, n);
    p->texto[n] = '\0';
}

static lp_pieza *texto(const hoja *h, lp_je_grupo grupo, const char *que, double x, double base, double mayuscula,
                       lp_es_letra letra, int ancla)
{
    lp_pieza *p = nueva(h, LP_PZ_TEXTO, grupo, x, base);
    escribir(p, que);
    p->mayuscula = mayuscula;
    p->letra = letra;
    p->ancla = ancla;
    p->color = 0xffffff;
    return p;
}

static void anillo(const hoja *h, lp_je_grupo grupo, double x, double y, double ancho, double alto, double radio)
{
    const double s = LP_PIEL_JU_FOCO_SEPARA;
    caja(h, LP_PZ_PASTILLA, grupo, x - s, y - s, ancho + 2 * s, alto + 2 * s, radio + s, LP_PIEL_JU_FOCO_COLOR)->grosor =
        LP_PIEL_JU_FOCO_GROSOR;
    if (grupo != LP_JE_ENCIMA)
        h->e->foco = h->e->n;
}

static void anillo_con_luz(const hoja *h, lp_je_grupo grupo, double x, double y, double ancho, double alto, double radio)
{
    anillo(h, grupo, x, y, ancho, alto, radio);
    h->e->anillo = h->e->n;
}

/* Con una ventana puesta solo se toca la ventana. Si es más bajo que un dedo, se toca también por encima y por debajo;
 * las teclas no, que van pegadas. */
static void toque(const hoja *h, lp_je_sitio sitio, lp_je_grupo grupo, const char *nombre, double x, double y, double ancho,
                  double alto)
{
    const double falta = sitio.que == LP_JE_TECLA ? 0 : fmax(0, DEDO / h->puntos - alto);
    y -= falta / 2;
    alto += falta;
    if (h->e->toques_n < LP_JE_TOQUES && (h->d->ventana.n == 0 || grupo == LP_JE_ENCIMA))
        h->e->toques[h->e->toques_n++] = (lp_je_toque){ sitio, grupo, x, y, ancho, alto, nombre };
}

static bool enfocado(const hoja *h, lp_je_que que, size_t indice)
{
    if (h->d->ventana.n > 0)
        return que == LP_JE_BOTON && h->d->foco_ventana == indice; /* el de detrás se apaga mientras */
    return !h->d->sin_foco && h->d->foco.que == que && h->d->foco.indice == indice;
}

/* --- Carátulas --- */

static double columna(size_t i)
{
    return LP_PIEL_JU_X + (double)i * LP_PIEL_JU_SALTO;
}

/* Hasta que llega la imagen, el hueco gris; si no la hay, con el nombre. Rodando, lo del foco va en su grupo. */
static void caratula(const hoja *h, lp_je_grupo grupo, size_t puesto, const juego *j, double x, double y, bool se_toca)
{
    const double lado = LP_PIEL_JU_LADO, margen = LP_PIEL_JU_NOMBRE_X;
    const bool foco = enfocado(h, LP_JE_CARATULA, puesto);
    const lp_je_grupo encima = grupo == LP_JE_RUEDA ? LP_JE_FOCO : grupo;

    caja(h, j->caratula == LP_CT_PUESTA ? LP_PZ_CARATULA : LP_PZ_PASTILLA, grupo, x, y, lado, lado, LP_PIEL_JU_RADIO,
         LP_PIEL_JU_HUECO)->imagen = j->numero;
    if (foco)
        caja(h, LP_PZ_SOMBRA, encima, x, y, lado, lado, LP_PIEL_JU_RADIO, 0);
    if (foco || j->caratula == LP_CT_SIN) {
        lp_pieza *p = texto(h, foco ? encima : grupo, j->nombre, x + margen, y + lado - LP_PIEL_JU_NOMBRE_SUBE, LP_PIEL_JU_NOMBRE_MAYUSCULA,
                            LP_LETRA_FINA, -1);
        p->ancho = lado - 2 * margen;
        p->linea = -LP_PIEL_JU_NOMBRE_LINEA; /* hacia arriba: «y» es la base de la última */
    }
    if (foco)
        anillo_con_luz(h, encima, x, y, lado, lado, LP_PIEL_JU_RADIO);
    if (se_toca)
        toque(h, (lp_je_sitio){ LP_JE_CARATULA, puesto }, grupo, j->nombre, x, y, lado, lado);
}

/* --- Inicio --- */

/* Lo que falta por abajo para que quepan las tarjetas: la fila sube una parte y las tarjetas se quedan más bajas. */
typedef struct {
    double sube, ayuda, tarjeta_y, tarjeta_alto;
} reparto;

static reparto repartir(const lp_lienzo *l)
{
    const double fondo = LP_PIEL_JU_AYUDA_Y + LP_PIEL_JU_AYUDA_ALTO;
    const double falta = fmax(0, fondo - (l->seguro.y + l->seguro.alto));
    reparto r = { .ayuda = -falta };

    r.sube = fmin(falta * 0.47, LP_PIEL_JU_TITULO_BASE - LP_PIEL_JU_TITULO_MAYUSCULA -
                                    (LP_PIEL_PESTANAS_Y + LP_PIEL_PESTANAS_ALTO) - 24); /* [APROX] sin tocar las pestañas */
    r.tarjeta_y = LP_PIEL_JU_TARJETA_Y - r.sube;
    r.tarjeta_alto = LP_PIEL_JU_TARJETA_Y + LP_PIEL_JU_TARJETA_ALTO - falta - r.tarjeta_y;
    return r;
}

static void tarjeta(const hoja *h, size_t i, reparto r)
{
    static const double alfas[3] = LP_PIEL_JU_PILA_ALFAS;
    const double x = TARJETA_X[i] + h->c.izquierda, y = r.tarjeta_y, lado = LP_PIEL_JU_PILA_LADO;
    const double pila_x = x + LP_PIEL_JU_PILA_X, pila_y = y + r.tarjeta_alto - LP_PIEL_JU_PILA_SUBE;
    const char *nombre = lp_texto(TARJETA_NOMBRE[i]);

    caja(h, LP_PZ_ARTE, LP_JE_FIJO, x, y, LP_PIEL_JU_TARJETA_ANCHO, r.tarjeta_alto, LP_PIEL_JU_TARJETA_RADIO,
         LP_PIEL_JU_TARJETA_COLOR)->imagen = (uint32_t)i;
    texto(h, LP_JE_FIJO, nombre, x + LP_PIEL_JU_TARJETA_TEXTO_X, y + LP_PIEL_JU_TARJETA_TEXTO_BASE,
          LP_PIEL_JU_TARJETA_MAYUSCULA, LP_LETRA_FINA, -1);
    for (int k = 0; k < 3; k++)
        caja(h, LP_PZ_PASTILLA, LP_JE_FIJO, pila_x, pila_y, lado + (2 - k) * LP_PIEL_JU_PILA_SALTO, lado, LP_PIEL_JU_PILA_RADIO,
             LP_PIEL_JU_PILA_COLOR)->alfa = alfas[k];
    centrado(h, LP_JE_FIJO, &TARJETA[i], pila_x + lado / 2, pila_y + lado / 2);
    if (enfocado(h, LP_JE_TARJETA, i))
        anillo_con_luz(h, LP_JE_FIJO, x, y, LP_PIEL_JU_TARJETA_ANCHO, r.tarjeta_alto, LP_PIEL_JU_TARJETA_RADIO);
    toque(h, (lp_je_sitio){ LP_JE_TARJETA, i }, LP_JE_FIJO, nombre, x, y, LP_PIEL_JU_TARJETA_ANCHO, r.tarjeta_alto);
}

/* Con fondo propio: pisa la primera tarjeta. */
static void ayuda(const hoja *h)
{
    const double abajo = repartir(h->l).ayuda;
    const double izquierda = LP_PIEL_JU_AYUDA_X, fin = LP_PIEL_AYUDA_TEXTO_X + h->d->ancho_ayuda + LP_PIEL_JU_AYUDA_MARGEN;
    lp_escena sola;

    memset(&sola, 0, sizeof sola);
    lp_escena_ayuda(&sola, h->l, abajo);
    caja(h, LP_PZ_PASTILLA, LP_JE_AYUDA, izquierda + h->c.izquierda, LP_PIEL_JU_AYUDA_Y + abajo, fin - izquierda,
         LP_PIEL_JU_AYUDA_ALTO, LP_PIEL_JU_AYUDA_RADIO, LP_PIEL_JU_AYUDA_COLOR);
    for (size_t i = 0; i < sola.n; i++) {
        lp_pieza *p = nueva(h, sola.piezas[i].que, LP_JE_AYUDA, 0, 0);
        *p = sola.piezas[i];
        p->grupo = (lp_es_grupo)LP_JE_AYUDA;
    }
}

static void inicio(const hoja *h)
{
    const reparto r = repartir(h->l);
    const double y = LP_PIEL_JU_FILA_Y - r.sube;
    static size_t indices[LP_CT_MAX];
    const size_t n = lp_je_lista(h->d, indices);
    juego j;

    texto(h, LP_JE_FIJO, lp_texto(LP_T_PESTANA_JUEGOS), LP_PIEL_JU_TITULO_X + h->c.izquierda, LP_PIEL_JU_TITULO_BASE - r.sube,
          LP_PIEL_JU_TITULO_MAYUSCULA, LP_LETRA_FINA, -1);
    for (size_t i = 0; i < n; i++)
        if (de_fila(h->d, LP_JE_MIAS, i, &j))
            caratula(h, LP_JE_FIJO, i, &j, columna(i) + h->c.izquierda, y, true);
    if (n == 0) {
        lp_pieza *p = texto(h, LP_JE_FIJO, h->d->vacio, LP_PIEL_JU_TITULO_X + h->c.izquierda, y + LP_PIEL_JU_NOMBRE_LINEA,
                            LP_PIEL_JU_NOMBRE_MAYUSCULA, LP_LETRA_FINA, -1);
        p->linea = LP_PIEL_JU_NOMBRE_LINEA;
        p->ancho = LP_PIEL_JU_SALTO * 4;
    }
    for (size_t i = 0; i < 2; i++)
        tarjeta(h, i, r);
    ayuda(h);
}

/* --- Cuadrículas --- */

#define DE_PASO 2 /* filas de más por cada lado: con la dirección mantenida, lo más que queda por correr es fila y pico */

typedef struct {
    double arriba, primera; /* dónde empieza lo que rueda y, dentro, la primera fila */
    size_t caben;           /* filas enteras a la vez, sin pasar de la zona segura */
    double tope;            /* lo más que se rueda: la última fila acaba donde la zona segura */
} rodillo;

static rodillo rodar(const lp_lienzo *l, size_t hay)
{
    const double aire = LP_PIEL_JU_FOCO_SEPARA + 2, arriba = LP_PIEL_JU_CUADRO_Y - aire;
    const double sitio = l->seguro.y + l->seguro.alto - arriba - aire - LP_PIEL_JU_LADO - LP_PIEL_JU_FOCO_SEPARA;

    const double largo = (double)(hay > 0 ? hay - 1 : 0) * LP_PIEL_JU_CUADRO_SALTO;
    return (rodillo){ arriba, aire, sitio > 0 ? 1 + (size_t)(sitio / LP_PIEL_JU_CUADRO_SALTO) : 1, fmax(0, largo - sitio) };
}

static size_t filas(size_t n)
{
    return (n + LP_JE_FILA - 1) / LP_JE_FILA;
}

/* Un círculo con su dibujo. Se toca con el dedo aunque sea pequeño. */
static void redondo(const hoja *h, lp_je_que que, const lp_dibujo *icono, const char *nombre, double x, double y, double lado,
                    double derecha, uint32_t color)
{
    const double dedo = fmax(lado, DEDO / h->puntos), izquierda = x - dedo / 2;

    caja(h, LP_PZ_PASTILLA, LP_JE_FIJO, x - lado / 2, y - lado / 2, lado, lado, lado / 2, color);
    centrado(h, LP_JE_FIJO, icono, x, y);
    if (enfocado(h, que, 0))
        anillo(h, LP_JE_FIJO, x - lado / 2, y - lado / 2, lado, lado, lado / 2);
    toque(h, (lp_je_sitio){ que, 0 }, LP_JE_FIJO, nombre, izquierda, y - dedo / 2, fmax(dedo, derecha - izquierda), dedo);
}

static void cuadricula(const hoja *h, double rollo)
{
    const lp_je_datos *d = h->d;
    const double dx = h->c.izquierda;
    const char *titulo = d->pagina == LP_JE_HALLADOS ? d->busca : lp_texto(TARJETA_NOMBRE[d->pagina == LP_JE_NUBE]);
    const char *orden = d->orden == LP_CT_POR_NOMBRE ? TXT_POR_NOMBRE : TXT_RECIENTES;
    const size_t grupo = grupo_de_pagina(d), n = cuantos_hay(d, grupo);
    juego j;

    redondo(h, LP_JE_ATRAS, &FLECHA, lp_texto(LP_T_VOLVER), LP_PIEL_JU_VOLVER_X + dx, LP_PIEL_JU_VOLVER_Y,
            LP_PIEL_JU_VOLVER_LADO, 0, LP_PIEL_JU_CIRCULO);
    texto(h, LP_JE_FIJO, titulo, LP_PIEL_JU_CUADRO_TITULO_X + dx, LP_PIEL_JU_CUADRO_TITULO_BASE,
          LP_PIEL_JU_CUADRO_TITULO_MAYUSCULA, LP_LETRA_FINA, -1);
    if (n > 1 && grupo == LP_JE_MIAS) { /* los del catálogo van por nombre, y los que empiezan por lo escrito delante */
        redondo(h, LP_JE_ORDEN, &ORDEN, orden, LP_PIEL_JU_ORDEN_X + dx, LP_PIEL_JU_ORDEN_Y, LP_PIEL_JU_ORDEN_LADO,
                LP_PIEL_JU_ORDEN_TEXTO_X + dx + LP_PIEL_JU_SALTO, LP_PIEL_JU_ORDEN_COLOR);
        texto(h, LP_JE_FIJO, orden, LP_PIEL_JU_ORDEN_TEXTO_X + dx, LP_PIEL_JU_ORDEN_BASE, LP_PIEL_JU_ORDEN_MAYUSCULA,
              LP_LETRA_FINA, -1);
    }
    if (n == 0) {
        texto(h, LP_JE_FIJO, d->pagina == LP_JE_NUBE ? lp_texto(LP_T_SIN_NUBE) : d->vacio, LP_PIEL_JU_TITULO_X + dx,
              LP_PIEL_JU_CUADRO_Y + LP_PIEL_JU_NOMBRE_LINEA, LP_PIEL_JU_NOMBRE_MAYUSCULA, LP_LETRA_FINA, -1);
        return;
    }

    const size_t hay = filas(n);
    const rodillo r = rodar(h->l, hay);
    const double alto = h->l->alto - r.arriba, salto = LP_PIEL_JU_CUADRO_SALTO;
    h->e->rollo_y = r.arriba;
    h->e->contenido = alto + r.tope;
    rollo = fmax(0, fmin(rollo, r.tope));
    const size_t primera = (size_t)(rollo / salto);
    for (size_t f = primera > DE_PASO ? primera - DE_PASO : 0; f < hay; f++) {
        const double y = r.primera + (double)f * salto;
        if (y >= rollo + alto + DE_PASO * salto)
            break;
        for (size_t i = f * LP_JE_FILA; i < n && i < (f + 1) * LP_JE_FILA; i++)
            if (de_fila(d, grupo, i, &j))
                caratula(h, LP_JE_RUEDA, i, &j, columna(i % LP_JE_FILA) + dx, y, f >= primera && y < rollo + alto);
    }
    if (r.tope > 0) {
        /* [APROX] lo que mide y lo que baja: en proporción a lo que se ve. */
        const double carril = h->l->seguro.y + h->l->seguro.alto - LP_PIEL_JU_CUADRO_Y;
        const double largo = fmax(LP_PIEL_JU_BARRA_CORTA, carril * (double)r.caben / (double)hay);
        caja(h, LP_PZ_PASTILLA, LP_JE_BARRA, LP_PIEL_JU_BARRA_X + dx,
             LP_PIEL_JU_CUADRO_Y + (carril - largo) * rollo / r.tope, LP_PIEL_JU_BARRA_ANCHO, largo,
             LP_PIEL_JU_BARRA_ANCHO / 2, LP_PIEL_JU_BARRA_COLOR);
    }
}

/* Las filas de «Buscar» que salen, de arriba abajo. */
static size_t filas_de(const lp_je_datos *d, size_t grupos[LP_JE_GRUPOS_BUSCAR])
{
    size_t n = 0;

    for (size_t g = 0; en_filas(d) && g < LP_JE_GRUPOS_BUSCAR; g++)
        if (cuantos_hay(d, g) > 0)
            grupos[n++] = g;
    return n;
}

/* Desde dónde rueda «Buscar» cuando hay más de una fila, y lo más que rueda. */
static double buscar_arriba(void)
{
    return LP_PIEL_JU_CAMPO_Y + LP_PIEL_JU_CAMPO_ALTO + LP_PIEL_JU_FOCO_SEPARA + 2;
}

static double buscar_tope(const lp_lienzo *l, size_t hay)
{
    const double fin = LP_PIEL_JU_HALLADOS_Y + (double)(hay > 0 ? hay - 1 : 0) * LP_PIEL_JU_HALLADOS_SALTO +
                       LP_PIEL_JU_LADO + LP_PIEL_JU_FOCO_SEPARA;
    return fmax(0, fin - (l->seguro.y + l->seguro.alto));
}

/* En qué fila de las que salen está lo que tiene el foco; 0 si no está en ninguna. */
static size_t fila_del_foco(const lp_je_datos *d, const size_t *grupos, size_t hay)
{
    const size_t g = d->foco.que == LP_JE_CARATULA ? d->foco.indice / LP_JE_FILA
                     : d->foco.que == LP_JE_VER_TODO ? d->foco.indice : 0;

    for (size_t i = 0; (d->foco.que == LP_JE_CARATULA || d->foco.que == LP_JE_VER_TODO) && i < hay; i++)
        if (grupos[i] == g)
            return i;
    return 0;
}

double lp_je_rollo(const lp_je_datos *d, const lp_lienzo *l)
{
    size_t grupos[LP_JE_GRUPOS_BUSCAR];

    /* En «Buscar», la fila con foco se queda donde estaba la primera. */
    const size_t hay = filas_de(d, grupos);
    if (hay > 1)
        return fmin((double)fila_del_foco(d, grupos, hay) * LP_PIEL_JU_HALLADOS_SALTO, buscar_tope(l, hay));
    /* Lo de arriba no rueda: al subir a ello se ve la primera fila. */
    if (!es_cuadricula(d->pagina) || d->foco.que != LP_JE_CARATULA || d->foco.indice < LP_JE_FILA)
        return 0;
    const double fila = (double)(d->foco.indice / LP_JE_FILA) * LP_PIEL_JU_CUADRO_SALTO;
    return fmin(fila - LP_PIEL_JU_CUADRO_BAJA, rodar(l, filas(cuantos_hay(d, grupo_de_pagina(d)))).tope);
}

/* --- Buscar --- */

static void teclado(const hoja *h)
{
    static lp_teclado t; /* grande para la pila; todo esto va en el hilo principal */
    const lp_je_sitio foco = h->d->foco;

    /* Debajo de lo que se toca del campo, que puede ser más que lo que se ve. */
    const double techo = LP_PIEL_JU_CAMPO_Y + (LP_PIEL_JU_CAMPO_ALTO + fmax(LP_PIEL_JU_CAMPO_ALTO, DEDO / h->puntos)) / 2;

    lp_te_componer(&h->d->teclado, h->l, h->puntos, techo,
                   foco.que == LP_JE_TECLA && enfocado(h, LP_JE_TECLA, foco.indice) ? foco.indice : LP_TE_NADIE, &t);
    h->e->teclado_desde = h->e->n;
    h->e->teclado_n = t.n;
    for (size_t i = 0; i < t.n; i++) {
        lp_pieza *p = nueva(h, t.piezas[i].que, LP_JE_FIJO, 0, 0);
        *p = t.piezas[i];
        p->grupo = (lp_es_grupo)(p->grosor > 0 ? LP_JE_ANILLO : LP_JE_FIJO);
    }
    for (size_t i = 0; i < t.toques_n; i++) {
        const lp_te_toque *q = &t.toques[i];
        toque(h, (lp_je_sitio){ LP_JE_TECLA, q->indice }, LP_JE_FIJO, q->nombre, q->x, q->y, q->ancho, q->alto);
    }
}

static void campo(const hoja *h)
{
    const lp_je_datos *d = h->d;
    const double dx = (h->l->ancho - LP_LIENZO_ANCHO) / 2, x = LP_PIEL_JU_CAMPO_X + dx, y = LP_PIEL_JU_CAMPO_Y;
    const double ancho = LP_PIEL_JU_CAMPO_ANCHO, alto = LP_PIEL_JU_CAMPO_ALTO, radio = LP_PIEL_JU_CAMPO_RADIO;
    const char *ejemplo = lp_texto(LP_T_BUSCAR_JUEGOS);
    const bool vacio = d->busca[0] == '\0';

    caja(h, LP_PZ_PASTILLA, LP_JE_FIJO, x, y, ancho, alto, radio, 0xffffff)->alfa = LP_PIEL_JU_CAMPO_ALFA;
    if (enfocado(h, LP_JE_CAMPO, 0)) {
        anillo(h, LP_JE_FIJO, x, y, ancho, alto, radio);
    } else {
        lp_pieza *borde = caja(h, LP_PZ_PASTILLA, LP_JE_FIJO, x, y, ancho, alto, radio, 0xffffff);
        borde->grosor = 2;
        borde->alfa = LP_PIEL_JU_CAMPO_BORDE;
    }
    dibujo(h, LP_JE_FIJO, &BUSCADOR, LP_PIEL_JU_CAMPO_ICONO_X + dx, LP_PIEL_JU_CAMPO_ICONO_Y);
    texto(h, LP_JE_FIJO, vacio ? ejemplo : d->busca, LP_PIEL_JU_CAMPO_TEXTO_X + dx, LP_PIEL_JU_CAMPO_BASE,
          LP_PIEL_JU_CAMPO_MAYUSCULA, LP_LETRA_FINA, -1)->alfa = vacio ? LP_PIEL_JU_CAMPO_VACIO : 1;
    if (d->escribiendo && d->ancho_busca > d->ancho_palabra)
        caja(h, LP_PZ_PASTILLA, LP_JE_FIJO, LP_PIEL_JU_CAMPO_TEXTO_X + dx + d->ancho_palabra, LP_PIEL_JU_SUBRAYADO_Y,
             d->ancho_busca - d->ancho_palabra, LP_PIEL_JU_SUBRAYADO_ALTO, 0, 0xffffff)->alfa = LP_PIEL_JU_SUBRAYADO_ALFA;
    if (d->escribiendo) /* [APROX] quieto: no se ha medido cada cuánto parpadea */
        caja(h, LP_PZ_PASTILLA, LP_JE_FIJO, LP_PIEL_JU_CAMPO_TEXTO_X + dx + (d->ancho_busca > 0 ? d->ancho_busca + 1 : -6),
             LP_PIEL_JU_CURSOR_Y, LP_PIEL_JU_CURSOR_ANCHO, LP_PIEL_JU_CURSOR_ALTO, 0, 0xffffff);
    toque(h, (lp_je_sitio){ LP_JE_CAMPO, 0 }, LP_JE_FIJO, vacio ? ejemplo : d->busca, x, y, ancho, alto);
}

/* Una fila de lo encontrado con su título. «arriba»: desde dónde se cuentan las alturas (0, o lo que rueda). */
static void fila_hallada(const hoja *h, lp_je_grupo grupo, size_t cual, size_t puesto, double arriba, double rollo)
{
    static const char *const titulos[LP_JE_GRUPOS_BUSCAR] = { NULL, LP_TXT_EN_TIENDA, LP_TXT_EN_SUSCRIPCION };
    const lp_je_datos *d = h->d;
    const double dx = h->c.izquierda, lado = LP_PIEL_JU_LADO, baja = (double)puesto * LP_PIEL_JU_HALLADOS_SALTO - arriba;
    const double y = LP_PIEL_JU_HALLADOS_Y + baja;
    const size_t hay = cuantos_hay(d, cual), n = a_la_vista(d, hay);
    /* Lo que no se ve al rodar no se toca; el dedo llega a ello rodando. */
    const bool se_toca = grupo != LP_JE_RUEDA || (y + lado > rollo && y < rollo + h->l->alto - arriba);
    juego j;

    texto(h, grupo, cual == LP_JE_MIAS ? lp_texto(LP_T_JUEGOS_BIBLIOTECA) : titulos[cual], LP_PIEL_JU_TITULO_X + dx,
          LP_PIEL_JU_HALLADOS_BASE + baja, LP_PIEL_JU_HALLADOS_MAYUSCULA, LP_LETRA_FINA, -1);
    for (size_t i = 0; i < n; i++)
        if (de_fila(d, cual, i, &j))
            caratula(h, grupo, cual * LP_JE_FILA + i, &j, columna(i) + dx, y, se_toca);
    if (con_ver_todo(d, hay)) { /* [APROX] del tamaño de una carátula: en la fuente no se ha medido */
        const double x = columna(n) + dx;
        const char *ver = lp_texto(LP_T_VER_TODO);
        caja(h, LP_PZ_PASTILLA, grupo, x, y, lado, lado, LP_PIEL_JU_RADIO, LP_PIEL_JU_TARJETA_COLOR);
        texto(h, grupo, ver, x + lado / 2, y + (lado + LP_PIEL_JU_NOMBRE_MAYUSCULA) / 2, LP_PIEL_JU_NOMBRE_MAYUSCULA,
              LP_LETRA_FINA, 0);
        if (enfocado(h, LP_JE_VER_TODO, cual))
            anillo(h, grupo, x, y, lado, lado, LP_PIEL_JU_RADIO);
        if (se_toca)
            toque(h, (lp_je_sitio){ LP_JE_VER_TODO, cual }, grupo, ver, x, y, lado, lado);
    }
}

static void buscar(const hoja *h, double rollo)
{
    const lp_je_datos *d = h->d;
    const double dx = h->c.izquierda;
    size_t grupos[LP_JE_GRUPOS_BUSCAR];

    campo(h);
    if (d->escribiendo) {
        teclado(h);
        return;
    }
    const size_t hay = filas_de(d, grupos);
    if (hay > 1) { /* como en la Portal, la segunda asoma cortada y se baja a ella */
        const double arriba = buscar_arriba(), tope = buscar_tope(h->l, hay);
        h->e->rollo_y = arriba;
        h->e->contenido = h->l->alto - arriba + tope;
        rollo = fmax(0, fmin(rollo, tope));
        for (size_t i = 0; i < hay; i++)
            fila_hallada(h, LP_JE_RUEDA, grupos[i], i, arriba, rollo);
        return;
    }
    if (hay == 1)
        fila_hallada(h, LP_JE_FIJO, grupos[0], 0, 0, 0);
    if (d->busca[0] != '\0') {
        const char *dice = d->indice != NULL && d->estado_indice == LP_JE_IN_BAJANDO && d->indice->n == 0
                               ? LP_TXT_CARGANDO_CATALOGO
                           : d->estado_indice == LP_JE_IN_FALLO ? LP_TXT_SIN_CATALOGO : hay == 0 ? TXT_NADA : NULL;
        /* [APROX] sin fuente: donde el título si no hay nada, o debajo de la fila. */
        if (dice != NULL)
            texto(h, LP_JE_FIJO, dice, LP_PIEL_JU_TITULO_X + dx,
                  hay == 0 ? LP_PIEL_JU_HALLADOS_BASE : LP_PIEL_JU_HALLADOS_BASE + LP_PIEL_JU_HALLADOS_SALTO,
                  LP_PIEL_JU_HALLADOS_MAYUSCULA, LP_LETRA_FINA, -1);
    }
    ayuda(h);
}

/* --- La ficha --- */

/* Un hueco gris mientras llega lo que va ahí. */
static void bloque(const hoja *h, double x, double y, double ancho, double alto)
{
    caja(h, LP_PZ_PASTILLA, LP_JE_FIJO, x, y, ancho, alto, LP_PIEL_JU_FICHA_BLOQUE_RADIO, LP_PIEL_JU_HUECO);
}

/* [APROX] todo: la ficha de A2 (8.0, 2:23-2:34) sin medir; arriba quién es, abajo a la izquierda el botón. */
static void ficha(const hoja *h)
{
    const lp_je_datos *d = h->d;
    const lp_je_ficha *f = &d->ficha;
    const double dx = h->c.izquierda, dy = h->c.abajo;
    const size_t p = d->indice != NULL ? lp_in_posicion(d->indice, f->id) : (size_t)-1;

    if (f->hay_arte) {
        caja(h, LP_PZ_CARATULA, LP_JE_FIJO, 0, 0, h->l->ancho, h->l->alto, 0, LP_PIEL_JU_HUECO)->imagen = LP_JE_ARTE;
        caja(h, LP_PZ_PASTILLA, LP_JE_FIJO, 0, 0, h->l->ancho, h->l->alto, 0, 0x000000)->alfa = LP_PIEL_JU_FICHA_VELO;
    }
    redondo(h, LP_JE_ATRAS, &FLECHA, lp_texto(LP_T_VOLVER), LP_PIEL_JU_VOLVER_X + dx, LP_PIEL_JU_VOLVER_Y,
            LP_PIEL_JU_VOLVER_LADO, 0, LP_PIEL_JU_CIRCULO);
    if (p != (size_t)-1) {
        const lp_in_juego *j = &d->indice->juegos[p];
        caja(h, j->caratula == LP_CT_PUESTA ? LP_PZ_CARATULA : LP_PZ_PASTILLA, LP_JE_FIJO, LP_PIEL_JU_FICHA_ICONO_X + dx,
             LP_PIEL_JU_FICHA_ICONO_Y, LP_PIEL_JU_FICHA_ICONO, LP_PIEL_JU_FICHA_ICONO, LP_PIEL_JU_RADIO, LP_PIEL_JU_HUECO)
            ->imagen = LP_IN_NUMERO + (uint32_t)p;
    }
    lp_pieza *nombre = texto(h, LP_JE_FIJO, f->nombre, LP_PIEL_JU_FICHA_TEXTO_X + dx, LP_PIEL_JU_FICHA_NOMBRE_BASE,
                             LP_PIEL_JU_CUADRO_TITULO_MAYUSCULA, LP_LETRA_FINA, -1);
    nombre->ancho = LP_PIEL_JU_FICHA_TEXTO_ANCHO;
    /* Largo, crece hacia arriba. El salto, en la proporción de los nombres de las carátulas: es letra más grande. [APROX] */
    nombre->linea = -nombre->mayuscula * LP_PIEL_JU_NOMBRE_LINEA / LP_PIEL_JU_NOMBRE_MAYUSCULA;

    const double boton_y = LP_PIEL_JU_BOTON_Y + dy - LP_PIEL_JU_BOTON_ALTO / 2, boton_x = LP_PIEL_JU_FICHA_BOTON_X + dx;
    if (!f->llegada) {
        bloque(h, LP_PIEL_JU_FICHA_TEXTO_X + dx, LP_PIEL_JU_FICHA_EDITORA_BASE - LP_PIEL_JU_NOMBRE_MAYUSCULA, 300,
               LP_PIEL_JU_NOMBRE_MAYUSCULA);
        bloque(h, LP_PIEL_JU_FICHA_X + dx, LP_PIEL_JU_FICHA_GENEROS_Y, 420, LP_PIEL_JU_FICHA_GENERO_ALTO);
        bloque(h, boton_x, boton_y, LP_PIEL_JU_BOTON_ANCHO, LP_PIEL_JU_BOTON_ALTO);
        return;
    }
    if (f->editora[0] != '\0')
        texto(h, LP_JE_FIJO, f->editora, LP_PIEL_JU_FICHA_TEXTO_X + dx, LP_PIEL_JU_FICHA_EDITORA_BASE,
              LP_PIEL_JU_NOMBRE_MAYUSCULA, LP_LETRA_FINA, -1)->alfa = LP_PIEL_JU_CAMPO_VACIO;
    for (size_t i = 0; i < f->generos_n && i < LP_JE_GENEROS; i++) {
        const double x = LP_PIEL_JU_FICHA_X + dx + (double)i * (LP_PIEL_JU_FICHA_GENERO_ANCHO + LP_PIEL_JU_FICHA_GENERO_HUECO);
        caja(h, LP_PZ_PASTILLA, LP_JE_FIJO, x, LP_PIEL_JU_FICHA_GENEROS_Y, LP_PIEL_JU_FICHA_GENERO_ANCHO,
             LP_PIEL_JU_FICHA_GENERO_ALTO, LP_PIEL_JU_FICHA_GENERO_ALTO / 2, LP_PIEL_JU_SECUNDARIO_COLOR);
        lp_pieza *g = texto(h, LP_JE_FIJO, f->generos[i], x + LP_PIEL_JU_FICHA_GENERO_ANCHO / 2,
                            LP_PIEL_JU_FICHA_GENEROS_Y + (LP_PIEL_JU_FICHA_GENERO_ALTO + LP_PIEL_JU_BOTON_MAYUSCULA) / 2,
                            LP_PIEL_JU_BOTON_MAYUSCULA, LP_LETRA_FINA, 0);
        g->ancho = LP_PIEL_JU_FICHA_GENERO_ANCHO;
    }
    if (f->suscripcion)
        texto(h, LP_JE_FIJO, LP_TXT_INCLUIDO, LP_PIEL_JU_FICHA_X + dx, LP_PIEL_JU_FICHA_INCLUIDO_BASE,
              LP_PIEL_JU_NOMBRE_MAYUSCULA, LP_LETRA_FINA, -1)->color = LP_PIEL_JU_FICHA_INCLUIDO_COLOR;

    caja(h, LP_PZ_PASTILLA, LP_JE_FIJO, boton_x, boton_y, LP_PIEL_JU_BOTON_ANCHO, LP_PIEL_JU_BOTON_ALTO,
         LP_PIEL_JU_BOTON_ALTO / 2, LP_PIEL_JU_PRINCIPAL_COLOR);
    texto(h, LP_JE_FIJO, LP_TXT_TRANSMITIR, boton_x + LP_PIEL_JU_BOTON_ANCHO / 2,
          boton_y + (LP_PIEL_JU_BOTON_ALTO + LP_PIEL_JU_BOTON_MAYUSCULA) / 2, LP_PIEL_JU_BOTON_MAYUSCULA, LP_LETRA_GRUESA, 0)
        ->color = LP_PIEL_JU_PRINCIPAL_LETRA;
    if (enfocado(h, LP_JE_TRANSMITIR, 0))
        anillo(h, LP_JE_FIJO, boton_x, boton_y, LP_PIEL_JU_BOTON_ANCHO, LP_PIEL_JU_BOTON_ALTO, LP_PIEL_JU_BOTON_ALTO / 2);
    toque(h, (lp_je_sitio){ LP_JE_TRANSMITIR, 0 }, LP_JE_FIJO, LP_TXT_TRANSMITIR, boton_x, boton_y, LP_PIEL_JU_BOTON_ANCHO,
          LP_PIEL_JU_BOTON_ALTO);
    if (f->edad > 0) {
        char pegi[16];
        snprintf(pegi, sizeof pegi, "PEGI %d", f->edad);
        texto(h, LP_JE_FIJO, pegi, LP_PIEL_JU_FICHA_EDAD_X + h->c.derecha,
              boton_y + (LP_PIEL_JU_BOTON_ALTO + LP_PIEL_JU_NOMBRE_MAYUSCULA) / 2, LP_PIEL_JU_NOMBRE_MAYUSCULA, LP_LETRA_FINA, 1);
    }
}

/* --- Las ventanas --- */

static void ventana(const hoja *h)
{
    static const double centros[2] = { LP_PIEL_JU_PRINCIPAL_X, LP_PIEL_JU_SECUNDARIO_X };
    const lp_ju_ventana *v = &h->d->ventana;
    const double dx = h->c.izquierda, dy = h->c.abajo, x = LP_PIEL_JU_VENTANA_X + dx;
    const lp_av_solo solo = lp_av_sin_titulo(h->d->ventana_lineas, dy);
    const double franja = v->titulo != NULL ? LP_PIEL_JU_FRANJA_Y + dy : solo.franja;

    caja(h, LP_PZ_PASTILLA, LP_JE_ENCIMA, 0, 0, h->l->ancho, franja, 0, 0x000000)->alfa = LP_PIEL_JU_VELO;
    caja(h, LP_PZ_FRANJA, LP_JE_ENCIMA, 0, franja, h->l->ancho, h->l->alto - franja, 0, 0);
    if (v->titulo != NULL)
        texto(h, LP_JE_ENCIMA, h->d->ventana_titulo, x, LP_PIEL_JU_VENTANA_TITULO_BASE + dy, LP_PIEL_JU_VENTANA_TITULO_MAYUSCULA,
              LP_LETRA_FINA, -1);
    lp_pieza *p = texto(h, LP_JE_ENCIMA, v->mensaje, x, v->titulo != NULL ? LP_PIEL_JU_VENTANA_TEXTO_BASE + dy : solo.base,
                        v->titulo != NULL ? LP_PIEL_JU_VENTANA_TEXTO_MAYUSCULA : solo.mayuscula, LP_LETRA_FINA, -1);
    p->ancho = v->titulo != NULL ? LP_PIEL_JU_VENTANA_ANCHO : solo.ancho;
    p->linea = v->titulo != NULL ? LP_PIEL_JU_VENTANA_TEXTO_LINEA : -solo.linea; /* sin título crece hacia arriba */

    for (size_t i = 0; i < v->n && i < 2; i++) { /* el último, a la derecha del todo */
        const double ancho = LP_PIEL_JU_BOTON_ANCHO, alto = LP_PIEL_JU_BOTON_ALTO;
        const bool principal = i + 1 == v->n;
        const double bx = centros[v->n - 1 - i] + h->c.derecha - ancho / 2, by = LP_PIEL_JU_BOTON_Y + dy - alto / 2;
        caja(h, LP_PZ_PASTILLA, LP_JE_ENCIMA, bx, by, ancho, alto, alto / 2,
             principal ? LP_PIEL_JU_PRINCIPAL_COLOR : LP_PIEL_JU_SECUNDARIO_COLOR);
        texto(h, LP_JE_ENCIMA, v->botones[i].titulo, bx + ancho / 2, by + (alto + LP_PIEL_JU_BOTON_MAYUSCULA) / 2,
              LP_PIEL_JU_BOTON_MAYUSCULA, LP_LETRA_GRUESA, 0)->color = principal ? LP_PIEL_JU_PRINCIPAL_LETRA : 0xffffff;
        if (enfocado(h, LP_JE_BOTON, i))
            anillo(h, LP_JE_ENCIMA, bx, by, ancho, alto, alto / 2);
        toque(h, (lp_je_sitio){ LP_JE_BOTON, i }, LP_JE_ENCIMA, v->botones[i].titulo, bx, by, ancho, alto);
    }
}

void lp_je_componer(const lp_je_datos *d, const lp_lienzo *l, double puntos, double rollo, lp_je_escena *e)
{
    const hoja h = { e, d, l, puntos, lp_es_correr(l) };

    memset(e, 0, sizeof *e);
    if (d->pagina == LP_JE_INICIO)
        inicio(&h);
    else if (d->pagina == LP_JE_BUSCAR)
        buscar(&h, rollo);
    else if (d->pagina == LP_JE_FICHA)
        ficha(&h);
    else
        cuadricula(&h, rollo);
    if (d->ventana.n > 0)
        ventana(&h);
}

static size_t siguiente(const lp_je_escena *e, lp_je_grupo grupo, size_t i)
{
    while (i < e->n && e->piezas[i].grupo != (lp_es_grupo)grupo)
        i++;
    return i;
}

bool lp_je_igual(const lp_je_escena *a, const lp_je_escena *b, lp_je_grupo grupo)
{
    size_t i = siguiente(a, grupo, 0), j = siguiente(b, grupo, 0);
    while (i < a->n && j < b->n && lp_pieza_igual(&a->piezas[i], &b->piezas[j])) {
        i = siguiente(a, grupo, i + 1);
        j = siguiente(b, grupo, j + 1);
    }
    return i == a->n && j == b->n;
}

/* --- El foco --- */

/* Lo que separa dos tramos en una recta; 0 si se tocan o se pisan. */
static double hueco(double a, double a_largo, double b, double b_largo)
{
    return fmax(0, fmax(b - (a + a_largo), a - (b + b_largo)));
}

lp_je_encima lp_je_lo_del_foco(const lp_je_escena *e)
{
    lp_je_encima h = { .anillo = e->foco };

    for (size_t i = 0; i < e->n && h.sombra == 0; i++)
        if (e->piezas[i].que == LP_PZ_SOMBRA) {
            h.sombra = i + 1;
            h.nombre = h.lee[0] = i + 2; /* va detrás: caratula() */
        }
    if (h.sombra != 0 || h.anillo == 0 || e->anillo != 0)
        return h;
    /* Sin la luz que corre: el dibujo o el texto, justo antes del anillo; en la caja de buscar, los dos justo detrás. */
    const size_t a = h.anillo - 1;
    if (a > 0 && (e->piezas[a - 1].que == LP_PZ_DIBUJO || e->piezas[a - 1].que == LP_PZ_TEXTO)) {
        h.lee[0] = a;
    } else if (a + 2 < e->n) {
        h.lee[0] = a + 2;
        h.lee[1] = a + 3;
    }
    return h;
}

static const lp_je_toque *toque_de(const lp_je_escena *e, lp_je_sitio sitio)
{
    for (size_t i = 0; i < e->toques_n; i++)
        if (e->toques[i].sitio.que == sitio.que && e->toques[i].sitio.indice == sitio.indice)
            return &e->toques[i];
    return NULL;
}

void lp_je_hacia(const lp_je_escena *e, lp_je_sitio de, lp_je_sitio a, int *dx, int *dy)
{
    const lp_je_toque *p = toque_de(e, de), *q = toque_de(e, a);

    *dx = *dy = 0;
    if (p == NULL || q == NULL || p == q)
        return;
    const double py = p->y + (p->grupo == LP_JE_RUEDA ? e->rollo_y : 0), qy = q->y + (q->grupo == LP_JE_RUEDA ? e->rollo_y : 0);
    if (hueco(py, p->alto, qy, q->alto) > 0) /* en otra fila */
        *dy = qy > py ? 1 : -1;
    else
        *dx = q->x + q->ancho / 2 > p->x + p->ancho / 2 ? 1 : -1;
}

double lp_je_foco_separa(void)
{
    return LP_PIEL_JU_FOCO_SEPARA;
}

static bool es_redondo(lp_je_que que)
{
    return que == LP_JE_ATRAS || que == LP_JE_ORDEN;
}

lp_je_destello lp_je_destello_piel(lp_je_que que)
{
    static const double sitios[] = LP_PIEL_JU_DESTELLO_SITIOS, luces[] = LP_PIEL_JU_DESTELLO_LUCES,
                        circulo[] = LP_PIEL_PESTANA_BRILLO_SITIOS, sus_luces[] = LP_PIEL_PESTANA_BRILLO_LUCES;
    _Static_assert(sizeof circulo / sizeof circulo[0] <= LP_JE_DESTELLO && sizeof sitios <= sizeof circulo, "caben");
    const bool redondo = es_redondo(que);
    lp_je_destello d = {
        .n = redondo ? sizeof circulo / sizeof circulo[0] : sizeof sitios / sizeof sitios[0],
        .color = redondo ? LP_PIEL_PESTANA_BRILLO_COLOR : LP_PIEL_JU_LUZ_COLOR,
        .radio = redondo || que == LP_JE_CAMPO ? 0 : LP_PIEL_JU_DESTELLO_RADIO,
    };

    for (size_t i = 0; i < d.n; i++) {
        d.sitios[i] = redondo ? circulo[i] : sitios[i];
        d.alfas[i] = redondo ? sus_luces[i] * LP_PIEL_PESTANA_BRILLO_ALFA : luces[i] * LP_PIEL_JU_DESTELLO_ALFA;
    }
    return d;
}

lp_caratula_mov lp_je_pasa(lp_je_que que, double ms)
{
    lp_caratula_mov m = lp_caratula_cambia(ms); /* lo que se apaga puede ser de una carátula */

    if (es_redondo(que)) {
        const lp_fila_mov fila = lp_fila_rueda(ms);
        const lp_brillo_mov brillo = lp_pestana_brillo(ms);
        m.anillo = fila.foco;
        m.destello = brillo.luz;
        m.corre = brillo.falta;
        m.fin = m.fin && fila.fin && brillo.fin;
    } else if (que == LP_JE_CAMPO) {
        const lp_foco_mov foco = lp_foco_cambia(ms);
        m.anillo = foco.anillo;
        m.destello = foco.destello;
        m.corre = foco.corre;
        m.fin = m.fin && foco.fin;
    }
    return m;
}

/* El más cercano en esa dirección: primero lo que queda enfrente; a igual distancia, el más centrado. */
static lp_je_sitio cercano(const lp_je_escena *e, lp_je_sitio desde, lp_dir dir)
{
    const lp_je_toque *yo = NULL;
    double menos = HUGE_VAL;
    lp_je_sitio mejor = desde;

    for (size_t i = 0; i < e->toques_n; i++)
        if (e->toques[i].sitio.que == desde.que && e->toques[i].sitio.indice == desde.indice)
            yo = &e->toques[i];
    if (yo == NULL)
        return desde;
    const double mx = yo->x + yo->ancho / 2, my = yo->y + yo->alto / 2;
    const bool lados = dir == LP_DIR_IZQUIERDA || dir == LP_DIR_DERECHA;
    const double signo = dir == LP_DIR_DERECHA || dir == LP_DIR_ABAJO ? 1 : -1;
    for (size_t i = 0; i < e->toques_n; i++) {
        const lp_je_toque *t = &e->toques[i];
        const double x = t->x + t->ancho / 2 - mx, y = t->y + t->alto / 2 - my;
        const double avance = signo * (lados ? x : y), desvio = fabs(lados ? y : x);
        const double fuera = lados ? hueco(yo->y, yo->alto, t->y, t->alto) : hueco(yo->x, yo->ancho, t->x, t->ancho);
        const double paso = lados ? hueco(yo->x, yo->ancho, t->x, t->ancho) : hueco(yo->y, yo->alto, t->y, t->alto);
        if (t == yo || avance <= 1 || (lados && fuera > 0) || (paso <= 0 && avance < (lados ? yo->ancho : yo->alto) / 2))
            continue;
        const double cuesta = paso + 3 * fuera + desvio / 100;
        if (cuesta < menos) {
            menos = cuesta;
            mejor = t->sitio;
        }
    }
    return mejor;
}

/* Las cuadrículas van por números: lo que no se ve también cuenta. */
static lp_je_sitio en_cuadricula(const lp_je_datos *d, lp_dir dir)
{
    const lp_je_sitio atras = { LP_JE_ATRAS, 0 }, orden = { LP_JE_ORDEN, 0 }, primera = { LP_JE_CARATULA, 0 };

    if (d->foco.que == LP_JE_CARATULA) {
        const size_t n = cuantos_hay(d, grupo_de_pagina(d));
        if (dir == LP_DIR_ARRIBA && d->foco.indice < LP_JE_FILA)
            return lp_je_existe(d, orden) ? orden : atras;
        return (lp_je_sitio){ LP_JE_CARATULA, lp_foco_mover(d->foco.indice, n, LP_JE_FILA, dir) };
    }
    if (dir == LP_DIR_ARRIBA)
        return atras;
    if (dir != LP_DIR_ABAJO)
        return d->foco;
    if (d->foco.que == LP_JE_ATRAS && lp_je_existe(d, orden))
        return orden;
    return lp_je_existe(d, primera) ? primera : d->foco;
}

/* Con más de una fila, también por números: lo que rueda y el campo no se cuentan desde el mismo sitio. De una fila a
 * otra se baja en la misma columna, o en la última que haya. */
static lp_je_sitio en_hallados(const lp_je_datos *d, const size_t *grupos, size_t hay, lp_dir dir)
{
    const lp_je_sitio campo_buscar = { LP_JE_CAMPO, 0 };
    size_t fila = fila_del_foco(d, grupos, hay), col = 0;

    if (d->foco.que == LP_JE_CAMPO) {
        if (dir != LP_DIR_ABAJO)
            return d->foco;
        fila = 0;
    } else {
        col = d->foco.que == LP_JE_VER_TODO ? LP_JE_FILA - 1 : d->foco.indice % LP_JE_FILA;
        if (dir == LP_DIR_ARRIBA && fila == 0)
            return campo_buscar;
        if (dir == LP_DIR_ARRIBA)
            fila--;
        else if (dir == LP_DIR_ABAJO && fila + 1 < hay)
            fila++;
        else if (dir == LP_DIR_ABAJO)
            return d->foco;
    }
    const size_t total = cuantos_hay(d, grupos[fila]), n = a_la_vista(d, total), sitios = n + con_ver_todo(d, total);
    if (dir == LP_DIR_IZQUIERDA)
        col = col > 0 ? col - 1 : 0;
    else if (dir == LP_DIR_DERECHA)
        col++;
    if (col >= sitios)
        col = sitios - 1;
    return col < n ? (lp_je_sitio){ LP_JE_CARATULA, grupos[fila] * LP_JE_FILA + col }
                   : (lp_je_sitio){ LP_JE_VER_TODO, grupos[fila] };
}

void lp_je_mover(lp_je_datos *d, const lp_lienzo *l, lp_dir dir)
{
    static lp_je_escena e; /* grande para la pila; todo esto va en el hilo principal */

    if (dir == LP_DIR_NINGUNA)
        return;
    if (d->ventana.n > 0) {
        d->foco_ventana = lp_foco_mover(d->foco_ventana, d->ventana.n, d->ventana.n, dir);
        return;
    }
    if (!lp_je_existe(d, d->foco)) {
        d->foco = lp_je_al_abrir(d);
    } else if (es_cuadricula(d->pagina)) {
        d->foco = en_cuadricula(d, dir);
    } else if (d->foco.que == LP_JE_TECLA && d->teclado.abierta > 0) {
        lp_te_mover(&d->teclado, d->foco.indice, dir);
    } else {
        size_t grupos[LP_JE_GRUPOS_BUSCAR];
        const size_t hay = filas_de(d, grupos);
        if (hay > 1) {
            d->foco = en_hallados(d, grupos, hay, dir);
        } else {
            lp_je_componer(d, l, 1, 0, &e);
            d->foco = cercano(&e, d->foco, dir);
        }
    }
}

/* --- Lo demás --- */

size_t lp_je_degradado(lp_pz_que que, double sitios[LP_JE_PASOS], uint32_t colores[LP_JE_PASOS], double alfas[LP_JE_PASOS])
{
    static const double donde[LP_JE_PASOS] = LP_PIEL_JU_SOMBRA_SITIOS, cuanto[LP_JE_PASOS] = LP_PIEL_JU_SOMBRA_ALFAS;
    const uint32_t lado = LP_PIEL_JU_FRANJA_LADO, centro = LP_PIEL_JU_FRANJA_CENTRO;
    const bool franja = que == LP_PZ_FRANJA;
    const size_t n = franja ? 3 : LP_JE_PASOS;

    for (size_t i = 0; i < n; i++) {
        sitios[i] = franja ? (double)i / 2 : donde[i];
        colores[i] = !franja ? 0x000000 : i == 1 ? centro : lado; /* [APROX] la derecha, como la izquierda */
        alfas[i] = franja ? 1 : cuanto[i];
    }
    return n;
}

size_t lp_je_luz(bool anillo, double sitios[LP_JE_LUCES], uint32_t colores[LP_JE_LUCES], double alfas[LP_JE_LUCES])
{
    static const double donde[] = LP_PIEL_JU_ANILLO_SITIOS;
    static const uint32_t tonos[] = LP_PIEL_JU_ANILLO_COLORES;
    const size_t n = anillo ? LP_JE_LUCES : 3;
    const int medio = (int)n / 2;

    for (int i = 0; i < (int)n; i++) {
        const int lejos = abs(i - medio); /* del medio: igual por los dos lados */
        const double aparte = anillo ? donde[lejos] : lejos;
        sitios[i] = 0.5 + (i < medio ? -aparte : aparte) / 2;
        colores[i] = anillo ? tonos[lejos] : LP_PIEL_JU_LUZ_COLOR;
        alfas[i] = anillo ? 1 : lejos == 0 ? LP_PIEL_JU_LUZ_ALFA : 0;
    }
    return n;
}

void lp_je_describir(const lp_je_datos *d, char *fin, size_t cabe)
{
    static const char *const paginas[] = { "inicio", "biblioteca", "nube", "buscar", "hallados", "ficha" };
    static const char *const cosas[] = { "caratula", "tarjeta", "ver_todo", "atras", "orden", "campo", "tecla", "boton",
                                         "transmitir" };

    if (d->ventana.n > 0)
        snprintf(fin, cabe, "ventana %zu", d->foco_ventana);
    else
        snprintf(fin, cabe, "%s %s %zu", paginas[d->pagina], cosas[d->foco.que], d->foco.indice);
}
