/* Escribir la web donde están los juegos de nube, con la página de añadir el PC por dirección. Al acabar, la abre. También,
 * con la misma página, el correo o la contraseña de su cuenta: al acabar van al llavero (LPNubeCuenta). */
#import <UIKit/UIKit.h>
#import "LPMando.h"
#import "LPNube.h"

@interface LPWebDireccion : UIViewController <LPMandoDestino>
- (instancetype)initConNube:(LPNube *)nube;
/* Con lo que se ha pegado y no vale delante, y por qué. */
- (instancetype)initConNube:(LPNube *)nube pegado:(lp_wb_pegado)que;
- (instancetype)initParaClave:(BOOL)clave;
/* Pega lo copiado. Guardado un juego, dice cuál; si es otra web, la abre y le dice que no es de un juego; lo demás lo
 * devuelve sin hacer nada. */
+ (lp_wb_pegado)pegarEn:(LPNube *)nube navegacion:(UINavigationController *)navegacion numero:(uint32_t *)numero;
@end
