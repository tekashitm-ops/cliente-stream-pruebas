#import "LPMenu.h"
#import "LPAviso.h"
#import "LPBarraDatos.h"
#import "LPEscenaVista.h"
#import "LPEsperaPasos.h"
#import "LPInicioPagina.h"
#import "LPLaboratorio.h"
#import "LPMenuRed.h"
#import "LPMenuVista.h"
#import "lp_pulsar.h"

static const CGFloat LPMenuVelo = 0.6; /* [APROX] sin medir: detrás de «Conectando…», si no hay escena que prestar */

/* El menú y sus paneles: los únicos que se cierran tocando fuera. */
static BOOL LPEsMenu(const lp_mn_vista *vista) {
    return vista->tocar_fuera;
}

@implementation LPMenu {
    LPInicioPagina *_pagina;
    LPMenuVista *_dibujo; /* solo está puesta con el menú o un panel */
    LPAviso *_aviso;      /* y este, con un aviso */
    void (^_alElegir)(lp_mn_suceso);
    lp_mn_vista _vista;
    lp_pulsar _pulsar;
}

- (instancetype)initConMarco:(CGRect)marco alElegir:(void (^)(lp_mn_suceso))alElegir {
    self = [super initWithFrame:marco];
    _alElegir = [alElegir copy];
    self.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    self.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;

    /* El toque en un botón es del botón: no llega aquí. */
    [self addGestureRecognizer:[[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(tocadoFuera)]];
    self.gestureRecognizers.firstObject.delegate = self;

    _pagina = [[LPInicioPagina alloc] init];
    _pagina.translatesAutoresizingMaskIntoConstraints = NO;
    [self addSubview:_pagina];
    UILayoutGuide *seguro = self.safeAreaLayoutGuide;
    [NSLayoutConstraint activateConstraints:@[
        [_pagina.topAnchor constraintEqualToAnchor:seguro.topAnchor],
        [_pagina.bottomAnchor constraintEqualToAnchor:seguro.bottomAnchor],
        [_pagina.leadingAnchor constraintEqualToAnchor:seguro.leadingAnchor],
        [_pagina.trailingAnchor constraintEqualToAnchor:seguro.trailingAnchor],
    ]];
    __weak LPMenu *yo = self;
    _dibujo = [[LPMenuVista alloc] initConAlElegir:^(lp_mn_suceso suceso) {
        LPMenu *menu = yo;
        if (menu != nil) {
            menu->_alElegir(suceso);
        }
    }];
    _aviso = [[LPAviso alloc] initConAlElegir:^(lp_mn_suceso suceso) {
        LPMenu *menu = yo;
        if (menu != nil) {
            menu->_alElegir(suceso);
        }
    }];
    return self;
}

- (void)poner:(lp_mn_vista)vista {
    const BOOL otra = vista.vez != _vista.vez;
    _vista = vista;
    const BOOL dibujada = LPEsMenu(&vista);
    self.userInteractionEnabled = YES;
    /* El menú no oscurece el juego. */
    self.backgroundColor = [UIColor colorWithWhite:0 alpha:vista.opaca ? 1 : dibujada ? 0 : LPMenuVelo];
    if (otra) {
        lp_pulsar_cambio(&_pulsar, [NSProcessInfo processInfo].systemUptime);
    }
    _pagina.hidden = dibujada || vista.dialogo;
    if (vista.dialogo) {
        [self ponerAviso:&vista];
        return;
    }
    [_aviso quitar];
    if (dibujada) {
        _dibujo.pc = _pc;
        _dibujo.juego = _juego;
        _dibujo.caratula = _caratula;
        if (_dibujo.superview == nil) {
            _dibujo.frame = self.bounds;
            [self addSubview:_dibujo];
        }
        [_dibujo poner:&vista];
        return;
    }
    [_dibujo quitar];

    NSMutableArray<NSString *> *parrafos = [NSMutableArray array];
    if (vista.mensaje != NULL) {
        [parrafos addObject:@(vista.mensaje)];
    }
    if (vista.mensaje2 != NULL) {
        [parrafos addObject:@(vista.mensaje2)];
    }
    _pagina.mensaje = parrafos.count > 0 ? [parrafos componentsJoinedByString:@"\n\n"] : nil;

    NSMutableArray<NSString *> *titulos = [NSMutableArray array];
    for (size_t i = 0; i < vista.n; i++) {
        [titulos addObject:@(vista.botones[i].titulo)];
    }
    /* El foco solo se queda donde está si es la misma. */
    if (otra || ![titulos isEqualToArray:_pagina.titulos]) {
        __weak LPMenu *yo = self;
        [_pagina ponerTitulos:titulos columnas:1 alAceptar:^(NSUInteger indice) {
            [yo elegido:indice];
        }];
        if (vista.foco > 0) {
            [_pagina enfocar:vista.foco];
        }
    }
}

/* Lo de detrás lo oscurece él. */
- (void)ponerAviso:(const lp_mn_vista *)vista {
    self.backgroundColor = vista->opaca ? UIColor.blackColor : UIColor.clearColor;
    [_dibujo quitar];
    if (!_aviso.abierto) {
        [_aviso quitar]; /* si otro se estaba yendo, ya no */
        _aviso.velo = _velo;
        _aviso.frame = self.bounds;
        [self addSubview:_aviso];
    }
    [_aviso poner:vista];
}

- (void)quitar {
    if (_aviso.superview != nil) {
        [self quitarAviso];
        return;
    }
    if (_dibujo.superview == nil) {
        [self removeFromSuperview];
        return;
    }
    if (!_dibujo.abierta) {
        return; /* ya se está yendo, o ya se fue */
    }
    self.userInteractionEnabled = NO;
    self.backgroundColor = UIColor.clearColor;
    __weak LPMenu *yo = self;
    [_dibujo irse:^{
        [yo removeFromSuperview];
    }];
}

- (void)quitarAviso {
    if (!_aviso.abierto) {
        return; /* ya se está yendo */
    }
    self.userInteractionEnabled = NO;
    __weak LPMenu *yo = self;
    [_aviso irse:^{
        [yo removeFromSuperview];
    }];
}

- (void)quitarYa {
    [_aviso quitar];
    [_dibujo quitar];
    [self removeFromSuperview];
}

/* Sin dejar pasar los toques: el juego ya se deja. */
- (void)cerrarAntesDe:(void (^)(void))alAcabar {
    if (_aviso.abierto) {
        [_aviso irse:alAcabar];
        return;
    }
    if (!_dibujo.abierta) {
        alAcabar();
        return;
    }
    self.backgroundColor = UIColor.clearColor;
    [_dibujo irse:alAcabar];
}

- (void)elegido:(NSUInteger)indice {
    if (indice < _vista.n) {
        _alElegir(_vista.botones[indice].suceso);
    }
}

/* Un hueco del panel, entre las tarjetas, no es fuera. */
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)gesto shouldReceiveTouch:(UITouch *)toque {
    return !LPEsMenu(&_vista) || ![_dibujo enElPanel:[toque locationInView:_dibujo]];
}

- (void)tocadoFuera {
    if (_vista.tocar_fuera) {
        _alElegir(LP_MN_ATRAS);
    }
}

- (void)boton:(LPBoton)boton {
    if (!lp_pulsar_cuenta(&_pulsar, boton == LPBotonAceptar, false, [NSProcessInfo processInfo].systemUptime)) {
        return; /* iba para lo de antes */
    }
    switch (boton) {
        case LPBotonArriba:    [self mover:LP_DIR_ARRIBA]; break;
        case LPBotonAbajo:     [self mover:LP_DIR_ABAJO]; break;
        case LPBotonIzquierda: [self mover:LP_DIR_IZQUIERDA]; break;
        case LPBotonDerecha:   [self mover:LP_DIR_DERECHA]; break;
        case LPBotonAceptar:
            if (_vista.dialogo) {
                [_aviso aceptar];
            } else if (LPEsMenu(&_vista)) {
                [_dibujo aceptar];
            } else {
                [_pagina aceptar];
            }
            break;
        case LPBotonVolver:    _alElegir(LP_MN_ATRAS); break;
        case LPBotonAnterior:
        case LPBotonSiguiente: break;
    }
}

- (void)mover:(lp_dir)direccion {
    if (_vista.dialogo) {
        [_aviso mover:direccion];
    } else if (LPEsMenu(&_vista)) {
        [_dibujo mover:direccion];
    } else {
        [_pagina mover:direccion];
    }
}

+ (void)verSiSePideEn:(UINavigationController *)navegacion {
    NSUserDefaults *ajustes = [NSUserDefaults standardUserDefaults];
    NSString *que = [ajustes stringForKey:@"LPMenu"];
    if (que == nil) {
        return;
    }
    NSDictionary<NSString *, NSArray<NSNumber *> *> *lados = @{ @"cerrar": @[@(LP_MN_PREGUNTAR)],
                                                                @"desconectar": @[@(LP_MN_PREGUNTAR_SALIR)],
                                                                @"volver": @[@(LP_MN_PREGUNTAR), @(LP_MN_ATRAS)],
                                                                @"resolucion": @[@(LP_MN_VER_RESOLUCION)],
                                                                @"herramientas": @[@(LP_MN_VER_HERRAMIENTAS)],
                                                                @"olvidar": @[@(LP_MN_VER_PC)],
                                                                @"sale": @[@(LP_MN_BOTON)] };
    UIViewController *fondo = [[UIViewController alloc] init];
    fondo.view.backgroundColor = [UIColor grayColor]; /* donde iría el vídeo */
    if ([que isEqualToString:@"red"]) {
        LPMenuRed *red = [[LPMenuRed alloc] initConDatos:^lp_me_red_datos {
            return (lp_me_red_datos){ .alto = LP_MN_ALTO, .retraso = 3, .perdida = 0 };
        }];
        red.frame = fondo.view.bounds;
        [fondo.view addSubview:red];
        [navegacion pushViewController:fondo animated:NO];
        return;
    }
    LPMenu *menu = [[LPMenu alloc] initConMarco:fondo.view.bounds alElegir:^(lp_mn_suceso suceso) {
    }];
    menu.pc = @"Mi PC";
    menu.juego = @"Circuito nueve";
    if ([@[@"aviso", @"ayuda"] containsObject:que]) { /* como salen de verdad: con el orbe detrás */
        LPEscenaVista *escena = [[LPEscenaVista alloc] initWithFrame:fondo.view.bounds];
        lp_es_datos datos = lp_es_aviso(false, menu.pc.UTF8String);
        [[[LPBarraDatos alloc] init] ponerEn:&datos];
        escena.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        [escena pintar:&datos];
        [fondo.view addSubview:escena];
        menu.velo = escena.velo;
    }
    [fondo.view addSubview:menu];

    const BOOL fuera = [@[@"fuera", @"olvidar"] containsObject:que];
    __block lp_mn_estado estado = fuera ? lp_mn_empezar_fuera(true, true) : lp_mn_empezar();
    estado.ayuda = [que isEqualToString:@"ayuda"];
    estado = lp_mn_sigue(estado, LP_MN_IMAGEN, LP_T_NINGUNO);
    NSMutableArray<dispatch_block_t> *pasos = [NSMutableArray array];
    if ([que isEqualToString:@"aviso"] || estado.ayuda) {
        [pasos addObject:^{
            if (!estado.ayuda) {
                estado = lp_mn_sigue(estado, LP_MN_FALLO, LP_T_ERR_CORTADA);
            }
            [menu poner:lp_ep_ver(estado, true, false, false).capa];
        }];
    } else {
        NSArray<NSNumber *> *sucesos = [@[@(LP_MN_BOTON)] arrayByAddingObjectsFromArray:lados[que] ?: @[]];
        for (NSNumber *suceso in sucesos) {
            [pasos addObject:^{
                estado = lp_mn_sigue(estado, (lp_mn_suceso)suceso.intValue, LP_T_NINGUNO);
                lp_mn_vista vista = lp_mn_ver(estado);
                if (vista.visible) {
                    [menu poner:vista];
                } else {
                    [menu quitar];
                }
            }];
        }
        for (int i = 0; i < 3 && [que isEqualToString:@"foco"]; i++) {
            [pasos addObject:^{
                [menu boton:LPBotonAbajo];
            }];
        }
        for (int i = 0; i < 5 && [que isEqualToString:@"brillo"]; i++) {
            [pasos addObject:^{
                [menu boton:i < 4 ? LPBotonAbajo : LPBotonIzquierda];
            }];
        }
        if ([que isEqualToString:@"tope"]) {
            [pasos addObject:^{
                [menu boton:LPBotonArriba];
            }];
        }
    }
    dispatch_block_t ultimo = pasos.lastObject;
    [pasos removeLastObject];
    for (dispatch_block_t paso in pasos) {
        paso();
    }
    if ([ajustes stringForKey:@"LPLaboratorio"] == nil) {
        ultimo();
    } else {
        [[NSNotificationCenter defaultCenter] addObserverForName:LPLaboratorioRelojParado object:nil queue:nil
                                                      usingBlock:^(NSNotification *aviso) {
            ultimo();
        }];
    }
    [navegacion pushViewController:fondo animated:NO];
}

@end
