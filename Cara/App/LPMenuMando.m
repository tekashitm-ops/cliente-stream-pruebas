#import "LPMenuMando.h"
#import "LPMenuPasos.h"
#import "lp_mando.h"

#import <GameController/GameController.h>

static BOOL LPAlgoPulsado(LPLectura l) {
    return l.arriba || l.abajo || l.izquierda || l.derecha || l.aceptar || l.volver || l.anterior || l.siguiente;
}

/* Los de la combinación. El motor no usa el aviso de cada botón, solo el del mando entero. */
static NSArray<GCControllerButtonInput *> *LPLosCuatro(GCExtendedGamepad *botones) {
    if (botones == nil || botones.buttonOptions == nil) {
        return botones == nil ? @[] : @[botones.buttonMenu]; /* sin Select no hay combinación; «≡» solo, sí */
    }
    return @[botones.buttonMenu, botones.buttonOptions, botones.leftShoulder, botones.rightShoulder];
}

/* El central: el del logo, o el naranja del Backbone. No todos los mandos lo dan en extendedGamepad. */
static GCControllerButtonInput *LPCentral(GCController *mando) {
    return mando.extendedGamepad.buttonHome ?: mando.physicalInputProfile.buttons[GCInputButtonHome];
}

/* El de captura, siempre: en un Backbone puede que el naranja sea este [APROX]. Hace lo mismo que el central en todas partes. */
static GCControllerButtonInput *LPCaptura(GCController *mando) {
    return mando.physicalInputProfile.buttons[GCInputButtonShare];
}

@implementation LPMenuMando {
    void (^_alPulsar)(void);
    void (^_alCombinar)(void);
    LPMando *_lector; /* solo traduce lecturas a pulsaciones: no escucha */
    NSMapTable<GCController *, GCExtendedGamepadValueChangedHandler> *_delMotor;
    GCExtendedGamepadValueChangedHandler _nuestro;
    NSTimeInterval _pulsadoDesde; /* 0 = sin pulsar */
    BOOL _tomado;
    BOOL _acabado;
}

- (instancetype)initConDestino:(id<LPMandoDestino>)destino
               alPulsarCentral:(void (^)(void))alPulsar
                    alCombinar:(void (^)(void))alCombinar {
    self = [super init];
    _alPulsar = [alPulsar copy];
    _alCombinar = [alCombinar copy];
    _lector = [[LPMando alloc] init];
    _lector.destino = destino;
    _delMotor = [NSMapTable strongToStrongObjectsMapTable];

    __weak LPMenuMando *yo = self;
    _nuestro = [^(GCExtendedGamepad *gamepad, GCControllerElement *element) {
        [yo leido:gamepad];
    } copy];

    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(conectado:)
                                                 name:GCControllerDidConnectNotification object:nil];
    for (GCController *mando in [GCController controllers]) {
        [self atenderCentral:mando];
        [self atenderCombinacion:mando];
    }
    return self;
}

#pragma mark - El botón central

- (void)atenderCentral:(GCController *)mando {
    __weak LPMenuMando *yo = self;
    LPCaptura(mando).pressedChangedHandler = ^(GCControllerButtonInput *boton, float valor, BOOL pulsado) {
        [yo central:pulsado];
    };
    /* Después: si fueran el mismo elemento, manda el central. */
    LPCentral(mando).pressedChangedHandler = ^(GCControllerButtonInput *boton, float valor, BOOL pulsado) {
        [yo central:pulsado];
    };
}

- (void)atenderCombinacion:(GCController *)mando {
    __weak LPMenuMando *yo = self;
    __weak GCExtendedGamepad *botones = mando.extendedGamepad;
    __block unsigned antes = 0;
    __block lp_bm_rayas rayas = { false, false };
    GCControllerButtonValueChangedHandler aviso = ^(GCControllerButtonInput *boton, float valor, BOOL pulsado) {
        GCExtendedGamepad *b = botones;
        unsigned ahora = (b.buttonMenu.pressed ? LP_MN_B_START : 0) | (b.buttonOptions.pressed ? LP_MN_B_SELECT : 0) |
            (b.leftShoulder.pressed ? LP_MN_B_L1 : 0) | (b.rightShoulder.pressed ? LP_MN_B_R1 : 0);
        if (lp_mn_combina(&antes, ahora)) {
            [yo combinado];
        }
        if (lp_bm_suelta_menu(&rayas, b.buttonMenu.pressed, (ahora & ~(unsigned)LP_MN_B_START) != 0)) {
            [yo rayas];
        }
    };
    for (GCControllerButtonInput *boton in LPLosCuatro(mando.extendedGamepad)) {
        boton.pressedChangedHandler = aviso;
    }
}

- (void)combinado {
    if (!_acabado) {
        _alCombinar();
    }
}

- (void)rayas {
    if (!_acabado && !_tomado && _alMenu != nil) {
        _alMenu();
    }
}

/* Al soltar: mientras se mantiene no se sabe si es una pulsación larga, que es de iOS. */
- (void)central:(BOOL)pulsado {
    NSTimeInterval ahora = [NSProcessInfo processInfo].systemUptime;
    if (pulsado) {
        _pulsadoDesde = ahora;
        return;
    }
    BOOL corta = _pulsadoDesde > 0 && ahora - _pulsadoDesde < LP_MN_PULSACION_CORTA;
    _pulsadoDesde = 0;
    if (corta && !_acabado) {
        _alPulsar();
    }
}

/* El motor pone sus avisos con esta misma notificación: se espera a que acabe. */
- (void)conectado:(NSNotification *)aviso {
    GCController *mando = aviso.object;
    dispatch_async(dispatch_get_main_queue(), ^{
        if (self->_acabado) {
            return;
        }
        [self atenderCentral:mando];
        [self atenderCombinacion:mando];
        if (self->_tomado) {
            [self tomar:mando];
        }
    });
}

#pragma mark - Lo demás

- (void)tomar {
    if (_tomado || _acabado) {
        return;
    }
    _tomado = YES;
    _lector.repite = YES; /* mantener la cruceta, igual que en las demás pantallas */
    for (GCController *mando in [GCController controllers]) {
        [self tomar:mando];
    }
}

- (void)tomar:(GCController *)mando {
    GCExtendedGamepad *botones = mando.extendedGamepad;
    if (botones == nil) {
        return;
    }
    /* Si aún no se había devuelto, el del motor ya está guardado. */
    GCExtendedGamepadValueChangedHandler actual = botones.valueChangedHandler;
    if (actual != nil && actual != _nuestro) {
        [_delMotor setObject:actual forKey:mando];
    }
    [_lector partirDe:LPLeer(botones)];
    botones.valueChangedHandler = _nuestro;
}

- (void)leido:(GCExtendedGamepad *)botones {
    if (_acabado) {
        return;
    }
    if (_tomado) {
        [_lector leido:LPLeer(botones)];
    } else {
        [self devolver:botones];
    }
}

- (void)devolver {
    if (!_tomado) {
        return;
    }
    _tomado = NO;
    _lector.repite = NO;
    for (GCController *mando in [GCController controllers]) {
        [self devolver:mando.extendedGamepad];
    }
}

- (void)devolver:(GCExtendedGamepad *)botones {
    GCController *mando = botones.controller;
    GCExtendedGamepadValueChangedHandler suyo = mando != nil ? [_delMotor objectForKey:mando] : nil;
    if (suyo == nil || LPAlgoPulsado(LPLeer(botones))) {
        return; /* se vuelve a mirar en el siguiente aviso, al soltar */
    }
    [_delMotor removeObjectForKey:mando];
    botones.valueChangedHandler = suyo;
    suyo(botones, botones.buttonA); /* una lectura entera, por si hay un stick o un gatillo a medias */
}

- (void)acabar {
    _acabado = YES;
    _tomado = NO;
    _lector.repite = NO;
    [_delMotor removeAllObjects];
    [[NSNotificationCenter defaultCenter] removeObserver:self];
    for (GCController *mando in [GCController controllers]) {
        LPCentral(mando).pressedChangedHandler = nil;
        LPCaptura(mando).pressedChangedHandler = nil;
        for (GCControllerButtonInput *boton in LPLosCuatro(mando.extendedGamepad)) {
            boton.pressedChangedHandler = nil;
        }
    }
}

@end
