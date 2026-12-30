/* La carátula de un juego de nube, sacada de su página pública: la app la pide aparte, sin la cuenta, y aquí se busca en
 * ella qué imagen es. No se ejecuta nada de la página ni se le mete nada. C portable. */
#ifndef LP_CARATULA_H
#define LP_CARATULA_H

#include <stdbool.h>
#include <stddef.h>

#define LP_CU_DIR 1024 /* bytes de la dirección de una imagen, con el cero */
#define LP_CU_PAGINA (2u * 1024 * 1024) /* [APROX] lo que se lee de una página: las comprobadas no pasan de 0,5 MB */
#define LP_CU_IMAGEN (12u * 1024 * 1024) /* [APROX] las comprobadas no pasan de 1,7 MB */

typedef enum {
    LP_CU_NO,
    LP_CU_CUADRADA, /* la carátula del juego, como las de la Portal */
    LP_CU_PREVIA    /* la que la página da para enseñarla fuera (og:image): puede ser la de la web entera */
} lp_cu_que;

/* «pagina» no tiene que acabar en cero. «fin» solo vale si hay: siempre cifrada (lp_wb_se_pide). La cuadrada se cree solo
 * si es del mismo juego que la otra: en la página salen también los de al lado. */
lp_cu_que lp_cu_buscar(const char *pagina, size_t n, char fin[LP_CU_DIR]);
/* Solo la que da para enseñarla fuera. Falso si no hay. */
bool lp_cu_previa(const char *pagina, size_t n, char fin[LP_CU_DIR]);
/* Cómo se llama la página: el título que da para enseñarla fuera (og:title) o, si no, el suyo. En una línea. Falso si no hay. */
#define LP_CU_TITULO 200
bool lp_cu_titulo(const char *pagina, size_t n, char fin[LP_CU_TITULO]);
/* Si una imagen de esas medidas sirve de carátula: ni un punto de los de contar visitas ni una tira. [APROX] */
bool lp_cu_vale(double ancho, double alto);

#endif
