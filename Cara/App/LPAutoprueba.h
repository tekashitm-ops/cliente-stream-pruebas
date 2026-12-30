/* Autopruebas dentro de la app. Arrancando con «-LPAutoprueba» recorren los estados del puente de
 * demostración y escriben Documents/resultado.json, que tools/autoprueba.py compara con lo esperado.
 * La vuelta de simulador las arranca con su línea de tests/simulador/lote.txt.
 * Sin ese argumento no hacen nada. No hay que llamarlas desde ningún sitio. */
#import <Foundation/Foundation.h>

@interface LPAutoprueba : NSObject
@end
