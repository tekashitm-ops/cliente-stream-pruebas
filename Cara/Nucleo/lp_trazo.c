#include "lp_trazo.h"

#include <math.h>
#include <stdbool.h>
#include <stdlib.h>

#define ARCO 0.5522847498 /* cuarto de círculo con una Bézier */

typedef struct {
    lp_trazo_paso *pasos;
    size_t n, max;
    bool mal;
} salida;

static void pon(salida *s, lp_trazo_que que, double a, double b, double c, double d, double e, double f)
{
    if (s->n >= s->max) {
        s->mal = true;
        return;
    }
    s->pasos[s->n++] = (lp_trazo_paso){ que, { a, b, c, d, e, f } };
}

static void mueve(salida *s, double x, double y) { pon(s, LP_TRAZO_MUEVE, x, y, 0, 0, 0, 0); }
static void linea(salida *s, double x, double y) { pon(s, LP_TRAZO_LINEA, x, y, 0, 0, 0, 0); }
static void cierra(salida *s) { pon(s, LP_TRAZO_CIERRA, 0, 0, 0, 0, 0, 0); }

static void rectangulo(salida *s, double x, double y, double ancho, double alto, double r)
{
    const double k = r * (1 - ARCO), dx = x + ancho, dy = y + alto;

    mueve(s, x + r, y);
    linea(s, dx - r, y);
    pon(s, LP_TRAZO_CURVA, dx - k, y, dx, y + k, dx, y + r);
    linea(s, dx, dy - r);
    pon(s, LP_TRAZO_CURVA, dx, dy - k, dx - k, dy, dx - r, dy);
    linea(s, x + r, dy);
    pon(s, LP_TRAZO_CURVA, x + k, dy, x, dy - k, x, dy - r);
    linea(s, x, y + r);
    pon(s, LP_TRAZO_CURVA, x, y + k, x + k, y, x + r, y);
    cierra(s);
}

size_t lp_trazo_leer(const char *cadena, lp_trazo_paso *pasos, size_t max)
{
    salida s = { pasos, 0, max, false };
    bool abierto = false;

    while (cadena != NULL && !s.mal) {
        while (*cadena == ' ')
            cadena++;
        const char orden = *cadena;
        if (orden == '\0')
            return s.n;
        cadena++;

        const int cuantos = orden == 'M' || orden == 'L' ? 2 : orden == 'C' ? 6 : orden == 'O' ? 3
                          : orden == 'R' ? 5 : orden == 'Z' ? 0 : -1;
        double v[6] = { 0 };
        if (cuantos < 0)
            return 0;
        for (int i = 0; i < cuantos; i++) {
            char *fin;
            v[i] = strtod(cadena, &fin);
            if (fin == cadena || !isfinite(v[i]))
                return 0;
            cadena = fin;
        }
        if ((orden == 'L' || orden == 'C' || orden == 'Z') && !abierto)
            return 0;

        switch (orden) {
        case 'M': mueve(&s, v[0], v[1]); break;
        case 'L': linea(&s, v[0], v[1]); break;
        case 'C': pon(&s, LP_TRAZO_CURVA, v[0], v[1], v[2], v[3], v[4], v[5]); break;
        case 'Z': cierra(&s); break;
        case 'O': rectangulo(&s, v[0] - v[2], v[1] - v[2], 2 * v[2], 2 * v[2], v[2]); break;
        default:  rectangulo(&s, v[0], v[1], v[2], v[3], v[4]); break;
        }
        abierto = orden == 'M' || orden == 'L' || orden == 'C';
    }
    return 0;
}
