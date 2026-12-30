#import "LPArranquePanel.h"
#import "LPArranqueEscena.h"
#import "LPPiezas.h"
#import "LPSonido.h"

#import <QuartzCore/QuartzCore.h>

@implementation LPArranquePanel {
    lp_ar_eleccion _foco;
    BOOL _yendose;
    NSUInteger _vez;
    CALayer *_velo, *_panel;
    NSMutableArray<CALayer *> *_grupos; /* por lp_ar_panel_grupo */
    UIButton *_fuera;
    NSMutableArray<UIButton *> *_botones; /* por lp_ar_eleccion */
}

- (instancetype)initWithFrame:(CGRect)marco {
    self = [super initWithFrame:marco];
    self.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
    self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    self.accessibilityViewIsModal = YES;
    _velo = [CALayer layer];
    _velo.backgroundColor = UIColor.blackColor.CGColor;
    _velo.opacity = (float)lp_ar_panel_velo();
    _panel = [CALayer layer];
    [self.layer addSublayer:_velo];
    [self.layer addSublayer:_panel];
    _grupos = [NSMutableArray array];
    for (int i = 0; i < LP_AR_PG_GRUPOS; i++) {
        CALayer *grupo = [CALayer layer];
        [_grupos addObject:grupo];
        [_panel addSublayer:grupo];
    }
    _fuera = [self botonPara:@selector(tocadoFuera)];
    _fuera.isAccessibilityElement = NO; /* con VoiceOver se cierra con su gesto de siempre */
    _botones = [NSMutableArray array];
    for (int i = 0; i < LP_AR_ELECCIONES; i++) {
        [_botones addObject:[self botonPara:@selector(tocado:)]];
    }
    return self;
}

- (UIButton *)botonPara:(SEL)que {
    UIButton *boton = [UIButton buttonWithType:UIButtonTypeCustom];
    [boton addTarget:self action:que forControlEvents:UIControlEventTouchUpInside];
    [self addSubview:boton];
    return boton;
}

- (void)layoutSubviews {
    [super layoutSubviews];
    [self colocar];
}

- (void)safeAreaInsetsDidChange {
    [super safeAreaInsetsDidChange];
    [self setNeedsLayout];
}

- (void)colocar {
    static lp_escena escena; /* grande para la pila; todo esto va en el hilo principal */
    const UIEdgeInsets seguro = self.safeAreaInsets;
    const CGSize medida = self.bounds.size;
    lp_lienzo lienzo;
    if (self.window == nil || !lp_es_lienzo(medida.width, medida.height,
                                            (lp_margenes){ seguro.left, seguro.top, seguro.right, seguro.bottom }, &lienzo)) {
        return;
    }
    const CGFloat puntos = lienzo.escala, escala = MAX(1, self.traitCollection.displayScale);
    lp_ar_panel_componer(&lienzo, puntos, &escena);
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _velo.frame = _panel.frame = _fuera.frame = self.bounds;
    for (CALayer *grupo in _grupos) {
        grupo.frame = self.bounds;
        grupo.sublayers = nil;
    }
    for (size_t i = 0; i < escena.n; i++) {
        [_grupos[escena.piezas[i].grupo] addSublayer:[LPPiezas capa:&escena.piezas[i] puntos:puntos escala:escala]];
    }
    for (size_t i = 0; i < escena.toques_n; i++) {
        const lp_toque *toque = &escena.toques[i];
        _botones[i].frame = CGRectMake(toque->x * puntos, toque->y * puntos, toque->ancho * puntos, toque->alto * puntos);
        _botones[i].accessibilityLabel = @(toque->nombre);
    }
    for (NSUInteger i = 0; i < LP_AR_ELECCIONES; i++) {
        _grupos[LP_AR_PG_FOCO + i].opacity = i == (NSUInteger)_foco;
    }
    [CATransaction commit];
}

- (void)abrir {
    [LPSonido suena:LP_SO_DIALOGO]; /* [APROX] qué suena aquí no se sabe */
    [self colocar];
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_ar_panel_entra(ms).fin; });
    [self mover:dura valor:^lp_ar_panel_mov(double ms) { return lp_ar_panel_entra(ms); } despues:nil];
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, _botones.firstObject);
}

- (void)mover:(double)dura valor:(lp_ar_panel_mov (^)(double ms))valor despues:(void (^)(LPArranquePanel *yo))despues {
    const NSUInteger vez = ++_vez;
    const CFTimeInterval hora = [self.layer convertTime:CACurrentMediaTime() fromLayer:nil];
    const double velo = lp_ar_panel_velo();
    __weak LPArranquePanel *yo = self;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [CATransaction setCompletionBlock:^{
        LPArranquePanel *mio = yo;
        if (mio != nil && mio->_vez == vez && despues != nil) {
            despues(mio);
        }
    }];
    _panel.opacity = (float)valor(dura).panel;
    _velo.opacity = (float)(velo * valor(dura).velo);
    LPAnimar(_panel, @"opacity", dura, hora, ^id(double ms) { return @(valor(ms).panel); });
    LPAnimar(_velo, @"opacity", dura, hora, ^id(double ms) { return @(velo * valor(ms).velo); });
    [CATransaction commit];
}

- (void)enfocar:(lp_ar_eleccion)cual {
    if (cual == _foco) {
        return;
    }
    CALayer *antes = _grupos[LP_AR_PG_FOCO + _foco], *ahora = _grupos[LP_AR_PG_FOCO + cual];
    _foco = cual;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [ahora removeAllAnimations];
    ahora.opacity = 1;
    antes.opacity = 0;
    LPAnimar(antes, @"opacity", lp_ar_panel_apaga_dura(), [antes convertTime:CACurrentMediaTime() fromLayer:nil],
             ^id(double ms) { return @(lp_ar_panel_apaga(ms)); });
    [CATransaction commit];
}

- (void)boton:(LPBoton)boton {
    if (_yendose) {
        return;
    }
    if (boton == LPBotonAceptar) {
        [self irse:YES];
    } else if (boton == LPBotonVolver) {
        [self irse:NO];
    } else if (boton <= LPBotonDerecha) {
        const lp_dir dirs[] = { LP_DIR_ARRIBA, LP_DIR_ABAJO, LP_DIR_IZQUIERDA, LP_DIR_DERECHA };
        const lp_ar_eleccion cual = lp_ar_panel_mover(_foco, dirs[boton]);
        if (cual != _foco) {
            [LPSonido suena:LP_SO_MOVER];
            [self enfocar:cual];
        }
    }
}

- (void)tocado:(UIButton *)boton {
    if (!_yendose) {
        [self enfocar:(lp_ar_eleccion)[_botones indexOfObject:boton]];
        [self irse:YES];
    }
}

/* [APROX] En la fuente se ve cerrarlo sin elegir (B5), pero no con qué: aquí, «volver» o tocar fuera. */
- (void)tocadoFuera {
    [self boton:LPBotonVolver];
}

- (BOOL)accessibilityPerformEscape {
    [self boton:LPBotonVolver];
    return YES;
}

- (void)irse:(BOOL)elegido {
    _yendose = YES;
    [LPSonido suena:elegido ? LP_SO_ACEPTAR : LP_SO_VOLVER];
    const lp_ar_eleccion cual = _foco;
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_ar_panel_sale(ms).fin; });
    [self mover:dura valor:^lp_ar_panel_mov(double ms) { return lp_ar_panel_sale(ms); } despues:^(LPArranquePanel *yo) {
        [yo quitar];
        if (yo->_alIrse != nil) {
            yo->_alIrse(elegido, cual);
        }
    }];
}

- (void)quitar {
    _vez++;
    _yendose = YES;
    [self removeFromSuperview];
}

@end
