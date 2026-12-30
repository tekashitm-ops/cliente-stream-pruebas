#import "LPTexto.h"
#import <CoreText/CoreText.h>
#import "../Piel/lp_piel_letra.h"

static const char * const LPArchivosLetra[] = LP_PIEL_LETRAS; /* en el orden de lp_es_letra */
#define LP_LETRAS (sizeof LPArchivosLetra / sizeof LPArchivosLetra[0])
static const CGFloat LPAire = 2; /* puntos alrededor de la tinta, para no cortar el suavizado */

@implementation LPTexto

+ (UIFont *)fuente:(lp_es_letra)letra mayuscula:(CGFloat)mayuscula {
    const lp_es_letra cual = letra == LP_LETRA_MEDIA ? LP_LETRA_FINA : letra; /* engorda al pintarla */
    /* Se abren por su archivo y no por su nombre: así no hace falta apuntarlas en Info.plist ni saber cómo se llaman. */
    static id letras[LP_LETRAS]; /* CTFontDescriptorRef */
    static dispatch_once_t una;
    dispatch_once(&una, ^{
        for (size_t i = 0; i < LP_LETRAS; i++) {
            NSURL *archivo = [[NSBundle mainBundle] URLForResource:@(LPArchivosLetra[i]) withExtension:nil];
            NSArray *dentro = archivo == nil ? nil
                : CFBridgingRelease(CTFontManagerCreateFontDescriptorsFromURL((__bridge CFURLRef)archivo));
            letras[i] = dentro.firstObject;
        }
    });
    if (letras[cual] != nil) {
        /* UIFont y CTFont son el mismo objeto. */
        return (__bridge_transfer UIFont *)CTFontCreateWithFontDescriptor((__bridge CTFontDescriptorRef)letras[cual],
                                                                          mayuscula / LP_PIEL_LETRA_MAYUSCULA, NULL);
    }
    const CGFloat prueba = 100;
    UIFont *fuente = [UIFont systemFontOfSize:prueba
                                       weight:letra == LP_LETRA_GRUESA ? UIFontWeightBold : UIFontWeightRegular];
    return [fuente fontWithSize:prueba * mayuscula / fuente.capHeight];
}

/* «engorda»: contorno del mismo color alrededor del relleno, en partes del cuerpo; no cambia lo que mide. */
+ (NSAttributedString *)cadena:(NSString *)texto fuente:(UIFont *)fuente color:(UIColor *)color engorda:(CGFloat)engorda {
    NSMutableDictionary *como = [@{ NSFontAttributeName: fuente, NSForegroundColorAttributeName: color } mutableCopy];
    if (engorda > 0) {
        como[(id)kCTStrokeWidthAttributeName] = @(-100 * engorda); /* negativo: además de rellenar; en tantos por ciento */
        como[(id)kCTStrokeColorAttributeName] = (id)color.CGColor;
    }
    return [[NSAttributedString alloc] initWithString:texto attributes:como];
}

/* La tinta desde el origen de la línea, con la «y» hacia arriba. Vacía si no hay nada que ver. */
+ (CGRect)tinta:(CTLineRef)linea {
    CGRect caja = CTLineGetBoundsWithOptions(linea, kCTLineBoundsUseGlyphPathBounds);
    return CGRectIsNull(caja) || CGRectIsInfinite(caja) ? CGRectZero : caja;
}

+ (CGFloat)ancho:(NSString *)texto mayuscula:(CGFloat)mayuscula letra:(lp_es_letra)letra {
    if (texto.length == 0) {
        return 0;
    }
    NSAttributedString *cadena = [self cadena:texto fuente:[self fuente:letra mayuscula:mayuscula]
                                              color:UIColor.whiteColor engorda:0];
    CTLineRef linea = CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)cadena);
    CGFloat ancho = [self tinta:linea].size.width;
    CFRelease(linea);
    return ancho;
}

/* Las líneas en que cabe; con ancho 0, una. */
+ (NSArray *)lineas:(NSAttributedString *)cadena ancho:(CGFloat)ancho {
    if (ancho <= 0) {
        return @[(__bridge_transfer id)CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)cadena)];
    }
    NSMutableArray *lineas = [NSMutableArray array];
    CTTypesetterRef partidor = CTTypesetterCreateWithAttributedString((__bridge CFAttributedStringRef)cadena);
    CFIndex desde = 0, total = (CFIndex)cadena.length;
    while (desde < total) {
        CFIndex cuantas = MAX(1, CTTypesetterSuggestLineBreak(partidor, desde, ancho));
        [lineas addObject:(__bridge_transfer id)CTTypesetterCreateLine(partidor, CFRangeMake(desde, cuantas))];
        desde += cuantas;
    }
    CFRelease(partidor);
    return lineas;
}

+ (CALayer *)capa:(const lp_pieza *)pieza puntos:(CGFloat)puntos escala:(CGFloat)escala {
    UIColor *color = [UIColor colorWithRed:((pieza->color >> 16) & 255) / 255.0
                                     green:((pieza->color >> 8) & 255) / 255.0
                                      blue:(pieza->color & 255) / 255.0
                                     alpha:1];
    UIFont *fuente = [self fuente:pieza->letra mayuscula:pieza->mayuscula * puntos];
    if (pieza->estrecha > 0) {
        const CGAffineTransform forma = CGAffineTransformMakeScale(pieza->estrecha, 1);
        fuente = (__bridge_transfer UIFont *)CTFontCreateCopyWithAttributes((__bridge CTFontRef)fuente, 0, &forma, NULL);
    }
    NSAttributedString *cadena = [self cadena:@(pieza->texto) ?: @"" fuente:fuente color:color
                                      engorda:pieza->letra == LP_LETRA_MEDIA ? LP_PIEL_LETRA_MEDIA : 0];
    NSArray *lineas = [self lineas:cadena ancho:pieza->ancho * puntos];

    /* Dónde empieza cada línea, en la pantalla, y la caja que las contiene a todas. */
    NSMutableArray<NSValue *> *origenes = [NSMutableArray array];
    CGRect caja = CGRectNull;
    double salto = fabs(pieza->linea), primera = pieza->y - (pieza->linea < 0 ? (lineas.count - 1.0) * salto : 0);
    for (NSUInteger i = 0; i < lineas.count; i++) {
        CGRect tinta = [self tinta:(__bridge CTLineRef)lineas[i]];
        CGPoint origen = CGPointMake(pieza->x * puntos - tinta.origin.x - tinta.size.width * (pieza->ancla + 1) / 2,
                                     (primera + i * salto) * puntos);
        [origenes addObject:[NSValue valueWithCGPoint:origen]];
        caja = CGRectUnion(caja, CGRectMake(origen.x + tinta.origin.x, origen.y - CGRectGetMaxY(tinta),
                                            tinta.size.width, tinta.size.height));
    }
    CALayer *capa = [CALayer layer];
    if (CGRectIsNull(caja) || CGRectIsEmpty(caja)) {
        return capa;
    }
    /* En píxeles enteros: si no, la imagen se vería borrosa. */
    caja = CGRectInset(caja, -LPAire, -LPAire);
    CGFloat x0 = floor(caja.origin.x * escala) / escala, y0 = floor(caja.origin.y * escala) / escala;
    caja = CGRectMake(x0, y0, ceil((CGRectGetMaxX(caja) - x0) * escala) / escala,
                      ceil((CGRectGetMaxY(caja) - y0) * escala) / escala);

    UIGraphicsImageRendererFormat *formato = [[UIGraphicsImageRendererFormat alloc] init];
    formato.scale = escala;
    formato.opaque = NO;
    formato.preferredRange = UIGraphicsImageRendererFormatRangeStandard;
    UIGraphicsImageRenderer *pintor = [[UIGraphicsImageRenderer alloc] initWithSize:caja.size format:formato];
    UIImage *imagen = [pintor imageWithActions:^(UIGraphicsImageRendererContext *contexto) {
        CGContextRef c = contexto.CGContext;
        /* La hoja tiene la «y» hacia abajo y las letras hacia arriba. */
        CGContextSetTextMatrix(c, CGAffineTransformMakeScale(1, -1));
        for (NSUInteger i = 0; i < lineas.count; i++) {
            CGPoint origen = origenes[i].CGPointValue;
            CGContextSetTextPosition(c, origen.x - x0, origen.y - y0);
            CTLineDraw((__bridge CTLineRef)lineas[i], c);
        }
    }];
    capa.frame = caja;
    capa.contents = (__bridge id)imagen.CGImage;
    capa.contentsScale = escala;
    return capa;
}

@end
