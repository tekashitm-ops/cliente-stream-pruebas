#import "LPVela.h"

#import <UIKit/UIKit.h>

@implementation LPVela

static lp_vela LPEstadoVela;
static NSTimer *LPRelojVela;

+ (void)poner {
    double ahora = [NSProcessInfo processInfo].systemUptime;
    if (lp_vela_decir(&LPEstadoVela, ahora)) {
        [UIApplication sharedApplication].idleTimerDisabled = LPEstadoVela.puesta;
    }
    [LPRelojVela invalidate];
    LPRelojVela = nil;
    if (ahora < LPEstadoVela.hasta) {
        LPRelojVela = [NSTimer scheduledTimerWithTimeInterval:LPEstadoVela.hasta - ahora repeats:NO
                                                        block:^(NSTimer *reloj) {
            [LPVela poner];
        }];
    }
}

+ (void)pulsado {
    lp_vela_pulsado(&LPEstadoVela, [NSProcessInfo processInfo].systemUptime);
    [self poner];
}

+ (void)mientras:(BOOL)si motivo:(lp_vela_motivo)motivo {
    lp_vela_mientras(&LPEstadoVela, motivo, si);
    [self poner];
}

+ (void)soltar {
    lp_vela_soltar(&LPEstadoVela);
    [self poner];
}

@end
