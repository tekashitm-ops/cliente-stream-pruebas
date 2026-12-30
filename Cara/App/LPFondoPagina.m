#import "LPFondoPagina.h"
#import "LPPiezas.h"

static const CGFloat LPFondoReducido = 4; /* es liso: se calcula a un cuarto y se estira */

void LPFondoPagina(CALayer *capa, const lp_lienzo *lienzo) {
    size_t ancho = (size_t)ceil(lienzo->ancho / LPFondoReducido), alto = (size_t)ceil(lienzo->alto / LPFondoReducido);
    NSMutableData *pixeles = [NSMutableData dataWithLength:ancho * alto * 4];
    lp_ae_fondo_pintar(pixeles.mutableBytes, ancho, alto, lienzo);
    CGDataProviderRef origen = CGDataProviderCreateWithCFData((__bridge CFDataRef)pixeles);
    CGColorSpaceRef espacio = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGImageRef imagen = CGImageCreate(ancho, alto, 8, 32, ancho * 4, espacio, (CGBitmapInfo)kCGImageAlphaNoneSkipLast,
                                      origen, NULL, true, kCGRenderingIntentDefault);
    capa.contents = (__bridge id)imagen;
    capa.name = LPCapaDetras;
    CGImageRelease(imagen);
    CGDataProviderRelease(origen);
    CGColorSpaceRelease(espacio);
}
