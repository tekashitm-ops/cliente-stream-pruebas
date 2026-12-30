/* Los dibujos de «conectando» (anillos, borde encendido del orbe y halo) y dónde va cada uno en un instante.
 * En C para que la app y tools/fidelidad/maqueta.py pinten lo mismo; los números son de la piel
 * (Cara/Piel/lp_piel_conectando.h) y los tiempos, de lp_movimiento. LPConectandoAnimacion solo los pone en capas.
 * Los dibujos cuadrados van centrados en el orbe, en RGBA con el alfa ya multiplicado. */
#ifndef LP_CONECTANDO_DIBUJO_H
#define LP_CONECTANDO_DIBUJO_H

#include <stddef.h>
#include <stdint.h>

#include "lp_lienzo.h"
#include "lp_movimiento.h"
#include "lp_orbe.h"

/* De la mitad del lado al centro, en radios: del anillo en el suyo, del orbe en los otros dos. */
#define LP_AN_ANILLO_ALCANCE 1.4
#define LP_AN_BORDE_ALCANCE 1.7
#define LP_AN_DENTRO_ALCANCE 1.0
#define LP_AN_CONTORNO_ALCANCE 1.1
#define LP_AN_ARO_ALCANCE 1.6
#define LP_AN_LUZ_ALCANCE 1.6

void lp_an_anillo_pintar(uint8_t *rgba, size_t lado);
void lp_an_borde_pintar(uint8_t *rgba, size_t lado);  /* la luz del borde hacia fuera */
void lp_an_dentro_pintar(uint8_t *rgba, size_t lado); /* y hacia dentro */

/* El paso al juego (lp_orbe). Con el círculo a su tamaño; crecen con él. */
void lp_an_contorno_pintar(uint8_t *rgba, size_t lado); /* el filo violeta y su luz, por dentro */
void lp_an_aro_pintar(uint8_t *rgba, size_t lado);      /* el que se queda al borde del círculo */
void lp_an_luz_pintar(uint8_t *rgba, size_t lado, size_t cual); /* con la cabeza arriba y la cola lp_or_colas[cual].
                                                                 * No desde dos hilos a la vez. */

/* El fondo entero con el halo encendido, opaco: igual que lp_fondo_pintar, y del mismo tamaño. */
void lp_an_halo_pintar(uint8_t *rgba, size_t ancho, size_t alto, const lp_lienzo *lienzo);

typedef struct {
    double halo, borde;       /* opacidad de esos dibujos; «borde» vale para los dos */
    double escala[LP_ANILLOS]; /* radio del anillo, en radios del orbe */
    double luz[LP_ANILLOS];   /* su opacidad: 0 si no toca */
} lp_an_instante;

/* «ms» desde que arranca. El halo sube una vez; lo demás se repite cada lp_conectando_ciclo(). */
lp_an_instante lp_an_en(double ms);

/* Al llegar la imagen en el instante «ms0»: «ms» después. Los anillos de esa vuelta acaban y no sale ninguno más. */
lp_an_instante lp_an_acaba(double ms0, double ms);

#endif
