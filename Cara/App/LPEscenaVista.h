/* Pinta la pantalla de inicio: fondo, orbe con sus estrellas y las piezas que dicta LPEscena.
 * Llena toda la pantalla. No decide nada: ni sitios, ni colores, ni a dónde salta el foco. */
#import <UIKit/UIKit.h>
#import "LPEscena.h"
#import "LPEspera.h"

@interface LPEscenaVista : UIView <LPEsperaOrbe>
@property (nonatomic, copy) void (^alTocar)(lp_toque_que que, NSUInteger indice);
@property (nonatomic, copy) UIImage *(^caratula)(uint32_t numero); /* la del juego que se abre */
/* Los anchos de los textos los mide ella. Repetirlo con lo mismo no repinta nada. */
- (void)pintar:(const lp_es_datos *)datos;
/* Lo de «Conectar», para que la siguiente pestaña lo deje irse: queda fuera y ya no es de aquí. nil si no se ve. */
- (CALayer *)soltarCuerpo;
@property (nonatomic, readonly) CALayer *cuerpo;  /* donde se pinta, para que entre */
@property (nonatomic, readonly) CGFloat puntos;   /* de pantalla por cada uno del lienzo */
- (void)verAyuda:(BOOL)ver animada:(BOOL)animada; /* la de L1 y R1 */
/* Ya en Inicio, después de cerrarse el círculo: las letras no están de golpe. «otras»: lo que hay fuera de ella. */
- (void)volverDelJuego:(NSArray<CALayer *> *)otras;
/* Al encenderse: cada grupo con la luz que diga «luz», y al acabar, como siempre. «yaVan»: ms que se dan por pasados. Si se
 * repinta a medias (la hora, el PC), sigue por donde iba. Con nil se deja: todo a la vista. */
- (void)llegar:(double (^)(lp_es_grupo grupo, double ms))luz dura:(double)dura yaVan:(double)yaVan;
/* Para la autoprueba: si ha llegado a pintarse (si no, lo demás sale vacío y sin fallos), cuántas capas no están donde
 * dice la escena, los sitios que se tocan y los anillos (LPConectandoAnimacion). */
@property (nonatomic, readonly) BOOL pintada;
@property (nonatomic, readonly) NSUInteger descolocadas;
@property (nonatomic, readonly) NSArray<NSString *> *toques;
@property (nonatomic, readonly) NSUInteger anillos;
@property (nonatomic, readonly) NSUInteger anillosEnMarcha;
@property (nonatomic, readonly) NSUInteger consejosEnMarcha; /* cuántos se turnan */
@end
