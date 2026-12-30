/* El menú rápido fuera del juego, encima de cualquier pantalla nuestra: el PC, herramientas, el brillo y los ajustes.
 * Lo abre el botón central del mando, «≡», la combinación de reserva o el dedo desde el borde (el gesto es de la raíz). */
#import <UIKit/UIKit.h>
#import "LPBiblioteca.h"
#import "LPMando.h"

@interface LPMenuFuera : NSObject <LPMandoDestino>
- (instancetype)initConPuente:(id<LPPuente>)puente
                   biblioteca:(LPBiblioteca *)biblioteca
                         raiz:(UINavigationController *)raiz;
@property (nonatomic, readonly) BOOL abierto;
@property (nonatomic, copy) BOOL (^puede)(void);          /* si ahora se puede abrir */
@property (nonatomic, copy) BOOL (^toma)(void);           /* si el botón central, con él cerrado, es de otro: SÍ = ya está atendido */
@property (nonatomic, copy) void (^alCambiar)(void);      /* se abre o se cierra */
@property (nonatomic, copy) BOOL (^tapado)(void);         /* si entre el menú y las pantallas hay algo: el desbloqueo */
@property (nonatomic, readonly) double porIrse;           /* al poner los ajustes, los ms que tarda en irse el menú; si no, 0 */
- (void)escuchar; /* repetirlo no hace nada */
- (void)soltar;   /* antes del juego o del tutorial, que ponen los suyos; si está abierto, se quita sin moverse */
- (void)central;
- (void)pedir;    /* solo abre */
/* Para la autoprueba: lo que se lee, con «: sí» o «: no» en los interruptores. Cerrado, nada. */
@property (nonatomic, readonly) NSArray<NSString *> *botones;
@property (nonatomic, readonly) NSString *mensaje;
@end
