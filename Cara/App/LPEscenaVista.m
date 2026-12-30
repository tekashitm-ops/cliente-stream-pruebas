#import "LPEscenaVista.h"
#import "LPConectandoAnimacion.h"
#import "LPConsejo.h"
#import "LPLaboratorio.h"
#import "LPOrbeAnimacion.h"
#import "LPPiezas.h"
#import "LPTexto.h"
#import "lp_movimiento.h"

#import <QuartzCore/QuartzCore.h>

static const CGFloat LPFondoReducido = 4; /* el fondo es liso: se calcula a un cuarto y se estira */
static const double LPCadaFotograma = 1000.0 / 60;
static const CFTimeInterval LPAnillosEnLaboratorio = 0.9; /* lo que llevan al llegar la imagen, con el reloj parado */

@implementation LPEscenaVista {
    lp_es_datos _datos;
    lp_escena _escena;
    lp_es_modo _modo;
    BOOL _hayDatos;
    BOOL _otraPestana; /* lo último que se ha pedido pintar */
    BOOL _pintada; /* hay una escena en pantalla con el tamaño de ahora */
    CGFloat _puntos; /* de pantalla por cada uno del lienzo */
    CGFloat _radio;  /* el del orbe: por él se colocan las estrellas */
    CGSize _medida;  /* del fondo ya calculado, y la zona segura con que se calculó */
    CGRect _segura;
    CGRect _colocada; /* la zona segura con que se pintó, y la pantalla entera */
    CGRect _entera;
    /* Desde cuándo corre lo que se mueve, en la hora de estas capas. Al salir de la ventana y volver (a la pantalla de
     * juego, o del fondo) se pone otra vez con las mismas horas: sigue por donde iba. */
    BOOL _hayHora, _enMarcha, _conPaso;
    BOOL _lanza; /* ese paso viene de Juegos, y no del botón «Conectar» */
    CFTimeInterval _horaEstrellas;
    CFTimeInterval _horaConectando;
    CALayer *_anilloFoco; /* dentro de su grupo, y se apaga antes que él */

    CALayer *_lejos; /* _fondo y _detras: lo que se agujerea para que se vea el juego */
    CALayer *_fondo;
    CALayer *_detras;
    CAGradientLayer *_orbe;
    NSMutableArray<NSArray *> *_niveles; /* cada clase de estrella, de nítida a desenfocada */
    CGFloat _nivelesPara;                /* con qué _puntos se hicieron */
    CFTimeInterval _horaDesenfoque;      /* el último cambio del orbe, y hacia dónde */
    BOOL _enfocando;
    CALayer *_estrellas;
    CALayer *_dentro;
    NSMutableArray<CALayer *> *_grupos;
    CALayer *_velo;  /* el de los avisos, que es de quien los pone */
    CALayer *_ayuda; /* lleva dentro el grupo de la ayuda: su luz es solo si se ve o no */
    NSMutableArray<UIButton *> *_botones;
    LPConectandoAnimacion *_animacion;

    CALayer *_sobre; /* entre el orbe y las letras; vacía, salvo al entrar y al salir del juego */
    CALayer *_consejo; /* encima de las estrellas, y solo conectando: dentro, uno por consejo */
    LPOrbeAnimacion *_circulo;
    LPOrbePaso _pasoOrbe;
    CFTimeInterval _horaOrbe;
    void (^_alAcabarOrbe)(void);

    double (^_llegan)(lp_es_grupo, double); /* los textos, al encenderse; casi siempre nil */
    double _llegaDura;
    CFTimeInterval _horaLlegan;
}

- (instancetype)initWithFrame:(CGRect)marco {
    self = [super initWithFrame:marco];
    self.backgroundColor = UIColor.blackColor;
    _lejos = [CALayer layer];
    _sobre = [CALayer layer];
    _consejo = [CALayer layer];
    _consejo.opacity = 0;
    _circulo = [[LPOrbeAnimacion alloc] init];
    _fondo = [CALayer layer];
    _detras = [CALayer layer];
    _dentro = [CALayer layer];
    _ayuda = [CALayer layer];
    _grupos = [NSMutableArray array];
    _botones = [NSMutableArray array];
    _animacion = [[LPConectandoAnimacion alloc] init];

    [self nuevoOrbe];
    [_lejos addSublayer:_fondo];
    [_lejos addSublayer:_detras];
    _lejos.name = LPCapaDetras;
    for (CALayer *capa in @[_lejos, _orbe, _sobre, _consejo]) {
        [self.layer addSublayer:capa];
    }
    for (int i = 0; i < LP_ES_GRUPOS; i++) {
        CALayer *grupo = [CALayer layer];
        [_grupos addObject:grupo];
        [self.layer addSublayer:i == LP_GR_AYUDA ? _ayuda : grupo];
    }
    [_ayuda addSublayer:_grupos[LP_GR_AYUDA]];
    _velo = [CALayer layer];
    _velo.backgroundColor = UIColor.blackColor.CGColor;
    _velo.opacity = 0;
    [self.layer addSublayer:_velo];
    [self.layer addSublayer:_grupos[LP_GR_BARRA]]; /* encima: no se oscurece (D1, 1:14) */
    NSNotificationCenter *centro = [NSNotificationCenter defaultCenter];
    [centro addObserver:self selector:@selector(alVolver) name:UIApplicationWillEnterForegroundNotification object:nil];
    [centro addObserver:self selector:@selector(cambiaMovimiento)
                   name:UIAccessibilityReduceMotionStatusDidChangeNotification object:nil];
    [centro addObserver:self selector:@selector(relojParado) name:LPLaboratorioRelojParado object:nil];
    return self;
}

- (void)nuevoOrbe {
    _orbe = [CAGradientLayer layer];
    _estrellas = [CALayer layer];
    _orbe.type = kCAGradientLayerRadial;
    _orbe.startPoint = CGPointMake(0.5, 0.5);
    _orbe.endPoint = CGPointMake(1, 1);
    _orbe.masksToBounds = YES;
    [_orbe addSublayer:_estrellas];
    [_orbe addSublayer:_dentro];
    _orbe.name = LPCapaDetras;
}

#pragma mark - Cuándo se pinta

- (void)pintar:(const lp_es_datos *)datos {
    _otraPestana = _hayDatos && datos->pestana != _datos.pestana;
    const BOOL sube = _hayDatos && !_otraPestana && datos->foco_pestana != _datos.foco_pestana;
    const int antes = _datos.foco_pestana;
    _datos = *datos;
    _hayDatos = YES;
    [self repintar];
    if (sube && _anilloFoco != nil && self.window != nil) {
        /* Entre las pestañas y lo de abajo, como en la fila de juegos: el viejo se va de golpe y el nuevo se enciende. */
        CALayer *anillo = _anilloFoco;
        LPAnimar(anillo, @"opacity", LPCuantoDura(^BOOL(double ms) { return lp_fila_rueda(ms).fin; }), [self ahora],
                 ^id(double ms) { return @(anillo.opacity * lp_fila_rueda(ms).foco); });
        [self brillarDe:antes];
    }
}

/* El círculo de la pestaña a la que llega el foco se enciende un momento. Va dentro de la pastilla: detrás de su icono. */
- (void)brillarDe:(int)antes {
    lp_lienzo lienzo;
    lp_es_brillo brillo;
    CALayer *pastilla = _grupos[LP_GR_PESTANAS].sublayers.firstObject;
    if (pastilla == nil || ![self lienzo:&lienzo] || !lp_es_brillo_de(&lienzo, antes, _datos.foco_pestana, &brillo)) {
        return;
    }
    const CGFloat lado = brillo.lado * _puntos, puntos = _puntos;
    const CGPoint hacia = CGPointMake(brillo.dx, brillo.dy);
    NSMutableArray *tonos = [NSMutableArray array], *sitios = [NSMutableArray array];
    for (int i = 0; i < LP_ES_BRILLO; i++) {
        [tonos addObject:(id)LPColor(brillo.color, brillo.alfas[i]).CGColor];
        [sitios addObject:@(brillo.sitios[i])];
    }
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    CAGradientLayer *luz = [CAGradientLayer layer];
    luz.frame = CGRectMake(brillo.x * puntos - pastilla.frame.origin.x, brillo.y * puntos - pastilla.frame.origin.y, lado, lado);
    luz.cornerRadius = lado / 2;
    luz.opacity = 0;
    luz.colors = tonos;
    luz.locations = sitios;
    luz.startPoint = CGPointMake((1 - hacia.x) / 2, (1 - hacia.y) / 2);
    luz.endPoint = CGPointMake((1 + hacia.x) / 2, (1 + hacia.y) / 2);
    [pastilla addSublayer:luz];
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_pestana_brillo(ms).fin; });
    LPAnimar(luz, @"opacity", dura, [self ahora], ^id(double ms) { return @(lp_pestana_brillo(ms).luz); });
    LPAnimar(luz, @"transform.translation", dura, [self ahora], ^id(double ms) {
        const double falta = -lp_pestana_brillo(ms).falta * puntos;
        return [NSValue valueWithCGSize:CGSizeMake(hacia.x * falta, hacia.y * falta)];
    });
    [CATransaction commit];
}

- (void)layoutSubviews {
    [super layoutSubviews];
    /* Poner un botón también pasa por aquí: solo se repinta si han cambiado el tamaño o la zona segura. */
    CGRect segura = UIEdgeInsetsInsetRect(self.bounds, self.safeAreaInsets);
    if (_pintada && CGRectEqualToRect(segura, _colocada) && CGRectEqualToRect(self.bounds, _entera)) {
        return;
    }
    _colocada = segura;
    _entera = self.bounds;
    _pintada = NO;
    [self repintar];
}

- (void)safeAreaInsetsDidChange {
    [super safeAreaInsetsDidChange];
    [self setNeedsLayout];
}

/* iOS quita las animaciones al salir de la ventana (al jugar) y al ir al fondo. */
- (void)didMoveToWindow {
    [super didMoveToWindow];
    if (self.window != nil) {
        [self animar:NO desdeCero:NO];
        [self ponerLlegada];
    }
}

/* De Inicio a la pantalla de juego no se sale de la ventana, y no hay que dar por hecho que iOS las respete. */
- (void)didMoveToSuperview {
    [super didMoveToSuperview];
    if (self.superview != nil) {
        [self animar:NO desdeCero:NO];
    }
}

- (void)alVolver {
    [self animar:NO desdeCero:NO];
}

/* «Reducir movimiento» del iPhone (la Portal no tiene nada así): las estrellas quietas, sin anillos y sin el círculo que
 * se abre o se cierra. Los fundidos se quedan. */
- (void)cambiaMovimiento {
    for (CALayer *estrella in _estrellas.sublayers) {
        [estrella removeAllAnimations]; /* quietas se quedan donde se pintaron */
    }
    [self animar:NO desdeCero:NO];
}

/* Con el reloj del laboratorio ya parado, todo empieza de nuevo: el fotograma 0 es siempre el mismo. */
- (void)relojParado {
    if (_pasoOrbe == LPOrbeNada) {
        [self animar:YES desdeCero:YES];
        return;
    }
    _horaOrbe = _horaEstrellas = [self ahora];
    _horaConectando = _horaOrbe - LPAnillosEnLaboratorio;
    _conPaso = NO;
    [self animarEstrellas:_horaEstrellas];
    [self seguirOrbe];
}

- (CFTimeInterval)ahora {
    return [self.layer convertTime:CACurrentMediaTime() fromLayer:nil];
}

- (CGFloat)escala {
    CGFloat escala = self.traitCollection.displayScale;
    return escala > 0 ? escala : 1;
}

static double LPMedir(void *quien, const char *texto, double mayuscula, lp_es_letra letra) {
    return [LPTexto ancho:@(texto) ?: @"" mayuscula:mayuscula letra:letra];
}

- (BOOL)lienzo:(lp_lienzo *)lienzo {
    UIEdgeInsets seguro = self.safeAreaInsets;
    lp_margenes margenes = { seguro.left, seguro.top, seguro.right, seguro.bottom };
    return lp_es_lienzo(self.bounds.size.width, self.bounds.size.height, margenes, lienzo);
}

- (void)repintar {
    lp_lienzo lienzo;
    if (!_hayDatos || ![self lienzo:&lienzo]) {
        return;
    }
    lp_es_medir(&_datos, LPMedir, NULL);
    _puntos = lienzo.escala;
    static lp_escena nueva; /* grande para la pila; todo esto va en el hilo principal */
    lp_escena_componer(&_datos, &lienzo, _puntos, &nueva);
    lp_es_modo modo = lp_es_modo_de(_datos.pestana, _datos.fase);
    BOOL lanza = _pintada && _modo == LP_ES_LISTA && modo == LP_ES_EN_CURSO && _datos.juego[0] != '\0';
    BOOL paso = lanza || (_pintada && _modo == LP_ES_BOTONES && modo == LP_ES_EN_CURSO);
    BOOL cambiaModo = !_pintada || modo != _modo;
    if (cambiaModo) {
        _lanza = lanza;
    }
    BOOL otras[LP_ES_GRUPOS] = { NO };

    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    if (!_pintada) {
        [self ponerFondo:&lienzo];
    }
    if (!_pintada || nueva.borroso != _escena.borroso) {
        const BOOL cambia = _pintada && self.window != nil && _pasoOrbe == LPOrbeNada;
        const double desde = cambia ? [self desenfoqueDesde:!nueva.borroso] : 0;
        [self quitarDesenfoque];
        [self ponerOrbe:&nueva lienzo:&lienzo];
        if (cambia) {
            [self desenfocarOrbe:!nueva.borroso desde:desde];
        }
    }
    for (int i = 0; i < LP_ES_GRUPOS; i++) {
        BOOL seVa = paso && [self luzDe:(lp_es_grupo)i en:INFINITY] == 0;
        if (seVa || (_pintada && lp_escena_igual(&_escena, &nueva, (lp_es_grupo)i))) {
            continue; /* lo que se va sigue puesto, apagándose */
        }
        [self ponerGrupo:(lp_es_grupo)i de:&nueva];
        otras[i] = YES;
    }
    [self ponerLlegada]; /* poner un grupo de nuevo le quita lo que se movía */
    [CATransaction commit];

    if (modo == LP_ES_EN_CURSO && (!_pintada || _consejo.sublayers.count == 0)) {
        [self ponerConsejos:&nueva];
    }
    _enMarcha = _enMarcha && modo == _modo;
    _escena = nueva;
    _modo = modo;
    _pintada = YES;
    [self ponerBotones];
    if (_pasoOrbe != LPOrbeNada) {
        [self seguirOrbe]; /* si han cambiado las medidas, con las nuevas y por donde iba */
    } else if (cambiaModo) {
        [self animar:paso desdeCero:NO];
    } else if (_enMarcha && _conPaso) {
        for (int i = 0; i < LP_ES_GRUPOS; i++) {
            if (otras[i]) {
                [self animarPaso:(lp_es_grupo)i hora:_horaConectando]; /* otro texto a medio entrar: sigue por donde iba */
            }
        }
    }
}

- (double)luzDe:(lp_es_grupo)grupo en:(double)ms {
    return _lanza ? lp_es_lanza(grupo, ms) : lp_es_paso(grupo, ms);
}

/* Cuánto después de empezar el paso arrancan los anillos. */
- (CFTimeInterval)esperaAnillos {
    return !_conPaso ? 0 : (_lanza ? lp_es_lanza_animacion() : lp_es_paso_animacion()) / 1000;
}

#pragma mark - Al cambiar de pestaña

- (CALayer *)cuerpo {
    return _grupos[LP_GR_CUERPO];
}

- (CALayer *)soltarCuerpo {
    if (!_pintada || _modo != LP_ES_BOTONES) {
        return nil;
    }
    CALayer *suelto = [CALayer layer];
    suelto.frame = self.bounds;
    suelto.opacity = (self.cuerpo.presentationLayer ?: self.cuerpo).opacity; /* si aún estaba entrando */
    for (CALayer *capa in [self.cuerpo.sublayers copy]) {
        [suelto addSublayer:capa];
    }
    return suelto; /* en la otra pestaña ese grupo va vacío: al pintarla se rehace */
}

- (void)verAyuda:(BOOL)ver animada:(BOOL)animada {
    [LPPiezas ayuda:_ayuda ver:ver animada:animada];
}

static const int LPNiveles = 12; /* dibujos de cada estrella entre la nítida y la desenfocada */

/* Por dónde se sigue: desde el principio, o, si el cambio anterior va a medias, desde donde esté. */
- (double)desenfoqueDesde:(BOOL)enfoca {
    const double va = ([self ahora] - _horaDesenfoque) * 1000;
    if (_horaDesenfoque > 0 && va < lp_orbe_desenfoque_dura(_enfocando)) {
        return lp_orbe_desenfoque_desde(lp_orbe_desenfoque(va, _enfocando), enfoca);
    }
    return _otraPestana ? 0 : lp_orbe_desenfoque_arranca(enfoca); /* sin cambio de pestaña, sin espera [APROX] */
}

/* El mismo orbe, ya puesto como queda, pasa por todos los desenfoques intermedios: nunca hay dos a la vez. Todo son
 * animaciones de capa: al cambiar no se pinta nada. */
- (void)desenfocarOrbe:(BOOL)enfoca desde:(double)desde {
    const double dura = lp_orbe_desenfoque_dura(enfoca) - desde;
    if (dura <= 0) {
        return;
    }
    const CFTimeInterval hora = [self ahora];
    _horaDesenfoque = hora - desde / 1000;
    _enfocando = enfoca;
    double (^u)(double) = ^double(double ms) { return lp_orbe_desenfoque(desde + ms, enfoca); };
    const double radio = _radio / _puntos; /* el nítido */
    LPAnimar(_orbe, @"colors", dura, hora, ^id(double ms) {
        const lp_es_borroso m = lp_es_orbe_mezcla(radio, u(ms));
        NSMutableArray *colores = [NSMutableArray arrayWithCapacity:LP_ES_BORROSO];
        for (int i = 0; i < LP_ES_BORROSO; i++) {
            [colores addObject:(id)LPColor(m.colores[i], m.alfas[i]).CGColor];
        }
        return colores;
    });
    LPAnimar(_orbe, @"locations", dura, hora, ^id(double ms) {
        const lp_es_borroso m = lp_es_orbe_mezcla(radio, u(ms));
        NSMutableArray<NSNumber *> *sitios = [NSMutableArray arrayWithCapacity:LP_ES_BORROSO];
        for (int i = 0; i < LP_ES_BORROSO; i++) {
            [sitios addObject:@(m.sitios[i])];
        }
        return sitios;
    });
    const CGFloat puntos = _puntos;
    double (^ancho)(double) = ^double(double ms) { return lp_es_orbe_mezcla(radio, u(ms)).radio * puntos; };
    LPAnimar(_orbe, @"bounds", dura, hora, ^id(double ms) {
        return [NSValue valueWithCGRect:CGRectMake(0, 0, 2 * ancho(ms), 2 * ancho(ms))];
    });
    LPAnimar(_orbe, @"cornerRadius", dura, hora, ^id(double ms) { return @(ancho(ms)); });
    for (CALayer *centrada in @[_estrellas, _dentro]) {
        LPAnimar(centrada, @"position", dura, hora, ^id(double ms) {
            return [NSValue valueWithCGPoint:CGPointMake(ancho(ms), ancho(ms))];
        });
    }
    lp_es_orbe piel = lp_es_orbe_piel();
    for (size_t i = 0; i < _estrellas.sublayers.count && i < piel.campo_n; i++) {
        const lp_estrella_clase clase = lp_estrella_en(&piel.campo[i], i, 0).clase;
        NSArray *dibujos = _niveles[clase];
        CALayer *capa = _estrellas.sublayers[i];
        LPAnimar(capa, @"contents", dura, hora, ^id(double ms) {
            return (__bridge id)((UIImage *)dibujos[(NSUInteger)lround(u(ms) * LPNiveles)]).CGImage;
        });
        LPAnimar(capa, @"bounds", dura, hora, ^id(double ms) {
            CGSize lado = ((UIImage *)dibujos[(NSUInteger)lround(u(ms) * LPNiveles)]).size;
            return [NSValue valueWithCGRect:CGRectMake(0, 0, lado.width, lado.height)];
        });
    }
}

- (void)quitarDesenfoque {
    for (NSString *campo in @[@"colors", @"locations", @"bounds", @"cornerRadius"]) {
        [_orbe removeAnimationForKey:campo];
    }
    [_estrellas removeAnimationForKey:@"position"];
    [_dentro removeAnimationForKey:@"position"];
    for (CALayer *estrella in _estrellas.sublayers) {
        [estrella removeAnimationForKey:@"contents"];
        [estrella removeAnimationForKey:@"bounds"];
    }
}

/* Los dibujos intermedios se hacen con el primer pintado, no al cambiar de pestaña. Los desenfocados, con la mitad de
 * píxeles: no tienen detalle. */
- (void)hacerNiveles {
    if (_niveles != nil && _nivelesPara == _puntos) {
        return;
    }
    _nivelesPara = _puntos;
    _niveles = [NSMutableArray array];
    for (int c = 0; c < LP_ESTRELLA_CLASES; c++) {
        NSMutableArray *dibujos = [NSMutableArray array];
        for (int k = 0; k <= LPNiveles; k++) {
            lp_es_punto punto = lp_es_orbe_mezcla(1, (double)k / LPNiveles).estrellas[c];
            [dibujos addObject:[self punto:punto pixeles:[self escala] / (2 * k > LPNiveles ? 2 : 1)]];
        }
        [_niveles addObject:dibujos];
    }
}

#pragma mark - Las piezas

- (CGRect)marco:(CGRect)r {
    return CGRectMake(r.origin.x * _puntos, r.origin.y * _puntos, r.size.width * _puntos, r.size.height * _puntos);
}

- (void)ponerFondo:(const lp_lienzo *)lienzo {
    CGRect todo = self.bounds;
    _lejos.frame = todo;
    _sobre.frame = todo;
    _fondo.frame = todo;
    _detras.frame = todo;
    _velo.frame = todo;
    for (CALayer *grupo in _grupos) {
        grupo.frame = todo;
    }
    /* El halo va con el orbe, y el suelo con los botones y la zona segura. */
    if (_fondo.contents != nil && CGSizeEqualToSize(_medida, todo.size) && CGRectEqualToRect(_colocada, _segura)) {
        return;
    }
    _medida = todo.size;
    _segura = _colocada;
    size_t ancho = (size_t)ceil(lienzo->ancho / LPFondoReducido), alto = (size_t)ceil(lienzo->alto / LPFondoReducido);
    NSMutableData *pixeles = [NSMutableData dataWithLength:ancho * alto * 4];
    lp_fondo_pintar(pixeles.mutableBytes, ancho, alto, lienzo);
    CGDataProviderRef origen = CGDataProviderCreateWithCFData((__bridge CFDataRef)pixeles);
    CGColorSpaceRef espacio = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGImageRef imagen = CGImageCreate(ancho, alto, 8, 32, ancho * 4, espacio, (CGBitmapInfo)kCGImageAlphaNoneSkipLast,
                                      origen, NULL, true, kCGRenderingIntentDefault);
    _fondo.contents = (__bridge id)imagen;
    CGImageRelease(imagen);
    CGDataProviderRelease(origen);
    CGColorSpaceRelease(espacio);
}

/* Un punto con su resplandor. */
- (UIImage *)punto:(lp_es_punto)punto {
    return [self punto:punto pixeles:[self escala]];
}

- (UIImage *)punto:(lp_es_punto)punto pixeles:(CGFloat)pixeles {
    CGFloat lado = ceil(punto.halo * _puntos) + 2;
    UIGraphicsImageRendererFormat *formato = [[UIGraphicsImageRendererFormat alloc] init];
    formato.scale = pixeles;
    formato.opaque = NO;
    formato.preferredRange = UIGraphicsImageRendererFormatRangeStandard;
    double donde[LP_ES_PERFIL], alfas[LP_ES_PERFIL];
    uint32_t tonos[LP_ES_PERFIL];
    CGFloat sitios[LP_ES_PERFIL];
    NSMutableArray *colores = [NSMutableArray arrayWithCapacity:LP_ES_PERFIL];
    lp_es_punto_perfil(&punto, donde, alfas, tonos);
    for (int i = 0; i < LP_ES_PERFIL; i++) {
        sitios[i] = donde[i];
        [colores addObject:(id)LPColor(tonos[i], alfas[i]).CGColor];
    }
    CGColorSpaceRef espacio = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGGradientRef degradado = CGGradientCreateWithColors(espacio, (__bridge CFArrayRef)colores, sitios);
    CGPoint centro = CGPointMake(lado / 2, lado / 2);
    UIGraphicsImageRenderer *pintor = [[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(lado, lado) format:formato];
    UIImage *imagen = [pintor imageWithActions:^(UIGraphicsImageRendererContext *contexto) {
        CGContextDrawRadialGradient(contexto.CGContext, degradado, centro, 0, centro, punto.halo * self->_puntos / 2, 0);
    }];
    CGGradientRelease(degradado);
    CGColorSpaceRelease(espacio);
    return imagen;
}

- (void)ponerOrbe:(const lp_escena *)escena lienzo:(const lp_lienzo *)lienzo {
    lp_es_orbe piel = lp_es_orbe_piel();
    lp_es_borroso borroso = lp_es_borroso_piel();
    const lp_es_punto *clases = escena->borroso ? borroso.estrellas : piel.estrellas;
    _radio = escena->orbe_radio * _puntos;
    CGFloat radio = escena->borroso ? borroso.radio * _puntos : _radio;
    CGPoint centro = CGPointMake(escena->orbe_x * _puntos, escena->orbe_y * _puntos);
    _orbe.bounds = CGRectMake(0, 0, 2 * radio, 2 * radio);
    _orbe.position = centro;
    _orbe.cornerRadius = radio;
    if (escena->borroso) {
        NSMutableArray *colores = [NSMutableArray arrayWithCapacity:LP_ES_BORROSO];
        NSMutableArray<NSNumber *> *sitios = [NSMutableArray arrayWithCapacity:LP_ES_BORROSO];
        for (int i = 0; i < LP_ES_BORROSO; i++) {
            [colores addObject:(id)LPColor(borroso.colores[i], borroso.alfas[i]).CGColor];
            [sitios addObject:@(borroso.sitios[i])];
        }
        _orbe.colors = colores;
        _orbe.locations = sitios;
    } else {
        _orbe.colors = @[(id)LPColor(piel.dentro, 1).CGColor, (id)LPColor(piel.dentro, 1).CGColor,
                         (id)LPColor(piel.borde, 1).CGColor, (id)LPColor(piel.filo, 1).CGColor];
        _orbe.locations = @[@0, @(piel.liso), @(piel.filo_desde), @1];
    }
    _estrellas.frame = _orbe.bounds;
    _dentro.frame = _orbe.bounds;

    UIImage *puntos[LP_ESTRELLA_CLASES];
    for (int i = 0; i < LP_ESTRELLA_CLASES; i++) {
        puntos[i] = clases[i].centro > 0 ? [self punto:clases[i]] : nil; /* desenfocadas, las pequeñas no se ven */
    }
    [self hacerNiveles];
    _estrellas.sublayers = nil;
    for (size_t i = 0; i < piel.campo_n; i++) {
        lp_estrella estrella = lp_estrella_en(&piel.campo[i], i, 0);
        UIImage *imagen = puntos[estrella.clase];
        CALayer *capa = [CALayer layer];
        capa.bounds = CGRectMake(0, 0, imagen.size.width, imagen.size.height);
        capa.contents = (__bridge id)imagen.CGImage;
        capa.contentsScale = [self escala];
        capa.position = [self sitio:estrella];
        capa.opacity = (float)estrella.luz;
        [_estrellas addSublayer:capa];
    }
    _detras.sublayers = nil;
    _dentro.sublayers = nil;
    [_animacion ponerDetras:_detras dentro:_dentro centro:centro radio:_radio lienzo:lienzo];
}

- (CGPoint)sitio:(lp_estrella)estrella {
    CGFloat centro = _orbe.bounds.size.width / 2;
    return CGPointMake(centro + _radio * estrella.x, centro + _radio * estrella.y);
}

- (void)ponerGrupo:(lp_es_grupo)grupo de:(const lp_escena *)escena {
    CALayer *caja = _grupos[grupo];
    [caja removeAllAnimations];
    caja.opacity = 1;
    if (_anilloFoco.superlayer == caja) {
        _anilloFoco = nil;
    }
    caja.sublayers = nil;
    for (size_t i = 0; i < escena->n; i++) {
        const lp_pieza *pieza = &escena->piezas[i];
        if (pieza->grupo != grupo) {
            continue;
        }
        CALayer *capa = [LPPiezas capa:pieza puntos:_puntos escala:[self escala]];
        UIImage *imagen = pieza->que == LP_PZ_CARATULA && _caratula != nil ? _caratula(pieza->imagen) : nil;
        if (imagen != nil) {
            capa.contents = (__bridge id)imagen.CGImage;
            capa.contentsGravity = kCAGravityResizeAspectFill;
            capa.minificationFilter = kCAFilterTrilinear; /* se encoge mucho: sin esto, bordes dentados */
            capa.masksToBounds = YES;
        }
        [caja addSublayer:capa];
        if (lp_es_anillo(pieza)) {
            _anilloFoco = capa;
        }
    }
}

- (void)ponerConsejos:(const lp_escena *)escena {
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _consejo.frame = self.bounds;
    _consejo.sublayers = nil;
    for (int i = 0; i < LP_CONSEJOS; i++) {
        lp_consejo uno;
        lp_consejo_componer(i, escena->orbe_x, escena->orbe_y, LPMedir, NULL, &uno);
        CALayer *capa = [CALayer layer];
        capa.frame = _consejo.bounds;
        capa.opacity = 0;
        for (size_t k = 0; k < uno.n; k++) {
            [capa addSublayer:[LPPiezas capa:&uno.piezas[k] puntos:_puntos escala:[self escala]]];
        }
        [_consejo addSublayer:capa];
    }
    [CATransaction commit];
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
        [boton addTarget:self action:@selector(tocado:) forControlEvents:UIControlEventTouchUpInside];
        [self addSubview:boton];
        [_botones addObject:boton];
    }
    for (NSUInteger i = 0; i < _botones.count; i++) {
        const lp_toque *toque = &_escena.toques[i];
        _botones[i].frame = [self marco:CGRectMake(toque->x, toque->y, toque->ancho, toque->alto)];
        _botones[i].accessibilityLabel = @(toque->nombre);
        _botones[i].accessibilityTraits = UIAccessibilityTraitButton | (toque->elegida ? UIAccessibilityTraitSelected : 0);
    }
}

- (void)tocado:(UIButton *)boton {
    NSUInteger i = (NSUInteger)boton.tag;
    if (i < _escena.toques_n && _alTocar != nil) {
        _alTocar(_escena.toques[i].que, _escena.toques[i].indice);
    }
}

#pragma mark - Lo que se mueve

/* Todo empieza a la vez y con la hora de estas capas, que con el reloj parado no corre.
 * «conPaso»: además, lo de «conectar» se apaga y entra lo de «conectando».
 * Sin «desdeCero», lo que ya había empezado sigue por donde iba. */
- (void)animar:(BOOL)conPaso desdeCero:(BOOL)desdeCero {
    if (!_pintada || self.window == nil) {
        return;
    }
    if (_pasoOrbe != LPOrbeNada) {
        return; /* los anillos y las letras son del paso, y ya están puestos */
    }
    CFTimeInterval hora = [self.layer convertTime:CACurrentMediaTime() fromLayer:nil];
    BOOL enCurso = _modo == LP_ES_EN_CURSO;
    if (desdeCero || !_hayHora) {
        _horaEstrellas = hora;
        _hayHora = YES;
    }
    if (enCurso && (desdeCero || !_enMarcha)) {
        _horaConectando = hora;
        _conPaso = conPaso;
        _enMarcha = YES;
    }
    BOOL paso = enCurso && _conPaso;

    const BOOL quieto = UIAccessibilityIsReduceMotionEnabled();
    if (!quieto && (desdeCero || [_estrellas.sublayers.firstObject animationForKey:@"sitio"] == nil)) {
        [self animarEstrellas:_horaEstrellas];
    }
    for (int i = 0; i < LP_ES_GRUPOS; i++) {
        CALayer *capa = _grupos[i];
        [capa removeAnimationForKey:@"paso"];
        if (enCurso) {
            [CATransaction begin];
            [CATransaction setDisableActions:YES];
            capa.opacity = (float)[self luzDe:(lp_es_grupo)i en:INFINITY];
            [CATransaction commit];
        }
        if (paso) {
            [self animarPaso:(lp_es_grupo)i hora:_horaConectando];
        }
    }
    if (enCurso) {
        [LPOrbeAnimacion preparar];
        _animacion.soloHalo = quieto;
        [_animacion empezar:_horaConectando + self.esperaAnillos];
        [self turnarConsejos:_horaConectando + self.esperaAnillos];
    } else {
        [_animacion parar];
        [self quitarConsejos];
    }
}

/* Entra el primero, y luego se turnan solos: una vuelta entera de los tres, que se repite. «hora»: la de los anillos. */
- (void)turnarConsejos:(CFTimeInterval)hora {
    const double entra = lp_consejo_entra_dura(), desde = lp_consejo_desde(), vuelta = lp_consejo_vuelta();
    [self poner:@"opacity" valores:[self valores:entra de:^double(double ms) { return lp_consejo_entra(ms); }] cuando:nil
             en:_consejo hora:hora dura:entra desfase:0 veces:1 clave:@"entra"];
    [_consejo.sublayers enumerateObjectsUsingBlock:^(CALayer *capa, NSUInteger i, BOOL *fin) {
        NSArray *luces = [self valores:vuelta de:^double(double ms) { return lp_consejo_luz((int)i, desde + ms); }];
        [self poner:@"opacity" valores:luces cuando:nil en:capa hora:hora + desde / 1000 dura:vuelta desfase:0
              veces:HUGE_VALF clave:@"turno"];
    }];
}

- (void)quitarConsejos {
    [_consejo removeAllAnimations];
    for (CALayer *capa in _consejo.sublayers) {
        [capa removeAllAnimations];
    }
}

- (NSArray<NSNumber *> *)valores:(double)dura de:(double (^)(double ms))valor {
    const NSUInteger n = (NSUInteger)ceil(dura / LPCadaFotograma);
    NSMutableArray<NSNumber *> *valores = [NSMutableArray arrayWithCapacity:n + 1];
    for (NSUInteger i = 0; i <= n; i++) {
        [valores addObject:@(valor(dura * i / n))];
    }
    return valores;
}

#pragma mark - Entrar y salir del juego por el orbe

- (BOOL)entrarAlJuego:(void (^)(void))alAcabar {
    return _modo == LP_ES_EN_CURSO && _enMarcha && [self empezarOrbe:LPOrbeEntra alAcabar:alAcabar];
}

- (BOOL)salirDelJuego:(void (^)(void))alAcabar {
    return [self empezarOrbe:LPOrbeSale alAcabar:alAcabar];
}

- (BOOL)empezarOrbe:(LPOrbePaso)paso alAcabar:(void (^)(void))alAcabar {
    [self layoutIfNeeded]; /* puede venir de otra pantalla */
    if (!_pintada || self.window == nil || _escena.borroso || !LPOrbeAnimacion.lista
        || UIAccessibilityIsReduceMotionEnabled()) {
        return NO;
    }
    [self quitarDesenfoque];
    _pasoOrbe = paso;
    _horaOrbe = [self ahora];
    _alAcabarOrbe = [alAcabar copy];
    self.backgroundColor = UIColor.clearColor; /* detrás está el juego */
    [self seguirOrbe];
    return YES;
}

/* Lo pone todo con sus horas; repetirlo no lo empieza de nuevo. */
- (void)seguirOrbe {
    const LPOrbePaso paso = _pasoOrbe;
    const double esquina = [LPOrbeAnimacion esquina:self.bounds centro:_orbe.position puntos:_puntos];
    const double dura = [LPOrbeAnimacion dura:paso esquina:esquina];
    if (paso == LPOrbeEntra) {
        CFTimeInterval anillos = _horaConectando + self.esperaAnillos;
        [_animacion acabar:_horaOrbe desde:anillos];
        /* El consejo se va con los textos, desde como estuviera. */
        const double ahora = lp_consejo_entra((_horaOrbe - anillos) * 1000);
        NSArray *luz = [LPOrbeAnimacion valores:paso de:^double(lp_or_instante v) { return ahora * v.textos; } esquina:esquina];
        [self poner:@"opacity" valores:luz cuando:nil en:_consejo hora:_horaOrbe dura:dura desfase:0 veces:1 clave:@"entra"];
    } else {
        NSArray *halo = [LPOrbeAnimacion valores:paso de:^double(lp_or_instante v) { return v.halo; } esquina:esquina];
        [_animacion bajarHalo:halo hora:_horaOrbe dura:dura];
        [self quitarConsejos];
    }
    for (int i = 0; i < LP_ES_GRUPOS; i++) {
        CALayer *grupo = _grupos[i];
        [grupo removeAnimationForKey:@"paso"];
        if (paso == LPOrbeEntra && grupo.opacity > 0) {
            /* Si aún no había acabado de entrar, desde donde estaba. */
            const double ahora = _conPaso ? [self luzDe:(lp_es_grupo)i en:(_horaOrbe - _horaConectando) * 1000] : 1;
            NSArray *luz = [LPOrbeAnimacion valores:paso de:^double(lp_or_instante v) {
                const double suya = i == LP_GR_BARRA ? v.barra : v.textos;
                return ahora * suya;
            } esquina:esquina];
            [self poner:@"opacity" valores:luz cuando:nil en:grupo hora:_horaOrbe dura:dura desfase:0 veces:1 clave:@"paso"];
        }
        if (paso == LPOrbeSale) {
            [CATransaction begin];
            [CATransaction setDisableActions:YES];
            grupo.opacity = i == LP_GR_BARRA ? 1 : 0; /* la barra sale ya aquí, un poco antes que lo demás */
            if (i == LP_GR_BARRA) {
                NSArray *luz = [LPOrbeAnimacion valores:paso de:^double(lp_or_instante v) { return v.barra; } esquina:esquina];
                [self poner:@"opacity" valores:luz cuando:nil en:grupo hora:_horaOrbe dura:dura desfase:0 veces:1 clave:@"paso"];
            }
            [CATransaction commit];
        }
    }
    __weak LPEscenaVista *yo = self;
    [_circulo empezar:paso lejos:_lejos orbe:_orbe sobre:_sobre centro:_orbe.position puntos:_puntos hora:_horaOrbe
             alAcabar:^{
        [yo orbeAcabado];
    }];
}

- (void)orbeAcabado {
    void (^alAcabar)(void) = _alAcabarOrbe;
    _alAcabarOrbe = nil;
    if (alAcabar != nil) {
        alAcabar();
    }
}

- (CALayer *)velo {
    return _velo;
}

- (void)orbeEnReposo {
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [_velo removeAllAnimations]; /* el aviso se puede quedar sin cerrar: la app se va al fondo */
    _velo.opacity = 0;
    [CATransaction commit];
    if (_pasoOrbe == LPOrbeNada) {
        return;
    }
    _pasoOrbe = LPOrbeNada;
    _alAcabarOrbe = nil;
    self.backgroundColor = UIColor.blackColor;
    [_circulo parar];
    [_animacion parar];
    [self quitarConsejos];
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    for (int i = 0; i < LP_ES_GRUPOS; i++) {
        [_grupos[i] removeAnimationForKey:@"paso"];
        _grupos[i].opacity = _modo == LP_ES_EN_CURSO ? (float)[self luzDe:(lp_es_grupo)i en:INFINITY] : 1;
    }
    [CATransaction commit];
    [self animar:NO desdeCero:NO];
}

- (void)volverDelJuego:(NSArray<CALayer *> *)otras {
    for (CALayer *capa in [_grupos arrayByAddingObjectsFromArray:otras]) {
        if (capa == _grupos[LP_GR_BARRA]) {
            continue; /* ya ha salido */
        }
        CABasicAnimation *sale = [CABasicAnimation animationWithKeyPath:@"opacity"];
        sale.fromValue = @0;
        sale.toValue = @1;
        sale.duration = lp_or_vuelve_dura() / 1000; /* en línea recta; acaba en su sitio y se quita sola */
        [capa addAnimation:sale forKey:@"paso"];
        if (!UIAccessibilityIsReduceMotionEnabled()) {
            LPAnimar(capa, @"transform.scale", lp_or_vuelve_escala_dura(), [capa convertTime:CACurrentMediaTime() fromLayer:nil],
                     ^id(double ms) { return @(lp_or_vuelve_escala(ms)); });
        }
    }
}

#pragma mark - Al encenderse

- (void)llegar:(double (^)(lp_es_grupo grupo, double ms))luz dura:(double)dura yaVan:(double)yaVan {
    if (luz == nil && _llegan == nil) {
        return;
    }
    _llegan = [luz copy];
    _llegaDura = dura;
    _horaLlegan = [self ahora] - yaVan / 1000;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    for (CALayer *grupo in _grupos) {
        [grupo removeAnimationForKey:@"opacity"];
    }
    [self ponerLlegada];
    [CATransaction commit];
}

- (void)ponerLlegada {
    if (_llegan == nil) {
        return;
    }
    if ([self ahora] - _horaLlegan >= _llegaDura / 1000) {
        _llegan = nil;
        return;
    }
    double (^luz)(lp_es_grupo, double) = _llegan;
    for (int i = 0; i < LP_ES_GRUPOS; i++) {
        LPAnimar(_grupos[i], @"opacity", _llegaDura, _horaLlegan, ^id(double ms) { return @(luz((lp_es_grupo)i, ms)); });
    }
}

- (void)animarPaso:(lp_es_grupo)grupo hora:(CFTimeInterval)hora {
    [self apagar:_grupos[grupo] hora:hora valor:^double(double ms) { return [self luzDe:grupo en:ms]; }];
    if (!_lanza && grupo == LP_GR_CUERPO && _anilloFoco != nil) {
        [self apagar:_anilloFoco hora:hora valor:^double(double ms) { return lp_es_paso_anillo(ms); }];
    }
}

- (void)apagar:(CALayer *)capa hora:(CFTimeInterval)hora valor:(double (^)(double ms))valor {
    double dura = _lanza ? lp_es_lanza_dura() : lp_es_paso_dura();
    [self poner:@"opacity" valores:[self valores:dura de:valor] cuando:nil en:capa hora:hora dura:dura desfase:0 veces:1 clave:@"paso"];
}

/* Una vuelta entera, vida a vida. Al acabar una y empezar la siguiente hay dos claves en el mismo instante: ahí
 * salta de sitio, apagada. */
- (void)animarEstrellas:(CFTimeInterval)hora {
    const NSUInteger n = LP_ESTRELLA_VIDAS * LP_ESTRELLA_CLAVES;
    const double vuelta = LP_ESTRELLA_VIDAS * LP_ESTRELLA_VIDA_MS;
    lp_es_orbe piel = lp_es_orbe_piel();
    NSMutableArray<NSNumber *> *cuando = [NSMutableArray arrayWithCapacity:n];
    for (int vida = 0; vida < LP_ESTRELLA_VIDAS; vida++) {
        for (size_t k = 0; k < LP_ESTRELLA_CLAVES; k++) {
            [cuando addObject:@((vida + lp_estrella_clave(k)) / LP_ESTRELLA_VIDAS)];
        }
    }
    for (size_t i = 0; i < _estrellas.sublayers.count && i < piel.campo_n; i++) {
        NSMutableArray<NSValue *> *sitios = [NSMutableArray arrayWithCapacity:n];
        NSMutableArray<NSNumber *> *luces = [NSMutableArray arrayWithCapacity:n];
        for (int vida = 0; vida < LP_ESTRELLA_VIDAS; vida++) {
            for (size_t k = 0; k < LP_ESTRELLA_CLAVES; k++) {
                lp_estrella estrella = lp_estrella_vida(&piel.campo[i], i, vida, lp_estrella_clave(k));
                [sitios addObject:[NSValue valueWithCGPoint:[self sitio:estrella]]];
                [luces addObject:@(estrella.luz)];
            }
        }
        CALayer *capa = _estrellas.sublayers[i];
        double desfase = lp_estrella_fase(&piel.campo[i]) * LP_ESTRELLA_VIDA_MS;
        [self poner:@"position" valores:sitios cuando:cuando en:capa hora:hora dura:vuelta desfase:desfase
              veces:HUGE_VALF clave:@"sitio"];
        [self poner:@"opacity" valores:luces cuando:cuando en:capa hora:hora dura:vuelta desfase:desfase
              veces:HUGE_VALF clave:@"luz"];
    }
}

/* Los tiempos, en milisegundos. «cuando»: el instante de cada valor, de 0 a 1; sin él, repartidos por igual. */
- (void)poner:(NSString *)campo valores:(NSArray *)valores cuando:(NSArray<NSNumber *> *)cuando en:(CALayer *)capa
         hora:(CFTimeInterval)hora dura:(double)dura desfase:(double)desfase veces:(float)veces clave:(NSString *)clave {
    CAKeyframeAnimation *animacion = [CAKeyframeAnimation animationWithKeyPath:campo];
    animacion.values = valores;
    animacion.keyTimes = cuando;
    animacion.calculationMode = kCAAnimationLinear;
    animacion.duration = dura / 1000;
    animacion.repeatCount = veces;
    animacion.beginTime = hora;
    animacion.timeOffset = desfase / 1000;
    animacion.fillMode = kCAFillModeBoth;
    animacion.removedOnCompletion = NO;
    [capa addAnimation:animacion forKey:clave];
}

#pragma mark - Para la autoprueba

- (NSUInteger)descolocadas {
    NSUInteger mal = 0;
    NSUInteger vistas[LP_ES_GRUPOS] = { 0 };
    for (size_t i = 0; i < _escena.n; i++) {
        const lp_pieza *pieza = &_escena.piezas[i];
        NSArray<CALayer *> *capas = _grupos[pieza->grupo].sublayers;
        CALayer *capa = vistas[pieza->grupo] < capas.count ? capas[vistas[pieza->grupo]] : nil;
        vistas[pieza->grupo]++;
        mal += ![LPPiezas capa:capa enSuSitio:pieza puntos:_puntos];
    }
    return mal;
}

- (NSArray<NSString *> *)toques {
    NSMutableArray<NSString *> *nombres = [NSMutableArray array];
    for (UIButton *boton in _botones) {
        [nombres addObject:boton.accessibilityLabel ?: @""];
    }
    return nombres;
}

- (NSUInteger)consejosEnMarcha {
    NSUInteger n = 0;
    for (CALayer *capa in _consejo.sublayers) {
        n += capa.sublayers.count > 1 && [capa animationForKey:@"turno"] != nil && [_consejo animationForKey:@"entra"] != nil;
    }
    return n;
}

- (NSUInteger)anillos {
    return _animacion.puestos;
}

- (NSUInteger)anillosEnMarcha {
    return _animacion.enMarcha;
}

@end
