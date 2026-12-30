/* La pestaña «Conectar»: con un solo botón enciende el PC si no contesta y abre la entrada elegida (se elige la
 * primera vez). De ella sale la pantalla de emparejar.
 * Los errores salen siempre con nuestro texto. Qué se ve lo decide LPConectarVista; qué se abre, lp_decision.
 * Es quien recibe los avisos de la biblioteca. */
#import "LPBiblioteca.h"
#import "LPConectarPagina.h"

@interface LPConectar : NSObject <LPBibliotecaAvisos>
/* «inicio» es la pantalla que contiene la página: el juego se empuja desde ella y solo si está delante. */
- (instancetype)initConPuente:(id<LPPuente>)puente
                   biblioteca:(LPBiblioteca *)biblioteca
                       pagina:(LPConectarPagina *)pagina
                       inicio:(UIViewController *)inicio;
- (void)volverAEntrar; /* como pulsar «Conectar»: el juego sigue abierto en el PC y se reanuda */
- (void)emparejarOtro:(BOOL)otro; /* desde los ajustes; con «otro», el de ahora sigue hasta emparejarlo */
@property (nonatomic, readonly) BOOL aMedias; /* hay algo que dejar: una conexión, o un fallo por leer */
- (void)dejar; /* abandona lo que esté a medias; también es el «volver» del mando */
/* Para las capturas: «-LPPulsar N» al arrancar pulsa el botón N (desde 0) de la página. */
+ (void)pulsarSiSePideEn:(LPInicioPagina *)pagina;
@end
