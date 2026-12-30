/* La escena de Inicio, prestada a la pantalla de juego: así «Conectando…» y sus anillos siguen por donde iban, sin montar
 * otra. No espera a nada ni toca el vídeo: con la imagen el juego ya corre y ya tiene el mando, y lo que queda delante es
 * solo el círculo que se abre. Al acabar sale del árbol, y fuera de la ventana no le queda ninguna animación en marcha.
 * Al dejar el juego vuelve a ponerse, para cerrar el círculo. Inicio la recupera al volver a verse. */
#import <UIKit/UIKit.h>
#import "LPMando.h"

/* Una escena que sabe abrirse al juego y cerrarse. NO: no puede ahora, y no ha hecho nada. */
@protocol LPEsperaOrbe
- (BOOL)entrarAlJuego:(void (^)(void))alAcabar;
- (BOOL)salirDelJuego:(void (^)(void))alAcabar;
- (void)orbeEnReposo; /* como si no hubiera pasado nada, esté como esté */
- (void)volverDelJuego:(NSArray<CALayer *> *)otras; /* las letras, poco a poco */
@property (nonatomic, readonly) CALayer *velo; /* encima de todo menos de la barra de estado; transparente si no hay aviso */
@end

@interface LPEspera : NSObject <LPMandoDestino>
- (instancetype)initConEscena:(UIView *)escena; /* nil: no hay ninguna que enseñar */
@property (nonatomic, readonly) BOOL hay;
@property (nonatomic, readonly) BOOL puesta;
@property (nonatomic, copy) void (^alSalir)(void); /* «Cancelar» tocado, o «volver» en el mando */
@property (nonatomic, copy) void (^alMenu)(void);  /* «≡», haya lo que haya encima; sin ponerlo, nada */
@property (nonatomic, weak) id<LPMandoDestino> menu; /* a quien van los botones cuando no está puesta sin nada encima */
@property (nonatomic) BOOL sola; /* puesta y sin nada encima */
- (void)ponerEn:(UIView *)vista; /* repetirlo no hace nada; debe estar ya en la ventana, para que no cambie de medida */
- (void)delante; /* de lo que se haya añadido después, si está puesta */
- (void)quitar;
/* Lo que Inicio guarda en memoria solo para enseñarlo no hace falta jugando. YES: ya solo se ve el juego; NO: se va a volver. */
@property (nonatomic, copy) void (^alJugar)(BOOL jugando);
- (void)dentro;
- (void)fuera;
/* Con la primera imagen, si está puesta: se abre el círculo. Los toques ya son del juego. Al acabar hay que quitarla. */
@property (nonatomic, readonly) BOOL entrando;
- (void)entrar:(void (^)(void))alAcabar;
/* Al dejar el juego: se pone encima, se cierra el círculo y entonces se avisa. Si no puede, avisa en el acto. */
@property (nonatomic, readonly) BOOL saliendo; /* desde ahí, salvo que acabe en un aviso: Inicio lo mira al recuperarla */
- (void)salirDe:(UIView *)vista luego:(void (^)(void))alAcabar;
/* Puesta y quieta detrás de un aviso, venga del círculo o de «Conectando…». NO: otra vez «Conectando…». Repetirlo no hace nada. */
- (void)avisar:(BOOL)aviso;
@property (nonatomic, copy) void (^alAvisar)(BOOL aviso); /* la pinta Inicio, que es de quien es */
@property (nonatomic, readonly) CALayer *velo; /* nil si no hay ninguna */
@end

/* La pantalla que se empuja al jugar, si sabe enseñarla. Se pone antes de empujarla. */
@protocol LPEsperaPantalla
@property (nonatomic, strong) LPEspera *espera;
@end
