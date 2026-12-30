/* Los sonidos de la interfaz: cuáles hay, cómo se llama el archivo de cada uno y cuál suena cuando coinciden dos.
 * Cuál toca en cada acción lo dice LPSonidoPasos. C portable. */
#ifndef LP_SONIDO_H
#define LP_SONIDO_H

#include <stdbool.h>

/* De menos a más: una pulsación hace un solo sonido, y si pide dos se queda el de más abajo (el diálogo que se abre, y no
 * el «aceptar» que lo abrió). */
typedef enum {
    LP_SO_NADA,
    LP_SO_MOVER,
    LP_SO_TECLA_MOVER, /* de tecla a tecla */
    LP_SO_DESLIZA,
    LP_SO_TECLA,
    LP_SO_BORRA,
    LP_SO_VOLVER,
    LP_SO_ACEPTAR,
    LP_SO_PESTANA,
    LP_SO_ENCIENDE,
    LP_SO_APAGA,
    LP_SO_NO, /* en un diálogo */
    LP_SO_SI,
    LP_SO_MENU_CIERRA,
    LP_SO_MENU_ABRE,
    LP_SO_TECLADO,
    LP_SO_DIALOGO,
    LP_SO_ERROR,
    LP_SO_ARRANQUE, /* al encenderse: dura unos segundos y los demás suenan encima */
    LP_SO_CUANTOS
} lp_so_cual;

/* Sin extensión. NULL si no hay: LP_SO_NADA. */
const char *lp_so_archivo(lp_so_cual cual);
/* Cuántas veces puede sonar encima de sí mismo: lo que se repite deprisa no corta la cola del anterior. */
int lp_so_voces(lp_so_cual cual);

/* Segundos. Dos sonidos más juntos que esto son de la misma pulsación. */
#define LP_SO_JUNTOS 0.04

typedef struct {
    lp_so_cual ultimo; /* a cero al empezar */
    double cuando;
} lp_so_turno;

/* Si ese sonido suena. «corta»: el que hay que callar para que suene, o LP_SO_NADA. «ahora»: de un reloj que no retroceda. */
bool lp_so_toca(lp_so_turno *turno, lp_so_cual cual, double ahora, lp_so_cual *corta);

/* Con el dedo en una barra de 0 a 1: una vez por cada paso que se cruza. */
#define LP_SO_PASOS_BARRA 20 /* [APROX] */
lp_so_cual lp_so_barra(double antes, double ahora);

#endif
