/* Reparte los avisos de la biblioteca, que solo admite a uno, entre las pantallas de las pestañas. */
#import "LPBiblioteca.h"

/* Lo mismo que «estadoCambiado», para quien no es una pestaña (los ajustes). */
extern NSNotificationName const LPEstadoCambiado;

@interface LPReparto : NSObject <LPBibliotecaAvisos>
- (instancetype)initConPantallas:(NSArray<id<LPBibliotecaAvisos>> *)pantallas;
/* La de la pestaña puesta. El final de una partida es solo suyo: desde ella se lanzó, porque
 * mientras se juega no se puede cambiar de pestaña. Lo demás les llega a todas. */
@property (nonatomic, weak) id<LPBibliotecaAvisos> delante;
@end
