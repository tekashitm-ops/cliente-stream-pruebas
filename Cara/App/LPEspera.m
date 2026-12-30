#import "LPEspera.h"

@implementation LPEspera {
    UIView *_escena;
    __weak UIView *_donde;
    BOOL _avisando;
}

- (instancetype)initConEscena:(UIView *)escena {
    self = [super init];
    _escena = escena;
    return self;
}

- (BOOL)hay {
    return _escena != nil;
}

- (BOOL)puesta {
    return _donde != nil && _escena.superview == _donde;
}

- (void)ponerEn:(UIView *)vista {
    if (vista == nil || vista.window == nil || _escena.superview == vista) {
        return;
    }
    _donde = vista;
    _escena.frame = vista.bounds;
    [vista addSubview:_escena];
}

- (void)delante {
    if (self.puesta) {
        [_donde bringSubviewToFront:_escena];
    }
}

- (void)quitar {
    if (self.puesta) {
        [_escena removeFromSuperview]; /* si ya la ha recuperado Inicio, es suya */
        [self.orbe orbeEnReposo];
        _escena.userInteractionEnabled = YES;
    }
    _entrando = NO;
    _avisando = NO;
    _donde = nil;
}

- (CALayer *)velo {
    return self.orbe.velo;
}

- (void)avisar:(BOOL)aviso {
    if (!self.puesta || aviso == _avisando) {
        return;
    }
    const BOOL delCirculo = _saliendo;
    _avisando = aviso;
    _entrando = _saliendo = NO;
    if (aviso) {
        [self.orbe orbeEnReposo];
        _escena.userInteractionEnabled = YES;
    }
    if (_alAvisar != nil) {
        _alAvisar(aviso);
    }
    if (delCirculo) {
        [self.orbe volverDelJuego:@[]]; /* [APROX] D1 no deja ver cómo salen: como al volver a Inicio */
    }
}

- (id<LPEsperaOrbe>)orbe {
    return [_escena conformsToProtocol:@protocol(LPEsperaOrbe)] ? (id<LPEsperaOrbe>)_escena : nil;
}

- (void)entrar:(void (^)(void))alAcabar {
    if (!self.puesta || _entrando || _saliendo) {
        return;
    }
    __weak LPEspera *yo = self;
    _entrando = [self.orbe entrarAlJuego:^{
        [yo quitar];
        [yo dentro];
        alAcabar();
    }];
    if (_entrando) {
        _escena.userInteractionEnabled = NO;
    }
}

- (void)dentro {
    if (_alJugar != nil && !_saliendo) {
        _alJugar(YES);
    }
}

- (void)fuera {
    if (_alJugar != nil) {
        _alJugar(NO);
    }
}

- (void)salirDe:(UIView *)vista luego:(void (^)(void))alAcabar {
    [self fuera]; /* con lo que tarda en cerrarse el círculo da tiempo a tenerlo otra vez */
    [self quitar];
    if ([UIApplication sharedApplication].applicationState != UIApplicationStateBackground) {
        [self ponerEn:vista];
    }
    _saliendo = self.puesta && [self.orbe salirDelJuego:alAcabar];
    if (!_saliendo) {
        [self quitar];
        alAcabar();
    }
}

- (void)menuRapido {
    if (_alMenu != nil) {
        _alMenu();
    }
}

/* Como en Inicio: «aceptar» no corta la conexión, para que pulsar dos veces «Conectar» no la deje a medias. */
- (void)boton:(LPBoton)boton {
    if (!_sola) {
        [_menu boton:boton];
    } else if (boton == LPBotonVolver && _alSalir != nil) {
        _alSalir();
    }
}

@end
