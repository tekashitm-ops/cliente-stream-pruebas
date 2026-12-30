/* Sigue los pasos de docs/diseno/puente.md (punto 4), que copian los de la pantalla original.
 * «Fondo» = nunca en el hilo principal. Aquí no se registra nada. */
#import "LPPuenteReal.h"
#import "LPPuenteConfig.h"
#import "LPPermisoRed.h"
#import "lp_catalogo.h"
#import "lp_encender.h"
#import "lp_pc.h"
#import "LPMenuPantalla.h"

#import "AppAssetManager.h"
#import "AppListResponse.h"
#import "CryptoManager.h"
#import "DataManager.h"
#import "DiscoveryManager.h"
#import "HttpManager.h"
#import "IdManager.h"
#import "PairManager.h"
#import "ServerInfoResponse.h"
#import "StreamFrameViewController.h"
#import "TemporaryApp.h"
#import "TemporaryHost.h"
#import "Utils.h"

#include <Limelight.h>
#include <time.h>

/* Claves de lo único nuestro que se recuerda aquí. */
static NSString * const LPClavePC = @"LPPC";
/* El de antes, mientras se empareja otro. Si iOS cierra la app a medias, vuelve al abrirla. */
static NSString * const LPClaveAntes = @"LPPCAntes";
/* Por cada PC: el número del escritorio, que es lo que abre «Conectar». */
static NSString * const LPClavePorPC = @"LPPorPC";
static NSString * const LPDatoEscritorio = @"escritorio";

static const NSUInteger LPPCsVistos = 16; /* los que caben en la pantalla los dice ella */
static const int LPIntentosLista = 2;
static const uint32_t LPEsperaIdentidad = 2000; /* ms, como la búsqueda del motor */
static const unsigned short LPPuertoSeguro = 47984; /* el de fábrica, si el PC no lo dice */

@interface LPPuenteReal ()
- (void)juegoAcabado:(LPClave)motivo;
@end

/* La pantalla de juego: los textos, el menú y los avisos son de LPMenuPantalla. */
@interface LPJuego : LPMenuPantalla
@property (nonatomic, readonly) BOOL acabado;
@end

@implementation LPJuego

/* Como la vista del storyboard original, que admite varios dedos. */
- (void)loadView {
    UIView *vista = [[UIView alloc] initWithFrame:[UIScreen mainScreen].bounds];
    vista.multipleTouchEnabled = YES;
    vista.backgroundColor = [UIColor blackColor];
    self.view = vista;
}

/* Se salga como se salga se pasa por aquí: es donde el original corta el vídeo. */
- (void)willMoveToParentViewController:(UIViewController *)padre {
    [super willMoveToParentViewController:padre];
    if (padre == nil && !_acabado) {
        _acabado = YES;
        [(LPPuenteReal *)self.puente juegoAcabado:self.motivo]; /* lo que se quede sin leer, p. ej. al irse a otra app */
    }
}

@end

/* Peticiones al PC que se cortan juntas: la que esté en marcha acaba ya y las que esperan no salen. */
@interface LPTanda : NSObject
@property (atomic, readonly) BOOL cortada;
- (HttpManager *)con:(HttpManager *)http;
- (void)cortar;
@end

@implementation LPTanda {
    HttpManager *_http;
}

- (HttpManager *)con:(HttpManager *)http {
    @synchronized (self) {
        _http = http;
        if (_cortada) {
            [http cancel];
        }
    }
    return http;
}

- (void)cortar {
    @synchronized (self) {
        _cortada = YES;
        [_http cancel];
    }
}

@end

/* Segundos que también cuentan con el iPhone dormido. */
static double LPAhora(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec + (double)t.tv_nsec / 1e9;
}

static uint32_t LPNumero(NSString *texto) {
    long long n = [texto longLongValue];
    return (n > 0 && n <= UINT32_MAX) ? (uint32_t)n : 0;
}

/* La respuesta del PC como clave nuestra; su texto nunca sale de aquí. */
static LPClave LPError(id<Response> respuesta) {
    return lp_error_respuesta((long)respuesta.statusCode, [respuesta.statusMessage UTF8String]);
}

static lp_respuesta LPLeida(id<Response> respuesta) {
    return lp_leer_respuesta((long)respuesta.statusCode, [respuesta.statusMessage UTF8String]);
}

static BOOL LPMismoEstado(lp_estado a, lp_estado b) {
    return a.pc == b.pc && a.abierto == b.abierto && a.escritorio == b.escritorio &&
        a.puede_encender == b.puede_encender && a.hay_pc == b.hay_pc &&
        a.cerrando == b.cerrando && a.aviso == b.aviso && a.sin_permiso == b.sin_permiso;
}

@interface LPPuenteReal () <DiscoveryCallback, AppAssetCallback, PairCallback>
@end

@implementation LPPuenteReal {
    /* Todo esto, menos las colas, solo se toca desde el hilo principal. */
    DiscoveryManager *_descubridor;
    AppAssetManager *_caratulas;
    LPPermisoRed *_permiso;
    NSOperationQueue *_colaPar;
    PairManager *_par;
    NSData *_certificado;
    NSArray<TemporaryHost *> *_equipos;
    NSMutableArray<TemporaryHost *> *_olvidados;
    NSCountedSet<TemporaryHost *> *_apartados;
    TemporaryHost *_pc;
    TemporaryHost *_aparte; /* el de antes, mientras se empareja otro */
    NSTimer *_reloj;
    lp_estado _ultimo;
    NSArray<LPPCVisto *> *_vistos; /* los de la última vez que se miró */
    NSUInteger _intento;
    NSUInteger _cerrando; /* cuántas peticiones de cerrar el juego hay sin contestar */
    NSUInteger _listas;   /* y cuántas de la lista de juegos */
    lp_aviso _aviso;      /* el de encendido de «_pc» */
    NSUInteger _vezAviso; /* lo que llegue de un aviso anterior no vale */
    double _pinDesde;   /* negativo = sin enseñar */
    double _paradoDesde;
    BOOL _emparejando;
    BOOL _activo;
    __weak LPJuego *_juego;
    LPTanda *_lecturas;
    LPTanda *_cierre;
    LPTanda *_pareja;
    /* Las peticiones al PC van de una en una. Cerrar un juego puede tardar un minuto: va aparte. */
    dispatch_queue_t _cola;
    dispatch_queue_t _colaCierre;
}

@synthesize avisos = _avisos;

- (instancetype)init {
    self = [super init];

    [CryptoManager generateKeyPairUsingSSL];
    [IdManager getUniqueId];
    _certificado = [CryptoManager readCertFromFile];

    _caratulas = [[AppAssetManager alloc] initWithCallback:self];
    _permiso = [[LPPermisoRed alloc] init];
    __weak LPPuenteReal *yo = self;
    _permiso.alCambiar = ^{
        [yo mirarEstado];
    };
    _colaPar = [[NSOperationQueue alloc] init];
    _cola = dispatch_queue_create("lp.puente", DISPATCH_QUEUE_SERIAL);
    _colaCierre = dispatch_queue_create("lp.puente.cierre", DISPATCH_QUEUE_SERIAL);
    _lecturas = [[LPTanda alloc] init];
    _cierre = [[LPTanda alloc] init];
    _pinDesde = -1;
    _paradoDesde = LPAhora();

    NSUserDefaults *ajustes = [NSUserDefaults standardUserDefaults];
    NSString *antes = [ajustes stringForKey:LPClaveAntes];
    if (antes != nil) {
        [ajustes setObject:antes forKey:LPClavePC];
        [ajustes removeObjectForKey:LPClaveAntes];
    }

    /* La lista buena es la del motor, sin repetidos: la da ya, dentro de este init. */
    _equipos = @[];
    _olvidados = [[NSMutableArray alloc] init];
    _apartados = [[NSCountedSet alloc] init];
    _descubridor = [[DiscoveryManager alloc] initWithHosts:[self equiposGuardados] andCallback:self];

    /* La app original deja accesos directos con el nombre del PC en el icono. */
    [UIApplication sharedApplication].shortcutItems = @[];

    [self mirarEstado];
    return self;
}

/* Mismo orden de direcciones que la pantalla original. */
- (NSArray *)equiposGuardados {
    NSArray *equipos = [[[DataManager alloc] init] getHosts];
    for (TemporaryHost *host in equipos) {
        if ([host isCaTrustedIdentity]) {
            if (host.activeAddress == nil) {
                host.activeAddress = host.address;
            }
            if (host.activeAddress == nil) {
                host.activeAddress = host.localAddress;
            }
        } else {
            if (host.activeAddress == nil) {
                host.activeAddress = host.localAddress;
            }
        }
        if (host.activeAddress == nil) {
            host.activeAddress = host.externalAddress;
        }
        if (host.activeAddress == nil) {
            host.activeAddress = host.address;
        }
        if (host.activeAddress == nil) {
            host.activeAddress = host.ipv6Address;
        }
    }
    return equipos;
}

#pragma mark - El PC y su estado

- (NSString *)identidadDe:(TemporaryHost *)host {
    return host.serverId.length > 0 ? host.serverId : host.uuid;
}

- (void)recordar:(TemporaryHost *)host {
    [[NSUserDefaults standardUserDefaults] setObject:[self identidadDe:host] forKey:LPClavePC];
}

/* Cada vez que cambia «_aparte». Con nil se borra. */
- (void)apuntarElDeAntes {
    [[NSUserDefaults standardUserDefaults] setObject:_aparte != nil ? [self identidadDe:_aparte] : nil forKey:LPClaveAntes];
}

/* La primera es la que se está usando, si no es la de fuera: esa la comparten todos los PC de una casa. */
- (NSArray *)direccionesDeCasa:(TemporaryHost *)host {
    @synchronized (host) {
        BOOL desdeFuera = [host.activeAddress isEqualToString:host.externalAddress];
        return @[desdeFuera ? @"" : host.activeAddress ?: @"", host.localAddress ?: @"", host.address ?: @""];
    }
}

/* Los PC como los quiere el núcleo, en el orden de «_equipos». Quien llama hace free. */
- (lp_candidato *)candidatos {
    NSString *recordado = [[NSUserDefaults standardUserDefaults] stringForKey:LPClavePC];
    lp_candidato *pcs = calloc(_equipos.count + 1, sizeof *pcs);
    for (NSUInteger i = 0; pcs != NULL && i < _equipos.count; i++) {
        TemporaryHost *host = _equipos[i];
        NSArray *direcciones = [self direccionesDeCasa:host];
        pcs[i].recordado = recordado != nil &&
            ([recordado isEqualToString:host.serverId] || [recordado isEqualToString:host.uuid]);
        pcs[i].emparejado = host.pairState == PairStatePaired;
        pcs[i].encendido = host.state == StateOnline;
        pcs[i].apagado = host.state == StateOffline;
        pcs[i].olvidado = [_olvidados containsObject:host]; /* compara la identidad: puede ser otro objeto */
        pcs[i].apartado = host == _aparte;
        for (NSUInteger d = 0; d < LP_DIRECCIONES; d++) {
            pcs[i].direcciones[d] = [direcciones[d] UTF8String];
        }
    }
    return pcs;
}

/* Se usa un solo PC. Nunca se reconoce por el nombre. */
- (TemporaryHost *)elegirPC {
    lp_candidato *pcs = [self candidatos];
    size_t i = pcs != NULL ? lp_elegir_pc(pcs, _equipos.count) : LP_NINGUN_PC;
    BOOL alguno = NO;
    for (NSUInteger j = 0; pcs != NULL && j < _equipos.count; j++) {
        alguno = alguno || pcs[j].recordado;
    }
    free(pcs);
    if (i == LP_NINGUN_PC) {
        return nil;
    }
    TemporaryHost *host = _equipos[i];
    /* El que sustituye a uno reinstalado se recuerda al emparejarlo, no antes. */
    if (!alguno && _aparte == nil && host.pairState == PairStatePaired) {
        [self recordar:host];
    }
    return host;
}

- (NSArray<LPPCVisto *> *)pcsALaVista {
    NSMutableArray<LPPCVisto *> *vistos = [NSMutableArray array];
    size_t cuales[LPPCsVistos];
    lp_candidato *pcs = [self candidatos];
    size_t n = pcs != NULL ? lp_pcs_a_la_vista(pcs, _equipos.count, cuales, LPPCsVistos) : 0;
    for (size_t i = 0; i < n; i++) {
        TemporaryHost *host = _equipos[cuales[i]];
        NSString *clave = [self identidadDe:host];
        if (clave.length > 0) {
            [vistos addObject:[[LPPCVisto alloc] initConClave:clave nombre:host.name ?: @"" emparejado:pcs[cuales[i]].emparejado]];
        }
    }
    free(pcs);
    return vistos;
}

/* Lo que se recuerda de un PC. «uuid» no cambia aunque el motor le ponga otra identidad. */
- (NSDictionary *)datosDe:(TemporaryHost *)host {
    NSDictionary *todos = [[NSUserDefaults standardUserDefaults] dictionaryForKey:LPClavePorPC];
    return host.uuid != nil ? todos[host.uuid] : nil;
}

/* nil = olvidarlo todo. */
- (void)guardarDatos:(NSDictionary *)datos de:(TemporaryHost *)host {
    if (host.uuid == nil) {
        return;
    }
    NSUserDefaults *ajustes = [NSUserDefaults standardUserDefaults];
    NSMutableDictionary *todos = [[ajustes dictionaryForKey:LPClavePorPC] mutableCopy] ?: [NSMutableDictionary dictionary];
    todos[host.uuid] = datos;
    [ajustes setObject:todos forKey:LPClavePorPC];
}

- (lp_estado)estado {
    lp_estado estado = {0};
    estado.sin_permiso = _permiso.negado;
    TemporaryHost *host = _pc;
    if (host == nil) {
        return estado; /* buscando */
    }

    State encendido;
    PairState pareja;
    NSString *abierto;
    NSString *mac;
    @synchronized (host) {
        encendido = host.state;
        pareja = host.pairState;
        abierto = host.currentGame;
        mac = host.mac;
    }

    estado.pc = lp_como_esta(encendido == StateOnline ? LP_SI : encendido == StateOffline ? LP_NO : LP_NO_SE_SABE,
                             pareja == PairStatePaired ? LP_SI : pareja == PairStateUnpaired ? LP_NO : LP_NO_SE_SABE);
    NSDictionary *datos = [self datosDe:host];
    estado.abierto = estado.pc == LP_PC_LISTO ? LPNumero(abierto) : 0;
    estado.escritorio = [datos[LPDatoEscritorio] unsignedIntValue];
    estado.puede_encender = lp_mac_vale([mac UTF8String]);
    estado.hay_pc = true;
    estado.cerrando = _cerrando > 0;
    estado.aviso = _aviso;
    return estado;
}

- (NSString *)nombrePC {
    return _pc.name;
}

- (NSString *)direccionPC {
    TemporaryHost *host = _pc;
    if (host == nil) {
        return nil;
    }
    @synchronized (host) {
        return host.activeAddress;
    }
}

/* La búsqueda no avisa de los cambios de estado: hay que mirar. */
- (void)mirarEstado {
    TemporaryHost *host = [self elegirPC];
    BOOL otro = host != _pc;
    if (otro) {
        _pc = host;
    }
    lp_pc pc = [self estado].pc;
    if (otro || pc == LP_PC_LISTO || pc == LP_PC_SIN_EMPAREJAR) {
        _vezAviso++;
        _aviso = LP_AVISO_NINGUNO; /* ha contestado: el aviso ya no dice nada */
    }
    lp_estado ahora = [self estado];
    NSArray<LPPCVisto *> *vistos = [self pcsALaVista];
    if (otro || !LPMismoEstado(ahora, _ultimo) || ![vistos isEqualToArray:_vistos ?: @[]]) {
        _ultimo = ahora;
        _vistos = vistos;
        [_avisos estadoCambiado];
    }
}

/* Solo suma: de la lista del motor no sale ninguno si no lo quita «olvidarPC», y una copia
 * vieja puede llegar después de añadir o de olvidar. */
- (void)llegan:(NSArray<TemporaryHost *> *)hosts {
    NSMutableArray<TemporaryHost *> *todos = [_equipos mutableCopy];
    for (TemporaryHost *host in hosts) {
        if ([todos indexOfObjectIdenticalTo:host] == NSNotFound &&
            [_olvidados indexOfObjectIdenticalTo:host] == NSNotFound) {
            [todos addObject:host];
        }
    }
    _equipos = todos;
    [self mirarEstado];
}

/* Llega en cualquier hilo y con la lista viva: se copia antes de pasar al principal. */
- (void)updateAllHosts:(NSArray *)hosts {
    NSArray *copia = [NSArray arrayWithArray:hosts];
    if ([NSThread isMainThread]) {
        [self llegan:copia];
        return;
    }
    dispatch_async(dispatch_get_main_queue(), ^{
        [self llegan:copia];
    });
}

/* Salir a segundo plano jugando cierra el juego y avisa de la vuelta con la app ya en el fondo. */
- (lp_busqueda)busqueda {
    LPJuego *juego = _juego;
    return (lp_busqueda){
        .pedida = _activo,
        .emparejando = _emparejando,
        .jugando = juego != nil && !juego.acabado,
        .en_el_fondo = [UIApplication sharedApplication].applicationState == UIApplicationStateBackground,
    };
}

- (void)activar {
    lp_busqueda ahora = [self busqueda];
    if (ahora.jugando || ahora.en_el_fondo) {
        return;
    }
    if (!_activo && !_emparejando && lp_estado_caducado(LPAhora() - _paradoDesde)) {
        for (TemporaryHost *host in _equipos) {
            host.state = StateUnknown;
        }
    }
    BOOL volvia = !_activo;
    _activo = YES;
    if (lp_toca_buscar([self busqueda])) {
        [_descubridor resetDiscoveryState];
        [_descubridor startDiscovery];
        [_permiso mirar]; /* se puede haber cambiado en los Ajustes del iPhone */
    }
    [_reloj invalidate];
    __weak LPPuenteReal *yo = self;
    _reloj = [NSTimer timerWithTimeInterval:1 repeats:YES block:^(NSTimer *reloj) {
        [yo mirarEstado];
    }];
    /* En el modo normal se pararía mientras se desliza una lista. */
    [[NSRunLoop mainRunLoop] addTimer:_reloj forMode:NSRunLoopCommonModes];
    [self mirarEstado];
    if (volvia) {
        [_avisos estadoCambiado]; /* aunque no haya cambiado: es cuando se vuelve a pedir lo que cortó la pausa */
    }
}

/* El emparejado sigue: para teclear el PIN se puede salir de la app. */
- (void)pausar {
    if (_activo) {
        _paradoDesde = LPAhora();
    }
    _activo = NO;
    [_reloj invalidate];
    _reloj = nil;
    [self cortarLecturas];
    [_caratulas stopRetrieving];
    [_descubridor stopDiscovery];
    [_permiso dejar];
}

- (void)reanudarBusqueda {
    if (lp_toca_buscar([self busqueda])) {
        [_descubridor startDiscovery];
        [_permiso mirar];
    }
}

- (void)buscar {
    [_descubridor resetDiscoveryState];
    [self reanudarBusqueda];
}

- (void)cortarLecturas {
    [_lecturas cortar];
    _lecturas = [[LPTanda alloc] init];
}

/* La lista de juegos la pide la biblioteca por su cuenta: si se corta, con el aviso la vuelve a pedir. */
- (void)cancelar {
    BOOL lista = _listas > 0;
    [self cortarLecturas];
    if (!lista) {
        return;
    }
    dispatch_async(_cola, ^{ /* cuando ya haya acabado la cortada */
        dispatch_async(dispatch_get_main_queue(), ^{
            [self->_avisos estadoCambiado];
        });
    });
}

- (void)cancelarCierre {
    [self cortarCierre];
}

- (void)cortarCierre {
    [_cierre cortar];
    _cierre = [[LPTanda alloc] init];
}

/* Mientras se le pide algo, el motor deja de vigilar ese PC. Se cuentan: si coinciden dos peticiones,
 * soltarlo dos veces lo dejaría vigilado por duplicado. */
- (void)apartar:(TemporaryHost *)host {
    [_apartados addObject:host];
    if ([_apartados countForObject:host] == 1) {
        [_descubridor pauseDiscoveryForHost:host];
    }
}

/* Si mientras tanto se olvidó, reanudarlo lo dejaría vigilado para siempre. */
- (void)soltar:(TemporaryHost *)host {
    [_apartados removeObject:host];
    if ([_apartados countForObject:host] == 0 && [_olvidados indexOfObjectIdenticalTo:host] == NSNotFound) {
        [_descubridor resumeDiscoveryForHost:host];
    }
}

/* Fondo. Las direcciones que se prueban: primero la que se está usando, que puede ser vieja. */
- (NSArray<NSString *> *)direccionesDe:(TemporaryHost *)host {
    NSMutableOrderedSet<NSString *> *todas = [NSMutableOrderedSet orderedSetWithObject:host.activeAddress ?: @""];
    [todas addObjectsFromArray:[self direccionesDeCasa:host]];
    @synchronized (host) {
        [todas addObject:host.externalAddress ?: @""];
        [todas addObject:host.ipv6Address ?: @""];
    }
    [todas removeObject:@""];
    return todas.array;
}

/* Fondo. Si quien contesta es ese PC. Con certificado guardado ya lo ha comprobado la conexión;
 * sin él, otro aparato con la misma dirección cambiaría lo que se sabe (como DiscoveryWorker). */
- (BOOL)es:(TemporaryHost *)host con:(HttpManager *)http info:(ServerInfoResponse *)info en:(NSString *)direccion {
    if ([http serverCert] != nil) {
        return YES;
    }
    if (host.serverId.length == 0) {
        return [[[info getStringTag:TAG_UNIQUE_ID] trim] isEqualToString:host.uuid];
    }
    NSInteger puerto = 0;
    if (![info getIntTag:TAG_HTTPS_PORT value:&puerto] || puerto <= 0) {
        puerto = LPPuertoSeguro;
    }
    NSString *identidad = [CryptoManager fetchVerifiedServerIdentityForAddress:direccion
                                                                     httpsPort:(unsigned short)puerto
                                                                     timeoutMs:LPEsperaIdentidad
                                                                        status:NULL];
    return [identidad isEqualToString:host.serverId];
}

/* Fondo, con el PC apartado. Le pregunta ahora y apunta lo que conteste. */
- (LPClave)preguntar:(TemporaryHost *)host tanda:(LPTanda *)tanda {
    LPClave error = LP_T_ERR_CONEXION;
    BOOL primera = YES;
    for (NSString *direccion in [self direccionesDe:host]) {
        HttpManager *http;
        if ([direccion isEqualToString:host.activeAddress]) {
            http = [[HttpManager alloc] initWithHost:host];
        } else {
            BOOL autoridad = [host isCaTrustedIdentity];
            http = [[HttpManager alloc] initWithAddress:direccion
                                              httpsPort:host.httpsPort
                                             serverCert:autoridad ? nil : host.serverCert
                                             useTrueUid:!host.isNvidiaServerSoftware
                                            preferHttps:autoridad];
        }
        [tanda con:http];
        ServerInfoResponse *info = [[ServerInfoResponse alloc] init];
        bool deprisa = !primera;
        [http executeRequestSynchronously:[HttpRequest requestForResponse:info
                                                           withUrlRequest:[http newServerInfoRequest:deprisa]
                                                            fallbackError:401
                                                          fallbackRequest:[http newHttpServerInfoRequest:deprisa]]];
        primera = NO;

        switch (LPLeida(info)) {
            case LP_R_BIEN:
                if (![self es:host con:http info:info en:direccion]) {
                    error = LP_T_ERR_SEGURIDAD;
                    break;
                }
                @synchronized (host) {
                    host.activeAddress = direccion;
                    [info populateHost:host];
                    host.state = StateOnline;
                }
                return LP_T_NINGUNO;
            case LP_R_CORTADA:  /* no dice nada del PC: se queda como estaba */
            case LP_R_CONTESTA: /* da error, pero está encendido */
                return LPError(info);
            case LP_R_OTRO_PC:
                error = LP_T_ERR_SEGURIDAD;
                break;
            case LP_R_NADIE:
                break;
        }
    }
    if (tanda.cortada) {
        return LP_T_ERR_CANCELADO;
    }
    host.state = StateOffline;
    return error;
}

/* Por qué no se le puede pedir nada al PC ahora; LP_T_NINGUNO si se puede. */
- (LPClave)impedimento {
    lp_busqueda ahora = [self busqueda];
    if (ahora.emparejando || ahora.jugando) {
        return LP_T_ERR_CANCELADO; /* a mitad estropea el emparejado; jugando, ni una petición de más */
    }
    return _pc == nil ? LP_T_ERR_CONEXION : LP_T_NINGUNO;
}

- (void)refrescar:(void (^)(LPClave))fin {
    TemporaryHost *host = _pc;
    LPClave impedimento = [self impedimento];
    if (impedimento != LP_T_NINGUNO) {
        dispatch_async(dispatch_get_main_queue(), ^{
            fin(impedimento);
        });
        return;
    }
    /* Lo pide el usuario: no espera detrás de una lista que nadie está mirando. */
    BOOL lista = _listas > 0;
    if (lista) {
        [self cortarLecturas];
    }
    LPTanda *tanda = _lecturas;
    [self apartar:host];
    dispatch_async(_cola, ^{
        LPClave error = tanda.cortada ? LP_T_ERR_CANCELADO : [self preguntar:host tanda:tanda];
        dispatch_async(dispatch_get_main_queue(), ^{
            [self soltar:host];
            [self mirarEstado];
            fin(error);
            if (lista) {
                [self->_avisos estadoCambiado]; /* la biblioteca la vuelve a pedir */
            }
        });
    });
}

- (void)encender {
    TemporaryHost *host = _pc;
    if (host == nil || ![self estado].puede_encender) {
        return;
    }
    NSUInteger vez = ++_vezAviso;
    _aviso = LP_AVISO_ENVIANDO;
    [self mirarEstado];
    dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
        lp_aviso aviso = [self avisar:host];
        dispatch_async(dispatch_get_main_queue(), ^{
            if (vez == self->_vezAviso) {
                self->_aviso = aviso;
                [self mirarEstado];
            }
        });
    });
}

/* Fondo. No se usa el WakeOnLanManager del motor: manda lo mismo, pero no dice si ha salido. */
- (lp_aviso)avisar:(TemporaryHost *)host {
    NSString *mac;
    @synchronized (host) {
        mac = host.mac;
    }
    NSArray<NSString *> *direcciones = [self direccionesDe:host];
    lp_destino *destinos = calloc(direcciones.count + 1, sizeof *destinos);
    size_t n = 0;
    for (NSString *direccion in direcciones) {
        NSString *maquina = [Utils addressPortStringToAddress:direccion];
        if (destinos != NULL && maquina != nil) {
            destinos[n].maquina = [maquina UTF8String];
            destinos[n].puerto = [Utils addressPortStringToPort:direccion];
            n++;
        }
    }
    lp_aviso aviso = lp_encender([mac UTF8String], destinos, n, lp_mandar_udp);
    free(destinos);
    return aviso;
}

#pragma mark - Emparejar

- (void)emparejar {
    [self cancelarEmparejar];
    TemporaryHost *host = _pc;
    NSUInteger intento = ++_intento;
    if (host == nil) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (intento == self->_intento) {
                [self->_avisos emparejarFallo:LP_T_ERR_CONEXION];
            }
        });
        return;
    }

    _emparejando = YES;
    _pinDesde = -1;
    /* Lo que hubiera en marcha retrasaría el PIN y molestaría al emparejado. */
    [self cortarLecturas];
    [self cortarCierre];
    [_caratulas stopRetrieving];
    [_permiso dejar];
    LPTanda *tanda = [[LPTanda alloc] init];
    _pareja = tanda;
    [self apartar:host];
    dispatch_async(_cola, ^{
        LPClave error = tanda.cortada ? LP_T_ERR_CANCELADO : [self preguntar:host tanda:tanda];
        if (error == LP_T_NINGUNO) {
            /* Solo en el fondo: en el principal se bloquea la app. */
            [self->_descubridor stopDiscoveryBlocking];
        }
        dispatch_async(dispatch_get_main_queue(), ^{
            [self soltar:host];
            if (intento != self->_intento) {
                [self reanudarBusqueda]; /* cancelado mientras se paraba */
                return;
            }
            if (error != LP_T_NINGUNO) {
                [self acabarEmparejar];
                [self->_avisos emparejarFallo:error];
                return;
            }
            HttpManager *http = [[HttpManager alloc] initWithHost:host];
            self->_par = [[PairManager alloc] initWithManager:http host:host
                                                   clientCert:self->_certificado callback:self];
            [self->_colaPar addOperation:self->_par];
        });
    });
}

/* Acabe como acabe, se vuelve a buscar. */
- (void)acabarEmparejar {
    _par = nil;
    _emparejando = NO;
    [self reanudarBusqueda];
}

- (void)cancelarEmparejar {
    _intento++;
    if (!_emparejando) {
        return;
    }
    [_pareja cortar];
    [_par cancel]; /* un emparejado cancelado ya no avisa; el PC no se entera y guarda la petición */
    [self acabarEmparejar];
}

- (void)buscarOtro {
    if (_aparte != nil || _pc == nil) {
        return;
    }
    [self cortarLecturas]; /* lo que se le estuviera pidiendo al de antes */
    _aparte = _pc;
    [self apuntarElDeAntes];
    [self mirarEstado];
}

- (BOOL)usarPC:(NSString *)clave {
    TemporaryHost *host = nil;
    for (TemporaryHost *uno in _equipos) {
        if (host == nil && uno != _aparte && [clave isEqualToString:[self identidadDe:uno]]) {
            host = uno;
        }
    }
    if (host == nil) {
        return NO;
    }
    if (host == _pc) {
        return YES;
    }
    [self cortarLecturas];
    if (_aparte == nil && _pc.pairState == PairStatePaired) {
        _aparte = _pc; /* el suyo no contestaba y ha elegido otro: si lo deja a medias, vuelve */
        [self apuntarElDeAntes]; /* antes de recordar el nuevo */
    }
    [self recordar:host];
    [self mirarEstado];
    return YES;
}

- (void)dejarDeBuscarOtro {
    TemporaryHost *antes = _aparte;
    if (antes == nil) {
        return;
    }
    _aparte = nil;
    if (_pc != nil && [self estado].pc == LP_PC_LISTO) {
        [self recordar:_pc]; /* ya estaba emparejado de otra vez: se ha cambiado a él */
    } else if ([_equipos indexOfObjectIdenticalTo:antes] != NSNotFound) {
        [self recordar:antes]; /* pudo quedar recordado el que se escribió por dirección */
    }
    [self apuntarElDeAntes];
    [self mirarEstado];
}

- (void)startPairing:(NSString *)PIN {
    _pinDesde = LPAhora();
    [_avisos pinParaEscribir:PIN];
}

- (void)pairSuccessful:(NSData *)serverCert forHost:(TemporaryHost *)host {
    if (host != nil) {
        @synchronized (host) {
            host.serverCert = [host isCaTrustedIdentity] ? nil : serverCert;
            host.pairState = PairStatePaired;
        }
        [[[DataManager alloc] init] updateExistingHost:host];
        [self recordar:host];
        _aparte = nil;
        [self apuntarElDeAntes];
    }
    [self acabarEmparejar];
    [_avisos emparejado];
    [self mirarEstado];
}

- (void)alreadyPairedForHost:(TemporaryHost *)host {
    [self recordar:host];
    _aparte = nil;
    [self apuntarElDeAntes];
    [self acabarEmparejar];
    [_avisos emparejado];
    [self mirarEstado];
}

- (void)pairFailed:(NSString *)message {
    double segundos = _pinDesde < 0 ? -1 : LPAhora() - _pinDesde;
    [self acabarEmparejar];
    [_avisos emparejarFallo:lp_error_emparejar([message UTF8String], segundos)];
}

#pragma mark - Juegos

/* Fondo, con el PC apartado. Si no contesta son unos 11 s, y se puede cortar. */
- (AppListResponse *)pedirLista:(TemporaryHost *)host tanda:(LPTanda *)tanda {
    HttpManager *http = [tanda con:[[HttpManager alloc] initWithHost:host]];
    AppListResponse *lista = nil;
    for (int i = 0; i < LPIntentosLista; i++) {
        if (i > 0) {
            [NSThread sleepForTimeInterval:1];
        }
        lista = [[AppListResponse alloc] init];
        [http executeRequestSynchronously:[HttpRequest requestForResponse:lista
                                                           withUrlRequest:[http newAppListRequest]]];
        lp_respuesta leida = LPLeida(lista);
        if ((leida == LP_R_BIEN && [lista getAppList] != nil) || leida == LP_R_CORTADA || leida == LP_R_OTRO_PC) {
            break;
        }
    }
    return lista;
}

- (void)pedirJuegos:(void (^)(NSArray<LPJuegoPC *> *, LPClave))fin {
    TemporaryHost *host = _pc;
    LPTanda *tanda = _lecturas;
    LPClave impedimento = [self impedimento];
    if (impedimento == LP_T_NINGUNO && [self estado].pc == LP_PC_SIN_EMPAREJAR) {
        impedimento = LP_T_ERR_SIN_EMPAREJAR;
    }
    if (impedimento != LP_T_NINGUNO) {
        dispatch_async(dispatch_get_main_queue(), ^{
            fin(nil, impedimento);
        });
        return;
    }
    _listas++;
    [self apartar:host];
    dispatch_async(_cola, ^{
        AppListResponse *respuesta = tanda.cortada ? nil : [self pedirLista:host tanda:tanda];
        if (![respuesta isStatusOk] || [respuesta getAppList] == nil) {
            LPClave error = respuesta == nil ? LP_T_ERR_CANCELADO : LPError(respuesta);
            dispatch_async(dispatch_get_main_queue(), ^{
                self->_listas--;
                [self soltar:host];
                fin(nil, error == LP_T_NINGUNO ? LP_T_ERR_PC : error);
            });
            return;
        }

        /* Conjunto nuevo y «host» puesto antes de meterlo: el hash depende de él. */
        NSMutableSet *apps = [[NSMutableSet alloc] init];
        NSMutableArray<LPJuegoPC *> *juegos = [[NSMutableArray alloc] init];
        uint32_t escritorio = 0;
        for (TemporaryApp *app in [respuesta getAppList]) {
            app.installPath = nil; /* delata la tienda: ni un momento más */
            app.host = host;
            [apps addObject:app];
            uint32_t numero = LPNumero(app.id);
            if (numero == 0 || app.name.length == 0) {
                continue;
            }
            /* Si están los dos nombres, siempre el mismo: el conjunto no tiene orden. */
            if (LPEsEscritorio(app.name) && (escritorio == 0 || numero < escritorio)) {
                escritorio = numero;
            }
            [juegos addObject:[[LPJuegoPC alloc] initConNumero:numero nombre:app.name]];
        }
        /* El conjunto no tiene orden. */
        [juegos sortUsingComparator:^NSComparisonResult(LPJuegoPC *a, LPJuegoPC *b) {
            return [a.nombre localizedCaseInsensitiveCompare:b.nombre];
        }];

        dispatch_async(dispatch_get_main_queue(), ^{
            self->_listas--;
            [self soltar:host];
            /* De otro PC no sirve: la biblioteca olvidaría lo que no viene. */
            if (host != self->_pc) {
                fin(nil, LP_T_ERR_CANCELADO);
                return;
            }
            /* Solo en memoria: la biblioteca que se guarda es la nuestra. */
            @synchronized (host) {
                host.appList = apps;
            }
            [self recordarEscritorio:escritorio de:juegos];
            [self mirarEstado];
            fin(juegos, LP_T_NINGUNO);
        });
    });
}

/* Su número cambia con el nombre o la carátula: vale el de la última lista. */
- (void)recordarEscritorio:(uint32_t)escritorio de:(NSArray<LPJuegoPC *> *)juegos {
    if (juegos.count == 0) {
        return; /* como la biblioteca: una lista vacía no borra nada */
    }
    [self guardarDatos:@{ LPDatoEscritorio: @(escritorio) } de:_pc];
}

- (void)pedirCaratulas {
    TemporaryHost *host = _pc;
    /* En pausa (jugando o en segundo plano) no se descarga nada, aunque llegue tarde una lista. */
    if ([self impedimento] != LP_T_NINGUNO || host.uuid == nil || !_activo) {
        return;
    }
    [_caratulas stopRetrieving];
    /* El motor solo avisa de las que descarga: las que ya están se dan aquí. Las estropeadas se
     * borran antes de pedir, para que las vuelva a bajar. */
    for (TemporaryApp *app in host.appList) {
        if ([self caratulaBuena:app]) {
            dispatch_async(dispatch_get_main_queue(), ^{
                [self receivedAssetForApp:app];
            });
        }
    }
    [_caratulas retrieveAssetsFromHost:host];
}

/* El motor guarda lo que llegue y no lo vuelve a pedir: lo que no sea imagen, fuera. Y la mancha gris que manda el PC si el
 * juego no tiene carátula, también: sale su nombre, y si un día se le pone una, llega. */
- (BOOL)caratulaBuena:(TemporaryApp *)app {
    NSString *ruta = [AppAssetManager boxArtPathForApp:app];
    UIImage *imagen = [UIImage imageWithContentsOfFile:ruta];
    if (imagen != nil && !lp_ct_es_de_relleno(imagen.size.width * imagen.scale, imagen.size.height * imagen.scale)) {
        return YES;
    }
    [[NSFileManager defaultManager] removeItemAtPath:ruta error:nil];
    return NO;
}

/* Llega en el hilo principal. */
- (void)receivedAssetForApp:(TemporaryApp *)app {
    if ([self caratulaBuena:app]) {
        [_avisos caratulaLista:LPNumero(app.id) archivo:[AppAssetManager boxArtPathForApp:app]];
    }
}

- (void)cerrarJuego:(void (^)(LPClave))fin {
    TemporaryHost *host = _pc;
    LPTanda *tanda = _cierre;
    LPClave impedimento = [self impedimento];
    if (impedimento != LP_T_NINGUNO) {
        dispatch_async(dispatch_get_main_queue(), ^{
            fin(impedimento);
        });
        return;
    }
    [self apartar:host];
    _cerrando++;
    [self mirarEstado]; /* puede tardar un minuto: que se lea ya */
    dispatch_async(_colaCierre, ^{
        LPClave error = LP_T_ERR_CANCELADO;
        if (!tanda.cortada) {
            HttpManager *http = [tanda con:[[HttpManager alloc] initWithHost:host]];
            HttpResponse *cierre = [[HttpResponse alloc] init];
            [http executeRequestSynchronously:[HttpRequest requestForResponse:cierre
                                                               withUrlRequest:[http newQuitAppRequest]]];
            error = LPError(cierre);
        }
        if (error == LP_T_NINGUNO) {
            error = [self preguntar:host tanda:tanda];
            /* Puede decir 200 y no cerrar (lo abrió otro aparato). */
            if (error == LP_T_NINGUNO && LPNumero(host.currentGame) != 0) {
                error = LP_T_ERR_PC;
            }
        }
        dispatch_async(dispatch_get_main_queue(), ^{
            self->_cerrando--;
            [self soltar:host];
            [self mirarEstado];
            fin(error);
        });
    });
}

/* Solo con el PC listo; si no, nil. */
- (UIViewController *)pantallaParaJuego:(uint32_t)numero nombre:(NSString *)nombre ventana:(UIWindow *)ventana {
    TemporaryHost *host = _pc;
    if ([self estado].pc != LP_PC_LISTO || host.activeAddress == nil || numero == 0) {
        return nil;
    }
    /* Desde aquí, ni una petición que no sea del juego. */
    [self cancelarEmparejar];
    [self pausar];
    [self cortarCierre];

    TemporaryApp *app = [[TemporaryApp alloc] init];
    app.host = host;
    app.id = [NSString stringWithFormat:@"%u", numero];
    app.name = nombre;

    LPJuego *pantalla = [[LPJuego alloc] init];
    pantalla.puente = self;
    pantalla.streamConfig = [LPPuenteConfig configuracionPara:app ventana:ventana]; /* antes de tocar .view */
    pantalla.pc = host.name;
    pantalla.caratula = [AppAssetManager boxArtPathForApp:app];
    _juego = pantalla;
    return pantalla;
}

/* Llega a mitad de quitar la pantalla: el aviso, después. */
- (void)juegoAcabado:(LPClave)motivo {
    dispatch_async(dispatch_get_main_queue(), ^{
        [self->_avisos juegoTerminado:motivo];
    });
}

#pragma mark - Añadir y olvidar el PC

- (void)anadirDireccion:(NSString *)texto fin:(void (^)(LPClave))fin {
    NSString *direccion = [texto stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
    if (direccion.length == 0 || _emparejando) {
        LPClave error = direccion.length == 0 ? LP_T_ERR_DIRECCION : LP_T_ERR_CANCELADO;
        dispatch_async(dispatch_get_main_queue(), ^{
            fin(error);
        });
        return;
    }
    dispatch_async(dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
        [self->_descubridor discoverHost:direccion withCallback:^(TemporaryHost *host, NSString *mensaje) {
            LPClave error = host != nil ? LP_T_NINGUNO : lp_traducir_mensaje([mensaje UTF8String]);
            dispatch_async(dispatch_get_main_queue(), ^{
                fin([self elegir:host enDireccion:direccion error:error]);
            });
        }];
    });
}

/* El que se añade pasa a ser el suyo. Si ya se conocía, el motor solo dice que lo ha actualizado:
 * hay que buscar cuál es. */
- (LPClave)elegir:(TemporaryHost *)host enDireccion:(NSString *)direccion error:(LPClave)error {
    if (host != nil) {
        [self llegan:@[host]];
    } else if (error == LP_T_PC_ACTUALIZADO) {
        lp_candidato *pcs = [self candidatos];
        size_t i = pcs != NULL ? lp_pc_de_direccion(pcs, _equipos.count, [direccion UTF8String]) : LP_NINGUN_PC;
        free(pcs);
        host = i != LP_NINGUN_PC ? _equipos[i] : nil;
        error = host != nil ? LP_T_NINGUNO : LP_T_ERR_GENERICO;
    }
    if (host != nil) {
        [self recordar:host];
        if (host == _aparte) {
            _aparte = nil; /* ha escrito la del que ya tenía */
            [self apuntarElDeAntes];
        }
    }
    [self mirarEstado];
    return error;
}

- (void)olvidarPC {
    TemporaryHost *host = _pc;
    if (host == nil) {
        return;
    }
    [self cancelarEmparejar];
    [self cortarLecturas];
    [self cortarCierre];
    [_caratulas stopRetrieving];
    [_olvidados addObject:host];
    [_descubridor removeHostFromDiscovery:host];
    [[[DataManager alloc] init] removeHost:host];

    NSMutableArray<TemporaryHost *> *quedan = [_equipos mutableCopy];
    [quedan removeObjectIdenticalTo:host];
    _equipos = quedan;
    [[NSUserDefaults standardUserDefaults] removeObjectForKey:LPClavePC];
    [self guardarDatos:nil de:host];
    /* La búsqueda no repite los que ya ha visto: sin esto no volvería a salir. */
    [self buscar];
    [self mirarEstado];
}

#pragma mark - Ajustes

- (LPCalidad *)calidad {
    TemporarySettings *ajustes = [[[DataManager alloc] init] getSettings];
    LPCalidad *calidad = [[LPCalidad alloc] init];
    calidad.ancho = [ajustes.width integerValue];
    calidad.alto = [ajustes.height integerValue];
    calidad.modoResolucion = ajustes.resolutionMode;
    calidad.fps = [ajustes.framerate integerValue];
    calidad.kbps = [ajustes.bitrate integerValue];
    return calidad;
}

/* Se guardan donde los lee el motor; lo que no es de calidad se deja como estaba. */
- (void)guardarCalidad:(LPCalidad *)calidad {
    DataManager *datos = [[DataManager alloc] init];
    TemporarySettings *antes = [datos getSettings];
    [datos saveSettingsWithBitrate:calidad.kbps
                         framerate:calidad.fps
                            height:calidad.alto
                             width:calidad.ancho
                    resolutionMode:(ResolutionMode)calidad.modoResolucion
                       audioConfig:[antes.audioConfig integerValue]
                  onscreenControls:[antes.onscreenControls integerValue]
                     optimizeGames:antes.optimizeGames
                   multiController:antes.multiController
                   swapABXYButtons:antes.swapABXYButtons
                         audioOnPC:antes.playAudioOnPC
                    preferredCodec:antes.preferredCodec
                    useFramePacing:antes.useFramePacing
                         enableHdr:antes.enableHdr
                 absoluteTouchMode:antes.absoluteTouchMode
                      statsOverlay:antes.statsOverlay
                  videoScalingMode:antes.videoScalingMode];
}

@end
