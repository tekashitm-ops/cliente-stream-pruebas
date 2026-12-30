/* Pide la carátula de un juego de nube, y de paso cómo se llama: baja su página pública, como la vería cualquiera sin cuenta, y la imagen que dice
 * lp_caratula.h. Es una petición aparte del navegador: ni ve ni manda su sesión, no guarda nada por su cuenta y no dice ser
 * otra cosa que la app. */
#import <Foundation/Foundation.h>

@interface LPNubeCaratula : NSObject
/* Los dos, en el hilo principal. «titulo»: el de su página, antes que «fin»; si no lo dice, no se llama. Sin imagen, «noHay» es que esa web no da ninguna del juego: no hace falta volver a pedirla. */
+ (instancetype)buscar:(NSString *)direccion titulo:(void (^)(NSString *titulo))titulo
                   fin:(void (^)(NSData *imagen, BOOL noHay))fin;
/* La deja: ni otra petición. «fin» llega igual, sin imagen. */
- (void)cortar;
@end
