/* Los ajustes: una portada de casillas y, dentro, páginas de filas, listas de valores y las licencias. Va de una a otra
 * sin salir de esta pantalla. Qué hay y qué pasa lo dice LPAjustesPasos; lo pinta LPAjustesVista. */
#import <UIKit/UIKit.h>
#import "LPMando.h"
#import "LPPuente.h"
#import "LPNube.h"

/* Lo que los ajustes no hacen por su cuenta. Lo cumple la navegación que los lleva. */
@class LPJuegoGuardado;
@protocol LPAjustesPC <NSObject>
- (void)emparejarPC:(BOOL)otro; /* con «otro», el de ahora sigue siéndolo hasta que se empareje */
- (void)olvidarPC;
- (NSUInteger)juegosDeNube;     /* cuántos de los del PC son de la nube */
- (LPNube *)nube;               /* los que se abren en una web */
- (NSArray<LPJuegoGuardado *> *)juegosOcultos;
- (void)mostrarJuego:(uint32_t)numero; /* deja de estar oculto */
- (void)apagar;                 /* la pantalla, no el PC ni la app */
@end

@interface LPAjustes : UIViewController <LPMandoDestino>
- (instancetype)initConPuente:(id<LPPuente>)puente;
/* Encima del juego, donde no se empuja: qué hacer al volver desde la portada. nil = se sale por la navegación. */
@property (nonatomic, copy) void (^alSalir)(void);
/* Para la autoprueba: el título de la página y lo que se lee en cada fila. */
@property (nonatomic, readonly) NSString *titulo;
@property (nonatomic, readonly) NSArray<NSString *> *filas;
/* La pregunta que hay encima: su texto (nil = ninguna) y sus botones, de izquierda a derecha. */
@property (nonatomic, readonly) NSString *mensaje;
@property (nonatomic, readonly) NSArray<NSString *> *botones;
/* Para las capturas: «-LPAjustes 1» al arrancar, o el nombre de una página («red», «cuenta», «pantalla», «licencias»…). Con el
 * laboratorio, el último paso espera a que se pare el reloj. */
+ (void)abrirSiSePideEn:(UINavigationController *)navegacion
                 puente:(id<LPPuente>)puente;
@end
