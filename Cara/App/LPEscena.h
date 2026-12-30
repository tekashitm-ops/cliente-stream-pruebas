/* Qué hay dibujado en la pantalla de inicio y dónde: pestañas, título, botones, ayuda y barra de estado.
 * En C para probarlo en Linux (tests/test_escena.py) y verlo sin simulador (tools/fidelidad/maqueta.py).
 * Todo va en puntos del lienzo de lp_es_lienzo, que llena la pantalla. LPEscenaVista solo pinta lo que sale de aquí;
 * los números son de la piel (Cara/Piel/lp_piel_inicio.h). */
#ifndef LP_ESCENA_H
#define LP_ESCENA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "LPConectarVista.h"
#include "lp_estrellas.h"
#include "lp_foco.h"
#include "lp_lienzo.h"
#include "lp_trazo.h"

typedef enum {
    LP_ES_BOTONES,  /* «Conectar» en reposo: título, botones y ayuda */
    LP_ES_EN_CURSO, /* conectando o encendiendo: título arriba y «Cancelar» */
    LP_ES_LISTA     /* juegos y buscar: el orbe, desenfocado, y lo demás lo pinta LPJuegosVista encima */
} lp_es_modo;

lp_es_modo lp_es_modo_de(int pestana, lp_cn_fase fase);

#define LP_ES_PESTANAS 3
#define LP_ES_TEXTO 200
#define LP_ES_CORTO 24 /* bytes de la hora y del porcentaje */

typedef struct {
    int pestana; /* de 0 a 2, en el orden de LPPestana */
    lp_cn_fase fase;
    lp_cn_vista vista;
    size_t foco; /* de los botones de «vista» */
    bool dentro; /* en LP_ES_LISTA: una página con su «volver», sin pestañas */
    /* barra de estado */
    char hora[LP_ES_CORTO], porcentaje[LP_ES_CORTO]; /* vacíos = no se ven */
    int carga;     /* barras encendidas, de 0 a 3 */
    bool cargando; /* enchufado */
    bool wifi;
    /* Ancho de la tinta de cada texto, medido por quien pinta con lp_es_medir. */
    double ancho_boton[LP_CN_BOTONES], ancho_hora, ancho_porcentaje;
    /* Abriendo un juego: arriba van él y su carátula, y no a qué PC. Vacío = no se abre ninguno. */
    char juego[LP_ES_TEXTO];
    bool breve;        /* el PC ya lo está abriendo: «El juego comienza en breve…» */
    uint32_t caratula; /* 0 = no tiene */
    int foco_pestana;     /* la que tiene el foco, contando desde 1; 0 = lo tiene lo de abajo */
    double ancho_pestana; /* de su nombre, medido */
    bool aviso;           /* detrás de un aviso: solo la barra, el orbe y a qué PC se conecta. Ni pestañas, ni ayuda, ni botón */
} lp_es_datos;

/* Lo que hay detrás de un aviso a mitad de una partida. Con la web, sin título: no es del PC. */
lp_es_datos lp_es_aviso(bool web, const char *pc);

/* El foco al mover la cruceta: con «arriba» sube, desde lo más alto de la página («tope»), a la pestaña puesta; con
 * «abajo» vuelve. Se mueve por ellas sin cambiar de pestaña, que es con aceptar. «foco» y lo que da, como foco_pestana. */
int lp_es_foco_pestana(int foco, int pestana, bool tope, lp_dir dir);

/* Si las pestañas se ven. Donde no, L1 y R1 no cambian: dejarían a medias lo que se está abriendo. */
bool lp_es_con_pestanas(const lp_es_datos *datos);

/* Lo que se enciende por dentro del círculo de una pestaña al llegarle el foco; cuánto en cada momento, lp_pestana_brillo.
 * «antes» y «ahora», como foco_pestana. Falso si no ha llegado a ninguna. */
#define LP_ES_BRILLO 8
typedef struct {
    double x, y, lado;
    double dx, dy; /* hacia dónde va el foco; por ese lado, lleno. Al subir de la página, hacia arriba [APROX] */
    uint32_t color;
    double sitios[LP_ES_BRILLO], alfas[LP_ES_BRILLO]; /* del lado de donde viene al otro */
} lp_es_brillo;
bool lp_es_brillo_de(const lp_lienzo *lienzo, int antes, int ahora, lp_es_brillo *brillo);

/* La media es la fina engordada (LP_PIEL_LETRA_MEDIA): solo la llevan las teclas. */
typedef enum { LP_LETRA_FINA, LP_LETRA_GRUESA, LP_LETRA_MEDIA } lp_es_letra;

/* Llama a «medir» con cada texto cuyo ancho hace falta y lo apunta; el nombre del juego lo acorta. */
typedef double (*lp_es_medidor)(void *quien, const char *texto, double mayuscula, lp_es_letra letra);
void lp_es_medir(lp_es_datos *datos, lp_es_medidor medir, void *quien);

/* Barras de batería que tocan con un nivel de 0 a 1. [APROX]: la fuente no dice dónde cambian. */
int lp_es_barras(double nivel);

typedef enum {
    LP_GR_BARRA,
    LP_GR_AYUDA,
    LP_GR_PESTANAS,
    LP_GR_CUERPO,   /* título y botones en reposo */
    LP_GR_ENTRANTE, /* título y «Cancelar» mientras conecta */
    LP_ES_GRUPOS
} lp_es_grupo;

typedef enum {
    LP_PZ_PASTILLA, /* x, y, ancho, alto, radio; con grosor, solo el borde (por dentro) */
    LP_PZ_DIBUJO,   /* x, y: esquina de su caja; ancho: el del dibujo, u otro para agrandarlo entero */
    LP_PZ_TEXTO,    /* x: por donde lo sujeta «ancla»; y: línea base; ancho: máximo antes de partir, 0 = una línea */
    /* Solo en LPJuegosEscena. Como la pastilla, y además: */
    LP_PZ_CARATULA, /* la imagen del juego número «imagen», llenándola */
    LP_PZ_ARTE,     /* el dibujo de la tarjeta «imagen» */
    LP_PZ_SOMBRA,   /* lp_je_degradado, de arriba abajo */
    LP_PZ_FRANJA    /* lo mismo, de izquierda a derecha */
} lp_pz_que;

typedef struct {
    lp_pz_que que;
    lp_es_grupo grupo;
    double x, y, ancho, alto, radio, grosor, alfa;
    uint32_t color; /* 0xRRGGBB */
    const lp_dibujo *dibujo;
    char texto[LP_ES_TEXTO];
    double mayuscula, linea; /* alto de las mayúsculas y salto entre líneas; negativo: «y» es la base de la última */
    lp_es_letra letra;
    int ancla; /* -1 por la izquierda de la tinta, 0 por el centro, 1 por la derecha */
    uint32_t imagen;
    bool cambia; /* una pastilla que va de «color», a la izquierda, a «hacia», a la derecha */
    uint32_t hacia;
    double estrecha; /* un texto apretado a lo ancho, en partes del suyo; 0 = no */
} lp_pieza;

typedef enum { LP_TOCA_PESTANA, LP_TOCA_BOTON } lp_toque_que;

typedef struct {
    lp_toque_que que;
    size_t indice;
    double x, y, ancho, alto; /* nunca menos de 44 puntos de pantalla */
    const char *nombre;       /* para VoiceOver; de las tablas, no caduca */
    bool elegida;
} lp_toque;

#define LP_ES_PIEZAS 48
#define LP_ES_TOQUES (LP_ES_PESTANAS + LP_CN_BOTONES)

typedef struct {
    lp_pieza piezas[LP_ES_PIEZAS];
    size_t n;
    lp_toque toques[LP_ES_TOQUES];
    size_t toques_n;
    bool borroso; /* el orbe, en la lista */
    double orbe_x, orbe_y, orbe_radio;
} lp_escena;

/* El lienzo de esta pantalla: llena la del aparato y, si es más ancha que la de la fuente, todo va algo más grande para
 * que ocupe la misma parte de la superficie que allí. Nunca tanto que el orbe toque la fila de botones.
 * Entonces el lienzo mide menos de 1080 de alto. Falso si la pantalla no tiene sentido. */
bool lp_es_lienzo(double ancho, double alto, lp_margenes margenes, lp_lienzo *lienzo);

/* El centro del orbe: el de la pantalla, como en la fuente; no el de la zona segura. */
void lp_es_centro(const lp_lienzo *lienzo, double *x, double *y);

/* «puntos»: cuántos puntos de pantalla mide uno del lienzo (lp_lienzo.escala si la pantalla va en puntos). */
void lp_escena_componer(const lp_es_datos *datos, const lp_lienzo *lienzo, double puntos, lp_escena *escena);

/* Cuánto se corre cada lado para llenar la pantalla sin salirse de la zona segura. */
typedef struct {
    double izquierda, derecha, abajo, arriba;
} lp_corrido;
lp_corrido lp_es_correr(const lp_lienzo *lienzo);

/* Añade solo la ayuda de cambiar de pestaña, «abajo» puntos más abajo que en la fuente. */
void lp_escena_ayuda(lp_escena *escena, const lp_lienzo *lienzo, double abajo);

/* Solo la barra de estado, para las páginas de la primera configuración (LPTutorialVista). «dx» y «dy»: cuánto se corre
 * lo de arriba a la izquierda para no salirse de la zona segura. */
void lp_escena_barra(const lp_es_datos *datos, const lp_lienzo *lienzo, lp_escena *escena, double *dx, double *dy);

bool lp_pieza_igual(const lp_pieza *a, const lp_pieza *b);
/* Si las piezas de ese grupo son las mismas: entonces no hay que volver a pintarlo. */
bool lp_escena_igual(const lp_escena *a, const lp_escena *b, lp_es_grupo grupo);

/* De «conectar» a «conectando»: cuánto se ve cada grupo, de 0 a 1, «ms» después de empezar. La barra no se mueve. */
double lp_es_paso(lp_es_grupo grupo, double ms);
/* El anillo de foco se apaga antes que su botón, a la vez que las pestañas. */
/* Lo mismo, de Juegos a abrir uno: también se va la barra de estado, y vuelve antes que los textos. */
double lp_es_lanza(lp_es_grupo grupo, double ms);
double lp_es_lanza_dura(void);
double lp_es_lanza_animacion(void);
/* Pone el juego que se abre, sin partir una letra. */
void lp_es_juego(lp_es_datos *datos, const char *nombre, uint32_t caratula, bool breve);
bool lp_es_anillo(const lp_pieza *pieza);
double lp_es_paso_anillo(double ms);
double lp_es_paso_dura(void);
double lp_es_paso_animacion(void); /* cuándo arranca la animación del orbe */

typedef struct {
    double nucleo, halo; /* diámetros, en puntos del lienzo */
    uint32_t color_nucleo, color_halo;
    double fuerza; /* opacidad del resplandor junto al núcleo */
    double filo;   /* cómo cae el núcleo: 2, una campana; más, un disco cada vez más plano */
    double centro; /* opacidad en el centro */
} lp_es_punto;

/* El degradado de un punto, del centro (0) al borde de su resplandor (1). Sin escalón entre el núcleo y el resplandor. */
#define LP_ES_PERFIL 12
void lp_es_punto_perfil(const lp_es_punto *punto, double sitios[LP_ES_PERFIL], double alfas[LP_ES_PERFIL],
                        uint32_t colores[LP_ES_PERFIL]);

typedef struct {
    uint32_t dentro, borde;
    double liso; /* hasta esta parte del radio, todo «dentro» */
    uint32_t filo; /* el contorno, más oscuro, y desde qué parte del radio se va hacia él */
    double filo_desde;
    lp_es_punto estrellas[LP_ESTRELLA_CLASES];
    const lp_estrella_sitio *campo;
    size_t campo_n;
} lp_es_orbe;

lp_es_orbe lp_es_orbe_piel(void);

/* El mismo, desenfocado: el degradado llega hasta «radio», donde ya no se ve, y las estrellas son manchas. */
#define LP_ES_BORROSO 10
typedef struct {
    double radio, sitios[LP_ES_BORROSO], alfas[LP_ES_BORROSO];
    uint32_t colores[LP_ES_BORROSO];
    lp_es_punto estrellas[LP_ESTRELLA_CLASES];
} lp_es_borroso;

lp_es_borroso lp_es_borroso_piel(void);

/* A medio desenfocar, «u» de 0 (nítido) a 1 (el borroso de la piel). Un desenfoque suma su anchura en cuadratura; lo
 * demás va en línea recta [APROX]. El degradado del nítido, con radio «radio», se repite en los sitios que hacen falta
 * para que los dos tengan los mismos. En «estrellas», las del mismo «u». */
lp_es_punto lp_es_punto_mezcla(const lp_es_punto *nitido, const lp_es_punto *borroso, double u);
lp_es_borroso lp_es_orbe_mezcla(double radio, double u);

/* El fondo entero en RGBA, «ancho» x «alto» píxeles, con el halo alrededor del orbe. Está en LPFondo.c. */
void lp_fondo_pintar(uint8_t *rgba, size_t ancho, size_t alto, const lp_lienzo *lienzo);

#endif
