/* La pantalla de juego original con nuestra tapa, nuestro menú y nuestros avisos (docs/diseno/puente.md, 5).
 * De ella hereda LPJuego, la que crea el puente. No toca cómo se recibe ni se dibuja el vídeo. */
#import "StreamFrameViewController.h"
#import "LPEspera.h"
#import "LPPuente.h"
#import "lp_textos.h"

@interface LPMenuPantalla : StreamFrameViewController <LPEsperaPantalla>
@property (nonatomic, readonly) LPClave motivo; /* el fallo que se ha quedado sin leer, o LP_T_NINGUNO */
/* Lo que el menú enseña y la configuración del vídeo no trae. Antes de cargar la vista; nil = no se sabe. */
@property (nonatomic, copy) NSString *pc;
@property (nonatomic, copy) NSString *caratula; /* la ruta del archivo */
@property (nonatomic, weak) id<LPPuente> puente; /* donde se lee y se guarda la calidad */
@end
