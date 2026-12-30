#import "LPNube.h"
#import "LPNubeCaratula.h"

#import <UIKit/UIKit.h>

@implementation LPNube {
    NSString *_archivo;
    lp_wb_lista *_lista;
    NSString *_caratulas;                /* su carpeta */
    NSMutableSet<NSNumber *> *_pedidas;  /* desde que se abrió la app: la que falla se pide otra vez al abrirla de nuevo */
    LPNubeCaratula *_bajando;            /* de una en una */
    uint32_t _suya;                      /* de qué juego es esa */
    NSUInteger _vez;                     /* lo que llegue de una cortada no vale */
    BOOL _jugando;
    BOOL _escribir; /* NO si hay un archivo que no se ha podido leer, o de una versión posterior: no se toca */
}

- (instancetype)initConArchivo:(NSString *)archivo {
    self = [super init];
    _archivo = [archivo copy];
    _lista = calloc(1, sizeof *_lista);
    if (_lista == NULL) {
        return nil;
    }
    if (archivo != nil) {
        NSData *datos = [NSData dataWithContentsOfFile:archivo];
        bool masNuevo = false;
        _escribir = datos != nil || ![[NSFileManager defaultManager] fileExistsAtPath:archivo];
        if (datos != nil && !lp_wb_leer(_lista, datos.bytes, datos.length, &masNuevo)) {
            _escribir = !masNuevo;
        }
        _caratulas = [[archivo stringByDeletingLastPathComponent] stringByAppendingPathComponent:@"caratulas"];
        _pedidas = [NSMutableSet set];
        if (_escribir && _lista->n == 0) {
            [[NSFileManager defaultManager] removeItemAtPath:_caratulas error:nil]; /* los números vuelven a empezar */
        }
        __weak LPNube *yo = self;
        dispatch_async(dispatch_get_main_queue(), ^{
            [yo pedirCaratulas]; /* las que falten */
        });
    }
    return self;
}

+ (instancetype)deMuestra {
    LPNube *nube = [[LPNube alloc] initConArchivo:nil];
    nube->_pagina = @"<title>Circuito nueve</title><body style='background:#123;color:#fff;font:40px sans-serif'>Página de prueba";
    if ([[NSUserDefaults standardUserDefaults] boolForKey:@"LPDemoNube"]) {
        [nube ponerPortada:@"juegos.ejemplo.invalid"];
        [nube guardar:@"Circuito de nubes" direccion:[nube portadaCon:@"circuito-de-nubes"]];
        [nube guardar:@"Faro en el aire" direccion:[nube portadaCon:@"faro-en-el-aire"]];
        [nube pintarCaratula:nube.lista->juegos[0].numero]; /* el otro, sin ella */
    }
    return nube;
}

- (NSString *)portadaCon:(NSString *)juego {
    return [@(_lista->portada) stringByAppendingString:juego];
}

- (void)pintarCaratula:(uint32_t)numero {
    _caratulas = [NSTemporaryDirectory() stringByAppendingPathComponent:@"demo-nube"];
    UIGraphicsImageRenderer *pintor = [[UIGraphicsImageRenderer alloc] initWithSize:CGSizeMake(200, 200)];
    [self guardarCaratula:[pintor PNGDataWithActions:^(UIGraphicsImageRendererContext *contexto) {
        [[UIColor colorWithRed:0.2 green:0.4 blue:0.6 alpha:1] setFill];
        [contexto fillRect:CGRectMake(0, 0, 200, 200)];
    }] de:numero];
}

- (void)dealloc {
    free(_lista);
}

- (const lp_wb_lista *)lista {
    return _lista;
}

- (void)cambiada {
    if (_escribir) {
        NSMutableData *datos = [NSMutableData dataWithLength:LP_WB_ARCHIVO];
        datos.length = lp_wb_escribir(_lista, datos.mutableBytes, datos.length);
        if (datos.length > 0) {
            [[NSFileManager defaultManager] createDirectoryAtPath:[_archivo stringByDeletingLastPathComponent]
                                      withIntermediateDirectories:YES attributes:nil error:nil];
            [datos writeToFile:_archivo options:NSDataWritingAtomic | NSDataWritingFileProtectionComplete error:nil];
        }
    }
    if (_alCambiar != nil) {
        _alCambiar();
    }
}

#pragma mark - Las carátulas

- (NSString *)archivoDe:(uint32_t)numero {
    return [_caratulas stringByAppendingPathComponent:[NSString stringWithFormat:@"%u.img", numero]];
}

/* Un archivo vacío es que su web no da ninguna. */
- (NSString *)caratula:(uint32_t)numero {
    NSString *archivo = [self archivoDe:numero];
    NSDictionary *como = archivo != nil ? [[NSFileManager defaultManager] attributesOfItemAtPath:archivo error:nil] : nil;
    return como.fileSize > 0 ? archivo : nil;
}

- (void)guardarCaratula:(NSData *)imagen de:(uint32_t)numero {
    [[NSFileManager defaultManager] createDirectoryAtPath:_caratulas withIntermediateDirectories:YES attributes:nil error:nil];
    [imagen writeToFile:[self archivoDe:numero] options:NSDataWritingAtomic | NSDataWritingFileProtectionComplete error:nil];
}

- (void)pedirCaratulas {
    for (size_t i = 0; _escribir && !_jugando && _bajando == nil && i < _lista->n; i++) {
        const uint32_t numero = _lista->juegos[i].numero;
        if ([_pedidas containsObject:@(numero)] || [[NSFileManager defaultManager] fileExistsAtPath:[self archivoDe:numero]]) {
            continue;
        }
        [_pedidas addObject:@(numero)];
        _suya = numero;
        const NSUInteger vez = ++_vez;
        __weak LPNube *yo = self;
        _bajando = [LPNubeCaratula buscar:@(_lista->juegos[i].direccion) titulo:^(NSString *titulo) {
            [yo titulo:titulo de:numero];
        } fin:^(NSData *imagen, BOOL noHay) {
            [yo llega:imagen noHay:noHay de:numero vez:vez];
        }];
    }
}

/* Aunque se haya cortado: es el de ese número, y solo vale para uno sin nombre. */
- (void)titulo:(NSString *)titulo de:(uint32_t)numero {
    if (lp_wb_titulo(_lista, numero, titulo.UTF8String)) {
        [self cambiada];
    }
}

- (void)jugando:(BOOL)jugando {
    _jugando = jugando;
    if (jugando && _bajando != nil) {
        _vez++;
        [_bajando cortar];
        _bajando = nil;
        [_pedidas removeObject:@(_suya)]; /* no ha fallado: al volver se pide otra vez */
    }
    [self pedirCaratulas];
}

- (void)llega:(NSData *)imagen noHay:(BOOL)noHay de:(uint32_t)numero vez:(NSUInteger)vez {
    if (vez != _vez) {
        return;
    }
    _bajando = nil;
    if (lp_wb_buscar(_lista, numero) != NULL && (imagen != nil || noHay)) { /* puede haberse quitado entretanto */
        [self guardarCaratula:imagen ?: [NSData data] de:numero];
        if (imagen != nil && _alCambiar != nil) {
            _alCambiar();
        }
    }
    [self pedirCaratulas];
}

#pragma mark - La lista

- (lp_wb_fin)ponerPortada:(NSString *)escrita {
    char portada[LP_WB_DIR] = "";
    const lp_wb_fin como = lp_wb_escrita(escrita.UTF8String, portada);
    if (como == LP_WB_BIEN) {
        memcpy(_lista->portada, portada, sizeof portada);
        [self cambiada];
    }
    return como;
}

- (BOOL)guardar:(NSString *)nombre direccion:(NSString *)direccion {
    char limpia[LP_WB_DIR];
    if (lp_wb_guardable(direccion.UTF8String, limpia) != LP_WB_BIEN || lp_wb_anadir(_lista, nombre.UTF8String, limpia) == 0) {
        return NO;
    }
    [self cambiada];
    [self pedirCaratulas];
    return YES;
}

- (uint32_t)anadir:(NSString *)nombre direccion:(NSString *)direccion caratula:(NSData *)imagen {
    char limpia[LP_WB_DIR];
    if (lp_wb_guardable(direccion.UTF8String, limpia) != LP_WB_BIEN) {
        return 0;
    }
    const uint32_t numero = lp_wb_anadir(_lista, nombre.UTF8String, limpia);
    if (numero == 0) {
        return 0;
    }
    lp_wb_ocultar(_lista, numero, false);
    if (imagen != nil && _escribir && [self caratula:numero] == nil) {
        [self guardarCaratula:imagen de:numero];
    }
    [self cambiada];
    [self pedirCaratulas]; /* sin ella, la de su página */
    return numero;
}

+ (NSString *)copiado {
    UIPasteboard *copiado = [UIPasteboard generalPasteboard];
    if (!copiado.hasStrings && !copiado.hasURLs) { /* esto no pregunta */
        return nil;
    }
    return copiado.string ?: copiado.URL.absoluteString; /* compartir una página puede dejar solo su dirección */
}

- (lp_wb_pegado)pegar:(uint32_t *)numero {
    char limpia[LP_WB_DIR], nombre[LP_WB_NOMBRE];
    lp_wb_pegado que = lp_wb_pegar([LPNube copiado].UTF8String, limpia);
    que = lp_wb_ante(_lista->portada, que, limpia);
    _otra = que == LP_WB_P_CAMBIA ? @(limpia) : nil; /* la pone, o no, quien pregunta */
    if (que == LP_WB_P_OTRA) {
        [self ponerPortada:@(limpia)];
    }
    if (que != LP_WB_P_JUEGO) {
        return que;
    }
    lp_wb_nombre(_lista, NULL, NULL, limpia, nombre);
    *numero = lp_wb_anadir(_lista, nombre, limpia); /* si ya estaba, el suyo */
    if (*numero == 0) {
        return LP_WB_P_LLENO;
    }
    [self cambiada];
    [self pedirCaratulas];
    return que;
}

- (void)quitar:(uint32_t)numero {
    if (lp_wb_quitar(_lista, numero)) {
        if (_escribir) {
            [[NSFileManager defaultManager] removeItemAtPath:[self archivoDe:numero] error:nil];
        }
        [self cambiada];
    }
}

- (void)jugado:(uint32_t)numero {
    if (lp_wb_jugado(_lista, numero, (int64_t)[[NSDate date] timeIntervalSince1970])) {
        [self cambiada];
    }
}

- (void)ocultar:(BOOL)oculto numero:(uint32_t)numero {
    if (lp_wb_ocultar(_lista, numero, oculto)) {
        [self cambiada];
    }
}

@end
