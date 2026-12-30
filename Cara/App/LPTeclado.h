/* El teclado de la fuente, el mismo en «Buscar» y al escribir una dirección. Qué teclas hay, dónde van, a cuál pasa el foco
 * y qué le hace cada una al texto y al cursor.
 * En C para probarlo en Linux (tests/test_teclado.py, test_juegos_escena.py y test_emparejar.py). Los números son de la piel
 * de los juegos (Cara/Piel/lp_piel_juegos.h), que es donde se midió. */
#ifndef LP_TECLADO_H
#define LP_TECLADO_H

#include "LPEscena.h"

/* Lo que escriben las teclas. Están siempre en el mismo sitio: al cambiar de capa, el foco no se mueve. */
typedef enum {
    LP_TE_LETRAS,
    LP_TE_MAYUSCULAS, /* solo la siguiente, como en la fuente; la arroba es entonces una barra */
    LP_TE_SIGNOS,     /* se queda hasta volver a las letras */
    LP_TE_NUMEROS,    /* el «1» de la tecla AB12; también se queda */
    LP_TE_CAPAS
} lp_te_capa;

/* Qué hace una tecla: escribe esa letra o, si es NULL, lo que diga «que». */
typedef enum {
    LP_TE_ESCRIBE,
    LP_TE_BORRA,
    LP_TE_LISTO,
    LP_TE_A_MAYUSCULAS,
    LP_TE_A_SIGNOS,
    LP_TE_A_NUMEROS,
    /* El cursor. */
    LP_TE_IZQUIERDA,
    LP_TE_DERECHA,
    LP_TE_PRINCIPIO,
    LP_TE_FINAL
} lp_te_que;

/* Los botones del mando que hacen de tecla, con su dibujo en la esquina de ella. */
typedef enum { LP_TE_L2, LP_TE_R3, LP_TE_CUADRADO, LP_TE_TRIANGULO, LP_TE_L1, LP_TE_R1, LP_TE_BOTONES } lp_te_boton;

/* Qué se toca o tiene el foco: una tecla, por su número, o una de estas. */
#define LP_TE_TECLAS 64
#define LP_TE_FILA 6                                     /* sugerencias que se ven a la vez */
#define LP_TE_SUGERENCIA ((size_t)LP_TE_TECLAS)          /* y las cinco siguientes */
#define LP_TE_SUBE (LP_TE_SUGERENCIA + LP_TE_FILA)       /* las flechas de su barra */
#define LP_TE_BAJA (LP_TE_SUBE + 1)
#define LP_TE_OPCION (LP_TE_BAJA + 1)                    /* las de una tecla con «…» */
#define LP_TE_OPCIONES 5
#define LP_TE_NADIE ((size_t)-1)

#define LP_TE_SUGERENCIAS 12
#define LP_TE_PALABRA 40 /* bytes, con el cero */

/* Todo a cero es: letras, el cursor al final y sin barra de sugerencias. */
typedef struct {
    lp_te_capa capa;
    bool sugiere;       /* con su barra: en la fuente está al buscar y no al escribir una contraseña */
    bool componiendo;   /* la palabra del cursor se está escribiendo: subrayada y con sugerencias */
    size_t detras;      /* bytes del texto que quedan detrás del cursor */
    size_t abierta;     /* la tecla con sus opciones desplegadas, más uno; 0 = ninguna */
    size_t opcion;      /* la que tiene el foco */
    char sugerencias[LP_TE_SUGERENCIAS][LP_TE_PALABRA];
    size_t sugerencias_n;
    size_t pagina;      /* de la barra */
} lp_te_estado;

size_t lp_te_cuantas(void);
/* Dónde empieza el foco. */
size_t lp_te_primera(bool direccion);
const char *lp_te_tecla(lp_te_capa capa, size_t indice, lp_te_que *que);
/* Si eso está ahora: las sugerencias y las opciones van y vienen. */
bool lp_te_existe(const lp_te_estado *estado, size_t indice);
/* La tecla que hace lo mismo que ese botón. */
size_t lp_te_atajo(lp_te_boton boton);

/* Lo de al lado en esa dirección; si no hay, lo mismo. Con unas opciones abiertas se mueve por ellas. */
size_t lp_te_mover(lp_te_estado *estado, size_t desde, lp_dir direccion);

/* Hace lo de esa tecla en «texto», donde caben «cabe» bytes con el cero. Verdadero si es «Listo». «foco» puede cambiar: la
 * sugerencia que lo tenía ya no está. */
bool lp_te_pulsar(lp_te_estado *estado, char *texto, size_t cabe, size_t indice, size_t *foco);
/* Lo que se pulsa con el foco en «foco»: con unas opciones abiertas, la suya. */
size_t lp_te_enfocada(const lp_te_estado *estado, size_t foco);

/* Mantener una tecla con «…» despliega sus opciones [APROX]. «escrita»: al pulsarla ya ha puesto la suya, que se quita.
 * Falso si no tiene. */
bool lp_te_mantener(lp_te_estado *estado, char *texto, size_t indice, bool escrita);
/* Recoge las opciones. Falso si no había. */
bool lp_te_recoger(lp_te_estado *estado);

/* La palabra que se está escribiendo: dónde empieza, y cuántos bytes tiene hasta el cursor; 0 = no hay. */
size_t lp_te_palabra(const lp_te_estado *estado, const char *texto, size_t *desde);
/* Lo que se propone para ella. Vacías, repetidas o que no quepan en su sitio, no entran. */
void lp_te_sugerir(lp_te_estado *estado, const char *const *palabras, size_t n, size_t *foco);

/* Los bytes que hay delante del cursor. */
size_t lp_te_delante(const lp_te_estado *estado, const char *texto);
/* Dónde se pinta el cursor: lo que mide «texto» hasta «delante», con sus espacios. */
double lp_te_ancho(const char *texto, size_t delante, double mayuscula, lp_es_medidor medir, void *quien);

typedef struct {
    size_t indice; /* de los de arriba */
    double x, y, ancho, alto;
    const char *nombre; /* para VoiceOver */
} lp_te_toque;

#define LP_TE_TOQUES (LP_TE_TECLAS + LP_TE_FILA + 2 + LP_TE_OPCIONES)
#define LP_TE_PIEZAS 112

typedef struct {
    double arriba; /* donde empieza */
    lp_pieza piezas[LP_TE_PIEZAS]; /* sin grupo: lo pone quien las copia. La única con grosor es el anillo del foco */
    size_t n;
    lp_te_toque toques[LP_TE_TOQUES]; /* primero las teclas, en su orden */
    size_t toques_n;
} lp_teclado;

/* «puntos»: puntos de pantalla por cada uno del lienzo. «techo»: por encima no puede subir. «foco»: o LP_TE_NADIE. */
void lp_te_componer(const lp_te_estado *estado, const lp_lienzo *lienzo, double puntos, double techo, size_t foco,
                    lp_teclado *teclado);

/* El anillo de esa tecla: el del foco y el que sale al tocarla con el dedo. */
lp_pieza lp_te_anillo(const lp_te_toque *toque);
/* La luz del anillo que se va, «ms» después; el que llega sale de golpe. */
double lp_te_se_apaga(double ms);

#endif
