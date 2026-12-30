/* TEMPORAL (ver LPUltimoBoton.h). */
#import "LPUltimoBoton.h"

#import <GameController/GameController.h>
#import <QuartzCore/QuartzCore.h>

/* Lo pulsado, con el nombre de physicalInputProfile; si un elemento tiene varios, todos. Los sticks como cruceta no: uno que
 * no vuelve del todo al centro contaría siempre. */
static NSSet<NSString *> *LPPulsados(void) {
    NSMutableSet<NSString *> *pulsados = [NSMutableSet set];
    for (GCController *mando in [GCController controllers]) {
        GCPhysicalInputProfile *todo = mando.physicalInputProfile;
        NSMapTable<GCControllerButtonInput *, NSMutableArray<NSString *> *> *nombres = [NSMapTable strongToStrongObjectsMapTable];
        for (NSString *nombre in [todo.buttons.allKeys sortedArrayUsingSelector:@selector(compare:)]) {
            GCControllerButtonInput *boton = todo.buttons[nombre];
            if (![nombres objectForKey:boton]) {
                [nombres setObject:[NSMutableArray array] forKey:boton];
            }
            [[nombres objectForKey:boton] addObject:nombre];
        }
        for (GCControllerButtonInput *boton in nombres) {
            if (boton.pressed) {
                [pulsados addObject:[[nombres objectForKey:boton] componentsJoinedByString:@" / "]];
            }
        }
        for (NSString *nombre in todo.dpads) {
            if ([nombre isEqualToString:GCInputLeftThumbstick] || [nombre isEqualToString:GCInputRightThumbstick]) {
                continue;
            }
            GCControllerDirectionPad *cruz = todo.dpads[nombre];
            if (cruz.up.pressed || cruz.down.pressed || cruz.left.pressed || cruz.right.pressed) {
                [pulsados addObject:nombre];
            }
        }
    }
    return pulsados;
}

@implementation LPUltimoBoton {
    CADisplayLink *_reloj;
    NSSet<NSString *> *_antes;
    NSMutableArray<NSString *> *_ultimos;
}

- (instancetype)init {
    self = [super init];
    _ultimos = [NSMutableArray array];
    return self;
}

- (NSArray<NSString *> *)ultimos {
    return [_ultimos copy];
}

- (void)empezar {
    if (_reloj != nil) {
        return;
    }
    _antes = LPPulsados();
    _reloj = [CADisplayLink displayLinkWithTarget:self selector:@selector(mirar)];
    [_reloj addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
}

- (void)parar {
    [_reloj invalidate];
    _reloj = nil;
}

- (void)mirar {
    NSSet<NSString *> *ahora = LPPulsados();
    BOOL nuevo = NO;
    for (NSString *nombre in ahora) {
        if (![_antes containsObject:nombre]) {
            [_ultimos insertObject:nombre atIndex:0];
            nuevo = YES;
        }
    }
    _antes = ahora;
    while (_ultimos.count > 3) {
        [_ultimos removeLastObject];
    }
    if (nuevo && _alCambiar != nil) {
        _alCambiar();
    }
}

@end
