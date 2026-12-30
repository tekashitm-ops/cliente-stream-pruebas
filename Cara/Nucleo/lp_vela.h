/* Cuándo no se deja apagar la pantalla del iPhone en los menús: iOS solo cuenta los toques, no el mando, y al
 * bloquearse se corta lo que estuviera en curso. Jugando no entra: ahí manda la pantalla de juego.
 * Los tiempos, en segundos. */
#ifndef LP_VELA_H
#define LP_VELA_H

#include <stdbool.h>

/* [APROX] Desde la última pulsación. Después empieza a contar el apagado de iOS (30 s o más): entre los dos
 * pasan de los 120 s que se espera a que el PC arranque. */
#define LP_VELA 120.0

/* Lo que no puede cortarse aunque no se pulse nada. Con uno basta, y cada uno quita solo el suyo. */
typedef enum {
    LP_VELA_CONECTAR = 1,
    LP_VELA_JUEGOS = 2,
    LP_VELA_PIN = 4,
    LP_VELA_WEB = 8 /* jugando a uno de nube: el mando es de la web, y aquí no se ve que se pulse nada */
} lp_vela_motivo;

typedef struct {
    double hasta;     /* a cero al empezar */
    unsigned motivos; /* los que hay, sumados */
    bool puesta;      /* lo último que se le dijo a iOS */
} lp_vela;

void lp_vela_pulsado(lp_vela *v, double ahora);
void lp_vela_mientras(lp_vela *v, lp_vela_motivo motivo, bool si);
void lp_vela_soltar(lp_vela *v); /* antes de jugar: no queda nada */
bool lp_vela_encendida(const lp_vela *v, double ahora);
/* ¿Hay que decírselo a iOS? Encendida, siempre: el juego que acaba puede haberla quitado. Apagada, solo si la
 * habíamos puesto: jugando no se le quita a la pantalla de juego. */
bool lp_vela_decir(lp_vela *v, double ahora);

#endif
