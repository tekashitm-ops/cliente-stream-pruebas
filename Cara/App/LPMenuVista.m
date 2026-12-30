#import "LPMenuVista.h"
#import "LPAjustesValores.h"
#import "LPBarraDatos.h"
#import "LPMando.h"
#import "LPMenuEscena.h"
#import "LPPiezas.h"
#import "LPSonido.h"
#import "LPTexto.h"
#import "lp_movimiento.h"

#import <QuartzCore/QuartzCore.h>

static const double LPCadaFotograma = 1000.0 / 60;
static NSString * const LPAlLado = @"transform.translation.x";
static NSString * const LPAbajo = @"transform.translation.y";

/* El primer fotograma en que ya no se mueve nada. */
static double LPDura(BOOL (^fin)(double ms)) {
    double ms = 0;
    while (ms < 2000 && !fin(ms)) {
        ms += LPCadaFotograma;
    }
    return ms;
}

typedef NS_ENUM(NSInteger, LPMenuPaso) {
    LPMenuQuieto,
    LPMenuEntra,
    LPMenuPanel,       /* del menú a un panel */
    LPMenuVuelve,      /* del panel al menú */
    LPMenuFocoArriba,
    LPMenuFocoAbajo,
    LPMenuTopeArriba,  /* se pulsa y ya no hay más: el foco se queda */
    LPMenuTopeAbajo
};

/* El contenido del menú o de un panel. Al pasar de uno a otro hay dos a la vez. */
@interface LPMenuHoja : NSObject
@property (nonatomic, readonly) CALayer *caja;     /* se enciende, se apaga y se desliza */
@property (nonatomic, readonly) CALayer *lista;    /* sube y baja dentro de ella */
@property (nonatomic, readonly) CALayer *fondos, *velo, *luz, *anillo, *piezas, *caratula;
@property (nonatomic, readonly) CAGradientLayer *destello, *fundido;
@property (nonatomic, readonly) CAGradientLayer *rayo; /* la luz que cruza, dentro de «luz», que la recorta */
@end

@implementation LPMenuHoja

- (instancetype)init {
    self = [super init];
    _caja = [CALayer layer];
    _lista = [CALayer layer];
    _fondos = [CALayer layer];
    _velo = [CALayer layer];
    _luz = [CALayer layer];
    _rayo = [CAGradientLayer layer];
    _destello = [CAGradientLayer layer];
    _anillo = [CALayer layer];
    _piezas = [CALayer layer];
    _caratula = [CALayer layer];
    _fundido = [CAGradientLayer layer];
    _luz.masksToBounds = YES;
    _rayo.startPoint = CGPointMake(0, 0.5);
    _rayo.endPoint = CGPointMake(1, 0.5);
    [_luz addSublayer:_rayo];
    _destello.masksToBounds = YES;
    _destello.opacity = 0;
    _velo.backgroundColor = UIColor.whiteColor.CGColor;
    _velo.opacity = (float)lp_me_foco_velo();
    _caratula.masksToBounds = YES;
    _caratula.contentsGravity = kCAGravityResizeAspectFill;
    _caratula.minificationFilter = kCAFilterTrilinear; /* se encoge más de cinco veces: sin esto, bordes dentados */
    [_caja addSublayer:_lista];
    for (CALayer *capa in @[_fondos, _velo, _luz, _destello, _anillo, _piezas, _caratula]) {
        [_lista addSublayer:capa];
    }
    return self;
}

@end

@interface LPMenuVista () <CAAnimationDelegate, UIGestureRecognizerDelegate>
@end

@implementation LPMenuVista {
    void (^_alElegir)(lp_mn_suceso);
    LPBarraDatos *_datosBarra;
    lp_me_datos _datos;
    lp_me_escena _escena;
    lp_lienzo _lienzo;
    CGFloat _puntos;    /* de pantalla por cada uno del lienzo */
    BOOL _pintada;      /* la escena está puesta con el tamaño de ahora */
    BOOL _sucia;        /* hay algo que repintar */
    LPMenuPaso _paso;   /* el movimiento que toca al repintar */
    CGSize _medida;
    UIEdgeInsets _seguro;
    double _sube;       /* lo que la lista está subida, en puntos del lienzo */
    double _subeAntes;  /* igual, al empezar a arrastrarla */
    BOOL _arrastraBrillo; /* lo que se arrastra es el tirador, y no la lista */
    CFTimeInterval _seToca; /* hasta esta hora no se ve lo que hay que tocar */
    NSUInteger _turno;  /* para saber si lo que acaba es lo último que se pidió */

    CALayer *_panel;
    CAGradientLayer *_fondo;
    CALayer *_contenido;
    CALayer *_barra;
    LPMenuHoja *_hoja;
    LPMenuHoja *_vieja;
    UIView *_toques;
    NSMutableArray<UIButton *> *_botones;
    UIImage *_anillo;
    CGSize _anilloDe;
}

- (instancetype)initConAlElegir:(void (^)(lp_mn_suceso))alElegir {
    self = [super initWithFrame:CGRectZero];
    _alElegir = [alElegir copy];
    self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _botones = [NSMutableArray array];
    _panel = [CALayer layer];
    _fondo = [CAGradientLayer layer];
    _contenido = [CALayer layer];
    _barra = [CALayer layer];
    [self.layer addSublayer:_panel];
    [_panel addSublayer:_fondo];
    [_panel addSublayer:_contenido];
    [_contenido addSublayer:_barra];
    _toques = [[UIView alloc] init];
    [self addSubview:_toques];

    UIPanGestureRecognizer *arrastre = [[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(arrastrar:)];
    arrastre.maximumNumberOfTouches = 1;
    arrastre.delegate = self; /* si no, iOS se lo pregunta a la vista tocada, que es la de los botones */
    [self addGestureRecognizer:arrastre];

    _datosBarra = [[LPBarraDatos alloc] init];
    __weak LPMenuVista *yo = self;
    _datosBarra.alCambiar = ^{
        [yo repintarCon:LPMenuQuieto];
    };
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(otroBrillo)
                                                 name:UIScreenBrightnessDidChangeNotification object:nil];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(alVolver)
                                                 name:UIApplicationWillEnterForegroundNotification object:nil];
    return self;
}

- (void)dealloc {
    [_datosBarra parar];
}

#pragma mark - Lo que se le pide

- (void)poner:(const lp_mn_vista *)vista {
    LPMenuPaso paso = LPMenuQuieto;
    if (!_abierta) {
        paso = LPMenuEntra;
    } else if (vista->vez != _datos.vista.vez) {
        paso = vista->titulo != NULL ? LPMenuPanel : LPMenuVuelve;
    }
    if (paso != LPMenuQuieto || _datos.foco >= vista->n) {
        _datos.foco = vista->foco;
    }
    _datos.vista = *vista;
    _abierta = YES;
    if (paso == LPMenuEntra) {
        _turno++; /* si se estaba yendo, ya no */
        _datos.brillo = UIScreen.mainScreen.brightness;
        [_datosBarra empezar];
    }
    [self repintarCon:paso];
}

- (void)mover:(lp_dir)direccion {
    size_t nuevo = lp_foco_mover(_datos.foco, _datos.vista.n, 1, direccion);
    if (!_abierta || nuevo >= _datos.vista.n) {
        return;
    }
    if (LPMando.repitiendo && nuevo == _datos.foco && (direccion == LP_DIR_ARRIBA || direccion == LP_DIR_ABAJO)) {
        return; /* [APROX] sin fuente: mantenida en el tope, no parpadea a cada paso */
    }
    if (nuevo == _datos.foco) {
        if (direccion == LP_DIR_ARRIBA || direccion == LP_DIR_ABAJO) {
            [self repintarCon:direccion == LP_DIR_ABAJO ? LPMenuTopeAbajo : LPMenuTopeArriba];
        } else if (_datos.vista.botones[_datos.foco].tipo == LP_MN_BARRA) {
            const double antes = [self brilloQueSeVe], valor = _datos.brillo;
            [self ponerBrillo:lp_aj_brillo(_datos.brillo, direccion == LP_DIR_DERECHA ? 1 : -1)];
            [LPSonido suena:_datos.brillo != valor ? LP_SO_DESLIZA : LP_SO_NADA]; /* cada pulsación, aunque el paso sea corto */
            [self moverTiradorDesde:antes];
        }
        return;
    }
    LPMenuPaso paso = nuevo > _datos.foco ? LPMenuFocoAbajo : LPMenuFocoArriba;
    _datos.foco = nuevo;
    [LPSonido suena:LP_SO_MOVER];
    [self repintarCon:paso];
}

- (void)aceptar {
    if (_abierta && _datos.foco < _datos.vista.n) {
        _alElegir(_datos.vista.botones[_datos.foco].suceso);
    }
}

- (void)irse:(void (^)(void))alAcabar {
    NSUInteger turno = ++_turno;
    _abierta = NO;
    [_datosBarra parar];
    __weak LPMenuVista *yo = self;
    [CATransaction begin];
    [CATransaction setCompletionBlock:^{
        LPMenuVista *vista = yo;
        if (vista != nil && vista->_turno == turno) {
            [vista vaciar];
            alAcabar();
        }
    }];
    [self animarPanel:NO];
    [CATransaction commit];
}

- (void)quitar {
    _turno++;
    _abierta = NO;
    [_datosBarra parar];
    [self vaciar];
    [self removeFromSuperview];
}

/* Cerrado no guarda ni una capa pintada. */
- (void)vaciar {
    [_hoja.caja removeFromSuperlayer];
    [_vieja.caja removeFromSuperlayer];
    _hoja = nil;
    _vieja = nil;
    _barra.sublayers = nil;
    _pintada = NO;
    _paso = LPMenuQuieto;
}

- (BOOL)enElPanel:(CGPoint)punto {
    return _pintada && punto.x >= _escena.panel_x * _puntos;
}

#pragma mark - Cuándo se pinta

/* Se pinta al colocar: al abrir, la vista aún no sabe su tamaño ni su zona segura. */
- (void)repintarCon:(LPMenuPaso)paso {
    if (!_abierta) {
        return;
    }
    _sucia = YES;
    if (paso != LPMenuQuieto && _paso != LPMenuEntra) {
        _paso = paso;
    }
    [self setNeedsLayout];
    if (self.window != nil && paso != LPMenuQuieto) {
        [self layoutIfNeeded]; /* el movimiento empieza ya */
    }
}

- (void)safeAreaInsetsDidChange {
    [super safeAreaInsetsDidChange];
    [self setNeedsLayout];
}

- (void)didMoveToWindow {
    [super didMoveToWindow];
    if (self.window == nil) {
        [_datosBarra parar];
        [_hoja.rayo removeAllAnimations];
    } else if (_abierta) {
        [_datosBarra empezar];
        [self programarLuz:YES];
        [self setNeedsLayout];
    }
}

- (void)layoutSubviews {
    [super layoutSubviews];
    if (self.window == nil || !_abierta) {
        return;
    }
    if (!CGSizeEqualToSize(_medida, self.bounds.size) || !UIEdgeInsetsEqualToEdgeInsets(_seguro, self.safeAreaInsets)) {
        _medida = self.bounds.size;
        _seguro = self.safeAreaInsets;
        _pintada = NO;
        if (_paso == LPMenuQuieto && [_panel animationForKey:LPAlLado] != nil) {
            _paso = LPMenuEntra; /* el borde ya no está donde se calculó: sigue desde donde vaya */
        }
    }
    if (_sucia || !_pintada) {
        [self repintar];
    }
}

- (CGFloat)escala {
    CGFloat escala = self.traitCollection.displayScale;
    return escala > 0 ? escala : 1;
}

static double LPMedir(void *quien, const char *texto, double mayuscula, lp_es_letra letra) {
    return [LPTexto ancho:@(texto) ?: @"" mayuscula:mayuscula letra:letra];
}

static BOOL LPMismaCaja(const lp_me_caja *a, const lp_me_caja *b) {
    return a->hay == b->hay && a->x == b->x && a->y == b->y && a->ancho == b->ancho && a->alto == b->alto;
}

- (void)repintar {
    lp_margenes margenes = { _seguro.left, _seguro.top, _seguro.right, _seguro.bottom };
    if (!lp_es_lienzo(_medida.width, _medida.height, margenes, &_lienzo)) {
        return;
    }
    LPMenuPaso paso = _paso;
    _paso = LPMenuQuieto;
    _sucia = NO;
    _puntos = _lienzo.escala;
    [_datosBarra ponerEn:&_datos.barra];
    lp_me_nombrar(_datos.pc, _pc.UTF8String);
    lp_me_nombrar(_datos.juego, _juego.UTF8String);
    _datos.caratula = _caratula != nil;
    static lp_me_escena nueva, antes; /* grandes para la pila; todo esto va en el hilo principal */
    lp_me_componer(&_datos, &_lienzo, _puntos, LPMedir, NULL, &nueva);

    antes = _escena;
    const BOOL corre = _pintada && paso == LPMenuQuieto && lp_me_interruptor_cambia(&antes, &nueva);
    const BOOL otraHoja = _hoja == nil || paso == LPMenuEntra || paso == LPMenuPanel || paso == LPMenuVuelve;
    const BOOL otroFoco = otraHoja || !_pintada || !LPMismaCaja(&_escena.foco, &nueva.foco);
    const BOOL otraSubida = otroFoco || _escena.tope != nueva.tope;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    if (!_pintada) {
        [self ponerPanel:&nueva];
    }
    if (!_pintada || _barra.sublayers.count == 0 || !lp_me_barra_igual(&_escena, &nueva)) {
        [LPPiezas poner:nueva.barra cuantas:nueva.barra_n en:_barra antes:_pintada ? antes.barra : NULL cuantas:antes.barra_n
                 puntos:_puntos escala:[self escala]];
    }
    if (otraHoja) {
        [_vieja.caja removeFromSuperlayer];
        _vieja = _hoja;
        if (paso == LPMenuEntra) {
            [_vieja.caja removeFromSuperlayer];
            _vieja = nil;
        }
        _hoja = [[LPMenuHoja alloc] init];
        [_contenido addSublayer:_hoja.caja];
    }
    if (otraHoja || !_pintada) {
        [self ajustar:_hoja.caja];
        [self ajustar:_hoja.lista];
    }
    if (otraHoja || !_pintada || !lp_me_igual(&_escena, &nueva)) {
        const BOOL sigue = _pintada && !otraHoja;
        [LPPiezas poner:nueva.fondos cuantas:nueva.fondos_n en:_hoja.fondos antes:sigue ? antes.fondos : NULL
                cuantas:antes.fondos_n puntos:_puntos escala:[self escala]];
        [LPPiezas poner:nueva.piezas cuantas:nueva.piezas_n en:_hoja.piezas antes:sigue ? antes.piezas : NULL
                cuantas:antes.piezas_n puntos:_puntos escala:[self escala]];
        [self ponerCaratula:&nueva.caratula];
    }
    double subeAntes = otraHoja ? nueva.sube : [self subeAhora];
    if (otroFoco) {
        [self ponerFoco:&nueva];
        _sube = nueva.sube;
    }
    _escena = nueva;
    _pintada = YES;
    if (otraSubida) {
        [self ponerSube];
    }
    if (corre && !otraHoja) {
        [self animarInterruptorDesde:&antes];
    }
    [CATransaction commit];
    [self ponerBotones];

    switch (paso) {
        case LPMenuQuieto:     break;
        case LPMenuEntra:      [self animarPanel:YES]; break;
        case LPMenuPanel:      [self animarHoja:YES]; break;
        case LPMenuVuelve:     [self animarHoja:NO]; break;
        case LPMenuFocoArriba:
        case LPMenuFocoAbajo:
            [self animarFoco:paso == LPMenuFocoAbajo alTope:NO];
            [self animarSubida:subeAntes];
            break;
        case LPMenuTopeArriba:
        case LPMenuTopeAbajo:  [self animarFoco:paso == LPMenuTopeAbajo alTope:YES]; break;
    }
}

#pragma mark - Las piezas

- (CGRect)marco:(lp_me_caja)caja {
    return CGRectMake(caja.x * _puntos, caja.y * _puntos, caja.ancho * _puntos, caja.alto * _puntos);
}

/* Del tamaño de la vista. Sin «frame»: estas capas pueden estar corridas. */
- (void)ajustar:(CALayer *)capa {
    capa.bounds = (CGRect){ CGPointZero, _medida };
    capa.position = CGPointMake(_medida.width / 2, _medida.height / 2);
}

- (void)ponerPanel:(const lp_me_escena *)escena {
    for (CALayer *capa in @[_panel, _contenido, _barra]) {
        [self ajustar:capa];
    }
    _toques.frame = self.bounds;
    _fondo.frame = CGRectMake(escena->panel_x * _puntos, 0, escena->panel_ancho * _puntos, _medida.height);
    NSMutableArray *colores = [NSMutableArray array];
    for (int i = 0; i < 3; i++) {
        [colores addObject:(id)LPColor(escena->panel_colores[i], escena->panel_alfa).CGColor];
    }
    _fondo.colors = colores;
}

- (void)ponerCaratula:(const lp_me_caja *)caja {
    _hoja.caratula.hidden = !caja->hay;
    _hoja.caratula.frame = [self marco:*caja];
    _hoja.caratula.cornerRadius = caja->radio * _puntos;
    _hoja.caratula.contents = caja->hay ? (__bridge id)_caratula.CGImage : nil;
}

- (void)ponerFoco:(const lp_me_escena *)escena {
    const lp_me_caja *foco = &escena->foco;
    const BOOL brilla = foco->hay && escena->foco_brilla;
    [_hoja.destello removeAllAnimations];
    [_hoja.anillo removeAllAnimations];
    [_hoja.rayo removeAllAnimations];
    _hoja.velo.hidden = !brilla;
    _hoja.luz.hidden = !brilla;
    _hoja.destello.hidden = !brilla;
    _hoja.anillo.hidden = !foco->hay;
    if (!foco->hay) {
        return;
    }
    _hoja.velo.frame = [self marco:*foco];
    _hoja.velo.cornerRadius = foco->radio * _puntos;
    lp_me_destello piel = lp_me_destello_piel();
    NSMutableArray *colores = [NSMutableArray array], *sitios = [NSMutableArray array];
    for (int i = 0; i < LP_ME_DESTELLO; i++) {
        [colores addObject:(id)LPColor(piel.color, piel.alfas[i]).CGColor];
        [sitios addObject:@(piel.sitios[i])];
    }
    _hoja.destello.frame = _hoja.velo.frame;
    _hoja.destello.cornerRadius = piel.radio * _puntos;
    _hoja.destello.colors = colores;
    _hoja.destello.locations = sitios;

    /* Dos tarjetas de ancho, y en reposo fuera, a la izquierda. */
    const lp_me_luz luz = lp_me_luz_piel();
    const CGSize talla = _hoja.velo.bounds.size;
    id apagado = (id)LPColor(luz.color, 0).CGColor;
    _hoja.luz.frame = _hoja.velo.frame;
    _hoja.luz.cornerRadius = _hoja.velo.cornerRadius;
    _hoja.rayo.frame = CGRectMake((lp_luz_cruza(0) - 1) * talla.width, 0, 2 * talla.width, talla.height);
    _hoja.rayo.colors = @[apagado, (id)LPColor(luz.color, luz.alfa).CGColor, apagado];
    [self programarLuz:YES];

    lp_me_caja caja = lp_me_anillo(foco);
    CGFloat escala = [self escala];
    UIImage *imagen = [self anillo:&caja escala:escala];
    _hoja.anillo.contents = (__bridge id)imagen.CGImage;
    _hoja.anillo.contentsScale = escala;
    _hoja.anillo.frame = (CGRect){ { caja.x * _puntos, caja.y * _puntos }, imagen.size };
}

/* Todas las tarjetas miden lo mismo: casi siempre vale el de antes. */
- (UIImage *)anillo:(const lp_me_caja *)caja escala:(CGFloat)escala {
    const size_t ancho = (size_t)ceil(caja->ancho * _puntos * escala), alto = (size_t)ceil(caja->alto * _puntos * escala);
    if (_anillo != nil && CGSizeEqualToSize(_anilloDe, CGSizeMake(ancho, alto))) {
        return _anillo;
    }
    NSMutableData *pixeles = [NSMutableData dataWithLength:ancho * alto * 4];
    lp_me_anillo_pintar(pixeles.mutableBytes, ancho, alto, caja, _puntos * escala);
    CGDataProviderRef origen = CGDataProviderCreateWithCFData((__bridge CFDataRef)pixeles);
    CGColorSpaceRef espacio = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGImageRef imagen = CGImageCreate(ancho, alto, 8, 32, ancho * 4, espacio, (CGBitmapInfo)kCGImageAlphaPremultipliedLast,
                                      origen, NULL, true, kCGRenderingIntentDefault);
    _anillo = [UIImage imageWithCGImage:imagen scale:escala orientation:UIImageOrientationUp];
    _anilloDe = CGSizeMake(ancho, alto);
    CGImageRelease(imagen);
    CGDataProviderRelease(origen);
    CGColorSpaceRelease(espacio);
    return _anillo;
}

#pragma mark - La lista, subida

- (double)subeAhora {
    CALayer *ahora = [_hoja.lista animationForKey:LPAbajo] != nil ? _hoja.lista.presentationLayer : nil;
    return ahora != nil && _puntos > 0 ? -[[ahora valueForKeyPath:LPAbajo] doubleValue] / _puntos : _sube;
}

- (NSArray *)fundidoCon:(double)sube {
    double sitios[LP_ME_FUNDIDO], alfas[LP_ME_FUNDIDO];
    lp_me_fundido(&_escena, &_lienzo, sube, sitios, alfas);
    NSMutableArray *colores = [NSMutableArray arrayWithCapacity:LP_ME_FUNDIDO];
    for (int i = 0; i < LP_ME_FUNDIDO; i++) {
        [colores addObject:(id)[UIColor colorWithWhite:0 alpha:alfas[i]].CGColor];
    }
    return colores;
}

/* El fundido no sube con la lista. Si cabe entera, no hay. */
- (void)ponerSube {
    _sube = MIN(MAX(_sube, 0), _escena.tope);
    [_hoja.lista removeAnimationForKey:LPAbajo];
    [_hoja.fundido removeAllAnimations];
    [_hoja.lista setValue:@(-_sube * _puntos) forKeyPath:LPAbajo];
    if (_escena.tope > 0) {
        double sitios[LP_ME_FUNDIDO], alfas[LP_ME_FUNDIDO];
        lp_me_fundido(&_escena, &_lienzo, _sube, sitios, alfas);
        NSMutableArray *donde = [NSMutableArray arrayWithCapacity:LP_ME_FUNDIDO];
        for (int i = 0; i < LP_ME_FUNDIDO; i++) {
            [donde addObject:@(sitios[i] / _lienzo.alto)];
        }
        _hoja.fundido.frame = (CGRect){ CGPointZero, _medida };
        _hoja.fundido.locations = donde;
        _hoja.fundido.colors = [self fundidoCon:_sube];
    }
    _hoja.caja.mask = _escena.tope > 0 ? _hoja.fundido : nil;
    _toques.bounds = CGRectMake(0, _sube * _puntos, _medida.width, _medida.height);
}

#pragma mark - El brillo

/* El sistema puede tardar en decirlo: se pinta lo pedido. */
- (void)ponerBrillo:(double)valor {
    [LPSonido suena:lp_so_barra(_datos.brillo, valor)];
    _datos.brillo = valor;
    UIScreen.mainScreen.brightness = valor;
    [self repintarCon:LPMenuQuieto];
    [self layoutIfNeeded];
}

/* Desde fuera: el centro de control, o el brillo automático. */
- (void)otroBrillo {
    if (_abierta && fabs(UIScreen.mainScreen.brightness - _datos.brillo) > 0.01) {
        _datos.brillo = UIScreen.mainScreen.brightness;
        [self repintarCon:LPMenuQuieto];
    }
}

- (CALayer *)pieza:(size_t)cual {
    return cual < _hoja.piezas.sublayers.count ? _hoja.piezas.sublayers[cual] : nil;
}

/* A medio camino, donde va el tirador. */
- (double)brilloQueSeVe {
    CALayer *tirador = _escena.brillo.hay ? [self pieza:_escena.brillo_pieza + 1] : nil;
    if ([tirador animationForKey:LPAlLado] == nil) {
        return _datos.brillo;
    }
    const double corrido = [[tirador.presentationLayer valueForKeyPath:LPAlLado] doubleValue] / _puntos;
    return _datos.brillo + corrido / _escena.brillo.ancho;
}

- (void)moverTiradorDesde:(double)antes {
    if (!_pintada || !_escena.brillo.hay) {
        return;
    }
    CALayer *lleno = [self pieza:_escena.brillo_pieza], *tirador = [self pieza:_escena.brillo_pieza + 1];
    const double falta = (antes - _datos.brillo) * _escena.brillo.ancho * _puntos;
    const double ancho = lleno.bounds.size.width, minimo = lleno.bounds.size.height;
    const CFTimeInterval hora = [self hora];
    const double dura = LPDura(^BOOL(double ms) {
        return lp_me_brillo_paso(ms) >= 1;
    });
    [self mover:tirador campo:LPAlLado desde:0 hasta:dura hora:hora valores:^id(double ms) {
        return @(falta * (1 - lp_me_brillo_paso(ms)));
    }];
    [self mover:lleno campo:@"bounds.size.width" desde:0 hasta:dura hora:hora valores:^id(double ms) {
        return @(MAX(ancho + falta * (1 - lp_me_brillo_paso(ms)), minimo));
    }];
    /* Crece desde el centro: se corre la mitad para que la izquierda no se mueva. */
    [self mover:lleno campo:LPAlLado desde:0 hasta:dura hora:hora valores:^id(double ms) {
        return @((MAX(ancho + falta * (1 - lp_me_brillo_paso(ms)), minimo) - ancho) / 2);
    }];
}

/* Con el dedo. [APROX] sin inercia: la fuente no se toca con el dedo en ningún vídeo. */
- (void)arrastrar:(UIPanGestureRecognizer *)gesto {
    if (!_abierta || !_pintada) {
        return;
    }
    if (_arrastraBrillo) {
        [self ponerBrillo:lp_me_brillo_en(&_escena, [gesto locationInView:self].x / _puntos)];
        return;
    }
    if (gesto.state == UIGestureRecognizerStateBegan) {
        _subeAntes = [self subeAhora];
    }
    _sube = _subeAntes - [gesto translationInView:self].y / _puntos;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [self ponerSube];
    [CATransaction commit];
}

/* De lado en la tarjeta del brillo, el tirador; lo demás, la lista. */
- (BOOL)gestureRecognizerShouldBegin:(UIPanGestureRecognizer *)gesto {
    if (!_abierta || !_pintada) {
        return NO;
    }
    const CGPoint donde = [gesto locationInView:self], movido = [gesto translationInView:self];
    _arrastraBrillo = fabs(movido.x) > fabs(movido.y) &&
        lp_me_en_el_brillo(&_escena, _sube, (donde.x - movido.x) / _puntos, (donde.y - movido.y) / _puntos);
    return _arrastraBrillo || (_escena.tope > 0 && [self enElPanel:donde]);
}

#pragma mark - Lo que se toca

/* Botones transparentes encima de lo pintado: dan el toque, y a VoiceOver el nombre. */
- (void)ponerBotones {
    while (_botones.count > _escena.toques_n) {
        [_botones.lastObject removeFromSuperview];
        [_botones removeLastObject];
    }
    while (_botones.count < _escena.toques_n) {
        UIButton *boton = [UIButton buttonWithType:UIButtonTypeCustom];
        boton.tag = (NSInteger)_botones.count;
        [boton addTarget:self action:@selector(tocado:con:) forControlEvents:UIControlEventTouchUpInside];
        [_toques addSubview:boton];
        [_botones addObject:boton];
    }
    for (NSUInteger i = 0; i < _botones.count; i++) {
        const lp_me_toque *toque = &_escena.toques[i];
        _botones[i].frame = [self marco:(lp_me_caja){ true, toque->x, toque->y, toque->ancho, toque->alto, 0 }];
        _botones[i].accessibilityLabel = @(toque->nombre);
        _botones[i].accessibilityTraits = UIAccessibilityTraitButton | (toque->puesto ? UIAccessibilityTraitSelected : 0)
            | (toque->apagado ? UIAccessibilityTraitNotEnabled : 0);
    }
}

- (void)tocado:(UIButton *)boton con:(UIEvent *)toque {
    NSUInteger i = (NSUInteger)boton.tag;
    if (!_abierta || i >= _escena.toques_n || [self hora] < _seToca) {
        return;
    }
    size_t cual = _escena.toques[i].indice;
    if (cual < _datos.vista.n && _datos.vista.botones[cual].tipo == LP_MN_BARRA) {
        UITouch *dedo = [toque touchesForView:boton].anyObject;
        if (dedo != nil) { /* VoiceOver no dice dónde */
            [self ponerBrillo:lp_me_brillo_en(&_escena, [dedo locationInView:self].x / _puntos)];
        }
        return;
    }
    _alElegir(cual < _datos.vista.n ? _datos.vista.botones[cual].suceso : LP_MN_ATRAS);
}

#pragma mark - Lo que se mueve

/* La hora de estas capas, que con el reloj del laboratorio parado no corre. */
- (CFTimeInterval)hora {
    return [self.layer convertTime:CACurrentMediaTime() fromLayer:nil];
}

/* De «desde» a «hasta», en milisegundos del movimiento, un valor por fotograma. Al acabar se quita sola y queda lo que
 * diga la capa: hay que dejarla antes en el valor final. */
- (void)mover:(CALayer *)capa campo:(NSString *)campo desde:(double)desde hasta:(double)hasta hora:(CFTimeInterval)hora
       valores:(id (^)(double ms))valor {
    [capa removeAnimationForKey:campo];
    if (hasta <= desde) {
        return;
    }
    const NSUInteger n = (NSUInteger)ceil((hasta - desde) / LPCadaFotograma);
    NSMutableArray *valores = [NSMutableArray arrayWithCapacity:n + 1];
    NSMutableArray<NSNumber *> *cuando = [NSMutableArray arrayWithCapacity:n + 1];
    for (NSUInteger i = 0; i <= n; i++) {
        double ms = MIN(desde + i * LPCadaFotograma, hasta);
        [valores addObject:valor(ms)];
        [cuando addObject:@((ms - desde) / (hasta - desde))];
    }
    CAKeyframeAnimation *animacion = [CAKeyframeAnimation animationWithKeyPath:campo];
    animacion.values = valores;
    animacion.keyTimes = cuando;
    animacion.calculationMode = kCAAnimationLinear;
    animacion.duration = (hasta - desde) / 1000;
    animacion.beginTime = hora;
    animacion.fillMode = kCAFillModeBoth;
    [capa addAnimation:animacion forKey:campo];
}

/* Deja puesto el valor final, sin que Core Animation lo mueva por su cuenta. */
static void LPDejar(CALayer *capa, NSString *campo, double valor) {
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [capa setValue:@(valor) forKeyPath:campo];
    [CATransaction commit];
}

/* El panel entra o se va. A medio camino, da la vuelta desde donde esté y sin que el contenido salte. */
- (void)animarPanel:(BOOL)entra {
    if (!_pintada) {
        return;
    }
    const double ancho = _escena.panel_ancho * _puntos;
    /* Lo que se ve ahora mismo, si hay algo a medias; si no, los extremos. */
    CALayer *panel = nil, *contenido = nil;
    if ([_panel animationForKey:LPAlLado] != nil) {
        panel = _panel.presentationLayer;
        contenido = _contenido.presentationLayer;
    }
    const double lado = panel != nil ? [[panel valueForKeyPath:LPAlLado] doubleValue] : entra ? ancho : 0;
    const double luz = contenido != nil ? contenido.opacity : entra ? 0 : 1;

    const lp_me_escena *escena = &_escena;
    const CGFloat puntos = _puntos;
    const double desde = lp_me_desde(escena, entra, escena->panel_x + lado / puntos);
    const double dura = LPDura(^BOOL(double ms) {
        return entra ? lp_menu_entra(ms).fin : lp_menu_sale(ms).fin;
    });
    const CFTimeInterval hora = [self hora];
    _seToca = hora + MAX(lp_menu_se_ve() - desde, 0) / 1000;
    LPDejar(_panel, LPAlLado, entra ? 0 : ancho);
    LPDejar(_contenido, @"opacity", entra ? 1 : 0);
    [self mover:_panel campo:LPAlLado desde:desde hasta:dura hora:hora valores:^id(double ms) {
        double borde = (entra ? lp_menu_entra(ms) : lp_menu_sale(ms)).borde;
        return @((lp_me_borde(escena, borde) - escena->panel_x) * puntos);
    }];
    [self mover:_contenido campo:@"opacity" desde:desde hasta:dura hora:hora valores:^id(double ms) {
        return entra ? @(MAX(luz, lp_menu_entra(ms).contenido)) : @(MIN(luz, lp_menu_sale(ms).contenido));
    }];
}

/* Del menú a un panel o al revés: lo viejo se apaga donde está y lo nuevo se enciende. */
- (void)animarHoja:(BOOL)aPanel {
    const double dura = LPDura(^BOOL(double ms) {
        return aPanel ? lp_panel_entra(ms).fin : lp_panel_vuelve(ms).fin;
    });
    lp_panel_mov (*en)(double) = aPanel ? lp_panel_entra : lp_panel_vuelve;
    const CFTimeInterval hora = [self hora];
    const CGFloat puntos = _puntos;
    _seToca = hora + (aPanel ? lp_panel_se_ve() : lp_panel_vuelve_se_ve()) / 1000;
    LPMenuHoja *vieja = _vieja;
    const double luz = (vieja.caja.presentationLayer ?: vieja.caja).opacity;

    [CATransaction begin];
    __weak LPMenuVista *yo = self;
    [CATransaction setCompletionBlock:^{
        [vieja.caja removeFromSuperlayer];
        LPMenuVista *vista = yo;
        if (vista != nil && vista->_vieja == vieja) {
            vista->_vieja = nil;
        }
    }];
    LPDejar(vieja.caja, @"opacity", 0);
    [self mover:vieja.caja campo:@"opacity" desde:0 hasta:dura hora:hora valores:^id(double ms) {
        return @(luz * en(ms).viejo);
    }];
    [self mover:_hoja.caja campo:@"opacity" desde:0 hasta:dura hora:hora valores:^id(double ms) {
        return @(en(ms).nuevo);
    }];
    [self mover:_hoja.caja campo:LPAlLado desde:0 hasta:dura hora:hora valores:^id(double ms) {
        return @(en(ms).dx * puntos);
    }];
    [CATransaction commit];
}

/* El anillo viejo ya se ha ido, de golpe. En los botones blancos no hay destello, pero el anillo sale igual. */
- (void)animarFoco:(BOOL)haciaAbajo alTope:(BOOL)alTope {
    lp_foco_mov (*const en)(double) = alTope ? lp_foco_tope : lp_foco_cambia;
    const CFTimeInterval hora = [self hora];
    const CGFloat puntos = haciaAbajo ? -_puntos : _puntos; /* llega desde donde venía el foco */
    const double dura = LPDura(^BOOL(double ms) {
        return en(ms).fin;
    });
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _hoja.destello.startPoint = CGPointMake(0.5, haciaAbajo ? 0 : 1);
    _hoja.destello.endPoint = CGPointMake(0.5, haciaAbajo ? 1 : 0);
    [CATransaction commit];
    [self mover:_hoja.destello campo:@"opacity" desde:0 hasta:dura hora:hora valores:^id(double ms) {
        return @(en(ms).destello);
    }];
    [self mover:_hoja.destello campo:LPAbajo desde:0 hasta:dura hora:hora valores:^id(double ms) {
        return @(en(ms).corre * puntos);
    }];
    [self mover:_hoja.anillo campo:@"opacity" desde:0 hasta:dura hora:hora valores:^id(double ms) {
        return @(en(ms).anillo);
    }];
}

/* Ya está pintado como queda. Al apagarlo, la señal sobra: se queda encima, apagada, para verla irse con la bola. */
- (void)animarInterruptorDesde:(const lp_me_escena *)antes {
    const lp_me_escena *ahora = &_escena;
    const size_t i = ahora->interruptor;
    CALayer *fondo = [self pieza:i], *bola = [self pieza:i + 1], *senal = [self pieza:i + 2];
    if (ahora->piezas_n < antes->piezas_n) {
        lp_pieza vieja = antes->piezas[i + 2];
        vieja.x += ahora->piezas[i + 1].x - antes->piezas[i + 1].x;
        senal = [LPPiezas capa:&vieja puntos:_puntos escala:[self escala]];
        senal.opacity = 0;
        [_hoja.piezas addSublayer:senal];
    }
    const CFTimeInterval hora = [self hora];
    const CGFloat puntos = _puntos;
    const double dura = LPDura(^BOOL(double ms) {
        return lp_me_interruptor_en(antes, ahora, ms).fin;
    });
    [self mover:fondo campo:@"colors" desde:0 hasta:dura hora:hora valores:^id(double ms) {
        const lp_me_interruptor va = lp_me_interruptor_en(antes, ahora, ms);
        return @[(id)LPColor(va.fondo_color, 1).CGColor, (id)LPColor(va.fondo_hacia, 1).CGColor];
    }];
    [self mover:bola campo:@"backgroundColor" desde:0 hasta:dura hora:hora valores:^id(double ms) {
        return (id)LPColor(lp_me_interruptor_en(antes, ahora, ms).bola_color, 1).CGColor;
    }];
    [self mover:senal campo:@"opacity" desde:0 hasta:dura hora:hora valores:^id(double ms) {
        return @(lp_me_interruptor_en(antes, ahora, ms).senal);
    }];
    for (CALayer *capa in @[bola, senal]) {
        [self mover:capa campo:LPAlLado desde:0 hasta:dura hora:hora valores:^id(double ms) {
            return @(lp_me_interruptor_en(antes, ahora, ms).bola * puntos);
        }];
    }
}

/* La lista sube o baja a la vez que cambia el foco. */
- (void)animarSubida:(double)subeAntes {
    const CFTimeInterval hora = [self hora];
    const double sube = _sube;
    if (fabs(sube - subeAntes) < 0.01) {
        return;
    }
    const CGFloat puntos = _puntos;
    const double tarda = LPDura(^BOOL(double ms) {
        return fabs(lp_lista_en(subeAntes, sube, ms) - sube) < 0.01;
    });
    [self mover:_hoja.lista campo:LPAbajo desde:0 hasta:tarda hora:hora valores:^id(double ms) {
        return @(-lp_lista_en(subeAntes, sube, ms) * puntos);
    }];
    [self mover:_hoja.fundido campo:@"colors" desde:0 hasta:tarda hora:hora valores:^id(double ms) {
        return [self fundidoCon:lp_lista_en(subeAntes, sube, ms)];
    }];
}

/* La siguiente pasada de la luz por la tarjeta con foco. Hasta que le toca no hay nada que pintar. */
- (void)programarLuz:(BOOL)primera {
    if (!_abierta || self.window == nil || _hoja == nil || _hoja.luz.hidden) {
        return;
    }
    const CGFloat ancho = _hoja.luz.bounds.size.width;
    const double dura = lp_luz_dura();
    CABasicAnimation *pasada = [CABasicAnimation animationWithKeyPath:LPAlLado];
    pasada.fromValue = @0;
    pasada.toValue = @((lp_luz_cruza(dura) - lp_luz_cruza(0)) * ancho);
    pasada.duration = dura / 1000;
    pasada.beginTime = [self hora] + lp_luz_espera(primera) / 1000;
    pasada.delegate = self;
    [_hoja.rayo addAnimation:pasada forKey:LPAlLado];
}

/* Al irse la app al fondo, iOS quita la que estuviera en marcha, y sin ella no se pide ninguna más. */
- (void)alVolver {
    if ([_hoja.rayo animationForKey:LPAlLado] == nil) {
        [self programarLuz:YES];
    }
}

/* Si se ha quitado a medias, o la hoja es otra y ya tiene la suya, no se pide otra. */
- (void)animationDidStop:(CAAnimation *)pasada finished:(BOOL)entera {
    if (entera && [_hoja.rayo animationForKey:LPAlLado] == nil) {
        [self programarLuz:NO];
    }
}

@end
