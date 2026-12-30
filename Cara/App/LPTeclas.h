/* Lo del teclado que necesita a iOS, para «Buscar» y para las direcciones: los recuadros que se encienden y se apagan, la
 * tecla mantenida con el dedo y las palabras que se sugieren. Qué hace cada tecla lo dice LPTeclado. */
#import <UIKit/UIKit.h>
#import "LPTeclado.h"

@interface LPTeclas : NSObject
@property (nonatomic) CALayer *encima; /* la capa donde salen los recuadros; delante de las teclas */
/* El recuadro del botón con ese «tag», o falso si no es de una tecla. */
@property (nonatomic, copy) BOOL (^recuadro)(NSInteger tag, lp_pieza *pieza);
/* Lleva un rato debajo del dedo. Verdadero si ha hecho algo: entonces, al soltarla no escribe. */
@property (nonatomic, copy) BOOL (^alMantener)(NSInteger tag);
@property (nonatomic, readonly) BOOL yaHecha; /* al soltar: era la de antes */
@property (nonatomic) CGFloat puntos, escala; /* los de LPPiezas */

/* Una vez por botón. */
- (void)vigilar:(UIButton *)boton;
/* El foco se ha ido de ahí: su recuadro se apaga en su sitio. */
- (void)apagar:(const lp_pieza *)recuadro;
/* Fuera todos: se va el teclado. */
- (void)quitar;

/* El teclado entero sube o baja (lp_teclado_entra y lp_teclado_sale). Sus capas son las de las piezas «desde» a
 * «desde + n» de la escena, repartidas en «grupos» como lp_pieza.grupo y en el orden de las piezas. */
+ (NSArray<CALayer *> *)capas:(NSArray<CALayer *> *)grupos piezas:(const lp_pieza *)piezas desde:(size_t)desde n:(size_t)n;
/* «espera»: ms sin verse antes de empezar. Devuelve lo que tarda en estar quieto, con la espera, en ms. */
+ (double)subir:(NSArray<CALayer *> *)capas puntos:(CGFloat)puntos espera:(double)espera;
/* Las capas se quitan de su sitio y se van desde «encima», que queda vacía y se quita sola. */
+ (void)bajar:(NSArray<CALayer *> *)capas en:(CALayer *)encima puntos:(CGFloat)puntos;

/* Las palabras que propone iOS para lo escrito. Todo se hace dentro del iPhone; ni se guarda ni aprende. */
+ (NSArray<NSString *> *)sugerencias:(NSString *)palabra;
@end
