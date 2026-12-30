/* El catálogo público de los juegos que se juegan en la nube, sin cuenta ni cookies: baja la lista, la guarda en
 * Library/Caches, pide la ficha de uno y las imágenes que se enseñan. Lo escrito en «Buscar» no sale nunca: se busca en el
 * iPhone (lp_indice.h). Las direcciones vienen de un archivo de recursos que no está en Cara/ («catalogo.json»); con él
 * vacío, como en la copia pública, no hay catálogo. Ni se registra ni va a ningún sitio más (docs/diseno/privacidad.md).
 * Todo se llama y avisa en el hilo principal. */
#import <UIKit/UIKit.h>
#import "LPJuegosEscena.h"

@interface LPIndiceNube : NSObject
/* nil = no hay direcciones. */
- (instancetype)init;
/* Han cambiado la lista, su estado o una imagen. */
@property (nonatomic, copy) void (^alCambiar)(void);
/* Siempre el mismo sitio en memoria: cambia lo de dentro, y entonces avisa. */
@property (nonatomic, readonly) const lp_in_indice *indice;
@property (nonatomic, readonly) lp_je_indice estado;
/* Al entrar en «Buscar»: lee la guardada y, si no hay o es de hace más de un día, la baja. */
- (void)poner;
/* La de ese número de carátula (LP_IN_NUMERO + posición, o LP_JE_ARTE); nil = aún no. */
- (UIImage *)imagen:(uint32_t)numero;
/* Hay un hueco a la vista con ese número: se pide, una vez. Los que no son suyos, ni caso. */
- (void)pedir:(uint32_t)numero;
/* Lo que falta de una ficha. «fin» llega siempre, con nil lo que no se sepa; la imagen de fondo, después, por «alCambiar»,
 * y entonces «imagen:LP_JE_ARTE» la da. */
- (void)ficha:(NSString *)codigo
          fin:(void (^)(NSString *editora, NSArray<NSString *> *generos, int edad))fin;
/* La dirección para jugar, o nil. */
- (NSString *)direccion:(NSString *)nombre codigo:(NSString *)codigo;
/* La carátula ya bajada de ese juego, para guardarla con él; o nil. */
- (NSData *)caratula:(NSString *)codigo;
/* Las imágenes dejan de ocupar memoria; al volver a verlas se piden otra vez. */
- (void)soltarImagenes;
/* Con un juego o una web delante no se baja nada: la red es suya. */
- (void)cortar;
@end
