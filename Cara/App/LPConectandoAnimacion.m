#import "LPConectandoAnimacion.h"
#import "LPConectandoDibujo.h"

#import <UIKit/UIKit.h>

static const size_t LPLadoAnillo = 1024; /* píxeles; grande solo se ve cuando ya casi se ha apagado */
static const size_t LPLadoBorde = 512;
static const size_t LPLadoDentro = 512;
static const CGFloat LPReducido = 4;     /* el halo es liso, como el fondo: se calcula a un cuarto */
static const double LPMuestra = 1000.0 / 120;

typedef void (*LPPintor)(uint8_t *rgba, size_t lado);

/* Hay que soltarla con CGImageRelease. */
static CGImageRef LPImagen(NSData *pixeles, size_t ancho, size_t alto, CGImageAlphaInfo alfa) {
    CGDataProviderRef origen = CGDataProviderCreateWithCFData((__bridge CFDataRef)pixeles);
    CGColorSpaceRef espacio = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGImageRef imagen = CGImageCreate(ancho, alto, 8, 32, ancho * 4, espacio, (CGBitmapInfo)alfa, origen, NULL, true,
                                      kCGRenderingIntentDefault);
    CGDataProviderRelease(origen);
    CGColorSpaceRelease(espacio);
    return imagen;
}

static id LPCuadrada(LPPintor pintor, size_t lado) {
    NSMutableData *pixeles = [NSMutableData dataWithLength:lado * lado * 4];
    pintor(pixeles.mutableBytes, lado);
    return CFBridgingRelease(LPImagen(pixeles, lado, lado, kCGImageAlphaPremultipliedLast));
}

@implementation LPConectandoAnimacion {
    CALayer *_halo;
    CALayer *_borde;
    CALayer *_dentro;
    NSArray<CALayer *> *_anillos; /* en el orden en que salen; cada uno, encima del anterior */
    id _dibujoAnillo;             /* no dependen del tamaño: se pintan una vez */
    id _dibujoBorde;
    id _dibujoDentro;
}

- (void)ponerDetras:(CALayer *)detras dentro:(CALayer *)dentro centro:(CGPoint)centro radio:(CGFloat)radio
             lienzo:(const lp_lienzo *)lienzo {
    if (_dibujoAnillo == nil) {
        _dibujoAnillo = LPCuadrada(lp_an_anillo_pintar, LPLadoAnillo);
        _dibujoBorde = LPCuadrada(lp_an_borde_pintar, LPLadoBorde);
        _dibujoDentro = LPCuadrada(lp_an_dentro_pintar, LPLadoDentro);
    }
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _halo = [self capa:[self halo:lienzo] en:detras];
    _halo.frame = detras.bounds;
    _borde = [self capa:_dibujoBorde en:detras];
    _borde.bounds = CGRectMake(0, 0, 2 * radio * LP_AN_BORDE_ALCANCE, 2 * radio * LP_AN_BORDE_ALCANCE);
    _borde.position = centro;
    NSMutableArray<CALayer *> *anillos = [NSMutableArray array];
    for (int i = 0; i < LP_ANILLOS; i++) {
        CALayer *anillo = [self capa:_dibujoAnillo en:detras]; /* a escala 1, del tamaño del orbe */
        anillo.bounds = CGRectMake(0, 0, 2 * radio * LP_AN_ANILLO_ALCANCE, 2 * radio * LP_AN_ANILLO_ALCANCE);
        anillo.position = centro;
        [anillos addObject:anillo];
    }
    _anillos = anillos;
    _dentro = [self capa:_dibujoDentro en:dentro];
    _dentro.frame = dentro.bounds;
    [CATransaction commit];
}

/* Sin animación no se ve: al parar no queda nada que pintar. */
- (CALayer *)capa:(id)dibujo en:(CALayer *)padre {
    CALayer *capa = [CALayer layer];
    capa.contents = dibujo;
    capa.opacity = 0;
    [padre addSublayer:capa];
    return capa;
}

- (id)halo:(const lp_lienzo *)lienzo {
    size_t ancho = (size_t)ceil(lienzo->ancho / LPReducido), alto = (size_t)ceil(lienzo->alto / LPReducido);
    NSMutableData *pixeles = [NSMutableData dataWithLength:ancho * alto * 4];
    lp_an_halo_pintar(pixeles.mutableBytes, ancho, alto, lienzo);
    return CFBridgingRelease(LPImagen(pixeles, ancho, alto, kCGImageAlphaNoneSkipLast));
}

- (void)empezar:(CFTimeInterval)hora {
    [self empezar:hora vueltas:_soloHalo ? 0 : HUGE_VALF];
}

- (void)acabar:(CFTimeInterval)hora desde:(CFTimeInterval)empezo {
    /* Al final de una vuelta no se ve ningún anillo ni el borde: basta con que no haya otra. */
    [self empezar:empezo vueltas:(float)MAX(0, floor((hora - empezo) * 1000 / lp_conectando_ciclo()) + 1)];
}

- (void)bajarHalo:(NSArray<NSNumber *> *)valores hora:(CFTimeInterval)hora dura:(double)dura {
    [self parar];
    CAKeyframeAnimation *baja = [CAKeyframeAnimation animationWithKeyPath:@"opacity"];
    baja.values = valores;
    baja.calculationMode = kCAAnimationLinear;
    baja.duration = dura / 1000;
    [self anadir:baja a:_halo hora:hora];
}

- (void)empezar:(CFTimeInterval)hora vueltas:(float)vueltas {
    [self parar];
    [self subirHalo:hora];
    if (vueltas <= 0) {
        return;
    }
    const double ciclo = lp_conectando_ciclo();
    const NSUInteger n = (NSUInteger)ceil(ciclo / LPMuestra);
    NSMutableArray<NSNumber *> *borde = [NSMutableArray arrayWithCapacity:n + 1];
    NSMutableArray<NSMutableArray<NSNumber *> *> *escalas = [NSMutableArray array], *luces = [NSMutableArray array];
    for (int i = 0; i < LP_ANILLOS; i++) {
        [escalas addObject:[NSMutableArray arrayWithCapacity:n + 1]];
        [luces addObject:[NSMutableArray arrayWithCapacity:n + 1]];
    }
    for (NSUInteger k = 0; k <= n; k++) {
        lp_an_instante instante = lp_an_en(ciclo * k / n);
        [borde addObject:@(instante.borde)];
        for (int i = 0; i < LP_ANILLOS; i++) {
            [escalas[i] addObject:@(instante.escala[i])];
            [luces[i] addObject:@(instante.luz[i])];
        }
    }
    [self poner:@"opacity" valores:borde en:_borde hora:hora vueltas:vueltas];
    [self poner:@"opacity" valores:borde en:_dentro hora:hora vueltas:vueltas];
    for (NSUInteger i = 0; i < _anillos.count; i++) {
        [self poner:@"transform.scale" valores:escalas[i] en:_anillos[i] hora:hora vueltas:vueltas];
        [self poner:@"opacity" valores:luces[i] en:_anillos[i] hora:hora vueltas:vueltas];
    }
}

/* El halo sube una vez, en línea recta, y se queda. */
- (void)subirHalo:(CFTimeInterval)hora {
    CABasicAnimation *sube = [CABasicAnimation animationWithKeyPath:@"opacity"];
    sube.fromValue = @0;
    sube.toValue = @1;
    sube.duration = lp_conectando_halo_dura() / 1000;
    [self anadir:sube a:_halo hora:hora];
}

/* Una vuelta entera, que se repite. */
- (void)poner:(NSString *)campo valores:(NSArray<NSNumber *> *)valores en:(CALayer *)capa hora:(CFTimeInterval)hora
      vueltas:(float)vueltas {
    CAKeyframeAnimation *animacion = [CAKeyframeAnimation animationWithKeyPath:campo];
    animacion.values = valores;
    animacion.calculationMode = kCAAnimationLinear;
    animacion.duration = lp_conectando_ciclo() / 1000;
    animacion.repeatCount = vueltas;
    [self anadir:animacion a:capa hora:hora];
}

- (void)anadir:(CAPropertyAnimation *)animacion a:(CALayer *)capa hora:(CFTimeInterval)hora {
    animacion.beginTime = hora;
    animacion.fillMode = kCAFillModeBoth;
    animacion.removedOnCompletion = NO;
    [capa addAnimation:animacion forKey:animacion.keyPath];
}

- (void)parar {
    for (CALayer *capa in _anillos) {
        [capa removeAllAnimations];
    }
    [_halo removeAllAnimations];
    [_borde removeAllAnimations];
    [_dentro removeAllAnimations];
}

#pragma mark - Para la autoprueba

- (NSUInteger)puestos {
    NSUInteger n = 0;
    for (CALayer *capa in _anillos) {
        n += capa.superlayer != nil;
    }
    return n;
}

/* Con dibujo, con tamaño y con una luz que en algún momento no es 0. */
- (NSUInteger)enMarcha {
    NSUInteger n = 0;
    for (CALayer *capa in _anillos) {
        CAAnimation *luz = [capa animationForKey:@"opacity"];
        NSArray *valores = [luz isKindOfClass:[CAKeyframeAnimation class]] ? ((CAKeyframeAnimation *)luz).values : nil;
        n += capa.superlayer != nil && capa.contents != nil && capa.bounds.size.width > 0
            && [[valores valueForKeyPath:@"@max.self"] doubleValue] > 0;
    }
    return n;
}

@end
