/* Para las capturas del simulador, con el puente de demostración: recorre las pantallas de emparejar en un solo estado. */
#import <UIKit/UIKit.h>
#import "LPPuente.h"

@interface LPEmparejarMuestra : NSObject
/* «-LPEmparejar 1», con «-LPDemoSinPC 1» y el laboratorio: buscando, y al capturar cada fotograma de LPPasosDeMuestra,
 * la siguiente (los PC que hay, el PIN de uno, un PIN rechazado, los PC y la dirección). */
+ (void)abrirSiSePideEn:(UINavigationController *)navegacion puente:(id<LPPuente>)puente;
@end
