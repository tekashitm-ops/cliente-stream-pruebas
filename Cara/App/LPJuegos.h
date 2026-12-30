/* Las pestañas «Juegos» y «Buscar»: lo recordado del PC, también con él apagado. Tocar uno lo abre.
 * Los de nube van en su página, y se abren igual. Cómo se ve y a dónde va cada botón lo dice LPJuegosEscena; qué aviso
 * sale, lp_juegos; qué pasa al tocar un juego, lp_decision. */
#import "LPBiblioteca.h"
#import "LPEscena.h"
#import "LPJuegosVista.h"

@interface LPJuegos : NSObject <LPBibliotecaAvisos>
/* «inicio» es la pantalla que contiene la vista: el juego se empuja desde ella y solo si está delante. */
- (instancetype)initConPuente:(id<LPPuente>)puente
                   biblioteca:(LPBiblioteca *)biblioteca
                       inicio:(UIViewController *)inicio;
@property (nonatomic, readonly) LPJuegosVista *vista; /* encima de LPEscenaVista, a pantalla completa */
@property (nonatomic, copy) void (^alCambiar)(void);  /* la escena de debajo puede tener que cambiar */

- (void)abrir:(lp_je_pagina)pagina; /* al entrar en su pestaña; abandona lo que esté a medias */
- (void)quitar;                     /* al ir a «Conectar» */
/* Si está en una página de dentro, y mientras se abre un juego, lo mismo que se ve al conectar. */
- (void)ponerEn:(lp_es_datos *)datos;
/* Al darle la escena a la pantalla del juego: cuál es. Sin ninguno abriéndose, no pone nada. */
- (void)ponerJuegoEn:(lp_es_datos *)datos;

- (void)mover:(lp_dir)direccion;
@property (nonatomic, readonly) BOOL arriba; /* desde el foco no se puede subir más */
@property (nonatomic) BOOL sinFoco; /* lo tienen las pestañas */
- (void)aceptar;
- (void)atajo:(lp_te_boton)boton; /* el que hace de tecla, si se está escribiendo */
- (void)mantenido;                /* «aceptar», en una tecla */
- (void)opciones; /* «···»: las del juego con el foco; con ellas puestas, las quita */
- (void)volver;   /* el del mando: un paso atrás */
- (BOOL)otraVez;  /* el último que se abrió, como si se tocara de nuevo. NO: no hay */
- (void)cancelar; /* el botón que se ve mientras se abre */
@property (nonatomic, readonly) BOOL ocupada; /* página de dentro, teclado o ventana: L1 y R1 no cambian de pestaña */
@property (nonatomic, readonly) BOOL tecleando; /* el foco está en el teclado de «Buscar» */

/* Jugando no se guardan en memoria: son decenas de megas que nadie ve. Al volver se leen otra vez de sus archivos. */
- (void)soltarCaratulas;
- (void)recogerCaratulas;

- (NSDictionary *)loQueSeVe; /* para la autoprueba */
@end
