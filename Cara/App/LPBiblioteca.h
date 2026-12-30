/* La biblioteca que se queda en el iPhone: los juegos del PC en un archivo propio y sus carátulas al
 * lado, donde el sistema no las borra. Se ve también con el PC apagado.
 *
 * Se pone ella como «avisos» del puente y los pasa tal cual: las pantallas se apuntan a la biblioteca,
 * no al puente. Se refresca sola cada vez que el PC pasa a estar listo.
 * Los juegos de nube que se abren en una web (LPNube) salen en la misma lista; olvidar el PC no los toca.
 * Todo se llama desde el hilo principal y todos los avisos llegan en él. */
#import "LPPuente.h"
#import "LPNube.h"

/* Un juego recordado. Es una foto: tras un cambio hay que volver a pedir la lista. */
@interface LPJuegoGuardado : NSObject
@property (nonatomic, readonly) uint32_t numero;
@property (nonatomic, readonly, copy) NSString *nombre;
@property (nonatomic, readonly) int64_t jugado;         /* segundos desde 1970; 0 = nunca */
@property (nonatomic, readonly, copy) NSString *caratula; /* archivo, o nil si aún no hay */
@property (nonatomic, readonly) BOOL web;               /* de LPNube, y no del PC */
@property (nonatomic, readonly) BOOL oculto;            /* no sale en «Juegos» */
@end

@protocol LPBibliotecaAvisos <LPPuenteAvisos> /* «caratulaLista» llega ya con el archivo de aquí */
- (void)bibliotecaCambiada;
@end

@interface LPBiblioteca : NSObject <LPPuenteAvisos>
/* En la carpeta de la app; la de demostración usa otra, para no mezclarse con la de verdad. */
- (instancetype)initConPuente:(id<LPPuente>)puente;
- (instancetype)initConPuente:(id<LPPuente>)puente carpeta:(NSString *)carpeta;
@property (nonatomic, weak) id<LPBibliotecaAvisos> avisos;
@property (nonatomic, readonly) LPNube *nube;

/* En el orden de pantalla: el jugado más reciente, primero; los que no, por nombre. Todos, también los ocultos. */
- (NSArray<LPJuegoGuardado *> *)juegos;
/* Pide la lista al PC y la une con lo recordado. Si no contesta, no se borra nada. «fin» puede ser nil. */
- (void)refrescar:(void (^)(LPClave error))fin;
- (void)jugado:(uint32_t)numero; /* al lanzarlo */
- (void)ocultar:(BOOL)oculto numero:(uint32_t)numero;
- (void)olvidarPC;               /* en vez de la del puente: borra también lo recordado */
@end
