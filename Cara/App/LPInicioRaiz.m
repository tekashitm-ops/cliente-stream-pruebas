#import "LPInicioRaiz.h"
#import "LPArranque.h"
#import "LPArranquePanel.h"
#import "LPBotonesSistema.h"
#import "LPAsoma.h"
#import "LPConectar.h"
#import "LPEmparejarMuestra.h"
#import "LPPiezas.h"
#import "LPSonido.h"
#import "LPTutorial.h"
#import "LPVela.h"
#import "LPWeb.h"
#import "lp_nube.h"

/* Lo mismo que se pide jugando (LPBordeMinimo en LPMenuPantalla). */
static const CGFloat LPBordeDelMenu = 100;

@interface LPInicioRaiz () <UIGestureRecognizerDelegate>
@end

@implementation LPInicioRaiz {
    id<LPPuente> _puente;
    BOOL _jugando;
    BOOL _cerrar; /* al volver del juego, cerrarlo también en el PC */
    BOOL _entrar; /* al volver del juego, entrar otra vez */
    UIBackgroundTaskIdentifier _tarea; /* para que iOS no pare la app a medio cerrar el juego */
    UIScreenEdgePanGestureRecognizer *_borde;
    LPArranque *_arranque; /* al encender y al apagar, encima de todo; casi siempre nil */
    LPArranquePanel *_panel; /* «Apagar» y «Reiniciar», mientras se elige */
    LPArranque *_paraLuego; /* la primera vez: el orbe se forma al acabar el tutorial */
    NSInteger _pasando; /* pantallas a medio pasar (LPPasar) */
}

+ (instancetype)crear {
    NSUserDefaults *ajustes = [NSUserDefaults standardUserDefaults];
    if ([ajustes boolForKey:@"LPViejas"]) {
        return nil;
    }
    LPInicioRaiz *raiz = [[LPInicioRaiz alloc] initConPuente:LPPuenteCrear()];
    /* Para las capturas: «-LPPestana juegos» o «buscar» al arrancar. */
    NSString *pestana = [ajustes stringForKey:@"LPPestana"];
    if ([pestana isEqualToString:@"juegos"]) {
        raiz.inicio.pestana = LPPestanaJuegos;
    } else if ([pestana isEqualToString:@"buscar"]) {
        raiz.inicio.pestana = LPPestanaBuscar;
    }
    [LPAjustes abrirSiSePideEn:raiz puente:raiz->_puente];
    [LPMenu verSiSePideEn:raiz];
    [LPAsomaBarra verSiSePideEn:raiz];
    [LPWeb abrirSiSePideEn:raiz nube:raiz->_biblioteca.nube];
    [LPTutorial abrirSiTocaEn:raiz];
    [LPConectar pulsarSiSePideEn:raiz.inicio.pagina];
    [LPEmparejarMuestra abrirSiSePideEn:raiz puente:raiz->_puente];
    [raiz encender]; /* lo último: encima de la que haya quedado puesta */
    /* Y «-LPBotones abajo,aceptar»: los del mando, con la pantalla ya puesta. */
    NSString *botones = [ajustes stringForKey:@"LPBotones"];
    if (botones != nil) {
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(0.3 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
            [raiz pulsar:botones];
        });
    }
    return raiz;
}

- (instancetype)initConPuente:(id<LPPuente>)puente {
    LPBiblioteca *biblioteca = [[LPBiblioteca alloc] initConPuente:puente];
    LPInicio *inicio = [[LPInicio alloc] initConPuente:puente biblioteca:biblioteca];
    self = [super initWithRootViewController:inicio];
    _inicio = inicio;
    _puente = puente;
    _biblioteca = biblioteca;
    _tarea = UIBackgroundTaskInvalid;
    [LPSonido preparar];
    [LPBotonesSistema empezar];
    _mando = [[LPMando alloc] init];
    _mando.destino = self;
    self.delegate = self;
    self.navigationBarHidden = YES;
    self.view.backgroundColor = UIColor.blackColor; /* detrás de la pantalla que se encoge */
    [self quitarGestoAtras];
    [self prepararMenu];

    NSNotificationCenter *centro = [NSNotificationCenter defaultCenter];
    [centro addObserver:self selector:@selector(alFrente)
                   name:UIApplicationDidBecomeActiveNotification object:nil];
    [centro addObserver:self selector:@selector(alFondo)
                   name:UIApplicationWillResignActiveNotification object:nil];
    return self;
}

#pragma mark - El menú rápido

- (void)prepararMenu {
    _menu = [[LPMenuFuera alloc] initConPuente:_puente biblioteca:_biblioteca raiz:self];
    __weak LPInicioRaiz *yo = self;
    _menu.puede = ^BOOL {
        LPInicioRaiz *raiz = yo;
        return raiz != nil && !raiz->_jugando && raiz.presentedViewController == nil && ![raiz cambiando] &&
            raiz->_panel == nil && (raiz->_arranque == nil || raiz->_arranque.bloqueada);
    };
    _menu.toma = ^BOOL {
        LPInicioRaiz *raiz = yo;
        [raiz->_arranque pulsado];
        return raiz->_arranque != nil || raiz->_panel != nil;
    };
    _menu.tapado = ^BOOL {
        LPInicioRaiz *raiz = yo;
        return raiz != nil && raiz->_arranque != nil;
    };
    _menu.alCambiar = ^{
        [yo menuCambiado];
    };
    _borde = [[UIScreenEdgePanGestureRecognizer alloc] initWithTarget:self action:@selector(deslizado:)];
    _borde.edges = UIRectEdgeLeft;
    _borde.delegate = self;
    [self.view addGestureRecognizer:_borde];
}

/* El tutorial pone el suyo. */
- (void)escucharMenu {
    UIViewController *arriba = self.topViewController;
    if ([self esNuestra:arriba] && ![arriba isKindOfClass:[LPTutorial class]]) {
        [_menu escuchar];
    }
}

- (void)menuCambiado {
    [_mando dejarDeSeguir]; /* la cruceta que se mantenga era para lo de antes, al abrirlo y al cerrarlo */
}

/* En la primera pantalla el borde abre el menú, como jugando. En las de dentro no hace nada: en la fuente no se vuelve
 * deslizando. */
- (BOOL)gestureRecognizerShouldBegin:(UIGestureRecognizer *)gesto {
    return gesto != _borde || (self.viewControllers.count == 1 && !_menu.abierto && _panel == nil);
}

- (void)deslizado:(UIScreenEdgePanGestureRecognizer *)gesto {
    if (gesto.state == UIGestureRecognizerStateEnded && [gesto translationInView:self.view].x >= LPBordeDelMenu) {
        [_menu pedir];
    }
}

#pragma mark - Lo que piden los ajustes

- (void)emparejarPC:(BOOL)otro {
    [_inicio emparejarOtro:otro];
}

- (void)olvidarPC {
    [_biblioteca olvidarPC]; /* y no solo el puente: se borran también sus juegos */
}

- (LPNube *)nube {
    return _biblioteca.nube;
}

- (NSArray<LPJuegoGuardado *> *)juegosOcultos {
    return [[_biblioteca juegos] filteredArrayUsingPredicate:[NSPredicate predicateWithBlock:^BOOL(LPJuegoGuardado *juego, NSDictionary *nada) {
        return juego.oculto;
    }]];
}

- (void)mostrarJuego:(uint32_t)numero {
    [_biblioteca ocultar:NO numero:numero];
}

- (NSUInteger)juegosDeNube {
    NSUInteger cuantos = 0;
    for (LPJuegoGuardado *juego in [_biblioteca juegos]) {
        cuantos += !juego.web && lp_nube_largo(juego.nombre.UTF8String) > 0;
    }
    return cuantos;
}

#pragma mark - Encender y apagar

- (void)encender {
    if (![LPArranque toca]) {
        return;
    }
    LPArranque *arranque = [self nuevoArranque];
    [self ponerArranque:arranque];
    if ([self.topViewController isKindOfClass:[LPTutorial class]]) {
        _paraLuego = arranque;
        [arranque empezarEnPagina];
    } else {
        [arranque empezar];
    }
}

- (LPArranque *)nuevoArranque {
    LPArranque *arranque = [[LPArranque alloc] initWithFrame:self.view.bounds];
    arranque.escena = _inicio.escena;
    __weak LPInicioRaiz *yo = self;
    arranque.alPedirMenu = ^{
        LPInicioRaiz *raiz = yo;
        [raiz->_menu pedir];
    };
    arranque.alAcabar = ^{
        LPInicioRaiz *raiz = yo;
        if (raiz != nil) {
            raiz->_arranque = nil;
        }
    };
    arranque.alApagarse = ^{
        LPInicioRaiz *raiz = yo;
        if (raiz != nil) {
            [raiz popToRootViewControllerAnimated:NO];
            raiz->_inicio.pestana = LPPestanaConectar;
            [raiz->_puente pausar];
            if (raiz->_arranque.reinicia) {
                [raiz reiniciar];
            }
        }
    };
    arranque.alEncenderse = ^{
        LPInicioRaiz *raiz = yo;
        if (raiz != nil) {
            [raiz->_puente activar];
        }
    };
    return arranque;
}

- (void)ponerArranque:(LPArranque *)arranque {
    _arranque = arranque;
    arranque.frame = self.view.bounds;
    [self.view addSubview:arranque];
}

/* Al final de los ajustes. Primero se elige, como con el botón de encendido de la fuente. */
- (void)apagar {
    if (_jugando || _arranque != nil) {
        return;
    }
    if (_panel != nil) {
        return;
    }
    __weak LPInicioRaiz *yo = self;
    _panel = [[LPArranquePanel alloc] initWithFrame:self.view.bounds];
    _panel.alIrse = ^(BOOL elegido, lp_ar_eleccion cual) {
        LPInicioRaiz *raiz = yo;
        [raiz soltarPanel];
        if (elegido) {
            [raiz irseANegro:cual == LP_AR_REINICIAR];
        }
    };
    [_mando dejarDeSeguir];
    [self.view addSubview:_panel];
    [_panel abrir];
}

- (void)soltarPanel {
    if (_panel == nil) {
        return;
    }
    [_panel quitar];
    _panel = nil;
    [_mando dejarDeSeguir];
}

/* La app sigue abierta. Apagada, en negro: cualquier botón o toque la enciende. */
- (void)irseANegro:(BOOL)reinicia {
    if (_jugando || _arranque != nil) {
        return;
    }
    [self ponerArranque:[self nuevoArranque]];
    _arranque.reinicia = reinicia;
    [_arranque apagar];
}

/* Otra vez como al abrir la app, desde el logo. Con ella detrás de otra, el puente ya lo pone en marcha «alFrente». */
- (void)reiniciar {
    [_arranque irse:NO];
    if ([UIApplication sharedApplication].applicationState == UIApplicationStateActive) {
        [_puente activar];
    }
    LPArranque *arranque = [self nuevoArranque];
    [self ponerArranque:arranque];
    [arranque empezar];
}

/* Del tutorial se sale así: queda la página vacía, y sobre ella se forma el orbe. */
- (UIViewController *)popViewControllerAnimated:(BOOL)animada {
    if (_paraLuego != nil && [self.topViewController isKindOfClass:[LPTutorial class]]) {
        LPArranque *arranque = _paraLuego;
        _paraLuego = nil;
        [_arranque irse:NO];
        UIViewController *fuera = [super popViewControllerAnimated:NO];
        [self.view layoutIfNeeded]; /* Inicio, ya en la ventana: si no, iOS tiraría lo que se le ponga a moverse */
        [self ponerArranque:arranque];
        [arranque formar];
        return fuera;
    }
    if (!animada || self.viewControllers.count < 2) {
        return [super popViewControllerAnimated:NO];
    }
    __block UIViewController *fuera = nil;
    [self pasar:^{
        fuera = [super popViewControllerAnimated:NO];
    }];
    return fuera;
}

#pragma mark - Quién está delante

- (BOOL)esNuestra:(UIViewController *)pantalla {
    return [pantalla conformsToProtocol:@protocol(LPMandoDestino)];
}

- (BOOL)seQueda:(UIViewController *)pantalla {
    return [pantalla respondsToSelector:@selector(seQueda)] && [(id<LPMandoDestino>)pantalla seQueda];
}

- (void)viewDidAppear:(BOOL)animada {
    [super viewDidAppear:animada];
    if ([self esNuestra:self.topViewController]) {
        [_mando escuchar];
        [self escucharMenu];
    }
}

/* Mientras se juega no se toca el puente: ni búsqueda ni reloj. */
- (void)alFrente {
    if (!_jugando) {
        [_puente activar];
        [_mando escuchar];
        [self seguirSiToca];
    }
}

- (void)alFondo {
    if (!_jugando) {
        [_puente pausar];
    }
}

/* Deslizar para volver es de iOS, y en el juego competiría con el borde de la pantalla y con el dedo. */
- (void)quitarGestoAtras {
    self.interactivePopGestureRecognizer.enabled = NO;
    if (@available(iOS 26.0, *)) {
        self.interactiveContentPopGestureRecognizer.enabled = NO;
    }
}

/* Todo lo que se pone o se quita con animación pasa por aquí: iOS nunca desliza nada. */
- (void)pasar:(void (^)(void))cambiar {
    _pasando++;
    __weak LPInicioRaiz *yo = self;
    LPPasar(self, cambiar, ^{
        LPInicioRaiz *raiz = yo;
        if (raiz != nil) {
            raiz->_pasando--;
        }
    });
}

- (void)pushViewController:(UIViewController *)pantalla animated:(BOOL)animada {
    /* Ni un fotograma nuestro sobre la partida. */
    [self soltarPanel];
    [_arranque irse:[self esNuestra:pantalla] espera:_menu.porIrse];
    _arranque = nil;
    if (![self esNuestra:pantalla] || [pantalla isKindOfClass:[LPTutorial class]]) {
        [_menu soltar];
    }
    if (![self esNuestra:pantalla]) {
        /* Antes de empujarla: al cargarse pone su propio aviso en el mando. */
        _jugando = YES;
        [LPVela soltar];
        [LPSonido jugando:YES];
        [_biblioteca.nube jugando:YES];
        [_mando soltar];
        [_puente pausar];
        [self quitarGestoAtras];
        if ([pantalla conformsToProtocol:@protocol(LPEsperaPantalla)]) {
            /* De golpe: lo que se ve en las dos es lo mismo. La web la funde ella. */
            UIViewController<LPEsperaPantalla> *suya = (UIViewController<LPEsperaPantalla> *)pantalla;
            if ([pantalla isKindOfClass:[LPWeb class]]) {
                suya.espera = [_inicio prestarEscenaALaWeb];
            } else {
                suya.espera = [_inicio prestarEscena];
            }
        }
        animada = NO; /* de golpe: lo que se ve en las dos es lo mismo */
    }
    if (!animada || self.viewControllers.count == 0) {
        [super pushViewController:pantalla animated:NO];
        return;
    }
    [self pasar:^{
        [super pushViewController:pantalla animated:NO];
    }];
}

/* Del juego se vuelve de golpe: por el orbe Inicio ya está puesto, y con un aviso también. */
- (NSArray<__kindof UIViewController *> *)popToRootViewControllerAnimated:(BOOL)animada {
    if (!animada || _jugando || self.viewControllers.count < 2) {
        return [super popToRootViewControllerAnimated:NO];
    }
    __block NSArray<__kindof UIViewController *> *fuera = nil;
    [self pasar:^{
        fuera = [super popToRootViewControllerAnimated:NO];
    }];
    return fuera;
}

- (NSArray<__kindof UIViewController *> *)popToViewController:(UIViewController *)pantalla animated:(BOOL)animada {
    if (!animada || _jugando || self.topViewController == pantalla) {
        return [super popToViewController:pantalla animated:NO];
    }
    __block NSArray<__kindof UIViewController *> *fuera = nil;
    [self pasar:^{
        fuera = [super popToViewController:pantalla animated:NO];
    }];
    return fuera;
}

/* Llega cuando la pantalla ya está puesta: la de juego ya ha soltado el mando al volver. */
- (void)navigationController:(UINavigationController *)navegacion
       didShowViewController:(UIViewController *)pantalla
                    animated:(BOOL)animada {
    BOOL nuestra = [self esNuestra:pantalla];
    [self quitarGestoAtras]; /* iOS lo vuelve a poner al cambiar de pantalla */
    [LPVolumen empezarEn:self.view.window];
    if (nuestra) {
        [LPBotonesSistema quitar]; /* el motor se los devuelve a iOS al soltar el mando */
        [self setNavigationBarHidden:YES animated:NO];
        if (_jugando) {
            _jugando = NO;
            [LPSonido jugando:NO];
            [_biblioteca.nube jugando:NO];
            /* Si la app está en el fondo, lo demás lo hará «alFrente». */
            if ([UIApplication sharedApplication].applicationState == UIApplicationStateActive) {
                [_puente activar];
                [self seguirSiToca];
            } else {
                [self cerrarSiToca]; /* esto no espera: la app puede no volver a abrirse */
            }
        }
        [_mando escuchar];
        /* Después de que la de antes haya soltado los suyos: el tutorial lo hace al desaparecer. */
        dispatch_async(dispatch_get_main_queue(), ^{
            [self escucharMenu];
        });
    }
    [self setNeedsUpdateOfHomeIndicatorAutoHidden];
    [self setNeedsUpdateOfScreenEdgesDeferringSystemGestures];
    [self setNeedsUpdateOfPrefersPointerLocked];
    if (@available(iOS 27.1, *)) {
        [self setNeedsUpdateOfVerticalBarConfiguration];
    }
}

/* Entre decir que sí y volver pasan unos 2,7 s de animación: si se sale antes de la app, se le pide a iOS que espere. */
- (void)cerrarJuegoAlVolver {
    _cerrar = YES;
    [self soltarTarea];
    __weak LPInicioRaiz *yo = self;
    _tarea = [[UIApplication sharedApplication] beginBackgroundTaskWithExpirationHandler:^{
        [yo soltarTarea];
    }];
}

- (void)soltarTarea {
    if (_tarea != UIBackgroundTaskInvalid) {
        [[UIApplication sharedApplication] endBackgroundTask:_tarea];
        _tarea = UIBackgroundTaskInvalid;
    }
}

- (void)entrarAlVolver {
    _entrar = YES;
}

/* Lo que se dejó dicho en el juego. */
- (void)seguirSiToca {
    if (_entrar) {
        _entrar = NO;
        LPInicio *inicio = _inicio;
        /* Después del aviso de que ha acabado la partida, que está en esta misma cola y dejaría de conectar. */
        dispatch_async(dispatch_get_main_queue(), ^{
            [inicio volverAEntrar];
        });
    }
    [self cerrarSiToca];
}

- (void)cerrarSiToca {
    if (!_cerrar) {
        return;
    }
    _cerrar = NO;
    LPBiblioteca *biblioteca = _biblioteca;
    __weak LPInicioRaiz *yo = self;
    [_puente cerrarJuego:^(LPClave error) {
        if (error != LP_T_NINGUNO && error != LP_T_ERR_CANCELADO) {
            [biblioteca juegoTerminado:error]; /* se lee en «Conectar» */
        }
        [yo soltarTarea];
    }];
}

- (BOOL)cambiando {
    return _pasando > 0 || self.transitionCoordinator != nil;
}

- (BOOL)tecleando {
    UIViewController *arriba = self.topViewController;
    return self.presentedViewController == nil && [arriba respondsToSelector:@selector(tecleando)] &&
        [(id<LPMandoDestino>)arriba tecleando];
}

- (void)pulsar:(NSString *)botones {
    /* En el orden de LPBoton. */
    NSArray<NSString *> *nombres = @[@"arriba", @"abajo", @"izquierda", @"derecha", @"aceptar", @"volver", @"l1", @"r1"];
    NSCharacterSet *entre = [NSCharacterSet characterSetWithCharactersInString:@" ,"];
    for (NSString *nombre in [botones componentsSeparatedByCharactersInSet:entre]) {
        if ([nombre isEqualToString:@"menu"]) {
            [_menu central];
        } else if ([nombre isEqualToString:@"triangulo"]) {
            [self triangulo];
        }
        NSUInteger cual = [nombres indexOfObject:nombre];
        if (cual != NSNotFound) {
            [self boton:(LPBoton)cual];
        }
    }
}

- (void)boton:(LPBoton)boton {
    if (self.presentedViewController != nil) {
        if (boton == LPBotonVolver) {
            [LPSonido suena:LP_SO_NO];
            [self dismissViewControllerAnimated:YES completion:nil];
        }
        return;
    }
    if (_panel != nil) {
        [_panel boton:boton];
        return;
    }
    if (_arranque != nil && !_menu.abierto) {
        [_arranque pulsado];
        return;
    }
    if (_menu.abierto) {
        [_menu boton:boton];
        return;
    }
    UIViewController *arriba = self.topViewController;
    if (boton == LPBotonVolver && self.viewControllers.count > 1 && ![self seQueda:self.topViewController]) {
        if (![arriba respondsToSelector:@selector(atras)] || ![(id<LPMandoDestino>)arriba atras]) {
            [self popViewControllerAnimated:YES];
            [LPSonido suena:LP_SO_VOLVER];
        }
        return;
    }
    if ([self esNuestra:arriba]) {
        [(id<LPMandoDestino>)arriba boton:boton];
    }
}

- (void)triangulo {
    if (_panel != nil) {
        return;
    }
    if (_arranque != nil && !_menu.abierto) {
        [self boton:LPBotonAceptar]; /* cualquiera vale */
        return;
    }
    UIViewController *arriba = self.topViewController;
    if (self.presentedViewController == nil && !_menu.abierto && [arriba respondsToSelector:@selector(triangulo)]) {
        [(id<LPMandoDestino>)arriba triangulo];
    }
}

- (void)opciones {
    if (_panel != nil) {
        return;
    }
    if (_arranque != nil && !_menu.abierto) {
        [self boton:LPBotonAceptar]; /* cualquiera vale */
        return;
    }
    UIViewController *arriba = self.topViewController;
    if (self.presentedViewController == nil && !_menu.abierto && [arriba respondsToSelector:@selector(opciones)]) {
        [(id<LPMandoDestino>)arriba opciones];
    }
}

/* «≡»: desde cualquier pantalla nuestra, también el desbloqueo. Jugando no escucha nadie de aquí: va al PC como Start. */
- (void)menuRapido {
    if (_panel != nil) {
        return;
    }
    if (_arranque != nil && !_arranque.bloqueada && !_menu.abierto) {
        [_arranque pulsado]; /* encendiéndose o apagada: como cualquier botón */
        return;
    }
    UIViewController *arriba = self.topViewController;
    if ([arriba isKindOfClass:[LPTutorial class]]) {
        [(LPTutorial *)arriba menuRapido]; /* tiene el suyo */
        return;
    }
    [_menu pedir];
}

- (void)atajo:(LPAtajo)atajo {
    if (self.tecleando && _arranque == nil && !_menu.abierto && [self.topViewController respondsToSelector:@selector(atajo:)]) {
        [(id<LPMandoDestino>)self.topViewController atajo:atajo];
    }
}

- (void)mantenido {
    if (self.tecleando && !_menu.abierto && [self.topViewController respondsToSelector:@selector(mantenido)]) {
        [(id<LPMandoDestino>)self.topViewController mantenido];
    }
}

#pragma mark - Lo que iOS pregunta y decide la pantalla de arriba

- (UIViewController *)childViewControllerForHomeIndicatorAutoHidden {
    return self.topViewController;
}

- (UIViewController *)childViewControllerForScreenEdgesDeferringSystemGestures {
    return self.topViewController;
}

- (UIViewController *)childViewControllerForPointerLock {
    return self.topViewController;
}

- (UIViewController *)childViewControllerForPreferredVerticalBarBehavior {
    return self.topViewController;
}

@end
