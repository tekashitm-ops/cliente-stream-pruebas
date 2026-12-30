#include "lp_asoma.h"

#include <math.h>
#include <stddef.h>

/* Un valor por fotograma de 60, tal cual en la tabla. */
static const double SOMBRA[] = { 0.0, 0.07, 0.14, 0.23, 0.35, 0.49, 0.62, 0.74, 0.84, 0.92, 0.97, 0.99, 1.0 };
static const double TEXTO[] = { 0.0, 0.01, 0.03, 0.08, 0.17, 0.3, 0.51, 0.67, 0.8, 0.91, 0.97, 0.99, 1.0 };
static const double ENTRA_DX[] = { 372.0, 290.0, 227.0, 179.0, 140.0, 109.0, 88.0, 67.0, 51.0, 39.0, 29.0, 22.0, 15.0, 10.0, 6.0, 4.0, 3.0, 2.0, 0.0 };
static const double ENTRA_LUZ[] = { 0.0, 0.21, 0.45, 0.54, 0.62, 0.73, 0.77, 0.82, 0.82, 0.82, 0.83, 0.84, 0.88, 0.91, 0.93, 0.95, 0.97, 0.99, 1.0 };
static const double SALE_DX[] = { 0.0, 1.0, 3.0, 6.0, 8.0, 14.0, 19.0, 30.0, 39.0, 56.0, 77.0, 106.0, 147.0, 201.0, 273.0, 368.0 };
static const double SALE_LUZ[] = { 0.99, 0.99, 0.99, 0.99, 0.96, 0.93, 0.85, 0.79, 0.77, 0.74, 0.72, 0.72, 0.63, 0.53, 0.32, 0.0 };

static const double REJILLA[LP_SOMBRA_FILAS][LP_SOMBRA_COLUMNAS] = {
    { 0.66, 0.7, 0.72, 0.69, 0.64, 0.56, 0.47, 0.36, 0.24, 0.13, 0.03 },
    { 0.59, 0.63, 0.65, 0.59, 0.54, 0.47, 0.39, 0.27, 0.16, 0.06, 0.0 },
    { 0.5, 0.53, 0.54, 0.49, 0.45, 0.38, 0.28, 0.16, 0.07, 0.0, 0.0 },
    { 0.4, 0.42, 0.43, 0.38, 0.33, 0.26, 0.17, 0.07, 0.01, 0.01, 0.0 },
    { 0.3, 0.32, 0.31, 0.28, 0.21, 0.14, 0.06, 0.01, 0.0, 0.0, 0.0 },
    { 0.18, 0.19, 0.19, 0.12, 0.09, 0.03, 0.01, 0.0, 0.0, 0.01, 0.0 },
    { 0.09, 0.09, 0.07, 0.03, 0.01, 0.01, 0.01, 0.0, 0.01, 0.01, 0.0 },
    { 0.0, 0.0, 0.0, 0.0, 0.01, 0.0, 0.0, 0.0, 0.06, 0.01, 0.0 },
};

#define CUANTOS(s) (sizeof(s) / sizeof(s)[0])
#define DURA(s) ((double)(CUANTOS(s) - 1) * 1000.0 / 60.0)

/* Entre dos fotogramas, en línea recta; fuera de la serie, el extremo. */
static double en(const double *serie, size_t n, double ms)
{
    const double i = ms > 0.0 ? ms * 60.0 / 1000.0 : 0.0; /* si no es un número, 0 */
    if (i >= (double)(n - 1))
        return serie[n - 1];
    const size_t a = (size_t)i;
    return serie[a] + (serie[a + 1] - serie[a]) * (i - (double)a);
}

lp_barra_juego lp_barra_juego_entra(double ms)
{
    return (lp_barra_juego){ .sombra = en(SOMBRA, CUANTOS(SOMBRA), ms), .texto = en(TEXTO, CUANTOS(TEXTO), ms),
                             .fin = ms >= DURA(SOMBRA) - 0.001 };
}

lp_barra_juego lp_barra_juego_sale(double ms)
{
    const double queda = DURA(SOMBRA) - (ms > 0.0 ? ms : 0.0);
    lp_barra_juego b = lp_barra_juego_entra(queda);

    b.fin = queda <= 0.001;
    return b;
}

double lp_sombra_alfa(int columna, int fila)
{
    if (columna < 0 || columna >= LP_SOMBRA_COLUMNAS || fila < 0 || fila >= LP_SOMBRA_FILAS)
        return 0.0;
    return REJILLA[fila][columna];
}

void lp_sombra_imagen(uint8_t *pixeles)
{
    for (int fila = 0; fila < LP_SOMBRA_FILAS; fila++) {
        for (int x = 0; x < LP_SOMBRA_COLUMNAS; x++) {
            uint8_t *p = pixeles + 4 * (fila * LP_SOMBRA_COLUMNAS + x);
            p[0] = p[1] = p[2] = 0;
            p[3] = (uint8_t)lround(255.0 * REJILLA[fila][LP_SOMBRA_COLUMNAS - 1 - x]);
        }
    }
}

lp_volumen_mov lp_volumen_entra(double ms)
{
    return (lp_volumen_mov){ .dx = en(ENTRA_DX, CUANTOS(ENTRA_DX), ms), .luz = en(ENTRA_LUZ, CUANTOS(ENTRA_LUZ), ms),
                             .fin = ms >= DURA(ENTRA_DX) - 0.001 };
}

lp_volumen_mov lp_volumen_sale(double ms)
{
    return (lp_volumen_mov){ .dx = en(SALE_DX, CUANTOS(SALE_DX), ms), .luz = en(SALE_LUZ, CUANTOS(SALE_LUZ), ms),
                             .fin = ms >= DURA(SALE_DX) - 0.001 };
}

double lp_volumen_circulo_x(double volumen)
{
    const double v = volumen > 0.0 ? (volumen < 1.0 ? volumen : 1.0) : 0.0;
    const double desde = LP_VOLUMEN_RAYA_X + LP_VOLUMEN_RAYA_GRUESO / 2.0; /* [APROX] al mínimo, en la punta de la raya */

    return desde + (LP_VOLUMEN_TOPE_X - desde) * v;
}
