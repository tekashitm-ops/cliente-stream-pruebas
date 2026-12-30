#import "LPTeclas.h"
#import "LPPiezas.h"
#import "lp_movimiento.h"

#import <QuartzCore/QuartzCore.h>

static const NSTimeInterval LPMantener = 0.5; /* [APROX] como con el mando (LPMando) */

@implementation LPTeclas {
    CALayer *_tocada;
    NSTimer *_aguante; /* solo con el dedo en una tecla */
}

- (instancetype)init {
    self = [super init];
    _puntos = _escala = 1;
    return self;
}

- (void)dealloc {
    [_aguante invalidate];
}

- (void)vigilar:(UIButton *)boton {
    [boton addTarget:self action:@selector(abajo:) forControlEvents:UIControlEventTouchDown];
    [boton addTarget:self action:@selector(entra:) forControlEvents:UIControlEventTouchDragEnter];
    [boton addTarget:self action:@selector(arriba) forControlEvents:UIControlEventTouchDragExit | UIControlEventTouchCancel |
                                                                    UIControlEventTouchUpInside | UIControlEventTouchUpOutside];
}

- (void)abajo:(UIButton *)boton {
    _yaHecha = NO;
    [self entra:boton];
    [_aguante invalidate];
    if (_tocada == nil) {
        return; /* no es una tecla */
    }
    __weak LPTeclas *yo = self;
    __weak UIButton *suyo = boton;
    _aguante = [NSTimer timerWithTimeInterval:LPMantener repeats:NO block:^(NSTimer *reloj) {
        LPTeclas *mio = yo;
        if (mio != nil && suyo.tracking && mio.alMantener != nil) {
            mio->_yaHecha = mio.alMantener(suyo.tag);
        }
    }];
    [[NSRunLoop mainRunLoop] addTimer:_aguante forMode:NSRunLoopCommonModes];
}

/* El mismo recuadro del foco, mientras esté el dedo (nº 15, 1:08): el foco se queda donde estaba. */
- (void)entra:(UIButton *)boton {
    lp_pieza pieza;
    [self arriba];
    if (_recuadro == nil || !_recuadro(boton.tag, &pieza)) {
        return;
    }
    _tocada = [LPPiezas capa:&pieza puntos:_puntos escala:_escala];
    [self poner:_tocada];
}

- (void)arriba {
    [_aguante invalidate];
    _aguante = nil;
    CALayer *capa = _tocada;
    _tocada = nil;
    if (capa != nil) {
        [self irse:capa];
    }
}

- (void)apagar:(const lp_pieza *)recuadro {
    CALayer *capa = [LPPiezas capa:recuadro puntos:_puntos escala:_escala];
    [self poner:capa];
    [self irse:capa];
}

- (void)poner:(CALayer *)capa {
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [_encima addSublayer:capa];
    [CATransaction commit];
}

- (void)irse:(CALayer *)capa {
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_te_se_apaga(ms) <= 0; });
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [CATransaction setCompletionBlock:^{
        [capa removeFromSuperlayer];
    }];
    capa.opacity = 0;
    LPAnimar(capa, @"opacity", dura, [capa convertTime:CACurrentMediaTime() fromLayer:nil], ^id(double ms) {
        return @(lp_te_se_apaga(ms));
    });
    [CATransaction commit];
}

- (void)quitar {
    [_aguante invalidate];
    _aguante = nil;
    _tocada = nil;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _encima.sublayers = nil;
    [CATransaction commit];
}

#pragma mark - Entrar y salir

+ (NSArray<CALayer *> *)capas:(NSArray<CALayer *> *)grupos piezas:(const lp_pieza *)piezas desde:(size_t)desde n:(size_t)n {
    NSMutableArray<CALayer *> *suyas = [NSMutableArray arrayWithCapacity:n];
    for (size_t i = desde; i < desde + n; i++) {
        const NSUInteger grupo = (NSUInteger)piezas[i].grupo;
        NSUInteger puesto = 0;
        for (size_t j = 0; j < i; j++) {
            puesto += (NSUInteger)piezas[j].grupo == grupo;
        }
        NSArray<CALayer *> *capas = grupo < grupos.count ? grupos[grupo].sublayers : nil;
        if (puesto < capas.count) {
            [suyas addObject:capas[puesto]];
        }
    }
    return suyas;
}

+ (double)subir:(NSArray<CALayer *> *)capas puntos:(CGFloat)puntos espera:(double)espera {
    const double sube = LPCuantoDura(^BOOL(double ms) { return lp_teclado_entra(ms).fin; });
    const double dura = espera + sube;
    for (CALayer *capa in capas) {
        const float luz = capa.opacity;
        const CFTimeInterval hora = [capa convertTime:CACurrentMediaTime() fromLayer:nil];
        LPAnimar(capa, @"transform.translation.y", dura, hora, ^id(double ms) {
            return @(lp_teclado_entra(ms - espera).baja * puntos);
        });
        LPAnimar(capa, @"opacity", dura, hora, ^id(double ms) {
            return @(ms < espera ? 0 : luz * lp_teclado_entra(ms - espera).luz);
        });
    }
    return dura;
}

+ (void)bajar:(NSArray<CALayer *> *)capas en:(CALayer *)encima puntos:(CGFloat)puntos {
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_teclado_sale(ms).fin; });
    const CFTimeInterval hora = [encima convertTime:CACurrentMediaTime() fromLayer:nil];
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [CATransaction setCompletionBlock:^{
        [encima removeFromSuperlayer];
    }];
    for (CALayer *capa in capas) {
        const float luz = capa.opacity;
        [encima addSublayer:capa];
        capa.opacity = 0;
        LPAnimar(capa, @"transform.translation.y", dura, hora, ^id(double ms) {
            return @(lp_teclado_sale(ms).baja * puntos);
        });
        LPAnimar(capa, @"opacity", dura, hora, ^id(double ms) {
            return @(luz * lp_teclado_sale(ms).luz);
        });
    }
    [CATransaction commit];
}

#pragma mark - Sugerencias

/* Los del iPhone, el suyo primero, de los que haya corrector. */
static NSArray<NSString *> *LPIdiomas(void) {
    static NSArray<NSString *> *idiomas;
    static dispatch_once_t una;
    dispatch_once(&una, ^{
        NSMutableArray<NSString *> *hay = [NSMutableArray array];
        for (NSString *quiero in [[NSLocale preferredLanguages] arrayByAddingObjectsFromArray:@[@"es", @"en"]]) {
            NSString *corto = [quiero componentsSeparatedByString:@"-"].firstObject;
            for (NSString *tiene in [UITextChecker availableLanguages]) {
                if ([tiene hasPrefix:corto] && ![hay containsObject:tiene]) {
                    [hay addObject:tiene];
                    break; /* de cada idioma, uno */
                }
            }
        }
        idiomas = [hay copy];
    });
    return idiomas;
}

/* Primero cómo puede acabar la palabra; si faltan, a qué se parece. */
+ (NSArray<NSString *> *)sugerencias:(NSString *)palabra {
    if (palabra.length == 0) {
        return @[];
    }
    static UITextChecker *corrector;
    if (corrector == nil) {
        corrector = [[UITextChecker alloc] init];
    }
    const NSRange toda = NSMakeRange(0, palabra.length);
    NSMutableOrderedSet<NSString *> *todas = [NSMutableOrderedSet orderedSet];
    for (int vuelta = 0; vuelta < 2 && todas.count < LP_TE_SUGERENCIAS; vuelta++) {
        for (NSString *idioma in LPIdiomas()) {
            NSArray<NSString *> *suyas = vuelta == 0
                ? [corrector completionsForPartialWordRange:toda inString:palabra language:idioma]
                : [corrector guessesForWordRange:toda inString:palabra language:idioma];
            [todas addObjectsFromArray:suyas ?: @[]];
        }
    }
    [todas removeObject:palabra];
    return todas.array;
}

@end
