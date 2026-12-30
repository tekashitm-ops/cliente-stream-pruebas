/* Lo que asoma sobre el juego, como en la Portal (plan de animaciones, 5): la barra de estado al tocar la pantalla y la
 * barra de volumen. Solo están puestas mientras se ven: jugando, nada nuestro encima del vídeo. ❌ Sin probar en el iPhone. */
#import <UIKit/UIKit.h>

@interface LPAsomaBarra : NSObject
/* Mira los toques de «pantalla» sin quedarse ninguno: al motor le llegan igual y a su hora. «puede»: si ahora toca. */
- (instancetype)initEn:(UIView *)pantalla puede:(BOOL (^)(void))puede;
- (void)quitar; /* sin moverse */
/* Para las capturas: «-LPAsoma barra», «volumen» o «volumen-sale» al arrancar, sobre un fondo liso. */
+ (void)verSiSePideEn:(UINavigationController *)navegacion;
@end

@interface LPVolumen : NSObject
/* Desde aquí, al cambiar el volumen del iPhone sale nuestra barra en «ventana» y no la de iOS. Repetirlo no hace nada. */
+ (void)empezarEn:(UIWindow *)ventana;
@end
