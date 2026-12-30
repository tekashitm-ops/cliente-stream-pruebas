#include "lp_nube.h"

#include <string.h>

static const char MARCA[] = " (nube)";

size_t lp_nube_largo(const char *nombre)
{
    const size_t marca = sizeof MARCA - 1;
    const size_t n = nombre != NULL ? strlen(nombre) : 0;

    /* La marca sola no es un juego: no habría nombre que enseñar. */
    if (n <= marca || strcmp(nombre + n - marca, MARCA) != 0)
        return 0;
    return n - marca;
}
