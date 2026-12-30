/* El puente de demostración: un PC y juegos inventados. No toca la red, ni claves, ni el motor. */
#import "LPPuente.h"

typedef NS_ENUM(NSInteger, LPDemoSituacion) {
    LPDemoApagado,
    LPDemoSinEmparejar,
    LPDemoListo,
    LPDemoJugando
};

@interface LPDemo : NSObject <LPPuente>
- (instancetype)initConSituacion:(LPDemoSituacion)situacion;
/* Con «-LPDemoJuegos N» al arrancar, el escritorio y N juegos en vez de los 12.
 * Con «-LPDemoMudo 1» el PC no contesta al preguntarle: así «conectando» se queda puesto.
 * Con «-LPDemoDormido 1» el aviso de encendido no sale.
 * Con «-LPDemoSinPC 1» no se conoce ninguno y buscar no lo encuentra.
 * Con «-LPDemoSinPermiso 1», como si iOS no dejara usar la red local: el simulador no tiene ese permiso. */
/* «apagado», «sinemparejar», «listo» o «jugando»; cualquier otra cosa es «listo». */
+ (LPDemoSituacion)situacionDeNombre:(NSString *)nombre;
@property (nonatomic) LPDemoSituacion situacion;
@property (nonatomic) uint32_t abierto; /* lo abierto cuando se está jugando */
@property (nonatomic) uint32_t corrimiento; /* se suma a todos los números, como cuando el PC los cambia */
@property (nonatomic) NSUInteger cuantos; /* los de la lista, contando el escritorio, que va el primero */
@property (nonatomic) BOOL dormido;   /* igual que «-LPDemoDormido» */
@property (nonatomic) BOOL escondido; /* sin PC conocido, buscar no lo encuentra */
- (void)confirmarPIN; /* lo que en un PC de verdad hace el usuario al teclearlo */
@end
