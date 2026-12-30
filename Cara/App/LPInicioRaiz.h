/* La raíz de la app: nuestra pantalla de inicio dentro de la navegación donde se empuja el juego.
 * Reparte el mando, pausa el puente mientras se juega y contesta a iOS lo que contestaba
 * el contenedor de las pantallas viejas. */
#import <UIKit/UIKit.h>
#import "LPAjustes.h"
#import "LPInicio.h"
#import "LPMenu.h"
#import "LPMenuFuera.h"

/* Una pantalla nuestra cumple LPMandoDestino. Cualquier otra que se empuje se toma por la de juego. */
@interface LPInicioRaiz : UINavigationController <UINavigationControllerDelegate, LPMandoDestino, LPMenuCierre, LPAjustesPC>
/* nil si se piden las pantallas viejas: arrancando con «-LPViejas 1» (interruptor de pruebas). */
+ (instancetype)crear;
- (instancetype)initConPuente:(id<LPPuente>)puente;
- (void)pulsar:(NSString *)botones; /* «abajo aceptar l1 menu»: para las capturas y la autoprueba */
@property (nonatomic, readonly) LPInicio *inicio;
/* La única: el puente solo avisa a una, y ella reparte. */
@property (nonatomic, readonly) LPBiblioteca *biblioteca;
@property (nonatomic, readonly) LPMando *mando;
@property (nonatomic, readonly) LPMenuFuera *menu; /* el menú rápido, en todas nuestras pantallas */
@end
