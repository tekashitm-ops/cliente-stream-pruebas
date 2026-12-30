#import "LPWebEntrar.h"
#import "LPNubeCuenta.h"
#import "LPWebJugar.h"
#import "lp_entrar.h"
#import "lp_web.h"

/* Lo que se hace en la página. Con «valor» escribe en la casilla que diga «campo» y pulsa su botón, y dice si ha podido; sin él, solo mira: qué
 * enseña (los números de lp_en_ve) y si en esta misma página ya se ha escrito eso. Todo el texto está aquí, y lo que se
 * escribe llega aparte: nunca se junta con el código. */
static NSString * const LPEnLaPagina =
    @"const CORREO = 1, CLAVE = 2, CODIGO = 3, FUERA = 4;"
    @"if (location.protocol !== 'https:' || location.port !== '' || window.top !== window || !sitios.includes(location.hostname)) {"
    @"    return valor === null ? [FUERA, false] : false;"
    @"}"
    @"const seVe = (e) => {"
    @"    const c = e.getBoundingClientRect(), como = getComputedStyle(e);"
    @"    return !e.disabled && !e.readOnly && c.width > 1 && c.height > 1 && c.right > 0 && c.bottom > 0 && c.left < innerWidth"
    @"        && como.visibility !== 'hidden' && como.opacity !== '0' && !e.closest('[aria-hidden=\"true\"]');"
    @"};"
    @"const hay = (que) => [...document.querySelectorAll(que)].filter(seVe);"
    @"const claves = hay('input[type=password]'), correos = hay(suyo ? 'input[type=email], ' + suyo : 'input[type=email]');"
    @"const codigos = hay('input[autocomplete=one-time-code], input[name=otc], input[type=tel]');"
    @"const ve = codigos.length ? CODIGO : claves.length === 1 ? CLAVE : claves.length ? CODIGO : correos.length === 1 ? CORREO : 0;"
    @"if (valor === null) { return [ve, globalThis.lpEscrito === ve]; }"
    @"if (ve !== campo || (ve !== CORREO && ve !== CLAVE)) { return false; }"
    @"const casilla = ve === CLAVE ? claves[0] : correos[0], suya = casilla.form;"
    @"const botones = [...(suya || document).querySelectorAll('input[type=submit], button[type=submit]')].filter(seVe);"
    @"if (botones.length !== 1 && !suya) { return false; }"
    @"globalThis.lpEscrito = ve;"
    @"casilla.focus();"
    @"casilla.value = valor;"
    @"casilla.dispatchEvent(new Event('input', { bubbles: true }));"
    @"casilla.dispatchEvent(new Event('change', { bubbles: true }));"
    @"if (botones.length === 1) { botones[0].click(); } else { suya.requestSubmit(); }"
    @"return true;";

@implementation LPWebEntrar {
    lp_en_estado _estado;
    BOOL _mirando; /* de una en una */
    BOOL _mandada; /* la contraseña, y aún no se sabe si vale */
}

- (instancetype)init {
    self = [super init];
    NSArray *suyos = LPDeLaWeb()[@"sitios_cuenta"];
    const char *sitios[LP_EN_SITIOS];
    size_t n = 0;
    for (id uno in [suyos isKindOfClass:[NSArray class]] ? suyos : @[]) {
        if (n < LP_EN_SITIOS && [uno isKindOfClass:[NSString class]]) {
            sitios[n++] = [uno UTF8String];
        }
    }
    lp_en_poner_sitios(sitios, n);
    return self;
}

- (void)mirar:(WKWebView *)web {
    const char *donde = web.URL.absoluteString.UTF8String;
    if (!lp_en_sitio(donde)) {
        _entrando = NO;
        char nada[LP_WB_DIR];
        if (_mandada && !_estado.falla && !web.loading && lp_wb_guardable(donde, nada) == LP_WB_BIEN) {
            _mandada = NO; /* ha salido de la cuenta a la web del juego: ha valido */
            [LPNubeCuenta entrarSola:YES];
        }
        return;
    }
    if (_mirando || _estado.dejado || !(_mandada || [LPNubeCuenta entraSola])) {
        return;
    }
    _entrando = YES;
    __weak LPWebEntrar *yo = self;
    [self en:web campo:0 valor:nil fin:^(id visto) {
        [yo visto:visto en:web];
    }];
}

- (void)visto:(NSArray *)visto en:(WKWebView *)web {
    if (![visto isKindOfClass:[NSArray class]] || visto.count != 2) {
        visto = @[@(LP_EN_NADA), @NO]; /* no contesta: cargando, o cambiando de página */
    }
    const lp_en_que que = lp_en_toca(&_estado, (lp_en_ve)[visto[0] intValue], [visto[1] boolValue],
                                     [NSProcessInfo processInfo].systemUptime);
    if (que == LP_EN_DEJAR) {
        [self dejar];
    } else if (que != LP_EN_ESPERAR) {
        const BOOL clave = que == LP_EN_PONER_CLAVE;
        NSString *valor = clave ? [LPNubeCuenta clave] : [LPNubeCuenta correo];
        if (valor == nil) {
            [self dejar];
            return;
        }
        if (clave) {
            _mandada = YES;
            [LPNubeCuenta entrarSola:NO]; /* hasta saber que vale: así, ni cerrando la app se prueba dos veces una mala */
        }
        __weak LPWebEntrar *yo = self;
        [self en:web campo:clave ? LP_EN_CLAVE : LP_EN_CORREO valor:valor fin:^(id puesto) {
            if ([puesto isEqual:@NO]) {
                [yo dejar];
            }
        }];
    }
}

- (void)dejar {
    _estado.dejado = YES;
    _entrando = NO;
    void (^alDejar)(void) = _alDejar;
    _alDejar = nil;
    if (alDejar != nil) {
        alDejar();
    }
}

- (void)en:(WKWebView *)web campo:(int)campo valor:(NSString *)valor fin:(void (^)(id contesta))fin {
    NSMutableArray<NSString *> *sitios = [NSMutableArray array];
    for (size_t i = 0; i < lp_en_cuantos(); i++) {
        [sitios addObject:@(lp_en_cual(i))];
    }
    _mirando = YES;
    /* En su propio mundo: la página no ve ni esto ni lo que se le pasa. Sin marco, es el principal. */
    [web callAsyncJavaScript:LPEnLaPagina
                   arguments:@{ @"sitios": sitios, @"suyo": LPDeLaWeb()[@"campo_correo"] ?: @"", @"campo": @(campo), @"valor": valor ?: (id)[NSNull null] }
                     inFrame:nil inContentWorld:[WKContentWorld defaultClientWorld]
           completionHandler:^(id contesta, NSError *error) {
        self->_mirando = NO;
        fin(contesta);
    }];
}

@end
