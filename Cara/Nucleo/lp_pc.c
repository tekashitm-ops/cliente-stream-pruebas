#include "lp_pc.h"

#include <string.h>

/* Lo que ocupa la dirección sin el puerto: «192.0.2.4:5», «[a::b]:5», «nombre». */
static size_t sin_puerto(const char *d)
{
    if (d[0] == '[') {
        const char *fin = strchr(d, ']');
        return fin ? (size_t)(fin - d) + 1 : strlen(d);
    }
    const char *dos = strchr(d, ':');
    /* Más de uno y sin corchetes: es una IPv6 sin puerto. */
    return dos && !strchr(dos + 1, ':') ? (size_t)(dos - d) : strlen(d);
}

static bool misma_maquina(const char *a, const char *b)
{
    if (!a || !b || !a[0] || !b[0])
        return false;
    size_t n = sin_puerto(a);
    return n == sin_puerto(b) && strncmp(a, b, n) == 0;
}

static bool comparten_direccion(const lp_candidato *a, const lp_candidato *b)
{
    for (size_t i = 0; i < LP_DIRECCIONES; i++)
        for (size_t j = 0; j < LP_DIRECCIONES; j++)
            if (misma_maquina(a->direcciones[i], b->direcciones[j]))
                return true;
    return false;
}

size_t lp_elegir_pc(const lp_candidato *pcs, size_t n)
{
    for (size_t r = 0; r < n; r++) {
        if (!pcs[r].recordado || pcs[r].apartado)
            continue;
        if (!pcs[r].apagado)
            return r;
        size_t otro = LP_NINGUN_PC;
        for (size_t i = 0; i < n; i++) {
            if (i == r || !pcs[i].encendido || pcs[i].olvidado || !comparten_direccion(&pcs[r], &pcs[i]))
                continue;
            if (otro == LP_NINGUN_PC || (pcs[i].emparejado && !pcs[otro].emparejado))
                otro = i;
        }
        return otro != LP_NINGUN_PC ? otro : r;
    }

    size_t mejor = LP_NINGUN_PC;
    int puntos = -1;
    bool otro = false;
    for (size_t i = 0; i < n; i++)
        otro = otro || pcs[i].apartado;
    for (size_t i = 0; i < n; i++) {
        if (pcs[i].apartado || (otro && pcs[i].emparejado && pcs[i].encendido))
            continue; /* ese ya se podría usar: se cambiaría a él sin haberlo pedido */
        int p = otro ? (pcs[i].encendido ? 4 : 0) + (pcs[i].olvidado ? 0 : 2) + (pcs[i].emparejado ? 0 : 1)
                     : (pcs[i].olvidado ? 0 : 4) + (pcs[i].emparejado ? 2 : 0) + (pcs[i].encendido ? 1 : 0);
        if (p > puntos) {
            puntos = p;
            mejor = i;
        }
    }
    return mejor;
}

size_t lp_pcs_a_la_vista(const lp_candidato *pcs, size_t n, size_t *cuales, size_t caben)
{
    size_t puestos = 0;

    for (int turno = 0; turno < 4; turno++) {
        for (size_t i = 0; i < n && puestos < caben; i++) {
            if (pcs[i].encendido && !pcs[i].apartado && (pcs[i].olvidado ? 2 : 0) + (pcs[i].emparejado ? 1 : 0) == turno)
                cuales[puestos++] = i;
        }
    }
    return puestos;
}

size_t lp_pc_de_direccion(const lp_candidato *pcs, size_t n, const char *direccion)
{
    size_t mejor = LP_NINGUN_PC;
    int puntos = 0;
    for (size_t i = 0; i < n; i++) {
        bool alguna = false;
        for (size_t j = 0; j < LP_DIRECCIONES; j++)
            alguna = alguna || misma_maquina(pcs[i].direcciones[j], direccion);
        if (!alguna)
            continue;
        /* Uno viejo puede tener apuntada la misma: manda el que contesta en ella. */
        int p = 1 + (pcs[i].encendido ? 2 : 0) + (misma_maquina(pcs[i].direcciones[0], direccion) ? 1 : 0);
        if (p > puntos) {
            puntos = p;
            mejor = i;
        }
    }
    return mejor;
}

lp_pc lp_como_esta(lp_dato encendido, lp_dato emparejado)
{
    if (encendido == LP_NO)
        return LP_PC_APAGADO;
    if (encendido == LP_NO_SE_SABE || emparejado == LP_NO_SE_SABE)
        return LP_PC_BUSCANDO;
    return emparejado == LP_SI ? LP_PC_LISTO : LP_PC_SIN_EMPAREJAR;
}

bool lp_mac_vale(const char *mac)
{
    return mac && strspn(mac, "0:") != strlen(mac);
}

#define CORTADA_POR_NOSOTROS (-999) /* NSURLErrorCancelled; su texto cambia con el idioma */

static bool es_de_http(long codigo)
{
    return codigo >= 100 && codigo < 1000;
}

lp_respuesta lp_leer_respuesta(long codigo, const char *mensaje)
{
    if (codigo == 200)
        return LP_R_BIEN;
    LPClave clave = lp_traducir_mensaje(mensaje);
    if (codigo == CORTADA_POR_NOSOTROS || clave == LP_T_ERR_CANCELADO)
        return LP_R_CORTADA;
    if (es_de_http(codigo))
        return LP_R_CONTESTA;
    return clave == LP_T_ERR_SEGURIDAD ? LP_R_OTRO_PC : LP_R_NADIE;
}

LPClave lp_error_respuesta(long codigo, const char *mensaje)
{
    lp_respuesta respuesta = lp_leer_respuesta(codigo, mensaje);
    if (respuesta == LP_R_BIEN)
        return LP_T_NINGUNO;
    if (respuesta == LP_R_CORTADA)
        return LP_T_ERR_CANCELADO;
    LPClave clave = lp_traducir_mensaje(mensaje);
    if (clave != LP_T_ERR_GENERICO)
        return clave;
    return es_de_http(codigo) ? LP_T_ERR_PC : LP_T_ERR_CONEXION;
}

#define EL_PC_DICE_NO "Pairing was declined by the target."
#define AL_MOMENTO 5.0 /* segundos: a mano no da tiempo a cancelarlo en el PC */

LPClave lp_error_emparejar(const char *mensaje, double segundos)
{
    if (mensaje && strcmp(mensaje, EL_PC_DICE_NO) == 0 && segundos >= 0 && segundos < AL_MOMENTO)
        return LP_T_ERR_EMPAREJANDO_YA;
    LPClave clave = lp_traducir_mensaje(mensaje);
    return clave == LP_T_ERR_GENERICO ? LP_T_ERR_EMPAREJAR : clave;
}

bool lp_toca_buscar(lp_busqueda b)
{
    return b.pedida && !b.emparejando && !b.jugando && !b.en_el_fondo;
}

bool lp_estado_caducado(double segundos)
{
    return segundos >= 10; /* abrir y cerrar el Centro de control no llega */
}

/* [APROX] Sin medir. Cada vez más espaciado: puede que el PC tarde en arreglarse. */
double lp_espera_lista(LPClave error, unsigned seguidos)
{
    if (error == LP_T_NINGUNO || error == LP_T_ERR_CANCELADO || error == LP_T_ERR_SIN_EMPAREJAR)
        return 0;
    return seguidos <= 1 ? 5 : seguidos == 2 ? 15 : 60;
}

uint32_t lp_entrada_al_dia(uint32_t numero, const char *nombre, const lp_juego_pc *lista, size_t n)
{
    uint32_t por_numero = 0, por_nombre = 0;
    bool hay = false;
    if (numero == 0)
        return 0;
    for (size_t i = 0; lista && i < n; i++) {
        const lp_juego_pc *j = &lista[i];
        if (j->numero == 0 || !j->nombre || !j->nombre[0])
            continue;
        hay = true;
        bool mismo = nombre && strcmp(nombre, j->nombre) == 0;
        if (j->numero == numero) {
            if (mismo)
                return numero;
            por_numero = numero;
        } else if (mismo && por_nombre == 0) {
            por_nombre = j->numero;
        }
    }
    if (!hay)
        return numero;
    return por_nombre != 0 ? por_nombre : por_numero;
}
