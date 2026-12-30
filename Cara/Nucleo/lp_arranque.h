/* Encender y apagar: qué se ve en cada instante. C portable. Los tiempos y las curvas son los leídos fotograma a fotograma
 * (docs/medidas/tabla.json: desbloqueo.circulo.*, arranque.orbe.circulo y arranque.barra; docs/diseno/e6.md); [APROX] es lo
 * que no se ha podido medir. Todo en ms y en puntos del lienzo; las luces, de 0 a 1. Con lo que no sea un número, el
 * principio. Quien lo pone en capas es LPArranque. */
#ifndef LP_ARRANQUE_H
#define LP_ARRANQUE_H

#include <stdbool.h>
#include "lp_foco.h"
#include <stddef.h>

#define LP_AR_CIRCULO 70.6 /* el radio del círculo con el logo (desbloqueo.logo) */
#define LP_AR_MANCHA 78.0  /* el de la mancha de luz, donde cae a la mitad */
#define LP_AR_ORBE 356.6   /* el del orbe (conectar.orbe) */

/* Lo que tiene que durar la carga para que salga la barra debajo del logo. */
#define LP_AR_BARRA_ESPERA 3540.0
#define LP_AR_BARRA_HASTA 8410.0 /* tres vueltas y la cuarta cortada; después, el logo solo */
/* El logo dura al encender lo que en la fuente (nº 7), aunque la app cargue antes: lo pidió el usuario. */
#define LP_AR_LOGO_DURA 12700.0
/* Lo que le queda cuando lleva «ms» puesto; 0 si ya se puede ir. */
double lp_ar_logo_falta(double ms);

/* El logo se va sobre la página vacía, no a negro. A los LP_AR_LOGO_SIGUE ms empieza lo de «despierta»: la página y un golpe del
 * resplandor se apagan ya con la barra de estado puesta. */
#define LP_AR_LOGO_SALE 65.0
#define LP_AR_LOGO_SIGUE 125.0
typedef struct {
    double logo;
    double fondo;
    double resplandor;
    bool fin;
} lp_ar_adios;
lp_ar_adios lp_ar_deja_el_logo(double ms);

/* La primera vez no hay desbloqueo: del logo se pasa a una página (la del menú rápido). */
typedef struct {
    double logo;
    double fondo;   /* el de la página, vacía */
    double encima;  /* todo lo nuestro: al irse, lo escrito en ella */
    bool fin;
} lp_ar_primera;
lp_ar_primera lp_ar_a_la_pagina(double ms);

/* La pantalla de desbloqueo, desde que entra la barra de estado. */
typedef struct {
    double barra;                /* la de estado */
    double mancha, mancha_radio; /* el punto de luz que crece */
    double resplandor;           /* el azul de detrás */
    double circulo;              /* el blanco, con el logo calado: sale de la mancha */
    double anillo, anillo_radio;
    double textos;
    bool fin;
} lp_ar_despierto;
lp_ar_despierto lp_ar_despierta(double ms);

/* Al desbloquear. Con el resplandor solo pasa un rato que no es de carga: dura lo mismo en dos aparatos. */
typedef struct {
    double circulo, radio;
    double borroso; /* cuánto hay del círculo desenfocado */
    double textos;
    double resplandor; /* y con él, lo negro y la barra: debajo está la página vacía */
    bool fin;
} lp_ar_suelto;
lp_ar_suelto lp_ar_desbloquea(double ms);

/* El orbe se forma sobre la página vacía, desde la primera luz. */
#define LP_AR_COLAS 5
typedef struct {
    double radio;              /* el del aro */
    double giro;               /* la cabeza de la luz: grados desde arriba, en el sentido del reloj */
    double colas[LP_AR_COLAS]; /* cuánto se ve cada dibujo de la luz: de más corta y gorda a más larga y fina */
    double grueso, fino;       /* el aro entero, que adelgaza */
    double nube, corona;       /* el azul alrededor: al principio, lleno; luego, solo por fuera del aro */
    double inunda;             /* el azul de toda la pantalla */
    double dentro;             /* el que asoma por dentro del aro */
    double tapa;               /* 1 = dentro del aro aún se ve la página, y no el orbe */
    double pagina;             /* lo de fuera del aro: al irse queda la pantalla de siempre */
    double ayuda, barra, cuerpo, pestanas; /* los textos de «Conectar» */
    bool fin;
} lp_ar_orbe;
lp_ar_orbe lp_ar_forma(double ms);
double lp_ar_orbe_dura(void);
#define LP_AR_LETRAS 3680.0 /* cuándo empiezan a entrar los textos [C] */

/* Los grados que mide cada dibujo de la luz, y el ancho del trazo por la cola, en puntos con el aro a su tamaño. */
typedef struct {
    double grados, cuerpo;
} lp_ar_cola;
extern const lp_ar_cola lp_ar_colas[LP_AR_COLAS];

/* Las chispas que suelta. [APROX] cuántas y hasta dónde. */
#define LP_AR_CHISPAS 240
typedef struct {
    double x, y;   /* desde el centro, en puntos del lienzo */
    double angulo; /* hacia dónde va, en grados */
    double luz;
} lp_ar_chispa;
lp_ar_chispa lp_ar_chispa_en(size_t cual, double ms);
void lp_ar_chispa_vida(size_t cual, double *nace, double *muere);

/* La barra de espera: por dónde van sus dos bordes, de 0 a 1 de su largo. Iguales = no se ve. Se repite. La de apagar no es la
 * del arranque: va a otro paso, y al final se apaga en vez de encogerse. */
typedef struct {
    double izquierda, derecha, luz;
} lp_ar_espera;
lp_ar_espera lp_ar_barra(double ms, bool apagando);
#define LP_AR_VUELTA 1379.0       /* la del arranque */
#define LP_AR_VUELTA_APAGA 1280.0 /* la de apagar [APROX] */

/* Apagar (docs/diseno/e6.md, 7). Desde que lo de detrás pasa a negro, de golpe; la barra de estado se queda hasta el final.
 * [APROX] cuánto dura: el sistema actual solo se ha visto reiniciando. */
typedef struct {
    double barra; /* la de estado */
    double texto;
    double pagina; /* el fondo, y con él la barra de espera */
    double espera; /* por qué ms de su vuelta va la barra; negativo = aún no ha salido */
    bool fin;      /* todo negro */
} lp_ar_apagado;
/* «reinicia»: lo mismo, con su rótulo, y se va a negro mucho antes; lo que sigue es el logo. */
lp_ar_apagado lp_ar_apaga(double ms, bool reinicia);
double lp_ar_apaga_dura(bool reinicia);
/* Antes, ya sin el panel, la pantalla de siempre se queda entera estos ms y pasa a negro casi de golpe (e6.md, 7). */
#define LP_AR_AUN_SE_VE 720.0
#define LP_AR_A_NEGRO 35.0

/* El panel «Apagar» y «Reiniciar» de antes (A2). Al elegir se va, lo de detrás recupera su luz y entonces pasa a negro. */
typedef struct {
    double panel; /* con sus botones */
    double velo;  /* lo que oscurece lo de detrás, de su máximo */
    bool fin;
} lp_ar_panel_mov;
lp_ar_panel_mov lp_ar_panel_entra(double ms);
lp_ar_panel_mov lp_ar_panel_sale(double ms);
/* El círculo que pierde el foco; el que lo gana se enciende de golpe. */
double lp_ar_panel_apaga(double ms);
double lp_ar_panel_apaga_dura(void);

typedef enum { LP_AR_APAGAR, LP_AR_REINICIAR, LP_AR_ELECCIONES } lp_ar_eleccion; /* nace en «Apagar» */
lp_ar_eleccion lp_ar_panel_mover(lp_ar_eleccion foco, lp_dir dir);

#endif
