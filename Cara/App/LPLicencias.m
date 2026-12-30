#import "LPLicencias.h"
#import "LPPiezas.h"
#import "LPTexto.h"

@implementation LPLicencias {
    CGFloat _objetivo; /* adónde va: pulsando seguido se suma, aunque aún se esté moviendo */
}

+ (NSString *)texto {
    NSURL *archivo = [[NSBundle mainBundle] URLForResource:@"LPLicenciasTexto" withExtension:@"txt"];
    NSString *texto = archivo == nil ? nil
        : [NSString stringWithContentsOfURL:archivo encoding:NSUTF8StringEncoding error:nil];
    return texto ?: @"";
}

- (instancetype)initWithFrame:(CGRect)marco textContainer:(NSTextContainer *)caja {
    self = [super initWithFrame:marco textContainer:caja];
    self.editable = NO;
    self.selectable = NO;
    self.backgroundColor = UIColor.clearColor;
    self.showsVerticalScrollIndicator = NO; /* la barra la pinta la página */
    self.contentInsetAdjustmentBehavior = UIScrollViewContentInsetAdjustmentNever;
    self.textContainer.lineFragmentPadding = 0;
    return self;
}

- (void)colocarEn:(const lp_ae_parrafo *)parrafo banda:(double)banda medida:(CGSize)medida puntos:(CGFloat)puntos {
    UIFont *letra = [LPTexto fuente:LP_LETRA_FINA mayuscula:parrafo->mayuscula * puntos];
    const CGFloat linea = parrafo->linea * puntos;
    NSMutableParagraphStyle *estilo = [[NSMutableParagraphStyle alloc] init];
    estilo.minimumLineHeight = linea;
    estilo.maximumLineHeight = linea;
    /* iOS apoya la letra en el fondo de su línea: de ahí al centro de las mayúsculas. */
    const CGFloat centro = linea + letra.descender - letra.capHeight / 2;
    const CGFloat arriba = MAX(0, (parrafo->primera - banda) * puntos - centro);
    const CGFloat derecha = medida.width - (parrafo->x + parrafo->ancho) * puntos;
    self.frame = CGRectMake(0, banda * puntos, medida.width, medida.height - banda * puntos);
    self.textContainerInset = UIEdgeInsetsMake(arriba, parrafo->x * puntos, arriba, MAX(0, derecha));
    self.attributedText = [[NSAttributedString alloc]
        initWithString:[LPLicencias texto]
            attributes:@{ NSFontAttributeName: letra, NSParagraphStyleAttributeName: estilo,
                          NSForegroundColorAttributeName: LPColor(parrafo->color, 1) }];
}

- (CGFloat)sube {
    return self.contentOffset.y;
}

- (CGFloat)tope {
    return MAX(0, self.contentSize.height - self.bounds.size.height);
}

- (void)moverPuntos:(CGFloat)puntos {
    if (self.dragging || self.decelerating || fabs(_objetivo - self.sube) > self.bounds.size.height) {
        _objetivo = self.sube; /* se ha movido con el dedo */
    }
    _objetivo = MIN(MAX(0, _objetivo + puntos), self.tope);
    [self setContentOffset:CGPointMake(0, _objetivo) animated:YES];
}

- (void)moverPagina:(NSInteger)cuantas {
    [self moverPuntos:cuantas * self.bounds.size.height * 0.8]; /* [APROX] deja a la vista lo último leído */
}

@end
