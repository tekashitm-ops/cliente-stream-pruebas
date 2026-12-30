#import "LPAjustesInforme.h"
#import "LPAjustesTextos.h"

#import <AVFoundation/AVFoundation.h>
#import <GameController/GameController.h>
#import <Network/Network.h>
#import <UIKit/UIKit.h>

#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>

/* La de la wifi, que es la que enseña la fuente. nil = no hay. */
static NSString *LPDireccionPropia(void) {
    struct ifaddrs *todas = NULL;
    NSString *direccion = nil;
    if (getifaddrs(&todas) != 0) {
        return nil;
    }
    for (struct ifaddrs *una = todas; una != NULL && direccion == nil; una = una->ifa_next) {
        char texto[INET_ADDRSTRLEN];
        if (una->ifa_addr != NULL && una->ifa_addr->sa_family == AF_INET && (una->ifa_flags & IFF_UP) != 0 &&
            strcmp(una->ifa_name, "en0") == 0 &&
            inet_ntop(AF_INET, &((struct sockaddr_in *)una->ifa_addr)->sin_addr, texto, sizeof texto) != NULL) {
            direccion = @(texto);
        }
    }
    freeifaddrs(todas);
    return direccion;
}

@implementation LPAjustesInforme {
    BOOL _fijo;
    nw_path_monitor_t _red;
    const char *_conexion; /* de LPAjustesTextos.h; "" = aún no se sabe */
}

- (instancetype)initFijo:(BOOL)fijo {
    self = [super init];
    _fijo = fijo;
    _conexion = "";
    return self;
}

- (void)dealloc {
    [self parar];
}

- (void)empezar {
    if (_fijo || _red != nil) {
        return;
    }
    __weak LPAjustesInforme *yo = self;
    _red = nw_path_monitor_create();
    nw_path_monitor_set_queue(_red, dispatch_get_main_queue());
    nw_path_monitor_set_update_handler(_red, ^(nw_path_t camino) {
        [yo camino:camino];
    });
    nw_path_monitor_start(_red);
    NSNotificationCenter *centro = [NSNotificationCenter defaultCenter];
    for (NSNotificationName aviso in @[GCControllerDidConnectNotification, GCControllerDidDisconnectNotification,
                                       AVAudioSessionRouteChangeNotification]) {
        [centro addObserver:self selector:@selector(cambiado) name:aviso object:nil];
    }
}

- (void)parar {
    if (_red == nil) {
        return;
    }
    nw_path_monitor_cancel(_red);
    _red = nil;
    [[NSNotificationCenter defaultCenter] removeObserver:self];
}

- (void)camino:(nw_path_t)camino {
    if (nw_path_get_status(camino) != nw_path_status_satisfied) {
        _conexion = LP_AJ_T_SIN_RED;
    } else if (nw_path_uses_interface_type(camino, nw_interface_type_wifi)) {
        _conexion = LP_AJ_T_WIFI;
    } else if (nw_path_uses_interface_type(camino, nw_interface_type_wired)) {
        _conexion = LP_AJ_T_CABLE;
    } else if (nw_path_uses_interface_type(camino, nw_interface_type_cellular)) {
        _conexion = LP_AJ_T_MOVILES;
    } else {
        _conexion = LP_AJ_T_OTRA_RED;
    }
    [self cambiado];
}

/* El del sonido llega por otro hilo. */
- (void)cambiado {
    dispatch_async(dispatch_get_main_queue(), ^{
        if (self->_alCambiar != nil) {
            self->_alCambiar();
        }
    });
}

- (void)ponerEn:(lp_aj_datos *)datos {
    if (_fijo) {
        lp_aj_copiar(datos->conexion, LP_AJ_T_WIFI);
        lp_aj_copiar(datos->version, "1.0");
        lp_aj_copiar(datos->sistema, "26.0");
        lp_aj_copiar(datos->modelo, "iPhone");
        lp_aj_copiar(datos->ip, "192.0.2.20");
        lp_aj_copiar(datos->mando, "Mando de prueba");
        lp_aj_copiar(datos->mando_bateria, "80 %");
        lp_aj_copiar(datos->salida, "iPhone");
        return;
    }
    UIDevice *iphone = UIDevice.currentDevice;
    NSString *version = [[NSBundle mainBundle] objectForInfoDictionaryKey:@"CFBundleShortVersionString"];
    lp_aj_copiar(datos->conexion, _conexion);
    lp_aj_copiar(datos->version, version.UTF8String);
    lp_aj_copiar(datos->sistema, iphone.systemVersion.UTF8String);
    lp_aj_copiar(datos->modelo, iphone.model.UTF8String);
    lp_aj_copiar(datos->ip, LPDireccionPropia().UTF8String);
    lp_aj_copiar(datos->salida, [AVAudioSession sharedInstance].currentRoute.outputs.firstObject.portName.UTF8String);

    GCController *mando = GCController.current ?: [GCController controllers].firstObject;
    if (mando == nil) {
        return;
    }
    lp_aj_copiar(datos->mando, mando.vendorName.length > 0 ? mando.vendorName.UTF8String : LP_AJ_T_MANDO);
    /* Los que van enchufados al iPhone no llevan batería: entonces no sale. */
    if (mando.battery != nil && mando.battery.batteryState != GCDeviceBatteryStateUnknown) {
        snprintf(datos->mando_bateria, sizeof datos->mando_bateria, "%ld %%", lroundf(mando.battery.batteryLevel * 100));
    }
}

@end
