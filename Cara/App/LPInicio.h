/* La pantalla de inicio: tres pestañas (el PC, los juegos con los de la nube, y buscar) que se cambian con L1/R1 o tocando.
 * El fondo, las pestañas y todo «Conectar» los pinta LPEscenaVista; las otras dos, LPJuegos con su vista encima. */
#import <UIKit/UIKit.h>
#import "LPBiblioteca.h"
#import "LPEscenaVista.h"
#import "LPEspera.h"
#import "LPInicioPagina.h"
#import "LPJuegos.h"
#import "LPMando.h"

typedef NS_ENUM(NSInteger, LPPestana) {
    LPPestanaConectar,
    LPPestanaJuegos,
    LPPestanaBuscar
};

@interface LPInicio : UIViewController <LPMandoDestino>
- (instancetype)initConPuente:(id<LPPuente>)puente biblioteca:(LPBiblioteca *)biblioteca;
@property (nonatomic) LPPestana pestana;
@property (nonatomic, readonly) LPInicioPagina *pagina; /* la de «Conectar» */
@property (nonatomic, readonly) LPJuegos *juegos;       /* la de las otras dos */
- (void)volverAEntrar; /* lo último de «Juegos» si se está en ella; si no, como «Conectar»: lo que siga abierto en el PC */
- (void)emparejarOtro:(BOOL)otro; /* la pantalla de emparejar, encima de la que esté */
/* Desde aquí la escena dice «Conectando…» y es de la pantalla de juego, hasta que Inicio vuelva a verse. */
- (LPEspera *)prestarEscena;
- (LPEspera *)prestarEscenaALaWeb; /* la misma, sin nombrar el PC */
@property (nonatomic, readonly) LPEscenaVista *escena; /* para la autoprueba */
@end
