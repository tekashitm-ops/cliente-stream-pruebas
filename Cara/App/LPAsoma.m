#import "LPAsoma.h"
#import "LPBarraDatos.h"
#import "LPLaboratorio.h"
#import "LPPiezas.h"
#import "LPTexto.h"
#import "lp_asoma.h"

#import <AVFoundation/AVFoundation.h>
#import <MediaPlayer/MediaPlayer.h>
#import <QuartzCore/QuartzCore.h>
#import <UIKit/UIGestureRecognizerSubclass.h>

static double LPMedir(void *quien, const char *texto, double mayuscula, lp_es_letra letra) {
    return [LPTexto ancho:@(texto) ?: @"" mayuscula:mayuscula letra:letra];
}

static BOOL LPLienzoDe(UIView *vista, lp_lienzo *lienzo) {
    UIEdgeInsets seguro = vista.safeAreaInsets;
    CGSize medida = vista.bounds.size;
    return lp_es_lienzo(medida.width, medida.height, (lp_margenes){ seguro.left, seguro.top, seguro.right, seguro.bottom },
                        lienzo);
}

static CFTimeInterval LPHora(CALayer *capa) {
    return [capa convertTime:CACurrentMediaTime() fromLayer:nil];
}

#pragma mark - El toque

/* Se entera del toque y se da por fallido en el acto: no retrasa ni se queda nada. */
@interface LPToque : UIGestureRecognizer
@property (nonatomic, copy) void (^alTocar)(void);
@end

@implementation LPToque

- (instancetype)init {
    self = [super initWithTarget:nil action:NULL];
    self.cancelsTouchesInView = NO;
    self.delaysTouchesBegan = NO;
    self.delaysTouchesEnded = NO;
    return self;
}

- (void)touchesBegan:(NSSet<UITouch *> *)toques withEvent:(UIEvent *)evento {
    if (_alTocar != nil) {
        _alTocar();
    }
    self.state = UIGestureRecognizerStateFailed;
}

- (BOOL)canPreventGestureRecognizer:(UIGestureRecognizer *)otro {
    return NO;
}

- (BOOL)canBePreventedByGestureRecognizer:(UIGestureRecognizer *)otro {
    return NO;
}

@end

#pragma mark - La barra de estado

@interface LPAsomaBarraVista : UIView
- (instancetype)initConDatos:(LPBarraDatos *)datos;
- (void)entrar;
- (void)irse:(void (^)(void))alAcabar;
@end

@implementation LPAsomaBarraVista {
    LPBarraDatos *_datos;
    CALayer *_sombra;
    CALayer *_barra;
}

- (instancetype)initConDatos:(LPBarraDatos *)datos {
    self = [super initWithFrame:CGRectZero];
    _datos = datos;
    self.userInteractionEnabled = NO;
    self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;

    static uint8_t pixeles[LP_SOMBRA_COLUMNAS * LP_SOMBRA_FILAS * 4];
    lp_sombra_imagen(pixeles);
    CGColorSpaceRef rgb = CGColorSpaceCreateDeviceRGB();
    CGContextRef dibujo = CGBitmapContextCreate(pixeles, LP_SOMBRA_COLUMNAS, LP_SOMBRA_FILAS, 8, LP_SOMBRA_COLUMNAS * 4,
                                                rgb, (CGBitmapInfo)kCGImageAlphaPremultipliedLast);
    CGImageRef imagen = CGBitmapContextCreateImage(dibujo);
    _sombra = [CALayer layer];
    _sombra.contents = (__bridge_transfer id)imagen;
    CGContextRelease(dibujo);
    CGColorSpaceRelease(rgb);
    _barra = [CALayer layer];
    [self.layer addSublayer:_sombra];
    [self.layer addSublayer:_barra];
    return self;
}

- (void)layoutSubviews {
    [super layoutSubviews];
    [self pintar];
}

- (void)pintar {
    lp_lienzo lienzo;
    if (self.window == nil || !LPLienzoDe(self, &lienzo)) {
        return;
    }
    lp_es_datos datos = { 0 };
    [_datos ponerEn:&datos];
    lp_es_medir(&datos, LPMedir, NULL);
    static lp_escena escena; /* grande para la pila; todo esto va en el hilo principal */
    double dx, dy;
    lp_escena_barra(&datos, &lienzo, &escena, &dx, &dy);
    const lp_corrido corrido = lp_es_correr(&lienzo);
    const CGFloat p = lienzo.escala, izquierda = (LP_LIENZO_ANCHO + corrido.derecha - LP_SOMBRA_ANCHO) * p;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    /* Llega hasta el borde de la pantalla, aunque la barra se meta por la zona segura. */
    _sombra.frame = CGRectMake(izquierda, 0, self.bounds.size.width - izquierda, (LP_SOMBRA_ALTO + corrido.arriba) * p);
    _barra.frame = self.bounds;
    _barra.sublayers = nil;
    for (size_t i = 0; i < escena.n; i++) {
        [_barra addSublayer:[LPPiezas capa:&escena.piezas[i] puntos:p escala:MAX(1, self.traitCollection.displayScale)]];
    }
    [CATransaction commit];
}

- (void)entrar {
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_barra_juego_entra(ms).fin; });
    const CFTimeInterval hora = LPHora(self.layer);
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [_sombra removeAllAnimations];
    [_barra removeAllAnimations];
    _sombra.opacity = _barra.opacity = 1;
    LPAnimar(_sombra, @"opacity", dura, hora, ^id(double ms) { return @(lp_barra_juego_entra(ms).sombra); });
    LPAnimar(_barra, @"opacity", dura, hora, ^id(double ms) { return @(lp_barra_juego_entra(ms).texto); });
    [CATransaction commit];
}

- (void)irse:(void (^)(void))alAcabar {
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_barra_juego_sale(ms).fin; });
    const CFTimeInterval hora = LPHora(self.layer);
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [CATransaction setCompletionBlock:alAcabar];
    _sombra.opacity = _barra.opacity = 0;
    LPAnimar(_sombra, @"opacity", dura, hora, ^id(double ms) { return @(lp_barra_juego_sale(ms).sombra); });
    LPAnimar(_barra, @"opacity", dura, hora, ^id(double ms) { return @(lp_barra_juego_sale(ms).texto); });
    [CATransaction commit];
}

@end

#pragma mark - La barra de volumen

@interface LPVolumenVista : UIView
- (void)poner:(float)volumen;
- (void)entrar;
- (void)irse:(void (^)(void))alAcabar;
@end

@implementation LPVolumenVista {
    CALayer *_caja;
    CAShapeLayer *_altavoz;
    CALayer *_raya, *_resto, *_circulo;
    float _volumen;
}

- (instancetype)initWithFrame:(CGRect)marco {
    self = [super initWithFrame:marco];
    self.userInteractionEnabled = NO;
    self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _caja = [CALayer layer];
    _caja.backgroundColor = LPColor(LP_VOLUMEN_COLOR, 1).CGColor;
    _altavoz = [CAShapeLayer layer];
    _raya = [CALayer layer];
    _resto = [CALayer layer];
    _circulo = [CALayer layer];
    for (CALayer *capa in @[_raya, _circulo]) {
        capa.backgroundColor = UIColor.whiteColor.CGColor;
    }
    _resto.backgroundColor = LPColor(0xffffff, LP_VOLUMEN_RAYA_APAGADA).CGColor;
    for (CALayer *capa in @[_altavoz, _resto, _raya, _circulo]) {
        [_caja addSublayer:capa];
    }
    [self.layer addSublayer:_caja];
    return self;
}

- (void)poner:(float)volumen {
    _volumen = volumen;
    [self setNeedsLayout];
}

- (CGFloat)puntos {
    lp_lienzo lienzo;
    return LPLienzoDe(self, &lienzo) ? lienzo.escala : 0;
}

/* El altavoz con sus dos ondas, en puntos de la caja. */
- (CGPathRef)altavozCon:(CGFloat)p CF_RETURNS_RETAINED {
    const CGFloat x = LP_VOLUMEN_ALTAVOZ_X, y = LP_VOLUMEN_ALTO / 2;
    UIBezierPath *cono = [UIBezierPath bezierPath];
    [cono moveToPoint:CGPointMake(x * p, (y - 9) * p)];
    [cono addLineToPoint:CGPointMake((x + 12) * p, (y - 9) * p)];
    [cono addLineToPoint:CGPointMake((x + 25) * p, (y - 20) * p)];
    [cono addLineToPoint:CGPointMake((x + 25) * p, (y + 20) * p)];
    [cono addLineToPoint:CGPointMake((x + 12) * p, (y + 9) * p)];
    [cono addLineToPoint:CGPointMake(x * p, (y + 9) * p)];
    [cono closePath];
    CGMutablePathRef todo = CGPathCreateMutableCopy(cono.CGPath);
    const CGFloat centro = x + 22, medio = 50 * M_PI / 180;
    for (NSNumber *radio in @[@13, @22]) {
        UIBezierPath *onda = [UIBezierPath bezierPathWithArcCenter:CGPointMake(centro * p, y * p)
                                                            radius:radio.doubleValue * p
                                                        startAngle:-medio endAngle:medio clockwise:YES];
        CGPathRef gruesa = CGPathCreateCopyByStrokingPath(onda.CGPath, NULL, 4.5 * p, kCGLineCapRound, kCGLineJoinRound, 1);
        CGPathAddPath(todo, NULL, gruesa);
        CGPathRelease(gruesa);
    }
    return todo;
}

- (void)layoutSubviews {
    [super layoutSubviews];
    lp_lienzo lienzo;
    if (self.window == nil || !LPLienzoDe(self, &lienzo)) {
        return;
    }
    const lp_corrido corrido = lp_es_correr(&lienzo);
    const CGFloat p = lienzo.escala, medio = LP_VOLUMEN_ALTO / 2, grueso = LP_VOLUMEN_RAYA_GRUESO;
    const CGFloat circulo = lp_volumen_circulo_x(_volumen), d = LP_VOLUMEN_CIRCULO;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    /* Sin «frame»: la caja puede estar corrida a medio entrar. */
    _caja.bounds = CGRectMake(0, 0, LP_VOLUMEN_ANCHO * p, LP_VOLUMEN_ALTO * p);
    _caja.position = CGPointMake((LP_VOLUMEN_X + corrido.derecha + LP_VOLUMEN_ANCHO / 2.0) * p,
                                 (LP_VOLUMEN_Y + corrido.arriba + medio) * p);
    _caja.cornerRadius = LP_VOLUMEN_RADIO * p;
    _altavoz.frame = _caja.bounds;
    CGPathRef camino = [self altavozCon:p];
    _altavoz.path = camino;
    CGPathRelease(camino);
    _altavoz.fillColor = UIColor.whiteColor.CGColor;
    _raya.frame = CGRectMake(LP_VOLUMEN_RAYA_X * p, (medio - grueso / 2) * p, (circulo - LP_VOLUMEN_RAYA_X) * p, grueso * p);
    _resto.frame = CGRectMake(circulo * p, (medio - grueso / 2) * p, (LP_VOLUMEN_TOPE_X - circulo) * p, grueso * p);
    _raya.cornerRadius = _resto.cornerRadius = grueso / 2 * p;
    _circulo.frame = CGRectMake((circulo - d / 2) * p, (medio - d / 2) * p, d * p, d * p);
    _circulo.cornerRadius = d / 2 * p;
    [CATransaction commit];
}

- (void)entrar {
    [self layoutIfNeeded];
    const CGFloat p = self.puntos;
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_volumen_entra(ms).fin; });
    const CFTimeInterval hora = LPHora(self.layer);
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [_caja removeAllAnimations];
    _caja.opacity = 1;
    LPAnimar(_caja, @"opacity", dura, hora, ^id(double ms) { return @(lp_volumen_entra(ms).luz); });
    LPAnimar(_caja, @"transform.translation.x", dura, hora, ^id(double ms) { return @(lp_volumen_entra(ms).dx * p); });
    [CATransaction commit];
}

- (void)irse:(void (^)(void))alAcabar {
    const CGFloat p = self.puntos;
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_volumen_sale(ms).fin; });
    const CFTimeInterval hora = LPHora(self.layer);
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [CATransaction setCompletionBlock:alAcabar];
    _caja.opacity = 0;
    LPAnimar(_caja, @"opacity", dura, hora, ^id(double ms) { return @(lp_volumen_sale(ms).luz); });
    LPAnimar(_caja, @"transform.translation.x", dura, hora, ^id(double ms) { return @(lp_volumen_sale(ms).dx * p); });
    [CATransaction commit];
}

@end

#pragma mark - Quién las pone

@implementation LPAsomaBarra {
    __weak UIView *_pantalla;
    BOOL (^_puede)(void);
    LPBarraDatos *_datos;
    LPToque *_toque;
    LPAsomaBarraVista *_vista;
    NSTimer *_queda;
    BOOL _yendose;
}

- (instancetype)initEn:(UIView *)pantalla puede:(BOOL (^)(void))puede {
    self = [super init];
    _pantalla = pantalla;
    _puede = [puede copy];
    _datos = [[LPBarraDatos alloc] init];
    _toque = [[LPToque alloc] init];
    __weak LPAsomaBarra *yo = self;
    _toque.alTocar = ^{
        [yo tocada];
    };
    _datos.alCambiar = ^{
        [yo cambiada];
    };
    [pantalla addGestureRecognizer:_toque];
    return self;
}

- (void)cambiada {
    [_vista setNeedsLayout];
}

- (void)tocada {
    UIView *pantalla = _pantalla;
    if (pantalla == nil || !_puede()) {
        return;
    }
    [_queda invalidate];
    __weak LPAsomaBarra *yo = self;
    _queda = [NSTimer scheduledTimerWithTimeInterval:LP_BARRA_JUEGO_QUEDA_MS / 1000 repeats:NO block:^(NSTimer *reloj) {
        [yo irse];
    }];
    if (_vista != nil && !_yendose) {
        return; /* ya está: solo se queda más */
    }
    [_vista removeFromSuperview];
    _yendose = NO;
    [_datos empezar];
    _vista = [[LPAsomaBarraVista alloc] initConDatos:_datos];
    _vista.frame = pantalla.bounds;
    [pantalla addSubview:_vista];
    [_vista layoutIfNeeded];
    [_vista entrar];
}

- (void)irse {
    LPAsomaBarraVista *vista = _vista;
    _yendose = YES;
    __weak LPAsomaBarra *yo = self;
    [vista irse:^{
        [yo ida:vista];
    }];
}

- (void)ida:(LPAsomaBarraVista *)vista {
    if (vista == _vista) {
        [self quitar];
    }
}

- (void)quitar {
    [_queda invalidate];
    _queda = nil;
    [_vista removeFromSuperview];
    _vista = nil;
    _yendose = NO;
    [_datos parar];
}

+ (void)verSiSePideEn:(UINavigationController *)navegacion {
    NSString *que = [[NSUserDefaults standardUserDefaults] stringForKey:@"LPAsoma"];
    if (que == nil) {
        return;
    }
    UIViewController *fondo = [[UIViewController alloc] init];
    fondo.view.backgroundColor = [UIColor grayColor]; /* donde iría el vídeo */
    UIView *pantalla = fondo.view;
    dispatch_block_t paso;
    if ([que isEqualToString:@"barra"]) {
        LPAsomaBarraVista *barra = [[LPAsomaBarraVista alloc] initConDatos:[[LPBarraDatos alloc] init]];
        barra.frame = pantalla.bounds;
        [pantalla addSubview:barra];
        paso = ^{
            [barra layoutIfNeeded];
            [barra entrar];
        };
    } else {
        LPVolumenVista *volumen = [[LPVolumenVista alloc] initWithFrame:pantalla.bounds];
        [volumen poner:0.7f];
        [pantalla addSubview:volumen];
        paso = [que isEqualToString:@"volumen-sale"] ? ^{
            [volumen layoutIfNeeded];
            [volumen irse:nil];
        } : ^{
            [volumen entrar];
        };
    }
    if ([[NSUserDefaults standardUserDefaults] stringForKey:@"LPLaboratorio"] == nil) {
        if (![que isEqualToString:@"volumen-sale"]) {
            dispatch_async(dispatch_get_main_queue(), paso);
        }
    } else {
        [[NSNotificationCenter defaultCenter] addObserverForName:LPLaboratorioRelojParado object:nil queue:nil
                                                      usingBlock:^(NSNotification *aviso) {
            paso();
        }];
    }
    [navegacion pushViewController:fondo animated:NO];
}

@end

static void *LPVolumenOido = &LPVolumenOido;

@implementation LPVolumen {
    __weak UIWindow *_ventana;
    MPVolumeView *_sistema; /* puesta fuera de la pantalla, iOS no enseña la suya */
    LPVolumenVista *_vista;
    NSTimer *_queda;
    BOOL _yendose;
}

+ (void)empezarEn:(UIWindow *)ventana {
    static LPVolumen *unico;
    if (ventana == nil || unico != nil) {
        return;
    }
    unico = [[LPVolumen alloc] init];
    unico->_ventana = ventana;
    unico->_sistema = [[MPVolumeView alloc] initWithFrame:CGRectMake(-2000, -2000, 100, 40)];
    unico->_sistema.userInteractionEnabled = NO;
    [ventana addSubview:unico->_sistema];
    [[AVAudioSession sharedInstance] addObserver:unico forKeyPath:@"outputVolume" options:NSKeyValueObservingOptionNew
                                         context:LPVolumenOido];
}

/* La sesión de sonido no se toca: es del motor y de LPSonido. ❌ Sin probar: iOS solo avisa del volumen con ella en
 * marcha, que es desde el primer sonido o desde que hay juego. */
- (void)observeValueForKeyPath:(NSString *)campo ofObject:(id)quien change:(NSDictionary *)cambio context:(void *)contexto {
    if (contexto != LPVolumenOido) {
        [super observeValueForKeyPath:campo ofObject:quien change:cambio context:contexto];
        return;
    }
    const float volumen = [cambio[NSKeyValueChangeNewKey] floatValue];
    dispatch_async(dispatch_get_main_queue(), ^{
        [self cambiado:volumen];
    });
}

- (void)cambiado:(float)volumen {
    UIWindow *ventana = _ventana;
    if (ventana == nil || [UIApplication sharedApplication].applicationState != UIApplicationStateActive) {
        return;
    }
    [_queda invalidate];
    __weak LPVolumen *yo = self;
    _queda = [NSTimer scheduledTimerWithTimeInterval:LP_VOLUMEN_QUEDA_MS / 1000 repeats:NO block:^(NSTimer *reloj) {
        [yo irse];
    }];
    if (_vista != nil && !_yendose) {
        [_vista poner:volumen]; /* [APROX] ya puesta: el círculo salta a su sitio */
        [ventana bringSubviewToFront:_vista];
        return;
    }
    [_vista removeFromSuperview];
    _yendose = NO;
    _vista = [[LPVolumenVista alloc] initWithFrame:ventana.bounds];
    [_vista poner:volumen];
    [ventana addSubview:_vista];
    [_vista entrar];
}

- (void)irse {
    LPVolumenVista *vista = _vista;
    _yendose = YES;
    __weak LPVolumen *yo = self;
    [vista irse:^{
        [yo ida:vista];
    }];
}

- (void)ida:(LPVolumenVista *)vista {
    if (vista == _vista) {
        [_vista removeFromSuperview];
        _vista = nil;
        _yendose = NO;
    }
}

@end
