/* De pieza a capa: lo que comparten las vistas que pintan una escena (LPEscenaVista, LPJuegosVista y LPMenuVista).
 * «puntos»: puntos de pantalla por cada uno del lienzo; «escala»: píxeles por punto de pantalla. */
#import <UIKit/UIKit.h>
#import "LPEscena.h"

UIColor *LPColor(uint32_t color, CGFloat alfa);

/* Mueve «campo» durante «dura» milisegundos desde «hora» (la de esa capa), con un valor por fotograma. Al acabar se quita
 * sola y queda lo que diga la capa: hay que dejarla antes en el valor final. */
void LPAnimar(CALayer *capa, NSString *campo, double dura, CFTimeInterval hora, id (^valor)(double ms));
/* Lo que tarda en no moverse nada. */
double LPCuantoDura(BOOL (^fin)(double ms));

/* Una vista se apaga donde está, pasada la «espera» (ms), y se quita. Ya no recibe toques. */
void LPApagar(UIView *vista, double espera, void (^alAcabar)(void));
/* Cambia de pantalla fundiendo, sin deslizar: lo que se veía se queda encima y se apaga, y mientras no se toca nada.
 * «encima»: lo que sigue delante de todo, o nil. */
void LPFundir(UINavigationController *navegacion, double espera, UIView *encima, void (^cambiar)(void));

/* De una pantalla a otra, como en la fuente (lp_pantalla_cambia) y nunca deslizando: la que se veía se queda encima, se
 * encoge y se apaga, y después crece la nueva. «cambiar» pone la nueva sin animar. Mientras, no se toca nada. Se llama a
 * «alAcabar» siempre, también si no hay nada que ver (sin ventana). */
extern NSString * const LPCapaDetras; /* nombre de las capas que no se mueven al pasar de pantalla: fondo y orbe */
void LPPasar(UINavigationController *navegacion, void (^cambiar)(void), void (^alAcabar)(void));

/* Los ajustes, jugando: todo lo que hay debajo de «vista», ya puesta, se apaga sin moverse, y después crece ella. No recibe
 * toques: se le devuelven al acabar. Devuelve lo negro, que se queda debajo hasta que se quite. */
UIView *LPOscurecerY(UIView *vista, void (^alAcabar)(void));

@interface LPPiezas : NSObject
/* La capa ya colocada, pintada y con su opacidad. A LP_PZ_CARATULA y LP_PZ_ARTE les falta la imagen: la pone quien la tiene. */
+ (CALayer *)capa:(const lp_pieza *)pieza puntos:(CGFloat)puntos escala:(CGFloat)escala;
/* Deja en «caja» las capas de «piezas». Si ahí están las de «antes», solo se pintan las que han cambiado: al arrastrar el brillo,
 * la barra y no la página. Con «antes» NULL, todas. */
+ (void)poner:(const lp_pieza *)piezas cuantas:(size_t)n en:(CALayer *)caja antes:(const lp_pieza *)antes cuantas:(size_t)habia
       puntos:(CGFloat)puntos escala:(CGFloat)escala;
/* La ayuda «L1 / R1» se va o vuelve, desde donde esté. */
+ (void)ayuda:(CALayer *)capa ver:(BOOL)ver animada:(BOOL)animada;
/* Para la autoprueba: si la capa está donde dice la pieza. */
+ (BOOL)capa:(CALayer *)capa enSuSitio:(const lp_pieza *)pieza puntos:(CGFloat)puntos;
@end
