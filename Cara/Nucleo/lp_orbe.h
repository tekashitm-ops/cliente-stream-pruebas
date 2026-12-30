/* Entrar y salir del juego por el orbe: qué se ve en cada instante. Los tiempos son los de los vídeos
 * (docs/medidas/tabla.json: conectando.juego.entra y juego.sale); [APROX] es lo que no se ha podido medir.
 * Solo da números: quien los pone en capas es LPOrbeAnimacion. Con lo que no sea un número, el principio. */
#ifndef LP_ORBE_H
#define LP_ORBE_H

#include <stdbool.h>
#include <stddef.h>

#define LP_OR_RADIO 356.6 /* el del orbe, en puntos del lienzo (conectar.orbe) */
#define LP_OR_COLAS 4

/* Lo que mide cada dibujo de la luz, de la cabeza hacia atrás, en grados. Se mezclan los dos más cercanos. */
extern const double lp_or_colas[LP_OR_COLAS];

typedef struct {
    double textos, barra;       /* lo que queda de cada uno: 1 = entero */
    double orbe;                /* las estrellas: 1 = tapan el juego; 0 = se ve el juego dentro */
    double contorno;            /* el filo violeta del círculo y su luz hacia dentro */
    double aro;                 /* el aro entero, que se queda al borde del círculo */
    double giro;                /* dónde va la cabeza de la luz: grados desde arriba, en el sentido del reloj */
    double colas[LP_OR_COLAS];  /* cuánto se ve cada dibujo de la luz */
    double halo;                /* el resplandor de detrás del orbe */
    double radio;               /* el del círculo por el que se ve el juego, en puntos del lienzo */
    bool fin;                   /* el círculo ya no cabe en la pantalla (entrar), o es la hora de volver (salir) */
} lp_or_instante;

/* «ms» desde la primera imagen. «esquina»: del centro del orbe a la esquina más lejana, en puntos del lienzo. */
lp_or_instante lp_or_entra(double ms, double esquina);
double lp_or_entra_dura(double esquina);

/* «ms» desde que empieza a encogerse, con el menú ya quitado. */
lp_or_instante lp_or_sale(double ms, double esquina);
double lp_or_sale_dura(void);

/* Ya en la pantalla de antes: lo que tarda en salir lo suyo, menos la barra de estado, que ya está. */
double lp_or_vuelve_dura(void);
/* A la vez crece, desde el centro de la pantalla y también sin la barra de estado. */
double lp_or_vuelve_escala(double ms);
double lp_or_vuelve_escala_dura(void);

/* Las chispas que suelta la luz al entrar. */
#define LP_OR_CHISPAS 160
typedef struct {
    double x, y;   /* desde el centro del orbe, en puntos del lienzo */
    double angulo; /* hacia dónde va, en grados: es alargada */
    double luz;    /* 0 = aún no ha salido, o ya se ha apagado */
} lp_or_chispa;
lp_or_chispa lp_or_chispa_en(size_t cual, double ms);
void lp_or_chispa_vida(size_t cual, double *nace, double *muere);

#endif
