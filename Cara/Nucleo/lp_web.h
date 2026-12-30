/* Los accesos directos a juegos de nube que se abren en una web: qué dirección vale, qué se guarda de ella y en qué orden
 * salen con los del PC. C portable.
 * No se guarda una sesión que se reconozca: fuera el usuario, lo que va detrás de «?» y de «#» salvo cuál es el juego, las
 * páginas de la cuenta y los trozos del camino con pinta de clave o de correo. */
#ifndef LP_WEB_H
#define LP_WEB_H

#include "lp_biblioteca.h"

#define LP_WB_DIR 384    /* bytes de una dirección, con el cero */
#define LP_WB_NOMBRE 96
#define LP_WB_MAX 200 /* [APROX] desde la búsqueda se añaden muchos; los archivos de 24 se siguen leyendo */
/* Sus números no chocan con los del PC, que no pasan de 0x80000000. */
#define LP_WB_NUMERO 0xC0000000u
#define LP_WB_CUANTOS 0x00FFFFFFu

typedef enum {
    LP_WB_BIEN,
    LP_WB_NO_ES,      /* vacía o mal escrita */
    LP_WB_SIN_CIFRAR, /* no es https */
    LP_WB_DE_ENTRAR   /* de la cuenta, o con algo que parece una sesión: no se guarda */
} lp_wb_fin;

/* Lo escrito a mano: sin «https» delante se le pone. Con LP_WB_BIEN, «fin» ya se puede abrir y guardar. */
lp_wb_fin lp_wb_escrita(const char *texto, char fin[LP_WB_DIR]);
/* La página abierta, reducida a lo que se guarda. De detrás de «?» solo queda cuál es el juego, si va ahí; de detrás de
 * «#», el camino («#/juego/…»), con las mismas reglas. */
lp_wb_fin lp_wb_guardable(const char *direccion, char fin[LP_WB_DIR]);
/* La misma, para entrar directo a jugar: de la página de un juego sale la de lanzarlo, y al revés. Solo con las formas que se
 * ha comprobado que la propia web junta (docs/estudio/11-juegos-nube.md, 11.10); con otra, falso y «fin» es la misma. */
bool lp_wb_de_lanzar(const char *guardable, char fin[LP_WB_DIR]);
bool lp_wb_de_ficha(const char *guardable, char fin[LP_WB_DIR]);
/* La página de un juego con una de las formas comprobadas (también la de comprarlo): donde está su botón de jugar. */
bool lp_wb_es_ficha(const char *direccion);
/* El código del juego en una dirección ya reducida de las formas comprobadas; falso y vacío si no lo lleva. */
#define LP_WB_CODIGO 13 /* doce y el cero */
bool lp_wb_codigo(const char *guardable, char codigo[LP_WB_CODIGO]);
/* La primera página de esa web. */
void lp_wb_inicio(const char *guardable, char fin[LP_WB_DIR]);
/* Cifrada y bien escrita, lleve lo que lleve detrás: para pedir algo desde la app, no para guardarla. */
bool lp_wb_se_pide(const char *direccion);
/* Lo que se acaba de pegar. */
typedef enum {
    LP_WB_P_JUEGO,      /* la dirección de un juego: se guarda sin abrir nada */
    LP_WB_P_OTRA,       /* una web, pero no se sabe de qué juego */
    LP_WB_P_VACIO,
    LP_WB_P_NO_ES,
    LP_WB_P_SIN_CIFRAR,
    LP_WB_P_DE_ENTRAR,
    LP_WB_P_LLENO,      /* no caben más: lo dice quien guarda */
    LP_WB_P_CAMBIA      /* otra web que no es la guardada: se pregunta antes de sustituirla */
} lp_wb_pegado;
/* Un enlace, tan largo como sea, o un texto que lo lleva dentro. Con las dos primeras, «fin» se puede abrir y guardar.
 * Es de un juego si tiene una forma comprobada, dice cuál es detrás de «?» o lleva un código o, detrás de otra palabra, un
 * nombre de varias («/juegos/circuito-nueve»). Lo demás no se adivina. */
lp_wb_pegado lp_wb_pegar(const char *texto, char fin[LP_WB_DIR]);
/* Lo mismo, sabiendo la web guardada («portada», vacía si no hay): la que la cambiaría es LP_WB_P_CAMBIA. */
lp_wb_pegado lp_wb_ante(const char *portada, lp_wb_pegado que, const char *fin);
/* A dónde deja ir el navegador. «principal»: la página entera, y no un trozo de otra. */
bool lp_wb_se_abre(const char *direccion, bool principal);
/* Lo que el navegador pide antes de ir a una página, y qué se hace. */
typedef struct {
    const char *direccion;
    const char *desde;  /* la página abierta, o NULL */
    bool principal;     /* la página entera, y no un trozo de otra */
    bool nueva;         /* abre otra ventana */
    bool enlace;        /* ha tocado un enlace normal, que solo lee */
    bool descarga;
    bool vacia;         /* una ventana recién abierta empieza vacía */
} lp_wb_ida;
typedef enum {
    LP_WB_IR,
    LP_WB_IR_DENTRO,    /* la pide la app: un enlace tocado a otra web que tenga su app, iOS puede abrirlo en ella */
    LP_WB_CORTAR,
    LP_WB_CORTAR_Y_DECIR /* no va cifrada: hay que decirlo, o parecería que el enlace no hace nada */
} lp_wb_que;
lp_wb_que lp_wb_a_donde(const lp_wb_ida *ida);

/* Solo el nombre de la web, sin «www.»: lo que se enseña en los ajustes. */
void lp_wb_sitio(const char *direccion, char fin[LP_WB_NOMBRE]);
/* La guardada, como se escribiría: entera, sin «https» delante. */
void lp_wb_para_escribir(const char *direccion, char fin[LP_WB_DIR]);

/* Lo que una página repite para no dejar salir (avisos), o sin remedio (caerse): verdadero a la tercera vez seguida.
 * «hace»: segundos desde la anterior; con «juntas» o más ya no van seguidas. «seguidas»: a cero al empezar. */
#define LP_WB_SEGUIDAS 3
bool lp_wb_otra_vez(unsigned *seguidas, double hace, double juntas);

/* Lo que dice una web, para su aviso: en una sola línea de texto, y cortado con «…» si no cabe. [APROX] los dos largos. */
#define LP_WB_DICHO 240
#define LP_WB_PALABRA 48
void lp_wb_dicho(const char *que, char fin[LP_WB_DICHO]);

typedef struct {
    uint32_t numero;
    int64_t jugado; /* segundos; 0 = nunca */
    bool oculto;    /* no sale en «Juegos» */
    char nombre[LP_WB_NOMBRE];
    char direccion[LP_WB_DIR];
} lp_wb_juego;

/* Vacía = todo a cero. */
typedef struct {
    size_t n;
    uint32_t dados;           /* cuántos números se han dado: uno quitado no se repite */
    char portada[LP_WB_DIR];  /* donde se empieza a buscar un juego; vacía = aún no se ha dicho */
    lp_wb_juego juegos[LP_WB_MAX];
} lp_wb_lista;

bool lp_wb_es(uint32_t numero);
/* NULL si no está. */
const lp_wb_juego *lp_wb_buscar(const lp_wb_lista *l, uint32_t numero);
/* También si se guardó desde otra página del mismo juego: su ficha, la de jugar o la de la web de jugar (mismo código y
 * misma web, sin mirar lo de delante del nombre). */
bool lp_wb_esta(const lp_wb_lista *l, const char *guardable);
/* Si la página abierta se puede guardar como «este juego»; entonces, «fin» es lo que se guarda. No, si es la portada o la
 * primera que salió («primera», ya reducida, o NULL) y no nombra un juego, o si lo que decía cuál era no se puede guardar. */
bool lp_wb_ofrece(const lp_wb_lista *l, const char *direccion, const char *primera, char fin[LP_WB_DIR]);

/* Cómo se va a llamar: el título de la página hasta « | »; si no hay, o es el de la portada o el de otro ya guardado, lo que
 * diga su dirección. «titulo_portada»: NULL = no se sabe. */
void lp_wb_nombre(const lp_wb_lista *l, const char *titulo, const char *titulo_portada, const char *guardable,
                  char fin[LP_WB_NOMBRE]);

/* El título de su página, para uno que se guardó sin saber cómo se llama: entonces lleva el nombre de la web. Con otro
 * nombre no se toca. Verdadero si ha cambiado. */
bool lp_wb_titulo(lp_wb_lista *l, uint32_t numero, const char *titulo);

/* Su número, o 0 si no cabe, no se puede guardar o no tiene nombre. Si ya estaba, el que tenía. */
uint32_t lp_wb_anadir(lp_wb_lista *l, const char *nombre, const char *guardable);
bool lp_wb_quitar(lp_wb_lista *l, uint32_t numero);
bool lp_wb_jugado(lp_wb_lista *l, uint32_t numero, int64_t cuando);
bool lp_wb_ocultar(lp_wb_lista *l, uint32_t numero, bool oculto);

/* Al abrir un juego, «Conectando…» tapa la web hasta que se ve el juego; o antes, si la web necesita al usuario. */
typedef struct {
    bool video;      /* hay algo reproduciéndose en ella */
    bool pide;       /* ha abierto otra ventana, pregunta algo o no se puede entrar solo en la cuenta */
    bool cuenta;     /* es la página de entrar en una cuenta */
    bool entrando;   /* y lo está haciendo la app */
    bool directa;    /* se ha abierto la de lanzar el juego: no hay nada que pulsar en ella */
    double abierta;  /* segundos desde que salió la primera página */
    double quieta;   /* segundos desde la última */
    bool ficha;      /* es la ficha de un juego (lp_wb_es_ficha) */
    bool pulsada;    /* ya se ha pulsado su botón de jugar */
    double desde_pulsar; /* segundos desde eso */
} lp_wb_espera;
/* [APROX] los seis, en segundos. */
#define LP_WB_CUENTA 2      /* las que solo pasan por la cuenta y vuelven no se ven */
#define LP_WB_SIN_VIDEO 8
#define LP_WB_DIRECTA 20    /* encender el juego en la nube tarda más que una página */
#define LP_WB_TOPE 40       /* pase lo que pase */
#define LP_WB_BOTON 10      /* en la ficha, si no sale el botón */
#define LP_WB_PULSADO 8     /* pulsado y aún sin juego: la web puede estar pidiendo algo */
bool lp_wb_se_destapa(const lp_wb_espera *e);

/* Los del PC y estos, juntos, en el orden de lp_biblioteca_vista. */
typedef struct {
    bool web;
    size_t indice; /* de su lista */
} lp_wb_sitio_vista;
size_t lp_wb_mezclar(const lp_biblioteca *b, const lp_wb_lista *l, lp_wb_sitio_vista *orden, size_t max);

/* El archivo. Formato 2 (números con el byte bajo primero): "LPWB" · versión (2) · cuántos (2) · dados (4) · portada ·
 * por juego: número (4) · jugado (8) · marcas (1: oculto) · nombre · dirección · y la suma de todo lo anterior (4, FNV-1a).
 * El formato 1, que aún se lee, es igual sin las marcas. El 3 es igual que el 2 y solo se pone con más de LP_WB_ANTES: la app
 * de antes, que no leía más, daría la lista por rota y escribiría encima; con un número que no conoce, no la toca.
 * Cada texto, con su largo delante (2) y sin el cero. */
#define LP_WB_VERSION 3 /* la más nueva que se lee */
#define LP_WB_ANTES 24  /* los que cabían cuando el archivo era del formato 2 */
#define LP_WB_ARCHIVO (12 + 2 + LP_WB_DIR + LP_WB_MAX * (17 + LP_WB_NOMBRE + LP_WB_DIR) + 4)
size_t lp_wb_escribir(const lp_wb_lista *l, uint8_t *destino, size_t cabe);
/* Todo o nada. «mas_nuevo»: lo escribió una versión posterior, y no hay que escribir encima. */
bool lp_wb_leer(lp_wb_lista *l, const uint8_t *datos, size_t n, bool *mas_nuevo);

#endif
