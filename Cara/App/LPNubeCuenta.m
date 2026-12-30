#import "LPNubeCuenta.h"

#import <Security/Security.h>

static NSString * const LPServicio = @"cuenta-nube";
static NSString * const LPCorreo = @"correo";
static NSString * const LPClaveSuya = @"clave";
static NSString * const LPEntraSola = @"LPNubeEntraSola"; /* solo sí o no; tras instalar la app otra vez, no */

@implementation LPNubeCuenta

+ (NSMutableDictionary *)cual:(NSString *)cual {
    return [@{ (id)kSecClass: (id)kSecClassGenericPassword, (id)kSecAttrService: LPServicio, (id)kSecAttrAccount: cual,
               (id)kSecAttrSynchronizable: @NO } mutableCopy];
}

+ (NSString *)leer:(NSString *)cual {
    NSMutableDictionary *busca = [self cual:cual];
    busca[(id)kSecReturnData] = @YES;
    busca[(id)kSecMatchLimit] = (id)kSecMatchLimitOne;
    CFTypeRef datos = NULL;
    if (SecItemCopyMatching((__bridge CFDictionaryRef)busca, &datos) != errSecSuccess) {
        return nil;
    }
    return [[NSString alloc] initWithData:CFBridgingRelease(datos) encoding:NSUTF8StringEncoding];
}

+ (BOOL)poner:(NSString *)valor en:(NSString *)cual {
    NSMutableDictionary *nuevo = [self cual:cual];
    SecItemDelete((__bridge CFDictionaryRef)nuevo);
    if (valor.length == 0) {
        return YES;
    }
    nuevo[(id)kSecValueData] = [valor dataUsingEncoding:NSUTF8StringEncoding];
    nuevo[(id)kSecAttrAccessible] = (id)kSecAttrAccessibleWhenUnlockedThisDeviceOnly;
    return SecItemAdd((__bridge CFDictionaryRef)nuevo, NULL) == errSecSuccess;
}

+ (NSString *)correo {
    return [self leer:LPCorreo];
}

+ (NSString *)clave {
    return [self leer:LPClaveSuya];
}

+ (BOOL)ponerCorreo:(NSString *)correo {
    return [self poner:correo en:LPCorreo];
}

+ (BOOL)ponerClave:(NSString *)clave {
    return [self poner:clave en:LPClaveSuya];
}

+ (void)borrar {
    [self entrarSola:NO];
    [self ponerCorreo:nil];
    [self ponerClave:nil];
}

+ (BOOL)entraSola {
    return [[NSUserDefaults standardUserDefaults] boolForKey:LPEntraSola];
}

+ (void)entrarSola:(BOOL)si {
    [[NSUserDefaults standardUserDefaults] setBool:si forKey:LPEntraSola];
}

@end
