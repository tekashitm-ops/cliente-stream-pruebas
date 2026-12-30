/*
 * Textos de la app en español y traductor de lo que dice el motor.
 * Un mensaje del motor nunca se enseña tal cual: entra aquí y sale una clave
 * de la tabla; lo que no se conoce sale como LP_T_ERR_GENERICO.
 */
#ifndef LP_TEXTOS_H
#define LP_TEXTOS_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    LP_VISTO,
    LP_TRAD
} LPOrigen;

typedef enum {
    LP_T_NINGUNO = -1, /* no hay nada que enseñar */
#define LP_TEXTO(clave, texto, origen) clave,
#include "lp_textos_tabla.h"
#undef LP_TEXTO
    LP_T_TOTAL
} LPClave;

/* [TXT-trad] Fuera de la tabla porque no es un aviso del motor: lo enseñan «Conectar» y «Juegos». */
#define LP_TXT_CERRANDO "Cerrando el juego…"
/* Igual. iOS solo pregunta una vez: luego se cambia en los Ajustes del iPhone. */
#define LP_TXT_SIN_PERMISO "La app no tiene permiso para usar la red local. Actívalo en los Ajustes del iPhone: " \
                           "Privacidad y seguridad > Red local."

/* Igual: lo pidió el usuario y la fuente no lo tiene. */
#define LP_TXT_OCULTAR "Ocultar juego"
#define LP_TXT_OCULTAR_NOTA "Dejará de salir en «Juegos». Para volver a verlo: Ajustes > Cuenta > Juegos ocultos."
#define LP_TXT_TODOS_OCULTOS "Todos los juegos están ocultos. Para volver a verlos: Ajustes > Cuenta > Juegos ocultos."

/* La búsqueda de juegos de nube (docs/diseno/buscar-nube.md). [TXT-trad]: la fuente nombra aquí su tienda y su
 * suscripción, y esos nombres no se escriben. */
#define LP_TXT_EN_TIENDA "Juegos en streaming en la tienda"
#define LP_TXT_EN_SUSCRIPCION "Juegos en streaming en la suscripción"
#define LP_TXT_TRANSMITIR "Transmitir"
#define LP_TXT_INCLUIDO "Incluido en la suscripción"
#define LP_TXT_ANADIR "Añadir a la biblioteca"
#define LP_TXT_ANADIR_NOTA "Se guardará en «Juegos en la nube», sin abrirlo."
#define LP_TXT_CARGANDO_CATALOGO "Cargando los juegos…"
#define LP_TXT_SIN_CATALOGO "No se han podido cargar los juegos de la nube."

/* Texto UTF-8 de una clave. Una clave fuera de la tabla da el genérico. */
const char *lp_texto(LPClave clave);

/* Si el texto se vio en una fuente o es [TXT-trad]. */
LPOrigen lp_texto_origen(LPClave clave);

/* Mensajes de texto del motor (fallo al emparejar, al lanzar, al buscar el PC).
 * Admite NULL. */
LPClave lp_traducir_mensaje(const char *mensaje);

/* Lo mismo cuando falla al abrir un juego: lo que no se conoce sale como LP_T_ERR_LANZAR. */
LPClave lp_error_lanzar(const char *mensaje);

/* Nombre de la etapa que empieza -> lo que se lee mientras tanto. Admite NULL. */
LPClave lp_traducir_etapa(const char *etapa);

/* Fallo en una etapa de la conexión.
 * puertos: hay puertos que revisar (portTestFlags != 0).
 * red_bloqueada: la prueba de puertos ha salido mal. */
LPClave lp_traducir_fallo_etapa(const char *etapa, bool puertos, bool red_bloqueada);

/* Código de fin de sesión. LP_T_NINGUNO si fue un cierre normal. */
LPClave lp_traducir_terminacion(int codigo, bool red_bloqueada);

/* Las estadísticas que el motor escribe en inglés encima del vídeo, en español. Lo que no se conoce se
 * deja igual. Escribe en «fin» como mucho «cabe» bytes, con el cero; false si no cabe entero. */
bool lp_traducir_estadisticas(const char *ingles, char *fin, size_t cabe);

#endif
