/* Pinta «Juegos» y «Buscar» encima de LPEscenaVista: las piezas que dicta LPJuegosEscena, con las carátulas y los botones
 * que se tocan. Es transparente y deja pasar los toques que no son suyos, salvo con una ventana puesta.
 * No decide nada: ni sitios, ni colores, ni a dónde salta el foco. */
#import <UIKit/UIKit.h>
#import "LPJuegosEscena.h"

@interface LPJuegosVista : UIView
@property (nonatomic, copy) void (^alTocar)(lp_je_sitio sitio);
/* Una tecla o una carátula mantenida con el dedo; verdadero si ha hecho algo. */
@property (nonatomic, copy) BOOL (^alMantener)(lp_je_sitio sitio);
@property (nonatomic, copy) UIImage *(^caratula)(uint32_t numero); /* nil = aún no */
/* Se ha puesto un hueco a la espera de esa imagen. Quien la pida contesta después, no desde aquí. */
@property (nonatomic, copy) void (^alHueco)(uint32_t numero);
- (void)soltarImagenes; /* mientras no se ve; lo siguiente que se pinte las pide otra vez */
/* Donde vive el catálogo de los datos: mientras se pinte, que no se vaya. */
@property (nonatomic) NSData *catalogo;
/* Los anchos de los textos los mide ella. Repetirlo con lo mismo no repinta nada. Si el foco ha cambiado, rueda hasta él. */
- (void)pintar:(const lp_je_datos *)datos;
- (void)olvidar; /* han cambiado las imágenes: la próxima vez se pinta todo */
/* Lo pintado de esta página, para que la siguiente pestaña lo deje irse: queda fuera y ya no es de aquí. nil si no hay. */
- (CALayer *)soltarPagina;
/* Se esconde apagándose: lo que queda debajo es el orbe, con un juego abriéndose. Lo que se toca ya es eso. */
- (void)irse;
@property (nonatomic, readonly) CALayer *pagina; /* donde se pinta, para que entre */
- (void)verAyuda:(BOOL)ver animada:(BOOL)animada;
- (void)mover:(lp_dir)direccion en:(lp_je_datos *)datos; /* solo cambia el foco; después hay que pintar */
/* Para la autoprueba, como en LPEscenaVista. */
@property (nonatomic, readonly) BOOL pintada;
@property (nonatomic, readonly) NSUInteger descolocadas;
@property (nonatomic, readonly) NSArray<NSString *> *toques;
@end
