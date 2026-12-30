/* En la ficha de un juego, pulsar su propio botón de jugar en la nube, como lo pulsaría el dedo. No se hace pasar por
 * otra cosa ni se salta nada: lo que la web conteste (su aviso, la cuenta, la compra) se ve. En qué páginas (lp_wb_es_ficha) y cuándo, LPWeb. */
#import <WebKit/WebKit.h>

/* Lo que lleva la marca de la web de la nube (cómo se llama su botón, un campo suyo, dónde se entra en la cuenta): el «web» de
 * «catalogo.json», que no está en Cara/. Vacío, como en la copia pública: no se pulsa ni se escribe nada. */
NSDictionary *LPDeLaWeb(void);

@interface LPWebJugar : NSObject
/* «pulsado»: NO si el botón no está (todavía), y entonces no se ha tocado nada. */
+ (void)pulsar:(WKWebView *)web fin:(void (^)(BOOL pulsado))fin;
@end
