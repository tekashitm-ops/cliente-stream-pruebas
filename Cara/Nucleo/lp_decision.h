/* Qué pasa al tocar «Conectar» o un juego, según cómo está el PC.
 * Solo decide: no llama a nada ni guarda nada.
 * Los juegos van por su número; 0 significa «ninguno». */
#ifndef LP_DECISION_H
#define LP_DECISION_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    LP_PC_BUSCANDO,      /* aún no se sabe si está, o si está emparejado */
    LP_PC_APAGADO,
    LP_PC_SIN_EMPAREJAR,
    LP_PC_LISTO          /* encendido y emparejado */
} lp_pc;

/* En qué ha quedado el aviso de encendido. Ninguno dice que haya llegado: eso solo se sabe si el PC contesta. */
typedef enum {
    LP_AVISO_NINGUNO,
    LP_AVISO_ENVIANDO,
    LP_AVISO_NO_SALE,  /* iOS no ha dejado mandar ni uno */
    LP_AVISO_DIRECTO,  /* solo a sus últimas direcciones: a un PC apagado casi nunca le llega */
    LP_AVISO_A_TODOS   /* a toda la red, que es lo que despierta a un PC */
} lp_aviso;

typedef struct {
    lp_pc pc;
    uint32_t abierto;     /* lo que está abierto en el PC; 0 = libre. Solo cuenta con LP_PC_LISTO */
    uint32_t escritorio;  /* número de la entrada del escritorio; 0 = no la tiene, o aún no ha dado la lista */
    bool puede_encender;  /* hay datos para encenderlo por la red */
    bool hay_pc;          /* se conoce alguno; false = nunca se ha encontrado, o se ha olvidado */
    bool cerrando;        /* se le ha pedido que cierre lo abierto y aún no ha contestado */
    lp_aviso aviso;       /* el último de encendido, mientras el PC no conteste */
    bool sin_permiso;     /* iOS no deja a la app usar la red local */
} lp_estado;

typedef enum {
    LP_NADA,             /* petición sin sentido (juego 0) */
    LP_ESPERAR,          /* seguir buscando el PC, o que acabe de cerrar, y decidir otra vez */
    LP_ENCENDER,         /* encender el PC y decidir otra vez cuando responda */
    LP_SIN_PERMISO,      /* sin red local no se le puede ni buscar ni encender: decirlo */
    LP_NO_SE_ENCIENDE,   /* apagado y no hay forma de encenderlo: avisar */
    LP_EMPAREJAR,
    LP_PEDIR_LISTA,      /* «Conectar» sin saber cuál es el escritorio: pedir los juegos y decidir otra vez */
    LP_LANZAR,           /* abrir «juego» */
    LP_REANUDAR,         /* volver a «juego», que ya está abierto */
    LP_CERRAR_Y_LANZAR,  /* cerrar «cerrar» sin preguntar y abrir «juego» */
    LP_PREGUNTAR         /* hay otro juego abierto («cerrar»): no tocar nada sin preguntar */
} lp_accion;

typedef struct {
    lp_accion accion;
    uint32_t juego;      /* el que se abre o se reanuda; en LP_PREGUNTAR, el pedido */
    uint32_t cerrar;     /* el abierto que habría que cerrar; si no, 0 */
} lp_decision;

/* Si lo que pasa es que falta el permiso de red local, y no que el PC esté apagado. */
bool lp_falta_permiso(const lp_estado *estado);

/* «Conectar» entra directo: vuelve a lo que haya abierto y, si no hay nada, abre el escritorio. Nunca cierra un juego. */
lp_decision lp_decidir_conectar(const lp_estado *estado);

/* Tocar un juego de la pantalla de juegos. */
lp_decision lp_decidir_juego(const lp_estado *estado, uint32_t juego);

#endif
