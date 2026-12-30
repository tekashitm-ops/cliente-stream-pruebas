#import "LPBarraDatos.h"
#import <Network/Network.h>
#import <UIKit/UIKit.h>

/* Cuántas barras miran la batería. La vigilancia es una para todo el teléfono, y al salir del juego la de Inicio ya mira
 * cuando la del menú aún no ha parado: solo la apaga la última. Hilo principal. */
static NSUInteger LPMirando;

@implementation LPBarraDatos {
    BOOL _fijo;
    BOOL _mirando;
    BOOL _wifi;
    NSDateFormatter *_formato;
    NSTimer *_reloj;
    nw_path_monitor_t _red;
}

- (instancetype)init {
    self = [super init];
    _fijo = [[NSUserDefaults standardUserDefaults] stringForKey:@"LPDemo"] != nil;
    _formato = [[NSDateFormatter alloc] init];
    _formato.dateStyle = NSDateFormatterNoStyle;
    _formato.timeStyle = NSDateFormatterShortStyle; /* 12 o 24 horas, lo que diga el iPhone */
    return self;
}

- (void)dealloc {
    [self parar];
}

- (void)empezar {
    if (_fijo || _mirando) {
        return;
    }
    _mirando = YES;
    LPMirando++;
    UIDevice.currentDevice.batteryMonitoringEnabled = YES;
    NSNotificationCenter *centro = [NSNotificationCenter defaultCenter];
    for (NSNotificationName aviso in @[UIDeviceBatteryLevelDidChangeNotification, UIDeviceBatteryStateDidChangeNotification,
                                       UIApplicationSignificantTimeChangeNotification, NSCurrentLocaleDidChangeNotification]) {
        [centro addObserver:self selector:@selector(cambiado) name:aviso object:nil];
    }
    __weak LPBarraDatos *yo = self;
    _red = nw_path_monitor_create();
    nw_path_monitor_set_queue(_red, dispatch_get_main_queue());
    nw_path_monitor_set_update_handler(_red, ^(nw_path_t camino) {
        [yo wifi:nw_path_get_status(camino) == nw_path_status_satisfied
                 && nw_path_uses_interface_type(camino, nw_interface_type_wifi)];
    });
    nw_path_monitor_start(_red);
    [self esperarMinuto];
    [self cambiado];
}

- (void)parar {
    if (!_mirando) {
        return;
    }
    _mirando = NO;
    [[NSNotificationCenter defaultCenter] removeObserver:self];
    if (--LPMirando == 0) {
        UIDevice.currentDevice.batteryMonitoringEnabled = NO;
    }
    [_reloj invalidate];
    _reloj = nil;
    nw_path_monitor_cancel(_red);
    _red = nil;
}

/* Justo al cambiar el minuto, y no cada 60 s desde que se abre. */
- (void)esperarMinuto {
    NSTimeInterval falta = 60 - fmod([NSDate date].timeIntervalSince1970, 60);
    __weak LPBarraDatos *yo = self;
    _reloj = [NSTimer scheduledTimerWithTimeInterval:falta + 0.05 repeats:NO block:^(NSTimer *reloj) {
        [yo esperarMinuto];
        [yo cambiado];
    }];
}

- (void)wifi:(BOOL)hay {
    if (hay != _wifi) {
        _wifi = hay;
        [self cambiado];
    }
}

- (void)cambiado {
    /* El de la batería puede llegar por otro hilo. */
    if (![NSThread isMainThread]) {
        dispatch_async(dispatch_get_main_queue(), ^{
            [self cambiado];
        });
        return;
    }
    if (_alCambiar != nil) {
        _alCambiar();
    }
}

- (void)ponerEn:(lp_es_datos *)datos {
    float nivel = _fijo ? 0.8f : UIDevice.currentDevice.batteryLevel; /* -1: no se sabe */
    UIDeviceBatteryState estado = _fijo ? UIDeviceBatteryStateUnplugged : UIDevice.currentDevice.batteryState;
    NSString *hora = _fijo ? @"12:34" : [_formato stringFromDate:[NSDate date]];
    strlcpy(datos->hora, hora.UTF8String ?: "", sizeof datos->hora);
    if (nivel >= 0) {
        snprintf(datos->porcentaje, sizeof datos->porcentaje, "%d%%", (int)lroundf(nivel * 100));
    } else {
        datos->porcentaje[0] = '\0';
    }
    datos->carga = lp_es_barras(nivel);
    datos->cargando = estado == UIDeviceBatteryStateCharging || estado == UIDeviceBatteryStateFull;
    datos->wifi = _fijo || _wifi;
}

@end
