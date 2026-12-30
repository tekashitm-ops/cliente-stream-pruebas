/* Una segunda pulsación seguida de «aceptar» iba para lo que se acaba de quitar: no cuenta.
 * Los tiempos, en segundos y de un reloj que no retroceda. */
#ifndef LP_PULSAR_H
#define LP_PULSAR_H

#include <stdbool.h>

/* [APROX] Un doble toque va por debajo de esto. Corto: en «Ajustes» se pulsa seguido para pasar de valor. */
#define LP_REPOSO 0.4
/* [APROX] Si además ha cambiado lo que hay debajo, algo más: aceptar cancelaría o cerraría sin leerlo. */
#define LP_REPOSO_CAMBIO 0.6

typedef struct {
    double hasta; /* a cero al empezar */
    bool escribiendo;
} lp_pulsar;

/* Ha salido otra cosa sin que nadie pulsara nada en ella todavía. */
void lp_pulsar_cambio(lp_pulsar *p, double ahora);
/* Se ha pulsado un botón. Falso: no hay que hacerle caso. «cambiando»: a medias entre dos pantallas, no cuenta
 * ninguno, porque caería en la que entra. Fuera de eso, los demás botones cuentan siempre y acaban la espera:
 * quien se mueve ya está mirando lo nuevo. */
bool lp_pulsar_cuenta(lp_pulsar *p, bool aceptar, bool cambiando, double ahora);
/* «Aceptar» en una tecla del teclado: cuentan todas menos la segunda del doble toque que lo abrió. Al cerrarlo, la
 * siguiente espera como cualquier otra. */
bool lp_pulsar_tecla(lp_pulsar *p, double ahora);

/* Una dirección mantenida se repite, como en la fuente (vídeo nº 1, 0:38,5, una sola toma). */
#define LP_SEGUIDO_PRIMERA 0.300 /* [C] hasta el segundo paso */
#define LP_SEGUIDO_RESTO 0.110   /* [C] entre los demás */

typedef struct {
    unsigned pulsadas, cual; /* a cero al empezar */
    double toca;             /* cuándo se da el paso siguiente de «cual» */
} lp_seguido;

/* «pulsadas»: un bit por dirección, 1 << lp_dir. Se repite la última en pulsarse; al soltarla se para, aunque quede otra. */
void lp_seguido_lee(lp_seguido *s, unsigned pulsadas, double ahora);
/* Lo que está pulsado ya no se repite hasta volver a pulsarlo. */
void lp_seguido_para(lp_seguido *s);
/* La dirección (lp_dir) del paso que toca ya, o 0. Si se llega tarde no se dan de golpe los perdidos. */
int lp_seguido_toca(lp_seguido *s, double ahora);

#endif
