/* Qué botón pequeño del mando se ha pulsado, para los menús. «≡» es buttonMenu y el otro de menú (Select, «Crear», en un
 * Backbone seguramente «···»: sin comprobar) es buttonOptions. Solos, cada uno hace lo suyo; con el otro, L1 o R1 son parte de
 * la combinación que abre el menú jugando (LPMenuMando) y no hacen nada por su cuenta. */
#ifndef LP_MANDO_H
#define LP_MANDO_H

#include <stdbool.h>

bool lp_bm_menu(bool menu, bool opciones, bool l1, bool r1);     /* «≡»: el menú rápido */
bool lp_bm_opciones(bool menu, bool opciones, bool l1, bool r1); /* las opciones de lo que tiene el foco */
/* «≡» mientras la pantalla no lee el mando entero (LPMenuMando): cuenta al soltarlo, y si mientras no se ha pulsado ninguno de
 * los otros tres de la combinación. «estado»: a cero al empezar. */
typedef struct {
    bool pulsado, solo;
} lp_bm_rayas;
bool lp_bm_suelta_menu(lp_bm_rayas *estado, bool menu, bool otros);

#endif
