/* El mando en los menús: cruceta, stick izquierdo, aceptar, volver, L1/R1 y el triángulo.
 * Los demás (L2, R3 y el cuadrado) solo hacen algo en un teclado. «≡» abre el menú rápido y el otro de menú (buttonOptions,
 * «···»), las opciones de un juego (lp_mando.h). El naranja y el de captura son de LPMenuMando.
 * Solo escucha mientras hay una pantalla nuestra: el motor usa el mismo aviso de cada mando
 * mientras se juega, así que hay que soltarlo antes de que la pantalla de juego se cargue. */
#import <Foundation/Foundation.h>

typedef NS_ENUM(NSInteger, LPBoton) {
    LPBotonArriba,
    LPBotonAbajo,
    LPBotonIzquierda,
    LPBotonDerecha,
    LPBotonAceptar,
    LPBotonVolver,
    LPBotonAnterior,  /* L1 */
    LPBotonSiguiente  /* R1 */
};

/* Los que solo hacen de tecla. */
typedef NS_ENUM(NSInteger, LPAtajo) {
    LPAtajoL2,
    LPAtajoR3,
    LPAtajoCuadrado /* o la X */
};

/* Lo que hay pulsado en un instante. x, y: stick izquierdo de -1 a 1, «y» positiva = arriba. */
typedef struct {
    BOOL arriba, abajo, izquierda, derecha, aceptar, volver, anterior, siguiente, triangulo, l2, r3, cuadrado, opciones, menu;
    float x, y;
} LPLectura;

@class GCExtendedGamepad;
LPLectura LPLeer(GCExtendedGamepad *mando);

@protocol LPMandoDestino <NSObject>
- (void)boton:(LPBoton)boton;
@optional
- (void)triangulo; /* o la Y: la ayuda de abajo, donde la haya («Buscar otra vez») */
- (void)opciones; /* «···», u Options: las de lo que tiene el foco, si tiene */
- (void)menuRapido; /* «≡» */
- (BOOL)seQueda; /* «volver» y deslizar no quitan esta pantalla: lo decide ella */
- (BOOL)atras; /* «volver»: NO si la pantalla no tiene nada que cerrar por dentro y hay que salir de ella */
- (BOOL)cambiando; /* a medias entre dos pantallas: mientras, no se le avisa de ningún botón */
- (BOOL)tecleando; /* el foco está en un teclado: ahí cada «aceptar» cuenta, por seguidas que vayan */
- (void)atajo:(LPAtajo)atajo;
- (void)mantenido; /* tecleando, «aceptar» sigue pulsado: la tecla despliega sus opciones, si las tiene */
@end

@interface LPMando : NSObject
@property (nonatomic, weak) id<LPMandoDestino> destino;
@property (nonatomic, readonly) BOOL escuchando;
/* Si se repite la dirección que se mantenga. Escuchando, sí. Quien solo le pasa lecturas lo pone, y lo quita en cuanto
 * deje de pasárselas: si no, seguiría moviéndose sola. */
@property (nonatomic) BOOL repite;
/* El botón del que se está avisando es una dirección mantenida, no una pulsación. */
@property (class, nonatomic, readonly) BOOL repitiendo;
- (void)escuchar; /* repetirlo no hace nada */
- (void)soltar;
/* Lo que ya estaba pulsado al empezar a escuchar: no cuenta hasta soltarlo. */
- (void)partirDe:(LPLectura)lectura;
/* Lo que se mantiene pulsado era para lo que había delante: no se repite hasta volver a pulsarlo. */
- (void)dejarDeSeguir;
/* Una lectura nueva: avisa solo de lo que se acaba de pulsar. Dos «aceptar» muy seguidos son uno (lp_pulsar.h). */
- (void)leido:(LPLectura)lectura;
@end
