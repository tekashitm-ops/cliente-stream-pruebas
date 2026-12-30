#import "LPAjustesVista.h"
#import "LPAjustesHoja.h"
#import "LPFondoPagina.h"
#import "LPPiezas.h"
#import "LPTexto.h"
#import "lp_movimiento.h"

#import <QuartzCore/QuartzCore.h>

static const double LPCadaFotograma = 1000.0 / 60;
static const CGFloat LPPasoTexto = 126;   /* [APROX] lo que baja el texto cada vez: una fila, tres líneas */
static NSString * const LPAbajo = @"transform.translation.y";

/* El primer fotograma en que ya no se mueve nada. */
static double LPDura(BOOL (^fin)(double ms)) {
    double ms = 0;
    while (ms < 2000 && !fin(ms)) {
        ms += LPCadaFotograma;
    }
    return ms;
}

/* De «desde» a «hasta», en milisegundos del movimiento, un valor por fotograma. Al acabar se quita sola y queda lo que
 * diga la capa: hay que dejarla antes en el valor final. */
static void LPMover(CALayer *capa, NSString *campo, double desde, double hasta, CFTimeInterval hora, id (^valor)(double ms)) {
    [capa removeAnimationForKey:campo];
    if (hasta <= desde) {
        return;
    }
    const NSUInteger n = (NSUInteger)ceil((hasta - desde) / LPCadaFotograma);
    NSMutableArray *valores = [NSMutableArray arrayWithCapacity:n + 1];
    NSMutableArray<NSNumber *> *cuando = [NSMutableArray arrayWithCapacity:n + 1];
    for (NSUInteger i = 0; i <= n; i++) {
        const double ms = MIN(desde + i * LPCadaFotograma, hasta);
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

/* Botones transparentes: solo cuenta donde hay uno, y nunca por encima de «arriba». */
@interface LPAjustesToques : UIView
@property (nonatomic) CGFloat arriba;
@end

@implementation LPAjustesToques

- (BOOL)pointInside:(CGPoint)punto withEvent:(UIEvent *)evento {
    if (punto.y - self.bounds.origin.y < _arriba) {
        return NO;
    }
    for (UIView *boton in self.subviews) {
        if (CGRectContainsPoint(boton.frame, punto)) {
            return YES;
        }
    }
    return NO;
}

@end

@interface LPAjustesVista () <UITextViewDelegate, UIGestureRecognizerDelegate>
@end

@implementation LPAjustesVista {
    lp_aj_vista _datos;
    lp_ae_escena _escena;
    lp_lienzo _lienzo;
    BOOL _hayDatos, _pintada;
    CGSize _medida;
    UIEdgeInsets _seguro;
    CFTimeInterval _seToca; /* hasta esta hora no se ve lo que hay que tocar */

    CALayer *_fondo;
    LPAjustesHoja *_hoja, *_vieja;
    UIView *_dialogo;
    CALayer *_velo, *_franja, *_suyas, *_suyoFoco;
    CAGradientLayer *_tira;
    LPAjustesToques *_moviles, *_fijos;
    double _subeAntes;      /* al empezar a arrastrar la lista */
    BOOL _arrastraBrillo;
}

- (instancetype)initWithFrame:(CGRect)marco {
    self = [super initWithFrame:marco];
    self.backgroundColor = UIColor.blackColor;
    self.clipsToBounds = YES;
    _fondo = [CALayer layer];
    [self.layer addSublayer:_fondo];
    _dialogo = [[UIView alloc] init];
    _dialogo.userInteractionEnabled = NO;
    _dialogo.hidden = YES;
    _velo = [CALayer layer];
    _franja = [CALayer layer];
    _tira = [CAGradientLayer layer];
    _suyas = [CALayer layer];
    _suyoFoco = [CALayer layer];
    _velo.backgroundColor = UIColor.blackColor.CGColor;
    _tira.startPoint = CGPointMake(0, 0.5);
    _tira.endPoint = CGPointMake(1, 0.5);
    [_dialogo.layer addSublayer:_velo];
    [_dialogo.layer addSublayer:_franja];
    for (CALayer *capa in @[_tira, _suyas, _suyoFoco]) {
        [_franja addSublayer:capa];
    }
    _moviles = [[LPAjustesToques alloc] init];
    _fijos = [[LPAjustesToques alloc] init];
    for (UIView *vista in @[_dialogo, _moviles, _fijos]) {
        [self addSubview:vista];
    }
    UIPanGestureRecognizer *arrastre = [[UIPanGestureRecognizer alloc] initWithTarget:self action:@selector(arrastrar:)];
    arrastre.maximumNumberOfTouches = 1;
    arrastre.delegate = self;
    [self addGestureRecognizer:arrastre];
    return self;
}

#pragma mark - Lo que se le pide

- (void)poner:(const lp_aj_vista *)vista vieja:(const lp_aj_vista *)vieja {
    const lp_aj_vista antes = _datos;
    const BOOL habia = _hayDatos && _pintada;
    _datos = *vista;
    _hayDatos = YES;
    if (!habia) {
        _hoja = nil;
        [self setNeedsLayout];
        return;
    }
    const BOOL habiaDialogo = _escena.dialogo;
    const size_t botonAntes = antes.foco_boton;
    /* Lo elegido ya está hecho; solo la página espera a que se vea la marca. */
    const BOOL marca = vieja != NULL && lp_aj_marca_cambia(&antes, vieja);
    if (vieja != NULL) {
        [self despedir:vieja marca:marca];
    }
    const double subeAntes = [self subeAhora];
    [self repintar];
    if (vieja != NULL) {
        [self animarPaginaTras:marca ? lp_marca_espera() : 0];
    } else {
        const BOOL otroFoco = vista->foco != LP_AJ_NINGUNA && antes.foco != LP_AJ_NINGUNA && vista->foco != antes.foco;
        if (otroFoco) {
            [self animarFoco:vista->foco > antes.foco];
        }
        if (otroFoco || fabs(_hoja.sube - subeAntes) > 0.01) {
            [self animarSubida:subeAntes];
        }
    }
    if (habiaDialogo != (BOOL)_escena.dialogo) {
        [self animarDialogo:_escena.dialogo];
    } else if (habiaDialogo && vista->foco_boton != botonAntes) {
        const CFTimeInterval hora = [self hora];
        LPMover(_suyoFoco, @"opacity", 0, LPDura(^BOOL(double ms) { return lp_foco_cambia(ms).fin; }), hora, ^id(double ms) {
            return @(lp_foco_cambia(ms).anillo);
        });
    }
}

- (void)bajar:(NSInteger)pasos {
    [_hoja.licencias moverPuntos:pasos * LPPasoTexto * _lienzo.escala];
}

- (void)bajarPagina:(NSInteger)cuantas {
    [_hoja.licencias moverPagina:cuantas];
}

#pragma mark - Cuándo se pinta

- (void)safeAreaInsetsDidChange {
    [super safeAreaInsetsDidChange];
    [self setNeedsLayout];
}

- (void)layoutSubviews {
    [super layoutSubviews];
    if (!_hayDatos || self.window == nil) {
        return;
    }
    if (!_pintada || !CGSizeEqualToSize(_medida, self.bounds.size) ||
        !UIEdgeInsetsEqualToEdgeInsets(_seguro, self.safeAreaInsets)) {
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

- (void)repintar {
    const lp_margenes margenes = { self.safeAreaInsets.left, self.safeAreaInsets.top, self.safeAreaInsets.right,
                                   self.safeAreaInsets.bottom };
    lp_lienzo lienzo;
    if (!lp_es_lienzo(self.bounds.size.width, self.bounds.size.height, margenes, &lienzo)) {
        return;
    }
    const BOOL otroSitio = !_pintada || !CGSizeEqualToSize(_medida, self.bounds.size) ||
        !UIEdgeInsetsEqualToEdgeInsets(_seguro, self.safeAreaInsets);
    _lienzo = lienzo;
    _medida = self.bounds.size;
    _seguro = self.safeAreaInsets;
    static lp_ae_escena nueva; /* grande para la pila; todo esto va en el hilo principal */
    lp_ae_componer(&_datos, &_lienzo, _lienzo.escala, LPMedir, NULL, &nueva);

    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    if (otroSitio) {
        [self ponerFondo];
        for (UIView *vista in @[_dialogo, _moviles, _fijos]) {
            vista.frame = self.bounds;
        }
        _moviles.arriba = nueva.banda * _lienzo.escala;
    }
    const BOOL otraHoja = _hoja == nil;
    if (otraHoja) {
        _hoja = [[LPAjustesHoja alloc] initConPagina:_datos.pagina];
        [self insertSubview:_hoja belowSubview:_dialogo];
    }
    [_hoja poner:&nueva lienzo:&_lienzo medida:_medida escala:[self escala]];
    _hoja.licencias.delegate = self; /* después de poner el texto, que también lo desplaza */
    const BOOL otroFoco = otraHoja || otroSitio || nueva.hay_foco != _escena.hay_foco
        || (nueva.hay_foco && !lp_pieza_igual(&nueva.foco, &_escena.foco));
    if (otroFoco) {
        [_hoja ponerFoco:nueva.hay_foco ? &nueva.foco : NULL];
    }
    /* Con otro foco la lista se coloca; si solo ha cambiado un valor, se queda como la dejó el dedo. */
    [_hoja.lista removeAnimationForKey:LPAbajo];
    [self subir:_datos.pagina == LP_AJ_LICENCIAS ? _hoja.sube : otroFoco && nueva.hay_foco ? nueva.sube : _hoja.sube];
    if (nueva.dialogo) {
        [self ponerDialogo:&nueva];
    }
    _escena = nueva;
    _pintada = YES;
    [CATransaction commit];
    [self ponerBotones];
}

- (void)ponerFondo {
    _fondo.frame = self.bounds;
    LPFondoPagina(_fondo, &_lienzo);
}

- (void)ponerDialogo:(const lp_ae_escena *)escena {
    const CGFloat puntos = _lienzo.escala, y = escena->franja * puntos;
    _velo.frame = self.bounds;
    _velo.opacity = (float)escena->velo;
    _franja.bounds = self.bounds;
    _franja.position = CGPointMake(_medida.width / 2, _medida.height / 2);
    [_franja setValue:@0 forKeyPath:LPAbajo];
    _tira.frame = CGRectMake(0, y, _medida.width, _medida.height - y);
    _tira.colors = @[(id)LPColor(escena->franja_colores[0], 1).CGColor, (id)LPColor(escena->franja_colores[1], 1).CGColor,
                     (id)LPColor(escena->franja_colores[2], 1).CGColor];
    _suyas.sublayers = nil;
    for (size_t i = 0; i < escena->suyas_n; i++) {
        [_suyas addSublayer:[LPPiezas capa:&escena->suyas[i] puntos:puntos escala:[self escala]]];
    }
    _suyoFoco.sublayers = @[[LPPiezas capa:&escena->suyo_foco puntos:puntos escala:[self escala]]];
    _dialogo.hidden = NO;
}

/* La página de ahora pasa a ser la que se va: con lo ya elegido y sin anillo, y donde estaba. Con «marca», antes se ve
 * cómo cambia. */
- (void)despedir:(const lp_aj_vista *)vieja marca:(BOOL)marca {
    static lp_ae_escena escena;
    lp_ae_componer(vieja, &_lienzo, _lienzo.escala, LPMedir, NULL, &escena);
    [_vieja removeFromSuperview];
    _vieja = _hoja;
    _vieja.licencias.delegate = nil;
    _hoja = nil;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    const double sube = _vieja.sube;
    [_vieja poner:&escena lienzo:&_lienzo medida:_medida escala:[self escala]];
    if (marca) {
        [_vieja animarMarcaDesde:&_escena hora:[self hora]];
    } else {
        [_vieja ponerFoco:NULL];
    }
    [_vieja subir:sube];
    [CATransaction commit];
}

#pragma mark - La lista, subida

- (double)subeAhora {
    CALayer *lista = _hoja.lista;
    CALayer *ahora = [lista animationForKey:LPAbajo] != nil ? lista.presentationLayer : nil;
    return ahora != nil ? -[[ahora valueForKeyPath:LPAbajo] doubleValue] / _lienzo.escala : _hoja.sube;
}

- (void)subir:(double)sube {
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [_hoja subir:sube];
    [CATransaction commit];
    _moviles.bounds = CGRectMake(0, _hoja.sube * _lienzo.escala, _medida.width, _medida.height);
    /* El círculo se mueve con la cabecera, y su toque con él. */
    if (!_escena.dialogo) {
        _fijos.bounds = CGRectMake(0, -[_hoja circuloCon:_hoja.sube], _medida.width, _medida.height);
    }
}

/* Con el dedo. [APROX] sin inercia, como en el menú rápido: la fuente no se toca con el dedo en ningún vídeo. */
- (void)arrastrar:(UIPanGestureRecognizer *)gesto {
    if (!_pintada) {
        return;
    }
    if (_arrastraBrillo) {
        [self brilloEn:[gesto locationInView:self]];
        return;
    }
    if (gesto.state == UIGestureRecognizerStateBegan) {
        _subeAntes = [self subeAhora];
        [self quitarMovimientosDeLaLista];
        LPDejar(_hoja.rollo, @"opacity", 1);
    }
    [self subir:_subeAntes - [gesto translationInView:self].y / _lienzo.escala];
    if (gesto.state == UIGestureRecognizerStateEnded || gesto.state == UIGestureRecognizerStateCancelled) {
        [self irseRollo];
    }
}

- (BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer *)gesto {
    if (![gesto isKindOfClass:[UIPanGestureRecognizer class]] || gesto.view != self) {
        return [super gestureRecognizerShouldBegin:gesto];
    }
    if (!_pintada || _escena.dialogo || [self hora] < _seToca) {
        return NO;
    }
    const CGPoint movido = [(UIPanGestureRecognizer *)gesto translationInView:self];
    const CGPoint donde = [gesto locationInView:self];
    _arrastraBrillo = [self barraEn:donde] && fabs(movido.x) > fabs(movido.y);
    return _arrastraBrillo || (_hoja.licencias == nil && _escena.tope > 0 && fabs(movido.y) > fabs(movido.x));
}

- (BOOL)barraEn:(CGPoint)punto {
    for (size_t i = 0; i < _escena.toques_n && _escena.brillo.ancho > 0; i++) {
        const lp_ae_toque *toque = &_escena.toques[i];
        if (toque->indice < _datos.n && _datos.filas[toque->indice].tipo == LP_AJ_BARRA) {
            return CGRectContainsPoint([self marco:&toque->caja],
                                       CGPointMake(punto.x, punto.y + _hoja.sube * _lienzo.escala));
        }
    }
    return NO;
}

- (void)brilloEn:(CGPoint)punto {
    if (_alBrillo != nil) {
        _alBrillo(lp_ae_brillo_en(&_escena, punto.x / _lienzo.escala));
    }
}

- (void)scrollViewDidScroll:(UIScrollView *)rollo {
    if (rollo != _hoja.licencias || !_pintada) {
        return;
    }
    LPDejar(_hoja.rollo, @"opacity", 1);
    [_hoja.rollo removeAnimationForKey:@"opacity"];
    [self subir:rollo.contentOffset.y / _lienzo.escala];
}

- (void)scrollViewDidEndDragging:(UIScrollView *)rollo willDecelerate:(BOOL)sigue {
    if (!sigue) {
        [self irseRollo];
    }
}

- (void)scrollViewDidEndDecelerating:(UIScrollView *)rollo {
    [self irseRollo];
}

- (void)scrollViewDidEndScrollingAnimation:(UIScrollView *)rollo {
    [self irseRollo];
}

#pragma mark - Lo que se toca

- (CGRect)marco:(const lp_ae_caja *)caja {
    const CGFloat puntos = _lienzo.escala;
    return CGRectMake(caja->x * puntos, caja->y * puntos, caja->ancho * puntos, caja->alto * puntos);
}

/* Botones transparentes encima de lo pintado: dan el toque, y a VoiceOver el nombre. */
- (void)ponerBotones {
    NSUInteger puestos[2] = { 0, 0 };
    UIView *cajas[2] = { _moviles, _fijos };
    for (size_t i = 0; i < _escena.toques_n; i++) {
        const lp_ae_toque *toque = &_escena.toques[i];
        UIView *caja = cajas[toque->fijo];
        const NSUInteger cual = puestos[toque->fijo]++;
        UIButton *boton;
        if (cual < caja.subviews.count) {
            boton = (UIButton *)caja.subviews[cual];
        } else {
            boton = [UIButton buttonWithType:UIButtonTypeCustom];
            [boton addTarget:self action:@selector(tocado:evento:) forControlEvents:UIControlEventTouchUpInside];
            [caja addSubview:boton];
        }
        boton.tag = (NSInteger)i;
        boton.frame = [self marco:&toque->caja];
        [self nombrar:boton toque:toque];
    }
    [self nombrarLoQueNoSeToca];
    for (int k = 0; k < 2; k++) {
        while (cajas[k].subviews.count > puestos[k]) {
            [cajas[k].subviews.lastObject removeFromSuperview];
        }
    }
    _fijos.bounds = CGRectMake(0, _escena.dialogo ? 0 : -[_hoja circuloCon:_hoja.sube], _medida.width, _medida.height);
}

/* Las tablas y los textos sueltos: sin botón, VoiceOver los lee de una vez. */
- (void)nombrarLoQueNoSeToca {
    NSMutableArray<NSString *> *leido = [NSMutableArray array];
    if (_datos.mensaje != NULL) {
        [leido addObject:@(_datos.mensaje)];
    }
    for (size_t i = 0; i < _datos.n && _datos.filas[i].tipo == LP_AJ_DATO; i++) {
        [leido addObject:[NSString stringWithFormat:@"%@: %@", @(_datos.filas[i].nombre), @(_datos.filas[i].valor)]];
    }
    if (_datos.pagina == LP_AJ_LICENCIAS) {
        return; /* su texto ya se lee solo */
    }
    _hoja.isAccessibilityElement = leido.count > 0;
    _hoja.accessibilityTraits = UIAccessibilityTraitStaticText;
    _hoja.accessibilityLabel = [leido componentsJoinedByString:@". "];
}

- (void)nombrar:(UIButton *)boton toque:(const lp_ae_toque *)toque {
    boton.accessibilityTraits = UIAccessibilityTraitButton;
    boton.accessibilityValue = nil;
    if (_escena.dialogo) {
        boton.accessibilityLabel = @(toque->indice == 0 ? _datos.pregunta_si : _datos.pregunta_no);
        boton.accessibilityHint = @(_datos.pregunta_texto);
        return;
    }
    boton.accessibilityHint = nil;
    if (toque->indice == LP_AE_VOLVER) {
        boton.accessibilityLabel = @(lp_texto(LP_T_VOLVER));
        return;
    }
    const lp_aj_fila *fila = &_datos.filas[toque->indice];
    boton.accessibilityLabel = @(fila->nombre);
    if (fila->tipo == LP_AJ_BARRA) {
        boton.accessibilityValue = [NSString stringWithFormat:@"%ld %%", lround(fila->lleno * 100)];
    } else if (fila->tipo == LP_AJ_VALOR && fila->valor[0] != '\0') {
        boton.accessibilityValue = @(fila->valor);
        boton.accessibilityHint = _datos.nota != NULL ? @(_datos.nota) : nil;
    }
    if (fila->puesto) {
        boton.accessibilityTraits |= UIAccessibilityTraitSelected;
    }
}

- (void)tocado:(UIButton *)boton evento:(UIEvent *)evento {
    const size_t i = (size_t)boton.tag;
    if (i >= _escena.toques_n || [self hora] < _seToca) {
        return;
    }
    const size_t cual = _escena.toques[i].indice;
    if (!_escena.dialogo && cual == LP_AE_VOLVER) {
        if (_alVolver != nil) {
            _alVolver();
        }
        return;
    }
    const BOOL barra = !_escena.dialogo && _datos.filas[cual].tipo == LP_AJ_BARRA;
    if (_alTocar != nil) {
        _alTocar(cual);
    }
    UITouch *dedo = evento.allTouches.anyObject; /* VoiceOver lo pulsa sin dedo */
    if (barra && dedo != nil) {
        [self brilloEn:[dedo locationInView:self]];
    }
}

#pragma mark - Lo que se mueve

/* La hora de estas capas, que con el reloj del laboratorio parado no corre. */
- (CFTimeInterval)hora {
    return [self.layer convertTime:CACurrentMediaTime() fromLayer:nil];
}

/* La que se va se encoge y se apaga; luego crece la nueva. El fondo no se mueve. */
- (void)animarPaginaTras:(double)espera {
    static NSString * const tamano = @"transform.scale";
    const CFTimeInterval hora = [self hora] + espera / 1000;
    const double dura = LPDura(^BOOL(double ms) {
        return lp_pagina_cambia(ms).fin;
    });
    _seToca = hora + lp_pagina_se_ve() / 1000;
    LPAjustesHoja *vieja = _vieja;
    const double luz = (vieja.layer.presentationLayer ?: vieja.layer).opacity; /* a medias, si se pulsa deprisa */
    vieja.userInteractionEnabled = NO;
    [CATransaction begin];
    __weak LPAjustesVista *yo = self;
    [CATransaction setCompletionBlock:^{
        [vieja removeFromSuperview];
        LPAjustesVista *vista = yo;
        if (vista != nil && vista->_vieja == vieja) {
            vista->_vieja = nil;
        }
    }];
    LPDejar(vieja.layer, @"opacity", 0);
    LPMover(vieja.layer, @"opacity", 0, dura, hora, ^id(double ms) {
        return @(luz * lp_pagina_cambia(ms).viejo);
    });
    LPMover(vieja.layer, tamano, 0, dura, hora, ^id(double ms) {
        return @(lp_pagina_cambia(ms).viejo_escala);
    });
    LPMover(_hoja.layer, @"opacity", 0, dura, hora, ^id(double ms) {
        return @(lp_pagina_cambia(ms).nuevo);
    });
    LPMover(_hoja.layer, tamano, 0, dura, hora, ^id(double ms) {
        return @(lp_pagina_cambia(ms).nuevo_escala);
    });
    [CATransaction commit];
}

/* El anillo viejo ya se ha ido, de golpe. */
- (void)animarFoco:(BOOL)haciaAbajo {
    const CFTimeInterval hora = [self hora];
    const CGFloat puntos = haciaAbajo ? -_lienzo.escala : _lienzo.escala; /* llega desde donde venía el foco */
    const double dura = LPDura(^BOOL(double ms) {
        return lp_foco_cambia(ms).fin;
    });
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    _hoja.destello.startPoint = CGPointMake(0.5, haciaAbajo ? 0 : 1);
    _hoja.destello.endPoint = CGPointMake(0.5, haciaAbajo ? 1 : 0);
    [CATransaction commit];
    LPMover(_hoja.destello, @"opacity", 0, dura, hora, ^id(double ms) {
        return @(lp_foco_cambia(ms).destello);
    });
    LPMover(_hoja.destello, LPAbajo, 0, dura, hora, ^id(double ms) {
        return @(lp_foco_cambia(ms).corre * puntos);
    });
    LPMover(_hoja.anillo, @"opacity", 0, dura, hora, ^id(double ms) {
        return @(lp_foco_cambia(ms).anillo);
    });
}

- (void)quitarMovimientosDeLaLista {
    [_hoja.lista removeAnimationForKey:LPAbajo];
    [_hoja.circulo removeAnimationForKey:LPAbajo];
    [_hoja.titulo removeAnimationForKey:@"transform"];
    [_hoja.banda removeAnimationForKey:@"opacity"];
    [_hoja.rollo removeAnimationForKey:@"opacity"];
}

/* La lista sube o baja a la vez que cambia el foco, y la cabecera encoge con ella. */
- (void)animarSubida:(double)subeAntes {
    const CFTimeInterval hora = [self hora];
    const double sube = _hoja.sube;
    [self quitarMovimientosDeLaLista];
    if (fabs(sube - subeAntes) < 0.01) {
        LPDejar(_hoja.rollo, @"opacity", 0);
        return;
    }
    const CGFloat puntos = _lienzo.escala;
    LPAjustesHoja *hoja = _hoja;
    const double tarda = LPDura(^BOOL(double ms) {
        return fabs(lp_lista_en(subeAntes, sube, ms) - sube) < 0.01;
    });
    LPMover(hoja.lista, LPAbajo, 0, tarda, hora, ^id(double ms) {
        return @(-lp_lista_en(subeAntes, sube, ms) * puntos);
    });
    LPMover(hoja.circulo, LPAbajo, 0, tarda, hora, ^id(double ms) {
        return @([hoja circuloCon:lp_lista_en(subeAntes, sube, ms)]);
    });
    LPMover(hoja.titulo, @"transform", 0, tarda, hora, ^id(double ms) {
        return [NSValue valueWithCATransform3D:[hoja tituloCon:lp_lista_en(subeAntes, sube, ms)]];
    });
    LPMover(hoja.banda, @"opacity", 0, tarda, hora, ^id(double ms) {
        return @([hoja bandaCon:lp_lista_en(subeAntes, sube, ms)]);
    });
    LPDejar(hoja.rollo, @"opacity", 0);
    LPMover(hoja.rollo, @"opacity", 0, lp_barra_dura(), hora + tarda / 1000, ^id(double ms) {
        return @(lp_barra_luz(ms));
    });
}

/* Ya se veía: solo le queda quedarse un rato e irse. */
- (void)irseRollo {
    LPDejar(_hoja.rollo, @"opacity", 0);
    LPMover(_hoja.rollo, @"opacity", lp_barra_sale(), lp_barra_dura(), [self hora], ^id(double ms) {
        return @(lp_barra_luz(ms));
    });
}

/* Al entrar, primero se oscurece lo de detrás y luego sube la franja con todo; al irse, al revés. */
- (void)animarDialogo:(BOOL)entra {
    lp_dialogo_mov (*const en)(double) = entra ? lp_dialogo_entra : lp_dialogo_sale;
    const CFTimeInterval hora = [self hora];
    const double dura = LPDura(^BOOL(double ms) {
        return en(ms).fin;
    });
    if (entra) {
        _seToca = hora + lp_dialogo_se_ve() / 1000;
    }
    const double velo = _velo.opacity, recorrido = _tira.frame.size.height;
    UIView *dialogo = _dialogo;
    if (!entra) {
        LPDejar(_velo, @"opacity", 0);
        LPDejar(_franja, LPAbajo, recorrido);
    }
    [CATransaction begin];
    __weak LPAjustesVista *yo = self;
    [CATransaction setCompletionBlock:^{
        LPAjustesVista *vista = yo;
        if (vista != nil && !vista->_escena.dialogo) {
            dialogo.hidden = YES;
        }
    }];
    LPMover(_velo, @"opacity", 0, dura, hora, ^id(double ms) {
        return @(velo * en(ms).velo);
    });
    LPMover(_franja, LPAbajo, 0, dura, hora, ^id(double ms) {
        return @(en(ms).franja * recorrido);
    });
    [CATransaction commit];
}

@end
