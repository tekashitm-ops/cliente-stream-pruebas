/* Emparejar y añadir el PC por dirección, con las páginas de la primera configuración de la fuente: qué hay dibujado y
 * dónde, a dónde va el foco y qué hace cada botón. En C para probarlo en Linux (tests/test_emparejar.py) y verlo sin
 * simulador (tools/fidelidad/maqueta_emparejar.py). LPEmparejarHoja solo pinta lo que sale de aquí; los números son de la
 * piel (Cara/Piel/lp_piel_emparejar.h). */
#ifndef LP_EMPAREJAR_ESCENA_H
#define LP_EMPAREJAR_ESCENA_H

#include "LPAvisoEscena.h"
#include "LPEmparejarVista.h"
#include "LPEscena.h"
#include "LPTeclado.h"

#define LP_PM_PIN 8       /* bytes, con el cero */
#define LP_PM_NOMBRE 128
#define LP_PM_ESCRITO 128 /* una dirección de internet no pasa de 45; un nombre de red, de 63 por trozo */

#define LP_PM_CLAVE 128

typedef struct {
    char clave[LP_PM_CLAVE]; /* para no confundir dos con el mismo nombre; ni se ve ni se registra */
    char nombre[LP_PM_NOMBRE];
    bool emparejado;
} lp_pm_pc;

typedef struct {
    lp_em_vista vista;
    lp_pm_pc pcs[LP_EM_PCS]; /* los de las tarjetas */
    size_t pcs_n;
    char pc[LP_PM_NOMBRE]; /* el que se empareja */
    char pin[LP_PM_PIN]; /* vacío = no hay */
    char texto[LP_PM_ESCRITO];
    char foco_pc[LP_PM_CLAVE]; /* el de la tarjeta con foco; "" si no es de un PC */
    bool foco_direccion;       /* habiendo PC, el foco está en la dirección */
    size_t foco;       /* en LP_EM_TARJETAS, el botón de «vista»; en LP_EM_TECLADO, la tecla */
    size_t foco_aviso; /* el botón del diálogo */
    lp_te_estado teclado;
    bool foco_pegar;   /* el foco está en «Pegar», y no en «foco» */
    bool sin_teclado; /* aún no se ve: el mando no escribe (lo pone la hoja antes de cada botón) */
} lp_pm_datos;

/* Antes de lp_pm_poner con la vista de esos mismos. El foco se queda en el que estaba, aunque salgan otros delante. */
void lp_pm_poner_pcs(lp_pm_datos *datos, const lp_pm_pc *pcs, size_t n);
/* El PC de la tarjeta con foco ha dejado de contestar y no está en los que van a ponerse: en qué puesto hay que dejarlo para
 * que ni su tarjeta ni el foco salten. LP_PM_NINGUNO si está o si no hay que dejarlo. Con todas llenas, quita a otro. */
#define LP_PM_NINGUNO ((size_t)-1)
size_t lp_pm_se_queda(const lp_pm_datos *datos, const lp_pm_pc *pcs, size_t n);
/* La clave del PC de la última tarjeta con foco, que es la que se acaba de tocar; "" si no es de un PC. */
const char *lp_pm_pc_elegido(const lp_pm_datos *datos);
void lp_pm_pc_llenar(lp_pm_pc *pc, const char *clave, const char *nombre, bool emparejado);

/* Vacío = todo a cero, y luego esto. Al llegar al teclado o a un aviso, el foco va a su principio. pc, pin: NULL = no hay. */
void lp_pm_poner(lp_pm_datos *datos, const lp_em_vista *vista, const char *pc, const char *pin);
/* Si lo que hay en pantalla es otra página: entonces se cambia como en los ajustes. */
bool lp_pm_otra_pagina(const lp_em_vista *a, const lp_em_vista *b);

typedef enum {
    LP_PM_TOCA_BOTON, /* indice: el de vista.botones */
    LP_PM_TOCA_TECLA, /* indice: el de LPTeclado.h */
    LP_PM_TOCA_PEGAR
} lp_pm_que;

typedef enum {
    LP_PM_ARRIBA,
    LP_PM_ABAJO,
    LP_PM_IZQUIERDA,
    LP_PM_DERECHA,
    LP_PM_ACEPTAR,
    LP_PM_ATRAS,    /* el círculo de la fuente */
    LP_PM_TRIANGULO /* la ayuda de abajo que no es «Volver» */
} lp_pm_mando;

/* Verdadero si hay que hacer «accion»; si no, como mucho han cambiado el foco o el texto. */
bool lp_pm_pulsar(lp_pm_datos *datos, lp_pm_mando boton, lp_em_accion *accion);
bool lp_pm_tocar(lp_pm_datos *datos, lp_pm_que que, size_t indice, lp_em_accion *accion);
/* Con el teclado delante, y si no no hacen nada: el botón del mando que hace de tecla, mantener una (lp_te_mantener) y recoger
 * lo que se ha desplegado. Falso si no ha cambiado nada. */
bool lp_pm_atajo(lp_pm_datos *datos, lp_te_boton boton);
bool lp_pm_mantener(lp_pm_datos *datos, size_t tecla, bool escrita);
bool lp_pm_recoger(lp_pm_datos *datos);
bool lp_pm_tecleando(const lp_pm_datos *datos);

/* Los grupos, en el orden en que se pintan. */
typedef enum {
    LP_PM_FIJO,
    LP_PM_SECRETO, /* el PIN o la dirección: se tapa al salir de la app */
    LP_PM_CURSOR,
    LP_PM_FOCO,
    LP_PM_VELO,    /* del aviso */
    LP_PM_FRANJA,
    LP_PM_FRANJA_FOCO,
    LP_PM_GRUPOS
} lp_pm_grupo;

typedef struct {
    lp_pm_que que;
    size_t indice;
    double x, y, ancho, alto; /* nunca menos de 44 puntos de pantalla, menos las teclas */
    const char *nombre;       /* para VoiceOver */
    const char *detalle;      /* o NULL */
} lp_pm_toque;

#define LP_PM_PIEZAS 144
#define LP_PM_TOQUES (LP_TE_TOQUES + LP_EM_BOTONES + 1)

typedef struct {
    lp_pieza piezas[LP_PM_PIEZAS]; /* «grupo» es de lp_pm_grupo */
    size_t n;
    lp_pm_toque toques[LP_PM_TOQUES];
    size_t toques_n;
    double franja; /* con aviso, dónde empieza */
    bool espera;   /* hay estela: lp_pm_estela */
    size_t teclado_desde, teclado_n; /* las piezas del teclado, seguidas: las que suben (lp_teclado_entra) */
} lp_pm_escena;

void lp_pm_componer(const lp_pm_datos *datos, const lp_lienzo *lienzo, double puntos, lp_es_medidor medir, void *quien,
                    lp_pm_escena *escena);

/* Si las tarjetas han cambiado de sitio o de número entre dos vistas de la misma página: lo que se estuviera tocando ya no
 * es lo que hay debajo del dedo. */
bool lp_pm_se_mueven(const lp_pm_datos *antes, const lp_pm_datos *ahora);

/* Si las piezas de ese grupo son las mismas: entonces no hay que volver a pintarlo. */
bool lp_pm_igual(const lp_pm_escena *a, const lp_pm_escena *b, lp_pm_grupo grupo);

/* La estela «ms» después de salir la página: una pastilla que se apaga hacia la cola. */
lp_pieza lp_pm_estela(const lp_lienzo *lienzo, double ms);

#endif
