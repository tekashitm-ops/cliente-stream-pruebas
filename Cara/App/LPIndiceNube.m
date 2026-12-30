#import "LPIndiceNube.h"
#import "LPWebJugar.h"
#import "lp_indice.h"

#import <ImageIO/ImageIO.h>

static const NSTimeInterval LPSinContestar = 20; /* [APROX] los dos */
static const NSTimeInterval LPEntera = 90;
static const NSTimeInterval LPUnDia = 24 * 60 * 60;
static const NSUInteger LPDeUnaVez = 1000;       /* juegos por petición */
static const NSUInteger LPTope = 8 * 1024 * 1024; /* una respuesta más grande no es lo que se pide */
static const unsigned LPLadoCaratula = 444;      /* píxeles: la casilla del iPhone más grande, a 3x */
static const unsigned LPAnchoArte = 1920;

/* El texto de un JSON, o nil si es otra cosa. */
static NSString *LPTextoDe(id valor) {
    return [valor isKindOfClass:[NSString class]] ? valor : nil;
}

static NSDictionary *LPDiccionario(id valor) {
    return [valor isKindOfClass:[NSDictionary class]] ? valor : nil;
}

static NSString *LPImagenDe(NSDictionary *producto, NSString *cual) {
    return LPTextoDe(LPDiccionario(producto[cual])[@"URL"]);
}

/* La respuesta de una lista: los códigos, sin la cabecera. */
static NSArray<NSString *> *LPCodigos(NSData *datos) {
    id leido = datos != nil ? [NSJSONSerialization JSONObjectWithData:datos options:0 error:nil] : nil;
    if (![leido isKindOfClass:[NSArray class]]) {
        return nil;
    }
    NSMutableArray<NSString *> *codigos = [NSMutableArray array];
    for (id uno in (NSArray *)leido) {
        NSString *codigo = LPTextoDe(LPDiccionario(uno)[@"id"]);
        if (codigo != nil) {
            [codigos addObject:codigo];
        }
    }
    return codigos.count > 0 ? codigos : nil;
}

@implementation LPIndiceNube {
    NSDictionary *_donde;
    lp_in_indice _indice;
    NSURLSession *_sesion;
    NSString *_cache;
    NSDate *_de;                       /* de cuándo es la que hay puesta */
    BOOL _bajando, _leyendo;
    NSUInteger _vez;                   /* lo que llegue de una cortada no vale */
    NSMutableDictionary<NSNumber *, UIImage *> *_imagenes;
    lp_in_usadas _usadas;              /* cuáles de ellas, por orden de uso: no más de LP_IN_CARATULAS */
    NSMutableSet<NSString *> *_pedidas; /* códigos */
    NSCache<NSString *, NSData *> *_bajadas; /* por código, para no pedirlas dos veces */
    NSString *_arte;                   /* de qué ficha es la imagen de fondo */
    UIImage *_suArte;
}

- (instancetype)init {
    self = [super init];
    NSString *ruta = [[NSBundle mainBundle] pathForResource:@"catalogo" ofType:@"json"];
    NSData *datos = ruta != nil ? [NSData dataWithContentsOfFile:ruta] : nil;
    _donde = LPDiccionario(datos != nil ? [NSJSONSerialization JSONObjectWithData:datos options:0 error:nil] : nil);
    for (NSString *clave in @[@"lista_nube", @"lista_suscripcion", @"productos", @"ficha", @"jugar"]) {
        if (LPTextoDe(_donde[clave]) == nil) {
            return nil;
        }
    }
    _cache = [[NSSearchPathForDirectoriesInDomains(NSCachesDirectory, NSUserDomainMask, YES).firstObject
        stringByAppendingPathComponent:@"catalogo"] stringByAppendingPathComponent:@"lista.lpin"];
    _imagenes = [NSMutableDictionary dictionary];
    _pedidas = [NSMutableSet set];
    _bajadas = [[NSCache alloc] init];
    _bajadas.totalCostLimit = 8 * 1024 * 1024;
    _estado = LP_JE_IN_BAJANDO;
    return self;
}

- (void)dealloc {
    lp_in_vaciar(&_indice);
    [_sesion invalidateAndCancel];
}

- (const lp_in_indice *)indice {
    return &_indice;
}

- (void)avisar {
    if (_alCambiar != nil) {
        _alCambiar();
    }
}

#pragma mark - La red

- (NSURLSession *)sesion {
    if (_sesion == nil) {
        NSURLSessionConfiguration *como = [NSURLSessionConfiguration ephemeralSessionConfiguration];
        como.HTTPCookieStorage = nil;
        como.HTTPShouldSetCookies = NO;
        como.HTTPCookieAcceptPolicy = NSHTTPCookieAcceptPolicyNever;
        como.URLCredentialStorage = nil;
        como.URLCache = nil;
        como.timeoutIntervalForRequest = LPSinContestar;
        como.timeoutIntervalForResource = LPEntera;
        como.HTTPAdditionalHeaders = @{ @"User-Agent": @"catalogo" }; /* sin el nombre de la app, que iOS pondría solo */
        _sesion = [NSURLSession sessionWithConfiguration:como];
    }
    return _sesion;
}

/* «fin», en el hilo principal: los datos, o nil. Con «cuerpo», se manda como JSON con las cabeceras del archivo. */
- (void)pedirDireccion:(NSString *)direccion cuerpo:(NSDictionary *)cuerpo fin:(void (^)(NSData *datos))fin {
    NSURL *url = lp_wb_se_pide(direccion.UTF8String) ? [NSURL URLWithString:direccion] : nil;
    if (url == nil) {
        dispatch_async(dispatch_get_main_queue(), ^{
            fin(nil);
        });
        return;
    }
    NSMutableURLRequest *pide = [NSMutableURLRequest requestWithURL:url];
    if (cuerpo != nil) {
        pide.HTTPMethod = @"POST";
        pide.HTTPBody = [NSJSONSerialization dataWithJSONObject:cuerpo options:0 error:nil];
        [pide setValue:@"application/json" forHTTPHeaderField:@"Content-Type"];
        [LPDiccionario(_donde[@"cabeceras"]) enumerateKeysAndObjectsUsingBlock:^(id clave, id valor, BOOL *parar) {
            if (LPTextoDe(clave) != nil && LPTextoDe(valor) != nil) {
                [pide setValue:valor forHTTPHeaderField:clave];
            }
        }];
    }
    const NSUInteger vez = _vez;
    __weak LPIndiceNube *yo = self;
    [[[self sesion] dataTaskWithRequest:pide completionHandler:^(NSData *datos, NSURLResponse *respuesta, NSError *error) {
        const BOOL vale = error == nil && datos.length <= LPTope && [respuesta isKindOfClass:[NSHTTPURLResponse class]] &&
                          ((NSHTTPURLResponse *)respuesta).statusCode == 200;
        dispatch_async(dispatch_get_main_queue(), ^{
            LPIndiceNube *mio = yo;
            if (mio != nil && mio->_vez == vez) {
                fin(vale ? datos : nil);
            }
        });
    }] resume];
}

- (void)cortar {
    _vez++;
    [_sesion invalidateAndCancel];
    _sesion = nil;
    _bajando = NO;
    [self soltarCaratulas];
}

#pragma mark - La lista

- (void)poner {
    if (_de == nil && !_leyendo) {
        _leyendo = YES;
        NSString *cache = _cache;
        __weak LPIndiceNube *yo = self;
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
            NSData *datos = [NSData dataWithContentsOfFile:cache];
            NSDate *de = [[NSFileManager defaultManager] attributesOfItemAtPath:cache error:nil].fileModificationDate;
            __block lp_in_indice leida = { 0 };
            if (!lp_in_leer(&leida, datos.bytes, datos.length)) {
                de = nil;
            }
            dispatch_async(dispatch_get_main_queue(), ^{
                LPIndiceNube *mio = yo;
                if (mio == nil) {
                    lp_in_vaciar(&leida);
                    return;
                }
                mio->_leyendo = NO;
                if (leida.n > 0) {
                    [mio cambiar:leida de:de ?: [NSDate distantPast]];
                }
                [mio renovar];
            });
        });
        return;
    }
    if (!_leyendo) {
        [self renovar];
    }
}

/* La nueva sustituye a la de antes, que sale de memoria. */
- (void)cambiar:(lp_in_indice)nueva de:(NSDate *)de {
    lp_in_vaciar(&_indice);
    _indice = nueva;
    _de = de;
    _estado = LP_JE_IN_LISTO;
    [_imagenes removeAllObjects]; /* los números son posiciones */
    _usadas = (lp_in_usadas){ 0 };
    [_pedidas removeAllObjects];
    [self avisar];
}

- (void)renovar {
    if (_bajando || (_de != nil && _indice.n > 0 && -_de.timeIntervalSinceNow < LPUnDia)) {
        return;
    }
    _bajando = YES;
    if (_indice.n == 0) {
        _estado = LP_JE_IN_BAJANDO;
        [self avisar];
    }
    __weak LPIndiceNube *yo = self;
    [self pedirDireccion:_donde[@"lista_nube"] cuerpo:nil fin:^(NSData *datos) {
        LPIndiceNube *mio = yo;
        NSArray<NSString *> *nube = LPCodigos(datos);
        if (nube == nil) {
            [mio noHaLlegado];
            return;
        }
        [mio pedirDireccion:mio->_donde[@"lista_suscripcion"] cuerpo:nil fin:^(NSData *otros) {
            NSArray<NSString *> *suscripcion = LPCodigos(otros);
            if (suscripcion == nil) {
                [yo noHaLlegado];
                return;
            }
            [yo lote:0 de:nube con:[NSSet setWithArray:suscripcion] llevando:[NSMutableDictionary dictionary]];
        }];
    }];
}

- (void)noHaLlegado {
    _bajando = NO;
    if (_indice.n == 0) {
        _estado = LP_JE_IN_FALLO;
    }
    [self avisar];
}

- (void)lote:(NSUInteger)desde
          de:(NSArray<NSString *> *)codigos
         con:(NSSet<NSString *> *)suscripcion
    llevando:(NSMutableDictionary *)productos {
    if (desde >= codigos.count) {
        [self montar:productos con:suscripcion];
        return;
    }
    NSArray *estos = [codigos subarrayWithRange:NSMakeRange(desde, MIN(LPDeUnaVez, codigos.count - desde))];
    __weak LPIndiceNube *yo = self;
    [self pedirDireccion:_donde[@"productos"] cuerpo:@{ @"Products": estos } fin:^(NSData *datos) {
        id leido = datos != nil ? [NSJSONSerialization JSONObjectWithData:datos options:0 error:nil] : nil;
        NSDictionary *suyos = LPDiccionario(LPDiccionario(leido)[@"Products"]);
        if (suyos == nil) {
            [yo noHaLlegado];
            return;
        }
        [productos addEntriesFromDictionary:suyos];
        [yo lote:desde + estos.count de:codigos con:suscripcion llevando:productos];
    }];
}

- (void)montar:(NSDictionary *)productos con:(NSSet<NSString *> *)suscripcion {
    NSString *cache = _cache;
    NSString *campo = LPTextoDe(LPDeLaWeb()[@"campo_juego"]) ?: @"";
    const NSUInteger vez = _vez;
    __weak LPIndiceNube *yo = self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_UTILITY, 0), ^{
        __block lp_in_indice nueva = { 0 };
        [productos enumerateKeysAndObjectsUsingBlock:^(id codigo, id valor, BOOL *parar) {
            NSDictionary *uno = LPDiccionario(valor);
            lp_in_anadir(&nueva, LPTextoDe(codigo).UTF8String, LPTextoDe(uno[campo]).UTF8String,
                         LPTextoDe(uno[@"ProductTitle"]).UTF8String, LPImagenDe(uno, @"Image_Tile").UTF8String,
                         [suscripcion containsObject:codigo]);
        }];
        lp_in_ordenar(&nueva);
        if (nueva.n > 0) {
            NSMutableData *datos = [NSMutableData dataWithLength:lp_in_escribir(&nueva, NULL, 0)];
            lp_in_escribir(&nueva, datos.mutableBytes, datos.length);
            [[NSFileManager defaultManager] createDirectoryAtPath:[cache stringByDeletingLastPathComponent]
                                      withIntermediateDirectories:YES attributes:nil error:nil];
            [datos writeToFile:cache options:NSDataWritingAtomic error:nil];
        }
        dispatch_async(dispatch_get_main_queue(), ^{
            LPIndiceNube *mio = yo;
            if (mio == nil || mio->_vez != vez) {
                lp_in_vaciar(&nueva);
                return;
            }
            mio->_bajando = NO;
            if (nueva.n == 0) {
                [mio noHaLlegado];
            } else {
                [mio cambiar:nueva de:[NSDate date]];
            }
        });
    });
}

#pragma mark - Las imágenes

- (UIImage *)imagen:(uint32_t)numero {
    if (numero == LP_JE_ARTE) {
        return _suArte;
    }
    UIImage *imagen = _imagenes[@(numero)];
    if (imagen != nil) {
        lp_in_usar(&_usadas, numero);
    }
    return imagen;
}

/* La que hace más que no se ha pintado sale: si se vuelve a ver, se pide otra vez. */
- (void)guardar:(UIImage *)imagen numero:(uint32_t)numero {
    const uint32_t fuera = lp_in_usar(&_usadas, numero);
    if (fuera != 0) {
        [_imagenes removeObjectForKey:@(fuera)];
        if (fuera - LP_IN_NUMERO < _indice.n) {
            _indice.juegos[fuera - LP_IN_NUMERO].caratula = LP_CT_CARGANDO;
        }
    }
    _imagenes[@(numero)] = imagen;
}

/* Decodificada ya al tamaño que se va a ver. */
+ (UIImage *)imagenDe:(NSData *)datos lado:(unsigned)lado {
    CGImageSourceRef fuente = datos != nil ? CGImageSourceCreateWithData((__bridge CFDataRef)datos, NULL) : NULL;
    if (fuente == NULL) {
        return nil;
    }
    NSDictionary *opciones = @{ (id)kCGImageSourceCreateThumbnailFromImageAlways: @YES,
                                (id)kCGImageSourceShouldCacheImmediately: @YES,
                                (id)kCGImageSourceThumbnailMaxPixelSize: @(lado) };
    CGImageRef hecha = CGImageSourceCreateThumbnailAtIndex(fuente, 0, (__bridge CFDictionaryRef)opciones);
    CFRelease(fuente);
    if (hecha == NULL) {
        return nil;
    }
    UIImage *imagen = [UIImage imageWithCGImage:hecha];
    CGImageRelease(hecha);
    return imagen;
}

- (void)pedir:(uint32_t)numero {
    if (numero < LP_IN_NUMERO || numero - LP_IN_NUMERO >= _indice.n) {
        return;
    }
    const lp_in_juego *juego = &_indice.juegos[numero - LP_IN_NUMERO];
    NSString *codigo = @(juego->id);
    if (juego->caratula == LP_CT_SIN || _imagenes[@(numero)] != nil || [_pedidas containsObject:codigo]) {
        return;
    }
    [_pedidas addObject:codigo];
    char direccion[LP_WB_DIR];
    const BOOL hay = lp_in_url(juego->imagen, LPLadoCaratula, LPLadoCaratula, direccion);
    __weak LPIndiceNube *yo = self;
    void (^llega)(NSData *) = ^(NSData *datos) {
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
            UIImage *imagen = [LPIndiceNube imagenDe:datos lado:LPLadoCaratula];
            dispatch_async(dispatch_get_main_queue(), ^{
                [yo llega:imagen datos:datos codigo:codigo];
            });
        });
    };
    NSData *antes = [_bajadas objectForKey:codigo];
    if (antes != nil || !hay) {
        llega(antes);
    } else {
        [self pedirDireccion:@(direccion) cuerpo:nil fin:llega];
    }
}

/* Se busca por su código: la lista ha podido cambiar entretanto. */
- (void)llega:(UIImage *)imagen datos:(NSData *)datos codigo:(NSString *)codigo {
    if (![_pedidas containsObject:codigo]) {
        return; /* se han soltado */
    }
    [_pedidas removeObject:codigo];
    const size_t p = lp_in_posicion(&_indice, codigo.UTF8String);
    if (p == (size_t)-1) {
        return;
    }
    if (imagen != nil) {
        [_bajadas setObject:datos forKey:codigo cost:datos.length];
        [self guardar:imagen numero:LP_IN_NUMERO + (uint32_t)p];
    }
    _indice.juegos[p].caratula = imagen != nil ? LP_CT_PUESTA : LP_CT_SIN;
    [self avisar];
}

- (NSData *)caratula:(NSString *)codigo {
    return [_bajadas objectForKey:codigo];
}

/* La imagen de fondo de la ficha se queda: a la vuelta del juego la ficha sigue ahí. */
- (void)soltarCaratulas {
    [_imagenes removeAllObjects];
    _usadas = (lp_in_usadas){ 0 };
    [_pedidas removeAllObjects];
    for (size_t i = 0; i < _indice.n; i++) {
        _indice.juegos[i].caratula = LP_CT_CARGANDO;
    }
}

- (void)soltarImagenes {
    [self soltarCaratulas];
    _arte = nil;
    _suArte = nil;
}

#pragma mark - La ficha

- (void)ficha:(NSString *)codigo fin:(void (^)(NSString *, NSArray<NSString *> *, int))fin {
    _arte = [codigo copy];
    _suArte = nil;
    __weak LPIndiceNube *yo = self;
    [self pedirDireccion:_donde[@"ficha"] cuerpo:@{ @"Products": @[codigo] } fin:^(NSData *datos) {
        id leido = datos != nil ? [NSJSONSerialization JSONObjectWithData:datos options:0 error:nil] : nil;
        NSDictionary *uno = LPDiccionario(LPDiccionario(LPDiccionario(leido)[@"Products"])[codigo]);
        NSMutableArray<NSString *> *generos = [NSMutableArray array];
        id suyos = uno[@"LocalizedCategories"];
        for (id genero in [suyos isKindOfClass:[NSArray class]] ? suyos : @[]) {
            if (LPTextoDe(genero) != nil) {
                [generos addObject:genero];
            }
        }
        id edad = LPDiccionario(uno[@"ContentRating"])[@"Age"];
        fin(LPTextoDe(uno[@"PublisherName"]), generos, [edad isKindOfClass:[NSNumber class]] ? [edad intValue] : 0);
        [yo pedirArte:LPImagenDe(uno, @"Image_TitledHero") ?: LPImagenDe(uno, @"Image_Hero") de:codigo];
    }];
}

- (void)pedirArte:(NSString *)imagen de:(NSString *)codigo {
    char direccion[LP_WB_DIR];
    if (![codigo isEqualToString:_arte] || !lp_in_url(imagen.UTF8String, LPAnchoArte, 0, direccion)) {
        return;
    }
    __weak LPIndiceNube *yo = self;
    [self pedirDireccion:@(direccion) cuerpo:nil fin:^(NSData *datos) {
        dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
            UIImage *arte = [LPIndiceNube imagenDe:datos lado:LPAnchoArte];
            dispatch_async(dispatch_get_main_queue(), ^{
                [yo llegaArte:arte de:codigo];
            });
        });
    }];
}

- (void)llegaArte:(UIImage *)arte de:(NSString *)codigo {
    if (arte != nil && [codigo isEqualToString:_arte]) {
        _suArte = arte;
        [self avisar];
    }
}

- (NSString *)direccion:(NSString *)nombre codigo:(NSString *)codigo {
    char fin[LP_WB_DIR];
    return lp_in_direccion([_donde[@"jugar"] UTF8String], nombre.UTF8String, codigo.UTF8String, fin) ? @(fin) : nil;
}

@end
