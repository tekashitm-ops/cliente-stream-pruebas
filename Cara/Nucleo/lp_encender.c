#define _DEFAULT_SOURCE /* getaddrinfo con -std=c11 en Linux; Apple no lo mira */
#include "lp_encender.h"
#include "lp_textos.h"

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/* Textos propios, todos [TXT-trad]. Ninguno promete que el PC se encienda. */
#define TXT_A_TODOS  "Aviso enviado. Si el PC no arranca, enciéndelo a mano."
#define TXT_DIRECTO  "Quizá no le llegue el aviso. Si no arranca, enciéndelo a mano."
#define TXT_NO_SALE  "No se ha podido avisar al PC para que se encienda. Enciéndelo a mano y vuelve a intentarlo."
#define TXT_CALLADO  "El PC sigue sin contestar. Enciéndelo a mano y vuelve a intentarlo."

#define PUERTO_BASE 47989 /* el de fábrica: los de abajo se cuentan desde él */

static int cifra(char c)
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

bool lp_aviso_componer(const char *mac, uint8_t aviso[LP_AVISO_BYTES])
{
    uint8_t tarjeta[6];
    if (!mac)
        return false;
    for (size_t i = 0; i < sizeof tarjeta; i++) {
        if (i > 0 && (*mac == ':' || *mac == '-'))
            mac++;
        const int alta = cifra(mac[0]), baja = alta < 0 ? -1 : cifra(mac[1]);
        if (baja < 0)
            return false;
        tarjeta[i] = (uint8_t)(alta * 16 + baja);
        mac += 2;
    }
    if (*mac != '\0')
        return false;
    memset(aviso, 0xff, 6);
    for (size_t i = 1; i <= 16; i++)
        memcpy(aviso + 6 * i, tarjeta, sizeof tarjeta);
    return true;
}

bool lp_mandar_udp(const char *maquina, const uint16_t *puertos, size_t n, const uint8_t aviso[LP_AVISO_BYTES])
{
    struct addrinfo pista = { .ai_family = AF_UNSPEC, .ai_socktype = SOCK_DGRAM }, *hay = NULL;
    struct sockaddr_in todos = { .sin_family = AF_INET };
    struct addrinfo red = { .ai_family = AF_INET, .ai_addrlen = sizeof todos, .ai_addr = (struct sockaddr *)&todos };
    bool sale = false;

    todos.sin_addr.s_addr = htonl(INADDR_BROADCAST);
    if (maquina && getaddrinfo(maquina, NULL, &pista, &hay) != 0)
        return false;
    for (const struct addrinfo *a = maquina ? hay : &red; a != NULL; a = a->ai_next) {
        struct sockaddr_storage donde;
        const int si = 1, s = socket(a->ai_family, SOCK_DGRAM, IPPROTO_UDP);
        if (s < 0)
            continue;
        memset(&donde, 0, sizeof donde);
        memcpy(&donde, a->ai_addr, a->ai_addrlen);
        setsockopt(s, SOL_SOCKET, SO_BROADCAST, &si, sizeof si);
        for (size_t i = 0; i < n; i++) {
            if (a->ai_family == AF_INET6)
                ((struct sockaddr_in6 *)&donde)->sin6_port = htons(puertos[i]);
            else
                ((struct sockaddr_in *)&donde)->sin_port = htons(puertos[i]);
            if (sendto(s, aviso, LP_AVISO_BYTES, 0, (struct sockaddr *)&donde, a->ai_addrlen) == LP_AVISO_BYTES)
                sale = true;
        }
        close(s);
    }
    if (hay)
        freeaddrinfo(hay);
    return sale;
}

/* Los puertos del original: dos fijos y los que el PC tiene abiertos para jugar. */
static bool a_uno(const char *maquina, uint16_t base, lp_mandar mandar, const uint8_t aviso[LP_AVISO_BYTES])
{
    uint16_t puertos[] = { 9, 47009, 47998, 47999, 48000, 48002, 48010 };
    const size_t n = sizeof puertos / sizeof puertos[0];
    for (size_t i = 2; i < n; i++)
        puertos[i] = (uint16_t)(puertos[i] - PUERTO_BASE + base);
    return mandar(maquina, puertos, n, aviso);
}

lp_aviso lp_encender(const char *mac, const lp_destino *destinos, size_t n, lp_mandar mandar)
{
    uint8_t aviso[LP_AVISO_BYTES];
    if (!lp_aviso_componer(mac, aviso))
        return LP_AVISO_NO_SALE;
    const bool a_todos = a_uno(NULL, PUERTO_BASE, mandar, aviso);
    bool directo = false;
    for (size_t i = 0; i < n; i++)
        directo = a_uno(destinos[i].maquina, destinos[i].puerto, mandar, aviso) || directo;
    return a_todos ? LP_AVISO_A_TODOS : directo ? LP_AVISO_DIRECTO : LP_AVISO_NO_SALE;
}

const char *lp_encender_esperando(lp_aviso aviso)
{
    switch (aviso) {
    case LP_AVISO_A_TODOS: return TXT_A_TODOS;
    case LP_AVISO_DIRECTO: return TXT_DIRECTO;
    case LP_AVISO_NO_SALE: return TXT_NO_SALE;
    default:               return lp_texto(LP_T_PC_DESPERTANDO);
    }
}

const char *lp_encender_apagado(lp_aviso aviso)
{
    switch (aviso) {
    case LP_AVISO_NINGUNO: return lp_texto(LP_T_PC_APAGADO);
    case LP_AVISO_NO_SALE: return TXT_NO_SALE;
    default:               return TXT_CALLADO;
    }
}
