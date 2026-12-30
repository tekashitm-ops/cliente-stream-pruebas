/* El mando mientras hay una web delante. A la página se lo da WebKit, que pone su aviso en cada botón y en cada eje. Aquí
 * solo se decide cuándo los oye, como LPMenuMando con los del motor: ni se toca la página ni se le cuenta nada.
 * El botón central no le llega nunca: es el del menú. Fuera de una web, WebKit no oye nada, y jugando con el PC no estorba.
 * Todo en el hilo principal. ❌ Sin probar en el iPhone: que WebKit lo haga así se ha leído en su código público. */
#import <Foundation/Foundation.h>

@interface LPWebMando : NSObject
/* El único: WebKit pone sus avisos una sola vez por mando, y hay que devolvérselos a la web siguiente. */
+ (instancetype)unico;
- (void)dar;     /* la página lo vuelve a oír, con los sticks como estén */
- (void)quitar;  /* la página lo ve todo suelto y no oye nada más; repetirlo no hace nada */
- (void)callarCentral; /* WebKit pone sus avisos cuando la página pregunta por el mando: hay que repetirlo */
/* Algún botón, sin contar los sticks: uno que no vuelve del todo al centro contaría siempre. */
@property (nonatomic, readonly) BOOL algoPulsado;
@end
