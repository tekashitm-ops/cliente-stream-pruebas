/* Hasta que llega la primera imagen y el círculo se abre, la pantalla de juego sigue enseñando «Conectando…» con sus anillos: es la misma
 * escena de Inicio, prestada (LPEspera). Aquí se decide cuándo está y qué se pone encima.
 * En C para probarlo en Linux (tests/test_espera.py). Solo decide: no llama a nada. */
#ifndef LP_ESPERA_PASOS_H
#define LP_ESPERA_PASOS_H

#include "LPMenuPasos.h"

typedef struct {
    bool escena;      /* la prestada, puesta. Falso: fuera del árbol en ese mismo momento */
    bool aviso;       /* y en reposo, detrás de un aviso */
    lp_mn_vista capa; /* lo nuestro que va encima */
} lp_ep_vista;

/* «hay»: han prestado la escena. Sin ella, todo sale como lo dice lp_mn_ver.
 * «entrando»: ha llegado la imagen y el círculo se está abriendo. El mando ya es del juego; la escena, solo un adorno.
 * «cerrando»: se ha cortado y el círculo se está cerrando; el aviso, después. */
lp_ep_vista lp_ep_ver(lp_mn_estado e, bool hay, bool entrando, bool cerrando);

/* Al llegar la primera imagen: si se entra por el orbe. Una sola vez, y nunca al marcharse ni con un aviso. */
bool lp_ep_entra(lp_mn_estado antes, bool hay);
/* Al marcharse, con lo que había «antes»: si se sale por el orbe. Sin juego a la vista, no. */
bool lp_ep_sale(lp_mn_estado antes, bool hay);
/* Se ha cortado con el juego a la vista: se cierra el círculo, como al salir, y luego se dice. */
bool lp_ep_corta(lp_mn_estado antes, lp_mn_estado ahora, bool hay);

#endif
