#import "LPWeb.h"
#import "LPBotonesSistema.h"
#import "LPEsperaPasos.h"
#import "LPMenu.h"
#import "LPMenuMando.h"
#import "LPPiezas.h"
#import "LPSonido.h"
#import "LPSonidoPasos.h"
#import "LPTutorial.h"
#import "LPVela.h"
#import "LPWebDireccion.h"
#import "LPWebEntrar.h"
#import "LPWebJugar.h"
#import "LPWebMando.h"
#import "lp_entrar.h"

#import <GameController/GameController.h>
#import <WebKit/WebKit.h>

static const CGFloat LPBordeDeLaWeb = 100; /* lo mismo que jugando (LPBordeMinimo en LPMenuPantalla) */
static const NSUInteger LPVentanas = 3;    /* [APROX] las que puede abrir la web: con una basta para entrar en una cuenta */
static const NSTimeInterval LPOtraVez = 0.05;
/* [APROX] Todo lo de aquí abajo. */
static const NSTimeInterval LPCentral = 0.5;     /* cada cuánto se mira si WebKit ha cogido el botón central */
static const NSTimeInterval LPSinAcabar = 3;     /* una página ya empezada se enseña aunque no acabe de cargar */
static const NSTimeInterval LPAvisosJuntos = 1;  /* un aviso de la web nada más contestar el anterior */
static const NSTimeInterval LPCaidasJuntas = 30;
static NSString * const LPDeWebKit = @"WebKitErrorDomain"; /* lo que corta el propio navegador; no tiene nombre público */

/* Una dirección que ya ha pasado por el núcleo. */
static NSURLRequest *LPPeticion(NSString *donde) {
    NSURL *direccion = donde.length > 0 ? [NSURL URLWithString:donde] : nil;
    return direccion != nil ? [NSURLRequest requestWithURL:direccion] : nil;
}

@interface LPWeb () <WKNavigationDelegate, WKUIDelegate, UIGestureRecognizerDelegate>
@end

@implementation LPWeb {
    LPNube *_nube;
    uint32_t _numero;
    UIView *_marco;                      /* donde van las webs: se tapa al salir de la app */
    NSMutableArray<WKWebView *> *_webs;  /* la última es la que se ve */
    NSString *_guardada;                 /* si se ha entrado directo y no existe, esta; nil = ya es ella */
    WKNavigation *_dejada;               /* la cortada para abrir la guardada: no es un fallo */
    WKNavigation *_directa;
    void (^_cargar)(LPWeb *web);         /* la primera página, tal como se pidió */
    BOOL _cerrando;                      /* como en LPMenuPantalla */
    NSString *_tituloPortada;
    NSString *_primera;                  /* la primera página que salió, reducida: a donde manda la portada */
    NSString *_paraGuardar;              /* la dirección que se ofreció al abrir el menú */
    void (^_pregunta)(BOOL si);          /* la de la web que espera respuesta: WebKit exige que la tenga */
    char _dicho[LP_WB_DICHO];            /* lo que dice */
    BOOL _hayPagina;                     /* ya se ha visto alguna: un fallo después no echa de la web */
    BOOL _tapada;                        /* un juego: la página no se ve hasta que se vea él */
    BOOL _directo;                       /* se ha abierto la de lanzarlo */
    NSTimeInterval _abierta, _quieta;    /* cuándo salió la primera página, y la última */
    LPWebEntrar *_entrar;
    BOOL _pulsando;                      /* el botón de jugar de la ficha: de una en una */
    NSTimeInterval _pulsada;             /* cuándo se pulsó; 0 = aún no, y solo se pulsa una vez */
    LPClave _aviso;                      /* lo que hay que decir en cuanto se vea la página */
    LPMenu *_capa;
    LPMenuMando *_mandos;
    lp_mn_estado _paso;
    NSUInteger _vez;                     /* corta el dar el mando si entretanto se abre el menú, y al revés */
    NSTimer *_central;
    unsigned _avisos, _caidas;           /* seguidos */
    NSTimeInterval _ultimoAviso, _ultimaCaida;
}

@synthesize espera = _espera;

+ (void)abrir:(uint32_t)numero deNube:(LPNube *)nube en:(UINavigationController *)navegacion {
    [self abrir:numero deNube:nube en:navegacion diciendo:LP_T_NINGUNO];
}

+ (void)abrir:(uint32_t)numero deNube:(LPNube *)nube en:(UINavigationController *)navegacion diciendo:(LPClave)aviso {
    const lp_wb_juego *juego = lp_wb_buscar(nube.lista, numero);
    char directa[LP_WB_DIR] = "";
    /* Directo al juego, si se sabe cuál es esa página; si no, la guardada. */
    const BOOL entra = juego != NULL && lp_wb_de_lanzar(juego->direccion, directa);
    NSString *donde = @(numero == 0 ? nube.lista->portada : directa);
    if (nube.pagina != nil && numero == 0) {
        donde = [donde stringByAppendingString:@"circuito-nueve"]; /* la demostración, ya en un juego: se puede guardar */
    }
    NSURLRequest *peticion = LPPeticion(donde);
    if (peticion == nil) {
        return;
    }
    LPWeb *web = [[LPWeb alloc] initConNube:nube numero:numero];
    web->_guardada = entra ? @(juego->direccion) : nil;
    char ficha[LP_WB_DIR];
    web->_directo = entra || (juego != NULL && lp_wb_de_ficha(juego->direccion, ficha)); /* la guardada ya es la de lanzar */
    web->_tapada = juego != NULL && nube.pagina == nil; /* en la demostración no hay juego que esperar */
    web->_aviso = aviso;
    LPFundir(navegacion, 0, nil, ^{
        [navegacion pushViewController:web animated:NO];
    });
    web->_cargar = ^(LPWeb *mia) {
        if (nube.pagina != nil) {
            [mia.arriba loadHTMLString:nube.pagina baseURL:peticion.URL];
        } else {
            mia->_directa = [mia.arriba loadRequest:peticion];
        }
    };
    web->_cargar(web);
    [nube jugado:numero];
}

+ (void)olvidarSesiones:(void (^)(void))fin {
    [[WKWebsiteDataStore defaultDataStore] removeDataOfTypes:[WKWebsiteDataStore allWebsiteDataTypes]
                                               modifiedSince:[NSDate distantPast] completionHandler:fin];
}

+ (void)abrirSiSePideEn:(UINavigationController *)navegacion nube:(LPNube *)nube {
    NSString *que = [[NSUserDefaults standardUserDefaults] stringForKey:@"LPWeb"];
    if (que == nil || nube.pagina == nil || nube.lista->n == 0) {
        return;
    }
    [self abrir:[que isEqualToString:@"jugar"] ? nube.lista->juegos[0].numero : 0 deNube:nube en:navegacion];
    LPWeb *web = (LPWeb *)navegacion.topViewController;
    /* Cuando la página ya tiene título. */
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 2 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
        [web pasa:LP_MN_PEDIR];
    });
}

- (instancetype)initConNube:(LPNube *)nube numero:(uint32_t)numero {
    self = [super initWithNibName:nil bundle:nil];
    _nube = nube;
    _numero = numero;
    _webs = [NSMutableArray array];
    _aviso = LP_T_NINGUNO;
    _entrar = [[LPWebEntrar alloc] init];
    __weak LPWeb *yo = self;
    _entrar.alDejar = ^{
        [yo yaSeVe];
    };
    _paso = lp_mn_empezar_web();
    _paso.ayuda = ![LPTutorial sabeAbrirElMenu]; /* como jugando: antes de empezar se dice cómo se sale */
    return self;
}

#pragma mark - La pantalla

- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = UIColor.blackColor;
    _marco = [[UIView alloc] initWithFrame:self.view.bounds];
    _marco.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [self.view addSubview:_marco];

    WKWebViewConfiguration *como = [[WKWebViewConfiguration alloc] init];
    como.allowsInlineMediaPlayback = YES;
    /* Se juega con el mando: sin un toque, iOS no dejaría empezar ni la imagen ni el sonido. */
    como.mediaTypesRequiringUserActionForPlayback = WKAudiovisualMediaTypeNone;
    [self poner:[[WKWebView alloc] initWithFrame:_marco.bounds configuration:como]];

    __weak LPWeb *yo = self;
    _capa = [[LPMenu alloc] initConMarco:self.view.bounds alElegir:^(lp_mn_suceso suceso) {
        [yo pasa:suceso];
    }];
    _espera = _espera ?: [[LPEspera alloc] initConEscena:nil];
    _espera.menu = _capa;
    _espera.alSalir = ^{
        [yo pasa:LP_MN_ATRAS]; /* antes de que se vea la página, es salir */
    };
    _espera.alMenu = ^{
        [yo rayas];
    };
    UIScreenEdgePanGestureRecognizer *borde = [[UIScreenEdgePanGestureRecognizer alloc] initWithTarget:self
                                                                                                action:@selector(deslizado:)];
    borde.edges = UIRectEdgeLeft;
    borde.delegate = self;
    [self.view addGestureRecognizer:borde];

    NSNotificationCenter *centro = [NSNotificationCenter defaultCenter];
    [centro addObserver:self selector:@selector(tapar) name:UIApplicationDidEnterBackgroundNotification object:nil];
    [centro addObserver:self selector:@selector(destapar) name:UIApplicationWillEnterForegroundNotification object:nil];
    [centro addObserver:self selector:@selector(darMando) name:UIApplicationDidBecomeActiveNotification object:nil];
    /* Tras escribir en la página, el foco se puede quedar sin nadie. */
    [centro addObserver:self selector:@selector(darMando) name:UIKeyboardDidHideNotification object:nil];
}

/* Ya en la ventana y antes de que se vea: «Conectando…» está desde el principio. */
- (void)viewIsAppearing:(BOOL)animada {
    [super viewIsAppearing:animada];
    [self pintar];
}

- (void)viewDidAppear:(BOOL)animada {
    [super viewDidAppear:animada];
    if (_mandos != nil) {
        return;
    }
    __weak LPWeb *yo = self;
    _mandos = [[LPMenuMando alloc] initConDestino:_espera alPulsarCentral:^{
        [yo pasa:LP_MN_BOTON];
    } alCombinar:^{
        [yo pasa:LP_MN_PEDIR];
    }];
    _mandos.alMenu = ^{
        [yo rayas]; /* con el mando en la página: entrando en la cuenta o buscando qué añadir */
    };
    [LPBotonesSistema quitar];
    [LPVela mientras:YES motivo:LP_VELA_WEB];
    _central = [NSTimer scheduledTimerWithTimeInterval:LPCentral repeats:YES block:^(NSTimer *reloj) {
        [[LPWebMando unico] callarCentral];
        [yo comprobarWeb];
    }];
    [self pintar]; /* mientras carga, el mando es de «Cancelar»; si ya ha fallado, del aviso */
}

- (void)willMoveToParentViewController:(UIViewController *)padre {
    if (padre == nil) {
        _paso = lp_mn_sigue(_paso, LP_MN_FIN, LP_T_NINGUNO);
        [self contestar:NO];
        [[NSNotificationCenter defaultCenter] removeObserver:self];
        [_mandos acabar];
        [_central invalidate];
        [[LPWebMando unico] quitar];
        [_espera quitar];
        [LPVela mientras:NO motivo:LP_VELA_WEB];
        while (_webs.count > 0) {
            [self quitarLaDeArriba];
        }
    }
    [super willMoveToParentViewController:padre];
}

/* iOS guarda una foto de la pantalla al pasar al fondo: la cuenta no sale en ella. */
- (void)tapar {
    _marco.hidden = YES;
}

- (void)destapar {
    _marco.hidden = NO;
}

- (BOOL)prefersHomeIndicatorAutoHidden {
    return YES;
}

- (UIRectEdge)preferredScreenEdgesDeferringSystemGestures {
    return UIRectEdgeAll;
}

#pragma mark - Las webs

- (WKWebView *)arriba {
    [self loadViewIfNeeded];
    return _webs.lastObject;
}

- (void)poner:(WKWebView *)web {
    web.frame = _marco.bounds;
    web.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    web.navigationDelegate = self;
    web.UIDelegate = self;
    web.opaque = NO; /* negro, y no blanco, hasta que haya página (didCommitNavigation) */
    web.backgroundColor = UIColor.blackColor;
    web.scrollView.bounces = NO;
    [_marco addSubview:web];
    [_webs addObject:web];
}

- (void)quitarLaDeArriba {
    [self quitarWeb:_webs.lastObject];
}

- (void)quitarWeb:(WKWebView *)web {
    [_webs removeObject:web];
    web.navigationDelegate = nil;
    web.UIDelegate = nil;
    [web stopLoading];
    [web removeFromSuperview];
}

- (BOOL)hayAntes {
    return _webs.count > 1 || self.arriba.canGoBack;
}

- (void)paginaAntes {
    if (self.arriba.canGoBack) {
        [self.arriba goBack];
    } else if (_webs.count > 1) {
        [self quitarLaDeArriba];
    }
}

/* Solo webs cifradas; ni descargas, ni enlaces que no sean webs, ni otras apps. */
- (void)webView:(WKWebView *)web decidePolicyForNavigationAction:(WKNavigationAction *)accion
    decisionHandler:(void (^)(WKNavigationActionPolicy))decidir {
    const BOOL principal = accion.targetFrame == nil || accion.targetFrame.mainFrame;
    /* Una ventana nueva empieza vacía. */
    const BOOL vacia = web != _webs.firstObject && [accion.request.URL.absoluteString isEqualToString:@"about:blank"];
    const lp_wb_ida ida = {
        .direccion = accion.request.URL.absoluteString.UTF8String,
        .desde = web.URL.absoluteString.UTF8String,
        .principal = principal,
        .nueva = accion.targetFrame == nil,
        .enlace = accion.navigationType == WKNavigationTypeLinkActivated && [accion.request.HTTPMethod isEqualToString:@"GET"],
        .descarga = accion.shouldPerformDownload,
        .vacia = vacia,
    };
    const lp_wb_que que = lp_wb_a_donde(&ida);
    decidir(que == LP_WB_IR ? WKNavigationActionPolicyAllow : WKNavigationActionPolicyCancel);
    if (que == LP_WB_IR_DENTRO) {
        [web loadRequest:accion.request];
    } else if (que == LP_WB_CORTAR_Y_DECIR) {
        [self decir:LP_MN_W_SIN_CIFRAR];
    }
}

/* Sin ninguna página que ver, es un fallo y se sale; con una, se lee y se sigue en ella. */
- (void)decir:(LPClave)clave {
    [self yaSeVe]; /* se lee encima de la página */
    [self pasa:_hayPagina ? LP_MN_DECIR : LP_MN_FALLO clave:clave];
}

- (void)webView:(WKWebView *)web decidePolicyForNavigationResponse:(WKNavigationResponse *)respuesta
    decisionHandler:(void (^)(WKNavigationResponsePolicy))decidir {
    const NSInteger estado = [respuesta.response isKindOfClass:[NSHTTPURLResponse class]]
        ? ((NSHTTPURLResponse *)respuesta.response).statusCode : 0;
    if (_guardada != nil && !_hayPagina && respuesta.forMainFrame && (estado == 404 || estado == 410)) {
        /* La web ha cambiado y ya no se entra por ahí. */
        NSURLRequest *peticion = LPPeticion(_guardada);
        _directo = NO; /* en esa hay que pulsar algo */
        _guardada = nil;
        _dejada = _directa;
        decidir(WKNavigationResponsePolicyCancel);
        [web loadRequest:peticion];
        return;
    }
    decidir(respuesta.canShowMIMEType ? WKNavigationResponsePolicyAllow : WKNavigationResponsePolicyCancel);
}

- (void)webView:(WKWebView *)web didCommitNavigation:(WKNavigation *)navegacion {
    _quieta = [NSProcessInfo processInfo].systemUptime;
    if (!_hayPagina) {
        _abierta = _quieta;
    }
    _hayPagina = YES;
    web.opaque = YES; /* lo que la página no pinte, en blanco, como en cualquier navegador */
    if (_tapada) {
        return;
    }
    __weak LPWeb *yo = self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(LPSinAcabar * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        [yo yaSeVe];
    });
}

/* Con un juego: si ya se ve o si la web necesita al usuario. Qué hay en la página no se mira: solo si algo se reproduce, que lo
 * dice el navegador, y si la dirección es de entrar en una cuenta. */
- (void)comprobarWeb {
    WKWebView *web = self.arriba;
    if (web == nil || !_hayPagina) {
        return;
    }
    [_entrar mirar:web];
    if (!_tapada || _paso.imagen || _paso.fase == LP_MN_AVISO) {
        return;
    }
    [self jugar:web];
    [self comprobarConVideo:NO]; /* sin esperar a que conteste: con la página colgada también se destapa */
    __weak LPWeb *yo = self;
    [web requestMediaPlaybackStateWithCompletionHandler:^(WKMediaPlaybackState como) {
        [yo comprobarConVideo:como == WKMediaPlaybackStatePlaying];
    }];
}

/* Con el juego aún tapado: si la web ha dejado su ficha, se pulsa su botón, ya cargada. */
- (void)jugar:(WKWebView *)web {
    if (_paso.fase != LP_MN_CONECTANDO || _pulsando || _pulsada > 0 ||
        (web.loading && [NSProcessInfo processInfo].systemUptime - _quieta < LPSinAcabar) ||
        !lp_wb_es_ficha(web.URL.absoluteString.UTF8String)) {
        return;
    }
    _pulsando = YES;
    __weak LPWeb *yo = self;
    [LPWebJugar pulsar:web fin:^(BOOL pulsado) {
        LPWeb *mia = yo;
        if (mia == nil) {
            return;
        }
        mia->_pulsando = NO;
        if (pulsado) {
            mia->_pulsada = [NSProcessInfo processInfo].systemUptime;
        }
    }];
}

- (void)comprobarConVideo:(BOOL)video {
    if (!_tapada || !_hayPagina || _paso.imagen || _paso.fase == LP_MN_AVISO) {
        return;
    }
    const NSTimeInterval ahora = [NSProcessInfo processInfo].systemUptime;
    const char *donde = self.arriba.URL.absoluteString.UTF8String;
    char nada[LP_WB_DIR];
    const lp_wb_espera espera = {
        .video = video,
        .pide = _webs.count > 1,
        .cuenta = lp_en_sitio(donde) || lp_wb_guardable(donde, nada) == LP_WB_DE_ENTRAR,
        .entrando = _entrar.entrando,
        .directa = _directo,
        .abierta = ahora - _abierta,
        .quieta = ahora - _quieta,
        .ficha = lp_wb_es_ficha(donde),
        .pulsada = _pulsada > 0,
        .desde_pulsar = ahora - _pulsada,
    };
    if (espera.cuenta) {
        _pulsada = 0; /* el botón pedía la cuenta: al volver a la ficha se pulsa otra vez */
    }
    if (lp_wb_se_destapa(&espera)) {
        [self yaSeVe];
    }
}

/* El círculo se abre a la página, una sola vez. */
- (void)yaSeVe {
    if (!_hayPagina || _paso.imagen || _paso.fase == LP_MN_SALIENDO) {
        return;
    }
    if (lp_ep_entra(_paso, _espera.hay)) {
        [_espera entrar:^{}]; /* al acabar se quita ella sola */
    }
    [self pasa:LP_MN_IMAGEN];
    if (!_espera.entrando) {
        [_espera dentro];
    }
}

- (void)webView:(WKWebView *)web didFinishNavigation:(WKNavigation *)navegacion {
    if (_tituloPortada == nil) {
        char primera[LP_WB_DIR];
        _tituloPortada = web.title ?: @"";
        lp_wb_guardable(web.URL.absoluteString.UTF8String, primera);
        _primera = @(primera);
    }
    if (!_tapada) {
        [self yaSeVe];
    }
    if (web == self.arriba) {
        [self darMando];
    }
}

/* Lo que se corta aquí a propósito también llega como fallo: porque viene otra, o ya dicho (decir:). */
- (void)webView:(WKWebView *)web didFailProvisionalNavigation:(WKNavigation *)navegacion withError:(NSError *)error {
    const BOOL cancelada = [error.domain isEqualToString:NSURLErrorDomain] && error.code == NSURLErrorCancelled;
    const BOOL cortada = _hayPagina && [error.domain isEqualToString:LPDeWebKit]; /* no es un fallo de la conexión */
    if (!cancelada && !cortada && (_dejada == nil || navegacion != _dejada)) {
        [self decir:_hayPagina ? LP_MN_W_PAGINA : LP_MN_W_NO_ABRE];
    }
}

- (void)webViewWebContentProcessDidTerminate:(WKWebView *)web {
    const NSTimeInterval ahora = [NSProcessInfo processInfo].systemUptime;
    const BOOL sinRemedio = lp_wb_otra_vez(&_caidas, ahora - _ultimaCaida, LPCaidasJuntas);
    _ultimaCaida = ahora;
    if (sinRemedio) {
        [self pasa:LP_MN_FALLO clave:LP_MN_W_NO_ABRE];
    } else {
        [web reload];
    }
}

/* Entrar en la cuenta suele abrir otra ventana, que contesta a la primera y se cierra. */
- (WKWebView *)webView:(WKWebView *)web createWebViewWithConfiguration:(WKWebViewConfiguration *)como
   forNavigationAction:(WKNavigationAction *)accion windowFeatures:(WKWindowFeatures *)medidas {
    if (_webs.count >= LPVentanas) {
        [self decir:LP_MN_W_VENTANAS];
        return nil;
    }
    WKWebView *nueva = [[WKWebView alloc] initWithFrame:_marco.bounds configuration:como];
    [self poner:nueva];
    [self darMando];
    return nueva;
}

- (void)webViewDidClose:(WKWebView *)web {
    if (web != _webs.firstObject && [_webs containsObject:web]) {
        [self quitarWeb:web];
        [self darMando];
    }
}

/* La app no pide ni la cámara ni el micrófono. */
- (void)webView:(WKWebView *)web requestMediaCapturePermissionForOrigin:(WKSecurityOrigin *)origen
    initiatedByFrame:(WKFrameInfo *)trozo type:(WKMediaCaptureType)tipo
    decisionHandler:(void (^)(WKPermissionDecision))decidir {
    decidir(WKPermissionDecisionDeny);
}

- (void)webView:(WKWebView *)web runJavaScriptAlertPanelWithMessage:(NSString *)mensaje
    initiatedByFrame:(WKFrameInfo *)trozo completionHandler:(void (^)(void))fin {
    [self preguntar:mensaje cancelar:NO fin:^(BOOL si) {
        fin();
    }];
}

- (void)webView:(WKWebView *)web runJavaScriptConfirmPanelWithMessage:(NSString *)mensaje
    initiatedByFrame:(WKFrameInfo *)trozo completionHandler:(void (^)(BOOL))fin {
    [self preguntar:mensaje cancelar:YES fin:fin];
}

- (void)contestar:(BOOL)si {
    void (^fin)(BOOL) = _pregunta;
    _pregunta = nil;
    if (fin != nil) {
        _ultimoAviso = [NSProcessInfo processInfo].systemUptime;
        fin(si);
    }
}

/* Lo que dice la web, tal cual, con el aviso de la app. Si no se puede enseñar, es que no. A la que saca uno detrás de otro se le contesta que no
 * y sale el menú: si no, no habría forma de irse. */
- (void)preguntar:(NSString *)mensaje cancelar:(BOOL)cancelar fin:(void (^)(BOOL si))fin {
    [self yaSeVe]; /* puede preguntar antes de acabar de cargar */
    if (_pregunta != nil || self.presentedViewController != nil || self.view.window == nil || _paso.fase != LP_MN_JUGANDO) {
        fin(NO);
        return;
    }
    if (lp_wb_otra_vez(&_avisos, [NSProcessInfo processInfo].systemUptime - _ultimoAviso, LPAvisosJuntos)) {
        fin(NO);
        [self pasa:LP_MN_PEDIR];
        return;
    }
    _pregunta = [fin copy];
    lp_wb_dicho(mensaje.UTF8String, _dicho);
    [self pasa:cancelar ? LP_MN_PREGUNTAR_WEB : LP_MN_AVISAR_WEB];
}

#pragma mark - De quién es el mando

/* WebKit se lo da a la página que tenga el foco del teclado. Con algo aún pulsado se espera: era para el menú. */
- (void)darMando {
    const NSUInteger vez = ++_vez;
    if (_paso.fase != LP_MN_JUGANDO || self.viewIfLoaded.window == nil || self.presentedViewController != nil) {
        return;
    }
    if ([LPWebMando unico].algoPulsado) {
        [self enUnMomento:^(LPWeb *mia) {
            [mia darMando];
        } si:vez];
        return;
    }
    [[LPWebMando unico] dar];
    [self.arriba becomeFirstResponder];
}

- (void)enUnMomento:(void (^)(LPWeb *mia))hacer si:(NSUInteger)vez {
    __weak LPWeb *yo = self;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(LPOtraVez * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        LPWeb *mia = yo;
        if (mia != nil && mia->_vez == vez) {
            hacer(mia);
        }
    });
}

/* La página lo ve todo suelto: si no, seguiría andando con el menú abierto. El foco se le quita un momento después,
 * porque WebKit solo le cuenta lo del mando mientras lo tiene. Quedárselo la pantalla cierra además el teclado. */
- (void)quitarMando {
    [[LPWebMando unico] quitar];
    [self enUnMomento:^(LPWeb *mia) {
        [mia becomeFirstResponder];
    } si:++_vez];
}

- (BOOL)canBecomeFirstResponder {
    return YES;
}

#pragma mark - El menú

/* El dedo también es de la web: el borde solo mira. */
- (BOOL)gestureRecognizer:(UIGestureRecognizer *)uno
    shouldRecognizeSimultaneouslyWithGestureRecognizer:(UIGestureRecognizer *)otro {
    return YES;
}

- (void)deslizado:(UIScreenEdgePanGestureRecognizer *)gesto {
    if (gesto.state == UIGestureRecognizerStateEnded && [gesto translationInView:self.view].x >= LPBordeDeLaWeb) {
        [self pasa:LP_MN_PEDIR];
    }
}

/* «≡». Sin el juego a la vista, como en el resto de la app; con él puede ser su botón, y entonces no es nuestro. */
- (void)rayas {
    if (_paso.fase != LP_MN_JUGANDO) {
        [self pasa:lp_mn_rayas(_paso.fase)];
        return;
    }
    __weak LPWeb *yo = self;
    [self.arriba requestMediaPlaybackStateWithCompletionHandler:^(WKMediaPlaybackState como) {
        [yo rayasConVideo:como == WKMediaPlaybackStatePlaying];
    }];
}

- (void)rayasConVideo:(BOOL)video {
    if (_paso.fase != LP_MN_JUGANDO) {
        return;
    }
    const char *donde = self.arriba.URL.absoluteString.UTF8String;
    char corta[LP_WB_DIR], ficha[LP_WB_DIR];
    const lp_wb_fin como = lp_wb_guardable(donde, corta);
    if (lp_mn_rayas_en_web(lp_en_sitio(donde) || como == LP_WB_DE_ENTRAR, _numero == 0,
                           como == LP_WB_BIEN && lp_wb_de_ficha(corta, ficha), lp_wb_es_ficha(donde), video)) {
        [self pasa:LP_MN_PEDIR];
    }
}

/* Cómo está la web al abrirlo: qué tarjetas hay y con qué nombre. */
- (void)mirar {
    WKWebView *web = self.arriba;
    const char *direccion = web.URL.absoluteString.UTF8String;
    char limpia[LP_WB_DIR] = "", nombre[LP_WB_NOMBRE] = "", sitio[LP_WB_NOMBRE];
    const BOOL vale = _hayPagina && lp_wb_ofrece(_nube.lista, direccion, _primera.UTF8String, limpia);
    const lp_wb_juego *juego = lp_wb_buscar(_nube.lista, _numero);

    if (vale) {
        /* Si se entró directamente en el juego, su título es el del juego. */
        NSString *portada = [_primera isEqualToString:@(limpia)] ? nil : _tituloPortada;
        lp_wb_nombre(_nube.lista, web.title.UTF8String, portada.UTF8String, limpia, nombre);
    }
    lp_wb_sitio(direccion != NULL ? direccion : _nube.lista->portada, sitio);
    _paraGuardar = @(limpia); /* y no la que haya al pulsar: la página puede cambiar con el menú abierto */
    _capa.pc = @(juego != NULL ? juego->nombre : sitio);
    _capa.juego = @(nombre);
    _paso.tarjetas = lp_mn_tarjetas_web(_numero == 0, vale, lp_wb_esta(_nube.lista, limpia), _nube.lista->n < LP_WB_MAX,
                                        [self hayAntes]);
}

- (void)pasa:(lp_mn_suceso)suceso {
    [self pasa:suceso clave:LP_T_NINGUNO];
}

- (void)pasa:(lp_mn_suceso)suceso clave:(LPClave)clave {
    if (_cerrando && suceso != LP_MN_FIN) {
        return;
    }
    const BOOL abre = suceso == LP_MN_BOTON || suceso == LP_MN_PEDIR;
    if (self.presentedViewController != nil && abre) {
        /* Lo que haya sacado WebKit por su cuenta: una lista para elegir, un archivo que subir. */
        [self.presentedViewController dismissViewControllerAnimated:NO completion:^{
            [self pasa:LP_MN_PEDIR];
        }];
        return;
    }
    if (abre && (_paso.fase == LP_MN_JUGANDO || _paso.fase == LP_MN_CONECTANDO || _paso.fase == LP_MN_AYUDA ||
                 _paso.fase == LP_MN_DICE || lp_mn_es_de_la_web(_paso.fase))) {
        [self mirar];
    }
    if (suceso == LP_MN_GUARDAR && (![self puedeGuardar] || ![_nube guardar:_capa.juego direccion:_paraGuardar])) {
        return;
    }
    const lp_mn_estado antes = _paso;
    _paso = lp_mn_sigue(_paso, suceso, clave);
    [LPSonido suena:lp_so_menu(&antes, &_paso, suceso)];
    if (lp_mn_es_de_la_web(antes.fase) && !lp_mn_es_de_la_web(_paso.fase)) {
        [self contestar:suceso == LP_MN_WEB_SI]; /* salga por donde salga */
    }
    if (antes.ayuda && !_paso.ayuda) {
        [LPTutorial yaSabeAbrirElMenu];
    }
    if (_paso.fase == LP_MN_SALIENDO) {
        if (antes.fase != LP_MN_SALIENDO) {
            [_espera fuera];
            [self salir];
        }
        return;
    }
    if (suceso == LP_MN_PAGINA_ATRAS && antes.fase == LP_MN_MENU) {
        [self paginaAntes];
    }
    if (lp_ep_corta(antes, _paso, _espera.hay)) {
        [self cerrarCirculo];
        return;
    }
    if (suceso == LP_MN_RECONECTAR && antes.fase == LP_MN_AVISO) {
        [self recargar];
    }
    if (_aviso != LP_T_NINGUNO && _paso.fase == LP_MN_JUGANDO) {
        const LPClave aviso = _aviso;
        _aviso = LP_T_NINGUNO;
        [self pasa:LP_MN_DECIR clave:aviso];
        return;
    }
    [self pintar];
}

/* Donde se había quedado, si llegó a haber algo. Hasta que se vea, es como al entrar: si falla, se dice otra vez. */
- (void)recargar {
    _hayPagina = NO;
    _pulsada = 0;
    if (_nube.pagina == nil && self.arriba.URL != nil) {
        [self.arriba reload];
    } else {
        _cargar(self);
    }
}

- (void)cerrarCirculo {
    _cerrando = YES;
    [self pintar];
    __weak LPWeb *yo = self;
    [_capa cerrarAntesDe:^{
        LPWeb *mia = yo;
        if (mia == nil || mia->_paso.fase != LP_MN_AVISO) {
            return;
        }
        [mia->_espera salirDe:mia.view luego:^{
            [yo circuloCerrado];
        }];
    }];
}

- (void)circuloCerrado {
    _cerrando = NO;
    if (_paso.fase == LP_MN_AVISO) {
        [self pintar];
    }
}

- (BOOL)puedeGuardar {
    return _paso.fase == LP_MN_MENU && (_paso.tarjetas & LP_MN_T_GUARDAR) != 0;
}

- (void)pintar {
    const lp_ep_vista todo = lp_ep_ver(_paso, _espera.hay, _espera.entrando, _cerrando);
    lp_mn_vista vista = todo.capa;
    if (lp_mn_es_de_la_web(_paso.fase)) {
        vista.mensaje = _dicho;
    }
    _espera.sola = todo.escena && !vista.visible;
    if (_cerrando) {
        /* la escena y la capa son del círculo */
    } else if (todo.escena) {
        [_espera ponerEn:self.view];
        [_espera avisar:todo.aviso];
    } else {
        [_espera quitar];
    }
    if (vista.mando) {
        [self quitarMando]; /* antes de tomarlo: que a la página no le llegue nada más */
        [_mandos tomar];
    }
    if (vista.visible) {
        if (_capa.superview == nil) {
            _capa.frame = self.view.bounds;
            [self.view addSubview:_capa];
        }
        [self.view bringSubviewToFront:_capa];
        _capa.velo = todo.aviso ? _espera.velo : nil;
        [_capa poner:vista];
    } else if (!_cerrando) {
        [_capa quitar];
    }
    if (!vista.mando) {
        [_mandos devolver];
        [self darMando];
    }
}

/* Se vuelve a donde se abrió; si se acaba de escribir la dirección, a los ajustes. */
- (void)salir {
    UINavigationController *navegacion = self.navigationController;
    NSArray<UIViewController *> *pila = navegacion.viewControllers;
    NSUInteger donde = [pila indexOfObject:self];
    if (navegacion == nil || donde == NSNotFound || donde == 0) {
        return;
    }
    donde--;
    if (donde > 0 && [pila[donde] isKindOfClass:[LPWebDireccion class]]) {
        donde--;
    }
    [_capa cerrarAntesDe:^{
        LPFundir(navegacion, 0, nil, ^{
            [navegacion popToViewController:pila[donde] animated:NO];
        });
    }];
}

@end
