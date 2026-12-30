/* La piel neutra de los consejos de dentro del orbe: los mismos nombres que la otra, con dibujos y valores nuestros.
 * Puntos del lienzo de 1920x1080, desde el centro del orbe. */
#ifndef LP_PIEL_CONSEJOS_H
#define LP_PIEL_CONSEJOS_H

#define LP_PIEL_CONSEJO_X (-150.0)
#define LP_PIEL_CONSEJO_Y (-160.0)
#define LP_PIEL_CONSEJO_COLOR 0xdffff4
#define LP_PIEL_CONSEJO_LINEA 5.0

#define LP_PIEL_CONSEJO_TEXTO_CENTRO 120.0
#define LP_PIEL_CONSEJO_TEXTO_LINEA 36.0
#define LP_PIEL_CONSEJO_TEXTO_MAYUSCULA 17.0
#define LP_PIEL_CONSEJO_TEXTO_ANCHO 400.0

/* Un mando con su botón del medio, un sol y una pantalla con una flecha. */
#define LP_PIEL_CONSEJO_1 { 300, 200, {\
    { "R 30 50 240 110 50 O 150 85 14 M 85 90 L 85 120 M 70 105 L 100 105 O 215 105 14", LP_PIEL_CONSEJO_LINEA, LP_PIEL_CONSEJO_COLOR, 1 } } }
#define LP_PIEL_CONSEJO_2 { 300, 200, {\
    { "O 150 100 34 M 150 30 L 150 50 M 150 150 L 150 170 M 80 100 L 100 100 M 200 100 L 220 100 M 100 50 L 114 64 M 186 136 L 200 150 "\
      "M 200 50 L 186 64 M 114 136 L 100 150", LP_PIEL_CONSEJO_LINEA, LP_PIEL_CONSEJO_COLOR, 1 } } }
#define LP_PIEL_CONSEJO_3 { 300, 200, {\
    { "R 30 35 240 130 14 M 45 100 L 130 100 M 105 75 L 130 100 L 105 125", LP_PIEL_CONSEJO_LINEA, LP_PIEL_CONSEJO_COLOR, 1 } } }

#endif
