#import "LPJuegos.h"
#import "LPIndiceNube.h"
#import "LPSonido.h"
#import "LPSonidoPasos.h"
#import "LPTeclas.h"
#import "LPVela.h"
#import "LPWeb.h"

#import "lp_indice.h"
#import "lp_juegos.h"
#import "lp_pc.h"
#import "lp_pulsar.h"

#import <ImageIO/ImageIO.h>

/* [APROX] Sin medir. Las esperas son las de «Conectar». */
static const NSTimeInterval LPEsperaBuscar = 20;
static const NSTimeInterval LPEsperaEncender = 120;
static const CGFloat LPLadoMiniatura = 444; /* píxeles: la casilla del iPhone más grande, a 3x */

/* Cuadrada, recortada por el centro y del tamaño de la casilla: 256 carátulas enteras no caben en memoria.
 * nil si no es una imagen, o si es la que da el PC de los que no tienen: guardada de antes puede estar. */
static UIImage *LPMiniatura(NSString *ruta) {
    CGImageSourceRef fuente = CGImageSourceCreateWithURL((__bridge CFURLRef)[NSURL fileURLWithPath:ruta], NULL);
    if (fuente == NULL) {
        return nil;
    }
    NSDictionary *medidas = CFBridgingRelease(CGImageSourceCopyPropertiesAtIndex(fuente, 0, NULL));
    CGFloat ancho = [medidas[(id)kCGImagePropertyPixelWidth] doubleValue];
    CGFloat alto = [medidas[(id)kCGImagePropertyPixelHeight] doubleValue];
    if (lp_ct_es_de_relleno(ancho, alto)) {
        CFRelease(fuente);
        return nil;
    }
    CGFloat largo = MIN(ancho, alto) > 0 ? MIN(4, MAX(ancho, alto) / MIN(ancho, alto)) : 1;
    NSDictionary *opciones = @{ (id)kCGImageSourceCreateThumbnailFromImageAlways: @YES,
                                (id)kCGImageSourceShouldCacheImmediately: @YES,
                                (id)kCGImageSourceThumbnailMaxPixelSize: @(ceil(LPLadoMiniatura * largo)) };
    CGImageRef imagen = CGImageSourceCreateThumbnailAtIndex(fuente, 0, (__bridge CFDictionaryRef)opciones);
    CFRelease(fuente);
    if (imagen == NULL) {
        return nil;
    }
    UIImage *entera = [UIImage imageWithCGImage:imagen];
    CGImageRelease(imagen);
    UIGraphicsImageRendererFormat *formato = [[UIGraphicsImageRendererFormat alloc] init];
    formato.scale = 1;
    formato.opaque = YES;
    formato.preferredRange = UIGraphicsImageRendererFormatRangeStandard;
    CGFloat lado = MAX(1, MIN(LPLadoMiniatura, MIN(entera.size.width, entera.size.height)));
    CGFloat veces = lado / MAX(1, MIN(entera.size.width, entera.size.height));
    CGSize dentro = CGSizeMake(entera.size.width * veces, entera.size.height * veces);
    return [[[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(lado, lado) format:formato]
        imageWithActions:^(UIGraphicsImageRendererContext *contexto) {
            [entera drawInRect:CGRectMake((lado - dentro.width) / 2, (lado - dentro.height) / 2, dentro.width, dentro.height)];
        }];
}

/* Un texto del catálogo, a su sitio sin partir letras. */
static void LPCopiar(char *fin, size_t cabe, NSString *que) {
    lp_in_copiar(fin, cabe, que.UTF8String ?: "");
}

/* El número solo no vale: el PC puede dárselo a otro juego. */
static NSString *LPClaveCaratula(LPJuegoGuardado *juego) {
    return [NSString stringWithFormat:@"%u %@", juego.numero, juego.nombre];
}

@implementation LPJuegos {
    id<LPPuente> _puente;
    LPBiblioteca *_biblioteca;
    __weak UIViewController *_inicio;

    BOOL _puesta; /* su pestaña es la que se ve */
    lp_je_datos _datos; /* página, foco y lo escrito */
    NSMutableData *_catalogo; /* un lp_catalogo */

    lp_ju_fase _fase;
    LPClave _error;
    BOOL _deLaPartida;  /* ese error es de cómo acabó una partida */
    lp_pc _pc;          /* el último visto: al cambiar, un error de conexión puede dejar de valer */
    NSTimer *_espera;
    lp_pulsar _pulsar;  /* aquí también: el dedo no pasa por el mando */
    NSUInteger _vez;    /* cambia a cada paso: lo que llegue de antes no vale */
    uint32_t _numero;   /* el tocado */
    uint32_t _web;      /* el de nube, solo mientras se empuja su pantalla */
    NSString *_nombre;  /* el suyo */
    uint32_t _abierto;  /* el otro, por el que se pregunta */
    uint32_t _permiso;  /* el que ha dicho que se puede cerrar */
    uint32_t _elegido;  /* el de las opciones */
    char _suNombre[LP_NOMBRE_MAX]; /* el que se lee en ellas: la ventana lo apunta, y la lista puede cambiar */
    BOOL _yaEncendido;  /* en esta pulsación ya se ha probado a encender el PC */

    NSArray<LPJuegoGuardado *> *_todos;
    NSMutableDictionary<NSString *, id> *_caratulas; /* NSNull = pedida; @NO = no se puede abrir */
    dispatch_queue_t _cola;
    BOOL _soltadas; /* se está jugando: no se carga ninguna */

    LPIndiceNube *_indice;  /* el catálogo de la nube; nil en la demostración y sin direcciones */
    NSString *_anadiendo;   /* el código del resultado por el que se pregunta */
}

- (instancetype)initConPuente:(id<LPPuente>)puente
                   biblioteca:(LPBiblioteca *)biblioteca
                       inicio:(UIViewController *)inicio {
    self = [super init];
    _puente = puente;
    _biblioteca = biblioteca;
    _inicio = inicio;
    _error = LP_T_NINGUNO;
    _pc = [puente estado].pc;
    _caratulas = [NSMutableDictionary dictionary];
    _catalogo = [NSMutableData dataWithLength:sizeof(lp_catalogo)];
    _datos.catalogo = _catalogo.bytes;
    _cola = dispatch_queue_create("lp.juegos.caratulas",
                                  dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL, QOS_CLASS_UTILITY, 0));
    _vista = [[LPJuegosVista alloc] initWithFrame:CGRectZero];
    _vista.catalogo = _catalogo;
    __weak LPJuegos *yo = self;
    _vista.alTocar = ^(lp_je_sitio sitio) {
        [yo aceptado:sitio];
    };
    _vista.alMantener = ^BOOL(lp_je_sitio sitio) {
        return [yo mantenida:sitio escrita:NO]; /* con el dedo se escribe al soltar */
    };
    _vista.caratula = ^UIImage *(uint32_t numero) {
        return [yo caratula:numero];
    };
    _indice = biblioteca.nube.pagina == nil ? [[LPIndiceNube alloc] init] : nil; /* la demostración no sale a internet */
    _datos.indice = _indice.indice;
    _datos.estado_indice = _indice != nil ? _indice.estado : LP_JE_IN_NO;
    _indice.alCambiar = ^{
        [yo catalogoCambiado];
    };
    _vista.alHueco = ^(uint32_t numero) {
        [yo pedirImagen:numero];
    };
    [self leer];
    lp_je_abrir(&_datos, LP_JE_INICIO);
    [self pintar];
    return self;
}

- (void)dealloc {
    [_espera invalidate];
}

#pragma mark - Lo recordado

- (void)leer {
    LPJuegoGuardado *antes = [self juego:lp_je_enfocado(&_datos)];
    NSString *enfocado = antes.nombre;
    NSMutableDictionary<NSString *, id> *caratulas = [NSMutableDictionary dictionary];
    _todos = [_biblioteca juegos];
    for (LPJuegoGuardado *juego in _todos) {
        caratulas[LPClaveCaratula(juego)] = _caratulas[LPClaveCaratula(juego)];
    }
    _caratulas = caratulas; /* las de los que ya no están se van */
    for (LPJuegoGuardado *juego in _todos) {
        if (!_soltadas && juego.caratula != nil && !juego.oculto && _caratulas[LPClaveCaratula(juego)] == nil) {
            [self cargar:juego.caratula de:juego];
        }
    }
    [self montar];
    lp_je_buscar(&_datos); /* lo que se acaba de guardar ya no es un resultado */
    [_vista olvidar]; /* un número puede ser ahora de otro juego */
    /* El foco sigue a su juego aunque la lista cambie de orden o el PC le dé otro número. */
    uint32_t numero = 0;
    for (LPJuegoGuardado *juego in _todos) {
        if (enfocado != nil && juego.web == antes.web && [juego.nombre isEqualToString:enfocado]) {
            numero = juego.numero;
        }
    }
    lp_je_reenfocar(&_datos, numero);
}

/* Lo que se enseña: con su carátula, esperándola o, si no la hay, con el nombre en su hueco. Ni los ocultos ni el escritorio entran. */
- (void)montar {
    lp_catalogo *catalogo = _catalogo.mutableBytes;
    memset(catalogo, 0, sizeof *catalogo);
    for (LPJuegoGuardado *juego in _todos) {
        if (juego.oculto) {
            continue;
        }
        id imagen = _caratulas[LPClaveCaratula(juego)];
        lp_ct_caratula como = [imagen isKindOfClass:[UIImage class]] ? LP_CT_PUESTA
            : imagen == [NSNull null] ? LP_CT_CARGANDO : LP_CT_SIN;
        if (juego.web) {
            const lp_wb_juego *suyo = lp_wb_buscar(_biblioteca.nube.lista, juego.numero);
            if (lp_ct_anadir_web(catalogo, juego.numero, juego.nombre.UTF8String, como) && suyo != NULL) {
                lp_wb_codigo(suyo->direccion, catalogo->juegos[catalogo->n - 1].codigo);
            }
            continue;
        }
        lp_ct_anadir(catalogo, juego.numero, juego.nombre.UTF8String, como);
    }
}

- (UIImage *)caratula:(uint32_t)numero {
    if (numero >= LP_IN_NUMERO) {
        return [_indice imagen:numero];
    }
    LPJuegoGuardado *juego = [self juego:numero];
    id imagen = juego != nil ? _caratulas[LPClaveCaratula(juego)] : nil;
    return [imagen isKindOfClass:[UIImage class]] ? imagen : nil;
}

/* El PC cambia el número de un juego con su nombre o su carátula. Si llega la lista nueva mientras se
 * enciende o se pregunta, el tocado sigue siendo el mismo juego; si ya no está, no se abre nada. */
- (void)ponerAlDia {
    if (_nombre == nil) {
        return;
    }
    lp_juego_pc *lista = calloc(_todos.count + 1, sizeof *lista);
    NSUInteger n = 0;
    for (LPJuegoGuardado *juego in _todos) {
        if (lista != NULL && !juego.web) { /* uno de la web puede llamarse igual */
            lista[n].numero = juego.numero;
            lista[n++].nombre = juego.nombre.UTF8String;
        }
    }
    _numero = lp_entrada_al_dia(_numero, _nombre.UTF8String, lista, n);
    free(lista);
    _nombre = [self juego:_numero].nombre;
    if (_numero == 0 && lp_ju_por_abrir(_fase)) {
        [self parar:LP_T_ERR_LANZAR];
    }
}

- (LPJuegoGuardado *)juego:(uint32_t)numero {
    for (LPJuegoGuardado *juego in _todos) {
        if (juego.numero == numero) {
            return juego;
        }
    }
    return nil;
}

#pragma mark - El catálogo de la nube

- (void)catalogoCambiado {
    const uint32_t enfocado = lp_je_enfocado(&_datos);
    _datos.estado_indice = _indice.estado;
    lp_je_buscar(&_datos);
    _datos.ficha.hay_arte = _datos.pagina == LP_JE_FICHA && [_indice imagen:LP_JE_ARTE] != nil;
    lp_je_reenfocar(&_datos, enfocado);
    [_vista olvidar]; /* un número puede ser ahora de otro juego, o tener ya su imagen */
    [self pintar];
}

/* Después: la vista está pintando. */
- (void)pedirImagen:(uint32_t)numero {
    __weak LPJuegos *yo = self;
    dispatch_async(dispatch_get_main_queue(), ^{
        LPJuegos *mio = yo;
        if (mio != nil && !mio->_soltadas) {
            [mio->_indice pedir:numero];
        }
    });
}

- (void)pedirFicha {
    NSString *codigo = @(_datos.ficha.id);
    __weak LPJuegos *yo = self;
    [_indice ficha:codigo fin:^(NSString *editora, NSArray<NSString *> *generos, int edad) {
        [yo llegaFicha:codigo editora:editora generos:generos edad:edad];
    }];
}

- (void)llegaFicha:(NSString *)codigo editora:(NSString *)editora generos:(NSArray<NSString *> *)generos edad:(int)edad {
    if (![codigo isEqualToString:@(_datos.ficha.id)]) {
        return;
    }
    LPCopiar(_datos.ficha.editora, sizeof _datos.ficha.editora, editora);
    _datos.ficha.generos_n = 0;
    for (NSString *genero in generos) {
        if (_datos.ficha.generos_n < LP_JE_GENEROS) {
            LPCopiar(_datos.ficha.generos[_datos.ficha.generos_n++], sizeof _datos.ficha.generos[0], genero);
        }
    }
    _datos.ficha.edad = edad;
    lp_je_ficha_llegada(&_datos);
    [self pintar];
}

/* «Transmitir», y «Añadir a la biblioteca»: se guarda como un enlace pegado. Su número, o 0. */
- (uint32_t)guardarDelCatalogo:(NSString *)codigo {
    const size_t p = _indice != nil ? lp_in_posicion(_indice.indice, codigo.UTF8String) : (size_t)-1;
    NSString *nombre = p != (size_t)-1 ? @(_indice.indice->juegos[p].nombre)
        : [codigo isEqualToString:@(_datos.ficha.id)] ? @(_datos.ficha.nombre) : nil;
    NSString *direccion = nombre != nil ? [_indice direccion:nombre codigo:codigo] : nil;
    if (direccion == nil) {
        return 0;
    }
    return [_biblioteca.nube anadir:nombre direccion:direccion caratula:[_indice caratula:codigo]];
}

- (LPClave)porQueNoSeGuarda {
    return _biblioteca.nube.lista->n >= LP_WB_MAX ? LP_JU_LLENA : LP_T_ERR_LANZAR;
}

- (void)soltarCaratulas {
    _soltadas = YES;
    [_indice cortar];
    [_caratulas removeAllObjects];
    [_vista soltarImagenes];
}

- (void)recogerCaratulas {
    if (!_soltadas) {
        return;
    }
    _soltadas = NO;
    [self leer];
    [self pintar];
    if (_datos.pagina == LP_JE_BUSCAR || _datos.pagina == LP_JE_HALLADOS || _datos.pagina == LP_JE_FICHA) {
        [_indice poner]; /* si se cortó a medias */
    }
}

- (void)cargar:(NSString *)ruta de:(LPJuegoGuardado *)juego {
    if (_soltadas) {
        return; /* la nueva ya está en su archivo */
    }
    NSString *clave = LPClaveCaratula(juego);
    if (_caratulas[clave] == nil) {
        _caratulas[clave] = [NSNull null];
    }
    __weak LPJuegos *yo = self;
    dispatch_async(_cola, ^{
        UIImage *imagen = LPMiniatura(ruta);
        dispatch_async(dispatch_get_main_queue(), ^{
            [yo cargada:imagen clave:clave];
        });
    });
}

- (void)cargada:(UIImage *)imagen clave:(NSString *)clave {
    id antes = _caratulas[clave];
    if (antes == nil || (imagen == nil && [antes isKindOfClass:[UIImage class]])) {
        return; /* ese juego ya no está, o la que había vale */
    }
    _caratulas[clave] = imagen ?: @NO;
    [self montar];
    if ([antes isKindOfClass:[UIImage class]]) {
        [_vista olvidar]; /* la pieza es la misma, con otra imagen */
    }
    [self pintar];
}

#pragma mark - Lo que se ve

- (void)pintar {
    lp_estado estado = [_puente estado];
    lp_ju_datos datos = { .fase = _fase, .pc = estado.pc, .error = _error,
                          .aviso = estado.aviso, .sin_permiso = lp_falta_permiso(&estado),
                          .nombre = _suNombre, .ocultos = [self hayOcultos] };
    lp_ju_ventana ventana = lp_ju_ver(&datos);
    if (ventana.n != _datos.ventana.n) {
        _datos.foco_ventana = lp_ju_foco(_fase);
    }
    _datos.ventana = ventana;
    _datos.vacio = lp_ju_vacio(&datos);
    if (_puesta && lp_ju_en_curso(_fase)) {
        [_vista irse]; /* mientras se abre, lo mismo que en «Conectar» */
    } else {
        _vista.hidden = !_puesta;
    }
    [_vista pintar:&_datos];
    if (_alCambiar != nil) {
        _alCambiar();
    }
}

- (BOOL)hayOcultos {
    for (LPJuegoGuardado *juego in _todos) {
        if (juego.oculto) {
            return YES;
        }
    }
    return NO;
}

- (void)ponerEn:(lp_es_datos *)datos {
    datos->dentro = lp_je_dentro(&_datos);
    if (lp_ju_en_curso(_fase)) {
        lp_estado estado = [_puente estado];
        datos->fase = _fase == LP_JU_ENCENDIENDO ? LP_CN_ENCENDIENDO : LP_CN_CONECTANDO;
        datos->vista = lp_cn_ver(datos->fase, &estado, LP_T_NINGUNO, [_puente nombrePC].UTF8String);
        [self ponerJuego:_numero en:datos breve:NO];
    }
}

- (void)ponerJuegoEn:(lp_es_datos *)datos {
    if (_web != 0 || lp_ju_en_curso(_fase)) {
        [self ponerJuego:_web != 0 ? _web : _numero en:datos breve:YES];
    }
}

- (void)ponerJuego:(uint32_t)numero en:(lp_es_datos *)datos breve:(BOOL)breve {
    lp_es_juego(datos, [self juego:numero].nombre.UTF8String, [self caratula:numero] != nil ? numero : 0, breve);
}

- (void)abrir:(lp_je_pagina)pagina {
    _puesta = YES;
    lp_je_abrir(&_datos, pagina);
    if (pagina == LP_JE_BUSCAR) {
        [_indice poner];
    } else {
        [_indice soltarImagenes];
    }
    [self dejar];
    [self pintar];
}

- (void)quitar {
    _puesta = NO;
    [_indice soltarImagenes];
    [self dejar];
    [self pintar];
}

- (BOOL)ocupada {
    return _datos.ventana.n > 0 || _datos.escribiendo || lp_je_dentro(&_datos);
}

- (BOOL)tecleando {
    return _datos.escribiendo && _datos.ventana.n == 0 && !lp_ju_en_curso(_fase) && _datos.foco.que == LP_JE_TECLA;
}

#pragma mark - Lo que se pulsa

- (void)mover:(lp_dir)direccion {
    if (lp_ju_en_curso(_fase)) {
        return;
    }
    lp_pulsar_cuenta(&_pulsar, false, false, [NSProcessInfo processInfo].systemUptime);
    const lp_je_datos antes = _datos;
    [_vista mover:direccion en:&_datos];
    [LPSonido suena:lp_so_juegos(&antes, &_datos, LP_SO_AL_MOVER)];
    [self pintar];
}

- (BOOL)arriba {
    lp_je_datos prueba = _datos;
    [_vista mover:LP_DIR_ARRIBA en:&prueba];
    return prueba.foco.que == _datos.foco.que && prueba.foco.indice == _datos.foco.indice;
}

- (BOOL)sinFoco {
    return _datos.sin_foco;
}

- (void)setSinFoco:(BOOL)sinFoco {
    if (_datos.sin_foco != sinFoco) {
        _datos.sin_foco = sinFoco;
        [_vista pintar:&_datos];
    }
}

/* Mientras se abre no hay foco: «Cancelar» es «volver», o tocarlo. */
- (void)aceptar {
    if (!lp_ju_en_curso(_fase)) {
        [self aceptado:lp_je_elegido(&_datos)];
    }
}

- (void)atajo:(lp_te_boton)boton {
    const lp_je_datos antes = _datos;
    if (self.tecleando && lp_je_atajo(&_datos, boton)) {
        [self tecleadoDesde:&antes];
    }
}

- (void)mantenido {
    if (self.tecleando) {
        [self mantenida:_datos.foco escrita:YES];
    }
}

- (void)opciones {
    if (_fase == LP_JU_OPCIONES) {
        [LPSonido suena:LP_SO_NO];
        [self dejar];
    } else if (_fase == LP_JU_ANADIR) {
        [LPSonido suena:LP_SO_NO];
        [self dejar];
    } else if (_fase == LP_JU_LISTA) {
        [self opcionesDe:lp_je_elegido(&_datos)];
    }
}

- (BOOL)opcionesDe:(lp_je_sitio)sitio {
    const lp_ct_juego *juego = _fase == LP_JU_LISTA ? lp_je_con_opciones(&_datos, sitio) : NULL;
    if (juego == NULL) {
        const lp_in_juego *nuevo = _fase == LP_JU_LISTA ? lp_je_resultado(&_datos, sitio) : NULL;
        if (nuevo == NULL) {
            return NO;
        }
        _anadiendo = @(nuevo->id);
        strlcpy(_suNombre, nuevo->nombre, sizeof _suNombre);
        [self pasarA:LP_JU_ANADIR];
        return YES;
    }
    _elegido = juego->numero;
    strlcpy(_suNombre, juego->nombre, sizeof _suNombre);
    [self pasarA:LP_JU_OPCIONES];
    return YES;
}

/* Al quitarlo de la lista, el foco se queda en el que ocupa su sitio. */
- (void)ocultar {
    const uint32_t numero = _elegido;
    [self dejar];
    [_biblioteca ocultar:YES numero:numero];
}

- (BOOL)mantenida:(lp_je_sitio)sitio escrita:(BOOL)escrita {
    if (sitio.que == LP_JE_CARATULA) {
        return [self opcionesDe:sitio];
    }
    const lp_je_datos antes = _datos;
    if (!lp_je_mantener(&_datos, sitio, escrita)) {
        return NO;
    }
    [self tecleadoDesde:&antes];
    return YES;
}

- (void)tecleadoDesde:(const lp_je_datos *)antes {
    [LPSonido suena:lp_so_juegos(antes, &_datos, LP_SO_AL_ACEPTAR)];
    [self sugerirDesde:antes];
    [self pintar];
}

/* Palabras para lo que se está escribiendo, si ha cambiado. */
- (void)sugerirDesde:(const lp_je_datos *)antes {
    size_t desde = 0;
    const size_t largo = lp_je_palabra(&_datos, &desde);
    if (largo == 0 || (strcmp(antes->busca, _datos.busca) == 0 && antes->teclado.detras == _datos.teclado.detras)) {
        return;
    }
    NSString *palabra = [[NSString alloc] initWithBytes:_datos.busca + desde length:largo encoding:NSUTF8StringEncoding];
    NSArray<NSString *> *todas = [LPTeclas sugerencias:palabra ?: @""];
    const char *palabras[LP_TE_SUGERENCIAS * 2];
    const size_t n = MIN(todas.count, sizeof palabras / sizeof palabras[0]); /* puede sobrar alguna muy larga */
    for (size_t i = 0; i < n; i++) {
        palabras[i] = todas[i].UTF8String;
    }
    lp_je_sugerir(&_datos, palabras, n);
}

- (void)aceptado:(lp_je_sitio)sitio {
    /* Pulsar dos veces un juego no contesta a la ventana que acaba de salir. */
    if (_datos.ventana.n > 0 && !lp_pulsar_cuenta(&_pulsar, true, false, [NSProcessInfo processInfo].systemUptime)) {
        return;
    }
    size_t cual = 0;
    const lp_je_datos antes = _datos;
    const lp_je_fin fin = lp_je_aceptar(&_datos, sitio, &cual);
    [LPSonido suena:lp_so_juegos_acepta(&antes, &_datos, sitio, fin, cual)];
    switch (fin) {
        case LP_JE_HECHO:
            [self sugerirDesde:&antes];
            [self pintar];
            break;
        case LP_JE_FICHA_NUEVA:
            [self pintar];
            [self pedirFicha];
            break;
        case LP_JE_JUGAR: {
            const uint32_t numero = [self guardarDelCatalogo:@(_datos.ficha.id)];
            if (numero == 0) {
                [self parar:[self porQueNoSeGuarda]];
                break;
            }
            [self abrirWeb:numero];
            break;
        }
        case LP_JE_JUEGO:
            if (lp_wb_es(_datos.catalogo->juegos[cual].numero)) {
                [self abrirWeb:_datos.catalogo->juegos[cual].numero]; /* sin el PC: ni se enciende ni se le pregunta */
                break;
            }
            _numero = _datos.catalogo->juegos[cual].numero;
            _nombre = [self juego:_numero].nombre;
            [self otraVez];
            break;
        case LP_JE_CONTESTA:
            if (_datos.ventana.botones[cual].accion == LP_JU_CERRAR_Y_ABRIR) {
                _permiso = _abierto;
                [self intentar];
            } else if (_datos.ventana.botones[cual].accion == LP_JU_OCULTAR) {
                [self ocultar];
            } else if (_datos.ventana.botones[cual].accion == LP_JU_ANADIR_SI) {
                NSString *codigo = _anadiendo;
                [self dejar];
                if ([self guardarDelCatalogo:codigo] == 0) {
                    [self parar:[self porQueNoSeGuarda]];
                }
            } else {
                [self dejar];
            }
            break;
    }
}

- (BOOL)otraVez {
    if ([self juego:_numero] == nil) {
        return NO;
    }
    _permiso = 0;
    _yaEncendido = NO;
    [self intentar];
    return YES;
}

- (void)abrirWeb:(uint32_t)numero {
    UIViewController *inicio = _inicio;
    UINavigationController *navegacion = inicio.navigationController;
    if (navegacion.topViewController == inicio) {
        _web = numero;
        [_indice cortar]; /* la red es del juego */
        [LPWeb abrir:numero deNube:_biblioteca.nube en:navegacion];
        _web = 0;
    }
}

- (void)volver {
    const lp_je_datos antes = _datos;
    if (_fase != LP_JU_LISTA || _error != LP_T_NINGUNO) {
        [LPSonido suena:antes.ventana.n > 0 ? LP_SO_NO : LP_SO_VOLVER];
        [self dejar];
    } else if (lp_je_volver(&_datos)) {
        [LPSonido suena:lp_so_juegos(&antes, &_datos, LP_SO_AL_VOLVER)];
        [self pintar];
    }
}

/* Pulsar dos veces un juego no lo cancela: la segunda cae ya en «Cancelar». */
- (void)cancelar {
    if (lp_pulsar_cuenta(&_pulsar, true, false, [NSProcessInfo processInfo].systemUptime)) {
        [self dejar];
        [LPSonido suena:LP_SO_VOLVER];
    }
}

#pragma mark - Pasos

/* Todo cambio pasa por aquí: corta lo anterior y pinta. */
- (void)pasarA:(lp_ju_fase)fase {
    _vez++;
    _fase = fase;
    _error = LP_T_NINGUNO;
    _deLaPartida = NO;
    [_espera invalidate];
    _espera = nil;
    lp_pulsar_cambio(&_pulsar, [NSProcessInfo processInfo].systemUptime);
    [LPVela mientras:lp_ju_en_curso(fase) motivo:LP_VELA_JUEGOS];
    if (fase == LP_JU_BUSCANDO) {
        [self esperar:LPEsperaBuscar];
    } else if (fase == LP_JU_ENCENDIENDO) {
        [self esperar:LPEsperaEncender];
    } else if (fase == LP_JU_ANADIR || fase == LP_JU_PREGUNTANDO || fase == LP_JU_OPCIONES) {
        [LPSonido suena:LP_SO_DIALOGO]; /* se llega por dos caminos, y también sin haber pulsado nada */
    }
    [self pintar];
}

- (void)dejar {
    if (_fase == LP_JU_CONECTANDO) {
        [_puente cancelar]; /* si no, lo siguiente que se le pida esperaría detrás */
    }
    if (_fase != LP_JU_LISTA || _error != LP_T_NINGUNO) {
        [self pasarA:LP_JU_LISTA];
    }
}

- (void)parar:(LPClave)error {
    [self parado:error];
    [LPSonido suena:lp_so_fallo(_error)];
}

/* Si se ha cortado aposta no es un fallo: se vuelve a los juegos sin más. */
- (void)parado:(LPClave)error {
    [self pasarA:LP_JU_LISTA];
    _error = lp_cn_error(error);
    [self pintar];
}

- (void)esperar:(NSTimeInterval)segundos {
    __weak LPJuegos *yo = self;
    _espera = [NSTimer scheduledTimerWithTimeInterval:segundos repeats:NO block:^(NSTimer *reloj) {
        [yo vencido:segundos];
    }];
}

- (void)vencido:(NSTimeInterval)segundos {
    if ([_puente estado].cerrando) {
        [self esperar:segundos]; /* no es que no aparezca: siempre acaba contestando o fallando */
    } else {
        [self parar:LP_T_PC_APAGADO];
    }
}

/* Con el PC listo se le pregunta justo antes de decidir: reanuda lo que tenga abierto, sea cual sea
 * el pedido. Si no lo está, lo primero es eso. */
- (void)intentar {
    lp_estado estado = [_puente estado];
    if (estado.pc != LP_PC_LISTO) {
        [self decidir];
        return;
    }
    if (lp_ju_pregunta_ya(&estado, _numero, _permiso)) {
        _abierto = estado.abierto;
        [self pasarA:LP_JU_PREGUNTANDO];
        return;
    }
    [self pasarA:LP_JU_CONECTANDO];
    NSUInteger vez = _vez;
    __weak LPJuegos *yo = self;
    [_puente refrescar:^(LPClave error) {
        [yo sigue:vez error:error despues:^(LPJuegos *mio) {
            [mio decidir];
        }];
    }];
}

/* La respuesta a una petición: no vale si ya se ha dejado, y un error lo para todo, salvo que quede encenderlo. */
- (void)sigue:(NSUInteger)vez error:(LPClave)error despues:(void (^)(LPJuegos *mio))despues {
    if (vez != _vez) {
        return;
    }
    lp_estado estado = [_puente estado];
    if (error == LP_T_NINGUNO) {
        despues(self);
    } else if (lp_cn_toca_encender(&estado, error, _yaEncendido)) {
        [self encender]; /* no contesta: puede estar dormido */
    } else {
        [self parar:error];
    }
}

/* Primero el aviso: con la fase puesta, el resultado del anterior la acabaría. */
- (void)encender {
    _yaEncendido = YES;
    [_puente encender];
    [self pasarA:LP_JU_ENCENDIENDO];
}

- (void)decidir {
    lp_estado estado = [_puente estado];
    lp_decision d = lp_decidir_juego(&estado, _numero);
    switch (d.accion) {
        case LP_LANZAR:
            [self abrir:d.juego siFalla:LP_T_ERR_LANZAR];
            break;
        case LP_REANUDAR:
            [self abrir:d.juego siFalla:LP_T_ERR_REANUDAR];
            break;
        case LP_CERRAR_Y_LANZAR:
            [self cerrarYAbrir];
            break;
        case LP_PREGUNTAR:
            /* El permiso es para uno: si ahora hay otro abierto, se pregunta otra vez. */
            if (d.cerrar == _permiso) {
                [self cerrarYAbrir];
            } else {
                _abierto = d.cerrar;
                [self pasarA:LP_JU_PREGUNTANDO];
            }
            break;
        case LP_ENCENDER:
            [self encender];
            break;
        case LP_ESPERAR:
            [self pasarA:LP_JU_BUSCANDO];
            break;
        case LP_NO_SE_ENCIENDE:
            [self parar:LP_T_PC_APAGADO];
            break;
        case LP_SIN_PERMISO:
            [self parar:LP_T_PC_APAGADO]; /* la ventana dirá que es por el permiso */
            break;
        case LP_EMPAREJAR:
            [self parar:LP_T_ERR_SIN_EMPAREJAR];
            break;
        case LP_NADA:
        case LP_PEDIR_LISTA: /* solo de «Conectar» */
            [self dejar];
            break;
    }
}

/* Antes de cerrar nada se pide la lista: si el tocado ya no está, «ponerAlDia» lo para y no se pierde
 * la partida del otro para nada. */
- (void)cerrarYAbrir {
    _permiso = 0;
    NSUInteger vez = _vez;
    __weak LPJuegos *yo = self;
    [_biblioteca refrescar:^(LPClave error) {
        [yo sigue:vez error:error despues:^(LPJuegos *mio) {
            [mio cerrar:vez];
        }];
    }];
}

- (void)cerrar:(NSUInteger)vez {
    __weak LPJuegos *yo = self;
    [_puente cerrarJuego:^(LPClave error) {
        [yo sigue:vez error:error despues:^(LPJuegos *mio) {
            [mio abrir:mio->_numero siFalla:LP_T_ERR_LANZAR];
        }];
    }];
}

- (void)abrir:(uint32_t)numero siFalla:(LPClave)fallo {
    UIViewController *inicio = _inicio;
    UINavigationController *navegacion = inicio.navigationController;
    /* Si mientras tanto se ha ido a otra pantalla o a otra app, no se le abre un juego de golpe. */
    if (navegacion == nil || navegacion.topViewController != inicio ||
        [UIApplication sharedApplication].applicationState != UIApplicationStateActive) {
        [self dejar];
        return;
    }
    UIViewController *juego = [_puente pantallaParaJuego:numero nombre:[self juego:numero].nombre ?: @""
                                                 ventana:inicio.view.window];
    if (juego == nil) {
        [self parar:fallo];
        return;
    }
    /* Primero empujarla: se lleva la escena con «Conectando…» en marcha, y acabar aquí ya no la cambia. */
    [navegacion pushViewController:juego animated:YES];
    [self pasarA:LP_JU_LISTA];
    [_biblioteca jugado:numero];
}

#pragma mark - Avisos

- (void)estadoCambiado {
    lp_estado estado = [_puente estado];
    lp_pc pc = estado.pc;
    if (pc != _pc) {
        _pc = pc;
        _error = lp_cn_error_tras_cambio(_error, _deLaPartida, pc);
    }
    if ((_fase == LP_JU_BUSCANDO && pc != LP_PC_BUSCANDO && !estado.cerrando) ||
        (_fase == LP_JU_ENCENDIENDO && (pc == LP_PC_LISTO || pc == LP_PC_SIN_EMPAREJAR))) {
        [self intentar];
    } else if (_fase == LP_JU_ENCENDIENDO && (estado.aviso == LP_AVISO_NO_SALE || lp_falta_permiso(&estado))) {
        [self parar:LP_T_PC_APAGADO]; /* no hay nada que esperar */
    } else if (_fase == LP_JU_BUSCANDO && lp_falta_permiso(&estado)) {
        [self parar:LP_T_PC_APAGADO];
    } else if (_fase == LP_JU_PREGUNTANDO && pc != LP_PC_LISTO) {
        [self dejar];
    } else {
        [self pintar];
    }
}

- (void)bibliotecaCambiada {
    if (_fase == LP_JU_OPCIONES) {
        [self dejar]; /* el PC puede haberle dado ese número a otro */
    }
    [self leer];
    [self ponerAlDia];
    [self pintar];
}

- (void)caratulaLista:(uint32_t)numero archivo:(NSString *)ruta {
    LPJuegoGuardado *juego = [self juego:numero];
    if (juego != nil) {
        [self cargar:ruta de:juego];
    }
}

/* Al volver del juego se busca otra vez el PC y su estado cambia: el motivo tiene que seguir ahí. */
- (void)juegoTerminado:(LPClave)motivo {
    [self parado:motivo]; /* sin sonido: si ha fallado, ya ha sonado en la pantalla de juego */
    _deLaPartida = YES;
}

/* Emparejar es de «Conectar». */
- (void)pinParaEscribir:(NSString *)pin {
}

- (void)emparejado {
}

- (void)emparejarFallo:(LPClave)error {
}

#pragma mark - Para la autoprueba

- (NSDictionary *)loQueSeVe {
    if (lp_ju_en_curso(_fase)) {
        lp_es_datos datos = { 0 };
        [self ponerEn:&datos];
        return @{ @"sitio": @"abriendo", @"mensaje": @(lp_cn_titulo(&datos.vista)), @"toques": @[] };
    }
    char sitio[64];
    lp_je_describir(&_datos, sitio, sizeof sitio);
    const char *mensaje = _datos.ventana.n > 0 ? _datos.ventana.mensaje : _datos.catalogo->n == 0 ? _datos.vacio : "";
    return @{ @"sitio": @(sitio), @"mensaje": @(mensaje), @"toques": _vista.toques };
}

@end
