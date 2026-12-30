#include "lp_movimiento.h"

#include <math.h>
#include <stddef.h>

/* Cada número lleva al lado su sitio en la tabla. No se redondean ni se cambian a mano. */

/* menu-rapido: el panel. De las dos entradas, la toma mejor calibrada (la otra da 253). */
#define PANEL_FUERA 1920.0       /* borde derecho del lienzo */
#define PANEL_DENTRO 1216.24     /* menu-rapido.panel.borde-izquierdo */
#define PANEL_ENTRA_MS 258.0     /* menu-rapido.entrada: duracion_ms */
#define PANEL_SALE_MS 261.0      /* menu-rapido.salida: duracion_ms */

/* menu-rapido: el contenido. La espera cambia de una toma a otra (40, 52 y 153): parece lo que tarda en cargar. Las dos
 * son de la toma más reciente (26-dic-2026), jugando. */
#define CONTENIDO_ESPERA_MS 52.0 /* menu-rapido.entrada.mas-reciente: espera_ms, del panel parado al 10 % */
#define CONTENIDO_ENTRA_MS 69.0  /* menu-rapido.entrada.mas-reciente: contenido_10_80_ms */
#define CONTENIDO_SALE_MS 75.0   /* menu-rapido.salida: contenido_10_80_ms */
#define CONTENIDO_ANTES_MS 18.0  /* menu-rapido.salida: espera_ms, del 10 % a que arranca el panel */

/* El foco del menú (docs/diseno/e3.md, punto 5): la media de las dos tomas, desde que se apaga el anillo viejo. */
#define DESTELLO_10_MS 13.5      /* [C] */
#define DESTELLO_90_MS 71.5      /* [C] */
#define DESTELLO_CIMA_MS 107.0   /* [C] */
#define DESTELLO_BAJA_50_MS 166.5 /* [C] */
#define DESTELLO_BAJA_10_MS 237.0 /* [C] */
#define FOCO_10_MS 125.0         /* [C] */
#define FOCO_50_MS 152.5         /* [C] */
#define FOCO_90_MS 190.0         /* [C] */
#define DESTELLO_CORRE 17.0      /* [C] puntos */
#define DESTELLO_LLEGA_MS 190.0  /* [C] en línea recta */

/* El foco de una carátula a la de al lado (docs/diseno/juegos.md, 13), desde que se apaga el anillo viejo. La luz sube y
 * baja como el destello del menú: en la fuente se separan menos de un fotograma. */
#define CARATULA_VIEJA_50_MS 45.0  /* [C] */
#define CARATULA_VIEJA_10_MS 100.0 /* [C] */
#define CARATULA_NUEVA_10_MS 60.0  /* [C] */
#define CARATULA_NUEVA_50_MS 95.0  /* [C] */
#define CARATULA_NUEVA_90_MS 145.0 /* [C] */
#define CARATULA_ANILLO_10_MS 120.0 /* [C] */
#define CARATULA_ANILLO_50_MS 150.0 /* [C] */
#define CARATULA_ANILLO_90_MS 210.0 /* [C] */
#define CARATULA_CORRE 52.0        /* [C] puntos; tarda lo mismo que el destello del menú */

/* El foco al tope de la lista (e3.md, 5). Medido hacia arriba; hacia abajo, en espejo [APROX]. */
#define TOPE_DESTELLO_92_MS 58.0 /* [C] */
#define TOPE_DESTELLO_50_MS 91.0 /* [C] */
#define TOPE_DESTELLO_10_MS 171.0 /* [C] */
#define TOPE_ANILLO_10_MS 75.0   /* [C] */
#define TOPE_ANILLO_50_MS 103.0  /* [C] */
#define TOPE_ANILLO_90_MS 125.0  /* [C] */
#define TOPE_CORRE 11.7          /* [C] puntos; tarda lo mismo que el otro */

/* La luz que cruza la tarjeta con foco (e3.md, 5). */
#define LUZ_DURA_MS 950.0        /* [C] */
#define LUZ_PRIMERA_MS 4640.0    /* [C] desde que se abre el menú; desde un cambio de foco, lo mismo [APROX] */
#define LUZ_CADA_MS 8700.0       /* [APROX] de una a la siguiente: hay un corte de montaje entre las dos que se ven */

/* La lista del menú (e3.md, 3.4 y 5). */
#define LISTA_CENTRO 581.5       /* [C] */
#define LISTA_FRENO_MS 40.0      /* [C] */
#define LISTA_HUECO 28.0         /* [APROX] lo que queda bajo la última tarjeta: propuesto, igual que entre dos */
#define LISTA_QUIETA 0.05        /* [APROX] a menos de esto ya ha llegado: no se ve */

/* El paso a un panel (e3.md, 5). */
#define PASO_SALE_MS 57.5        /* [C] del 90 al 10 % */
#define PASO_ESPERA_MS 50.0      /* [APROX] la más corta de las vistas; se cuenta desde que lo viejo no se ve */
#define PASO_RECORRIDO 44.0      /* [C] */
#define PASO_ENTRA_MS 243.0      /* [C] */
#define PASO_LUZ_MS 68.0         /* [C] del 10 al 80 % */

/* Las páginas de ajustes y sus diálogos (docs/diseno/e4.md, punto 6). */
#define PAGINA_SALE_MS 115.0     /* [C] entre 100 y 130; la curva, [APROX] */
#define PAGINA_SALE_HASTA 0.92   /* [C] */
#define PAGINA_ENTRA_DESDE 0.91  /* [C] */
#define PAGINA_ENTRA_MS 150.0    /* [C] ease-out */
#define PAGINA_LUZ_MS 133.0      /* [C] */
#define JUGANDO_APAGA_MS 125.0   /* [C] del 90 al 10 %; en línea recta [APROX] */
#define JUGANDO_CRECE_DESDE 0.92 /* [C] */
#define JUGANDO_CRECE_MS 130.0   /* [C] en unos; la curva y la luz, como las de una página [APROX] */
#define FUNDE_MS 200.0           /* [C] al dejarlos, fuera del juego; en los demás sentidos, lo mismo [APROX] */
#define MARCA_VIEJA { 1, 0.33, 0 } /* [C] un valor por fotograma, como las dos siguientes */
#define MARCA_CRECE { 0, 0, 0.47, 0.60, 0.80, 0.90, 0.99, 1 } /* [C] */
#define MARCA_SENAL { 0, 0.10, 0.27, 0.39, 0.51, 0.81, 0.94, 1 } /* [C] */
#define MARCA_SENAL_MS 117.0     /* [C] cuándo empieza */
#define MARCA_ESPERA_MS 233.0    /* [C] */
#define INTERRUPTOR_MS 100.0     /* [C] a velocidad constante */
#define INTERRUPTOR_COLOR_MS 22.0 /* [C] cuándo empieza a cambiar */
#define INTERRUPTOR_TINE_MS 58.0 /* [C] */
#define VELO_MS 85.0             /* [C] */
#define FRANJA_MS 200.0          /* [C] a velocidad constante */
#define BARRA_SALE_MS 220.0      /* [C] */
#define BARRA_QUEDA_MS 3000.0    /* [APROX] a los 2,8 s sigue puesta; cuándo se va, sin fuente */

/* Cambiar de pestaña (docs/diseno/juegos.md, 9). Las listas, un valor por fotograma de 60. */
#define PESTANA_ESPERA_MS 33.0   /* [C] del salto del círculo a que se mueve lo viejo */
#define PESTANA_SALE_DX { 0, 1, 4, 12, 22, 39, 59, 88, 190 } /* [C] puntos; la media de dos tomas */
#define PESTANA_SALE_LUZ { 1, 1, 1, 0.99, 0.97, 0.94, 0.83, 0.63, 0.26, 0.07, 0 } /* [C] */
#define PESTANA_LLEGA_MS 167.0   /* [C] cuando de lo viejo queda un cuarto */
#define PESTANA_LLEGA_DX { 139, 139, 100, 73, 53, 37, 25, 15, 7, 2, 0 } /* [C] una toma */
#define PESTANA_LLEGA_LUZ { 0.08, 0.37, 0.60, 0.74, 0.82, 0.87, 0.91, 0.95, 0.98, 0.99, 1 } /* [C] */
#define CONECTAR_10_MS 310.0     /* [C] */
#define CONECTAR_90_MS 442.0     /* [C] */

/* El orbe al cambiar de pestaña: cuánto está desenfocado, de 0 a 1, un valor por fotograma desde que salta el círculo
 * (docs/medidas/tabla.json: orbe.enfoca y orbe.desenfoca). Los primeros de ENFOCA_U, con la página de Juegos encima, no
 * se ven [APROX]. */
#define ENFOCA_U { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0.82, 0.78, 0.75, 0.72, 0.67, 0.56, 0.53, 0.49, 0.44, 0.37, 0.37, 0.34, 0.31, 0.21, 0.2, 0.17, 0.14, 0.12, 0.1, 0.1, 0.1, 0.07, 0 } /* [C] */
#define DESENFOCA_U { 0, 0.09, 0.22, 0.22, 0.22, 0.22, 0.27, 0.27, 0.31, 0.31, 0.32, 0.32, 0.35, 0.35, 0.37, 0.37, 0.37, 0.38, 0.4, 0.4, 0.42, 0.42, 0.44, 0.45, 0.46, 0.46, 0.48, 0.5, 0.5, 0.53, 0.56, 0.56, 0.57, 0.6, 0.63, 0.64, 0.68, 0.72, 0.85, 0.86, 1 } /* [C] */

/* Volver de un panel al menú (menu-rapido.panel.vuelve, una toma): lo viejo se apaga, y lo nuevo se enciende después,
 * las dos quietas. Un valor por fotograma. */
#define VUELTA_SALE_LUZ { 1, 0.89, 0.77, 0.61, 0.4, 0.24, 0.12, 0 } /* [C] */
#define VUELTA_LLEGA_MS 217.0        /* llega_ms */
#define VUELTA_LLEGA_LUZ { 0, 0.13, 0.37, 0.66, 0.82, 0.92, 1 } /* [C] */

/* Una fila de la cuadrícula. */
#define FILA_ESPERA_MS 17.0      /* [C] un fotograma */
#define FILA_MS 150.0            /* [C] con frenada cuadrática */
#define FILA_FOCO_10_MS 133.0    /* [C] */
#define FILA_FOCO_50_MS 183.0    /* [C] */
#define FILA_FOCO_90_MS 250.0    /* [C] */

/* La luz de la carátula con foco (docs/diseno/juegos.md, 12). Cada lista: la media y, dos veces, seno y coseno. */
#define LUZ_ANILLO_MS 25000.0    /* [C] la vuelta entera */
#define LUZ_ANILLO_X { 0.107, -0.028, -0.016, -0.034, 0.096 } /* [C] lo que se aclara por cada medio lado, a la derecha */
#define LUZ_ANILLO_Y { 0.117, 0.001, -0.046, -0.025, -0.096 } /* [C] y hacia abajo */
#define LUZ_ANILLO_SITIO { 0.072, -0.445, -0.459, 0.077, -0.013 } /* [C] dónde queda lo más oscuro */
#define LUZ_CARATULA_PRIMERA_MS 5500.0 /* [C] cuándo pasa por el centro */
#define LUZ_CARATULA_CADA_MS 7000.0 /* [C] */
#define LUZ_CARATULA_X_MS 185.0  /* [C] lo que tarda en cruzar medio lado */
#define LUZ_CARATULA_Y_MS 153.0  /* [C] y medio alto */
#define LUZ_CARATULA_MEDIA_MS 500.0 /* [C] encendida a más de la mitad */

/* El círculo de una pestaña al llegarle el foco (juegos.md, 12). Se corre como el destello del menú [APROX]. */
#define PESTANA_BRILLO { 0, 0.42, 0.65, 0.81, 0.90, 0.94, 0.97, 1, 0.88, 0.80, 0.71, 0.64, 0.46, 0.31, 0.15, 0 } /* [C] */

/* La ayuda. */
#define AYUDA_SALE_MS 45.0       /* [C] */
#define AYUDA_QUIETA_MS 1835.0   /* [C] */
#define AYUDA_ENTRA_MS 200.0     /* [C] ease-out */

/* conectando.anillos: la toma con más anillos y menos error (la otra da 1003, 364,7, 735,8, 254 y 2989). */
#define ANILLO_MS 1004.0         /* duracion_ms */
#define ANILLO_DESDE 365.5       /* radio_desde */
#define ANILLO_HASTA 737.3       /* radio_hasta */
#define ANILLO_CADA_MS 250.0     /* separacion_ms */
#define CICLO_MS 3005.0          /* ciclo_ms */

/* conectando.anillos.luz: luz_100_ms, la media de sus dos tomas. Un anillo cada 100 ms de su vida. El último es 0
 * [APROX]: así no se apaga de golpe; la segunda toma da 0,17, casi todo velo de la cámara. Los dos primeros (0,92 y 0,97)
 * no se usan: ahí la cámara ve la luz del borde del orbe, no la del anillo. */
#define ANILLO_LUZ { 0.92, 0.97, 1.0, 0.965, 0.885, 0.77, 0.63, 0.47, 0.355, 0.12, 0.0 }
/* conectando.anillos.nace: sale casi apagado y se enciende mientras se separa del borde. Uno cada 50 ms; con ellos, lo
 * que asoma en la pantalla de la app es la media de lo que asoma en las dos tomas. */
#define ANILLO_NACE { 0.09, 0.33, 0.83, 1.0 }

/* conectar.paso, una sola toma. La recta que pasa por los dos arranca 3 ms antes que el borde: se empiezan a la vez. */
#define HALO_10_MS 436.0         /* halo_10_ms */
#define HALO_90_MS 598.0         /* halo_90_ms */

/* conectando.anillos: la luz del borde del orbe, contada desde el primer anillo. */
#define BORDE_10_MS (-140.0)     /* borde_10_ms */
#define BORDE_90_MS 69.0         /* borde_90_ms */
#define BORDE_BAJA_50_MS 759.0   /* borde_baja_50_ms */
#define BORDE_CIMA_MS 300.0      /* [APROX] el fotograma con más luz de la serie guardada: ahí empieza a bajar */

/* conectando.consejo */
#define CONSEJO_SALE_MS 206.0    /* sale_90_10_ms */
#define CONSEJO_VACIO_MS 855.0   /* vacio_ms, de 10 % a 10 % */
#define CONSEJO_ENTRA_MS 266.0   /* entra_10_90_ms */
#define CONSEJO_CICLOS 3.0       /* [APROX] leído en el vídeo, sin serie: cambia cada 9 s */
#define CONSEJO_TRAS_MS 100.0    /* [APROX] «unos 0,1 s» después del primer anillo */

#define ORBE_VUELTA_MS 19984.0   /* conectar.orbe.bucle: vuelta_ms */

static double bezier(double a, double b, double s)
{
    const double r = 1.0 - s;
    return 3.0 * r * r * s * a + 3.0 * r * s * s * b + s * s * s;
}

/* La Bézier «x1 0 0,58 1» en «avance». */
static double por_bezier(double x1, double avance)
{
    double a = 0.0, b = 1.0;
    for (int i = 0; i < 40; i++) {
        const double s = (a + b) / 2.0;
        if (bezier(x1, 0.58, s) < avance)
            a = s;
        else
            b = s;
    }
    return bezier(0.0, 1.0, (a + b) / 2.0);
}

double lp_curva_en(lp_curva curva, double avance)
{
    if (!(avance > 0.0))
        return 0.0;
    if (avance >= 1.0)
        return 1.0;

    switch (curva) {
    case LP_CURVA_SENO:
        return (1.0 - cos(acos(-1.0) * avance)) / 2.0;
    case LP_CURVA_EASE_IN_OUT:
        return por_bezier(0.42, avance);
    case LP_CURVA_EASE_OUT:
        return por_bezier(0.0, avance);
    case LP_CURVA_LINEAL:
    default:
        return avance;
    }
}

static double entre(double desde, double hasta, double u)
{
    return desde + (hasta - desde) * u;
}

/* Un tramo que va de 0 a 1 entre dos instantes. */
typedef struct {
    double empieza, dura;
} tramo;

static double en(tramo t, lp_curva curva, double ms)
{
    return lp_curva_en(curva, (ms - t.empieza) / t.dura);
}

static double acaba(tramo t)
{
    return t.empieza + t.dura;
}

/* La cámara da dos puntos del fundido, no sus extremos: se alarga la recta que pasa por los dos.
 * [APROX] Recta: con lo medido no se distingue de otra curva. */
static tramo por_dos_puntos(double ms1, double u1, double ms2, double u2)
{
    const double dura = (ms2 - ms1) / (u2 - u1);
    return (tramo){ ms1 - u1 * dura, dura };
}

static tramo entra_el_contenido(void)
{
    const double diez = PANEL_ENTRA_MS + CONTENIDO_ESPERA_MS;
    return por_dos_puntos(diez, 0.1, diez + CONTENIDO_ENTRA_MS, 0.8);
}

double lp_menu_se_ve(void)
{
    return acaba(entra_el_contenido());
}

lp_menu_mov lp_menu_entra(double ms)
{
    const tramo panel = { 0.0, PANEL_ENTRA_MS }, contenido = entra_el_contenido();

    return (lp_menu_mov){
        .borde = entre(PANEL_FUERA, PANEL_DENTRO, en(panel, LP_CURVA_SENO, ms)),
        .contenido = en(contenido, LP_CURVA_LINEAL, ms),
        .fin = ms >= acaba(contenido),
    };
}

lp_menu_mov lp_menu_sale(double ms)
{
    /* apagado: 0,2 es el contenido al 80 % y 0,9, al 10 % */
    tramo apaga = por_dos_puntos(0.0, 0.2, CONTENIDO_SALE_MS, 0.9);
    const tramo panel = { CONTENIDO_SALE_MS + CONTENIDO_ANTES_MS - apaga.empieza, PANEL_SALE_MS };
    apaga.empieza = 0.0; /* la animación empieza cuando se empieza a apagar */

    return (lp_menu_mov){
        .borde = entre(PANEL_DENTRO, PANEL_FUERA, en(panel, LP_CURVA_SENO, ms)),
        .contenido = 1.0 - en(apaga, LP_CURVA_LINEAL, ms),
        .fin = ms >= acaba(panel),
    };
}

typedef struct {
    double ms, luz;
} punto;

/* [APROX] De un punto medido al siguiente, en línea recta. Antes del primero y después del último, se queda. */
static double por_puntos(const punto *p, int n, double ms)
{
    if (!(ms > p[0].ms))
        return p[0].luz;
    for (int i = 1; i < n; i++)
        if (ms < p[i].ms)
            return entre(p[i - 1].luz, p[i].luz, (ms - p[i - 1].ms) / (p[i].ms - p[i - 1].ms));
    return p[n - 1].luz;
}

/* Donde la recta que pasa por dos puntos llega a «luz». */
static double corta(punto a, punto b, double luz)
{
    return a.ms + (b.ms - a.ms) * (luz - a.luz) / (b.luz - a.luz);
}

static double le_falta(double recorrido, double ms)
{
    return recorrido * (1.0 - lp_curva_en(LP_CURVA_LINEAL, ms / DESTELLO_LLEGA_MS));
}

/* La luz de lo que recibe el foco: sube, y baja más despacio. */
static double destello_en(double ms, bool *fin)
{
    const punto d50 = { DESTELLO_BAJA_50_MS, 0.5 }, d10 = { DESTELLO_BAJA_10_MS, 0.1 };
    const punto destello[] = {
        { 0.0, 0.0 }, { DESTELLO_10_MS, 0.1 }, { DESTELLO_90_MS, 0.9 }, { DESTELLO_CIMA_MS, 1.0 },
        d50, d10, { corta(d50, d10, 0.0), 0.0 },
    };
    const int n = sizeof destello / sizeof destello[0];

    *fin = ms >= destello[n - 1].ms;
    return por_puntos(destello, n, ms);
}

/* De 0 a 1 por tres puntos medidos, alargando las dos puntas en línea recta. */
static double sube_por(double ms10, double ms50, double ms90, double ms)
{
    const punto a10 = { ms10, 0.1 }, a50 = { ms50, 0.5 }, a90 = { ms90, 0.9 };
    const punto todo[] = { { corta(a10, a50, 0.0), 0.0 }, a10, a50, a90, { corta(a50, a90, 1.0), 1.0 } };

    return por_puntos(todo, sizeof todo / sizeof todo[0], ms);
}

lp_foco_mov lp_foco_cambia(double ms)
{
    lp_foco_mov m = { .anillo = sube_por(FOCO_10_MS, FOCO_50_MS, FOCO_90_MS, ms), .corre = le_falta(DESTELLO_CORRE, ms) };

    m.destello = destello_en(ms, &m.fin); /* lo demás acaba antes */
    return m;
}

lp_caratula_mov lp_caratula_cambia(double ms)
{
    const punto v50 = { CARATULA_VIEJA_50_MS, 0.5 }, v10 = { CARATULA_VIEJA_10_MS, 0.1 };
    const punto vieja[] = { { 0.0, 1.0 }, v50, v10, { corta(v50, v10, 0.0), 0.0 } };
    lp_caratula_mov m = {
        .vieja = por_puntos(vieja, sizeof vieja / sizeof vieja[0], ms),
        .nueva = sube_por(CARATULA_NUEVA_10_MS, CARATULA_NUEVA_50_MS, CARATULA_NUEVA_90_MS, ms),
        .anillo = sube_por(CARATULA_ANILLO_10_MS, CARATULA_ANILLO_50_MS, CARATULA_ANILLO_90_MS, ms),
        .corre = le_falta(CARATULA_CORRE, ms),
    };

    m.destello = destello_en(ms, &m.fin); /* lo demás acaba antes */
    return m;
}

lp_foco_mov lp_foco_tope(double ms)
{
    const punto d50 = { TOPE_DESTELLO_50_MS, 0.5 }, d10 = { TOPE_DESTELLO_10_MS, 0.1 };
    const punto destello[] = {
        { 0.0, 1.0 }, { TOPE_DESTELLO_92_MS, 0.92 }, d50, d10, { corta(d50, d10, 0.0), 0.0 },
    };
    const punto a10 = { TOPE_ANILLO_10_MS, 0.1 }, a50 = { TOPE_ANILLO_50_MS, 0.5 }, a90 = { TOPE_ANILLO_90_MS, 0.9 };
    const punto anillo[] = { { corta(a10, a50, 0.0), 0.0 }, a10, a50, a90, { corta(a50, a90, 1.0), 1.0 } };
    const int n = sizeof destello / sizeof destello[0];

    return (lp_foco_mov){
        .destello = por_puntos(destello, n, ms),
        .anillo = por_puntos(anillo, sizeof anillo / sizeof anillo[0], ms),
        .corre = le_falta(TOPE_CORRE, ms),
        .fin = ms >= destello[n - 1].ms,
    };
}

double lp_luz_dura(void)
{
    return LUZ_DURA_MS;
}

double lp_luz_cruza(double ms)
{
    return entre(-1.0, 2.0, lp_curva_en(LP_CURVA_LINEAL, ms / LUZ_DURA_MS));
}

double lp_luz_espera(bool primera)
{
    return primera ? LUZ_PRIMERA_MS : LUZ_CADA_MS - LUZ_DURA_MS;
}

double lp_lista_destino(double centro, double fondo, double abajo)
{
    const double tope = fmax(fondo + LISTA_HUECO - abajo, 0.0);
    return fmin(fmax(centro - LISTA_CENTRO, 0.0), tope);
}

double lp_lista_en(double desde, double hasta, double ms)
{
    if (!(ms > 0.0))
        return desde;
    const double falta = (desde - hasta) * exp(-ms / LISTA_FRENO_MS);
    return fabs(falta) < LISTA_QUIETA ? hasta : hasta + falta;
}

static tramo se_va_lo_viejo(void)
{
    tramo sale = por_dos_puntos(0.0, 0.1, PASO_SALE_MS, 0.9);
    sale.empieza = 0.0;
    return sale;
}

static tramo se_enciende_lo_nuevo(void)
{
    return (tramo){ acaba(se_va_lo_viejo()) + PASO_ESPERA_MS, PASO_LUZ_MS / (0.8 - 0.1) };
}

double lp_panel_se_ve(void)
{
    return acaba(se_enciende_lo_nuevo());
}

static lp_panel_mov cambia_panel(double ms, double recorrido)
{
    /* [APROX] Se enciende y se mueve a la vez: no está medido cuál empieza antes. */
    const tramo sale = se_va_lo_viejo(), luz = se_enciende_lo_nuevo();
    const tramo mueve = { luz.empieza, PASO_ENTRA_MS };

    return (lp_panel_mov){
        .viejo = 1.0 - en(sale, LP_CURVA_LINEAL, ms),
        .nuevo = en(luz, LP_CURVA_LINEAL, ms),
        .dx = recorrido * (1.0 - en(mueve, LP_CURVA_EASE_IN_OUT, ms)),
        .fin = ms >= acaba(recorrido > 0.0 ? mueve : luz),
    };
}

lp_panel_mov lp_panel_entra(double ms)
{
    return cambia_panel(ms, PASO_RECORRIDO);
}

/* Cuánto lleva dentro de su vuelta algo que empezó en «empieza» y se repite; negativo si aún no ha empezado. */
static double en_su_vuelta(double ms, double empieza, double cada)
{
    return ms < empieza ? -1.0 : fmod(ms - empieza, cada);
}

static double luz_del_borde(double ms)
{
    /* [APROX] Seno: sigue la serie guardada mejor que la recta (error 0,03 contra 0,06).
     * Por él, el 10 % cae en acos(0,8)/pi. */
    const double u10 = acos(0.8) / acos(-1.0);
    const tramo sube = por_dos_puntos(BORDE_10_MS, u10, BORDE_90_MS, 1.0 - u10);
    const tramo baja = { BORDE_CIMA_MS - sube.empieza, 2.0 * (BORDE_BAJA_50_MS - BORDE_CIMA_MS) };
    const double t = en_su_vuelta(ms, sube.empieza, CICLO_MS);

    return lp_curva_en(LP_CURVA_SENO, t / sube.dura) - en(baja, LP_CURVA_SENO, t);
}

/* [APROX] En línea recta entre dos medidas seguidas. */
static double luz_del_anillo(double ms)
{
    static const double luz[] = ANILLO_LUZ, nace[] = ANILLO_NACE;
    const int n = sizeof luz / sizeof luz[0], nacen = sizeof nace / sizeof nace[0];
    const int j = (int)(ms / 50.0);
    if (j < nacen - 1)
        return entre(nace[j], nace[j + 1], ms / 50.0 - j);
    const int i = (int)(ms / 100.0);
    return i >= n - 1 ? luz[n - 1] : entre(luz[i], luz[i + 1], ms / 100.0 - i);
}

double lp_conectando_ciclo(void)
{
    return CICLO_MS;
}

double lp_conectando_halo(double ms)
{
    return lp_curva_en(LP_CURVA_LINEAL, ms / lp_conectando_halo_dura());
}

double lp_conectando_halo_dura(void)
{
    return por_dos_puntos(HALO_10_MS, 0.1, HALO_90_MS, 0.9).dura;
}

static tramo consejo_sale(void)
{
    return por_dos_puntos(0.0, 0.1, CONSEJO_SALE_MS, 0.9);
}

static tramo consejo_entra(void)
{
    const double diez = CONSEJO_SALE_MS + CONSEJO_VACIO_MS;
    return por_dos_puntos(diez, 0.1, diez + CONSEJO_ENTRA_MS, 0.9);
}

double lp_conectando_consejo_cada(void)
{
    return CONSEJO_CICLOS * CICLO_MS;
}

double lp_conectando_consejo_quieto(void)
{
    return CONSEJO_TRAS_MS + acaba(consejo_entra()) - consejo_sale().empieza;
}

double lp_conectando_consejo_entra(void)
{
    return consejo_entra().dura;
}

static void pon_consejo(double ms, lp_conectando_mov *m)
{
    const tramo sale = consejo_sale(), entra = consejo_entra();
    const double cada = lp_conectando_consejo_cada();
    const double t = ms - CONSEJO_TRAS_MS;

    m->consejo = 0;
    m->consejo_luz = 1.0;
    if (t < cada) /* el primero dura lo que los demás */
        return;
    const double dentro = fmod(t, cada) + sale.empieza;
    const bool nuevo = dentro >= entra.empieza;
    const double cambios = floor(t / cada) - (nuevo ? 0.0 : 1.0);
    m->consejo = cambios < 4294967295.0 ? (unsigned)cambios : 4294967295u;
    m->consejo_luz = nuevo ? en(entra, LP_CURVA_LINEAL, dentro) : 1.0 - en(sale, LP_CURVA_LINEAL, dentro);
}

lp_conectando_mov lp_conectando_en(double ms)
{
    lp_conectando_mov m = { .consejo_luz = 1.0 };

    if (!isfinite(ms))
        return m;
    for (int i = 0; i < LP_ANILLOS; i++) {
        const double t = en_su_vuelta(ms, i * ANILLO_CADA_MS, CICLO_MS);
        m.se_ve[i] = t >= 0.0 && t < ANILLO_MS;
        if (!m.se_ve[i])
            continue;
        m.radio[i] = entre(ANILLO_DESDE, ANILLO_HASTA, lp_curva_en(LP_CURVA_EASE_IN_OUT, t / ANILLO_MS));
        m.luz[i] = luz_del_anillo(t);
    }
    m.borde = luz_del_borde(ms);
    pon_consejo(ms, &m);
    return m;
}

double lp_orbe_vuelta(double ms)
{
    if (!isfinite(ms))
        return 0.0;
    double t = fmod(ms, ORBE_VUELTA_MS) / ORBE_VUELTA_MS;
    if (t < 0.0)
        t += 1.0;
    return t < 1.0 ? t : 0.0; /* un pelo antes de 0 se redondea a 1 */
}

/* «pantalla.paso» y «teclado.entra» de la tabla, tal cual: un valor por fotograma de 60. */
static const double PANTALLA_VIEJO[] = { 1.0, 0.943, 0.839, 0.758, 0.663, 0.558, 0.455, 0.338, 0.195, 0.0, 0.0, 0.0, 0.0, 0.0,
    0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };
static const double PANTALLA_VIEJO_ESCALA[] = { 1.0, 1.0, 0.99, 0.98, 0.975, 0.965, 0.95, 0.94, 0.92, 0.92, 0.92, 0.92, 0.92,
    0.92, 0.92, 0.92, 0.92, 0.92, 0.92, 0.92 };
static const double PANTALLA_NUEVO[] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.138, 0.305, 0.445, 0.576, 0.686,
    0.787, 0.893, 0.955, 0.988, 1.0 };
static const double PANTALLA_NUEVO_ESCALA[] = { 0.92, 0.92, 0.92, 0.92, 0.92, 0.92, 0.92, 0.92, 0.92, 0.92, 0.92, 0.93, 0.95,
    0.96, 0.975, 0.99, 0.99, 1.0, 1.0, 1.0 };
/* «luz_detras»: el orbe de la que se va no se encoge; se funde en su sitio mientras llega la otra. */
static const double PANTALLA_DETRAS[] = { 1.0, 1.0, 1.0, 1.0, 1.0, 0.99, 0.97, 0.94, 0.91, 0.85, 0.77, 0.68, 0.55, 0.44, 0.33,
    0.28, 0.19, 0.11, 0.04, 0.0 };
static const double TECLADO_BAJA[] = { 254.7, 192.4, 145.9, 106.3, 75.7, 51.9, 33.1, 19.3, 10.4, 4.5, 1.5, 1.5, 0.0 };
static const double TECLADO_LUZ[] = { 0.39, 0.61, 0.81, 0.95, 1.0, 1.0, 1.0, 1.0, 1.0, 0.98, 0.99, 0.98, 1.0 };
#define TECLADO_ESPERA_MS 583.0 /* [APROX] «nº 2», 0:20,42 a 0:21,00: en la primera configuración; puede que cargue */

/* El valor de una serie de fotogramas de 60 en el instante «ms»; fuera de ella, el del extremo. */
static double fotograma(const double *serie, size_t n, double ms)
{
    const double i = isfinite(ms) && ms > 0.0 ? ms * 60.0 / 1000.0 : 0.0;
    const size_t a = i < (double)(n - 1) ? (size_t)i : n - 1;
    const size_t b = a + 1 < n ? a + 1 : a;
    const double resto = a + 1 < n ? i - (double)a : 0.0;
    return serie[a] + (serie[b] - serie[a]) * resto;
}

#define FOTOGRAMAS(serie) (sizeof(serie) / sizeof(serie)[0])

/* «juegos.caratula.llega», tal cual. */
static const double CARATULA_LLEGA[] = { 0.0, 0.04, 0.12, 0.21, 0.3, 0.39, 0.47, 0.55, 0.62, 0.69, 0.75, 0.81, 0.86, 0.91, 0.94, 1.0 };

double lp_caratula_llega(double ms)
{
    return fotograma(CARATULA_LLEGA, FOTOGRAMAS(CARATULA_LLEGA), ms);
}

double lp_caratula_llega_dura(void)
{
    return (double)(FOTOGRAMAS(CARATULA_LLEGA) - 1) * 1000.0 / 60.0;
}

lp_pagina_mov lp_pantalla_cambia(double ms)
{
    const size_t n = FOTOGRAMAS(PANTALLA_VIEJO);

    return (lp_pagina_mov){
        .viejo = fotograma(PANTALLA_VIEJO, n, ms),
        .viejo_escala = fotograma(PANTALLA_VIEJO_ESCALA, n, ms),
        .nuevo = fotograma(PANTALLA_NUEVO, n, ms),
        .nuevo_escala = fotograma(PANTALLA_NUEVO_ESCALA, n, ms),
        .fin = ms >= (double)(n - 1) * 1000.0 / 60.0 - 0.001,
    };
}

double lp_pantalla_detras(double ms)
{
    return fotograma(PANTALLA_DETRAS, FOTOGRAMAS(PANTALLA_DETRAS), ms);
}

double lp_corre_escala(double escala, double centro, double posicion)
{
    return (1.0 - escala) * (centro - posicion);
}

lp_teclado_mov lp_teclado_entra(double ms)
{
    const size_t n = FOTOGRAMAS(TECLADO_BAJA);

    return (lp_teclado_mov){
        .baja = fotograma(TECLADO_BAJA, n, ms),
        .luz = fotograma(TECLADO_LUZ, n, ms),
        .fin = ms >= (double)(n - 1) * 1000.0 / 60.0 - 0.001,
    };
}

lp_teclado_mov lp_teclado_sale(double ms)
{
    const double dura = (double)(FOTOGRAMAS(TECLADO_BAJA) - 1) * 1000.0 / 60.0;
    lp_teclado_mov m = lp_teclado_entra(dura - (isfinite(ms) && ms > 0.0 ? ms : 0.0));

    if (ms >= dura - 0.001)
        m = (lp_teclado_mov){ .baja = TECLADO_BAJA[0], .luz = 0.0, .fin = true };
    else
        m.fin = false;
    return m;
}

double lp_teclado_espera(void)
{
    return TECLADO_ESPERA_MS;
}

lp_pagina_mov lp_pagina_cambia(double ms)
{
    const tramo sale = { 0.0, PAGINA_SALE_MS }, entra = { PAGINA_SALE_MS, PAGINA_ENTRA_MS },
                luz = { PAGINA_SALE_MS, PAGINA_LUZ_MS };

    return (lp_pagina_mov){
        .viejo = 1.0 - en(sale, LP_CURVA_LINEAL, ms),
        .viejo_escala = entre(1.0, PAGINA_SALE_HASTA, en(sale, LP_CURVA_LINEAL, ms)),
        .nuevo = en(luz, LP_CURVA_LINEAL, ms),
        .nuevo_escala = entre(PAGINA_ENTRA_DESDE, 1.0, en(entra, LP_CURVA_EASE_OUT, ms)),
        .fin = ms >= acaba(entra),
    };
}

double lp_pagina_se_ve(void)
{
    return PAGINA_SALE_MS + PAGINA_LUZ_MS;
}

lp_pagina_mov lp_ajustes_jugando(double ms)
{
    const tramo sale = { 0.0, JUGANDO_APAGA_MS / 0.8 }, entra = { acaba(sale), JUGANDO_CRECE_MS };

    return (lp_pagina_mov){
        .viejo = 1.0 - en(sale, LP_CURVA_LINEAL, ms),
        .viejo_escala = 1.0,
        .nuevo = en(entra, LP_CURVA_LINEAL, ms),
        .nuevo_escala = entre(JUGANDO_CRECE_DESDE, 1.0, en(entra, LP_CURVA_EASE_OUT, ms)),
        .fin = ms >= acaba(entra),
    };
}

double lp_ajustes_funde(double ms)
{
    return 1.0 - lp_curva_en(LP_CURVA_LINEAL, ms / FUNDE_MS);
}

double lp_ajustes_funde_dura(void)
{
    return FUNDE_MS;
}

lp_dialogo_mov lp_dialogo_entra(double ms)
{
    const tramo velo = { 0.0, VELO_MS }, franja = { VELO_MS, FRANJA_MS };

    return (lp_dialogo_mov){
        .velo = en(velo, LP_CURVA_LINEAL, ms),
        .franja = 1.0 - en(franja, LP_CURVA_LINEAL, ms),
        .fin = ms >= acaba(franja),
    };
}

lp_dialogo_mov lp_dialogo_sale(double ms)
{
    lp_dialogo_mov m = lp_dialogo_entra(lp_dialogo_se_ve() - ms);
    m.fin = ms >= lp_dialogo_se_ve();
    return m;
}

double lp_dialogo_se_ve(void)
{
    return VELO_MS + FRANJA_MS;
}

static const double FOTOGRAMA_MS = 1000.0 / 60.0;

/* Una lista con un valor por fotograma, en línea recta entre dos. Fuera de ella, el del extremo. */
static double por_fotogramas(const double *v, int n, double ms)
{
    const double k = ms / FOTOGRAMA_MS;
    if (!(k > 0.0))
        return v[0];
    if (k >= n - 1)
        return v[n - 1];
    const int i = (int)k;
    return entre(v[i], v[i + 1], k - i);
}
#define POR_FOTOGRAMAS(v, ms) por_fotogramas(v, sizeof(v) / sizeof((v)[0]), ms)

lp_pestana_mov lp_pestana_cambia(double ms, bool a_conectar)
{
    static const double sale_dx[] = PESTANA_SALE_DX, sale_luz[] = PESTANA_SALE_LUZ, llega_dx[] = PESTANA_LLEGA_DX,
                        llega_luz[] = PESTANA_LLEGA_LUZ;
    const tramo conectar = por_dos_puntos(CONECTAR_10_MS, 0.1, CONECTAR_90_MS, 0.9);
    const double llega = ms - PESTANA_LLEGA_MS, dura = FOTOGRAMA_MS * (sizeof llega_luz / sizeof llega_luz[0] - 1);
    lp_pestana_mov m = { .viejo = POR_FOTOGRAMAS(sale_luz, ms - PESTANA_ESPERA_MS),
                         .viejo_dx = POR_FOTOGRAMAS(sale_dx, ms - PESTANA_ESPERA_MS) };

    if (a_conectar) {
        m.nuevo = en(conectar, LP_CURVA_LINEAL, ms);
        m.fin = ms >= acaba(conectar);
    } else {
        m.nuevo = llega < 0.0 ? 0.0 : POR_FOTOGRAMAS(llega_luz, llega);
        m.nuevo_dx = POR_FOTOGRAMAS(llega_dx, llega);
        m.fin = llega >= dura; /* lo viejo acaba antes */
    }
    return m;
}

static const double enfoca_u[] = ENFOCA_U, desenfoca_u[] = DESENFOCA_U;

double lp_orbe_desenfoque(double ms, bool enfoca)
{
    return enfoca ? POR_FOTOGRAMAS(enfoca_u, ms) : POR_FOTOGRAMAS(desenfoca_u, ms);
}

double lp_orbe_desenfoque_dura(bool enfoca)
{
    return FOTOGRAMA_MS * ((enfoca ? sizeof enfoca_u : sizeof desenfoca_u) / sizeof enfoca_u[0] - 1);
}

double lp_orbe_desenfoque_desde(double u, bool enfoca)
{
    const double paso = FOTOGRAMA_MS / 8.0, dura = lp_orbe_desenfoque_dura(enfoca);
    double ms = lp_orbe_desenfoque_arranca(enfoca);
    while (ms < dura && (enfoca ? lp_orbe_desenfoque(ms, enfoca) > u : lp_orbe_desenfoque(ms, enfoca) < u))
        ms += paso;
    return ms < dura ? ms : dura;
}

double lp_orbe_desenfoque_arranca(bool enfoca)
{
    const double *v = enfoca ? enfoca_u : desenfoca_u;
    int i = 0;
    while (v[i + 1] == v[0])
        i++;
    return i * FOTOGRAMA_MS;
}

static const double vuelta_sale[] = VUELTA_SALE_LUZ, vuelta_llega[] = VUELTA_LLEGA_LUZ;

double lp_panel_vuelve_se_ve(void)
{
    return VUELTA_LLEGA_MS + FOTOGRAMA_MS * (sizeof vuelta_llega / sizeof vuelta_llega[0] - 1);
}

lp_panel_mov lp_panel_vuelve(double ms)
{
    const double llega = ms - VUELTA_LLEGA_MS;

    return (lp_panel_mov){ .viejo = POR_FOTOGRAMAS(vuelta_sale, ms),
                           .nuevo = llega < 0.0 ? 0.0 : POR_FOTOGRAMAS(vuelta_llega, llega),
                           .fin = ms >= lp_panel_vuelve_se_ve() };
}

lp_fila_mov lp_fila_rueda(double ms)
{
    const double queda = 1.0 - lp_curva_en(LP_CURVA_LINEAL, (ms - FILA_ESPERA_MS) / FILA_MS);
    const punto a10 = { FILA_FOCO_10_MS, 0.1 }, a50 = { FILA_FOCO_50_MS, 0.5 }, a90 = { FILA_FOCO_90_MS, 0.9 };
    const punto foco[] = { { corta(a10, a50, 0.0), 0.0 }, a10, a50, a90, { corta(a50, a90, 1.0), 1.0 } };
    const int n = sizeof foco / sizeof foco[0];

    return (lp_fila_mov){ .falta = queda * queda, .foco = por_puntos(foco, n, ms), .fin = ms >= foco[n - 1].ms };
}

/* La recta que pasa por lo más oscuro (o lo más claro) y llega a los extremos: donde x·v[0] + y·v[1] - sitio vale -1 y 1,
 * con x e y de -1 a 1 dentro de la caja. */
static lp_recta recta(double x, double y, double sitio)
{
    const double k = 0.5 / (x * x + y * y);
    return (lp_recta){ 0.5 + x * (sitio - 1.0) * k, 0.5 + y * (sitio - 1.0) * k,
                       0.5 + x * (sitio + 1.0) * k, 0.5 + y * (sitio + 1.0) * k };
}

static double ondas(const double v[5], double vuelta)
{
    const double a = 2.0 * 3.14159265358979323846 * vuelta;
    return v[0] + v[1] * sin(a) + v[2] * cos(a) + v[3] * sin(2.0 * a) + v[4] * cos(2.0 * a);
}

lp_recta lp_luz_anillo(double ms)
{
    static const double x[5] = LUZ_ANILLO_X, y[5] = LUZ_ANILLO_Y, sitio[5] = LUZ_ANILLO_SITIO;
    const double vuelta = ms / LUZ_ANILLO_MS;
    return recta(ondas(x, vuelta), ondas(y, vuelta), ondas(sitio, vuelta));
}

double lp_luz_anillo_dura(void)
{
    return LUZ_ANILLO_MS;
}

lp_recta lp_luz_caratula(double ms)
{
    return recta(LUZ_CARATULA_X_MS / LUZ_CARATULA_MEDIA_MS, LUZ_CARATULA_Y_MS / LUZ_CARATULA_MEDIA_MS,
                 (ms - LUZ_CARATULA_CADA_MS / 2.0) / LUZ_CARATULA_MEDIA_MS);
}

double lp_luz_caratula_espera(void)
{
    return LUZ_CARATULA_PRIMERA_MS - LUZ_CARATULA_CADA_MS / 2.0;
}

double lp_luz_caratula_dura(void)
{
    return LUZ_CARATULA_CADA_MS;
}

lp_brillo_mov lp_pestana_brillo(double ms)
{
    static const double luz[] = PESTANA_BRILLO;
    return (lp_brillo_mov){ .luz = POR_FOTOGRAMAS(luz, ms), .falta = le_falta(DESTELLO_CORRE, ms),
                            .fin = ms >= FOTOGRAMA_MS * (sizeof luz / sizeof luz[0] - 1) };
}

double lp_ayuda_dura(bool entra)
{
    return entra ? AYUDA_ENTRA_MS : AYUDA_SALE_MS;
}

double lp_ayuda_sale(double ms)
{
    return 1.0 - lp_curva_en(LP_CURVA_LINEAL, ms / AYUDA_SALE_MS);
}

double lp_ayuda_entra(double ms)
{
    return lp_curva_en(LP_CURVA_EASE_OUT, ms / AYUDA_ENTRA_MS);
}

double lp_ayuda_quieta(void)
{
    return AYUDA_QUIETA_MS;
}

lp_marca_mov lp_marca_cambia(double ms)
{
    static const double vieja[] = MARCA_VIEJA, crece[] = MARCA_CRECE, senal[] = MARCA_SENAL;

    return (lp_marca_mov){ .vieja = POR_FOTOGRAMAS(vieja, ms), .crece = POR_FOTOGRAMAS(crece, ms),
                           .senal = POR_FOTOGRAMAS(senal, ms - MARCA_SENAL_MS), .fin = ms >= MARCA_ESPERA_MS };
}

double lp_marca_espera(void)
{
    return MARCA_ESPERA_MS;
}

lp_interruptor_mov lp_interruptor_mueve(double ms)
{
    const tramo color = { INTERRUPTOR_COLOR_MS, INTERRUPTOR_TINE_MS };
    return (lp_interruptor_mov){ .falta = 1.0 - lp_curva_en(LP_CURVA_LINEAL, ms / INTERRUPTOR_MS),
                                 .color = en(color, LP_CURVA_LINEAL, ms), .fin = ms >= INTERRUPTOR_MS };
}

double lp_barra_luz(double ms)
{
    const tramo sale = { 0.0, BARRA_SALE_MS }, vase = { BARRA_SALE_MS + BARRA_QUEDA_MS, BARRA_SALE_MS };
    return en(sale, LP_CURVA_LINEAL, ms) - en(vase, LP_CURVA_LINEAL, ms);
}

double lp_barra_sale(void)
{
    return BARRA_SALE_MS;
}

double lp_barra_dura(void)
{
    return 2.0 * BARRA_SALE_MS + BARRA_QUEDA_MS;
}

/* La estela de espera: nº 2, de 0:27,9 a 0:28,6, fotograma a fotograma (docs/diseno/e4.md, 14). */
#define ESPERA_CABEZA 400.0    /* [C] frena en 24 fotogramas */
#define ESPERA_COLA_SALE 170.0 /* [C] */
#define ESPERA_COLA 530.0      /* [C] */
#define ESPERA_APAGA 520.0     /* [C] */
#define ESPERA_CICLO 667.0     /* [C] lo que se ve; que luego se repita, [APROX] */

static double corta_01(double v)
{
    return v > 0 ? (v < 1 ? v : 1) : 0;
}

lp_espera_mov lp_espera_en(double ms)
{
    const double t = isfinite(ms) && ms > 0 ? fmod(ms, ESPERA_CICLO) : 0;
    const double falta = 1 - corta_01(t / ESPERA_CABEZA);

    return (lp_espera_mov){
        .cola = lp_curva_en(LP_CURVA_SENO, (t - ESPERA_COLA_SALE) / ESPERA_COLA),
        .cabeza = 1 - falta * falta,
        .luz = 1 - corta_01((t - ESPERA_APAGA) / (ESPERA_CICLO - ESPERA_APAGA)),
    };
}

double lp_espera_ciclo(void)
{
    return ESPERA_CICLO;
}
