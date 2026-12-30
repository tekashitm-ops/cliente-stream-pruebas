/* El texto de las licencias y dónde se lee: una columna que se desplaza, dentro de una página de los ajustes.
 * Son las únicas letras de la app que nombran a otros. */
#import <UIKit/UIKit.h>
#import "LPAjustesEscena.h"

@interface LPLicencias : UITextView
+ (NSString *)texto;
/* «banda»: por encima no se ve, en puntos del lienzo; «puntos»: de pantalla por cada uno del lienzo. */
- (void)colocarEn:(const lp_ae_parrafo *)parrafo banda:(double)banda medida:(CGSize)medida puntos:(CGFloat)puntos;
/* Lo que se ha bajado y lo que se puede bajar, en puntos de pantalla. */
@property (nonatomic, readonly) CGFloat sube;
@property (nonatomic, readonly) CGFloat tope;
/* Baja (o sube, en negativo) esa parte de la pantalla o esos puntos. */
- (void)moverPuntos:(CGFloat)puntos;
- (void)moverPagina:(NSInteger)cuantas;
@end
