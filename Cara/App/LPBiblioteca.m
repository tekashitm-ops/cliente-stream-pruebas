/* Aquí solo se llama: el orden, la unión y el archivo se deciden en Cara/Nucleo.
 * De cada juego se guarda número, nombre, cuándo se jugó, si está oculto y la carátula. Aquí no se registra nada. */
#import "LPBiblioteca.h"
#import "LPDemo.h"

#import "lp_guardado.h"
#import "lp_pc.h"

@implementation LPJuegoGuardado

- (instancetype)initConJuego:(const lp_juego *)juego caratula:(NSString *)caratula {
    self = [super init];
    _numero = juego->numero;
    /* Un nombre que no sea UTF-8 no puede dejar la lista sin montar. */
    _nombre = [NSString stringWithUTF8String:juego->nombre] ?: @"?";
    _jugado = juego->jugado;
    _oculto = juego->oculto;
    _caratula = [caratula copy];
    return self;
}

- (instancetype)initConWeb:(const lp_wb_juego *)juego caratula:(NSString *)caratula {
    self = [super init];
    _numero = juego->numero;
    _nombre = [NSString stringWithUTF8String:juego->nombre] ?: @"?";
    _jugado = juego->jugado;
    _oculto = juego->oculto;
    _caratula = [caratula copy];
    _web = YES;
    return self;
}

@end

@implementation LPBiblioteca {
    id<LPPuente> _puente;
    NSString *_carpeta;
    lp_biblioteca *_juegos;
    BOOL _escribir;    /* NO si hay un archivo que no se ha podido leer: no se toca */
    BOOL _alDia;       /* ya se ha pedido la lista desde que el PC está listo */
    NSUInteger _vez;   /* cambia al olvidar: lo que llegue de antes no vale */
    unsigned _fallos;  /* seguidos, al pedir la lista */
    NSTimer *_otraVez;
}

- (instancetype)initConPuente:(id<LPPuente>)puente {
    NSString *raiz = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES).firstObject;
    NSString *nombre = [(NSObject *)puente isKindOfClass:[LPDemo class]] ? @"BibliotecaDemo" : @"Biblioteca";
    return [self initConPuente:puente carpeta:[raiz stringByAppendingPathComponent:nombre]];
}

- (instancetype)initConPuente:(id<LPPuente>)puente carpeta:(NSString *)carpeta {
    self = [super init];
    _puente = puente;
    _carpeta = [carpeta copy];
    _juegos = calloc(1, sizeof *_juegos);
    if (_juegos == NULL) {
        return nil;
    }
    /* Roto o sin estrenar se puede escribir; de una versión posterior o ilegible ahora, no. */
    lp_guardado_fin fin = lp_guardado_cargar(_juegos, [[self archivo] fileSystemRepresentation]);
    _escribir = fin == LP_GUARDADO_BIEN || fin == LP_GUARDADO_NO_HAY || fin == LP_GUARDADO_ROTO;

    /* Al lado y no dentro: al olvidar el PC se borra la carpeta entera. */
    NSString *nube = [[carpeta stringByAppendingString:@"Nube"] stringByAppendingPathComponent:@"juegos.lpwb"];
    _nube = [(NSObject *)puente isKindOfClass:[LPDemo class]] ? [LPNube deMuestra] : [[LPNube alloc] initConArchivo:nube];
    __weak LPBiblioteca *mia = self;
    _nube.alCambiar = ^{
        LPBiblioteca *biblioteca = mia;
        [biblioteca.avisos bibliotecaCambiada];
    };

    puente.avisos = self;
    /* Puede que el PC ya esté listo y no vaya a avisar. */
    __weak LPBiblioteca *yo = self;
    dispatch_async(dispatch_get_main_queue(), ^{
        [yo mirarPC];
    });
    return self;
}

- (void)dealloc {
    [_otraVez invalidate];
    free(_juegos);
}

#pragma mark - Archivos

- (NSString *)archivo {
    return [_carpeta stringByAppendingPathComponent:@"juegos.lpbb"];
}

- (NSString *)carpetaCaratulas {
    return [_carpeta stringByAppendingPathComponent:@"caratulas"];
}

- (NSString *)caratulaEn:(NSString *)carpeta numero:(uint32_t)numero {
    return [carpeta stringByAppendingPathComponent:[NSString stringWithFormat:@"%u.png", numero]];
}

- (void)crearCarpeta:(NSString *)carpeta {
    [[NSFileManager defaultManager] createDirectoryAtPath:carpeta
                              withIntermediateDirectories:YES
                                               attributes:nil
                                                    error:nil];
}

- (void)guardar {
    if (!_escribir) {
        return;
    }
    [self crearCarpeta:_carpeta];
    lp_guardado_guardar(_juegos, [[self archivo] fileSystemRepresentation]);
}

/* El PC puede cambiar los números: cada carátula sigue a su juego y las que sobran se van.
 * Se montan en una carpeta aparte para que dos que se cruzan no se pisen. */
- (void)colocarCaratulasDesde:(const lp_biblioteca *)antes {
    if (!_escribir) {
        return;
    }
    NSFileManager *archivos = [NSFileManager defaultManager];
    NSString *viejas = [self carpetaCaratulas];
    NSString *nuevas = [_carpeta stringByAppendingPathComponent:@"caratulas.nuevas"];
    [archivos removeItemAtPath:nuevas error:nil];
    [self crearCarpeta:nuevas];

    uint32_t origen[LP_JUEGOS_MAX];
    lp_biblioteca_origen(antes, _juegos, origen);
    for (size_t i = 0; i < _juegos->n; i++) {
        if (origen[i] != 0) {
            [archivos moveItemAtPath:[self caratulaEn:viejas numero:origen[i]]
                              toPath:[self caratulaEn:nuevas numero:_juegos->juegos[i].numero]
                               error:nil];
        }
    }
    [archivos removeItemAtPath:viejas error:nil];
    [archivos moveItemAtPath:nuevas toPath:viejas error:nil];
}

#pragma mark - La lista

- (NSArray<LPJuegoGuardado *> *)juegos {
    lp_wb_sitio_vista orden[LP_JUEGOS_MAX + LP_WB_MAX];
    size_t n = lp_wb_mezclar(_juegos, _nube.lista, orden, LP_JUEGOS_MAX + LP_WB_MAX);
    NSMutableArray<LPJuegoGuardado *> *lista = [NSMutableArray arrayWithCapacity:n];
    for (size_t i = 0; i < n; i++) {
        if (orden[i].web) {
            const lp_wb_juego *juego = &_nube.lista->juegos[orden[i].indice];
            [lista addObject:[[LPJuegoGuardado alloc] initConWeb:juego caratula:[_nube caratula:juego->numero]]];
            continue;
        }
        const lp_juego *juego = &_juegos->juegos[orden[i].indice];
        NSString *ruta = [self caratulaEn:[self carpetaCaratulas] numero:juego->numero];
        BOOL hay = [[NSFileManager defaultManager] fileExistsAtPath:ruta];
        [lista addObject:[[LPJuegoGuardado alloc] initConJuego:juego caratula:hay ? ruta : nil]];
    }
    return lista;
}

- (void)refrescar:(void (^)(LPClave))fin {
    NSUInteger vez = _vez;
    _alDia = YES;
    [_otraVez invalidate];
    _otraVez = nil;
    [_puente pedirJuegos:^(NSArray<LPJuegoPC *> *juegos, LPClave error) {
        if (vez == self->_vez) {
            if (juegos == nil) {
                self->_alDia = NO; /* se reintenta con el siguiente cambio del PC, o al rato */
                [self reintentarTras:error];
            } else {
                self->_fallos = 0;
                [self unir:juegos];
            }
        }
        if (fin != nil) {
            fin(error);
        }
    }];
}

/* Con el PC listo puede que no haya ningún cambio más: sin esto no se volvería a pedir. */
- (void)reintentarTras:(LPClave)error {
    double espera = lp_espera_lista(error, ++_fallos);
    [_otraVez invalidate];
    _otraVez = nil;
    if (espera > 0) {
        __weak LPBiblioteca *yo = self;
        _otraVez = [NSTimer scheduledTimerWithTimeInterval:espera repeats:NO block:^(NSTimer *reloj) {
            [yo mirarPC];
        }];
    }
}

- (void)unir:(NSArray<LPJuegoPC *> *)juegos {
    lp_biblioteca *antes = malloc(sizeof *antes);
    lp_juego_pc *lista = calloc(juegos.count + 1, sizeof *lista);
    if (antes != NULL && lista != NULL) {
        for (NSUInteger i = 0; i < juegos.count; i++) {
            lista[i].numero = juegos[i].numero;
            lista[i].nombre = [juegos[i].nombre UTF8String];
        }
        *antes = *_juegos;
        if (lp_biblioteca_unir(_juegos, lista, juegos.count)) {
            [self colocarCaratulasDesde:antes];
            [self guardar];
            [_puente pedirCaratulas];
            [_avisos bibliotecaCambiada];
        }
    }
    free(antes);
    free(lista);
}

- (void)jugado:(uint32_t)numero {
    if (lp_wb_es(numero)) {
        [_nube jugado:numero];
        return;
    }
    if (lp_biblioteca_jugado(_juegos, numero, (int64_t)[[NSDate date] timeIntervalSince1970])) {
        [self guardar];
        [_avisos bibliotecaCambiada];
    }
}

- (void)ocultar:(BOOL)oculto numero:(uint32_t)numero {
    if (lp_wb_es(numero)) {
        [_nube ocultar:oculto numero:numero];
        return;
    }
    if (lp_biblioteca_ocultar(_juegos, numero, oculto)) {
        [self guardar];
        [_avisos bibliotecaCambiada];
    }
}

- (void)olvidarPC {
    _vez++;
    _alDia = NO;
    _fallos = 0;
    [_otraVez invalidate];
    _otraVez = nil;
    memset(_juegos, 0, sizeof *_juegos);
    [[NSFileManager defaultManager] removeItemAtPath:_carpeta error:nil];
    _escribir = YES;
    [_puente olvidarPC]; /* al final: puede avisar de otro PC ya listo */
    [_avisos bibliotecaCambiada];
}

#pragma mark - Lo que avisa el puente

- (void)mirarPC {
    if ([_puente estado].pc != LP_PC_LISTO) {
        _alDia = NO;
        _fallos = 0;
    } else if (!_alDia) {
        [self refrescar:nil];
    }
}

- (void)estadoCambiado {
    [self mirarPC];
    [_avisos estadoCambiado];
}

- (void)pinParaEscribir:(NSString *)pin {
    [_avisos pinParaEscribir:pin];
}

- (void)emparejado {
    [_avisos emparejado];
}

- (void)emparejarFallo:(LPClave)error {
    [_avisos emparejarFallo:error];
}

- (void)caratulaLista:(uint32_t)numero archivo:(NSString *)ruta {
    if (lp_biblioteca_buscar(_juegos, numero) == NULL) {
        return; /* de un juego que ya no está */
    }
    if (_escribir) {
        NSData *imagen = [NSData dataWithContentsOfFile:ruta];
        NSString *propia = [self caratulaEn:[self carpetaCaratulas] numero:numero];
        [self crearCarpeta:[self carpetaCaratulas]];
        if ([imagen writeToFile:propia atomically:YES]) {
            ruta = propia;
        }
    }
    [_avisos caratulaLista:numero archivo:ruta];
}

- (void)juegoTerminado:(LPClave)motivo {
    [_avisos juegoTerminado:motivo];
}

@end
