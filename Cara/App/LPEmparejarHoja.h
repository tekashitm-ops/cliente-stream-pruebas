/* Pinta lo que dice LPEmparejarEscena y le pasa los toques y los botones del mando. La usan «Emparejar» y «Añadir por
 * dirección». Aquí ni el PIN ni la dirección se guardan ni se registran: están lo que está la página. */
#import <UIKit/UIKit.h>
#import "LPEmparejarVista.h"
#import "LPMando.h"
#import "LPPuente.h"

@interface LPEmparejarHoja : UIView
/* Cada botón de la vista, con el dedo o con el mando. */
@property (nonatomic, copy) void (^alElegir)(lp_em_accion accion);
/* Lo escrito con el teclado. */
@property (nonatomic, copy) NSString *texto;
/* Sin el PIN ni la dirección a la vista: iOS guarda una foto de la pantalla al pasar al fondo. */
@property (nonatomic) BOOL tapada;
/* El foco está en el teclado. */
@property (nonatomic, readonly) BOOL tecleando;
/* pcs: los de las tarjetas, los mismos con los que se ha hecho la vista. pc, el que se empareja, y pin: nil si no hay. */
- (void)poner:(const lp_em_vista *)vista pcs:(NSArray<LPPCVisto *> *)pcs pc:(NSString *)pc pin:(NSString *)pin;
/* Esos mismos y, si el de la tarjeta con foco se ha ido, también él, en su puesto. */
- (NSArray<LPPCVisto *> *)sinSaltos:(NSArray<LPPCVisto *> *)pcs;
- (void)boton:(LPBoton)boton;
- (void)triangulo;
/* Los del teclado: el botón que hace de tecla, «aceptar» mantenido, y «volver» si hay algo que recoger. */
- (void)atajo:(LPAtajo)atajo;
- (void)mantenido;
- (BOOL)recoger;
/* La clave del PC de la tarjeta elegida; vacía si no es de un PC. */
@property (nonatomic, readonly) NSString *pcElegido;
/* Para la autoprueba: los botones que hay, en el orden de la vista; las tarjetas de los PC, con su nombre. */
@property (nonatomic, readonly) NSArray<NSString *> *botones;
@end
