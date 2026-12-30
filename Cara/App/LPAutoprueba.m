/* No juzga: apunta lo que ve. Lo esperado está en tests/simulador/esperado.json, fuera de la app. */
#import "LPAutoprueba.h"
#import "LPAjustes.h"
#import "LPBiblioteca.h"
#import "LPConectar.h"
#import "LPDireccion.h"
#import "LPEmparejar.h"
#import "LPLicencias.h"
#import "LPDemo.h"
#import "LPInicioRaiz.h"
#import "LPPuenteConfig.h"
#import "LPTutorial.h"

#import "TemporaryApp.h"
#import "TemporaryHost.h"

#import "lp_guardado.h"
#import "lp_version.h"

/* Las pulsaciones de los menús; tests/test_inicio.py las lee y calcula lo que tiene que salir.
 * LPLecturas: la primera es lo que ya estaba pulsado; «x,y» es el stick. */
static NSString * const LPPulsacionesPestanas = @"abajo derecha arriba izquierda aceptar aceptar r1 r1 volver r1 l1 l1 l1";
static NSString * const LPPulsacionesCuadricula = @"r1 derecha derecha derecha derecha derecha abajo izquierda aceptar abajo derecha r1 arriba arriba volver l1 r1";
/* Del teclado recién abierto a lo encontrado con «e», pasando por una letra de más que se borra. */
static NSString * const LPPulsacionesBorrar = @"aceptar arriba derecha derecha derecha derecha derecha derecha derecha derecha derecha derecha aceptar volver aceptar";
static NSString * const LPPulsacionesBuscar = @"derecha derecha aceptar abajo derecha derecha derecha derecha derecha derecha derecha aceptar";
/* En el teclado de la dirección, desde el 6: escribe «6.j» y borra la «j»; y de la tecla de borrar a «Listo». */
static NSString * const LPPulsacionesDireccion =
    @"aceptar abajo abajo abajo abajo derecha aceptar arriba arriba izquierda aceptar arriba arriba derecha derecha derecha derecha aceptar";
static NSString * const LPPulsacionesListo = @"abajo aceptar";
static NSString * const LPLecturas = @"aceptar aceptar - aceptar aceptar 0.9,0 0.4,0 0,0 0.9,0 0,1";
/* Desde la portada de los ajustes: resolución, fluidez y datos, cada uno en su lista. */
static NSString * const LPPulsacionesPantalla = @"abajo abajo aceptar "
    "abajo aceptar abajo aceptar "  /* 1080p */
    "abajo aceptar arriba aceptar " /* 30 */
    "abajo aceptar abajo aceptar";  /* una muesca más */

/* Desde cualquier pantalla, por el menú rápido. Moverse antes de aceptar: nada más salir algo, aceptar no cuenta. */
static NSString * const LPPulsacionesAjustes = @"menu abajo abajo abajo aceptar";
static NSString * const LPPulsacionesOlvidar = @"menu abajo arriba aceptar";

/* En el orden de LPBoton. */
static NSArray<NSString *> *LPNombresBotones(void) {
    return @[@"arriba", @"abajo", @"izquierda", @"derecha", @"aceptar", @"volver", @"l1", @"r1"];
}

static UIWindow *LPVentana(void) {
    for (UIScene *escena in [UIApplication sharedApplication].connectedScenes) {
        if ([escena isKindOfClass:[UIWindowScene class]]) {
            return ((UIWindowScene *)escena).windows.firstObject;
        }
    }
    return nil;
}

static NSDictionary *LPNavegacionEnJSON(LPInicioRaiz *raiz) {
    return @{ @"pantallas": @(raiz.viewControllers.count),
              @"escucha": raiz.mando.escuchando ? @YES : @NO,
              @"gesto_atras": raiz.interactivePopGestureRecognizer.enabled ? @YES : @NO };
}

static NSString *LPTextoDe(LPClave clave) {
    return clave == LP_T_NINGUNO ? @"ninguno" : @(lp_texto(clave));
}

static NSString *LPNombreAccion(lp_accion accion) {
    switch (accion) {
        case LP_NADA:             return @"nada";
        case LP_ESPERAR:          return @"esperar";
        case LP_ENCENDER:         return @"encender";
        case LP_SIN_PERMISO:      return @"sin_permiso";
        case LP_NO_SE_ENCIENDE:   return @"no_se_enciende";
        case LP_EMPAREJAR:        return @"emparejar";
        case LP_PEDIR_LISTA:      return @"pedir_lista";
        case LP_LANZAR:           return @"lanzar";
        case LP_REANUDAR:         return @"reanudar";
        case LP_CERRAR_Y_LANZAR:  return @"cerrar_y_lanzar";
        case LP_PREGUNTAR:        return @"preguntar";
    }
    return @"?";
}

static NSDictionary *LPEstadoEnJSON(lp_estado e) {
    NSString *pc = e.pc == LP_PC_APAGADO ? @"apagado"
        : e.pc == LP_PC_SIN_EMPAREJAR ? @"sin_emparejar"
        : e.pc == LP_PC_LISTO ? @"listo" : @"buscando";
    return @{ @"pc": pc, @"abierto": @(e.abierto), @"escritorio": @(e.escritorio),
              @"puede_encender": e.puede_encender ? @YES : @NO };
}

static NSDictionary *LPDecisionEnJSON(lp_decision d) {
    return @{ @"accion": LPNombreAccion(d.accion), @"juego": @(d.juego), @"cerrar": @(d.cerrar) };
}

/* Une la lista con una biblioteca vacía, la guarda y la vuelve a leer. */
static NSDictionary *LPProbarBiblioteca(NSArray<LPJuegoPC *> *juegos) {
    lp_biblioteca *antes = calloc(1, sizeof *antes);
    lp_biblioteca *despues = calloc(1, sizeof *despues);
    lp_juego_pc *lista = calloc(juegos.count + 1, sizeof *lista);
    NSMutableDictionary *visto = [NSMutableDictionary dictionary];
    if (antes != NULL && despues != NULL && lista != NULL) {
        for (NSUInteger i = 0; i < juegos.count; i++) {
            lista[i].numero = juegos[i].numero;
            lista[i].nombre = [juegos[i].nombre UTF8String];
        }
        NSString *archivo = [NSTemporaryDirectory() stringByAppendingPathComponent:@"autoprueba.biblioteca"];
        lp_biblioteca_unir(antes, lista, juegos.count);
        visto[@"juegos"] = @(antes->n);
        visto[@"guardar"] = lp_guardado_guardar(antes, [archivo fileSystemRepresentation]) == LP_GUARDADO_BIEN ? @YES : @NO;
        visto[@"cargar"] = lp_guardado_cargar(despues, [archivo fileSystemRepresentation]) == LP_GUARDADO_BIEN ? @YES : @NO;
        visto[@"juegos_leidos"] = @(despues->n);
        size_t primero = 0;
        if (lp_biblioteca_vista(despues, &primero, 1) == 1) {
            visto[@"primero"] = @(despues->juegos[primero].nombre);
        }
    }
    free(antes);
    free(despues);
    free(lista);
    return visto;
}

/* La copia de la configuración, con los ajustes recién instalados y un PC inventado. */
static NSDictionary *LPProbarConfiguracion(void) {
    TemporaryHost *host = [[TemporaryHost alloc] init];
    host.uuid = @"inventado";
    host.activeAddress = @"pc.invalid";
    TemporaryApp *app = [[TemporaryApp alloc] init];
    app.host = host;
    app.id = @"101";
    app.name = @"inventado";
    StreamConfiguration *c = [LPPuenteConfig configuracionPara:app ventana:nil];
    return @{ @"ancho": @(c.width), @"alto": @(c.height), @"fps": @(c.frameRate), @"kbps": @(c.bitRate) };
}

@interface LPAutoprueba () <LPPuenteAvisos, LPMandoDestino>
@end

@implementation LPAutoprueba {
    NSMutableDictionary *_casos;
    NSMutableDictionary *_caso;
    NSMutableArray<dispatch_block_t> *_pasos;
    NSArray<LPJuegoPC *> *_juegos;
    LPDemo *_demo;
    NSMutableDictionary *_memoria;
    LPBiblioteca *_biblioteca;
    NSMutableIndexSet *_pausas;
    NSMutableIndexSet *_pausasCortas;
    NSMutableDictionary *_emparejar;
    NSMutableDictionary *_direccion;
    NSMutableDictionary *_tutorial;
    NSMutableDictionary *_menus;
    NSMutableDictionary *_ajustes;
    NSMutableDictionary *_conectar;
    NSMutableDictionary *_escenas;
    NSMutableDictionary *_pantallaJuegos;
    NSMutableDictionary *_capasJuegos;
    NSMutableArray<NSString *> *_lecturas;
    LPInicioRaiz *_raiz;
}

/* Se apunta sola: así no hace falta tocar ningún archivo original. */
+ (void)load {
    if (![[NSProcessInfo processInfo].arguments containsObject:@"-LPAutoprueba"]) {
        return;
    }
    [[NSNotificationCenter defaultCenter] addObserverForName:UIApplicationDidFinishLaunchingNotification
                                                      object:nil
                                                       queue:[NSOperationQueue mainQueue]
                                                  usingBlock:^(NSNotification *aviso) {
        /* Con un margen: la ventana se crea después de este aviso. */
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 2 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
            [[[LPAutoprueba alloc] init] empezar];
        });
    }];
}

+ (NSString *)archivo {
    NSString *carpeta = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES).firstObject;
    return [carpeta stringByAppendingPathComponent:@"resultado.json"];
}

#pragma mark - Lo que avisa el puente

- (void)estadoCambiado {
}

- (void)pinParaEscribir:(NSString *)pin {
    _caso[@"pin"] = pin; /* inventado: con un PC de verdad nunca se apunta */
}

- (void)emparejado {
    _caso[@"emparejado"] = @YES;
}

- (void)emparejarFallo:(LPClave)error {
    _caso[@"emparejar_fallo"] = LPTextoDe(error);
}

- (void)caratulaLista:(uint32_t)numero archivo:(NSString *)ruta {
    if ([UIImage imageWithContentsOfFile:ruta] != nil) {
        _caso[@"caratulas"] = @([_caso[@"caratulas"] integerValue] + 1);
    }
}

- (void)juegoTerminado:(LPClave)motivo {
}

#pragma mark - Pasos

/* Cada paso va detrás de lo que el anterior dejó en la cola principal. */
- (void)paso:(dispatch_block_t)bloque {
    [_pasos addObject:[bloque copy]];
}

- (void)seguir:(NSUInteger)i {
    if (i >= _pasos.count) {
        [self escribir];
        return;
    }
    _pasos[i]();
    int64_t espera = [_pausas containsIndex:i] ? (int64_t)(0.8 * NSEC_PER_SEC)
        : [_pausasCortas containsIndex:i] ? (int64_t)(0.15 * NSEC_PER_SEC) : 0;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, espera), dispatch_get_main_queue(), ^{
        [self seguir:i + 1];
    });
}

/* Tras el último paso apuntado, deja que iOS acabe de cambiar de pantalla. */
- (void)esperar {
    [_pausas addIndex:_pasos.count - 1];
}

- (void)empezarCaso:(NSString *)nombre situacion:(LPDemoSituacion)situacion abierto:(uint32_t)abierto {
    [self paso:^{
        self->_caso = [NSMutableDictionary dictionary];
        self->_casos[nombre] = self->_caso;
        self->_demo = [[LPDemo alloc] initConSituacion:situacion];
        if (abierto != 0) {
            self->_demo.abierto = abierto;
        }
        self->_demo.avisos = self;
        self->_juegos = nil;
    }];
    [self paso:^{
        lp_estado estado = [self->_demo estado];
        self->_caso[@"estado"] = LPEstadoEnJSON(estado);
        self->_caso[@"conectar"] = LPDecisionEnJSON(lp_decidir_conectar(&estado));
        self->_caso[@"tocar_101"] = LPDecisionEnJSON(lp_decidir_juego(&estado, 101));
        [self->_demo refrescar:^(LPClave error) {
            self->_caso[@"refrescar"] = LPTextoDe(error);
        }];
        [self->_demo pedirJuegos:^(NSArray<LPJuegoPC *> *juegos, LPClave error) {
            self->_juegos = juegos;
            self->_caso[@"pedir_juegos"] = LPTextoDe(error);
        }];
        [self->_demo pedirCaratulas];
    }];
    [self paso:^{
        if (self->_juegos != nil) {
            self->_caso[@"nombres"] = [self->_juegos valueForKey:@"nombre"];
            self->_caso[@"biblioteca"] = LPProbarBiblioteca(self->_juegos);
        }
    }];
}

- (void)apuntarDespues {
    [self paso:^{
        self->_caso[@"despues"] = LPEstadoEnJSON([self->_demo estado]);
    }];
}

static NSDictionary *LPRecordado(LPBiblioteca *biblioteca) {
    NSArray<LPJuegoGuardado *> *juegos = [biblioteca juegos];
    NSUInteger caratulas = 0;
    for (LPJuegoGuardado *juego in juegos) {
        if (juego.caratula != nil && [UIImage imageWithContentsOfFile:juego.caratula] != nil) {
            caratulas++;
        }
    }
    return @{ @"juegos": @(juegos.count), @"caratulas": @(caratulas), @"primero": juegos.firstObject.nombre ?: @"" };
}

/* Tras cerrar y abrir siguen los juegos: una biblioteca los aprende y otra nueva, con el PC apagado, los lee. */
- (void)probarMemoria {
    NSString *carpeta = [NSTemporaryDirectory() stringByAppendingPathComponent:@"autoprueba.memoria"];
    [self paso:^{
        [[NSFileManager defaultManager] removeItemAtPath:carpeta error:nil];
        self->_demo = [[LPDemo alloc] initConSituacion:LPDemoListo];
        self->_biblioteca = [[LPBiblioteca alloc] initConPuente:self->_demo carpeta:carpeta]; /* se refresca sola */
    }];
    [self paso:^{}]; /* la lista */
    [self paso:^{}]; /* las carátulas */
    [self paso:^{
        self->_memoria[@"antes"] = LPRecordado(self->_biblioteca);
        self->_demo = [[LPDemo alloc] initConSituacion:LPDemoApagado];
        self->_biblioteca = [[LPBiblioteca alloc] initConPuente:self->_demo carpeta:carpeta];
    }];
    [self paso:^{
        self->_memoria[@"reabierta"] = LPRecordado(self->_biblioteca);
        [self->_biblioteca olvidarPC];
        self->_memoria[@"olvidada"] = LPRecordado(self->_biblioteca);
    }];
}

#pragma mark - Los menús

- (void)boton:(LPBoton)boton {
    [_lecturas addObject:LPNombresBotones()[boton]];
}

/* Apunta «pestaña foco» después de cada pulsación, pasando por el reparto de la raíz. */
- (void)pulsar:(NSString *)pulsaciones {
    for (NSString *nombre in [pulsaciones componentsSeparatedByString:@" "]) {
        [_raiz pulsar:nombre];
        NSString *sitio = [NSString stringWithFormat:@"conectar %lu", (unsigned long)_raiz.inicio.pagina.foco];
        [_menus[@"pasos"] addObject:_raiz.inicio.pestana == LPPestanaConectar ? sitio : [_raiz.inicio.juegos loQueSeVe][@"sitio"]];
    }
}

- (void)probarLecturas {
    _lecturas = [NSMutableArray array];
    LPMando *mando = [[LPMando alloc] init];
    mando.destino = self;
    BOOL primera = YES;
    for (NSString *parte in [LPLecturas componentsSeparatedByString:@" "]) {
        LPLectura lectura = {0};
        lectura.aceptar = [parte isEqualToString:@"aceptar"];
        NSArray<NSString *> *ejes = [parte componentsSeparatedByString:@","];
        if (ejes.count == 2) {
            lectura.x = ejes[0].floatValue;
            lectura.y = ejes[1].floatValue;
        }
        if (primera) {
            [mando partirDe:lectura];
            primera = NO;
        } else {
            [mando leido:lectura];
        }
    }
    _menus[@"lecturas"] = _lecturas;
}

/* La ventana de verdad y, después, otra raíz igual con el puente de demostración. */
- (void)pasosDeLosMenus {
    [self paso:^{
        UIViewController *puesta = LPVentana().rootViewController;
        BOOL nuestra = [puesta isKindOfClass:[LPInicioRaiz class]];
        self->_menus[@"raiz"] = nuestra ? @"nuestra" : @"otra";
        self->_menus[@"escucha"] = nuestra && ((LPInicioRaiz *)puesta).mando.escuchando ? @YES : @NO;
        self->_demo = [[LPDemo alloc] initConSituacion:LPDemoListo];
        self->_raiz = [[LPInicioRaiz alloc] initConPuente:self->_demo];
        LPVentana().rootViewController = self->_raiz;
    }];
    [self esperar];
    [self paso:^{
        self->_menus[@"pasos"] = [NSMutableArray array];
        self->_menus[@"aceptados"] = [NSMutableArray array];
        /* Los botones de verdad, que solo apuntan que se han aceptado: con otros, el foco y la escena no cuadrarían.
         * En «Juegos», los de demostración: aquí no se abre ninguno. */
        NSMutableArray *aceptados = self->_menus[@"aceptados"];
        LPInicioPagina *pagina = self->_raiz.inicio.pagina;
        [pagina ponerTitulos:pagina.titulos columnas:pagina.columnas alAceptar:^(NSUInteger indice) {
            [aceptados addObject:[NSString stringWithFormat:@"conectar %lu", (unsigned long)indice]];
        }];
        [self pulsar:LPPulsacionesPestanas];
        [self pulsar:LPPulsacionesCuadricula];
        [self probarLecturas];
        [self->_raiz pushViewController:[[LPAjustes alloc] initConPuente:self->_demo] animated:NO];
    }];
    [self esperar];
    [self paso:^{
        NSUInteger antes = self->_raiz.viewControllers.count;
        [self->_raiz boton:LPBotonVolver];
        self->_menus[@"volver"] = @{ @"con_otra": @(antes), @"despues": @(self->_raiz.viewControllers.count) };
    }];
    [self esperar];
    [self paso:^{
        UIViewController *juego = [self->_demo pantallaParaJuego:101 nombre:@"inventado" ventana:LPVentana()];
        [self->_raiz pushViewController:juego animated:NO];
    }];
    [self esperar];
    [self paso:^{
        self->_menus[@"juego"] = LPNavegacionEnJSON(self->_raiz);
        /* Así sale la pantalla de juego de verdad. */
        [self->_raiz popToRootViewControllerAnimated:YES];
    }];
    [self esperar];
    [self paso:^{
        self->_menus[@"vuelta"] = LPNavegacionEnJSON(self->_raiz);
    }];
    /* El menú rápido fuera del juego, abierto y cerrado con el botón central; el interruptor se deja como estaba. */
    [self paso:^{
        LPMenuFuera *menu = self->_raiz.menu;
        NSMutableDictionary *fuera = [NSMutableDictionary dictionary];
        self->_menus[@"fuera"] = fuera;
        [self->_raiz pulsar:@"menu"];
        fuera[@"menu"] = menu.botones;
        fuera[@"abierto"] = LPNavegacionEnJSON(self->_raiz);
        [self->_raiz pulsar:@"abajo aceptar"];
        fuera[@"herramientas"] = menu.botones;
        [self->_raiz pulsar:@"abajo aceptar"];
        fuera[@"otra"] = menu.botones;
        [self->_raiz pulsar:@"abajo aceptar"];
        fuera[@"como_estaba"] = menu.botones;
        [self->_raiz pulsar:@"menu"];
        fuera[@"cerrado"] = menu.botones;
        fuera[@"despues"] = LPNavegacionEnJSON(self->_raiz);
    }];
    [self esperar];
}

#pragma mark - Ajustes y licencias

- (void)pulsarSinApuntar:(NSString *)pulsaciones {
    [_raiz pulsar:pulsaciones];
}

- (NSDictionary *)paginaDeAjustes {
    UIViewController *arriba = _raiz.topViewController;
    if (![arriba isKindOfClass:[LPAjustes class]]) {
        return @{};
    }
    return @{ @"titulo": ((LPAjustes *)arriba).titulo, @"filas": ((LPAjustes *)arriba).filas };
}

/* Entra desde el menú rápido con el mando, como el usuario, y pasa por todas las páginas. */
- (void)pasosDeLosAjustes {
    [self paso:^{
        self->_demo = [[LPDemo alloc] initConSituacion:LPDemoListo];
        self->_raiz = [[LPInicioRaiz alloc] initConPuente:self->_demo];
        LPVentana().rootViewController = self->_raiz;
    }];
    [self esperar];
    [self paso:^{
        [self pulsarSinApuntar:LPPulsacionesAjustes];
    }];
    [self esperar];
    [self paso:^{
        self->_ajustes[@"portada"] = [self paginaDeAjustes];
        [self pulsarSinApuntar:LPPulsacionesPantalla];
        self->_ajustes[@"pantalla"] = [self paginaDeAjustes];
        LPCalidad *c = [self->_demo calidad];
        self->_ajustes[@"calidad"] = @{ @"ancho": @(c.ancho), @"alto": @(c.alto),
                                        @"fps": @(c.fps), @"kbps": @(c.kbps) };
    }];
    [self esperar]; /* con las animaciones acabadas, el mismo camino por la lista larga y el diálogo */
    [self paso:^{
        [self pulsarSinApuntar:@"arriba arriba aceptar abajo aceptar"]; /* 4K, que pregunta */
        self->_ajustes[@"dialogo"] = [self paginaDeAjustes][@"titulo"] ?: @"";
        [self pulsarSinApuntar:@"izquierda aceptar"]; /* «Cancelar»: sigue en la lista */
        self->_ajustes[@"tras_cancelar"] = [self paginaDeAjustes];
        [self pulsarSinApuntar:@"volver volver abajo abajo aceptar"];
    }];
    [self esperar];
    [self paso:^{
        self->_ajustes[@"licencias"] = [self paginaDeAjustes][@"titulo"] ?: @"";
        self->_ajustes[@"licencias_enteras"] =
            [[LPLicencias texto] containsString:@"GNU GENERAL PUBLIC LICENSE"] ? @YES : @NO;
        [self pulsarSinApuntar:@"abajo r1 volver"];
        self->_ajustes[@"tras_volver"] = LPNavegacionEnJSON(self->_raiz);
        [self pulsarSinApuntar:@"volver"];
    }];
    [self esperar];
    [self paso:^{
        self->_ajustes[@"al_salir"] = LPNavegacionEnJSON(self->_raiz);
    }];
}

#pragma mark - Conectar

- (NSDictionary *)paginaDeConectar {
    LPInicioPagina *pagina = _raiz.inicio.pagina;
    return @{ @"mensaje": pagina.mensaje ?: @"", @"botones": pagina.titulos };
}

- (void)ponerRaizEn:(LPDemoSituacion)situacion {
    [self paso:^{
        self->_demo = [[LPDemo alloc] initConSituacion:situacion];
        self->_raiz = [[LPInicioRaiz alloc] initConPuente:self->_demo];
        LPVentana().rootViewController = self->_raiz;
    }];
}

/* Deja pasar lo que el puente y la biblioteca tengan pendiente, sin gastar tiempo. */
- (void)reposar {
    for (int i = 0; i < 6; i++) {
        [self paso:^{}];
    }
}

/* Si la escena está pintada donde dice el C, y qué se puede tocar en ella. No apunta sitios: cambian con la piel. */
- (void)apuntarEscena:(NSString *)nombre {
    LPEscenaVista *escena = _raiz.inicio.escena;
    [escena layoutIfNeeded];
    _escenas[nombre] = @{ @"pintada": escena.pintada ? @YES : @NO, @"descolocadas": @(escena.descolocadas),
                          @"toques": escena.toques, @"anillos": @(escena.anillos),
                          @"anillos_en_marcha": @(escena.anillosEnMarcha),
                          @"consejos_en_marcha": @(escena.consejosEnMarcha) };
}

/* Pulsa como el usuario; «al_momento» es lo que se ve antes de que el PC conteste. */
- (void)pulsar:(NSString *)pulsaciones alMomento:(NSString *)alMomento despues:(NSString *)despues {
    [self paso:^{
        [self pulsarSinApuntar:pulsaciones];
        if (alMomento != nil) {
            self->_conectar[alMomento] = [self paginaDeConectar];
            [self apuntarEscena:alMomento];
        }
    }];
    [self reposar];
    [self paso:^{
        self->_conectar[despues] = [self paginaDeConectar];
    }];
}

/* El PC cambia solo; con «motivo», justo después de que una partida acabe por él. */
- (void)ponerPC:(LPDemoSituacion)situacion tras:(LPClave)motivo {
    [self paso:^{
        if (motivo != LP_T_NINGUNO) {
            [self->_raiz.biblioteca juegoTerminado:motivo];
        }
        self->_demo.situacion = situacion;
        [self->_raiz.biblioteca estadoCambiado];
    }];
    [self reposar];
}

/* Del PC apagado al juego, y luego se olvida el PC desde el menú rápido (así la de demostración queda limpia). */
- (void)pasosDeConectar {
    [self ponerRaizEn:LPDemoApagado];
    [self esperar]; /* iOS la coloca en su siguiente fotograma: antes, la escena está sin pintar y sin botones */
    [self paso:^{
        self->_conectar[@"apagado"] = [self paginaDeConectar];
        [self apuntarEscena:@"apagado"];
    }];
    /* El único botón: primero con un PC que no se despierta, y «volver» deja probar otra vez. */
    [self paso:^{
        self->_demo.dormido = YES;
    }];
    [self pulsar:@"aceptar" alMomento:@"conectando" despues:@"sin_conexion"];
    [self pulsar:@"volver" alMomento:nil despues:@"apagado_otra_vez"];
    [self paso:^{
        self->_demo.dormido = NO;
    }];
    /* Se enciende y entra directo al escritorio: no pregunta qué abrir. */
    [self paso:^{
        [self pulsarSinApuntar:@"aceptar"];
        self->_conectar[@"encendiendo"] = [self paginaDeConectar];
        [self apuntarEscena:@"encendiendo"];
    }];
    [self reposar];
    [self esperar];
    [self paso:^{
        self->_conectar[@"lanzado"] = LPNavegacionEnJSON(self->_raiz);
        [self apuntarEscena:@"esperando"]; /* la misma, ya en la pantalla de juego */
        self->_conectar[@"estado"] = LPEstadoEnJSON([self->_demo estado]);
        [self->_raiz popToRootViewControllerAnimated:YES];
    }];
    [self esperar];
    [self paso:^{
        self->_conectar[@"jugando"] = [self paginaDeConectar];
    }];
    /* Se corta la partida y el PC cambia dos veces: el motivo sigue ahí hasta que se hace algo. */
    [self ponerPC:LPDemoApagado tras:LP_T_ERR_CORTADA];
    [self paso:^{
        self->_conectar[@"cortada"] = [self paginaDeConectar];
    }];
    [self ponerPC:LPDemoJugando tras:LP_T_NINGUNO];
    [self paso:^{
        self->_conectar[@"cortada_y_vuelve"] = [self paginaDeConectar];
    }];
    [self pulsar:@"volver" alMomento:nil despues:@"cortada_leida"];
    /* «Cerrar juego»: mientras el PC contesta no se ofrece seguir. */
    [self paso:^{
        [self->_demo cerrarJuego:^(LPClave error) {
        }];
        self->_conectar[@"cerrando"] = [self paginaDeConectar];
    }];
    [self reposar];
    [self paso:^{
        self->_conectar[@"cerrado"] = [self paginaDeConectar];
    }];
    [self paso:^{
        [self pulsarSinApuntar:LPPulsacionesOlvidar];
        LPMenuFuera *pregunta = self->_raiz.menu;
        self->_conectar[@"olvidar"] = @{ @"mensaje": pregunta.mensaje, @"botones": pregunta.botones };
        [self pulsarSinApuntar:@"arriba aceptar"]; /* el foco empieza en «Cancelar» */
    }];
    [self esperar];
    [self paso:^{
        self->_conectar[@"olvidado"] = [self paginaDeConectar];
        self->_conectar[@"estado_olvidado"] = LPEstadoEnJSON([self->_demo estado]);
        self->_conectar[@"recordado"] = LPRecordado(self->_raiz.biblioteca);
    }];
    /* Se abre sin conocer ningún PC y no aparece; «Buscar otra vez», en «Emparejar», da con dos. */
    [self paso:^{
        [LPEmparejar buscarDurante:0.05];
        self->_demo = [[LPDemo alloc] initConSituacion:LPDemoSinEmparejar];
        [self->_demo olvidarPC];
        self->_demo.escondido = YES;
        self->_raiz = [[LPInicioRaiz alloc] initConPuente:self->_demo];
        LPVentana().rootViewController = self->_raiz;
    }];
    [self esperar];
    [self paso:^{
        self->_conectar[@"sin_ningun_pc"] = [self paginaDeConectar];
        [self pulsarSinApuntar:@"aceptar"];
    }];
    [self esperar];
    [self paso:^{
        self->_emparejar[@"sin_pc"] = [self loQueSeVeAlEmparejar];
        [LPEmparejar buscarDurante:20];
        self->_demo.escondido = NO;
        [self pulsarSinApuntar:@"triangulo"]; /* «Buscar otra vez» */
    }];
    [self reposar];
    [self paso:^{
        self->_emparejar[@"encontrado"] = [self loQueSeVeAlEmparejar];
        [self pulsarSinApuntar:@"volver"];
    }];
    [self esperar];
    [self paso:^{
        self->_conectar[@"sin_emparejar"] = [self paginaDeConectar];
    }];
}

#pragma mark - Juegos

/* Pulsa y apunta lo que se ve en «Juegos» o «Buscar» al momento, y otra vez cuando el PC ha contestado. */
- (void)enJuegos:(NSString *)pulsaciones alMomento:(NSString *)alMomento despues:(NSString *)despues {
    void (^apuntar)(NSString *) = ^(NSString *nombre) {
        if (nombre != nil) {
            LPJuegosVista *vista = self->_raiz.inicio.juegos.vista;
            [LPVentana() layoutIfNeeded];
            self->_pantallaJuegos[nombre] = [self->_raiz.inicio.juegos loQueSeVe];
            self->_capasJuegos[@"pintadas"] = @([self->_capasJuegos[@"pintadas"] integerValue] + vista.pintada);
            self->_capasJuegos[@"descolocadas"] =
                @([self->_capasJuegos[@"descolocadas"] integerValue] + (NSInteger)vista.descolocadas);
        }
    };
    [self paso:^{
        [LPVentana() layoutIfNeeded]; /* sin tamaño, la cruceta no sabe a dónde ir */
        [self->_raiz pulsar:pulsaciones];
        apuntar(alMomento);
    }];
    [self reposar];
    [self paso:^{
        apuntar(despues);
    }];
}

/* Pulsa, apunta con qué juego abierto se ha quedado el PC y sale de él. */
- (void)enJuegos:(NSString *)pulsaciones alMomento:(NSString *)alMomento abre:(NSString *)nombre {
    [self enJuegos:pulsaciones alMomento:alMomento despues:nil];
    [self esperar];
    [self paso:^{
        self->_pantallaJuegos[nombre] = @{ @"abierto": @([self->_demo estado].abierto),
                                           @"pantallas": @(self->_raiz.viewControllers.count) };
        [self->_raiz popToRootViewControllerAnimated:YES];
    }];
    [self esperar];
}

- (void)pasosDeJuegos {
    [self ponerRaizEn:LPDemoSinEmparejar];
    [self enJuegos:@"r1" alMomento:nil despues:@"ninguno"];
    /* Un PC que solo tiene el escritorio: no se enseña, se puede salir y «Conectar» lo abre. */
    [self paso:^{
        self->_demo = [[LPDemo alloc] initConSituacion:LPDemoListo];
        self->_demo.cuantos = 1;
        self->_raiz = [[LPInicioRaiz alloc] initConPuente:self->_demo];
        LPVentana().rootViewController = self->_raiz;
    }];
    [self reposar];
    [self enJuegos:@"r1" alMomento:nil despues:@"solo_escritorio"];
    [self enJuegos:@"aceptar" alMomento:nil despues:@"solo_escritorio_dentro"];
    [self enJuegos:@"volver l1 aceptar" alMomento:nil abre:@"solo_escritorio_conectar"];
    /* Con todos los juegos, y el escritorio como lo último que se abrió. */
    [self ponerRaizEn:LPDemoListo];
    [self reposar];
    [self enJuegos:@"r1" alMomento:nil despues:@"lista"];
    [self enJuegos:@"aceptar" alMomento:@"conectando" abre:@"lanzado"];
    [self enJuegos:@"derecha aceptar" alMomento:nil despues:@"preguntar"];
    [self enJuegos:@"volver" alMomento:nil despues:@"cancelado"];
    [self enJuegos:@"aceptar" alMomento:nil despues:@"preguntar_otra_vez"];
    /* Aceptar nada más salir la ventana no cuenta: antes, moverse. */
    [self enJuegos:@"izquierda derecha aceptar" alMomento:nil abre:@"cerrado_y_lanzado"];
    [self enJuegos:@"abajo aceptar" alMomento:nil despues:@"biblioteca"];
    [self enJuegos:@"arriba aceptar" alMomento:nil despues:@"por_nombre"];
    [self enJuegos:@"r1 volver derecha aceptar" alMomento:nil despues:@"nube"];
    [self enJuegos:@"volver r1" alMomento:nil despues:@"teclado"];
    [self enJuegos:LPPulsacionesBorrar alMomento:nil despues:@"borrado"];
    [self enJuegos:LPPulsacionesBuscar alMomento:nil despues:@"hallados"];
    [self enJuegos:@"derecha derecha derecha derecha aceptar" alMomento:nil despues:@"ver_todo"];
    [self ponerRaizEn:LPDemoApagado];
    [self reposar];
    [self enJuegos:@"r1" alMomento:nil despues:@"apagado"];
    /* Al encenderse, el PC da otros números: tiene que abrirse el mismo juego con el suyo de ahora. */
    [self paso:^{
        self->_demo.corrimiento = 50;
    }];
    [self enJuegos:@"aceptar" alMomento:@"encendiendo" abre:@"encendido_y_lanzado"];
    [self paso:^{
        [self->_raiz.biblioteca olvidarPC]; /* la de demostración queda limpia */
    }];
}

#pragma mark - Emparejar y añadir por dirección

/* Sin transiciones basta un instante: la vuelta de simulador solo espera unos segundos. */
- (void)esperarPoco {
    [_pausasCortas addIndex:_pasos.count - 1];
}

- (void)pulsarYEsperar:(NSString *)pulsaciones {
    [self paso:^{
        [self pulsarSinApuntar:pulsaciones];
    }];
    [self esperarPoco];
    [self reposar];
}

- (NSDictionary *)loQueSeVeAlEmparejar {
    UIViewController *arriba = _raiz.topViewController;
    if (![arriba isKindOfClass:[LPEmparejar class]]) {
        return @{};
    }
    LPEmparejar *pantalla = (LPEmparejar *)arriba;
    return @{ @"mensaje": pantalla.mensaje ?: @"", @"pin": pantalla.pin ?: @"", @"botones": pantalla.botones };
}

/* Cuántas pantallas hay, cómo está el PC y qué se ve en «Conectar». */
- (NSDictionary *)comoHaQuedado {
    return @{ @"pantallas": @(_raiz.viewControllers.count),
              @"estado": LPEstadoEnJSON([_demo estado])[@"pc"],
              @"conectar": [self paginaDeConectar] };
}

/* Todo con el puente de demostración: el PIN que se apunta es el inventado. */
- (void)pasosDeEmparejar {
    [self paso:^{
        [UIView setAnimationsEnabled:NO];
    }];
    [self ponerRaizEn:LPDemoSinEmparejar];
    [self esperarPoco];
    [self reposar];
    [self pulsarYEsperar:@"aceptar"];
    [self paso:^{
        self->_emparejar[@"vistos"] = [self loQueSeVeAlEmparejar];
    }];
    [self pulsarYEsperar:@"aceptar"]; /* la tarjeta del primero */
    [self paso:^{
        self->_emparejar[@"pin"] = [self loQueSeVeAlEmparejar];
    }];
    [self pulsarYEsperar:@"volver"];
    /* Si volver a la lista no hubiera cancelado, esto lo emparejaría. */
    [self paso:^{
        [self->_demo confirmarPIN];
    }];
    [self reposar];
    [self paso:^{
        NSMutableDictionary *visto = [[self loQueSeVeAlEmparejar] mutableCopy];
        visto[@"estado"] = LPEstadoEnJSON([self->_demo estado])[@"pc"];
        self->_emparejar[@"cancelado"] = visto;
    }];
    [self pulsarYEsperar:@"aceptar"]; /* la misma tarjeta */
    [self paso:^{
        UIViewController *arriba = self->_raiz.topViewController;
        if ([arriba isKindOfClass:[LPEmparejar class]]) {
            [(LPEmparejar *)arriba emparejarFallo:LP_T_ERR_PIN];
        }
        self->_emparejar[@"pin_mal"] = [self loQueSeVeAlEmparejar];
        [self pulsarSinApuntar:@"volver"]; /* cierra el aviso, no la pantalla */
        self->_emparejar[@"elegir"] = [self loQueSeVeAlEmparejar];
        [self pulsarSinApuntar:@"aceptar"]; /* la tarjeta del PC */
    }];
    [self reposar];
    [self paso:^{
        self->_emparejar[@"otro_pin"] = [self loQueSeVeAlEmparejar];
        [self->_demo confirmarPIN];
    }];
    [self reposar];
    [self esperarPoco];
    [self paso:^{
        self->_emparejar[@"hecho"] = [self comoHaQuedado];
    }];

    /* Se entra desde «Emparejar» y se olvida el PC ya dentro, como si la búsqueda no lo encontrara. Al añadirlo se
     * vuelve a «Emparejar», que pide el PIN sin tocar nada más. */
    [self ponerRaizEn:LPDemoApagado];
    [self esperarPoco];
    [self reposar];
    [self paso:^{
        self->_demo.dormido = YES;
    }];
    [self pulsarYEsperar:@"aceptar"]; /* no aparece */
    [self pulsarYEsperar:@"aceptar"]; /* «Emparejar un PC» */
    [self paso:^{
        self->_emparejar[@"buscando"] = [self loQueSeVeAlEmparejar];
    }];
    [self pulsarYEsperar:@"triangulo"]; /* «Añadir por dirección» */
    /* El mando no escribe hasta que las teclas han subido: se les da el doble de lo que tardan. */
    [self esperar];
    [self paso:^{}];
    [self esperar];
    [self paso:^{
        UIViewController *arriba = self->_raiz.topViewController;
        if ([arriba isKindOfClass:[LPDireccion class]]) {
            LPDireccion *pantalla = (LPDireccion *)arriba;
            self->_direccion[@"pantalla"] = @{ @"mensaje": pantalla.mensaje ?: @"", @"botones": pantalla.botones };
            pantalla.texto = @"";
            [self pulsarSinApuntar:LPPulsacionesDireccion];
            self->_direccion[@"escrita"] = pantalla.texto;
        }
        [self->_raiz.biblioteca olvidarPC]; /* y así la de demostración queda limpia */
    }];
    [self reposar];
    [self pulsarYEsperar:LPPulsacionesListo];
    [self paso:^{
        self->_direccion[@"anadida"] = [self loQueSeVeAlEmparejar];
        [UIView setAnimationsEnabled:YES];
    }];
}

#pragma mark - El PC, desde los ajustes

/* «Cuenta» y «Red»: emparejar otro y dejarlo, emparejarlo, y olvidarlo. Acaba sin ningún PC: la de demostración, limpia. */
- (void)pasosDeLaCuenta {
    NSMutableDictionary *pc = [NSMutableDictionary dictionary];
    [self paso:^{
        self->_ajustes[@"pc"] = pc;
        [UIView setAnimationsEnabled:NO];
    }];
    [self ponerRaizEn:LPDemoListo];
    [self esperarPoco];
    [self reposar];
    [self paso:^{
        [self->_raiz pushViewController:[[LPAjustes alloc] initConPuente:self->_demo] animated:NO];
    }];
    [self esperarPoco];
    [self pulsarYEsperar:@"derecha abajo aceptar"];
    [self paso:^{
        pc[@"emparejado"] = [self paginaDeAjustes];
        [self pulsarSinApuntar:@"abajo abajo aceptar"];
        LPAjustes *ajustes = (LPAjustes *)self->_raiz.topViewController;
        if ([ajustes isKindOfClass:[LPAjustes class]]) {
            pc[@"olvidar"] = @{ @"mensaje": ajustes.mensaje ?: @"", @"botones": ajustes.botones };
        }
        [self pulsarSinApuntar:@"aceptar arriba"]; /* el foco empieza en «Cancelar»: no se olvida nada */
    }];
    [self pulsarYEsperar:@"aceptar"];
    [self pulsarYEsperar:@"aceptar"]; /* su tarjeta */
    [self paso:^{
        pc[@"otro_pin"] = [self loQueSeVeAlEmparejar][@"pin"] ?: @"";
    }];
    [self pulsarYEsperar:@"volver volver"]; /* a la lista, y fuera */
    [self paso:^{
        pc[@"dejado"] = [self paginaDeAjustes];
    }];
    [self pulsarYEsperar:@"aceptar"];
    [self pulsarYEsperar:@"aceptar"];
    [self paso:^{
        [self->_demo confirmarPIN];
    }];
    [self reposar];
    [self esperarPoco];
    [self paso:^{
        pc[@"otro"] = [self paginaDeAjustes];
    }];
    [self pulsarYEsperar:@"abajo aceptar derecha aceptar"];
    [self paso:^{
        pc[@"olvidado"] = [self paginaDeAjustes];
        pc[@"recordado"] = LPRecordado(self->_raiz.biblioteca);
    }];
    [self pulsarYEsperar:@"volver arriba izquierda aceptar"];
    [self paso:^{
        pc[@"red"] = [self paginaDeAjustes];
    }];
    [self pulsarYEsperar:@"aceptar"];
    [self paso:^{
        pc[@"estado"] = [self paginaDeAjustes];
        [UIView setAnimationsEnabled:YES];
    }];
}

#pragma mark - El tutorial del menú rápido

- (NSDictionary *)loQueSeVeEnElTutorial {
    UIViewController *arriba = _raiz.topViewController;
    if (![arriba isKindOfClass:[LPTutorial class]]) {
        return @{};
    }
    LPTutorial *tutorial = (LPTutorial *)arriba;
    return @{ @"textos": tutorial.textos, @"menu": tutorial.menuPuesto ? @YES : @NO,
              @"navegacion": LPNavegacionEnJSON(_raiz) };
}

/* «Volver» no se lo salta; con el menú abierto, lo cierra y se acaba. */
- (void)pasosDelTutorial {
    [self ponerRaizEn:LPDemoListo];
    [self esperar];
    [self paso:^{
        [self->_raiz pushViewController:[[LPTutorial alloc] init] animated:NO];
    }];
    [self esperar];
    [self paso:^{
        [self pulsarSinApuntar:@"volver"];
        self->_tutorial[@"abrir"] = [self loQueSeVeEnElTutorial];
        [(LPTutorial *)self->_raiz.topViewController pasa:LP_TU_TARDA];
        self->_tutorial[@"reserva"] = [self loQueSeVeEnElTutorial];
        [(LPTutorial *)self->_raiz.topViewController pasa:LP_TU_CENTRAL];
        self->_tutorial[@"cerrar"] = [self loQueSeVeEnElTutorial];
    }];
    [self esperar];
    [self paso:^{
        [self pulsarSinApuntar:@"volver"];
    }];
    [self esperar];
    [self paso:^{}];
    [self esperar];
    [self paso:^{
        self->_tutorial[@"acabado"] = @{ @"navegacion": LPNavegacionEnJSON(self->_raiz),
                                         @"sabe": [LPTutorial sabeAbrirElMenu] ? @YES : @NO };
    }];
}

- (void)empezar {
    [[NSFileManager defaultManager] removeItemAtPath:[LPAutoprueba archivo] error:nil];
    _casos = [NSMutableDictionary dictionary];
    _pasos = [NSMutableArray array];
    _memoria = [NSMutableDictionary dictionary];
    _pausas = [NSMutableIndexSet indexSet];
    _menus = [NSMutableDictionary dictionary];
    _ajustes = [NSMutableDictionary dictionary];
    _conectar = [NSMutableDictionary dictionary];
    _pausasCortas = [NSMutableIndexSet indexSet];
    _emparejar = [NSMutableDictionary dictionary];
    _direccion = [NSMutableDictionary dictionary];
    _tutorial = [NSMutableDictionary dictionary];
    _pantallaJuegos = [NSMutableDictionary dictionary];
    _capasJuegos = [NSMutableDictionary dictionary];
    _escenas = [NSMutableDictionary dictionary];

    [self empezarCaso:@"apagado" situacion:LPDemoApagado abierto:0];
    [self paso:^{ [self->_demo encender]; }];
    [self apuntarDespues];

    [self empezarCaso:@"sin_emparejar" situacion:LPDemoSinEmparejar abierto:0];
    [self paso:^{ [self->_demo emparejar]; }];
    [self paso:^{ [self->_demo confirmarPIN]; }];
    [self apuntarDespues];

    [self empezarCaso:@"listo" situacion:LPDemoListo abierto:0];
    [self paso:^{
        UIViewController *pantalla = [self->_demo pantallaParaJuego:101 nombre:@"inventado" ventana:nil];
        self->_caso[@"pantalla"] = pantalla != nil ? @YES : @NO;
    }];
    [self apuntarDespues];

    [self empezarCaso:@"jugando" situacion:LPDemoJugando abierto:0];
    [self paso:^{
        [self->_demo cerrarJuego:^(LPClave error) {
            self->_caso[@"cerrar"] = LPTextoDe(error);
        }];
    }];
    [self apuntarDespues];

    [self empezarCaso:@"escritorio_abierto" situacion:LPDemoJugando abierto:100];
    [self probarMemoria];
    [self pasosDeLosMenus];
    [self pasosDeLosAjustes];
    [self pasosDeConectar];
    [self pasosDeJuegos];
    [self pasosDeEmparejar];
    [self pasosDeLaCuenta];
    [self pasosDelTutorial];

    [self seguir:0];
}

- (void)escribir {
    NSDictionary *todo = @{ @"version": @(lp_version()),
                            @"configuracion": LPProbarConfiguracion(),
                            @"casos": _casos,
                            @"memoria": _memoria,
                            @"menus": _menus,
                            @"ajustes": _ajustes,
                            @"conectar": _conectar,
                            @"emparejar": _emparejar,
                            @"direccion": _direccion,
                            @"tutorial": _tutorial,
                            @"escena": _escenas,
                            @"capas_juegos": _capasJuegos,
                            @"pantalla_juegos": _pantallaJuegos };
    NSData *json = [NSJSONSerialization dataWithJSONObject:todo
                                                   options:NSJSONWritingPrettyPrinted | NSJSONWritingSortedKeys
                                                     error:nil];
    [json writeToFile:[LPAutoprueba archivo] atomically:YES];
}

@end
