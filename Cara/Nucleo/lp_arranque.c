#include "lp_arranque.h"
#include "lp_movimiento.h"

#include <math.h>

typedef struct {
    double ms, v;
} punto;

/* Entre los puntos leídos, en línea recta. Antes del primero y después del último, lo que ellos digan. */
static double leer(const punto *p, size_t n, double ms)
{
    if (!(ms > p[0].ms)) /* también lo que no es un número */
        return p[0].v;
    for (size_t i = 1; i < n; i++)
        if (ms < p[i].ms)
            return p[i - 1].v + (p[i].v - p[i - 1].v) * (ms - p[i - 1].ms) / (p[i].ms - p[i - 1].ms);
    return p[n - 1].v;
}
#define LEER(tabla, ms) leer(tabla, sizeof(tabla) / sizeof(tabla)[0], ms)

static double tramo(double ms, double desde, double hasta)
{
    if (!(ms > desde))
        return 0;
    return ms >= hasta ? 1 : (ms - desde) / (hasta - desde);
}

/* --- Del logo a una página, nº 2 [C]: docs/diseno/e6.md, 3 --- */

#define PAGINA_ENTRA 330.0
#define LOGO_ESPERA 120.0
#define LOGO_SE_VA 230.0
#define ESCRITO_ENTRA 450.0
#define ESCRITO_ENTERO 580.0 /* [APROX] */

lp_ar_primera lp_ar_a_la_pagina(double ms)
{
    return (lp_ar_primera){
        .logo = 1 - tramo(ms, LOGO_ESPERA, LOGO_ESPERA + LOGO_SE_VA),
        .fondo = tramo(ms, 0, PAGINA_ENTRA),
        .encima = 1 - tramo(ms, ESCRITO_ENTRA, ESCRITO_ENTERO),
        .fin = ms >= ESCRITO_ENTERO,
    };
}

/* --- El logo se va, A2 [una sola toma]: docs/diseno/e6.md, 3 --- */

static const punto LOGO_LUZ[] = { { 0, 1 }, { 17, 0.75 }, { 33, 0.35 }, { 50, 0.10 }, { LP_AR_LOGO_SALE, 0 } };
#define FONDO_ENTRA 33.0
#define GOLPE_DESDE 125.0 /* el resplandor sale de golpe, en un fotograma */
#define GOLPE_ENTERO 133.0
#define GOLPE_SALE 165.0
#define GOLPE_FIN 330.0

lp_ar_adios lp_ar_deja_el_logo(double ms)
{
    const double queda = 1 - tramo(ms, GOLPE_SALE, GOLPE_FIN);
    return (lp_ar_adios){
        .logo = LEER(LOGO_LUZ, ms),
        .fondo = tramo(ms, 0, FONDO_ENTRA) * queda,
        .resplandor = tramo(ms, GOLPE_DESDE, GOLPE_ENTERO) * queda,
        .fin = ms >= GOLPE_FIN,
    };
}

/* --- Despertar: desbloqueo.circulo.entra y desbloqueo.entra, nº 1 [T] --- */

#define BARRA_HASTA 34.0
#define PUNTO_NACE 343.0
#define PUNTO_CRECE 223.0
#define TEXTOS_DESDE 1048.0
#define TEXTOS_HASTA 1465.0

static const punto RESPLANDOR[] = { { 383, 0 }, { 400, 0.02 }, { 417, 0.06 }, { 433, 0.15 }, { 450, 0.28 }, { 467, 0.47 },
                                    { 483, 0.63 }, { 500, 0.76 }, { 517, 0.87 }, { 533, 0.94 }, { 550, 0.97 }, { 583, 1 } };
static const punto CALADO[] = { { 617, 0 }, { 633, 0.03 }, { 650, 0.06 }, { 667, 0.12 }, { 683, 0.20 }, { 700, 0.31 },
                                { 717, 0.46 }, { 733, 0.57 }, { 750, 0.65 }, { 767, 0.71 }, { 783, 0.80 }, { 800, 0.85 },
                                { 833, 0.94 }, { 867, 1 } };
static const punto ANILLO[] = { { 700, 75 }, { 733, 77 }, { 767, 80 }, { 800, 84 }, { 833, 89 }, { 867, 94 }, { 900, 100 },
                                { 933, 107 }, { 967, 115 }, { 1000, 123 }, { 1033, 131 }, { 1067, 141 }, { 1100, 151 },
                                { 1133, 160 }, { 1167, 168 }, { 1200, 176 } };
static const punto ANILLO_LUZ[] = { { 683, 0 }, { 717, 1 }, { 750, 0.98 }, { 783, 0.94 }, { 800, 0.86 }, { 833, 0.76 },
                                    { 867, 0.64 }, { 900, 0.57 }, { 933, 0.46 }, { 967, 0.40 }, { 1000, 0.31 },
                                    { 1033, 0.25 }, { 1067, 0.18 }, { 1100, 0.12 }, { 1133, 0.07 }, { 1167, 0.04 },
                                    { 1200, 0 } };

lp_ar_despierto lp_ar_despierta(double ms)
{
    const double calado = LEER(CALADO, ms);
    return (lp_ar_despierto){
        .barra = tramo(ms, 0, BARRA_HASTA),
        .mancha = ms > PUNTO_NACE ? 1 - calado : 0,
        .mancha_radio = LP_AR_MANCHA * lp_curva_en(LP_CURVA_EASE_IN_OUT, (ms - PUNTO_NACE) / PUNTO_CRECE),
        .resplandor = LEER(RESPLANDOR, ms),
        .circulo = calado,
        .anillo = LEER(ANILLO_LUZ, ms),
        .anillo_radio = LEER(ANILLO, ms),
        .textos = lp_curva_en(LP_CURVA_EASE_OUT, (ms - TEXTOS_DESDE) / (TEXTOS_HASTA - TEXTOS_DESDE)),
        .fin = ms >= TEXTOS_HASTA,
    };
}

/* --- Desbloquear: desbloqueo.circulo.sale y desbloqueo.sale, nº 1 [T] --- */

#define SALEN_DESDE 100.0 /* los textos, desde que se mueve el círculo */
#define SALEN_HASTA 260.0
#define RESPLANDOR_DESDE 705.0 /* [C] y A2 */
#define RESPLANDOR_SALE 100.0  /* A2: lo que tarda en irse cuando detrás va el orbe */

static const punto MENGUA[] = { { 17, LP_AR_CIRCULO }, { 50, 69.8 }, { 67, 68.7 }, { 83, 66 }, { 100, 62.7 }, { 117, 57.7 }, { 133, 51 },
                                { 150, 43 }, { 167, 32 }, { 200, 14 }, { 233, 6 } }; /* desde 167, [APROX]: ya no hay borde */
static const punto MENGUA_LUZ[] = { { 50, 1 }, { 67, 0.99 }, { 83, 0.96 }, { 100, 0.93 }, { 117, 0.88 }, { 133, 0.80 },
                                    { 150, 0.69 }, { 167, 0.56 }, { 183, 0.41 }, { 200, 0.28 }, { 217, 0.18 }, { 233, 0.12 },
                                    { 250, 0.05 }, { 267, 0 } };

lp_ar_suelto lp_ar_desbloquea(double ms)
{
    return (lp_ar_suelto){
        .circulo = LEER(MENGUA_LUZ, ms),
        .radio = LEER(MENGUA, ms),
        .borroso = tramo(ms, 33, 150), /* [APROX] */
        .textos = 1 - tramo(ms, SALEN_DESDE, SALEN_HASTA),
        .resplandor = 1 - tramo(ms, RESPLANDOR_DESDE, RESPLANDOR_DESDE + RESPLANDOR_SALE),
        .fin = ms >= RESPLANDOR_DESDE + RESPLANDOR_SALE,
    };
}

/* --- El orbe se forma: arranque.orbe.circulo y arranque.orbe.textos, nº 2 [T] --- */

#define AYUDA_DURA 135.0 /* desde LP_AR_LETRAS, como los que siguen [T] */
#define BARRA_ENTRA 80.0
#define BARRA_ENTERA 169.0
#define CUERPO_ENTRA 226.0
#define CUERPO_ENTERO 327.0
#define PESTANAS_ENTRAN 270.0 /* [C] */
#define PESTANAS_ENTERAS 300.0

static const punto RADIO[] = { { 0, 24 }, { 67, 46 }, { 133, 68 }, { 167, 78 }, { 200, 86 }, { 233, 96 }, { 267, 108 }, { 300, 121 },
                               { 333, 136 }, { 367, 150 }, { 400, 160 }, { 433, 166 }, { 467, 173 }, { 500, 184 }, { 533, 196 },
                               { 567, 208 }, { 600, 220 }, { 633, 231 }, { 667, 242 }, { 700, 253 }, { 733, 264 }, { 767, 274 },
                               { 800, 284 }, { 833, 293 }, { 867, 302 }, { 900, 310 }, { 933, 318 }, { 967, 325 }, { 1000, 332 },
                               { 1033, 338 }, { 1067, 343 }, { 1100, 347 }, { 1133, 351 }, { 1167, 354 }, { 1200, 355.4 },
                               { 1233, LP_AR_ORBE } };
static const punto GIRO[] = { { 0, 180 }, { 100, 215 }, { 167, 250 }, { 233, 293 }, { 300, 344 }, { 367, 394 }, { 433, 446 },
                              { 500, 496 }, { 567, 548 }, { 633, 599 }, { 700, 646 }, { 767, 690 }, { 833, 732 }, { 900, 771 },
                              { 967, 805 }, { 1033, 835 } };
/* Cuánto va la cabeza por delante de lo que lee la herramienta: lo leído a ojo en docs/diseno/e6.md, 6, a igual radio. */
#define PUNTA 6.0

static double cabeza(double ms)
{
    return LEER(GIRO, ms) + PUNTA;
}

/* Lo que mide lo blanco: el aro, 20 puntos a los 1000 ms, 14 a los 1200, 9 a los 1635 y 6,5 a los 2000 [C, nº 2]. */
static const punto GRUESO[] = { { 850, 0 }, { 960, 1 }, { 1000, 1 }, { 1200, 0.55 }, { 1635, 0.19 }, { 2000, 0 } };
static const punto ARO_LUZ[] = { { 2000, 1 }, { 2033, 0.98 }, { 2067, 0.95 }, { 2133, 0.86 }, { 2200, 0.80 }, { 2233, 0.71 },
                                 { 2267, 0.65 }, { 2300, 0.59 }, { 2333, 0.46 }, { 2367, 0.33 }, { 2400, 0.21 }, { 2433, 0.13 },
                                 { 2467, 0.07 }, { 2533, 0.02 }, { 2600, 0 } };
static const punto INUNDA[] = { { 595, 0 }, { 633, 0.13 }, { 667, 0.22 }, { 700, 0.32 }, { 733, 0.40 }, { 800, 0.51 },
                                { 867, 0.58 }, { 933, 0.64 }, { 1000, 0.73 }, { 1067, 0.79 }, { 1133, 0.86 }, { 1200, 0.94 },
                                { 1267, 0.98 }, { 1333, 1 } };
static const punto RETIRA[] = { { 2400, 1 }, { 2433, 0.95 }, { 2467, 0.88 }, { 2500, 0.80 }, { 2533, 0.67 }, { 2567, 0.56 },
                                { 2600, 0.42 }, { 2633, 0.23 }, { 2667, 0.04 }, { 2683, 0 } };

/* [C, nº 2] De lo que mide lo blanco por detrás de la cabeza a los 150, 300, 500, 700 y 900 ms. */
const lp_ar_cola lp_ar_colas[LP_AR_COLAS] = { { 70, 120 }, { 130, 110 }, { 215, 74 }, { 290, 44 }, { 350, 26 } };
static const double COLA_MS[LP_AR_COLAS] = { 150, 300, 500, 700, 900 };
#define LUZ_SALE 60.0    /* [APROX] */
#define LUZ_FUNDE 900.0  /* se funde con el aro, a unos 95 grados */
#define LUZ_ACABA 1000.0

/* La siguiente sale del todo antes de que se vaya la de antes: con las dos a medias, la luz se apagaría. */
static void repartir(double ms, double luz, double colas[LP_AR_COLAS])
{
    for (int i = 0; i < LP_AR_COLAS; i++) {
        const double sale = i > 0 ? tramo(ms, COLA_MS[i - 1], (COLA_MS[i - 1] + COLA_MS[i]) / 2) : 1;
        const double se_va = i + 1 < LP_AR_COLAS ? tramo(ms, (COLA_MS[i] + COLA_MS[i + 1]) / 2, COLA_MS[i + 1]) : 0;
        colas[i] = luz * fmin(sale, 1 - se_va);
    }
}

double lp_ar_orbe_dura(void)
{
    return LP_AR_LETRAS + CUERPO_ENTERO;
}

lp_ar_orbe lp_ar_forma(double ms)
{
    const double aro = LEER(ARO_LUZ, ms), retira = LEER(RETIRA, ms), texto = ms - LP_AR_LETRAS;
    lp_ar_orbe v = {
        .radio = LEER(RADIO, ms),
        .giro = cabeza(ms),
        .grueso = LEER(GRUESO, ms) * aro,
        .fino = tramo(ms, 450, 960) * aro, /* [APROX] cuándo sale: la luz lo va dejando detrás */
        .nube = tramo(ms, 25, 150) * (1 - tramo(ms, 380, 700)), /* [APROX] esta y las cuatro que siguen */
        .corona = tramo(ms, 300, 620) * retira,
        .dentro = tramo(ms, 450, 800) * (1 - tramo(ms, 2050, 2600)),
        .tapa = 1 - tramo(ms, 420, 640),
        .inunda = LEER(INUNDA, ms),
        .pagina = retira,
        .ayuda = tramo(texto, 0, AYUDA_DURA),
        .barra = tramo(texto, BARRA_ENTRA, BARRA_ENTERA),
        .cuerpo = tramo(texto, CUERPO_ENTRA, CUERPO_ENTERO),
        .pestanas = tramo(texto, PESTANAS_ENTRAN, PESTANAS_ENTERAS),
        .fin = ms >= lp_ar_orbe_dura(),
    };
    repartir(ms, tramo(ms, 0, LUZ_SALE) * (1 - tramo(ms, LUZ_FUNDE, LUZ_ACABA)), v.colas);
    return v;
}

/* --- Chispas [APROX] --- */

#define CHISPA_DESDE 90.0
#define CHISPA_HASTA 860.0

/* De 0 a 1, siempre el mismo para la misma chispa. */
static double azar(size_t cual, unsigned para)
{
    unsigned n = (unsigned)(cual % LP_AR_CHISPAS) * 2654435761u + para * 40503u + 777u;
    n ^= n >> 15;
    n *= 2246822519u;
    n ^= n >> 13;
    return (n % 10007u) / 10007.0;
}

void lp_ar_chispa_vida(size_t cual, double *nace, double *muere)
{
    const double sitio = ((double)(cual % LP_AR_CHISPAS) + azar(cual, 1)) / LP_AR_CHISPAS;
    *nace = CHISPA_DESDE + (CHISPA_HASTA - CHISPA_DESDE) * sitio;
    *muere = *nace + 200 + 260 * azar(cual, 2);
}

/* Salen de por donde acaba de pasar la luz y se van hacia fuera; alguna, hacia dentro. */
lp_ar_chispa lp_ar_chispa_en(size_t cual, double ms)
{
    double nace, muere;
    lp_ar_chispa_vida(cual, &nace, &muere);
    const double u = tramo(ms, nace, muere), sale = 1 - (1 - u) * (1 - u);
    const double grados = cabeza(nace) - 18 - 60 * azar(cual, 3) - 14 * sale;
    const double fuera = azar(cual, 4) < 0.75 ? 1 : -0.7;
    const double lejos = LEER(RADIO, nace) + fuera * (6 + (30 + 90 * azar(cual, 5)) * sale);
    const double a = (grados - 90) * acos(-1.0) / 180;

    return (lp_ar_chispa){ .x = lejos * cos(a), .y = lejos * sin(a), .angulo = fmod(grados - 90 - 25 * fuera, 360),
                           .luz = u <= 0 || u >= 1 ? 0 : fmin(u / 0.1, 1) * pow(1 - u, 1.1) };
}

/* --- La barra de espera: arranque.barra, nº 7 [T]. De 803 a 1119 --- */

static const punto DERECHA[] = { { 0, 0.05 }, { 33, 0.08 }, { 67, 0.10 }, { 100, 0.16 }, { 133, 0.26 }, { 167, 0.51 },
                                 { 200, 0.71 }, { 234, 0.81 }, { 267, 0.87 }, { 300, 0.92 }, { 334, 0.94 }, { 400, 0.98 },
                                 { 467, 1 } };
static const punto IZQUIERDA[] = { { 634, 0 }, { 701, 0.01 }, { 767, 0.02 }, { 801, 0.03 }, { 834, 0.06 }, { 868, 0.19 },
                                   { 901, 0.47 }, { 934, 0.77 }, { 968, 0.90 }, { 985, 1 } };

/* Al apagar, nº 17 [APROX]; los primeros 100 ms, también A2. De 847 a 1073. */
static const punto APAGA_DERECHA[] = { { 0, 0 }, { 30, 0.10 }, { 70, 0.17 }, { 110, 0.27 }, { 150, 0.38 }, { 190, 0.51 },
                                       { 230, 0.65 }, { 270, 0.74 }, { 310, 0.80 }, { 390, 0.85 }, { 470, 0.92 },
                                       { 550, 0.97 }, { 630, 1 } };
static const punto APAGA_IZQUIERDA[] = { { 230, 0 }, { 270, 0.02 }, { 350, 0.04 }, { 390, 0.09 }, { 430, 0.12 }, { 470, 0.24 },
                                         { 510, 0.33 }, { 550, 0.43 }, { 630, 0.54 }, { 710, 0.63 }, { 790, 0.67 },
                                         { 870, 0.77 }, { 950, 0.83 }, { 1070, 0.92 } }; /* el último, a ojo: ya no hay luz */
static const punto APAGA_LUZ[] = { { 630, 1 }, { 710, 0.94 }, { 790, 0.75 }, { 870, 0.50 }, { 950, 0.28 }, { 1070, 0 } };

lp_ar_espera lp_ar_barra(double ms, bool apagando)
{
    const double t = ms > 0 && isfinite(ms) ? fmod(ms, apagando ? LP_AR_VUELTA_APAGA : LP_AR_VUELTA) : 0;
    if (apagando)
        return (lp_ar_espera){ LEER(APAGA_IZQUIERDA, t), LEER(APAGA_DERECHA, t), LEER(APAGA_LUZ, t) };
    return (lp_ar_espera){ LEER(IZQUIERDA, t), LEER(DERECHA, t), 1 };
}

double lp_ar_logo_falta(double ms)
{
    if (!(ms > 0))
        return LP_AR_LOGO_DURA;
    return ms < LP_AR_LOGO_DURA ? LP_AR_LOGO_DURA - ms : 0;
}

/* --- Apagar: hasta la barra, A2; el final, nº 17 [APROX] --- */

#define APAGA_ESPERA 235.0
#define APAGA_NEGRO 1960.0
#define REINICIA_NEGRO 380.0 /* A2 */
#define APAGA_SE_VA 40.0

static double negro(bool reinicia)
{
    return reinicia ? REINICIA_NEGRO : APAGA_NEGRO;
}

double lp_ar_apaga_dura(bool reinicia)
{
    return negro(reinicia) + APAGA_SE_VA;
}

lp_ar_apagado lp_ar_apaga(double ms, bool reinicia)
{
    const double queda = 1 - tramo(ms, negro(reinicia), lp_ar_apaga_dura(reinicia));
    return (lp_ar_apagado){
        .barra = queda,
        .texto = tramo(ms, 210, 315) * queda,
        .pagina = tramo(ms, 240, 590) * queda,
        .espera = ms == ms ? ms - APAGA_ESPERA : -APAGA_ESPERA,
        .fin = ms >= lp_ar_apaga_dura(reinicia),
    };
}

/* --- El panel, A2: docs/diseno/e6.md, 7 --- */

#define PANEL_ENTRA 30.0
#define VELO_DESDE 5.0
#define VELO_HASTA 60.0
#define PANEL_SALE 145.0
#define CIRCULO_SE_APAGA 56.0

lp_ar_panel_mov lp_ar_panel_entra(double ms)
{
    return (lp_ar_panel_mov){ tramo(ms, 0, PANEL_ENTRA), tramo(ms, VELO_DESDE, VELO_HASTA), ms >= VELO_HASTA };
}

lp_ar_panel_mov lp_ar_panel_sale(double ms)
{
    const double queda = 1 - tramo(ms, 0, PANEL_SALE);
    return (lp_ar_panel_mov){ queda, queda, ms >= PANEL_SALE };
}

double lp_ar_panel_apaga(double ms)
{
    return 1 - tramo(ms, 0, CIRCULO_SE_APAGA);
}

double lp_ar_panel_apaga_dura(void)
{
    return CIRCULO_SE_APAGA;
}

lp_ar_eleccion lp_ar_panel_mover(lp_ar_eleccion foco, lp_dir dir)
{
    return (lp_ar_eleccion)lp_foco_mover((size_t)foco, LP_AR_ELECCIONES, 1, dir);
}
