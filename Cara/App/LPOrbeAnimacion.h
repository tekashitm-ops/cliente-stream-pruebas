/* Entrar y salir del juego por el orbe: el agujero redondo por el que se ve el juego, que crece o se encoge, y lo que
 * brilla en su borde. El juego se ve de verdad detrás: ni se copia, ni se recorta, ni se toca; lo que se agujerea es lo
 * nuestro. Qué hay en cada instante lo dice lp_orbe, en C; aquí todo son animaciones de Core Animation, sin relojes.
 * Las capas se crean al empezar y se quitan al parar: jugando no queda ninguna. */
#import <QuartzCore/QuartzCore.h>
#import "lp_orbe.h"

typedef NS_ENUM(NSInteger, LPOrbePaso) {
    LPOrbeNada,
    LPOrbeEntra,
    LPOrbeSale
};

@interface LPOrbeAnimacion : NSObject
/* Pinta los dibujos en segundo plano, una vez. Se llama al empezar a conectar: cuando llega la imagen no se calcula nada. */
+ (void)preparar;
@property (class, nonatomic, readonly) BOOL lista;

/* «lejos»: lo que rodea al orbe, que es lo que se agujerea. «orbe»: las estrellas. «sobre»: vacía, encima de los dos.
 * Medidas en puntos de pantalla; «puntos», los de pantalla por cada uno del lienzo. «hora», la de esas capas.
 * «alAcabar» se llama una vez, al terminar o si iOS lo corta; no, si antes se para o se empieza de nuevo. */
- (void)empezar:(LPOrbePaso)paso lejos:(CALayer *)lejos orbe:(CALayer *)orbe sobre:(CALayer *)sobre
         centro:(CGPoint)centro puntos:(CGFloat)puntos hora:(CFTimeInterval)hora alAcabar:(void (^)(void))alAcabar;
- (void)parar;

/* Los valores de uno de esos números a lo largo del paso, y lo que dura en ms, para las capas de otros. */
+ (NSArray<NSNumber *> *)valores:(LPOrbePaso)paso de:(double (^)(lp_or_instante))cual esquina:(double)esquina;
+ (double)dura:(LPOrbePaso)paso esquina:(double)esquina;
+ (double)esquina:(CGRect)pantalla centro:(CGPoint)centro puntos:(CGFloat)puntos; /* en puntos del lienzo */
@end
