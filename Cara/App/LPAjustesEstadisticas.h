/* El ajuste «estadísticas en pantalla», que el puente todavía no ofrece. Se guarda donde lo lee el motor;
 * con el puente de demostración, solo en memoria. */
#import <Foundation/Foundation.h>
#import "LPPuente.h"

@interface LPAjustesEstadisticas : NSObject
+ (BOOL)activasCon:(id<LPPuente>)puente;
+ (void)poner:(BOOL)activas con:(id<LPPuente>)puente;
@end
