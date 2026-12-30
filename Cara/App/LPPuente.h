/* El puente entre lo nuestro y el motor (docs/diseno/puente.md).
 * Las pantallas solo ven datos simples: ninguna clase del motor sale de aquí.
 * Todo se llama desde el hilo principal y todos los avisos llegan en él. */
#import <UIKit/UIKit.h>
#import "lp_decision.h"
#import "lp_textos.h"

/* Un juego de la lista del PC: número y nombre, nada más. */
@interface LPJuegoPC : NSObject
- (instancetype)initConNumero:(uint32_t)numero nombre:(NSString *)nombre;
@property (nonatomic, readonly) uint32_t numero;
@property (nonatomic, readonly, copy) NSString *nombre;
@end

/* Un PC que contesta en la red, para la lista de emparejar. */
@interface LPPCVisto : NSObject
- (instancetype)initConClave:(NSString *)clave nombre:(NSString *)nombre emparejado:(BOOL)emparejado;
@property (nonatomic, readonly, copy) NSString *clave;  /* solo para volver a dárselo al puente: ni enseñar ni registrar */
@property (nonatomic, readonly, copy) NSString *nombre; /* solo a pantalla */
@property (nonatomic, readonly) BOOL emparejado;
@end

/* Los ajustes de imagen, con los mismos valores que guarda el motor. */
@interface LPCalidad : NSObject
@property (nonatomic) NSInteger ancho;
@property (nonatomic) NSInteger alto;
@property (nonatomic) NSInteger modoResolucion; /* 0 fija, 1 zona segura, 2 pantalla entera */
@property (nonatomic) NSInteger fps;
@property (nonatomic) NSInteger kbps;
@end

@protocol LPPuenteAvisos <NSObject>
- (void)estadoCambiado;
- (void)pinParaEscribir:(NSString *)pin; /* solo a pantalla: ni guardar ni registrar */
- (void)emparejado;
- (void)emparejarFallo:(LPClave)error;
- (void)caratulaLista:(uint32_t)numero archivo:(NSString *)ruta;
- (void)juegoTerminado:(LPClave)motivo;  /* una vez por juego; LP_T_NINGUNO = normal, o ya leído en su aviso */
@end

/* En los «fin», LP_T_NINGUNO = ha ido bien.
 * LP_T_ERR_CANCELADO = se ha cortado (pausar, emparejar, jugar, cambiar de PC): no se enseña como un
 * fallo y, si aún hace falta, se vuelve a pedir. El estado no cambia por ello. */
@protocol LPPuente <NSObject>
@property (nonatomic, weak) id<LPPuenteAvisos> avisos;
- (void)activar;  /* al volver a primer plano y al volver del juego; jugando o en el fondo no hace nada */
- (void)pausar;   /* al salir de primer plano y antes de jugar; corta las preguntas al PC */
- (lp_estado)estado;
- (NSString *)nombrePC; /* solo a pantalla: ni guardar ni registrar; nil = no se conoce ninguno */
- (NSString *)direccionPC; /* igual; la que se está usando */
- (void)buscar;   /* otra vez desde cero en la red, también los que ya se habían visto; se ve en el estado */
- (void)refrescar:(void (^)(LPClave error))fin; /* con error no se lanza nada, diga lo que diga el estado */
- (void)cancelar; /* corta lo que se le esté preguntando al PC: los «fin» llegan ya, con CANCELADO */
- (void)encender; /* sin resultado: «aviso» en el estado dice si ha salido */
/* Los que contestan ahora, menos el apartado; si cambian, «estadoCambiado». Al usar uno, «emparejar» es para él; si se deja
 * sin emparejar, «dejarDeBuscarOtro» devuelve el de antes. */
- (NSArray<LPPCVisto *> *)pcsALaVista;
- (BOOL)usarPC:(NSString *)clave; /* NO = ya no está, y no ha hecho nada */
- (void)emparejar;
- (void)cancelarEmparejar;
/* Aparta el PC de ahora para dar con otro y emparejarlo. Al emparejarlo pasa a ser el que se usa; al dejarlo sin
 * emparejar ninguno, vuelve el de antes, que en ningún momento se ha olvidado. */
- (void)buscarOtro;
- (void)dejarDeBuscarOtro; /* si no se estaba buscando otro, no hace nada */
- (void)pedirJuegos:(void (^)(NSArray<LPJuegoPC *> *juegos, LPClave error))fin; /* juegos nil = sin respuesta */
- (void)pedirCaratulas; /* avisa una a una */
- (void)cerrarJuego:(void (^)(LPClave error))fin; /* hasta el «fin», «cerrando» en el estado */
- (void)cancelarCierre; /* no espera más esa respuesta; si lo ha cerrado o no se ve al volver a preguntarle */
/* La pantalla de juego, o nil si el PC no está listo. Se empuja en un UINavigationController; nunca se presenta. */
- (UIViewController *)pantallaParaJuego:(uint32_t)numero nombre:(NSString *)nombre ventana:(UIWindow *)ventana;
/* El PC de esa dirección pasa a ser el que se usa, también si ya se conocía. */
- (void)anadirDireccion:(NSString *)texto fin:(void (^)(LPClave error))fin;
- (void)olvidarPC;
- (LPCalidad *)calidad;
- (void)guardarCalidad:(LPCalidad *)calidad;
@end

/* La entrada del escritorio es la única que se reconoce por el nombre. */
BOOL LPEsEscritorio(NSString *nombre);

/* El puente real; con «-LPDemo apagado|sinemparejar|listo|jugando» al arrancar, el de demostración. */
id<LPPuente> LPPuenteCrear(void);
