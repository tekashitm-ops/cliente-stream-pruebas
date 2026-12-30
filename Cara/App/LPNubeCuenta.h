/* El correo y la contraseña de la cuenta de los juegos de nube, si el usuario quiere que la app entre sola. Solo en el
 * llavero de este iPhone: con él desbloqueado, sin iCloud y sin salir en ninguna copia. Ni en archivos ni en ningún
 * registro. Los escribe en la web LPWebEntrar, y en ningún otro sitio. ❌ Sin probar en el iPhone. */
#import <Foundation/Foundation.h>

@interface LPNubeCuenta : NSObject
/* nil = no hay. Poner nil o vacío lo borra; NO si el llavero no lo ha guardado. */
+ (NSString *)correo;
+ (NSString *)clave;
+ (BOOL)ponerCorreo:(NSString *)correo;
+ (BOOL)ponerClave:(NSString *)clave;
+ (void)borrar;
/* Si entra sola. Lo dice el usuario, al escribirlos o en los ajustes; deja de serlo al cerrar la sesión y mientras no se
 * sepa que la web ha aceptado la contraseña. */
+ (BOOL)entraSola;
+ (void)entrarSola:(BOOL)si;
@end
