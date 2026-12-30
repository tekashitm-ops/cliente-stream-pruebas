/* La página de «Conectar». Solo guarda qué hay y dónde está el foco: lo pinta LPEscenaVista, que ocupa toda la pantalla. */
#import "LPInicioPagina.h"
#import "LPEscena.h"

@interface LPConectarPagina : LPInicioPagina
@property (nonatomic, copy) void (^alCambiar)(void);
/* Después de poner los títulos, que son los de «vista». */
- (void)ponerVista:(lp_cn_vista)vista fase:(lp_cn_fase)fase;
- (void)tocarBoton:(NSUInteger)indice;
/* Lo suyo de los datos: vista, fase y foco. */
- (void)ponerEn:(lp_es_datos *)datos;
@end
