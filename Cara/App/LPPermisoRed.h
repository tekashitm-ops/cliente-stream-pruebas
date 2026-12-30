/* Si iOS deja a la app usar la red local. No se puede preguntar: se busca como el motor y se mira si lo niega
 * (Apple, TN3179). El simulador no tiene este permiso. Todo en el hilo principal. */
#import <Foundation/Foundation.h>

@interface LPPermisoRed : NSObject
@property (nonatomic, readonly) BOOL negado; /* lo último que se supo */
@property (nonatomic, copy) void (^alCambiar)(void);
- (void)mirar; /* desde cero, y sigue mirando: iOS puede contestar antes que el usuario */
- (void)dejar;
@end
