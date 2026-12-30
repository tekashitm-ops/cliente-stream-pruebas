#import "LPSonido.h"

#import <AVFoundation/AVFoundation.h>
#import <UIKit/UIKit.h>

@interface LPSonido ()
@property (atomic) BOOL jugando;
@end

@implementation LPSonido {
    lp_so_turno _turno;    /* del hilo principal; lo demás, de la cola */
    dispatch_queue_t _cola;
    NSArray<NSArray<AVAudioPlayer *> *> *_voces; /* por lp_so_cual */
    NSUInteger _siguiente[LP_SO_CUANTOS];
}

+ (instancetype)unico {
    static LPSonido *unico;
    static dispatch_once_t una;
    dispatch_once(&una, ^{
        unico = [[LPSonido alloc] init];
    });
    return unico;
}

- (instancetype)init {
    self = [super init];
    _cola = dispatch_queue_create("sonidos", dispatch_queue_attr_make_with_qos_class(DISPATCH_QUEUE_SERIAL,
                                                                                     QOS_CLASS_USER_INITIATED, 0));
    /* Lo que dure la app: no hay que quitarlo. */
    [[NSNotificationCenter defaultCenter] addObserver:self selector:@selector(cambia:)
                                                 name:AVAudioSessionRouteChangeNotification object:nil];
    return self;
}

+ (void)preparar {
    LPSonido *yo = [self unico];
    dispatch_async(yo->_cola, ^{
        [yo mezclar];
        [yo cargar];
    });
}

+ (void)suena:(lp_so_cual)cual {
    LPSonido *yo = [self unico];
    lp_so_cual corta;
    if ([UIApplication sharedApplication].applicationState == UIApplicationStateBackground ||
        !lp_so_toca(&yo->_turno, cual, [NSProcessInfo processInfo].systemUptime, &corta)) {
        return;
    }
    dispatch_async(yo->_cola, ^{
        [yo tocar:cual cortando:corta];
    });
}

+ (void)jugando:(BOOL)jugando {
    LPSonido *yo = [self unico];
    yo.jugando = jugando;
    if (jugando) {
        [self callarArranque]; /* es el único que dura */
    } else {
        dispatch_async(yo->_cola, ^{
            [yo mezclar];
        });
    }
}

+ (void)callarArranque {
    LPSonido *yo = [self unico];
    dispatch_async(yo->_cola, ^{
        for (AVAudioPlayer *voz in yo->_voces[LP_SO_ARRANQUE]) {
            [voz stop];
        }
    });
}

#pragma mark - En la cola

/* El juego pone la suya al empezar (Connection.m) y, al cerrar su audio, otra más: lo hace en su hilo, y puede ser después
 * de que ya se vea Inicio. Por eso no basta con pedirla una vez al volver: también cuando cambie y antes de cada sonido. */
- (void)mezclar {
    AVAudioSession *sesion = [AVAudioSession sharedInstance];
    if (!self.jugando && ![sesion.category isEqualToString:AVAudioSessionCategoryAmbient]) {
        [sesion setCategory:AVAudioSessionCategoryAmbient error:nil];
    }
}

/* Llega en cualquier hilo. */
- (void)cambia:(NSNotification *)aviso {
    if ([aviso.userInfo[AVAudioSessionRouteChangeReasonKey] unsignedIntegerValue] ==
        AVAudioSessionRouteChangeReasonCategoryChange) {
        dispatch_async(_cola, ^{
            [self mezclar];
        });
    }
}

- (void)cargar {
    NSMutableArray<NSArray<AVAudioPlayer *> *> *voces = [NSMutableArray array];
    for (int i = 0; i < LP_SO_CUANTOS; i++) {
        NSMutableArray<AVAudioPlayer *> *suyas = [NSMutableArray array];
        const char *nombre = lp_so_archivo((lp_so_cual)i);
        NSURL *donde = nombre != NULL ? [[NSBundle mainBundle] URLForResource:@(nombre) withExtension:@"wav"] : nil;
        NSData *datos = donde != nil ? [NSData dataWithContentsOfURL:donde] : nil;
        for (int v = 0; datos != nil && v < lp_so_voces((lp_so_cual)i); v++) {
            AVAudioPlayer *voz = [[AVAudioPlayer alloc] initWithData:datos error:nil];
            if (voz != nil) {
                [voz prepareToPlay];
                [suyas addObject:voz];
            }
        }
        [voces addObject:suyas];
    }
    _voces = voces;
}

- (void)tocar:(lp_so_cual)cual cortando:(lp_so_cual)corta {
    for (AVAudioPlayer *otra in _voces[corta]) {
        [otra stop];
    }
    NSArray<AVAudioPlayer *> *voces = _voces[cual];
    if (voces.count == 0) {
        return;
    }
    [self mezclar];
    AVAudioPlayer *voz = voces[_siguiente[cual]++ % voces.count];
    voz.currentTime = 0;
    [voz play];
}

@end
