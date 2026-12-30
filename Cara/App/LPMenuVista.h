/* Pinta el menú rápido y sus paneles encima del vídeo, y los mueve. Qué hay y dónde lo dice LPMenuEscena; cómo se mueve,
 * lp_movimiento. Solo Core Animation: con el menú quieto solo corre, cada
 * varios segundos, la luz que cruza la tarjeta con foco; cerrado no está en pantalla. */
#import <UIKit/UIKit.h>
#import "LPMenuPasos.h"
#import "lp_foco.h"

@interface LPMenuVista : UIView
- (instancetype)initConAlElegir:(void (^)(lp_mn_suceso suceso))alElegir;
@property (nonatomic, copy) NSString *pc, *juego; /* nil = no se saben */
@property (nonatomic, strong) UIImage *caratula;  /* nil = un hueco con un dibujo */
@property (nonatomic, readonly) BOOL abierta;     /* puesta o entrando; NO si se está yendo */
/* Si no estaba abierta, entra; si se estaba yendo, da la vuelta desde donde esté. */
- (void)poner:(const lp_mn_vista *)vista;
/* Se va; «alAcabar» no llega si antes se vuelve a abrir o se quita. */
- (void)irse:(void (^)(void))alAcabar;
- (void)quitar; /* sin moverse */
- (void)mover:(lp_dir)direccion; /* si no hay más, la tarjeta lo dice con su luz */
- (void)aceptar;
- (BOOL)enElPanel:(CGPoint)punto;
@end
