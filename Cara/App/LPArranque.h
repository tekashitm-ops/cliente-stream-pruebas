/* Encender y apagar, encima de nuestras pantallas: el logo mientras carga, el desbloqueo y el orbe que se forma; y, desde los
 * ajustes, «Apagando…» y la pantalla en negro, o «Reiniciando» y otra vez desde el logo (LPArranquePanel). Solo al abrir la app desde cero, y nunca sobre una partida: la raíz lo quita
 * antes de empujarla. Qué se ve en cada instante lo dice lp_arranque; los dibujos, LPArranqueEscena.
 * Todo es Core Animation y cada capa se deja ya en su valor final: si iOS corta a medias, se acaba en el acto. */
#import <UIKit/UIKit.h>
#import "LPEscenaVista.h"

@interface LPArranque : UIView
/* Si al abrir toca: siempre, salvo con argumentos de prueba («-LPArranque 1» lo pide igualmente). */
+ (BOOL)toca;
@property (nonatomic, weak) LPEscenaVista *escena;      /* la de Inicio: sus letras entran cuando el orbe acaba de formarse */
@property (nonatomic, copy) void (^alPedirMenu)(void);  /* «Menú rápido», tocado */
@property (nonatomic, copy) void (^alAcabar)(void);     /* ya se ha quitado sola */
@property (nonatomic, copy) void (^alApagarse)(void);   /* todo negro */
@property (nonatomic) BOOL reinicia; /* antes de «apagar»: con el rótulo de reiniciar. Lo que sigue lo pone quien lo pide */
@property (nonatomic, copy) void (^alEncenderse)(void); /* otra vez, desde lo negro */

/* Las cuatro, ya puesta en su sitio. */
- (void)empezar;        /* el logo y, en cuanto está listo, el desbloqueo */
- (void)empezarEnPagina; /* el logo y, sin desbloqueo, la página que haya debajo: la primera vez */
- (void)formar;         /* solo el orbe, sobre la página vacía */
- (void)apagar;

@property (nonatomic, readonly) BOOL bloqueada; /* en el desbloqueo: el menú rápido se puede abrir */
- (void)pulsado;               /* cualquier botón: desbloquea, adelanta o vuelve a encender */
- (void)irse:(BOOL)fundiendo;  /* ya, esté como esté. No avisa */
- (void)irse:(BOOL)fundiendo espera:(double)espera; /* igual, pero el fundido empieza a esos ms */
@end
