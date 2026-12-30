/* Un juego de nube en su web, a pantalla completa. Es un navegador normal: ni se hace pasar por otra cosa, ni mira lo que
 * se escribe en ella. Si la web no deja jugar así, se ve lo que diga. Toca dos: la de entrar en la cuenta, y
 * solo si el usuario ha guardado con qué (LPWebEntrar), y la ficha de un juego, donde pulsa su botón de jugar (LPWebJugar).
 *
 * No cumple LPMandoDestino a propósito: para LPInicioRaiz es como la pantalla de juego, y mientras está puesta para la
 * búsqueda del PC, suelta el mando y no deja deslizar para volver. El mando se lo da WebKit a la página mientras su vista
 * tenga el foco del teclado; con el menú abierto se le quita (LPWebMando). Mientras carga se ve «Conectando…» con sus
 * anillos, la escena de Inicio prestada, y el círculo se abre a la página, como al jugar: buscando, en cuanto hay página; con un
 * juego guardado, cuando se ve el juego o la web necesita al usuario (lp_wb_se_destapa). Se sale por el menú: botón
 * central, la combinación de reserva o el dedo desde el borde izquierdo. ❌ Sin probar en el iPhone. */
#import <UIKit/UIKit.h>
#import "LPEspera.h"
#import "LPMenuPasos.h"
#import "LPNube.h"

@interface LPWeb : UIViewController <LPEsperaPantalla>
/* numero: el juego guardado, o 0 para buscar uno desde la portada, con «Guardar este juego» en el menú. */
+ (void)abrir:(uint32_t)numero deNube:(LPNube *)nube en:(UINavigationController *)navegacion;
/* La misma, y con la página ya a la vista se lee eso (LP_MN_W_…). */
+ (void)abrir:(uint32_t)numero deNube:(LPNube *)nube en:(UINavigationController *)navegacion diciendo:(LPClave)aviso;
/* Borra las sesiones y todo lo que las webs hayan dejado en la app. «fin», en el hilo principal, cuando ya no quedan. */
+ (void)olvidarSesiones:(void (^)(void))fin;
/* Para las capturas: «-LPWeb buscar» o «jugar» al arrancar, con el menú abierto. */
+ (void)abrirSiSePideEn:(UINavigationController *)navegacion nube:(LPNube *)nube;
@end
