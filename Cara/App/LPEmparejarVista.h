/* Qué página toca, qué se lee y qué botones hay al emparejar y al añadir el PC por dirección.
 * En C para probarlo en Linux (tests/test_emparejar.py). Solo decide: no llama a nada. Dónde va cada cosa lo dice
 * LPEmparejarEscena. El PIN no pasa por aquí: lo pone la pantalla aparte. */
#ifndef LP_EMPAREJAR_VISTA_H
#define LP_EMPAREJAR_VISTA_H

#include <stdbool.h>
#include <stddef.h>

#include "lp_decision.h"
#include "lp_textos.h"
#include "lp_web.h"

typedef enum {
    LP_EM_BUSCANDO, /* no hay ningún PC a la vista: se busca un rato */
    LP_EM_SIN_PC,   /* y no ha aparecido */
    LP_EM_PIDIENDO, /* aún no hay PIN */
    LP_EM_PIN,      /* a la espera de que se teclee en el PC */
    LP_EM_FALLO,
    LP_EM_ELEGIR    /* los que contestan, para elegir uno; también tras leer un fallo */
} lp_em_fase;

typedef enum {
    LP_AN_ESCRIBIENDO,
    LP_AN_BUSCANDO
} lp_an_fase;

typedef enum {
    LP_EM_CANCELAR,
    LP_EM_OTRO_PIN,  /* al mismo PC */
    LP_EM_PC,        /* el de su tarjeta */
    LP_EM_ANADIR,
    LP_EM_VOLVER,
    LP_EM_BUSCAR,    /* otra vez */
    LP_EM_DIRECCION, /* a la pantalla de añadirlo por dirección */
    LP_EM_LEIDO,     /* cierra el aviso */
    LP_EM_PEGAR      /* lo que se haya copiado fuera */
} lp_em_accion;

typedef struct {
    lp_em_accion accion;
    const char *titulo;
    size_t cual; /* con LP_EM_PC, cuál de ellos */
} lp_em_boton;

#define LP_EM_PCS 3 /* [APROX] en la fuente se ven dos; con uno más ya no se lee la de la dirección. Los demás, por ella */
#define LP_EM_BOTONES (LP_EM_PCS + 3)

/* Las páginas de la primera configuración de la fuente. */
typedef enum {
    LP_EM_ESPERA,   /* solo el título y la estela que cruza */
    LP_EM_TARJETAS, /* «Pair a PS5»: tarjetas en medio y ayudas abajo */
    LP_EM_CODIGO,   /* los huecos del código, con el PIN a la vista */
    LP_EM_TECLADO   /* «Enter Password»: un campo y el teclado */
} lp_em_pagina;

typedef struct {
    const char *mensaje;
    lp_em_boton botones[LP_EM_BOTONES];
    size_t n;
    lp_em_pagina pagina;
    const char *titulo;
    bool aviso; /* «mensaje» y los botones van en un diálogo, delante de la página; el primero es el principal */
    const char *nota; /* lo de abajo del todo, o NULL */
    bool tapado; /* lo escrito no se ve: un punto por letra */
    bool pegar;  /* junto al campo, «Pegar» */
} lp_em_vista;

/* La pantalla de emparejar. error: solo cuenta en LP_EM_FALLO. pcs: cuántos contestan; el título de su tarjeta es su
 * nombre, y aquí no se sabe.
 * sin_permiso: falta el de red local, y sin él no aparece ningún PC. */
lp_em_vista lp_em_ver(lp_em_fase fase, LPClave error, bool sin_permiso, size_t pcs);

/* Qué toca según cómo está el PC. Con el PIN ya pedido no se mira: su final llega aparte. */
typedef enum {
    LP_EM_SEGUIR,
    LP_EM_PEDIR,    /* ya se ha elegido, y contesta sin emparejar: a por el PIN */
    LP_EM_A_ELEGIR, /* hay alguno: que elija el usuario, aunque solo sea uno (la fuente también) */
    LP_EM_CERRAR    /* ya está emparejado */
} lp_em_paso;
/* pc: el que se usa. escrito: ha puesto él su dirección. pcs: cuántos contestan. */
lp_em_paso lp_em_toca(lp_em_fase fase, lp_pc pc, bool escrito, size_t pcs);
/* «Volver» se queda dentro: cierra el aviso, o cancela el código y vuelve a la lista. Si no, sale de la pantalla. */
bool lp_em_atras_dentro(const lp_em_vista *vista);

/* La de añadir por dirección. error: lo último que ha fallado, o LP_T_NINGUNO.
 * sin_permiso: falta el de red local, y sin él no se llega a ninguna dirección. */
lp_em_vista lp_an_ver(lp_an_fase fase, LPClave error, bool sin_permiso);

/* La misma página, para la web donde están los juegos de nube. «como»: qué tal era lo último que se escribió. */
lp_em_vista lp_an_ver_web(lp_wb_fin como);
/* Y si se ha pegado algo que no se puede ni abrir ni guardar, por qué. */
lp_em_vista lp_an_ver_pegado(lp_wb_pegado que);
/* La misma, para el correo o la contraseña de la cuenta de esos juegos. «mal»: lo escrito no es un correo. */
lp_em_vista lp_an_ver_cuenta(bool clave, bool mal);
lp_em_vista lp_an_ver_sin_copiado(bool clave); /* «Pegar» sin nada copiado: se dice */
/* Si puede serlo: algo, una arroba, y algo con un punto. */
bool lp_an_es_correo(const char *escrito);

#endif
