/* El fondo de la pantalla de inicio: casi negro, un halo detrás del orbe y el suelo de abajo.
 * No es una imagen: sale de las muestras de la piel, unidas con rectas. Por los lados que la fuente no enseña se
 * repite la última columna [APROX]. */
#include "LPEscena.h"
#include "../Piel/lp_piel_inicio.h"

#include <math.h>

#define RADIOS 4
#define ANGULOS 16

typedef struct {
    double c[3];
} color;

typedef struct {
    color de_mas[RADIOS + 1][ANGULOS]; /* lo que el halo suma al fondo en cada muestra; en el último radio, nada */
    color centro;                      /* [APROX] la media del primer radio: solo se ve si no está el orbe */
} halo;

static color de_hex(uint32_t v)
{
    return (color){ { (v >> 16) & 255, (v >> 8) & 255, v & 255 } };
}

static color mezcla(color a, color b, double u)
{
    for (int i = 0; i < 3; i++)
        a.c[i] += (b.c[i] - a.c[i]) * u;
    return a;
}

static double tope(double v, double de, double a)
{
    return v < de ? de : v > a ? a : v;
}

/* Sin el halo. «suelo»: cuánto más arriba que en la fuente queda el suelo. */
static color liso(double x, double y, double suelo_sube)
{
    static const double xs[2] = LP_PIEL_FONDO_X, ys[3] = LP_PIEL_FONDO_Y;
    static const uint32_t muestras[3][2] = LP_PIEL_FONDO, suelo[2] = LP_PIEL_SUELO;
    const double u = tope((x - xs[0]) / (xs[1] - xs[0]), 0, 1);
    const int i = y < ys[1] ? 0 : 1;
    const double v = tope((y - ys[i]) / (ys[i + 1] - ys[i]), 0, 1);
    color fila[3];

    for (int k = 0; k < 3; k++)
        fila[k] = mezcla(de_hex(muestras[k][0]), de_hex(muestras[k][1]), u);
    color c = mezcla(fila[i], fila[i + 1], v);

    const double t = tope((y + suelo_sube - LP_PIEL_SUELO_DESDE) / (LP_PIEL_SUELO_HASTA - LP_PIEL_SUELO_DESDE), 0, 1);
    const color abajo = mezcla(de_hex(suelo[0]), de_hex(suelo[1]), u);
    for (int k = 0; k < 3; k++)
        c.c[k] += (abajo.c[k] - fila[2].c[k]) * t * t * (3 - 2 * t);
    return c;
}

static halo preparar(const double radios[RADIOS])
{
    static const uint32_t muestras[RADIOS][ANGULOS] = LP_PIEL_HALO;
    halo h = { 0 };

    for (int i = 0; i < RADIOS; i++) {
        for (int a = 0; a < ANGULOS; a++) {
            if (muestras[i][a] == LP_PIEL_HUECO)
                continue;
            const double angulo = 2 * acos(-1.0) * a / ANGULOS;
            const color base = liso(LP_PIEL_ORBE_X + radios[i] * cos(angulo), LP_PIEL_ORBE_Y + radios[i] * sin(angulo), 0);
            const color c = de_hex(muestras[i][a]);
            for (int k = 0; k < 3; k++)
                h.de_mas[i][a].c[k] = c.c[k] - base.c[k];
        }
        /* Donde no hay muestra, la recta entre las dos más cercanas del mismo radio. */
        for (int a = 0; a < ANGULOS; a++) {
            int antes = 0, despues = 0;
            if (muestras[i][a] != LP_PIEL_HUECO)
                continue;
            do { antes++; } while (antes < ANGULOS && muestras[i][(a + ANGULOS - antes) % ANGULOS] == LP_PIEL_HUECO);
            do { despues++; } while (despues < ANGULOS && muestras[i][(a + despues) % ANGULOS] == LP_PIEL_HUECO);
            h.de_mas[i][a] = mezcla(h.de_mas[i][(a + ANGULOS - antes) % ANGULOS], h.de_mas[i][(a + despues) % ANGULOS],
                                    (double)antes / (antes + despues));
        }
    }
    for (int a = 0; a < ANGULOS; a++)
        for (int k = 0; k < 3; k++)
            h.centro.c[k] += h.de_mas[0][a].c[k] / ANGULOS;
    return h;
}

void lp_fondo_pintar(uint8_t *rgba, size_t ancho, size_t alto, const lp_lienzo *lienzo)
{
    static const double medidos[RADIOS] = LP_PIEL_HALO_RADIOS;
    double radios[RADIOS + 1];
    for (int i = 0; i < RADIOS; i++)
        radios[i] = medidos[i];
    radios[RADIOS] = LP_PIEL_HALO_ACABA;
    const halo h = preparar(medidos);
    double centro_x, centro_y; /* del orbe en este lienzo: el fondo va con él */
    lp_es_centro(lienzo, &centro_x, &centro_y);
    const double sube = centro_y - LP_PIEL_ORBE_Y - lp_es_correr(lienzo).abajo; /* el suelo va con los botones */

    for (size_t j = 0; j < alto; j++) {
        const double y = (j + 0.5) * lienzo->alto / alto - centro_y + LP_PIEL_ORBE_Y;
        for (size_t i = 0; i < ancho; i++) {
            const double x = tope((i + 0.5) * lienzo->ancho / ancho - centro_x + LP_PIEL_ORBE_X, 0, LP_LIENZO_ANCHO - 1);
            const double dx = x - LP_PIEL_ORBE_X, dy = y - LP_PIEL_ORBE_Y;
            const double r = tope(hypot(dx, dy), radios[0], radios[RADIOS]);
            const double vuelta = atan2(dy, dx) / (2 * acos(-1.0));
            const double a = (vuelta < 0 ? vuelta + 1 : vuelta) * ANGULOS;
            const int a0 = (int)a % ANGULOS, a1 = (a0 + 1) % ANGULOS;
            int k = 0;
            while (k < RADIOS - 1 && r > radios[k + 1])
                k++;
            const double u = (r - radios[k]) / (radios[k + 1] - radios[k]), f = a - (int)a;
            const color fuera = mezcla(mezcla(h.de_mas[k][a0], h.de_mas[k][a1], f),
                                      mezcla(h.de_mas[k + 1][a0], h.de_mas[k + 1][a1], f), u);
            const double hacia_dentro = tope(1 - hypot(dx, dy) / radios[0], 0, 1);
            const color suma = mezcla(fuera, h.centro, tope(3 * hacia_dentro, 0, 1));
            const color base = liso(x, y, sube);
            uint8_t *p = rgba + 4 * (j * ancho + i);
            for (int c = 0; c < 3; c++)
                p[c] = (uint8_t)(tope(base.c[c] + suma.c[c], 0, 255) + 0.5);
            p[3] = 255;
        }
    }
}
