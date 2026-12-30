#include "lp_estrellas.h"

#include <math.h>
#include <stdint.h>

/* tools/medidas/estrellas.py lee de aquí estos números para repartir las vidas: si cambian, hay que volver a escribir
 * los campos con esa herramienta. */
#define POR_SEGUNDO 0.22 /* medida: 0,21-0,23 veces la distancia al centro, por segundo */
#define DEL_GRUPO 0.12   /* medida: la mitad va entre 0,6 y 1,4 veces la media, y las vecinas a la vez... */
#define SUYO 0.03        /* ...pero no del todo */
#define DE_LADO 0.06     /* medida (conectar.orbe.campo): de lado, unos 9 puntos por segundo; ninguna vuelta común */
#define FUNDIDO 0.12     /* [APROX] parte de su vida en encenderse, y otra igual en apagarse */
#define GIRO 2.4         /* [APROX] cuánto gira el campo de una vida a la siguiente */

/* Un número entre 0 y 1 para cada estrella y uso. */
static double azar(size_t i, uint32_t uso)
{
    uint32_t v = (uint32_t)i * 2654435761u + uso * 40503u + 12345u;
    v ^= v >> 16;
    v *= 0x45d9f3bu;
    v ^= v >> 16;
    v *= 0x45d9f3bu;
    v ^= v >> 16;
    return v / 4294967296.0;
}

static double entre_0_y_1(double v)
{
    return v > 0.0 ? (v < 1.0 ? v : 1.0) : 0.0;
}

double lp_estrella_fase(const lp_estrella_sitio *sitio)
{
    return (sitio->fase + 0.5) / 256.0;
}

double lp_estrella_clave(size_t k)
{
    if (k == 0)
        return 0.0;
    if (k >= LP_ESTRELLA_CLAVES - 1)
        return 1.0;
    return FUNDIDO + (1.0 - 2.0 * FUNDIDO) * (double)(k - 1) / (LP_ESTRELLA_CLAVES - 3);
}

lp_estrella lp_estrella_vida(const lp_estrella_sitio *sitio, size_t i, int vida, double u)
{
    u = entre_0_y_1(u);
    const double x = sitio->x / 1e4, y = sitio->y / 1e4, r = hypot(x, y), angulo = atan2(y, x);
    const double lleva = (u - lp_estrella_fase(sitio)) * LP_ESTRELLA_VIDA_MS / 1000.0;
    /* Las dos cambian despacio de un sitio a otro: casi iguales en las vecinas. */
    const double grupo = sin(3.0 * angulo + 5.0 * r), lado = sin(2.0 * angulo - 4.0 * r + 1.0);
    const double ritmo = POR_SEGUNDO + DEL_GRUPO * grupo + SUYO * (2.0 * azar(i, 4) - 1.0);
    const double k = exp(-ritmo * lleva), giro = GIRO * vida + DE_LADO * lado * lleva;

    return (lp_estrella){
        .x = k * (x * cos(giro) - y * sin(giro)),
        .y = k * (x * sin(giro) + y * cos(giro)),
        .luz = entre_0_y_1(u / FUNDIDO) * entre_0_y_1((1.0 - u) / FUNDIDO) * sitio->luz / 100.0,
        .clase = (lp_estrella_clase)sitio->clase,
    };
}

lp_estrella lp_estrella_en(const lp_estrella_sitio *sitio, size_t i, double ms)
{
    const double vidas = (isfinite(ms) ? ms / LP_ESTRELLA_VIDA_MS : 0.0) + lp_estrella_fase(sitio);
    double v = fmod(vidas, LP_ESTRELLA_VIDAS);
    if (v < 0.0)
        v += LP_ESTRELLA_VIDAS;
    const int vida = (int)v % LP_ESTRELLA_VIDAS;
    return lp_estrella_vida(sitio, i, vida, v - floor(v));
}
