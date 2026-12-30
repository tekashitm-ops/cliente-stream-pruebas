#include "lp_web.h"

#include <stdlib.h>
#include <string.h>

#define ESQUEMA "https"
#define TRAS "://"

static bool letra_o_cifra(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

static char minuscula(char c)
{
    return c >= 'A' && c <= 'Z' ? (char)(c + 'a' - 'A') : c;
}

static char mayuscula(char c)
{
    return c >= 'a' && c <= 'z' ? (char)(c + 'A' - 'a') : c;
}

/* Si los «n» primeros de «s» son «que», sin mirar mayúsculas. */
static bool igual(const char *s, size_t n, const char *que)
{
    if (strlen(que) != n)
        return false;
    for (size_t i = 0; i < n; i++)
        if (minuscula(s[i]) != que[i])
            return false;
    return true;
}

/* --- Partir una dirección --- */

typedef struct {
    const char *sitio;
    size_t sitio_n;
    const char *camino; /* desde «/», o el final */
    size_t camino_n;
    const char *busca;  /* detrás de «?», o NULL */
    size_t busca_n;
    const char *ruta; /* la de detrás de «#», si es otro camino («#/juego/…» o «#!/juego/…»): desde su «/»; o NULL */
    size_t ruta_n;
    const char *ruta_busca;
    size_t ruta_busca_n;
    bool ancla; /* detrás de «#» hay otra cosa */
} partes;

static bool sitio_bueno(const char *s, size_t n)
{
    size_t trozo = 0;
    bool punto = false, letra = false;

    if (n == 0 || n > 253)
        return false;
    for (size_t i = 0; i <= n; i++) {
        if (i == n || s[i] == '.') {
            if (trozo == 0 || trozo > 63 || s[i - 1] == '-')
                return false;
            punto = punto || i < n;
            trozo = 0;
        } else if (letra_o_cifra(s[i]) || (s[i] == '-' && trozo > 0)) {
            letra = letra || s[i] > '9';
            trozo++;
        } else {
            return false;
        }
    }
    return punto && letra; /* ni nombres sueltos de la red de casa ni números */
}

static size_t hasta(const char *s, size_t n, char que)
{
    size_t i = 0;
    while (i < n && s[i] != que)
        i++;
    return i;
}

/* Algunas webs ponen el juego en un camino detrás de «#». */
static void partir_ruta(const char *s, partes *p)
{
    const char *camino = s + (s[0] == '!' && s[1] == '/');
    const size_t n = strlen(camino);

    p->ancla = s[0] != '\0' && camino[0] != '/';
    if (camino[0] != '/' || n == 1)
        return;
    p->ruta = camino;
    p->ruta_n = hasta(camino, n, '?');
    if (p->ruta_n < n) {
        p->ruta_busca = camino + p->ruta_n + 1;
        p->ruta_busca_n = n - p->ruta_n - 1;
    }
}

/* Lo que va detrás del esquema. Sin usuario ni puerto: una web de juegos no los lleva. */
static lp_wb_fin partir(const char *s, partes *p)
{
    for (const char *c = s; *c != '\0'; c++)
        if (*c <= ' ' || *c > '~' || strchr("\"<>\\^`{|}", *c) != NULL)
            return LP_WB_NO_ES;
    *p = (partes){ .sitio = s };
    p->sitio_n = strcspn(s, "/?#");
    if (!sitio_bueno(p->sitio, p->sitio_n))
        return LP_WB_NO_ES;
    p->camino = s + p->sitio_n;
    p->camino_n = strcspn(p->camino, "?#");
    const char *resto = p->camino + p->camino_n;
    if (*resto == '?') {
        p->busca = resto + 1;
        p->busca_n = strcspn(p->busca, "#");
        resto = p->busca + p->busca_n;
    }
    if (*resto == '#')
        partir_ruta(resto + 1, p);
    return LP_WB_BIEN;
}

/* --- Lo que no se guarda --- */

/* «login», «login-v2» y «oauth2.srf», pero no una palabra más larga que empiece igual. */
static bool empieza(const char *s, size_t n, const char *que)
{
    const size_t m = strlen(que);
    return n >= m && igual(s, m, que) && (n == m || !((s[m] >= 'a' && s[m] <= 'z') || (s[m] >= 'A' && s[m] <= 'Z')));
}

static bool de_cuenta(const char *s, size_t n)
{
    static const char *const delante[] = {
        "login", "log-in", "log_in", "logout", "log-out", "log_out", "signin", "sign-in", "sign_in", "signout", "sign-out",
        "sign_out", "signup", "sign-up", "sign_up", "oauth", "magic-link", "magic_link", "magiclink", "reset-password",
        "reset_password", "forgot-password", "verify-email", "my-account", "my_account", "myaccount", "mi-cuenta", "mi_cuenta",
        "micuenta", "iniciar-sesion", "iniciar_sesion", "cerrar-sesion",
    };
    static const char *const enteros[] = {
        "auth", "sso", "account", "accounts", "identity", "callback", "session", "sessions", "token", "password", "register",
        "authorize", "saml", "sid", "otp", "mfa", "2fa", "verify", "confirm", "invite", "user", "users", "profile", "profiles",
        "cuenta", "cuentas", "usuario", "usuarios", "perfil", "sesion", "acceder", "registro", "registrarse", "verificar",
        "confirmar",
    };
    for (size_t i = 0; i < sizeof delante / sizeof delante[0]; i++)
        if (empieza(s, n, delante[i]))
            return true;
    for (size_t i = 0; i < sizeof enteros / sizeof enteros[0]; i++)
        if (igual(s, n, enteros[i]))
            return true;
    return false;
}

static bool sitio_de_cuenta(const char *s, size_t n)
{
    return de_cuenta(s, n) || igual(s, n, "id") || igual(s, n, "idp");
}

/* Una clave de sesión es larga y mezcla letras y cifras. Un identificador de juego, con sus guiones, no pasa de 36, y un
 * nombre los lleva. Una letra escrita con «%» no cuenta como cifra. */
static bool parece_clave(const char *s, size_t n)
{
    size_t seguidos = 0, letras = 0, cifras = 0;
    for (size_t i = 0; i < n; i++) {
        if (s[i] == '-') {
            seguidos = letras = cifras = 0;
            continue;
        }
        seguidos++;
        if (s[i] == '%' && i + 2 < n) {
            i += 2;
        } else if (s[i] >= '0' && s[i] <= '9') {
            cifras++;
        } else if (letra_o_cifra(s[i])) {
            letras++;
        }
        if (seguidos > 40 || (seguidos >= 24 && letras >= 4 && cifras >= 4))
            return true;
    }
    return n > 120;
}

/* «clave=valor» o un correo, también escritos con «%». */
static bool lleva_datos(const char *s, size_t n)
{
    for (size_t i = 0; i < n; i++)
        if (s[i] == '=' || s[i] == '@' ||
            (n - i >= 3 && (igual(s + i, 3, "%3d") || strncmp(s + i, "%40", 3) == 0)))
            return true;
    return false;
}

static bool no_se_guarda(const char *s, size_t n)
{
    n = hasta(s, n, ';'); /* lo de detrás se quita (camino_limpio) */
    return de_cuenta(s, n) || parece_clave(s, n) || lleva_datos(s, n);
}

/* Cada trozo de «s» separado por «entre». */
static bool alguno(const char *s, size_t n, char entre, bool (*es)(const char *, size_t))
{
    for (size_t i = 0, desde = 0; i <= n; i++) {
        if (i < n && s[i] != entre)
            continue;
        if (es(s + desde, i - desde))
            return true;
        desde = i + 1;
    }
    return false;
}

/* Un juego que va detrás de «?». Lo demás de ahí se quita. «flojo»: el nombre «id», que puede ser de cualquier cosa. */
static bool es_el_juego(const char *clave, size_t n, const char *valor, size_t m, bool flojo)
{
    static const char *const nombres[] = { "game-id", "game_id", "gameid", "game", "title-id", "title_id", "titleid", "app-id",
                                           "app_id", "appid" };
    bool si = flojo && igual(clave, n, "id") && !parece_clave(valor, m);
    for (size_t i = 0; !flojo && i < sizeof nombres / sizeof nombres[0]; i++)
        si = si || igual(clave, n, nombres[i]);
    if (!si || m == 0 || m > 40)
        return false;
    for (size_t i = 0; i < m; i++)
        if (!letra_o_cifra(valor[i]) && valor[i] != '-' && valor[i] != '_')
            return false;
    return true;
}

typedef struct {
    char *fin;
    size_t n;
    bool cabe;
} hilo;

static void echar(hilo *h, const char *que, size_t n)
{
    if (!h->cabe || n >= LP_WB_DIR - h->n) {
        h->cabe = false;
        return;
    }
    memcpy(h->fin + h->n, que, n);
    h->n += n;
    h->fin[h->n] = '\0';
}

/* «;» en un camino es donde algunas webs ponen la sesión. */
static void camino_limpio(hilo *h, const char *s, size_t n)
{
    for (size_t i = 0; i < n;) {
        const size_t bueno = hasta(s + i, n - i, ';');
        echar(h, s + i, bueno);
        i += bueno;
        i += hasta(s + i, n - i, '/');
    }
}

/* De lo de detrás de «?», solo cuál es el juego. Verdadero si se ha quitado algo. */
static bool busca_limpia(hilo *h, const char *s, size_t n)
{
    for (int flojo = 0; s != NULL && flojo < 2; flojo++) {
        for (size_t i = 0; i < n;) {
            const char *par = s + i;
            const size_t largo = hasta(par, n - i, '&'), clave = hasta(par, largo, '=');
            if (clave < largo && es_el_juego(par, clave, par + clave + 1, largo - clave - 1, flojo == 1)) {
                echar(h, "?", 1);
                echar(h, par, largo);
                return largo < n;
            }
            i += largo + 1;
        }
    }
    return s != NULL && n > 0;
}

/* «quitado»: si detrás de «?» o de «#» había algo que no queda. */
static lp_wb_fin reducir(const partes *p, char fin[LP_WB_DIR], bool *quitado)
{
    hilo h = { fin, 0, true };
    char sitio[256];

    fin[0] = '\0';
    *quitado = p->ancla;
    if (alguno(p->sitio, p->sitio_n, '.', sitio_de_cuenta) || alguno(p->camino, p->camino_n, '/', no_se_guarda) ||
        (p->ruta != NULL && alguno(p->ruta, p->ruta_n, '/', no_se_guarda)))
        return LP_WB_DE_ENTRAR;
    for (size_t i = 0; i < p->sitio_n; i++)
        sitio[i] = minuscula(p->sitio[i]);
    echar(&h, ESQUEMA, strlen(ESQUEMA));
    echar(&h, TRAS, strlen(TRAS));
    echar(&h, sitio, p->sitio_n);
    if (p->camino_n == 0)
        echar(&h, "/", 1);
    camino_limpio(&h, p->camino, p->camino_n);
    *quitado = busca_limpia(&h, p->busca, p->busca_n) || *quitado;
    if (p->ruta != NULL) {
        echar(&h, p->ruta[-1] == '!' ? "#!" : "#", p->ruta[-1] == '!' ? 2 : 1);
        camino_limpio(&h, p->ruta, p->ruta_n);
        *quitado = busca_limpia(&h, p->ruta_busca, p->ruta_busca_n) || *quitado;
    }
    if (!h.cabe) {
        fin[0] = '\0';
        return LP_WB_NO_ES;
    }
    return LP_WB_BIEN;
}

/* Lo que va detrás de «https://», o NULL si no empieza así. */
static const char *tras_esquema(const char *s)
{
    const size_t n = strlen(ESQUEMA);
    if (s == NULL || strlen(s) < n || !igual(s, n, ESQUEMA) || strncmp(s + n, TRAS, strlen(TRAS)) != 0)
        return NULL;
    return s + n + strlen(TRAS);
}

static lp_wb_fin guardable(const char *direccion, char fin[LP_WB_DIR], bool *quitado)
{
    const char *resto = tras_esquema(direccion);
    partes p;

    fin[0] = '\0';
    if (resto == NULL)
        return direccion != NULL && strstr(direccion, TRAS) != NULL ? LP_WB_SIN_CIFRAR : LP_WB_NO_ES;
    const lp_wb_fin como = partir(resto, &p);
    return como == LP_WB_BIEN ? reducir(&p, fin, quitado) : como;
}

lp_wb_fin lp_wb_guardable(const char *direccion, char fin[LP_WB_DIR])
{
    bool quitado;
    return guardable(direccion, fin, &quitado);
}

lp_wb_fin lp_wb_escrita(const char *texto, char fin[LP_WB_DIR])
{
    char entera[LP_WB_DIR];
    hilo h = { entera, 0, true };

    fin[0] = entera[0] = '\0';
    if (texto == NULL)
        return LP_WB_NO_ES;
    while (*texto == ' ')
        texto++;
    size_t n = strlen(texto);
    while (n > 0 && texto[n - 1] == ' ')
        n--;
    if (strstr(texto, TRAS) == NULL) {
        echar(&h, ESQUEMA, strlen(ESQUEMA));
        echar(&h, TRAS, strlen(TRAS));
    }
    echar(&h, texto, n);
    return h.cabe ? lp_wb_guardable(entera, fin) : LP_WB_NO_ES;
}

bool lp_wb_se_abre(const char *direccion, bool principal)
{
    /* Trozos que la propia página monta sin pedir nada a nadie. */
    static const char *const dentro[] = { "about:blank", "about:srcdoc", "blob:", "data:" };

    if (direccion == NULL)
        return false;
    if (tras_esquema(direccion) != NULL)
        return true;
    for (size_t i = 0; !principal && i < sizeof dentro / sizeof dentro[0]; i++)
        if (strncmp(direccion, dentro[i], strlen(dentro[i])) == 0)
            return true;
    return false;
}

static bool sin_cifrar(const char *direccion)
{
    const size_t n = strlen(ESQUEMA) - 1; /* sin la «s» */

    for (size_t i = 0; i < n; i++)
        if (direccion == NULL || minuscula(direccion[i]) != ESQUEMA[i])
            return false;
    return strncmp(direccion + n, TRAS, strlen(TRAS)) == 0;
}

static bool misma_web(const char *una, const char *otra)
{
    const char *a = una != NULL ? tras_esquema(una) : NULL, *b = otra != NULL ? tras_esquema(otra) : NULL;

    if (a == NULL || b == NULL)
        return false;
    const size_t n = strcspn(a, "/?#");
    if (n != strcspn(b, "/?#"))
        return false;
    for (size_t i = 0; i < n; i++)
        if (minuscula(a[i]) != minuscula(b[i]))
            return false;
    return true;
}

lp_wb_que lp_wb_a_donde(const lp_wb_ida *ida)
{
    if (ida->descarga)
        return LP_WB_CORTAR;
    if (ida->vacia)
        return LP_WB_IR;
    if (!lp_wb_se_abre(ida->direccion, ida->principal))
        return ida->principal && sin_cifrar(ida->direccion) ? LP_WB_CORTAR_Y_DECIR : LP_WB_CORTAR;
    return ida->enlace && ida->principal && !ida->nueva && !misma_web(ida->direccion, ida->desde) ? LP_WB_IR_DENTRO : LP_WB_IR;
}

bool lp_wb_otra_vez(unsigned *seguidas, double hace, double juntas)
{
    *seguidas = hace < juntas ? *seguidas + 1 : 0;
    if (*seguidas < LP_WB_SEGUIDAS)
        return false;
    *seguidas = 0;
    return true;
}

/* --- Nombres --- */

/* Corta sin partir una letra y quita los espacios de los lados. */
static void copiar(char *fin, size_t cabe, const char *que, size_t n)
{
    while (n > 0 && (unsigned char)*que <= ' ') {
        que++;
        n--;
    }
    if (n >= cabe) {
        n = cabe - 1;
        while (n > 0 && ((unsigned char)que[n] & 0xc0) == 0x80)
            n--;
    }
    while (n > 0 && (unsigned char)que[n - 1] <= ' ')
        n--;
    if (n > 0)
        memcpy(fin, que, n);
    fin[n] = '\0';
    for (size_t i = 0; i < n; i++)
        if ((unsigned char)fin[i] < ' ')
            fin[i] = ' ';
}

/* Cuántos de los «cabe» primeros se pueden coger sin partir una letra. */
static size_t enteras(const char *s, size_t cabe)
{
    while (cabe > 0 && ((unsigned char)s[cabe] & 0xc0) == 0x80)
        cabe--;
    return cabe;
}

void lp_wb_dicho(const char *que, char fin[LP_WB_DICHO])
{
    static const char puntos[] = "…";
    const size_t p = sizeof puntos - 1;
    size_t n = 0;

    for (const unsigned char *c = (const unsigned char *)(que != NULL ? que : ""); *c != '\0';) {
        size_t palabra = 0;
        while (*c != '\0' && (*c <= ' ' || *c == 0x7f))
            c++;
        while (c[palabra] > ' ' && c[palabra] != 0x7f)
            palabra++;
        if (palabra == 0)
            break;
        const bool larga = palabra > LP_WB_PALABRA;
        const size_t cojo = larga ? enteras((const char *)c, LP_WB_PALABRA) : palabra, hueco = n > 0;
        if (n + hueco + cojo + p + (larga ? p : 0) >= LP_WB_DICHO) {
            memcpy(fin + n, puntos, p);
            n += p;
            break;
        }
        if (hueco)
            fin[n++] = ' ';
        memcpy(fin + n, c, cojo);
        n += cojo;
        if (larga) {
            memcpy(fin + n, puntos, p);
            n += p;
        }
        c += palabra;
    }
    fin[n] = '\0';
}

void lp_wb_sitio(const char *direccion, char fin[LP_WB_NOMBRE])
{
    const char *resto = tras_esquema(direccion);

    fin[0] = '\0';
    if (resto == NULL)
        return;
    if (strncmp(resto, "www", 3) == 0 && resto[3] == '.')
        resto += 4;
    copiar(fin, LP_WB_NOMBRE, resto, strcspn(resto, "/?#"));
}

void lp_wb_para_escribir(const char *direccion, char fin[LP_WB_DIR])
{
    const char *resto = tras_esquema(direccion);

    fin[0] = '\0';
    if (resto == NULL)
        return;
    size_t n = strlen(resto);
    if (n > 0 && hasta(resto, n, '/') == n - 1)
        n--; /* la portada a secas */
    copiar(fin, LP_WB_DIR, resto, n);
}

/* El siguiente trozo del camino, y luego los del de detrás de «#». Se empieza en «https://…» ya reducida. */
static bool trozo_de(const char **c, const char **trozo, size_t *n)
{
    while (**c != '\0') {
        if (**c == '?') {
            *c += strcspn(*c, "#");
        } else if (*(*c)++ == '/') {
            *trozo = *c;
            *n = strcspn(*c, "/?#");
            *c += *n;
            if (*n > 0)
                return true;
        }
    }
    return false;
}

static const char *camino_de(const char *guardable)
{
    const char *resto = tras_esquema(guardable);
    return resto != NULL ? resto + strcspn(resto, "/?#") : "";
}

typedef enum { T_IDIOMA, T_PALABRA, T_NOMBRE, T_CODIGO } clase;

static clase clase_de(const char *s, size_t n)
{
    size_t cifras = 0, guiones = 0;
    bool raro = false;

    if (n == 2 || (n == 5 && (s[2] == '-' || s[2] == '_')))
        return T_IDIOMA; /* «es» y «es-es» */
    for (size_t i = 0; i < n; i++) {
        cifras += s[i] >= '0' && s[i] <= '9';
        guiones += s[i] == '-';
        raro = raro || (!letra_o_cifra(s[i]) && s[i] != '-');
    }
    if (raro)
        return T_PALABRA;
    if (guiones > 0 && n > 5 && cifras * 4 < n)
        return T_NOMBRE;
    return n >= 4 && cifras >= 2 ? T_CODIGO : T_PALABRA;
}

bool lp_wb_ofrece(const lp_wb_lista *l, const char *direccion, const char *primera, char fin[LP_WB_DIR])
{
    bool quitado;
    const char *trozo;
    size_t n, palabras = 0;

    if (guardable(direccion, fin, &quitado) != LP_WB_BIEN)
        return false;
    const char *c = camino_de(fin);
    bool juego = strchr(c, '?') != NULL;
    while (trozo_de(&c, &trozo, &n)) {
        const clase que = clase_de(trozo, n);
        juego = juego || que == T_NOMBRE || que == T_CODIGO;
        palabras += que != T_IDIOMA;
    }
    if (juego)
        return true;
    /* Lo que decía cuál era se ha quitado: se guardaría otra página. */
    if (quitado && palabras < 2)
        return false;
    return strcmp(fin, l->portada) != 0 && (primera == NULL || strcmp(fin, primera) != 0);
}

static void sin_la_web(char fin[LP_WB_NOMBRE], const char *titulo)
{
    const char *raya = strstr(titulo, " | ");
    copiar(fin, LP_WB_NOMBRE, titulo, raya != NULL ? (size_t)(raya - titulo) : strlen(titulo));
}

/* De «/algo/circuito-nueve/9ABC123», «Circuito nueve»: el último trozo con dos palabras o más y sin pinta de código. */
static void por_la_direccion(char fin[LP_WB_NOMBRE], const char *guardable)
{
    const char *c = camino_de(guardable), *trozo;
    size_t n;

    fin[0] = '\0';
    while (trozo_de(&c, &trozo, &n)) {
        if (clase_de(trozo, n) != T_NOMBRE)
            continue;
        copiar(fin, LP_WB_NOMBRE, trozo, n);
        for (char *p = fin; *p != '\0'; p++)
            if (*p == '-')
                *p = ' ';
        if (fin[0] >= 'a' && fin[0] <= 'z')
            fin[0] = (char)(fin[0] - 'a' + 'A');
    }
}

/* Más exigente que lp_wb_ofrece: aquí nadie está viendo la página. */
static bool es_de_un_juego(const char *guardable)
{
    char otra[LP_WB_DIR];
    const char *c = camino_de(guardable), *trozo;
    size_t n, palabras = 0;

    const char *cual = strchr(c, '?'); /* «id» a secas puede ser de cualquier cosa */
    if ((cual != NULL && !(strlen(cual) > 3 && igual(cual + 1, 3, "id="))) || lp_wb_de_lanzar(guardable, otra) || lp_wb_de_ficha(guardable, otra))
        return true;
    while (trozo_de(&c, &trozo, &n)) {
        const clase que = clase_de(trozo, n);
        if (que == T_CODIGO || (que == T_NOMBRE && palabras > 0))
            return true;
        palabras += que != T_IDIOMA;
    }
    return false;
}

lp_wb_pegado lp_wb_pegar(const char *texto, char fin[LP_WB_DIR])
{
    lp_wb_fin como;

    fin[0] = '\0';
    if (texto == NULL || texto[strspn(texto, " \t\r\n")] == '\0')
        return LP_WB_P_VACIO;
    const char *desde = strstr(texto, TRAS);
    if (desde == NULL) {
        texto += strspn(texto, " \t\r\n");
        char sola[LP_WB_DIR] = "";
        const size_t n = strcspn(texto, " \t\r\n");
        if (n >= sizeof sola || texto[n + strspn(texto + n, " \t\r\n")] != '\0')
            return LP_WB_P_NO_ES; /* varias palabras */
        memcpy(sola, texto, n);
        como = lp_wb_escrita(sola, fin);
    } else {
        while (desde > texto && letra_o_cifra(desde[-1]))
            desde--;
        const size_t n = strcspn(desde, " \t\r\n");
        char *sola = malloc(n + 1); /* con lo que las webs le cuelgan, puede medir cualquier cosa */
        if (sola == NULL)
            return LP_WB_P_NO_ES;
        memcpy(sola, desde, n);
        sola[n] = '\0';
        como = lp_wb_guardable(sola, fin);
        free(sola);
    }
    if (como != LP_WB_BIEN)
        return como == LP_WB_SIN_CIFRAR ? LP_WB_P_SIN_CIFRAR : como == LP_WB_DE_ENTRAR ? LP_WB_P_DE_ENTRAR : LP_WB_P_NO_ES;
    return es_de_un_juego(fin) ? LP_WB_P_JUEGO : LP_WB_P_OTRA;
}

lp_wb_pegado lp_wb_ante(const char *portada, lp_wb_pegado que, const char *fin)
{
    return que == LP_WB_P_OTRA && portada[0] != '\0' && strcmp(portada, fin) != 0 ? LP_WB_P_CAMBIA : que;
}

static bool cogido(const lp_wb_lista *l, const char *nombre)
{
    for (size_t i = 0; i < l->n; i++)
        if (strcmp(l->juegos[i].nombre, nombre) == 0)
            return true;
    return false;
}

void lp_wb_nombre(const lp_wb_lista *l, const char *titulo, const char *titulo_portada, const char *guardable,
                  char fin[LP_WB_NOMBRE])
{
    char portada[LP_WB_NOMBRE] = "", otro[LP_WB_NOMBRE] = "";

    sin_la_web(fin, titulo != NULL ? titulo : "");
    if (titulo_portada != NULL)
        sin_la_web(portada, titulo_portada);
    if (fin[0] != '\0' && strcmp(fin, portada) != 0 && !cogido(l, fin))
        return;
    por_la_direccion(otro, guardable);
    if (otro[0] != '\0')
        memcpy(fin, otro, sizeof otro);
    else if (fin[0] == '\0')
        lp_wb_sitio(guardable, fin);
}

/* --- Entrar directo --- */

/* El código de un juego en las webs comprobadas: doce, en mayúsculas, con alguna letra; hay algunos sin ninguna cifra. */
static bool es_codigo(const char *s, size_t n)
{
    size_t cifras = 0;
    for (size_t i = 0; i < n; i++) {
        if (!letra_o_cifra(s[i]) || s[i] != mayuscula(s[i]))
            return false;
        cifras += s[i] >= '0' && s[i] <= '9';
    }
    return n == LP_WB_CODIGO - 1 && cifras < n;
}

static const struct {
    const char *ficha, *lanzar;
    bool codigo_delante; /* «…/CÓDIGO/nombre», y no «…/nombre/CÓDIGO» */
    bool escaparate;     /* la de comprarlo: solo de ida, y detrás puede llevar qué edición («/0010») */
} PARES[] = {
    { "/play/games/", "/play/launch/", false, false },
    { "/products/", "/stream/", true, false },
    { "/games/store/", "/play/launch/", false, true },
};

static bool cuatro_cifras(const char *s)
{
    return strspn(s, "0123456789") == 4 && (s[4] == '\0' || strcmp(s + 4, "/") == 0);
}

static bool cambiar(const char *guardable, bool a_lanzar, char fin[LP_WB_DIR])
{
    hilo h = { fin, 0, true };
    const char *camino = camino_de(guardable);

    fin[0] = '\0';
    if (camino[0] == '/' && strpbrk(camino, "?#") == NULL) {
        const size_t trozo = strcspn(camino + 1, "/");
        const char *resto = camino + (clase_de(camino + 1, trozo) == T_IDIOMA ? trozo + 1 : 0);
        for (size_t i = 0; i < sizeof PARES / sizeof PARES[0]; i++) {
            const char *de = a_lanzar ? PARES[i].ficha : PARES[i].lanzar, *a = a_lanzar ? PARES[i].lanzar : PARES[i].ficha;
            if (strncmp(resto, de, strlen(de)) != 0 ||
                (PARES[i].escaparate && !a_lanzar))
                continue;
            const char *uno = resto + strlen(de);
            const size_t n = strcspn(uno, "/");
            const char *otro = uno + n + (uno[n] == '/');
            const size_t m = strcspn(otro, "/");
            const bool sobra = strcmp(otro + m, otro[m] == '/' ? "/" : "") != 0;
            if (n == 0 || m == 0 || (sobra && !(PARES[i].escaparate && otro[m] == '/' && cuatro_cifras(otro + m + 1))) ||
                !(PARES[i].codigo_delante ? es_codigo(uno, n) : es_codigo(otro, m)))
                break;
            echar(&h, guardable, (size_t)(resto - guardable));
            echar(&h, a, strlen(a));
            echar(&h, uno, (size_t)(otro + m - uno));
            if (h.cabe)
                return true;
            break;
        }
    }
    h = (hilo){ fin, 0, true };
    fin[0] = '\0';
    echar(&h, guardable, strlen(guardable));
    return false;
}

bool lp_wb_de_lanzar(const char *guardable, char fin[LP_WB_DIR])
{
    return cambiar(guardable, true, fin);
}

bool lp_wb_de_ficha(const char *guardable, char fin[LP_WB_DIR])
{
    return cambiar(guardable, false, fin);
}

bool lp_wb_es_ficha(const char *direccion)
{
    char corta[LP_WB_DIR], lanzar[LP_WB_DIR];
    return lp_wb_guardable(direccion, corta) == LP_WB_BIEN && lp_wb_de_lanzar(corta, lanzar);
}

bool lp_wb_codigo(const char *guardable, char codigo[LP_WB_CODIGO])
{
    char ficha[LP_WB_DIR], lanzar[LP_WB_DIR];
    const bool es_ficha = lp_wb_de_lanzar(guardable, lanzar), es_lanzar = lp_wb_de_ficha(guardable, ficha);

    codigo[0] = '\0';
    if (!es_ficha && !es_lanzar)
        return false;
    /* Es uno de los dos últimos trozos (o el penúltimo, con la edición detrás): el que tiene la forma. */
    const char *c = camino_de(guardable), *trozo;
    size_t n;
    while (trozo_de(&c, &trozo, &n))
        if (es_codigo(trozo, n)) {
            memcpy(codigo, trozo, n);
            codigo[n] = '\0';
            return true;
        }
    return false;
}

/* Los dos últimos trozos del nombre de la web: «play.ejemplo.invalid» y «www.ejemplo.invalid» son la misma. */
static const char *dominio_de(const char *guardable, size_t *n)
{
    const char *resto = tras_esquema(guardable);
    if (resto == NULL) {
        *n = 0;
        return "";
    }
    const size_t largo = strcspn(resto, "/?#");
    size_t puntos = 0, i = largo;
    while (i > 0 && !(resto[i - 1] == '.' && ++puntos == 2))
        i--;
    *n = largo - i;
    return resto + i;
}

static bool mismo_codigo(const char *uno, const char *otro)
{
    char a[LP_WB_CODIGO], b[LP_WB_CODIGO];
    size_t n, m;
    const char *x = dominio_de(uno, &n), *y = dominio_de(otro, &m);
    return n == m && memcmp(x, y, n) == 0 && lp_wb_codigo(uno, a) && lp_wb_codigo(otro, b) && strcmp(a, b) == 0;
}

void lp_wb_inicio(const char *guardable, char fin[LP_WB_DIR])
{
    hilo h = { fin, 0, true };
    const char *camino = camino_de(guardable);

    fin[0] = '\0';
    if (camino[0] != '\0')
        echar(&h, guardable, (size_t)(camino - guardable) + 1);
}

bool lp_wb_se_pide(const char *direccion)
{
    const char *resto = tras_esquema(direccion);
    partes p;
    return resto != NULL && partir(resto, &p) == LP_WB_BIEN;
}

/* --- La lista --- */

bool lp_wb_es(uint32_t numero)
{
    return numero > LP_WB_NUMERO && numero <= LP_WB_NUMERO + LP_WB_CUANTOS;
}

static size_t donde(const lp_wb_lista *l, uint32_t numero)
{
    size_t i = 0;
    while (i < l->n && l->juegos[i].numero != numero)
        i++;
    return i;
}

const lp_wb_juego *lp_wb_buscar(const lp_wb_lista *l, uint32_t numero)
{
    const size_t i = donde(l, numero);
    return i < l->n ? &l->juegos[i] : NULL;
}

static const lp_wb_juego *por_direccion(const lp_wb_lista *l, const char *guardable)
{
    for (size_t i = 0; i < l->n; i++)
        if (strcmp(l->juegos[i].direccion, guardable) == 0)
            return &l->juegos[i];
    return NULL;
}

/* La de su ficha, venga de donde venga: la ficha y la página de jugar son el mismo juego. Ida y vuelta, para que las dos
 * acaben igual también en la barra del final. */
static void ficha_de(const char *guardable, char fin[LP_WB_DIR])
{
    char lanzar[LP_WB_DIR];
    lp_wb_de_lanzar(guardable, lanzar);
    lp_wb_de_ficha(lanzar, fin);
}

static const lp_wb_juego *mismo_juego(const lp_wb_lista *l, const char *guardable)
{
    char este[LP_WB_DIR], otro[LP_WB_DIR];

    ficha_de(guardable, este);
    for (size_t i = 0; i < l->n; i++) {
        ficha_de(l->juegos[i].direccion, otro);
        if (strcmp(este, otro) == 0 || mismo_codigo(guardable, l->juegos[i].direccion))
            return &l->juegos[i];
    }
    return NULL;
}

bool lp_wb_esta(const lp_wb_lista *l, const char *guardable)
{
    return guardable != NULL && guardable[0] != '\0' && mismo_juego(l, guardable) != NULL;
}

/* Ya reducida: volver a hacerlo no la cambia. */
static bool limpia(const char *direccion)
{
    char otra[LP_WB_DIR];
    return lp_wb_guardable(direccion, otra) == LP_WB_BIEN && strcmp(direccion, otra) == 0;
}

uint32_t lp_wb_anadir(lp_wb_lista *l, const char *nombre, const char *guardable)
{
    char bueno[LP_WB_NOMBRE] = ""; /* todo a cero: se copia entero a la lista */

    if (nombre == NULL || guardable == NULL || !limpia(guardable))
        return 0;
    const lp_wb_juego *ya = mismo_juego(l, guardable);
    if (ya != NULL)
        return ya->numero;
    copiar(bueno, sizeof bueno, nombre, strlen(nombre));
    if (bueno[0] == '\0' || l->n >= LP_WB_MAX || l->dados >= LP_WB_CUANTOS)
        return 0;
    lp_wb_juego *j = &l->juegos[l->n++];
    memset(j, 0, sizeof *j);
    j->numero = LP_WB_NUMERO + ++l->dados;
    memcpy(j->nombre, bueno, sizeof bueno);
    memcpy(j->direccion, guardable, strlen(guardable) + 1);
    return j->numero;
}

bool lp_wb_titulo(lp_wb_lista *l, uint32_t numero, const char *titulo)
{
    char sitio[LP_WB_NOMBRE], nombre[LP_WB_NOMBRE] = "";
    const size_t i = donde(l, numero);

    if (i >= l->n || titulo == NULL)
        return false;
    lp_wb_sitio(l->juegos[i].direccion, sitio);
    if (strcmp(l->juegos[i].nombre, sitio) != 0)
        return false;
    lp_wb_nombre(l, titulo, NULL, l->juegos[i].direccion, nombre);
    if (nombre[0] == '\0' || strcmp(nombre, sitio) == 0 || cogido(l, nombre))
        return false;
    memcpy(l->juegos[i].nombre, nombre, sizeof nombre);
    return true;
}

bool lp_wb_se_destapa(const lp_wb_espera *e)
{
    if (e->pide || e->abierta >= LP_WB_TOPE)
        return true;
    if (e->entrando)
        return false;
    if (e->cuenta) /* lo que se mueva en ella no es el juego */
        return e->quieta >= LP_WB_CUENTA;
    if (e->pulsada) /* en la ficha, lo que se mueva sigue sin ser el juego */
        return (e->video && !e->ficha) || e->desde_pulsar >= LP_WB_PULSADO;
    if (e->ficha)
        return e->quieta >= LP_WB_BOTON;
    return e->video || e->quieta >= (e->directa ? LP_WB_DIRECTA : LP_WB_SIN_VIDEO);
}

bool lp_wb_quitar(lp_wb_lista *l, uint32_t numero)
{
    const size_t i = donde(l, numero);
    if (i >= l->n)
        return false;
    l->n--;
    memmove(&l->juegos[i], &l->juegos[i + 1], (l->n - i) * sizeof l->juegos[0]);
    memset(&l->juegos[l->n], 0, sizeof l->juegos[0]);
    return true;
}

bool lp_wb_jugado(lp_wb_lista *l, uint32_t numero, int64_t cuando)
{
    const size_t i = donde(l, numero);
    if (i >= l->n || cuando < 0)
        return false;
    l->juegos[i].jugado = cuando;
    return true;
}

bool lp_wb_ocultar(lp_wb_lista *l, uint32_t numero, bool oculto)
{
    const size_t i = donde(l, numero);
    if (i >= l->n)
        return false;
    l->juegos[i].oculto = oculto;
    return true;
}

/* Si el de la web va antes que el del PC; a igualdad, después. */
static bool antes(int64_t jugado, const char *nombre, int64_t otro_jugado, const char *otro)
{
    return jugado != otro_jugado ? jugado > otro_jugado : lp_biblioteca_comparar(nombre, otro) < 0;
}

size_t lp_wb_mezclar(const lp_biblioteca *b, const lp_wb_lista *l, lp_wb_sitio_vista *orden, size_t max)
{
    size_t del_pc[LP_JUEGOS_MAX], n = 0;
    const size_t cuantos = lp_biblioteca_vista(b, del_pc, max < LP_JUEGOS_MAX ? max : LP_JUEGOS_MAX);

    for (size_t i = 0; i < cuantos; i++)
        orden[n++] = (lp_wb_sitio_vista){ false, del_pc[i] };
    for (size_t i = 0; i < l->n; i++) {
        const lp_wb_juego *j = &l->juegos[i];
        size_t k = 0;
        while (k < n) {
            const lp_wb_sitio_vista o = orden[k];
            const int64_t jugado = o.web ? l->juegos[o.indice].jugado : b->juegos[o.indice].jugado;
            if (antes(j->jugado, j->nombre, jugado, o.web ? l->juegos[o.indice].nombre : b->juegos[o.indice].nombre))
                break;
            k++;
        }
        if (k >= max)
            continue;
        if (n == max)
            n--; /* no cabe: se queda fuera el último */
        memmove(&orden[k + 1], &orden[k], (n - k) * sizeof *orden);
        orden[k] = (lp_wb_sitio_vista){ true, i };
        n++;
    }
    return n;
}

/* --- El archivo --- */

static const uint8_t MARCA[4] = { 'L', 'P', 'W', 'B' };
enum { OCULTO = 1 };

static void pon(uint8_t *d, uint64_t valor, size_t bytes)
{
    for (size_t i = 0; i < bytes; i++)
        d[i] = (uint8_t)(valor >> (8 * i));
}

static uint64_t saca(const uint8_t *d, size_t bytes)
{
    uint64_t valor = 0;
    for (size_t i = 0; i < bytes; i++)
        valor |= (uint64_t)d[i] << (8 * i);
    return valor;
}

static uint32_t suma(const uint8_t *d, size_t n)
{
    uint32_t h = 2166136261u;
    for (size_t i = 0; i < n; i++)
        h = (h ^ d[i]) * 16777619u;
    return h;
}

static size_t pon_texto(uint8_t *d, const char *que)
{
    const size_t n = strlen(que);
    pon(d, n, 2);
    memcpy(d + 2, que, n);
    return n + 2;
}

size_t lp_wb_escribir(const lp_wb_lista *l, uint8_t *destino, size_t cabe)
{
    size_t n = 12;

    if (cabe < LP_WB_ARCHIVO || l->n > LP_WB_MAX)
        return 0;
    memcpy(destino, MARCA, sizeof MARCA);
    pon(destino + 4, l->n > LP_WB_ANTES ? LP_WB_VERSION : 2, 2);
    pon(destino + 6, l->n, 2);
    pon(destino + 8, l->dados, 4);
    n += pon_texto(destino + n, l->portada);
    for (size_t i = 0; i < l->n; i++) {
        const lp_wb_juego *j = &l->juegos[i];
        pon(destino + n, j->numero, 4);
        pon(destino + n + 4, (uint64_t)j->jugado, 8);
        destino[n + 12] = j->oculto ? OCULTO : 0;
        n += 13;
        n += pon_texto(destino + n, j->nombre);
        n += pon_texto(destino + n, j->direccion);
    }
    pon(destino + n, suma(destino, n), 4);
    return n + 4;
}

typedef struct {
    const uint8_t *d;
    size_t quedan;
    bool bien;
} lector;

static uint64_t lee(lector *r, size_t bytes)
{
    if (!r->bien || r->quedan < bytes) {
        r->bien = false;
        return 0;
    }
    const uint64_t valor = saca(r->d, bytes);
    r->d += bytes;
    r->quedan -= bytes;
    return valor;
}

static void lee_texto(lector *r, char *fin, size_t cabe)
{
    const size_t n = (size_t)lee(r, 2);
    if (!r->bien || n >= cabe || n > r->quedan || memchr(r->d, '\0', n) != NULL) {
        r->bien = false;
        return;
    }
    memcpy(fin, r->d, n);
    fin[n] = '\0';
    r->d += n;
    r->quedan -= n;
}

bool lp_wb_leer(lp_wb_lista *l, const uint8_t *datos, size_t n, bool *mas_nuevo)
{
    *mas_nuevo = false;
    if (n < 16 || memcmp(datos, MARCA, sizeof MARCA) != 0)
        return false;
    /* La versión, antes que nada: otra puede sumar y medir distinto. */
    if (saca(datos + 4, 2) > LP_WB_VERSION) {
        *mas_nuevo = true;
        return false;
    }
    const uint64_t version = saca(datos + 4, 2);
    if (version == 0 || n > LP_WB_ARCHIVO || saca(datos + n - 4, 4) != suma(datos, n - 4))
        return false;

    lp_wb_lista *nueva = calloc(1, sizeof *nueva);
    if (nueva == NULL)
        return false;
    const size_t cuantos = (size_t)saca(datos + 6, 2);
    lector r = { datos + 8, n - 12, cuantos <= LP_WB_MAX };
    nueva->dados = (uint32_t)lee(&r, 4);
    lee_texto(&r, nueva->portada, sizeof nueva->portada);
    r.bien = r.bien && nueva->dados <= LP_WB_CUANTOS && (nueva->portada[0] == '\0' || limpia(nueva->portada));
    for (size_t i = 0; r.bien && i < cuantos; i++) {
        lp_wb_juego j = { 0 };
        j.numero = (uint32_t)lee(&r, 4);
        const uint64_t jugado = lee(&r, 8);
        const uint64_t marcas = version > 1 ? lee(&r, 1) : 0;
        lee_texto(&r, j.nombre, sizeof j.nombre);
        lee_texto(&r, j.direccion, sizeof j.direccion);
        r.bien = r.bien && lp_wb_es(j.numero) && j.numero - LP_WB_NUMERO <= nueva->dados && jugado <= INT64_MAX &&
                 (marcas & ~(uint64_t)OCULTO) == 0 &&
                 j.nombre[0] != '\0' && lp_wb_buscar(nueva, j.numero) == NULL && limpia(j.direccion) &&
                 por_direccion(nueva, j.direccion) == NULL; /* antes se podía guardar dos veces el mismo: se leen los dos */
        j.jugado = (int64_t)jugado;
        j.oculto = marcas != 0;
        if (r.bien)
            nueva->juegos[nueva->n++] = j;
    }
    const bool bien = r.bien && r.quedan == 0;
    if (bien)
        *l = *nueva;
    free(nueva);
    return bien;
}
