#import "LPReparto.h"

NSNotificationName const LPEstadoCambiado = @"LPEstadoCambiado";

@implementation LPReparto {
    NSArray<id<LPBibliotecaAvisos>> *_pantallas;
}

- (instancetype)initConPantallas:(NSArray<id<LPBibliotecaAvisos>> *)pantallas {
    self = [super init];
    _pantallas = [pantallas copy];
    return self;
}

- (void)bibliotecaCambiada {
    for (id<LPBibliotecaAvisos> pantalla in _pantallas) {
        [pantalla bibliotecaCambiada];
    }
}

- (void)estadoCambiado {
    for (id<LPBibliotecaAvisos> pantalla in _pantallas) {
        [pantalla estadoCambiado];
    }
    [[NSNotificationCenter defaultCenter] postNotificationName:LPEstadoCambiado object:nil];
}

- (void)pinParaEscribir:(NSString *)pin {
    for (id<LPBibliotecaAvisos> pantalla in _pantallas) {
        [pantalla pinParaEscribir:pin];
    }
}

- (void)emparejado {
    for (id<LPBibliotecaAvisos> pantalla in _pantallas) {
        [pantalla emparejado];
    }
}

- (void)emparejarFallo:(LPClave)error {
    for (id<LPBibliotecaAvisos> pantalla in _pantallas) {
        [pantalla emparejarFallo:error];
    }
}

- (void)caratulaLista:(uint32_t)numero archivo:(NSString *)ruta {
    for (id<LPBibliotecaAvisos> pantalla in _pantallas) {
        [pantalla caratulaLista:numero archivo:ruta];
    }
}

- (void)juegoTerminado:(LPClave)motivo {
    [_delante juegoTerminado:motivo];
}

@end
