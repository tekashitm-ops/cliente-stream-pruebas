/* Qué hay dibujado en «Juegos» y en «Buscar», dónde, y a qué salta el foco: la fila de cinco carátulas y las dos
 * tarjetas, las cuadrículas de dentro, el buscador con su teclado y las ventanas que preguntan o avisan.
 * En C para probarlo en Linux (tests/test_juegos_escena.py) y verlo sin simulador (tools/fidelidad/maqueta_juegos.py).
 * Las pestañas y la barra de estado son de LPEscena. Todo va en puntos del lienzo de lp_es_lienzo; los números son de la
 * piel (Cara/Piel/lp_piel_juegos.h). */
#ifndef LP_JUEGOS_ESCENA_H
#define LP_JUEGOS_ESCENA_H

#include "LPAvisoEscena.h"
#include "LPEscena.h"
#include "LPTeclado.h"
#include "lp_catalogo.h"
#include "lp_indice.h"
#include "lp_juegos.h"
#include "lp_movimiento.h"

typedef enum {
    LP_JE_INICIO,     /* la fila de los últimos y las dos tarjetas */
    LP_JE_BIBLIOTECA, /* la cuadrícula de los del PC */
    LP_JE_NUBE,       /* la de los de la nube */
    LP_JE_BUSCAR,
    LP_JE_HALLADOS,   /* la cuadrícula de lo encontrado */
    LP_JE_FICHA       /* la de un juego del catálogo, antes de jugarlo */
} lp_je_pagina;

/* Lo que se toca o tiene el foco. */
typedef enum {
    LP_JE_CARATULA, /* indice: su puesto en la lista de la página */
    LP_JE_TARJETA,  /* 0, los del PC; 1, los de la nube */
    LP_JE_VER_TODO,
    LP_JE_ATRAS,
    LP_JE_ORDEN,
    LP_JE_CAMPO,
    LP_JE_TECLA,    /* indice: el de LPTeclado.h, con sus sugerencias y opciones */
    LP_JE_BOTON,    /* de la ventana */
    LP_JE_TRANSMITIR /* el botón de la ficha */
} lp_je_que;

typedef struct {
    lp_je_que que;
    size_t indice;
} lp_je_sitio;

#define LP_JE_FILA 5 /* carátulas en cada fila */

/* Las filas de «Buscar», y lo que dice «grupo» en LP_JE_VER_TODO y en su cuadrícula. En la página, el «indice» de una
 * carátula es su fila por LP_JE_FILA más su puesto en ella. */
typedef enum { LP_JE_MIAS, LP_JE_TIENDA, LP_JE_SUSCRIPCION, LP_JE_GRUPOS_BUSCAR } lp_je_fila_de;
#define LP_JE_TOPE 200 /* [APROX] lo más que enseña «Ver todo» de cada fila del catálogo */

/* El catálogo de la nube: sin él (la copia pública), «Buscar» solo mira lo guardado. */
typedef enum { LP_JE_IN_NO, LP_JE_IN_BAJANDO, LP_JE_IN_LISTO, LP_JE_IN_FALLO } lp_je_indice;

#define LP_JE_GENEROS 3
/* Lo que se sabe del juego de la ficha. Lo primero sale del índice; lo demás llega después («llegada»). */
typedef struct {
    char id[LP_WB_CODIGO];
    char nombre[LP_WB_NOMBRE];
    bool suscripcion;
    bool llegada;    /* ya no hay que esperar, hayan llegado los datos o no */
    char editora[LP_WB_NOMBRE];
    char generos[LP_JE_GENEROS][48];
    size_t generos_n;
    int edad;        /* 0 = no se sabe */
    bool hay_arte;   /* la imagen de fondo ya está: su número es LP_JE_ARTE */
} lp_je_ficha;
#define LP_JE_ARTE (LP_IN_NUMERO + 0x10000u)

typedef struct {
    lp_je_pagina pagina;
    lp_je_sitio foco;
    size_t foco_ventana;
    bool escribiendo;        /* en LP_JE_BUSCAR, con el teclado puesto */
    lp_te_estado teclado;
    char busca[LP_CT_BUSCA];
    lp_ct_orden orden;       /* de las cuadrículas */
    const lp_catalogo *catalogo;
    const char *vacio;       /* lo que se lee si no hay ningún juego */
    lp_ju_ventana ventana;
    bool sin_foco;           /* lo tienen las pestañas */
    /* De la tinta, medidos por quien pinta con lp_je_medir: lo escrito hasta el cursor y hasta donde empieza la palabra que se
     * está escribiendo, y la frase de la ayuda. */
    double ancho_busca, ancho_palabra, ancho_ayuda;
    size_t ventana_lineas; /* lo que ocupa el mensaje de una ventana sin título */
    char ventana_titulo[LP_ES_TEXTO]; /* el de la ventana, con «…» si no cabe: puede ser el nombre de un juego */
    const lp_in_indice *indice;       /* NULL = no hay */
    lp_je_indice estado_indice;
    struct { /* lo encontrado en el catálogo (lp_je_buscar): posiciones en «indice», tienda y suscripción */
        size_t n[2];
        uint16_t de[2][LP_JE_TOPE];
    } hallado;
    size_t grupo;               /* en LP_JE_HALLADOS, de qué fila es */
    lp_je_ficha ficha;
    lp_je_pagina ficha_de;      /* a dónde se vuelve desde ella, y con el foco dónde */
    lp_je_sitio ficha_foco;
} lp_je_datos;

void lp_je_medir(lp_je_datos *datos, lp_es_medidor medir, void *quien);

/* Cómo se recoloca al rodar: lo que rueda va en su propio sitio, contado desde «rollo_y». */
typedef enum {
    LP_JE_FIJO,
    LP_JE_ANILLO, /* el del foco en el teclado: al moverse, el de antes se apaga (lp_te_se_apaga) */
    LP_JE_AYUDA,  /* encima de lo fijo; se va y vuelve (lp_ayuda_sale) */
    LP_JE_RUEDA,
    LP_JE_FOCO,   /* lo que lleva encima la carátula con foco, si rueda: sale al pararse (lp_fila_rueda) */
    LP_JE_BARRA,  /* la de desplazamiento */
    LP_JE_ENCIMA, /* la ventana */
    LP_JE_GRUPOS
} lp_je_grupo; /* en lp_pieza.grupo */

typedef struct {
    lp_je_sitio sitio;
    lp_je_grupo grupo;
    double x, y, ancho, alto;
    const char *nombre; /* para VoiceOver; de las tablas o del catálogo */
} lp_je_toque;

#define LP_JE_PIEZAS 160
#define LP_JE_TOQUES 72

typedef struct {
    lp_pieza piezas[LP_JE_PIEZAS];
    size_t n;
    lp_je_toque toques[LP_JE_TOQUES];
    size_t toques_n;
    double rollo_y;       /* desde ahí hasta abajo del todo, lo que rueda */
    double contenido;     /* cuánto mide lo que rueda; 0 = esta página no rueda */
    size_t anillo;        /* el de la carátula o la tarjeta con foco, contando desde 1: por él corre la luz. 0 = no hay */
    size_t foco;          /* el de lo que tenga el foco en la página, sea lo que sea, menos las teclas. Igual */
    size_t teclado_desde, teclado_n; /* las piezas del teclado, seguidas: las que suben (lp_teclado_entra) */
} lp_je_escena;

/* «rollo»: cuánto se ha bajado. De la cuadrícula solo salen las filas que se ven y, sin nada que tocar, dos más por cada
 * lado: son las que pasan mientras corre hasta ahí. «puntos»: de pantalla por uno del lienzo. */
void lp_je_componer(const lp_je_datos *datos, const lp_lienzo *lienzo, double puntos, double rollo, lp_je_escena *escena);
bool lp_je_igual(const lp_je_escena *a, const lp_je_escena *b, lp_je_grupo grupo);

/* Lo que cambia con el foco, contando las piezas desde 1; 0, no está (juegos.md, 13). */
typedef struct {
    size_t sombra, nombre, anillo;
    size_t lee[2]; /* lo que se lee en lo que tiene el foco: la luz que entra va por debajo */
} lp_je_encima;
lp_je_encima lp_je_lo_del_foco(const lp_je_escena *escena);
/* Hacia dónde va el foco de «de» a «a»: -1, 0 o 1 en cada eje, y solo en uno. 0 en los dos si alguno no se ve. */
void lp_je_hacia(const lp_je_escena *escena, lp_je_sitio de, lp_je_sitio a, int *dx, int *dy);

/* La luz que entra en lo que recibe el foco: de un lado apagado (0) al otro, hacia el que va (1). */
#define LP_JE_DESTELLO 8
typedef struct {
    double sitios[LP_JE_DESTELLO], alfas[LP_JE_DESTELLO];
    size_t n;
    uint32_t color;
    double radio; /* 0 = el de lo que ilumina */
} lp_je_destello;
lp_je_destello lp_je_destello_piel(lp_je_que que);
/* Y cómo llega el foco a «que», «ms» después de apagarse el anillo viejo. Medido en las carátulas. [APROX] «volver» y
 * «ordenar», que son círculos, como las pestañas; la caja de buscar, como las tarjetas del menú. */
lp_caratula_mov lp_je_pasa(lp_je_que que, double ms);
double lp_je_foco_separa(void); /* de la carátula al borde de fuera de su anillo */

/* Los juegos de la página, como posiciones en el catálogo. En el inicio y en el buscador, los que caben en la fila. */
size_t lp_je_lista(const lp_je_datos *datos, size_t *indices);

/* Donde cae el foco al abrir la página; y lo mismo si donde estaba ya no hay nada. */
lp_je_sitio lp_je_al_abrir(const lp_je_datos *datos);
bool lp_je_existe(const lp_je_datos *datos, lp_je_sitio sitio);

/* Pasa a esa página desde el principio: con el buscador vacío y el foco en su sitio. */
void lp_je_abrir(lp_je_datos *datos, lp_je_pagina pagina);
/* Un paso atrás, con el foco en lo que llevó hasta ahí. Falso si ya no hay más atrás. */
bool lp_je_volver(lp_je_datos *datos);
/* Si es una página con su «volver»: sin pestañas. */
bool lp_je_dentro(const lp_je_datos *datos);

typedef enum {
    LP_JE_HECHO,   /* ha cambiado de página, de orden o lo escrito */
    LP_JE_JUEGO,   /* abrir el juego: «cual» es su posición en el catálogo */
    LP_JE_CONTESTA, /* «cual» es el botón de la ventana */
    LP_JE_FICHA_NUEVA, /* se ha abierto la ficha de «cual», su posición en el índice: hay que pedir lo que le falta */
    LP_JE_JUGAR        /* «Transmitir»: el juego de la ficha */
} lp_je_fin;

/* Lo que se acepta con el mando: lo que tiene el foco, el botón de la ventana o la opción de la tecla. */
lp_je_sitio lp_je_elegido(const lp_je_datos *datos);

/* Aceptar «sitio», tocado o con el foco: se lo lleva, menos las teclas. En la fuente, al tocar una el foco no se mueve. */
lp_je_fin lp_je_aceptar(lp_je_datos *datos, lp_je_sitio sitio, size_t *cual);

/* Con el teclado puesto, y si no no hacen nada: el botón del mando que hace de tecla, y mantener una, con el foco o tocada.
 * «escrita»: como en lp_te_mantener. Falso si no ha cambiado nada. */
bool lp_je_atajo(lp_je_datos *datos, lp_te_boton boton);
bool lp_je_mantener(lp_je_datos *datos, lp_je_sitio sitio, bool escrita);
/* La palabra que se está escribiendo, para pedir sugerencias: dónde empieza y sus bytes, o 0; y lo que se propone. */
size_t lp_je_palabra(const lp_je_datos *datos, size_t *desde);
void lp_je_sugerir(lp_je_datos *datos, const char *const *palabras, size_t n);
/* Si el foco está en el teclado y los botones son suyos. */
bool lp_je_tecleando(const lp_je_datos *datos);

/* El juego del que se piden las opciones: el foco va a él. NULL si ahí no hay ninguno, o si hay una ventana delante. */
const lp_ct_juego *lp_je_con_opciones(lp_je_datos *datos, lp_je_sitio sitio);

/* Busca lo escrito en el catálogo, sin lo ya guardado. Lo llaman el teclado y quien cambie el índice o los juegos. */
void lp_je_buscar(lp_je_datos *datos);
/* Si en «sitio» hay un juego del catálogo, el foco va a él y se devuelve; si no, NULL. */
const lp_in_juego *lp_je_resultado(lp_je_datos *datos, lp_je_sitio sitio);
/* Ha llegado lo que faltaba de la ficha (o ya no va a llegar). */
void lp_je_ficha_llegada(lp_je_datos *datos);

/* El número del juego que tiene el foco, o 0; y devolvérselo cuando la lista ha cambiado. */
uint32_t lp_je_enfocado(const lp_je_datos *datos);
void lp_je_reenfocar(lp_je_datos *datos, uint32_t numero);

/* Lleva el foco a lo más cercano en esa dirección; si no hay nada, se queda. Con una ventana puesta, el de la ventana. */
void lp_je_mover(lp_je_datos *datos, const lp_lienzo *lienzo, lp_dir direccion);

/* Hasta dónde hay que rodar para lo que tiene el foco: su fila para siempre a la misma altura, con un trozo de la de
 * encima asomando, menos la primera y la última, que paran donde acaba la lista. */
double lp_je_rollo(const lp_je_datos *datos, const lp_lienzo *lienzo);

/* Los pasos de LP_PZ_SOMBRA y LP_PZ_FRANJA. */
#define LP_JE_PASOS 8
size_t lp_je_degradado(lp_pz_que que, double sitios[LP_JE_PASOS], uint32_t colores[LP_JE_PASOS], double alfas[LP_JE_PASOS]);

/* Las dos luces de lo que tiene el foco, de un extremo al otro de su recta (lp_luz_anillo y lp_luz_caratula). */
#define LP_JE_LUCES 11
size_t lp_je_luz(bool anillo, double sitios[LP_JE_LUCES], uint32_t colores[LP_JE_LUCES], double alfas[LP_JE_LUCES]);

/* Para la autoprueba: «inicio caratula 2», «ventana 1». */
void lp_je_describir(const lp_je_datos *datos, char *fin, size_t cabe);

#endif
