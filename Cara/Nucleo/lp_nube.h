/* La marca de los juegos de nube: el nombre que da el PC acaba exactamente en « (nube)»
 * (docs/diseno/contrato-pc.md, 3.3). Por dentro se guarda el nombre entero. C portable. */
#ifndef LP_NUBE_H
#define LP_NUBE_H

#include <stddef.h>

/* Cuántos bytes del nombre se enseñan, sin la marca. 0 = no es de nube. Admite NULL. */
size_t lp_nube_largo(const char *nombre);

#endif
