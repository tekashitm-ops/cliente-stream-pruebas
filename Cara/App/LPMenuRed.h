/* «Estado de la red», arriba a la izquierda y encima del juego. Solo existe si se enciende; se renueva cada segundo, como
 * las estadísticas del original. Qué pone y dónde lo dice LPMenuEscena. */
#import <UIKit/UIKit.h>
#import "LPMenuEscena.h"

@interface LPMenuRed : UIView
- (instancetype)initConDatos:(lp_me_red_datos (^)(void))datos;
- (void)quitar; /* para el reloj y sale del árbol */
@end
