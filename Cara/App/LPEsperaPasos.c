#include "LPEsperaPasos.h"

lp_ep_vista lp_ep_ver(lp_mn_estado e, bool hay, bool entrando, bool cerrando)
{
    lp_ep_vista v = { .capa = lp_mn_ver(e) };

    /* La ayuda del primer día es otro aviso, con lo mismo detrás. */
    if (e.fase == LP_MN_AVISO || e.fase == LP_MN_AYUDA) {
        v.escena = hay;
        v.aviso = hay && !cerrando;
        v.capa.opaca = !hay;
        v.capa.visible = !cerrando;
        return v;
    }
    /* Con imagen y el círculo ya abierto, no vuelve nunca. */
    if (e.imagen)
        v.escena = hay && entrando && (e.fase == LP_MN_JUGANDO || e.fase == LP_MN_AJUSTANDO || v.capa.tocar_fuera || v.capa.dialogo);
    else
        v.escena = hay && (e.fase == LP_MN_CONECTANDO || e.fase == LP_MN_AJUSTANDO || v.capa.tocar_fuera);
    if (!v.escena)
        return v;
    v.capa.opaca = false; /* el menú, con los anillos detrás */
    if (e.fase == LP_MN_CONECTANDO)
        v.capa.visible = false; /* el texto y «Cancelar» los lleva la escena */
    return v;
}

bool lp_ep_entra(lp_mn_estado antes, bool hay)
{
    return hay && !antes.imagen && antes.fase != LP_MN_AVISO && antes.fase != LP_MN_SALIENDO
        && !(antes.fase == LP_MN_CONECTANDO && antes.ayuda); /* la ayuda del primer día lo taparía */
}

bool lp_ep_sale(lp_mn_estado antes, bool hay)
{
    return hay && antes.imagen && antes.fase != LP_MN_AVISO && antes.fase != LP_MN_SALIENDO;
}

bool lp_ep_corta(lp_mn_estado antes, lp_mn_estado ahora, bool hay)
{
    return ahora.fase == LP_MN_AVISO && lp_ep_sale(antes, hay);
}
