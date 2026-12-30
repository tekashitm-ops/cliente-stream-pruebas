#import "LPDemo.h"
#import "LPEspera.h"
#import "LPOrbeAnimacion.h"

/* Todo inventado. El escritorio está siempre, como en un PC de verdad; detrás, 12 juegos. */
static const uint32_t LPDemoEscritorio = 100;
static NSString * const LPDemoNombres[] = {
    @"Escritorio",
    @"Aventura en la niebla",
    @"Bosque de cristal",
    @"Carrera lunar",
    @"Circuito nueve",
    @"Duelo de cometas (nube)",
    @"El faro del norte",
    @"Isla de las mareas",
    @"La torre naranja",
    @"Mina de cobre (nube)",
    @"Órbita cero",
    @"Ñandú veloz",
    @"Un nombre muy largo para ver cómo se corta en una casilla pequeña",
};
static const NSUInteger LPDemoCuantos = sizeof(LPDemoNombres) / sizeof(LPDemoNombres[0]);
static NSString * const LPDemoPIN = @"1234";
static NSString * const LPDemoPC = @"Mi PC";
static NSString * const LPDemoOtroPC = @"PC del salón";
static NSString * const LPDemoDireccion = @"192.0.2.10"; /* de las reservadas para ejemplos */
static NSString * const LPDemoOtraDireccion = @"192.0.2.11";

/* «-LPDemoOrbe entra» o «sale»: el paso al juego o la vuelta, con unas franjas haciendo de juego. */
static NSString *LPDemoOrbe(void) {
    return [[NSUserDefaults standardUserDefaults] stringForKey:@"LPDemoOrbe"];
}

/* Hace de pantalla de juego a la que nunca le llega la imagen: solo enseña la espera. */
@interface LPDemoJuego : UIViewController <LPEsperaPantalla>
@end

@implementation LPDemoJuego

@synthesize espera = _espera;

- (void)viewIsAppearing:(BOOL)animada {
    [super viewIsAppearing:animada];
    __weak LPDemoJuego *yo = self;
    _espera.alSalir = ^{
        [yo.navigationController popToRootViewControllerAnimated:YES];
    };
    if (LPDemoOrbe() != nil) {
        [self franjas];
    }
    [_espera ponerEn:self.view];
}

- (void)viewDidAppear:(BOOL)animada {
    [super viewDidAppear:animada];
    if (LPDemoOrbe() != nil) {
        [self moverOrbe];
    }
}

- (void)moverOrbe {
    __weak LPDemoJuego *yo = self;
    if (!LPOrbeAnimacion.lista) {
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC / 20), dispatch_get_main_queue(), ^{
            [yo moverOrbe];
        });
    } else if ([LPDemoOrbe() isEqualToString:@"entra"]) {
        [_espera entrar:^{}];
    } else if ([LPDemoOrbe() isEqualToString:@"sale"]) {
        [_espera salirDe:self.view luego:^{
            [yo.navigationController popToRootViewControllerAnimated:YES];
        }];
    }
}

/* Ocho de colores: se ve si el juego se mueve, se tapa o cambia de tamaño. */
- (void)franjas {
    for (NSUInteger i = 0; i < 8; i++) {
        CALayer *franja = [CALayer layer];
        CGFloat ancho = self.view.bounds.size.width / 8;
        franja.frame = CGRectMake(ancho * i, 0, ancho, self.view.bounds.size.height);
        franja.backgroundColor = [UIColor colorWithHue:i / 8.0 saturation:0.5 brightness:0.7 alpha:1].CGColor;
        [self.view.layer addSublayer:franja];
    }
}

@end

@implementation LPDemo {
    BOOL _sinPC;
    BOOL _emparejando;
    BOOL _cerrando;
    BOOL _es_otro;       /* el que se usa es el segundo */
    BOOL _buscandoOtro;
    BOOL _era_otro;      /* cómo estaba al empezar a buscarlo */
    LPDemoSituacion _antes;
    lp_aviso _aviso;
    LPCalidad *_calidad;
}

@synthesize avisos = _avisos;

+ (LPDemoSituacion)situacionDeNombre:(NSString *)nombre {
    if ([nombre isEqualToString:@"apagado"]) {
        return LPDemoApagado;
    }
    if ([nombre isEqualToString:@"sinemparejar"]) {
        return LPDemoSinEmparejar;
    }
    return [nombre isEqualToString:@"jugando"] ? LPDemoJugando : LPDemoListo;
}

- (instancetype)initConSituacion:(LPDemoSituacion)situacion {
    self = [super init];
    _situacion = situacion;
    if (LPDemoOrbe() != nil) {
        [LPOrbeAnimacion preparar]; /* aquí no hay una conexión que dé tiempo a pintarlo */
    }
    NSString *juegos = [[NSUserDefaults standardUserDefaults] stringForKey:@"LPDemoJuegos"];
    _cuantos = juegos != nil ? MIN(LPDemoCuantos, 1 + (NSUInteger)MAX(0, juegos.integerValue)) : LPDemoCuantos;
    _abierto = LPDemoEscritorio + 3;
    _sinPC = _escondido = [[NSUserDefaults standardUserDefaults] boolForKey:@"LPDemoSinPC"];
    _calidad = [[LPCalidad alloc] init];
    _calidad.ancho = 1280;
    _calidad.alto = 720;
    _calidad.fps = 60;
    _calidad.kbps = 10000;
    return self;
}

- (instancetype)init {
    return [self initConSituacion:LPDemoListo];
}

/* Los «fin» y avisos llegan después, como con un PC de verdad. */
- (void)luego:(dispatch_block_t)bloque {
    dispatch_async(dispatch_get_main_queue(), bloque);
}

- (void)cambiarA:(LPDemoSituacion)situacion {
    _situacion = situacion;
    [self luego:^{
        [self->_avisos estadoCambiado];
    }];
}

/* LP_T_NINGUNO si se puede hablar con el PC. */
- (LPClave)falta {
    if (_sinPC || _situacion == LPDemoApagado) {
        return LP_T_ERR_CONEXION;
    }
    return _situacion == LPDemoSinEmparejar ? LP_T_ERR_SIN_EMPAREJAR : LP_T_NINGUNO;
}

- (void)activar {
}

- (void)pausar {
}

- (lp_estado)estado {
    lp_estado estado = {0};
    if (_sinPC) {
        return estado;
    }
    estado.pc = _situacion == LPDemoApagado ? LP_PC_APAGADO
        : _situacion == LPDemoSinEmparejar ? LP_PC_SIN_EMPAREJAR : LP_PC_LISTO;
    estado.abierto = _situacion == LPDemoJugando ? _abierto : 0;
    estado.escritorio = LPDemoEscritorio + _corrimiento;
    estado.puede_encender = true;
    estado.hay_pc = true;
    estado.cerrando = _cerrando;
    estado.aviso = _aviso;
    estado.sin_permiso = [[NSUserDefaults standardUserDefaults] boolForKey:@"LPDemoSinPermiso"];
    return estado;
}

- (NSString *)nombrePC {
    return _sinPC ? nil : _es_otro ? LPDemoOtroPC : LPDemoPC;
}

- (NSString *)direccionPC {
    return _sinPC ? nil : _es_otro ? LPDemoOtraDireccion : LPDemoDireccion;
}

/* Los dos, siempre en el mismo orden. Apagado no contesta ninguno: así se ve la búsqueda. */
- (NSArray<LPPCVisto *> *)pcsALaVista {
    if (_sinPC || _situacion == LPDemoApagado) {
        return @[];
    }
    NSMutableArray<LPPCVisto *> *vistos = [NSMutableArray array];
    for (NSString *nombre in @[LPDemoPC, LPDemoOtroPC]) {
        const BOOL suyo = [nombre isEqualToString:[self nombrePC]];
        if (suyo || !_buscandoOtro) { /* el apartado no sale */
            [vistos addObject:[[LPPCVisto alloc] initConClave:nombre nombre:nombre
                                                   emparejado:suyo && _situacion != LPDemoSinEmparejar]];
        }
    }
    return vistos;
}

- (BOOL)usarPC:(NSString *)clave {
    if (![clave isEqualToString:[self nombrePC]]) {
        _es_otro = !_es_otro;
        [self cambiarA:LPDemoSinEmparejar];
    }
    return YES;
}

/* Hay dos en la red. El otro está sin emparejar; «escondido», no aparece. */
- (void)buscarOtro {
    if (_buscandoOtro || _sinPC) {
        return;
    }
    _buscandoOtro = YES;
    _antes = _situacion;
    _era_otro = _es_otro;
    _es_otro = !_es_otro;
    _sinPC = _escondido;
    [self cambiarA:LPDemoSinEmparejar];
}

- (void)dejarDeBuscarOtro {
    if (!_buscandoOtro) {
        return;
    }
    _buscandoOtro = NO;
    if (_sinPC || _situacion == LPDemoSinEmparejar) {
        _sinPC = NO;
        _es_otro = _era_otro;
        [self cambiarA:_antes];
    }
}

/* El olvidado sigue en la red, sin emparejar. */
- (void)buscar {
    if (_sinPC && !_escondido) {
        _sinPC = NO;
        [self cambiarA:LPDemoSinEmparejar];
    }
}

- (void)refrescar:(void (^)(LPClave))fin {
    if ([[NSUserDefaults standardUserDefaults] boolForKey:@"LPDemoMudo"]) {
        return;
    }
    /* Sin emparejar el PC contesta igual. */
    LPClave error = (_sinPC || _situacion == LPDemoApagado) ? LP_T_ERR_CONEXION : LP_T_NINGUNO;
    [self luego:^{
        fin(error);
    }];
}

/* Contesta al momento: no hay nada que cortar. */
- (void)cancelar {
}

- (void)cancelarCierre {
}

- (void)encender {
    _aviso = LP_AVISO_NINGUNO;
    if (_dormido || [[NSUserDefaults standardUserDefaults] boolForKey:@"LPDemoDormido"]) {
        [self luego:^{
            self->_aviso = LP_AVISO_NO_SALE;
            [self->_avisos estadoCambiado];
        }];
    } else if (!_sinPC && _situacion == LPDemoApagado) {
        /* Como el PC de verdad: no se enciende en el acto, o «Encendiendo…» no llega a verse. */
        [self luego:^{
            [self cambiarA:LPDemoListo];
        }];
    }
}

- (void)emparejar {
    _emparejando = !_sinPC && _situacion == LPDemoSinEmparejar;
    [self luego:^{
        if (self->_emparejando) {
            [self->_avisos pinParaEscribir:LPDemoPIN];
        } else {
            [self->_avisos emparejarFallo:LP_T_ERR_EMPAREJAR];
        }
    }];
}

- (void)confirmarPIN {
    if (!_emparejando) {
        return;
    }
    _emparejando = NO;
    [self cambiarA:LPDemoListo];
    [self luego:^{
        [self->_avisos emparejado];
    }];
}

- (void)cancelarEmparejar {
    _emparejando = NO;
}

- (void)pedirJuegos:(void (^)(NSArray<LPJuegoPC *> *, LPClave))fin {
    LPClave error = [self falta];
    NSMutableArray<LPJuegoPC *> *juegos = nil;
    if (error == LP_T_NINGUNO) {
        juegos = [[NSMutableArray alloc] init];
        for (NSUInteger i = 0; i < _cuantos; i++) {
            [juegos addObject:[[LPJuegoPC alloc] initConNumero:LPDemoEscritorio + _corrimiento + (uint32_t)i
                                                        nombre:LPDemoNombres[i]]];
        }
    }
    [self luego:^{
        fin(juegos, error);
    }];
}

/* Carátulas lisas, de grises distintos, dibujadas al momento. */
- (void)pedirCaratulas {
    if ([self falta] != LP_T_NINGUNO) {
        return;
    }
    CGSize medida = CGSizeMake(300, 400);
    UIGraphicsImageRendererFormat *formato = [[UIGraphicsImageRendererFormat alloc] init];
    formato.scale = 1;
    UIGraphicsImageRenderer *pintor = [[UIGraphicsImageRenderer alloc] initWithSize:medida format:formato];
    for (NSUInteger i = 0; i < _cuantos; i++) {
        uint32_t numero = LPDemoEscritorio + _corrimiento + (uint32_t)i;
        NSData *png = [pintor PNGDataWithActions:^(UIGraphicsImageRendererContext *contexto) {
            [[UIColor colorWithWhite:0.25 + 0.04 * i alpha:1] setFill];
            [contexto fillRect:CGRectMake(0, 0, medida.width, medida.height)];
        }];
        NSString *ruta = [NSTemporaryDirectory() stringByAppendingPathComponent:
                          [NSString stringWithFormat:@"demo-%u.png", numero]];
        if ([png writeToFile:ruta atomically:YES]) {
            [self luego:^{
                [self->_avisos caratulaLista:numero archivo:ruta];
            }];
        }
    }
}

- (void)cerrarJuego:(void (^)(LPClave))fin {
    LPClave error = [self falta];
    _cerrando = error == LP_T_NINGUNO;
    [_avisos estadoCambiado]; /* como el de verdad: se ve al momento que está cerrando */
    [self luego:^{
        self->_cerrando = NO;
        if (error == LP_T_NINGUNO && self->_situacion == LPDemoJugando) {
            self->_situacion = LPDemoListo;
        }
        [self->_avisos estadoCambiado];
        fin(error);
    }];
}

/* Una pantalla lisa: no hay vídeo que enseñar. */
- (UIViewController *)pantallaParaJuego:(uint32_t)numero nombre:(NSString *)nombre ventana:(UIWindow *)ventana {
    if ([self falta] != LP_T_NINGUNO || numero == 0) {
        return nil;
    }
    _abierto = numero;
    [self cambiarA:LPDemoJugando];
    UIViewController *pantalla = [[LPDemoJuego alloc] init];
    pantalla.view.backgroundColor = [UIColor blackColor];
    return pantalla;
}

- (void)anadirDireccion:(NSString *)texto fin:(void (^)(LPClave))fin {
    BOOL vacia = [texto stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]].length == 0;
    if (!vacia && _sinPC) {
        _sinPC = NO;
        [self cambiarA:LPDemoSinEmparejar];
    }
    [self luego:^{
        fin(vacia ? LP_T_ERR_DIRECCION : LP_T_NINGUNO);
    }];
}

- (void)olvidarPC {
    _sinPC = YES;
    _emparejando = NO;
    [self luego:^{
        [self->_avisos estadoCambiado];
    }];
}

- (LPCalidad *)calidad {
    return _calidad;
}

- (void)guardarCalidad:(LPCalidad *)calidad {
    _calidad = calidad;
}

@end
