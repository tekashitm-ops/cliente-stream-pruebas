#include "LPMenuEscena.h"
#include "../Piel/lp_piel_inicio.h"
#include "../Piel/lp_piel_menu.h"
#include "lp_movimiento.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define DEDO 44.0          /* puntos de pantalla: lo mínimo para tocar sin fallar */
#define LISTA_ALTO 1080.0  /* el lienzo donde se midió la lista */
#define TINTA_BAJA 5.5     /* [APROX] lo que baja de la línea una «g», con la letra de los paneles */
#define LINEAS 6           /* las que caben de un párrafo */

/* Textos del estado de la red, [TXT-trad]. */
#define TXT_RED_TITULO "Uso a distancia"
#define TXT_RED_RESOLUCION "Resolución"
#define TXT_RED_RETRASO "Latencia"
#define TXT_RED_PERDIDA "Pérdida de bajada"
#define TXT_RED_NADA "-"

static const lp_dibujo WIFI[] = { LP_PIEL_MENU_DIBUJO_WIFI_PUNTO, LP_PIEL_MENU_DIBUJO_WIFI_1,
                                  LP_PIEL_MENU_DIBUJO_WIFI_2, LP_PIEL_MENU_DIBUJO_WIFI_3 };
static const lp_dibujo CARGA[] = { LP_PIEL_DIBUJO_CARGA_3, LP_PIEL_DIBUJO_CARGA_2, LP_PIEL_DIBUJO_CARGA_1 };
static const lp_dibujo BATERIA = LP_PIEL_DIBUJO_BATERIA, RAYO = LP_PIEL_DIBUJO_RAYO;
static const lp_dibujo PC_SALIR = LP_PIEL_DIBUJO_PC_SALIR, PC_SOLO = LP_PIEL_DIBUJO_PC_SOLO, EL_JUEGO = LP_PIEL_DIBUJO_JUEGO, /* nuestros */
                       PC_AVISO = LP_PIEL_DIBUJO_PC_AVISO;
static const lp_dibujo LA_NUBE = LP_PIEL_DIBUJO_PESTANA_2;
static const lp_dibujo CAJA = LP_PIEL_MENU_DIBUJO_CAJA, ENGRANAJE = LP_PIEL_MENU_DIBUJO_ENGRANAJE,
                       SOL = LP_PIEL_MENU_DIBUJO_SOL, RED = LP_PIEL_MENU_DIBUJO_RED,
                       MONITOR = LP_PIEL_MENU_DIBUJO_MONITOR, MARCA = LP_PIEL_MENU_DIBUJO_MARCA,
                       PUESTO = LP_PIEL_MENU_DIBUJO_PUESTO, FLECHA = LP_PIEL_MENU_DIBUJO_FLECHA;

static double entre(double v, double de, double a)
{
    return v > de ? (v < a ? v : a) : de; /* un NaN se queda en «de» */
}

/* Hasta dónde se puede cortar un texto UTF-8 sin partir una letra. */
static size_t letra_entera(const char *texto, size_t n)
{
    while (n > 0 && ((unsigned char)texto[n] & 0xC0) == 0x80)
        n--;
    return n;
}

void lp_me_nombrar(char destino[LP_ME_NOMBRE], const char *nombre)
{
    size_t n = nombre != NULL ? strlen(nombre) : 0;
    if (n >= LP_ME_NOMBRE)
        n = letra_entera(nombre, LP_ME_NOMBRE - 1);
    if (n > 0)
        memcpy(destino, nombre, n);
    destino[n] = '\0';
}

/* --- Poner piezas --- */

typedef struct {
    const lp_me_datos *d;
    const lp_lienzo *l;
    lp_me_escena *e;
    lp_es_medidor medir;
    void *quien;
    double puntos;
    double dx, arriba, abajo; /* cuánto se corre todo a la derecha y hacia abajo; hasta dónde llegan los botones */
} hoja;

static lp_pieza *nueva(lp_pieza *lista, size_t *n, size_t max, lp_pz_que que, double x, double y)
{
    lp_pieza *p = &lista[*n < max ? (*n)++ : max - 1];
    memset(p, 0, sizeof *p);
    p->que = que;
    p->x = x;
    p->y = y;
    p->alfa = 1;
    return p;
}

#define EN_BARRA(h) (h)->e->barra, &(h)->e->barra_n, LP_ME_BARRA
#define EN_FONDOS(h) (h)->e->fondos, &(h)->e->fondos_n, LP_ME_FONDOS
#define EN_PIEZAS(h) (h)->e->piezas, &(h)->e->piezas_n, LP_ME_PIEZAS

static lp_pieza *pastilla(lp_pieza *lista, size_t *n, size_t max, double x, double y, double ancho, double alto,
                          double radio, uint32_t color)
{
    lp_pieza *p = nueva(lista, n, max, LP_PZ_PASTILLA, x, y);
    p->ancho = ancho;
    p->alto = alto;
    p->radio = radio;
    p->color = color;
    return p;
}

/* Centrado en (x, y). */
static lp_pieza *dibujo(lp_pieza *lista, size_t *n, size_t max, const lp_dibujo *que, double x, double y)
{
    lp_pieza *p = nueva(lista, n, max, LP_PZ_DIBUJO, x - que->ancho / 2, y - que->alto / 2);
    p->dibujo = que;
    p->ancho = que->ancho;
    p->alto = que->alto;
    return p;
}

static lp_pieza *texto(lp_pieza *lista, size_t *n, size_t max, const char *que, double x, double base, double mayuscula,
                       lp_es_letra letra, int ancla, uint32_t color)
{
    lp_pieza *p = nueva(lista, n, max, LP_PZ_TEXTO, x, base);
    strncpy(p->texto, que, LP_ES_TEXTO - 1);
    p->texto[letra_entera(que, strlen(p->texto))] = '\0';
    p->mayuscula = mayuscula;
    p->letra = letra;
    p->ancla = ancla;
    p->color = color;
    return p;
}

static void toque(hoja *h, size_t indice, const char *nombre, double x, double y, double ancho, double alto)
{
    const double dedo = DEDO / h->puntos, w = fmax(ancho, dedo), t = fmax(alto, dedo);
    if (h->e->toques_n >= LP_ME_TOQUES)
        return;
    lp_me_toque *q = &h->e->toques[h->e->toques_n++];
    *q = (lp_me_toque){ .indice = indice, .nombre = nombre, .x = x - (w - ancho) / 2, .y = y - (t - alto) / 2,
                        .ancho = w, .alto = t };
    if (indice < h->d->vista.n) {
        q->puesto = h->d->vista.botones[indice].puesto;
        q->apagado = h->d->vista.botones[indice].apagado;
    }
}

static void foco(hoja *h, size_t indice, double x, double y, double ancho, double alto, double radio, bool brilla)
{
    if (h->d->foco != indice)
        return;
    h->e->foco = (lp_me_caja){ true, x, y, ancho, alto, radio };
    h->e->foco_brilla = brilla;
}

/* --- Textos que no caben --- */

static double mide(const hoja *h, const char *que, double mayuscula)
{
    return h->medir(h->quien, que, mayuscula, LP_LETRA_FINA);
}

/* Quita letras del final hasta que quepa con sus puntos suspensivos. */
static void acortar(const hoja *h, char que[LP_ES_TEXTO], double mayuscula, double ancho, bool siempre)
{
    static const char puntos[] = "…";
    size_t n = strlen(que);

    if (!siempre && mide(h, que, mayuscula) <= ancho)
        return;
    if (n > LP_ES_TEXTO - sizeof puntos)
        n = letra_entera(que, LP_ES_TEXTO - sizeof puntos);
    for (;; n = letra_entera(que, n - 1)) {
        while (n > 0 && que[n - 1] == ' ')
            n--;
        memcpy(que + n, puntos, sizeof puntos);
        if (n == 0 || mide(h, que, mayuscula) <= ancho)
            return;
    }
}

static void copiar(char destino[LP_ES_TEXTO], const char *que, size_t n)
{
    if (n >= LP_ES_TEXTO)
        n = letra_entera(que, LP_ES_TEXTO - 1);
    memcpy(destino, que, n);
    destino[n] = '\0';
}

/* Parte por los espacios. Devuelve cuántas líneas son; si no cabe en «max», la última acaba en puntos suspensivos. */
static int partir(const hoja *h, const char *que, double mayuscula, double ancho, char lineas[][LP_ES_TEXTO], int max)
{
    int n = 0;

    while (*que == ' ')
        que++;
    while (*que != '\0' && n < max) {
        size_t cabe = 0, i = 0;
        for (;;) {
            i += strcspn(que + i, " ");
            copiar(lineas[n], que, i);
            if (cabe > 0 && (i >= LP_ES_TEXTO || mide(h, lineas[n], mayuscula) > ancho))
                break;
            cabe = i;
            if (que[i] == '\0')
                break;
            i += strspn(que + i, " ");
        }
        copiar(lineas[n], que, cabe);
        que += cabe;
        while (*que == ' ')
            que++;
        acortar(h, lineas[n], mayuscula, ancho, *que != '\0' && n + 1 == max);
        n++;
    }
    return n;
}

static void corto(hoja *h, const char *que, double x, double base, double mayuscula, double ancho, uint32_t color)
{
    char cabe[LP_ES_TEXTO];
    copiar(cabe, que, strlen(que));
    acortar(h, cabe, mayuscula, ancho, false);
    texto(EN_PIEZAS(h), cabe, x, base, mayuscula, LP_LETRA_FINA, -1, color);
}

/* --- La barra de estado --- */

static void barra(hoja *h)
{
    const lp_es_datos *b = &h->d->barra;
    const double y = h->arriba;
    double x = LP_PIEL_MENU_BATERIA_X + h->dx;

    if (b->hora[0] != '\0')
        texto(EN_BARRA(h), b->hora, LP_PIEL_MENU_HORA_X + h->dx, LP_PIEL_MENU_HORA_BASE + y, LP_PIEL_MENU_BARRA_MAYUSCULA,
              LP_LETRA_FINA, -1, 0xffffff);
    if (b->porcentaje[0] != '\0') {
        const double cx = x + BATERIA.ancho / 2, cy = LP_PIEL_MENU_BATERIA_Y + BATERIA.alto / 2 + y;
        dibujo(EN_BARRA(h), &BATERIA, cx, cy);
        for (int i = 0; i < b->carga && i < 3; i++)
            dibujo(EN_BARRA(h), &CARGA[i], cx, cy);
        if (b->cargando)
            dibujo(EN_BARRA(h), &RAYO, cx, cy);
        x -= LP_PIEL_MENU_PORCENTAJE_HUECO;
        texto(EN_BARRA(h), b->porcentaje, x, LP_PIEL_MENU_PORCENTAJE_BASE + y, LP_PIEL_MENU_BARRA_MAYUSCULA, LP_LETRA_FINA, 1,
              0xffffff);
        x -= mide(h, b->porcentaje, LP_PIEL_MENU_BARRA_MAYUSCULA) + LP_PIEL_MENU_WIFI_HUECO;
    }
    for (size_t i = 0; i < sizeof WIFI / sizeof WIFI[0]; i++)
        dibujo(EN_BARRA(h), &WIFI[i], x - WIFI[i].ancho / 2, LP_PIEL_MENU_WIFI_Y + WIFI[i].alto / 2 + y)->alfa =
            b->wifi ? 1 : LP_PIEL_MENU_WIFI_APAGADO;
}

/* --- Las tarjetas --- */

static void monitor(hoja *h, const char *cifras, double x, double y)
{
    dibujo(EN_PIEZAS(h), &MONITOR, x, y);
    texto(EN_PIEZAS(h), cifras, x, y - MONITOR.alto / 2 + LP_PIEL_OPCION_CIFRAS_BASE, LP_PIEL_OPCION_CIFRAS, LP_LETRA_FINA, 0,
          LP_PIEL_OPCION_CIFRAS_COLOR);
}

static void caratula(hoja *h, double x, double y, double lado, double radio)
{
    if (h->d->caratula) {
        h->e->caratula = (lp_me_caja){ true, x - lado / 2, y - lado / 2, lado, lado, radio };
        return;
    }
    pastilla(EN_PIEZAS(h), x - lado / 2, y - lado / 2, lado, lado, radio, LP_PIEL_MENU_SIN_CARATULA);
    dibujo(EN_PIEZAS(h), &EL_JUEGO, x, y);
}

static void agrandado(hoja *h, const lp_dibujo *que, double x, double y, double veces)
{
    lp_pieza *p = dibujo(EN_PIEZAS(h), que, x, y);
    p->ancho *= veces;
    p->alto *= veces;
    p->x = x - p->ancho / 2;
    p->y = y - p->alto / 2;
}

static void icono(hoja *h, const lp_mn_boton *b, double x, double y)
{
    switch (b->suceso) {
    case LP_MN_VER_PC: /* con el aviso, el PC no se mueve: la señal sobresale por abajo y por la derecha */
        dibujo(EN_PIEZAS(h), b->aviso ? &PC_AVISO : &PC_SOLO, x, y);
        if (b->aviso) {
            h->e->piezas[h->e->piezas_n - 1].x = x - PC_SOLO.ancho / 2;
            h->e->piezas[h->e->piezas_n - 1].y = y - PC_SOLO.alto / 2;
        }
        break;
    case LP_MN_PREGUNTAR_SALIR:  dibujo(EN_PIEZAS(h), b->nombre == LP_MN_NOMBRE_WEB ? &LA_NUBE : &PC_SALIR, x, y); break;
    case LP_MN_GUARDAR:          dibujo(EN_PIEZAS(h), &EL_JUEGO, x, y); break;
    case LP_MN_PAGINA_ATRAS:     agrandado(h, &FLECHA, x, y, 2); break; /* [APROX] la de «Volver», al tamaño de los otros */
    case LP_MN_PREGUNTAR:        caratula(h, x, y, LP_PIEL_MENU_CARATULA, LP_PIEL_MENU_CARATULA_RADIO); break;
    case LP_MN_VER_RESOLUCION:   monitor(h, "1080", x, y); break; /* en la fuente siempre es este */
    case LP_MN_VER_HERRAMIENTAS: dibujo(EN_PIEZAS(h), &CAJA, x, y); break;
    case LP_MN_NADA:             dibujo(EN_PIEZAS(h), &SOL, x, y); break;
    case LP_MN_AJUSTES:          dibujo(EN_PIEZAS(h), &ENGRANAJE, x, y); break;
    case LP_MN_RED:              dibujo(EN_PIEZAS(h), &RED, x, y); break;
    default: break;
    }
}

static void brillo(hoja *h, double x, double y)
{
    const double alto = LP_PIEL_MENU_BRILLO_ALTO, lado = LP_PIEL_MENU_BRILLO_TIRADOR;
    const double lleno = LP_PIEL_MENU_BRILLO_ANCHO * entre(h->d->brillo, 0, 1);

    h->e->brillo = (lp_me_caja){ true, x, y - alto / 2, LP_PIEL_MENU_BRILLO_ANCHO, alto, 0 };
    pastilla(EN_PIEZAS(h), x, y - alto / 2, LP_PIEL_MENU_BRILLO_ANCHO, alto, alto / 2, LP_PIEL_MENU_BRILLO_VACIO);
    h->e->brillo_pieza = h->e->piezas_n;
    pastilla(EN_PIEZAS(h), x, y - alto / 2, fmax(lleno, alto), alto, alto / 2, LP_PIEL_MENU_BRILLO_LLENO);
    pastilla(EN_PIEZAS(h), x + lleno - lado / 2, y - lado / 2, lado, lado, lado / 2, LP_PIEL_MENU_BRILLO_LLENO);
}

static void interruptor(hoja *h, double x, double y, bool puesto)
{
    const double ancho = LP_PIEL_INTERRUPTOR_ANCHO, alto = LP_PIEL_INTERRUPTOR_ALTO, lado = LP_PIEL_INTERRUPTOR_TIRADOR;
    const double borde = (alto - lado) / 2, bola = puesto ? x + ancho - borde - lado : x + borde;

    h->e->interruptor = h->e->piezas_n;
    lp_pieza *riel = pastilla(EN_PIEZAS(h), x, y - alto / 2, ancho, alto, alto / 2,
                              puesto ? LP_PIEL_INTERRUPTOR_PUESTO : LP_PIEL_INTERRUPTOR_COLOR);
    riel->cambia = true; /* apagado también, de un gris al mismo: así al encenderlo solo cambian los tonos */
    riel->hacia = puesto ? LP_PIEL_INTERRUPTOR_PUESTO_HACIA : LP_PIEL_INTERRUPTOR_COLOR;
    pastilla(EN_PIEZAS(h), bola, y - lado / 2, lado, lado, lado / 2,
             puesto ? LP_PIEL_INTERRUPTOR_BOLA_PUESTA : LP_PIEL_INTERRUPTOR_BOLA);
    if (puesto)
        dibujo(EN_PIEZAS(h), &PUESTO, bola + lado / 2, y);
}

static void tarjeta(hoja *h, size_t i, double y)
{
    const lp_mn_boton *b = &h->d->vista.botones[i];
    const double x = LP_PIEL_MENU_TARJETA_X + h->dx, ancho = LP_PIEL_MENU_TARJETA_ANCHO, alto = LP_PIEL_MENU_TARJETA_ALTO;
    const double tx = x + LP_PIEL_MENU_TEXTO, medio = y + alto / 2;
    const char *uno = b->titulo, *dos = b->detalle;
    double cabe = LP_PIEL_MENU_BRILLO_ANCHO;

    if ((b->nombre == LP_MN_NOMBRE_PC || b->nombre == LP_MN_NOMBRE_WEB) && h->d->pc[0] != '\0') {
        uno = h->d->pc;
        dos = b->detalle != NULL ? b->detalle : b->titulo;
    } else if (b->nombre == LP_MN_NOMBRE_JUEGO && h->d->juego[0] != '\0') {
        dos = h->d->juego;
    }
    pastilla(EN_FONDOS(h), x, y, ancho, alto, LP_PIEL_MENU_TARJETA_RADIO, 0xffffff)->alfa = LP_PIEL_MENU_TARJETA_ALFA;
    icono(h, b, x + LP_PIEL_MENU_ICONO, medio);
    if (b->tipo == LP_MN_BARRA) {
        brillo(h, tx, medio);
    } else {
        if (b->tipo == LP_MN_INTERRUPTOR) {
            interruptor(h, x + LP_PIEL_INTERRUPTOR_X, medio, b->puesto);
            cabe = LP_PIEL_INTERRUPTOR_X - LP_PIEL_MENU_TEXTO - LP_PIEL_MENU_MARGEN;
        }
        corto(h, uno, tx, y + (dos != NULL ? LP_PIEL_MENU_TEXTO_BASE_1 : LP_PIEL_MENU_TEXTO_BASE), LP_PIEL_MENU_MAYUSCULA, cabe,
              0xffffff);
        if (dos != NULL)
            corto(h, dos, tx, y + LP_PIEL_MENU_TEXTO_BASE_2, LP_PIEL_MENU_MENOR, cabe, LP_PIEL_MENU_GRIS);
    }
    foco(h, i, x, y, ancho, alto, LP_PIEL_MENU_TARJETA_RADIO, true);
    toque(h, i, b->titulo, x, y, ancho, alto);
}

static void lista(hoja *h)
{
    const lp_mn_vista *v = &h->d->vista;
    const double seguro = h->l->seguro.y + h->l->seguro.alto;
    double y = LP_PIEL_MENU_TARJETA_Y - LP_PIEL_MENU_SUBE + h->arriba;

    for (size_t i = 0; i < v->n; i++) {
        const lp_mn_boton *b = &v->botones[i];
        if (i > 0)
            y += b->seccion != NULL ? LP_PIEL_MENU_PASO_SECCION : LP_PIEL_MENU_PASO;
        if (b->seccion != NULL)
            texto(EN_PIEZAS(h), b->seccion, LP_PIEL_MENU_SECCION_X + h->dx, y + LP_PIEL_MENU_SECCION_BASE,
                  LP_PIEL_MENU_MAYUSCULA, LP_LETRA_FINA, -1, 0xffffff);
        tarjeta(h, i, y);
    }
    /* lp_lista_destino cuenta con la lista donde la captura y con 1080 de alto: aquí el centro de lo que se ve está
     * más arriba lo que la lista ha subido y la mitad de lo que falta de lienzo. Todo se corre lo mismo. */
    const double k = LP_PIEL_MENU_SUBE - h->arriba + (LISTA_ALTO - h->l->alto) / 2;
    const double fondo = y + LP_PIEL_MENU_TARJETA_ALTO;
    h->e->tope = lp_lista_destino(INFINITY, fondo + k, seguro + k);
    h->e->sube = h->e->foco.hay ? lp_lista_destino(h->e->foco.y + h->e->foco.alto / 2 + k, fondo + k, seguro + k) : 0;
}

/* --- Los paneles --- */

static void cabecera(hoja *h)
{
    const double x = LP_PIEL_PANEL_VOLVER_X + h->dx, y = LP_PIEL_PANEL_VOLVER_Y + h->arriba, lado = LP_PIEL_PANEL_VOLVER_LADO;
    const double tx = LP_PIEL_PANEL_TITULO_X + h->dx;

    pastilla(EN_FONDOS(h), x - lado / 2, y - lado / 2, lado, lado, lado / 2, 0xffffff)->alfa = LP_PIEL_MENU_TARJETA_ALFA;
    dibujo(EN_PIEZAS(h), &FLECHA, x, LP_PIEL_PANEL_FLECHA_Y + h->arriba);
    corto(h, h->d->vista.titulo, tx, LP_PIEL_PANEL_TITULO_BASE + h->arriba, LP_PIEL_PANEL_TITULO_MAYUSCULA,
          LP_PIEL_MENU_TARJETA_X + LP_PIEL_MENU_TARJETA_ANCHO + h->dx - tx, 0xffffff);
    toque(h, LP_ME_VOLVER, lp_texto(LP_T_VOLVER), x - lado / 2, y - lado / 2, lado, lado);
}

/* Los botones de abajo, del último al primero. Devuelve dónde empieza el de más arriba. */
static double botones(hoja *h, size_t primero)
{
    const lp_mn_vista *v = &h->d->vista;
    const double x = LP_PIEL_MENU_TARJETA_X + h->dx, ancho = LP_PIEL_MENU_TARJETA_ANCHO, alto = LP_PIEL_PANEL_BOTON_ALTO;
    double y = h->abajo + LP_PIEL_PANEL_BOTON_HUECO;

    for (size_t i = v->n; i-- > primero;) {
        const lp_mn_boton *b = &v->botones[i];
        const bool claro = i == primero && !b->apagado;
        y -= LP_PIEL_PANEL_BOTON_HUECO + alto;
        lp_pieza *p = pastilla(EN_FONDOS(h), x, y, ancho, alto, alto / 2, claro ? LP_PIEL_PANEL_BOTON_COLOR : 0xffffff);
        if (!claro)
            p->alfa = LP_PIEL_PANEL_SEGUNDO_ALFA;
        texto(EN_PIEZAS(h), b->titulo, x + ancho / 2, y + LP_PIEL_PANEL_BOTON_BASE, LP_PIEL_PANEL_BOTON_MAYUSCULA,
              LP_LETRA_GRUESA, 0,
              claro ? LP_PIEL_PANEL_BOTON_LETRA : b->apagado ? LP_PIEL_PANEL_APAGADO_LETRA : LP_PIEL_PANEL_SEGUNDO_LETRA);
        foco(h, i, x, y, ancho, alto, alto / 2, false);
        toque(h, i, b->titulo, x, y, ancho, alto);
    }
    return y;
}

static void parrafo(hoja *h, char lineas[][LP_ES_TEXTO], int n, double base, double salto, bool centrado)
{
    const double x = centrado ? LP_PIEL_MENU_TARJETA_X + LP_PIEL_MENU_TARJETA_ANCHO / 2 : LP_PIEL_PANEL_TEXTO_X;
    for (int i = 0; i < n; i++)
        texto(EN_PIEZAS(h), lineas[i], x + h->dx, base + i * salto, LP_PIEL_MENU_MAYUSCULA, LP_LETRA_FINA, centrado ? 0 : -1,
              0xffffff);
}

/* Lo que pregunta el panel, con su nombre si se sabe. Devuelve cuántas líneas son. */
static int pregunta(const hoja *h, char lineas[LINEAS][LP_ES_TEXTO])
{
    const lp_mn_vista *v = &h->d->vista;
    const char *nombre = v->pregunta == LP_MN_NOMBRE_JUEGO ? h->d->juego : h->d->pc;
    const char *que = v->mensaje != NULL ? v->mensaje : "";
    char entera[LP_MN_LARGO_PREGUNTA];
    if (lp_mn_pregunta(v->pregunta, nombre, entera, sizeof entera))
        que = entera;
    return partir(h, que, LP_PIEL_MENU_MAYUSCULA, LP_PIEL_MENU_TARJETA_ANCHO, lineas, LINEAS);
}

/* Si el botón sube, los huecos de encima encogen todos lo mismo. «naturales»: lo que suman donde se midieron. */
static double apretar(double naturales, double hay)
{
    return entre(hay / naturales, 0, 1);
}

static void cerrar(hoja *h)
{
    char lineas[LINEAS][LP_ES_TEXTO];
    const double tope = botones(h, 0) - h->arriba, lado = LP_PIEL_CERRAR_CARATULA;
    const int n = pregunta(h, lineas);
    const double cabeza = LP_PIEL_PANEL_VOLVER_Y + LP_PIEL_PANEL_VOLVER_LADO / 2;
    const double alto = LP_PIEL_MENU_MAYUSCULA + TINTA_BAJA + (n > 0 ? n - 1 : 0) * LP_PIEL_CERRAR_LINEA;
    const double g1 = LP_PIEL_CERRAR_CARATULA_Y - cabeza;
    const double g2 = LP_PIEL_CERRAR_BASE - LP_PIEL_MENU_MAYUSCULA - LP_PIEL_CERRAR_CARATULA_Y - lado;
    /* Lo que queda hasta el botón: con dos líneas, lo medido. */
    const double g3 = LP_PIEL_PANEL_BOTON_ABAJO - 2 * LP_PIEL_PANEL_BOTON_ALTO - LP_PIEL_PANEL_BOTON_HUECO
                      - LP_PIEL_CERRAR_BASE - TINTA_BAJA - LP_PIEL_CERRAR_LINEA;
    const double f = apretar(g1 + g2 + g3, tope - cabeza - lado - alto);
    const double y = cabeza + f * g1;

    caratula(h, LP_PIEL_CERRAR_CARATULA_X + h->dx, y + lado / 2 + h->arriba, lado, LP_PIEL_CERRAR_CARATULA_RADIO);
    parrafo(h, lineas, n, y + lado + f * g2 + LP_PIEL_MENU_MAYUSCULA + h->arriba, LP_PIEL_CERRAR_LINEA,
            false);
}

/* «Desconectar» y «Olvidar este PC». El icono de la tarjeta, en grande, y la frase centrada. Si el botón sube, se encogen los huecos, como en «cerrar». */
static void desconectar(hoja *h)
{
    char lineas[LINEAS][LP_ES_TEXTO];
    const lp_dibujo *cual = h->d->vista.botones[0].suceso == LP_MN_OLVIDAR ? &PC_SOLO
                            : h->d->vista.pregunta == LP_MN_NOMBRE_WEB ? &LA_NUBE : &PC_SALIR;
    const lp_dibujo *mide = cual == &PC_SOLO ? &PC_SALIR : cual; /* el PC solo, con el alto del otro */
    const double lado = mide->alto * LP_PIEL_DESCONECTAR_ICONO / mide->ancho;
    const double tope = botones(h, 0) - h->arriba;
    const int n = pregunta(h, lineas);
    const double cabeza = LP_PIEL_PANEL_VOLVER_Y + LP_PIEL_PANEL_VOLVER_LADO / 2;
    const double alto = LP_PIEL_MENU_MAYUSCULA + TINTA_BAJA + (n > 0 ? n - 1 : 0) * LP_PIEL_CERRAR_LINEA;
    const double g1 = LP_PIEL_DESCONECTAR_ICONO_Y - lado / 2 - cabeza;
    const double g2 = LP_PIEL_DESCONECTAR_BASE - LP_PIEL_MENU_MAYUSCULA - LP_PIEL_DESCONECTAR_ICONO_Y - lado / 2;
    /* Lo que queda hasta el botón, con una línea. */
    const double g3 = LP_PIEL_PANEL_BOTON_ABAJO - 2 * LP_PIEL_PANEL_BOTON_ALTO - LP_PIEL_PANEL_BOTON_HUECO
                      - LP_PIEL_DESCONECTAR_BASE - TINTA_BAJA;
    const double f = apretar(g1 + g2 + g3, tope - cabeza - lado - alto);
    const double y = cabeza + f * g1 + h->arriba;

    lp_pieza *p = dibujo(EN_PIEZAS(h), cual, 0, 0);
    p->ancho = cual->ancho * lado / cual->alto;
    p->alto = lado;
    p->x = LP_PIEL_MENU_TARJETA_X + LP_PIEL_MENU_TARJETA_ANCHO / 2 + h->dx - p->ancho / 2;
    p->y = y;
    parrafo(h, lineas, n, y + lado + f * g2 + LP_PIEL_MENU_MAYUSCULA, LP_PIEL_CERRAR_LINEA, true);
}

static double opcion(hoja *h, size_t i, double y)
{
    const lp_mn_boton *b = &h->d->vista.botones[i];
    char lineas[2][LP_ES_TEXTO];
    const int n = b->detalle != NULL
        ? partir(h, b->detalle, LP_PIEL_MENU_MENOR, LP_PIEL_OPCION_NOTA_ANCHO, lineas, 2) : 0;
    const double x = LP_PIEL_MENU_TARJETA_X + h->dx, ancho = LP_PIEL_MENU_TARJETA_ANCHO;
    const double alto = n > 1 ? LP_PIEL_OPCION_ALTO : LP_PIEL_MENU_TARJETA_ALTO, medio = y + alto / 2;
    const double tx = x + LP_PIEL_OPCION_TEXTO;

    monitor(h, "1080", x + LP_PIEL_OPCION_ICONO, medio);
    corto(h, b->titulo, tx, y + (n > 0 ? LP_PIEL_MENU_TEXTO_BASE_1 : LP_PIEL_MENU_TEXTO_BASE), LP_PIEL_MENU_MAYUSCULA,
          LP_PIEL_OPCION_NOTA_ANCHO, 0xffffff);
    for (int k = 0; k < n; k++)
        texto(EN_PIEZAS(h), lineas[k], tx, y + LP_PIEL_MENU_TEXTO_BASE_2 + k * LP_PIEL_OPCION_NOTA_LINEA, LP_PIEL_MENU_MENOR,
              LP_LETRA_FINA, -1, 0xffffff);
    if (b->puesto)
        dibujo(EN_PIEZAS(h), &MARCA, x + LP_PIEL_OPCION_MARCA, medio);
    foco(h, i, x, y, ancho, alto, LP_PIEL_MENU_TARJETA_RADIO, true);
    toque(h, i, b->titulo, x, y, ancho, alto);
    return y + alto;
}

static void resolucion(hoja *h)
{
    const lp_mn_vista *v = &h->d->vista;
    char una[2][LP_ES_TEXTO], otra[2][LP_ES_TEXTO];
    const double grande = LP_PIEL_MENU_MAYUSCULA, ancho = LP_PIEL_MENU_TARJETA_ANCHO, linea = LP_PIEL_NOTAS_LINEA;
    double y = LP_PIEL_PANEL_FILA_Y + h->arriba;
    size_t filas = 0;

    for (; filas < v->n && v->botones[filas].tipo == LP_MN_OPCION; filas++)
        y = opcion(h, filas, y) + LP_PIEL_OPCION_HUECO;
    y -= LP_PIEL_OPCION_HUECO;

    const double tope = botones(h, filas);
    const int n1 = v->mensaje != NULL ? partir(h, v->mensaje, grande, ancho, una, 2) : 0;
    const int n2 = v->mensaje2 != NULL ? partir(h, v->mensaje2, grande, ancho, otra, 2) : 0;
    const double texto1 = grande + TINTA_BAJA + (n1 > 1 ? linea : 0), texto2 = grande + TINTA_BAJA + (n2 > 1 ? linea : 0);
    const double g1 = LP_PIEL_NOTAS_BASE + h->arriba - grande - y, g2 = LP_PIEL_NOTAS_SALTO - grande - TINTA_BAJA;
    const double g3 = LP_PIEL_PANEL_BOTON_ABAJO - LP_PIEL_PANEL_BOTON_ALTO - LP_PIEL_NOTAS_BASE - LP_PIEL_NOTAS_SALTO
                      - 2 * linea - TINTA_BAJA; /* con dos líneas cada una */
    const double f = apretar(g1 + g2 + g3, tope - y - texto1 - texto2);

    y += f * g1 + grande;
    parrafo(h, una, n1, y, linea, false);
    parrafo(h, otra, n2, y + texto1 + f * g2, linea, false);
}

static void herramientas(hoja *h)
{
    for (size_t i = 0; i < h->d->vista.n; i++)
        tarjeta(h, i, LP_PIEL_PANEL_FILA_Y + i * LP_PIEL_MENU_PASO + h->arriba);
}

void lp_me_componer(const lp_me_datos *d, const lp_lienzo *l, double puntos, lp_es_medidor medir, void *quien,
                    lp_me_escena *e)
{
    static const uint32_t colores[3] = LP_PIEL_MENU_PANEL_COLORES;
    const lp_mn_vista *v = &d->vista;
    hoja h = { .d = d, .l = l, .e = e, .medir = medir, .quien = quien, .puntos = puntos };

    /* Nada se estira: todo se corre hasta la zona segura, y lo que crece es el fondo del panel. */
    h.dx = fmin(l->seguro.x + l->seguro.ancho, l->ancho - LP_PIEL_MENU_MARGEN)
           - (LP_PIEL_MENU_TARJETA_X + LP_PIEL_MENU_TARJETA_ANCHO);
    h.arriba = fmax(0, l->seguro.y - LP_PIEL_MENU_WIFI_Y);
    h.abajo = fmin(l->alto - (LP_LIENZO_ALTO - LP_PIEL_PANEL_BOTON_ABAJO), l->seguro.y + l->seguro.alto);

    memset(e, 0, sizeof *e);
    e->interruptor = LP_ME_SIN;
    e->panel_x = LP_PIEL_MENU_PANEL_X + h.dx;
    e->panel_ancho = l->ancho - e->panel_x;
    memcpy(e->panel_colores, colores, sizeof colores);
    e->panel_alfa = LP_PIEL_MENU_PANEL_ALFA;
    barra(&h);
    if (v->n == 0)
        return;
    if (v->titulo == NULL) {
        lista(&h);
        return;
    }
    cabecera(&h);
    if (v->botones[0].tipo == LP_MN_OPCION)
        resolucion(&h);
    else if (v->pregunta == LP_MN_NOMBRE_PC || v->pregunta == LP_MN_NOMBRE_WEB || v->botones[0].suceso == LP_MN_OLVIDAR)
        desconectar(&h);
    else if (v->botones[0].tipo == LP_MN_PASTILLA)
        cerrar(&h);
    else
        herramientas(&h);
}

static bool iguales(const lp_pieza *a, size_t na, const lp_pieza *b, size_t nb)
{
    if (na != nb)
        return false;
    for (size_t i = 0; i < na; i++)
        if (!lp_pieza_igual(&a[i], &b[i]))
            return false;
    return true;
}

bool lp_me_igual(const lp_me_escena *a, const lp_me_escena *b)
{
    const lp_me_caja *p = &a->caratula, *q = &b->caratula;
    return iguales(a->fondos, a->fondos_n, b->fondos, b->fondos_n) &&
           iguales(a->piezas, a->piezas_n, b->piezas, b->piezas_n) &&
           p->hay == q->hay && p->x == q->x && p->y == q->y && p->ancho == q->ancho && p->radio == q->radio;
}

bool lp_me_barra_igual(const lp_me_escena *a, const lp_me_escena *b)
{
    return iguales(a->barra, a->barra_n, b->barra, b->barra_n);
}

/* --- El interruptor --- */

bool lp_me_interruptor_cambia(const lp_me_escena *a, const lp_me_escena *b)
{
    return a->interruptor != LP_ME_SIN && a->interruptor == b->interruptor && a->piezas_n != b->piezas_n &&
           a->piezas[a->interruptor].y == b->piezas[b->interruptor].y;
}

static uint32_t tinte(uint32_t a, uint32_t b, double u)
{
    uint32_t color = 0;
    for (int i = 16; i >= 0; i -= 8) {
        const double de = (a >> i) & 0xff, para = (b >> i) & 0xff;
        color |= (uint32_t)lround(de + (para - de) * u) << i;
    }
    return color;
}

lp_me_interruptor lp_me_interruptor_en(const lp_me_escena *a, const lp_me_escena *b, double ms)
{
    const lp_interruptor_mov mov = lp_interruptor_mueve(ms);
    const lp_pieza *de = &a->piezas[a->interruptor], *para = &b->piezas[b->interruptor];
    return (lp_me_interruptor){
        .bola = (de[1].x - para[1].x) * mov.falta,
        .fondo_color = tinte(de[0].color, para[0].color, mov.color),
        .fondo_hacia = tinte(de[0].hacia, para[0].hacia, mov.color),
        .bola_color = tinte(de[1].color, para[1].color, mov.color),
        .senal = b->piezas_n > a->piezas_n ? mov.color : 1 - mov.color, /* encendido lleva una pieza más: la señal */
        .fin = mov.fin,
    };
}

/* --- El brillo --- */

double lp_me_brillo_en(const lp_me_escena *e, double x)
{
    return e->brillo.hay ? entre((x - e->brillo.x) / e->brillo.ancho, 0, 1) : 0;
}

bool lp_me_en_el_brillo(const lp_me_escena *e, double sube, double x, double y)
{
    const double izquierda = e->brillo.x - LP_PIEL_MENU_TEXTO;
    return e->brillo.hay && x >= izquierda && x <= izquierda + LP_PIEL_MENU_TARJETA_ANCHO &&
           fabs(y + sube - e->brillo.y - e->brillo.alto / 2) <= LP_PIEL_MENU_TARJETA_ALTO / 2;
}

double lp_me_brillo_paso(double ms)
{
    return entre(ms / LP_PIEL_MENU_BRILLO_TARDA, 0, 1);
}

/* --- El estado de la red --- */

void lp_me_red_componer(const lp_me_red_datos *d, const lp_lienzo *l, lp_es_medidor medir, void *quien, lp_me_red *e)
{
    char resolucion[16], retraso[16] = TXT_RED_NADA, perdida[16] = TXT_RED_NADA;
    const char *const filas[][2] = { { TXT_RED_RESOLUCION, resolucion }, { TXT_RED_RETRASO, retraso },
                                     { TXT_RED_PERDIDA, perdida } };
    const int n = sizeof filas / sizeof filas[0];
    const double x = fmax(LP_PIEL_RED_X, l->seguro.x), dx = x - LP_PIEL_RED_X, letra = LP_PIEL_MENU_MENOR;
    double ancho = 0;

    memset(e, 0, sizeof *e);
    snprintf(resolucion, sizeof resolucion, "%dp", d->alto);
    if (d->retraso >= 0)
        snprintf(retraso, sizeof retraso, "%d ms", d->retraso);
    if (d->perdida >= 0) {
        const int decimas = (int)(entre(d->perdida, 0, 100) * 10 + 0.5);
        snprintf(perdida, sizeof perdida, "%d,%d %%", decimas / 10, decimas % 10);
    }
    for (int i = 0; i < n; i++)
        ancho = fmax(ancho, medir(quien, filas[i][1], letra, LP_LETRA_FINA));
    ancho += LP_PIEL_RED_VALOR_X - LP_PIEL_RED_X + LP_PIEL_RED_MARGEN;
    pastilla(e->piezas, &e->n, LP_ME_RED, x, LP_PIEL_RED_Y, ancho, LP_PIEL_RED_ALTO - (LP_PIEL_RED_FILAS - n) * LP_PIEL_RED_PASO,
             0, LP_PIEL_RED_COLOR)->alfa = LP_PIEL_RED_ALFA;
    texto(e->piezas, &e->n, LP_ME_RED, TXT_RED_TITULO, x + ancho / 2, LP_PIEL_RED_TITULO_BASE, letra, LP_LETRA_FINA, 0, 0xffffff);
    for (int i = 0; i < n; i++) {
        const double base = LP_PIEL_RED_BASE + i * LP_PIEL_RED_PASO;
        texto(e->piezas, &e->n, LP_ME_RED, filas[i][0], LP_PIEL_RED_NOMBRE_X + dx, base, letra, LP_LETRA_FINA, -1,
              LP_PIEL_RED_GRIS);
        texto(e->piezas, &e->n, LP_ME_RED, filas[i][1], LP_PIEL_RED_VALOR_X + dx, base, letra, LP_LETRA_FINA, -1, 0xffffff);
    }
}

/* --- Lo que se mueve --- */

double lp_me_borde(const lp_me_escena *e, double borde)
{
    /* Los dos extremos, los de lp_movimiento. */
    const double fuera = lp_menu_entra(0).borde, dentro = lp_menu_entra(INFINITY).borde;
    return e->panel_x + e->panel_ancho * (borde - dentro) / (fuera - dentro);
}

double lp_me_desde(const lp_me_escena *e, bool entrando, double x)
{
    double de = 0, a = 1000; /* de sobra para los dos */
    if (!entrando && x <= e->panel_x)
        return 0; /* entero dentro: se empieza por apagar el contenido */
    if (entrando && x >= e->panel_x + e->panel_ancho)
        return 0;
    for (int i = 0; i < 40; i++) {
        const double ms = (de + a) / 2;
        const double ahi = lp_me_borde(e, (entrando ? lp_menu_entra(ms) : lp_menu_sale(ms)).borde);
        if (entrando ? ahi > x : ahi < x)
            de = ms;
        else
            a = ms;
    }
    return a;
}

void lp_me_fundido(const lp_me_escena *e, const lp_lienzo *l, double sube, double sitios[LP_ME_FUNDIDO],
                   double alfas[LP_ME_FUNDIDO])
{
    static const double arriba[2] = LP_PIEL_MENU_FUNDIDO_ARRIBA;
    sitios[0] = arriba[0];
    sitios[1] = arriba[1];
    sitios[2] = l->alto - LP_PIEL_MENU_FUNDIDO_ABAJO;
    sitios[3] = l->alto;
    /* [APROX] Quieta en el principio, el título de sección está dentro del fundido y se ve entero: entra al subir. */
    alfas[0] = 1 - entre(sube / (arriba[1] - arriba[0]), 0, 1);
    alfas[1] = alfas[2] = 1;
    alfas[3] = e->tope > 0 ? 0 : 1;
}

lp_me_destello lp_me_destello_piel(void)
{
    static const double sitios[LP_ME_DESTELLO] = LP_PIEL_MENU_DESTELLO_SITIOS, luces[LP_ME_DESTELLO] = LP_PIEL_MENU_DESTELLO_LUCES;
    lp_me_destello d = { .color = LP_PIEL_MENU_DESTELLO_COLOR, .radio = LP_PIEL_MENU_DESTELLO_RADIO };
    for (int i = 0; i < LP_ME_DESTELLO; i++) {
        d.sitios[i] = sitios[i];
        d.alfas[i] = luces[i] * LP_PIEL_MENU_DESTELLO_ALFA;
    }
    return d;
}

lp_me_luz lp_me_luz_piel(void)
{
    return (lp_me_luz){ LP_PIEL_MENU_LUZ_COLOR, LP_PIEL_MENU_LUZ_ALFA };
}

double lp_me_foco_velo(void)
{
    return LP_PIEL_MENU_TARJETA_FOCO;
}

/* --- El anillo --- */

lp_me_caja lp_me_anillo(const lp_me_caja *f)
{
    const double s = LP_PIEL_MENU_ANILLO_GROSOR + LP_PIEL_MENU_ANILLO_HUECO;
    return (lp_me_caja){ f->hay, f->x - s, f->y - s, f->ancho + 2 * s, f->alto + 2 * s, f->radio + s };
}

/* Lo que falta para llegar al borde de un rectángulo redondeado centrado en el origen; dentro, negativo. */
static double fuera_de(double x, double y, double ancho, double alto, double radio)
{
    const double qx = fabs(x) - ancho / 2 + radio, qy = fabs(y) - alto / 2 + radio;
    return hypot(fmax(qx, 0), fmax(qy, 0)) + fmin(fmax(qx, qy), 0) - radio;
}

/* Las muestras van del 10 al 90 % del ancho; de ahí a las esquinas sigue la última. */
static void tono(const uint32_t *muestras, int n, double t, double rgb[3])
{
    const double u = entre((t - 0.1) / 0.8, 0, 1) * (n - 1);
    const int i = u < n - 1 ? (int)u : n - 2;
    for (int c = 0; c < 3; c++) {
        const double a = (muestras[i] >> (16 - 8 * c)) & 255, b = (muestras[i + 1] >> (16 - 8 * c)) & 255;
        rgb[c] = a + (b - a) * (u - i);
    }
}

void lp_me_anillo_pintar(uint8_t *rgba, size_t ancho, size_t alto, const lp_me_caja *a, double escala)
{
    static const uint32_t arriba[] = LP_PIEL_MENU_ANILLO_ARRIBA, abajo[] = LP_PIEL_MENU_ANILLO_ABAJO;
    const int n = sizeof arriba / sizeof arriba[0];
    _Static_assert(sizeof arriba == sizeof abajo, "las mismas muestras arriba que abajo");
    const double g = LP_PIEL_MENU_ANILLO_GROSOR;

    for (size_t j = 0; j < alto; j++) {
        const double y = (j + 0.5) / escala, v = entre(y / a->alto, 0, 1);
        for (size_t i = 0; i < ancho; i++) {
            const double x = (i + 0.5) / escala, cx = x - a->ancho / 2, cy = y - a->alto / 2;
            const double por_fuera = entre(0.5 - escala * fuera_de(cx, cy, a->ancho, a->alto, a->radio), 0, 1);
            const double por_dentro =
                entre(0.5 - escala * fuera_de(cx, cy, a->ancho - 2 * g, a->alto - 2 * g, a->radio - g), 0, 1);
            const double alfa = por_fuera - por_dentro;
            uint8_t *p = rgba + 4 * (j * ancho + i);
            if (!(alfa > 0)) {
                memset(p, 0, 4);
                continue;
            }
            double t1[3], t2[3]; /* por los lados, de lo de arriba a lo de abajo [APROX] */
            tono(arriba, n, x / a->ancho, t1);
            tono(abajo, n, x / a->ancho, t2);
            for (int c = 0; c < 3; c++)
                p[c] = (uint8_t)((t1[c] + (t2[c] - t1[c]) * v) * alfa + 0.5);
            p[3] = (uint8_t)(255 * alfa + 0.5);
        }
    }
}
