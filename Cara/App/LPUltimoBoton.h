/* TEMPORAL: qué elemento del mando es cada botón de un Backbone, para Ajustes > Mando. Quitar entero cuando el usuario mande
 * la foto: este archivo, «_ultimo» en LPAjustes.m y «botones» en LPAjustesPasos.
 * Solo mira (cada fotograma): no pone avisos en el mando, así que no le quita ninguno a nadie. */
#import <Foundation/Foundation.h>

@interface LPUltimoBoton : NSObject
@property (nonatomic, copy) void (^alCambiar)(void);
@property (nonatomic, readonly) NSArray<NSString *> *ultimos; /* hasta tres, el último primero */
- (void)empezar; /* repetirlo no hace nada */
- (void)parar;
@end
