#include "LPArranqueEscena.h"
#include "LPAjustesEscena.h"
#include "../Piel/lp_piel_arranque.h"

#include <math.h>
#include <string.h>

#define MANCHA_MEDIO 150.0
#define ANILLO_RADIO 110.0
#define ANILLO_MEDIO 160.0
#define NUBE_PASA 175.0 /* [APROX] lo que la nube llega por fuera del aro, mida lo que mida */
#define SALE 0.12       /* [APROX] lo que la luz se sale hacia fuera del aro, en anchos suyos */
#define LUZ_MEDIO (LP_AR_ORBE + 190)
#define CORONA_MEDIO (LP_AR_ORBE + LP_PIEL_AR_CORONA_CAE)

static const lp_dibujo ICONOS[LP_AR_ELECCIONES] = { LP_PIEL_AR_DIBUJO_APAGAR, LP_PIEL_AR_DIBUJO_REINICIAR },
                       ICONOS_FOCO[LP_AR_ELECCIONES] = { LP_PIEL_AR_DIBUJO_APAGAR_FOCO, LP_PIEL_AR_DIBUJO_REINICIAR_FOCO };
static const lp_dibujo LOGO = LP_PIEL_AR_DIBUJO_LOGO, CIRCULO = LP_PIEL_AR_DIBUJO_CIRCULO, MENU = LP_PIEL_AR_DIBUJO_MENU;

typedef struct {
    double c[4]; /* con el alfa ya multiplicado */
} tinta;

static double tope(double v)
{
    return v > 0 ? (v < 1 ? v : 1) : 0;
}

static double suave(double u)
{
    u = tope(u);
    return u * u * (3 - 2 * u);
}

/* Encima de «t». */
static void echar(tinta *t, uint32_t color, double alfa)
{
    for (int k = 0; k < 3; k++)
        t->c[k] = (color >> (16 - 8 * k) & 255) / 255.0 * alfa + t->c[k] * (1 - alfa);
    t->c[3] = alfa + t->c[3] * (1 - alfa);
}

static double filo(double d, double ancho)
{
    const double u = d / (ancho / 2.354820); /* a media altura → desviación */
    return exp(-u * u / 2);
}

/* Entre dos muestras de una lista; pasada la última, la última. */
static void de_lista(const uint32_t *v, int n, double paso, double r, double c[3])
{
    const double a = fmin(r / paso, n - 1);
    const int i = (int)a < n - 1 ? (int)a : n - 2;
    for (int k = 0; k < 3; k++) {
        const int s = 16 - 8 * k;
        c[k] = (v[i] >> s & 255) + ((double)(v[i + 1] >> s & 255) - (v[i] >> s & 255)) * (a - i);
    }
}

static void mancha(tinta *t, double r)
{
    static const uint32_t colores[] = LP_PIEL_AR_MANCHA;
    const double alfa = 1 - suave((r - LP_PIEL_AR_MANCHA_ENTERA) / (MANCHA_MEDIO - LP_PIEL_AR_MANCHA_ENTERA));
    double c[3];
    de_lista(colores, sizeof colores / sizeof colores[0], 10, r, c);
    for (int k = 0; k < 3; k++)
        t->c[k] = c[k] / 255 * alfa;
    t->c[3] = alfa;
}

static void anillo(tinta *t, double r)
{
    const double d = fabs(r - ANILLO_RADIO);
    echar(t, LP_PIEL_AR_ANILLO_LUZ, LP_PIEL_AR_ANILLO_LUZ_ALFA * exp(-d / LP_PIEL_AR_ANILLO_CAE));
    echar(t, LP_PIEL_AR_ANILLO_COLOR, LP_PIEL_AR_ANILLO_ALFA * filo(d, LP_PIEL_AR_ANILLO_ANCHO));
}

static void aro(tinta *t, double r, double ancho)
{
    const double d = fabs(r - LP_AR_ORBE), fuera = fmax(d - ancho / 2, 0);
    echar(t, LP_PIEL_AR_ARO_LUZ, LP_PIEL_AR_ARO_LUZ_ALFA * exp(-fuera / LP_PIEL_AR_ARO_CAE));
    echar(t, LP_PIEL_AR_ARO_COLOR, 1 - suave((d - ancho / 2 + 1.5) / 3));
}

static double ancho_de(double atras, const lp_ar_cola *cola)
{
    const double bola = (130 - cola->cuerpo / 2) * filo(atras, LP_PIEL_AR_CABEZA_GRADOS * 2.354820);
    return bola + cola->cuerpo * pow(tope(1 - atras / cola->grados), 0.85);
}

/* «detras»: grados desde el centro de la cabeza. Una cabeza redonda y, detrás, lo que adelgaza deprisa y luego poco a poco hasta nada. */
static void luz(tinta *t, double r, double detras, const lp_ar_cola *cola)
{
    const double gorda = ancho_de(0, cola), a = detras * acos(-1.0) / 180;
    const double lejos = LP_AR_ORBE + SALE * gorda; /* del centro del orbe al de la cabeza */
    const double cabeza = sqrt(fmax(r * r + lejos * lejos - 2 * r * lejos * cos(a), 0)) - gorda / 2;
    const bool cuerpo = detras < cola->grados;
    const double ancho = cuerpo ? ancho_de(detras, cola) : 0;
    const double raya = cuerpo ? fabs(r - LP_AR_ORBE - SALE * ancho) - ancho / 2 : INFINITY; /* a su borde; dentro, negativo */
    const double acaba = cuerpo ? suave((cola->grados - detras) / 50) : 0; /* donde acaba no se corta */
    const double suya = 3 + 0.16 * gorda, blando = 1.5 + 0.16 * ancho;

    echar(t, LP_PIEL_AR_LUZ_AZUL, LP_PIEL_AR_LUZ_AZUL_ALFA * fmax(exp(-fmax(cabeza, 0) / LP_PIEL_AR_LUZ_CAE),
                                                                  acaba * exp(-fmax(raya, 0) / LP_PIEL_AR_LUZ_CAE)));
    echar(t, LP_PIEL_AR_LUZ_COLOR, fmax(1 - suave((cabeza + suya) / (2 * suya)),
                                        cuerpo ? tope(ancho / 4) * (1 - suave((raya + blando) / (2 * blando))) : 0));
}

double lp_ar_medio(lp_ar_dibujo cual)
{
    switch (cual) {
    case LP_AR_D_MANCHA: return MANCHA_MEDIO;
    case LP_AR_D_ANILLO: return ANILLO_MEDIO;
    case LP_AR_D_NUBE:   return LP_AR_ORBE + NUBE_PASA;
    case LP_AR_D_CORONA: return CORONA_MEDIO;
    case LP_AR_D_DENTRO: return LP_AR_ORBE;
    case LP_AR_D_GRUESO:
    case LP_AR_D_FINO:   return LP_AR_ORBE + 60;
    default:             return LUZ_MEDIO;
    }
}

double lp_ar_escala(lp_ar_dibujo cual, double radio)
{
    switch (cual) {
    case LP_AR_D_MANCHA: return radio / LP_AR_MANCHA;
    case LP_AR_D_ANILLO: return radio / ANILLO_RADIO;
    case LP_AR_D_NUBE:   return (radio + NUBE_PASA) / (LP_AR_ORBE + NUBE_PASA);
    default:             return radio / LP_AR_ORBE;
    }
}

/* Entre qué distancias al centro hay algo que pintar. */
static double desde(lp_ar_dibujo cual)
{
    switch (cual) {
    case LP_AR_D_ANILLO: return ANILLO_RADIO - 50;
    case LP_AR_D_CORONA: return LP_AR_ORBE - 12;
    case LP_AR_D_DENTRO: return LP_AR_ORBE - LP_PIEL_AR_DENTRO_CAE;
    case LP_AR_D_GRUESO:
    case LP_AR_D_FINO:   return LP_AR_ORBE - 60;
    default:             return cual >= LP_AR_D_LUZ ? LP_AR_ORBE - 170 : 0;
    }
}

static tinta de(lp_ar_dibujo cual, double r, double detras)
{
    const double borde = suave((lp_ar_medio(cual) - r) / 14); /* sin escalón al final del dibujo */
    tinta t = { { 0 } };

    switch (cual) {
    case LP_AR_D_MANCHA: mancha(&t, r); break;
    case LP_AR_D_ANILLO: anillo(&t, r); break;
    case LP_AR_D_NUBE: {
        const double q = r / lp_ar_medio(cual);
        echar(&t, LP_PIEL_AR_NUBE_COLOR, LP_PIEL_AR_NUBE_ALFA * (1 - suave((q - 0.35) / 0.65)));
        break;
    }
    case LP_AR_D_CORONA: {
        const double u = tope(1 - (r - LP_AR_ORBE) / LP_PIEL_AR_CORONA_CAE), entra = suave((r - LP_AR_ORBE + 12) / 12);
        echar(&t, LP_PIEL_AR_CORONA_COLOR, LP_PIEL_AR_CORONA_ALFA * entra * pow(suave(u), 0.8));
        break;
    }
    case LP_AR_D_DENTRO:
        echar(&t, LP_PIEL_AR_DENTRO_COLOR,
              LP_PIEL_AR_DENTRO_ALFA * pow(tope(1 - (LP_AR_ORBE - r) / LP_PIEL_AR_DENTRO_CAE), 1.3));
        return t; /* llega justo hasta el aro */
    case LP_AR_D_GRUESO: aro(&t, r, LP_PIEL_AR_ARO_GRUESO); break;
    case LP_AR_D_FINO:   aro(&t, r, LP_PIEL_AR_ARO_FINO); break;
    default:             luz(&t, r, detras, &lp_ar_colas[cual - LP_AR_D_LUZ]); break;
    }
    for (int k = 0; k < 4; k++)
        t.c[k] *= borde;
    return t;
}

void lp_ar_pintar(uint8_t *rgba, size_t lado, lp_ar_dibujo cual)
{
    const double medio = lp_ar_medio(cual), a = desde(cual);

    memset(rgba, 0, lado * lado * 4);
    for (size_t j = 0; j < lado; j++) {
        const double y = ((j + 0.5) / lado * 2 - 1) * medio;
        for (size_t i = 0; i < lado; i++) {
            const double x = ((i + 0.5) / lado * 2 - 1) * medio, r2 = x * x + y * y;
            if (r2 < a * a || r2 > medio * medio)
                continue;
            const double grados = cual >= LP_AR_D_LUZ ? atan2(-x, -y) * 180 / acos(-1.0) : 0; /* al revés del reloj */
            const tinta t = de(cual, sqrt(r2), grados < 0 ? grados + 360 : grados);
            for (int k = 0; k < 4; k++)
                rgba[4 * (j * lado + i) + k] = (uint8_t)(tope(t.c[k]) * 255 + 0.5);
        }
    }
}

void lp_ar_resplandor_pintar(uint8_t *rgba, size_t ancho, size_t alto, const lp_lienzo *l)
{
    static const uint32_t colores[] = LP_PIEL_AR_RESPLANDOR;
    double x0, y0;

    lp_es_centro(l, &x0, &y0);
    lp_ae_fondo_pintar(rgba, ancho, alto, l);
    for (size_t j = 0; j < alto; j++) {
        const double dy = ((j + 0.5) * l->alto / alto - y0) / LP_PIEL_AR_RESPLANDOR_ALTO;
        for (size_t i = 0; i < ancho; i++) {
            const double dx = ((i + 0.5) * l->ancho / ancho - x0) / LP_PIEL_AR_RESPLANDOR_ANCHO;
            const double r = hypot(dx, dy), debajo = suave((r - 200) / 440); /* por los bordes asoma la página */
            uint8_t *p = rgba + 4 * (j * ancho + i);
            double c[3];
            de_lista(colores, sizeof colores / sizeof colores[0], 40, r, c);
            for (int k = 0; k < 3; k++)
                p[k] = (uint8_t)(fmin(p[k] * debajo * LP_PIEL_AR_RESPLANDOR_PAGINA + c[k], 255) + 0.5);
        }
    }
}

/* --- Las piezas --- */

static lp_pieza *nueva(lp_escena *e, lp_pz_que que, lp_ar_grupo grupo, double x, double y)
{
    lp_pieza *p = &e->piezas[e->n < LP_ES_PIEZAS ? e->n++ : LP_ES_PIEZAS - 1];
    memset(p, 0, sizeof *p);
    p->que = que;
    p->grupo = (lp_es_grupo)grupo;
    p->x = x;
    p->y = y;
    p->alfa = 1;
    p->color = 0xffffff;
    return p;
}

static void dibujo(lp_escena *e, lp_ar_grupo grupo, const lp_dibujo *que, double x, double y)
{
    lp_pieza *p = nueva(e, LP_PZ_DIBUJO, grupo, x, y);
    p->dibujo = que;
    p->ancho = que->ancho;
    p->alto = que->alto;
}

/* «y»: el centro de las mayúsculas. */
static void texto(lp_escena *e, lp_ar_grupo grupo, const char *que, double x, double y, double mayuscula, int ancla)
{
    lp_pieza *p = nueva(e, LP_PZ_TEXTO, grupo, x, y + mayuscula / 2);
    strncpy(p->texto, que, LP_ES_TEXTO - 1);
    p->mayuscula = mayuscula;
    p->letra = LP_LETRA_FINA;
    p->ancla = ancla;
}

const char *lp_ar_frase(void)
{
    return LP_PIEL_AR_TEXTO;
}

const char *lp_ar_apagando(void)
{
    return LP_PIEL_AR_APAGA_TEXTO;
}

void lp_ar_componer(const lp_es_datos *d, const lp_lienzo *l, double puntos, bool reinicia, lp_escena *e)
{
    const double abajo = lp_es_correr(l).abajo, dedo = 44 / puntos;
    double dx, dy, x, y;

    lp_escena_barra(d, l, e, &dx, &dy);
    lp_es_centro(l, &x, &y);
    e->orbe_x = x;
    e->orbe_y = y;
    e->orbe_radio = LP_AR_ORBE;
    dibujo(e, LP_AR_G_LOGO, &LOGO, x - LOGO.ancho / 2, y - LP_PIEL_AR_LOGO_ARRIBA - LOGO.alto / 2);
    dibujo(e, LP_AR_G_CIRCULO, &CIRCULO, x - CIRCULO.ancho / 2, y - CIRCULO.alto / 2);
    texto(e, LP_AR_G_TEXTOS, LP_PIEL_AR_TEXTO, x, LP_PIEL_AR_TEXTO_Y + abajo, LP_PIEL_AR_TEXTO_MAYUSCULA, 0);
    dibujo(e, LP_AR_G_TEXTOS, &MENU, LP_PIEL_AR_MENU_ICONO + dx, LP_PIEL_AR_MENU_Y + abajo - MENU.alto / 2);
    texto(e, LP_AR_G_TEXTOS, LP_PIEL_AR_MENU, LP_PIEL_AR_MENU_X + dx, LP_PIEL_AR_MENU_Y + abajo,
          LP_PIEL_AR_MENU_MAYUSCULA, -1);
    texto(e, LP_AR_G_APAGA, reinicia ? LP_PIEL_AR_REINICIA_TEXTO : LP_PIEL_AR_APAGA_TEXTO, LP_PIEL_AR_APAGA_X + dx, LP_PIEL_AR_APAGA_Y + dy,
          LP_PIEL_AR_APAGA_MAYUSCULA, -1);
    e->toques[e->toques_n++] = (lp_toque){ LP_TOCA_BOTON, 0, LP_PIEL_AR_MENU_ICONO + dx - 20,
                                           LP_PIEL_AR_MENU_Y + abajo - fmax(dedo, 60) / 2, 280, fmax(dedo, 60),
                                           LP_PIEL_AR_MENU, false };
}

static void redonda(lp_escena *e, lp_ar_panel_grupo grupo, double x, double y, double ancho, double alto, double radio, uint32_t color,
                    double alfa)
{
    lp_pieza *p = nueva(e, LP_PZ_PASTILLA, (lp_ar_grupo)grupo, x, y);
    p->ancho = ancho;
    p->alto = alto;
    p->radio = radio;
    p->color = color;
    p->alfa = alfa;
}

void lp_ar_panel_componer(const lp_lienzo *l, double puntos, lp_escena *e)
{
    static const char *const palabras[LP_AR_ELECCIONES] = { LP_PIEL_AR_PANEL_APAGAR, LP_PIEL_AR_PANEL_REINICIAR };
    /* Va más al borde que lo demás: su propio corrido, que con el del resto taparía la cámara. */
    const lp_corrido c = { .izquierda = fmax(0, l->seguro.x - LP_PIEL_AR_PANEL_X), .arriba = fmax(0, l->seguro.y - LP_PIEL_AR_PANEL_Y) };
    const double x0 = LP_PIEL_AR_PANEL_X + c.izquierda, y0 = LP_PIEL_AR_PANEL_Y + c.arriba;
    const double x = LP_PIEL_AR_PANEL_CENTRO + c.izquierda, dedo = 44 / puntos;

    memset(e, 0, sizeof *e);
    redonda(e, LP_AR_PG_DEBAJO, x0, y0, LP_PIEL_AR_PANEL_ANCHO, LP_PIEL_AR_PANEL_ALTO, LP_PIEL_AR_PANEL_RADIO,
            LP_PIEL_AR_PANEL_COLOR, LP_PIEL_AR_PANEL_ALFA);
    for (int i = 0; i < LP_AR_ELECCIONES; i++) {
        const double y = LP_PIEL_AR_PANEL_BOTON_Y + i * LP_PIEL_AR_PANEL_SALTO + c.arriba;
        const double d = LP_PIEL_AR_PANEL_CIRCULO, f = LP_PIEL_AR_PANEL_CIRCULO_FOCO, lado = fmax(LP_PIEL_AR_PANEL_ANCHO, dedo);
        const lp_ar_panel_grupo foco = (lp_ar_panel_grupo)(LP_AR_PG_FOCO + i);
        redonda(e, LP_AR_PG_DEBAJO, x - d / 2, y - d / 2, d, d, d / 2, 0xffffff, LP_PIEL_AR_PANEL_CIRCULO_ALFA);
        dibujo(e, (lp_ar_grupo)LP_AR_PG_DEBAJO, &ICONOS[i], x - ICONOS[i].ancho / 2, y - ICONOS[i].alto / 2);
        texto(e, (lp_ar_grupo)LP_AR_PG_DEBAJO, palabras[i], LP_PIEL_AR_PANEL_PALABRA_X + c.izquierda,
              LP_PIEL_AR_PANEL_PALABRA_Y + i * LP_PIEL_AR_PANEL_PALABRA_SALTO + c.arriba, LP_PIEL_AR_PANEL_MAYUSCULA, 0);
        e->piezas[e->n - 1].letra = LP_LETRA_GRUESA;
        redonda(e, foco, x - f / 2, y - f / 2, f, f, f / 2, LP_PIEL_AR_PANEL_FOCO_COLOR, 1);
        dibujo(e, (lp_ar_grupo)foco, &ICONOS_FOCO[i], x - ICONOS_FOCO[i].ancho / 2, y - ICONOS_FOCO[i].alto / 2);
        e->toques[e->toques_n++] = (lp_toque){ LP_TOCA_BOTON, (size_t)i, x0, y - d / 2 - LP_PIEL_AR_PANEL_AIRE, lado,
                                               fmax(d + 2 * LP_PIEL_AR_PANEL_AIRE + 40, dedo), palabras[i], false };
    }
}

double lp_ar_panel_velo(void)
{
    return LP_PIEL_AR_PANEL_VELO;
}

lp_pieza lp_ar_barra_pieza(const lp_lienzo *l, double ms, bool apagando)
{
    const double entera = apagando ? LP_PIEL_AR_APAGA_BARRA_ANCHO : LP_PIEL_AR_BARRA_ANCHO;
    const double alto = apagando ? LP_PIEL_AR_APAGA_BARRA_ALTO : LP_PIEL_AR_BARRA_ALTO;
    const lp_ar_espera v = lp_ar_barra(ms, apagando);
    double x, y;
    lp_pieza p;

    lp_es_centro(l, &x, &y);
    memset(&p, 0, sizeof p);
    p.que = LP_PZ_PASTILLA;
    p.x = x - entera / 2 + v.izquierda * entera;
    p.ancho = fmax(v.derecha - v.izquierda, 0) * entera;
    p.y = y + (apagando ? -LP_PIEL_AR_APAGA_BARRA_ARRIBA : LP_PIEL_AR_BARRA_ABAJO) - alto / 2;
    p.alto = alto;
    p.radio = alto / 2;
    p.alfa = v.luz;
    p.color = 0xffffff;
    return p;
}

double lp_ar_barra_luz(void)
{
    return LP_PIEL_AR_BARRA_LUZ;
}

lp_ar_colores lp_ar_piel(void)
{
    return (lp_ar_colores){ LP_PIEL_AR_INUNDA_COLOR, LP_PIEL_AR_CHISPA_COLOR, LP_PIEL_AR_CHISPA_LARGO,
                            LP_PIEL_AR_CHISPA_ANCHO };
}
