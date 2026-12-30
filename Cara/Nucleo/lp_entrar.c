#include "lp_entrar.h"
#include "lp_web.h"

#include <string.h>

static char sitios[LP_EN_SITIOS][LP_EN_SITIO];
static size_t cuantos;

void lp_en_poner_sitios(const char *const *cuales, size_t n)
{
    cuantos = 0;
    for (size_t i = 0; i < n && cuantos < LP_EN_SITIOS; i++)
        if (cuales[i] != NULL && cuales[i][0] != '\0' && strlen(cuales[i]) < LP_EN_SITIO)
            strcpy(sitios[cuantos++], cuales[i]);
}

size_t lp_en_cuantos(void)
{
    return cuantos;
}

const char *lp_en_cual(size_t i)
{
    return i < cuantos ? sitios[i] : NULL;
}

bool lp_en_sitio(const char *direccion)
{
    if (!lp_wb_se_pide(direccion)) /* cifrada y bien escrita: ni usuario ni puerto */
        return false;
    const char *sitio = strchr(direccion, ':') + 3;
    const size_t n = strcspn(sitio, "/?#");
    for (size_t i = 0; i < cuantos; i++) {
        size_t j = 0;
        while (j < n && (sitio[j] >= 'A' && sitio[j] <= 'Z' ? sitio[j] + 'a' - 'A' : sitio[j]) == sitios[i][j])
            j++;
        if (j == n && sitios[i][j] == '\0')
            return true;
    }
    return false;
}

static lp_en_que dejar(lp_en_estado *e, bool falla)
{
    e->dejado = true;
    e->falla = e->falla || falla;
    return LP_EN_DEJAR;
}

lp_en_que lp_en_toca(lp_en_estado *e, lp_en_ve ve, bool escrito, double ahora)
{
    if (e->dejado)
        return LP_EN_DEJAR;
    if (ve == LP_EN_NADA) {
        if (!e->nada)
            e->desde = ahora;
        e->nada = true;
        return ahora - e->desde < LP_EN_CALLADA ? LP_EN_ESPERAR : dejar(e, false);
    }
    e->nada = false;
    if (ve == LP_EN_CORREO || ve == LP_EN_CLAVE) {
        bool *hecho = ve == LP_EN_CORREO ? &e->correo : &e->clave;
        if (*hecho)
            return escrito && ahora - e->puesto < LP_EN_CONTESTA ? LP_EN_ESPERAR : dejar(e, true);
        if (ve == LP_EN_CORREO && e->clave)
            return dejar(e, true); /* vuelve a empezar */
        *hecho = true;
        e->puesto = ahora;
        return ve == LP_EN_CORREO ? LP_EN_PONER_CORREO : LP_EN_PONER_CLAVE;
    }
    return ve == LP_EN_CODIGO ? dejar(e, false) : LP_EN_ESPERAR;
}
