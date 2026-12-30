/* La configuración de la transmisión: copia de la original. */
#import <UIKit/UIKit.h>
#import "StreamConfiguration.h"

@class TemporaryApp;

@interface LPPuenteConfig : NSObject
+ (StreamConfiguration *)configuracionPara:(TemporaryApp *)app ventana:(UIWindow *)ventana;
@end
