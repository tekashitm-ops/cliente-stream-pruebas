/* Textos sujetos por su tinta (lo que se ve) y no por su caja, que es como están medidos.
 * La letra va dentro de la app; si faltara, se usa la del sistema. */
#import <UIKit/UIKit.h>
#import "LPEscena.h"

@interface LPTexto : NSObject
/* La letra con ese alto de mayúsculas, para lo que no va en una capa (las licencias y lo que aún es del sistema). */
+ (UIFont *)fuente:(lp_es_letra)letra mayuscula:(CGFloat)mayuscula;
/* Ancho de la tinta, en las unidades de «mayuscula» (el alto de las mayúsculas). */
+ (CGFloat)ancho:(NSString *)texto mayuscula:(CGFloat)mayuscula letra:(lp_es_letra)letra;
/* La capa ya colocada y pintada. «puntos»: puntos de pantalla por cada uno del lienzo; «escala»: píxeles por punto. */
+ (CALayer *)capa:(const lp_pieza *)pieza puntos:(CGFloat)puntos escala:(CGFloat)escala;
@end
