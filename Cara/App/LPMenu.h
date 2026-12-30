/* La capa que va encima del vídeo: la tapa al conectar, el menú y los avisos. El menú y sus paneles los pinta
 * LPMenuVista, y los avisos, LPAviso; la tapa y la ayuda siguen con piezas del sistema. Mientras se juega no está puesta. */
#import <UIKit/UIKit.h>
#import "LPMando.h"
#import "LPMenuPasos.h"

/* Lo cumple la navegación donde se empuja el juego. */
@protocol LPMenuCierre <NSObject>
- (void)cerrarJuegoAlVolver; /* primero se sale (corta el vídeo) y después se cierra en el PC */
- (void)entrarAlVolver;      /* se sale y se vuelve a entrar en lo mismo, ya con la otra resolución */
@end

@interface LPMenu : UIView <LPMandoDestino, UIGestureRecognizerDelegate>
- (instancetype)initConMarco:(CGRect)marco alElegir:(void (^)(lp_mn_suceso suceso))alElegir;
@property (nonatomic, copy) NSString *juego; /* el que se nombra en el menú; nil = sin nombre */
@property (nonatomic, copy) NSString *pc;    /* igual */
@property (nonatomic, strong) UIImage *caratula; /* la del juego; nil = no hay */
/* Para el siguiente aviso: con qué se oscurece lo de detrás. nil = con lo suyo. */
@property (nonatomic, strong) CALayer *velo;
- (void)poner:(lp_mn_vista)vista;
/* Se quita del árbol: el menú y los avisos, cuando acaben de irse; lo demás, ya. Mientras se va deja pasar los toques. */
- (void)quitar;
- (void)quitarYa; /* sin moverse */
/* Al dejar el juego: si está abierto el menú o un aviso, se cierra, y al acabar se sigue. Si no, se sigue ya. */
- (void)cerrarAntesDe:(void (^)(void))seguir;
/* Para las capturas: «-LPMenu» al arrancar, sobre un fondo liso. «menu», «desconectar», «cerrar», «resolucion»,
 * «herramientas», «fuera», «olvidar», «red», «aviso» y «ayuda» están quietos; «foco», «tope», «brillo», «volver» y «sale» son movimientos.
 * Con el laboratorio, el último paso se da con el reloj ya parado. */
+ (void)verSiSePideEn:(UINavigationController *)navegacion;
@end
