/* Movimiento: dónde está cada cosa en un instante. C portable.
 * Se pide por tiempo, no por fotogramas: sale lo mismo a 60 que a 120.
 * Los tiempos van en milisegundos y las posiciones en el lienzo de 1920x1080.
 * Cada número es una medida de «movimientos» de la tabla, de cámara: vale ±1 fotograma de 60 (17 ms).
 * [C]: medido en cámara, fuera de la tabla: está en docs/diseno (e3.md, e4.md o juegos.md) y vale lo mismo.
 * [APROX]: no está medido, o sale de una suposición. */
#ifndef LP_MOVIMIENTO_H
#define LP_MOVIMIENTO_H

#include <stdbool.h>

#define LP_ANILLOS 3

typedef enum {
    LP_CURVA_LINEAL,
    LP_CURVA_SENO,       /* media onda de seno */
    LP_CURVA_EASE_IN_OUT, /* Bézier 0,42 0 0,58 1 */
    LP_CURVA_EASE_OUT     /* Bézier 0 0 0,58 1 */
} lp_curva;

/* De 0 a 1. Fuera de 0..1 se queda en el extremo; si «avance» no es un número, 0. */
double lp_curva_en(lp_curva curva, double avance);

typedef struct {
    double borde;     /* x del borde izquierdo del panel */
    double contenido; /* 0 = no se ve, 1 = entero. Forma del fundido [APROX] */
    bool fin;         /* ya no se mueve nada */
} lp_menu_mov;

/* «ms» cuenta desde que empieza la animación. Lo que pasa entre el botón y ese instante no está medido,
 * ni tampoco dar la vuelta a medio camino. */
lp_menu_mov lp_menu_entra(double ms); /* primero el panel, vacío; luego el contenido */
lp_menu_mov lp_menu_sale(double ms);  /* primero se apaga el contenido; luego se va el panel */
/* Desde qué milisegundo de su entrada se ve entero lo que se puede tocar: antes, un toque iría a ciegas. */
double lp_menu_se_ve(void);

/* El foco pasa de una tarjeta a otra. «ms» cuenta desde que se apaga el anillo viejo, que es de golpe. */
typedef struct {
    double destello; /* luz de la tarjeta nueva, de 0 a 1. Entra por el lado hacia el que va el foco */
    double anillo;   /* el de la tarjeta nueva, de 0 a 1 */
    double corre;    /* puntos que le faltan al destello para llegar a su sitio, en el sentido del foco */
    bool fin;
} lp_foco_mov;
lp_foco_mov lp_foco_cambia(double ms); /* forma entre los puntos medidos, [APROX] */
/* Se pulsa hacia arriba en la primera, o hacia abajo en la última: el foco no se mueve, pero su anillo se apaga de golpe,
 * sale el destello y el anillo vuelve. Aquí al destello le falta por fuera: sale hacia el lado que se pulsa. */
lp_foco_mov lp_foco_tope(double ms);

/* La luz que cruza por dentro la tarjeta con foco, de izquierda a derecha. Todo en anchos de esa tarjeta: la luz ocupa
 * dos, apagada en los lados y llena en medio. */
double lp_luz_cruza(double ms);     /* dónde está su medio; en 0 y al final, la luz queda entera fuera */
double lp_luz_dura(void);           /* lo que tarda una pasada, en ms */
double lp_luz_espera(bool primera); /* ms sin luz: desde que se abre o cambia el foco, o entre dos pasadas */

/* La lista del menú. Todo en puntos del lienzo; lo desplazado es lo que ha subido la lista.
 * El destino [APROX] encaja con los dos casos medidos: la tarjeta con foco, al centro de la zona visible, sin
 * pasar del principio ni del final.
 * centro: el de la tarjeta, sin desplazar. fondo: borde de abajo de la última. abajo: hasta dónde es segura. */
double lp_lista_destino(double centro, double fondo, double abajo);
/* Empieza a la vez que el cambio de foco. Si cambia a medio camino, se vuelve a empezar desde donde esté. */
double lp_lista_en(double desde, double hasta, double ms);

/* Del menú a un panel, y al revés. */
typedef struct {
    double viejo; /* luz de lo que se va, de 1 a 0: no se mueve */
    double nuevo; /* luz de lo que viene, de 0 a 1 */
    double dx;    /* cuánto le falta a lo nuevo para llegar a su sitio, desde la derecha */
    bool fin;
} lp_panel_mov;
/* La carátula que llega, sobre su hueco: cuánto se ve, «ms» después de llegar. «juegos.caratula.llega» de la tabla. */
double lp_caratula_llega(double ms);
double lp_caratula_llega_dura(void);

lp_panel_mov lp_panel_entra(double ms);
lp_panel_mov lp_panel_vuelve(double ms); /* sin deslizar: lo viejo se apaga y, después, lo nuevo se enciende */
double lp_panel_se_ve(void); /* como lp_menu_se_ve, al entrar */
double lp_panel_vuelve_se_ve(void); /* y al volver */

/* De una página de ajustes a otra, y también al volver: igual en los dos sentidos. Todo va desde el centro de la
 * pantalla. docs/diseno/e4.md, 6. */
typedef struct {
    double viejo, viejo_escala; /* luz y tamaño de la que se va */
    double nuevo, nuevo_escala; /* de la que viene: no empieza hasta que la otra ya no se ve */
    bool fin;
} lp_pagina_mov;
lp_pagina_mov lp_pagina_cambia(double ms);
double lp_pagina_se_ve(void); /* como lp_menu_se_ve */

/* De una pantalla a otra (emparejar, la dirección, volver): nunca se desliza. La tabla exacta de «pantalla.paso», un valor
 * por fotograma de 60 y entre dos, en recta. La vuelta, igual que la ida [APROX]: solo se ha medido entrar. */
lp_pagina_mov lp_pantalla_cambia(double ms);
/* Lo que se mueve es el contenido: el fondo y el orbe se quedan quietos y encendidos. Esta es la luz de los de la que se
 * va, puestos sobre los de la que llega (con el mismo fondo, no se nota; el orbe que solo está en una, se funde). */
double lp_pantalla_detras(double ms);
/* Lo que hay que correr una capa puesta en «posicion», además de escalarla, para que encoja hacia «centro». */
double lp_corre_escala(double escala, double centro, double posicion);

/* El teclado: sube desde abajo y se enciende a la vez («teclado.entra», la tabla exacta). «baja»: puntos que le faltan por
 * subir; «luz», de 0 a 1. Al irse, lo mismo al revés [APROX]: ninguna fuente enseña irse al teclado en la Portal. */
typedef struct {
    double baja, luz;
    bool fin;
} lp_teclado_mov;
lp_teclado_mov lp_teclado_entra(double ms);
lp_teclado_mov lp_teclado_sale(double ms);
/* Desde que se cambia de página hasta que empieza a subir, cuando la página es del teclado. [APROX]: una sola toma. */
double lp_teclado_espera(void);

/* Abrir los ajustes desde el menú rápido, y dejarlos (docs/diseno/e4.md, 6). Jugando, el juego y el menú se apagan a la vez y
 * sin moverse, y después crecen los ajustes. */
lp_pagina_mov lp_ajustes_jugando(double ms);
/* Fuera del juego, y al dejarlos: luz de la pantalla que se va, de 1 a 0, encima de la otra. */
double lp_ajustes_funde(double ms);
double lp_ajustes_funde_dura(void);

/* Elegir en una lista (docs/diseno/e4.md, 6): la marca vieja se apaga, la nueva crece como un círculo y dentro se dibuja
 * la señal. Solo entonces se va la página, con el anillo puesto hasta el final. */
typedef struct {
    double vieja; /* luz */
    double crece; /* tamaño de la nueva, de 0 a 1 */
    double senal; /* cuánto trazo lleva dibujado, de 0 a 1 */
    bool fin;
} lp_marca_mov;
lp_marca_mov lp_marca_cambia(double ms);
double lp_marca_espera(void); /* cuándo empieza a irse la página */

/* El interruptor. Medido al encenderlo; al apagarlo, igual [APROX]. */
typedef struct {
    double falta; /* de lo que corre la bola, de 1 a 0 */
    double color; /* cuánto hay del nuevo, de 0 a 1 */
    bool fin;
} lp_interruptor_mov;
lp_interruptor_mov lp_interruptor_mueve(double ms);

/* El diálogo: primero se oscurece lo de detrás y luego sube la franja con todo lo suyo. */
typedef struct {
    double velo;   /* de 0 a 1 */
    double franja; /* lo que le falta para llegar a su sitio, de 1 (fuera) a 0 */
    bool fin;
} lp_dialogo_mov;
lp_dialogo_mov lp_dialogo_entra(double ms);
lp_dialogo_mov lp_dialogo_sale(double ms); /* [APROX] lo mismo al revés: no está medido */
double lp_dialogo_se_ve(void);

/* La estela de espera de la primera configuración (docs/diseno/e4.md, 14): sale de un punto, crece hacia la derecha, la
 * cola la alcanza y se apaga. Se repite [APROX]: en la fuente solo se ve entera una vez. */
typedef struct {
    double cola, cabeza; /* de 0 a 1, de su recorrido */
    double luz;
} lp_espera_mov;
lp_espera_mov lp_espera_en(double ms);
double lp_espera_ciclo(void);

/* Cambiar de pestaña (docs/diseno/juegos.md, 9). «ms» cuenta desde que salta el círculo de la elegida. Todo se corre
 * hacia el mismo lado: a la derecha si se va a una de la izquierda, y al revés. Los «dx» van en ese sentido. */
typedef struct {
    double viejo, viejo_dx; /* luz de lo que se va y cuánto se ha corrido ya */
    double nuevo, nuevo_dx; /* luz de lo que viene y cuánto le falta para llegar */
    bool fin;
} lp_pestana_mov;
/* «a_conectar»: «Conectar» no entra de lado, se enciende en su sitio cuando lo otro ya se ha ido. */
lp_pestana_mov lp_pestana_cambia(double ms, bool a_conectar);

/* Cuánto está desenfocado el orbe, de 0 (nítido) a 1, «ms» desde que salta el círculo de la pestaña. Enfocando va de 1
 * a 0, y al revés. «arranca»: lo que tarda en empezar a cambiar; sin cambio de pestaña, se empieza por ahí [APROX]. */
double lp_orbe_desenfoque(double ms, bool enfoca);
double lp_orbe_desenfoque_dura(bool enfoca);
double lp_orbe_desenfoque_arranca(bool enfoca);
double lp_orbe_desenfoque_desde(double u, bool enfoca); /* desde qué «ms» seguir si ya va por «u»: a medio cambio */

/* Bajar o subir una fila de la cuadrícula: el anillo viejo se apaga en el acto, la lista corre y frena, y al parar salen
 * el anillo, la sombra y el nombre de la nueva. */
typedef struct {
    double falta; /* de lo que tiene que rodar, de 1 a 0 */
    double foco;  /* de 0 a 1 */
    bool fin;
} lp_fila_mov;
lp_fila_mov lp_fila_rueda(double ms);

/* El foco pasa de una carátula a otra sin que ruede la lista (docs/diseno/juegos.md, 13). «ms» cuenta desde que se apaga el
 * anillo viejo, que es de golpe. */
typedef struct {
    double vieja;    /* sombra y nombre de la que lo pierde, de 1 a 0 */
    double nueva;    /* los de la que lo recibe, de 0 a 1 */
    double anillo;   /* de 0 a 1 */
    double destello; /* la luz que entra por el lado hacia el que va el foco, de 0 a 1 */
    double corre;    /* puntos que le faltan para llegar a su sitio, en el sentido del foco */
    bool fin;
} lp_caratula_mov;
lp_caratula_mov lp_caratula_cambia(double ms);

/* La luz de la carátula con foco (docs/diseno/juegos.md, 12). «ms» cuenta desde que le llega el foco. Son degradados en
 * línea recta que se mueven: dónde empiezan y dónde acaban, en lados de la caja (0,0 arriba a la izquierda, 1,1 abajo a la
 * derecha), aunque caiga fuera de ella. */
typedef struct {
    double x0, y0, x1, y1;
} lp_recta;
/* La del anillo: oscura en medio y clara en los dos extremos y de ahí en adelante. Se repite cada lp_luz_anillo_dura. */
lp_recta lp_luz_anillo(double ms);
double lp_luz_anillo_dura(void);
/* La que cruza por dentro: encendida en medio y apagada en los extremos. Una pasada, desde lp_luz_caratula_espera y cada
 * lp_luz_caratula_dura; al empezar y al acabar está entera fuera. */
lp_recta lp_luz_caratula(double ms);
double lp_luz_caratula_espera(void);
double lp_luz_caratula_dura(void);

/* El foco llega a una pestaña: antes que el anillo se enciende un momento su círculo, por el lado hacia el que va. */
typedef struct {
    double luz;   /* de 0 a 1 */
    double falta; /* puntos para llegar a su sitio, en el sentido del foco */
    bool fin;
} lp_brillo_mov;
lp_brillo_mov lp_pestana_brillo(double ms);

/* La ayuda «L1 / R1»: luz de 0 a 1 al irse, que es al pulsar o tocar algo, y al volver. */
double lp_ayuda_sale(double ms);
double lp_ayuda_entra(double ms);
double lp_ayuda_dura(bool entra);
double lp_ayuda_quieta(void); /* ms sin pulsar nada hasta que empieza a volver */

/* La barra de desplazamiento, desde que se para la lista: luz de 0 a 1. Cuándo se va, [APROX]. */
double lp_barra_luz(double ms);
double lp_barra_sale(void); /* cuándo ya se ve del todo */
double lp_barra_dura(void);

typedef struct {
    bool se_ve[LP_ANILLOS];
    double radio[LP_ANILLOS]; /* solo vale si se ve; el orbe mide LP_CONECTANDO_ORBE */
    double luz[LP_ANILLOS];   /* de 0 a 1, relativa a su máximo, que no está medido. 0 si no se ve */
    double borde;             /* luz del borde del orbe, de 0 a 1: 1 es su máximo. Forma [APROX] */
    unsigned consejo;         /* cuántas veces ha cambiado el consejo */
    double consejo_luz;       /* 0 = no se ve, 1 = entero. Forma del fundido [APROX] */
} lp_conectando_mov;

/* «ms» cuenta desde que sale el primer anillo; se repite sola. El borde se enciende un poco antes: para verlo
 * también la primera vez se empieza en LP_CONECTANDO_INICIO_MS, que es negativo. */
#define LP_CONECTANDO_INICIO_MS (-213.0) /* [APROX] sale de alargar la curva del borde hasta 0 */
lp_conectando_mov lp_conectando_en(double ms);
double lp_conectando_ciclo(void); /* cada cuánto se repiten los anillos y el borde, en ms */
/* Los consejos: cada cuánto cambian, desde qué «ms» no se está cambiando ninguno (hasta el cambio siguiente) y lo que tarda
 * en entrar uno, de nada a entero. */
double lp_conectando_consejo_cada(void);
double lp_conectando_consejo_quieto(void);
double lp_conectando_consejo_entra(void);
#define LP_CONECTANDO_ORBE 356.6  /* radio del orbe con el que se midieron los anillos (conectar.orbe) */

/* El halo de detrás del orbe se enciende al empezar a conectar y ya no baja: de 0 a 1, «ms» desde
 * LP_CONECTANDO_INICIO_MS. */
double lp_conectando_halo(double ms);
double lp_conectando_halo_dura(void);

/* Por dónde va la vuelta de las estrellas del orbe en reposo, de 0 a 1 (sin llegar a 1).
 * Solo está medido cuánto dura; cómo se mueven dentro, no. */
double lp_orbe_vuelta(double ms);

#endif
