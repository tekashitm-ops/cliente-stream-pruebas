/* Encender el PC por la red: compone el aviso, lo manda y dice en qué ha quedado.
 * El motor también sabe mandarlo, pero no dice si ha salido. Aquí van los mismos sitios y puertos. */
#ifndef LP_ENCENDER_H
#define LP_ENCENDER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "lp_decision.h"

#define LP_AVISO_BYTES 102

/* El aviso para esa dirección de tarjeta de red («aa:bb:…»). false si no vale. */
bool lp_aviso_componer(const char *mac, uint8_t aviso[LP_AVISO_BYTES]);

typedef struct {
    const char *maquina; /* sin el puerto */
    uint16_t puerto;     /* el del PC: los demás se cuentan desde él */
} lp_destino;

/* Manda el aviso a esos puertos de una máquina (NULL = toda la red). true = el sistema ha dejado salir alguno. */
typedef bool (*lp_mandar)(const char *maquina, const uint16_t *puertos, size_t n, const uint8_t aviso[LP_AVISO_BYTES]);

/* El de verdad, por UDP. Puede tardar si hay que averiguar un nombre: nunca en el hilo principal. */
bool lp_mandar_udp(const char *maquina, const uint16_t *puertos, size_t n, const uint8_t aviso[LP_AVISO_BYTES]);

/* A toda la red y a cada destino. */
lp_aviso lp_encender(const char *mac, const lp_destino *destinos, size_t n, lp_mandar mandar);

/* Lo que se lee mientras se espera a que arranque. */
const char *lp_encender_esperando(lp_aviso aviso);

/* Lo que se lee del PC que no contesta, según si se ha intentado encender. */
const char *lp_encender_apagado(lp_aviso aviso);

#endif
