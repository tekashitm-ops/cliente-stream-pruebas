#import "LPWebDireccion.h"
#import "LPEmparejarHoja.h"
#import "LPNubeCuenta.h"
#import "LPMenuPasos.h"
#import "LPWeb.h"

typedef enum { LPEscribeWeb, LPEscribeCorreo, LPEscribeClave } LPEscribe;

@implementation LPWebDireccion {
    LPEscribe _que;
    LPNube *_nube;
    LPEmparejarHoja *_hoja;
    lp_em_vista _vista;
}

- (instancetype)initConNube:(LPNube *)nube {
    self = [self initPara:LPEscribeWeb vista:lp_an_ver_web(LP_WB_BIEN)];
    _nube = nube;
    char escrita[LP_WB_DIR];
    lp_wb_para_escribir(nube.lista->portada, escrita); /* entera: con «Listo» no se pierde nada */
    _hoja.texto = @(escrita);
    return self;
}

- (instancetype)initConNube:(LPNube *)nube pegado:(lp_wb_pegado)que {
    self = [self initConNube:nube];
    if (que == LP_WB_P_CAMBIA) {
        _hoja.texto = nube.otra; /* con «Listo» pasa a ser la guardada; con «volver», no */
    }
    [self poner:lp_an_ver_pegado(que)];
    return self;
}

- (instancetype)initParaClave:(BOOL)clave {
    self = [self initPara:clave ? LPEscribeClave : LPEscribeCorreo vista:lp_an_ver_cuenta(clave, false)];
    if (!clave) {
        _hoja.texto = [LPNubeCuenta correo] ?: @""; /* la contraseña guardada no vuelve a salir, ni tapada */
    }
    return self;
}

- (instancetype)initPara:(LPEscribe)que vista:(lp_em_vista)vista {
    self = [super initWithNibName:nil bundle:nil];
    _que = que;
    _hoja = [[LPEmparejarHoja alloc] init];
    __weak LPWebDireccion *yo = self;
    _hoja.alElegir = ^(lp_em_accion accion) {
        [yo elegido:accion];
    };
    [self poner:vista];
    return self;
}

+ (lp_wb_pegado)pegarEn:(LPNube *)nube navegacion:(UINavigationController *)navegacion numero:(uint32_t *)numero {
    const lp_wb_pegado que = [nube pegar:numero];
    if (que == LP_WB_P_OTRA) {
        [LPWeb abrir:0 deNube:nube en:navegacion diciendo:LP_MN_W_NO_ES_JUEGO];
    }
    return que;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    _hoja.frame = self.view.bounds;
    _hoja.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [self.view addSubview:_hoja];
    NSNotificationCenter *centro = [NSNotificationCenter defaultCenter];
    [centro addObserver:self selector:@selector(tapar) name:UIApplicationDidEnterBackgroundNotification object:nil];
    [centro addObserver:self selector:@selector(destapar) name:UIApplicationWillEnterForegroundNotification object:nil];
}

/* La rayita de iOS, como jugando: en la Portal no hay. */
- (BOOL)prefersHomeIndicatorAutoHidden {
    return YES;
}

- (void)tapar {
    _hoja.tapada = YES;
}

- (void)destapar {
    _hoja.tapada = NO;
}

- (void)poner:(lp_em_vista)vista {
    _vista = vista;
    [_hoja poner:&_vista pcs:nil pc:nil pin:nil];
}

/* La página, sin aviso o con el de que lo escrito no vale. */
- (void)pintar:(lp_wb_fin)como {
    [self poner:_que == LPEscribeWeb ? lp_an_ver_web(como) : lp_an_ver_cuenta(_que == LPEscribeClave, como != LP_WB_BIEN)];
}

- (void)elegido:(lp_em_accion)accion {
    if (accion == LP_EM_LEIDO) {
        [self pintar:LP_WB_BIEN]; /* lo escrito sigue ahí, para corregirlo */
    } else if (accion == LP_EM_PEGAR) {
        [self pegar];
    } else if (accion != LP_EM_ANADIR) {
        [self volver];
    } else if (_que != LPEscribeWeb) {
        [self guardarCuenta];
    } else {
        const lp_wb_fin como = [_nube ponerPortada:_hoja.texto];
        if (como == LP_WB_BIEN) {
            [LPWeb abrir:0 deNube:_nube en:self.navigationController];
        } else {
            [self pintar:como];
        }
    }
}

- (void)volver {
    [self.navigationController popViewControllerAnimated:YES];
}

- (void)pegar {
    if (_que != LPEscribeWeb) {
        NSString *copiado = [LPNube copiado];
        if ([self limpio:copiado ?: @""].length == 0) {
            [self poner:lp_an_ver_sin_copiado(_que == LPEscribeClave)];
        } else {
            _hoja.texto = _que == LPEscribeCorreo ? [self limpio:copiado]
                                                    : [copiado stringByTrimmingCharactersInSet:[NSCharacterSet newlineCharacterSet]];
        }
        return;
    }
    uint32_t numero = 0;
    const lp_wb_pegado que = [LPWebDireccion pegarEn:_nube navegacion:self.navigationController numero:&numero];
    if (que == LP_WB_P_JUEGO) {
        [self volver];
    } else if (que != LP_WB_P_OTRA) {
        if (que == LP_WB_P_CAMBIA) {
            _hoja.texto = _nube.otra;
        }
        [self poner:lp_an_ver_pegado(que)];
    }
}

- (NSString *)limpio:(NSString *)escrito {
    return [escrito stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
}

/* Con los dos ya entra sola: es lo que se está pidiendo al escribirlos. */
- (void)guardarCuenta {
    const BOOL clave = _que == LPEscribeClave;
    NSString *escrito = clave ? _hoja.texto : [self limpio:_hoja.texto];
    if (!clave && !lp_an_es_correo(escrito.UTF8String)) {
        [self pintar:LP_WB_NO_ES];
        return;
    }
    const BOOL guardado = clave ? [LPNubeCuenta ponerClave:escrito] : [LPNubeCuenta ponerCorreo:escrito];
    [LPNubeCuenta entrarSola:guardado && [LPNubeCuenta correo] != nil && [LPNubeCuenta clave] != nil];
    [self volver];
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
