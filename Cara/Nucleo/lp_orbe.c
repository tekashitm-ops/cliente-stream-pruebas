#include "lp_orbe.h"
#include "lp_movimiento.h"

#include <math.h>

/* conectando.juego.entra, nº 6 [T]. La luz y el círculo salen iguales en la segunda toma (nº 2). */
#define TEXTOS_HASTA 162.0
#define BARRA_DESDE 11.0
#define BARRA_HASTA 104.0
#define JUEGO_DESDE 362.0
#define JUEGO_HASTA 674.0
#define CONTORNO_DESDE 1366.0
#define CONTORNO_HASTA 1540.0
#define LUZ_SALE 1677.0
#define LUZ_GRADOS 952.0 /* los que ha andado al cabo de un segundo */
#define LUZ_CURVA 1.55
#define CRECE_DESDE 2607.0
#define CRECE_PUNTOS 55.0 /* los que ha crecido a los 100 ms; va con el cuadrado */

/* [APROX]: mirado en la misma toma, sin medir. */
#define CONTORNO_BAJA 1925.0
#define CONTORNO_ACABA 2600.0
#define ARO_DESDE 2050.0
#define ARO_HASTA 2550.0
#define COLA_MS 140.0    /* lo que tarda en apagarse el blanco por donde ha pasado */

/* juego.sale, nº 10 [T]. */
#define ENCOGE 931.0
#define HALO_DESDE 901.0
#define HALO_HASTA 1271.0
#define ESTRELLAS_DESDE 1699.0
#define ESTRELLAS_HASTA 2006.0
#define BARRA_VUELVE 2340.0 /* [C, nº 10] la barra de estado sale antes que lo demás (docs/critico/lote-menu-orbe.md, 6) */
#define BARRA_ENTERA 2440.0
#define PANTALLA_DESDE 2448.0
#define PANTALLA_HASTA 2537.0
#define PANTALLA_CRECE_DESDE 2404.0 /* [C, nº 10] crece como una página de los ajustes (lp_pagina_cambia); al verse ya va empezada */
#define PANTALLA_CRECE_MS 150.0
#define PANTALLA_CRECE_ESCALA 0.91

const double lp_or_colas[LP_OR_COLAS] = { 16, 45, 100, 180 };

static double tramo(double ms, double desde, double hasta)
{
    if (!(ms > desde)) /* también lo que no es un número */
        return 0;
    return ms >= hasta ? 1 : (ms - desde) / (hasta - desde);
}

static double giro(double ms)
{
    return ms > LUZ_SALE ? LUZ_GRADOS * pow((ms - LUZ_SALE) / 1000, LUZ_CURVA) : 0;
}

static double fuera(double esquina)
{
    return esquina > LP_OR_RADIO ? esquina - LP_OR_RADIO : 0; /* tampoco vale lo que no es un número */
}

double lp_or_entra_dura(double esquina)
{
    return CRECE_DESDE + 100 * sqrt(fuera(esquina) / CRECE_PUNTOS);
}

/* Entre el dibujo de cola más corta y el siguiente, en línea recta. */
static void repartir(double cola, double colas[LP_OR_COLAS])
{
    for (int i = 0; i < LP_OR_COLAS; i++)
        colas[i] = 0;
    if (cola <= lp_or_colas[0]) {
        colas[0] = cola / lp_or_colas[0];
        return;
    }
    for (int i = 1; i < LP_OR_COLAS; i++) {
        if (cola <= lp_or_colas[i]) {
            const double u = (cola - lp_or_colas[i - 1]) / (lp_or_colas[i] - lp_or_colas[i - 1]);
            colas[i - 1] = 1 - u;
            colas[i] = u;
            return;
        }
    }
    colas[LP_OR_COLAS - 1] = 1;
}

lp_or_instante lp_or_entra(double ms, double esquina)
{
    lp_or_instante v = { .halo = 1, .radio = LP_OR_RADIO };
    const double crece = ms > CRECE_DESDE ? (ms - CRECE_DESDE) / 100 : 0;

    v.textos = 1 - tramo(ms, 0, TEXTOS_HASTA);
    v.barra = 1 - tramo(ms, BARRA_DESDE, BARRA_HASTA);
    v.orbe = 1 - tramo(ms, JUEGO_DESDE, JUEGO_HASTA);
    v.contorno = tramo(ms, CONTORNO_DESDE, CONTORNO_HASTA) * (1 - tramo(ms, CONTORNO_BAJA, CONTORNO_ACABA));
    v.aro = tramo(ms, ARO_DESDE, ARO_HASTA);
    v.giro = giro(ms);
    repartir(v.giro - giro(ms - COLA_MS), v.colas);
    v.radio += CRECE_PUNTOS * crece * crece;
    v.fin = ms >= lp_or_entra_dura(esquina);
    return v;
}

double lp_or_sale_dura(void)
{
    return PANTALLA_DESDE;
}

lp_or_instante lp_or_sale(double ms, double esquina)
{
    const double queda = 1 - tramo(ms, 0, ENCOGE);
    lp_or_instante v = { .halo = 1 - tramo(ms, HALO_DESDE, HALO_HASTA) };

    v.aro = v.halo; /* [APROX]: se va con el halo */
    v.orbe = tramo(ms, ESTRELLAS_DESDE, ESTRELLAS_HASTA);
    v.barra = tramo(ms, BARRA_VUELVE, BARRA_ENTERA);
    v.radio = LP_OR_RADIO + fuera(esquina) * queda * queda * queda;
    v.fin = ms >= PANTALLA_DESDE;
    return v;
}

double lp_or_vuelve_dura(void)
{
    return PANTALLA_HASTA - PANTALLA_DESDE;
}

double lp_or_vuelve_escala(double ms)
{
    const double u = (ms + PANTALLA_DESDE - PANTALLA_CRECE_DESDE) / PANTALLA_CRECE_MS;
    return PANTALLA_CRECE_ESCALA + (1 - PANTALLA_CRECE_ESCALA) * lp_curva_en(LP_CURVA_EASE_OUT, u);
}

double lp_or_vuelve_escala_dura(void)
{
    return PANTALLA_CRECE_DESDE + PANTALLA_CRECE_MS - PANTALLA_DESDE;
}

/* --- Chispas. [APROX] entero: cuántas, cuánto duran y hasta dónde llegan está mirado en las tres tomas, sin medir. --- */

#define CHISPA_DESDE 1700.0
#define CHISPA_HASTA 2500.0

/* De 0 a 1, siempre el mismo para la misma chispa. */
static double azar(size_t cual, unsigned para)
{
    unsigned n = (unsigned)(cual % LP_OR_CHISPAS) * 2654435761u + para * 40503u + 12345u;
    n ^= n >> 15;
    n *= 2246822519u;
    n ^= n >> 13;
    return (n % 10007u) / 10007.0;
}

void lp_or_chispa_vida(size_t cual, double *nace, double *muere)
{
    const double sitio = ((double)(cual % LP_OR_CHISPAS) + azar(cual, 1)) / LP_OR_CHISPAS;
    *nace = CHISPA_DESDE + (CHISPA_HASTA - CHISPA_DESDE) * sitio;
    *muere = *nace + 350 + 300 * azar(cual, 2);
}

lp_or_chispa lp_or_chispa_en(size_t cual, double ms)
{
    double nace, muere;
    lp_or_chispa_vida(cual, &nace, &muere);
    const double u = tramo(ms, nace, muere), sale = 1 - (1 - u) * (1 - u);
    const double grados = giro(nace) - 30 * azar(cual, 3) + (15 + 25 * azar(cual, 4)) * sale;
    const double lejos = LP_OR_RADIO * (0.99 + 0.05 * azar(cual, 5)) + (15 + 75 * azar(cual, 6)) * sale;
    const double a = (grados - 90) * acos(-1.0) / 180;

    return (lp_or_chispa){ .x = lejos * cos(a), .y = lejos * sin(a), .angulo = fmod(grados + 20, 360),
                           .luz = u <= 0 || u >= 1 ? 0 : fmin(u / 0.08, 1) * pow(1 - u, 1.2) };
}
