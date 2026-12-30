#include "LPAjustesEscena.h"
#include "../Piel/lp_piel_ajustes.h"
#include "../Piel/lp_piel_dialogo.h"
#include "../Piel/lp_piel_emparejar.h"
#include "../Piel/lp_piel_inicio.h"
#include "../Piel/lp_piel_menu.h"
#include "lp_movimiento.h"

#include <math.h>
#include <string.h>

#define DEDO 44.0 /* puntos de pantalla: lo mínimo para tocar sin fallar */

static const lp_dibujo FLECHA = LP_PIEL_MENU_DIBUJO_FLECHA, MARCA = LP_PIEL_MENU_DIBUJO_MARCA,
                       ABRE = LP_PIEL_AJ_DIBUJO_ABRE, VOLVER = LP_PIEL_DIBUJO_CANCELAR;
static const lp_dibujo ICONOS[] = {
    [LP_AJ_I_RED] = LP_PIEL_AJ_DIBUJO_RED,
    [LP_AJ_I_SISTEMA] = LP_PIEL_AJ_DIBUJO_SISTEMA,
    [LP_AJ_I_ACCESIBILIDAD] = LP_PIEL_AJ_DIBUJO_ACCESIBILIDAD,
    [LP_AJ_I_CUENTA] = LP_PIEL_AJ_DIBUJO_CUENTA,
    [LP_AJ_I_PANTALLA] = LP_PIEL_AJ_DIBUJO_PANTALLA,
    [LP_AJ_I_MANDO] = LP_PIEL_AJ_DIBUJO_MANDO,
    [LP_AJ_I_SONIDO] = LP_PIEL_AJ_DIBUJO_SONIDO,
    [LP_AJ_I_NUBE] = LP_PIEL_AJ_DIBUJO_NUBE,
    [LP_AJ_I_LICENCIAS] = LP_PIEL_AJ_DIBUJO_LICENCIAS,
    [LP_AJ_I_APAGAR] = LP_PIEL_AJ_DIBUJO_APAGAR,
};

static double entre(double v, double de, double a)
{
    return v > de ? (v < a ? v : a) : de;
}

/* Cuánto se corre cada lado para llenar la pantalla sin salirse de la zona segura: igual que en la de inicio. */
typedef struct {
    double izquierda, centro, derecha, abajo;
} corrido;

static corrido correr(const lp_lienzo *l)
{
    const double sobra = l->ancho - LP_LIENZO_ANCHO;
    return (corrido){
        .izquierda = fmax(0, l->seguro.x - LP_PIEL_BORDE_IZQUIERDA),
        .centro = sobra / 2,
        .derecha = sobra - fmax(0, l->ancho - (l->seguro.x + l->seguro.ancho) - LP_PIEL_BORDE_DERECHA),
        .abajo = -fmax(LP_LIENZO_ALTO - l->alto, LP_PIEL_BORDE_ABAJO - (l->seguro.y + l->seguro.alto)),
    };
}

/* --- Poner piezas --- */

typedef struct {
    lp_ae_escena *e;
    corrido c;
    double puntos;
    lp_es_medidor medir;
    void *quien;
} hoja;

static lp_pieza una(lp_pz_que que, double x, double y)
{
    lp_pieza p;
    memset(&p, 0, sizeof p);
    p.que = que;
    p.x = x;
    p.y = y;
    p.alfa = 1;
    return p;
}

static lp_pieza pastilla(double x, double y, double ancho, double alto, double radio, uint32_t color)
{
    lp_pieza p = una(LP_PZ_PASTILLA, x, y);
    p.ancho = ancho;
    p.alto = alto;
    p.radio = radio;
    p.color = color;
    return p;
}

/* «centro_y»: el centro de sus mayúsculas. */
static lp_pieza texto(const char *que, double x, double centro_y, double mayuscula, lp_es_letra letra, int ancla,
                      uint32_t color)
{
    lp_pieza p = una(LP_PZ_TEXTO, x, centro_y + mayuscula / 2);
    strncpy(p.texto, que, LP_ES_TEXTO - 1);
    p.mayuscula = mayuscula;
    p.letra = letra;
    p.ancla = ancla;
    p.color = color;
    return p;
}

/* Por su centro. */
static lp_pieza dibujo(const lp_dibujo *que, double x, double y, double veces)
{
    lp_pieza p = una(LP_PZ_DIBUJO, x - que->ancho * veces / 2, y - que->alto * veces / 2);
    p.dibujo = que;
    p.ancho = que->ancho * veces;
    p.alto = que->alto * veces;
    return p;
}

static lp_pieza *echar(hoja *h, lp_pieza p)
{
    lp_ae_escena *e = h->e;
    lp_pieza *sitio = &e->piezas[e->n < LP_AE_PIEZAS ? e->n++ : LP_AE_PIEZAS - 1];
    *sitio = p;
    return sitio;
}

static void echar_suya(lp_ae_escena *e, lp_pieza p)
{
    if (e->suyas_n < LP_AE_DIALOGO)
        e->suyas[e->suyas_n++] = p;
}

static void toque(hoja *h, size_t indice, bool fijo, double x, double y, double ancho, double alto)
{
    lp_ae_escena *e = h->e;
    const double dedo = DEDO / h->puntos, w = fmax(ancho, dedo), a = fmax(alto, dedo);
    if (e->toques_n < LP_AE_TOQUES)
        e->toques[e->toques_n++] = (lp_ae_toque){ indice, { x - (w - ancho) / 2, y - (a - alto) / 2, w, a }, fijo };
}

static lp_pieza borde(double x, double y, double ancho, double alto, double radio, double grosor, uint32_t color)
{
    lp_pieza p = pastilla(x, y, ancho, alto, radio, color);
    p.grosor = grosor;
    return p;
}

static void enfocar(hoja *h, lp_pieza anillo)
{
    h->e->hay_foco = true;
    h->e->foco = anillo;
}

/* --- La cabecera --- */

static void cabecera(hoja *h, const char *titulo)
{
    lp_ae_escena *e = h->e;
    const double dx = h->c.izquierda, lado = LP_PIEL_AJ_VOLVER_LADO;
    const double x = LP_PIEL_AJ_VOLVER_X - lado / 2 + dx, y = LP_PIEL_AJ_VOLVER_Y - lado / 2;

    e->izquierda = dx;
    e->circulo[0] = pastilla(x, y, lado, lado, lado / 2, 0xffffff);
    e->circulo[0].alfa = LP_PIEL_AJ_VOLVER_ALFA;
    e->circulo[1] = dibujo(&FLECHA, LP_PIEL_AJ_FLECHA_X + dx, LP_PIEL_AJ_VOLVER_Y + LP_PIEL_AJ_FLECHA_BAJA, 1);
    e->circulo[2] = pastilla(LP_PIEL_AJ_RAYA_X + dx, LP_PIEL_AJ_VOLVER_Y + LP_PIEL_AJ_RAYA_ARRIBA, LP_PIEL_AJ_RAYA_ANCHO,
                             LP_PIEL_AJ_RAYA_ALTO, 0, 0xffffff);
    e->circulo[2].alfa = LP_PIEL_AJ_RAYA_ALFA;
    e->titulo = texto(titulo, LP_PIEL_AJ_TITULO_X + dx, LP_PIEL_AJ_TITULO_Y, LP_PIEL_AJ_TITULO_MAYUSCULA, LP_LETRA_FINA,
                      -1, 0xffffff);
    e->banda = LP_PIEL_AJ_BANDA;
    e->banda_alfa = LP_PIEL_AJ_BANDA_ALFA;
    toque(h, LP_AE_VOLVER, true, x, y, lado, lado);
}

lp_ae_cabecera lp_ae_cabecera_en(const lp_ae_escena *e, double sube)
{
    const double u = entre(sube / LP_PIEL_AJ_ENCOGE, 0, 1);
    return (lp_ae_cabecera){
        .circulo_y = u * (LP_PIEL_AJ_VOLVER_PEQUENA_Y - LP_PIEL_AJ_VOLVER_Y),
        .titulo_x = u * (LP_PIEL_AJ_TITULO_PEQUENA_X - LP_PIEL_AJ_TITULO_X),
        .titulo_y = u * (LP_PIEL_AJ_TITULO_PEQUENA_Y - LP_PIEL_AJ_TITULO_Y),
        .titulo_escala = 1 + u * (LP_PIEL_AJ_TITULO_PEQUENA - 1),
        .banda = u * e->banda_alfa,
    };
}

/* --- La portada --- */

static void casilla(hoja *h, const lp_aj_fila *f, size_t i, bool foco)
{
    const double x = LP_PIEL_CASILLA_X + (double)(i % 2) * LP_PIEL_CASILLA_SALTO_X + h->c.centro;
    const double y = LP_PIEL_CASILLA_Y + (double)(i / 2) * LP_PIEL_CASILLA_SALTO_Y, medio = y + LP_PIEL_CASILLA_ALTO / 2;
    const lp_pieza contorno = borde(x, y, LP_PIEL_CASILLA_ANCHO, LP_PIEL_CASILLA_ALTO, LP_PIEL_CASILLA_RADIO,
                                    LP_PIEL_CASILLA_GROSOR, LP_PIEL_CASILLA_COLOR);
    echar(h, contorno);
    if (foco) { /* encima del contorno, no por fuera */
        lp_pieza anillo = contorno;
        anillo.color = LP_PIEL_FOCO_COLOR;
        enfocar(h, anillo);
    }
    echar(h, dibujo(&ICONOS[f->icono], x + LP_PIEL_CASILLA_ICONO, medio, 1));
    echar(h, texto(f->nombre, x + LP_PIEL_CASILLA_TEXTO, medio, LP_PIEL_FILA_MAYUSCULA, LP_LETRA_FINA, -1, 0xffffff));
    toque(h, i, false, x, y, LP_PIEL_CASILLA_ANCHO, LP_PIEL_CASILLA_ALTO);
}

static double ancho_del_enlace(const hoja *h, const lp_aj_fila *f)
{
    return ICONOS[f->icono].ancho + LP_PIEL_ENLACE_TEXTO
           + h->medir(h->quien, f->nombre, LP_PIEL_FILA_MAYUSCULA, LP_LETRA_FINA);
}

/* Cada uno con su icono y los dos en fila, centrados. [APROX] el anillo: los enlaces no se han visto con foco. */
static void enlace(hoja *h, const lp_aj_vista *v, size_t i, bool foco)
{
    const lp_aj_fila *f = &v->filas[i];
    const lp_dibujo *icono = &ICONOS[f->icono];
    const double ancho = ancho_del_enlace(h, f), y = LP_PIEL_ENLACE_Y + h->c.abajo;
    double todo = -LP_PIEL_ENLACE_HUECO, antes = 0;

    for (size_t k = 0; k < v->n; k++) {
        if (v->filas[k].tipo != LP_AJ_ENLACE)
            continue;
        if (k == i)
            antes = todo + LP_PIEL_ENLACE_HUECO;
        todo += LP_PIEL_ENLACE_HUECO + ancho_del_enlace(h, &v->filas[k]);
    }
    const double x = LP_LIENZO_ANCHO / 2 + h->c.centro - todo / 2 + antes;
    const double aire = LP_PIEL_FOCO_SEPARA * 2, alto = icono->alto + 2 * aire;

    echar(h, dibujo(icono, x + icono->ancho / 2, y, 1));
    echar(h, texto(f->nombre, x + icono->ancho + LP_PIEL_ENLACE_TEXTO, y, LP_PIEL_FILA_MAYUSCULA, LP_LETRA_FINA, -1,
                   0xffffff));
    if (foco)
        enfocar(h, borde(x - 2 * aire, y - alto / 2, ancho + 4 * aire, alto, LP_PIEL_CASILLA_RADIO, LP_PIEL_FOCO_GROSOR,
                         LP_PIEL_FOCO_COLOR));
    toque(h, i, false, x, y - icono->alto / 2, ancho, icono->alto);
}

/* --- Las filas --- */

static void anillo_de_fila(hoja *h, double arriba, double alto)
{
    enfocar(h, borde(LP_PIEL_FILA_ANILLO_X + h->c.centro, arriba, LP_PIEL_FILA_ANILLO_ANCHO, alto, LP_PIEL_FILA_ANILLO_RADIO,
                     LP_PIEL_FILA_ANILLO_GROSOR, LP_PIEL_FOCO_COLOR));
}

static void nombre(hoja *h, const lp_aj_fila *f, double y)
{
    echar(h, texto(f->nombre, LP_PIEL_FILA_X + h->c.centro, y, LP_PIEL_FILA_MAYUSCULA, LP_LETRA_FINA, -1,
                   LP_PIEL_FILA_COLOR));
}

/* El nombre y, debajo, la barra. Devuelve el centro de la fila siguiente. */
static double brillo(hoja *h, const lp_aj_fila *f, size_t i, bool foco)
{
    const double y = LP_PIEL_BRILLO_NOMBRE_Y, x = LP_PIEL_BRILLO_X + h->c.centro, medio = y + LP_PIEL_BRILLO_BAJA;
    const double alto = LP_PIEL_BRILLO_ALTO, tirador = LP_PIEL_BRILLO_TIRADOR;
    const double centro = x + tirador / 2 + f->lleno * (LP_PIEL_BRILLO_ANCHO - tirador);
    const double arriba = y - LP_PIEL_BRILLO_ANILLO_ARRIBA;

    nombre(h, f, y);
    echar(h, pastilla(x, medio - alto / 2, LP_PIEL_BRILLO_ANCHO, alto, alto / 2, LP_PIEL_BRILLO_VACIO));
    echar(h, pastilla(x, medio - alto / 2, centro - x, alto, alto / 2, LP_PIEL_BRILLO_LLENO));
    echar(h, pastilla(centro - tirador / 2, medio - tirador / 2, tirador, tirador, tirador / 2, LP_PIEL_BRILLO_LLENO));
    h->e->brillo = (lp_ae_caja){ x, medio - alto / 2, LP_PIEL_BRILLO_ANCHO, alto };
    h->e->brillo_tirador = tirador;
    if (foco)
        anillo_de_fila(h, arriba, LP_PIEL_BRILLO_ANILLO_ALTO);
    toque(h, i, false, LP_PIEL_FILA_ANILLO_X + h->c.centro, arriba, LP_PIEL_FILA_ANILLO_ANCHO, LP_PIEL_BRILLO_ANILLO_ALTO);
    return y + LP_PIEL_BRILLO_SIGUIENTE;
}

double lp_ae_brillo_en(const lp_ae_escena *e, double x)
{
    const double recorrido = e->brillo.ancho - e->brillo_tirador;
    return recorrido > 0 ? entre((x - e->brillo.x - e->brillo_tirador / 2) / recorrido, 0, 1) : 0;
}

/* Devuelve el centro de la fila siguiente. */
static double fila(hoja *h, const lp_aj_fila *f, size_t i, double y, bool foco)
{
    const double dx = h->c.centro, alto = LP_PIEL_FILA_ANILLO_ALTO, arriba = y - alto / 2;

    nombre(h, f, y);
    switch (f->tipo) {
    case LP_AJ_VALOR:
        echar(h, texto(f->valor, LP_PIEL_FILA_DERECHA + dx, y, LP_PIEL_FILA_VALOR_MAYUSCULA, LP_LETRA_FINA, 1, 0xffffff))
            ->y = y + LP_PIEL_FILA_VALOR_BASE;
        break;
    case LP_AJ_OPCION:
        if (f->puesto) {
            h->e->marca = h->e->n;
            echar(h, dibujo(&MARCA, LP_PIEL_FILA_MARCA_X + dx, y, LP_PIEL_FILA_MARCA / MARCA.ancho));
        }
        break;
    case LP_AJ_ABRE:
        echar(h, dibujo(&ABRE, LP_PIEL_FILA_ABRE_X + dx, y, 1));
        break;
    default:
        break;
    }
    if (foco)
        anillo_de_fila(h, arriba, alto);
    toque(h, i, false, LP_PIEL_FILA_ANILLO_X + dx, arriba, LP_PIEL_FILA_ANILLO_ANCHO, alto);
    return y + LP_PIEL_FILA_PASO;
}

static void filas(hoja *h, const lp_aj_vista *v, const lp_lienzo *l)
{
    double y = LP_PIEL_FILA_Y, ultima = 0, enfocada = 0;

    for (size_t i = 0; i < v->n; i++) {
        const lp_aj_fila *f = &v->filas[i];
        const bool foco = i == v->foco;
        const double esta = f->tipo == LP_AJ_BARRA ? LP_PIEL_BRILLO_NOMBRE_Y : y;
        y = f->tipo == LP_AJ_BARRA ? brillo(h, f, i, foco) : fila(h, f, i, y, foco);
        ultima = esta;
        /* Con el diálogo abierto nadie tiene el anillo, pero la lista no se mueve. */
        if (foco || (v->pregunta && i == v->foco_detras))
            enfocada = esta;
    }
    if (v->nota != NULL) /* [APROX] ninguna fuente enseña una nota en esta página: va donde iría la fila siguiente */
        echar(h, texto(v->nota, LP_PIEL_FILA_X + h->c.centro, y, LP_PIEL_FILA_VALOR_MAYUSCULA, LP_LETRA_FINA, -1, 0xffffff));
    const double limite = l->alto - LP_PIEL_FILA_BAJA;
    h->e->tope = fmax(0, ultima - limite);
    h->e->sube = entre(enfocada - limite, 0, h->e->tope);
}

/* --- «Sistema»: el menú a la izquierda y lo suyo a la derecha --- */

static void columna(hoja *h, const lp_lienzo *l, const lp_aj_fila *f, size_t i, double y, bool foco)
{
    const bool menu = f->tipo == LP_AJ_MENU;
    /* El anillo del menú sale más a la izquierda que la cabecera: es él quien no se sale de la zona segura. */
    const double dx = menu ? fmax(0, l->seguro.x - LP_PIEL_AJ_MENU_ANILLO_X) : h->c.derecha;
    const double alto = LP_PIEL_FILA_ANILLO_ALTO;
    const double x = dx + (menu ? LP_PIEL_AJ_MENU_ANILLO_X : LP_PIEL_AJ_LADO_ANILLO_X);
    const double ancho = menu ? LP_PIEL_AJ_MENU_ANILLO_ANCHO : LP_PIEL_AJ_LADO_ANILLO_ANCHO;

    echar(h, texto(f->nombre, dx + (menu ? LP_PIEL_AJ_MENU_X : LP_PIEL_AJ_LADO_X), y, LP_PIEL_FILA_MAYUSCULA,
                   LP_LETRA_FINA, -1, LP_PIEL_FILA_COLOR));
    if (!menu)
        echar(h, dibujo(&ABRE, LP_PIEL_AJ_LADO_ABRE_X + dx, y, 1));
    if (foco)
        enfocar(h, borde(x, y - alto / 2, ancho, alto, LP_PIEL_FILA_ANILLO_RADIO, LP_PIEL_FILA_ANILLO_GROSOR,
                         LP_PIEL_FOCO_COLOR));
    toque(h, i, false, x, y - alto / 2, ancho, alto);
}

static void dos_columnas(hoja *h, const lp_aj_vista *v, const lp_lienzo *l)
{
    double y[2] = { LP_PIEL_FILA_Y, LP_PIEL_FILA_Y };

    for (size_t i = 0; i < v->n; i++) {
        double *suya = &y[v->filas[i].tipo == LP_AJ_MENU];
        columna(h, l, &v->filas[i], i, *suya, i == v->foco);
        *suya += LP_PIEL_FILA_PASO;
    }
}

/* --- La tabla de información y el texto suelto: no se tocan --- */

/* La fuente lo pone abajo en las tablas, además del círculo de arriba. */
static void volver_abajo(hoja *h)
{
    const char *que = lp_texto(LP_T_VOLVER);
    const double x = LP_PIEL_EM_AYUDA_X + h->c.izquierda, y = LP_PIEL_EM_AYUDA_Y + h->c.abajo;
    const double ancho = h->medir(h->quien, que, LP_PIEL_EM_AYUDA_MAYUSCULA, LP_LETRA_FINA);

    echar(h, dibujo(&VOLVER, x, y, 1));
    echar(h, texto(que, x + LP_PIEL_EM_AYUDA_TEXTO, y, LP_PIEL_EM_AYUDA_MAYUSCULA, LP_LETRA_FINA, -1, 0xffffff));
    toque(h, LP_AE_VOLVER, true, x - VOLVER.ancho / 2, y - VOLVER.alto / 2,
          VOLVER.ancho / 2 + LP_PIEL_EM_AYUDA_TEXTO + ancho, VOLVER.alto);
}

static void tabla(hoja *h, const lp_aj_vista *v)
{
    const double x = LP_PIEL_AJ_TABLA_X + h->c.centro, paso = LP_PIEL_AJ_TABLA_PASO;
    lp_pieza panel = pastilla(x, LP_PIEL_AJ_TABLA_Y, LP_PIEL_AJ_TABLA_ANCHO, (double)v->n * paso, 0, LP_PIEL_AJ_TABLA_COLOR);

    panel.alfa = LP_PIEL_AJ_TABLA_ALFA;
    echar(h, panel);
    for (size_t i = 0; i < v->n; i++) {
        const double y = LP_PIEL_AJ_TABLA_Y + ((double)i + 0.5) * paso;
        echar(h, texto(v->filas[i].nombre, x + LP_PIEL_AJ_TABLA_AIRE, y, LP_PIEL_FILA_MAYUSCULA, LP_LETRA_FINA, -1, 0xffffff));
        echar(h, texto(v->filas[i].valor, x + LP_PIEL_AJ_TABLA_ANCHO - LP_PIEL_AJ_TABLA_AIRE, y, LP_PIEL_FILA_VALOR_MAYUSCULA,
                       LP_LETRA_FINA, 1, 0xffffff));
    }
    volver_abajo(h);
}

static void mensaje(hoja *h, const char *que, const lp_lienzo *l)
{
    lp_pieza *p = echar(h, texto(que, LP_LIENZO_ANCHO / 2 + h->c.centro, l->alto / 2, LP_PIEL_FILA_MAYUSCULA,
                                 LP_LETRA_GRUESA, 0, 0xffffff));
    p->ancho = LP_PIEL_AJ_TABLA_ANCHO;
    p->linea = LP_PIEL_PARRAFO_LINEA;
}

lp_pieza lp_ae_rollo(const lp_lienzo *l, double sube, double tope)
{
    const double arriba = LP_PIEL_ROLLO_ARRIBA, via = l->alto - LP_PIEL_ROLLO_ABAJO - arriba;
    const double largo = via * l->alto / (l->alto + fmax(tope, 0)), u = tope > 0 ? entre(sube / tope, 0, 1) : 0;
    lp_pieza p = pastilla(LP_PIEL_ROLLO_X + (l->ancho - LP_LIENZO_ANCHO) / 2, arriba + u * (via - largo),
                          LP_PIEL_ROLLO_ANCHO, largo, LP_PIEL_ROLLO_ANCHO / 2, 0xffffff);
    p.alfa = tope > 0 ? LP_PIEL_ROLLO_ALFA : 0;
    return p;
}

/* --- El diálogo --- */

static void boton(hoja *h, size_t i, const char *que, double x, double y, bool foco)
{
    lp_ae_escena *e = h->e;
    const double ancho = LP_PIEL_DIALOGO_BOTON_ANCHO, alto = LP_PIEL_DIALOGO_BOTON_ALTO, s = LP_PIEL_FOCO_SEPARA;
    const bool principal = i == 0;

    echar_suya(e, pastilla(x, y, ancho, alto, alto / 2, principal ? LP_PIEL_DIALOGO_BOTON_COLOR : LP_PIEL_DIALOGO_SEGUNDO_COLOR));
    echar_suya(e, texto(que, x + ancho / 2, y + alto / 2, LP_PIEL_DIALOGO_BOTON_MAYUSCULA, LP_LETRA_GRUESA, 0,
                        principal ? LP_PIEL_DIALOGO_BOTON_LETRA : LP_PIEL_DIALOGO_SEGUNDO_LETRA));
    if (foco)
        e->suyo_foco = borde(x - s, y - s, ancho + 2 * s, alto + 2 * s, alto / 2 + s, LP_PIEL_FOCO_GROSOR, LP_PIEL_FOCO_COLOR);
    toque(h, i, true, x, y, ancho, alto);
}

static void dialogo(hoja *h, const lp_aj_vista *v)
{
    static const uint32_t colores[3] = LP_PIEL_DIALOGO_COLORES;
    lp_ae_escena *e = h->e;
    const corrido c = h->c;
    const double x = LP_PIEL_DIALOGO_BOTON_X - LP_PIEL_DIALOGO_BOTON_ANCHO / 2 + c.derecha;
    const double y = LP_PIEL_DIALOGO_BOTON_Y - LP_PIEL_DIALOGO_BOTON_ALTO / 2 + c.abajo;

    e->dialogo = true;
    e->toques_n = 0; /* lo de detrás ya no se toca */
    e->franja = LP_PIEL_DIALOGO_Y + c.abajo;
    memcpy(e->franja_colores, colores, sizeof colores);
    e->velo = LP_PIEL_DIALOGO_VELO;
    echar_suya(e, texto(v->pregunta_titulo, LP_PIEL_DIALOGO_X + c.izquierda, LP_PIEL_DIALOGO_TITULO_Y + c.abajo,
                        LP_PIEL_DIALOGO_TITULO_MAYUSCULA, LP_LETRA_FINA, -1, 0xffffff));
    lp_pieza p = texto(v->pregunta_texto, LP_PIEL_DIALOGO_X + c.izquierda, LP_PIEL_DIALOGO_TEXTO_Y + c.abajo,
                       LP_PIEL_DIALOGO_MAYUSCULA, LP_LETRA_FINA, -1, 0xffffff);
    p.ancho = LP_PIEL_DIALOGO_TEXTO_ANCHO;
    p.linea = LP_PIEL_DIALOGO_TEXTO_LINEA;
    echar_suya(e, p);
    boton(h, 0, v->pregunta_si, x, y, v->foco_boton == 0);
    boton(h, 1, v->pregunta_no, x - LP_PIEL_DIALOGO_BOTON_HUECO - LP_PIEL_DIALOGO_BOTON_ANCHO, y, v->foco_boton == 1);
}

/* --- Todo --- */

void lp_ae_componer(const lp_aj_vista *v, const lp_lienzo *l, double puntos, lp_es_medidor medir, void *quien,
                    lp_ae_escena *e)
{
    hoja h = { e, correr(l), puntos, medir, quien };

    memset(e, 0, sizeof *e);
    e->marca = LP_AE_SIN;
    cabecera(&h, v->titulo);
    if (v->pagina == LP_AJ_PORTADA) {
        for (size_t i = 0; i < v->n; i++) {
            if (v->filas[i].tipo == LP_AJ_CASILLA)
                casilla(&h, &v->filas[i], i, i == v->foco);
            else
                enlace(&h, v, i, i == v->foco);
        }
    } else if (v->mensaje != NULL) {
        mensaje(&h, v->mensaje, l);
    } else if (v->pagina == LP_AJ_SISTEMA) {
        dos_columnas(&h, v, l);
    } else if (v->n > 0 && v->filas[0].tipo == LP_AJ_DATO) {
        tabla(&h, v);
    } else if (v->n > 0) {
        filas(&h, v, l);
    }
    if (v->pregunta)
        dialogo(&h, v);
}

static bool iguales(const lp_pieza *a, size_t n, const lp_pieza *b, size_t m)
{
    if (n != m)
        return false;
    for (size_t i = 0; i < n; i++)
        if (!lp_pieza_igual(&a[i], &b[i]))
            return false;
    return true;
}

bool lp_ae_igual(const lp_ae_escena *a, const lp_ae_escena *b)
{
    return iguales(a->circulo, LP_AE_CIRCULO, b->circulo, LP_AE_CIRCULO) && lp_pieza_igual(&a->titulo, &b->titulo) &&
           iguales(a->piezas, a->n, b->piezas, b->n);
}

lp_ae_parrafo lp_ae_parrafo_en(const lp_lienzo *l)
{
    return (lp_ae_parrafo){
        .x = LP_PIEL_FILA_X + correr(l).centro,
        .ancho = LP_PIEL_FILA_INTERRUPTOR - LP_PIEL_FILA_X,
        .primera = LP_PIEL_PARRAFO_Y,
        .linea = LP_PIEL_PARRAFO_LINEA,
        .mayuscula = LP_PIEL_FILA_MAYUSCULA,
        .color = LP_PIEL_FILA_COLOR,
    };
}

/* --- El fondo: las muestras de la piel, unidas con rectas --- */

/* Entre qué dos muestras cae «v», y a qué distancia de la primera. */
static size_t tramo(const double *sitios, size_t n, double v, double *u)
{
    size_t i = 0;
    while (i + 2 < n && v > sitios[i + 1])
        i++;
    *u = entre((v - sitios[i]) / (sitios[i + 1] - sitios[i]), 0, 1);
    return i;
}

void lp_ae_fondo_pintar(uint8_t *rgba, size_t ancho, size_t alto, const lp_lienzo *l)
{
    static const double xs[] = LP_PIEL_AJ_FONDO_X, ys[] = LP_PIEL_AJ_FONDO_Y;
    static const uint32_t muestras[LP_PIEL_AJ_FONDO_FILAS][LP_PIEL_AJ_FONDO_COLUMNAS] = LP_PIEL_AJ_FONDO;

    for (size_t j = 0; j < alto; j++) {
        /* El suelo, a la misma distancia de abajo que en la fuente; lo demás se estira lo que haga falta. */
        const double y = (j + 0.5) * l->alto / alto, resto = l->alto - LP_PIEL_AJ_SUELO;
        const double fuente = y > resto ? y + LP_LIENZO_ALTO - l->alto : y * (LP_LIENZO_ALTO - LP_PIEL_AJ_SUELO) / resto;
        double v;
        const size_t f = tramo(ys, LP_PIEL_AJ_FONDO_FILAS, fuente, &v);
        for (size_t i = 0; i < ancho; i++) {
            double u;
            const size_t c = tramo(xs, LP_PIEL_AJ_FONDO_COLUMNAS, (i + 0.5) * LP_LIENZO_ANCHO / ancho, &u);
            uint8_t *p = rgba + 4 * (j * ancho + i);
            for (int k = 0; k < 3; k++) {
                const int s = 16 - 8 * k;
                const double a = (muestras[f][c] >> s & 255) * (1 - u) + (muestras[f][c + 1] >> s & 255) * u;
                const double b = (muestras[f + 1][c] >> s & 255) * (1 - u) + (muestras[f + 1][c + 1] >> s & 255) * u;
                p[k] = (uint8_t)(a * (1 - v) + b * v + 0.5);
            }
            p[3] = 255;
        }
    }
}
