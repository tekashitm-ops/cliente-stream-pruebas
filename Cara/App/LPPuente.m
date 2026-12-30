#import "LPPuente.h"
#import "LPPuenteReal.h"
#import "LPDemo.h"

#import "lp_catalogo.h"

@implementation LPJuegoPC

- (instancetype)initConNumero:(uint32_t)numero nombre:(NSString *)nombre {
    self = [super init];
    _numero = numero;
    _nombre = [nombre copy];
    return self;
}

@end

@implementation LPPCVisto

- (instancetype)initConClave:(NSString *)clave nombre:(NSString *)nombre emparejado:(BOOL)emparejado {
    self = [super init];
    _clave = [clave copy];
    _nombre = [nombre copy];
    _emparejado = emparejado;
    return self;
}

- (BOOL)isEqual:(id)otro {
    if (![otro isKindOfClass:[LPPCVisto class]]) {
        return NO;
    }
    LPPCVisto *visto = otro;
    return [visto.clave isEqualToString:_clave] && [visto.nombre isEqualToString:_nombre] && visto.emparejado == _emparejado;
}

- (NSUInteger)hash {
    return _clave.hash;
}

@end

@implementation LPCalidad
@end

BOOL LPEsEscritorio(NSString *nombre) {
    return lp_ct_es_escritorio(nombre.UTF8String);
}

id<LPPuente> LPPuenteCrear(void) {
    NSString *demo = [[NSUserDefaults standardUserDefaults] stringForKey:@"LPDemo"];
    if (demo != nil) {
        return [[LPDemo alloc] initConSituacion:[LPDemo situacionDeNombre:demo]];
    }
    return [[LPPuenteReal alloc] init];
}
