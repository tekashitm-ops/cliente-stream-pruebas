#import "LPMenuFuera.h"
#import "LPAjustes.h"
#import "LPAjustesEstadisticas.h"
#import "LPBotonesSistema.h"
#import "LPMenu.h"
#import "LPMenuMando.h"
#import "LPPiezas.h"
#import "LPSonido.h"
#import "LPSonidoPasos.h"
#import "lp_movimiento.h"

@implementation LPMenuFuera {
    id<LPPuente> _puente;
    LPBiblioteca *_biblioteca;
    __weak UINavigationController *_raiz;
    LPMenu *_capa;
    LPMenuMando *_mandos;
    lp_mn_estado _paso;
}

- (instancetype)initConPuente:(id<LPPuente>)puente
                   biblioteca:(LPBiblioteca *)biblioteca
                         raiz:(UINavigationController *)raiz {
    self = [super init];
    _puente = puente;
    _biblioteca = biblioteca;
    _raiz = raiz;
    _paso = lp_mn_empezar_fuera(false, false);
    return self;
}

- (void)escuchar {
    if (_mandos != nil) {
        return;
    }
    __weak LPMenuFuera *yo = self;
    _mandos = [[LPMenuMando alloc] initConDestino:self alPulsarCentral:^{
        [yo central];
    } alCombinar:^{
        [yo pedir];
    }];
    [LPBotonesSistema quitar]; /* al volver del juego: el motor se los ha devuelto a iOS */
}

- (void)soltar {
    if (self.abierto) {
        _paso = lp_mn_sigue(_paso, LP_MN_BOTON, LP_T_NINGUNO);
        [_capa quitarYa];
        [self avisar];
    }
    if (_mandos == nil) {
        return;
    }
    [_mandos acabar];
    _mandos = nil;
}

- (BOOL)abierto {
    return _paso.fase != LP_MN_JUGANDO;
}

- (void)avisar {
    if (_alCambiar != nil) {
        _alCambiar();
    }
}

#pragma mark - Pasos

- (void)central {
    if (!self.abierto && _toma != nil && _toma()) {
        return;
    }
    [self abrirCon:LP_MN_BOTON];
}

- (void)pedir {
    [self abrirCon:LP_MN_PEDIR];
}

/* Al abrirlo se mira cómo está todo; abierto, el botón central lo cierra. */
- (void)abrirCon:(lp_mn_suceso)suceso {
    if (!self.abierto) {
        if (_puede != nil && !_puede()) {
            return;
        }
        lp_estado estado = [_puente estado];
        _paso = lp_mn_empezar_fuera(estado.hay_pc, estado.pc != LP_PC_SIN_EMPAREJAR);
        _paso.red = [LPAjustesEstadisticas activasCon:_puente];
    }
    [self pasa:suceso];
}

- (void)pasa:(lp_mn_suceso)suceso {
    const lp_mn_estado antes = _paso;
    _paso = lp_mn_sigue(_paso, suceso, LP_T_NINGUNO);
    [LPSonido suena:lp_so_menu(&antes, &_paso, suceso)];
    if (_paso.red != antes.red) {
        [LPAjustesEstadisticas poner:_paso.red con:_puente];
    }
    [self pintar];
    if ((antes.fase == LP_MN_JUGANDO) != (_paso.fase == LP_MN_JUGANDO)) {
        [self avisar];
    }
    if (_paso.fase == antes.fase) {
        return;
    }
    if (suceso == LP_MN_AJUSTES) {
        [self abrirAjustes];
    } else if (suceso == LP_MN_OLVIDAR) {
        [_raiz popToRootViewControllerAnimated:YES];
        [_biblioteca olvidarPC]; /* y no solo el puente: se borran también sus juegos */
    }
}

/* Primero se va el menú y después se funden las dos pantallas; desde el desbloqueo, él con los ajustes, y no con una foto de
 * Inicio, que no se estaba viendo. Si ya se estaba en ellos, no se ponen otra vez encima. */
- (void)abrirAjustes {
    UINavigationController *raiz = _raiz;
    LPAjustes *puestos = nil;
    for (UIViewController *pantalla in raiz.viewControllers) {
        if ([pantalla isKindOfClass:[LPAjustes class]]) {
            puestos = (LPAjustes *)pantalla;
        }
    }
    if (puestos != nil && raiz.topViewController == puestos) {
        return;
    }
    dispatch_block_t ponerlos = ^{
        if (puestos != nil) {
            [raiz popToViewController:puestos animated:NO];
        } else {
            [raiz pushViewController:[[LPAjustes alloc] initConPuente:self->_puente] animated:NO];
        }
    };
    _porIrse = LPCuantoDura(^BOOL(double ms) { return lp_menu_sale(ms).fin; });
    if (_tapado != nil && _tapado()) {
        ponerlos();
    } else {
        LPFundir(raiz, _porIrse, _capa, ponerlos);
    }
    _porIrse = 0;
}

- (void)pintar {
    lp_mn_vista vista = lp_mn_ver(_paso);
    if (!vista.visible) {
        [_capa quitar];
        return;
    }
    if (_capa == nil) {
        __weak LPMenuFuera *yo = self;
        _capa = [[LPMenu alloc] initConMarco:_raiz.view.bounds alElegir:^(lp_mn_suceso suceso) {
            [yo pasa:suceso];
        }];
    }
    _capa.pc = [_puente nombrePC];
    if (_capa.superview == nil) {
        _capa.frame = _raiz.view.bounds;
        [_raiz.view addSubview:_capa];
    }
    [_capa poner:vista];
}

- (void)boton:(LPBoton)boton {
    [_capa boton:boton];
}

#pragma mark - Para la autoprueba

- (NSArray<NSString *> *)botones {
    const lp_mn_vista vista = lp_mn_ver(_paso);
    NSMutableArray<NSString *> *botones = [NSMutableArray array];
    for (size_t i = 0; i < vista.n; i++) {
        const lp_mn_boton *b = &vista.botones[i];
        NSString *titulo = @(b->titulo);
        [botones addObject:b->tipo != LP_MN_INTERRUPTOR ? titulo
                                                       : [titulo stringByAppendingString:b->puesto ? @": sí" : @": no"]];
    }
    return botones;
}

- (NSString *)mensaje {
    const lp_mn_vista vista = lp_mn_ver(_paso);
    return vista.mensaje != NULL ? @(vista.mensaje) : @"";
}

@end
