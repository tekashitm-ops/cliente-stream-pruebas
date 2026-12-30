#include "lp_textos.h"

#include <stddef.h>
#include <string.h>

static const struct {
    const char *texto;
    LPOrigen origen;
} tabla[LP_T_TOTAL] = {
#define LP_TEXTO(clave, texto, origen) [clave] = { texto, origen },
#include "lp_textos_tabla.h"
#undef LP_TEXTO
};

/* Cómo se compara un mensaje del motor con el que conocemos. */
typedef enum {
    IGUAL,
    EMPIEZA, /* los largos: basta con el principio */
    CONTIENE /* el principio o el final cambian */
} Modo;

typedef struct {
    Modo modo;
    const char *ingles;
    LPClave clave;
} Mensaje;

/* El orden importa: gana el primero que encaje. */
static const Mensaje mensajes[] = {
    /* Puede venir añadido detrás de otro mensaje y es lo más útil. */
    { CONTIENE, "network connection is blocking", LP_T_ERR_RED_BLOQUEA },

    /* Buscar y añadir el PC */
    { CONTIENE, " only supports adding PCs on your local network", LP_T_ERR_SOLO_RED_LOCAL },
    { EMPIEZA,  "Could not connect to host.", LP_T_ERR_CONEXION },
    { IGUAL,    "Failed to resolve host.", LP_T_ERR_CONEXION },
    { IGUAL,    "Host is unreachable", LP_T_ERR_CONEXION },
    { IGUAL,    "Failed to connect to PC", LP_T_ERR_CONEXION },
    { IGUAL,    "Invalid request URL", LP_T_ERR_DIRECCION },
    { IGUAL,    "Request cancelled", LP_T_ERR_CANCELADO },
    { IGUAL,    "Host information updated", LP_T_PC_ACTUALIZADO },

    /* Identidad del PC */
    { IGUAL,    "Failed to verify the server's TLS certificate.", LP_T_ERR_SEGURIDAD },
    { IGUAL,    "Failed to verify server over HTTPS.", LP_T_ERR_SEGURIDAD },
    { IGUAL,    "Failed to verify server identity over HTTPS.", LP_T_ERR_SEGURIDAD },
    { IGUAL,    "Server HTTPS port mismatch.", LP_T_ERR_SEGURIDAD },
    { IGUAL,    "Server HTTPS port changed unexpectedly", LP_T_ERR_SEGURIDAD },
    { IGUAL,    "Server certificate invalid", LP_T_ERR_SEGURIDAD },
    { IGUAL,    "Server certificate missing", LP_T_ERR_SEGURIDAD },
    { IGUAL,    "Server certificate mismatch", LP_T_ERR_SEGURIDAD },
    { IGUAL,    "Server identity mismatch during pairing", LP_T_ERR_SEGURIDAD },

    /* Emparejar */
    { IGUAL,    "Incorrect PIN", LP_T_ERR_PIN },
    { IGUAL,    "Another pairing attempt is already in progress.", LP_T_ERR_EMPAREJANDO_YA },
    { EMPIEZA,  "You cannot pair while a previous session", LP_T_ERR_SESION_ABIERTA },
    { IGUAL,    "Pairing was declined by the target.", LP_T_ERR_EMPAREJAR },
    { IGUAL,    "Pairing failed", LP_T_ERR_EMPAREJAR },
    { IGUAL,    "Pairing failed due to a cryptographic error", LP_T_ERR_EMPAREJAR },
    { IGUAL,    "Failed to generate PIN", LP_T_ERR_EMPAREJAR },
    { IGUAL,    "Failed to load client certificate or key", LP_T_ERR_EMPAREJAR },
    { IGUAL,    "Failed to initialize pairing", LP_T_ERR_EMPAREJAR },
    { IGUAL,    "Invalid response from server", LP_T_ERR_PC },
    { IGUAL,    "No response from server", LP_T_ERR_CONEXION },
    { IGUAL,    "Missing XML element", LP_T_ERR_PC },
    { IGUAL,    "Server Error", LP_T_ERR_PC },

    /* Abrir un juego */
    { IGUAL,    "Device not paired to PC", LP_T_ERR_SIN_EMPAREJAR },
    { EMPIEZA,  "Your host PC's GPU doesn't support", LP_T_ERR_MAS_4K },
    { IGUAL,    "Failed to launch app", LP_T_ERR_LANZAR },
    /* Estos los manda el PC y el motor los pasa tal cual. */
    { IGUAL,    "Failed to start the specified application", LP_T_ERR_LANZAR },
    { EMPIEZA,  "Failed to initialize video capture/encoding.", LP_T_ERR_SIN_PANTALLA },
    { IGUAL,    "No running app to resume", LP_T_ERR_REANUDAR },
    { EMPIEZA,  "The client is not authorized.", LP_T_ERR_SIN_EMPAREJAR },
    { IGUAL,    "Failed to resume app", LP_T_ERR_REANUDAR },
    { EMPIEZA,  "Missing audio capture device.", LP_T_ERR_SIN_AUDIO },
    { IGUAL,    "App asset has no status message", LP_T_ERR_PC },

    /* La red del iPhone. Los escribe iOS en su idioma y el motor los pasa sin el código. [APROX] Solo se
     * ha visto salir el del tiempo; si iOS cambia alguno, cuenta como desconocido. */
    { IGUAL,    "The request timed out.", LP_T_ERR_CONEXION },
    { IGUAL,    "Could not connect to the server.", LP_T_ERR_CONEXION },
    { IGUAL,    "The network connection was lost.", LP_T_ERR_CONEXION },
    { IGUAL,    "The Internet connection appears to be offline.", LP_T_ERR_CONEXION },
    { IGUAL,    "A server with the specified hostname could not be found.", LP_T_ERR_CONEXION },
    { IGUAL,    "Se ha agotado el tiempo de espera.", LP_T_ERR_CONEXION },
    { IGUAL,    "Se agotó el tiempo de espera.", LP_T_ERR_CONEXION },
    { IGUAL,    "No se ha podido conectar con el servidor.", LP_T_ERR_CONEXION },
    { IGUAL,    "No se pudo conectar con el servidor.", LP_T_ERR_CONEXION },
    { IGUAL,    "No se pudo conectar al servidor.", LP_T_ERR_CONEXION },
    { IGUAL,    "Se ha perdido la conexión de red.", LP_T_ERR_CONEXION },
    { IGUAL,    "Se perdió la conexión de red.", LP_T_ERR_CONEXION },
    { IGUAL,    "La conexión a Internet parece estar desactivada.", LP_T_ERR_CONEXION },
    { IGUAL,    "Parece que la conexión a Internet está desactivada.", LP_T_ERR_CONEXION },
    { IGUAL,    "No se ha podido encontrar un servidor con el nombre de host especificado.", LP_T_ERR_CONEXION },
};

/* Los nombres de etapa que da el motor. */
static const struct {
    const char *nombre;
    LPClave mientras;
    LPClave fallo;
} etapas[] = {
    { "platform initialization",       LP_T_ETAPA_PREPARANDO, LP_T_ERR_CONEXION },
    { "name resolution",               LP_T_ETAPA_BUSCANDO,   LP_T_ERR_CONEXION },
    { "audio stream initialization",   LP_T_ETAPA_SONIDO,     LP_T_ERR_CONEXION },
    { "RTSP handshake",                LP_T_ETAPA_CONECTANDO, LP_T_ERR_CONEXION },
    { "control stream initialization", LP_T_ETAPA_CONECTANDO, LP_T_ERR_CONEXION },
    { "video stream initialization",   LP_T_ETAPA_VIDEO,      LP_T_ERR_CONEXION },
    { "input stream initialization",   LP_T_ETAPA_MANDO,      LP_T_ERR_CONEXION },
    { "control stream establishment",  LP_T_ETAPA_CONECTANDO, LP_T_ERR_CONEXION },
    { "video stream establishment",    LP_T_ETAPA_VIDEO,      LP_T_ERR_SIN_VIDEO },
    { "audio stream establishment",    LP_T_ETAPA_SONIDO,     LP_T_ERR_CONEXION },
    { "input stream establishment",    LP_T_ETAPA_MANDO,      LP_T_ERR_CONEXION },
};

#define CUANTOS(v) (sizeof(v) / sizeof((v)[0]))

static bool en_tabla(LPClave clave)
{
    return (int)clave >= 0 && (int)clave < LP_T_TOTAL;
}

const char *lp_texto(LPClave clave)
{
    return tabla[en_tabla(clave) ? clave : LP_T_ERR_GENERICO].texto;
}

LPOrigen lp_texto_origen(LPClave clave)
{
    return tabla[en_tabla(clave) ? clave : LP_T_ERR_GENERICO].origen;
}

static bool encaja(const Mensaje *m, const char *mensaje)
{
    switch (m->modo) {
    case IGUAL:
        return strcmp(mensaje, m->ingles) == 0;
    case EMPIEZA:
        return strncmp(mensaje, m->ingles, strlen(m->ingles)) == 0;
    case CONTIENE:
        return strstr(mensaje, m->ingles) != NULL;
    }
    return false;
}

LPClave lp_traducir_mensaje(const char *mensaje)
{
    if (mensaje == NULL)
        return LP_T_ERR_GENERICO;
    for (size_t i = 0; i < CUANTOS(mensajes); i++)
        if (encaja(&mensajes[i], mensaje))
            return mensajes[i].clave;
    return LP_T_ERR_GENERICO;
}

LPClave lp_error_lanzar(const char *mensaje)
{
    LPClave clave = lp_traducir_mensaje(mensaje);
    return clave == LP_T_ERR_GENERICO ? LP_T_ERR_LANZAR : clave;
}

static int buscar_etapa(const char *etapa)
{
    for (size_t i = 0; etapa != NULL && i < CUANTOS(etapas); i++)
        if (strcmp(etapa, etapas[i].nombre) == 0)
            return (int)i;
    return -1;
}

LPClave lp_traducir_etapa(const char *etapa)
{
    int i = buscar_etapa(etapa);
    return i < 0 ? LP_T_ERR_GENERICO : etapas[i].mientras;
}

LPClave lp_traducir_fallo_etapa(const char *etapa, bool puertos, bool red_bloqueada)
{
    if (red_bloqueada)
        return LP_T_ERR_RED_BLOQUEA;
    if (puertos)
        return LP_T_ERR_PUERTOS;
    int i = buscar_etapa(etapa);
    return i < 0 ? LP_T_ERR_CONEXION : etapas[i].fallo;
}

LPClave lp_traducir_terminacion(int codigo, bool red_bloqueada)
{
    if (red_bloqueada)
        return LP_T_ERR_RED_BLOQUEA;
    /* Los números son los ML_ERROR_* del motor; la prueba los lee de su cabecera. */
    switch (codigo) {
    case 0:
        return LP_T_NINGUNO;
    case -100:
        return LP_T_ERR_SIN_VIDEO;
    case -101:
        return LP_T_ERR_RED_LENTA;
    case -102: /* se corta nada más empezar */
    case -103: /* contenido protegido */
        return LP_T_ERR_INICIO_PC;
    case -104:
        return LP_T_ERR_CODIFICAR;
    default:
        return LP_T_ERR_CORTADA;
    }
}

/* Trozos de las estadísticas, tal como los escribe el motor. [TXT-trad] */
static const struct {
    const char *ingles;
    const char *nuestro;
} estadisticas[] = {
    { "Video stream:", "Vídeo:" },
    { " FPS (Codec:", " imágenes por segundo (códec:" },
    { "Frames dropped by your network connection:", "Imágenes perdidas en la red:" },
    { "Average network latency:", "Retraso medio de la red:" },
    { "(variance:", "(variación:" },
    { "N/A", "sin datos" },
    { "Host processing latency min/max/avg:", "Retraso en el PC, mínimo/máximo/medio:" },
};

bool lp_traducir_estadisticas(const char *ingles, char *fin, size_t cabe)
{
    size_t n = 0;
    while (*ingles) {
        const char *trozo = ingles;
        size_t largo = 1, salta = 1;
        for (size_t i = 0; i < CUANTOS(estadisticas); i++) {
            size_t l = strlen(estadisticas[i].ingles);
            if (strncmp(ingles, estadisticas[i].ingles, l) == 0) {
                trozo = estadisticas[i].nuestro;
                largo = strlen(trozo);
                salta = l;
                break;
            }
        }
        if (n + largo >= cabe)
            return false;
        memcpy(fin + n, trozo, largo);
        n += largo;
        ingles += salta;
    }
    if (n >= cabe)
        return false;
    fin[n] = '\0';
    return true;
}
