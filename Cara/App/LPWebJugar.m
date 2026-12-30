#import "LPWebJugar.h"

NSDictionary *LPDeLaWeb(void) {
    NSString *ruta = [[NSBundle mainBundle] pathForResource:@"catalogo" ofType:@"json"];
    NSData *datos = ruta != nil ? [NSData dataWithContentsOfFile:ruta] : nil;
    id todo = datos != nil ? [NSJSONSerialization JSONObjectWithData:datos options:0 error:nil] : nil;
    id web = [todo isKindOfClass:[NSDictionary class]] ? todo[@"web"] : nil;
    return [web isKindOfClass:[NSDictionary class]] ? web : @{};
}

/* Solo lo que dice que es en la nube: «Jugar» a secas puede ser en la consola. Qué textos valen llega en «boton» (LPDeLaWeb).
 * [APROX] en inglés, el de la captura del usuario; en español, los que usa esa web en otras partes. Con otro no se pulsa y se ve
 * la página. */
static NSString * const LPEnLaFicha =
    @"if (!boton || location.protocol !== 'https:' || location.port !== '' || window.top !== window || location.hostname !== sitio) {"
    @"    return false;"
    @"}"
    @"const vale = new RegExp(boton, 'i');"
    @"for (const b of document.querySelectorAll('button, a[href], [role=button]')) {"
    @"    const c = b.getBoundingClientRect(), como = getComputedStyle(b);"
    @"    if (b.disabled || b.getAttribute('aria-disabled') === 'true' || b.closest('[aria-hidden=\"true\"], [inert]') || c.width <= 1"
    @"        || c.height <= 1 || como.visibility !== 'visible' || como.opacity === '0') { continue; }"
    @"    if (vale.test((b.innerText || b.textContent || '').replace(/\\s+/g, ' ').trim())) { b.click(); return true; }"
    @"}"
    @"return false;";

@implementation LPWebJugar

+ (void)pulsar:(WKWebView *)web fin:(void (^)(BOOL))fin {
    /* «sitio»: el que el núcleo acaba de dar por bueno; si la página ha cambiado de web entretanto, no se toca.
     * En su propio mundo, como al entrar en la cuenta: la página no ve esto. Sin marco, es el principal. */
    [web callAsyncJavaScript:LPEnLaFicha
                   arguments:@{ @"sitio": web.URL.host ?: @"", @"boton": LPDeLaWeb()[@"boton_jugar"] ?: @"" }
                     inFrame:nil inContentWorld:[WKContentWorld defaultClientWorld]
           completionHandler:^(id contesta, NSError *error) {
        fin([contesta isEqual:@YES]);
    }];
}

@end
