#import "LPConectar.h"
#import "LPConectarVista.h"
#import "LPEmparejar.h"
#import "LPSonido.h"
#import "LPSonidoPasos.h"
#import "LPVela.h"

/* [APROX] Sin medir: lo que tarda un PC en arrancar. */
static const NSTimeInterval LPEsperaEncender = 120;

@implementation LPConectar {
    id<LPPuente> _puente;
    LPBiblioteca *_biblioteca;
    LPConectarPagina *_pagina;
    __weak UIViewController *_inicio;

    lp_cn_fase _fase;
    LPClave _error;
    BOOL _deLaPartida; /* ese error es de cómo acabó una partida */
    lp_pc _pc;        /* el último visto: un error deja de valer cuando cambia */
    BOOL _yaEncendido; /* en esta pulsación ya se ha probado a encenderlo */
    NSTimer *_espera;
    NSUInteger _vez;  /* cambia al empezar y al dejar: lo que llegue de antes no vale */
    lp_cn_vista _vista;
    __weak LPEmparejar *_emparejar; /* la pantalla del PIN, mientras esté puesta */
}

- (instancetype)initConPuente:(id<LPPuente>)puente
                   biblioteca:(LPBiblioteca *)biblioteca
                       pagina:(LPConectarPagina *)pagina
                       inicio:(UIViewController *)inicio {
    self = [super init];
    _puente = puente;
    _biblioteca = biblioteca;
    _pagina = pagina;
    _inicio = inicio;
    _error = LP_T_NINGUNO;
    _pc = LP_PC_BUSCANDO;
    biblioteca.avisos = self;
    [self mirar];
    return self;
}

- (void)dealloc {
    [_espera invalidate];
}

+ (void)pulsarSiSePideEn:(LPInicioPagina *)pagina {
    NSString *cual = [[NSUserDefaults standardUserDefaults] stringForKey:@"LPPulsar"];
    if (cual == nil) {
        return;
    }
    /* Con la pantalla ya puesta, para que el laboratorio vea también cómo se va lo que había. */
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(0.3 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        [pagina enfocar:(NSUInteger)MAX(0, cual.integerValue)];
        [pagina aceptar];
    });
}

#pragma mark - Lo que se ve

- (void)pintar {
    lp_estado estado = [_puente estado];
    _vista = lp_cn_ver(_fase, &estado, _error, [_puente nombrePC].UTF8String);

    NSMutableArray<NSString *> *titulos = [NSMutableArray array];
    for (size_t i = 0; i < _vista.n; i++) {
        [titulos addObject:@(_vista.botones[i].titulo)];
    }
    _pagina.mensaje = @(lp_cn_titulo(&_vista));
    /* Con los mismos botones no se toca nada: el foco se queda donde está. */
    if (![titulos isEqualToArray:_pagina.titulos]) {
        __weak LPConectar *yo = self;
        [_pagina ponerTitulos:titulos columnas:1 alAceptar:^(NSUInteger indice) {
            [yo aceptado:indice];
        }];
    }
    [_pagina ponerVista:_vista fase:_fase];
}

- (void)aceptado:(NSUInteger)indice {
    if (indice >= _vista.n) {
        return;
    }
    switch (_vista.botones[indice].accion) {
        case LP_CN_CONECTAR:
            [self pulsado];
            break;
        case LP_CN_CANCELAR:
            [self dejar];
            break;
        case LP_CN_EMPAREJAR:
            [self emparejar];
            break;
        case LP_CN_PERMISO:
            /* La página de esta app: ahí está «Red local». Al volver se mira otra vez (activar). */
            [[UIApplication sharedApplication] openURL:[NSURL URLWithString:UIApplicationOpenSettingsURLString]
                                               options:@{} completionHandler:nil];
            break;
        case LP_CN_DEJAR:
            [_puente cancelarCierre];
            break;
    }
}

#pragma mark - Pasos

/* Todo cambio pasa por aquí: corta lo anterior y pinta. */
- (void)pasarA:(lp_cn_fase)fase {
    _vez++;
    _fase = fase;
    _error = LP_T_NINGUNO;
    _deLaPartida = NO;
    [_espera invalidate];
    _espera = nil;
    [LPVela mientras:lp_cn_en_curso(fase) motivo:LP_VELA_CONECTAR];
    if (fase == LP_CN_ENCENDIENDO) {
        __weak LPConectar *yo = self;
        _espera = [NSTimer scheduledTimerWithTimeInterval:LPEsperaEncender repeats:NO block:^(NSTimer *reloj) {
            [yo parar:LP_T_ERR_CONEXION];
        }];
    }
    [self mirar];
}

/* Un fallo ya leído también se quita: así vuelve el botón «Conectar» y se puede probar otra vez. */
- (void)dejar {
    if (_fase == LP_CN_CONECTANDO) {
        [_puente cancelar]; /* si no, lo siguiente que se le pida esperaría detrás */
    }
    if (_fase != LP_CN_QUIETO || _error != LP_T_NINGUNO) {
        [self pasarA:LP_CN_QUIETO];
    }
}

- (BOOL)aMedias {
    return _fase != LP_CN_QUIETO || _error != LP_T_NINGUNO;
}

/* Una petición cortada (pausa, emparejar, cambio de PC) no es un fallo: se queda en quieto, sin texto.
 * Suena lo que falla aquí; lo de la partida ya ha sonado en su pantalla. */
- (void)parar:(LPClave)error {
    const BOOL haciendo = lp_cn_en_curso(_fase);
    [self pasarA:LP_CN_QUIETO];
    _error = lp_cn_error(error);
    [self pintar];
    [LPSonido suena:haciendo ? lp_so_fallo(_error) : LP_SO_NADA];
}

/* El PC puede haber cambiado. */
- (void)mirar {
    lp_estado estado = [_puente estado];
    lp_pc pc = estado.pc;
    if (pc != _pc) {
        _pc = pc;
        _error = lp_cn_error_tras_cambio(_error, _deLaPartida, pc);
    }
    if (_fase == LP_CN_ENCENDIENDO && (pc == LP_PC_LISTO || pc == LP_PC_SIN_EMPAREJAR)) {
        [self conectar];
        return;
    }
    if (_fase == LP_CN_ENCENDIENDO && (estado.aviso == LP_AVISO_NO_SALE || lp_falta_permiso(&estado))) {
        [self parar:LP_T_ERR_CONEXION]; /* no hay nada que esperar */
        return;
    }
    [self pintar];
}

- (void)volverAEntrar {
    [self pulsado];
}

/* Se sabe que está apagado: se le avisa ya, sin preguntarle antes. */
- (void)pulsado {
    _yaEncendido = NO;
    lp_estado estado = [_puente estado];
    if (lp_cn_toca_encender(&estado, LP_T_NINGUNO, _yaEncendido)) {
        [self encender];
    } else {
        [self conectar];
    }
}

/* Se pregunta al PC justo antes de decidir: reanuda lo que tenga abierto, sea cual sea el pedido. */
- (void)conectar {
    [self pasarA:LP_CN_CONECTANDO];
    NSUInteger vez = _vez;
    __weak LPConectar *yo = self;
    [_puente refrescar:^(LPClave error) {
        [yo sigue:vez error:error despues:^(LPConectar *mio) {
            [mio decidir];
        }];
    }];
}

/* La respuesta a una petición: no vale si ya se ha dejado, y un error lo para todo, salvo que quede encenderlo. */
- (void)sigue:(NSUInteger)vez error:(LPClave)error despues:(void (^)(LPConectar *mio))despues {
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

- (void)decidir {
    lp_estado estado = [_puente estado];
    lp_decision d = lp_decidir_conectar(&estado);
    switch (d.accion) {
        case LP_LANZAR:
            [self abrir:d.juego siFalla:LP_T_ERR_LANZAR];
            break;
        case LP_REANUDAR:
            [self abrir:d.juego siFalla:LP_T_ERR_REANUDAR];
            break;
        case LP_PEDIR_LISTA:
            [self pedirLista];
            break;
        case LP_ENCENDER: /* acaba de dejar de verse */
        case LP_NO_SE_ENCIENDE:
            [self parar:LP_T_ERR_CONEXION];
            break;
        case LP_NADA:
        case LP_ESPERAR:
        case LP_SIN_PERMISO:
        case LP_EMPAREJAR:
        case LP_CERRAR_Y_LANZAR: /* estos dos, solo de «Juegos» */
        case LP_PREGUNTAR:
            [self pasarA:LP_CN_QUIETO]; /* el estado ya dice qué falta */
            break;
    }
}

/* Primero el aviso: con la fase puesta, el resultado del anterior la acabaría. */
- (void)encender {
    _yaEncendido = YES;
    [_puente encender];
    [self pasarA:LP_CN_ENCENDIENDO];
}

/* El puente reconoce el escritorio al llegar la lista. Con ella ya se sabe si hay: no se vuelve a pedir. */
- (void)pedirLista {
    NSUInteger vez = _vez;
    __weak LPConectar *yo = self;
    [_biblioteca refrescar:^(LPClave error) {
        [yo sigue:vez error:error despues:^(LPConectar *mio) {
            if ([mio->_puente estado].escritorio == 0) {
                [mio parar:LP_T_ERR_SIN_ESCRITORIO];
            } else {
                [mio conectar];
            }
        }];
    }];
}

- (void)emparejarOtro:(BOOL)otro {
    if (otro) {
        [_puente buscarOtro];
    }
    [self emparejar];
}

- (void)emparejar {
    [self pasarA:LP_CN_QUIETO];
    LPEmparejar *pantalla = [[LPEmparejar alloc] initConPuente:_puente];
    _emparejar = pantalla;
    [_inicio.navigationController pushViewController:pantalla animated:YES];
}

- (void)abrir:(uint32_t)numero siFalla:(LPClave)fallo {
    UIViewController *inicio = _inicio;
    UINavigationController *navegacion = inicio.navigationController;
    /* Si mientras tanto se ha ido a otra pantalla o a otra app, no se le abre un juego de golpe. */
    if (navegacion == nil || navegacion.topViewController != inicio ||
        [UIApplication sharedApplication].applicationState != UIApplicationStateActive) {
        [self pasarA:LP_CN_QUIETO];
        return;
    }
    NSString *nombre = @"";
    for (LPJuegoGuardado *juego in [_biblioteca juegos]) {
        if (juego.numero == numero) {
            nombre = juego.nombre;
        }
    }
    UIViewController *juego = [_puente pantallaParaJuego:numero nombre:nombre ventana:inicio.view.window];
    if (juego == nil) {
        [self parar:fallo];
        return;
    }
    /* Primero empujarla: se lleva la escena con «Conectando…» en marcha, y dejar de conectar ya no la cambia. */
    [navegacion pushViewController:juego animated:YES];
    [self pasarA:LP_CN_QUIETO];
    [_biblioteca jugado:numero];
}

#pragma mark - Avisos

- (void)estadoCambiado {
    [self mirar];
    [_emparejar mirar];
}

/* La lista es de «Juegos». */
- (void)bibliotecaCambiada {
}

- (void)juegoTerminado:(LPClave)motivo {
    [self parar:motivo];
    _deLaPartida = YES;
}

/* El emparejado tiene su pantalla: aquí solo se le pasan. */
- (void)pinParaEscribir:(NSString *)pin {
    [_emparejar pinParaEscribir:pin];
}

- (void)emparejado {
    [_emparejar emparejado];
}

- (void)emparejarFallo:(LPClave)error {
    [_emparejar emparejarFallo:error];
}

/* Las carátulas son de «Juegos» (C8). */
- (void)caratulaLista:(uint32_t)numero archivo:(NSString *)ruta {
}

@end
