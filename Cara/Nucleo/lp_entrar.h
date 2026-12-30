/* Entrar solo en la cuenta de los juegos de nube, con el correo y la contraseña que el usuario ha guardado (LPNubeCuenta):
 * en qué páginas se puede escribir y qué toca según lo que se ve en ellas. Un intento de cada cosa, y ni uno más; lo que
 * no sea el correo o la contraseña es del usuario. C portable: aquí no pasa ninguno de los dos. */
#ifndef LP_ENTRAR_H
#define LP_ENTRAR_H

#include <stdbool.h>
#include <stddef.h>

/* Las únicas webs donde se escribe, enteras: ni sus vecinas ni las que acaben igual. Sus nombres no están aquí: los pone la app
 * de un archivo que no está en Cara/; sin ponerlos, no hay ninguna. En minúsculas. */
#define LP_EN_SITIOS 4   /* las que caben */
#define LP_EN_SITIO 64   /* bytes de cada una, con el cero; una más larga no se pone */
void lp_en_poner_sitios(const char *const *sitios, size_t n);
size_t lp_en_cuantos(void);
const char *lp_en_cual(size_t i); /* NULL si no hay */
/* Cifrada, sin puerto ni usuario, y justo una de esas. */
bool lp_en_sitio(const char *direccion);

/* Lo que enseña la página. Los números, los mismos que devuelve lo que la mira (LPWebEntrar.m). */
typedef enum {
    LP_EN_NADA,   /* nada que se conozca: cargando, un aviso, elegir una cuenta… */
    LP_EN_CORREO,
    LP_EN_CLAVE,
    LP_EN_CODIGO, /* un código u otra comprobación */
    LP_EN_FUERA   /* ya no es una de esas webs */
} lp_en_ve;

typedef enum {
    LP_EN_ESPERAR,
    LP_EN_PONER_CORREO,
    LP_EN_PONER_CLAVE,
    LP_EN_DEJAR /* lo sigue el usuario: no se vuelve a escribir nada en esta web */
} lp_en_que;

/* Vacío = todo a cero. */
typedef struct {
    bool correo, clave; /* ya se ha escrito: no hay segunda vez */
    bool dejado;
    bool falla;         /* la web ha vuelto a pedir lo mismo: no lo ha aceptado */
    bool nada;          /* se está viendo LP_EN_NADA, desde «desde» */
    double puesto, desde;
} lp_en_estado;

#define LP_EN_CONTESTA 8.0 /* [APROX] segundos que tiene la página para contestar a lo escrito */
#define LP_EN_CALLADA 6.0  /* [APROX] y los que se mira una que no pide nada conocido */

/* «escrito»: en esa misma página ya se ha escrito eso, y puede que aún se esté mandando. «ahora»: segundos. */
lp_en_que lp_en_toca(lp_en_estado *e, lp_en_ve ve, bool escrito, double ahora);

#endif
