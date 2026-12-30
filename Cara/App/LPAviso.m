#import "LPAviso.h"
#import "LPAvisoEscena.h"
#import "LPPiezas.h"
#import "LPSonido.h"
#import "LPTexto.h"
#import "lp_movimiento.h"

#import <QuartzCore/QuartzCore.h>

static NSString * const LPAvisoAbajo = @"transform.translation.y";

@implementation LPAviso {
    void (^_alElegir)(lp_mn_suceso);
    lp_mn_vista _vista;
    size_t _foco;
    BOOL _porEntrar; /* puesto, pero aún sin moverse: falta la ventana */
    CFTimeInterval _seToca; /* hasta esta hora no se ve lo que hay que tocar */
    NSUInteger _turno;
    CGFloat _recorrido; /* lo que sube la franja */
    CALayer *_suVelo, *_franja, *_piezas, *_anillo;
    NSMutableArray<UIButton *> *_botones; /* por el orden de los de la vista */
}

- (instancetype)initConAlElegir:(void (^)(lp_mn_suceso))alElegir {
    self = [super initWithFrame:CGRectZero];
    _alElegir = [alElegir copy];
    self.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
    self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    self.accessibilityViewIsModal = YES;
    _suVelo = [CALayer layer];
    _suVelo.backgroundColor = UIColor.blackColor.CGColor;
    _suVelo.opacity = 0;
    _franja = [CALayer layer];
    _piezas = [CALayer layer];
    _anillo = [CALayer layer];
    [self.layer addSublayer:_suVelo];
    [self.layer addSublayer:_franja];
    [_franja addSublayer:_piezas];
    [_franja addSublayer:_anillo];
    _botones = [NSMutableArray array];
    for (NSUInteger i = 0; i < LP_AV_BOTONES; i++) {
        UIButton *boton = [UIButton buttonWithType:UIButtonTypeCustom];
        [boton addTarget:self action:@selector(tocado:) forControlEvents:UIControlEventTouchUpInside];
        [self addSubview:boton];
        [_botones addObject:boton];
    }
    return self;
}

static double LPMedir(void *quien, const char *texto, double mayuscula, lp_es_letra letra) {
    return [LPTexto ancho:@(texto) ?: @"" mayuscula:mayuscula letra:letra];
}

- (CFTimeInterval)hora {
    return [self.layer convertTime:CACurrentMediaTime() fromLayer:nil];
}

- (CALayer *)oscuro {
    return _velo ?: _suVelo;
}

#pragma mark - Lo que se le pide

- (void)poner:(const lp_mn_vista *)vista {
    if (!_abierto) {
        _turno++; /* si se estaba yendo, ya no */
        _porEntrar = YES;
    }
    if (!_abierto || vista->vez != _vista.vez) {
        _foco = vista->foco;
    }
    _vista = *vista;
    _abierto = YES;
    [self setNeedsLayout];
    if (self.window != nil) {
        [self layoutIfNeeded]; /* el movimiento empieza ya */
    }
}

- (BOOL)seVe {
    return _abierto && !_porEntrar && [self hora] >= _seToca;
}

- (void)mover:(lp_dir)direccion {
    const size_t nuevo = lp_av_mover(_foco, _vista.n, direccion);
    if (!self.seVe || nuevo == _foco) {
        return;
    }
    _foco = nuevo;
    [LPSonido suena:LP_SO_MOVER];
    [self colocar];
}

- (void)aceptar {
    if (self.seVe && _foco < _vista.n) {
        _alElegir(_vista.botones[_foco].suceso);
    }
}

- (void)tocado:(UIButton *)boton {
    const NSUInteger cual = [_botones indexOfObject:boton];
    if (self.seVe && cual < _vista.n) {
        _foco = cual;
        [self colocar];
        [self aceptar];
    }
}

- (void)irse:(void (^)(void))alAcabar {
    const NSUInteger turno = ++_turno;
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_dialogo_sale(ms).fin; });
    _abierto = NO;
    __weak LPAviso *yo = self;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [CATransaction setCompletionBlock:^{
        LPAviso *mio = yo;
        if (mio != nil && mio->_turno == turno) {
            [mio quitar];
            alAcabar();
        }
    }];
    [self mover:dura valor:lp_dialogo_sale];
    self.oscuro.opacity = 0;
    [_franja setValue:@(_recorrido) forKeyPath:LPAvisoAbajo];
    [CATransaction commit];
}

- (void)quitar {
    _turno++;
    _abierto = _porEntrar = NO;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [self.oscuro removeAnimationForKey:@"opacity"];
    self.oscuro.opacity = 0;
    [_franja removeAllAnimations];
    [CATransaction commit];
    [self removeFromSuperview];
}

#pragma mark - Cuándo se pinta

- (void)layoutSubviews {
    [super layoutSubviews];
    if (!_abierto || self.window == nil || ![self colocar]) {
        return;
    }
    if (_porEntrar) {
        _porEntrar = NO;
        [self entrar];
    }
}

- (void)safeAreaInsetsDidChange {
    [super safeAreaInsetsDidChange];
    [self setNeedsLayout];
}

- (void)didMoveToWindow {
    [super didMoveToWindow];
    [self setNeedsLayout];
}

/* Todo en su sitio, ya arriba. NO si la pantalla aún no tiene medida. */
- (BOOL)colocar {
    static lp_av_escena escena; /* grande para la pila; todo esto va en el hilo principal */
    const UIEdgeInsets seguro = self.safeAreaInsets;
    const CGSize medida = self.bounds.size;
    lp_lienzo lienzo;
    if (!lp_es_lienzo(medida.width, medida.height, (lp_margenes){ seguro.left, seguro.top, seguro.right, seguro.bottom },
                      &lienzo)) {
        return NO;
    }
    const CGFloat puntos = lienzo.escala, escala = MAX(1, self.traitCollection.displayScale);
    lp_av_componer(&_vista, _foco, &lienzo, puntos, LPMedir, NULL, &escena);
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _suVelo.frame = self.bounds;
    self.oscuro.opacity = (float)escena.velo;
    _franja.bounds = self.bounds;
    _franja.position = CGPointMake(medida.width / 2, medida.height / 2);
    _recorrido = medida.height - escena.franja * puntos;
    _piezas.sublayers = nil;
    for (size_t i = 0; i < escena.n; i++) {
        [_piezas addSublayer:[LPPiezas capa:&escena.piezas[i] puntos:puntos escala:escala]];
    }
    _anillo.sublayers = _foco < escena.toques_n ? @[[LPPiezas capa:&escena.foco puntos:puntos escala:escala]] : nil;
    [CATransaction commit];
    for (NSUInteger i = 0; i < _botones.count; i++) {
        UIButton *boton = _botones[i];
        boton.hidden = i >= escena.toques_n;
        if (!boton.hidden) {
            const lp_toque *toque = &escena.toques[i];
            boton.frame = CGRectMake(toque->x * puntos, toque->y * puntos, toque->ancho * puntos, toque->alto * puntos);
            boton.accessibilityLabel = @(toque->nombre);
            boton.accessibilityHint = _vista.mensaje != NULL ? @(_vista.mensaje) : nil;
        }
    }
    return YES;
}

#pragma mark - Lo que se mueve

- (void)entrar {
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_dialogo_entra(ms).fin; });
    _seToca = [self hora] + lp_dialogo_se_ve() / 1000;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [_franja setValue:@0 forKeyPath:LPAvisoAbajo];
    [self mover:dura valor:lp_dialogo_entra];
    [CATransaction commit];
    UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, _botones.firstObject);
}

/* El velo puede ser de otra vista: cada capa, con su hora. */
- (void)mover:(double)dura valor:(lp_dialogo_mov (*)(double ms))valor {
    CALayer *oscuro = self.oscuro;
    const double velo = oscuro.opacity, recorrido = _recorrido;
    LPAnimar(oscuro, @"opacity", dura, [oscuro convertTime:CACurrentMediaTime() fromLayer:nil], ^id(double ms) {
        return @(velo * valor(ms).velo);
    });
    LPAnimar(_franja, LPAvisoAbajo, dura, [_franja convertTime:CACurrentMediaTime() fromLayer:nil], ^id(double ms) {
        return @(valor(ms).franja * recorrido);
    });
}

@end
