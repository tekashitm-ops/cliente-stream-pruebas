/* Los juegos de nube guardados a mano: su nombre y su dirección ya sin sesión (lp_web.h), en un archivo propio que el
 * iPhone cifra bloqueado; al lado, sus carátulas (LPNubeCaratula). Ni se registran ni van a ningún sitio; solo entran en la
 * copia de seguridad del iPhone, como la biblioteca (docs/diseno/privacidad.md). Todo, en el hilo principal. */
#import <Foundation/Foundation.h>
#import "lp_web.h"

@interface LPNube : NSObject
/* nil = no se guarda en disco. */
- (instancetype)initConArchivo:(NSString *)archivo;
/* Para la demostración: sin disco. Con «-LPDemoNube 1» al arrancar, dos juegos inventados. */
+ (instancetype)deMuestra;
@property (nonatomic, copy) void (^alCambiar)(void);
@property (nonatomic, readonly) const lp_wb_lista *lista;
/* La página de la demostración, para no salir a internet; nil = la de verdad. */
@property (nonatomic, readonly, copy) NSString *pagina;

- (lp_wb_fin)ponerPortada:(NSString *)escrita;
/* La dirección, tal como la da el navegador: aquí se le quita la sesión. NO si no se puede guardar. */
- (BOOL)guardar:(NSString *)nombre direccion:(NSString *)direccion;
/* Uno del catálogo de la nube, con su carátula si ya se tiene. Su número (el de antes si ya estaba, y entonces deja de
 * estar oculto), o 0 si no cabe o no se puede guardar. */
- (uint32_t)anadir:(NSString *)nombre direccion:(NSString *)direccion caratula:(NSData *)imagen;
/* El enlace que «pegar» ha dejado sin poner (LP_WB_P_CAMBIA). */
@property (nonatomic, readonly) NSString *otra;
/* El enlace que se haya copiado fuera. Si es de un juego, lo guarda con el nombre que diga su dirección o, si no lo dice,
 * el de su página en cuanto llega, y «numero» es el suyo; si es otra web, queda como la de buscar juegos (si ya había otra, no: se pregunta). Al leerlo, el
 * iPhone puede preguntar antes: sin permiso es como si no hubiera nada. Ni se guarda ni se registra lo que no sea eso. */
- (lp_wb_pegado)pegar:(uint32_t *)numero;
/* Lo copiado, tal cual, o nil. */
+ (NSString *)copiado;
/* El archivo de su carátula, o nil si no la hay o aún no ha llegado: al llegar, «alCambiar». */
- (NSString *)caratula:(uint32_t)numero;
/* Con un juego o una web delante no se baja ninguna carátula: la red es suya. Al volver, sigue por donde iba. */
- (void)jugando:(BOOL)jugando;
- (void)quitar:(uint32_t)numero;
- (void)jugado:(uint32_t)numero;
- (void)ocultar:(BOOL)oculto numero:(uint32_t)numero;
@end
