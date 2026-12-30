/* Lo que asoma sobre el juego: la barra de estado al tocar la pantalla, con su sombra, y la barra de volumen. C portable.
 * Sitios en puntos del lienzo de 1920x1080, contados desde arriba y desde la derecha de la pantalla: en una más ancha
 * que la de la fuente, se corren con la barra de estado (lp_es_correr). Los números son de la tabla (docs/medidas),
 * «barra-juego.*» y «volumen.*», medidos en una sola toma cada uno. */
#ifndef LP_ASOMA_H
#define LP_ASOMA_H

#include <stdbool.h>
#include <stdint.h>

/* --- La barra de estado --- */

typedef struct {
    double sombra, texto; /* de 0 a 1 */
    bool fin;
} lp_barra_juego;
lp_barra_juego lp_barra_juego_entra(double ms);
lp_barra_juego lp_barra_juego_sale(double ms); /* [APROX] ninguna toma la enseña irse: la entrada al revés */
/* Lo que se queda desde el último toque, ms. [APROX] en la toma se ve 4,2 s y hay un corte. */
#define LP_BARRA_JUEGO_QUEDA_MS 5000.0

/* La sombra de arriba a la derecha: una rejilla de cuánto oscurece. La columna 0 es la de la derecha. */
#define LP_SOMBRA_COLUMNAS 11
#define LP_SOMBRA_FILAS 8
#define LP_SOMBRA_ANCHO 880.0 /* columnas de 80 */
#define LP_SOMBRA_ALTO 128.0  /* filas de 16 */
double lp_sombra_alfa(int columna, int fila);
/* La imagen de la sombra, para estirarla a LP_SOMBRA_ANCHO x LP_SOMBRA_ALTO: negro con esa opacidad, RGBA con el color
 * ya multiplicado, de izquierda a derecha. «pixeles»: LP_SOMBRA_COLUMNAS * LP_SOMBRA_FILAS * 4 bytes. */
void lp_sombra_imagen(uint8_t *pixeles);

/* --- La barra de volumen --- */

typedef struct {
    double dx;  /* cuánto está corrida a la derecha de su sitio */
    double luz; /* de 0 a 1 */
    bool fin;
} lp_volumen_mov;
lp_volumen_mov lp_volumen_entra(double ms);
lp_volumen_mov lp_volumen_sale(double ms);
/* Lo que se queda desde que entra o cambia el volumen, ms. [APROX] una toma: 3,9 s de entrar a irse. */
#define LP_VOLUMEN_QUEDA_MS 3800.0

#define LP_VOLUMEN_X 1315.0 /* la caja, en su sitio */
#define LP_VOLUMEN_Y 36.0
#define LP_VOLUMEN_ANCHO 562.0
#define LP_VOLUMEN_ALTO 127.0
#define LP_VOLUMEN_RADIO 8.0             /* [APROX] */
#define LP_VOLUMEN_COLOR 0x3b4b61        /* [APROX] de cámara; la caja, opaca */
#define LP_VOLUMEN_ALTAVOZ_X 41.0        /* desde la izquierda de la caja */
#define LP_VOLUMEN_ALTAVOZ_ANCHO 46.0
#define LP_VOLUMEN_RAYA_X 131.0          /* donde empieza la raya, desde la izquierda de la caja */
#define LP_VOLUMEN_TOPE_X 492.0          /* el centro del círculo al máximo: ahí acaba la raya */
#define LP_VOLUMEN_RAYA_GRUESO 10.0
#define LP_VOLUMEN_CIRCULO 33.0         /* diámetro */
#define LP_VOLUMEN_RAYA_APAGADA 0.35     /* [APROX] lo que queda por encima del volumen puesto */
/* El centro del círculo desde la izquierda de la caja, con un volumen de 0 a 1. */
double lp_volumen_circulo_x(double volumen);

#endif
