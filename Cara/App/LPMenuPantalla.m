#import "LPMenuPantalla.h"
#import "LPAjustes.h"
#import "LPAjustesEstadisticas.h"
#import "LPAsoma.h"
#import "LPEsperaPasos.h"
#import "LPMenu.h"
#import "LPMenuEntradas.h"
#import "LPMenuMando.h"
#import "LPMenuOriginal.h"
#import "LPMenuRed.h"
#import "LPPiezas.h"
#import "LPSonido.h"
#import "LPSonidoPasos.h"
#import "LPTutorial.h"

#import "ControllerSupport.h"
#import "StreamManager.h"
#import "TemporarySettings.h"

#include <Limelight.h>

/* Lo mismo que pide el original para salir (MIN_EXIT_SWIPE_DISTANCE). */
static const CGFloat LPBordeMinimo = 100;

/* Los dos avisos del original que salen encima del vídeo. */
static NSString * const LPAvisoLenta = @"Slow connection to PC\nReduce your bitrate";
static NSString * const LPAvisoMala = @"Poor connection to PC";

/* Bytes. Las estadísticas son cuatro líneas: no llegan a la mitad. */
enum { LPLargoEstadisticas = 1024 };

static BOOL LPRedCortada(unsigned int resultado) {
    return resultado != 0 && resultado != ML_TEST_RESULT_INCONCLUSIVE;
}

@implementation LPMenuPantalla {
    lp_mn_estado _paso;
    LPMenu *_capa;
    LPMenuMando *_mandos;
    LPMenuEntradas *_entradas; /* lo que no es el mando: ratón, teclado y giroscopio */
    LPAjustes *_ajustes; /* encima del juego, mientras se miran */
    __weak UIView *_negro; /* mientras entran, lo que apaga el juego y el menú */
    LPMenuRed *_red;     /* el estado de la red, si está encendido */
    LPAsomaBarra *_barra; /* la de estado, al tocar */
    BOOL _tomado; /* el mando es del menú */
    BOOL _vuelto; /* ya se ha pedido volver a Inicio */
    BOOL _cerrando; /* se ha cortado: el círculo se cierra, y después sale el aviso */
}

@synthesize espera = _espera;

- (instancetype)init {
    self = [super init];
    _paso = lp_mn_empezar();
    _paso.ayuda = ![LPTutorial sabeAbrirElMenu]; /* si no hizo el tutorial, o salió de él sin abrir el menú */
    return self;
}

- (LPClave)motivo {
    return _paso.error;
}

- (void)viewDidLoad {
    [super viewDidLoad]; /* ya arranca la conexión; sus avisos llegan después, por la cola principal */
    LPCalidad *calidad = [self.puente calidad];
    _paso.puesta = lp_mn_cual(calidad.modoResolucion == 0, (int)calidad.ancho, (int)calidad.alto, (int)calidad.fps,
                              (int)calidad.kbps);
    _paso.red = [LPAjustesEstadisticas activasCon:self.puente];
    [(TemporarySettings *)[self valueForKey:@"settings"] setStatsOverlay:NO]; /* las suyas, no: van las nuestras */
    /* Sus textos en inglés: el original no los quita hasta avisar de la conexión, y la primera imagen, que
     * es cuando se va nuestra tapa, puede llegar antes. */
    for (NSString *texto in @[@"stageLabel", @"tipLabel"]) {
        [[self valueForKey:texto] setHidden:YES];
    }

    __weak LPMenuPantalla *yo = self;
    _capa = [[LPMenu alloc] initConMarco:self.view.bounds alElegir:^(lp_mn_suceso suceso) {
        [yo pasa:suceso];
    }];
    _capa.juego = self.streamConfig.appName;
    _capa.pc = self.pc;
    _capa.caratula = self.caratula != nil ? [UIImage imageWithContentsOfFile:self.caratula] : nil;
    _espera = _espera ?: [[LPEspera alloc] initConEscena:nil];
    _espera.menu = _capa;
    _espera.alSalir = ^{
        [yo pasa:LP_MN_ATRAS]; /* antes de que haya imagen, es salir */
    };
    _mandos = [[LPMenuMando alloc] initConDestino:_espera alPulsarCentral:^{
        [yo pasa:LP_MN_BOTON];
    } alCombinar:^{
        [yo pasa:LP_MN_PEDIR];
    }];
    _entradas = [[LPMenuEntradas alloc] initConPantalla:self.view juego:[self valueForKey:@"streamView"]
                                                alPedir:^(uint16_t mando, uint8_t sensor, uint16_t hz) {
        [yo sensor:sensor mando:mando hz:hz];
    }];
    _barra = [[LPAsomaBarra alloc] initEn:self.view puede:^BOOL{
        return [yo jugandoSinNada];
    }];
    [self pintar];
}

/* Con imagen y sin nada nuestro encima: ahí un toque hace asomar la barra de estado. */
- (BOOL)jugandoSinNada {
    return _paso.imagen && !_tomado && _capa.superview == nil && _ajustes == nil && !_espera.puesta && !_vuelto;
}

/* Ya en la ventana, con su medida y su zona segura, y antes de que se vea: el paso desde Inicio no se nota. */
- (void)viewIsAppearing:(BOOL)animada {
    [super viewIsAppearing:animada];
    if (_paso.fase != LP_MN_SALIENDO) {
        [self pintar];
    }
    if (_tomado) {
        [_entradas tomar]; /* el teclado solo se puede quitar ya en la ventana */
    }
}

- (void)willMoveToParentViewController:(UIViewController *)padre {
    if (padre == nil) {
        _paso = lp_mn_sigue(_paso, LP_MN_FIN, LP_T_NINGUNO);
        [_mandos acabar];
        [_entradas acabar];
        [_red quitar];
        _red = nil;
        [_barra quitar];
    }
    [super willMoveToParentViewController:padre];
}

#pragma mark - Pasos

- (void)pasa:(lp_mn_suceso)suceso {
    [self pasa:suceso clave:LP_T_NINGUNO];
}

- (void)pasa:(lp_mn_suceso)suceso clave:(LPClave)clave {
    if (_cerrando && suceso != LP_MN_FIN) {
        return; /* lo que se pulse, o los fallos que traiga el primero */
    }
    lp_mn_estado antes = _paso;
    BOOL ayuda = _paso.ayuda;
    _paso = lp_mn_sigue(_paso, suceso, clave);
    [LPSonido suena:lp_so_menu(&antes, &_paso, suceso)];
    if (ayuda && !_paso.ayuda) {
        [LPTutorial yaSabeAbrirElMenu];
    }
    if (_paso.red != antes.red) {
        [LPAjustesEstadisticas poner:_paso.red con:self.puente];
    }
    if (_paso.fase == LP_MN_AVISO) {
        [_espera fuera]; /* de aquí solo se puede volver, y sin círculo que dé tiempo */
    }
    if (lp_ep_corta(antes, _paso, _espera.hay) && !_vuelto) {
        [self cerrarCirculo];
        return;
    }
    if (_paso.fase != LP_MN_SALIENDO) {
        [self pintar];
        return;
    }
    if (antes.fase == LP_MN_SALIENDO) {
        return;
    }
    UINavigationController *navegacion = self.navigationController;
    if (suceso == LP_MN_CERRAR && [navegacion conformsToProtocol:@protocol(LPMenuCierre)]) {
        [(id<LPMenuCierre>)navegacion cerrarJuegoAlVolver];
    }
    if (suceso == LP_MN_APLICAR && [navegacion conformsToProtocol:@protocol(LPMenuCierre)]) {
        [self guardarResolucion:antes.marcada];
        [(id<LPMenuCierre>)navegacion entrarAlVolver];
    }
    if (suceso == LP_MN_RECONECTAR && [navegacion conformsToProtocol:@protocol(LPMenuCierre)]) {
        [(id<LPMenuCierre>)navegacion entrarAlVolver];
    }
    [self ponerAjustes];
    [self ponerRed];
    /* Primero se va el menú, después se cierra el círculo y después el juego. Si entretanto la app
     * se va al fondo, ya se habrá vuelto. */
    __weak LPMenuPantalla *yo = self;
    dispatch_block_t volver = ^{
        LPMenuPantalla *pantalla = yo;
        if (pantalla != nil && !pantalla->_vuelto) {
            [pantalla returnToMainFrame];
        }
    };
    BOOL porElOrbe = lp_ep_sale(antes, _espera.hay);
    [_capa cerrarAntesDe:^{
        LPMenuPantalla *pantalla = yo;
        if (porElOrbe && pantalla != nil && !pantalla->_vuelto) {
            [pantalla->_espera salirDe:pantalla.view luego:volver];
        } else {
            volver();
        }
    }];
}

/* Como en la fuente (D1, 1:04-1:07): el juego se encoge hasta el orbe, lo mismo que al salir, y cuando saldría la pantalla
 * de antes sale además el aviso. */
- (void)cerrarCirculo {
    _cerrando = YES;
    [self pintar]; /* el mando ya no es del juego */
    __weak LPMenuPantalla *yo = self;
    [_capa cerrarAntesDe:^{
        LPMenuPantalla *pantalla = yo;
        if (pantalla == nil || pantalla->_vuelto) {
            return;
        }
        [pantalla->_espera salirDe:pantalla.view luego:^{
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

/* La resolución no se puede cambiar con la imagen en marcha: se guarda y se vuelve a entrar. */
- (void)guardarResolucion:(lp_mn_resolucion)cual {
    LPCalidad *calidad = [self.puente calidad];
    calidad.modoResolucion = 0;
    calidad.ancho = LP_MN_ANCHO;
    calidad.alto = LP_MN_ALTO;
    calidad.kbps = lp_mn_kbps(cual, (int)calidad.fps);
    [self.puente guardarCalidad:calidad];
}

/* Los ajustes van encima y no en la navegación: empujarlos sería dejar el juego. */
- (void)ponerAjustes {
    const BOOL toca = _paso.fase == LP_MN_AJUSTANDO;
    if (toca == (_ajustes != nil)) {
        return;
    }
    if (toca) {
        __weak LPMenuPantalla *yo = self;
        _ajustes = [[LPAjustes alloc] initConPuente:self.puente];
        _ajustes.alSalir = ^{
            [yo pasa:LP_MN_ATRAS];
        };
        [self addChildViewController:_ajustes];
        _ajustes.view.frame = self.view.bounds;
        _ajustes.view.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        [self.view addSubview:_ajustes.view];
        [_ajustes didMoveToParentViewController:self];
        __weak LPAjustes *puestos = _ajustes;
        _negro = LPOscurecerY(_ajustes.view, ^{
            [yo ajustesPuestos:puestos];
        });
        _espera.menu = _ajustes;
    } else {
        [_ajustes willMoveToParentViewController:nil];
        LPApagar(_ajustes.view, 0, nil); /* [APROX] ninguna fuente los deja jugando: como fuera del juego */
        if (_negro != nil) {
            LPApagar(_negro, 0, nil);
            _negro = nil;
        }
        [_ajustes removeFromParentViewController];
        _ajustes = nil;
        _espera.menu = _capa;
    }
}

/* Ya enteros. El menú, que se ha apagado con el juego sin moverse, se quita ahora que no se ve. */
- (void)ajustesPuestos:(LPAjustes *)puestos {
    if (puestos == nil || _ajustes != puestos) {
        return; /* se han dejado antes: lo suyo se está yendo */
    }
    [_capa quitarYa];
    [_negro removeFromSuperview];
    puestos.view.userInteractionEnabled = YES;
}

- (void)ajustesDelante {
    if (_ajustes == nil) {
        return;
    }
    if (_negro != nil) {
        [self.view bringSubviewToFront:_negro];
    }
    [self.view bringSubviewToFront:_ajustes.view];
}

/* Encima del juego y debajo de todo lo demás. Apagado no hay ni vista ni reloj. */
- (void)ponerRed {
    const BOOL toca = _paso.red && _paso.imagen && _paso.fase != LP_MN_AVISO && _paso.fase != LP_MN_SALIENDO;
    if (toca == (_red != nil)) {
        return;
    }
    if (toca) {
        __weak LPMenuPantalla *yo = self;
        _red = [[LPMenuRed alloc] initConDatos:^lp_me_red_datos {
            return [yo datosDeLaRed];
        }];
        _red.frame = self.view.bounds;
        [self.view addSubview:_red];
        [_espera delante];
    } else {
        [_red quitar];
        _red = nil;
    }
}

- (lp_me_red_datos)datosDeLaRed {
    lp_me_red_datos datos = { .alto = self.streamConfig.height, .retraso = -1, .perdida = -1 };
    StreamManager *motor = [self valueForKey:@"streamMan"];
    Connection *conexion;
    @synchronized (motor) {
        conexion = [motor valueForKey:@"connection"];
    }
    video_stats_t video;
    if ([conexion getVideoStats:&video] && video.totalFrames > 0) {
        datos.perdida = 100.0 * video.networkDroppedFrames / video.totalFrames;
    }
    uint32_t retraso, variacion;
    if (LiGetEstimatedRttInfo(&retraso, &variacion)) {
        datos.retraso = (int)retraso;
    }
    return datos;
}

- (void)pintar {
    lp_ep_vista todo = lp_ep_ver(_paso, _espera.hay, _espera.entrando, _cerrando);
    lp_mn_vista vista = todo.capa;
    _espera.sola = todo.escena && !vista.visible && _paso.fase != LP_MN_AJUSTANDO;
    if (_cerrando) {
        /* la escena y la capa son del círculo */
    } else if (todo.escena) {
        [_espera ponerEn:self.view];
        [_espera avisar:todo.aviso];
    } else {
        [_espera quitar];
    }
    if (vista.visible) {
        [_barra quitar]; /* el menú trae la suya */
        _capa.velo = todo.aviso ? _espera.velo : nil;
        [_capa poner:vista];
        if (_capa.superview == nil) {
            _capa.frame = self.view.bounds;
            [self.view addSubview:_capa];
        }
    } else if (_cerrando) {
        /* igual */
    } else if (_paso.fase == LP_MN_AJUSTANDO) {
        /* se queda quieto debajo: lo quitan ellos (ajustesPuestos) */
    } else {
        [_capa quitar]; /* sale por su lado; el mando vuelve al juego ya */
    }
    [self ponerRed];
    if (_capa.superview != nil) {
        [self.view bringSubviewToFront:_capa];
    }
    [self ponerAjustes];
    [self ajustesDelante];
    if (vista.mando == _tomado) {
        return;
    }
    _tomado = vista.mando;
    if (_tomado) {
        [_mandos tomar]; /* antes de soltarlo todo: que no entre nada más */
        [_entradas tomar];
        [self soltarTodo];
    } else {
        [_mandos devolver];
        [_entradas devolver];
    }
}

/* El PC se quedaría con lo último que recibió: un stick a medias seguiría andando con el menú abierto. */
- (void)soltarTodo {
    ControllerSupport *soporte = [self valueForKey:@"controllerSupport"];
    NSDictionary *mandos = [soporte valueForKey:@"controllers"];
    for (Controller *mando in mandos.allValues) {
        [soporte updateButtonFlags:mando flags:0];
        [soporte updateLeftStick:mando x:0 y:0];
        [soporte updateRightStick:mando x:0 y:0];
        [soporte updateTriggers:mando left:0 right:0];
        [soporte updateFinished:mando];
    }
}

/* Con el menú abierto se le dice al motor que pare; al cerrarlo, lo que el PC pidió por última vez. */
- (void)sensor:(uint8_t)sensor mando:(uint16_t)mando hz:(uint16_t)hz {
    [super setMotionEventState:mando motionType:sensor reportRateHz:hz];
    if (hz == 0 && sensor == LI_MOTION_TYPE_GYRO) {
        LiSendControllerMotionEvent((uint8_t)mando, sensor, 0, 0, 0); /* o seguiría girando con el último valor */
    }
}

#pragma mark - Lo que hacía el original

- (void)setMotionEventState:(uint16_t)mando motionType:(uint8_t)sensor reportRateHz:(uint16_t)hz {
    if ([_entradas pideMando:mando sensor:sensor hz:hz]) {
        [super setMotionEventState:mando motionType:sensor reportRateHz:hz];
    }
}

/* También se llega aquí al irse la app al fondo y tras 60 s sin usarla. */
- (void)returnToMainFrame {
    _vuelto = YES;
    _paso = lp_mn_sigue(_paso, LP_MN_FIN, LP_T_NINGUNO);
    [super returnToMainFrame];
}

- (void)streamExitRequested {
    [self pasa:LP_MN_PEDIR];
}

- (void)edgeSwiped:(UIScreenEdgePanGestureRecognizer *)gesto {
    if (gesto.state == UIGestureRecognizerStateEnded &&
        [gesto translationInView:self.view].x >= LPBordeMinimo) {
        if (_ajustes == nil) { /* en los ajustes no hace nada: en la fuente no se vuelve deslizando */
            [self pasa:LP_MN_PEDIR];
        }
    }
}

- (void)stageStarting:(const char *)etapa {
    [self pasa:LP_MN_ETAPA clave:lp_traducir_etapa(etapa)];
}

- (void)videoContentShown {
    [super videoContentShown];
    if (lp_ep_entra(_paso, _espera.hay)) {
        [_espera entrar:^{}]; /* al acabar se quita ella sola */
    }
    [self pasa:LP_MN_IMAGEN];
    if (!_espera.entrando && _paso.fase != LP_MN_AVISO && _paso.fase != LP_MN_SALIENDO) {
        [_espera dentro];
    }
}

- (void)updateOverlayText:(NSString *)texto {
    if ([texto isEqualToString:LPAvisoLenta] || [texto isEqualToString:LPAvisoMala]) {
        texto = @(lp_texto(LP_T_ERR_RED_LENTA));
    } else if (texto != nil) {
        char nuestro[LPLargoEstadisticas];
        if (lp_traducir_estadisticas(texto.UTF8String, nuestro, sizeof nuestro)) {
            texto = @(nuestro);
        }
    }
    [super updateOverlayText:texto];
    [_espera delante]; /* como antes la tapa: sus letras salen con la imagen */
    if (_capa.superview != nil) {
        [self.view bringSubviewToFront:_capa];
    }
    [self ajustesDelante];
}

/* Sin «super»: sus avisos salen en inglés, con nombres de fuera y un botón que abre el navegador. */
- (void)fallo:(LPClave)clave {
    [UIApplication sharedApplication].idleTimerDisabled = NO;
    [self pasa:clave == LP_T_NINGUNO ? LP_MN_ACABA : LP_MN_FALLO clave:clave];
}

- (void)stageFailed:(const char *)etapa withError:(int)codigo portTestFlags:(int)puertos
    portTestResults:(unsigned int)resultado {
    [self fallo:lp_traducir_fallo_etapa(etapa, puertos != 0, LPRedCortada(resultado))];
}

- (void)launchFailed:(NSString *)mensaje {
    [self fallo:lp_error_lanzar([mensaje UTF8String])];
}

- (void)connectionTerminated:(int)codigo portTestResults:(unsigned int)resultado {
    [self fallo:lp_traducir_terminacion(codigo, LPRedCortada(resultado))];
}

@end
