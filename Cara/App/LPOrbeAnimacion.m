#import "LPOrbeAnimacion.h"
#import "LPConectandoDibujo.h"
#import "LPPiezas.h"
#import "../Piel/lp_piel_conectando.h"

#import <UIKit/UIKit.h>

static const double LPMuestraOrbe = 1000.0 / 120;
static const size_t LPLadoLuz = 768; /* píxeles */
static const size_t LPLadoAro = 1024;
static const NSUInteger LPMuestrasChispa = 8;

/* Contorno, aro y luces, en ese orden. Solo se tocan en el hilo principal. */
static NSArray *LPDibujosOrbe;

static id LPCuadro(size_t lado, void (^pintar)(uint8_t *rgba)) {
    NSMutableData *pixeles = [NSMutableData dataWithLength:lado * lado * 4];
    pintar(pixeles.mutableBytes);
    CGDataProviderRef origen = CGDataProviderCreateWithCFData((__bridge CFDataRef)pixeles);
    CGColorSpaceRef espacio = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGImageRef imagen = CGImageCreate(lado, lado, 8, 32, lado * 4, espacio, (CGBitmapInfo)kCGImageAlphaPremultipliedLast,
                                      origen, NULL, true, kCGRenderingIntentDefault);
    CGDataProviderRelease(origen);
    CGColorSpaceRelease(espacio);
    return CFBridgingRelease(imagen);
}

/* La capa retiene a quien avisa mientras la animación está puesta; por eso no es LPOrbeAnimacion. */
@interface LPOrbeFin : NSObject <CAAnimationDelegate>
@property (nonatomic, copy) void (^alAcabar)(void);
@end

@implementation LPOrbeFin

- (void)animationDidStop:(CAAnimation *)animacion finished:(BOOL)entera {
    void (^alAcabar)(void) = _alAcabar;
    _alAcabar = nil;
    if (alAcabar != nil) {
        alAcabar();
    }
}

@end

@implementation LPOrbeAnimacion {
    CALayer *_lejos;
    CALayer *_orbe;
    CALayer *_agujero;
    CALayer *_circulo; /* lo que crece con él */
    LPOrbeFin *_fin;
}

+ (void)preparar {
    static dispatch_once_t una;
    dispatch_once(&una, ^{
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
            NSMutableArray *dibujos = [NSMutableArray array];
            [dibujos addObject:LPCuadro(LPLadoLuz, ^(uint8_t *rgba) { lp_an_contorno_pintar(rgba, LPLadoLuz); })];
            [dibujos addObject:LPCuadro(LPLadoAro, ^(uint8_t *rgba) { lp_an_aro_pintar(rgba, LPLadoAro); })];
            for (size_t i = 0; i < LP_OR_COLAS; i++) {
                [dibujos addObject:LPCuadro(LPLadoLuz, ^(uint8_t *rgba) { lp_an_luz_pintar(rgba, LPLadoLuz, i); })];
            }
            dispatch_async(dispatch_get_main_queue(), ^{
                LPDibujosOrbe = dibujos;
            });
        });
    });
}

+ (BOOL)lista {
    return LPDibujosOrbe != nil;
}

#pragma mark - Los números

+ (double)esquina:(CGRect)pantalla centro:(CGPoint)centro puntos:(CGFloat)puntos {
    double x = MAX(centro.x - CGRectGetMinX(pantalla), CGRectGetMaxX(pantalla) - centro.x);
    double y = MAX(centro.y - CGRectGetMinY(pantalla), CGRectGetMaxY(pantalla) - centro.y);
    return hypot(x, y) / puntos;
}

+ (double)dura:(LPOrbePaso)paso esquina:(double)esquina {
    return paso == LPOrbeEntra ? lp_or_entra_dura(esquina) : lp_or_sale_dura();
}

+ (NSArray<NSNumber *> *)valores:(LPOrbePaso)paso de:(double (^)(lp_or_instante))cual esquina:(double)esquina {
    double dura = [self dura:paso esquina:esquina];
    NSUInteger n = (NSUInteger)ceil(dura / LPMuestraOrbe);
    NSMutableArray<NSNumber *> *valores = [NSMutableArray arrayWithCapacity:n + 1];
    for (NSUInteger i = 0; i <= n; i++) {
        double ms = dura * i / n;
        [valores addObject:@(cual(paso == LPOrbeEntra ? lp_or_entra(ms, esquina) : lp_or_sale(ms, esquina)))];
    }
    return valores;
}

#pragma mark - Las capas

- (void)empezar:(LPOrbePaso)paso lejos:(CALayer *)lejos orbe:(CALayer *)orbe sobre:(CALayer *)sobre
         centro:(CGPoint)centro puntos:(CGFloat)puntos hora:(CFTimeInterval)hora alAcabar:(void (^)(void))alAcabar {
    [self parar];
    const CGFloat radio = LP_OR_RADIO * puntos;
    const double esquina = [LPOrbeAnimacion esquina:lejos.bounds centro:centro puntos:puntos];
    const double dura = [LPOrbeAnimacion dura:paso esquina:esquina];
    void (^mover)(CALayer *, NSString *, double (^)(lp_or_instante)) =
        ^(CALayer *capa, NSString *campo, double (^cual)(lp_or_instante)) {
            [self poner:campo valores:[LPOrbeAnimacion valores:paso de:cual esquina:esquina] en:capa hora:hora dura:dura];
        };

    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _lejos = lejos;
    _orbe = orbe;
    /* Un aro opaco tan grueso que tapa hasta la esquina; el hueco, un punto menor que el orbe, para que con las estrellas
     * puestas no asome el juego por el filo. */
    const CGFloat hueco = radio - 1, grueso = esquina * puntos;
    _agujero = [CALayer layer];
    _agujero.bounds = CGRectMake(0, 0, 2 * (hueco + grueso), 2 * (hueco + grueso));
    _agujero.position = centro;
    _agujero.cornerRadius = hueco + grueso;
    _agujero.borderWidth = grueso;
    _agujero.borderColor = UIColor.blackColor.CGColor;
    _lejos.mask = _agujero;

    _circulo = [CALayer layer];
    _circulo.position = centro; /* sin tamaño: sus hijas se colocan desde el centro del orbe */
    [sobre addSublayer:_circulo];
    CALayer *contorno = [self dibujo:0 alcance:LP_AN_CONTORNO_ALCANCE radio:radio en:_circulo];
    CALayer *aro = [self dibujo:1 alcance:LP_AN_ARO_ALCANCE radio:radio en:_circulo];
    CALayer *vueltas = [CALayer layer];
    [_circulo addSublayer:vueltas];
    for (NSUInteger i = 0; i < LP_OR_COLAS; i++) {
        CALayer *luz = [self dibujo:2 + i alcance:LP_AN_LUZ_ALCANCE radio:radio en:vueltas];
        mover(luz, @"opacity", ^double(lp_or_instante v) { return v.colas[i]; });
    }
    if (paso == LPOrbeEntra) {
        [self chispas:puntos hora:hora];
    }
    double (^crece)(lp_or_instante) = ^double(lp_or_instante v) { return v.radio / LP_OR_RADIO; };
    mover(_agujero, @"transform.scale", crece);
    mover(_circulo, @"transform.scale", crece);
    mover(vueltas, @"transform.rotation.z", ^double(lp_or_instante v) { return v.giro * M_PI / 180; });
    mover(contorno, @"opacity", ^double(lp_or_instante v) { return v.contorno; });
    mover(aro, @"opacity", ^double(lp_or_instante v) { return v.aro; });
    mover(_orbe, @"opacity", ^double(lp_or_instante v) { return v.orbe; });

    /* Una animación que no mueve nada, solo para saber cuándo acaba. */
    _fin = [[LPOrbeFin alloc] init];
    _fin.alAcabar = alAcabar;
    CABasicAnimation *marca = [CABasicAnimation animationWithKeyPath:@"zPosition"];
    marca.fromValue = @0;
    marca.toValue = @0;
    marca.beginTime = hora;
    marca.duration = dura / 1000;
    marca.delegate = _fin;
    [_circulo addAnimation:marca forKey:@"fin"];
    [CATransaction commit];
}

/* Sin animación no se ve. */
- (CALayer *)dibujo:(NSUInteger)cual alcance:(CGFloat)alcance radio:(CGFloat)radio en:(CALayer *)padre {
    CALayer *capa = [CALayer layer];
    capa.contents = cual < LPDibujosOrbe.count ? LPDibujosOrbe[cual] : nil;
    capa.bounds = CGRectMake(0, 0, 2 * radio * alcance, 2 * radio * alcance);
    capa.position = CGPointZero;
    capa.opacity = 0;
    [padre addSublayer:capa];
    return capa;
}

- (void)chispas:(CGFloat)puntos hora:(CFTimeInterval)hora {
    UIColor *color = LPColor(LP_PIEL_CHISPA_COLOR, 1);
    for (size_t i = 0; i < LP_OR_CHISPAS; i++) {
        double nace, muere;
        lp_or_chispa_vida(i, &nace, &muere);
        NSMutableArray<NSValue *> *sitios = [NSMutableArray arrayWithCapacity:LPMuestrasChispa + 1];
        NSMutableArray<NSNumber *> *luces = [NSMutableArray arrayWithCapacity:LPMuestrasChispa + 1];
        for (NSUInteger k = 0; k <= LPMuestrasChispa; k++) {
            lp_or_chispa chispa = lp_or_chispa_en(i, nace + (muere - nace) * k / LPMuestrasChispa);
            [sitios addObject:[NSValue valueWithCGPoint:CGPointMake(chispa.x * puntos, chispa.y * puntos)]];
            [luces addObject:@(chispa.luz)];
        }
        CALayer *capa = [CALayer layer];
        capa.bounds = CGRectMake(0, 0, LP_PIEL_CHISPA_LARGO * puntos, LP_PIEL_CHISPA_ANCHO * puntos);
        capa.cornerRadius = capa.bounds.size.height / 2;
        capa.backgroundColor = color.CGColor;
        capa.opacity = 0;
        capa.transform = CATransform3DMakeRotation(lp_or_chispa_en(i, nace).angulo * M_PI / 180, 0, 0, 1);
        [_circulo addSublayer:capa];
        [self poner:@"position" valores:sitios en:capa hora:hora + nace / 1000 dura:muere - nace];
        [self poner:@"opacity" valores:luces en:capa hora:hora + nace / 1000 dura:muere - nace];
    }
}

- (void)poner:(NSString *)campo valores:(NSArray *)valores en:(CALayer *)capa hora:(CFTimeInterval)hora dura:(double)dura {
    CAKeyframeAnimation *animacion = [CAKeyframeAnimation animationWithKeyPath:campo];
    animacion.values = valores;
    animacion.calculationMode = kCAAnimationLinear;
    animacion.duration = dura / 1000;
    animacion.beginTime = hora;
    animacion.fillMode = kCAFillModeBoth;
    animacion.removedOnCompletion = NO;
    [capa addAnimation:animacion forKey:campo];
}

- (void)parar {
    _fin.alAcabar = nil; /* quitarla también avisa */
    _fin = nil;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _lejos.mask = nil;
    [_orbe removeAnimationForKey:@"opacity"];
    [_circulo removeFromSuperlayer];
    [CATransaction commit];
    _agujero = nil;
    _circulo = nil;
}

@end
