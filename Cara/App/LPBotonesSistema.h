/* Los botones del mando son de la app, y no de iOS, desde que se abre hasta que se cierra: si no, el naranja, «≡», «…» y el de
 * captura abren lo del sistema («no hay ninguna app…») y aquí no llega nada (usuario, 29/12, con un Backbone).
 * El motor también lo pide al empezar a jugar, pero al soltar el mando se los devuelve a iOS: quien vuelva de un juego llama
 * a «quitar» otra vez. Vale para todas las pantallas, también la web y el tutorial: ninguna los devuelve. Hilo principal. */
#import <Foundation/Foundation.h>

@interface LPBotonesSistema : NSObject
/* Al crear la raíz: los de ahora, y cada vez que se conecta un mando o se vuelve a la app. Repetirlo no hace nada. */
+ (void)empezar;
+ (void)quitar; /* a todos los mandos conectados */
@end
