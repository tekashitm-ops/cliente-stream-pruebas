#import "LPArranque.h"
#import "LPArranqueEscena.h"
#import "LPBarraDatos.h"
#import "LPFondoPagina.h"
#import "LPLaboratorio.h"
#import "LPPiezas.h"
#import "LPSonido.h"
#import "LPTexto.h"

#import <QuartzCore/QuartzCore.h>

typedef NS_ENUM(NSInteger, LPArranqueFase) {
    LPArranqueNada,
    LPArranqueLogo,
    LPArranquePagina,
    LPArranqueDespierta, /* y, al acabar de entrar, así se queda hasta que se pulse */
    LPArranqueSuelta,
    LPArranqueOrbe,
    LPArranqueApaga,
    LPArranqueApagada
};

static const CGFloat LPReducido = 4;           /* lo liso se calcula a un cuarto y se estira */
static const double LPDiscoEntero = 870;       /* ms: antes de que el círculo esté entero no se puede soltar */
static const CGFloat LPAguantaDesenfoque = 20; /* píxeles de lado del círculo desenfocado [APROX] */
static const CGFloat LPDiscoLado = 160;        /* del lienzo, con aire */
static const double LPHuecoMinimo = 150;       /* radio del hueco: hasta ahí, dentro y fuera se ve la misma página */
static const double LPAdelanta = 200;          /* ms que tarda en quitarse el orbe si se pulsa mientras se forma */
static const NSUInteger LPMuestrasLuz = 8;

static size_t LPLadoDe(lp_ar_dibujo cual) { /* píxeles: lo borroso no necesita más */
    switch (cual) {
        case LP_AR_D_MANCHA:
        case LP_AR_D_NUBE:   return 256;
        case LP_AR_D_ANILLO:
        case LP_AR_D_CORONA:
        case LP_AR_D_DENTRO: return 448;
        case LP_AR_D_GRUESO:
        case LP_AR_D_FINO:   return 1024;
        default:             return 768;
    }
}

static id LPImagen(NSData *pixeles, size_t ancho, size_t alto, CGImageAlphaInfo alfa) {
    CGDataProviderRef origen = CGDataProviderCreateWithCFData((__bridge CFDataRef)pixeles);
    CGColorSpaceRef espacio = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGImageRef imagen = CGImageCreate(ancho, alto, 8, 32, ancho * 4, espacio, (CGBitmapInfo)alfa, origen, NULL, true,
                                      kCGRenderingIntentDefault);
    CGDataProviderRelease(origen);
    CGColorSpaceRelease(espacio);
    return CFBridgingRelease(imagen);
}

static id LPDibujoDe(lp_ar_dibujo cual) {
    const size_t lado = LPLadoDe(cual);
    NSMutableData *pixeles = [NSMutableData dataWithLength:lado * lado * 4];
    lp_ar_pintar(pixeles.mutableBytes, lado, cual);
    return LPImagen(pixeles, lado, lado, kCGImageAlphaPremultipliedLast);
}

/* La capa se queda en el último valor; esto es el camino. */
static void LPMover(CALayer *capa, NSString *campo, double dura, CFTimeInterval hora, double (^valor)(double ms)) {
    [capa setValue:@(valor(dura)) forKeyPath:campo];
    if ([campo hasPrefix:@"transform"] && UIAccessibilityIsReduceMotionEnabled()) {
        return; /* «Reducir movimiento»: nada crece ni gira, y los fundidos se quedan */
    }
    LPAnimar(capa, campo, dura, hora, ^id(double ms) { return @(valor(ms)); });
}

static void LPLuz(CALayer *capa, double dura, CFTimeInterval hora, double (^valor)(double ms)) {
    LPMover(capa, @"opacity", dura, hora, valor);
}

static double LPMedir(void *quien, const char *texto, double mayuscula, lp_es_letra letra) {
    return [LPTexto ancho:@(texto) ?: @"" mayuscula:mayuscula letra:letra];
}

@implementation LPArranque {
    LPArranqueFase _fase;
    NSUInteger _vez; /* cambia con cada fase: lo que se dejó para luego en otra ya no vale */
    BOOL _enPagina;
    CFTimeInterval _desde; /* cuándo salió el logo */
    NSUInteger _aplazado; /* la vez para la que ya está pedido quitarlo */
    BOOL _pedido; /* se ha pulsado antes de tiempo */
    CFTimeInterval _hora;
    double _antes; /* apagando, los ms que aún se ve lo de debajo */
    NSString *_prueba;
    BOOL _parado; /* el reloj del laboratorio */

    lp_lienzo _lienzo;
    BOOL _colocada, _conResplandor, _conDibujos;
    dispatch_queue_t _cola;

    CALayer *_tapa;       /* la página vacía, entera */
    CALayer *_pagina;     /* y otra vez, con el hueco del orbe */
    CALayer *_inunda;     /* dentro de ella */
    CALayer *_agujero;
    CALayer *_resplandor;
    CALayer *_centro;     /* sin tamaño, en el centro del orbe: de él cuelgan los dibujos */
    NSArray<CALayer *> *_dibujos; /* por lp_ar_dibujo */
    CALayer *_vueltas;    /* lleva dentro las luces */
    CALayer *_chispas;
    CALayer *_disco, *_nitido, *_borroso;
    NSMutableArray<CALayer *> *_grupos;
    CALayer *_espera, *_trazo;

    LPBarraDatos *_barra;
    UIButton *_todo, *_menu;
}

+ (BOOL)toca {
    NSDictionary *pedidos = [[NSUserDefaults standardUserDefaults] volatileDomainForName:NSArgumentDomain];
    for (NSString *clave in pedidos) {
        if ([clave hasPrefix:@"LP"]) {
            return pedidos[@"LPArranque"] != nil;
        }
    }
    return YES;
}

- (instancetype)initWithFrame:(CGRect)marco {
    self = [super initWithFrame:marco];
    self.backgroundColor = UIColor.blackColor;
    self.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
    self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    self.accessibilityViewIsModal = YES;
    _cola = dispatch_queue_create("arranque", dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,
                                                                                     QOS_CLASS_USER_INITIATED, 0));
    _tapa = [CALayer layer];
    _pagina = [CALayer layer];
    _inunda = [CALayer layer];
    _agujero = [CALayer layer];
    _resplandor = [CALayer layer];
    _centro = [CALayer layer];
    _vueltas = [CALayer layer];
    _chispas = [CALayer layer];
    _disco = [CALayer layer];
    _nitido = [CALayer layer];
    _borroso = [CALayer layer];
    _espera = [CALayer layer];
    _trazo = [CALayer layer];
    _grupos = [NSMutableArray array];

    _inunda.backgroundColor = LPColor(lp_ar_piel().inunda, 1).CGColor;
    [_pagina addSublayer:_inunda];
    _pagina.mask = _agujero;
    NSMutableArray<CALayer *> *dibujos = [NSMutableArray array];
    for (int i = 0; i < LP_AR_DIBUJOS; i++) {
        [dibujos addObject:[CALayer layer]];
    }
    _dibujos = dibujos;
    for (NSNumber *cual in @[@(LP_AR_D_CORONA), @(LP_AR_D_DENTRO), @(LP_AR_D_NUBE), @(LP_AR_D_FINO), @(LP_AR_D_GRUESO)]) {
        [_centro addSublayer:_dibujos[cual.unsignedIntegerValue]];
    }
    for (NSUInteger i = LP_AR_D_LUZ; i < LP_AR_DIBUJOS; i++) {
        [_vueltas addSublayer:_dibujos[i]];
    }
    [_disco addSublayer:_borroso];
    [_disco addSublayer:_nitido];
    for (CALayer *capa in @[_vueltas, _chispas, _dibujos[LP_AR_D_MANCHA], _dibujos[LP_AR_D_ANILLO], _disco]) {
        [_centro addSublayer:capa];
    }
    for (CALayer *capa in @[_tapa, _pagina, _resplandor, _centro]) {
        [self.layer addSublayer:capa];
    }
    for (int i = 0; i < LP_ES_GRUPOS; i++) {
        CALayer *grupo = [CALayer layer];
        [_grupos addObject:grupo];
        [self.layer addSublayer:grupo];
    }
    _trazo.backgroundColor = UIColor.whiteColor.CGColor;
    _trazo.shadowColor = UIColor.whiteColor.CGColor;
    _trazo.shadowOffset = CGSizeZero;
    _trazo.shadowOpacity = 0.6f;
    [_espera addSublayer:_trazo];
    [self.layer addSublayer:_espera];
    [self apagarTodo];

    _todo = [self boton:@selector(pulsado) nombre:@(lp_ar_frase())];
    _menu = [self boton:@selector(menuTocado) nombre:@""];
    _barra = [[LPBarraDatos alloc] init];
    __weak LPArranque *yo = self;
    _barra.alCambiar = ^{
        [yo colocar];
    };
    NSNotificationCenter *centro = [NSNotificationCenter defaultCenter];
    [centro addObserver:self selector:@selector(alVolver) name:UIApplicationDidBecomeActiveNotification object:nil];
    [centro addObserver:self selector:@selector(relojParado) name:LPLaboratorioRelojParado object:nil];
    return self;
}

- (UIButton *)boton:(SEL)que nombre:(NSString *)nombre {
    UIButton *boton = [UIButton buttonWithType:UIButtonTypeCustom];
    boton.accessibilityLabel = nombre;
    [boton addTarget:self action:que forControlEvents:UIControlEventTouchUpInside];
    [self addSubview:boton];
    return boton;
}

/* Nada a la vista y nada en marcha. */
- (void)apagarTodo {
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    NSMutableArray<CALayer *> *todas = [NSMutableArray arrayWithObjects:_tapa, _pagina, _resplandor, _disco, _espera, nil];
    [todas addObjectsFromArray:_dibujos];
    [todas addObjectsFromArray:_grupos];
    for (CALayer *capa in todas) {
        [capa removeAllAnimations];
        capa.opacity = 0;
    }
    [_trazo removeAllAnimations];
    _chispas.sublayers = nil;
    [CATransaction commit];
}

#pragma mark - Dónde va cada cosa

- (void)layoutSubviews {
    [super layoutSubviews];
    [self colocar];
}

- (void)didMoveToWindow {
    [super didMoveToWindow];
    [self setNeedsLayout];
}

- (void)safeAreaInsetsDidChange {
    [super safeAreaInsetsDidChange];
    [self setNeedsLayout];
}

- (CGFloat)escala {
    const CGFloat escala = self.traitCollection.displayScale;
    return escala > 0 ? escala : 1;
}

/* Se repite si cambian la medida, la hora o la batería. No toca lo que se mueve, salvo la barra de espera. */
- (void)colocar {
    static lp_escena escena; /* grande para la pila; todo esto va en el hilo principal */
    const UIEdgeInsets seguro = self.safeAreaInsets;
    const CGSize medida = self.bounds.size;
    lp_lienzo lienzo;
    if (self.window == nil || !lp_es_lienzo(medida.width, medida.height,
                                            (lp_margenes){ seguro.left, seguro.top, seguro.right, seguro.bottom }, &lienzo)) {
        return;
    }
    const CGFloat puntos = lienzo.escala, escala = [self escala];
    const BOOL otra = !_colocada || memcmp(&lienzo, &_lienzo, sizeof lienzo) != 0;
    lp_es_datos datos = { 0 };
    [_barra ponerEn:&datos];
    lp_es_medir(&datos, LPMedir, NULL);
    lp_ar_componer(&datos, &lienzo, puntos, _reinicia, &escena);
    _lienzo = lienzo;
    _colocada = YES;

    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    for (CALayer *capa in [_grupos arrayByAddingObjectsFromArray:@[_tapa, _pagina, _inunda, _resplandor, _espera]]) {
        capa.frame = self.bounds;
    }
    for (CALayer *grupo in _grupos) {
        grupo.sublayers = nil;
    }
    const CGPoint centro = CGPointMake(escena.orbe_x * puntos, escena.orbe_y * puntos);
    _centro.position = centro;
    for (size_t i = 0; i < escena.n; i++) {
        const lp_pieza *pieza = &escena.piezas[i];
        CALayer *capa = [LPPiezas capa:pieza puntos:puntos escala:escala];
        if (pieza->grupo == (lp_es_grupo)LP_AR_G_CIRCULO) { /* este mengua: cuelga del centro */
            capa.position = CGPointMake(capa.position.x - centro.x, capa.position.y - centro.y);
            _nitido.sublayers = @[capa];
            if (otra) {
                [self desenfocar:capa puntos:puntos];
            }
        } else {
            [_grupos[pieza->grupo] addSublayer:capa];
        }
    }
    if (otra) {
        [self ponerTamanos:puntos];
        LPFondoPagina(_tapa, &lienzo);
        _pagina.contents = _tapa.contents;
    }
    [CATransaction commit];

    const lp_toque *toque = &escena.toques[0];
    _todo.frame = self.bounds;
    _menu.frame = CGRectMake(toque->x * puntos, toque->y * puntos, toque->ancho * puntos, toque->alto * puntos);
    _menu.accessibilityLabel = @(toque->nombre);
    if (otra) {
        [self pintarResplandor];
        if (_espera.opacity > 0) {
            [self moverBarra:_fase == LPArranqueApaga hora:_hora];
        }
    }
}

- (void)ponerTamanos:(CGFloat)puntos {
    for (NSUInteger i = 0; i < LP_AR_DIBUJOS; i++) {
        const CGFloat lado = 2 * lp_ar_medio((lp_ar_dibujo)i) * puntos;
        _dibujos[i].bounds = CGRectMake(0, 0, lado, lado);
    }
    /* Un aro opaco tan grueso que, con el hueco más pequeño, tapa hasta la esquina más lejana. */
    const CGFloat radio = LP_AR_ORBE * puntos;
    const CGFloat grueso = hypot(self.bounds.size.width, self.bounds.size.height) * LP_AR_ORBE / LPHuecoMinimo;
    _agujero.bounds = CGRectMake(0, 0, 2 * (radio + grueso), 2 * (radio + grueso));
    _agujero.position = _centro.position;
    _agujero.cornerRadius = radio + grueso;
    _agujero.borderWidth = grueso;
    _agujero.borderColor = UIColor.blackColor.CGColor;
}

/* El mismo círculo con muy pocos píxeles: al estirarlo queda desenfocado. */
- (void)desenfocar:(CALayer *)capa puntos:(CGFloat)puntos {
    const CGFloat lado = LPDiscoLado * puntos;
    UIGraphicsImageRendererFormat *formato = [[UIGraphicsImageRendererFormat alloc] init];
    formato.scale = 1;
    formato.opaque = NO;
    UIGraphicsImageRenderer *pintor =
        [[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(LPAguantaDesenfoque, LPAguantaDesenfoque) format:formato];
    UIImage *imagen = [pintor imageWithActions:^(UIGraphicsImageRendererContext *contexto) {
        CGContextRef c = contexto.CGContext;
        CGContextScaleCTM(c, LPAguantaDesenfoque / lado, LPAguantaDesenfoque / lado);
        CGContextTranslateCTM(c, lado / 2 + capa.frame.origin.x, lado / 2 + capa.frame.origin.y);
        [capa renderInContext:c];
    }];
    _borroso.contents = (__bridge id)imagen.CGImage;
    _borroso.bounds = CGRectMake(0, 0, lado, lado);
}

#pragma mark - Lo que se pinta aparte

- (void)pintarResplandor {
    const lp_lienzo lienzo = _lienzo;
    __weak LPArranque *yo = self;
    dispatch_async(_cola, ^{
        const size_t ancho = (size_t)ceil(lienzo.ancho / LPReducido), alto = (size_t)ceil(lienzo.alto / LPReducido);
        NSMutableData *pixeles = [NSMutableData dataWithLength:ancho * alto * 4];
        lp_ar_resplandor_pintar(pixeles.mutableBytes, ancho, alto, &lienzo);
        id imagen = LPImagen(pixeles, ancho, alto, kCGImageAlphaNoneSkipLast);
        dispatch_async(dispatch_get_main_queue(), ^{
            [yo listo:imagen];
        });
    });
}

- (void)listo:(id)resplandor {
    [self poner:resplandor en:_resplandor];
    if (!_conResplandor) {
        _conResplandor = YES;
        [self pintarDibujos];
    }
}

/* Primero lo del desbloqueo; lo del orbe se sigue pintando mientras se ve. */
- (void)pintarDibujos {
    __weak LPArranque *yo = self;
    dispatch_queue_t cola = _cola;
    for (int i = 0; i < LP_AR_DIBUJOS; i++) {
        dispatch_async(cola, ^{
            id imagen = LPDibujoDe((lp_ar_dibujo)i);
            dispatch_async(dispatch_get_main_queue(), ^{
                [yo listo:imagen cual:(lp_ar_dibujo)i];
            });
        });
    }
}

- (void)listo:(id)imagen cual:(lp_ar_dibujo)cual {
    [self poner:imagen en:_dibujos[cual]];
    if (cual == LP_AR_D_ANILLO) {
        [self dejarElLogo];
    } else if (cual == LP_AR_DIBUJOS - 1) {
        _conDibujos = YES;
        [self probar];
    }
}

- (void)poner:(id)imagen en:(CALayer *)capa {
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    capa.contents = imagen;
    [CATransaction commit];
}

#pragma mark - Las fases

/* Todo lo que se anima dentro acaba junto, y entonces se avisa: también si iOS lo quita al pasar al fondo. */
- (void)pasar:(LPArranqueFase)fase moviendo:(void (^)(CFTimeInterval hora))mover despues:(void (^)(LPArranque *yo))despues {
    const NSUInteger vez = ++_vez;
    _fase = fase;
    _hora = [self.layer convertTime:CACurrentMediaTime() fromLayer:nil];
    _menu.hidden = fase != LPArranqueDespierta;
    __weak LPArranque *yo = self;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [CATransaction setCompletionBlock:^{
        LPArranque *mio = yo;
        if (mio != nil && mio->_vez == vez && despues != nil) {
            despues(mio);
        }
    }];
    mover(_hora);
    [CATransaction commit];
}

- (void)empezar {
    _prueba = [[NSUserDefaults standardUserDefaults] stringForKey:@"LPArranque"];
    [self ponerLogo];
}

- (void)empezarEnPagina {
    _enPagina = YES;
    [self ponerLogo];
}

- (void)ponerLogo {
    const NSUInteger vez = ++_vez;
    _fase = LPArranqueLogo;
    _menu.hidden = YES;
    _desde = CACurrentMediaTime();
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _grupos[LP_AR_G_LOGO].opacity = 1;
    [CATransaction commit];
    [_barra empezar];
    [self colocar];
    /* La barra sale y se va como en la fuente; después queda el logo solo. */
    __weak LPArranque *yo = self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(LP_AR_BARRA_ESPERA * NSEC_PER_MSEC)), dispatch_get_main_queue(), ^{
        LPArranque *mio = yo;
        if (mio != nil && mio->_vez == vez) {
            mio->_hora = [mio.layer convertTime:CACurrentMediaTime() fromLayer:nil];
            [mio moverBarra:NO hora:mio->_hora];
            mio->_espera.opacity = 1;
        }
    });
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(LP_AR_BARRA_HASTA * NSEC_PER_MSEC)), dispatch_get_main_queue(), ^{
        LPArranque *mio = yo;
        if (mio != nil && mio->_vez == vez) {
            mio->_espera.opacity = 0;
            [mio->_trazo removeAllAnimations];
        }
    });
}

/* Con lo primero ya pintado, y no antes de que el logo haya durado lo que en la fuente. */
- (void)dejarElLogo {
    if (_fase != LPArranqueLogo || [self enPrueba]) {
        return;
    }
    const double falta = lp_ar_logo_falta((CACurrentMediaTime() - _desde) * 1000);
    if (falta > 0) {
        const NSUInteger vez = _vez;
        if (_aplazado != vez) {
            _aplazado = vez;
            __weak LPArranque *yo = self;
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(falta * NSEC_PER_MSEC)), dispatch_get_main_queue(), ^{
                LPArranque *mio = yo;
                if (mio != nil && mio->_vez == vez) {
                    [mio dejarElLogo];
                }
            });
        }
        return;
    }
    CALayer *logo = _grupos[LP_AR_G_LOGO];
    _espera.opacity = 0;
    [_trazo removeAllAnimations];
    if (_enPagina) {
        [LPSonido suena:LP_SO_ARRANQUE];
        const double dura = LPCuantoDura(^BOOL(double ms) { return lp_ar_a_la_pagina(ms).fin; });
        [self pasar:LPArranquePagina moviendo:^(CFTimeInterval hora) {
            LPLuz(logo, dura, hora, ^double(double ms) { return lp_ar_a_la_pagina(ms).logo; });
            LPLuz(self->_tapa, dura, hora, ^double(double ms) { return lp_ar_a_la_pagina(ms).fondo; });
            LPLuz(self.layer, dura, hora, ^double(double ms) { return lp_ar_a_la_pagina(ms).encima; });
        } despues:^(LPArranque *yo) {
            [yo acabar];
        }];
        return;
    }
    [self pasar:LPArranqueLogo moviendo:^(CFTimeInterval hora) {
        LPLuz(logo, LP_AR_LOGO_SIGUE, hora, ^double(double ms) { return lp_ar_deja_el_logo(ms).logo; });
        LPLuz(self->_tapa, LP_AR_LOGO_SIGUE, hora, ^double(double ms) { return lp_ar_deja_el_logo(ms).fondo; });
    } despues:^(LPArranque *yo) {
        [yo despertar:YES];
    }];
}

/* «delLogo»: lo que quedaba de irse el logo se acaba aquí. */
- (void)despertar:(BOOL)delLogo {
    [LPSonido suena:LP_SO_ARRANQUE];
    _pedido = NO;
    self.backgroundColor = UIColor.blackColor;
    [_barra empezar];
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_ar_despierta(ms).fin; });
    [self pasar:LPArranqueDespierta moviendo:^(CFTimeInterval hora) {
        CALayer *mancha = self->_dibujos[LP_AR_D_MANCHA], *anillo = self->_dibujos[LP_AR_D_ANILLO];
        self->_nitido.opacity = 1;
        self->_borroso.opacity = 0;
        [self->_disco setValue:@1 forKeyPath:@"transform.scale"];
        LPLuz(self->_grupos[LP_AR_G_BARRA], dura, hora, ^double(double ms) { return lp_ar_despierta(ms).barra; });
        LPLuz(self->_grupos[LP_AR_G_TEXTOS], dura, hora, ^double(double ms) { return lp_ar_despierta(ms).textos; });
        LPLuz(self->_tapa, dura, hora, ^double(double ms) {
            return delLogo ? lp_ar_deja_el_logo(ms + LP_AR_LOGO_SIGUE).fondo : 0;
        });
        LPLuz(self->_resplandor, dura, hora, ^double(double ms) {
            const double golpe = delLogo ? lp_ar_deja_el_logo(ms + LP_AR_LOGO_SIGUE).resplandor : 0;
            return MAX(golpe, lp_ar_despierta(ms).resplandor);
        });
        LPLuz(self->_disco, dura, hora, ^double(double ms) { return lp_ar_despierta(ms).circulo; });
        LPLuz(mancha, dura, hora, ^double(double ms) { return lp_ar_despierta(ms).mancha; });
        LPLuz(anillo, dura, hora, ^double(double ms) { return lp_ar_despierta(ms).anillo; });
        LPMover(mancha, @"transform.scale", dura, hora, ^double(double ms) {
            return lp_ar_escala(LP_AR_D_MANCHA, lp_ar_despierta(ms).mancha_radio);
        });
        LPMover(anillo, @"transform.scale", dura, hora, ^double(double ms) {
            return lp_ar_escala(LP_AR_D_ANILLO, lp_ar_despierta(ms).anillo_radio);
        });
    } despues:nil];
}

- (void)soltar {
    if (_fase != LPArranqueDespierta) {
        return;
    }
    [LPSonido suena:LP_SO_ACEPTAR]; /* [APROX] qué suena al desbloquear no se sabe */
    CALayer *textos = _grupos[LP_AR_G_TEXTOS];
    const double luz = (textos.presentationLayer ?: textos).opacity; /* si aún estaban entrando, desde ahí */
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_ar_desbloquea(ms).fin; });
    [self pasar:LPArranqueSuelta moviendo:^(CFTimeInterval hora) {
        self->_tapa.opacity = 1;
        LPLuz(textos, dura, hora, ^double(double ms) { return luz * lp_ar_desbloquea(ms).textos; });
        LPLuz(self->_resplandor, dura, hora, ^double(double ms) { return lp_ar_desbloquea(ms).resplandor; });
        LPLuz(self->_grupos[LP_AR_G_BARRA], dura, hora, ^double(double ms) { return lp_ar_desbloquea(ms).resplandor; });
        LPLuz(self->_disco, dura, hora, ^double(double ms) { return lp_ar_desbloquea(ms).circulo; });
        LPMover(self->_disco, @"transform.scale", dura, hora, ^double(double ms) {
            return lp_ar_desbloquea(ms).radio / LP_AR_CIRCULO;
        });
        LPLuz(self->_borroso, dura, hora, ^double(double ms) { return MIN(1, 2 * lp_ar_desbloquea(ms).borroso); });
        LPLuz(self->_nitido, dura, hora, ^double(double ms) { return MIN(1, 2 - 2 * lp_ar_desbloquea(ms).borroso); });
    } despues:^(LPArranque *yo) {
        [yo formar];
    }];
}

- (void)formar {
    /* No se hace esperar a nadie por un adorno, y con «Reducir movimiento» no se forma: como el círculo al entrar a jugar. */
    if (!_conDibujos || UIAccessibilityIsReduceMotionEnabled()) {
        [self irse:YES];
        [self avisar:_alAcabar];
        return;
    }
    [self colocar];
    [self apagarTodo];
    self.layer.opacity = 1;
    self.backgroundColor = UIColor.clearColor; /* por el hueco se ve el orbe de verdad */
    const double dura = lp_ar_orbe_dura();
    LPEscenaVista *escena = _escena;
    [self pasar:LPArranqueOrbe moviendo:^(CFTimeInterval hora) {
        LPLuz(self->_tapa, dura, hora, ^double(double ms) { return lp_ar_forma(ms).tapa; });
        LPLuz(self->_pagina, dura, hora, ^double(double ms) { return lp_ar_forma(ms).pagina; });
        LPLuz(self->_inunda, dura, hora, ^double(double ms) { return lp_ar_forma(ms).inunda; });
        LPMover(self->_agujero, @"transform.scale", dura, hora, ^double(double ms) {
            return MAX(lp_ar_forma(ms).radio, LPHuecoMinimo) / LP_AR_ORBE;
        });
        [self mover:LP_AR_D_NUBE hora:hora luz:^double(lp_ar_orbe v) { return v.nube; }];
        [self mover:LP_AR_D_CORONA hora:hora luz:^double(lp_ar_orbe v) { return v.corona; }];
        [self mover:LP_AR_D_DENTRO hora:hora luz:^double(lp_ar_orbe v) { return v.dentro; }];
        [self mover:LP_AR_D_FINO hora:hora luz:^double(lp_ar_orbe v) { return v.fino; }];
        [self mover:LP_AR_D_GRUESO hora:hora luz:^double(lp_ar_orbe v) { return v.grueso; }];
        for (NSUInteger i = 0; i < LP_AR_COLAS; i++) {
            [self mover:(lp_ar_dibujo)(LP_AR_D_LUZ + i) hora:hora luz:^double(lp_ar_orbe v) { return v.colas[i]; }];
        }
        LPMover(self->_vueltas, @"transform.rotation.z", dura, hora, ^double(double ms) {
            return lp_ar_forma(ms).giro * M_PI / 180;
        });
        [self soltarChispas:hora];
        [escena llegar:^double(lp_es_grupo grupo, double ms) {
            const lp_ar_orbe v = lp_ar_forma(ms);
            return grupo == LP_GR_BARRA ? v.barra : grupo == LP_GR_AYUDA ? v.ayuda : grupo == LP_GR_PESTANAS ? v.pestanas : v.cuerpo;
        } dura:dura yaVan:0];
    } despues:^(LPArranque *yo) {
        [yo acabar];
    }];
}

- (void)mover:(lp_ar_dibujo)cual hora:(CFTimeInterval)hora luz:(double (^)(lp_ar_orbe))luz {
    const double dura = lp_ar_orbe_dura();
    LPLuz(_dibujos[cual], dura, hora, ^double(double ms) { return luz(lp_ar_forma(ms)); });
    LPMover(_dibujos[cual], @"transform.scale", dura, hora, ^double(double ms) {
        return lp_ar_escala(cual, lp_ar_forma(ms).radio);
    });
}

- (void)soltarChispas:(CFTimeInterval)hora {
    const lp_ar_colores piel = lp_ar_piel();
    const CGFloat puntos = _lienzo.escala;
    UIColor *color = LPColor(piel.chispa, 1);
    for (size_t i = 0; i < LP_AR_CHISPAS; i++) {
        double nace, muere;
        lp_ar_chispa_vida(i, &nace, &muere);
        NSMutableArray<NSValue *> *sitios = [NSMutableArray array];
        NSMutableArray<NSNumber *> *luces = [NSMutableArray array];
        for (NSUInteger k = 0; k <= LPMuestrasLuz; k++) {
            const lp_ar_chispa chispa = lp_ar_chispa_en(i, nace + (muere - nace) * k / LPMuestrasLuz);
            [sitios addObject:[NSValue valueWithCGPoint:CGPointMake(chispa.x * puntos, chispa.y * puntos)]];
            [luces addObject:@(chispa.luz)];
        }
        CALayer *capa = [CALayer layer];
        capa.bounds = CGRectMake(0, 0, piel.chispa_largo * puntos, piel.chispa_ancho * puntos);
        capa.cornerRadius = capa.bounds.size.height / 2;
        capa.backgroundColor = color.CGColor;
        capa.opacity = 0;
        capa.transform = CATransform3DMakeRotation(lp_ar_chispa_en(i, nace).angulo * M_PI / 180, 0, 0, 1);
        [_chispas addSublayer:capa];
        [self repartir:sitios en:capa campo:@"position" hora:hora + nace / 1000 dura:muere - nace veces:1];
        [self repartir:luces en:capa campo:@"opacity" hora:hora + nace / 1000 dura:muere - nace veces:1];
    }
}

- (void)apagar {
    [LPSonido callarArranque];
    [self colocar];
    [self apagarTodo];
    self.backgroundColor = UIColor.blackColor;
    const bool reinicia = _reinicia;
    const double dura = lp_ar_apaga_dura(reinicia);
    const double antes = [self enPrueba] ? 0 : LP_AR_AUN_SE_VE; /* las tiras del simulador empiezan en el negro */
    _antes = antes;
    [self pasar:LPArranqueApaga moviendo:^(CFTimeInterval empieza) {
        const CFTimeInterval hora = empieza + antes / 1000;
        if (antes > 0) { /* transparente, pero ya para los toques */
            LPLuz(self.layer, LP_AR_A_NEGRO, hora, ^double(double ms) { return ms / LP_AR_A_NEGRO; });
        }
        LPLuz(self->_grupos[LP_AR_G_BARRA], dura, hora, ^double(double ms) { return lp_ar_apaga(ms, reinicia).barra; });
        LPLuz(self->_grupos[LP_AR_G_APAGA], dura, hora, ^double(double ms) { return lp_ar_apaga(ms, reinicia).texto; });
        LPLuz(self->_tapa, dura, hora, ^double(double ms) { return lp_ar_apaga(ms, reinicia).pagina; });
        LPLuz(self->_espera, dura, hora, ^double(double ms) { return lp_ar_apaga(ms, reinicia).pagina; });
    } despues:^(LPArranque *yo) {
        yo->_fase = LPArranqueApagada;
        [yo apagarTodo];
        [yo avisar:yo->_alApagarse];
    }];
    [self moverBarra:YES hora:_hora]; /* fuera: se repite sin fin, y la fase esperaría a que acabase */
}

/* Una vuelta detrás de otra. «hora»: la de la fase; apagando, la barra tarda un poco en salir. */
- (void)moverBarra:(BOOL)apagando hora:(CFTimeInterval)hora {
    const double vuelta = apagando ? LP_AR_VUELTA_APAGA : LP_AR_VUELTA;
    const CFTimeInterval sale = hora + (apagando ? _antes - lp_ar_apaga(0, _reinicia).espera : 0) / 1000;
    const NSUInteger n = (NSUInteger)ceil(vuelta * 60 / 1000);
    const CGFloat puntos = _lienzo.escala;
    NSMutableArray<NSNumber *> *sitios = [NSMutableArray array], *anchos = [NSMutableArray array];
    NSMutableArray<NSNumber *> *luces = [NSMutableArray array];
    const BOOL quieta = UIAccessibilityIsReduceMotionEnabled();
    for (NSUInteger i = 0; i <= n; i++) {
        const lp_pieza p = lp_ar_barra_pieza(&_lienzo, MIN(vuelta * i / n, vuelta - 0.01), apagando);
        [sitios addObject:@((p.x + p.ancho / 2) * puntos)];
        [anchos addObject:@(p.ancho * puntos)];
        [luces addObject:@(p.alfa)];
    }
    const lp_pieza p = lp_ar_barra_pieza(&_lienzo, 0, apagando);
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _trazo.bounds = CGRectMake(0, 0, 0, p.alto * puntos);
    _trazo.position = CGPointMake(sitios.firstObject.doubleValue, (p.y + p.alto / 2) * puntos);
    _trazo.cornerRadius = p.radio * puntos;
    _trazo.shadowRadius = lp_ar_barra_luz() * puntos / 2;
    if (quieta) { /* entera y en su sitio: solo se enciende y se apaga */
        NSNumber *ancho = [anchos valueForKeyPath:@"@max.self"];
        _trazo.bounds = CGRectMake(0, 0, ancho.doubleValue, p.alto * puntos);
        _trazo.position = CGPointMake(sitios[[anchos indexOfObject:ancho]].doubleValue, _trazo.position.y);
    } else {
        [self repartir:sitios en:_trazo campo:@"position.x" hora:sale dura:vuelta veces:HUGE_VALF];
        [self repartir:anchos en:_trazo campo:@"bounds.size.width" hora:sale dura:vuelta veces:HUGE_VALF];
    }
    [self repartir:luces en:_trazo campo:@"opacity" hora:sale dura:vuelta veces:HUGE_VALF];
    [CATransaction commit];
}

- (void)repartir:(NSArray *)valores en:(CALayer *)capa campo:(NSString *)campo hora:(CFTimeInterval)hora dura:(double)dura
           veces:(float)veces {
    CAKeyframeAnimation *animacion = [CAKeyframeAnimation animationWithKeyPath:campo];
    animacion.values = valores;
    animacion.calculationMode = kCAAnimationLinear;
    animacion.duration = dura / 1000;
    animacion.repeatCount = veces;
    animacion.beginTime = hora;
    [capa addAnimation:animacion forKey:campo];
}

#pragma mark - Lo que se pulsa

- (BOOL)bloqueada {
    return _fase == LPArranqueDespierta && !_pedido;
}

- (void)menuTocado {
    if (self.bloqueada && _alPedirMenu != nil) {
        _alPedirMenu();
    }
}

- (void)pulsado {
    switch (_fase) {
        case LPArranqueDespierta: {
            if (_pedido) {
                return;
            }
            _pedido = YES;
            const CFTimeInterval van = [self.layer convertTime:CACurrentMediaTime() fromLayer:nil] - _hora;
            const double falta = LPDiscoEntero - van * 1000;
            if (falta <= 0) {
                [self soltar];
                return;
            }
            const NSUInteger vez = _vez;
            __weak LPArranque *yo = self;
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(falta * NSEC_PER_MSEC)), dispatch_get_main_queue(), ^{
                LPArranque *mio = yo;
                if (mio != nil && mio->_vez == vez) {
                    [mio soltar];
                }
            });
            return;
        }
        case LPArranqueOrbe: { /* se va ya, y las letras entran a la vez */
            LPEscenaVista *escena = _escena;
            const double dura = lp_ar_orbe_dura();
            [escena llegar:^double(lp_es_grupo grupo, double ms) {
                const lp_ar_orbe v = lp_ar_forma(ms);
                return grupo == LP_GR_BARRA ? v.barra : grupo == LP_GR_AYUDA ? v.ayuda : grupo == LP_GR_PESTANAS ? v.pestanas : v.cuerpo;
            } dura:dura yaVan:LP_AR_LETRAS];
            [self pasar:LPArranqueNada moviendo:^(CFTimeInterval hora) {
                LPLuz(self.layer, LPAdelanta, hora, ^double(double ms) { return 1 - ms / LPAdelanta; });
            } despues:^(LPArranque *yo) {
                [yo acabar];
            }];
            return;
        }
        case LPArranqueApagada:
            [self encender];
            return;
        default:
            return;
    }
}

/* Al volver a la app con la pantalla «apagada»: un negro sin más parecería roto. Con el mismo aviso con el que Inicio vuelve a
 * buscar el PC: así nunca se busca en negro. */
- (void)alVolver {
    if (_fase == LPArranqueApagada) {
        [self encender];
    }
}

/* Ya está todo pintado: sin logo, que es de la carga. */
- (void)encender {
    [self avisar:_alEncenderse];
    [self despertar:NO];
}

#pragma mark - Quitarse

- (void)avisar:(void (^)(void))a {
    if (a != nil) {
        a();
    }
}

- (void)acabar {
    [self quitar];
    [self avisar:_alAcabar];
}

- (void)quitar {
    _vez++;
    _fase = LPArranqueNada;
    [_barra parar];
    [self removeFromSuperview];
    [self apagarTodo];
    self.layer.opacity = 1;
}

- (void)irse:(BOOL)fundiendo {
    [self irse:fundiendo espera:0];
}

- (void)irse:(BOOL)fundiendo espera:(double)espera {
    [_escena llegar:nil dura:0 yaVan:0];
    if (!fundiendo || self.window == nil) {
        [self quitar];
        return;
    }
    _vez++;
    _fase = LPArranqueNada;
    [_barra parar];
    LPApagar(self, espera, nil);
    self.userInteractionEnabled = espera > 0; /* mientras aún tapa, para los toques; no hace nada con ellos (_fase) */
}

#pragma mark - Pruebas

/* «-LPArranque despierta», «orbe» o «apaga»: solo ese trozo, y con el laboratorio, desde que se para el reloj. */
- (BOOL)enPrueba {
    return [@[@"despierta", @"orbe", @"apaga"] containsObject:_prueba ?: @""];
}

- (void)relojParado {
    _parado = YES;
    [self probar];
}

- (void)probar {
    const BOOL espera = !_parado && [[NSUserDefaults standardUserDefaults] stringForKey:@"LPLaboratorio"] != nil;
    if (_fase != LPArranqueLogo || ![self enPrueba] || !_conDibujos || espera) {
        return;
    }
    NSString *que = _prueba;
    [self apagarTodo];
    if ([que isEqualToString:@"despierta"]) {
        [self despertar:YES];
    } else if ([que isEqualToString:@"orbe"]) {
        [self formar];
    } else {
        [self apagar];
    }
}

@end
