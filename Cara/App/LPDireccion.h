/* Añadir el PC por su dirección, para cuando la búsqueda no lo encuentra.
 * La dirección solo se le pasa al puente: aquí ni se guarda ni se registra, el teclado es nuestro y no la aprende, y se
 * tapa al pasar la app al fondo. Se ve como «Enter Password» de la fuente (LPEmparejarEscena). */
#import <UIKit/UIKit.h>
#import "LPMando.h"
#import "LPPuente.h"

@interface LPDireccion : UIViewController <LPMandoDestino>
- (instancetype)initConPuente:(id<LPPuente>)puente;
@property (nonatomic, readonly) BOOL anadida; /* ha contestado, y es el que se usa */
/* Lo escrito y lo que se ve, para la autoprueba. */
@property (nonatomic, copy) NSString *texto;
@property (nonatomic, readonly) NSString *mensaje;
@property (nonatomic, readonly) NSArray<NSString *> *botones;
@end
