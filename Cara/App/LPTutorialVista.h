/* El tutorial del menú rápido, de la primera configuración: dos pasos que se hacen, abrirlo y cerrarlo.
 * Qué paso toca, qué se lee y dónde. En C para probarlo en Linux (tests/test_tutorial.py). Los números son de la piel
 * (Cara/Piel/lp_piel_tutorial.h). */
#ifndef LP_TUTORIAL_VISTA_H
#define LP_TUTORIAL_VISTA_H

#include "LPEscena.h"

typedef enum {
    LP_TU_ABRIR,
    LP_TU_RESERVA, /* no llega el botón central: se cuenta la otra forma */
    LP_TU_CERRAR,  /* con el menú de verdad abierto */
    LP_TU_FIN
} lp_tu_paso;

typedef enum {
    LP_TU_CENTRAL, /* el botón central del mando */
    LP_TU_OTRA,    /* los cuatro botones a la vez, o deslizar desde el borde: en el juego también lo abren */
    LP_TU_TOCAR,   /* un toque en la pantalla */
    LP_TU_ATRAS,   /* «volver» en el mando, o tocar fuera del menú */
    LP_TU_TARDA,   /* han pasado LP_TU_ESPERA segundos sin abrirlo */
    LP_TU_MENU     /* «≡»: aquí lo abre, pero jugando va al PC, así que no se da por sabido */
} lp_tu_suceso;

#define LP_TU_ESPERA 5.0 /* [APROX] la fuente no lo tiene: su botón siempre llega */

lp_tu_paso lp_tu_sigue(lp_tu_paso paso, lp_tu_suceso suceso);

/* Si abrirlo así vale también jugando. Un toque no: saca de esta página, pero no enseña a abrir el menú. */
bool lp_tu_sabe(lp_tu_suceso suceso);

/* Grupos: LP_GR_BARRA, la de estado (sin ella con el menú abierto, que trae la suya); LP_GR_PESTANAS, el título;
 * LP_GR_CUERPO, el texto de abrir, y LP_GR_ENTRANTE, el de cerrar. De «datos» solo se usa la barra. */
void lp_tu_componer(lp_tu_paso paso, const lp_es_datos *datos, const lp_lienzo *lienzo, lp_escena *escena);

/* Lo que se enciende o se apaga, en milisegundos desde que se abre o se cierra: cuándo empieza y cuándo acaba. */
typedef enum { LP_TU_BARRA_SALE, LP_TU_ABRIR_SALE, LP_TU_CERRAR_ENTRA, LP_TU_BARRA_VUELVE, LP_TU_PAGINA_SALE } lp_tu_cambio;
void lp_tu_cuando(lp_tu_cambio cambio, double *desde, double *hasta);

#endif
