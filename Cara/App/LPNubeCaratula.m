#import "LPNubeCaratula.h"
#import "lp_caratula.h"
#import "lp_web.h"

#import <ImageIO/ImageIO.h>

static const NSTimeInterval LPSinContestar = 15; /* [APROX] los dos */
static const NSTimeInterval LPEntera = 60;

@interface LPNubeCaratula () <NSURLSessionDataDelegate>
@end

/* Todo, en la cola de la sesión, que va de una en una. La sesión la mantiene viva hasta que se acaba. */
@implementation LPNubeCaratula {
    NSURLSession *_sesion;
    NSMutableData *_datos;
    NSUInteger _tope;
    BOOL _cortar; /* al llegar al tope vale lo que haya: lo que se busca va al principio */
    BOOL _pasada; /* se ha llegado, y la ha parado esto */
    BOOL _cortada; /* desde fuera: a una sesión cerrada no se le puede pedir nada más */
    void (^_llega)(NSData *datos, NSInteger estado);
    void (^_titulo)(NSString *titulo);
    void (^_fin)(NSData *imagen, BOOL noHay);
}

+ (instancetype)buscar:(NSString *)direccion titulo:(void (^)(NSString *))titulo fin:(void (^)(NSData *, BOOL))fin {
    LPNubeCaratula *una = [[LPNubeCaratula alloc] initConFin:fin];
    una->_titulo = [titulo copy];
    [una empezar:direccion];
    return una;
}

- (void)cortar {
    [_sesion.delegateQueue addOperationWithBlock:^{
        self->_cortada = YES;
        [self->_sesion invalidateAndCancel];
    }];
}

- (instancetype)initConFin:(void (^)(NSData *, BOOL))fin {
    self = [super init];
    _fin = [fin copy];
    NSURLSessionConfiguration *como = [NSURLSessionConfiguration ephemeralSessionConfiguration];
    como.HTTPCookieStorage = nil;
    como.HTTPShouldSetCookies = NO;
    como.HTTPCookieAcceptPolicy = NSHTTPCookieAcceptPolicyNever;
    como.URLCredentialStorage = nil;
    como.URLCache = nil;
    como.timeoutIntervalForRequest = LPSinContestar;
    como.timeoutIntervalForResource = LPEntera;
    _sesion = [NSURLSession sessionWithConfiguration:como delegate:self delegateQueue:nil];
    return self;
}

- (void)acabar:(NSData *)imagen noHay:(BOOL)noHay {
    [_sesion finishTasksAndInvalidate];
    void (^fin)(NSData *, BOOL) = _fin;
    dispatch_async(dispatch_get_main_queue(), ^{
        fin(imagen, noHay);
    });
}

#pragma mark - Los pasos

/* La página de lanzar un juego no trae su carátula; la suya, sí. */
- (void)empezar:(NSString *)direccion {
    char ficha[LP_WB_DIR], inicio[LP_WB_DIR];
    lp_wb_de_ficha(direccion.UTF8String, ficha);
    lp_wb_inicio(ficha, inicio);
    NSString *primera = @(inicio);
    [self pedirPagina:@(ficha) despues:^(NSData *pagina) {
        char escrito[LP_CU_TITULO];
        NSString *titulo = lp_cu_titulo(pagina.bytes, pagina.length, escrito) ? @(escrito) : nil;
        void (^dicho)(NSString *) = self->_titulo;
        if (titulo != nil && dicho != nil) {
            dispatch_async(dispatch_get_main_queue(), ^{
                dicho(titulo);
            });
        }
        char imagen[LP_CU_DIR];
        switch (lp_cu_buscar(pagina.bytes, pagina.length, imagen)) {
            case LP_CU_NO:
                [self acabar:nil noHay:YES];
                break;
            case LP_CU_CUADRADA:
                [self pedirImagen:@(imagen)];
                break;
            case LP_CU_PREVIA:
                [self pedirImagen:@(imagen) siNoEsLaDe:primera];
                break;
        }
    }];
}

/* Muchas webs dan la misma imagen, la suya, en todas sus páginas: esa no es de ningún juego. */
- (void)pedirImagen:(NSString *)imagen siNoEsLaDe:(NSString *)inicio {
    [self pedirPagina:inicio despues:^(NSData *pagina) {
        char suya[LP_CU_DIR];
        if (lp_cu_previa(pagina.bytes, pagina.length, suya) && [imagen isEqualToString:@(suya)]) {
            [self acabar:nil noHay:YES];
        } else {
            [self pedirImagen:imagen];
        }
    }];
}

- (void)pedirPagina:(NSString *)direccion despues:(void (^)(NSData *pagina))despues {
    [self pedir:direccion tope:LP_CU_PAGINA cortar:YES llega:^(NSData *datos, NSInteger estado) {
        if (datos != nil && estado == 200) {
            despues(datos);
        } else {
            [self acabar:nil noHay:estado == 404 || estado == 410];
        }
    }];
}

- (void)pedirImagen:(NSString *)direccion {
    [self pedir:direccion tope:LP_CU_IMAGEN cortar:NO llega:^(NSData *datos, NSInteger estado) {
        const BOOL vale = datos != nil && estado == 200 && [LPNubeCaratula vale:datos];
        [self acabar:vale ? datos : nil noHay:datos != nil && estado == 200];
    }];
}

+ (BOOL)vale:(NSData *)datos {
    CGImageSourceRef fuente = CGImageSourceCreateWithData((__bridge CFDataRef)datos, NULL);
    if (fuente == NULL) {
        return NO;
    }
    NSDictionary *medidas = CFBridgingRelease(CGImageSourceCopyPropertiesAtIndex(fuente, 0, NULL));
    CFRelease(fuente);
    return lp_cu_vale([medidas[(id)kCGImagePropertyPixelWidth] doubleValue],
                      [medidas[(id)kCGImagePropertyPixelHeight] doubleValue]);
}

#pragma mark - La red

- (void)pedir:(NSString *)direccion tope:(NSUInteger)tope cortar:(BOOL)cortar llega:(void (^)(NSData *, NSInteger))llega {
    if (_cortada) {
        [self acabar:nil noHay:NO];
        return;
    }
    NSURL *url = lp_wb_se_pide(direccion.UTF8String) ? [NSURL URLWithString:direccion] : nil;
    if (url == nil) {
        [self acabar:nil noHay:YES];
        return;
    }
    _datos = [NSMutableData data];
    _tope = tope;
    _cortar = cortar;
    _pasada = NO;
    _llega = [llega copy];
    [[_sesion dataTaskWithURL:url] resume];
}

/* Tampoco saltando se va a una sin cifrar. */
- (void)URLSession:(NSURLSession *)sesion task:(NSURLSessionTask *)tarea willPerformHTTPRedirection:(NSHTTPURLResponse *)salto
        newRequest:(NSURLRequest *)otra completionHandler:(void (^)(NSURLRequest *))seguir {
    seguir(lp_wb_se_pide(otra.URL.absoluteString.UTF8String) ? otra : nil);
}

- (void)URLSession:(NSURLSession *)sesion dataTask:(NSURLSessionDataTask *)tarea didReceiveData:(NSData *)datos {
    if (_pasada) {
        return;
    }
    _pasada = datos.length > _tope - _datos.length;
    if (!_pasada) {
        [_datos appendData:datos];
        return;
    }
    if (_cortar) {
        [_datos appendData:[datos subdataWithRange:NSMakeRange(0, _tope - _datos.length)]];
    } else {
        _datos = [NSMutableData data]; /* a medias, una imagen no vale */
    }
    [tarea cancel];
}

- (void)URLSession:(NSURLSession *)sesion task:(NSURLSessionTask *)tarea didCompleteWithError:(NSError *)error {
    void (^llega)(NSData *, NSInteger) = _llega;
    _llega = nil;
    const NSInteger estado = [tarea.response isKindOfClass:[NSHTTPURLResponse class]]
        ? ((NSHTTPURLResponse *)tarea.response).statusCode : 0;
    llega(error == nil || _pasada ? _datos : nil, estado);
}

@end
