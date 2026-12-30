#import "LPInicio.h"
#import "LPBarraDatos.h"
#import "LPConectar.h"
#import "LPEscenaVista.h"
#import "LPPiezas.h"
#import "LPReparto.h"
#import "LPSonido.h"
#import "lp_movimiento.h"

@interface LPInicio () <UIGestureRecognizerDelegate>
@end

static const NSUInteger LPCuantasPestanas = 3;

@implementation LPInicio {
    LPBarraDatos *_barra;
    LPConectarPagina *_deConectar;
    id<LPPuente> _puente;
    LPConectar *_conectar;
    LPReparto *_reparto;
    int _focoPestana; /* como lp_es_datos.foco_pestana */
    LPEspera *_prestada; /* mientras la escena es de la pantalla de juego */
    BOOL _delJuego;      /* recuperada al salir por el orbe, y aún sin pintar */
    lp_es_datos _deAviso; /* lo que enseña si hay un aviso delante; «aviso» falso: no lo hay */
    CALayer *_seVa;      /* lo de la pestaña de antes, yéndose */
    BOOL _sinAyuda;
    NSTimer *_quieto;    /* para que vuelva la ayuda */
}

- (instancetype)initConPuente:(id<LPPuente>)puente biblioteca:(LPBiblioteca *)biblioteca {
    self = [super initWithNibName:nil bundle:nil];
    _puente = puente;
    _deConectar = [[LPConectarPagina alloc] init];
    _escena = [[LPEscenaVista alloc] initWithFrame:CGRectZero];
    _barra = [[LPBarraDatos alloc] init];

    _conectar = [[LPConectar alloc] initConPuente:puente biblioteca:biblioteca
                                           pagina:_deConectar inicio:self];
    _juegos = [[LPJuegos alloc] initConPuente:puente biblioteca:biblioteca inicio:self];
    /* Después de crearlas: la biblioteca solo avisa a uno y «Conectar» se apunta ella sola. */
    _reparto = [[LPReparto alloc] initConPantallas:@[_conectar, _juegos]];
    biblioteca.avisos = _reparto;

    __weak LPInicio *yo = self;
    _deConectar.alCambiar = ^{
        [yo pintar];
    };
    _barra.alCambiar = ^{
        [yo pintar];
    };
    _juegos.alCambiar = ^{
        [yo pintar];
    };
    _escena.caratula = _juegos.vista.caratula; /* arriba, la del juego que se abre */
    _escena.alTocar = ^(lp_toque_que que, NSUInteger indice) {
        [yo tocado:que indice:indice];
    };
    self.pestana = LPPestanaConectar;
    return self;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = [UIColor blackColor];
    self.overrideUserInterfaceStyle = UIUserInterfaceStyleDark; /* el fondo siempre es oscuro */
    _escena.frame = self.view.bounds;
    _escena.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [self.view addSubview:_escena];
    _juegos.vista.frame = self.view.bounds;
    _juegos.vista.autoresizingMask = _escena.autoresizingMask;
    [self.view addSubview:_juegos.vista];
    /* Solo mira: el toque llega igual a lo que haya debajo. */
    UILongPressGestureRecognizer *toca = [[UILongPressGestureRecognizer alloc] initWithTarget:self action:@selector(tocada:)];
    toca.minimumPressDuration = 0;
    toca.cancelsTouchesInView = NO;
    toca.delaysTouchesEnded = NO;
    toca.delegate = self;
    [self.view addGestureRecognizer:toca];
}

/* La rayita de iOS, como jugando: en la Portal no hay. */
- (BOOL)prefersHomeIndicatorAutoHidden {
    return YES;
}

- (BOOL)gestureRecognizer:(UIGestureRecognizer *)uno shouldRecognizeSimultaneouslyWithGestureRecognizer:(UIGestureRecognizer *)otro {
    return YES;
}

/* La ayuda es de los botones: con el dedo se va, y no vuelve hasta que se use el mando. */
- (void)tocada:(UIGestureRecognizer *)gesto {
    if (gesto.state == UIGestureRecognizerStateBegan) {
        [self quitarAyuda];
    }
}

- (void)quitarAyuda {
    [_quieto invalidate];
    _quieto = nil;
    [self verAyuda:NO];
}

- (void)verAyuda:(BOOL)ver {
    _sinAyuda = !ver;
    [_escena verAyuda:ver animada:YES];
    [_juegos.vista verAyuda:ver animada:YES];
}

/* Se ha pulsado algo: se va, y vuelve cuando se deje de pulsar. */
- (void)esperarQuieto {
    [self quitarAyuda];
    __weak LPInicio *yo = self;
    _quieto = [NSTimer scheduledTimerWithTimeInterval:lp_ayuda_quieta() / 1000 repeats:NO block:^(NSTimer *reloj) {
        [yo verAyuda:YES];
    }];
}

- (void)viewWillAppear:(BOOL)animada {
    [super viewWillAppear:animada];
    [self recuperarEscena];
    [_barra empezar];
    if (_sinAyuda) {
        [self esperarQuieto];
    }
}

/* Jugando no queda en marcha nada de esta pantalla: ni reloj, ni batería, ni red. */
- (void)viewDidDisappear:(BOOL)animada {
    [super viewDidDisappear:animada];
    [_barra parar];
    [_quieto invalidate];
    _quieto = nil;
}

/* Si venía de «Conectar» ya estaba así, y no se repinta ni vuelve a empezar nada. */
- (LPEspera *)prestarEscenaSinPC:(BOOL)web {
    lp_estado estado = { 0 };
    lp_es_datos datos = { .pestana = LPPestanaConectar, .fase = LP_CN_CONECTANDO };
    datos.vista = lp_cn_ver(datos.fase, &estado, LP_T_NINGUNO, web ? NULL : [_puente nombrePC].UTF8String);
    [_juegos ponerJuegoEn:&datos];
    [_barra ponerEn:&datos];
    [_escena pintar:&datos];
    _prestada = [[LPEspera alloc] initConEscena:_escena];
    LPJuegos *juegos = _juegos;
    __weak LPInicio *yo = self;
    _prestada.alJugar = ^(BOOL jugando) {
        jugando ? [juegos soltarCaratulas] : [juegos recogerCaratulas];
        if (!jugando) {
            [yo barraAlDia:&datos];
        }
    };
    _prestada.alAvisar = ^(BOOL aviso) {
        [yo avisar:aviso sinPC:web conectando:&datos];
    };
    return _prestada;
}

/* Al ir a salir del juego: la barra se ve antes de recuperar la escena, y su hora era la de cuando se entró. */
- (void)barraAlDia:(const lp_es_datos *)conectando {
    if (_prestada == nil || _prestada.saliendo || _deAviso.aviso) {
        return;
    }
    lp_es_datos datos = *conectando;
    [_barra empezar]; /* sin esto iOS no dice la batería */
    [_barra ponerEn:&datos];
    [_escena pintar:&datos];
}

/* Con un aviso se ve la barra de estado, y se pone al día; al volver a conectar, como la primera vez. */
- (void)avisar:(BOOL)aviso sinPC:(BOOL)web conectando:(const lp_es_datos *)conectando {
    if (aviso) {
        _deAviso = lp_es_aviso(web, [_puente nombrePC].UTF8String);
        [_barra empezar];
        [self pintarAviso];
    } else {
        lp_es_datos datos = *conectando;
        _deAviso.aviso = false;
        [_barra ponerEn:&datos];
        [_escena pintar:&datos];
        [_barra parar];
    }
}

- (void)pintarAviso {
    lp_es_datos datos = _deAviso;
    [_barra ponerEn:&datos];
    [_escena pintar:&datos];
}

- (LPEspera *)prestarEscena {
    return [self prestarEscenaSinPC:NO];
}

- (LPEspera *)prestarEscenaALaWeb {
    return [self prestarEscenaSinPC:YES];
}

- (void)volverAEntrar {
    if (_pestana != LPPestanaConectar && [_juegos otraVez]) {
        return;
    }
    self.pestana = LPPestanaConectar;
    [_conectar volverAEntrar];
}

- (void)emparejarOtro:(BOOL)otro {
    [_conectar emparejarOtro:otro];
}

- (void)recuperarEscena {
    if (_prestada == nil) {
        return;
    }
    BOOL delJuego = _prestada.saliendo;
    [_prestada fuera]; /* si no, hasta acabar el fundido de la web se quedaría sin ellas */
    _prestada = nil;
    _deAviso.aviso = false;
    _escena.frame = self.view.bounds;
    [self.view insertSubview:_escena atIndex:0];
    [_escena orbeEnReposo];
    _escena.userInteractionEnabled = YES;
    if (delJuego) {
        _delJuego = YES; /* a viewIsAppearing: fuera de la ventana, el orbe pasaría de golpe a borroso */
    } else {
        [self pintar];
    }
}

/* Ya en la ventana, y antes de que se vea nada. */
- (void)viewIsAppearing:(BOOL)animada {
    [super viewIsAppearing:animada];
    if (_delJuego) {
        _delJuego = NO;
        [self pintar];
        [_escena volverDelJuego:@[_juegos.vista.layer]];
    }
}

- (void)pintar {
    if (_prestada != nil) {
        if (_deAviso.aviso) {
            [self pintarAviso];
        }
        return; /* lo demás, al recuperarla */
    }
    lp_es_datos datos = [self datos];
    const BOOL arriba = [self enPestanas];
    datos.foco_pestana = arriba ? _focoPestana : 0;
    _juegos.sinFoco = arriba;
    [_barra ponerEn:&datos];
    [_escena pintar:&datos];
}

/* Lo de la pestaña; la barra, aparte. */
- (lp_es_datos)datos {
    lp_es_datos datos = { 0 };
    datos.pestana = (int)_pestana;
    if (_pestana == LPPestanaConectar) {
        [_deConectar ponerEn:&datos];
    } else {
        [_juegos ponerEn:&datos];
    }
    return datos;
}

- (void)tocado:(lp_toque_que)que indice:(NSUInteger)indice {
    if (_prestada != nil) {
        if (_prestada.alSalir != nil) {
            _prestada.alSalir(); /* lo único que se toca es «Cancelar» */
        }
    } else if (que == LP_TOCA_PESTANA) {
        if ((LPPestana)indice != _pestana) { /* tocar la suya no borra lo que se busca */
            self.pestana = (LPPestana)indice;
            [LPSonido suena:LP_SO_PESTANA];
        } else {
            [self quitarFallo];
        }
    } else if (_pestana == LPPestanaConectar) {
        [_deConectar tocarBoton:indice];
    } else {
        [_juegos cancelar]; /* el único botón de la escena en las otras dos */
    }
}

- (LPInicioPagina *)pagina {
    return _deConectar;
}

- (void)setPestana:(LPPestana)pestana {
    const BOOL aLaDerecha = pestana < _pestana, seVe = self.viewIfLoaded.window != nil && _prestada == nil && pestana != _pestana;
    CALayer *vieja = !seVe ? nil : _pestana == LPPestanaConectar ? [_escena soltarCuerpo] : [_juegos.vista soltarPagina];
    _pestana = pestana;
    _focoPestana = 0; /* cae en la página */
    /* Lo que esté a medias en la de antes se deja: que no se abra un juego estando en otra pestaña. */
    if (pestana == LPPestanaConectar) {
        [_juegos quitar];
    } else {
        [_conectar dejar];
        [_juegos abrir:pestana == LPPestanaBuscar ? LP_JE_BUSCAR : LP_JE_INICIO];
    }
    _reparto.delante = pestana == LPPestanaConectar ? _conectar : _juegos;
    [self pintar];
    if (seVe) {
        [self pasarDe:vieja aLaDerecha:aLaDerecha];
    }
}

/* Lo de antes se corre y se apaga; lo nuevo llega detrás. Lo que se toca ya es lo nuevo. */
- (void)pasarDe:(CALayer *)vieja aLaDerecha:(BOOL)aLaDerecha {
    const BOOL conectar = _pestana == LPPestanaConectar;
    CALayer *nueva = conectar ? _escena.cuerpo : _juegos.vista.pagina;
    const CGFloat lado = (aLaDerecha ? 1 : -1) * _escena.puntos;
    const double dura = LPCuantoDura(^BOOL(double ms) { return lp_pestana_cambia(ms, conectar).fin; });
    const CFTimeInterval hora = [self.view.layer convertTime:CACurrentMediaTime() fromLayer:nil];
    static NSString * const campo = @"transform.translation.x";

    [_seVa removeFromSuperlayer];
    _seVa = vieja;
    [CATransaction begin];
    [CATransaction setDisableActions:YES];
    if (vieja != nil) {
        [self.view.layer addSublayer:vieja];
        [CATransaction setCompletionBlock:^{
            [vieja removeFromSuperlayer];
        }];
        const double luz = vieja.opacity;
        vieja.opacity = 0;
        LPAnimar(vieja, @"opacity", dura, hora, ^id(double ms) { return @(luz * lp_pestana_cambia(ms, conectar).viejo); });
        LPAnimar(vieja, campo, dura, hora, ^id(double ms) { return @(lado * lp_pestana_cambia(ms, conectar).viejo_dx); });
    }
    LPAnimar(nueva, @"opacity", dura, hora, ^id(double ms) { return @(lp_pestana_cambia(ms, conectar).nuevo); });
    LPAnimar(nueva, campo, dura, hora, ^id(double ms) { return @(-lado * lp_pestana_cambia(ms, conectar).nuevo_dx); });
    [CATransaction commit];
}

/* Las pestañas no dan la vuelta: en los extremos se quedan. Donde no se ven, no se cambian: conectando, un roce de R1
 * cortaría la conexión. */
- (void)cambiarPestana:(lp_dir)direccion {
    LPPestana otra = (LPPestana)lp_foco_mover((size_t)_pestana, LPCuantasPestanas, LPCuantasPestanas, direccion);
    lp_es_datos datos = [self datos];
    if (otra != _pestana && lp_es_con_pestanas(&datos) && (_pestana == LPPestanaConectar || !_juegos.ocupada)) {
        self.pestana = otra;
        [LPSonido suena:LP_SO_PESTANA];
    }
}

/* Con las pestañas escondidas, o con algo a medias en la suya, el foco está abajo. */
- (BOOL)subible {
    lp_es_datos datos = [self datos];
    return lp_es_con_pestanas(&datos) && (_pestana == LPPestanaConectar || !_juegos.ocupada);
}

- (BOOL)enPestanas {
    return _focoPestana != 0 && [self subible];
}

- (void)ponerFocoPestana:(int)foco {
    _focoPestana = foco;
    [self pintar];
}

/* Verdadero si la cruceta ha sido para las pestañas. */
- (BOOL)moverPorPestanas:(lp_dir)direccion {
    if (![self subible]) {
        return NO;
    }
    const BOOL conectar = _pestana == LPPestanaConectar;
    const BOOL tope = _focoPestana == 0 && direccion == LP_DIR_ARRIBA && (conectar ? _deConectar.arriba : _juegos.arriba);
    const int antes = _focoPestana, foco = lp_es_foco_pestana(antes, (int)_pestana, tope, direccion);
    if (antes == 0 && foco == 0) {
        return NO;
    }
    [self ponerFocoPestana:foco];
    [LPSonido suena:foco != antes ? LP_SO_MOVER : LP_SO_NADA];
    return YES;
}

/* Con el PC sin encontrar, en la fuente solo queda emparejar y, si aparece, vuelve sola (nº 10, 1:32-1:56). Aquí además se le
 * enciende al pulsar «Conectar»: ese botón vuelve tocando su pestaña [APROX], sin poner ninguno que allí no esté. */
- (void)quitarFallo {
    if (_pestana == LPPestanaConectar && _conectar.aMedias) {
        [_conectar dejar];
        [LPSonido suena:LP_SO_ACEPTAR];
    }
}

/* En la puesta, baja a su página [APROX]. */
- (void)aceptarPestana {
    const LPPestana otra = (LPPestana)(_focoPestana - 1);
    if (otra == _pestana) {
        [self ponerFocoPestana:0];
        [LPSonido suena:LP_SO_MOVER];
        [self quitarFallo];
    } else {
        self.pestana = otra;
        [LPSonido suena:LP_SO_PESTANA];
    }
}

- (void)mover:(lp_dir)direccion {
    if ([self moverPorPestanas:direccion]) {
        return;
    }
    if (_pestana == LPPestanaConectar) {
        [_deConectar mover:direccion];
    } else {
        [_juegos mover:direccion];
    }
}

- (BOOL)tecleando {
    return _pestana != LPPestanaConectar && _juegos.tecleando;
}

/* En el orden de LPAtajo. */
- (void)atajo:(LPAtajo)atajo {
    static const lp_te_boton teclas[] = { LP_TE_L2, LP_TE_R3, LP_TE_CUADRADO };
    if (self.tecleando) {
        [_juegos atajo:teclas[atajo]];
    }
}

- (void)triangulo {
    if (self.tecleando) {
        [_juegos atajo:LP_TE_TRIANGULO];
    }
}

- (void)opciones {
    [self esperarQuieto];
    if (_pestana != LPPestanaConectar && ![self enPestanas]) {
        [_juegos opciones];
    }
}

- (void)mantenido {
    if (self.tecleando) {
        [_juegos mantenido];
    }
}

/* No hay nada detrás: «volver» solo deja lo que esté a medias en la pestaña, o la página de dentro. */
- (void)boton:(LPBoton)boton {
    [self esperarQuieto];
    BOOL conectar = _pestana == LPPestanaConectar;
    switch (boton) {
        case LPBotonArriba:    [self mover:LP_DIR_ARRIBA]; break;
        case LPBotonAbajo:     [self mover:LP_DIR_ABAJO]; break;
        case LPBotonIzquierda: [self mover:LP_DIR_IZQUIERDA]; break;
        case LPBotonDerecha:   [self mover:LP_DIR_DERECHA]; break;
        case LPBotonAceptar:
            if ([self enPestanas]) {
                [self aceptarPestana];
            } else if (conectar) {
                [_deConectar aceptar];
            } else {
                [_juegos aceptar];
            }
            break;
        case LPBotonAnterior: /* en el teclado mueven el cursor */
            self.tecleando ? [_juegos atajo:LP_TE_L1] : [self cambiarPestana:LP_DIR_IZQUIERDA];
            break;
        case LPBotonSiguiente:
            self.tecleando ? [_juegos atajo:LP_TE_R1] : [self cambiarPestana:LP_DIR_DERECHA];
            break;
        case LPBotonVolver:
            if (conectar) {
                [LPSonido suena:_conectar.aMedias ? LP_SO_VOLVER : LP_SO_NADA];
                [_conectar dejar];
            } else {
                [_juegos volver];
            }
            break;
    }
}

@end
