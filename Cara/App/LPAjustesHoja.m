#import "LPAjustesHoja.h"
#import "LPMenuEscena.h"
#import "LPPiezas.h"
#import "lp_movimiento.h"

#import <QuartzCore/QuartzCore.h>

@implementation LPAjustesHoja {
    lp_ae_escena _escena;
    lp_lienzo _lienzo;
    CGSize _medida;
    CGFloat _escala;
    BOOL _pintada;
    lp_aj_pagina _pagina;
    CALayer *_recorte; /* por encima de su borde la lista no se ve */
    CALayer *_piezas;
    UIView *_cabeza;
}

- (instancetype)initConPagina:(lp_aj_pagina)pagina {
    self = [super initWithFrame:CGRectZero];
    _pagina = pagina;
    _recorte = [CALayer layer];
    _lista = [CALayer layer];
    _destello = [CAGradientLayer layer];
    _piezas = [CALayer layer];
    _anillo = [CALayer layer];
    _rollo = [CALayer layer];
    _circulo = [CALayer layer];
    _titulo = [CALayer layer];
    _banda = [CALayer layer];
    _recorte.masksToBounds = YES;
    _destello.masksToBounds = YES;
    _destello.opacity = 0;
    _rollo.opacity = 0;
    _banda.backgroundColor = UIColor.whiteColor.CGColor;
    _banda.opacity = 0;
    [self.layer addSublayer:_recorte];
    [_recorte addSublayer:_lista];
    for (CALayer *capa in @[_destello, _piezas, _anillo]) {
        [_lista addSublayer:capa];
    }
    if (pagina == LP_AJ_LICENCIAS) {
        _licencias = [[LPLicencias alloc] initWithFrame:CGRectZero textContainer:nil];
        [self addSubview:_licencias];
    }
    _cabeza = [[UIView alloc] init];
    _cabeza.userInteractionEnabled = NO;
    [self addSubview:_cabeza];
    for (CALayer *capa in @[_rollo, _banda, _circulo, _titulo]) {
        [_cabeza.layer addSublayer:capa];
    }
    return self;
}

/* Del tamaño de la página. Sin «frame»: estas capas pueden estar corridas. */
- (void)ajustar:(CALayer *)capa {
    capa.bounds = (CGRect){ CGPointZero, _medida };
    capa.position = CGPointMake(_medida.width / 2, _medida.height / 2);
}

- (void)poner:(const lp_ae_escena *)escena lienzo:(const lp_lienzo *)lienzo medida:(CGSize)medida escala:(CGFloat)escala {
    const BOOL otroSitio = !_pintada || !CGSizeEqualToSize(medida, _medida) || lienzo->escala != _lienzo.escala
        || escala != _escala || escena->izquierda != _escena.izquierda;
    const BOOL otro = otroSitio || !lp_ae_igual(&_escena, escena);
    static lp_ae_escena antes; /* grande para la pila; todo esto va en el hilo principal */
    antes = _escena;
    _escena = *escena;
    _lienzo = *lienzo;
    _medida = medida;
    _escala = escala;
    _pintada = YES;
    if (!otro) {
        return;
    }
    const CGFloat puntos = lienzo->escala;
    if (otroSitio) {
        /* Como la vista, y con la misma cuenta que ella: desde arriba a la izquierda. */
        self.bounds = (CGRect){ CGPointZero, medida };
        self.center = CGPointMake(medida.width / 2, medida.height / 2);
        _cabeza.frame = self.bounds;
        for (CALayer *capa in @[_lista, _piezas, _circulo]) {
            [self ajustar:capa];
        }
        const CGRect debajo = CGRectMake(0, escena->banda * puntos, medida.width, medida.height - escena->banda * puntos);
        _recorte.frame = debajo;
        _recorte.bounds = debajo;
        _banda.frame = CGRectMake(0, 0, medida.width, escena->banda * puntos);
        if (_licencias != nil) {
            const lp_ae_parrafo parrafo = lp_ae_parrafo_en(lienzo);
            [_licencias colocarEn:&parrafo banda:escena->banda medida:medida puntos:puntos];
        }
    }
    [LPPiezas poner:escena->piezas cuantas:escena->n en:_piezas antes:otroSitio ? NULL : antes.piezas cuantas:antes.n
             puntos:puntos escala:escala];
    [LPPiezas poner:escena->circulo cuantas:LP_AE_CIRCULO en:_circulo antes:otroSitio ? NULL : antes.circulo
            cuantas:LP_AE_CIRCULO puntos:puntos escala:escala];
    /* Se encoge desde la izquierda de su tinta y el centro de sus mayúsculas. */
    const lp_pieza *t = &escena->titulo;
    const CGPoint ancla = CGPointMake(t->x * puntos, (t->y - t->mayuscula / 2) * puntos);
    _titulo.bounds = self.bounds;
    _titulo.anchorPoint = CGPointMake(ancla.x / medida.width, ancla.y / medida.height);
    _titulo.position = ancla;
    [LPPiezas poner:t cuantas:1 en:_titulo antes:otroSitio ? NULL : &antes.titulo cuantas:1 puntos:puntos escala:escala];
}

- (void)ponerFoco:(const lp_pieza *)anillo {
    [_destello removeAllAnimations];
    [_anillo removeAllAnimations];
    _anillo.sublayers = nil;
    _destello.hidden = anillo == NULL;
    if (anillo == NULL) {
        return;
    }
    CALayer *capa = [LPPiezas capa:anillo puntos:_lienzo.escala escala:_escala];
    [_anillo addSublayer:capa];
    /* El mismo del menú rápido. */
    const lp_me_destello piel = lp_me_destello_piel();
    NSMutableArray *colores = [NSMutableArray array], *sitios = [NSMutableArray array];
    for (int i = 0; i < LP_ME_DESTELLO; i++) {
        [colores addObject:(id)LPColor(piel.color, piel.alfas[i]).CGColor];
        [sitios addObject:@(piel.sitios[i])];
    }
    _destello.frame = capa.frame;
    _destello.cornerRadius = piel.radio * _lienzo.escala;
    _destello.colors = colores;
    _destello.locations = sitios;
}

#pragma mark - Lo que cambia al elegir

/* Una pieza de «antes» que ya no está: se queda encima, apagada, para verla irse. */
- (CALayer *)sobra:(const lp_pieza *)pieza {
    CALayer *capa = [LPPiezas capa:pieza puntos:_lienzo.escala escala:_escala];
    capa.opacity = 0;
    [_piezas addSublayer:capa];
    return capa;
}

- (void)animarMarcaDesde:(const lp_ae_escena *)antes hora:(CFTimeInterval)hora {
    if (_escena.marca == LP_AE_SIN) {
        return;
    }
    const double dura = LPCuantoDura(^BOOL(double ms) {
        return lp_marca_cambia(ms).fin;
    });
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    if (antes->marca != LP_AE_SIN) { /* si lo guardado no estaba en la lista, no había ninguna */
        LPAnimar([self sobra:&antes->piezas[antes->marca]], @"opacity", dura, hora, ^id(double ms) {
            return @(lp_marca_cambia(ms).vieja);
        });
    }
    CALayer *nueva = _piezas.sublayers[_escena.marca];
    LPAnimar(nueva, @"transform.scale", dura, hora, ^id(double ms) {
        return @(lp_marca_cambia(ms).crece);
    });
    for (CAShapeLayer *trazo in nueva.sublayers) {
        if (trazo.lineWidth > 0 && trazo.strokeColor != NULL) {
            LPAnimar(trazo, @"strokeEnd", dura, hora, ^id(double ms) {
                return @(lp_marca_cambia(ms).senal);
            });
        }
    }
    _anillo.opacity = 0;
    LPAnimar(_anillo, @"opacity", lp_marca_espera(), hora, ^id(double ms) {
        return @1;
    });
    [CATransaction commit];
}

#pragma mark - La lista, subida

- (double)tope {
    return _licencias != nil ? _licencias.tope / _lienzo.escala : _escena.tope;
}

- (void)subir:(double)sube {
    _sube = _licencias != nil ? sube : MIN(MAX(sube, 0), _escena.tope);
    [_lista setValue:@(-_sube * _lienzo.escala) forKeyPath:@"transform.translation.y"];
    _titulo.transform = [self tituloCon:_sube];
    [_circulo setValue:@([self circuloCon:_sube]) forKeyPath:@"transform.translation.y"];
    _banda.opacity = (float)[self bandaCon:_sube];
    const lp_pieza barra = lp_ae_rollo(&_lienzo, _sube, self.tope);
    const CGFloat puntos = _lienzo.escala;
    _rollo.frame = CGRectMake(barra.x * puntos, barra.y * puntos, barra.ancho * puntos, barra.alto * puntos);
    _rollo.cornerRadius = barra.radio * puntos;
    _rollo.backgroundColor = LPColor(barra.color, barra.alfa).CGColor; /* su opacidad es la luz: 0 en reposo */
}

- (CATransform3D)tituloCon:(double)sube {
    const lp_ae_cabecera c = lp_ae_cabecera_en(&_escena, sube);
    const CATransform3D corrido = CATransform3DMakeTranslation(c.titulo_x * _lienzo.escala, c.titulo_y * _lienzo.escala, 0);
    return CATransform3DScale(corrido, c.titulo_escala, c.titulo_escala, 1);
}

- (double)circuloCon:(double)sube {
    return lp_ae_cabecera_en(&_escena, sube).circulo_y * _lienzo.escala;
}

- (double)bandaCon:(double)sube {
    return lp_ae_cabecera_en(&_escena, sube).banda;
}

@end
