/* El panel «Apagar» y «Reiniciar», encima de cualquier pantalla nuestra: en la fuente lo saca el botón de encendido, y aquí el
 * «Apagar» del final de los ajustes. Nace con el foco en «Apagar». Qué hay y cómo se mueve lo dicen LPArranqueEscena y
 * lp_arranque; qué pasa al elegir, la raíz. */
#import <UIKit/UIKit.h>
#import "LPMando.h"
#import "lp_arranque.h"

@interface LPArranquePanel : UIView
@property (nonatomic, copy) void (^alIrse)(BOOL elegido, lp_ar_eleccion cual); /* ya se ha quitado solo */
- (void)abrir; /* ya puesto en su sitio */
- (void)boton:(LPBoton)boton;
- (void)quitar; /* ya, esté como esté. No avisa */
@end
