/* Qué hay dibujado en el menú rápido y en sus paneles, y dónde. Qué tarjetas salen y qué hacen lo decide LPMenuPasos.
 * En C para probarlo en Linux (tests/test_menu_escena.py) y verlo sin simulador (tools/fidelidad/maqueta_menu.py).
 * Todo va en puntos del lienzo de lp_es_lienzo, el mismo de la pantalla de inicio. LPMenuVista solo pinta lo que sale de
 * aquí; los números son de la piel (Cara/Piel/lp_piel_menu.h). */
#ifndef LP_MENU_ESCENA_H
#define LP_MENU_ESCENA_H

#include "LPEscena.h"
#include "LPMenuPasos.h"

#define LP_ME_NOMBRE 128 /* bytes del nombre del PC y del juego */

typedef struct {
    lp_mn_vista vista;
    size_t foco;        /* de los botones de «vista» */
    lp_es_datos barra;  /* solo la barra de estado: hora, batería y wifi */
    char pc[LP_ME_NOMBRE], juego[LP_ME_NOMBRE]; /* vacíos = no se saben */
    bool caratula;      /* hay imagen del juego; si no, un hueco con un dibujo */
    double brillo;      /* de la pantalla, de 0 a 1 */
} lp_me_datos;

/* Copia un nombre sin partir una letra por la mitad. NULL = vacío. */
void lp_me_nombrar(char destino[LP_ME_NOMBRE], const char *nombre);

typedef struct {
    bool hay;
    double x, y, ancho, alto, radio;
} lp_me_caja;

#define LP_ME_VOLVER ((size_t)-1) /* el botón «Volver» de los paneles: es LP_MN_ATRAS */

typedef struct {
    size_t indice;            /* de los botones de «vista», o LP_ME_VOLVER */
    double x, y, ancho, alto; /* nunca menos de 44 puntos de pantalla */
    const char *nombre;       /* para VoiceOver; de las tablas, no caduca */
    bool puesto, apagado;
} lp_me_toque;

#define LP_ME_SIN ((size_t)-1)
#define LP_ME_BARRA 12
#define LP_ME_FONDOS 12
#define LP_ME_PIEZAS 40
#define LP_ME_TOQUES (LP_MN_BOTONES + 1)

typedef struct {
    /* El panel llega hasta el borde de la pantalla y de arriba abajo. */
    double panel_x, panel_ancho;
    uint32_t panel_colores[3]; /* arriba, en medio y abajo */
    double panel_alfa;
    lp_pieza barra[LP_ME_BARRA];
    size_t barra_n;
    /* El contenido, sin subir. De abajo arriba: los fondos, el foco y lo demás. */
    lp_pieza fondos[LP_ME_FONDOS];
    size_t fondos_n;
    lp_pieza piezas[LP_ME_PIEZAS];
    size_t piezas_n;
    lp_me_caja caratula; /* donde va la imagen del juego; encima de todo */
    lp_me_caja foco;     /* la tarjeta o el botón que lo tiene: el anillo va por fuera */
    lp_me_caja brillo;   /* la barra, para moverla con el dedo; está dentro de su tarjeta */
    size_t brillo_pieza; /* de «piezas»: lo lleno y, detrás, el tirador */
    size_t interruptor;  /* de «piezas»: su fondo, o LP_ME_SIN; detrás van la bola y, encendido, la señal */
    bool foco_brilla;    /* lleva destello y se aclara: los botones blancos, no */
    lp_me_toque toques[LP_ME_TOQUES];
    size_t toques_n;
    double sube;         /* cuánto tiene que subir la lista para que se vea el foco */
    double tope;         /* cuánto puede subir como mucho; 0 = cabe entera */
} lp_me_escena;

/* «puntos»: cuántos puntos de pantalla mide uno del lienzo. */
void lp_me_componer(const lp_me_datos *datos, const lp_lienzo *lienzo, double puntos, lp_es_medidor medir, void *quien,
                    lp_me_escena *escena);

/* Si lo pintado del contenido es lo mismo. El foco va aparte: moverlo no obliga a pintar las tarjetas. */
bool lp_me_igual(const lp_me_escena *a, const lp_me_escena *b);
bool lp_me_barra_igual(const lp_me_escena *a, const lp_me_escena *b);

/* El interruptor al cambiar, «ms» después, entre dos escenas del mismo panel. */
typedef struct {
    double bola;           /* cuánto le falta a la bola para su sitio nuevo, con su señal */
    uint32_t fondo_color, fondo_hacia, bola_color; /* el fondo, de su izquierda a su derecha */
    double senal;          /* luz de la señal */
    bool fin;
} lp_me_interruptor;
bool lp_me_interruptor_cambia(const lp_me_escena *antes, const lp_me_escena *ahora);
lp_me_interruptor lp_me_interruptor_en(const lp_me_escena *antes, const lp_me_escena *ahora, double ms);

/* Lo que vale la barra del brillo con el dedo en «x», y si (x, y), con la lista subida «sube», cae en su tarjeta. */
double lp_me_brillo_en(const lp_me_escena *escena, double x);
bool lp_me_en_el_brillo(const lp_me_escena *escena, double sube, double x, double y);
/* Lo que lleva recorrido el tirador a los «ms» de una pulsación, de 0 a 1. */
double lp_me_brillo_paso(double ms);

/* «Estado de la red», encima del juego: solo si se enciende. Lo que el motor no da (nombre y banda de la wifi, señal,
 * velocidades, pérdida de subida) no sale. */
typedef struct {
    int alto;         /* de la imagen: 1080 */
    int retraso;      /* ms; negativo = aún no se sabe */
    double perdida;   /* imágenes que se pierden por el camino, en %; negativo = aún no se sabe */
} lp_me_red_datos;
#define LP_ME_RED 8
typedef struct {
    lp_pieza piezas[LP_ME_RED];
    size_t n;
} lp_me_red;
void lp_me_red_componer(const lp_me_red_datos *datos, const lp_lienzo *lienzo, lp_es_medidor medir, void *quien,
                        lp_me_red *red);

/* Dónde está el borde del panel, de lp_menu_mov (1920 = fuera) a este lienzo: mismo tiempo y más recorrido. */
double lp_me_borde(const lp_me_escena *escena, double borde);
/* Por qué milisegundo de su movimiento pasa el panel por «x». Para dar la vuelta a medio camino sin que salte. */
double lp_me_desde(const lp_me_escena *escena, bool entrando, double x);

/* Cuánto se ve la lista a cada altura con ella subida «sube»: sitios en puntos del lienzo, de arriba abajo. */
#define LP_ME_FUNDIDO 4
void lp_me_fundido(const lp_me_escena *escena, const lp_lienzo *lienzo, double sube, double sitios[LP_ME_FUNDIDO],
                   double alfas[LP_ME_FUNDIDO]);

/* El destello de la tarjeta que recibe el foco, del lado apagado (0) al encendido (1). */
#define LP_ME_DESTELLO 7
typedef struct {
    uint32_t color;
    double radio;
    double sitios[LP_ME_DESTELLO], alfas[LP_ME_DESTELLO];
} lp_me_destello;
lp_me_destello lp_me_destello_piel(void);

/* La luz que cruza la tarjeta con foco: su color y lo que tapa en su medio. Dónde está lo dice lp_luz_cruza. */
typedef struct {
    uint32_t color;
    double alfa;
} lp_me_luz;
lp_me_luz lp_me_luz_piel(void);

/* Lo que se aclara la tarjeta con foco: opacidad de un velo blanco. */
double lp_me_foco_velo(void);
/* La caja del anillo por fuera. */
lp_me_caja lp_me_anillo(const lp_me_caja *foco);
/* El anillo en RGBA con el alfa ya multiplicado, en «ancho» x «alto» píxeles. «escala»: píxeles por punto del lienzo. */
void lp_me_anillo_pintar(uint8_t *rgba, size_t ancho, size_t alto, const lp_me_caja *anillo, double escala);

#endif
