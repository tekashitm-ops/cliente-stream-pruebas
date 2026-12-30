#import "LPWebMando.h"

#import <GameController/GameController.h>

@implementation LPWebMando {
    NSMapTable<GCControllerButtonInput *, GCControllerButtonValueChangedHandler> *_botones;
    NSMapTable<GCControllerAxisInput *, GCControllerAxisValueChangedHandler> *_ejes;
}

+ (instancetype)unico {
    static LPWebMando *unico;
    static dispatch_once_t una;
    dispatch_once(&una, ^{
        unico = [[LPWebMando alloc] init];
    });
    return unico;
}

- (instancetype)init {
    self = [super init];
    _botones = [NSMapTable weakToStrongObjectsMapTable];
    _ejes = [NSMapTable weakToStrongObjectsMapTable];
    return self;
}

- (void)quitar {
    [self callarCentral];
    for (GCController *mando in [GCController controllers]) {
        GCPhysicalInputProfile *todo = mando.physicalInputProfile;
        NSMutableSet<GCControllerButtonInput *> *botones = [NSMutableSet setWithSet:todo.allButtons];
        for (GCControllerDirectionPad *cruz in todo.allDpads) {
            [botones addObjectsFromArray:@[cruz.up, cruz.down, cruz.left, cruz.right]];
            for (GCControllerAxisInput *eje in @[cruz.xAxis, cruz.yAxis]) {
                GCControllerAxisValueChangedHandler suyo = eje.valueChangedHandler;
                if (suyo != nil) {
                    eje.valueChangedHandler = nil;
                    [_ejes setObject:suyo forKey:eje];
                    suyo(eje, 0);
                }
            }
        }
        for (GCControllerButtonInput *boton in botones) {
            GCControllerButtonValueChangedHandler suyo = boton.valueChangedHandler;
            if (suyo != nil) {
                boton.valueChangedHandler = nil;
                [_botones setObject:suyo forKey:boton];
                suyo(boton, 0, NO);
            }
        }
    }
}

- (void)dar {
    for (GCControllerButtonInput *boton in _botones.keyEnumerator.allObjects) {
        GCControllerButtonValueChangedHandler suyo = [_botones objectForKey:boton];
        if (suyo != nil && boton.valueChangedHandler == nil) {
            boton.valueChangedHandler = suyo;
            suyo(boton, boton.value, boton.pressed);
        }
    }
    for (GCControllerAxisInput *eje in _ejes.keyEnumerator.allObjects) {
        GCControllerAxisValueChangedHandler suyo = [_ejes objectForKey:eje];
        if (suyo != nil && eje.valueChangedHandler == nil) {
            eje.valueChangedHandler = suyo;
            suyo(eje, eje.value);
        }
    }
    [_botones removeAllObjects];
    [_ejes removeAllObjects];
    [self callarCentral];
}

- (void)callarCentral {
    for (GCController *mando in [GCController controllers]) {
        GCControllerButtonInput *central = mando.physicalInputProfile.buttons[GCInputButtonHome];
        GCControllerButtonValueChangedHandler suyo = central.valueChangedHandler;
        if (suyo != nil) {
            central.valueChangedHandler = nil;
            suyo(central, 0, NO); /* por si estaba pulsado al ponerlo */
        }
    }
}

- (BOOL)algoPulsado {
    for (GCController *mando in [GCController controllers]) {
        GCPhysicalInputProfile *todo = mando.physicalInputProfile;
        NSMutableSet<GCControllerButtonInput *> *botones = [NSMutableSet setWithSet:todo.allButtons];
        for (NSString *stick in @[GCInputLeftThumbstick, GCInputRightThumbstick]) {
            GCControllerDirectionPad *cual = todo.dpads[stick];
            if (cual != nil) {
                [botones minusSet:[NSSet setWithArray:@[cual.up, cual.down, cual.left, cual.right]]];
            }
        }
        for (GCControllerButtonInput *boton in botones) {
            if (boton.pressed) {
                return YES;
            }
        }
    }
    return NO;
}

@end
