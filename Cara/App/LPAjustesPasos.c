#include "LPAjustesPasos.h"
#include "LPAjustesTextos.h"
#include "../Piel/lp_piel_textos.h"
#include "lp_foco.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static lp_aj_fila *fila(lp_aj_vista *v, lp_aj_tipo tipo, const char *nombre)
{
    lp_aj_fila *f = &v->filas[v->n < LP_AJ_FILAS ? v->n++ : LP_AJ_FILAS - 1];
    memset(f, 0, sizeof *f);
    f->tipo = tipo;
    snprintf(f->nombre, sizeof f->nombre, "%s", nombre);
    return f;
}

/* Con coma, como se escribe en español. */
static void en_mbps(char fin[LP_AJ_LARGO], int kbps)
{
    snprintf(fin, LP_AJ_LARGO, "%g Mbps", kbps / 1000.0);
    char *punto = strchr(fin, '.');
    if (punto != NULL)
        *punto = ',';
}

static void en_imagenes(char fin[LP_AJ_LARGO], int fps)
{
    snprintf(fin, LP_AJ_LARGO, "%d %s", fps, LP_AJ_T_IMAGENES);
}

static size_t cual_fluidez(const lp_aj_datos *d)
{
    for (size_t i = 0; i < d->fluideces_n; i++)
        if (d->fluideces[i] == d->fps)
            return i;
    return LP_AJ_NINGUNA;
}

static size_t cual_datos(const lp_aj_datos *d)
{
    const size_t i = lp_aj_kbps_cerca(d->kbps);
    return lp_aj_kbps[i] == d->kbps ? i : LP_AJ_NINGUNA;
}

static double entre_0_y_1(double v)
{
    return v > 0 ? (v < 1 ? v : 1) : 0;
}

/* Si no cabe acaba en «…», sin dejar a medias ninguna letra. */
void lp_aj_copiar(char fin[LP_AJ_LARGO], const char *que)
{
    static const char puntos[] = "…";
    size_t n = que != NULL ? strlen(que) : 0;
    const bool corto = n >= LP_AJ_LARGO;

    if (corto) {
        n = LP_AJ_LARGO - sizeof puntos;
        while (n > 0 && ((unsigned char)que[n] & 0xc0) == 0x80)
            n--;
        while (n > 0 && que[n - 1] == ' ')
            n--;
    }
    if (n > 0)
        memcpy(fin, que, n);
    if (corto)
        memcpy(fin + n, puntos, sizeof puntos);
    else
        fin[n] = '\0';
}

static bool emparejado(const lp_aj_datos *d)
{
    return d->hay_pc && d->pc != LP_PC_SIN_EMPAREJAR;
}

static const char *como_esta(lp_pc pc)
{
    switch (pc) {
    case LP_PC_LISTO:         return LP_AJ_T_ENCENDIDO;
    case LP_PC_APAGADO:       return LP_AJ_T_APAGADO;
    case LP_PC_SIN_EMPAREJAR: return LP_AJ_T_SIN_EMPAREJAR;
    default:                  return LP_AJ_T_BUSCANDO;
    }
}

/* Lo que no se sabe no sale. */
static void dato(lp_aj_vista *v, const char *nombre, const char *valor)
{
    if (valor[0] != '\0')
        lp_aj_copiar(fila(v, LP_AJ_DATO, nombre)->valor, valor);
}

static lp_aj_fila *que_abre(lp_aj_vista *v, lp_aj_tipo tipo, const char *nombre, lp_aj_pagina pagina)
{
    lp_aj_fila *f = fila(v, tipo, nombre);
    f->abre = pagina;
    return f;
}

static const struct {
    const char *nombre;
    lp_aj_icono icono;
} CASILLAS[LP_AJ_CASILLAS] = {
    { LP_AJ_T_RED, LP_AJ_I_RED },
    { LP_AJ_T_SISTEMA, LP_AJ_I_SISTEMA },
    { LP_AJ_T_ACCESIBILIDAD, LP_AJ_I_ACCESIBILIDAD },
    { LP_AJ_T_CUENTA, LP_AJ_I_CUENTA },
    { LP_AJ_T_PANTALLA, LP_AJ_I_PANTALLA },
    { LP_AJ_T_MANDO, LP_AJ_I_MANDO },
    { LP_PIEL_T_SONIDO, LP_AJ_I_SONIDO },
    { LP_AJ_T_NUBE, LP_AJ_I_NUBE },
};

static void portada(const lp_aj_datos *d, lp_aj_vista *v)
{
    v->titulo = lp_texto(LP_T_AJUSTES);
    for (int i = 0; i < LP_AJ_CASILLAS; i++)
        que_abre(v, LP_AJ_CASILLA, CASILLAS[i].nombre, (lp_aj_pagina)(LP_AJ_RED + i))->icono = CASILLAS[i].icono;
    que_abre(v, LP_AJ_ENLACE, lp_texto(LP_T_LICENCIAS), LP_AJ_LICENCIAS)->icono = LP_AJ_I_LICENCIAS;
    if (d->jugando) /* encima de una partida no se apaga nada */
        return;
    lp_aj_fila *f = fila(v, LP_AJ_ENLACE, LP_AJ_T_APAGAR);
    f->icono = LP_AJ_I_APAGAR;
    f->da = LP_AJ_APAGAR;
}

static void red(const lp_aj_datos *d, lp_aj_vista *v)
{
    que_abre(v, LP_AJ_ABRE, LP_AJ_T_ESTADO, LP_AJ_RED_ESTADO);
    if (d->jugando)
        return;
    lp_aj_fila *f = fila(v, LP_AJ_VALOR, LP_AJ_T_DIRECCION);
    f->da = LP_AJ_DIRECCION;
    lp_aj_copiar(f->valor, d->hay_pc ? d->pc_direccion : "");
}

static void red_estado(const lp_aj_datos *d, lp_aj_vista *v)
{
    v->titulo = LP_AJ_T_ESTADO;
    dato(v, LP_AJ_T_CONEXION, d->conexion);
    dato(v, LP_AJ_T_PC, d->hay_pc ? d->pc_nombre : LP_AJ_T_NINGUNO);
    if (d->hay_pc) {
        dato(v, LP_AJ_T_PC_ESTADO, como_esta(d->pc));
        dato(v, LP_AJ_T_DIRECCION, d->pc_direccion);
    }
}

static void sistema_info(const lp_aj_datos *d, lp_aj_vista *v)
{
    v->titulo = LP_AJ_T_INFORMACION;
    dato(v, LP_AJ_T_VERSION, d->version);
    dato(v, LP_AJ_T_IOS, d->sistema);
    dato(v, LP_AJ_T_MODELO, d->modelo);
    dato(v, LP_AJ_T_IP, d->ip);
}

/* Donde la fuente pone la cuenta y cerrar la sesión: aquí, a qué PC se está unido. */
static void cuenta_del_pc(const lp_aj_datos *d, lp_aj_vista *v)
{
    if (emparejado(d))
        lp_aj_copiar(que_abre(v, LP_AJ_VALOR, LP_AJ_T_PC_EMPAREJADO, LP_AJ_CUENTA_PC)->valor, d->pc_nombre);
    if (d->jugando) {
        v->mensaje = v->n == 0 ? LP_AJ_T_SIN_NINGUNO : NULL;
        return;
    }
    if (!emparejado(d)) {
        fila(v, LP_AJ_ABRE, LP_AJ_T_EMPAREJAR)->da = LP_AJ_EMPAREJAR;
        return;
    }
    fila(v, LP_AJ_ABRE, LP_AJ_T_EMPAREJAR_OTRO)->da = LP_AJ_EMPAREJAR_OTRO;
    fila(v, LP_AJ_ABRE, LP_AJ_T_OLVIDAR)->da = LP_AJ_OLVIDAR;
}

/* [APROX] Lo ha pedido el usuario y la fuente no lo tiene: solo sale si hay alguno oculto, detrás de lo demás. */
static void cuenta(const lp_aj_datos *d, lp_aj_vista *v)
{
    cuenta_del_pc(d, v);
    if (!d->jugando && d->ocultos_n > 0)
        snprintf(que_abre(v, LP_AJ_VALOR, LP_AJ_T_OCULTOS, LP_AJ_OCULTOS)->valor, LP_AJ_LARGO, "%zu", d->ocultos_n);
}

static void ocultos(const lp_aj_datos *d, lp_aj_vista *v)
{
    v->titulo = LP_AJ_T_OCULTOS;
    v->mensaje = d->ocultos_n == 0 ? LP_AJ_T_SIN_OCULTOS : NULL;
    for (size_t i = 0; i < d->ocultos_n && i < LP_AJ_FILAS; i++) {
        lp_aj_fila *f = fila(v, LP_AJ_VALOR, d->ocultos[i]);
        f->da = LP_AJ_MOSTRAR;
        lp_aj_copiar(f->valor, LP_AJ_T_MOSTRAR);
    }
}

static void cuenta_pc(const lp_aj_datos *d, lp_aj_vista *v)
{
    v->titulo = LP_AJ_T_PC_EMPAREJADO;
    if (!emparejado(d)) { /* se ha olvidado, o el PC ha dejado de aceptarlo, con esto a la vista */
        v->mensaje = LP_AJ_T_SIN_NINGUNO;
        return;
    }
    char cuantos[LP_AJ_LARGO] = "";
    if (d->de_nube > 0)
        snprintf(cuantos, sizeof cuantos, "%d", d->de_nube);
    dato(v, LP_AJ_T_PC_NOMBRE, d->pc_nombre);
    dato(v, LP_AJ_T_PC_ESTADO, como_esta(d->pc));
    dato(v, LP_AJ_T_NUBE_CUANTOS, cuantos);
}

static void mando(const lp_aj_datos *d, lp_aj_vista *v)
{
    if (d->mando[0] == '\0') {
        v->mensaje = LP_AJ_T_SIN_MANDO;
        return;
    }
    dato(v, LP_AJ_T_MANDO_NOMBRE, d->mando);
    dato(v, LP_AJ_T_BATERIA, d->mando_bateria);
    /* TEMPORAL: para saber cuál es cada botón del Backbone. Tres, porque cerrar el menú que abra uno ya es otro. */
    dato(v, LP_AJ_T_ULTIMO, d->botones[0][0] != '\0' ? d->botones[0] : LP_AJ_T_ULTIMO_NADA);
    dato(v, LP_AJ_T_ULTIMO_2, d->botones[1]);
    dato(v, LP_AJ_T_ULTIMO_3, d->botones[2]);
}

/* Cuántas filas hay antes de los juegos guardados. */
static size_t antes_de_los_guardados(const lp_aj_datos *d)
{
    return d->web_sitio[0] != '\0' ? 3 : 2;
}

/* Los que se abren en una web. Los que da el PC no se tocan aquí: van en la tabla de «PC emparejado». */
static void nube(const lp_aj_datos *d, lp_aj_vista *v)
{
    if (d->jugando) { /* encima del juego no se cambia nada, como con el PC */
        char cuantos[LP_AJ_LARGO];
        snprintf(cuantos, sizeof cuantos, "%zu", d->web_n);
        if (d->web_n > 0)
            dato(v, LP_AJ_T_WEB_GUARDADOS, cuantos);
        else
            v->mensaje = lp_texto(LP_T_SIN_NUBE);
        return;
    }
    fila(v, LP_AJ_ABRE, LP_AJ_T_WEB_ANADIR)->da = LP_AJ_WEB_ANADIR;
    fila(v, LP_AJ_ABRE, LP_AJ_T_WEB_PEGAR)->da = LP_AJ_WEB_PEGAR;
    if (d->web_sitio[0] != '\0') {
        lp_aj_fila *f = fila(v, LP_AJ_VALOR, LP_AJ_T_WEB_DIRECCION);
        f->da = LP_AJ_WEB_DIRECCION;
        lp_aj_copiar(f->valor, d->web_sitio);
    }
    for (size_t i = 0; i < d->web_n && i < LP_AJ_WEB; i++)
        que_abre(v, LP_AJ_ABRE, d->web[i], LP_AJ_NUBE_JUEGO);
    que_abre(v, LP_AJ_ABRE, LP_AJ_T_WEB_CUENTA, LP_AJ_NUBE_CUENTA);
    if (d->web_sitio[0] != '\0' || d->web_n > 0) { /* con uno pegado se puede haber entrado sin escribir ninguna */
        const bool dice = d->web_sesion != LP_AJ_SESION_SIN;
        lp_aj_fila *f = fila(v, dice ? LP_AJ_VALOR : LP_AJ_ABRE, LP_AJ_T_WEB_CERRAR);
        f->da = LP_AJ_WEB_CERRAR;
        if (dice)
            lp_aj_copiar(f->valor, d->web_sesion == LP_AJ_SESION_CERRADA ? LP_AJ_T_WEB_CERRADA : LP_AJ_T_WEB_CERRANDO);
    }
}

static void nube_juego(size_t cual, const lp_aj_datos *d, lp_aj_vista *v)
{
    v->titulo = LP_AJ_T_WEB_JUEGO;
    if (cual >= d->web_n) {
        v->mensaje = lp_texto(LP_T_SIN_NUBE);
        return;
    }
    lp_aj_fila *f = fila(v, LP_AJ_VALOR, LP_AJ_T_WEB_ABRIR);
    f->da = LP_AJ_WEB_ABRIR;
    lp_aj_copiar(f->valor, d->web[cual]);
    fila(v, LP_AJ_ABRE, LP_AJ_T_WEB_QUITAR)->da = LP_AJ_WEB_QUITAR;
}

/* Ni el correo ni la contraseña salen aquí: solo si los hay. */
static void nube_cuenta(const lp_aj_datos *d, lp_aj_vista *v)
{
    v->titulo = LP_AJ_T_WEB_CUENTA;
    v->nota = LP_AJ_T_WEB_CUENTA_ABAJO;
    lp_aj_fila *f = fila(v, LP_AJ_VALOR, LP_AJ_T_WEB_CORREO);
    f->da = LP_AJ_WEB_CORREO;
    lp_aj_copiar(f->valor, d->web_correo ? LP_AJ_T_WEB_HAY : LP_AJ_T_WEB_NO_HAY);
    f = fila(v, LP_AJ_VALOR, LP_AJ_T_WEB_CLAVE);
    f->da = LP_AJ_WEB_CLAVE;
    lp_aj_copiar(f->valor, d->web_clave ? LP_AJ_T_WEB_HAY_A : LP_AJ_T_WEB_NO_HAY);
    if (d->web_correo && d->web_clave) {
        f = fila(v, LP_AJ_VALOR, LP_AJ_T_WEB_ENTRAR);
        f->da = LP_AJ_WEB_ENTRAR;
        lp_aj_copiar(f->valor, d->web_entra ? LP_AJ_T_WEB_SI : LP_AJ_T_WEB_NO);
    }
    if (d->web_correo || d->web_clave)
        fila(v, LP_AJ_ABRE, LP_AJ_T_WEB_OLVIDAR)->da = LP_AJ_WEB_OLVIDAR;
}

/* El guardado de la página de arriba: la fila de «Juegos en la nube» por la que se entró. */
static size_t guardado(const lp_aj_estado *e, const lp_aj_datos *d)
{
    if (e->pila[e->n - 1].pagina != LP_AJ_NUBE_JUEGO)
        return LP_AJ_NINGUNA;
    const size_t foco = e->pila[e->n - 2].foco, antes = antes_de_los_guardados(d);
    return foco >= antes ? foco - antes : LP_AJ_NINGUNA;
}

static void pantalla(const lp_aj_datos *d, lp_aj_vista *v)
{
    v->titulo = LP_AJ_T_PANTALLA;
    fila(v, LP_AJ_BARRA, LP_AJ_T_BRILLO)->lleno = entre_0_y_1(d->brillo);
    lp_aj_fila *f = que_abre(v, LP_AJ_VALOR, LP_AJ_T_RESOLUCION, LP_AJ_RESOLUCION);
    snprintf(f->valor, sizeof f->valor, "%s", d->resolucion < d->resoluciones_n ? d->resoluciones[d->resolucion] : "-");
    en_imagenes(que_abre(v, LP_AJ_VALOR, LP_AJ_T_FLUIDEZ, LP_AJ_FLUIDEZ)->valor, d->fps);
    en_mbps(que_abre(v, LP_AJ_VALOR, LP_AJ_T_DATOS, LP_AJ_DATOS)->valor, d->kbps);
    if (d->jugando) /* lo que se elija es para cuando se vuelva a entrar: la misma frase que en «Resolución máxima» */
        v->nota = lp_texto(LP_T_RES_NOTA_REINICIAR);
}

static void lista(lp_aj_pagina pagina, const lp_aj_datos *d, lp_aj_vista *v)
{
    char nombre[LP_AJ_LARGO];

    if (pagina == LP_AJ_RESOLUCION) {
        v->titulo = LP_AJ_T_RESOLUCION;
        for (size_t i = 0; i < d->resoluciones_n; i++)
            fila(v, LP_AJ_OPCION, d->resoluciones[i])->puesto = i == d->resolucion;
    } else if (pagina == LP_AJ_FLUIDEZ) {
        v->titulo = LP_AJ_T_FLUIDEZ;
        for (size_t i = 0; i < d->fluideces_n; i++) {
            en_imagenes(nombre, d->fluideces[i]);
            fila(v, LP_AJ_OPCION, nombre)->puesto = i == cual_fluidez(d);
        }
    } else {
        v->titulo = LP_AJ_T_DATOS;
        for (size_t i = 0; i < lp_aj_cuantos_kbps; i++) {
            en_mbps(nombre, lp_aj_kbps[i]);
            fila(v, LP_AJ_OPCION, nombre)->puesto = i == cual_datos(d);
        }
    }
}

/* «cual»: en LP_AJ_NUBE_JUEGO, el guardado. */
static void poner_pagina(lp_aj_pagina pagina, size_t cual, const lp_aj_datos *d, lp_aj_vista *v)
{
    memset(v, 0, sizeof *v);
    v->pagina = pagina;
    v->foco = LP_AJ_NINGUNA;
    if (pagina >= LP_AJ_RED && pagina <= LP_AJ_NUBE)
        v->titulo = CASILLAS[pagina - LP_AJ_RED].nombre;
    switch (pagina) {
    case LP_AJ_PORTADA:   portada(d, v); break;
    case LP_AJ_RED:       red(d, v); break;
    case LP_AJ_SISTEMA:
        fila(v, LP_AJ_MENU, LP_AJ_T_SOFTWARE);
        que_abre(v, LP_AJ_ABRE, LP_AJ_T_INFORMACION, LP_AJ_SISTEMA_INFO);
        break;
    case LP_AJ_ACCESIBILIDAD: v->mensaje = LP_AJ_T_ACCESIBLE; break;
    case LP_AJ_CUENTA:    cuenta(d, v); break;
    case LP_AJ_PANTALLA:  pantalla(d, v); break;
    case LP_AJ_MANDO:     mando(d, v); break;
    case LP_AJ_SONIDO:    dato(v, LP_AJ_T_SALIDA, d->salida[0] != '\0' ? d->salida : LP_AJ_T_NINGUNA); break;
    case LP_AJ_NUBE:      nube(d, v); break;
    case LP_AJ_RED_ESTADO: red_estado(d, v); break;
    case LP_AJ_SISTEMA_INFO: sistema_info(d, v); break;
    case LP_AJ_CUENTA_PC: cuenta_pc(d, v); break;
    case LP_AJ_NUBE_JUEGO: nube_juego(cual, d, v); break;
    case LP_AJ_OCULTOS:   ocultos(d, v); break;
    case LP_AJ_NUBE_CUENTA: nube_cuenta(d, v); break;
    case LP_AJ_LICENCIAS: v->titulo = lp_texto(LP_T_LICENCIAS); break;
    default:              lista(pagina, d, v); break;
    }
}

static const char *const PREGUNTAS[][2] = {
    [LP_AJ_PREGUNTA_4K] = { LP_AJ_T_4K, LP_AJ_T_4K_EXPLICA },
    [LP_AJ_PREGUNTA_OLVIDAR] = { LP_AJ_T_OLVIDAR, LP_AJ_T_OLVIDAR_EXPLICA },
    [LP_AJ_PREGUNTA_WEB_QUITAR] = { LP_AJ_T_WEB_QUITAR, LP_AJ_T_WEB_QUITAR_EXPLICA },
    [LP_AJ_PREGUNTA_WEB_CERRAR] = { LP_AJ_T_WEB_CERRAR, LP_AJ_T_WEB_CERRAR_EXPLICA },
    [LP_AJ_PREGUNTA_WEB_OLVIDAR] = { LP_AJ_T_WEB_OLVIDAR, LP_AJ_T_WEB_OLVIDAR_EXPLICA },
};

void lp_aj_ver(const lp_aj_estado *e, const lp_aj_datos *d, lp_aj_vista *v)
{
    poner_pagina(e->pila[e->n - 1].pagina, guardado(e, d), d, v);
    if (v->n > 0 && v->filas[0].tipo != LP_AJ_DATO)
        v->foco = e->pila[e->n - 1].foco < v->n ? e->pila[e->n - 1].foco : v->n - 1;
    v->pregunta = e->pregunta != LP_AJ_SIN_PREGUNTA;
    if (v->pregunta) {
        v->foco_detras = v->foco;
        v->foco = LP_AJ_NINGUNA; /* el anillo de detrás desaparece */
        v->pregunta_titulo = v->pregunta_si = PREGUNTAS[e->pregunta][0];
        v->pregunta_texto = PREGUNTAS[e->pregunta][1];
        v->pregunta_no = lp_texto(LP_T_CANCELAR);
        v->foco_boton = e->foco_boton;
    }
}

void lp_aj_enfocar_guardado(lp_aj_estado *e, const lp_aj_datos *d, size_t indice)
{
    if (e->pila[e->n - 1].pagina == LP_AJ_NUBE && e->pregunta == LP_AJ_SIN_PREGUNTA && indice < d->web_n)
        e->pila[e->n - 1].foco = antes_de_los_guardados(d) + indice;
}

void lp_aj_ver_la_que_se_va(const lp_aj_estado *antes, const lp_aj_datos *d, lp_aj_vista *v)
{
    poner_pagina(antes->pila[antes->n - 1].pagina, guardado(antes, d), d, v);
}

static size_t marcada(const lp_aj_vista *v)
{
    for (size_t i = 0; i < v->n; i++)
        if (v->filas[i].tipo == LP_AJ_OPCION && v->filas[i].puesto)
            return i;
    return LP_AJ_NINGUNA;
}

bool lp_aj_marca_cambia(const lp_aj_vista *antes, const lp_aj_vista *se_va)
{
    const size_t nueva = marcada(se_va);
    return antes->pagina == se_va->pagina && !antes->pregunta && nueva != LP_AJ_NINGUNA && nueva != marcada(antes);
}

/* --- Lo que pasa --- */

lp_aj_estado lp_aj_empezar(void)
{
    return (lp_aj_estado){ .n = 1 }; /* la portada, en su primera casilla */
}

/* Una lista se abre con el foco en lo elegido. */
static size_t foco_de(lp_aj_pagina pagina, const lp_aj_datos *d)
{
    switch (pagina) {
    case LP_AJ_RESOLUCION: return d->resolucion < d->resoluciones_n ? d->resolucion : 0;
    case LP_AJ_FLUIDEZ:    return cual_fluidez(d) != LP_AJ_NINGUNA ? cual_fluidez(d) : 0;
    case LP_AJ_DATOS:      return lp_aj_kbps_cerca(d->kbps);
    default:               return 0;
    }
}

static lp_aj_orden abrir(lp_aj_estado *e, const lp_aj_datos *d, lp_aj_pagina pagina)
{
    if (e->n < LP_AJ_HONDO) {
        e->pila[e->n].pagina = pagina;
        e->pila[e->n].foco = foco_de(pagina, d);
        e->n++;
    }
    return (lp_aj_orden){ LP_AJ_NADA, 0, 0 };
}

static lp_aj_orden atras(lp_aj_estado *e)
{
    if (e->pregunta != LP_AJ_SIN_PREGUNTA) {
        e->pregunta = LP_AJ_SIN_PREGUNTA;
    } else if (e->n > 1) {
        e->n--;
    } else {
        return (lp_aj_orden){ LP_AJ_SALIR, 0, 0 };
    }
    return (lp_aj_orden){ LP_AJ_NADA, 0, 0 };
}

/* Elegir en una lista vuelve sola a la página. */
static lp_aj_orden elegir(lp_aj_estado *e, lp_aj_que que, size_t indice)
{
    e->pregunta = LP_AJ_SIN_PREGUNTA;
    e->n--;
    return (lp_aj_orden){ que, indice, 0 };
}

static lp_aj_orden preguntar(lp_aj_estado *e, lp_aj_pregunta que, size_t foco_boton)
{
    e->pregunta = que;
    e->foco_boton = foco_boton;
    return (lp_aj_orden){ LP_AJ_NADA, 0, 0 };
}

static lp_aj_orden contestar(lp_aj_estado *e, const lp_aj_datos *d)
{
    const lp_aj_pregunta que = e->pregunta;

    if (e->foco_boton != 0)
        return atras(e);
    if (que == LP_AJ_PREGUNTA_4K)
        return elegir(e, LP_AJ_PONER_RESOLUCION, e->pila[e->n - 1].foco);
    if (que == LP_AJ_PREGUNTA_WEB_QUITAR) {
        const size_t cual = guardado(e, d);
        return elegir(e, LP_AJ_WEB_QUITAR, cual); /* su página ya no es de nadie */
    }
    e->pregunta = LP_AJ_SIN_PREGUNTA;
    if (que == LP_AJ_PREGUNTA_WEB_CERRAR)
        return (lp_aj_orden){ LP_AJ_WEB_CERRAR, 0, 0 };
    if (que == LP_AJ_PREGUNTA_WEB_OLVIDAR) {
        e->pila[e->n - 1].foco = 0; /* «Borrar» ya no está */
        return (lp_aj_orden){ LP_AJ_WEB_OLVIDAR, 0, 0 };
    }
    e->pila[e->n - 1].foco = 0; /* la fila de olvidar ya no está */
    return (lp_aj_orden){ LP_AJ_OLVIDAR, 0, 0 };
}

static lp_aj_orden aceptar(lp_aj_estado *e, const lp_aj_datos *d)
{
    lp_aj_vista v;

    if (e->pregunta != LP_AJ_SIN_PREGUNTA)
        return contestar(e, d);
    lp_aj_ver(e, d, &v);
    if (v.foco == LP_AJ_NINGUNA)
        return (lp_aj_orden){ LP_AJ_NADA, 0, 0 };
    const lp_aj_fila *f = &v.filas[v.foco];
    if (f->tipo == LP_AJ_MENU) { /* pasa a la columna derecha */
        e->pila[e->n - 1].foco = v.foco + 1;
        return (lp_aj_orden){ LP_AJ_NADA, 0, 0 };
    }
    if (f->abre != LP_AJ_PORTADA)
        return abrir(e, d, f->abre);
    if (f->da == LP_AJ_OLVIDAR)
        return preguntar(e, LP_AJ_PREGUNTA_OLVIDAR, 1); /* en «Cancelar»: no tiene vuelta atrás */
    if (f->da == LP_AJ_WEB_QUITAR)
        return preguntar(e, LP_AJ_PREGUNTA_WEB_QUITAR, 1);
    if (f->da == LP_AJ_WEB_CERRAR && d->web_sesion == LP_AJ_SESION_CERRANDO)
        return (lp_aj_orden){ LP_AJ_NADA, 0, 0 };
    if (f->da == LP_AJ_WEB_CERRAR)
        return preguntar(e, LP_AJ_PREGUNTA_WEB_CERRAR, 1);
    if (f->da == LP_AJ_WEB_OLVIDAR)
        return preguntar(e, LP_AJ_PREGUNTA_WEB_OLVIDAR, 1);
    if (f->da != LP_AJ_NADA)
        return (lp_aj_orden){ f->da, f->da == LP_AJ_WEB_ABRIR ? guardado(e, d) : f->da == LP_AJ_MOSTRAR ? v.foco : 0, 0 };
    switch (v.pagina) {
    case LP_AJ_RESOLUCION:
        if (v.foco == d->de_4k && v.foco != d->resolucion)
            return preguntar(e, LP_AJ_PREGUNTA_4K, 0); /* como la fuente: en el de la derecha */
        return elegir(e, LP_AJ_PONER_RESOLUCION, v.foco);
    case LP_AJ_FLUIDEZ:
        return elegir(e, LP_AJ_PONER_FLUIDEZ, v.foco);
    case LP_AJ_DATOS:
        return elegir(e, LP_AJ_PONER_DATOS, v.foco);
    default:
        return (lp_aj_orden){ LP_AJ_NADA, 0, 0 };
    }
}

/* Las casillas, en dos columnas; bajando de las últimas, los enlaces, uno al lado del otro: cada columna al suyo. */
static size_t mover_en_la_portada(size_t foco, size_t n, lp_dir dir)
{
    if (foco >= LP_AJ_CASILLAS) { /* [APROX] y cada uno sube a la suya: los enlaces no se han visto con foco */
        const size_t primero = LP_AJ_CASILLAS;
        return dir == LP_DIR_ARRIBA ? foco - 2 : primero + lp_foco_mover(foco - primero, n - primero, n - primero, dir);
    }
    if (dir == LP_DIR_ABAJO && foco + 2 >= LP_AJ_CASILLAS)
        return foco + 2 < n ? foco + 2 : n - 1;
    return lp_foco_mover(foco, LP_AJ_CASILLAS, 2, dir);
}

/* «Sistema»: del menú de la izquierda a lo de la derecha y vuelta. */
static size_t mover_en_dos_columnas(size_t foco, lp_dir dir)
{
    return dir == LP_DIR_DERECHA ? 1 : dir == LP_DIR_IZQUIERDA ? 0 : foco;
}

lp_aj_orden lp_aj_pulsar(lp_aj_estado *e, const lp_aj_datos *d, lp_aj_boton boton)
{
    static const lp_dir direcciones[] = { LP_DIR_ARRIBA, LP_DIR_ABAJO, LP_DIR_IZQUIERDA, LP_DIR_DERECHA };
    lp_aj_vista v;
    size_t *foco = &e->pila[e->n - 1].foco;

    if (boton == LP_AJ_VOLVER)
        return atras(e);
    if (boton == LP_AJ_ACEPTAR)
        return aceptar(e, d);
    if (e->pregunta != LP_AJ_SIN_PREGUNTA) { /* los botones van de derecha a izquierda */
        if (boton == LP_AJ_IZQUIERDA)
            e->foco_boton = 1;
        else if (boton == LP_AJ_DERECHA)
            e->foco_boton = 0;
        return (lp_aj_orden){ LP_AJ_NADA, 0, 0 };
    }
    lp_aj_ver(e, d, &v);
    if (v.foco == LP_AJ_NINGUNA)
        return (lp_aj_orden){ LP_AJ_NADA, 0, 0 };
    if (v.filas[v.foco].tipo == LP_AJ_BARRA && (boton == LP_AJ_IZQUIERDA || boton == LP_AJ_DERECHA)) {
        return (lp_aj_orden){ LP_AJ_PONER_BRILLO, 0, lp_aj_brillo(d->brillo, boton == LP_AJ_DERECHA ? 1 : -1) };
    }
    *foco = v.pagina == LP_AJ_PORTADA   ? mover_en_la_portada(v.foco, v.n, direcciones[boton])
            : v.pagina == LP_AJ_SISTEMA ? mover_en_dos_columnas(v.foco, direcciones[boton])
                                        : lp_foco_mover(v.foco, v.n, 1, direcciones[boton]);
    return (lp_aj_orden){ LP_AJ_NADA, 0, 0 };
}

lp_aj_orden lp_aj_tocar(lp_aj_estado *e, const lp_aj_datos *d, size_t indice)
{
    lp_aj_vista v;

    if (e->pregunta != LP_AJ_SIN_PREGUNTA) {
        if (indice > 1)
            return (lp_aj_orden){ LP_AJ_NADA, 0, 0 };
        e->foco_boton = indice;
        return aceptar(e, d);
    }
    lp_aj_ver(e, d, &v);
    if (indice >= v.n)
        return (lp_aj_orden){ LP_AJ_NADA, 0, 0 };
    e->pila[e->n - 1].foco = indice;
    if (v.filas[indice].tipo == LP_AJ_MENU) /* con el dedo, lo suyo ya está a la derecha */
        return (lp_aj_orden){ LP_AJ_NADA, 0, 0 };
    return aceptar(e, d);
}
