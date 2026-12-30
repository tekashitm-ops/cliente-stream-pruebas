#include "lp_foco.h"

/* Cuánto hay que mover el stick para saltar y por debajo de cuánto se suelta.
 * Provisionales: se ajustan con el mando en la mano. */
#define ENTRA 0.5f
#define SUELTA 0.3f

size_t lp_foco_mover(size_t actual, size_t n, size_t columnas, lp_dir dir)
{
    if (n == 0)
        return LP_SIN_FOCO;
    if (actual == LP_SIN_FOCO)
        return 0;
    if (actual >= n)
        return n - 1;
    if (columnas == 0)
        columnas = 1;

    const size_t columna = actual % columnas;

    switch (dir) {
    case LP_DIR_ARRIBA:
        return actual >= columnas ? actual - columnas : actual;
    case LP_DIR_ABAJO:
        if (actual / columnas == (n - 1) / columnas)
            return actual;
        return n - actual > columnas ? actual + columnas : n - 1;
    case LP_DIR_IZQUIERDA:
        return columna > 0 ? actual - 1 : actual;
    case LP_DIR_DERECHA:
        return columna < columnas - 1 && actual < n - 1 ? actual + 1 : actual;
    case LP_DIR_NINGUNA:
    default:
        return actual;
    }
}

/* Cuánto está movido el stick hacia un lado. */
static float hacia(float x, float y, lp_dir dir)
{
    switch (dir) {
    case LP_DIR_ARRIBA:    return y;
    case LP_DIR_ABAJO:     return -y;
    case LP_DIR_IZQUIERDA: return -x;
    case LP_DIR_DERECHA:   return x;
    case LP_DIR_NINGUNA:
    default:               return 0.0f;
    }
}

lp_dir lp_foco_stick(float x, float y, lp_dir antes)
{
    lp_dir mayor = LP_DIR_NINGUNA;
    float valor = 0.0f;

    for (int d = LP_DIR_ARRIBA; d <= LP_DIR_DERECHA; d++) {
        if (hacia(x, y, (lp_dir)d) > valor) {
            mayor = (lp_dir)d;
            valor = hacia(x, y, mayor);
        }
    }
    /* Se mantiene la de antes salvo que otra le saque ventaja clara. */
    const float previo = hacia(x, y, antes);
    if (previo >= SUELTA && valor - previo < ENTRA - SUELTA)
        return antes;
    return valor >= ENTRA ? mayor : LP_DIR_NINGUNA;
}
