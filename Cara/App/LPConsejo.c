#include "LPConsejo.h"
#include "../Piel/lp_piel_consejos.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "lp_movimiento.h"

static const lp_dibujo DIBUJOS[LP_CONSEJOS] = { LP_PIEL_CONSEJO_1, LP_PIEL_CONSEJO_2, LP_PIEL_CONSEJO_3 };

/* Nuestras: las de la fuente hablan de botones que aquí no hay. Todas valen en el juego del PC y en la web (LPMenuPasos.c). */
static const char *const FRASES[LP_CONSEJOS] = {
    "Pulsa el botón naranja del Backbone para abrir el menú rápido.",
    "Puedes cambiar el brillo de la pantalla en el menú rápido.",
    "Desliza el dedo desde el borde izquierdo de la pantalla para abrir el menú rápido.",
};

/* [LEÍDO] el primero llega cerca de medio segundo después del primer anillo (docs/diseno/e2.md, 4). */
#define LLEGA_MS (500.0 - LP_CONECTANDO_INICIO_MS)

const char *lp_consejo_frase(int cual)
{
    return cual >= 0 && cual < LP_CONSEJOS ? FRASES[cual] : "";
}

static lp_pieza *nueva(lp_consejo *c, lp_pz_que que, double x, double y)
{
    lp_pieza *p = &c->piezas[c->n++];

    memset(p, 0, sizeof *p);
    p->que = que;
    p->x = x;
    p->y = y;
    p->alfa = 1;
    p->color = LP_PIEL_CONSEJO_COLOR;
    return p;
}

void lp_consejo_componer(int cual, double x, double y, lp_es_medidor medir, void *quien, lp_consejo *c)
{
    char renglones[LP_CONSEJO_RENGLONES][LP_ES_TEXTO], junto[LP_ES_TEXTO];
    int n = 0;

    c->n = 0;
    if (cual < 0 || cual >= LP_CONSEJOS)
        return;
    const lp_dibujo *d = &DIBUJOS[cual];
    lp_pieza *p = nueva(c, LP_PZ_DIBUJO, x + LP_PIEL_CONSEJO_X, y + LP_PIEL_CONSEJO_Y);
    p->dibujo = d;
    p->ancho = d->ancho;
    p->alto = d->alto;

    renglones[0][0] = '\0';
    for (const char *va = FRASES[cual]; *va != '\0';) {
        const size_t largo = strcspn(va, " "), cabe_hasta = sizeof junto - 1;
        size_t van = strlen(renglones[n]);
        if (largo > cabe_hasta)
            break;
        memcpy(junto, renglones[n], van);
        if (van > 0 && van < cabe_hasta)
            junto[van++] = ' ';
        const size_t entra = largo < cabe_hasta - van ? largo : cabe_hasta - van;
        memcpy(junto + van, va, entra);
        junto[van + entra] = '\0';
        const bool cabe = medir(quien, junto, LP_PIEL_CONSEJO_TEXTO_MAYUSCULA, LP_LETRA_GRUESA) <= LP_PIEL_CONSEJO_TEXTO_ANCHO;
        if (!cabe && renglones[n][0] != '\0' && n + 1 < LP_CONSEJO_RENGLONES) {
            n++;
            memcpy(renglones[n], va, largo);
            renglones[n][largo] = '\0';
        } else {
            memcpy(renglones[n], junto, sizeof junto);
        }
        va += largo;
        va += *va == ' ';
    }
    for (int i = 0; i <= n; i++) {
        const double medio = y + LP_PIEL_CONSEJO_TEXTO_CENTRO + (i - n / 2.0) * LP_PIEL_CONSEJO_TEXTO_LINEA;
        p = nueva(c, LP_PZ_TEXTO, x, medio + LP_PIEL_CONSEJO_TEXTO_MAYUSCULA / 2);
        memcpy(p->texto, renglones[i], sizeof renglones[i]);
        p->mayuscula = LP_PIEL_CONSEJO_TEXTO_MAYUSCULA;
        p->letra = LP_LETRA_GRUESA;
        p->ancla = 0;
    }
}

double lp_consejo_entra_dura(void)
{
    return LLEGA_MS + lp_conectando_consejo_entra();
}

double lp_consejo_entra(double ms)
{
    return ms > LLEGA_MS ? fmin(1, (ms - LLEGA_MS) / lp_conectando_consejo_entra()) : 0;
}

double lp_consejo_desde(void)
{
    return lp_conectando_consejo_quieto() - LP_CONECTANDO_INICIO_MS;
}

double lp_consejo_vuelta(void)
{
    return LP_CONSEJOS * lp_conectando_consejo_cada();
}

double lp_consejo_luz(int cual, double ms)
{
    const lp_conectando_mov m = lp_conectando_en(ms + LP_CONECTANDO_INICIO_MS);

    if (cual < 0 || cual >= LP_CONSEJOS || (int)(m.consejo % LP_CONSEJOS) != cual)
        return 0;
    return ms < lp_consejo_desde() ? lp_consejo_entra(ms) : m.consejo_luz;
}
