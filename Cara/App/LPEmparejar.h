/* Emparejar el iPhone con el PC sin salir de la app: lo busca si no está a la vista, deja añadirlo por
 * dirección y pide el PIN. Empieza al aparecer y salir de ella cancela. El PIN solo está en la pantalla: ni se guarda ni
 * se registra, y se tapa al pasar la app al fondo. Se ve como la primera configuración de la fuente (LPEmparejarEscena). */
#import <UIKit/UIKit.h>
#import "LPMando.h"
#import "LPPuente.h"

@interface LPEmparejar : UIViewController <LPMandoDestino>
- (instancetype)initConPuente:(id<LPPuente>)puente;
/* Los avisos del puente, que se los pasa «Conectar». */
- (void)pinParaEscribir:(NSString *)pin;
- (void)emparejado;
- (void)emparejarFallo:(LPClave)error;
- (void)mirar; /* el PC puede haber cambiado */
/* Para la autoprueba: segundos buscando antes de decir que no aparece ningún PC. */
+ (void)buscarDurante:(NSTimeInterval)segundos;
/* Lo que se ve, para la autoprueba (solo con el puente de demostración). */
@property (nonatomic, readonly) NSString *mensaje;
@property (nonatomic, readonly) NSString *pin; /* nil si no hay ninguno a la vista */
@property (nonatomic, readonly) NSArray<NSString *> *botones;
@end
