/* Pinta el aviso que dicta LPAvisoEscena y lo mueve como los diálogos de los ajustes: se oscurece lo de detrás y sube la
 * franja. Lo lleva LPMenu, que está encima del juego o de la web. */
#import <UIKit/UIKit.h>
#import "LPMenuPasos.h"
#import "lp_foco.h"

@interface LPAviso : UIView
- (instancetype)initConAlElegir:(void (^)(lp_mn_suceso suceso))alElegir;
/* Con qué se oscurece lo de detrás, si no es todo: el orbe tiene el suyo, que deja fuera la barra de estado. nil = todo. */
@property (nonatomic, strong) CALayer *velo;
/* Si ya estaba, solo cambia lo que dice. */
- (void)poner:(const lp_mn_vista *)vista;
@property (nonatomic, readonly) BOOL abierto; /* puesto o entrando; NO si se está yendo */
@property (nonatomic, readonly) BOOL seVe;    /* ya se puede contestar: antes, un botón iba para lo que había */
- (void)irse:(void (^)(void))alAcabar;        /* «alAcabar» no llega si antes se pone otro o se quita */
- (void)quitar;                               /* sin moverse */
- (void)mover:(lp_dir)direccion;
- (void)aceptar;
@end
