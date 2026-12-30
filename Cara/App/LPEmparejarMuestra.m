#import "LPEmparejarMuestra.h"
#import "LPDemo.h"
#import "LPDireccion.h"
#import "LPEmparejar.h"
#import "LPLaboratorio.h"

/* Tras capturar estos se pasa a la siguiente pantalla; tests/test_emparejar.py mira que estén en el lote. */
static const NSInteger LPPasosDeMuestra[] = { 12, 40, 60, 80, 120 };

@implementation LPEmparejarMuestra

+ (void)abrirSiSePideEn:(UINavigationController *)navegacion puente:(id<LPPuente>)puente {
    if (![[NSUserDefaults standardUserDefaults] boolForKey:@"LPEmparejar"] || ![puente isKindOfClass:[LPDemo class]]) {
        return;
    }
    LPDemo *demo = (LPDemo *)puente;
    LPEmparejar *pantalla = [[LPEmparejar alloc] initConPuente:puente];
    [navegacion pushViewController:pantalla animated:NO];
    NSArray<dispatch_block_t> *pasos = @[
        ^{
            demo.escondido = NO; /* aparecen dos */
            [demo buscar];
        },
        ^{
            [pantalla boton:LPBotonAceptar]; /* el primero: su PIN */
        },
        ^{
            [pantalla emparejarFallo:LP_T_ERR_PIN];
        },
        ^{
            [pantalla atras]; /* leído: quedan los PC */
        },
        ^{
            LPDireccion *direccion = [[LPDireccion alloc] initConPuente:demo];
            direccion.texto = @"pc-inventado.invalid";
            [navegacion pushViewController:direccion animated:NO];
        },
    ];
    [[NSNotificationCenter defaultCenter] addObserverForName:LPLaboratorioCapturado object:nil queue:nil
                                                  usingBlock:^(NSNotification *aviso) {
        for (NSUInteger i = 0; i < pasos.count; i++) {
            if (LPPasosDeMuestra[i] == [aviso.object integerValue]) {
                pasos[i]();
            }
        }
    }];
}

@end
