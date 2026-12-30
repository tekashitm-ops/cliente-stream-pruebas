#import "LPTutorial.h"
#import "LPBarraDatos.h"
#import "LPBotonesSistema.h"
#import "LPFondoPagina.h"
#import "LPMenu.h"
#import "LPMenuMando.h"
#import "LPPiezas.h"
#import "LPTexto.h"

#import <QuartzCore/QuartzCore.h>

/* Lo mismo que se pide jugando (LPBordeMinimo en LPMenuPantalla). */
static const CGFloat LPBordeDelTutorial = 100;

static NSString * const LPMenuSabido = @"LPMenuSabido";
static NSString * const LPTutorialHecho = @"LPTutorialHecho";

static double LPMedir(void *quien, const char *texto, double mayuscula, lp_es_letra letra) {
    return [LPTexto ancho:@(texto) ?: @"" mayuscula:mayuscula letra:letra];
}

@implementation LPTutorial {
    LPMenuMando *_mandos;
    LPBarraDatos *_barra;
    LPMenu *_menu;
    lp_mn_estado _delMenu;
    CALayer *_fondo;
    NSMutableArray<CALayer *> *_grupos;
    UITapGestureRecognizer *_toque;
    NSTimer *_espera;
    BOOL _sabe;
}

+ (void)abrirSiTocaEn:(UINavigationController *)navegacion {
    NSUserDefaults *ajustes = [NSUserDefaults standardUserDefaults];
    NSString *pedido = [ajustes stringForKey:@"LPTutorial"];
    BOOL toca = ![ajustes boolForKey:LPTutorialHecho] && ![self sabeAbrirElMenu] && [ajustes stringForKey:@"LPDemo"] == nil;
    if (pedido == nil && !toca) {
        return;
    }
    LPTutorial *pantalla = [[LPTutorial alloc] init];
    [navegacion pushViewController:pantalla animated:NO];
    if ([pedido isEqualToString:@"reserva"]) {
        [pantalla pasa:LP_TU_TARDA];
    } else if ([pedido isEqualToString:@"cerrar"]) {
        [pantalla pasa:LP_TU_CENTRAL];
    }
}

+ (BOOL)sabeAbrirElMenu {
    return [[NSUserDefaults standardUserDefaults] boolForKey:LPMenuSabido];
}

+ (void)yaSabeAbrirElMenu {
    [[NSUserDefaults standardUserDefaults] setBool:YES forKey:LPMenuSabido];
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
    self.view.backgroundColor = [UIColor blackColor];

    _fondo = [CALayer layer];
    [self.view.layer addSublayer:_fondo];
    _grupos = [NSMutableArray array];
    for (int i = 0; i < LP_ES_GRUPOS; i++) {
        CALayer *grupo = [CALayer layer];
        [_grupos addObject:grupo];
        [self.view.layer addSublayer:grupo];
    }

    UIScreenEdgePanGestureRecognizer *borde =
        [[UIScreenEdgePanGestureRecognizer alloc] initWithTarget:self action:@selector(deslizado:)];
    borde.edges = UIRectEdgeLeft;
    [self.view addGestureRecognizer:borde];
    _toque = [[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(tocado)];
    [self.view addGestureRecognizer:_toque];

    __weak LPTutorial *yo = self;
    _barra = [[LPBarraDatos alloc] init];
    _barra.alCambiar = ^{
        [yo pintar];
    };
    _menu = [[LPMenu alloc] initConMarco:self.view.bounds alElegir:^(lp_mn_suceso suceso) {
        /* Aquí solo se aprende a abrirlo y cerrarlo: de las tarjetas, solo el brillo hace algo. */
        if (suceso == LP_MN_ATRAS) {
            [yo pasa:LP_TU_ATRAS];
        }
    }];
}

/* La rayita de iOS, como jugando: en la Portal no hay. */
- (BOOL)prefersHomeIndicatorAutoHidden {
    return YES;
}

- (void)viewDidAppear:(BOOL)animada {
    [super viewDidAppear:animada];
    [_barra empezar];
    __weak LPTutorial *yo = self;
    if (_mandos == nil) {
        /* Los mismos avisos que jugando: si aquí llega el botón central, allí también. */
        _mandos = [[LPMenuMando alloc] initConDestino:self alPulsarCentral:^{
            [yo pasa:LP_TU_CENTRAL];
        } alCombinar:^{
            [yo pasa:LP_TU_OTRA];
        }];
    }
    [LPBotonesSistema quitar];
    if (_paso == LP_TU_ABRIR) {
        _espera = [NSTimer scheduledTimerWithTimeInterval:LP_TU_ESPERA repeats:NO block:^(NSTimer *reloj) {
            [yo pasa:LP_TU_TARDA];
        }];
    }
}

- (void)viewDidDisappear:(BOOL)animada {
    [super viewDidDisappear:animada];
    [_espera invalidate];
    [_barra parar];
    [self soltarMando];
}

/* Antes de que la raíz ponga los suyos: soltándolo después, le quitaría el botón central al menú. */
- (void)soltarMando {
    [_mandos acabar];
    _mandos = nil;
}

- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    [self pintar];
}

- (void)viewSafeAreaInsetsDidChange {
    [super viewSafeAreaInsetsDidChange];
    [self pintar];
}

#pragma mark - Lo que se ve

- (void)componer:(lp_tu_paso)paso en:(lp_escena *)escena puntos:(CGFloat *)puntos {
    memset(escena, 0, sizeof *escena);
    UIEdgeInsets seguro = self.view.safeAreaInsets;
    CGSize medida = self.view.bounds.size;
    lp_lienzo lienzo;
    if (!lp_es_lienzo(medida.width, medida.height, (lp_margenes){ seguro.left, seguro.top, seguro.right, seguro.bottom },
                      &lienzo)) {
        return;
    }
    lp_es_datos datos = { 0 };
    [_barra ponerEn:&datos];
    lp_es_medir(&datos, LPMedir, NULL);
    lp_tu_componer(paso, &datos, &lienzo, escena);
    *puntos = lienzo.escala;
    if (!CGRectEqualToRect(_fondo.frame, self.view.bounds)) {
        _fondo.frame = self.view.bounds;
        LPFondoPagina(_fondo, &lienzo);
    }
}

/* Están los textos de los dos pasos: el que no toca, apagado. */
- (void)pintar {
    static lp_escena abrir, cerrar; /* grandes para la pila; todo esto va en el hilo principal */
    CGFloat puntos = 1, escala = MAX(1, self.traitCollection.displayScale);
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    [self componer:_paso == LP_TU_ABRIR ? LP_TU_ABRIR : LP_TU_RESERVA en:&abrir puntos:&puntos];
    [self componer:LP_TU_CERRAR en:&cerrar puntos:&puntos];
    for (int i = 0; i < LP_ES_GRUPOS; i++) {
        const lp_escena *escena = i == LP_GR_ENTRANTE ? &cerrar : &abrir;
        _grupos[i].frame = self.view.bounds;
        _grupos[i].sublayers = nil;
        for (size_t k = 0; k < escena->n; k++) {
            if (escena->piezas[k].grupo == (lp_es_grupo)i) {
                [_grupos[i] addSublayer:[LPPiezas capa:&escena->piezas[k] puntos:puntos escala:escala]];
            }
        }
    }
    BOOL abriendo = _paso == LP_TU_ABRIR || _paso == LP_TU_RESERVA;
    _grupos[LP_GR_BARRA].opacity = _paso != LP_TU_CERRAR;
    _grupos[LP_GR_CUERPO].opacity = abriendo;
    _grupos[LP_GR_ENTRANTE].opacity = _paso == LP_TU_CERRAR;
    _grupos[LP_GR_PESTANAS].opacity = _paso != LP_TU_FIN; /* al final se apaga con «acabar», y así se queda */
    [CATransaction commit];
    _toque.enabled = abriendo; /* luego los toques son del menú */
    self.view.isAccessibilityElement = abriendo;
    self.view.accessibilityLabel = [self.textos componentsJoinedByString:@" "];
}

- (NSArray<NSString *> *)textos {
    static lp_escena escena;
    CGFloat puntos;
    NSMutableArray<NSString *> *textos = [NSMutableArray array];
    [self componer:_paso en:&escena puntos:&puntos];
    for (size_t i = 0; i < escena.n; i++) {
        if (escena.piezas[i].que == LP_PZ_TEXTO && escena.piezas[i].grupo != LP_GR_BARRA) {
            [textos addObject:@(escena.piezas[i].texto)];
        }
    }
    return textos;
}

- (BOOL)menuPuesto {
    return _menu.superview != nil;
}

/* La opacidad final ya está puesta: esto es solo el camino. */
- (void)cambiar:(lp_tu_cambio)cambio en:(lp_es_grupo)grupo {
    double desde, hasta;
    lp_tu_cuando(cambio, &desde, &hasta);
    BOOL entra = cambio == LP_TU_CERRAR_ENTRA || cambio == LP_TU_BARRA_VUELVE;
    CABasicAnimation *animacion = [CABasicAnimation animationWithKeyPath:@"opacity"];
    animacion.fromValue = @(entra ? 0 : 1);
    animacion.toValue = @(entra ? 1 : 0);
    animacion.beginTime = [_grupos[grupo] convertTime:CACurrentMediaTime() fromLayer:nil] + desde / 1000;
    animacion.duration = (hasta - desde) / 1000;
    animacion.fillMode = kCAFillModeBackwards;
    [_grupos[grupo] addAnimation:animacion forKey:@"cambio"];
}

#pragma mark - Pasos

- (void)pasa:(lp_tu_suceso)suceso {
    [self loadViewIfNeeded];
    lp_tu_paso antes = _paso;
    _paso = lp_tu_sigue(antes, suceso);
    if (_paso == antes) {
        return;
    }
    [self pintar];
    if (_paso == LP_TU_CERRAR) {
        _sabe = lp_tu_sabe(suceso);
        [self abrir];
    } else if (_paso == LP_TU_FIN) {
        [self acabar];
    }
}

/* Callado, al abrir y al cerrar: en la Portal el tutorial no suena (nº 11, 4:03). */
- (void)abrir {
    [_espera invalidate];
    _delMenu = lp_mn_sigue(lp_mn_empezar_fuera(false, false), LP_MN_BOTON, LP_T_NINGUNO);
    _menu.frame = self.view.bounds;
    [self.view addSubview:_menu];
    [_menu poner:lp_mn_ver(_delMenu)];
    [self cambiar:LP_TU_BARRA_SALE en:LP_GR_BARRA];
    [self cambiar:LP_TU_ABRIR_SALE en:LP_GR_CUERPO];
    [self cambiar:LP_TU_CERRAR_ENTRA en:LP_GR_ENTRANTE];
}

- (void)acabar {
    [[NSUserDefaults standardUserDefaults] setBool:YES forKey:LPTutorialHecho];
    if (_sabe) {
        [LPTutorial yaSabeAbrirElMenu];
    }
    [_menu quitar];
    [self cambiar:LP_TU_BARRA_VUELVE en:LP_GR_BARRA];
    [self cambiar:LP_TU_PAGINA_SALE en:LP_GR_PESTANAS];
    [self cambiar:LP_TU_PAGINA_SALE en:LP_GR_ENTRANTE];
    double desde, hasta;
    lp_tu_cuando(LP_TU_PAGINA_SALE, &desde, &hasta);
    __weak LPTutorial *yo = self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(hasta / 1000 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        LPTutorial *mio = yo;
        if (mio.navigationController.topViewController == mio) {
            [mio soltarMando];
            [mio.navigationController popViewControllerAnimated:NO];
        }
    });
}

#pragma mark - El mando y el dedo

/* Con el menú abierto todo es suyo; antes, solo cuenta abrirlo. */
- (void)boton:(LPBoton)boton {
    if (_paso == LP_TU_CERRAR) {
        [_menu boton:boton];
    }
}

- (void)menuRapido {
    [self pasa:LP_TU_MENU];
}

/* «Volver» no saca de aquí: cierra el menú. */
- (BOOL)seQueda {
    return YES;
}

- (void)deslizado:(UIScreenEdgePanGestureRecognizer *)gesto {
    if (gesto.state == UIGestureRecognizerStateEnded && [gesto translationInView:self.view].x >= LPBordeDelTutorial) {
        [self pasa:LP_TU_OTRA];
    }
}

- (void)tocado {
    [self pasa:LP_TU_TOCAR];
}

@end
