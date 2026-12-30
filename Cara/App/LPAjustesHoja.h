/* Una página de los ajustes ya pintada: su cabecera, lo suyo y el anillo del foco. Al pasar de una a otra hay dos a la
 * vez. Pinta y coloca; los movimientos los pone LPAjustesVista. */
#import <UIKit/UIKit.h>
#import "LPAjustesEscena.h"
#import "LPLicencias.h"

@interface LPAjustesHoja : UIView
- (instancetype)initConPagina:(lp_aj_pagina)pagina;
/* Pinta lo que haya cambiado. El foco y lo que sube la lista se ponen aparte. */
- (void)poner:(const lp_ae_escena *)escena lienzo:(const lp_lienzo *)lienzo medida:(CGSize)medida escala:(CGFloat)escala;
- (void)ponerFoco:(const lp_pieza *)anillo; /* NULL = sin él */
/* Después de «poner:»: la marca de «antes» se apaga y la de ahora crece y se dibuja. El anillo aguanta hasta que la
 * página se va. */
- (void)animarMarcaDesde:(const lp_ae_escena *)antes hora:(CFTimeInterval)hora;
- (void)subir:(double)sube;                 /* en puntos del lienzo; también encoge la cabecera */
@property (nonatomic, readonly) double sube;
@property (nonatomic, readonly) double tope;

@property (nonatomic, readonly) CALayer *lista;             /* lo que sube */
@property (nonatomic, readonly) CALayer *anillo, *rollo;    /* el foco y la barra de desplazamiento */
@property (nonatomic, readonly) CAGradientLayer *destello;
@property (nonatomic, readonly) CALayer *circulo, *titulo, *banda;
@property (nonatomic, readonly) LPLicencias *licencias;     /* nil en las demás */
/* Cómo queda la cabecera con la lista subida «sube», para animarla con ella. */
- (CATransform3D)tituloCon:(double)sube;
- (double)circuloCon:(double)sube;
- (double)bandaCon:(double)sube;
@end
