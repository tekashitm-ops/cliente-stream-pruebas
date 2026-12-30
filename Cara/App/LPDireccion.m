#import "LPDireccion.h"
#import "LPEmparejarHoja.h"

@implementation LPDireccion {
    id<LPPuente> _puente;
    LPEmparejarHoja *_hoja;
    lp_an_fase _fase;
    LPClave _error;
    BOOL _leido; /* el aviso: no vuelve a salir hasta que se pruebe otra dirección */
    lp_em_vista _vista;
}

- (instancetype)initConPuente:(id<LPPuente>)puente {
    self = [super initWithNibName:nil bundle:nil];
    _puente = puente;
    _error = LP_T_NINGUNO;
    _hoja = [[LPEmparejarHoja alloc] init];
    __weak LPDireccion *yo = self;
    _hoja.alElegir = ^(lp_em_accion accion) {
        [yo elegido:accion];
    };
    [self pintar];
    return self;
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

/* iOS guarda una foto de la pantalla al pasar al fondo: la dirección no sale en ella. */
- (void)tapar {
    _hoja.tapada = YES;
}

- (void)destapar {
    _hoja.tapada = NO;
}

#pragma mark - Lo que se ve

- (NSString *)texto {
    return _hoja.texto;
}

- (void)setTexto:(NSString *)texto {
    _hoja.texto = texto;
}

- (NSString *)mensaje {
    return @(_vista.mensaje);
}

- (NSArray<NSString *> *)botones {
    return _hoja.botones;
}

- (void)pintar {
    lp_estado estado = [_puente estado];
    _vista = _leido ? lp_an_ver(_fase, LP_T_NINGUNO, false) : lp_an_ver(_fase, _error, lp_falta_permiso(&estado));
    [_hoja poner:&_vista pcs:nil pc:nil pin:nil];
}

#pragma mark - Pasos

- (void)anadir {
    _fase = LP_AN_BUSCANDO;
    _error = LP_T_NINGUNO;
    _leido = NO;
    [self pintar];
    __weak LPDireccion *yo = self;
    [_puente anadirDireccion:_hoja.texto fin:^(LPClave error) {
        [yo contestado:error];
    }];
}

/* Si mientras tanto se ha salido, ya no hay nada que hacer. */
- (void)contestado:(LPClave)error {
    if (self.navigationController.topViewController != self) {
        return;
    }
    if (error == LP_T_NINGUNO) {
        _anadida = YES;
        [self.navigationController popViewControllerAnimated:YES];
        return;
    }
    _fase = LP_AN_ESCRIBIENDO;
    _error = error;
    [self pintar];
}

- (void)elegido:(lp_em_accion)accion {
    switch (accion) {
        case LP_EM_ANADIR:
            [self anadir];
            break;
        case LP_EM_LEIDO: /* lo escrito sigue ahí, para corregirlo */
            _leido = YES;
            [self pintar];
            break;
        case LP_EM_VOLVER:
        case LP_EM_CANCELAR:
        case LP_EM_OTRO_PIN:
        case LP_EM_PC:
        case LP_EM_BUSCAR:
        case LP_EM_DIRECCION:
        case LP_EM_PEGAR:
            [self.navigationController popViewControllerAnimated:YES];
            break;
    }
}

- (void)boton:(LPBoton)boton {
    [_hoja boton:boton];
}

- (void)triangulo {
    [_hoja triangulo];
}

- (void)atajo:(LPAtajo)atajo {
    [_hoja atajo:atajo];
}

- (void)mantenido {
    [_hoja mantenido];
}

- (BOOL)tecleando {
    return _hoja.tecleando;
}

/* Con un aviso delante, «volver» solo lo cierra; con las opciones de una tecla, las recoge. */
- (BOOL)atras {
    if (!_vista.aviso) {
        return [_hoja recoger];
    }
    [_hoja boton:LPBotonVolver];
    return YES;
}

@end
