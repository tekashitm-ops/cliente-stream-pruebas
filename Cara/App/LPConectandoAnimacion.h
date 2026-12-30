/* Lo que se mueve alrededor y dentro del orbe mientras conecta: tres anillos que salen y crecen, el borde del orbe que se
 * enciende y el halo, que sube al empezar. Pieza suelta: LPEscenaVista solo le da las capas y la avisa de cuándo empieza
 * y de cuándo acaba, y no sabe qué dibuja.
 * Qué se pinta y dónde está en cada instante lo dice LPConectandoDibujo, en C. Aquí todo son animaciones de Core
 * Animation (nunca CADisplayLink ni temporizadores): el laboratorio para el reloj de las capas y solo así sale el mismo
 * fotograma cada vez. Fuera de «conectando» no hay ninguna puesta; y al jugar la vista sale de la ventana y iOS quita
 * las que queden. */
#import "lp_lienzo.h"

#import <QuartzCore/QuartzCore.h>

@interface LPConectandoAnimacion : NSObject
/* «detras» está entre el fondo y el orbe; «dentro», recortada por el orbe y encima de sus estrellas. Las dos miden lo
 * que la pantalla o el orbe y vienen vacías; todo en puntos de pantalla. «lienzo»: el de LPEscena, para el fondo
 * con el halo. Se vuelve a llamar si cambia el tamaño. */
- (void)ponerDetras:(CALayer *)detras dentro:(CALayer *)dentro centro:(CGPoint)centro radio:(CGFloat)radio
             lienzo:(const lp_lienzo *)lienzo;
/* «hora» es la de esas capas y puede estar por llegar. Llamarla otra vez empieza de nuevo. */
- (void)empezar:(CFTimeInterval)hora;
/* Con «Reducir movimiento»: sube el halo, sin anillos ni borde. Vale desde el siguiente «empezar». */
@property (nonatomic) BOOL soloHalo;
/* Al llegar la imagen, en «hora», con los anillos en marcha desde «empezo»: acaban los de esa vuelta y no sale ninguno
 * más. El halo se queda. */
- (void)acabar:(CFTimeInterval)hora desde:(CFTimeInterval)empezo;
/* Al salir del juego: solo el halo, con los valores que le den. «dura», en ms. */
- (void)bajarHalo:(NSArray<NSNumber *> *)valores hora:(CFTimeInterval)hora dura:(double)dura;
- (void)parar;
/* Para la autoprueba: cuántas capas de anillo hay puestas, y cuántas de ellas llegan a verse en cada vuelta. */
@property (nonatomic, readonly) NSUInteger puestos;
@property (nonatomic, readonly) NSUInteger enMarcha;
@end
