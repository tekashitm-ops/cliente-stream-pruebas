/* Qué se lee y qué botones hay en «Conectar» según cómo está el PC y qué se está haciendo.
 * En C para probarlo en Linux (tests/test_conectar.py). Solo decide: no llama a nada. */
#ifndef LP_CONECTAR_VISTA_H
#define LP_CONECTAR_VISTA_H

#include <stdbool.h>
#include <stddef.h>

#include "lp_decision.h"
#include "lp_textos.h"

/* Lo que se está haciendo. */
typedef enum {
    LP_CN_QUIETO,
    LP_CN_CONECTANDO,
    LP_CN_ENCENDIENDO
} lp_cn_fase;

typedef enum {
    LP_CN_CONECTAR,   /* si el PC no contesta, también lo enciende: no hay otro botón para eso */
    LP_CN_CANCELAR,
    LP_CN_EMPAREJAR,  /* ahí dentro se busca y se añade por dirección */
    LP_CN_PERMISO,    /* a los Ajustes del iPhone, a activar la red local */
    LP_CN_DEJAR       /* no esperar más a que el PC diga que ha cerrado el juego */
} lp_cn_accion;

typedef struct {
    lp_cn_accion accion;
    const char *titulo;
} lp_cn_boton;

/* Como la fuente: un solo botón. Los ajustes están en el menú rápido. */
#define LP_CN_BOTONES 1
#define LP_CN_LARGO_TITULO 192 /* bytes: el nombre recortado cabe siempre */

typedef struct {
    const char *mensaje; /* NULL = ninguno: se lee «titulo» */
    char titulo[LP_CN_LARGO_TITULO]; /* a qué PC se conecta; vacío si no toca */
    lp_cn_boton botones[LP_CN_BOTONES];
    size_t n;
} lp_cn_vista;

/* error: lo último que ha fallado, o LP_T_NINGUNO. nombre: el del PC; NULL o vacío = no se sabe. */
lp_cn_vista lp_cn_ver(lp_cn_fase fase, const lp_estado *estado, LPClave error, const char *nombre);

/* Lo que se lee arriba: el mensaje o, si no hay ninguno, a qué se va a conectar. */
const char *lp_cn_titulo(const lp_cn_vista *vista);

/* Lo que queda del último fallo cuando el PC pasa a estar en «pc». Se borra cuando el PC aparece, salvo el motivo de
 * que acabara una partida: ese se queda hasta que se haga algo. */
LPClave lp_cn_error_tras_cambio(LPClave error, bool de_la_partida, lp_pc pc);

/* «Conectar» sin que el PC conteste: hay que encenderlo, una sola vez por pulsación («ya»: en esta ya se ha probado).
 * error: cómo ha acabado la pregunta al PC, o LP_T_NINGUNO si aún no se le ha preguntado. */
bool lp_cn_toca_encender(const lp_estado *estado, LPClave error, bool ya);

/* Esperando al PC: hay algo que cortar con «Cancelar», y el iPhone no se apaga solo. */
bool lp_cn_en_curso(lp_cn_fase fase);

/* Lo que de un «fin» del puente cuenta como fallo: una petición cortada, no. */
LPClave lp_cn_error(LPClave error);

#endif
