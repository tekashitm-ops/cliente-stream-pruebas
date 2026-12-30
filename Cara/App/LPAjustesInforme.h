/* Lo que los ajustes cuentan del iPhone y del mando: conexión, versión, dirección propia, batería y salida de sonido.
 * Solo se lee y se enseña: nada de esto se guarda, se registra ni sale del teléfono. */
#import <Foundation/Foundation.h>
#import "LPAjustesPasos.h"

@interface LPAjustesInforme : NSObject
/* «fijo»: valores inventados, para que las capturas y la autoprueba salgan siempre iguales. */
- (instancetype)initFijo:(BOOL)fijo;
@property (nonatomic, copy) void (^alCambiar)(void); /* en el hilo principal */
- (void)empezar; /* mientras se ve: vigila la red, el mando y el sonido */
- (void)parar;
- (void)ponerEn:(lp_aj_datos *)datos;
@end
