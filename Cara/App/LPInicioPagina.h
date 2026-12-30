/* El contenido de una pestaña: un mensaje y una cuadrícula de botones con un foco.
 * Va centrado; si no cabe, se desliza y sigue al foco.
 * Andamio gris: piezas del sistema, sin decisiones de aspecto. */
#import <UIKit/UIKit.h>
#import "lp_foco.h"

@interface LPInicioPagina : UIView
@property (nonatomic, copy) NSString *mensaje; /* nil = ninguno */
@property (nonatomic, readonly) NSUInteger cuantos;
@property (nonatomic, readonly, copy) NSArray<NSString *> *titulos;
@property (nonatomic, readonly) NSUInteger columnas;
@property (nonatomic, readonly) UIView *lista; /* todo lo que pinta la página */
@property (nonatomic, readonly) NSUInteger foco; /* LP_SIN_FOCO si no hay botones */
/* Pone los botones de nuevo, con el foco en el primero. */
- (void)ponerTitulos:(NSArray<NSString *> *)titulos
            columnas:(NSUInteger)columnas
           alAceptar:(void (^)(NSUInteger indice))alAceptar;
- (void)enfocar:(NSUInteger)indice;
- (void)mover:(lp_dir)direccion;
@property (nonatomic, readonly) BOOL arriba; /* desde el foco no se puede subir más */
- (void)aceptar; /* lo mismo que tocar el botón con el foco */
@end
