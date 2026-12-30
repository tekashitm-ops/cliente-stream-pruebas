/* El único sitio de los menús que decide si la pantalla se puede apagar (lp_vela.h). Hilo principal. */
#import <Foundation/Foundation.h>
#import "lp_vela.h"

@interface LPVela : NSObject
+ (void)pulsado;         /* se ha usado el mando */
+ (void)mientras:(BOOL)si motivo:(lp_vela_motivo)motivo;
+ (void)soltar;          /* antes de que se cargue la pantalla de juego, que pone lo suyo */
@end
