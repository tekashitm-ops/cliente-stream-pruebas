/* Los dibujos de encender y apagar, y dónde va cada pieza. En C para que la app y tools/fidelidad/maqueta_arranque.py
 * pinten lo mismo; los números son de la piel (Cara/Piel/lp_piel_arranque.h) y los tiempos, de lp_arranque.
 * Los dibujos cuadrados van centrados en el orbe, en RGBA con el alfa ya multiplicado. */
#ifndef LP_ARRANQUE_ESCENA_H
#define LP_ARRANQUE_ESCENA_H

#include <stddef.h>
#include <stdint.h>

#include "LPEscena.h"
#include "lp_arranque.h"

typedef enum {
    LP_AR_D_MANCHA,
    LP_AR_D_ANILLO,
    LP_AR_D_NUBE,
    LP_AR_D_CORONA,
    LP_AR_D_DENTRO,
    LP_AR_D_GRUESO,
    LP_AR_D_FINO,
    LP_AR_D_LUZ, /* y las siguientes: con la cabeza arriba, una por cada lp_ar_colas */
    LP_AR_DIBUJOS = LP_AR_D_LUZ + LP_AR_COLAS
} lp_ar_dibujo;

/* No desde dos hilos a la vez. */
void lp_ar_pintar(uint8_t *rgba, size_t lado, lp_ar_dibujo cual);
double lp_ar_medio(lp_ar_dibujo cual); /* medio lado, en puntos con lo suyo a su tamaño… */
/* …y cuánto se agranda en un instante: para lo que va con el radio de la mancha, del anillo o del aro. */
double lp_ar_escala(lp_ar_dibujo cual, double radio);

/* La pantalla entera, opaca: la página vacía con el resplandor azul. */
void lp_ar_resplandor_pintar(uint8_t *rgba, size_t ancho, size_t alto, const lp_lienzo *lienzo);

/* Las piezas de todas las pantallas, cada una en su grupo. */
typedef enum {
    LP_AR_G_BARRA = LP_GR_BARRA,
    LP_AR_G_LOGO = LP_GR_AYUDA,
    LP_AR_G_CIRCULO = LP_GR_PESTANAS,
    LP_AR_G_TEXTOS = LP_GR_CUERPO,   /* la frase y «menú rápido» */
    LP_AR_G_APAGA = LP_GR_ENTRANTE   /* «Apagando…» o «Reiniciando» */
} lp_ar_grupo;
void lp_ar_componer(const lp_es_datos *datos, const lp_lienzo *lienzo, double puntos, bool reinicia, lp_escena *escena);
/* escena->toques[0] es «menú rápido»; el resto de la pantalla desbloquea. */
const char *lp_ar_frase(void);
const char *lp_ar_apagando(void);

/* El panel de antes. Debajo, todo sin foco; encima, uno por botón: su círculo encendido, con el dibujo en oscuro. */
typedef enum { LP_AR_PG_DEBAJO, LP_AR_PG_FOCO, LP_AR_PG_GRUPOS = LP_AR_PG_FOCO + LP_AR_ELECCIONES } lp_ar_panel_grupo;
/* escena->toques: los dos botones, en el orden de lp_ar_eleccion. */
void lp_ar_panel_componer(const lp_lienzo *lienzo, double puntos, lp_escena *escena);
double lp_ar_panel_velo(void); /* cuánto negro lleva lo de detrás, como mucho */

/* La barra de espera en un instante de su vuelta: una pastilla; con ancho 0, no se ve. */
lp_pieza lp_ar_barra_pieza(const lp_lienzo *lienzo, double ms, bool apagando);
double lp_ar_barra_luz(void); /* lo que llega su resplandor */

typedef struct {
    uint32_t inunda, chispa;
    double chispa_largo, chispa_ancho;
} lp_ar_colores;
lp_ar_colores lp_ar_piel(void);

#endif
