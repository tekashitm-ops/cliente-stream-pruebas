#import "LPMando.h"
#import "LPVela.h"
#import "lp_foco.h"
#import "lp_mando.h"
#import "lp_pulsar.h"

#import <GameController/GameController.h>
#import <UIKit/UIKit.h>

/* Las direcciones pulsadas, como las quiere lp_seguido: la cruceta y el stick juntos. */
static unsigned LPDirecciones(LPLectura l, lp_dir stick) {
    return (l.arriba ? 1u << LP_DIR_ARRIBA : 0) | (l.abajo ? 1u << LP_DIR_ABAJO : 0) |
        (l.izquierda ? 1u << LP_DIR_IZQUIERDA : 0) | (l.derecha ? 1u << LP_DIR_DERECHA : 0) |
        (stick != LP_DIR_NINGUNA ? 1u << stick : 0);
}

static LPBoton LPBotonDe(int direccion) {
    return direccion == LP_DIR_ARRIBA ? LPBotonArriba
        : direccion == LP_DIR_ABAJO ? LPBotonAbajo
        : direccion == LP_DIR_IZQUIERDA ? LPBotonIzquierda : LPBotonDerecha;
}

LPLectura LPLeer(GCExtendedGamepad *mando) {
    LPLectura lectura = {0};
    lectura.arriba = mando.dpad.up.pressed;
    lectura.abajo = mando.dpad.down.pressed;
    lectura.izquierda = mando.dpad.left.pressed;
    lectura.derecha = mando.dpad.right.pressed;
    lectura.aceptar = mando.buttonA.pressed;
    lectura.volver = mando.buttonB.pressed;
    lectura.anterior = mando.leftShoulder.pressed;
    lectura.siguiente = mando.rightShoulder.pressed;
    lectura.triangulo = mando.buttonY.pressed;
    lectura.l2 = mando.leftTrigger.pressed;
    lectura.r3 = mando.rightThumbstickButton.pressed;
    lectura.cuadrado = mando.buttonX.pressed;
    /* Con cualquiera de los otros tres es la combinación que abre el menú (LPMenuMando). */
    const BOOL menu = mando.buttonMenu.pressed, otro = mando.buttonOptions.pressed;
    lectura.menu = lp_bm_menu(menu, otro, lectura.anterior, lectura.siguiente);
    lectura.opciones = lp_bm_opciones(menu, otro, lectura.anterior, lectura.siguiente);
    lectura.x = mando.leftThumbstick.xAxis.value;
    lectura.y = mando.leftThumbstick.yAxis.value;
    return lectura;
}

static BOOL LPRepitiendo;
static const NSTimeInterval LPMantener = 0.5; /* [APROX] lo que se mantiene una tecla para ver sus opciones: ninguna fuente lo hace */

@implementation LPMando {
    LPLectura _antes;
    lp_dir _stick;
    lp_pulsar _pulsar;
    NSUInteger _vez; /* cambia al soltar: corta lo que quedara por avisar */
    lp_seguido _seguido;
    NSTimer *_reloj; /* solo con una dirección mantenida */
    NSTimer *_aguante; /* solo con «aceptar» pulsado en un teclado */
}

- (void)dealloc {
    [_reloj invalidate];
    [_aguante invalidate];
}

+ (BOOL)repitiendo {
    return LPRepitiendo;
}

- (void)escuchar {
    if (_escuchando) {
        return;
    }
    _escuchando = YES;
    [self partirDe:(LPLectura){0}];
    NSNotificationCenter *centro = [NSNotificationCenter defaultCenter];
    [centro addObserver:self selector:@selector(conectado:) name:GCControllerDidConnectNotification object:nil];
    self.repite = YES;
    for (GCController *mando in [GCController controllers]) {
        [self atender:mando];
    }
}

- (void)soltar {
    if (!_escuchando) {
        return;
    }
    _escuchando = NO;
    _vez++;
    NSNotificationCenter *centro = [NSNotificationCenter defaultCenter];
    [centro removeObserver:self name:GCControllerDidConnectNotification object:nil];
    self.repite = NO;
    for (GCController *mando in [GCController controllers]) {
        mando.extendedGamepad.valueChangedHandler = nil;
    }
}

- (void)setRepite:(BOOL)repite {
    if (repite == _repite) {
        return;
    }
    _repite = repite;
    NSNotificationCenter *centro = [NSNotificationCenter defaultCenter];
    if (repite) {
        [centro addObserver:self selector:@selector(desconectado:) name:GCControllerDidDisconnectNotification object:nil];
        /* Fuera de la app no llega que se ha soltado: seguiría moviéndose sola. */
        [centro addObserver:self selector:@selector(dejarDeSeguir) name:UIApplicationWillResignActiveNotification object:nil];
    } else {
        [centro removeObserver:self name:GCControllerDidDisconnectNotification object:nil];
        [centro removeObserver:self name:UIApplicationWillResignActiveNotification object:nil];
        [self dejarDeSeguir];
    }
}

- (void)atender:(GCController *)mando {
    GCExtendedGamepad *botones = mando.extendedGamepad;
    if (botones == nil) {
        return;
    }
    [self partirDe:LPLeer(botones)];
    __weak LPMando *yo = self;
    botones.valueChangedHandler = ^(GCExtendedGamepad *gamepad, GCControllerElement *element) {
        LPMando *mio = yo;
        if (mio.escuchando) {
            [mio leido:LPLeer(gamepad)];
        }
    };
}

- (void)conectado:(NSNotification *)aviso {
    [self atender:aviso.object];
}

/* Lo que estuviera pulsado en el que se va no se come la siguiente pulsación. */
- (void)desconectado:(NSNotification *)aviso {
    [self partirDe:(LPLectura){0}];
}

- (void)partirDe:(LPLectura)lectura {
    _antes = lectura;
    _stick = lp_foco_stick(lectura.x, lectura.y, LP_DIR_NINGUNA);
    _seguido = (lp_seguido){ .pulsadas = LPDirecciones(lectura, _stick) };
    [self dejarDeSeguir];
}

- (void)leido:(LPLectura)lectura {
    LPLectura antes = _antes;
    lp_dir stickAntes = _stick;
    _antes = lectura;
    _stick = lp_foco_stick(lectura.x, lectura.y, stickAntes);

    const struct { BOOL ahora; BOOL antes; LPBoton boton; } botones[] = {
        { lectura.arriba, antes.arriba, LPBotonArriba },
        { lectura.abajo, antes.abajo, LPBotonAbajo },
        { lectura.izquierda, antes.izquierda, LPBotonIzquierda },
        { lectura.derecha, antes.derecha, LPBotonDerecha },
        { lectura.aceptar, antes.aceptar, LPBotonAceptar },
        { lectura.volver, antes.volver, LPBotonVolver },
        { lectura.anterior, antes.anterior, LPBotonAnterior },
        { lectura.siguiente, antes.siguiente, LPBotonSiguiente },
    };
    lp_dir stick = _stick;
    NSUInteger vez = _vez;
    lp_seguido_lee(&_seguido, LPDirecciones(lectura, stick), [NSProcessInfo processInfo].systemUptime);
    [self seguir];
    if (!lectura.aceptar) {
        [_aguante invalidate];
    }
    for (size_t i = 0; i < sizeof botones / sizeof botones[0]; i++) {
        if (botones[i].ahora && !botones[i].antes && vez == _vez) {
            [self avisar:botones[i].boton];
        }
    }
    const struct { BOOL ahora; BOOL antes; LPAtajo atajo; } atajos[] = {
        { lectura.l2, antes.l2, LPAtajoL2 },
        { lectura.r3, antes.r3, LPAtajoR3 },
        { lectura.cuadrado, antes.cuadrado, LPAtajoCuadrado },
    };
    for (size_t i = 0; i < sizeof atajos / sizeof atajos[0]; i++) {
        if (atajos[i].ahora && !atajos[i].antes && vez == _vez && ![self cambiando] &&
            [_destino respondsToSelector:@selector(atajo:)]) {
            [_destino atajo:atajos[i].atajo];
        }
    }
    if (lectura.triangulo && !antes.triangulo && vez == _vez && ![self cambiando] &&
        [_destino respondsToSelector:@selector(triangulo)]) {
        [_destino triangulo];
    }
    if (lectura.opciones && !antes.opciones && vez == _vez && ![self cambiando] &&
        [_destino respondsToSelector:@selector(opciones)]) {
        [_destino opciones];
    }
    if (lectura.menu && !antes.menu && vez == _vez && ![self cambiando] &&
        [_destino respondsToSelector:@selector(menuRapido)]) {
        [_destino menuRapido];
    }
    if (stick != stickAntes && stick != LP_DIR_NINGUNA && vez == _vez) {
        [self avisar:LPBotonDe(stick)];
    }
}

- (void)seguir {
    [_reloj invalidate];
    _reloj = nil;
    if (!_repite || _seguido.cual == 0) {
        return;
    }
    __weak LPMando *yo = self;
    _reloj = [NSTimer timerWithTimeInterval:MAX(0, _seguido.toca - [NSProcessInfo processInfo].systemUptime) repeats:NO
                                      block:^(NSTimer *reloj) {
        [yo otroPaso];
    }];
    [[NSRunLoop mainRunLoop] addTimer:_reloj forMode:NSRunLoopCommonModes];
}

- (void)aguantar {
    [_aguante invalidate];
    if (!_repite || ![_destino respondsToSelector:@selector(mantenido)]) {
        return;
    }
    __weak id<LPMandoDestino> suyo = _destino;
    _aguante = [NSTimer timerWithTimeInterval:LPMantener repeats:NO block:^(NSTimer *reloj) {
        [suyo mantenido]; /* él sabe si sigue en el teclado */
    }];
    [[NSRunLoop mainRunLoop] addTimer:_aguante forMode:NSRunLoopCommonModes];
}

- (void)dejarDeSeguir {
    [_aguante invalidate];
    lp_seguido_para(&_seguido);
    [_reloj invalidate];
    _reloj = nil;
}

- (void)otroPaso {
    if ([self cambiando]) {
        [self dejarDeSeguir]; /* se mantenía para la pantalla que se va */
        return;
    }
    int direccion = lp_seguido_toca(&_seguido, [NSProcessInfo processInfo].systemUptime);
    [self seguir];
    if (direccion != LP_DIR_NINGUNA) {
        LPRepitiendo = YES;
        [self avisar:LPBotonDe(direccion)];
        LPRepitiendo = NO;
    }
}

- (BOOL)cambiando {
    return [_destino respondsToSelector:@selector(cambiando)] && [_destino cambiando];
}

/* Con el menú del juego abierto no escucha, solo traduce: ahí la pantalla ya está encendida. */
- (void)avisar:(LPBoton)boton {
    if (boton != LPBotonAceptar) {
        [_aguante invalidate]; /* ya es otra tecla */
    }
    if (_escuchando) {
        [LPVela pulsado];
    }
    BOOL cambiando = [self cambiando], aceptar = boton == LPBotonAceptar;
    BOOL tecla = aceptar && !cambiando && [_destino respondsToSelector:@selector(tecleando)] && [_destino tecleando];
    NSTimeInterval ahora = [NSProcessInfo processInfo].systemUptime;
    if (tecla ? lp_pulsar_tecla(&_pulsar, ahora) : lp_pulsar_cuenta(&_pulsar, aceptar, cambiando, ahora)) {
        [_destino boton:boton];
        if (tecla) {
            [self aguantar];
        }
    }
}

@end
