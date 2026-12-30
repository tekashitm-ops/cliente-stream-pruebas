#include "LPEmparejarEscena.h"
#include "../Piel/lp_piel_emparejar.h"
/* El círculo de volver y su título son los de los ajustes; la franja y sus botones, los de las ventanas de los juegos; el
 * redondo de la ayuda, el de «Cancelar», y el PC, el de su pestaña. */
#include "../Piel/lp_piel_ajustes.h"
#include "../Piel/lp_piel_inicio.h"
#include "../Piel/lp_piel_juegos.h"
#include "lp_movimiento.h"

#include <math.h>
#include <string.h>

#define TXT_EMPAREJADO "Emparejado"
#define TXT_SIN_EMPAREJAR "Sin emparejar"
#define TXT_PEGAR "Pegar" /* no es de la fuente: allí no hay nada que pegar */
#define PUNTO "•"
#define DEDO 44.0 /* puntos de pantalla: lo mínimo para tocar sin fallar */

static const lp_dibujo FLECHA = LP_PIEL_JU_DIBUJO_FLECHA, CIRCULO = LP_PIEL_DIBUJO_CANCELAR,
                       TRIANGULO = LP_PIEL_EM_DIBUJO_TRIANGULO, MAS = LP_PIEL_EM_DIBUJO_MAS, PC = LP_PIEL_DIBUJO_PESTANA_1;

/* --- Qué hace cada botón --- */

static bool sale(lp_em_accion a)
{
    return a == LP_EM_VOLVER || a == LP_EM_CANCELAR || a == LP_EM_LEIDO;
}

/* En las tarjetas van los PC y la dirección; lo demás, a las ayudas de abajo. */
static bool es_tarjeta(const lp_em_vista *v, size_t i)
{
    return v->pagina == LP_EM_TARJETAS && (v->botones[i].accion == LP_EM_PC || v->botones[i].accion == LP_EM_DIRECCION);
}

static size_t cual(const lp_em_vista *v, bool (*vale)(const lp_em_vista *, size_t))
{
    size_t i = 0;
    while (i < v->n && !vale(v, i))
        i++;
    return i;
}

static bool de_salir(const lp_em_vista *v, size_t i)
{
    return sale(v->botones[i].accion);
}

static bool de_triangulo(const lp_em_vista *v, size_t i)
{
    return !sale(v->botones[i].accion) && !es_tarjeta(v, i) && v->pagina != LP_EM_TECLADO;
}

bool lp_pm_otra_pagina(const lp_em_vista *a, const lp_em_vista *b)
{
    return a->pagina != b->pagina || strcmp(a->titulo, b->titulo) != 0;
}

static void copiar(char *a, size_t cabe, const char *que)
{
    memset(a, 0, cabe);
    if (que == NULL)
        return;
    size_t n = strlen(que);
    if (n >= cabe) {
        n = cabe - 1;
        while (n > 0 && ((unsigned char)que[n] & 0xc0) == 0x80)
            n--;
    }
    memcpy(a, que, n);
}

void lp_pm_pc_llenar(lp_pm_pc *pc, const char *clave, const char *nombre, bool emparejado)
{
    copiar(pc->clave, sizeof pc->clave, clave);
    copiar(pc->nombre, sizeof pc->nombre, nombre);
    pc->emparejado = emparejado;
}

const char *lp_pm_pc_elegido(const lp_pm_datos *d)
{
    return d->foco_pc;
}

void lp_pm_poner_pcs(lp_pm_datos *d, const lp_pm_pc *pcs, size_t n)
{
    n = n < LP_EM_PCS ? n : LP_EM_PCS;
    memset(d->pcs, 0, sizeof d->pcs);
    if (n > 0)
        memcpy(d->pcs, pcs, n * sizeof *pcs);
    d->pcs_n = n;
}

static size_t puesto_de(const lp_pm_pc *pcs, size_t n, const char *clave)
{
    for (size_t i = 0; i < n; i++)
        if (strcmp(pcs[i].clave, clave) == 0)
            return i;
    return LP_PM_NINGUNO;
}

size_t lp_pm_se_queda(const lp_pm_datos *d, const lp_pm_pc *pcs, size_t n)
{
    if (d->foco_pc[0] == '\0' || puesto_de(pcs, n < LP_EM_PCS ? n : LP_EM_PCS, d->foco_pc) != LP_PM_NINGUNO)
        return LP_PM_NINGUNO;
    const size_t estaba = puesto_de(d->pcs, d->pcs_n, d->foco_pc);
    return estaba == LP_PM_NINGUNO || estaba < n ? estaba : n;
}

bool lp_pm_se_mueven(const lp_pm_datos *a, const lp_pm_datos *b)
{
    if (a->vista.pagina != LP_EM_TARJETAS || b->vista.pagina != LP_EM_TARJETAS || a->vista.titulo == NULL)
        return false;
    if (a->pcs_n != b->pcs_n)
        return true;
    for (size_t i = 0; i < a->pcs_n; i++)
        if (strcmp(a->pcs[i].clave, b->pcs[i].clave) != 0)
            return true;
    return false;
}

static const lp_pm_pc *pc_de(const lp_pm_datos *d, const lp_em_vista *v, size_t i)
{
    return i < v->n && v->botones[i].accion == LP_EM_PC && v->botones[i].cual < d->pcs_n ? &d->pcs[v->botones[i].cual] : NULL;
}

/* De quién es la tarjeta con foco: si la lista cambia, su número ya no vale. Sin ningún PC no se apunta nada, y así el
 * primero que salga se lleva el foco. */
static void anotar(lp_pm_datos *d)
{
    const lp_pm_pc *pc = pc_de(d, &d->vista, d->foco);

    copiar(d->foco_pc, sizeof d->foco_pc, pc != NULL ? pc->clave : NULL);
    d->foco_direccion = pc == NULL && d->vista.n > 0 && d->vista.botones[0].accion == LP_EM_PC;
}

static void enfocar_tarjeta(lp_pm_datos *d)
{
    const lp_em_vista *v = &d->vista;

    d->foco = cual(v, es_tarjeta);
    for (size_t i = 0; i < v->n; i++) {
        const lp_pm_pc *pc = pc_de(d, v, i);
        if (d->foco_direccion ? v->botones[i].accion == LP_EM_DIRECCION : pc != NULL && strcmp(pc->clave, d->foco_pc) == 0)
            d->foco = i;
    }
    anotar(d);
}

void lp_pm_poner(lp_pm_datos *d, const lp_em_vista *v, const char *pc, const char *pin)
{
    const bool primera = d->vista.titulo == NULL;
    const bool otra = primera || lp_pm_otra_pagina(&d->vista, v);

    if (primera || (v->aviso && (!d->vista.aviso || d->vista.mensaje != v->mensaje)))
        d->foco_aviso = 0;
    d->vista = *v;
    copiar(d->pc, sizeof d->pc, pc);
    copiar(d->pin, sizeof d->pin, pin);
    if (v->pagina == LP_EM_TECLADO) {
        if (otra) {
            d->foco = lp_te_primera(true);
            d->teclado = (lp_te_estado){ 0 };
            d->foco_pegar = false;
        }
    } else if (v->pagina == LP_EM_TARJETAS && !v->aviso) {
        enfocar_tarjeta(d);
    }
}

static bool hacer(const lp_pm_datos *d, size_t i, lp_em_accion *accion)
{
    if (i >= d->vista.n)
        return false;
    *accion = d->vista.botones[i].accion;
    return true;
}

static bool tecla(lp_pm_datos *d, size_t i, lp_em_accion *accion)
{
    /* Tocarla no mueve el foco. */
    if (!lp_te_pulsar(&d->teclado, d->texto, sizeof d->texto, i, &d->foco))
        return false;
    for (const char *c = d->texto; *c != '\0'; c++) {
        if (*c != ' ') {
            *accion = LP_EM_ANADIR;
            return true;
        }
    }
    return false;
}

bool lp_pm_tecleando(const lp_pm_datos *d)
{
    return d->vista.pagina == LP_EM_TECLADO && !d->vista.aviso;
}

bool lp_pm_atajo(lp_pm_datos *d, lp_te_boton boton)
{
    lp_em_accion nada;

    if (!lp_pm_tecleando(d) || d->sin_teclado)
        return false;
    tecla(d, lp_te_atajo(boton), &nada); /* ninguno es «Listo» */
    return true;
}

bool lp_pm_mantener(lp_pm_datos *d, size_t cual, bool escrita)
{
    return lp_pm_tecleando(d) && !(escrita && (d->foco_pegar || d->sin_teclado)) && lp_te_mantener(&d->teclado, d->texto, cual, escrita);
}

bool lp_pm_recoger(lp_pm_datos *d)
{
    return lp_pm_tecleando(d) && lp_te_recoger(&d->teclado);
}

static bool pegar(const lp_pm_datos *d, lp_em_accion *accion)
{
    *accion = LP_EM_PEGAR;
    return lp_pm_tecleando(d) && d->vista.pegar;
}

bool lp_pm_tocar(lp_pm_datos *d, lp_pm_que que, size_t i, lp_em_accion *accion)
{
    if (que == LP_PM_TOCA_TECLA)
        return lp_pm_tecleando(d) && tecla(d, i, accion);
    if (que == LP_PM_TOCA_PEGAR)
        return pegar(d, accion);
    if (d->vista.aviso && i < d->vista.n)
        d->foco_aviso = i;
    else if (i < d->vista.n && es_tarjeta(&d->vista, i)) {
        d->foco = i;
        anotar(d);
    }
    return hacer(d, i, accion);
}

static const lp_dir DIRECCIONES[] = { LP_DIR_ARRIBA, LP_DIR_ABAJO, LP_DIR_IZQUIERDA, LP_DIR_DERECHA };

static void mover(lp_pm_datos *d, lp_dir dir)
{
    const lp_em_vista *v = &d->vista;
    const int paso = dir == LP_DIR_DERECHA ? 1 : dir == LP_DIR_IZQUIERDA ? -1 : 0;

    if (v->aviso) { /* el principal, que es el primero, va a la derecha */
        if (paso > 0)
            d->foco_aviso = 0;
        else if (paso < 0 && v->n > 1)
            d->foco_aviso = 1;
    } else if (v->pagina == LP_EM_TECLADO) {
        const size_t era = d->foco;
        const bool abierta = d->teclado.abierta > 0;
        if (d->foco_pegar) { /* encima de las teclas: de ahí solo se baja */
            d->foco_pegar = dir != LP_DIR_ABAJO;
            return;
        }
        d->foco = lp_te_mover(&d->teclado, era, dir);
        d->foco_pegar = v->pegar && dir == LP_DIR_ARRIBA && d->foco == era && !abierta;
    } else if (v->pagina == LP_EM_TARJETAS && paso != 0) {
        const size_t otra = d->foco + (size_t)paso;
        if (otra < v->n && es_tarjeta(v, otra)) {
            d->foco = otra;
            anotar(d);
        }
    }
}

bool lp_pm_pulsar(lp_pm_datos *d, lp_pm_mando boton, lp_em_accion *accion)
{
    const lp_em_vista *v = &d->vista;

    switch (boton) {
    case LP_PM_ATRAS:
        return !lp_pm_recoger(d) && hacer(d, cual(v, de_salir), accion);
    case LP_PM_TRIANGULO:
        return !v->aviso && hacer(d, cual(v, de_triangulo), accion);
    case LP_PM_ACEPTAR:
        if (v->aviso)
            return hacer(d, d->foco_aviso, accion);
        if (v->pagina == LP_EM_TECLADO)
            return !d->sin_teclado && (d->foco_pegar ? pegar(d, accion) : tecla(d, lp_te_enfocada(&d->teclado, d->foco), accion));
        return v->pagina == LP_EM_TARJETAS && d->foco < v->n && hacer(d, d->foco, accion);
    default:
        mover(d, DIRECCIONES[boton]);
        return false;
    }
}

/* --- Poner piezas --- */

typedef struct {
    lp_pm_escena *e;
    const lp_pm_datos *d;
    const lp_em_vista *v; /* la página; con un aviso delante, lo que hay detrás */
    const lp_lienzo *l;
    double puntos;
    lp_corrido c;
    double centro, baja; /* lo de en medio: a la misma distancia del centro que en la fuente */
    lp_es_medidor medir;
    void *quien;
} hoja;

static lp_pieza *nueva(const hoja *h, lp_pz_que que, lp_pm_grupo grupo, double x, double y)
{
    lp_pieza *p = &h->e->piezas[h->e->n < LP_PM_PIEZAS ? h->e->n++ : LP_PM_PIEZAS - 1];

    memset(p, 0, sizeof *p);
    p->que = que;
    p->grupo = (lp_es_grupo)grupo;
    p->x = x;
    p->y = y;
    p->alfa = 1;
    return p;
}

static lp_pieza *caja(const hoja *h, lp_pm_grupo grupo, double x, double y, double ancho, double alto, double radio,
                      uint32_t color)
{
    lp_pieza *p = nueva(h, LP_PZ_PASTILLA, grupo, x, y);

    p->ancho = ancho;
    p->alto = alto;
    p->radio = radio;
    p->color = color;
    return p;
}

static void anillo(const hoja *h, lp_pm_grupo grupo, double x, double y, double ancho, double alto, double radio)
{
    const double s = LP_PIEL_FOCO_SEPARA;

    caja(h, grupo, x - s, y - s, ancho + 2 * s, alto + 2 * s, radio + s, LP_PIEL_FOCO_COLOR)->grosor = LP_PIEL_FOCO_GROSOR;
}

static void dibujo(const hoja *h, const lp_dibujo *que, double x, double y, double alto)
{
    const double ancho = que->ancho * alto / que->alto;
    lp_pieza *p = nueva(h, LP_PZ_DIBUJO, LP_PM_FIJO, x - ancho / 2, y - alto / 2);

    p->dibujo = que;
    p->ancho = ancho;
    p->alto = alto;
}

static lp_pieza *texto(const hoja *h, lp_pm_grupo grupo, const char *que, double x, double base, double mayuscula,
                       lp_es_letra letra, int ancla)
{
    lp_pieza *p = nueva(h, LP_PZ_TEXTO, grupo, x, base);

    copiar(p->texto, sizeof p->texto, que);
    p->mayuscula = mayuscula;
    p->letra = letra;
    p->ancla = ancla;
    p->color = 0xffffff;
    return p;
}

/* Un párrafo de «n» bytes en líneas de «ancho» como mucho. Devuelve la base de su última línea. */
static double parrafo(const hoja *h, const char *que, size_t n, double x, double base, double ancho, double linea,
                      double mayuscula, int ancla)
{
    char van[LP_ES_TEXTO] = "", prueba[LP_ES_TEXTO];
    size_t cuantas = 0;

    for (size_t i = 0; i < n;) {
        size_t j = i;
        while (j < n && que[j] != ' ')
            j++;
        const size_t llevo = strlen(van), palabra = j - i;
        if (llevo + palabra + 2 > sizeof prueba)
            break;
        memcpy(prueba, van, llevo);
        size_t k = llevo;
        if (llevo > 0)
            prueba[k++] = ' ';
        memcpy(prueba + k, que + i, palabra);
        prueba[k + palabra] = '\0';
        if (llevo > 0 && h->medir(h->quien, prueba, mayuscula, LP_LETRA_FINA) > ancho) {
            texto(h, LP_PM_FIJO, van, x, base + (double)cuantas++ * linea, mayuscula, LP_LETRA_FINA, ancla);
            memcpy(van, que + i, palabra);
            van[palabra] = '\0';
        } else {
            strcpy(van, prueba);
        }
        i = j + 1;
    }
    texto(h, LP_PM_FIJO, van, x, base + (double)cuantas * linea, mayuscula, LP_LETRA_FINA, ancla);
    return base + (double)cuantas * linea;
}

/* Lo que sea más pequeño que un dedo se toca también alrededor. */
static void toque(const hoja *h, lp_pm_que que, size_t indice, const char *nombre, const char *detalle, double x, double y,
                  double ancho, double alto)
{
    const double dedo = que == LP_PM_TOCA_TECLA ? 0 : DEDO / h->puntos;
    const double dx = fmax(0, dedo - ancho), dy = fmax(0, dedo - alto);

    if (h->d->vista.aviso && h->v != &h->d->vista)
        return; /* con el aviso delante solo se tocan sus botones */
    if (h->e->toques_n < LP_PM_TOQUES)
        h->e->toques[h->e->toques_n++] =
            (lp_pm_toque){ que, indice, x - dx / 2, y - dy / 2, ancho + dx, alto + dy, nombre, detalle };
}

/* --- Las páginas --- */

/* Sin el círculo de volver, el título va más a la izquierda. */
static void cabecera(const hoja *h, bool circulo)
{
    const lp_em_vista *v = h->v;
    const double dx = h->c.izquierda, dy = h->c.arriba, lado = LP_PIEL_AJ_VOLVER_LADO;
    const double x = LP_PIEL_AJ_VOLVER_X + dx, y = LP_PIEL_AJ_VOLVER_Y + dy;
    const size_t salir = cual(v, de_salir);

    if (!circulo) {
        texto(h, LP_PM_FIJO, v->titulo, LP_PIEL_EM_TITULO_X + dx, LP_PIEL_EM_TITULO_BASE + dy, LP_PIEL_EM_TITULO_MAYUSCULA,
              LP_LETRA_FINA, -1);
        return;
    }
    caja(h, LP_PM_FIJO, x - lado / 2, y - lado / 2, lado, lado, lado / 2, 0xffffff)->alfa = LP_PIEL_AJ_VOLVER_ALFA;
    dibujo(h, &FLECHA, LP_PIEL_AJ_FLECHA_X + dx, y + LP_PIEL_AJ_FLECHA_BAJA, FLECHA.alto);
    caja(h, LP_PM_FIJO, LP_PIEL_AJ_RAYA_X + dx - LP_PIEL_AJ_RAYA_ANCHO / 2, y + LP_PIEL_AJ_RAYA_ARRIBA, LP_PIEL_AJ_RAYA_ANCHO,
         LP_PIEL_AJ_RAYA_ALTO, 0, 0xffffff)->alfa = LP_PIEL_AJ_RAYA_ALFA;
    texto(h, LP_PM_FIJO, v->titulo, LP_PIEL_AJ_TITULO_X + dx, LP_PIEL_AJ_TITULO_Y + dy + LP_PIEL_AJ_TITULO_MAYUSCULA / 2,
          LP_PIEL_AJ_TITULO_MAYUSCULA, LP_LETRA_FINA, -1);
    if (salir < v->n)
        toque(h, LP_PM_TOCA_BOTON, salir, v->botones[salir].titulo, NULL, x - lado / 2, y - lado / 2, lado, lado);
}

static void ayudas(const hoja *h)
{
    const lp_em_vista *v = h->v;
    const size_t orden[2] = { cual(v, de_salir), cual(v, de_triangulo) };
    double x = LP_PIEL_EM_AYUDA_X + h->c.izquierda;
    const double y = LP_PIEL_EM_AYUDA_Y + h->c.abajo;

    for (int i = 0; i < 2; i++) {
        if (orden[i] >= v->n)
            continue;
        const char *que = v->botones[orden[i]].titulo;
        const lp_dibujo *icono = i == 0 ? &CIRCULO : &TRIANGULO;
        const double tx = x + LP_PIEL_EM_AYUDA_TEXTO;
        const double fin = tx + h->medir(h->quien, que, LP_PIEL_EM_AYUDA_MAYUSCULA, LP_LETRA_FINA);
        dibujo(h, icono, x, y, icono->alto);
        texto(h, LP_PM_FIJO, que, tx, y + LP_PIEL_EM_AYUDA_MAYUSCULA / 2, LP_PIEL_EM_AYUDA_MAYUSCULA, LP_LETRA_FINA, -1);
        toque(h, LP_PM_TOCA_BOTON, orden[i], que, NULL, x - icono->ancho / 2, y - icono->alto / 2,
              fin - x + icono->ancho / 2, icono->alto);
        x = fin + LP_PIEL_EM_AYUDA_HUECO;
    }
}

/* Si no cabe en una línea, crece hacia arriba: debajo van las ayudas. */
static void nota(const hoja *h, const char *que)
{
    lp_pieza *p = texto(h, LP_PM_FIJO, que, h->centro, LP_PIEL_EM_NOTA_BASE + h->baja, LP_PIEL_EM_NOTA_MAYUSCULA,
                        LP_LETRA_FINA, 0);

    p->ancho = LP_PIEL_EM_NOTA_ANCHO;
    p->linea = -LP_PIEL_EM_NOTA_LINEA;
}

/* Quita letras del final hasta que quepa con sus puntos suspensivos. */
static void acortar(const hoja *h, char que[LP_ES_TEXTO], double mayuscula, double ancho)
{
    static const char puntos[] = "…";
    size_t n = strlen(que);

    if (h->medir(h->quien, que, mayuscula, LP_LETRA_GRUESA) <= ancho)
        return;
    do {
        do {
            n--;
        } while (n > 0 && (((unsigned char)que[n] & 0xc0) == 0x80 || que[n - 1] == ' '));
        memcpy(que + n, puntos, sizeof puntos);
    } while (n > 0 && h->medir(h->quien, que, mayuscula, LP_LETRA_GRUESA) > ancho);
}

/* Con las medidas de la fuente caben tres; si hay más, se estrechan lo justo [APROX]: allí no se ha visto. */
static void tarjetas(const hoja *h)
{
    const lp_em_vista *v = h->v;
    const double alto = LP_PIEL_EM_TARJETA_ALTO, y = LP_PIEL_EM_TARJETA_Y + h->baja;
    const double hueco = LP_PIEL_EM_TARJETA_SALTO - LP_PIEL_EM_TARJETA_ANCHO;
    size_t cuantas = 0;
    bool con_pc = false;

    for (size_t i = 0; i < v->n; i++) {
        cuantas += es_tarjeta(v, i);
        con_pc = con_pc || v->botones[i].accion == LP_EM_PC;
    }
    /* Centradas en la pantalla y no en lo seguro: manda el borde más cercano al centro, con el margen del título. */
    const double lado = fmin(h->centro - h->l->seguro.x, h->l->seguro.x + h->l->seguro.ancho - h->centro) - LP_PIEL_EM_TITULO_X;
    const double salto = fmin(LP_PIEL_EM_TARJETA_SALTO, (2 * lado + hueco) / (double)cuantas), ancho = salto - hueco;
    double x = h->centro - ((double)cuantas - 1) * salto / 2;
    for (size_t i = 0; i < v->n; i++) {
        if (!es_tarjeta(v, i))
            continue;
        const bool pc = v->botones[i].accion == LP_EM_PC;
        const lp_pm_pc *cual = pc_de(h->d, v, i);
        const char *nombre = cual != NULL && cual->nombre[0] != '\0' ? cual->nombre : v->botones[i].titulo;
        const char *linea = cual == NULL ? NULL : cual->emparejado ? TXT_EMPAREJADO : TXT_SIN_EMPAREJAR;
        caja(h, LP_PM_FIJO, x - ancho / 2, y, ancho, alto, LP_PIEL_EM_TARJETA_RADIO, 0xffffff)->alfa = LP_PIEL_EM_TARJETA_ALFA;
        dibujo(h, pc ? &PC : &MAS, x, LP_PIEL_EM_TARJETA_ICONO_Y + h->baja, LP_PIEL_EM_TARJETA_ICONO_ALTO);
        acortar(h, texto(h, LP_PM_FIJO, nombre, x, LP_PIEL_EM_TARJETA_NOMBRE_BASE + h->baja,
                         LP_PIEL_EM_TARJETA_NOMBRE_MAYUSCULA, LP_LETRA_GRUESA, 0)->texto,
                LP_PIEL_EM_TARJETA_NOMBRE_MAYUSCULA, ancho - 2 * LP_PIEL_EM_TARJETA_RADIO);
        if (linea != NULL)
            texto(h, LP_PM_FIJO, linea, x, LP_PIEL_EM_TARJETA_LINEA_BASE + h->baja, LP_PIEL_EM_TARJETA_LINEA_MAYUSCULA,
                  LP_LETRA_FINA, 0);
        if (i == h->d->foco && !h->d->vista.aviso)
            anillo(h, LP_PM_FOCO, x - ancho / 2, y, ancho, alto, LP_PIEL_EM_TARJETA_RADIO);
        toque(h, LP_PM_TOCA_BOTON, i, nombre, linea, x - ancho / 2, y, ancho, alto);
        x += salto;
    }
    if (con_pc)
        texto(h, LP_PM_FIJO, v->mensaje, h->centro, LP_PIEL_EM_FRASE_BASE + h->baja, LP_PIEL_EM_FRASE_MAYUSCULA,
              LP_LETRA_GRUESA, 0);
    if (v->nota != NULL)
        nota(h, v->nota);
}

static void codigo(const hoja *h)
{
    const lp_em_vista *v = h->v;
    const double dx = h->centro - LP_LIENZO_ANCHO / 2, dy = h->baja, medio = LP_PIEL_EM_CODIGO_X + dx;
    const double raya = LP_PIEL_EM_RAYA_Y + dy, alta = LP_PIEL_EM_CODIGO_MAYUSCULA;
    const char *resto = v->mensaje;

    dibujo(h, &PC, medio, LP_PIEL_EM_CODIGO_ICONO_Y + dy, LP_PIEL_EM_CODIGO_ICONO_ALTO);
    if (h->d->pc[0] != '\0')
        texto(h, LP_PM_FIJO, h->d->pc, medio, LP_PIEL_EM_CODIGO_NOMBRE_Y + dy + alta / 2, alta, LP_LETRA_FINA, 0);
    for (size_t i = 0; i < 4; i++) {
        const double x = LP_PIEL_EM_RAYA_X + dx + (double)i * LP_PIEL_EM_RAYA_SALTO;
        const char cifra[2] = { strlen(h->d->pin) > i ? h->d->pin[i] : '\0', '\0' };
        caja(h, LP_PM_FIJO, x, raya, LP_PIEL_EM_RAYA_ANCHO, LP_PIEL_EM_RAYA_ALTO, 0, 0xffffff);
        if (cifra[0] != '\0')
            texto(h, LP_PM_SECRETO, cifra, x + LP_PIEL_EM_RAYA_ANCHO / 2,
                  raya - LP_PIEL_EM_CIFRA_SUBE + LP_PIEL_EM_CIFRA_MAYUSCULA / 2, LP_PIEL_EM_CIFRA_MAYUSCULA, LP_LETRA_FINA, 0);
    }
    double base = LP_PIEL_EM_PASOS_Y + dy + LP_PIEL_EM_PASOS_MAYUSCULA;
    for (const char *fin; (fin = strchr(resto, '\n')) != NULL; resto = fin + 1)
        base = parrafo(h, resto, (size_t)(fin - resto), LP_PIEL_EM_PASOS_X + dx, base, LP_PIEL_EM_PASOS_ANCHO,
                       LP_PIEL_EM_PASOS_LINEA, LP_PIEL_EM_PASOS_MAYUSCULA, -1) + LP_PIEL_EM_PASOS_PARRAFO;
    texto(h, LP_PM_FIJO, resto, medio, LP_PIEL_EM_MENSAJE_Y + dy + alta / 2, alta, LP_LETRA_FINA, 0);
}

/* Un punto por letra. «n»: los bytes que se miran; devuelve los que ocupan sus puntos. */
static size_t en_puntos(char fin[LP_PM_ESCRITO * 3], const char *texto, size_t n)
{
    size_t van = 0;

    for (size_t i = 0; i < n; i++)
        if (((unsigned char)texto[i] & 0xc0) != 0x80) {
            memcpy(fin + van, PUNTO, sizeof PUNTO - 1);
            van += sizeof PUNTO - 1;
        }
    fin[van] = '\0';
    return van;
}

/* Lo que cabe de lo escrito, con el cursor a la vista. «ancho»: hasta él. */
static void trozo(const hoja *h, double cabe, char que[LP_PM_ESCRITO], double *ancho)
{
    char puntos[LP_PM_ESCRITO * 3];
    const char *texto = h->d->texto;
    size_t delante = lp_te_delante(&h->d->teclado, texto);

    if (h->d->vista.tapado) {
        delante = en_puntos(puntos, texto, delante);
        en_puntos(puntos, texto, strlen(texto));
        texto = puntos;
    }

    while ((*ancho = lp_te_ancho(texto, delante, LP_PIEL_EM_CAMPO_MAYUSCULA, h->medir, h->quien)) > cabe) {
        do {
            texto++;
            delante--;
        } while (((unsigned char)texto[0] & 0xc0) == 0x80);
    }
    copiar(que, LP_PM_ESCRITO, texto);
    for (size_t n = strlen(que); n > delante && h->medir(h->quien, que, LP_PIEL_EM_CAMPO_MAYUSCULA, LP_LETRA_FINA) > cabe;) {
        do {
            n--;
        } while (((unsigned char)que[n] & 0xc0) == 0x80);
        que[n] = '\0';
    }
}

static void teclado(const hoja *h)
{
    static lp_teclado t; /* grande para la pila; todo esto va en el hilo principal */
    const double dx = h->centro - LP_LIENZO_ANCHO / 2, alto = LP_PIEL_EM_CAMPO_ALTO, arriba = LP_PIEL_EM_CABECERA_ABAJO + h->c.arriba;
    const double cursor = LP_PIEL_EM_CURSOR_ANCHO, x = LP_PIEL_EM_CAMPO_TEXTO_X + dx;
    const bool aviso = h->d->vista.aviso;
    char que[LP_PM_ESCRITO];
    double ancho;

    lp_te_componer(&h->d->teclado, h->l, h->puntos, arriba + alto + 40, aviso || h->d->foco_pegar ? LP_TE_NADIE : h->d->foco, &t);
    const double y = fmin(LP_PIEL_EM_CAMPO_Y + h->c.arriba, (arriba + t.arriba - alto) / 2 + LP_PIEL_EM_CAMPO_BAJA);
    h->e->teclado_desde = h->e->n;
    h->e->teclado_n = t.n;
    for (size_t i = 0; i < t.n; i++) {
        lp_pieza *p = nueva(h, t.piezas[i].que, LP_PM_FIJO, 0, 0);
        *p = t.piezas[i];
        p->grupo = (lp_es_grupo)(p->grosor > 0 ? LP_PM_FOCO : LP_PM_FIJO);
    }
    caja(h, LP_PM_FIJO, LP_PIEL_EM_CAMPO_X + dx, y, LP_PIEL_EM_CAMPO_ANCHO, alto, LP_PIEL_EM_CAMPO_RADIO, 0xffffff)->alfa =
        LP_PIEL_EM_CAMPO_ALFA;
    const double derecha = LP_PIEL_EM_CAMPO_X + dx + LP_PIEL_EM_CAMPO_ANCHO - (LP_PIEL_EM_CAMPO_TEXTO_X - LP_PIEL_EM_CAMPO_X);
    trozo(h, derecha - x - cursor - 4, que, &ancho);
    if (que[0] != '\0')
        texto(h, LP_PM_SECRETO, que, x, y + (alto + LP_PIEL_EM_CAMPO_MAYUSCULA) / 2, LP_PIEL_EM_CAMPO_MAYUSCULA, LP_LETRA_FINA, -1);
    /* En medio, en el hueco entre las dos letras: es más ancho que él. */
    const double aire = ancho <= 0 ? 0 : h->d->teclado.detras > 0 ? 2 - cursor / 2 : 4;
    caja(h, LP_PM_CURSOR, x + ancho + aire, y + (alto - LP_PIEL_EM_CURSOR_ALTO) / 2, cursor,
         LP_PIEL_EM_CURSOR_ALTO, cursor / 2, 0xffffff);
    if (h->d->vista.pegar) { /* [APROX] como el campo, a su derecha */
        const double borde = LP_PIEL_EM_CAMPO_TEXTO_X - LP_PIEL_EM_CAMPO_X, px = LP_PIEL_EM_CAMPO_X + dx + LP_PIEL_EM_CAMPO_ANCHO + borde;
        const double mide = h->medir(h->quien, TXT_PEGAR, LP_PIEL_EM_AYUDA_MAYUSCULA, LP_LETRA_FINA) + 2 * borde;
        caja(h, LP_PM_FIJO, px, y, mide, alto, LP_PIEL_EM_CAMPO_RADIO, 0xffffff)->alfa = LP_PIEL_EM_CAMPO_ALFA;
        texto(h, LP_PM_FIJO, TXT_PEGAR, px + mide / 2, y + (alto + LP_PIEL_EM_AYUDA_MAYUSCULA) / 2, LP_PIEL_EM_AYUDA_MAYUSCULA,
              LP_LETRA_FINA, 0);
        if (h->d->foco_pegar && !aviso)
            anillo(h, LP_PM_FOCO, px, y, mide, alto, LP_PIEL_EM_CAMPO_RADIO);
        toque(h, LP_PM_TOCA_PEGAR, 0, TXT_PEGAR, NULL, px, y, mide, alto);
    }
    for (size_t i = 0; i < t.toques_n; i++) {
        const lp_te_toque *q = &t.toques[i];
        toque(h, LP_PM_TOCA_TECLA, q->indice, q->nombre, NULL, q->x, q->y, q->ancho, q->alto);
    }
}

/* Sin título: el mensaje va en su sitio y con su tamaño. */
static void aviso(const hoja *h)
{
    static const double centros[2] = { LP_PIEL_JU_PRINCIPAL_X, LP_PIEL_JU_SECUNDARIO_X };
    const lp_em_vista *v = h->v;
    const double dy = h->c.abajo, ancho = LP_PIEL_JU_BOTON_ANCHO, alto = LP_PIEL_JU_BOTON_ALTO;
    const lp_av_solo solo = lp_av_sin_titulo(lp_av_lineas(v->mensaje, h->medir, h->quien), dy);
    lp_pieza *p;

    h->e->franja = solo.franja;
    caja(h, LP_PM_VELO, 0, 0, h->l->ancho, h->l->alto, 0, 0x000000)->alfa = LP_PIEL_JU_VELO;
    p = nueva(h, LP_PZ_FRANJA, LP_PM_FRANJA, 0, h->e->franja);
    p->ancho = h->l->ancho;
    p->alto = h->l->alto - h->e->franja;
    p = texto(h, LP_PM_FRANJA, v->mensaje, LP_PIEL_JU_VENTANA_X + h->c.izquierda, solo.base, solo.mayuscula, LP_LETRA_FINA, -1);
    p->ancho = solo.ancho;
    p->linea = -solo.linea; /* hacia arriba: «y» es la base de la última */
    for (size_t i = 0; i < v->n && i < 2; i++) {
        const double x = centros[i] + h->c.derecha - ancho / 2, y = LP_PIEL_JU_BOTON_Y + dy - alto / 2;
        caja(h, LP_PM_FRANJA, x, y, ancho, alto, alto / 2, i == 0 ? LP_PIEL_JU_PRINCIPAL_COLOR : LP_PIEL_JU_SECUNDARIO_COLOR);
        texto(h, LP_PM_FRANJA, v->botones[i].titulo, x + ancho / 2, y + (alto + LP_PIEL_JU_BOTON_MAYUSCULA) / 2,
              LP_PIEL_JU_BOTON_MAYUSCULA, LP_LETRA_GRUESA, 0)->color = i == 0 ? LP_PIEL_JU_PRINCIPAL_LETRA : 0xffffff;
        if (i == h->d->foco_aviso)
            anillo(h, LP_PM_FRANJA_FOCO, x, y, ancho, alto, alto / 2);
        toque(h, LP_PM_TOCA_BOTON, i, v->botones[i].titulo, v->mensaje, x, y, ancho, alto);
    }
}

void lp_pm_componer(const lp_pm_datos *d, const lp_lienzo *l, double puntos, lp_es_medidor medir, void *quien, lp_pm_escena *e)
{
    const lp_em_vista *v = &d->vista;
    /* Detrás de un fallo, lo que se encuentra al cerrarlo. */
    lp_em_vista detras = !v->aviso ? *v : v->pagina == LP_EM_TARJETAS ? lp_em_ver(LP_EM_ELEGIR, LP_T_NINGUNO, false, d->pcs_n)
                                                                            : lp_an_ver(LP_AN_ESCRIBIENDO, LP_T_NINGUNO, false);
    if (v->pagina == LP_EM_TECLADO)
        detras.titulo = v->titulo; /* la página es la misma para el PC y para la web */
    hoja h = { e, d, &detras, l, puntos, lp_es_correr(l), l->ancho / 2,
               l->seguro.y + l->seguro.alto / 2 - LP_LIENZO_ALTO / 2, medir, quien };
    /* En la fuente, donde hay ayudas no hay círculo, y al revés. */
    const bool circulo = v->pagina == LP_EM_CODIGO || v->pagina == LP_EM_TECLADO;

    e->n = e->toques_n = 0;
    e->teclado_desde = e->teclado_n = 0;
    e->franja = l->alto;
    e->espera = v->pagina == LP_EM_ESPERA;
    cabecera(&h, circulo);
    if (v->pagina == LP_EM_TARJETAS)
        tarjetas(&h);
    else if (v->pagina == LP_EM_CODIGO)
        codigo(&h);
    else if (v->pagina == LP_EM_TECLADO)
        teclado(&h);
    if (!circulo)
        ayudas(&h);
    if (v->aviso) {
        h.v = v;
        aviso(&h);
    }
}

static size_t siguiente(const lp_pm_escena *e, lp_pm_grupo grupo, size_t i)
{
    while (i < e->n && e->piezas[i].grupo != (lp_es_grupo)grupo)
        i++;
    return i;
}

bool lp_pm_igual(const lp_pm_escena *a, const lp_pm_escena *b, lp_pm_grupo grupo)
{
    size_t i = siguiente(a, grupo, 0), j = siguiente(b, grupo, 0);

    while (i < a->n && j < b->n && lp_pieza_igual(&a->piezas[i], &b->piezas[j])) {
        i = siguiente(a, grupo, i + 1);
        j = siguiente(b, grupo, j + 1);
    }
    return i == a->n && j == b->n;
}

lp_pieza lp_pm_estela(const lp_lienzo *l, double ms)
{
    const lp_espera_mov m = lp_espera_en(ms);
    const double alto = LP_PIEL_EM_ESPERA_ALTO, recorre = LP_PIEL_EM_ESPERA_ANCHO;
    const double x = LP_PIEL_EM_ESPERA_X + l->ancho / 2 - LP_LIENZO_ANCHO / 2;
    const double y = LP_PIEL_EM_ESPERA_Y + l->seguro.y + l->seguro.alto / 2 - LP_LIENZO_ALTO / 2;
    lp_pieza p;

    memset(&p, 0, sizeof p);
    p.que = LP_PZ_PASTILLA;
    p.x = x + m.cola * (recorre - alto);
    p.ancho = fmax(alto, x + alto + m.cabeza * (recorre - alto) - p.x);
    p.y = y - alto / 2;
    p.alto = alto;
    p.radio = alto / 2;
    p.alfa = m.luz;
    p.color = LP_PIEL_EM_ESPERA_COLOR;
    return p;
}
