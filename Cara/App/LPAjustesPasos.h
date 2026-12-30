/* Los ajustes por dentro: qué páginas hay, qué filas lleva cada una y qué pasa al pulsar un botón o tocar una fila.
 * En C para probarlo en Linux (tests/test_ajustes.py). No guarda nada: devuelve la orden, y la cumple LPAjustes. */
#ifndef LP_AJUSTES_PASOS_H
#define LP_AJUSTES_PASOS_H

#include <stdbool.h>
#include <stddef.h>

#include "LPAjustesValores.h"
#include "lp_decision.h"

typedef enum {
    LP_AJ_PORTADA,    /* las casillas y, abajo, dos enlaces: las licencias y apagar */
    /* Las ocho casillas, en el orden de la fuente: de izquierda a derecha y de arriba abajo. */
    LP_AJ_RED,
    LP_AJ_SISTEMA,    /* la única de dos columnas */
    LP_AJ_ACCESIBILIDAD,
    LP_AJ_CUENTA,     /* aquí, el PC emparejado: emparejar otro y olvidarlo */
    LP_AJ_PANTALLA,   /* brillo, resolución, fluidez y datos */
    LP_AJ_MANDO,
    LP_AJ_SONIDO,
    LP_AJ_NUBE,
    /* Tablas de información: ni foco ni nada que pulsar. */
    LP_AJ_RED_ESTADO,
    LP_AJ_SISTEMA_INFO,
    LP_AJ_CUENTA_PC,
    LP_AJ_RESOLUCION, /* las tres listas de valores */
    LP_AJ_FLUIDEZ,
    LP_AJ_DATOS,
    LP_AJ_LICENCIAS,  /* solo texto */
    LP_AJ_NUBE_JUEGO, /* uno de los guardados en «Juegos en la nube» */
    LP_AJ_OCULTOS,    /* los juegos que no salen en «Juegos»: elegir uno lo vuelve a mostrar */
    LP_AJ_NUBE_CUENTA /* con qué entra sola en la cuenta de esos juegos */
} lp_aj_pagina;

#define LP_AJ_CASILLAS 8 /* de LP_AJ_RED a LP_AJ_NUBE */
#define LP_AJ_LARGO 64 /* bytes de un nombre o de un valor */
#define LP_AJ_RESOLUCIONES 8
#define LP_AJ_FLUIDECES 4
#define LP_AJ_WEB 200 /* los juegos de nube guardados que caben: LP_WB_MAX */
#define LP_AJ_FILAS 208 /* ellos y las demás filas de su página */
#define LP_AJ_NINGUNA ((size_t)-1)

/* «Cerrar sesión» tarda un momento: en su fila se lee cómo va, y al acabar, que ya está. */
typedef enum { LP_AJ_SESION_SIN, LP_AJ_SESION_CERRANDO, LP_AJ_SESION_CERRADA } lp_aj_sesion;

/* Lo que hay guardado y lo que se puede elegir. Lo rellena LPAjustes. */
typedef struct {
    char resoluciones[LP_AJ_RESOLUCIONES][LP_AJ_LARGO];
    size_t resoluciones_n, resolucion; /* la elegida, o LP_AJ_NINGUNA */
    size_t de_4k;                      /* cuál es 4K, o LP_AJ_NINGUNA */
    int fluideces[LP_AJ_FLUIDECES];
    size_t fluideces_n;
    int fps, kbps;
    double brillo; /* de 0 a 1 */
    /* Del PC. Nombre y dirección, solo a pantalla: ni guardar ni registrar. */
    bool jugando;  /* encima del juego: el PC se ve, pero no se cambia */
    bool hay_pc;
    lp_pc pc;
    char pc_nombre[LP_AJ_LARGO], pc_direccion[LP_AJ_LARGO];
    /* Del iPhone. Vacío = no se sabe, y entonces no sale. */
    char conexion[LP_AJ_LARGO], version[LP_AJ_LARGO], modelo[LP_AJ_LARGO], sistema[LP_AJ_LARGO], ip[LP_AJ_LARGO];
    char mando[LP_AJ_LARGO], mando_bateria[LP_AJ_LARGO]; /* sin mando = no hay ninguno conectado */
    char salida[LP_AJ_LARGO];                            /* por dónde sale el sonido */
    int de_nube;                                         /* cuántos juegos del PC son de la nube */
    /* Los de nube que se abren en una web. */
    char web[LP_AJ_WEB][LP_AJ_LARGO];
    size_t web_n;
    char web_sitio[LP_AJ_LARGO]; /* donde se buscan; vacío = aún no se ha escrito */
    lp_aj_sesion web_sesion;
    /* Los ocultados. Si hay más de los que caben, entran según se van mostrando los otros. */
    char ocultos[LP_AJ_FILAS][LP_AJ_LARGO];
    size_t ocultos_n;
    bool web_correo, web_clave, web_entra; /* si hay uno y otra guardados, y si se usan. Aquí no llegan */
    char botones[3][LP_AJ_LARGO]; /* TEMPORAL: los últimos pulsados, el último primero (LPUltimoBoton) */
} lp_aj_datos;

/* Copia lo que quepa sin partir una letra, con «…» si no cabe entero. Admite NULL. */
void lp_aj_copiar(char fin[LP_AJ_LARGO], const char *que);

#define LP_AJ_HONDO 3 /* portada, página y lista */

typedef enum { LP_AJ_SIN_PREGUNTA, LP_AJ_PREGUNTA_4K, LP_AJ_PREGUNTA_OLVIDAR, LP_AJ_PREGUNTA_WEB_QUITAR,
               LP_AJ_PREGUNTA_WEB_CERRAR, LP_AJ_PREGUNTA_WEB_OLVIDAR } lp_aj_pregunta;

typedef struct {
    struct {
        lp_aj_pagina pagina;
        size_t foco; /* de sus filas */
    } pila[LP_AJ_HONDO];
    size_t n;
    lp_aj_pregunta pregunta; /* el diálogo, encima de la página */
    size_t foco_boton; /* 0 = el de la derecha, que es el principal */
} lp_aj_estado;

typedef enum {
    LP_AJ_ARRIBA, LP_AJ_ABAJO, LP_AJ_IZQUIERDA, LP_AJ_DERECHA, LP_AJ_ACEPTAR, LP_AJ_VOLVER
} lp_aj_boton;

typedef enum {
    LP_AJ_NADA,
    LP_AJ_SALIR,            /* volver desde la portada */
    LP_AJ_PONER_RESOLUCION, /* «indice» de las resoluciones */
    LP_AJ_PONER_FLUIDEZ,    /* «indice» de las fluideces */
    LP_AJ_PONER_DATOS,      /* «indice» de lp_aj_kbps */
    LP_AJ_PONER_BRILLO,     /* «valor», de 0 a 1 */
    LP_AJ_EMPAREJAR,        /* no hay ninguno emparejado */
    LP_AJ_EMPAREJAR_OTRO,   /* el de ahora sigue hasta que el otro esté emparejado */
    LP_AJ_DIRECCION,        /* escribir la del PC */
    LP_AJ_OLVIDAR,          /* ya ha dicho que sí */
    LP_AJ_WEB_ANADIR,       /* abrir la web donde se busca; si no se sabe cuál, escribirla */
    LP_AJ_WEB_DIRECCION,    /* escribir otra */
    LP_AJ_WEB_ABRIR,        /* «indice» de los guardados */
    LP_AJ_WEB_QUITAR,       /* «indice» de los guardados; ya ha dicho que sí */
    LP_AJ_WEB_CERRAR,       /* borrar lo que las webs han dejado en la app; ya ha dicho que sí */
    LP_AJ_APAGAR,           /* «Apagando…» y la pantalla en negro: la app sigue abierta */
    LP_AJ_MOSTRAR,          /* «indice» de los ocultos */
    LP_AJ_WEB_PEGAR,        /* guardar el juego del enlace que se haya copiado */
    LP_AJ_WEB_CORREO,       /* escribir el de la cuenta */
    LP_AJ_WEB_CLAVE,        /* y su contraseña */
    LP_AJ_WEB_ENTRAR,       /* entrar sola con ellos, o dejar de hacerlo */
    LP_AJ_WEB_OLVIDAR       /* borrarlos; ya ha dicho que sí */
} lp_aj_que;

typedef struct {
    lp_aj_que que;
    size_t indice;
    double valor;
} lp_aj_orden;

lp_aj_estado lp_aj_empezar(void);
lp_aj_orden lp_aj_pulsar(lp_aj_estado *estado, const lp_aj_datos *datos, lp_aj_boton boton);
/* Con el dedo: el foco va a esa fila (o a ese botón del diálogo) y se acepta. La barra del brillo solo coge el foco:
 * su valor lo da el dedo. */
lp_aj_orden lp_aj_tocar(lp_aj_estado *estado, const lp_aj_datos *datos, size_t indice);

typedef enum {
    LP_AJ_CASILLA,
    LP_AJ_ENLACE,
    LP_AJ_VALOR,       /* abre una lista */
    LP_AJ_BARRA,
    LP_AJ_OPCION,      /* de una lista; «puesto» = la elegida */
    LP_AJ_ABRE,        /* lleva a otra página: con flecha */
    LP_AJ_DATO,        /* de una tabla de información */
    LP_AJ_MENU         /* de la columna izquierda de «Sistema»; lo demás de esa página va a la derecha */
} lp_aj_tipo;

typedef enum {
    LP_AJ_I_RED, LP_AJ_I_SISTEMA, LP_AJ_I_ACCESIBILIDAD, LP_AJ_I_CUENTA, LP_AJ_I_PANTALLA, LP_AJ_I_MANDO, LP_AJ_I_SONIDO,
    LP_AJ_I_NUBE, LP_AJ_I_LICENCIAS, LP_AJ_I_APAGAR
} lp_aj_icono;

typedef struct {
    lp_aj_tipo tipo;
    char nombre[LP_AJ_LARGO], valor[LP_AJ_LARGO];
    bool puesto;
    double lleno;     /* de la barra, de 0 a 1 */
    lp_aj_icono icono;
    lp_aj_pagina abre; /* la página a la que lleva; LP_AJ_PORTADA = a ninguna */
    lp_aj_que da;      /* o la orden que da */
} lp_aj_fila;

typedef struct {
    lp_aj_pagina pagina;
    const char *titulo;
    lp_aj_fila filas[LP_AJ_FILAS];
    size_t n, foco; /* LP_AJ_NINGUNA = ninguna lo tiene */
    const char *mensaje; /* lo único que hay en la página, en el centro; NULL = ninguno */
    bool pregunta;
    size_t foco_detras; /* con la pregunta, la fila que lo tenía */
    const char *pregunta_titulo, *pregunta_texto, *pregunta_si, *pregunta_no;
    size_t foco_boton;
    const char *nota; /* debajo de las filas: se lee y no se toca; NULL = ninguna */
} lp_aj_vista;

void lp_aj_ver(const lp_aj_estado *estado, const lp_aj_datos *datos, lp_aj_vista *vista);
/* El foco, al guardado «indice»: el que se acaba de pegar. En otra página no hace nada. */
void lp_aj_enfocar_guardado(lp_aj_estado *estado, const lp_aj_datos *datos, size_t indice);
/* La página que se va: con lo ya elegido y sin foco, como en la fuente. */
void lp_aj_ver_la_que_se_va(const lp_aj_estado *antes, const lp_aj_datos *datos, lp_aj_vista *vista);
/* Si al irse se ve cómo la marca pasa de una opción a otra. Volviendo sin elegir, o eligiendo la que ya estaba, no; tras
 * contestar a una pregunta tampoco: la tapa el diálogo [APROX]. */
bool lp_aj_marca_cambia(const lp_aj_vista *antes, const lp_aj_vista *se_va);

#endif
