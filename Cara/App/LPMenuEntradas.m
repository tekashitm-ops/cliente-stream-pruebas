#import "LPMenuEntradas.h"
#import "LPMenuPasos.h"

#import <GameController/GameController.h>

/* Se queda con las teclas y no hace nada con ellas. Fuera de la vista del juego: si no, le llegarían después. */
@interface LPMenuTeclas : UIView
@end

@implementation LPMenuTeclas

- (BOOL)canBecomeFirstResponder {
    return YES;
}

- (void)pressesBegan:(NSSet<UIPress *> *)teclas withEvent:(UIPressesEvent *)evento {
}

- (void)pressesChanged:(NSSet<UIPress *> *)teclas withEvent:(UIPressesEvent *)evento {
}

- (void)pressesEnded:(NSSet<UIPress *> *)teclas withEvent:(UIPressesEvent *)evento {
}

- (void)pressesCancelled:(NSSet<UIPress *> *)teclas withEvent:(UIPressesEvent *)evento {
}

@end

/* Los avisos que el motor tiene puestos en un ratón. */
@interface LPMenuRaton : NSObject
@property (nonatomic, copy) GCMouseMoved mover;
@property (nonatomic, copy) NSArray<GCControllerButtonInput *> *botones;
@property (nonatomic, copy) NSArray<GCControllerButtonValueChangedHandler> *avisos; /* uno por botón */
@end

@implementation LPMenuRaton
@end

static NSArray<GCControllerButtonInput *> *LPBotonesDe(GCMouse *raton) {
    GCMouseInput *entrada = raton.mouseInput;
    if (entrada == nil) {
        return @[];
    }
    NSMutableArray<GCControllerButtonInput *> *todos = [NSMutableArray arrayWithObject:entrada.leftButton];
    if (entrada.middleButton != nil) {
        [todos addObject:entrada.middleButton];
    }
    if (entrada.rightButton != nil) {
        [todos addObject:entrada.rightButton];
    }
    [todos addObjectsFromArray:entrada.auxiliaryButtons ?: @[]];
    return todos;
}

/* Ella o la que, dentro de ella, recibe ahora las teclas: con el teclado en pantalla es un campo de texto. */
static UIView *LPQuienEscribe(UIView *vista) {
    if (vista.isFirstResponder) {
        return vista;
    }
    for (UIView *una in vista.subviews) {
        UIView *esa = LPQuienEscribe(una);
        if (esa != nil) {
            return esa;
        }
    }
    return nil;
}

@implementation LPMenuEntradas {
    __weak UIView *_pantalla;
    __weak UIView *_juego;
    __weak UIView *_escribia;
    void (^_alPedir)(uint16_t, uint8_t, uint16_t);
    lp_mn_sensores _sensores;
    LPMenuTeclas *_teclas;
    NSMapTable<GCMouse *, LPMenuRaton *> *_delMotor;
    BOOL _tomado;
    BOOL _acabado;
}

- (instancetype)initConPantalla:(UIView *)pantalla juego:(UIView *)juego
                        alPedir:(void (^)(uint16_t, uint8_t, uint16_t))alPedir {
    self = [super init];
    _pantalla = pantalla;
    _juego = juego;
    _alPedir = [alPedir copy];
    _teclas = [[LPMenuTeclas alloc] init];
    _delMotor = [NSMapTable strongToStrongObjectsMapTable];
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(conectado:)
                                                 name:GCMouseDidConnectNotification object:nil];
    return self;
}

- (void)tomar {
    if (_acabado) {
        return;
    }
    if (!_tomado) {
        _tomado = YES;
        for (GCMouse *raton in [GCMouse mice]) {
            [self tomar:raton];
        }
        _sensores.parados = true;
        [self sensores:NO];
    }
    [self tomarTeclas];
}

- (void)devolver {
    if (!_tomado || _acabado) {
        return;
    }
    _tomado = NO;
    for (GCMouse *raton in [GCMouse mice]) {
        [self devolver:raton];
    }
    [_delMotor removeAllObjects];
    _sensores.parados = false;
    [self sensores:YES];
    if (_teclas.superview != nil) {
        [(_escribia ?: _juego) becomeFirstResponder];
        _escribia = nil;
        [_teclas removeFromSuperview];
    }
}

- (void)acabar {
    _acabado = YES;
    [_delMotor removeAllObjects];
    [[NSNotificationCenter defaultCenter] removeObserver:self];
    [_teclas removeFromSuperview];
}

#pragma mark - Teclado

- (void)tomarTeclas {
    if (_teclas.superview != nil || _pantalla.window == nil) {
        return;
    }
    _escribia = LPQuienEscribe(_juego);
    [_pantalla addSubview:_teclas];
    [_teclas becomeFirstResponder];
}

#pragma mark - Sensores

- (BOOL)pideMando:(uint16_t)mando sensor:(uint8_t)sensor hz:(uint16_t)hz {
    return lp_mn_sensor_pide(&_sensores, mando, sensor, hz);
}

- (void)sensores:(BOOL)andan {
    for (uint16_t mando = 0; mando < LP_MN_MANDOS; mando++) {
        for (uint8_t i = 0; i < LP_MN_SENSORES; i++) {
            uint16_t hz = _sensores.hz[mando][i];
            if (hz > 0) {
                _alPedir(mando, i + 1, andan ? hz : 0);
            }
        }
    }
}

#pragma mark - Ratón

- (void)tomar:(GCMouse *)raton {
    if (raton.mouseInput == nil || [_delMotor objectForKey:raton] != nil) {
        return;
    }
    LPMenuRaton *suyo = [[LPMenuRaton alloc] init];
    suyo.mover = raton.mouseInput.mouseMovedHandler;
    suyo.botones = LPBotonesDe(raton);
    NSMutableArray *avisos = [NSMutableArray array];
    for (GCControllerButtonInput *boton in suyo.botones) {
        GCControllerButtonValueChangedHandler aviso = boton.pressedChangedHandler;
        if (aviso != nil && boton.pressed) {
            aviso(boton, 0, NO); /* o el PC lo tendría pulsado hasta cerrar el menú */
        }
        [avisos addObject:aviso ?: ^(GCControllerButtonInput *b, float valor, BOOL pulsado) {}];
        boton.pressedChangedHandler = nil;
    }
    suyo.avisos = avisos;
    raton.mouseInput.mouseMovedHandler = nil;
    [_delMotor setObject:suyo forKey:raton];
}

- (void)devolver:(GCMouse *)raton {
    LPMenuRaton *suyo = [_delMotor objectForKey:raton];
    if (suyo == nil) {
        return;
    }
    raton.mouseInput.mouseMovedHandler = suyo.mover;
    for (NSUInteger i = 0; i < suyo.botones.count; i++) {
        suyo.botones[i].pressedChangedHandler = suyo.avisos[i];
    }
}

/* El motor pone sus avisos con esta misma notificación: se espera a que acabe. */
- (void)conectado:(NSNotification *)aviso {
    GCMouse *raton = aviso.object;
    dispatch_async(dispatch_get_main_queue(), ^{
        if (self->_tomado && !self->_acabado) {
            [self->_delMotor removeObjectForKey:raton]; /* los de antes de desconectarse ya no valen */
            [self tomar:raton];
        }
    });
}

@end
