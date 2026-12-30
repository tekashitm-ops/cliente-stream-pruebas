/* Lo que cuenta la barra de estado: hora, batería y wifi, leídos del iPhone.
 * Con «-LPDemo» al arrancar los valores son fijos, para que las capturas salgan siempre iguales.
 * iOS no deja leer la fuerza de la wifi: o hay red por wifi, o no. */
#import <Foundation/Foundation.h>
#import "LPEscena.h"

@interface LPBarraDatos : NSObject
@property (nonatomic, copy) void (^alCambiar)(void); /* en el hilo principal */
- (void)empezar;
- (void)parar; /* mientras no se ve la pantalla de inicio: ni reloj ni avisos */
- (void)ponerEn:(lp_es_datos *)datos;
@end
