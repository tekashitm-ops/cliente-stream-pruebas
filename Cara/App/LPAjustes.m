#import "LPAjustes.h"
#import "LPAjustesInforme.h"
#import "LPAjustesPasos.h"
#import "LPAjustesTextos.h"
#import "LPAjustesVista.h"
#import "LPBiblioteca.h"
#import "LPDemo.h"
#import "LPDireccion.h"
#import "LPLaboratorio.h"
#import "LPNubeCuenta.h"
#import "LPPiezas.h"
#import "LPReparto.h"
#import "LPSonido.h"
#import "LPSonidoPasos.h"
#import "LPUltimoBoton.h"
#import "LPWeb.h"
#import "LPWebDireccion.h"

#import "TemporarySettings.h"
#import "Utils.h"

#import <VideoToolbox/VideoToolbox.h>

#define LPPulsaAbajo @(-1)

/* Una resolución que se puede elegir. */
@interface LPResolucion : NSObject
@property (nonatomic, copy) NSString *titulo;
@property (nonatomic) NSInteger modo;
@property (nonatomic) NSInteger ancho;
@property (nonatomic) NSInteger alto;
@end

@implementation LPResolucion
@end

static LPResolucion *LPNuevaResolucion(NSString *titulo, NSInteger modo, NSInteger ancho, NSInteger alto) {
    LPResolucion *r = [[LPResolucion alloc] init];
    r.titulo = titulo;
    r.modo = modo;
    r.ancho = ancho;
    r.alto = alto;
    return r;
}

@implementation LPAjustes {
    id<LPPuente> _puente;
    NSArray<LPResolucion *> *_resoluciones;
    lp_aj_estado _estado;
    lp_aj_datos _datos;
    LPAjustesVista *_vista;
    LPAjustesInforme *_informe;
    lp_aj_sesion _sesion;
    NSArray<LPJuegoGuardado *> *_ocultos; /* los que se están enseñando, en su orden */
    LPUltimoBoton *_ultimo; /* TEMPORAL */
}

- (instancetype)initConPuente:(id<LPPuente>)puente {
    self = [super initWithNibName:nil bundle:nil];
    _puente = puente;
    _estado = lp_aj_empezar();
    _resoluciones = [self resolucionesEn:nil];
    _informe = [[LPAjustesInforme alloc] initFijo:[puente isKindOfClass:[LPDemo class]]];
    __weak LPAjustes *yo = self;
    _informe.alCambiar = ^{
        [yo repasar];
    };
    [self leer];
    return self;
}

+ (void)abrirSiSePideEn:(UINavigationController *)navegacion
                 puente:(id<LPPuente>)puente {
    NSUserDefaults *guardado = [NSUserDefaults standardUserDefaults];
    NSString *que = [guardado stringForKey:@"LPAjustes"];
    if (que == nil) {
        return;
    }
    /* Qué se toca, desde la portada; en «lista», al final, se pulsa abajo. */
    NSArray<NSNumber *> *tocar = @{ @"red": @[@0], @"estado": @[@0, @0], @"sistema": @[@1], @"informacion": @[@1, @1],
                                    @"accesibilidad": @[@2], @"cuenta": @[@3], @"olvidar": @[@3, @2],
                                    @"pantalla": @[@4], @"resolucion": @[@4, @1], @"datos": @[@4, @3],
                                    @"lista": @[@4, @3, LPPulsaAbajo], @"dialogo": @[@4, @1, @3],
                                    @"mando": @[@5], @"sonido": @[@6], @"nube": @[@7],
                                    @"nube-juego": @[@7, @3],
                                    @"licencias": @[@8] }[que] ?: @[];
    LPAjustes *ajustes = [[LPAjustes alloc] initConPuente:puente];
    [navegacion pushViewController:ajustes animated:NO];
    const NSUInteger seguidos = tocar.count > 0 && [guardado stringForKey:@"LPLaboratorio"] != nil ? tocar.count - 1
                                                                                                   : tocar.count;
    for (NSUInteger i = 0; i < seguidos; i++) {
        [ajustes dar:tocar[i]];
    }
    if (seguidos < tocar.count) {
        [[NSNotificationCenter defaultCenter] addObserverForName:LPLaboratorioRelojParado object:nil queue:nil
                                                      usingBlock:^(NSNotification *aviso) {
            [ajustes dar:tocar.lastObject];
        }];
    }
}

- (void)dar:(NSNumber *)que {
    if ([que isEqual:LPPulsaAbajo]) {
        [self boton:LPBotonAbajo];
    } else {
        [self tocar:que.unsignedIntegerValue];
    }
}

#pragma mark - Lo que hay guardado

/* Las mismas de la pantalla original; la personalizada, solo si ya había una guardada. */
- (NSArray<LPResolucion *> *)resolucionesEn:(UIWindow *)ventana {
    NSMutableArray<LPResolucion *> *todas = [[NSMutableArray alloc] init];
    [todas addObject:LPNuevaResolucion(@"360p", RESOLUTION_MODE_FIXED, 640, 360)];
    [todas addObject:LPNuevaResolucion(@"720p", RESOLUTION_MODE_FIXED, 1280, 720)];
    [todas addObject:LPNuevaResolucion(@"1080p", RESOLUTION_MODE_FIXED, 1920, 1080)];
    /* La demostración la enseña siempre: el simulador no descodifica. */
    if (VTIsHardwareDecodeSupported(kCMVideoCodecType_HEVC) || [_puente isKindOfClass:[LPDemo class]]) {
        [todas addObject:LPNuevaResolucion(@"4K", RESOLUTION_MODE_FIXED, 3840, 2160)];
    }
    CGSize segura = [Utils getDisplayResolutionForWindow:ventana safeArea:YES];
    CGSize entera = [Utils getDisplayResolutionForWindow:ventana safeArea:NO];
    [todas addObject:LPNuevaResolucion(@LP_AJ_T_ZONA_SEGURA, RESOLUTION_MODE_SAFE_AREA, segura.width, segura.height)];
    [todas addObject:LPNuevaResolucion(@LP_AJ_T_ENTERA, RESOLUTION_MODE_FULL, entera.width, entera.height)];

    LPCalidad *calidad = [_puente calidad];
    if ([self indiceDe:calidad en:todas] == NSNotFound) {
        NSString *titulo = [NSString stringWithFormat:@"%@ %ld×%ld", @LP_AJ_T_PERSONALIZADA,
                            (long)calidad.ancho, (long)calidad.alto];
        [todas addObject:LPNuevaResolucion(titulo, RESOLUTION_MODE_FIXED, calidad.ancho, calidad.alto)];
    }
    return todas;
}

- (NSUInteger)indiceDe:(LPCalidad *)calidad en:(NSArray<LPResolucion *> *)todas {
    for (NSUInteger i = 0; i < todas.count; i++) {
        LPResolucion *r = todas[i];
        if (r.modo == calidad.modoResolucion &&
            (r.modo != RESOLUTION_MODE_FIXED || (r.ancho == calidad.ancho && r.alto == calidad.alto))) {
            return i;
        }
    }
    return NSNotFound;
}

/* 120 solo si la pantalla pasa de 60. */
- (NSArray<NSNumber *> *)fluideces {
    UIScreen *pantalla = self.viewIfLoaded.window.windowScene.screen ?: [UIScreen mainScreen];
    return pantalla.maximumFramesPerSecond > 62 ? @[@30, @60, @120] : @[@30, @60];
}

- (void)leer {
    LPCalidad *calidad = [_puente calidad];
    NSArray<NSNumber *> *fluideces = [self fluideces];
    const NSUInteger elegida = [self indiceDe:calidad en:_resoluciones];
    _datos = (lp_aj_datos){ .resolucion = elegida == NSNotFound ? LP_AJ_NINGUNA : elegida, .de_4k = LP_AJ_NINGUNA };
    for (LPResolucion *r in _resoluciones) {
        if (_datos.resoluciones_n == LP_AJ_RESOLUCIONES) {
            break;
        }
        if (r.modo == RESOLUTION_MODE_FIXED && r.alto == 2160) {
            _datos.de_4k = _datos.resoluciones_n;
        }
        strlcpy(_datos.resoluciones[_datos.resoluciones_n++], r.titulo.UTF8String, LP_AJ_LARGO);
    }
    for (NSNumber *fps in fluideces) {
        if (_datos.fluideces_n < LP_AJ_FLUIDECES) {
            _datos.fluideces[_datos.fluideces_n++] = fps.intValue;
        }
    }
    _datos.fps = (int)calidad.fps;
    _datos.kbps = (int)calidad.kbps;
    _datos.brillo = UIScreen.mainScreen.brightness;

    const lp_estado estado = [_puente estado];
    _datos.jugando = _alSalir != nil;
    _datos.hay_pc = estado.hay_pc;
    _datos.pc = estado.pc;
    lp_aj_copiar(_datos.pc_nombre, [_puente nombrePC].UTF8String);
    lp_aj_copiar(_datos.pc_direccion, [_puente direccionPC].UTF8String);
    _datos.de_nube = (int)[[self navegacion] juegosDeNube];
    const lp_wb_lista *nube = [[self navegacion] nube].lista;
    for (size_t i = 0; nube != NULL && i < nube->n && i < LP_AJ_WEB; i++) {
        lp_aj_copiar(_datos.web[_datos.web_n++], nube->juegos[i].nombre);
    }
    if (nube != NULL && nube->portada[0] != '\0') {
        char sitio[LP_WB_NOMBRE];
        lp_wb_sitio(nube->portada, sitio);
        lp_aj_copiar(_datos.web_sitio, sitio);
    }
    _datos.web_sesion = _sesion;
    _ocultos = [[self navegacion] juegosOcultos];
    for (LPJuegoGuardado *juego in _ocultos) {
        if (_datos.ocultos_n < LP_AJ_FILAS) {
            lp_aj_copiar(_datos.ocultos[_datos.ocultos_n++], juego.nombre.UTF8String);
        }
    }
    if (nube != NULL && _estado.pila[_estado.n - 1].pagina == LP_AJ_NUBE_CUENTA) { /* al llavero, solo si se va a ver */
        _datos.web_correo = [LPNubeCuenta correo] != nil;
        _datos.web_clave = [LPNubeCuenta clave] != nil;
        _datos.web_entra = [LPNubeCuenta entraSola];
    }
    [_informe ponerEn:&_datos];
    /* TEMPORAL */
    NSArray<NSString *> *ultimos = _ultimo.ultimos;
    for (NSUInteger i = 0; i < ultimos.count && i < 3; i++) {
        lp_aj_copiar(_datos.botones[i], ultimos[i].UTF8String);
    }
}

/* nil si aún no se ha puesto en ella. */
- (UINavigationController<LPAjustesPC> *)navegacion {
    UINavigationController *navegacion = self.navigationController;
    return [navegacion conformsToProtocol:@protocol(LPAjustesPC)] ? (UINavigationController<LPAjustesPC> *)navegacion : nil;
}

/* Como la pantalla original: otra resolución u otra fluidez recalculan los datos. Elegir la misma no los toca. */
- (void)cumplir:(lp_aj_orden)orden {
    LPCalidad *calidad = [_puente calidad];
    if (orden.que == LP_AJ_WEB_ANADIR || orden.que == LP_AJ_WEB_ABRIR || orden.que == LP_AJ_WEB_PEGAR) {
        _sesion = LP_AJ_SESION_SIN; /* ahí se puede volver a entrar */
    }
    switch (orden.que) {
        case LP_AJ_PONER_RESOLUCION: {
            if (orden.indice >= _resoluciones.count || orden.indice == _datos.resolucion) {
                return;
            }
            LPResolucion *r = _resoluciones[orden.indice];
            calidad.modoResolucion = r.modo;
            calidad.ancho = r.ancho;
            calidad.alto = r.alto;
            calidad.kbps = lp_aj_kbps_por_defecto((int)calidad.ancho, (int)calidad.alto, (int)calidad.fps);
            [_puente guardarCalidad:calidad];
            break;
        }
        case LP_AJ_PONER_FLUIDEZ:
            if (orden.indice >= _datos.fluideces_n || _datos.fluideces[orden.indice] == calidad.fps) {
                return;
            }
            calidad.fps = _datos.fluideces[orden.indice];
            calidad.kbps = lp_aj_kbps_por_defecto((int)calidad.ancho, (int)calidad.alto, (int)calidad.fps);
            [_puente guardarCalidad:calidad];
            break;
        case LP_AJ_PONER_DATOS:
            calidad.kbps = lp_aj_kbps[orden.indice];
            [_puente guardarCalidad:calidad];
            break;
        case LP_AJ_PONER_BRILLO:
            UIScreen.mainScreen.brightness = orden.valor;
            break;
        case LP_AJ_EMPAREJAR:
        case LP_AJ_EMPAREJAR_OTRO:
            [[self navegacion] emparejarPC:orden.que == LP_AJ_EMPAREJAR_OTRO];
            break;
        case LP_AJ_DIRECCION:
            [[self navegacion] pushViewController:[[LPDireccion alloc] initConPuente:_puente] animated:YES];
            break;
        case LP_AJ_OLVIDAR:
            [[self navegacion] olvidarPC];
            break;
        case LP_AJ_WEB_ANADIR:
        case LP_AJ_WEB_DIRECCION: {
            LPNube *nube = [[self navegacion] nube];
            if (orden.que == LP_AJ_WEB_ANADIR && nube.lista->portada[0] != '\0') {
                [LPWeb abrir:0 deNube:nube en:[self navegacion]];
            } else if (nube != nil) {
                [[self navegacion] pushViewController:[[LPWebDireccion alloc] initConNube:nube] animated:YES];
            }
            break;
        }
        case LP_AJ_WEB_PEGAR: {
            LPNube *nube = [[self navegacion] nube];
            uint32_t numero = 0;
            if (nube == nil) {
                break;
            }
            const lp_wb_pegado que = [LPWebDireccion pegarEn:nube navegacion:[self navegacion] numero:&numero];
            if (que == LP_WB_P_JUEGO) {
                [self enfocar:numero]; /* se ve ya en la lista */
            } else if (que != LP_WB_P_OTRA) {
                [[self navegacion] pushViewController:[[LPWebDireccion alloc] initConNube:nube pegado:que] animated:YES];
            }
            break;
        }
        case LP_AJ_WEB_CORREO:
        case LP_AJ_WEB_CLAVE:
            [[self navegacion] pushViewController:[[LPWebDireccion alloc] initParaClave:orden.que == LP_AJ_WEB_CLAVE]
                                         animated:YES];
            break;
        case LP_AJ_WEB_ENTRAR:
            [LPNubeCuenta entrarSola:![LPNubeCuenta entraSola]];
            break;
        case LP_AJ_WEB_OLVIDAR:
            [LPNubeCuenta borrar];
            break;
        case LP_AJ_WEB_ABRIR:
        case LP_AJ_WEB_QUITAR: {
            LPNube *nube = [[self navegacion] nube];
            if (nube == nil || orden.indice >= nube.lista->n) {
                break;
            }
            const uint32_t numero = nube.lista->juegos[orden.indice].numero;
            if (orden.que == LP_AJ_WEB_QUITAR) {
                [nube quitar:numero];
            } else {
                [LPWeb abrir:numero deNube:nube en:[self navegacion]];
            }
            break;
        }
        case LP_AJ_WEB_CERRAR: {
            __weak LPAjustes *yo = self;
            _sesion = LP_AJ_SESION_CERRANDO;
            [LPNubeCuenta entrarSola:NO]; /* si no, el siguiente juego volvería a entrar */
            [LPWeb olvidarSesiones:^{
                [yo sesionCerrada];
            }];
            break;
        }
        case LP_AJ_MOSTRAR:
            if (orden.indice < _ocultos.count) {
                [[self navegacion] mostrarJuego:_ocultos[orden.indice].numero];
            }
            break;
        case LP_AJ_APAGAR:
            [[self navegacion] apagar];
            break;
        case LP_AJ_SALIR:
        case LP_AJ_NADA:
            break;
    }
}

- (void)enfocar:(uint32_t)numero {
    const lp_wb_lista *lista = [[self navegacion] nube].lista;
    [self leer];
    for (size_t i = 0; i < lista->n; i++) {
        if (lista->juegos[i].numero == numero) {
            lp_aj_enfocar_guardado(&_estado, &_datos, i);
        }
    }
}

- (void)sesionCerrada {
    if (_sesion == LP_AJ_SESION_CERRANDO) {
        _sesion = LP_AJ_SESION_CERRADA;
        [self repasar];
    }
}

#pragma mark - Lo que se pulsa y se toca

- (void)pasa:(lp_aj_orden)orden desde:(lp_aj_estado)antes {
    if (orden.que == LP_AJ_SALIR) {
        if (_alSalir != nil) {
            _alSalir();
        } else {
            UINavigationController *navegacion = self.navigationController;
            LPFundir(navegacion, 0, nil, ^{
                [navegacion popViewControllerAnimated:NO];
            });
        }
        return;
    }
    [self cumplir:orden];
    if (orden.que == LP_AJ_PONER_BRILLO) {
        _datos.brillo = orden.valor; /* llega una por movimiento del dedo, y no cambia nada más: sin volver a leerlo todo */
    } else {
        [self leer];
    }
    lp_aj_vista ahora, vieja;
    lp_aj_ver(&_estado, &_datos, &ahora);
    const BOOL otra = _estado.n != antes.n;
    if (otra) {
        lp_aj_ver_la_que_se_va(&antes, &_datos, &vieja);
    }
    [_vista poner:&ahora vieja:otra ? &vieja : NULL];
}

- (void)pulsar:(lp_aj_boton)boton {
    const lp_aj_estado antes = _estado;
    const lp_aj_orden orden = lp_aj_pulsar(&_estado, &_datos, boton);
    [LPSonido suena:lp_so_ajustes(&antes, &_estado, orden, _datos.brillo, lp_so_como_ajustes(boton))];
    [self pasa:orden desde:antes];
}

- (void)tocar:(size_t)indice {
    const lp_aj_estado antes = _estado;
    const lp_aj_orden orden = lp_aj_tocar(&_estado, &_datos, indice);
    [LPSonido suena:lp_so_ajustes(&antes, &_estado, orden, _datos.brillo, LP_SO_AL_ACEPTAR)];
    [self pasa:orden desde:antes];
}

- (BOOL)atras {
    [self pulsar:LP_AJ_VOLVER]; /* desde la portada también: se sale fundiendo, y no como lo haría la navegación */
    return YES;
}

- (void)boton:(LPBoton)boton {
    const BOOL texto = _estado.pila[_estado.n - 1].pagina == LP_AJ_LICENCIAS;
    switch (boton) {
        case LPBotonArriba:    texto ? [_vista bajar:-1] : [self pulsar:LP_AJ_ARRIBA]; break;
        case LPBotonAbajo:     texto ? [_vista bajar:1] : [self pulsar:LP_AJ_ABAJO]; break;
        case LPBotonIzquierda: [self pulsar:LP_AJ_IZQUIERDA]; break;
        case LPBotonDerecha:   [self pulsar:LP_AJ_DERECHA]; break;
        case LPBotonAceptar:   [self pulsar:LP_AJ_ACEPTAR]; break;
        case LPBotonVolver:    [self pulsar:LP_AJ_VOLVER]; break;
        case LPBotonAnterior:  [_vista bajarPagina:-1]; break;
        case LPBotonSiguiente: [_vista bajarPagina:1]; break;
    }
}

#pragma mark - La pantalla

- (void)loadView {
    _vista = [[LPAjustesVista alloc] initWithFrame:UIScreen.mainScreen.bounds];
    __weak LPAjustes *yo = self;
    _vista.alTocar = ^(size_t indice) {
        [yo tocar:indice];
    };
    _vista.alVolver = ^{
        [yo pulsar:LP_AJ_VOLVER];
    };
    _vista.alBrillo = ^(double valor) {
        LPAjustes *ajustes = yo;
        if (ajustes != nil) {
            [LPSonido suena:lp_so_barra(ajustes->_datos.brillo, valor)];
            [ajustes pasa:(lp_aj_orden){ LP_AJ_PONER_BRILLO, 0, valor } desde:ajustes->_estado];
        }
    };
    self.view = _vista;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    [self pintar];
    NSNotificationCenter *centro = [NSNotificationCenter defaultCenter];
    [centro addObserver:self selector:@selector(otroBrillo) name:UIScreenBrightnessDidChangeNotification object:nil];
    [centro addObserver:self selector:@selector(repasar) name:LPEstadoCambiado object:nil];
    [centro addObserver:self selector:@selector(tapar) name:UIApplicationDidEnterBackgroundNotification object:nil];
    [centro addObserver:self selector:@selector(destapar) name:UIApplicationWillEnterForegroundNotification object:nil];
}

/* La rayita de iOS, como jugando: en la Portal no hay. */
- (BOOL)prefersHomeIndicatorAutoHidden {
    return YES;
}

/* iOS guarda una foto de la pantalla al pasar al fondo: las direcciones no salen en ella. */
- (void)tapar {
    switch (_estado.pila[_estado.n - 1].pagina) {
        case LP_AJ_RED:
        case LP_AJ_RED_ESTADO:
        case LP_AJ_SISTEMA_INFO:
        case LP_AJ_NUBE:
        case LP_AJ_NUBE_JUEGO:
        case LP_AJ_NUBE_CUENTA:
            _vista.hidden = YES;
            break;
        default:
            break;
    }
}

- (void)destapar {
    _vista.hidden = NO;
}

/* Ha cambiado el PC, la red, el mando o el sonido. Con otra pantalla encima se mira al volver. */
- (void)repasar {
    if (self.viewIfLoaded.window != nil) {
        [self pintar];
    }
}

/* Desde fuera (el centro de control). Lo que se ha puesto aquí ya está pintado. */
- (void)otroBrillo {
    if (fabs(UIScreen.mainScreen.brightness - _datos.brillo) > 0.01) {
        [self pintar];
    }
}

/* Lo de ahora, sin moverse de página. */
- (void)pintar {
    lp_aj_vista ahora;
    [self leer];
    lp_aj_ver(&_estado, &_datos, &ahora);
    [_vista poner:&ahora vieja:NULL];
}

/* Ya con ventana: las resoluciones de pantalla dependen de ella. */
- (void)viewDidAppear:(BOOL)animada {
    [super viewDidAppear:animada];
    [_informe empezar];
    if (_ultimo == nil) { /* TEMPORAL */
        _ultimo = [[LPUltimoBoton alloc] init];
        __weak LPAjustes *yo = self;
        _ultimo.alCambiar = ^{
            [yo botonPulsado];
        };
    }
    [_ultimo empezar];
    _resoluciones = [self resolucionesEn:self.view.window];
    [self pintar];
}

- (void)viewDidDisappear:(BOOL)animada {
    [super viewDidDisappear:animada];
    [_informe parar];
    [_ultimo parar]; /* TEMPORAL */
}

/* TEMPORAL: solo su página cambia con cada botón. */
- (void)botonPulsado {
    if (_estado.pila[_estado.n - 1].pagina == LP_AJ_MANDO) {
        [self repasar];
    }
}

#pragma mark - Para la autoprueba

/* El nombre de esa casilla es de la piel, y lo que se apunta es igual con las dos. */
static NSString *LPNombreDeFila(const lp_aj_fila *fila) {
    return fila->tipo == LP_AJ_CASILLA && fila->icono == LP_AJ_I_SONIDO ? @"(sonido)" : @(fila->nombre);
}

- (NSString *)titulo {
    lp_aj_vista vista;
    lp_aj_ver(&_estado, &_datos, &vista);
    return @(vista.pregunta ? vista.pregunta_titulo : vista.titulo);
}

- (NSString *)mensaje {
    lp_aj_vista vista;
    lp_aj_ver(&_estado, &_datos, &vista);
    return vista.pregunta ? @(vista.pregunta_texto) : nil;
}

- (NSArray<NSString *> *)botones {
    lp_aj_vista vista;
    lp_aj_ver(&_estado, &_datos, &vista);
    return vista.pregunta ? @[@(vista.pregunta_no), @(vista.pregunta_si)] : @[];
}

- (NSArray<NSString *> *)filas {
    lp_aj_vista vista;
    lp_aj_ver(&_estado, &_datos, &vista);
    NSMutableArray<NSString *> *filas = [NSMutableArray array];
    for (size_t i = 0; i < vista.n; i++) {
        const lp_aj_fila *f = &vista.filas[i];
        NSString *valor = f->tipo == LP_AJ_OPCION ? (f->puesto ? @"sí" : @"no") : @(f->valor);
        NSString *nombre = LPNombreDeFila(f);
        [filas addObject:valor.length == 0 ? nombre : [NSString stringWithFormat:@"%@: %@", nombre, valor]];
    }
    return filas;
}

@end
