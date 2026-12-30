#include "LPConectarVista.h"

#include <stdio.h>

/* Textos propios, todos [TXT-trad]: la fuente nombra la consola. Los demás salen de la tabla del núcleo. */
#define TXT_NINGUNO  "No hay ningún PC emparejado"
/* Lo primero, como la fuente. Lo segundo es nuestro: el aviso de encendido puede no llegarle, y hay que decirlo. */
#define TXT_NO_ESTA  "No se puede encontrar el PC emparejado. Si está apagado, enciéndelo a mano."
#define TXT_PERMISO  "Abrir los Ajustes del iPhone"
#define TXT_DEJAR    "Dejar de esperar"
#define TXT_A        "Conectar a %s"
#define TXT_AL_PC    "Conectar al PC"
#define TXT_YENDO    "Conectando a «%s»"

#define LARGO_NOMBRE 32 /* [APROX] letras: más no caben en dos líneas junto al orbe */

static void poner(lp_cn_vista *v, lp_cn_accion accion, const char *titulo)
{
    v->botones[v->n].accion = accion;
    v->botones[v->n].titulo = titulo;
    v->n++;
}

/* El nombre, entero o cortado por una letra completa. */
static void recortar(const char *nombre, char *fin, size_t cabe)
{
    size_t bytes = 0, letras = 0, corte = 0;

    while (nombre[bytes] != '\0') {
        if (((unsigned char)nombre[bytes] & 0xc0) != 0x80) { /* empieza una letra */
            if (letras == LARGO_NOMBRE - 1)
                corte = bytes;
            letras++;
        }
        bytes++;
    }
    if (letras > LARGO_NOMBRE)
        snprintf(fin, cabe, "%.*s…", (int)corte, nombre);
    else
        snprintf(fin, cabe, "%s", nombre);
}

static void titular(lp_cn_vista *v, bool yendo, const char *nombre)
{
    char corto[LARGO_NOMBRE * 4 + 4];

    if (nombre == NULL || nombre[0] == '\0') {
        snprintf(v->titulo, sizeof v->titulo, "%s", yendo ? lp_texto(LP_T_ETAPA_CONECTANDO) : TXT_AL_PC);
        return;
    }
    recortar(nombre, corto, sizeof corto);
    snprintf(v->titulo, sizeof v->titulo, yendo ? TXT_YENDO : TXT_A, corto);
}

static void quieto(lp_cn_vista *v, const lp_estado *estado, LPClave error, const char *nombre)
{
    const bool aparece = estado->pc == LP_PC_LISTO || estado->pc == LP_PC_SIN_EMPAREJAR;

    if (estado->cerrando && (estado->pc == LP_PC_LISTO || estado->pc == LP_PC_BUSCANDO)) {
        v->mensaje = LP_TXT_CERRANDO;
        poner(v, LP_CN_DEJAR, TXT_DEJAR); /* el PC puede tardar un minuto en contestar */
    } else if (lp_falta_permiso(estado)) {
        /* Ni buscar ni encender funcionan hasta que se active: no es culpa del PC. */
        v->mensaje = LP_TXT_SIN_PERMISO;
        poner(v, LP_CN_PERMISO, TXT_PERMISO);
    } else if (estado->pc == LP_PC_SIN_EMPAREJAR || (estado->pc == LP_PC_BUSCANDO && !estado->hay_pc)) {
        v->mensaje = error != LP_T_NINGUNO ? lp_texto(error) : TXT_NINGUNO;
        poner(v, LP_CN_EMPAREJAR, lp_texto(LP_T_EMPAREJAR));
    } else if (!aparece && error == LP_T_ERR_CONEXION) {
        v->mensaje = TXT_NO_ESTA;
        poner(v, LP_CN_EMPAREJAR, lp_texto(LP_T_EMPAREJAR));
    } else {
        /* Se esté buscando o esté apagado, se lee lo mismo: se sabrá al pulsar. */
        titular(v, false, nombre);
        v->mensaje = error != LP_T_NINGUNO ? lp_texto(error) : NULL;
        poner(v, LP_CN_CONECTAR, lp_texto(LP_T_PESTANA_CONECTAR));
    }
}

const char *lp_cn_titulo(const lp_cn_vista *vista)
{
    return vista->mensaje != NULL ? vista->mensaje : vista->titulo;
}

LPClave lp_cn_error_tras_cambio(LPClave error, bool de_la_partida, lp_pc pc)
{
    return de_la_partida || pc == LP_PC_APAGADO || pc == LP_PC_BUSCANDO ? error : LP_T_NINGUNO;
}

bool lp_cn_toca_encender(const lp_estado *estado, LPClave error, bool ya)
{
    return !ya && estado->pc == LP_PC_APAGADO && estado->puede_encender && !lp_falta_permiso(estado) &&
           (error == LP_T_NINGUNO || error == LP_T_ERR_CONEXION);
}

bool lp_cn_en_curso(lp_cn_fase fase)
{
    return fase == LP_CN_CONECTANDO || fase == LP_CN_ENCENDIENDO;
}

LPClave lp_cn_error(LPClave error)
{
    return error == LP_T_ERR_CANCELADO ? LP_T_NINGUNO : error;
}

lp_cn_vista lp_cn_ver(lp_cn_fase fase, const lp_estado *estado, LPClave error, const char *nombre)
{
    lp_cn_vista v = {0};

    switch (fase) {
    case LP_CN_CONECTANDO:
    case LP_CN_ENCENDIENDO: /* despertarlo es parte de conectar */
        if (estado->cerrando)
            v.mensaje = LP_TXT_CERRANDO;
        else
            titular(&v, true, nombre);
        break;
    case LP_CN_QUIETO:
    default:
        quieto(&v, estado, error, nombre);
        return v;
    }
    poner(&v, LP_CN_CANCELAR, lp_texto(LP_T_CANCELAR));
    return v;
}
