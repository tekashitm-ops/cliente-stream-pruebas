#import "LPConectarPagina.h"
#import "LPSonido.h"

@implementation LPConectarPagina {
    lp_cn_vista _vista;
    lp_cn_fase _fase;
}

- (void)ponerVista:(lp_cn_vista)vista fase:(lp_cn_fase)fase {
    _vista = vista;
    _fase = fase;
    self.lista.hidden = YES;
    [self avisar];
}

- (void)avisar {
    if (_alCambiar != nil) {
        _alCambiar();
    }
}

- (void)ponerEn:(lp_es_datos *)datos {
    datos->vista = _vista;
    datos->fase = _fase;
    datos->foco = self.foco;
}

/* Los toques son de la escena, que está debajo. */
- (BOOL)pointInside:(CGPoint)punto withEvent:(UIEvent *)evento {
    return NO;
}

- (void)enfocar:(NSUInteger)indice {
    [super enfocar:indice];
    [self avisar];
}

- (void)mover:(lp_dir)direccion {
    if (lp_es_modo_de(0, _fase) == LP_ES_EN_CURSO) {
        return;
    }
    [super mover:direccion];
}

/* «Cancelar» no enseña foco: se cancela con «volver» o tocándolo. Así, pulsar dos veces «Conectar» no lo corta. */
- (void)aceptar {
    if (lp_es_modo_de(0, _fase) == LP_ES_EN_CURSO) {
        return;
    }
    [LPSonido suena:self.foco < self.cuantos ? LP_SO_ACEPTAR : LP_SO_NADA];
    [super aceptar];
}

/* El toque en la escena: acepta ese botón, sea cual sea. */
- (void)tocarBoton:(NSUInteger)indice {
    [LPSonido suena:lp_cn_en_curso(_fase) ? LP_SO_VOLVER : LP_SO_ACEPTAR]; /* en curso solo hay «Cancelar» */
    [self enfocar:indice];
    [super aceptar];
}

@end
