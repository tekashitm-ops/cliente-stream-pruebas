#import "LPBotonesSistema.h"

#import <GameController/GameController.h>
#import <UIKit/UIKit.h>

@implementation LPBotonesSistema

+ (void)empezar {
    static dispatch_once_t una;
    dispatch_once(&una, ^{
        NSNotificationCenter *centro = [NSNotificationCenter defaultCenter];
        for (NSNotificationName cuando in @[GCControllerDidConnectNotification, GCControllerDidBecomeCurrentNotification,
                                            UIApplicationWillEnterForegroundNotification,
                                            UIApplicationDidBecomeActiveNotification]) {
            [centro addObserver:self selector:@selector(quitar) name:cuando object:nil];
        }
    });
    [self quitar];
}

/* Todos los elementos, como hace el motor: también el de captura, que no está en extendedGamepad. */
+ (void)quitar {
    for (GCController *mando in [GCController controllers]) {
        for (GCControllerElement *boton in mando.physicalInputProfile.allElements) {
            boton.preferredSystemGestureState = GCSystemGestureStateDisabled;
        }
    }
}

@end
