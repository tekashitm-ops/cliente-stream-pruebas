#import "LPEmparejarHoja.h"
#import "LPAjustesEscena.h"
#import "LPEmparejarEscena.h"
#import "LPFondoPagina.h"
#import "LPLaboratorio.h"
#import "LPPiezas.h"
#import "LPSonido.h"
#import "LPSonidoPasos.h"
#import "LPTeclas.h"
#import "LPTexto.h"
#import "lp_movimiento.h"

#import <QuartzCore/QuartzCore.h>

static const CFTimeInterval LPParpadeo = 1; /* [APROX] en la fuente parpadea; no se ha medido cada cuánto */
static const CFTimeInterval LPHastaVerlas = 0.35; /* [APROX] lo que se tarda en ver que las tarjetas se han movido */
static NSString * const LPAbajo = @"transform.translation.y";

static double LPMedir(void *quien, const char *texto, double mayuscula, lp_es_letra letra) {
    return [LPTexto ancho:@(texto) ?: @"" mayuscula:mayuscula letra:letra];
}

/* Una página entera: se apaga y se encoge toda a la vez. */
@interface LPEmparejarPagina : UIView
@property (nonatomic, readonly) CALayer *fijo, *cursor, *recuadros, *foco; /* recuadros: los que se apagan, del teclado */
@property (nonatomic, readonly) CAGradientLayer *estela;
@property (nonatomic, readonly) UIView *secreto; /* el PIN o la dirección */
@end

@implementation LPEmparejarPagina

- (instancetype)initWithFrame:(CGRect)marco {
    self = [super initWithFrame:marco];
    self.userInteractionEnabled = NO;
    _fijo = [CALayer layer];
    _cursor = [CALayer layer];
    _recuadros = [CALayer layer];
    _foco = [CALayer layer];
    _estela = [CAGradientLayer layer];
    _estela.startPoint = CGPointMake(0, 0.5);
    _estela.endPoint = CGPointMake(1, 0.5);
    _estela.locations = @[@0, @0.35, @1];
    _estela.hidden = YES;
    _secreto = [[UIView alloc] initWithFrame:self.bounds];
    [self.layer addSublayer:_fijo];
    [self addSubview:_secreto];
    for (CALayer *capa in @[_cursor, _recuadros, _foco, _estela]) {
        [self.layer addSublayer:capa];
    }
    return self;
}

@end

@implementation LPEmparejarHoja {
    lp_pm_datos _datos;
    lp_pm_escena _escena;
    lp_lienzo _lienzo;
    BOOL _pintada;
    CGSize _medida;
    UIEdgeInsets _seguro;
    CFTimeInterval _seToca; /* hasta esta hora no se ve lo que hay que tocar */
    CFTimeInterval _bajado; /* cuándo se puso el dedo; 0, sin dedo (VoiceOver) */
    CFTimeInterval _quietas; /* desde esta hora se sabe qué tarjeta se está tocando */
    CGFloat _altoFranja;    /* la del último aviso */
    BOOL _teclado;          /* el de la página ya está puesto: no vuelve a subir */
    CFTimeInterval _tecladoSeToca; /* hasta esta hora las teclas aún están subiendo */

    CALayer *_fondo, *_velo, *_franja, *_suyas, *_suyoFoco;
    LPEmparejarPagina *_pagina, *_vieja;
    LPTeclas *_teclas; /* de la página */
    UIView *_dialogo, *_lectura, *_toques;
}

- (instancetype)initWithFrame:(CGRect)marco {
    self = [super initWithFrame:marco];
    self.backgroundColor = UIColor.blackColor;
    self.clipsToBounds = YES;
    self.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
    _fondo = [CALayer layer];
    [self.layer addSublayer:_fondo];
    _dialogo = [[UIView alloc] init];
    _dialogo.userInteractionEnabled = NO;
    _dialogo.hidden = YES;
    _velo = [CALayer layer];
    _franja = [CALayer layer];
    _suyas = [CALayer layer];
    _suyoFoco = [CALayer layer];
    [_dialogo.layer addSublayer:_velo];
    [_dialogo.layer addSublayer:_franja];
    [_franja addSublayer:_suyas];
    [_franja addSublayer:_suyoFoco];
    _lectura = [[UIView alloc] init];
    _lectura.userInteractionEnabled = NO;
    _lectura.isAccessibilityElement = YES;
    _toques = [[UIView alloc] init];
    for (UIView *vista in @[_dialogo, _lectura, _toques]) {
        [self addSubview:vista];
    }
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(relojParado) name:LPLaboratorioRelojParado object:nil];
    return self;
}

/* Con el reloj del laboratorio parado, la estela empieza en su fotograma 0. */
- (void)relojParado {
    if (_pintada) {
        [self ponerEstela:_escena.espera];
    }
}

#pragma mark - Lo que se le pide

- (void)poner:(const lp_em_vista *)vista pcs:(NSArray<LPPCVisto *> *)pcs pc:(NSString *)pc pin:(NSString *)pin {
    const lp_em_vista antes = _datos.vista;
    const lp_pm_datos era = _datos;
    lp_pm_pc tarjetas[LP_EM_PCS];
    const size_t n = MIN(pcs.count, (NSUInteger)LP_EM_PCS);
    for (size_t i = 0; i < n; i++) {
        lp_pm_pc_llenar(&tarjetas[i], pcs[i].clave.UTF8String, pcs[i].nombre.UTF8String, pcs[i].emparejado);
    }
    lp_pm_poner_pcs(&_datos, tarjetas, n);
    lp_pm_poner(&_datos, vista, pc.UTF8String, pin.UTF8String);
    [LPSonido suena:lp_so_hoja_sale(&antes, vista)];
    if (!_pintada) {
        [self setNeedsLayout];
        return;
    }
    if (lp_pm_se_mueven(&era, &_datos)) {
        _quietas = [self hora] + LPHastaVerlas; /* un toque que ya iba a la de antes no vale para la de ahora */
    }
    const BOOL otra = lp_pm_otra_pagina(&antes, vista);
    if (otra) {
        [self despedir];
    }
    [self repintar];
    if (otra) {
        [self animarPagina];
    }
    if (antes.aviso != vista->aviso) {
        [self animarAviso:vista->aviso];
    }
    if (otra || vista->aviso) {
        UIAccessibilityPostNotification(UIAccessibilityScreenChangedNotification, vista->aviso ? _toques.subviews.firstObject : _lectura);
    }
}

- (NSArray<LPPCVisto *> *)sinSaltos:(NSArray<LPPCVisto *> *)pcs {
    lp_pm_pc van[LP_EM_PCS];
    const size_t n = MIN(pcs.count, (NSUInteger)LP_EM_PCS);
    for (size_t i = 0; i < n; i++) {
        lp_pm_pc_llenar(&van[i], pcs[i].clave.UTF8String, NULL, NO);
    }
    const size_t puesto = lp_pm_se_queda(&_datos, van, n);
    if (puesto == LP_PM_NINGUNO) {
        return pcs;
    }
    for (size_t i = 0; i < _datos.pcs_n; i++) {
        if (strcmp(_datos.pcs[i].clave, _datos.foco_pc) == 0) {
            NSMutableArray<LPPCVisto *> *todos = [pcs mutableCopy];
            [todos insertObject:[[LPPCVisto alloc] initConClave:self.pcElegido nombre:@(_datos.pcs[i].nombre) ?: @""
                                                     emparejado:_datos.pcs[i].emparejado] atIndex:puesto];
            return todos;
        }
    }
    return pcs;
}

- (NSString *)texto {
    return @(_datos.texto) ?: @"";
}

- (void)setTexto:(NSString *)texto {
    if (![texto getCString:_datos.texto maxLength:sizeof _datos.texto encoding:NSUTF8StringEncoding]) {
        memset(_datos.texto, 0, sizeof _datos.texto);
    }
    _datos.teclado.detras = 0; /* el cursor, al final de lo nuevo */
    if (_pintada) {
        [self repintar];
    }
}

- (void)setTapada:(BOOL)tapada {
    _tapada = tapada;
    _pagina.secreto.hidden = tapada;
    _vieja.secreto.hidden = tapada;
}

- (BOOL)tecleando {
    return lp_pm_tecleando(&_datos);
}

- (NSArray<NSString *> *)botones {
    NSMutableArray<NSString *> *titulos = [NSMutableArray array];
    for (size_t i = 0; i < _datos.vista.n; i++) {
        const lp_em_boton *boton = &_datos.vista.botones[i];
        const BOOL pc = boton->accion == LP_EM_PC && boton->cual < _datos.pcs_n;
        [titulos addObject:@(pc ? _datos.pcs[boton->cual].nombre : boton->titulo)];
    }
    return titulos;
}

- (NSString *)pcElegido {
    return @(lp_pm_pc_elegido(&_datos)) ?: @"";
}

- (void)boton:(LPBoton)boton {
    switch (boton) {
        case LPBotonArriba:    [self pulsar:LP_PM_ARRIBA]; break;
        case LPBotonAbajo:     [self pulsar:LP_PM_ABAJO]; break;
        case LPBotonIzquierda: [self pulsar:LP_PM_IZQUIERDA]; break;
        case LPBotonDerecha:   [self pulsar:LP_PM_DERECHA]; break;
        case LPBotonAceptar:   [self pulsar:LP_PM_ACEPTAR]; break;
        case LPBotonVolver:    [self pulsar:LP_PM_ATRAS]; break;
        case LPBotonAnterior:  [self tecla:LP_TE_L1]; break;
        case LPBotonSiguiente: [self tecla:LP_TE_R1]; break;
    }
}

- (void)triangulo {
    if (self.tecleando) {
        [self tecla:LP_TE_TRIANGULO];
    } else {
        [self pulsar:LP_PM_TRIANGULO];
    }
}

- (void)atajo:(LPAtajo)atajo {
    static const lp_te_boton teclas[] = { LP_TE_L2, LP_TE_R3, LP_TE_CUADRADO }; /* en el orden de LPAtajo */
    [self tecla:teclas[atajo]];
}

/* Las teclas tardan en subir: hasta entonces el mando no escribe. */
- (BOOL)sinTeclado {
    return !_teclado || [self hora] < _tecladoSeToca;
}

- (void)tecla:(lp_te_boton)boton {
    _datos.sin_teclado = [self sinTeclado];
    const lp_pm_datos antes = _datos;
    if (lp_pm_atajo(&_datos, boton)) {
        [self tecleadoDesde:&antes];
    }
}

- (void)mantenido {
    [self mantenida:_datos.foco escrita:YES];
}

- (BOOL)mantenida:(size_t)tecla escrita:(BOOL)escrita {
    _datos.sin_teclado = [self sinTeclado];
    const lp_pm_datos antes = _datos;
    if (!lp_pm_mantener(&_datos, tecla, escrita)) {
        return NO;
    }
    [self tecleadoDesde:&antes];
    return YES;
}

- (BOOL)recoger {
    const lp_pm_datos antes = _datos;
    if (!lp_pm_recoger(&_datos)) {
        return NO;
    }
    [self tecleadoDesde:&antes];
    return YES;
}

- (void)tecleadoDesde:(const lp_pm_datos *)antes {
    [LPSonido suena:lp_so_hoja(antes, &_datos, NO, LP_EM_VOLVER, LP_SO_AL_ACEPTAR)];
    [self hecho:NO accion:LP_EM_VOLVER foco:_datos.foco aviso:_datos.foco_aviso];
}

- (void)pulsar:(lp_pm_mando)boton {
    lp_em_accion accion = LP_EM_VOLVER;
    _datos.sin_teclado = [self sinTeclado];
    const lp_pm_datos antes = _datos;
    const BOOL hay = lp_pm_pulsar(&_datos, boton, &accion);
    [LPSonido suena:lp_so_hoja(&antes, &_datos, hay, accion, boton == LP_PM_ATRAS ? LP_SO_AL_VOLVER : LP_SO_AL_ACEPTAR)];
    [self hecho:hay accion:accion foco:antes.foco aviso:antes.foco_aviso];
}

- (void)bajado:(UIButton *)boton {
    _bajado = [self hora];
}

- (void)sinDedo {
    _bajado = 0;
}

- (void)tocado:(UIButton *)boton {
    const size_t i = (size_t)boton.tag;
    const CFTimeInterval bajado = _bajado > 0 ? _bajado : [self hora];
    _bajado = 0;
    if (i >= _escena.toques_n || [self hora] < _seToca || bajado < _quietas || (_escena.toques[i].que == LP_PM_TOCA_TECLA && (_teclas.yaHecha || [self hora] < _tecladoSeToca))) {
        return;
    }
    lp_em_accion accion = LP_EM_VOLVER;
    const lp_pm_datos antes = _datos;
    const BOOL hay = lp_pm_tocar(&_datos, _escena.toques[i].que, _escena.toques[i].indice, &accion);
    [LPSonido suena:lp_so_hoja(&antes, &_datos, hay, accion, LP_SO_AL_ACEPTAR)];
    [self hecho:hay accion:accion foco:antes.foco aviso:antes.foco_aviso];
}

/* Primero se ve dónde ha quedado el foco y luego se hace lo que toque, que puede cambiar la página. */
- (void)hecho:(BOOL)hay accion:(lp_em_accion)accion foco:(size_t)foco aviso:(size_t)aviso {
    if (_pintada) {
        [self repintar];
        if (_datos.foco != foco && _datos.vista.pagina == LP_EM_TARJETAS) {
            [self encender:_pagina.foco];
        }
        if (_datos.foco_aviso != aviso) {
            [self encender:_suyoFoco];
        }
    }
    if (hay && _alElegir != nil) {
        _alElegir(accion);
    }
}

#pragma mark - Cuándo se pinta

- (void)safeAreaInsetsDidChange {
    [super safeAreaInsetsDidChange];
    [self setNeedsLayout];
}

- (void)layoutSubviews {
    [super layoutSubviews];
    if (_datos.vista.titulo != NULL && self.window != nil && (!_pintada || [self otroSitio])) {
        [self repintar];
    }
}

- (BOOL)otroSitio {
    return !CGSizeEqualToSize(_medida, self.bounds.size) || !UIEdgeInsetsEqualToEdgeInsets(_seguro, self.safeAreaInsets);
}

- (void)repintar {
    static lp_pm_escena nueva; /* grande para la pila; todo esto va en el hilo principal */
    const UIEdgeInsets seguro = self.safeAreaInsets;
    lp_lienzo lienzo;
    if (!lp_es_lienzo(self.bounds.size.width, self.bounds.size.height,
                      (lp_margenes){ seguro.left, seguro.top, seguro.right, seguro.bottom }, &lienzo)) {
        return;
    }
    const BOOL otroSitio = !_pintada || [self otroSitio];
    _lienzo = lienzo;
    _medida = self.bounds.size;
    _seguro = seguro;
    lp_pm_componer(&_datos, &_lienzo, _lienzo.escala, LPMedir, NULL, &nueva);

    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    if (otroSitio) {
        [self ponerFondo];
        for (UIView *vista in @[_dialogo, _lectura, _toques]) {
            vista.frame = self.bounds;
        }
        _franja.frame = self.bounds;
    }
    const BOOL todo = otroSitio || _pagina == nil;
    if (_pagina == nil) {
        _pagina = [[LPEmparejarPagina alloc] initWithFrame:self.bounds];
        _pagina.secreto.hidden = _tapada;
        [self insertSubview:_pagina belowSubview:_dialogo];
        [self ponerTeclas];
    } else if (otroSitio) {
        _pagina.frame = self.bounds;
    }
    CALayer *capas[LP_PM_GRUPOS] = { _pagina.fijo, _pagina.secreto.layer, _pagina.cursor, _pagina.foco, _velo, _suyas, _suyoFoco };
    for (int i = 0; i < LP_PM_GRUPOS; i++) {
        /* Al irse el aviso se queda pintado: aún tiene que bajar. */
        const BOOL delAviso = i >= LP_PM_VELO;
        if ((delAviso && !_datos.vista.aviso) || (!todo && lp_pm_igual(&nueva, &_escena, (lp_pm_grupo)i))) {
            continue;
        }
        [self llenar:capas[i] con:&nueva grupo:(lp_pm_grupo)i];
    }
    if (_datos.vista.aviso) {
        _dialogo.hidden = NO;
        [_franja setValue:@0 forKeyPath:LPAbajo];
        _velo.opacity = 1; /* la suya, la de la pieza */
        _altoFranja = _medida.height - nueva.franja * _lienzo.escala;
    }
    if (todo) {
        [self ponerEstela:nueva.espera];
    }
    if (nueva.teclado_n > 0 && !_teclado && self.window != nil) {
        /* Sube con la página ya puesta. */
        const double dura = [LPTeclas subir:[LPTeclas capas:@[_pagina.fijo, _pagina.secreto.layer, _pagina.cursor, _pagina.foco]
                                                     piezas:nueva.piezas desde:nueva.teclado_desde n:nueva.teclado_n]
                                     puntos:_lienzo.escala espera:lp_teclado_espera()];
        _tecladoSeToca = [self hora] + dura / 1000;
        _teclado = YES;
    }
    const lp_pieza *antes = LPAnillo(&_escena), *ahora = LPAnillo(&nueva);
    _teclas.puntos = _lienzo.escala;
    _teclas.escala = MAX(1, self.traitCollection.displayScale);
    if (!todo && _datos.vista.pagina == LP_EM_TECLADO && antes != NULL && ahora != NULL && !lp_pieza_igual(antes, ahora)) {
        [_teclas apagar:antes];
    }
    _escena = nueva;
    _pintada = YES;
    [self parpadear];
    [CATransaction commit];
    [self ponerBotones];
}

/* El del foco; NULL si no hay. */
static const lp_pieza *LPAnillo(const lp_pm_escena *escena) {
    for (size_t i = 0; i < escena->n; i++) {
        if (escena->piezas[i].grupo == (lp_es_grupo)LP_PM_FOCO) {
            return &escena->piezas[i];
        }
    }
    return NULL;
}

- (void)ponerTeclas {
    if (_teclas == nil) {
        _teclas = [[LPTeclas alloc] init];
        __weak LPEmparejarHoja *yo = self;
        _teclas.recuadro = ^BOOL(NSInteger tag, lp_pieza *pieza) {
            return [yo recuadro:pieza de:(size_t)tag];
        };
        _teclas.alMantener = ^BOOL(NSInteger tag) {
            LPEmparejarHoja *mia = yo;
            return mia != nil && (size_t)tag < mia->_escena.toques_n && mia->_escena.toques[tag].que == LP_PM_TOCA_TECLA &&
                [mia mantenida:mia->_escena.toques[tag].indice escrita:NO]; /* con el dedo se escribe al soltar */
        };
    }
    _teclas.encima = _pagina.recuadros;
}

- (BOOL)recuadro:(lp_pieza *)pieza de:(size_t)i {
    if (i >= _escena.toques_n || _escena.toques[i].que != LP_PM_TOCA_TECLA || [self hora] < _seToca) {
        return NO;
    }
    const lp_pm_toque *q = &_escena.toques[i];
    const lp_te_toque toque = { .x = q->x, .y = q->y, .ancho = q->ancho, .alto = q->alto };
    *pieza = lp_te_anillo(&toque);
    return YES;
}

- (void)llenar:(CALayer *)capa con:(const lp_pm_escena *)escena grupo:(lp_pm_grupo)grupo {
    capa.sublayers = nil;
    for (size_t i = 0; i < escena->n; i++) {
        if (escena->piezas[i].grupo == (lp_es_grupo)grupo) {
            [capa addSublayer:[LPPiezas capa:&escena->piezas[i] puntos:_lienzo.escala escala:MAX(1, self.traitCollection.displayScale)]];
        }
    }
}

/* El mismo de los ajustes. */
- (void)ponerFondo {
    _fondo.frame = self.bounds;
    LPFondoPagina(_fondo, &_lienzo);
}

#pragma mark - Lo que se toca y lo que se oye

/* Botones transparentes encima de lo pintado: dan el toque, y a VoiceOver el nombre. */
- (void)ponerBotones {
    const CGFloat puntos = _lienzo.escala;
    for (size_t i = 0; i < _escena.toques_n; i++) {
        const lp_pm_toque *toque = &_escena.toques[i];
        UIButton *boton;
        if (i < _toques.subviews.count) {
            boton = (UIButton *)_toques.subviews[i];
        } else {
            boton = [UIButton buttonWithType:UIButtonTypeCustom];
            [boton addTarget:self action:@selector(tocado:) forControlEvents:UIControlEventTouchUpInside];
            [boton addTarget:self action:@selector(bajado:) forControlEvents:UIControlEventTouchDown];
            [boton addTarget:self action:@selector(sinDedo) forControlEvents:UIControlEventTouchCancel | UIControlEventTouchUpOutside];
            [_teclas vigilar:boton];
            [_toques addSubview:boton];
        }
        boton.tag = (NSInteger)i;
        boton.frame = CGRectMake(toque->x * puntos, toque->y * puntos, toque->ancho * puntos, toque->alto * puntos);
        boton.accessibilityLabel = @(toque->nombre);
        boton.accessibilityHint = toque->detalle != NULL ? @(toque->detalle) : nil;
        boton.accessibilityTraits = toque->que == LP_PM_TOCA_TECLA ? UIAccessibilityTraitKeyboardKey : UIAccessibilityTraitButton;
    }
    while (_toques.subviews.count > _escena.toques_n) {
        [_toques.subviews.lastObject removeFromSuperview];
    }
    NSMutableArray<NSString *> *leido = [NSMutableArray arrayWithObject:@(_datos.vista.titulo)];
    if (strcmp(_datos.vista.titulo, _datos.vista.mensaje) != 0) {
        [leido addObject:@(_datos.vista.mensaje)];
    }
    if (_datos.vista.nota != NULL && _datos.vista.nota != _datos.vista.mensaje) {
        [leido addObject:@(_datos.vista.nota)];
    }
    for (const char *cifra = _datos.pin; *cifra != '\0'; cifra++) {
        [leido addObject:[NSString stringWithFormat:@"%c", *cifra]]; /* de una en una */
    }
    _lectura.accessibilityLabel = [leido componentsJoinedByString:@"\n"];
    _lectura.accessibilityValue = _datos.vista.pagina == LP_EM_TECLADO && !_datos.vista.tapado ? self.texto : nil;
}

#pragma mark - Lo que se mueve

/* La hora de estas capas, que con el reloj del laboratorio parado no corre. */
- (CFTimeInterval)hora {
    return [self.layer convertTime:CACurrentMediaTime() fromLayer:nil];
}

- (void)ponerEstela:(BOOL)hay {
    CAGradientLayer *estela = _pagina.estela;
    [estela removeAllAnimations];
    estela.hidden = !hay;
    if (!hay) {
        return;
    }
    const CGFloat puntos = _lienzo.escala;
    const lp_lienzo lienzo = _lienzo;
    const lp_pieza quieta = lp_pm_estela(&lienzo, 0);
    estela.frame = CGRectMake(quieta.x * puntos, quieta.y * puntos, quieta.ancho * puntos, quieta.alto * puntos);
    estela.cornerRadius = quieta.radio * puntos;
    estela.masksToBounds = YES;
    estela.colors = @[(id)LPColor(quieta.color, 0.15).CGColor, (id)LPColor(quieta.color, 1).CGColor,
                      (id)LPColor(quieta.color, 1).CGColor];
    const CFTimeInterval hora = [self hora];
    NSDictionary<NSString *, id (^)(double)> *campos = @{
        @"position.x": ^id(double ms) {
            const lp_pieza p = lp_pm_estela(&lienzo, ms);
            return @((p.x + p.ancho / 2) * puntos);
        },
        @"bounds.size.width": ^id(double ms) {
            return @(lp_pm_estela(&lienzo, ms).ancho * puntos);
        },
        @"opacity": ^id(double ms) {
            return @(lp_pm_estela(&lienzo, ms).alfa);
        },
    };
    const double ciclo = lp_espera_ciclo();
    for (NSString *campo in campos) {
        LPAnimar(estela, campo, ciclo, hora, ^id(double ms) {
            return campos[campo](MIN(ms, ciclo - 0.01)); /* al final aún no ha empezado la siguiente */
        });
        CAAnimation *una = [[estela animationForKey:campo] copy];
        una.repeatCount = HUGE_VALF;
        [estela addAnimation:una forKey:campo];
    }
}

/* Con cada tecla vuelve a empezar encendido. */
- (void)parpadear {
    [_pagina.cursor removeAnimationForKey:@"parpadeo"];
    if (_pagina.cursor.sublayers.count == 0 || _datos.vista.aviso) {
        return;
    }
    CAKeyframeAnimation *animacion = [CAKeyframeAnimation animationWithKeyPath:@"opacity"];
    animacion.values = @[@1, @0];
    animacion.keyTimes = @[@0, @0.5, @1];
    animacion.calculationMode = kCAAnimationDiscrete;
    animacion.duration = LPParpadeo;
    animacion.beginTime = [self hora];
    animacion.repeatCount = HUGE_VALF;
    [_pagina.cursor addAnimation:animacion forKey:@"parpadeo"];
}

- (void)encender:(CALayer *)anillo {
    LPAnimar(anillo, @"opacity", LPCuantoDura(^BOOL(double ms) { return lp_foco_cambia(ms).fin; }), [self hora], ^id(double ms) {
        return @(lp_foco_cambia(ms).anillo);
    });
}

/* La página de ahora pasa a ser la que se va, ya sin anillo. */
- (void)despedir {
    [_vieja removeFromSuperview];
    _vieja = _pagina;
    _vieja.foco.hidden = YES;
    _pagina = nil;
    _teclado = NO;
}

/* Como entre dos páginas de los ajustes: la que se va se encoge y se apaga; luego crece la nueva. */
- (void)animarPagina {
    static NSString * const tamano = @"transform.scale";
    const CFTimeInterval hora = [self hora];
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_pagina_cambia(ms).fin; });
    LPEmparejarPagina *vieja = _vieja;
    const double luz = (vieja.layer.presentationLayer ?: vieja.layer).opacity; /* a medias, si se pulsa deprisa */
    _seToca = hora + lp_pagina_se_ve() / 1000;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    __weak LPEmparejarHoja *yo = self;
    [CATransaction setCompletionBlock:^{
        [vieja removeFromSuperview];
        LPEmparejarHoja *mio = yo;
        if (mio != nil && mio->_vieja == vieja) {
            mio->_vieja = nil;
        }
    }];
    vieja.layer.opacity = 0;
    LPAnimar(vieja.layer, @"opacity", dura, hora, ^id(double ms) { return @(luz * lp_pagina_cambia(ms).viejo); });
    LPAnimar(vieja.layer, tamano, dura, hora, ^id(double ms) { return @(lp_pagina_cambia(ms).viejo_escala); });
    LPAnimar(_pagina.layer, @"opacity", dura, hora, ^id(double ms) { return @(lp_pagina_cambia(ms).nuevo); });
    LPAnimar(_pagina.layer, tamano, dura, hora, ^id(double ms) { return @(lp_pagina_cambia(ms).nuevo_escala); });
    [CATransaction commit];
}

/* Como los diálogos de los ajustes: primero se oscurece lo de detrás y luego sube la franja con todo; al irse, al revés. */
- (void)animarAviso:(BOOL)entra {
    lp_dialogo_mov (*const en)(double) = entra ? lp_dialogo_entra : lp_dialogo_sale;
    const CFTimeInterval hora = [self hora];
    const double dura = LPCuantoDura(^BOOL(double ms) { return en(ms).fin; });
    const double recorrido = _altoFranja;
    if (entra) {
        _seToca = hora + lp_dialogo_se_ve() / 1000;
    }
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    __weak LPEmparejarHoja *yo = self;
    [CATransaction setCompletionBlock:^{
        LPEmparejarHoja *mio = yo;
        if (mio != nil && !mio->_datos.vista.aviso) {
            mio->_dialogo.hidden = YES;
        }
    }];
    if (!entra) {
        _velo.opacity = 0;
        [_franja setValue:@(recorrido) forKeyPath:LPAbajo];
    }
    LPAnimar(_velo, @"opacity", dura, hora, ^id(double ms) { return @(en(ms).velo); });
    LPAnimar(_franja, LPAbajo, dura, hora, ^id(double ms) { return @(en(ms).franja * recorrido); });
    [CATransaction commit];
}

@end
