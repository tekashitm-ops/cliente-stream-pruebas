/* El tutorial del menú rápido, de la primera configuración (LPTutorialVista dice qué toca): se abre y se cierra el menú
 * de verdad. Sale una vez, al abrir la app por primera vez y antes de jugar, y no se puede saltar.
 * Quien empiece a jugar sin saber abrir el menú sigue teniendo la ayuda de LPMenuPantalla. */
#import <UIKit/UIKit.h>
#import "LPMando.h"
#import "LPTutorialVista.h"

@interface LPTutorial : UIViewController <LPMandoDestino>
/* Si aún no se ha hecho. Con «-LPDemo» no sale solo: para las capturas, «-LPTutorial abrir», «reserva» o «cerrar». */
+ (void)abrirSiTocaEn:(UINavigationController *)navegacion;
/* Si ya ha abierto alguna vez el menú de una forma que también vale jugando. */
+ (BOOL)sabeAbrirElMenu;
+ (void)yaSabeAbrirElMenu;
- (void)pasa:(lp_tu_suceso)suceso;
- (void)menuRapido; /* «≡» */
/* Para la autoprueba. */
@property (nonatomic, readonly) lp_tu_paso paso;
@property (nonatomic, readonly) NSArray<NSString *> *textos; /* los que se leen */
@property (nonatomic, readonly) BOOL menuPuesto;
@end
