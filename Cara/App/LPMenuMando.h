/* El mando mientras se juega: el botón central abre el menú y, con él abierto, lo demás deja de ir al PC.
 *
 * El motor usa el aviso del mando entero (valueChangedHandler); el del botón central es un hueco aparte
 * (pressedChangedHandler), así que no se pisan. El de captura vale también como el central, porque no se sabe qué elemento
 * es el naranja de un Backbone [APROX]; ese además le llega al PC (quitárselo es del motor). Que el central no llegue al juego
 * lo hace el motor (ControllerSupport.m), y que no se lo quede iOS, LPBotonesSistema. ❌ Sin comprobar que iOS se lo deje a la
 * app con su mando.
 * Todo en el hilo principal. */
#import "LPMando.h"

@interface LPMenuMando : NSObject
/* alCombinar: Start, Select, L1 y R1 juntos, en cualquier orden. El motor también lo mira, pero sin botón
 * central se le escapa según cuál se pulse antes. */
- (instancetype)initConDestino:(id<LPMandoDestino>)destino
               alPulsarCentral:(void (^)(void))alPulsar
                    alCombinar:(void (^)(void))alCombinar;
/* «≡» solo, al soltarlo, mientras no está tomado: es para quien no lee entonces el mando (una web). Tomado, llega a «destino». */
@property (nonatomic, copy) void (^alMenu)(void);
- (void)tomar;    /* lo que se pulse va a «destino»; repetirlo no hace nada */
- (void)devolver; /* vuelve al juego en cuanto no haya nada pulsado, para que no le llegue el «aceptar» */
- (void)acabar;   /* antes de que el motor suelte los mandos */
@end
