/* Qué aviso sale encima de «Juegos» según cómo está el PC y qué se está haciendo, y qué se lee si no hay juegos.
 * Solo decide: no llama a nada. Qué pasa al tocar un juego lo dice lp_decidir_juego. C portable. */
#ifndef LP_JUEGOS_H
#define LP_JUEGOS_H

#include <stdbool.h>
#include <stddef.h>

#include "lp_decision.h"
#include "lp_textos.h"

/* No caben más juegos de nube. No es del motor: va como un error más, fuera de la tabla de textos. [TXT-trad], la frase con la
 * que lo dice el menú de la web. */
#define LP_JU_LLENA ((LPClave)(LP_T_TOTAL + 100))
#define LP_TXT_LLENA "La biblioteca está llena. Quita alguno en Ajustes."

/* Lo que se está haciendo. */
typedef enum {
    LP_JU_LISTA,
    LP_JU_BUSCANDO,    /* ya se ha tocado uno: falta saber cómo está el PC */
    LP_JU_ENCENDIENDO,
    LP_JU_CONECTANDO,
    LP_JU_PREGUNTANDO, /* hay otro abierto en el PC */
    LP_JU_OPCIONES,    /* las de un juego: con Options, o manteniendo su carátula */
    LP_JU_ANADIR       /* las de un resultado del catálogo */
} lp_ju_fase;

typedef enum {
    LP_JU_VOLVER,
    LP_JU_CERRAR_Y_ABRIR,
    LP_JU_OCULTAR,
    LP_JU_ANADIR_SI
} lp_ju_accion;

typedef struct {
    lp_ju_fase fase;
    lp_pc pc;
    LPClave error;    /* lo último que ha fallado, o LP_T_NINGUNO */
    lp_aviso aviso;   /* el de encendido */
    bool sin_permiso; /* falta el de red local (lp_falta_permiso) */
    const char *nombre; /* en LP_JU_OPCIONES, el del juego: tiene que durar lo que la ventana */
    bool ocultos;     /* hay alguno que no sale porque se ha ocultado */
} lp_ju_datos;

typedef struct {
    lp_ju_accion accion;
    const char *titulo;
} lp_ju_boton;

#define LP_JU_BOTONES 2

/* Una ventana como las de la fuente. El botón principal, con el foco, es el último: el de la derecha. */
typedef struct {
    const char *titulo;  /* NULL = solo frases */
    const char *mensaje;
    lp_ju_boton botones[LP_JU_BOTONES];
    size_t n;            /* 0 = no hay ventana */
} lp_ju_ventana;

lp_ju_ventana lp_ju_ver(const lp_ju_datos *datos);

/* Lo que se lee donde irían los juegos cuando no se recuerda ninguno. */
const char *lp_ju_vacio(const lp_ju_datos *datos);

/* Si en esa fase hay un juego a punto de abrirse: si desaparece de la lista, hay que parar. */
/* El botón en el que empieza el foco: al preguntar, el que cierra (así lo hace la fuente); en las demás, «Cancelar». */
size_t lp_ju_foco(lp_ju_fase fase);
bool lp_ju_por_abrir(lp_ju_fase fase);

/* Si con lo que ya se sabe del PC toca preguntar: se pregunta sin esconder los juegos mientras contesta. «permiso», el que
 * ya ha dicho que se cierre. Antes de cerrar nada se vuelve a mirar qué hay abierto. */
bool lp_ju_pregunta_ya(const lp_estado *estado, uint32_t juego, uint32_t permiso);

/* Esperando al PC: hay algo que cortar con «Cancelar», y el iPhone no se apaga solo. */
bool lp_ju_en_curso(lp_ju_fase fase);

#endif
