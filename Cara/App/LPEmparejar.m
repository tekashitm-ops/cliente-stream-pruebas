#import "LPEmparejar.h"
#import "LPDireccion.h"
#import "LPEmparejarHoja.h"
#import "LPVela.h"

/* [APROX] Sin medir: lo que se busca antes de decir que no aparece. */
static NSTimeInterval LPEsperaBuscar = 20;
/* [APROX] Y al buscar otra vez habiendo alguno: lo que se deja para que salgan los demás. */
static const NSTimeInterval LPEsperaMas = 3;
/* [APROX] Lo que se deja la tarjeta con foco si su PC no contesta: casi siempre vuelve a la siguiente. */
static const NSTimeInterval LPEsperaSuya = 10;

@implementation LPEmparejar {
    id<LPPuente> _puente;
    LPEmparejarHoja *_hoja;
    NSString *_pin; /* solo mientras se ve */
    lp_em_fase _fase;
    LPClave _error;
    lp_em_vista _vista;
    LPDireccion *_direccion; /* la última que se ha abierto */
    BOOL _escrito; /* el PC lo ha puesto él por su dirección: no se le pregunta cuál */
    BOOL _pedido; /* ya ha aparecido una vez */
    NSTimer *_espera;
    NSTimer *_falta; /* corre mientras no contesta el de la tarjeta con foco */
    BOOL _seHaIdo;   /* y no ha vuelto a tiempo */
    BOOL _fin;    /* emparejado o fuera: lo que llegue después no vale */
}

- (instancetype)initConPuente:(id<LPPuente>)puente {
    self = [super initWithNibName:nil bundle:nil];
    _puente = puente;
    _error = LP_T_NINGUNO;
    _hoja = [[LPEmparejarHoja alloc] init];
    __weak LPEmparejar *yo = self;
    _hoja.alElegir = ^(lp_em_accion accion) {
        [yo elegido:accion];
    };
    [self pintar];
    return self;
}

+ (void)buscarDurante:(NSTimeInterval)segundos {
    LPEsperaBuscar = segundos;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    _hoja.frame = self.view.bounds;
    _hoja.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [self.view addSubview:_hoja];
    NSNotificationCenter *centro = [NSNotificationCenter defaultCenter];
    [centro addObserver:self selector:@selector(tapar)
                   name:UIApplicationDidEnterBackgroundNotification object:nil];
    [centro addObserver:self selector:@selector(destapar)
                   name:UIApplicationWillEnterForegroundNotification object:nil];
}

/* La rayita de iOS, como jugando: en la Portal no hay. */
- (BOOL)prefersHomeIndicatorAutoHidden {
    return YES;
}

/* Al aparecer y no antes: así ningún aviso llega a mitad de ponerse la pantalla. También al volver de la dirección. */
- (void)viewDidAppear:(BOOL)animada {
    [super viewDidAppear:animada];
    if (!_pedido) {
        _pedido = YES;
        [self mirar];
        if (_fase == LP_EM_BUSCANDO && !_fin) {
            [self buscar];
        }
        return;
    }
    _escrito = _escrito || _direccion.anadida;
    _direccion = nil;
    [self mirar];
}

/* Se sale por el botón, con «volver» del mando o deslizando: todo pasa por aquí. */
- (void)didMoveToParentViewController:(UIViewController *)padre {
    [super didMoveToParentViewController:padre];
    if (padre == nil && !_fin) {
        [self acabar];
        [_puente cancelarEmparejar];
    }
    if (padre == nil) {
        [_puente dejarDeBuscarOtro]; /* si no se ha emparejado, vuelve el de antes */
    }
}

/* iOS guarda una foto de la pantalla al pasar al fondo: el PIN no sale en ella. */
- (void)tapar {
    _hoja.tapada = YES;
}

- (void)destapar {
    _hoja.tapada = NO;
}

#pragma mark - Lo que se ve

- (NSString *)mensaje {
    return @(_vista.mensaje);
}

- (NSString *)pin {
    return _pin;
}

- (NSArray<NSString *> *)botones {
    return _hoja.botones;
}

/* Un PC que deja de contestar un momento no se lleva su tarjeta: el foco saltaría a otro. */
- (NSArray<LPPCVisto *> *)sinSaltos:(NSArray<LPPCVisto *> *)pcs {
    const BOOL lista = _fase != LP_EM_BUSCANDO && _fase != LP_EM_SIN_PC && !_seHaIdo && !_fin;
    NSArray<LPPCVisto *> *todos = lista ? [_hoja sinSaltos:pcs] : pcs;
    if (todos == pcs) {
        [_falta invalidate];
        _falta = nil;
    } else if (_falta == nil) {
        __weak LPEmparejar *yo = self;
        _falta = [NSTimer scheduledTimerWithTimeInterval:LPEsperaSuya repeats:NO block:^(NSTimer *reloj) {
            [yo olvidarLaSuya];
        }];
    }
    return todos;
}

- (void)olvidarLaSuya {
    _seHaIdo = YES;
    [self pintar];
    _seHaIdo = NO;
}

- (void)pintar {
    lp_estado estado = [_puente estado];
    NSArray<LPPCVisto *> *pcs = [_puente pcsALaVista];
    pcs = [self sinSaltos:pcs];
    _vista = lp_em_ver(_fase, _error, lp_falta_permiso(&estado), pcs.count);
    [_hoja poner:&_vista pcs:pcs pc:[_puente nombrePC] pin:_pin];
}

#pragma mark - Pasos

- (void)pasarA:(lp_em_fase)fase pin:(NSString *)pin {
    [_espera invalidate];
    _espera = nil;
    _fase = fase;
    _pin = pin;
    /* Mientras se teclea en el PC el iPhone no se apaga: el emparejado se quedaría a medias. */
    [LPVela mientras:pin != nil motivo:LP_VELA_PIN];
    [self pintar];
}

/* Con otra pantalla encima (la dirección) no se hace nada: se mira al volver. */
- (void)mirar {
    if (_fin || !_pedido || self.navigationController.topViewController != self) {
        return;
    }
    switch (lp_em_toca(_fase, [_puente estado].pc, _escrito, [_puente pcsALaVista].count)) {
        case LP_EM_PEDIR:
            [self pedir];
            break;
        case LP_EM_A_ELEGIR:
            [self pasarA:LP_EM_ELEGIR pin:nil];
            break;
        case LP_EM_CERRAR:
            [self acabar];
            [self cerrar];
            break;
        case LP_EM_SEGUIR:
            [self pintar];
            break;
    }
}

- (void)buscar {
    _escrito = NO;
    const NSTimeInterval espera = [_puente pcsALaVista].count > 0 ? LPEsperaMas : LPEsperaBuscar;
    [self pasarA:LP_EM_BUSCANDO pin:nil];
    __weak LPEmparejar *yo = self;
    _espera = [NSTimer scheduledTimerWithTimeInterval:espera repeats:NO block:^(NSTimer *reloj) {
        [yo pasarA:LP_EM_SIN_PC pin:nil];
        [yo mirar]; /* los que ya estaban, a la lista */
    }];
    [_puente buscar];
}

- (void)pedir {
    _error = LP_T_NINGUNO;
    [self pasarA:LP_EM_PIDIENDO pin:nil];
    [_puente emparejar];
}

- (void)acabar {
    _fin = YES;
    [_espera invalidate];
    _espera = nil;
    _pin = nil;
    [self pintar]; /* mientras se va la pantalla tampoco se ve */
    [LPVela mientras:NO motivo:LP_VELA_PIN];
}

- (void)cerrar {
    if (self.navigationController.topViewController == self) {
        [self.navigationController popViewControllerAnimated:YES];
    }
}

- (void)elegido:(lp_em_accion)accion {
    switch (accion) {
        case LP_EM_OTRO_PIN:
            [self pedir];
            break;
        case LP_EM_PC:
            if ([_puente usarPC:_hoja.pcElegido]) {
                [self mirar]; /* si ya estaba emparejado, no hay más que hacer */
                if (!_fin) {
                    [self pedir];
                }
            } else {
                [self mirar];
            }
            break;
        case LP_EM_BUSCAR:
            [self buscar];
            break;
        case LP_EM_DIRECCION:
            [self pasarA:LP_EM_SIN_PC pin:nil]; /* al volver manda cómo esté el PC, no el fallo de antes */
            _direccion = [[LPDireccion alloc] initConPuente:_puente];
            [self.navigationController pushViewController:_direccion animated:YES];
            break;
        case LP_EM_LEIDO:
            [self pasarA:LP_EM_ELEGIR pin:nil];
            [self mirar]; /* mientras se leía, el PC ha podido cambiar */
            break;
        case LP_EM_CANCELAR: /* un paso atrás: a la lista */
            [_puente cancelarEmparejar];
            _escrito = NO;
            [self pasarA:LP_EM_ELEGIR pin:nil];
            [self mirar];
            break;
        case LP_EM_VOLVER:
        case LP_EM_ANADIR:
        case LP_EM_PEGAR:
            [self cerrar];
            break;
    }
}

#pragma mark - Avisos

- (void)pinParaEscribir:(NSString *)pin {
    if (!_fin) {
        [self pasarA:LP_EM_PIN pin:pin];
    }
}

- (void)emparejado {
    if (!_fin) {
        [self acabar];
        [self cerrar];
    }
}

- (void)emparejarFallo:(LPClave)error {
    if (_fin) {
        return;
    }
    if (error == LP_T_ERR_CANCELADO) { /* cortado: no es un fallo */
        [self cerrar];
        return;
    }
    _error = error;
    [self pasarA:LP_EM_FALLO pin:nil];
}

- (void)boton:(LPBoton)boton {
    [_hoja boton:boton];
}

- (void)triangulo {
    [_hoja triangulo];
}

/* Con un fallo delante, «volver» solo lo cierra; con el código, lo cancela y vuelve a la lista. */
- (BOOL)atras {
    if (!lp_em_atras_dentro(&_vista)) {
        return NO;
    }
    [_hoja boton:LPBotonVolver];
    return YES;
}

@end
