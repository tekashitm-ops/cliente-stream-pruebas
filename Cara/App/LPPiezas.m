#import "LPPiezas.h"
#import "LPJuegosEscena.h"
#import "LPTexto.h"
#import "lp_movimiento.h"

#import <QuartzCore/QuartzCore.h>

UIColor *LPColor(uint32_t color, CGFloat alfa) {
    return [UIColor colorWithRed:((color >> 16) & 255) / 255.0 green:((color >> 8) & 255) / 255.0
                            blue:(color & 255) / 255.0 alpha:alfa];
}

static CGRect LPMarco(const lp_pieza *pieza, CGFloat puntos) {
    return CGRectMake(pieza->x * puntos, pieza->y * puntos, pieza->ancho * puntos, pieza->alto * puntos);
}

void LPAnimar(CALayer *capa, NSString *campo, double dura, CFTimeInterval hora, id (^valor)(double ms)) {
    const NSUInteger n = MAX(1, (NSUInteger)ceil(dura * 60 / 1000));
    NSMutableArray *valores = [NSMutableArray arrayWithCapacity:n + 1];
    for (NSUInteger i = 0; i <= n; i++) {
        [valores addObject:valor(dura * i / n)];
    }
    CAKeyframeAnimation *animacion = [CAKeyframeAnimation animationWithKeyPath:campo];
    animacion.values = valores;
    animacion.calculationMode = kCAAnimationLinear;
    animacion.duration = dura / 1000;
    animacion.beginTime = hora;
    animacion.fillMode = kCAFillModeBackwards; /* hasta que le toque, en su primer valor */
    [capa addAnimation:animacion forKey:campo];
}

double LPCuantoDura(BOOL (^fin)(double ms)) {
    double ms = 0;
    while (ms < 2000 && !fin(ms)) {
        ms += 1000.0 / 60;
    }
    return ms;
}

void LPApagar(UIView *vista, double espera, void (^alAcabar)(void)) {
    CALayer *capa = vista.layer;
    const double luz = (capa.presentationLayer ?: capa).opacity; /* si aún estaba entrando, desde ahí */
    const CFTimeInterval hora = [capa convertTime:CACurrentMediaTime() fromLayer:nil] + espera / 1000;
    vista.userInteractionEnabled = NO;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [CATransaction setCompletionBlock:^{
        [vista removeFromSuperview];
        if (alAcabar != nil) {
            alAcabar();
        }
    }];
    capa.opacity = 0;
    LPAnimar(capa, @"opacity", lp_ajustes_funde_dura(), hora, ^id(double ms) { return @(luz * lp_ajustes_funde(ms)); });
    [CATransaction commit];
}

void LPFundir(UINavigationController *navegacion, double espera, UIView *encima, void (^cambiar)(void)) {
    UIView *raiz = navegacion.view, *antes = navegacion.topViewController.view;
    UIView *foto = raiz.window != nil ? [antes snapshotViewAfterScreenUpdates:NO] : nil;
    cambiar();
    if (foto == nil) {
        return;
    }
    UIView *tapa = [[UIView alloc] initWithFrame:raiz.bounds]; /* la foto, apagándose, ya no pararía los toques */
    foto.frame = tapa.bounds;
    [tapa addSubview:foto];
    if (encima != nil && encima.superview == raiz) {
        [raiz insertSubview:tapa belowSubview:encima];
    } else {
        [raiz addSubview:tapa];
    }
    LPApagar(foto, espera, ^{
        [tapa removeFromSuperview];
    });
}

NSString * const LPCapaDetras = @"lp.detras";
static const NSInteger LPTapaDePaso = 0x4c50; /* para quitar la del paso anterior, si se pulsa deprisa */
static __weak CALayer *LPAtrasDePaso;

/* De lo que hay en «capa»: lo quieto, las capas que lo llevan dentro y, aparte, todo lo demás. */
static BOOL LPRepartir(CALayer *capa, NSMutableArray<CALayer *> *detras, NSMutableArray<CALayer *> *madres,
                       NSMutableArray<CALayer *> *contenido) {
    if ([capa.name isEqualToString:LPCapaDetras]) {
        [detras addObject:capa];
        return YES;
    }
    NSMutableArray<CALayer *> *sueltas = [NSMutableArray array];
    BOOL hay = NO;
    for (CALayer *hija in capa.sublayers) {
        if (LPRepartir(hija, detras, madres, contenido)) {
            hay = YES;
        } else {
            [sueltas addObject:hija];
        }
    }
    if (hay) {
        [madres addObject:capa];
        [contenido addObjectsFromArray:sueltas];
    }
    return hay;
}

/* La pantalla que se va, en dos imágenes: la de atrás (nil si no tiene) y la del contenido, sin fondo. Se esconde y se
 * repone en la misma vuelta: no llega a verse. */
static void LPRetratar(UIView *vista, UIImage **atras, UIImage **delante) {
    CALayer *raiz = vista.layer;
    NSMutableArray<CALayer *> *detras = [NSMutableArray array], *madres = [NSMutableArray array];
    LPRepartir(raiz, detras, madres, [NSMutableArray array]);
    UIGraphicsImageRenderer *pintor = [[UIGraphicsImageRenderer alloc] initWithBounds:raiz.bounds];
    *atras = detras.count == 0 ? nil : [pintor imageWithActions:^(UIGraphicsImageRendererContext *contexto) {
        for (CALayer *capa in detras) {
            CALayer *vista_ahora = capa.presentationLayer ?: capa; /* las estrellas, donde van */
            const CGRect sitio = [raiz convertRect:capa.bounds fromLayer:capa];
            CGContextSaveGState(contexto.CGContext);
            CGContextTranslateCTM(contexto.CGContext, sitio.origin.x, sitio.origin.y);
            if (!vista_ahora.hidden) {
                CGContextSetAlpha(contexto.CGContext, vista_ahora.opacity); /* la suya no la pone «renderInContext» */
                [vista_ahora renderInContext:contexto.CGContext];
            }
            CGContextRestoreGState(contexto.CGContext);
        }
    }];
    NSMutableArray<NSNumber *> *escondidas = [NSMutableArray array];
    NSMutableArray *colores = [NSMutableArray array];
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    for (CALayer *capa in detras) {
        [escondidas addObject:@(capa.hidden)];
        capa.hidden = YES;
    }
    for (CALayer *capa in madres) {
        [colores addObject:(__bridge id)capa.backgroundColor ?: [NSNull null]];
        capa.backgroundColor = NULL;
    }
    *delante = [pintor imageWithActions:^(UIGraphicsImageRendererContext *contexto) {
        [raiz renderInContext:contexto.CGContext];
    }];
    for (NSUInteger i = 0; i < detras.count; i++) {
        detras[i].hidden = escondidas[i].boolValue;
    }
    for (NSUInteger i = 0; i < madres.count; i++) {
        madres[i].backgroundColor = colores[i] == [NSNull null] ? NULL : (__bridge CGColorRef)colores[i];
    }
    [CATransaction commit];
}

void LPPasar(UINavigationController *navegacion, void (^cambiar)(void), void (^alAcabar)(void)) {
    UIView *raiz = navegacion.view;
    [[raiz viewWithTag:LPTapaDePaso] removeFromSuperview];
    [LPAtrasDePaso removeFromSuperlayer];
    UIImage *atras = nil, *delante = nil;
    if (raiz.window != nil) {
        LPRetratar(navegacion.topViewController.view, &atras, &delante);
    }
    cambiar();
    if (delante == nil) {
        alAcabar();
        return;
    }
    UIView *tapa = [[UIView alloc] initWithFrame:raiz.bounds]; /* para los toques */
    tapa.tag = LPTapaDePaso;
    tapa.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    UIImageView *foto = [[UIImageView alloc] initWithImage:delante];
    foto.frame = tapa.bounds;
    [tapa addSubview:foto];
    [raiz addSubview:tapa];
    [raiz layoutIfNeeded];
    UIView *llega = navegacion.topViewController.view;
    NSMutableArray<CALayer *> *detras = [NSMutableArray array], *contenido = [NSMutableArray array];
    if (!LPRepartir(llega.layer, detras, [NSMutableArray array], contenido)) {
        [contenido addObject:llega.layer];
    }
    CALayer *vieja = foto.layer, *fondo = nil;
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_pantalla_cambia(ms).fin; });
    const CFTimeInterval hora = [raiz.layer convertTime:CACurrentMediaTime() fromLayer:nil];
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    if (atras != nil) {
        fondo = [CALayer layer];
        fondo.contents = (__bridge id)atras.CGImage;
        /* Encima de lo quieto de la que llega y debajo de su contenido; si no tiene, debajo del de la que se va. */
        CALayer *encima = detras.lastObject;
        if (encima != nil) {
            fondo.frame = [encima.superlayer convertRect:llega.layer.bounds fromLayer:llega.layer];
            [encima.superlayer insertSublayer:fondo above:encima];
        } else {
            fondo.frame = tapa.bounds;
            [tapa.layer insertSublayer:fondo atIndex:0];
        }
        LPAtrasDePaso = fondo;
    }
    [CATransaction setCompletionBlock:^{
        [fondo removeFromSuperlayer];
        [tapa removeFromSuperview];
        alAcabar();
    }];
    fondo.opacity = 0;
    if (fondo != nil) {
        LPAnimar(fondo, @"opacity", dura, hora, ^id(double ms) { return @(lp_pantalla_detras(ms)); });
    }
    vieja.opacity = 0;
    LPAnimar(vieja, @"opacity", dura, hora, ^id(double ms) { return @(lp_pantalla_cambia(ms).viejo); });
    LPAnimar(vieja, @"transform.scale", dura, hora, ^id(double ms) { return @(lp_pantalla_cambia(ms).viejo_escala); });
    for (CALayer *capa in contenido) {
        const double luz = capa.opacity;
        const CATransform3D suya = capa.transform;
        const CGPoint centro = [capa.superlayer convertPoint:CGPointMake(CGRectGetMidX(raiz.bounds), CGRectGetMidY(raiz.bounds))
                                                   fromLayer:raiz.layer];
        const CGPoint puesta = capa.position;
        LPAnimar(capa, @"opacity", dura, hora, ^id(double ms) { return @(luz * lp_pantalla_cambia(ms).nuevo); });
        LPAnimar(capa, @"transform", dura, hora, ^id(double ms) {
            const double s = lp_pantalla_cambia(ms).nuevo_escala;
            const CATransform3D hacia = CATransform3DMakeTranslation(lp_corre_escala(s, centro.x, puesta.x),
                                                                     lp_corre_escala(s, centro.y, puesta.y), 0);
            return [NSValue valueWithCATransform3D:CATransform3DConcat(suya, CATransform3DScale(hacia, s, s, 1))];
        });
    }
    [CATransaction commit];
}

UIView *LPOscurecerY(UIView *vista, void (^alAcabar)(void)) {
    UIView *negro = [[UIView alloc] initWithFrame:vista.superview.bounds];
    negro.backgroundColor = UIColor.blackColor;
    negro.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [vista.superview insertSubview:negro belowSubview:vista];
    vista.userInteractionEnabled = NO; /* un toque iría a ciegas */
    CALayer *capa = vista.layer;
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_ajustes_jugando(ms).fin; });
    const CFTimeInterval hora = [negro.layer convertTime:CACurrentMediaTime() fromLayer:nil];
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [CATransaction setCompletionBlock:alAcabar];
    LPAnimar(negro.layer, @"opacity", dura, hora, ^id(double ms) { return @(1 - lp_ajustes_jugando(ms).viejo); });
    LPAnimar(capa, @"opacity", dura, hora, ^id(double ms) { return @(lp_ajustes_jugando(ms).nuevo); });
    LPAnimar(capa, @"transform.scale", dura, hora, ^id(double ms) { return @(lp_ajustes_jugando(ms).nuevo_escala); });
    [CATransaction commit];
    return negro;
}

@implementation LPPiezas

+ (void)poner:(const lp_pieza *)piezas cuantas:(size_t)n en:(CALayer *)caja antes:(const lp_pieza *)antes cuantas:(size_t)habia
       puntos:(CGFloat)puntos escala:(CGFloat)escala {
    NSArray<CALayer *> *viejas = caja.sublayers;
    if (antes == NULL || n != habia || viejas.count != n) {
        caja.sublayers = nil;
        for (size_t i = 0; i < n; i++) {
            [caja addSublayer:[self capa:&piezas[i] puntos:puntos escala:escala]];
        }
        return;
    }
    for (size_t i = 0; i < n; i++) {
        if (!lp_pieza_igual(&piezas[i], &antes[i])) {
            [caja replaceSublayer:viejas[i] with:[self capa:&piezas[i] puntos:puntos escala:escala]];
        }
    }
}

+ (void)ayuda:(CALayer *)capa ver:(BOOL)ver animada:(BOOL)animada {
    const double luz = ver ? 1 : 0;
    if (capa.opacity == (float)luz) {
        return; /* ya está así, o yéndose */
    }
    const double desde = (capa.presentationLayer ?: capa).opacity;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [capa removeAnimationForKey:@"opacity"];
    capa.opacity = (float)luz;
    if (animada) {
        LPAnimar(capa, @"opacity", lp_ayuda_dura(ver), [capa convertTime:CACurrentMediaTime() fromLayer:nil], ^id(double ms) {
            return @(ver ? desde + (1 - desde) * lp_ayuda_entra(ms) : desde * lp_ayuda_sale(ms));
        });
    }
    [CATransaction commit];
}

+ (CALayer *)capa:(const lp_pieza *)pieza puntos:(CGFloat)puntos escala:(CGFloat)escala {
    CALayer *capa = nil;
    switch (pieza->que) {
        case LP_PZ_TEXTO:  capa = [LPTexto capa:pieza puntos:puntos escala:escala]; break;
        case LP_PZ_DIBUJO: capa = [self dibujo:pieza puntos:puntos escala:escala]; break;
        case LP_PZ_SOMBRA:
        case LP_PZ_FRANJA: capa = [self degradado:pieza puntos:puntos]; break;
        case LP_PZ_PASTILLA:
        case LP_PZ_CARATULA:
        case LP_PZ_ARTE:   capa = [self pastilla:pieza puntos:puntos]; break;
    }
    capa.opacity = (float)pieza->alfa;
    return capa;
}

+ (CALayer *)pastilla:(const lp_pieza *)pieza puntos:(CGFloat)puntos {
    CALayer *capa = pieza->cambia ? [CAGradientLayer layer] : [CALayer layer];
    capa.frame = LPMarco(pieza, puntos);
    capa.cornerRadius = pieza->radio * puntos;
    if (pieza->cambia) {
        CAGradientLayer *degradado = (CAGradientLayer *)capa;
        degradado.colors = @[(id)LPColor(pieza->color, 1).CGColor, (id)LPColor(pieza->hacia, 1).CGColor];
        degradado.startPoint = CGPointMake(0, 0.5);
        degradado.endPoint = CGPointMake(1, 0.5);
    } else if (pieza->grosor > 0) {
        capa.borderWidth = pieza->grosor * puntos;
        capa.borderColor = LPColor(pieza->color, 1).CGColor;
    } else {
        capa.backgroundColor = LPColor(pieza->color, 1).CGColor;
    }
    return capa;
}

+ (CALayer *)degradado:(const lp_pieza *)pieza puntos:(CGFloat)puntos {
    double sitios[LP_JE_PASOS], alfas[LP_JE_PASOS];
    uint32_t colores[LP_JE_PASOS];
    size_t n = lp_je_degradado(pieza->que, sitios, colores, alfas);
    NSMutableArray *tonos = [NSMutableArray arrayWithCapacity:n];
    NSMutableArray<NSNumber *> *donde = [NSMutableArray arrayWithCapacity:n];
    for (size_t i = 0; i < n; i++) {
        [tonos addObject:(id)LPColor(colores[i], alfas[i]).CGColor];
        [donde addObject:@(sitios[i])];
    }
    CAGradientLayer *capa = [CAGradientLayer layer];
    capa.frame = LPMarco(pieza, puntos);
    capa.cornerRadius = pieza->radio * puntos;
    capa.colors = tonos;
    capa.locations = donde;
    if (pieza->que == LP_PZ_FRANJA) {
        capa.startPoint = CGPointMake(0, 0.5);
        capa.endPoint = CGPointMake(1, 0.5);
    }
    return capa;
}

+ (CALayer *)dibujo:(const lp_pieza *)pieza puntos:(CGFloat)puntos escala:(CGFloat)escala {
    CALayer *todo = [CALayer layer];
    todo.frame = LPMarco(pieza, puntos);
    puntos *= pieza->ancho / pieza->dibujo->ancho; /* casi siempre, a su tamaño */
    for (int i = 0; i < LP_DIBUJO_CAPAS && pieza->dibujo->capas[i].trazo != NULL; i++) {
        const lp_dibujo_capa *que = &pieza->dibujo->capas[i];
        CAShapeLayer *capa = [CAShapeLayer layer];
        capa.frame = todo.bounds;
        capa.path = [self trazo:que->trazo puntos:puntos].CGPath;
        capa.contentsScale = escala;
        if (que->grosor > 0) {
            capa.fillColor = NULL;
            capa.strokeColor = LPColor(que->color, que->alfa).CGColor;
            capa.lineWidth = que->grosor * puntos;
        } else {
            capa.fillColor = LPColor(que->color, que->alfa).CGColor;
            capa.fillRule = kCAFillRuleEvenOdd;
        }
        [todo addSublayer:capa];
    }
    return todo;
}

+ (UIBezierPath *)trazo:(const char *)cadena puntos:(CGFloat)puntos {
    UIBezierPath *trazo = [UIBezierPath bezierPath];
    lp_trazo_paso pasos[LP_TRAZO_MAX];
    size_t n = lp_trazo_leer(cadena, pasos, LP_TRAZO_MAX);
    for (size_t i = 0; i < n; i++) {
        const double *p = pasos[i].p;
        CGPoint uno = CGPointMake(p[0] * puntos, p[1] * puntos), dos = CGPointMake(p[2] * puntos, p[3] * puntos);
        switch (pasos[i].que) {
            case LP_TRAZO_MUEVE:  [trazo moveToPoint:uno]; break;
            case LP_TRAZO_LINEA:  [trazo addLineToPoint:uno]; break;
            case LP_TRAZO_CURVA:
                [trazo addCurveToPoint:CGPointMake(p[4] * puntos, p[5] * puntos) controlPoint1:uno controlPoint2:dos];
                break;
            case LP_TRAZO_CIERRA: [trazo closePath]; break;
        }
    }
    return trazo;
}

+ (BOOL)capa:(CALayer *)capa enSuSitio:(const lp_pieza *)pieza puntos:(CGFloat)puntos {
    CGRect marco = capa.frame;
    if (capa == nil) {
        return NO;
    }
    if (pieza->que == LP_PZ_TEXTO) {
        /* Por la izquierda, el centro o la derecha, donde esté sujeto; y pisando su línea base. */
        CGFloat x = marco.origin.x + marco.size.width * (pieza->ancla + 1) / 2, y = pieza->y * puntos;
        return capa.contents != nil && fabs(x - pieza->x * puntos) <= 4 && y >= CGRectGetMinY(marco)
            && y <= CGRectGetMaxY(marco) + 1;
    }
    CGRect sitio = LPMarco(pieza, puntos);
    return fabs(marco.origin.x - sitio.origin.x) <= 0.1 && fabs(marco.origin.y - sitio.origin.y) <= 0.1
        && fabs(marco.size.width - sitio.size.width) <= 0.1 && fabs(marco.size.height - sitio.size.height) <= 0.1;
}

@end
