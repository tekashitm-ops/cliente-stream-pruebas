/* La pantalla de juego por encima del vídeo, y el menú rápido, que se abre también fuera del juego: en qué está y qué se
 * enseña.
 * En C para probarlo en Linux (tests/test_menu.py). Solo decide: no llama a nada. */
#ifndef LP_MENU_PASOS_H
#define LP_MENU_PASOS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "lp_textos.h"

typedef enum {
    LP_MN_CONECTANDO, /* tapa opaca con la etapa */
    LP_MN_JUGANDO,    /* nada nuestro encima del vídeo; fuera del juego, el menú cerrado */
    LP_MN_MENU,
    LP_MN_AVISO,      /* se ha cortado o no ha empezado */
    LP_MN_SALIENDO,   /* de aquí no se sale: lo que llegue después no cuenta */
    LP_MN_SEGURO,     /* panel «Cerrar juego»: pregunta antes de cerrarlo en el PC */
    LP_MN_RESOLUCION, /* panel «Resolución máxima» */
    LP_MN_HERRAMIENTAS, /* panel «Herramientas e información» */
    LP_MN_AYUDA,       /* ya hay imagen, pero nunca ha abierto el menú: se le cuenta cómo antes de jugar */
    LP_MN_SEGURO_SALIR, /* panel «Desconectar»: pregunta antes de dejar la partida */
    LP_MN_OLVIDO,      /* fuera del juego, el panel del PC: pregunta antes de olvidarlo */
    LP_MN_AJUSTANDO,   /* los ajustes, encima del juego: el mando es suyo y la partida sigue */
    LP_MN_DICE,        /* un aviso encima de una web, que sigue debajo: se lee y se vuelve a ella */
    LP_MN_WEB_AVISA,   /* lo que dice la propia web, que espera a que se lea… */
    LP_MN_WEB_PREGUNTA /* …o a que se le diga sí o no. El texto lo pone la pantalla */
} lp_mn_fase;

typedef enum {
    LP_MN_ETAPA,       /* empieza una etapa de la conexión; lleva su texto */
    LP_MN_IMAGEN,      /* ha salido la primera imagen */
    LP_MN_BOTON,       /* el botón central: abre, y cierra desde el menú y desde sus paneles */
    LP_MN_PEDIR,       /* la combinación de salir o el borde: solo abren */
    LP_MN_DESCONECTAR, /* dicho que sí: se sale; el juego se queda abierto en el PC. En el menú no cuenta */
    LP_MN_CERRAR,      /* dicho que sí: se sale y, ya fuera, se cierra el juego en el PC */
    LP_MN_ATRAS,       /* «volver» en el mando: del panel al menú y del menú al juego */
    LP_MN_FALLO,       /* lleva su texto */
    LP_MN_FIN,         /* se sale ya, pase lo que pase: se quita la pantalla o la app se va al fondo */
    LP_MN_PREGUNTAR,   /* «Cerrar juego» en el menú: solo abre su panel */
    LP_MN_ACABA,       /* el PC termina bien: se sale, pero un aviso de fallo ya puesto se deja leer */
    LP_MN_VER_RESOLUCION,
    LP_MN_VER_HERRAMIENTAS,
    LP_MN_MARCAR_ALTA, /* las dos de «Resolución máxima», en el orden de lp_mn_resolucion: solo marcan */
    LP_MN_MARCAR_ESTANDAR,
    LP_MN_APLICAR,     /* se sale para volver a entrar con la marcada; volver a entrar es de la pantalla */
    LP_MN_RED,         /* pone y quita el estado de la red */
    LP_MN_AJUSTES,     /* abre los ajustes: la pantalla los pone; fuera del juego, el menú se cierra */
    LP_MN_NADA,        /* aceptar en el brillo: se mueve con izquierda y derecha */
    LP_MN_ENTENDIDO,   /* leído cómo se abre: a jugar */
    LP_MN_PREGUNTAR_SALIR, /* «Desconectar» en el menú: solo abre su panel */
    LP_MN_VER_PC,      /* la tarjeta del PC, fuera del juego: solo abre su panel */
    LP_MN_OLVIDAR,     /* dicho que sí: se cierra; olvidarlo es de la pantalla */
    /* Encima de una web. Los dos los hace la pantalla. */
    LP_MN_GUARDAR,     /* el menú sigue puesto, y su tarjeta pasa a decir que ya está */
    LP_MN_PAGINA_ATRAS, /* se cierra y se ve la página de antes */
    LP_MN_DECIR,       /* algo que la web ha pedido no se ha hecho; lleva su texto. Solo con ella a la vista */
    LP_MN_RECONECTAR,  /* en el aviso de un fallo: del juego se sale para volver a entrar, que es de la pantalla; la web se
                        * carga otra vez sin salir */
    LP_MN_AVISAR_WEB,  /* la web quiere decir algo; solo con ella a la vista */
    LP_MN_PREGUNTAR_WEB,
    LP_MN_WEB_SI       /* «Aceptar» en una de esas dos. Irse de ellas por cualquier otro lado es que no */
} lp_mn_suceso;

/* Las claves de LP_MN_FALLO y LP_MN_DECIR encima de una web: van detrás de las de lp_textos. */
enum { LP_MN_W_NO_ABRE = LP_T_TOTAL, LP_MN_W_PAGINA, LP_MN_W_SIN_CIFRAR, LP_MN_W_VENTANAS, LP_MN_W_NO_ES_JUEGO };

/* Las dos de jugar desde la consola; la de 720p de la fuente es de la nube. «Otra»: puesta en los ajustes, como 4K. */
typedef enum { LP_MN_ALTA, LP_MN_ESTANDAR, LP_MN_OTRA } lp_mn_resolucion;

/* Las tarjetas del menú, en su orden. */
enum {
    LP_MN_T_DESCONECTAR = 1 << 0,
    LP_MN_T_CERRAR = 1 << 1,
    LP_MN_T_RESOLUCION = 1 << 2,
    LP_MN_T_HERRAMIENTAS = 1 << 3,
    LP_MN_T_BRILLO = 1 << 4,
    LP_MN_T_AJUSTES = 1 << 5,
    LP_MN_T_PC = 1 << 6, /* fuera del juego, en el sitio de «Desconectar» */
    LP_MN_T_SIN_PC = 1 << 7, /* la misma, sin PC: se lee, y no abre nada */
    LP_MN_T_GUARDAR = 1 << 8, /* encima de una web, al buscar un juego que añadir */
    LP_MN_T_GUARDADO = 1 << 9, /* la misma, hecho */
    LP_MN_T_LLENO = 1 << 10,  /* la misma, sin sitio para otro */
    LP_MN_T_PAGINA_ATRAS = 1 << 11,
    LP_MN_T_SALIR_WEB = 1 << 12, /* «Desconectar», pero de la web */
    /* Jugando y fuera. Una tarjeta que no hace nada no se enseña: ni invitaciones, ni PS Link, ni lo de la consola. */
    LP_MN_T_JUEGO = LP_MN_T_PC - 1,
    LP_MN_T_FUERA = LP_MN_T_PC | LP_MN_T_HERRAMIENTAS | LP_MN_T_BRILLO | LP_MN_T_AJUSTES
};

typedef struct {
    lp_mn_fase fase;
    bool imagen;
    LPClave etapa;
    LPClave error;   /* el primer fallo, o LP_T_NINGUNO. Si se sale sin leerlo, es el motivo que se lee al volver */
    unsigned tarjetas;         /* las que se enseñan */
    lp_mn_suceso ultimo;       /* la tarjeta que abrió el panel: al volver, el foco cae en ella */
    lp_mn_resolucion puesta;   /* con la que se está jugando */
    lp_mn_resolucion marcada;  /* la elegida en el panel, aún sin aplicar */
    bool red;                  /* el estado de la red, encima del juego */
    bool fuera;                /* no hay juego debajo */
    bool emparejado;           /* fuera del juego: lo que se lee en la tarjeta del PC */
    bool ayuda;                /* aún no ha abierto nunca el menú; lo pone la pantalla y lo quita abrirlo */
    unsigned vez;              /* cambia con la fase */
} lp_mn_estado;

typedef enum {
    LP_MN_PASTILLA,    /* botón suelto */
    LP_MN_TARJETA,
    LP_MN_BARRA,       /* tarjeta con la barra del brillo en vez de texto */
    LP_MN_INTERRUPTOR,
    LP_MN_OPCION       /* fila con su marca de elegida */
} lp_mn_tipo;

/* El nombre que acompaña al título y que solo sabe la pantalla. */
typedef enum {
    LP_MN_SIN_NOMBRE,
    LP_MN_NOMBRE_PC,   /* encima del título */
    LP_MN_NOMBRE_JUEGO, /* debajo, con la carátula de icono */
    LP_MN_NOMBRE_WEB   /* como el del PC, con la nube de icono: el del juego que se juega, o el de la web */
} lp_mn_nombre;

typedef struct {
    const char *titulo;
    lp_mn_suceso suceso;
    lp_mn_tipo tipo;
    lp_mn_nombre nombre;
    const char *detalle; /* línea de debajo, o NULL */
    const char *seccion; /* si empieza una sección, su título; si no, NULL */
    bool puesto;         /* interruptor encendido u opción elegida */
    bool apagado;        /* se ve, pero no hace nada */
    bool aviso;          /* el PC, sin emparejar: su icono lleva la señal */
} lp_mn_boton;

#define LP_MN_BOTONES 6

typedef struct {
    bool visible;    /* false = la capa se quita del árbol */
    bool opaca;
    bool mando;      /* el mando es del menú y no del juego */
    const char *titulo;  /* el del panel; NULL fuera de ellos */
    const char *mensaje; /* NULL = ninguno */
    const char *mensaje2; /* otro párrafo, o NULL */
    bool tocar_fuera;    /* tocar fuera de los botones es «volver»: sin mando no hay otra forma de cerrar */
    lp_mn_nombre pregunta; /* sabiendo ese nombre, en vez de «mensaje» va lp_mn_pregunta */
    lp_mn_boton botones[LP_MN_BOTONES];
    size_t n;
    size_t foco;         /* el botón donde empieza el foco cuando cambia «vez» o cambian los botones */
    unsigned vez;        /* otra que la de antes: es otra pantalla, aunque tenga los mismos botones */
    bool dialogo;        /* un aviso con la forma de los de la fuente (LPAvisoEscena): el primer botón es el principal */
} lp_mn_vista;

/* [APROX] Segundos. Una pulsación más larga del botón central es de iOS. */
#define LP_MN_PULSACION_CORTA 0.5

lp_mn_estado lp_mn_empezar(void);
/* El menú de fuera del juego, cerrado. Sin PC, su tarjeta sigue ahí y dice «Sin emparejar», como en la Portal (nº 2, 1:51).
 * [APROX] No abre nada: ninguna fuente enseña qué hace al pulsarla. */
lp_mn_estado lp_mn_empezar_fuera(bool hay_pc, bool emparejado);
/* El de encima de una web: el de jugar, con lo que aquí hace algo. «Desconectar» sale de la web. También empieza
 * conectando; LP_MN_IMAGEN es que ya se ve la página. */
lp_mn_estado lp_mn_empezar_web(void);
/* La página que hay ahora, para las tarjetas. «anadiendo»: se ha entrado a buscar un juego que guardar. «se_guarda»: su
 * dirección vale para eso. */
unsigned lp_mn_tarjetas_web(bool anadiendo, bool se_guarda, bool ya_esta, bool caben, bool hay_antes);
/* clave: solo cuenta en LP_MN_ETAPA y LP_MN_FALLO. */
lp_mn_estado lp_mn_sigue(lp_mn_estado e, lp_mn_suceso suceso, LPClave clave);
lp_mn_vista lp_mn_ver(lp_mn_estado e);
/* «≡» con la pantalla de una web delante: abre el menú; en el aviso de que ha fallado, que no lo tiene, sale. */
lp_mn_suceso lp_mn_rayas(lp_mn_fase fase);
/* Jugando la web, el mando es de la página. «≡» es del menú solo si eso aún no es jugar: en la cuenta, y añadiendo un juego
 * («anadiendo») mientras no sea la página de lanzarlo ni haya en ella algo reproduciéndose (en la ficha, su avance). [APROX] */
bool lp_mn_rayas_en_web(bool cuenta, bool anadiendo, bool de_lanzar, bool ficha, bool video);
/* Lo que dice la web, y no la app: sin mensaje, que lo pone la pantalla. */
bool lp_mn_es_de_la_web(lp_mn_fase fase);

/* Lo que se elige en «Resolución máxima»: 1080p y sus datos. «Alta», los que pone la pantalla original con esa fluidez;
 * «estándar», la mitad [APROX]: en la fuente, 16 a 18 Mbps en alta (nº 1, 5:45) y 10,5 antes de que hubiera dos (captura). */
#define LP_MN_ANCHO 1920
#define LP_MN_ALTO 1080
int lp_mn_kbps(lp_mn_resolucion cual, int fps);
/* Con cuál de las dos se corresponde lo que hay puesto. «fija»: ni la zona segura ni la pantalla entera. */
lp_mn_resolucion lp_mn_cual(bool fija, int ancho, int alto, int fps, int kbps);

/* Los de la combinación de abrir el menú. */
enum {
    LP_MN_B_START = 1 << 0,
    LP_MN_B_SELECT = 1 << 1,
    LP_MN_B_L1 = 1 << 2,
    LP_MN_B_R1 = 1 << 3,
    LP_MN_B_TODOS = (1 << 4) - 1
};
/* Verdadero al acabar de juntarse los cuatro, en cualquier orden, y una sola vez hasta que se suelte alguno.
 * «antes»: los de la llamada anterior con ese mando; a cero al empezar. */
bool lp_mn_combina(unsigned *antes, unsigned ahora);

/* «(juego) se cerrará…» o «(PC) se desconectará.», con el nombre delante. Falso si no hay nombre o no cabe: se deja el
 * mensaje sin él. */
#define LP_MN_LARGO_PREGUNTA 512
bool lp_mn_pregunta(lp_mn_nombre cual, const char *nombre, char *fin, size_t cabe);

/* El giroscopio y el acelerómetro de cada mando, que el PC pide a tantas veces por segundo. Con el menú abierto no se le
 * mandan, pero se apunta lo que pida para dárselo al cerrar. A cero al empezar. */
#define LP_MN_MANDOS 16
#define LP_MN_SENSORES 2 /* acelerómetro y giroscopio, en el orden del motor, que empieza en 1 */
typedef struct {
    bool parados;
    uint16_t hz[LP_MN_MANDOS][LP_MN_SENSORES]; /* 0 = no lo ha pedido */
} lp_mn_sensores;
/* El PC pide. Verdadero: que pase al motor ya. Lo que no se conozca pasa siempre. */
bool lp_mn_sensor_pide(lp_mn_sensores *s, unsigned mando, unsigned sensor, uint16_t hz);

#endif
