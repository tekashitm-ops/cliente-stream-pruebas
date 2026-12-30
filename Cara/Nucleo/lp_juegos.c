#include "lp_juegos.h"
#include "lp_encender.h"

static void poner(lp_ju_ventana *v, lp_ju_accion accion, const char *titulo)
{
    v->botones[v->n].accion = accion;
    v->botones[v->n].titulo = titulo;
    v->n++;
}

lp_ju_ventana lp_ju_ver(const lp_ju_datos *d)
{
    lp_ju_ventana v = {0};

    if (d->fase == LP_JU_PREGUNTANDO) {
        /* El foco, en el que cierra: así lo hace la fuente. */
        v.titulo = lp_texto(LP_T_OTRO_JUEGO_ABIERTO);
        v.mensaje = lp_texto(LP_T_AVISO_CERRAR);
        poner(&v, LP_JU_VOLVER, lp_texto(LP_T_CANCELAR));
        poner(&v, LP_JU_CERRAR_Y_ABRIR, lp_texto(LP_T_CERRAR_JUEGO));
    } else if (d->fase == LP_JU_OPCIONES) {
        /* [APROX] La ventana medida, y no la lista que abre Options en la consola: de esa no hay ninguna fuente. */
        v.titulo = d->nombre;
        v.mensaje = LP_TXT_OCULTAR_NOTA;
        poner(&v, LP_JU_VOLVER, lp_texto(LP_T_CANCELAR));
        poner(&v, LP_JU_OCULTAR, LP_TXT_OCULTAR);
    } else if (d->fase == LP_JU_ANADIR) { /* [APROX] en la Portal no existe: lo pidió el usuario */
        v.titulo = d->nombre;
        v.mensaje = LP_TXT_ANADIR_NOTA;
        poner(&v, LP_JU_VOLVER, lp_texto(LP_T_CANCELAR));
        poner(&v, LP_JU_ANADIR_SI, LP_TXT_ANADIR);
    } else if (d->fase == LP_JU_LISTA && d->error != LP_T_NINGUNO) {
        /* Sin permiso no se ve el PC, y parece apagado sin estarlo. */
        v.mensaje = d->error == LP_JU_LLENA     ? LP_TXT_LLENA
                  : d->error != LP_T_PC_APAGADO ? lp_texto(d->error)
                  : d->sin_permiso              ? LP_TXT_SIN_PERMISO
                                                : lp_encender_apagado(d->aviso);
        poner(&v, LP_JU_VOLVER, lp_texto(LP_T_ACEPTAR));
    }
    return v;
}

const char *lp_ju_vacio(const lp_ju_datos *d)
{
    if (d->sin_permiso)
        return LP_TXT_SIN_PERMISO;
    if (d->ocultos)
        return LP_TXT_TODOS_OCULTOS;
    return lp_texto(d->pc == LP_PC_SIN_EMPAREJAR ? LP_T_ERR_SIN_EMPAREJAR : LP_T_SIN_JUEGOS);
}

size_t lp_ju_foco(lp_ju_fase fase)
{
    return fase == LP_JU_PREGUNTANDO ? 1 : 0;
}

bool lp_ju_por_abrir(lp_ju_fase fase)
{
    return fase != LP_JU_LISTA && fase != LP_JU_OPCIONES && fase != LP_JU_ANADIR;
}

bool lp_ju_pregunta_ya(const lp_estado *estado, uint32_t juego, uint32_t permiso)
{
    const lp_decision d = lp_decidir_juego(estado, juego);

    return d.accion == LP_PREGUNTAR && d.cerrar != permiso;
}

bool lp_ju_en_curso(lp_ju_fase fase)
{
    return lp_ju_por_abrir(fase) && fase != LP_JU_PREGUNTANDO;
}
