/* No juzga: apunta y captura. Compara tools/fidelidad/laboratorio.py, fuera de la app. */
#import "LPLaboratorio.h"
#import <QuartzCore/QuartzCore.h>

NSString * const LPLaboratorioRelojParado = @"LPLaboratorioRelojParado";
NSString * const LPLaboratorioCapturado = @"LPLaboratorioCapturado";
static NSString *const LPParado = @"LPLaboratorioParado"; /* la hora de la capa al pararla */
static const NSTimeInterval LPAsentar = 1.0;  /* lo que se deja a la pantalla para colocarse antes de parar */
static const NSTimeInterval LPPintar = 0.1;   /* entre mover el reloj y capturar */

/* La muestra, en puntos. Los mismos números están en tools/fidelidad/laboratorio.py; su prueba los compara. */
static const CGFloat LPMuestraX = 100, LPMuestraY = 200, LPMuestraLado = 40;
static const CGFloat LPMuestraRecorrido = 400, LPMuestraYOpacidad = 300;
static const CFTimeInterval LPMuestraDura = 1.0;

/* Se lee así y no de NSUserDefaults, que intenta entender «0,15,30» como una lista de propiedades. */
static NSString *LPArgumento(NSString *nombre) {
    NSArray<NSString *> *todos = [NSProcessInfo processInfo].arguments;
    NSUInteger i = [todos indexOfObject:nombre];
    return i != NSNotFound && i + 1 < todos.count ? todos[i + 1] : nil;
}

#pragma mark - La muestra

@interface LPMuestra : UIViewController
@property (nonatomic, readonly) CALayer *movil;
@property (nonatomic, readonly) CALayer *velo;
- (void)animar;
@end

@implementation LPMuestra

- (BOOL)prefersHomeIndicatorAutoHidden {
    return YES; /* saldría en la captura del simulador y no en la nuestra */
}

- (CALayer *)cuadrado:(CGRect)marco color:(UIColor *)color {
    CALayer *capa = [CALayer layer];
    capa.frame = marco;
    capa.backgroundColor = color.CGColor;
    [self.view.layer addSublayer:capa];
    return capa;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = [UIColor colorWithRed:32 / 255.0 green:48 / 255.0 blue:64 / 255.0 alpha:1];

    /* Lo quieto: letra, degradado y una línea fina, que es donde dos capturas se separan antes. */
    UILabel *letra = [[UILabel alloc] initWithFrame:CGRectMake(100, 60, 300, 40)];
    letra.text = @"Muestra 0123";
    letra.font = [UIFont systemFontOfSize:28];
    letra.textColor = UIColor.whiteColor;
    [self.view addSubview:letra];

    CAGradientLayer *degradado = [CAGradientLayer layer];
    degradado.frame = CGRectMake(450, 60, 200, 40);
    degradado.startPoint = CGPointMake(0, 0.5);
    degradado.endPoint = CGPointMake(1, 0.5);
    degradado.colors = @[ (id)UIColor.blackColor.CGColor, (id)UIColor.whiteColor.CGColor ];
    [self.view.layer addSublayer:degradado];

    [self cuadrado:CGRectMake(100, 130, 550, 1) color:UIColor.whiteColor];

    _movil = [self cuadrado:CGRectMake(LPMuestraX, LPMuestraY, LPMuestraLado, LPMuestraLado) color:UIColor.whiteColor];
    _velo = [self cuadrado:CGRectMake(LPMuestraX, LPMuestraYOpacidad, LPMuestraLado, LPMuestraLado)
                     color:UIColor.whiteColor];
}

- (void)animar {
    CGFloat centro = self.movil.position.x;
    [self animar:self.movil campo:@"position.x" de:centro a:centro + LPMuestraRecorrido];
    [self animar:self.velo campo:@"opacity" de:0 a:1];
}

- (void)animar:(CALayer *)capa campo:(NSString *)campo de:(CGFloat)de a:(CGFloat)a {
    CABasicAnimation *animacion = [CABasicAnimation animationWithKeyPath:campo];
    animacion.fromValue = @(de);
    animacion.toValue = @(a);
    animacion.duration = LPMuestraDura;
    animacion.timingFunction = [CAMediaTimingFunction functionWithName:kCAMediaTimingFunctionLinear];
    animacion.beginTime = [capa convertTime:CACurrentMediaTime() fromLayer:nil]; /* la hora parada */
    animacion.fillMode = kCAFillModeBoth;
    animacion.removedOnCompletion = NO;
    [capa addAnimation:animacion forKey:campo];
}

@end

#pragma mark - El laboratorio

@implementation LPLaboratorio {
    UIWindow *_ventana;
    LPMuestra *_muestra; /* nil cuando se mira la pantalla de verdad */
    NSArray<NSNumber *> *_fotogramas;
    NSMutableArray<NSDictionary *> *_capturas;
}

+ (void)pararReloj:(CALayer *)capa {
    if ([capa valueForKey:LPParado] != nil) {
        return;
    }
    CFTimeInterval hora = [capa convertTime:CACurrentMediaTime() fromLayer:nil];
    capa.speed = 0;
    capa.timeOffset = hora;
    [capa setValue:@(hora) forKey:LPParado];
}

+ (void)ponerReloj:(CALayer *)capa en:(CFTimeInterval)segundos {
    NSNumber *hora = [capa valueForKey:LPParado];
    if (hora != nil) {
        capa.timeOffset = hora.doubleValue + segundos;
    }
}

/* Se apunta solo: así no hace falta tocar ningún archivo original. */
+ (void)load {
    NSString *que = LPArgumento(@"-LPLaboratorio");
    if (que == nil) {
        return;
    }
    [[NSFileManager defaultManager] removeItemAtPath:[self archivo] error:nil];
    static LPLaboratorio *unico;
    [[NSNotificationCenter defaultCenter] addObserverForName:UISceneDidActivateNotification
                                                      object:nil
                                                       queue:[NSOperationQueue mainQueue]
                                                  usingBlock:^(NSNotification *aviso) {
        if (unico != nil || ![aviso.object isKindOfClass:[UIWindowScene class]]) {
            return;
        }
        unico = [[LPLaboratorio alloc] init];
        [unico empezar:que escena:aviso.object];
    }];
}

+ (NSString *)archivo {
    NSString *carpeta = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES).firstObject;
    return [carpeta stringByAppendingPathComponent:@"resultado.json"];
}

- (void)empezar:(NSString *)que escena:(UIWindowScene *)escena {
    _capturas = [NSMutableArray array];
    NSMutableArray<NSNumber *> *fotogramas = [NSMutableArray array];
    for (NSString *trozo in [LPArgumento(@"-LPFotogramas") ?: @"0" componentsSeparatedByString:@","]) {
        [fotogramas addObject:@(trozo.integerValue)];
    }
    _fotogramas = fotogramas;

    if ([que isEqualToString:@"muestra"]) {
        _muestra = [[LPMuestra alloc] init];
        _ventana = [[UIWindow alloc] initWithWindowScene:escena];
        _ventana.windowLevel = UIWindowLevelAlert + 1;
        _ventana.rootViewController = _muestra;
        _ventana.hidden = NO;
    } else if (![que isEqualToString:@"pantalla"]) {
        [self escribir:@{ @"error": @"-LPLaboratorio solo admite muestra o pantalla" }];
        return;
    } else if (LPArgumento(@"-LPDemo") == nil) {
        [self escribir:@{ @"error": @"-LPLaboratorio pantalla exige -LPDemo" }];
        return;
    }

    [self tras:LPAsentar hacer:^{
        if (self->_ventana == nil) {
            for (UIWindow *ventana in escena.windows) {
                if (ventana.isKeyWindow) {
                    self->_ventana = ventana;
                }
            }
        }
        if (self->_ventana == nil) {
            [self escribir:@{ @"error": @"no hay ninguna ventana que capturar" }];
            return;
        }
        [LPLaboratorio pararReloj:self->_ventana.layer];
        [self->_muestra animar];
        [[NSNotificationCenter defaultCenter] postNotificationName:LPLaboratorioRelojParado object:nil];
        [self seguir:0];
    }];
}

- (void)tras:(NSTimeInterval)segundos hacer:(dispatch_block_t)bloque {
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(segundos * NSEC_PER_SEC)), dispatch_get_main_queue(), bloque);
}

- (void)seguir:(NSUInteger)i {
    if (i >= _fotogramas.count) {
        /* El último, también de la otra manera: si una no coincide con el simulador, se sabe si la otra sí. */
        [self capturar:_fotogramas.lastObject.integerValue actualizando:NO];
        [self escribir:@{ @"que": _muestra != nil ? @"muestra" : @"pantalla",
                          @"escala": @(_ventana.screen.scale),
                          @"ancho": @(_ventana.bounds.size.width),
                          @"alto": @(_ventana.bounds.size.height),
                          @"capturas": _capturas }];
        return;
    }
    NSInteger fotograma = _fotogramas[i].integerValue;
    [LPLaboratorio ponerReloj:_ventana.layer en:fotograma / 60.0];
    [CATransaction flush];
    [self tras:LPPintar hacer:^{
        [self capturar:fotograma actualizando:YES];
        if (i + 1 < self->_fotogramas.count) {
            [[NSNotificationCenter defaultCenter] postNotificationName:LPLaboratorioCapturado object:@(fotograma)];
        }
        [self seguir:i + 1];
    }];
}

/* Nunca con renderInContext:, que no ve las animaciones. */
- (void)capturar:(NSInteger)fotograma actualizando:(BOOL)actualizando {
    UIGraphicsImageRendererFormat *formato = [UIGraphicsImageRendererFormat preferredFormat];
    formato.scale = _ventana.screen.scale;
    formato.opaque = YES;
    formato.preferredRange = UIGraphicsImageRendererFormatRangeStandard; /* sRGB de 8 bits */
    CGRect marco = _ventana.bounds;
    __block BOOL entera = NO;
    UIGraphicsImageRenderer *pintor = [[UIGraphicsImageRenderer alloc] initWithSize:marco.size format:formato];
    NSData *png = [pintor PNGDataWithActions:^(UIGraphicsImageRendererContext *contexto) {
        entera = [self->_ventana drawViewHierarchyInRect:marco afterScreenUpdates:actualizando];
    }];
    NSMutableDictionary *captura = [NSMutableDictionary dictionary];
    captura[@"fotograma"] = @(fotograma);
    captura[@"actualizando"] = actualizando ? @YES : @NO;
    captura[@"entera"] = entera ? @YES : @NO;
    captura[@"png"] = [png base64EncodedStringWithOptions:0];
    if (_muestra != nil) { /* lo que Core Animation dice que se ve, aparte de lo pintado */
        captura[@"x"] = @(_muestra.movil.presentationLayer.frame.origin.x);
        captura[@"opacidad"] = @(_muestra.velo.presentationLayer.opacity);
    }
    [_capturas addObject:captura];
}

- (void)escribir:(NSDictionary *)resultado {
    NSData *json = [NSJSONSerialization dataWithJSONObject:resultado options:NSJSONWritingSortedKeys error:nil];
    [json writeToFile:[LPLaboratorio archivo] atomically:YES];
}

@end
