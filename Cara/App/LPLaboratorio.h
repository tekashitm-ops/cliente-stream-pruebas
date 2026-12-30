/* Laboratorio: para el reloj de las animaciones, lo pone en un fotograma exacto y captura lo que se ve.
 * Argumentos de la app (van en su línea de tests/simulador/lote.txt):
 *   -LPLaboratorio muestra    una pantalla propia con movimiento conocido, para comprobar el propio laboratorio
 *   -LPLaboratorio pantalla   la pantalla que haya abierta; exige también -LPDemo, para no capturar datos de verdad
 *   -LPFotogramas 0,15,30     fotogramas de 1/60 s contados desde que se para el reloj (sin esto, solo el 0)
 * Escribe Documents/resultado.json con las capturas dentro y se queda parado en el último fotograma, para que la
 * captura del simulador sea del mismo estado. Lo lee tools/fidelidad/laboratorio.py.
 * Sin ese argumento no hace nada. No hay que llamarlo desde ningún sitio. */
#import <UIKit/UIKit.h>

/* Aviso: el reloj acaba de pararse. Quien tenga animaciones las empieza ahora desde el principio, con la hora parada,
 * para que el fotograma 0 sea siempre el mismo. */
extern NSString * const LPLaboratorioRelojParado;
/* Aviso: ese fotograma (NSNumber, en object) ya está capturado. Lo que se cambie ahora empieza a su hora. */
extern NSString * const LPLaboratorioCapturado;

@interface LPLaboratorio : NSObject
/* Para las animaciones de la capa y de todo lo que cuelga de ella donde estén. Solo alcanza a Core Animation:
 * lo que se mueva con un CADisplayLink o un temporizador sigue andando. */
+ (void)pararReloj:(CALayer *)capa;
/* Con el reloj parado, lo lleva a «segundos» contados desde que se paró. */
+ (void)ponerReloj:(CALayer *)capa en:(CFTimeInterval)segundos;
@end
