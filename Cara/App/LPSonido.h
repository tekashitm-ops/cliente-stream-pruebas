/* Hace sonar la interfaz. Qué toca lo deciden lp_sonido y LPSonidoPasos; si falta un archivo, ese no suena.
 * Todo va en una cola aparte: ni la pantalla ni el juego esperan al sonido. */
#import <Foundation/Foundation.h>
#import "lp_sonido.h"

@interface LPSonido : NSObject
/* Al arrancar, antes de que pueda haber un juego: carga los archivos. */
+ (void)preparar;
/* Desde el hilo principal. */
+ (void)suena:(lp_so_cual)cual;
/* Con un juego o una web delante no se toca nada del audio de la app: es suyo. Fuera, los sonidos se mezclan con la música
 * que hubiera puesta y callan con el interruptor de silencio. */
+ (void)jugando:(BOOL)jugando;
+ (void)callarArranque; /* al apagar; al ponerse un juego delante, solo */
@end
