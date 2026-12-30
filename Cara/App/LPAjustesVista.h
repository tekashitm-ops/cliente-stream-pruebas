/* La pantalla de los ajustes, pintada: fondo, página y diálogo. Dice qué se ha tocado; qué pasa lo decide LPAjustesPasos.
 * Los movimientos son los de lp_movimiento, un valor por fotograma. */
#import <UIKit/UIKit.h>
#import "LPAjustesPasos.h"

@interface LPAjustesVista : UIView
@property (nonatomic, copy) void (^alTocar)(size_t indice); /* una fila, o un botón del diálogo */
@property (nonatomic, copy) void (^alVolver)(void);
@property (nonatomic, copy) void (^alBrillo)(double valor); /* la barra, con el dedo */
/* «vieja»: la página que se va, si se cambia de página; si no, NULL. */
- (void)poner:(const lp_aj_vista *)vista vieja:(const lp_aj_vista *)vieja;
/* El texto de las licencias, con el mando. */
- (void)bajar:(NSInteger)pasos;
- (void)bajarPagina:(NSInteger)cuantas;
@end
