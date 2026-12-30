#include "LPEscena.h"
#include "../Piel/lp_piel_estrellas.h"
#include "../Piel/lp_piel_inicio.h"

#include <math.h>
#include <string.h>

#define DEDO 44.0 /* puntos de pantalla: lo mínimo para tocar sin fallar */
#define AIRE 6.0  /* [APROX] entre el orbe y el anillo de foco de los botones, como poco */

static const lp_dibujo PESTANA[LP_ES_PESTANAS] = {
    LP_PIEL_DIBUJO_PESTANA_1, LP_PIEL_DIBUJO_PESTANA_2, LP_PIEL_DIBUJO_PESTANA_3 };
static const lp_dibujo WIFI[] = {
    LP_PIEL_DIBUJO_WIFI_PUNTO, LP_PIEL_DIBUJO_WIFI_1, LP_PIEL_DIBUJO_WIFI_2, LP_PIEL_DIBUJO_WIFI_3 };
static const lp_dibujo CARGA[] = { LP_PIEL_DIBUJO_CARGA_3, LP_PIEL_DIBUJO_CARGA_2, LP_PIEL_DIBUJO_CARGA_1 };
static const lp_dibujo BATERIA = LP_PIEL_DIBUJO_BATERIA, RAYO = LP_PIEL_DIBUJO_RAYO,
                       CANCELAR = LP_PIEL_DIBUJO_CANCELAR, SIN_CARATULA = LP_PIEL_DIBUJO_JUEGO;

static double mayor(double a, double b)
{
    return a > b ? a : b;
}

lp_es_modo lp_es_modo_de(int pestana, lp_cn_fase fase)
{
    if (lp_cn_en_curso(fase))
        return LP_ES_EN_CURSO; /* también si el juego se ha tocado en otra pestaña */
    return pestana != 0 ? LP_ES_LISTA : LP_ES_BOTONES;
}

int lp_es_barras(double nivel)
{
    if (!(nivel > 0))
        return 0;
    return nivel > 2.0 / 3 ? 3 : nivel > 1.0 / 3 ? 2 : 1;
}

/* Hasta dónde se puede cortar un texto UTF-8 sin partir una letra. */
static size_t letra_entera(const char *texto, size_t n)
{
    while (n > 0 && ((unsigned char)texto[n] & 0xC0) == 0x80)
        n--;
    return n;
}

static void acortar(char que[LP_ES_TEXTO], lp_es_medidor medir, void *quien)
{
    static const char puntos[] = "…";
    size_t n = strlen(que);

    if (medir(quien, que, LP_PIEL_TITULO_MAYUSCULA, LP_LETRA_FINA) <= LP_PIEL_LANZA_ANCHO)
        return;
    if (n > LP_ES_TEXTO - sizeof puntos)
        n = letra_entera(que, LP_ES_TEXTO - sizeof puntos);
    do {
        n = letra_entera(que, n - 1);
        while (n > 0 && que[n - 1] == ' ')
            n--;
        memcpy(que + n, puntos, sizeof puntos);
    } while (n > 0 && medir(quien, que, LP_PIEL_TITULO_MAYUSCULA, LP_LETRA_FINA) > LP_PIEL_LANZA_ANCHO);
}

static const LPClave NOMBRES[LP_ES_PESTANAS] = { LP_T_PESTANA_CONECTAR, LP_T_PESTANA_JUEGOS, LP_T_PESTANA_BUSCAR };

void lp_es_medir(lp_es_datos *d, lp_es_medidor medir, void *quien)
{
    for (size_t i = 0; i < d->vista.n; i++)
        d->ancho_boton[i] = medir(quien, d->vista.botones[i].titulo, LP_PIEL_BOTON_MAYUSCULA, LP_LETRA_GRUESA);
    d->ancho_hora = medir(quien, d->hora, LP_PIEL_BARRA_MAYUSCULA, LP_LETRA_FINA);
    d->ancho_porcentaje = medir(quien, d->porcentaje, LP_PIEL_BARRA_MAYUSCULA, LP_LETRA_FINA);
    if (d->foco_pestana > 0)
        d->ancho_pestana = medir(quien, lp_texto(NOMBRES[d->foco_pestana - 1]), LP_PIEL_PESTANA_NOMBRE_MAYUSCULA, LP_LETRA_FINA);
    if (d->juego[0] != '\0')
        acortar(d->juego, medir, quien);
}

void lp_es_juego(lp_es_datos *d, const char *nombre, uint32_t caratula, bool breve)
{
    size_t n = nombre != NULL ? strlen(nombre) : 0;

    if (n >= LP_ES_TEXTO)
        n = letra_entera(nombre, LP_ES_TEXTO - 1);
    if (n > 0)
        memcpy(d->juego, nombre, n);
    d->juego[n] = '\0';
    d->caratula = caratula;
    d->breve = breve;
}

/* --- El lienzo --- */

bool lp_es_lienzo(double ancho, double alto, lp_margenes margenes, lp_lienzo *l)
{
    if (!lp_lienzo_calcular(ancho, alto, margenes, LP_LIENZO_LLENAR, l))
        return false;
    /* La misma parte de la superficie que en la fuente. */
    const double igual = sqrt(l->ancho * l->alto / (LP_LIENZO_ANCHO * LP_LIENZO_ALTO));
    /* Del centro del orbe al fondo de la zona segura tienen que caber su radio y la fila de botones. */
    const double fila = LP_PIEL_BORDE_ABAJO - (LP_PIEL_BOTON_CENTRO_Y - LP_PIEL_BOTON_ALTO / 2 - LP_PIEL_FOCO_SEPARA);
    const double medio = l->seguro.y + l->seguro.alto / 2, bajo = LP_LIENZO_ALTO - LP_PIEL_BORDE_ABAJO;
    const double cabe = fmin(l->seguro.alto / 2 / (LP_PIEL_ORBE_RADIO + AIRE + fila),
                             (l->alto - medio) / (LP_PIEL_ORBE_RADIO + AIRE + fila + bajo));
    const double factor = fmin(igual, cabe);
    if (l->ancho > LP_LIENZO_ANCHO && factor > 1)
        lp_lienzo_agrandar(l, factor);
    return true;
}

void lp_es_centro(const lp_lienzo *l, double *x, double *y)
{
    *x = LP_PIEL_ORBE_X + (l->ancho - LP_LIENZO_ANCHO) / 2;
    *y = LP_PIEL_ORBE_Y - LP_LIENZO_ALTO / 2 + l->alto / 2;
}

/* --- Poner piezas --- */

static lp_pieza *nueva(lp_escena *e, lp_pz_que que, lp_es_grupo grupo, double x, double y)
{
    lp_pieza *p = &e->piezas[e->n < LP_ES_PIEZAS ? e->n++ : LP_ES_PIEZAS - 1];
    memset(p, 0, sizeof *p);
    p->que = que;
    p->grupo = grupo;
    p->x = x;
    p->y = y;
    p->alfa = 1;
    return p;
}

static lp_pieza *pastilla(lp_escena *e, lp_es_grupo grupo, double x, double y, double ancho, double alto, uint32_t color)
{
    lp_pieza *p = nueva(e, LP_PZ_PASTILLA, grupo, x, y);
    p->ancho = ancho;
    p->alto = alto;
    p->radio = alto / 2;
    p->color = color;
    return p;
}

static void anillo(lp_escena *e, lp_es_grupo grupo, double x, double y, double ancho, double alto)
{
    const double s = LP_PIEL_FOCO_SEPARA;
    pastilla(e, grupo, x - s, y - s, ancho + 2 * s, alto + 2 * s, LP_PIEL_FOCO_COLOR)->grosor = LP_PIEL_FOCO_GROSOR;
}

static lp_pieza *dibujo(lp_escena *e, lp_es_grupo grupo, const lp_dibujo *que, double x, double y)
{
    lp_pieza *p = nueva(e, LP_PZ_DIBUJO, grupo, x, y);
    p->dibujo = que;
    p->ancho = que->ancho;
    p->alto = que->alto;
    return p;
}

static lp_pieza *texto(lp_escena *e, lp_es_grupo grupo, const char *que, double x, double base, double mayuscula,
                       lp_es_letra letra, int ancla, uint32_t color)
{
    lp_pieza *p = nueva(e, LP_PZ_TEXTO, grupo, x, base);
    strncpy(p->texto, que, LP_ES_TEXTO - 1);
    p->mayuscula = mayuscula;
    p->letra = letra;
    p->ancla = ancla;
    p->color = color;
    return p;
}

static void toque(lp_escena *e, lp_toque_que que, size_t indice, const char *nombre, bool elegida, double x, double y,
                  double ancho, double alto, double puntos)
{
    const double dedo = DEDO / puntos, w = mayor(ancho, dedo), h = mayor(alto, dedo);
    if (e->toques_n < LP_ES_TOQUES)
        e->toques[e->toques_n++] = (lp_toque){ que, indice, x - (w - ancho) / 2, y - (h - alto) / 2, w, h, nombre, elegida };
}

/* --- Cada grupo --- */

lp_corrido lp_es_correr(const lp_lienzo *l)
{
    const double sobra = l->ancho - LP_LIENZO_ANCHO;
    return (lp_corrido){
        .izquierda = mayor(0, l->seguro.x - LP_PIEL_BORDE_IZQUIERDA),
        .derecha = sobra - mayor(0, l->ancho - (l->seguro.x + l->seguro.ancho) - LP_PIEL_BORDE_DERECHA),
        .abajo = -mayor(LP_LIENZO_ALTO - l->alto, LP_PIEL_BORDE_ABAJO - (l->seguro.y + l->seguro.alto)),
        .arriba = mayor(0, l->seguro.y - LP_PIEL_BORDE_ARRIBA),
    };
}

static void barra(lp_escena *e, const lp_es_datos *d, lp_corrido c)
{
    const double y = LP_PIEL_BARRA_CENTRO + c.arriba, base = y + LP_PIEL_BARRA_MAYUSCULA / 2;
    double x = LP_PIEL_BARRA_DERECHA + c.derecha;

    if (d->hora[0] != '\0') {
        texto(e, LP_GR_BARRA, d->hora, x, base, LP_PIEL_BARRA_MAYUSCULA, LP_LETRA_FINA, 1, 0xffffff);
        x -= d->ancho_hora + LP_PIEL_BARRA_BATERIA_HUECO;
    }
    if (d->porcentaje[0] != '\0') {
        x -= BATERIA.ancho;
        dibujo(e, LP_GR_BARRA, &BATERIA, x, y - BATERIA.alto / 2);
        for (int i = 0; i < d->carga && i < 3; i++)
            dibujo(e, LP_GR_BARRA, &CARGA[i], x, y - BATERIA.alto / 2);
        if (d->cargando)
            dibujo(e, LP_GR_BARRA, &RAYO, x, y - BATERIA.alto / 2);
        x -= LP_PIEL_BARRA_PORCENTAJE_HUECO;
        texto(e, LP_GR_BARRA, d->porcentaje, x, base, LP_PIEL_BARRA_MAYUSCULA, LP_LETRA_FINA, 1, 0xffffff);
        x -= d->ancho_porcentaje + LP_PIEL_BARRA_WIFI_HUECO;
    }
    x -= WIFI[0].ancho;
    for (size_t i = 0; i < sizeof WIFI / sizeof WIFI[0]; i++)
        dibujo(e, LP_GR_BARRA, &WIFI[i], x, y - WIFI[i].alto / 2)->alfa = d->wifi ? 1 : LP_PIEL_BARRA_APAGADO;
}

int lp_es_foco_pestana(int foco, int pestana, bool tope, lp_dir dir)
{
    if (foco == 0)
        return dir == LP_DIR_ARRIBA && tope ? pestana + 1 : 0;
    if (dir == LP_DIR_ABAJO)
        return 0;
    return (int)lp_foco_mover((size_t)foco - 1, LP_ES_PESTANAS, LP_ES_PESTANAS, dir) + 1;
}

bool lp_es_brillo_de(const lp_lienzo *l, int antes, int ahora, lp_es_brillo *b)
{
    static const double sitios[LP_ES_BRILLO] = LP_PIEL_PESTANA_BRILLO_SITIOS, luces[LP_ES_BRILLO] = LP_PIEL_PESTANA_BRILLO_LUCES;
    const lp_corrido c = lp_es_correr(l);

    if (ahora <= 0 || ahora > LP_ES_PESTANAS || ahora == antes)
        return false;
    b->x = LP_PIEL_PESTANA_X + (ahora - 1) * LP_PIEL_PESTANA_SALTO + c.izquierda;
    b->y = LP_PIEL_PESTANA_Y + c.arriba;
    b->lado = LP_PIEL_PESTANA_LADO;
    b->dx = antes == 0 ? 0 : ahora > antes ? 1 : -1;
    b->dy = antes == 0 ? -1 : 0;
    b->color = LP_PIEL_PESTANA_BRILLO_COLOR;
    for (int i = 0; i < LP_ES_BRILLO; i++) {
        b->sitios[i] = sitios[i];
        b->alfas[i] = luces[i] * LP_PIEL_PESTANA_BRILLO_ALFA;
    }
    return true;
}

static void pestanas(lp_escena *e, const lp_es_datos *d, lp_corrido c, double puntos)
{
    const double lado = LP_PIEL_PESTANA_LADO;

    pastilla(e, LP_GR_PESTANAS, LP_PIEL_PESTANAS_X + c.izquierda, LP_PIEL_PESTANAS_Y + c.arriba,
             LP_PIEL_PESTANAS_ANCHO, LP_PIEL_PESTANAS_ALTO, LP_PIEL_PESTANAS_COLOR);
    for (int i = 0; i < LP_ES_PESTANAS; i++) {
        const double x = LP_PIEL_PESTANA_X + i * LP_PIEL_PESTANA_SALTO + c.izquierda, y = LP_PIEL_PESTANA_Y + c.arriba;
        const bool elegida = i == d->pestana;
        if (elegida)
            pastilla(e, LP_GR_PESTANAS, x, y, lado, lado, LP_PIEL_PESTANA_COLOR);
        dibujo(e, LP_GR_PESTANAS, &PESTANA[i], x + (lado - PESTANA[i].ancho) / 2, y + (lado - PESTANA[i].alto) / 2)
            ->alfa = elegida ? 1 : LP_PIEL_PESTANA_APAGADA;
        toque(e, LP_TOCA_PESTANA, (size_t)i, lp_texto(NOMBRES[i]), elegida, x, y, lado, lado, puntos);
        if (i + 1 == d->foco_pestana) {
            const double izquierda = LP_PIEL_PESTANA_NOMBRE_X + c.izquierda;
            anillo(e, LP_GR_PESTANAS, x, y, lado, lado);
            texto(e, LP_GR_PESTANAS, lp_texto(NOMBRES[i]), mayor(izquierda, x + (lado - d->ancho_pestana) / 2),
                  LP_PIEL_PESTANA_NOMBRE_BASE + c.arriba, LP_PIEL_PESTANA_NOMBRE_MAYUSCULA, LP_LETRA_FINA, -1, 0xffffff);
        }
    }
}

static void ayuda(lp_escena *e, lp_corrido c)
{
    const double y = LP_PIEL_AYUDA_Y + c.abajo, xs[2] = { LP_PIEL_AYUDA_L1_X, LP_PIEL_AYUDA_R1_X };
    const char *const letras[2] = { "L1", "R1" };

    for (int i = 0; i < 2; i++) {
        const double x = xs[i] + c.izquierda;
        pastilla(e, LP_GR_AYUDA, x, y - LP_PIEL_AYUDA_ALTO / 2, LP_PIEL_AYUDA_ANCHO, LP_PIEL_AYUDA_ALTO,
                 LP_PIEL_AYUDA_COLOR)->radio = LP_PIEL_AYUDA_RADIO;
        texto(e, LP_GR_AYUDA, letras[i], x + LP_PIEL_AYUDA_ANCHO / 2, y + LP_PIEL_AYUDA_LETRA_MAYUSCULA / 2,
              LP_PIEL_AYUDA_LETRA_MAYUSCULA, LP_LETRA_GRUESA, 0, LP_PIEL_AYUDA_LETRA);
    }
    texto(e, LP_GR_AYUDA, "/", (xs[0] + LP_PIEL_AYUDA_ANCHO + xs[1]) / 2 + c.izquierda, LP_PIEL_AYUDA_TEXTO_BASE + c.abajo,
          LP_PIEL_AYUDA_TEXTO_MAYUSCULA, LP_LETRA_FINA, 0, 0xffffff);
    texto(e, LP_GR_AYUDA, lp_texto(LP_T_CAMBIAR_PESTANAS), LP_PIEL_AYUDA_TEXTO_X + c.izquierda,
          LP_PIEL_AYUDA_TEXTO_BASE + c.abajo, LP_PIEL_AYUDA_TEXTO_MAYUSCULA, LP_LETRA_FINA, -1, 0xffffff);
}

static void titulo(lp_escena *e, const lp_es_datos *d, lp_corrido c)
{
    const char *que = lp_cn_titulo(&d->vista);
    const double x = LP_PIEL_TITULO_X + c.izquierda;
    const bool en_curso = lp_es_modo_de(d->pestana, d->fase) == LP_ES_EN_CURSO;

    lp_pieza *p = texto(e, en_curso ? LP_GR_ENTRANTE : LP_GR_CUERPO, que, x,
                        (en_curso ? LP_PIEL_TITULO_EN_CURSO : LP_PIEL_TITULO_BASE) + c.arriba,
                        LP_PIEL_TITULO_MAYUSCULA, LP_LETRA_FINA, -1, 0xffffff);
    p->linea = LP_PIEL_TITULO_LINEA;
    /* Hasta el orbe. Mientras conecta el título va más arriba y en la fuente pasa por encima de él sin tocarlo; en el
     * iPhone el orbe empieza más alto que esa línea, y un texto largo lo cruzaría. */
    if (!en_curso || p->y + LP_PIEL_TITULO_HUECO > e->orbe_y - e->orbe_radio)
        p->ancho = e->orbe_x - e->orbe_radio - LP_PIEL_TITULO_HUECO - x;
}

/* El juego que se abre, en el sitio del título. */
static void lanzando(lp_escena *e, const lp_es_datos *d, lp_corrido c)
{
    const double x = LP_PIEL_LANZA_X + c.izquierda, y = LP_PIEL_LANZA_Y + c.arriba, lado = LP_PIEL_LANZA_LADO;
    const double tx = LP_PIEL_LANZA_TEXTO_X + c.izquierda;

    lp_pieza *p = pastilla(e, LP_GR_ENTRANTE, x, y, lado, lado, LP_PIEL_LANZA_HUECO);
    p->radio = LP_PIEL_LANZA_RADIO;
    if (d->caratula != 0) {
        p->que = LP_PZ_CARATULA;
        p->imagen = d->caratula;
    } else {
        dibujo(e, LP_GR_ENTRANTE, &SIN_CARATULA, x + (lado - SIN_CARATULA.ancho) / 2, y + (lado - SIN_CARATULA.alto) / 2);
    }
    texto(e, LP_GR_ENTRANTE, d->juego, tx, LP_PIEL_LANZA_NOMBRE_BASE + c.arriba, LP_PIEL_TITULO_MAYUSCULA, LP_LETRA_FINA,
          -1, 0xffffff);
    texto(e, LP_GR_ENTRANTE, lp_texto(d->breve ? LP_T_JUEGO_EN_BREVE : LP_T_JUEGO_PREPARANDO), tx,
          LP_PIEL_LANZA_LINEA_BASE + c.arriba, LP_PIEL_LANZA_LINEA_MAYUSCULA, LP_LETRA_FINA, -1, 0xffffff);
}

static void botones(lp_escena *e, const lp_es_datos *d, lp_corrido c, double puntos)
{
    const double y = LP_PIEL_BOTON_CENTRO_Y + c.abajo;

    for (size_t i = 0; i < d->vista.n; i++) {
        const lp_cn_boton *b = &d->vista.botones[i];
        const double ancho = mayor(LP_PIEL_BOTON_ANCHO, d->ancho_boton[i] + 2 * LP_PIEL_BOTON_MARGEN), alto = LP_PIEL_BOTON_ALTO;
        const double x = LP_PIEL_BOTON_CENTRO_X + LP_PIEL_BOTON_ANCHO / 2 + c.derecha - ancho, arriba = y - alto / 2;
        pastilla(e, LP_GR_CUERPO, x, arriba, ancho, alto, LP_PIEL_BOTON_COLOR);
        texto(e, LP_GR_CUERPO, b->titulo, x + ancho / 2, y + LP_PIEL_BOTON_MAYUSCULA / 2, LP_PIEL_BOTON_MAYUSCULA,
              LP_LETRA_GRUESA, 0, LP_PIEL_BOTON_LETRA);
        if (d->foco == i && d->foco_pestana == 0)
            anillo(e, LP_GR_CUERPO, x, arriba, ancho, alto);
        toque(e, LP_TOCA_BOTON, i, b->titulo, false, x, arriba, ancho, alto, puntos);
    }
}

static void cancelar(lp_escena *e, const lp_es_datos *d, lp_corrido c, double puntos)
{
    for (size_t i = 0; i < d->vista.n; i++) {
        if (d->vista.botones[i].accion != LP_CN_CANCELAR)
            continue;
        const double lado = LP_PIEL_CANCELAR_LADO, x = LP_PIEL_CANCELAR_X - lado / 2 + c.izquierda;
        const double y = LP_PIEL_CANCELAR_Y - lado / 2 + c.abajo;
        const double hasta = LP_PIEL_CANCELAR_TEXTO_X + c.izquierda + d->ancho_boton[i];
        dibujo(e, LP_GR_ENTRANTE, &CANCELAR, x, y);
        texto(e, LP_GR_ENTRANTE, d->vista.botones[i].titulo, LP_PIEL_CANCELAR_TEXTO_X + c.izquierda,
              LP_PIEL_CANCELAR_TEXTO_BASE + c.abajo, LP_PIEL_CANCELAR_MAYUSCULA, LP_LETRA_FINA, -1, 0xffffff);
        toque(e, LP_TOCA_BOTON, i, d->vista.botones[i].titulo, false, x, y, hasta - x, lado, puntos);
    }
}

lp_es_datos lp_es_aviso(bool web, const char *pc)
{
    const lp_estado listo = { .pc = LP_PC_LISTO, .hay_pc = true };
    lp_es_datos d = { .fase = LP_CN_QUIETO, .aviso = true };

    if (!web)
        d.vista = lp_cn_ver(d.fase, &listo, LP_T_NINGUNO, pc);
    return d;
}

bool lp_es_con_pestanas(const lp_es_datos *d)
{
    const lp_es_modo modo = lp_es_modo_de(d->pestana, d->fase);
    return modo == LP_ES_BOTONES || (modo == LP_ES_LISTA && !d->dentro);
}

void lp_escena_componer(const lp_es_datos *d, const lp_lienzo *l, double puntos, lp_escena *e)
{
    const lp_corrido c = lp_es_correr(l);
    const lp_es_modo modo = lp_es_modo_de(d->pestana, d->fase);

    memset(e, 0, sizeof *e);
    e->borroso = modo == LP_ES_LISTA;
    lp_es_centro(l, &e->orbe_x, &e->orbe_y);
    e->orbe_radio = LP_PIEL_ORBE_RADIO;

    barra(e, d, c);
    if (d->aviso) {
        if (*lp_cn_titulo(&d->vista) != '\0')
            titulo(e, d, c);
        return;
    }
    if (modo == LP_ES_EN_CURSO) {
        if (d->juego[0] != '\0')
            lanzando(e, d, c);
        else
            titulo(e, d, c);
        cancelar(e, d, c, puntos);
        return;
    }
    if (lp_es_con_pestanas(d))
        pestanas(e, d, c, puntos);
    if (modo == LP_ES_BOTONES) {
        ayuda(e, c);
        titulo(e, d, c);
        botones(e, d, c, puntos);
    }
}

void lp_escena_ayuda(lp_escena *e, const lp_lienzo *l, double abajo)
{
    lp_corrido c = lp_es_correr(l);

    c.abajo = abajo;
    ayuda(e, c);
}

void lp_escena_barra(const lp_es_datos *d, const lp_lienzo *l, lp_escena *e, double *dx, double *dy)
{
    const lp_corrido c = lp_es_correr(l);

    memset(e, 0, sizeof *e);
    barra(e, d, c);
    *dx = c.izquierda;
    *dy = c.arriba;
}

bool lp_pieza_igual(const lp_pieza *a, const lp_pieza *b)
{
    return a->que == b->que && a->x == b->x && a->y == b->y && a->ancho == b->ancho && a->alto == b->alto &&
           a->radio == b->radio && a->grosor == b->grosor && a->alfa == b->alfa && a->color == b->color &&
           a->dibujo == b->dibujo && strcmp(a->texto, b->texto) == 0 && a->mayuscula == b->mayuscula &&
           a->linea == b->linea && a->letra == b->letra && a->ancla == b->ancla && a->imagen == b->imagen &&
           a->cambia == b->cambia && a->hacia == b->hacia && a->estrecha == b->estrecha;
}

static size_t siguiente(const lp_escena *e, lp_es_grupo grupo, size_t i)
{
    while (i < e->n && e->piezas[i].grupo != grupo)
        i++;
    return i;
}

bool lp_escena_igual(const lp_escena *a, const lp_escena *b, lp_es_grupo grupo)
{
    size_t i = siguiente(a, grupo, 0), j = siguiente(b, grupo, 0);
    while (i < a->n && j < b->n && lp_pieza_igual(&a->piezas[i], &b->piezas[j])) {
        i = siguiente(a, grupo, i + 1);
        j = siguiente(b, grupo, j + 1);
    }
    return i == a->n && j == b->n;
}

/* --- El paso a «conectando» --- */

static double tramo(const double t[2], double ms)
{
    const double u = (ms - t[0]) / (t[1] - t[0]);
    return u > 0 ? (u < 1 ? u : 1) : 0;
}

/* [APROX] En línea recta: con lo medido no se distingue de otra curva. */
double lp_es_paso(lp_es_grupo grupo, double ms)
{
    static const double ayuda[2] = LP_PIEL_PASO_AYUDA, pestanas[2] = LP_PIEL_PASO_PESTANAS,
                        cuerpo[2] = LP_PIEL_PASO_CUERPO, entrante[2] = LP_PIEL_PASO_ENTRANTE;

    switch (grupo) {
    case LP_GR_AYUDA:    return 1 - tramo(ayuda, ms);
    case LP_GR_PESTANAS: return 1 - tramo(pestanas, ms);
    case LP_GR_CUERPO:   return 1 - tramo(cuerpo, ms);
    case LP_GR_ENTRANTE: return tramo(entrante, ms);
    default:             return 1;
    }
}

double lp_es_lanza(lp_es_grupo grupo, double ms)
{
    static const double sale[2] = LP_PIEL_LANZA_SALE, barra_sale[2] = LP_PIEL_LANZA_BARRA_SALE,
                        barra_vuelve[2] = LP_PIEL_LANZA_BARRA_VUELVE, entrante[2] = LP_PIEL_LANZA_ENTRANTE;

    switch (grupo) {
    case LP_GR_BARRA:    return 1 - tramo(barra_sale, ms) + tramo(barra_vuelve, ms);
    case LP_GR_ENTRANTE: return tramo(entrante, ms);
    default:             return 1 - tramo(sale, ms);
    }
}

double lp_es_lanza_dura(void)
{
    static const double entrante[2] = LP_PIEL_LANZA_ENTRANTE;
    return entrante[1];
}

double lp_es_lanza_animacion(void)
{
    return LP_PIEL_LANZA_ANIMACION;
}

bool lp_es_anillo(const lp_pieza *p)
{
    return (p->grupo == LP_GR_CUERPO || p->grupo == LP_GR_PESTANAS) && p->que == LP_PZ_PASTILLA && p->grosor > 0;
}

double lp_es_paso_anillo(double ms)
{
    return lp_es_paso(LP_GR_PESTANAS, ms);
}

double lp_es_paso_dura(void)
{
    const double entrante[2] = LP_PIEL_PASO_ENTRANTE;
    return entrante[1];
}

double lp_es_paso_animacion(void)
{
    return LP_PIEL_PASO_ANIMACION;
}

lp_es_orbe lp_es_orbe_piel(void)
{
    static const lp_estrella_sitio campo[] = LP_PIEL_CAMPO;
    return (lp_es_orbe){ LP_PIEL_ORBE_DENTRO, LP_PIEL_ORBE_BORDE, LP_PIEL_ORBE_LISO, LP_PIEL_ORBE_FILO, LP_PIEL_ORBE_FILO_DESDE, LP_PIEL_ESTRELLAS,
                         campo, sizeof campo / sizeof campo[0] };
}

lp_es_borroso lp_es_borroso_piel(void)
{
    return (lp_es_borroso){ LP_PIEL_BORROSO_RADIO, LP_PIEL_BORROSO_SITIOS, LP_PIEL_BORROSO_ALFAS, LP_PIEL_BORROSO_COLORES,
                            LP_PIEL_BORROSO_ESTRELLAS };
}

static double recta(double a, double b, double u)
{
    return a + (b - a) * u;
}

static uint32_t tono(uint32_t a, uint32_t b, double u)
{
    uint32_t t = 0;
    for (int c = 0; c < 24; c += 8)
        t |= (uint32_t)(recta((a >> c) & 255, (b >> c) & 255, u) + 0.5) << c;
    return t;
}

lp_es_punto lp_es_punto_mezcla(const lp_es_punto *a, const lp_es_punto *b, double u)
{
    u = fmin(fmax(u, 0), 1);
    return (lp_es_punto){ .nucleo = sqrt(recta(a->nucleo * a->nucleo, b->nucleo * b->nucleo, u)),
                          .halo = sqrt(recta(a->halo * a->halo, b->halo * b->halo, u)),
                          .color_nucleo = tono(a->color_nucleo, b->color_nucleo, u),
                          .color_halo = tono(a->color_halo, b->color_halo, u), .fuerza = recta(a->fuerza, b->fuerza, u),
                          .filo = recta(a->filo, b->filo, u), .centro = recta(a->centro, b->centro, u) };
}

lp_es_borroso lp_es_orbe_mezcla(double radio, double u)
{
    const lp_es_orbe n = lp_es_orbe_piel();
    const lp_es_borroso b = lp_es_borroso_piel();
    const double sitios[LP_ES_BORROSO] = { 0, 0.2, 0.4, n.liso, 0.72, 0.84, n.filo_desde, 0.98, 0.99, 1 };
    lp_es_borroso m = { 0 };

    u = fmin(fmax(u, 0), 1);
    m.radio = recta(radio, b.radio, u);
    for (int i = 0; i < LP_ES_BORROSO; i++) {
        const double s = sitios[i];
        const uint32_t color = s <= n.liso ? n.dentro
                               : s <= n.filo_desde ? tono(n.dentro, n.borde, (s - n.liso) / (n.filo_desde - n.liso))
                                                   : tono(n.borde, n.filo, (s - n.filo_desde) / (1 - n.filo_desde));
        m.sitios[i] = recta(s, b.sitios[i], u);
        m.colores[i] = tono(color, b.colores[i], u);
        m.alfas[i] = recta(1, b.alfas[i], u);
    }
    for (int i = 0; i < LP_ESTRELLA_CLASES; i++)
        m.estrellas[i] = lp_es_punto_mezcla(&n.estrellas[i], &b.estrellas[i], u);
    return m;
}

/* El núcleo es una campana y el resplandor se apaga hacia fuera, como en la captura. Los sitios van juntos donde el núcleo
 * cae y separados después: ahí la recta entre dos no se nota. */
void lp_es_punto_perfil(const lp_es_punto *p, double sitios[LP_ES_PERFIL], double alfas[LP_ES_PERFIL],
                        uint32_t colores[LP_ES_PERFIL])
{
    static const double cerca[] = { 0, 0.2, 0.35, 0.5, 0.65, 0.8, 1 }, lejos[] = { 0.12, 0.27, 0.45, 0.68, 1 };
    const int n = sizeof cerca / sizeof cerca[0];
    const double nucleo = p->nucleo / p->halo, desde = fmin(2 * nucleo, 0.9); /* el doble de su medio ancho, y más */

    for (int i = 0; i < LP_ES_PERFIL; i++) {
        const double u = i < n ? desde * cerca[i] : desde + (1 - desde) * lejos[i - n];
        const double campana = exp(-log(2) * pow(u / nucleo, p->filo));
        const double resplandor = (1 - campana) * p->fuerza * pow(1 - u, LP_PIEL_ESTRELLAS_CAE);
        const double suyo = campana / fmax(campana + resplandor, 1e-9);
        sitios[i] = u;
        alfas[i] = i == LP_ES_PERFIL - 1 ? 0 : p->centro * (campana + resplandor);
        colores[i] = 0;
        for (int c = 0; c < 24; c += 8) {
            const double a = (p->color_nucleo >> c) & 255, b = (p->color_halo >> c) & 255;
            colores[i] |= (uint32_t)(b + (a - b) * suyo + 0.5) << c;
        }
    }
}
