/* Las estrellas del orbe en reposo: dónde está cada una en un instante. C portable y siempre igual.
 * El campo (sitio, luz, clase y fase) lo da la piel; en el instante 0 se ve el de la captura. Después, medido con
 * cámara: van al centro a unas 0,22 veces su distancia por segundo, unas más deprisa que otras, y se desvían un poco de
 * lado; las vecinas van juntas y todo se repite cada 20 s.
 * Cada estrella vive seis veces por vuelta, y cada vida el campo entero sale girado: los grupos siguen siendo grupos
 * y no vuelven a salir en el mismo sitio. [APROX]: esos giros, y cómo nacen y se apagan.
 * Por dónde de su vida empieza cada una está elegido para que en todo momento nazca tanta luz como se apaga: si
 * empiezan todas por en medio se apagan casi juntas, y el orbe late. */
#ifndef LP_ESTRELLAS_H
#define LP_ESTRELLAS_H

#include <stddef.h>

#define LP_ESTRELLA_VIDAS 6
#define LP_ESTRELLA_VIDA_MS (19984.0 / LP_ESTRELLA_VIDAS) /* todas juntas son una vuelta de lp_orbe_vuelta */
#define LP_ESTRELLA_CLAVES 9 /* instantes de una vida que bastan para dibujarla uniéndolos con rectas */

typedef enum {
    LP_ESTRELLA_DIFUSA, /* una mancha azul, sin centro claro */
    LP_ESTRELLA_AZUL,
    LP_ESTRELLA_CLARA,
    LP_ESTRELLA_BLANCA,
    LP_ESTRELLA_GRANDE,
    LP_ESTRELLA_DISCO, /* tan ancha como la grande, pero apagada */
    LP_ESTRELLA_CLASES
} lp_estrella_clase;

/* Una estrella del campo. */
typedef struct {
    short x, y; /* desde el centro, en diezmilésimas del radio del orbe; puede estar fuera, esperando */
    unsigned char luz; /* de 0 a 100, la suya entera: si en el instante 0 nace o se apaga, se ve menos */
    unsigned char clase;
    unsigned char fase; /* por dónde de su vida va en el instante 0, en 256 partes */
} lp_estrella_sitio;

typedef struct {
    double x, y; /* desde el centro, en radios del orbe; fuera de 1 no se ve */
    double luz;  /* de 0 a 1 */
    lp_estrella_clase clase;
} lp_estrella;

/* La estrella «i», que en el campo está en «sitio», cuando lleva «u» (de 0 a 1) de su vida número «vida» (de 0 a 5). */
lp_estrella lp_estrella_vida(const lp_estrella_sitio *sitio, size_t i, int vida, double u);

/* Por dónde de su vida 0 va en el instante 0, de 0 a 1. */
double lp_estrella_fase(const lp_estrella_sitio *sitio);

/* El valor de «u» de cada clave, de la 0 (0) a la última (1). */
double lp_estrella_clave(size_t k);

lp_estrella lp_estrella_en(const lp_estrella_sitio *sitio, size_t i, double ms);

#endif
