#include "LPConectandoDibujo.h"
#include "LPEscena.h"
#include "../Piel/lp_piel_conectando.h"
#include "../Piel/lp_piel_inicio.h"

#include <math.h>
#include <string.h>

#define ANGULOS 16 /* muestras por vuelta, desde la derecha y hacia abajo */
#define COLORES 8

typedef struct {
    double c[4]; /* con el alfa ya multiplicado */
} tinta;

static double tope(double v)
{
    return v < 0 ? 0 : v > 1 ? 1 : v;
}

static double canal(uint32_t color, int k)
{
    return ((color >> (16 - 8 * k)) & 255) / 255.0;
}

/* «arriba» encima de «t». */
static void echar(tinta *t, const double color[3], double alfa)
{
    for (int k = 0; k < 3; k++)
        t->c[k] = color[k] * alfa + t->c[k] * (1 - alfa);
    t->c[3] = alfa + t->c[3] * (1 - alfa);
}

/* Entre dos muestras seguidas de una vuelta de n, en línea recta. */
static double en_vuelta(const double *v, int n, double vuelta)
{
    const double a = vuelta * n;
    const int i = (int)a % n;
    return v[i] + (v[(i + 1) % n] - v[i]) * (a - floor(a));
}

/* Entre dos muestras separadas «paso»; pasada la última, 0. */
static double en_lista(const double *v, int n, double paso, double d)
{
    const double a = d / paso;
    const int i = (int)a;
    return i >= n - 1 ? 0 : v[i] + (v[i + 1] - v[i]) * (a - i);
}

static void guardar(uint8_t *p, const tinta *t)
{
    for (int k = 0; k < 4; k++)
        p[k] = (uint8_t)(tope(t->c[k]) * 255 + 0.5);
}

typedef tinta (*pincel)(double r, double vuelta);

/* «desde» y «hasta»: entre qué distancias al centro, en radios, hay algo que pintar. */
static void pintar(uint8_t *rgba, size_t lado, double alcance, double desde, double hasta, pincel pincel)
{
    memset(rgba, 0, lado * lado * 4);
    for (size_t j = 0; j < lado; j++) {
        const double y = ((j + 0.5) / lado * 2 - 1) * alcance;
        for (size_t i = 0; i < lado; i++) {
            const double x = ((i + 0.5) / lado * 2 - 1) * alcance;
            const double r2 = x * x + y * y;
            if (r2 < desde * desde || r2 > hasta * hasta)
                continue;
            const double vuelta = atan2(y, x) / (2 * acos(-1.0));
            const tinta t = pincel(sqrt(r2), vuelta < 0 ? vuelta + 1 : vuelta);
            guardar(rgba + 4 * (j * lado + i), &t);
        }
    }
}

static void color_fijo(uint32_t v, double c[3])
{
    for (int k = 0; k < 3; k++)
        c[k] = canal(v, k);
}

/* Todo lo del anillo crece con él: las distancias van en radios suyos. */
static tinta del_anillo(double r, double vuelta)
{
    static const double por_angulo[ANGULOS] = LP_PIEL_ANILLO_ANGULO;
    const double d = r - 1, entero = en_vuelta(por_angulo, ANGULOS, vuelta);
    const double cae = fabs(d) / (d < 0 ? LP_PIEL_ANILLO_LUZ_DENTRO : LP_PIEL_ANILLO_LUZ_FUERA);
    const double acaba = tope((LP_AN_ANILLO_ALCANCE - 1 - fabs(d)) / 0.1); /* sin escalón al final del dibujo */
    const double ancho = d / (LP_PIEL_ANILLO_ANCHO / 2.354820);               /* a media altura → desviación */
    tinta t = { { 0 } };
    double c[3];

    color_fijo(LP_PIEL_ANILLO_LUZ_COLOR, c);
    echar(&t, c, LP_PIEL_ANILLO_LUZ_ALFA * exp(-cae) * acaba * entero);
    color_fijo(LP_PIEL_ANILLO_COLOR, c);
    echar(&t, c, LP_PIEL_ANILLO_ALFA * exp(-ancho * ancho / 2) * entero);
    return t;
}

static void color_del_borde(double vuelta, double c[3])
{
    static const uint32_t colores[COLORES] = LP_PIEL_BORDE_COLORES;
    for (int k = 0; k < 3; k++) {
        double v[COLORES];
        for (int i = 0; i < COLORES; i++)
            v[i] = canal(colores[i], k);
        c[k] = en_vuelta(v, COLORES, vuelta);
    }
}

static tinta del_borde(double r, double vuelta)
{
    static const double perfil[] = LP_PIEL_BORDE_PERFIL;
    const double d = fmax(r - 1, 0) * LP_CONECTANDO_ORBE; /* el perfil está medido en puntos */
    const double acaba = tope((LP_AN_BORDE_ALCANCE - r) / 0.3);
    tinta t = { { 0 } };
    double c[3];

    color_fijo(LP_PIEL_BORDE_AZUL, c);
    echar(&t, c, LP_PIEL_BORDE_AZUL_ALFA * exp(-d / LP_PIEL_BORDE_AZUL_CAE) * acaba);
    color_del_borde(vuelta, c);
    echar(&t, c, LP_PIEL_BORDE_ALFA * en_lista(perfil, sizeof perfil / sizeof perfil[0], 10, d));
    return t;
}

static tinta de_dentro(double r, double vuelta)
{
    const double u = tope(1 - (1 - r) * LP_CONECTANDO_ORBE / LP_PIEL_DENTRO_CAE);
    tinta t = { { 0 } };
    double c[3];

    (void)vuelta;
    color_fijo(LP_PIEL_DENTRO_COLOR, c);
    echar(&t, c, LP_PIEL_DENTRO_ALFA * u);
    return t;
}

void lp_an_anillo_pintar(uint8_t *rgba, size_t lado)
{
    pintar(rgba, lado, LP_AN_ANILLO_ALCANCE, 2 - LP_AN_ANILLO_ALCANCE, LP_AN_ANILLO_ALCANCE, del_anillo);
}

void lp_an_borde_pintar(uint8_t *rgba, size_t lado)
{
    /* Un poco por debajo del orbe, que va encima: así no queda una raya entre los dos. */
    pintar(rgba, lado, LP_AN_BORDE_ALCANCE, 0.97, LP_AN_BORDE_ALCANCE, del_borde);
}

void lp_an_dentro_pintar(uint8_t *rgba, size_t lado)
{
    /* Se pasa del orbe, que lo recorta. */
    pintar(rgba, lado, LP_AN_DENTRO_ALCANCE, 1 - LP_PIEL_DENTRO_CAE / LP_CONECTANDO_ORBE, 1.05, de_dentro);
}

/* --- El paso al juego. Distancias en puntos del lienzo con el círculo a su tamaño: al crecer, engorda con él. --- */

static double puntos(double r)
{
    return (r - 1) * LP_CONECTANDO_ORBE;
}

static double filo(double d, double ancho)
{
    const double u = d / (ancho / 2.354820); /* a media altura → desviación */
    return exp(-u * u / 2);
}

static tinta del_contorno(double r, double vuelta)
{
    const double d = puntos(r);
    tinta t = { { 0 } };
    double c[3];

    (void)vuelta;
    color_fijo(LP_PIEL_CONTORNO_COLOR, c);
    echar(&t, c, LP_PIEL_CONTORNO_LUZ_ALFA * (d < 0 ? exp(d / LP_PIEL_CONTORNO_CAE) : filo(d, LP_PIEL_CONTORNO_ANCHO)));
    echar(&t, c, LP_PIEL_CONTORNO_ALFA * filo(d, LP_PIEL_CONTORNO_ANCHO));
    return t;
}

/* Hacia fuera llega lejos y hacia dentro, sobre el juego, casi nada. */
static double resplandor(double r, double cae)
{
    const double d = puntos(r);
    return d < 0 ? exp(d / LP_PIEL_LUZ_DENTRO_CAE) : exp(-d / cae) * tope((LP_AN_LUZ_ALCANCE - r) / 0.15);
}

static tinta del_aro(double r, double vuelta)
{
    tinta t = { { 0 } };
    double c[3];

    (void)vuelta;
    color_fijo(LP_PIEL_ARO_LUZ_COLOR, c);
    echar(&t, c, LP_PIEL_ARO_LUZ_ALFA * resplandor(r, LP_PIEL_ARO_LUZ_CAE));
    color_fijo(LP_PIEL_ARO_COLOR, c);
    echar(&t, c, LP_PIEL_ARO_ALFA * filo(puntos(r), LP_PIEL_ARO_ANCHO));
    return t;
}

static double cola; /* la del dibujo que se está pintando, en grados */

static tinta de_la_luz(double r, double vuelta)
{
    const double detras = fmod(630 - vuelta * 360, 360); /* grados desde la cabeza, que está arriba */
    const double blanco = detras < cola ? 1 - pow(detras / cola, 3) : 0;
    const double azul = tope(1 - detras / fmin(LP_PIEL_LUZ_COLA_AZUL * cola, 340));
    const double punta = detras > 180 ? exp((detras - 360) / LP_PIEL_LUZ_PUNTA) : 0; /* asoma un poco por delante */
    tinta t = { { 0 } };
    double c[3];

    color_fijo(LP_PIEL_LUZ_AZUL, c);
    echar(&t, c, LP_PIEL_LUZ_AZUL_ALFA * fmax(azul, punta) * resplandor(r, LP_PIEL_LUZ_CAE));
    color_fijo(LP_PIEL_LUZ_COLOR, c);
    echar(&t, c, LP_PIEL_LUZ_ALFA * blanco * filo(puntos(r) - LP_PIEL_LUZ_ANCHO / 3, LP_PIEL_LUZ_ANCHO));
    return t;
}

void lp_an_contorno_pintar(uint8_t *rgba, size_t lado)
{
    pintar(rgba, lado, LP_AN_CONTORNO_ALCANCE, 0.3, 1.05, del_contorno);
}

void lp_an_aro_pintar(uint8_t *rgba, size_t lado)
{
    pintar(rgba, lado, LP_AN_ARO_ALCANCE, 0.7, LP_AN_ARO_ALCANCE, del_aro);
}

void lp_an_luz_pintar(uint8_t *rgba, size_t lado, size_t cual)
{
    cola = lp_or_colas[cual < LP_OR_COLAS ? cual : LP_OR_COLAS - 1];
    pintar(rgba, lado, LP_AN_LUZ_ALCANCE, 0.7, LP_AN_LUZ_ALCANCE, de_la_luz);
}

static double a_lineal(double v)
{
    return v <= 0.04045 ? v / 12.92 : pow((v + 0.055) / 1.055, 2.4);
}

static double de_lineal(double v)
{
    return v <= 0.0031308 ? v * 12.92 : 1.055 * pow(v, 1 / 2.4) - 0.055;
}

void lp_an_halo_pintar(uint8_t *rgba, size_t ancho, size_t alto, const lp_lienzo *lienzo)
{
    static const double mas[] = LP_PIEL_HALO_SUMA;
    double x0, y0;
    lp_es_centro(lienzo, &x0, &y0);
    lp_fondo_pintar(rgba, ancho, alto, lienzo);
    double lineal[256];
    for (int i = 0; i < 256; i++)
        lineal[i] = a_lineal(i / 255.0);
    for (size_t j = 0; j < alto; j++) {
        const double dy = (j + 0.5) * lienzo->alto / alto - y0;
        for (size_t i = 0; i < ancho; i++) {
            const double dx = (i + 0.5) * lienzo->ancho / ancho - x0;
            const double suma = en_lista(mas, sizeof mas / sizeof mas[0], 40, fmax(hypot(dx, dy) - LP_PIEL_HALO_DESDE, 0));
            uint8_t *azul = rgba + 4 * (j * ancho + i) + 2;
            *azul = (uint8_t)(tope(de_lineal(lineal[*azul] + suma / 1000)) * 255 + 0.5);
        }
    }
}

lp_an_instante lp_an_en(double ms)
{
    const lp_conectando_mov m = lp_conectando_en(LP_CONECTANDO_INICIO_MS + ms);
    lp_an_instante a = { .halo = lp_conectando_halo(ms), .borde = m.borde };

    for (int i = 0; i < LP_ANILLOS; i++) {
        /* El que aún no ha salido espera en el orbe: así no cruza la pantalla al volver a empezar. */
        a.escala[i] = m.se_ve[i] ? m.radio[i] / LP_CONECTANDO_ORBE : 1;
        a.luz[i] = m.luz[i];
    }
    return a;
}

lp_an_instante lp_an_acaba(double ms0, double ms)
{
    const double ciclo = lp_conectando_ciclo();
    lp_an_instante a = lp_an_en(ms0 + ms);

    if (!(floor(ms0 / ciclo) == floor((ms0 + ms) / ciclo))) {
        a.borde = 0;
        for (int i = 0; i < LP_ANILLOS; i++) {
            a.luz[i] = 0;
            a.escala[i] = 1;
        }
    }
    return a;
}
