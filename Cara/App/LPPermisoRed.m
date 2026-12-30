#import "LPPermisoRed.h"

#import <Network/Network.h>
#include <dns_sd.h>

static BOOL LPLoNiega(nw_error_t error) {
    return error != nil && nw_error_get_error_domain(error) == nw_error_domain_dns &&
        nw_error_get_error_code(error) == kDNSServiceErr_PolicyDenied;
}

@implementation LPPermisoRed {
    nw_browser_t _busca;
    NSUInteger _vez; /* lo que llegue de una búsqueda anterior no vale */
}

- (void)dealloc {
    [self dejar];
}

- (void)mirar {
    [self dejar];
    /* El mismo servicio que busca el motor: iOS solo deja buscar los apuntados ahí. */
    NSArray<NSString *> *servicios = [[NSBundle mainBundle] objectForInfoDictionaryKey:@"NSBonjourServices"];
    if (servicios.count == 0) {
        return;
    }
    nw_browse_descriptor_t que = nw_browse_descriptor_create_bonjour_service(servicios[0].UTF8String, NULL);
    _busca = nw_browser_create(que, nw_parameters_create());
    nw_browser_set_queue(_busca, dispatch_get_main_queue());
    NSUInteger vez = _vez;
    __weak LPPermisoRed *yo = self;
    nw_browser_set_state_changed_handler(_busca, ^(nw_browser_state_t estado, nw_error_t error) {
        if (LPLoNiega(error)) {
            [yo poner:YES vez:vez];
        } else if (estado == nw_browser_state_ready) {
            [yo poner:NO vez:vez];
        }
    });
    nw_browser_start(_busca);
}

- (void)dejar {
    _vez++;
    if (_busca != nil) {
        nw_browser_cancel(_busca);
        _busca = nil;
    }
}

- (void)poner:(BOOL)negado vez:(NSUInteger)vez {
    if (vez != _vez || negado == _negado) {
        return;
    }
    _negado = negado;
    if (_alCambiar != nil) {
        _alCambiar();
    }
}

@end
