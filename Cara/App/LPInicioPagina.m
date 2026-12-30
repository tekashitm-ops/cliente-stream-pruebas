#import "LPInicioPagina.h"
#import "LPSonido.h"
#import "LPTexto.h"

/* [APROX] Sin medir: andamio. */
static const CGFloat LPBordeFoco = 3;
static const CGFloat LPMargenTexto = 16; /* a cada lado: el borde del foco se pinta por dentro */

@implementation LPInicioPagina {
    UIScrollView *_rollo;
    UILabel *_texto;
    UIStackView *_filas;
    NSMutableArray<UIButton *> *_botones;
    void (^_alAceptar)(NSUInteger indice);
}

- (instancetype)initWithFrame:(CGRect)marco {
    self = [super initWithFrame:marco];
    _foco = LP_SIN_FOCO;
    _columnas = 1;
    _botones = [[NSMutableArray alloc] init];
    _titulos = @[];

    _texto = [[UILabel alloc] init];
    _texto.font = [LPTexto fuente:LP_LETRA_FINA mayuscula:_texto.font.capHeight];
    _texto.numberOfLines = 0;
    _texto.textAlignment = NSTextAlignmentCenter;
    _texto.textColor = [UIColor labelColor];
    _texto.hidden = YES;

    _filas = [[UIStackView alloc] init];
    _filas.axis = UILayoutConstraintAxisVertical;
    _filas.alignment = UIStackViewAlignmentCenter;
    _filas.spacing = 12;

    UIStackView *todo = [[UIStackView alloc] initWithArrangedSubviews:@[_texto, _filas]];
    todo.axis = UILayoutConstraintAxisVertical;
    todo.alignment = UIStackViewAlignmentCenter;
    todo.spacing = 16;
    todo.translatesAutoresizingMaskIntoConstraints = NO;

    /* «caja» mide lo que la página, o más si lo de dentro no cabe: entonces se desliza. */
    _rollo = [[UIScrollView alloc] init];
    _rollo.translatesAutoresizingMaskIntoConstraints = NO;
    UIView *caja = [[UIView alloc] init];
    caja.translatesAutoresizingMaskIntoConstraints = NO;
    [self addSubview:_rollo];
    [_rollo addSubview:caja];
    [caja addSubview:todo];
    UILayoutGuide *contenido = _rollo.contentLayoutGuide;
    UILayoutGuide *hueco = _rollo.frameLayoutGuide;
    NSLayoutConstraint *justa = [caja.heightAnchor constraintEqualToAnchor:hueco.heightAnchor];
    justa.priority = UILayoutPriorityDefaultLow;
    [NSLayoutConstraint activateConstraints:@[
        [_rollo.topAnchor constraintEqualToAnchor:self.topAnchor],
        [_rollo.bottomAnchor constraintEqualToAnchor:self.bottomAnchor],
        [_rollo.leadingAnchor constraintEqualToAnchor:self.leadingAnchor],
        [_rollo.trailingAnchor constraintEqualToAnchor:self.trailingAnchor],
        [caja.topAnchor constraintEqualToAnchor:contenido.topAnchor],
        [caja.bottomAnchor constraintEqualToAnchor:contenido.bottomAnchor],
        [caja.leadingAnchor constraintEqualToAnchor:contenido.leadingAnchor],
        [caja.trailingAnchor constraintEqualToAnchor:contenido.trailingAnchor],
        [caja.widthAnchor constraintEqualToAnchor:hueco.widthAnchor],
        [caja.heightAnchor constraintGreaterThanOrEqualToAnchor:hueco.heightAnchor],
        justa,
        [todo.centerXAnchor constraintEqualToAnchor:caja.centerXAnchor],
        [todo.centerYAnchor constraintEqualToAnchor:caja.centerYAnchor],
        [todo.widthAnchor constraintLessThanOrEqualToAnchor:caja.widthAnchor],
        [todo.topAnchor constraintGreaterThanOrEqualToAnchor:caja.topAnchor],
    ]];
    return self;
}

- (UIView *)lista {
    return _rollo;
}

- (NSUInteger)cuantos {
    return _botones.count;
}

- (void)setMensaje:(NSString *)mensaje {
    _mensaje = [mensaje copy];
    _texto.text = _mensaje;
    _texto.hidden = _mensaje == nil;
}

- (void)ponerTitulos:(NSArray<NSString *> *)titulos
            columnas:(NSUInteger)columnas
           alAceptar:(void (^)(NSUInteger))alAceptar {
    for (UIView *fila in [_filas.arrangedSubviews copy]) {
        [fila removeFromSuperview];
    }
    [_botones removeAllObjects];
    _titulos = [titulos copy];
    _rollo.contentOffset = CGPointZero;
    _columnas = columnas > 0 ? columnas : 1;
    _alAceptar = [alAceptar copy];

    UIStackView *fila = nil;
    for (NSUInteger i = 0; i < titulos.count; i++) {
        if (i % _columnas == 0) {
            fila = [[UIStackView alloc] init];
            fila.spacing = 12;
            fila.alignment = UIStackViewAlignmentTop;
            [_filas addArrangedSubview:fila];
        }
        UIButton *boton = [self botonNormal:titulos[i]];
        boton.backgroundColor = [UIColor systemGray5Color];
        boton.layer.cornerRadius = 8;
        boton.layer.borderColor = [UIColor systemBlueColor].CGColor; /* [APROX] se ve en claro y en oscuro */
        boton.tag = (NSInteger)i;
        [boton addTarget:self action:@selector(tocado:) forControlEvents:UIControlEventTouchUpInside];
        [fila addArrangedSubview:boton];
        [_botones addObject:boton];
    }
    _foco = _botones.count > 0 ? 0 : LP_SIN_FOCO;
    [self pintarFoco];
}

- (UIButton *)botonNormal:(NSString *)titulo {
    UIButton *boton = [UIButton buttonWithType:UIButtonTypeSystem];
    [boton setTitle:titulo forState:UIControlStateNormal];
    boton.titleLabel.font = [LPTexto fuente:LP_LETRA_GRUESA mayuscula:boton.titleLabel.font.capHeight];
    [boton.widthAnchor constraintGreaterThanOrEqualToConstant:140].active = YES;
    /* El botón del sistema mide justo su texto. Cede solo si no cabe en la página. */
    CGFloat texto = [titulo sizeWithAttributes:@{NSFontAttributeName: boton.titleLabel.font}].width;
    NSLayoutConstraint *holgado =
        [boton.widthAnchor constraintGreaterThanOrEqualToConstant:ceil(texto) + 2 * LPMargenTexto];
    holgado.priority = UILayoutPriorityRequired - 1;
    holgado.active = YES;
    [boton.heightAnchor constraintEqualToConstant:48].active = YES;
    return boton;
}

- (void)pintarFoco {
    for (NSUInteger i = 0; i < _botones.count; i++) {
        _botones[i].layer.borderWidth = i == _foco ? LPBordeFoco : 0;
    }
}

- (void)mover:(lp_dir)direccion {
    const NSUInteger antes = _foco;
    [self enfocar:lp_foco_mover(_foco, _botones.count, _columnas, direccion)];
    [LPSonido suena:_foco != antes ? LP_SO_MOVER : LP_SO_NADA];
}

- (BOOL)arriba {
    return _botones.count == 0 || lp_foco_mover(_foco, _botones.count, _columnas, LP_DIR_ARRIBA) == _foco;
}

- (void)enfocar:(NSUInteger)indice {
    _foco = indice;
    [self pintarFoco];
    if (_foco < _botones.count) {
        [self layoutIfNeeded];
        UIButton *boton = _botones[_foco];
        [_rollo scrollRectToVisible:[boton convertRect:boton.bounds toView:_rollo] animated:NO];
        if (_foco < _columnas) {
            _rollo.contentOffset = CGPointZero; /* en la primera fila se ve también el mensaje */
        }
    }
}

- (void)aceptar {
    if (_foco < _botones.count && _alAceptar != nil) {
        _alAceptar(_foco);
    }
}

- (void)tocado:(UIButton *)boton {
    _foco = (NSUInteger)boton.tag;
    [self pintarFoco];
    [self aceptar];
}

@end
