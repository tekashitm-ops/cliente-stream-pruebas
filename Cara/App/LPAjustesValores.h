/* Los valores de calidad de la pantalla de ajustes del motor, en C para probarlos en Linux.
 * tests/test_ajustes.py falla si dejan de ser los mismos que en la pantalla original. */
#ifndef LP_AJUSTES_VALORES_H
#define LP_AJUSTES_VALORES_H

#include <stddef.h>

#include "lp_textos.h"

/* Las muescas de datos, en kbps, de menor a mayor. */
extern const int lp_aj_kbps[];
extern const size_t lp_aj_cuantos_kbps;

/* La muesca más cercana a «kbps», que puede caer entre dos: ahí se abre la lista. */
size_t lp_aj_kbps_cerca(int kbps);

/* Lo que la pantalla original pone al cambiar la resolución o la fluidez. */
int lp_aj_kbps_por_defecto(int ancho, int alto, int fps);

/* El brillo tras una pulsación a la izquierda (-1) o a la derecha (1), de 0 a 1. En los ajustes y en el menú rápido. */
double lp_aj_brillo(double ahora, int lado);

#endif
