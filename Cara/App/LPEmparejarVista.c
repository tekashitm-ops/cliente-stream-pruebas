#include "LPEmparejarVista.h"

#include <string.h>

/* Textos propios, todos [TXT-trad]. Los demás salen de la tabla del núcleo.
 * Lo de cancelar: solo se cancela en el iPhone y el PC guarda la petición (docs/diseno/puente.md). */
#define TXT_EMPAREJAR "Emparejar un PC"
#define TXT_PIDIENDO  "Pidiendo el PIN…"
/* Un párrafo por línea: los de antes del último son los pasos, y el último va debajo del PIN. */
#define TXT_ESCRIBE   "1. En el PC, abre la página del programa que comparte los juegos. Su icono está junto al reloj.\n" \
                      "2. En esa página, entra en «PIN» y escribe este número.\n" \
                      "Si cancelas, cancela también la petición en el PC.\n" \
                      "Caduca a los 5 minutos."
#define TXT_OTRO_PIN  "Pedir otro PIN"
#define TXT_UN_PC     "PC"
#define TXT_ELIGE     "Selecciona un PC para emparejar"
#define TXT_NO_LO_VES "¿No ves tu PC? Tiene que estar encendido y en la misma red que el iPhone."
#define TXT_SIN_PC    "No se ha encontrado ningún PC. Tiene que estar encendido y en la misma red que el iPhone."
#define TXT_OTRA_VEZ  "Buscar otra vez"
#define TXT_POR_DIR   "Añadir por dirección"
#define TXT_DIRECCION "Escribe la dirección del PC"
#define TXT_MAL_WEB   "La dirección de la web no es válida."
#define TXT_SIN_CIFRAR "Solo se pueden abrir webs con conexión segura."
#define TXT_DE_WEB    "Escribe la dirección de la web"
#define TXT_SIN_COPIAR "No hay ningún enlace que pegar. Cópialo antes, y si el iPhone pregunta, deja que la app lo pegue."
#define TXT_NO_ENLACE "Lo que has copiado no es el enlace de una web."
#define TXT_ES_CUENTA "Ese enlace es de entrar en una cuenta, no de un juego."
#define TXT_LLENO     "No caben más juegos. Quita alguno antes."
#define TXT_CAMBIA    "Ese enlace no dice de qué juego es. Con «Listo» pasa a ser tu web."
#define TXT_NADA      "No hay nada copiado. Cópialo antes, y si el iPhone pregunta, deja que la app lo pegue."
#define TXT_CORREO    "Escribe el correo de tu cuenta"
#define TXT_CLAVE     "Escribe la contraseña de tu cuenta"
#define TXT_MAL_CORREO "Eso no es un correo."
#define TXT_BUSCANDO  "Buscando ese PC…"
#define TXT_LISTO     "Listo"

static void poner(lp_em_vista *v, lp_em_accion accion, const char *titulo)
{
    v->botones[v->n].accion = accion;
    v->botones[v->n].titulo = titulo;
    v->n++;
}

lp_em_vista lp_em_ver(lp_em_fase fase, LPClave error, bool sin_permiso, size_t pcs)
{
    lp_em_vista v = { .titulo = TXT_EMPAREJAR };

    if (fase == LP_EM_ELEGIR && pcs == 0)
        fase = LP_EM_SIN_PC; /* se han ido todos */

    switch (fase) {
    case LP_EM_FALLO:
        v.pagina = LP_EM_TARJETAS;
        v.aviso = true;
        v.mensaje = lp_texto(error);
        poner(&v, LP_EM_OTRO_PIN, TXT_OTRO_PIN);
        poner(&v, LP_EM_LEIDO, lp_texto(LP_T_CANCELAR));
        return v;
    case LP_EM_ELEGIR:
        v.pagina = LP_EM_TARJETAS;
        v.mensaje = TXT_ELIGE;
        v.nota = TXT_NO_LO_VES;
        for (size_t i = 0; i < pcs && i < LP_EM_PCS; i++) {
            v.botones[v.n].cual = i;
            poner(&v, LP_EM_PC, TXT_UN_PC);
        }
        poner(&v, LP_EM_DIRECCION, TXT_POR_DIR);
        poner(&v, LP_EM_VOLVER, lp_texto(LP_T_VOLVER));
        poner(&v, LP_EM_BUSCAR, TXT_OTRA_VEZ);
        return v;
    case LP_EM_SIN_PC:
        v.pagina = LP_EM_TARJETAS;
        v.mensaje = v.nota = sin_permiso ? LP_TXT_SIN_PERMISO : TXT_SIN_PC;
        poner(&v, LP_EM_DIRECCION, TXT_POR_DIR);
        poner(&v, LP_EM_VOLVER, lp_texto(LP_T_VOLVER));
        poner(&v, LP_EM_BUSCAR, TXT_OTRA_VEZ);
        return v;
    case LP_EM_BUSCANDO:
        v.pagina = LP_EM_ESPERA;
        v.mensaje = lp_texto(LP_T_BUSCANDO_PC);
        poner(&v, LP_EM_VOLVER, lp_texto(LP_T_VOLVER));
        /* La dirección, ya: quien sabe que no va a salir solo no tiene que esperar. */
        poner(&v, LP_EM_DIRECCION, TXT_POR_DIR);
        return v;
    case LP_EM_PIN:
        v.mensaje = TXT_ESCRIBE;
        break;
    case LP_EM_PIDIENDO:
    default:
        v.mensaje = TXT_PIDIENDO;
        break;
    }
    v.pagina = LP_EM_CODIGO;
    poner(&v, LP_EM_CANCELAR, lp_texto(LP_T_CANCELAR));
    return v;
}

bool lp_em_atras_dentro(const lp_em_vista *vista)
{
    return vista->aviso || vista->pagina == LP_EM_CODIGO;
}

lp_em_paso lp_em_toca(lp_em_fase fase, lp_pc pc, bool escrito, size_t pcs)
{
    const bool buscando = fase == LP_EM_BUSCANDO || fase == LP_EM_SIN_PC;

    if (pc == LP_PC_LISTO && (buscando || fase == LP_EM_FALLO || fase == LP_EM_ELEGIR))
        return LP_EM_CERRAR;
    if (!buscando)
        return LP_EM_SEGUIR;
    if (escrito && pc == LP_PC_SIN_EMPAREJAR)
        return LP_EM_PEDIR;
    return pcs > 0 ? LP_EM_A_ELEGIR : LP_EM_SEGUIR;
}

lp_em_vista lp_an_ver(lp_an_fase fase, LPClave error, bool sin_permiso)
{
    lp_em_vista v = { .titulo = TXT_DIRECCION, .mensaje = TXT_DIRECCION, .pagina = LP_EM_TECLADO };

    if (fase == LP_AN_BUSCANDO) {
        v.pagina = LP_EM_ESPERA;
        v.titulo = TXT_POR_DIR;
        v.mensaje = TXT_BUSCANDO;
    } else if (sin_permiso || (error != LP_T_NINGUNO && error != LP_T_ERR_CANCELADO)) {
        /* «Cancelado» es que la petición se cortó: no es un fallo. */
        v.aviso = true;
        v.mensaje = sin_permiso ? LP_TXT_SIN_PERMISO : lp_texto(error);
        poner(&v, LP_EM_LEIDO, lp_texto(LP_T_ACEPTAR));
        return v;
    } else {
        poner(&v, LP_EM_ANADIR, TXT_LISTO);
    }
    poner(&v, LP_EM_VOLVER, lp_texto(LP_T_VOLVER));
    return v;
}

/* Escribir algo que no es del PC, o, con «mal», el aviso de que no vale. */
static lp_em_vista escribir(const char *titulo, const char *mal)
{
    lp_em_vista v = { .titulo = titulo, .mensaje = titulo, .pagina = LP_EM_TECLADO, .pegar = true };

    if (mal != NULL) {
        v.aviso = true;
        v.mensaje = mal;
        poner(&v, LP_EM_LEIDO, lp_texto(LP_T_ACEPTAR));
        return v;
    }
    poner(&v, LP_EM_ANADIR, TXT_LISTO);
    poner(&v, LP_EM_VOLVER, lp_texto(LP_T_VOLVER));
    return v;
}

lp_em_vista lp_an_ver_web(lp_wb_fin como)
{
    return escribir(TXT_DE_WEB, como == LP_WB_BIEN ? NULL : como == LP_WB_SIN_CIFRAR ? TXT_SIN_CIFRAR : TXT_MAL_WEB);
}

lp_em_vista lp_an_ver_pegado(lp_wb_pegado que)
{
    switch (que) {
    case LP_WB_P_VACIO:      return escribir(TXT_DE_WEB, TXT_SIN_COPIAR);
    case LP_WB_P_NO_ES:      return escribir(TXT_DE_WEB, TXT_NO_ENLACE);
    case LP_WB_P_SIN_CIFRAR: return escribir(TXT_DE_WEB, TXT_SIN_CIFRAR);
    case LP_WB_P_DE_ENTRAR:  return escribir(TXT_DE_WEB, TXT_ES_CUENTA);
    case LP_WB_P_LLENO:      return escribir(TXT_DE_WEB, TXT_LLENO);
    case LP_WB_P_CAMBIA:     return escribir(TXT_DE_WEB, TXT_CAMBIA);
    case LP_WB_P_JUEGO:
    case LP_WB_P_OTRA:       break;
    }
    return escribir(TXT_DE_WEB, NULL);
}

lp_em_vista lp_an_ver_cuenta(bool clave, bool mal)
{
    lp_em_vista v = escribir(clave ? TXT_CLAVE : TXT_CORREO, mal ? TXT_MAL_CORREO : NULL);
    v.tapado = clave;
    return v;
}

lp_em_vista lp_an_ver_sin_copiado(bool clave)
{
    lp_em_vista v = escribir(clave ? TXT_CLAVE : TXT_CORREO, TXT_NADA);
    v.tapado = clave;
    return v;
}

bool lp_an_es_correo(const char *escrito)
{
    const char *arroba = escrito != NULL ? strchr(escrito, '@') : NULL;

    if (arroba == NULL || arroba == escrito || strpbrk(escrito, " \t\r\n") != NULL || strchr(arroba + 1, '@') != NULL)
        return false;
    const char *punto = strrchr(arroba, '.');
    return punto != NULL && punto > arroba + 1 && punto[1] != '\0';
}
