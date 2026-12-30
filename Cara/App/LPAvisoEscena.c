#include "LPAvisoEscena.h"
#include "../Piel/lp_piel_dialogo.h"
#include "../Piel/lp_piel_inicio.h"

#include <math.h>
#include <string.h>

#define DEDO 44.0 /* puntos de pantalla: lo mínimo para tocar sin fallar */

static lp_pieza *nueva(lp_av_escena *e, lp_pz_que que, double x, double y)
{
    lp_pieza *p = &e->piezas[e->n < LP_AV_PIEZAS ? e->n++ : LP_AV_PIEZAS - 1];

    memset(p, 0, sizeof *p);
    p->que = que;
    p->x = x;
    p->y = y;
    p->alfa = 1;
    return p;
}

static lp_pieza *caja(lp_av_escena *e, double x, double y, double ancho, double alto, double radio, uint32_t color)
{
    lp_pieza *p = nueva(e, LP_PZ_PASTILLA, x, y);

    p->ancho = ancho;
    p->alto = alto;
    p->radio = radio;
    p->color = color;
    return p;
}

/* «centro»: el de las mayúsculas. */
static void texto(lp_av_escena *e, const char *que, double x, double centro, double mayuscula, lp_es_letra letra, int ancla,
                  uint32_t color)
{
    lp_pieza *p = nueva(e, LP_PZ_TEXTO, x, centro + mayuscula / 2);

    strncpy(p->texto, que, LP_ES_TEXTO - 1);
    p->mayuscula = mayuscula;
    p->letra = letra;
    p->ancla = ancla;
    p->color = color;
}

/* Parte por los espacios. Devuelve cuántas líneas salen. */
static size_t partir(const char *que, double ancho, lp_es_medidor medir, void *quien, char lineas[LP_AV_LINEAS][LP_ES_TEXTO])
{
    size_t n = 0, llevo = 0;

    lineas[0][0] = '\0';
    while (*que != '\0') {
        const size_t palabra = strcspn(que, " ");
        char prueba[LP_ES_TEXTO];
        if (llevo + palabra + 2 > sizeof prueba)
            break;
        memcpy(prueba, lineas[n], llevo);
        const size_t junto = llevo > 0 ? llevo + 1 : 0;
        if (llevo > 0)
            prueba[llevo] = ' ';
        memcpy(prueba + junto, que, palabra);
        prueba[junto + palabra] = '\0';
        if (llevo > 0 && n + 1 < LP_AV_LINEAS && medir(quien, prueba, LP_PIEL_DIALOGO_TITULO_MAYUSCULA, LP_LETRA_FINA) > ancho) {
            n++;
            memcpy(lineas[n], que, palabra);
            lineas[n][palabra] = '\0';
            llevo = palabra;
        } else {
            memcpy(lineas[n], prueba, sizeof prueba);
            llevo = junto + palabra;
        }
        que += palabra;
        que += strspn(que, " ");
    }
    return n + 1;
}

size_t lp_av_lineas(const char *mensaje, lp_es_medidor medir, void *quien)
{
    char lineas[LP_AV_LINEAS][LP_ES_TEXTO];

    return partir(mensaje, LP_PIEL_DIALOGO_TEXTO_ANCHO, medir, quien, lineas);
}

lp_av_solo lp_av_sin_titulo(size_t lineas, double abajo)
{
    const double ultima = LP_PIEL_DIALOGO_SOLO_Y + abajo, sube = lineas > 1 ? (double)(lineas - 1) * LP_PIEL_DIALOGO_SOLO_LINEA : 0;

    return (lp_av_solo){ .franja = ultima - sube - LP_PIEL_DIALOGO_SOLO_SOBRE,
                         .base = ultima + LP_PIEL_DIALOGO_TITULO_MAYUSCULA / 2,
                         .linea = LP_PIEL_DIALOGO_SOLO_LINEA,
                         .ancho = LP_PIEL_DIALOGO_TEXTO_ANCHO,
                         .mayuscula = LP_PIEL_DIALOGO_TITULO_MAYUSCULA };
}

static void boton(lp_av_escena *e, const char *que, size_t i, bool foco, double x, double y, double puntos)
{
    const double ancho = LP_PIEL_DIALOGO_BOTON_ANCHO, alto = LP_PIEL_DIALOGO_BOTON_ALTO, s = LP_PIEL_FOCO_SEPARA;
    const double w = fmax(ancho, DEDO / puntos), h = fmax(alto, DEDO / puntos);
    const bool principal = i == 0;

    caja(e, x, y, ancho, alto, alto / 2, principal ? LP_PIEL_DIALOGO_BOTON_COLOR : LP_PIEL_DIALOGO_SEGUNDO_COLOR);
    texto(e, que, x + ancho / 2, y + alto / 2, LP_PIEL_DIALOGO_BOTON_MAYUSCULA, LP_LETRA_GRUESA, 0,
          principal ? LP_PIEL_DIALOGO_BOTON_LETRA : LP_PIEL_DIALOGO_SEGUNDO_LETRA);
    if (foco)
        e->foco = (lp_pieza){ .que = LP_PZ_PASTILLA, .x = x - s, .y = y - s, .ancho = ancho + 2 * s, .alto = alto + 2 * s,
                              .radio = alto / 2 + s, .grosor = LP_PIEL_FOCO_GROSOR, .color = LP_PIEL_FOCO_COLOR, .alfa = 1 };
    e->toques[e->toques_n++] =
        (lp_toque){ LP_TOCA_BOTON, i, x - (w - ancho) / 2, y - (h - alto) / 2, w, h, que, false };
}

void lp_av_componer(const lp_mn_vista *v, size_t foco, const lp_lienzo *l, double puntos, lp_es_medidor medir, void *quien,
                    lp_av_escena *e)
{
    static const uint32_t colores[3] = LP_PIEL_DIALOGO_COLORES;
    const lp_corrido c = lp_es_correr(l);
    const double x = LP_PIEL_DIALOGO_X + c.izquierda;
    const double derecha = LP_PIEL_DIALOGO_BOTON_X + LP_PIEL_DIALOGO_BOTON_ANCHO / 2 + c.derecha;
    const double y = LP_PIEL_DIALOGO_BOTON_Y - LP_PIEL_DIALOGO_BOTON_ALTO / 2 + c.abajo;
    char lineas[LP_AV_LINEAS][LP_ES_TEXTO];

    memset(e, 0, sizeof *e);
    e->velo = LP_PIEL_DIALOGO_VELO;
    /* Crece hacia arriba: la última línea no se mueve de encima de los botones. */
    const size_t n = partir(v->mensaje != NULL ? v->mensaje : "", fmin(LP_PIEL_DIALOGO_TEXTO_ANCHO, derecha - x), medir, quien,
                            lineas);
    const lp_av_solo solo = lp_av_sin_titulo(n, c.abajo);
    const double primera = solo.franja + LP_PIEL_DIALOGO_SOLO_SOBRE;
    e->franja = solo.franja;
    caja(e, 0, e->franja, l->ancho, l->alto - e->franja, 0, colores[0]);
    for (size_t i = 0; i < n; i++)
        texto(e, lineas[i], x, primera + (double)i * LP_PIEL_DIALOGO_SOLO_LINEA, LP_PIEL_DIALOGO_TITULO_MAYUSCULA, LP_LETRA_FINA,
              -1, 0xffffff);
    for (size_t i = 0; i < v->n && i < LP_AV_BOTONES; i++)
        boton(e, v->botones[i].titulo, i, i == foco,
              derecha - LP_PIEL_DIALOGO_BOTON_ANCHO - (double)i * (LP_PIEL_DIALOGO_BOTON_ANCHO + LP_PIEL_DIALOGO_BOTON_HUECO), y,
              puntos);
}

size_t lp_av_mover(size_t foco, size_t n, lp_dir direccion)
{
    if (direccion == LP_DIR_DERECHA)
        return foco > 0 ? foco - 1 : 0;
    return direccion == LP_DIR_IZQUIERDA && foco + 1 < n && foco + 1 < LP_AV_BOTONES ? foco + 1 : foco;
}
