/* Con el menú abierto, lo que no es el mando tampoco va al PC: ratón, teclado y los sensores de movimiento del mando.
 * El motor los atiende por su cuenta y aquí no se toca: se le guardan sus avisos y se le devuelven al cerrar. Los toques
 * los para la propia capa del menú, que tapa el vídeo. Todo en el hilo principal. ❌ Sin probar con ninguno de verdad. */
#import <UIKit/UIKit.h>

@interface LPMenuEntradas : NSObject
/* pantalla: donde está el vídeo. juego: la vista a la que van las teclas. alPedir: qué tiene que mandar el motor de ese
 * sensor desde ahora; 0 = nada. */
- (instancetype)initConPantalla:(UIView *)pantalla juego:(UIView *)juego
                        alPedir:(void (^)(uint16_t mando, uint8_t sensor, uint16_t hz))alPedir;
- (void)tomar;    /* repetirlo solo hace lo que faltara */
- (void)devolver;
- (void)acabar;   /* antes de que el motor suelte lo suyo: no devuelve nada */
/* El PC pide un sensor. NO: con el menú abierto se apunta, y se le dará al cerrar. */
- (BOOL)pideMando:(uint16_t)mando sensor:(uint8_t)sensor hz:(uint16_t)hz;
@end
