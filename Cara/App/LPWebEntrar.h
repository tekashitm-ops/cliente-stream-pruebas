/* Escribe el correo y la contraseña guardados cuando la web pide entrar en la cuenta. Es lo único de la app que toca una
 * página, y solo las de lp_entrar.h: se comprueba aquí y otra vez dentro de la página, en el mismo momento de escribir, por si
 * entretanto es otra. Va aparte de lo que ejecuta la página, y de ella solo se sabe qué casilla enseña: ni lo que hay
 * escrito, ni la sesión, ni la dirección. Una vez cada cosa; un código, o que no la acepte, es del usuario. */
#import <WebKit/WebKit.h>

@interface LPWebEntrar : NSObject
/* Cada poco, con la web que se ve. */
- (void)mirar:(WKWebView *)web;
/* La página de entrar está delante y lo está haciendo la app. */
@property (nonatomic, readonly) BOOL entrando;
/* Esto ya es del usuario. Una sola vez. */
@property (nonatomic, copy) void (^alDejar)(void);
@end
