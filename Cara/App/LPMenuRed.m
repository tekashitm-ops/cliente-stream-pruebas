#import "LPMenuRed.h"
#import "LPPiezas.h"
#import "LPTexto.h"

#import <QuartzCore/QuartzCore.h>

static double LPMedir(void *quien, const char *texto, double mayuscula, lp_es_letra letra) {
    return [LPTexto ancho:@(texto) ?: @"" mayuscula:mayuscula letra:letra];
}

@implementation LPMenuRed {
    lp_me_red_datos (^_datos)(void);
    NSTimer *_reloj;
}

- (instancetype)initConDatos:(lp_me_red_datos (^)(void))datos {
    self = [super initWithFrame:CGRectZero];
    _datos = [datos copy];
    self.userInteractionEnabled = NO;
    self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    __weak LPMenuRed *yo = self;
    _reloj = [NSTimer scheduledTimerWithTimeInterval:1 repeats:YES block:^(NSTimer *reloj) {
        if (yo == nil) {
            [reloj invalidate];
        }
        [yo setNeedsLayout];
    }];
    return self;
}

- (void)quitar {
    [_reloj invalidate];
    _reloj = nil;
    [self removeFromSuperview];
}

- (void)safeAreaInsetsDidChange {
    [super safeAreaInsetsDidChange];
    [self setNeedsLayout];
}

- (void)layoutSubviews {
    [super layoutSubviews];
    UIEdgeInsets seguro = self.safeAreaInsets;
    CGSize medida = self.bounds.size;
    lp_lienzo lienzo;
    if (self.window == nil ||
        !lp_es_lienzo(medida.width, medida.height, (lp_margenes){ seguro.left, seguro.top, seguro.right, seguro.bottom },
                      &lienzo)) {
        return;
    }
    const lp_me_red_datos datos = _datos();
    lp_me_red red;
    lp_me_red_componer(&datos, &lienzo, LPMedir, NULL, &red);
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    self.layer.sublayers = nil;
    for (size_t i = 0; i < red.n; i++) {
        [self.layer addSublayer:[LPPiezas capa:&red.piezas[i] puntos:lienzo.escala
                                        escala:MAX(1, self.traitCollection.displayScale)]];
    }
    [CATransaction commit];
}

@end
