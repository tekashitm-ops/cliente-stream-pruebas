#import "LPJuegosVista.h"
#import "LPPiezas.h"
#import "LPTeclas.h"
#import "LPTexto.h"
#import "lp_movimiento.h"

#import <QuartzCore/QuartzCore.h>

static NSString * const LPAbajo = @"transform.translation.y";
static const NSTimeInterval LPMantenerCaratula = 0.5; /* [APROX] como una tecla (LPTeclas) */
static const double LPCadaLuz = 250; /* ms entre dos puntos de las luces del foco: van despacio, y entre ellos en línea recta */

/* Se puede rodar empezando encima de una carátula, que es un botón. */
@interface LPJuegosRollo : UIScrollView
@end

@implementation LPJuegosRollo

- (BOOL)touchesShouldCancelInContentView:(UIView *)vista {
    return YES;
}

@end

/* Llena la pantalla y solo se queda los toques de sus botones: los demás son de las de debajo. Sin esto, la de las ventanas,
 * vacía y delante de todo, se quedaba los de las carátulas y las teclas. */
@interface LPJuegosCaja : UIView
@end

@implementation LPJuegosCaja

- (BOOL)pointInside:(CGPoint)punto withEvent:(UIEvent *)evento {
    for (UIView *suya in self.subviews) {
        if ([suya pointInside:[self convertPoint:punto toView:suya] withEvent:evento]) {
            return YES;
        }
    }
    return NO;
}

@end

@interface LPJuegosVista () <UIScrollViewDelegate, UIGestureRecognizerDelegate>
@end

@implementation LPJuegosVista {
    lp_je_datos _datos;
    lp_je_escena _escena;
    BOOL _hayDatos;
    BOOL _componiendo; /* recolocar el rollo también avisa de que ha rodado */
    BOOL _alFoco;      /* al pintar, rodar hasta lo que tiene el foco */
    BOOL _corre;       /* y ver cómo rueda: es la misma página */
    BOOL _pasa;        /* el foco viene de otro sitio de la misma página, _venia: se ve cómo cambia */
    lp_je_sitio _venia;
    BOOL _deArriba;    /* o de las pestañas */
    CGFloat _puntos;   /* de pantalla por cada uno del lienzo */
    CGRect _colocada;  /* la zona segura con que se pintó, y la pantalla entera */
    CGRect _entera;
    __weak CALayer *_luzDelAnillo;
    CFTimeInterval _horaFoco; /* desde cuándo está el foco donde está: por ella van sus luces. 0 = aún sin poner */
    NSMutableSet<NSNumber *> *_huecos; /* juegos pintados sin imagen: al llegarles, se encienden */
    NSMutableDictionary<NSNumber *, NSNumber *> *_llegadas; /* y a qué hora les ha llegado */
    CFTimeInterval _seToca;   /* antes, la página o la ventana que llega aún no se ve */
    UIView *_saliendo;        /* la foto de la página o de la ventana que se va */

    LPJuegosRollo *_rollo;
    NSArray<UIView *> *_cajas; /* una por grupo: abajo, una capa con lo pintado; encima, sus botones */
    NSArray<CALayer *> *_capas;
    NSArray<NSMutableArray<UIButton *> *> *_botones;
    LPTeclas *_teclas;
    BOOL _teclado; /* ya está puesto: no vuelve a subir */
}

- (instancetype)initWithFrame:(CGRect)marco {
    self = [super initWithFrame:marco];
    _rollo = [[LPJuegosRollo alloc] init];
    _rollo.delegate = self;
    _rollo.contentInsetAdjustmentBehavior = UIScrollViewContentInsetAdjustmentNever;
    _rollo.showsVerticalScrollIndicator = NO; /* la barra es la nuestra */
    _rollo.showsHorizontalScrollIndicator = NO;
    _rollo.scrollsToTop = NO;

    NSMutableArray *cajas = [NSMutableArray array], *capas = [NSMutableArray array], *botones = [NSMutableArray array];
    for (int i = 0; i < LP_JE_GRUPOS; i++) {
        UIView *caja = i == LP_JE_RUEDA || i == LP_JE_FOCO ? _rollo : [[LPJuegosCaja alloc] init];
        CALayer *capa = [CALayer layer];
        [caja.layer addSublayer:capa];
        [self addSubview:caja];
        [cajas addObject:caja];
        [capas addObject:capa];
        [botones addObject:[NSMutableArray array]];
    }
    _cajas = cajas;
    _capas = capas;
    _botones = botones;
    CALayer *recuadros = [CALayer layer];
    [_cajas[LP_JE_ANILLO].layer addSublayer:recuadros];
    _teclas = [[LPTeclas alloc] init];
    _teclas.encima = recuadros;
    __weak LPJuegosVista *yo = self;
    _teclas.recuadro = ^BOOL(NSInteger tag, lp_pieza *pieza) {
        return [yo recuadro:pieza de:(size_t)tag];
    };
    _teclas.alMantener = ^BOOL(NSInteger tag) {
        return [yo mantenida:(size_t)tag];
    };
    /* Al reconocerse corta el toque: al soltar, la carátula no se abre. */
    UILongPressGestureRecognizer *mantiene = [[UILongPressGestureRecognizer alloc] initWithTarget:self
                                                                                           action:@selector(caratulaMantenida:)];
    mantiene.minimumPressDuration = LPMantenerCaratula;
    mantiene.delegate = self;
    [self addGestureRecognizer:mantiene];
    _cajas[LP_JE_BARRA].userInteractionEnabled = NO;
    _cajas[LP_JE_AYUDA].userInteractionEnabled = NO; /* pisa la primera tarjeta, que se toca igual */
    return self;
}

#pragma mark - Cuándo se pinta

- (void)pintar:(const lp_je_datos *)datos {
    /* Al rodar con el dedo el foco se queda atrás: solo se va a buscarlo si cambia él. */
    _alFoco = _alFoco || !_hayDatos || datos->pagina != _datos.pagina || datos->foco.que != _datos.foco.que
        || datos->foco.indice != _datos.foco.indice;
    if (_alFoco || !_pintada || datos->sin_foco != _datos.sin_foco || datos->ventana.n != _datos.ventana.n) {
        _horaFoco = 0;
    }
    _corre = _hayDatos && datos->pagina == _datos.pagina;
    const BOOL pestanas = _hayDatos && datos->sin_foco != _datos.sin_foco; /* sube a ellas, o baja */
    _pasa = _corre && _pintada && datos->ventana.n == 0 && _datos.ventana.n == 0 && (pestanas || (!datos->sin_foco
        && (datos->foco.que != _datos.foco.que || datos->foco.indice != _datos.foco.indice)));
    _venia = _datos.foco;
    _deArriba = pestanas;
    /* De una página a otra, o una ventana que sale o se va: la foto de lo viejo se hace antes de pintar lo nuevo. */
    const BOOL seVe = _hayDatos && _pintada && !self.hidden && self.window != nil;
    const BOOL otraPagina = seVe && datos->pagina != _datos.pagina;
    const BOOL sale = seVe && !otraPagina && _datos.ventana.n == 0 && datos->ventana.n > 0;
    const BOOL quita = seVe && !otraPagina && _datos.ventana.n > 0 && datos->ventana.n == 0;
    UIView *foto = otraPagina ? [self snapshotViewAfterScreenUpdates:NO] : nil;
    CALayer *ventana = quita ? [self soltarVentana] : nil;
    _datos = *datos;
    _hayDatos = YES;
    [self componer];
    if (otraPagina) {
        [self pasarPagina:foto];
    } else if (sale) {
        [self entrarVentana];
    } else if (quita) {
        [self salirVentana:ventana];
    }
}

#pragma mark - De una página a otra, y las ventanas

/* [APROX] El paso de página de los ajustes (e4.md, 6): sin confirmar en la Portal para «Juegos», donde ninguna fuente lo
 * enseña. La vieja se encoge y se apaga; la nueva no empieza hasta que la otra ya no se ve, y crece. */
- (void)pasarPagina:(UIView *)foto {
    static NSString * const tamano = @"transform.scale";
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_pagina_cambia(ms).fin; });
    const BOOL quieto = UIAccessibilityIsReduceMotionEnabled();
    _seToca = CACurrentMediaTime() + lp_pagina_se_ve() / 1000;
    [_saliendo removeFromSuperview];
    _saliendo = foto;
    foto.frame = self.frame;
    foto.userInteractionEnabled = NO;
    [self.superview insertSubview:foto aboveSubview:self];
    CALayer *vieja = foto.layer, *nueva = self.layer;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [CATransaction setCompletionBlock:^{
        [foto removeFromSuperview];
    }];
    const CFTimeInterval hora = [nueva convertTime:CACurrentMediaTime() fromLayer:nil];
    vieja.opacity = 0;
    LPAnimar(vieja, @"opacity", dura, [vieja convertTime:CACurrentMediaTime() fromLayer:nil], ^id(double ms) {
        return @(lp_pagina_cambia(ms).viejo);
    });
    LPAnimar(nueva, @"opacity", dura, hora, ^id(double ms) { return @(lp_pagina_cambia(ms).nuevo); });
    if (!quieto) {
        LPAnimar(vieja, tamano, dura, [vieja convertTime:CACurrentMediaTime() fromLayer:nil], ^id(double ms) {
            return @(lp_pagina_cambia(ms).viejo_escala);
        });
        LPAnimar(nueva, tamano, dura, hora, ^id(double ms) { return @(lp_pagina_cambia(ms).nuevo_escala); });
    }
    [CATransaction commit];
}

/* Como un diálogo (e4.md, 6): primero el velo, y después sube la franja con lo suyo. [APROX]: el aviso de otro juego no se ha
 * visto en la Portal. Lo primero del grupo es el velo. */
- (void)entrarVentana {
    NSArray<CALayer *> *capas = _capas[LP_JE_ENCIMA].sublayers;
    if (capas.count < 2) {
        return;
    }
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_dialogo_entra(ms).fin; });
    const CGFloat recorrido = self.bounds.size.height - capas[1].frame.origin.y;
    _seToca = CACurrentMediaTime() + lp_dialogo_se_ve() / 1000;
    for (NSUInteger i = 0; i < capas.count; i++) {
        CALayer *capa = capas[i];
        const CFTimeInterval hora = [capa convertTime:CACurrentMediaTime() fromLayer:nil];
        if (i == 0) {
            const float velo = capa.opacity;
            LPAnimar(capa, @"opacity", dura, hora, ^id(double ms) { return @(velo * lp_dialogo_entra(ms).velo); });
        } else {
            LPAnimar(capa, LPAbajo, dura, hora, ^id(double ms) { return @(recorrido * lp_dialogo_entra(ms).franja); });
        }
    }
}

/* Las capas de la ventana que se va, aparte: al pintar lo nuevo se quedan puestas, encima. */
- (CALayer *)soltarVentana {
    CALayer *suelta = [CALayer layer];
    suelta.frame = self.bounds;
    for (CALayer *capa in [_capas[LP_JE_ENCIMA].sublayers copy]) {
        [suelta addSublayer:capa];
    }
    return suelta;
}

/* [APROX] Lo mismo al revés: baja la franja y después se va el velo. */
- (void)salirVentana:(CALayer *)suelta {
    NSArray<CALayer *> *capas = suelta.sublayers;
    if (capas.count < 2) {
        return;
    }
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_dialogo_sale(ms).fin; });
    const CGFloat recorrido = self.bounds.size.height - capas[1].frame.origin.y;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [CATransaction setCompletionBlock:^{
        [suelta removeFromSuperlayer];
    }];
    [self.layer addSublayer:suelta];
    for (NSUInteger i = 0; i < capas.count; i++) {
        CALayer *capa = capas[i];
        const CFTimeInterval hora = [capa convertTime:CACurrentMediaTime() fromLayer:nil];
        if (i == 0) {
            const float velo = capa.opacity;
            capa.opacity = 0;
            LPAnimar(capa, @"opacity", dura, hora, ^id(double ms) { return @(velo * lp_dialogo_sale(ms).velo); });
        } else {
            [capa setValue:@(recorrido) forKeyPath:LPAbajo];
            LPAnimar(capa, LPAbajo, dura, hora, ^id(double ms) { return @(recorrido * lp_dialogo_sale(ms).franja); });
        }
    }
    [CATransaction commit];
}

- (CALayer *)pagina {
    return _capas[LP_JE_FIJO];
}

- (CALayer *)soltarPagina {
    if (!_pintada || self.hidden) {
        return nil;
    }
    [_saliendo removeFromSuperview];
    [self.layer removeAllAnimations];
    CALayer *suelta = [CALayer layer];
    suelta.frame = self.bounds;
    suelta.opacity = (self.pagina.presentationLayer ?: self.pagina).opacity; /* si aún estaba entrando */
    for (CALayer *capa in [self.pagina.sublayers copy]) {
        [suelta addSublayer:capa];
    }
    _pintada = NO;
    _teclado = NO;
    return suelta;
}

- (void)irse {
    if (self.hidden) {
        return;
    }
    UIView *foto = self.window != nil ? [self snapshotViewAfterScreenUpdates:NO] : nil;
    [_saliendo removeFromSuperview];
    self.hidden = YES;
    _teclado = NO;
    if (foto == nil) {
        return;
    }
    foto.frame = self.frame;
    foto.userInteractionEnabled = NO;
    [self.superview insertSubview:foto aboveSubview:self];
    CALayer *capa = foto.layer;
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_es_lanza(LP_GR_CUERPO, ms) == 0; });
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [CATransaction setCompletionBlock:^{
        [foto removeFromSuperview];
    }];
    capa.opacity = 0;
    LPAnimar(capa, @"opacity", dura, [capa convertTime:CACurrentMediaTime() fromLayer:nil], ^id(double ms) {
        return @(lp_es_lanza(LP_GR_CUERPO, ms));
    });
    [CATransaction commit];
}

- (void)verAyuda:(BOOL)ver animada:(BOOL)animada {
    [LPPiezas ayuda:_capas[LP_JE_AYUDA] ver:ver animada:animada];
}

- (void)olvidar {
    _pintada = NO;
}

- (void)soltarImagenes {
    for (CALayer *grupo in _capas) {
        grupo.sublayers = nil;
    }
    _pintada = NO;
}

- (void)layoutSubviews {
    [super layoutSubviews];
    CGRect segura = UIEdgeInsetsInsetRect(self.bounds, self.safeAreaInsets);
    if (CGRectEqualToRect(segura, _colocada) && CGRectEqualToRect(self.bounds, _entera)) {
        return;
    }
    _colocada = segura;
    _entera = self.bounds;
    _pintada = NO;
    _alFoco = YES;
    [self componer];
}

- (void)safeAreaInsetsDidChange {
    [super safeAreaInsetsDidChange];
    [self setNeedsLayout];
}

- (void)scrollViewDidScroll:(UIScrollView *)rollo {
    if (!_componiendo) {
        [self componer];
    }
}

- (void)scrollViewWillBeginDragging:(UIScrollView *)rollo {
    [self pararDeCorrer];
}

- (BOOL)lienzo:(lp_lienzo *)lienzo {
    UIEdgeInsets seguro = self.safeAreaInsets;
    lp_margenes margenes = { seguro.left, seguro.top, seguro.right, seguro.bottom };
    return lp_es_lienzo(self.bounds.size.width, self.bounds.size.height, margenes, lienzo);
}

- (void)mover:(lp_dir)direccion en:(lp_je_datos *)datos {
    lp_lienzo lienzo;
    if ([self lienzo:&lienzo]) {
        lp_je_mover(datos, &lienzo, direccion);
    }
}

static double LPMedir(void *quien, const char *texto, double mayuscula, lp_es_letra letra) {
    return [LPTexto ancho:@(texto) ?: @"" mayuscula:mayuscula letra:letra];
}

- (void)componer {
    lp_lienzo lienzo;
    if (!_hayDatos || ![self lienzo:&lienzo]) {
        return;
    }
    _componiendo = YES;
    _puntos = lienzo.escala;
    lp_je_medir(&_datos, LPMedir, NULL);
    double rodado = _rollo.contentOffset.y / _puntos;
    if (_alFoco) {
        rodado = lp_je_rollo(&_datos, &lienzo);
    }
    /* Dónde se ve ahora: si aún venía corriendo, sigue desde ahí. */
    const double seVe = _rollo.contentOffset.y -
        [[(_capas[LP_JE_RUEDA].presentationLayer ?: _capas[LP_JE_RUEDA]) valueForKeyPath:LPAbajo] doubleValue];
    const BOOL corre = _alFoco && _corre && _pintada && self.window != nil && !self.hidden;
    static lp_je_escena nueva; /* grande para la pila; todo esto va en el hilo principal */
    lp_je_componer(&_datos, &lienzo, _puntos, rodado, &nueva);

    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    for (UIView *caja in _cajas) {
        if (caja != _rollo) {
            caja.frame = self.bounds;
        }
    }
    CGFloat arriba = nueva.rollo_y * _puntos;
    _rollo.hidden = nueva.contenido <= 0;
    _rollo.frame = CGRectMake(0, arriba, self.bounds.size.width, self.bounds.size.height - arriba);
    _rollo.contentSize = CGSizeMake(self.bounds.size.width, nueva.contenido * _puntos);
    if (_alFoco) { /* aquí ya queda en su sitio: lo que corre son las capas */
        _rollo.contentOffset = CGPointMake(0, rodado * _puntos);
    } else if (!_rollo.dragging && !_rollo.decelerating) { /* hay menos filas que antes */
        CGFloat fin = MAX(0, _rollo.contentSize.height - _rollo.bounds.size.height);
        _rollo.contentOffset = CGPointMake(0, MIN(_rollo.contentOffset.y, fin));
    }
    if (_horaFoco == 0) {
        _horaFoco = [_rollo.layer convertTime:CACurrentMediaTime() fromLayer:nil];
    }
    const BOOL rueda = corre && fabs(rodado * _puntos - seVe) > 0.5;
    const lp_je_encima antesDelFoco = lp_je_lo_del_foco(&_escena);
    /* Rodando, lo de la carátula sale al pararse; lo de arriba no rueda, y sale igual. */
    const BOOL pasa = _pasa && self.window != nil && !self.hidden && (!rueda || _datos.foco.que != LP_JE_CARATULA);
    CALayer *sombra = pasa && !rueda ? [self pieza:antesDelFoco.sombra de:&_escena] : nil,
            *nombre = pasa && !rueda ? [self pieza:antesDelFoco.nombre de:&_escena] : nil;
    CALayer *suCaja = sombra.superlayer;
    const double luz = (sombra.presentationLayer ?: sombra).opacity; /* si aún estaba entrando */
    /* El teclado que se va, fuera de sus grupos antes de que se vuelvan a pintar. */
    if (_teclado && nueva.teclado_n == 0 && _pintada && self.window != nil && !self.hidden) {
        CALayer *yendose = [CALayer layer];
        yendose.frame = self.bounds;
        [self.layer addSublayer:yendose];
        [LPTeclas bajar:[LPTeclas capas:_capas piezas:_escena.piezas desde:_escena.teclado_desde n:_escena.teclado_n]
                     en:yendose puntos:_puntos];
    }
    for (int i = 0; i < LP_JE_GRUPOS; i++) {
        if (!_pintada || !lp_je_igual(&_escena, &nueva, (lp_je_grupo)i)) {
            [self ponerGrupo:(lp_je_grupo)i de:&nueva];
        }
    }
    if (nueva.teclado_n > 0 && !_teclado && self.window != nil && !self.hidden) {
        [LPTeclas subir:[LPTeclas capas:_capas piezas:nueva.piezas desde:nueva.teclado_desde n:nueva.teclado_n]
                puntos:_puntos espera:0];
    }
    _teclado = nueva.teclado_n > 0 && self.window != nil && !self.hidden;
    if (rueda) {
        [self correr:rodado * _puntos - seVe barra:LPDonde(&nueva) - LPDonde(&_escena)];
    } else if (_alFoco) {
        [self pararDeCorrer];
    }
    if (pasa) {
        [self pasarFoco:&nueva apagando:sombra != nil && nombre != nil ? @[sombra, nombre] : @[] luz:luz en:suCaja];
    }
    _pasa = NO;
    [CATransaction commit];

    const lp_pieza *antes = _pintada ? LPAnillo(&_escena) : NULL, *ahora = LPAnillo(&nueva);
    _teclas.puntos = _puntos;
    _teclas.escala = [self escala];
    if (ahora == NULL) {
        [_teclas quitar];
    } else if (antes != NULL && !lp_pieza_igual(antes, ahora)) {
        [_teclas apagar:antes];
    }
    _escena = nueva;
    _pintada = YES;
    _alFoco = NO;
    _componiendo = NO;
    [self ponerBotones];
}

/* El del foco en el teclado; NULL si no hay. */
static const lp_pieza *LPAnillo(const lp_je_escena *escena) {
    for (size_t i = 0; i < escena->n; i++) {
        if ((lp_je_grupo)escena->piezas[i].grupo == LP_JE_ANILLO) {
            return &escena->piezas[i];
        }
    }
    return NULL;
}

/* Dónde empieza la barra de desplazamiento; 0 si no hay. */
static double LPDonde(const lp_je_escena *escena) {
    for (size_t i = 0; i < escena->n; i++) {
        if ((lp_je_grupo)escena->piezas[i].grupo == LP_JE_BARRA) {
            return escena->piezas[i].y;
        }
    }
    return 0;
}

/* La lista viene de «falta» más abajo y frena; al parar sale lo del foco. */
- (void)correr:(double)falta barra:(double)barra {
    const CFTimeInterval hora = [_rollo.layer convertTime:CACurrentMediaTime() fromLayer:nil];
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_fila_rueda(ms).fin; });
    const double puntos = _puntos;
    LPAnimar(_capas[LP_JE_RUEDA], LPAbajo, dura, hora, ^id(double ms) { return @(falta * lp_fila_rueda(ms).falta); });
    LPAnimar(_capas[LP_JE_BARRA], LPAbajo, dura, hora, ^id(double ms) { return @(-barra * puntos * lp_fila_rueda(ms).falta); });
    LPAnimar(_capas[LP_JE_FOCO], @"opacity", dura, hora, ^id(double ms) { return @(lp_fila_rueda(ms).foco); });
}

/* La capa de la pieza «n» de esa escena, contando desde 1. */
- (CALayer *)pieza:(size_t)n de:(const lp_je_escena *)escena {
    if (n == 0 || n > escena->n) {
        return nil;
    }
    const lp_es_grupo grupo = escena->piezas[n - 1].grupo;
    NSUInteger puesto = 0;
    for (size_t i = 0; i + 1 < n; i++) {
        puesto += escena->piezas[i].grupo == grupo;
    }
    NSArray<CALayer *> *capas = _capas[grupo].sublayers;
    return puesto < capas.count ? capas[puesto] : nil;
}

/* El foco pasa a otra cosa sin que ruede nada: el anillo viejo ya se ha ido, su sombra y su nombre se apagan, y en la nueva
 * entra una luz por el lado hacia el que va, la sombra con el nombre y, al final, el anillo (juegos.md, 13). */
- (void)pasarFoco:(const lp_je_escena *)escena apagando:(NSArray<CALayer *> *)viejas luz:(double)luz en:(CALayer *)suCaja {
    const CFTimeInterval hora = [_rollo.layer convertTime:CACurrentMediaTime() fromLayer:nil];
    const lp_je_que que = _datos.foco.que;
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_je_pasa(que, ms).fin; });
    NSMutableArray<CALayer *> *sobran = [viejas mutableCopy];
    [CATransaction begin];
    [CATransaction setCompletionBlock:^{
        for (CALayer *capa in sobran) {
            [capa removeFromSuperlayer];
        }
    }];
    for (CALayer *capa in viejas) { /* detrás de las piezas, que se cuentan por orden */
        [suCaja addSublayer:capa];
        capa.opacity = 0;
        LPAnimar(capa, @"opacity", dura, hora, ^id(double ms) { return @(luz * lp_je_pasa(que, ms).vieja); });
    }
    const lp_je_encima nuevo = lp_je_lo_del_foco(escena);
    CALayer *sombra = [self pieza:nuevo.sombra de:escena], *nombre = [self pieza:nuevo.nombre de:escena],
            *anillo = [self pieza:nuevo.anillo de:escena];
    if (anillo != nil) {
        int dx = 0, dy = 0;
        if (_deArriba) {
            dy = 1;
        } else {
            lp_je_hacia(escena, _venia, _datos.foco, &dx, &dy);
        }
        if (dx != 0 || dy != 0) {
            CALayer *caja = [self destello:&escena->piezas[nuevo.anillo - 1] dx:dx dy:dy dura:dura hora:hora];
            [anillo.superlayer addSublayer:caja];
            [sobran addObject:caja];
        }
        for (CALayer *capa in sombra != nil && nombre != nil ? @[sombra, nombre] : @[]) {
            LPAnimar(capa, @"opacity", dura, hora, ^id(double ms) { return @(lp_je_pasa(que, ms).nueva); });
        }
        /* El trazo y, por encima, la luz que lo recorre: ponerGrupo la deja detrás de las piezas. */
        for (CALayer *capa in _luzDelAnillo != nil && escena->anillo == nuevo.anillo ? @[anillo, _luzDelAnillo] : @[anillo]) {
            capa.zPosition = 2;
            LPAnimar(capa, @"opacity", dura, hora, ^id(double ms) { return @(lp_je_pasa(que, ms).anillo); });
        }
        for (int i = 0; i < 2; i++) {
            [self pieza:nuevo.lee[i] de:escena].zPosition = 2; /* la luz entra por debajo de lo que se lee */
        }
    }
    [CATransaction commit];
}

/* La luz que entra, recortada a lo que tiene el foco: llega corrida desde el lado del que viene. */
- (CALayer *)destello:(const lp_pieza *)anillo dx:(int)dx dy:(int)dy dura:(double)dura hora:(CFTimeInterval)hora {
    const lp_je_que que = _datos.foco.que;
    const lp_je_destello piel = lp_je_destello_piel(que);
    const double separa = lp_je_foco_separa(), puntos = _puntos;
    NSMutableArray *tonos = [NSMutableArray array], *donde = [NSMutableArray array];
    for (size_t i = 0; i < piel.n; i++) {
        [tonos addObject:(id)LPColor(piel.color, piel.alfas[i]).CGColor];
        [donde addObject:@(piel.sitios[i])];
    }
    CALayer *caja = [CALayer layer];
    caja.frame = CGRectMake((anillo->x + separa) * puntos, (anillo->y + separa) * puntos, (anillo->ancho - 2 * separa) * puntos,
                            (anillo->alto - 2 * separa) * puntos);
    caja.cornerRadius = (anillo->radio - separa) * puntos;
    caja.masksToBounds = YES;
    caja.zPosition = 1;
    CAGradientLayer *luz = [CAGradientLayer layer];
    luz.frame = caja.bounds;
    luz.cornerRadius = piel.radio > 0 ? piel.radio * puntos : caja.cornerRadius;
    luz.masksToBounds = YES;
    luz.colors = tonos;
    luz.locations = donde;
    luz.startPoint = CGPointMake((1 - dx) / 2.0, (1 - dy) / 2.0);
    luz.endPoint = CGPointMake((1 + dx) / 2.0, (1 + dy) / 2.0);
    luz.opacity = 0;
    LPAnimar(luz, @"opacity", dura, hora, ^id(double ms) { return @(lp_je_pasa(que, ms).destello); });
    if (!UIAccessibilityIsReduceMotionEnabled()) {
        const double sentido = (dx + dy) * puntos;
        LPAnimar(luz, dx != 0 ? @"transform.translation.x" : LPAbajo, dura, hora, ^id(double ms) {
            return @(-sentido * lp_je_pasa(que, ms).corre);
        });
    }
    [caja addSublayer:luz];
    return caja;
}

- (void)pararDeCorrer {
    [_capas[LP_JE_RUEDA] removeAnimationForKey:LPAbajo];
    [_capas[LP_JE_BARRA] removeAnimationForKey:LPAbajo];
    [_capas[LP_JE_FOCO] removeAnimationForKey:@"opacity"];
}

#pragma mark - Las piezas

- (void)ponerGrupo:(lp_je_grupo)grupo de:(const lp_je_escena *)escena {
    CALayer *todo = _capas[grupo];
    const lp_pieza *anillo = NULL;
    todo.sublayers = nil;
    for (size_t i = 0; i < escena->n; i++) {
        const lp_pieza *pieza = &escena->piezas[i];
        if ((lp_je_grupo)pieza->grupo != grupo) {
            continue;
        }
        CALayer *capa = [LPPiezas capa:pieza puntos:_puntos escala:[self escala]];
        UIImage *imagen = nil;
        if (pieza->que == LP_PZ_PASTILLA && pieza->imagen != 0) { /* el hueco de una carátula */
            if (_huecos == nil) {
                _huecos = [NSMutableSet set];
                _llegadas = [NSMutableDictionary dictionary];
            }
            [_huecos addObject:@(pieza->imagen)];
            if (_alHueco != nil) {
                _alHueco(pieza->imagen);
            }
        }
        if (pieza->que == LP_PZ_CARATULA && _caratula != nil) {
            imagen = _caratula(pieza->imagen);
        } else if (pieza->que == LP_PZ_ARTE) {
            imagen = [UIImage imageNamed:[NSString stringWithFormat:@"lp_tarjeta_%u", pieza->imagen]]; /* puede no estar */
        }
        if (imagen != nil && pieza->que == LP_PZ_CARATULA && [self llegando:pieza->imagen]) {
            capa = [self llega:imagen pieza:pieza];
        } else if (imagen != nil) {
            capa.contents = (__bridge id)imagen.CGImage;
            capa.contentsGravity = kCAGravityResizeAspectFill;
            capa.masksToBounds = YES;
        }
        [todo addSublayer:capa];
        if (pieza->que == LP_PZ_SOMBRA) {
            [self luzEn:capa anillo:NULL];
        } else if (i + 1 == escena->anillo) {
            anillo = pieza;
        }
    }
    if (anillo != NULL) { /* la última: detrás no va ninguna pieza que contar */
        [self luzEn:todo anillo:anillo];
    }
}

/* Si su carátula acaba de llegar y aún se está encendiendo. Se apunta la hora la primera vez: repintar no la reinicia. */
- (BOOL)llegando:(uint32_t)numero {
    NSNumber *juego = @(numero);
    if ([_huecos containsObject:juego]) {
        [_huecos removeObject:juego];
        _llegadas[juego] = @(CACurrentMediaTime());
    }
    NSNumber *hora = _llegadas[juego];
    return hora != nil && (CACurrentMediaTime() - hora.doubleValue) * 1000 < lp_caratula_llega_dura();
}

/* El hueco gris debajo y la carátula encima, encendiéndose como en la fuente. */
- (CALayer *)llega:(UIImage *)imagen pieza:(const lp_pieza *)pieza {
    lp_pieza hueco = *pieza;
    hueco.que = LP_PZ_PASTILLA;
    CALayer *capa = [LPPiezas capa:&hueco puntos:_puntos escala:[self escala]];
    CALayer *encima = [CALayer layer];
    encima.frame = capa.bounds;
    encima.contents = (__bridge id)imagen.CGImage;
    encima.contentsGravity = kCAGravityResizeAspectFill;
    encima.cornerRadius = pieza->radio * _puntos;
    encima.masksToBounds = YES;
    [capa addSublayer:encima];
    const CFTimeInterval hora = [_rollo.layer convertTime:_llegadas[@(pieza->imagen)].doubleValue fromLayer:nil];
    LPAnimar(encima, @"opacity", lp_caratula_llega_dura(), hora, ^id(double ms) { return @(lp_caratula_llega(ms)); });
    return capa;
}

/* Las dos luces de lo que tiene el foco: la que recorre su anillo y la que cruza la carátula por dentro. Siguen aunque se
 * vuelva a pintar, y con «Reducir movimiento» no corren. */
- (void)luzEn:(CALayer *)caja anillo:(const lp_pieza *)anillo {
    double sitios[LP_JE_LUCES], alfas[LP_JE_LUCES];
    uint32_t colores[LP_JE_LUCES];
    const size_t n = lp_je_luz(anillo != NULL, sitios, colores, alfas);
    NSMutableArray *tonos = [NSMutableArray array], *donde = [NSMutableArray array], *van = [NSMutableArray array],
                   *vienen = [NSMutableArray array];
    for (size_t i = 0; i < n; i++) {
        [tonos addObject:(id)LPColor(colores[i], alfas[i]).CGColor];
        [donde addObject:@(sitios[i])];
    }
    CAGradientLayer *luz = [CAGradientLayer layer];
    if (anillo != NULL) {
        luz.frame = CGRectMake(anillo->x * _puntos, anillo->y * _puntos, anillo->ancho * _puntos, anillo->alto * _puntos);
        CALayer *hueco = [CALayer layer]; /* solo el trazo */
        hueco.frame = luz.bounds;
        hueco.cornerRadius = anillo->radio * _puntos;
        hueco.borderWidth = anillo->grosor * _puntos;
        hueco.borderColor = UIColor.blackColor.CGColor;
        luz.mask = hueco;
    } else {
        luz.frame = caja.bounds;
        caja.masksToBounds = YES;
    }
    luz.colors = tonos;
    luz.locations = donde;
    const double dura = anillo != NULL ? lp_luz_anillo_dura() : lp_luz_caratula_dura();
    const double espera = anillo != NULL ? 0 : lp_luz_caratula_espera();
    const int pasos = (int)ceil(dura / LPCadaLuz);
    for (int i = 0; i <= pasos; i++) {
        const double ms = dura * i / pasos;
        const lp_recta r = anillo != NULL ? lp_luz_anillo(ms) : lp_luz_caratula(ms);
        [van addObject:[NSValue valueWithCGPoint:CGPointMake(r.x0, r.y0)]];
        [vienen addObject:[NSValue valueWithCGPoint:CGPointMake(r.x1, r.y1)]];
    }
    luz.startPoint = [van[0] CGPointValue];
    luz.endPoint = [vienen[0] CGPointValue];
    if (!UIAccessibilityIsReduceMotionEnabled()) {
        [luz addAnimation:[self vuelta:van dura:dura espera:espera campo:@"startPoint"] forKey:@"startPoint"];
        [luz addAnimation:[self vuelta:vienen dura:dura espera:espera campo:@"endPoint"] forKey:@"endPoint"];
    }
    [caja addSublayer:luz];
    if (anillo != NULL) {
        _luzDelAnillo = luz;
    }
}

- (CAAnimation *)vuelta:(NSArray *)valores dura:(double)dura espera:(double)espera campo:(NSString *)campo {
    CAKeyframeAnimation *vuelta = [CAKeyframeAnimation animationWithKeyPath:campo];
    vuelta.values = valores;
    vuelta.duration = dura / 1000;
    vuelta.beginTime = _horaFoco + espera / 1000;
    vuelta.repeatCount = HUGE_VALF;
    vuelta.removedOnCompletion = NO; /* al volver de otra app, sigue */
    return vuelta;
}

- (CGFloat)escala {
    CGFloat escala = self.traitCollection.displayScale;
    return escala > 0 ? escala : 1;
}

#pragma mark - Lo que se toca

/* Botones transparentes encima de lo pintado, como en LPEscenaVista. «tag»: su puesto en la escena. */
- (void)ponerBotones {
    NSUInteger puestos[LP_JE_GRUPOS] = { 0 };
    for (size_t i = 0; i < _escena.toques_n; i++) {
        const lp_je_toque *toque = &_escena.toques[i];
        NSMutableArray<UIButton *> *suyos = _botones[toque->grupo];
        if (puestos[toque->grupo] == suyos.count) {
            UIButton *nuevo = [UIButton buttonWithType:UIButtonTypeCustom];
            [nuevo addTarget:self action:@selector(tocado:) forControlEvents:UIControlEventTouchUpInside];
            [_teclas vigilar:nuevo];
            [_cajas[toque->grupo] addSubview:nuevo];
            [suyos addObject:nuevo];
        }
        UIButton *boton = suyos[puestos[toque->grupo]++];
        boton.tag = (NSInteger)i;
        boton.frame = CGRectMake(toque->x * _puntos, toque->y * _puntos, toque->ancho * _puntos, toque->alto * _puntos);
        boton.accessibilityLabel = @(toque->nombre);
    }
    for (int i = 0; i < LP_JE_GRUPOS; i++) {
        while (_botones[i].count > puestos[i]) {
            [_botones[i].lastObject removeFromSuperview];
            [_botones[i] removeLastObject];
        }
    }
    _cajas[LP_JE_ENCIMA].accessibilityViewIsModal = _datos.ventana.n > 0;
}

- (void)tocado:(UIButton *)boton {
    NSUInteger i = (NSUInteger)boton.tag;
    if (i < _escena.toques_n && CACurrentMediaTime() >= _seToca && _alTocar != nil && !(_escena.toques[i].sitio.que == LP_JE_TECLA && _teclas.yaHecha)) {
        _alTocar(_escena.toques[i].sitio);
    }
}

/* Solo encima de una carátula: las teclas tienen el suyo (LPTeclas). */
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)gesto shouldReceiveTouch:(UITouch *)toque {
    const NSUInteger i = [toque.view isKindOfClass:[UIButton class]] ? (NSUInteger)toque.view.tag : _escena.toques_n;
    return i < _escena.toques_n && _escena.toques[i].sitio.que == LP_JE_CARATULA;
}

- (void)caratulaMantenida:(UILongPressGestureRecognizer *)gesto {
    if (gesto.state != UIGestureRecognizerStateBegan) {
        return;
    }
    UIView *tocada = [self hitTest:[gesto locationInView:self] withEvent:nil];
    if ([tocada isKindOfClass:[UIButton class]]) {
        [self mantenida:(size_t)tocada.tag];
    }
}

- (BOOL)recuadro:(lp_pieza *)pieza de:(size_t)i {
    if (i >= _escena.toques_n || _escena.toques[i].sitio.que != LP_JE_TECLA) {
        return NO;
    }
    const lp_je_toque *q = &_escena.toques[i];
    const lp_te_toque toque = { .x = q->x, .y = q->y, .ancho = q->ancho, .alto = q->alto };
    *pieza = lp_te_anillo(&toque);
    return YES;
}

- (BOOL)mantenida:(size_t)i {
    return i < _escena.toques_n && _alMantener != nil && _alMantener(_escena.toques[i].sitio);
}

/* Lo que no es un botón ni rueda pasa a la escena de debajo: ahí están las pestañas. Con una ventana puesta, nada. */
- (UIView *)hitTest:(CGPoint)punto withEvent:(UIEvent *)evento {
    UIView *tocada = [super hitTest:punto withEvent:evento];
    BOOL nada = tocada == self || (tocada != _rollo && [_cajas containsObject:tocada]);
    if (_datos.ventana.n > 0 && tocada != nil) {
        return [tocada isKindOfClass:[UIButton class]] ? tocada : self;
    }
    return nada ? nil : tocada;
}

#pragma mark - Para la autoprueba

- (NSUInteger)descolocadas {
    NSUInteger mal = 0;
    NSUInteger vistas[LP_JE_GRUPOS] = { 0 };
    for (size_t i = 0; i < _escena.n; i++) {
        const lp_pieza *pieza = &_escena.piezas[i];
        NSArray<CALayer *> *capas = _capas[pieza->grupo].sublayers;
        CALayer *capa = vistas[pieza->grupo] < capas.count ? capas[vistas[pieza->grupo]] : nil;
        vistas[pieza->grupo]++;
        mal += ![LPPiezas capa:capa enSuSitio:pieza puntos:_puntos];
    }
    return mal;
}

- (NSArray<NSString *> *)toques {
    NSMutableArray<NSString *> *nombres = [NSMutableArray array];
    for (size_t i = 0; i < _escena.toques_n; i++) {
        for (UIButton *boton in _botones[_escena.toques[i].grupo]) {
            if (boton.tag == (NSInteger)i) {
                [nombres addObject:boton.accessibilityLabel ?: @""];
            }
        }
    }
    return nombres;
}

@end
