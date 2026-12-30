#include "LPMenuPasos.h"
#include "LPAjustesValores.h"

#include <stdio.h>
#include <string.h>

/* Textos propios, [TXT-trad]. Los demás salen de la tabla. */
#define TXT_SEC_JUEGO "Opciones del juego"
#define TXT_SEC_RAPIDOS "Ajustes rápidos"
#define TXT_HERRAMIENTAS "Herramientas e información"
#define TXT_RED "Mostrar estado de la red"
#define TXT_BRILLO "Brillo"
#define TXT_PC "Este PC"
#define TXT_EMPAREJADO "Emparejado"
#define TXT_SIN_EMPAREJAR "Sin emparejar"
#define TXT_OLVIDAR "Olvidar este PC"
#define TXT_OLVIDAR_EXPLICA "Se borran sus juegos, y habrá que emparejarlo otra vez."
#define TXT_GUARDAR "Guardar este juego"
#define TXT_GUARDADO "Juego guardado"
#define TXT_LLENO "No caben más. Quita alguno en Ajustes."
#define TXT_PAGINA_ATRAS "Página anterior"
#define TXT_SALIR_WEB "La web se desconectará."

/* Lo que cambia en los avisos de la tabla al saber el nombre. */
#define SIN_JUEGO "El juego"
#define SIN_PC "El PC"

lp_mn_estado lp_mn_empezar(void)
{
    return (lp_mn_estado){
        .fase = LP_MN_CONECTANDO,
        .etapa = LP_T_ETAPA_PREPARANDO,
        .error = LP_T_NINGUNO,
        .tarjetas = LP_MN_T_JUEGO,
        .ultimo = LP_MN_NADA,
        .vez = 1, /* 0 es «aún no se ha enseñado nada» */
    };
}

lp_mn_estado lp_mn_empezar_fuera(bool hay_pc, bool emparejado)
{
    return (lp_mn_estado){
        .fase = LP_MN_JUGANDO,
        .imagen = true, /* debajo hay algo: el menú no tapa */
        .error = LP_T_NINGUNO,
        .tarjetas = hay_pc ? LP_MN_T_FUERA : (LP_MN_T_FUERA & ~LP_MN_T_PC) | LP_MN_T_SIN_PC,
        .ultimo = LP_MN_NADA,
        .fuera = true,
        .emparejado = emparejado,
        .vez = 1,
    };
}

lp_mn_estado lp_mn_empezar_web(void)
{
    return (lp_mn_estado){
        .fase = LP_MN_CONECTANDO,
        .etapa = LP_T_ETAPA_CONECTANDO,
        .error = LP_T_NINGUNO,
        .tarjetas = LP_MN_T_SALIR_WEB | LP_MN_T_BRILLO,
        .ultimo = LP_MN_NADA,
        .vez = 1,
    };
}

unsigned lp_mn_tarjetas_web(bool anadiendo, bool se_guarda, bool ya_esta, bool caben, bool hay_antes)
{
    unsigned t = LP_MN_T_SALIR_WEB | LP_MN_T_BRILLO;

    if (anadiendo && se_guarda)
        t |= ya_esta ? LP_MN_T_GUARDADO : caben ? LP_MN_T_GUARDAR : LP_MN_T_LLENO;
    return hay_antes ? t | LP_MN_T_PAGINA_ATRAS : t;
}

static bool es_panel(lp_mn_fase fase)
{
    return fase == LP_MN_SEGURO || fase == LP_MN_SEGURO_SALIR || fase == LP_MN_RESOLUCION ||
           fase == LP_MN_HERRAMIENTAS || fase == LP_MN_OLVIDO;
}

static lp_mn_estado abre(lp_mn_estado e, lp_mn_fase panel, lp_mn_suceso tarjeta)
{
    if (e.fase == LP_MN_MENU) {
        e.fase = panel;
        e.ultimo = tarjeta;
        e.marcada = e.puesta; /* lo que se marcó y no se aplicó no se guarda */
    }
    return e;
}

static bool es_web(const lp_mn_estado *e)
{
    return (e->tarjetas & LP_MN_T_SALIR_WEB) != 0;
}

/* Lo que no va cifrado no se abre por mucho que se repita. */
static bool se_repite(const lp_mn_estado *e)
{
    return !es_web(e) || (int)e->error != LP_MN_W_SIN_CIFRAR;
}

bool lp_mn_es_de_la_web(lp_mn_fase fase)
{
    return fase == LP_MN_WEB_AVISA || fase == LP_MN_WEB_PREGUNTA;
}

lp_mn_suceso lp_mn_rayas(lp_mn_fase fase)
{
    return fase == LP_MN_AVISO ? LP_MN_ATRAS : LP_MN_PEDIR;
}

bool lp_mn_rayas_en_web(bool cuenta, bool anadiendo, bool de_lanzar, bool ficha, bool video)
{
    return cuenta || (anadiendo && !de_lanzar && (ficha || !video));
}

/* Los avisos que se quitan y dejan seguir con lo que hay debajo. */
static bool se_lee(lp_mn_fase fase)
{
    return fase == LP_MN_AYUDA || fase == LP_MN_DICE || lp_mn_es_de_la_web(fase);
}

static lp_mn_estado sigue(lp_mn_estado e, lp_mn_suceso suceso, LPClave clave)
{
    const lp_mn_fase debajo = e.imagen ? LP_MN_JUGANDO : LP_MN_CONECTANDO;

    if (e.fase == LP_MN_SALIENDO)
        return e;

    switch (suceso) {
    case LP_MN_ETAPA:
        if (clave != LP_T_ERR_GENERICO) /* una etapa desconocida no es un fallo */
            e.etapa = clave;
        break;
    case LP_MN_IMAGEN:
        e.imagen = true;
        if (e.fase == LP_MN_CONECTANDO)
            e.fase = e.ayuda ? LP_MN_AYUDA : LP_MN_JUGANDO;
        break;
    case LP_MN_BOTON:
    case LP_MN_PEDIR:
        if (e.fase == LP_MN_CONECTANDO || e.fase == LP_MN_JUGANDO || se_lee(e.fase)) {
            e.fase = LP_MN_MENU;
            e.ayuda = false;
            e.ultimo = LP_MN_NADA; /* recién abierto, el foco va en la primera */
        } else if (suceso == LP_MN_BOTON && e.fase != LP_MN_AVISO) {
            e.fase = debajo;
        }
        break;
    case LP_MN_DESCONECTAR:
        if (e.fase == LP_MN_AVISO)
            e.error = LP_T_NINGUNO; /* leído */
        if (e.fase == LP_MN_SEGURO_SALIR || e.fase == LP_MN_AVISO || e.fase == LP_MN_CONECTANDO)
            e.fase = LP_MN_SALIENDO;
        break;
    case LP_MN_PREGUNTAR:
        return abre(e, LP_MN_SEGURO, suceso);
    case LP_MN_PREGUNTAR_SALIR:
        return abre(e, LP_MN_SEGURO_SALIR, suceso);
    case LP_MN_VER_RESOLUCION:
        return abre(e, LP_MN_RESOLUCION, suceso);
    case LP_MN_VER_HERRAMIENTAS:
        return abre(e, LP_MN_HERRAMIENTAS, suceso);
    case LP_MN_MARCAR_ALTA:
    case LP_MN_MARCAR_ESTANDAR:
        if (e.fase == LP_MN_RESOLUCION)
            e.marcada = (lp_mn_resolucion)(suceso - LP_MN_MARCAR_ALTA);
        break;
    case LP_MN_APLICAR:
        if (e.fase == LP_MN_RESOLUCION && e.marcada != e.puesta)
            e.fase = LP_MN_SALIENDO;
        break;
    case LP_MN_RED:
        if (e.fase == LP_MN_HERRAMIENTAS)
            e.red = !e.red;
        break;
    case LP_MN_AJUSTES:
        if (e.fuera && e.fase == LP_MN_MENU)
            e.fase = debajo;
        else
            return abre(e, LP_MN_AJUSTANDO, suceso);
        break;
    case LP_MN_VER_PC:
        return e.fuera && (e.tarjetas & LP_MN_T_PC) ? abre(e, LP_MN_OLVIDO, suceso) : e; /* jugando no se olvida */
    case LP_MN_OLVIDAR:
        if (e.fase == LP_MN_OLVIDO)
            e.fase = debajo;
        break;
    case LP_MN_NADA:
        break;
    case LP_MN_GUARDAR:
        if (e.fase == LP_MN_MENU && (e.tarjetas & LP_MN_T_GUARDAR)) {
            e.tarjetas = (e.tarjetas & ~(unsigned)LP_MN_T_GUARDAR) | LP_MN_T_GUARDADO;
            e.ultimo = suceso;
        }
        break;
    case LP_MN_PAGINA_ATRAS:
        if (e.fase == LP_MN_MENU && (e.tarjetas & LP_MN_T_PAGINA_ATRAS))
            e.fase = debajo;
        break;
    case LP_MN_CERRAR:
        if (e.fase == LP_MN_SEGURO)
            e.fase = LP_MN_SALIENDO;
        break;
    case LP_MN_DECIR:
        if (e.fase == LP_MN_JUGANDO && (e.tarjetas & LP_MN_T_SALIR_WEB)) {
            e.fase = LP_MN_DICE;
            e.error = clave;
        }
        break;
    case LP_MN_AVISAR_WEB:
    case LP_MN_PREGUNTAR_WEB:
        if (e.fase == LP_MN_JUGANDO && es_web(&e))
            e.fase = suceso == LP_MN_AVISAR_WEB ? LP_MN_WEB_AVISA : LP_MN_WEB_PREGUNTA;
        break;
    case LP_MN_WEB_SI:
        if (lp_mn_es_de_la_web(e.fase))
            e.fase = debajo;
        break;
    case LP_MN_RECONECTAR:
        if (e.fase == LP_MN_AVISO && se_repite(&e)) {
            e.error = LP_T_NINGUNO; /* leído */
            e.fase = es_web(&e) ? LP_MN_CONECTANDO : LP_MN_SALIENDO;
            e.imagen = e.imagen && !es_web(&e);
        }
        break;
    case LP_MN_ENTENDIDO:
        if (e.fase == LP_MN_AYUDA || e.fase == LP_MN_DICE)
            e.fase = debajo;
        break;
    case LP_MN_ATRAS:
        if (e.fase == LP_MN_MENU || se_lee(e.fase))
            e.fase = debajo;
        else if (es_panel(e.fase) || e.fase == LP_MN_AJUSTANDO)
            e.fase = LP_MN_MENU;
        else if (e.fase == LP_MN_AVISO || e.fase == LP_MN_CONECTANDO)
            return sigue(e, LP_MN_DESCONECTAR, clave);
        break;
    case LP_MN_FALLO:
        if (e.fase != LP_MN_AVISO) { /* manda el primero: los siguientes son su consecuencia */
            e.fase = LP_MN_AVISO;
            e.error = clave;
        }
        break;
    case LP_MN_ACABA:
        if (e.fase != LP_MN_AVISO)
            e.fase = LP_MN_SALIENDO;
        break;
    case LP_MN_FIN:
        e.fase = LP_MN_SALIENDO;
        break;
    }
    return e;
}

lp_mn_estado lp_mn_sigue(lp_mn_estado e, lp_mn_suceso suceso, LPClave clave)
{
    lp_mn_estado despues = sigue(e, suceso, clave);
    if (despues.fase != e.fase)
        despues.vez++;
    return despues;
}

bool lp_mn_combina(unsigned *antes, unsigned ahora)
{
    const bool juntos = ahora == LP_MN_B_TODOS && *antes != LP_MN_B_TODOS;
    *antes = ahora;
    return juntos;
}

/* Devuelve el botón para añadirle lo que no lleven todos. */
static lp_mn_boton *poner(lp_mn_vista *v, lp_mn_tipo tipo, const char *titulo, lp_mn_suceso suceso)
{
    lp_mn_boton *b = &v->botones[v->n++];
    *b = (lp_mn_boton){ .titulo = titulo, .suceso = suceso, .tipo = tipo };
    return b;
}

static void poner_menu(lp_mn_vista *v, const lp_mn_estado *e)
{
    const struct {
        unsigned tarjeta;
        const char *seccion;
        lp_mn_boton boton;
    } todas[] = {
        { LP_MN_T_DESCONECTAR, TXT_SEC_JUEGO,
          { .titulo = lp_texto(LP_T_DESCONECTAR), .suceso = LP_MN_PREGUNTAR_SALIR, .nombre = LP_MN_NOMBRE_PC } },
        { LP_MN_T_SALIR_WEB, TXT_SEC_JUEGO,
          { .titulo = lp_texto(LP_T_DESCONECTAR), .suceso = LP_MN_PREGUNTAR_SALIR, .nombre = LP_MN_NOMBRE_WEB } },
        { LP_MN_T_PC, TXT_SEC_JUEGO,
          { .titulo = TXT_PC, .suceso = LP_MN_VER_PC, .nombre = LP_MN_NOMBRE_PC,
            .detalle = e->emparejado ? TXT_EMPAREJADO : TXT_SIN_EMPAREJAR, .aviso = !e->emparejado } },
        { LP_MN_T_SIN_PC, TXT_SEC_JUEGO,
          { .titulo = TXT_PC, .suceso = LP_MN_VER_PC, .detalle = TXT_SIN_EMPAREJAR, .apagado = true, .aviso = true } },
        { LP_MN_T_CERRAR, TXT_SEC_JUEGO,
          { .titulo = lp_texto(LP_T_CERRAR_JUEGO), .suceso = LP_MN_PREGUNTAR, .nombre = LP_MN_NOMBRE_JUEGO } },
        { LP_MN_T_GUARDAR, TXT_SEC_JUEGO,
          { .titulo = TXT_GUARDAR, .suceso = LP_MN_GUARDAR, .nombre = LP_MN_NOMBRE_JUEGO } },
        { LP_MN_T_GUARDADO, TXT_SEC_JUEGO,
          { .titulo = TXT_GUARDADO, .suceso = LP_MN_GUARDAR, .nombre = LP_MN_NOMBRE_JUEGO, .apagado = true } },
        { LP_MN_T_LLENO, TXT_SEC_JUEGO,
          { .titulo = TXT_GUARDAR, .suceso = LP_MN_GUARDAR, .detalle = TXT_LLENO, .apagado = true } },
        { LP_MN_T_PAGINA_ATRAS, TXT_SEC_JUEGO,
          { .titulo = TXT_PAGINA_ATRAS, .suceso = LP_MN_PAGINA_ATRAS } },
        { LP_MN_T_RESOLUCION, TXT_SEC_JUEGO,
          { .titulo = lp_texto(LP_T_RESOLUCION), .suceso = LP_MN_VER_RESOLUCION } },
        { LP_MN_T_HERRAMIENTAS, TXT_SEC_JUEGO,
          { .titulo = TXT_HERRAMIENTAS, .suceso = LP_MN_VER_HERRAMIENTAS } },
        { LP_MN_T_BRILLO, TXT_SEC_RAPIDOS,
          { .titulo = TXT_BRILLO, .suceso = LP_MN_NADA, .tipo = LP_MN_BARRA } },
        { LP_MN_T_AJUSTES, TXT_SEC_RAPIDOS,
          { .titulo = lp_texto(LP_T_AJUSTES), .suceso = LP_MN_AJUSTES } },
    };
    const char *seccion = "";

    for (size_t i = 0; i < sizeof todas / sizeof todas[0]; i++) {
        if (!(e->tarjetas & todas[i].tarjeta))
            continue;
        lp_mn_boton b = todas[i].boton;
        if (b.tipo != LP_MN_BARRA)
            b.tipo = LP_MN_TARJETA;
        if (strcmp(seccion, todas[i].seccion) != 0)
            b.seccion = seccion = todas[i].seccion;
        if (e->ultimo != LP_MN_NADA && b.suceso == e->ultimo)
            v->foco = v->n;
        v->botones[v->n++] = b;
    }
}

static void poner_resoluciones(lp_mn_vista *v, const lp_mn_estado *e)
{
    static const LPClave filas[][2] = {
        { LP_T_RES_ALTA, LP_T_RES_ALTA_NOTA },
        { LP_T_RES_ESTANDAR, LP_T_RES_ESTANDAR_NOTA },
    };
    for (int i = LP_MN_ALTA; i <= LP_MN_ESTANDAR; i++) {
        lp_mn_boton *b = poner(v, LP_MN_OPCION, lp_texto(filas[i][0]), (lp_mn_suceso)(LP_MN_MARCAR_ALTA + i));
        b->detalle = lp_texto(filas[i][1]);
        b->puesto = i == (int)e->marcada;
    }
    poner(v, LP_MN_PASTILLA, lp_texto(LP_T_RES_APLICAR), LP_MN_APLICAR)->apagado = e->marcada == e->puesta;
}

/* [TXT-trad] El motor no sabe de webs. */
static const char *de_web(LPClave clave)
{
    switch ((int)clave) {
    case LP_MN_W_PAGINA:     return "No se ha podido abrir esa página. Comprueba la conexión a internet.";
    case LP_MN_W_SIN_CIFRAR: return "Solo se pueden abrir webs con conexión segura.";
    case LP_MN_W_VENTANAS:   return "La web quiere abrir demasiadas ventanas. Cierra alguna y prueba otra vez.";
    case LP_MN_W_NO_ES_JUEGO: return "Ese enlace no dice de qué juego es. Búscalo en la web y guárdalo desde el menú.";
    default:                 return "No se ha podido abrir la web. Comprueba la conexión a internet.";
    }
}

lp_mn_vista lp_mn_ver(lp_mn_estado e)
{
    lp_mn_vista v = { .vez = e.vez };

    switch (e.fase) {
    case LP_MN_CONECTANDO:
        v.visible = v.opaca = v.mando = true;
        v.mensaje = lp_texto(e.etapa);
        v.mensaje2 = lp_texto(LP_T_COMO_MENU);
        poner(&v, LP_MN_PASTILLA, lp_texto(LP_T_CANCELAR), LP_MN_DESCONECTAR);
        break;
    case LP_MN_MENU:
        v.visible = v.mando = v.tocar_fuera = true;
        v.opaca = !e.imagen;
        poner_menu(&v, &e);
        break;
    case LP_MN_SEGURO:
        v.visible = v.mando = v.tocar_fuera = true;
        v.opaca = !e.imagen;
        v.titulo = lp_texto(LP_T_CERRAR_JUEGO);
        v.mensaje = lp_texto(LP_T_AVISO_CERRAR);
        v.pregunta = LP_MN_NOMBRE_JUEGO;
        /* El foco cae en cerrar: lo eligió el usuario (decisiones del 27/12). */
        poner(&v, LP_MN_PASTILLA, lp_texto(LP_T_CERRAR_JUEGO), LP_MN_CERRAR);
        poner(&v, LP_MN_PASTILLA, lp_texto(LP_T_CANCELAR), LP_MN_ATRAS);
        break;
    case LP_MN_SEGURO_SALIR:
        v.visible = v.mando = v.tocar_fuera = true;
        v.opaca = !e.imagen;
        v.titulo = lp_texto(LP_T_DESCONECTAR);
        v.mensaje = e.tarjetas & LP_MN_T_SALIR_WEB ? TXT_SALIR_WEB : lp_texto(LP_T_AVISO_DESCONECTAR);
        v.pregunta = e.tarjetas & LP_MN_T_SALIR_WEB ? LP_MN_NOMBRE_WEB : LP_MN_NOMBRE_PC;
        poner(&v, LP_MN_PASTILLA, lp_texto(LP_T_DESCONECTAR), LP_MN_DESCONECTAR);
        poner(&v, LP_MN_PASTILLA, lp_texto(LP_T_CANCELAR), LP_MN_ATRAS);
        break;
    case LP_MN_RESOLUCION:
        v.visible = v.mando = v.tocar_fuera = true;
        v.opaca = !e.imagen;
        v.titulo = lp_texto(LP_T_RESOLUCION);
        v.mensaje = lp_texto(LP_T_RES_NOTA_RED);
        v.mensaje2 = lp_texto(LP_T_RES_NOTA_REINICIAR);
        poner_resoluciones(&v, &e);
        break;
    case LP_MN_HERRAMIENTAS:
        v.visible = v.mando = v.tocar_fuera = true;
        v.opaca = !e.imagen;
        v.titulo = TXT_HERRAMIENTAS;
        poner(&v, LP_MN_INTERRUPTOR, TXT_RED, LP_MN_RED)->puesto = e.red;
        break;
    case LP_MN_OLVIDO:
        v.visible = v.mando = v.tocar_fuera = true;
        v.titulo = TXT_OLVIDAR;
        v.mensaje = TXT_OLVIDAR_EXPLICA;
        poner(&v, LP_MN_PASTILLA, TXT_OLVIDAR, LP_MN_OLVIDAR);
        poner(&v, LP_MN_PASTILLA, lp_texto(LP_T_CANCELAR), LP_MN_ATRAS);
        v.foco = 1; /* no tiene vuelta atrás: empieza en «Cancelar» */
        break;
    case LP_MN_AJUSTANDO:
        v.mando = true; /* lo que se ve es de los ajustes */
        break;
    case LP_MN_AVISO:
        v.visible = v.opaca = v.mando = v.dialogo = true;
        v.mensaje = es_web(&e) ? de_web(e.error) : lp_texto(e.error);
        poner(&v, LP_MN_PASTILLA, lp_texto(LP_T_ACEPTAR), LP_MN_DESCONECTAR);
        if (se_repite(&e))
            poner(&v, LP_MN_PASTILLA, lp_texto(LP_T_RECONECTAR), LP_MN_RECONECTAR);
        break;
    case LP_MN_DICE:
        v.visible = v.mando = v.dialogo = true; /* la página se ve debajo */
        v.mensaje = de_web(e.error);
        poner(&v, LP_MN_PASTILLA, lp_texto(LP_T_ACEPTAR), LP_MN_ENTENDIDO);
        break;
    case LP_MN_WEB_AVISA:
    case LP_MN_WEB_PREGUNTA:
        v.visible = v.mando = v.dialogo = true;
        poner(&v, LP_MN_PASTILLA, lp_texto(LP_T_ACEPTAR), LP_MN_WEB_SI);
        if (e.fase == LP_MN_WEB_PREGUNTA)
            poner(&v, LP_MN_PASTILLA, lp_texto(LP_T_CANCELAR), LP_MN_ATRAS);
        break;
    case LP_MN_AYUDA:
        v.visible = v.opaca = v.mando = v.dialogo = true;
        v.mensaje = lp_texto(LP_T_COMO_MENU);
        poner(&v, LP_MN_PASTILLA, lp_texto(LP_T_ACEPTAR), LP_MN_ENTENDIDO);
        break;
    case LP_MN_JUGANDO:
    case LP_MN_SALIENDO:
        break;
    }
    return v;
}

int lp_mn_kbps(lp_mn_resolucion cual, int fps)
{
    const int alta = lp_aj_kbps_por_defecto(LP_MN_ANCHO, LP_MN_ALTO, fps);
    return cual == LP_MN_ESTANDAR ? alta / 2 : alta;
}

lp_mn_resolucion lp_mn_cual(bool fija, int ancho, int alto, int fps, int kbps)
{
    if (!fija || ancho != LP_MN_ANCHO || alto != LP_MN_ALTO)
        return LP_MN_OTRA;
    if (kbps == lp_mn_kbps(LP_MN_ALTA, fps))
        return LP_MN_ALTA;
    return kbps == lp_mn_kbps(LP_MN_ESTANDAR, fps) ? LP_MN_ESTANDAR : LP_MN_OTRA;
}

bool lp_mn_pregunta(lp_mn_nombre cual, const char *nombre, char *fin, size_t cabe)
{
    if (cual == LP_MN_SIN_NOMBRE || nombre == NULL || nombre[0] == '\0')
        return false;
    const char *resto = cual == LP_MN_NOMBRE_JUEGO ? lp_texto(LP_T_AVISO_CERRAR) + strlen(SIN_JUEGO)
                                                   : lp_texto(LP_T_AVISO_DESCONECTAR) + strlen(SIN_PC);
    const int largo = snprintf(fin, cabe, "%s%s", nombre, resto);
    return largo > 0 && (size_t)largo < cabe;
}

bool lp_mn_sensor_pide(lp_mn_sensores *s, unsigned mando, unsigned sensor, uint16_t hz)
{
    if (mando >= LP_MN_MANDOS || sensor < 1 || sensor > LP_MN_SENSORES)
        return true;
    s->hz[mando][sensor - 1] = hz;
    return !s->parados;
}
