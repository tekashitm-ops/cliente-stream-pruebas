/* Qué sonido toca en cada acción, mirando cómo estaba la pantalla antes y cómo ha quedado: si no ha cambiado nada, no suena.
 * En C para probarlo en Linux (tests/test_sonidos.py). Solo decide: quien suena es LPSonido.
 * Encima del juego y de una web solo suena lo que sale de lp_so_menu, del foco del menú y de los ajustes abiertos desde él. */
#ifndef LP_SONIDO_PASOS_H
#define LP_SONIDO_PASOS_H

#include "LPAjustesPasos.h"
#include "LPEmparejarEscena.h"
#include "LPJuegosEscena.h"
#include "LPMenuPasos.h"
#include "lp_sonido.h"

/* Con qué se ha hecho. Tocar con el dedo es aceptar. */
typedef enum { LP_SO_AL_MOVER, LP_SO_AL_ACEPTAR, LP_SO_AL_VOLVER } lp_so_como;

lp_so_cual lp_so_menu(const lp_mn_estado *antes, const lp_mn_estado *ahora, lp_mn_suceso suceso);
/* «brillo»: el de antes. */
lp_so_cual lp_so_ajustes(const lp_aj_estado *antes, const lp_aj_estado *ahora, lp_aj_orden orden, double brillo,
                         lp_so_como como);
lp_so_como lp_so_como_ajustes(lp_aj_boton boton);

/* Emparejar y escribir una dirección. «hay» y «accion»: lo que han dicho lp_pm_pulsar o lp_pm_tocar. */
lp_so_cual lp_so_hoja(const lp_pm_datos *antes, const lp_pm_datos *ahora, bool hay, lp_em_accion accion, lp_so_como como);
/* La página que sale sin que se pulse nada en ella: un teclado o un aviso. */
lp_so_cual lp_so_hoja_sale(const lp_em_vista *antes, const lp_em_vista *ahora);

/* «Juegos» y «Buscar»: moverse o volver, y aceptar «sitio» con lo que ha contestado lp_je_aceptar. */
lp_so_cual lp_so_juegos(const lp_je_datos *antes, const lp_je_datos *ahora, lp_so_como como);
lp_so_cual lp_so_juegos_acepta(const lp_je_datos *antes, const lp_je_datos *ahora, lp_je_sitio sitio, lp_je_fin fin,
                               size_t cual);

/* Algo de lo que se estaba haciendo ha fallado, y se lee ahora. Si no es un fallo, nada. */
lp_so_cual lp_so_fallo(LPClave error);

#endif
