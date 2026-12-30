#include "LPTeclado.h"
#include "../Piel/lp_piel_juegos.h"

#include <math.h>
#include <string.h>

#define DEDO 44.0 /* puntos de pantalla: lo mínimo para tocar sin fallar */

/* [TXT-trad] */
#define TXT_LISTO   "Listo"
#define TXT_BORRAR  "Borrar"
#define TXT_ESPACIO "Espacio"
/* Solo para VoiceOver. */
#define TXT_MAYUSCULAS "Mayúsculas"
#define TXT_SIGNOS     "Símbolos"
#define TXT_LETRAS     "Letras"
#define TXT_NUMEROS    "Números"
#define TXT_IZQUIERDA  "Cursor a la izquierda"
#define TXT_DERECHA    "Cursor a la derecha"
#define TXT_PRINCIPIO  "Cursor al principio"
#define TXT_FINAL      "Cursor al final"
#define TXT_SUBE       "Sugerencias anteriores"
#define TXT_BAJA       "Más sugerencias"

/* Las siglas de las teclas: SYM y AB12 son de la fuente; la de volver no se ha visto [APROX]. */
#define A_SIGNOS  "SYM"
#define A_LETRAS  "ABC"
#define A_NUMEROS "AB12"

static const lp_dibujo BORRAR = LP_PIEL_JU_DIBUJO_BORRAR, ESPACIO = LP_PIEL_JU_DIBUJO_ESPACIO,
                       MAYUSCULAS = LP_PIEL_JU_DIBUJO_MAYUSCULAS, PUESTAS = LP_PIEL_JU_DIBUJO_MAYUSCULAS_PUESTAS,
                       ARRIBA = LP_PIEL_JU_DIBUJO_CURSOR_ARRIBA, ABAJO = LP_PIEL_JU_DIBUJO_CURSOR_ABAJO,
                       IZQUIERDA = LP_PIEL_JU_DIBUJO_CURSOR_IZQUIERDA, DERECHA = LP_PIEL_JU_DIBUJO_CURSOR_DERECHA,
                       SUBE = LP_PIEL_JU_DIBUJO_SUGERENCIAS_ARRIBA, BAJA = LP_PIEL_JU_DIBUJO_SUGERENCIAS_ABAJO,
                       CUADRADO = LP_PIEL_JU_DIBUJO_CUADRADO, TRIANGULO = LP_PIEL_JU_DIBUJO_TRIANGULO;

typedef struct {
    const char *letra[LP_TE_CAPAS]; /* una por capa; NULL: hace «que» */
    lp_te_que que;
    int columna, fila, columnas, filas;
    const char *const *opciones; /* las de su «…», o NULL */
} tecla;

#define COLUMNAS 11
#define FILAS 5
#define UNA(letra, mayuscula, signo, numero, columna, fila) \
    { { letra, mayuscula, signo, numero }, LP_TE_ESCRIBE, columna, fila, 1, 1, NULL }
#define IGUAL(letra, columna, fila) UNA(letra, letra, letra, letra, columna, fila)
#define HACE(que, columna, fila, columnas, filas) { { NULL, NULL, NULL, NULL }, que, columna, fila, columnas, filas, NULL }

/* Qué hay detrás de «…» no se ha visto en ninguna fuente: [APROX] los signos que van con cada uno. */
static const char *const DE_LA_COMA[LP_TE_OPCIONES] = { ",", ";", ":", "'", "\"" };
static const char *const DEL_PUNTO[LP_TE_OPCIONES] = { ".", ":", "?", "!", "…" };

/* Las letras, las mayúsculas y su sitio, de la fuente (docs/diseno/juegos.md, 10). Qué hay en los signos y en el «1» de AB12
 * no se ha visto en ninguna: [APROX] los del teclado de un ordenador, en su orden, y los del español; y un teclado de cifras
 * con los signos de las cuentas. */
static const tecla TECLAS[] = {
    IGUAL("1", 0, 0), IGUAL("2", 1, 0), IGUAL("3", 2, 0), IGUAL("4", 3, 0), IGUAL("5", 4, 0), IGUAL("6", 5, 0),
    IGUAL("7", 6, 0), IGUAL("8", 7, 0), IGUAL("9", 8, 0), IGUAL("0", 9, 0),
    HACE(LP_TE_BORRA, 10, 0, 1, 2),
    UNA("q", "Q", "!", "+", 0, 1), UNA("w", "W", "\"", "7", 1, 1), UNA("e", "E", "#", "8", 2, 1),
    UNA("r", "R", "$", "9", 3, 1), UNA("t", "T", "%", "/", 4, 1), UNA("y", "Y", "&", "(", 5, 1),
    UNA("u", "U", "'", ")", 6, 1), UNA("i", "I", "(", "%", 7, 1), UNA("o", "O", ")", "€", 8, 1),
    UNA("p", "P", "*", "$", 9, 1),
    UNA("a", "A", "+", "-", 0, 2), UNA("s", "S", "-", "4", 1, 2), UNA("d", "D", "/", "5", 2, 2),
    UNA("f", "F", ":", "6", 3, 2), UNA("g", "G", ";", "*", 4, 2), UNA("h", "H", "<", ":", 5, 2),
    UNA("j", "J", "=", "=", 6, 2), UNA("k", "K", ">", "#", 7, 2), UNA("l", "L", "?", "&", 8, 2),
    HACE(LP_TE_LISTO, 9, 2, 2, 1),
    HACE(LP_TE_A_MAYUSCULAS, 0, 3, 1, 1),
    UNA("z", "Z", "@", "1", 1, 3), UNA("x", "X", "[", "2", 2, 3), UNA("c", "C", "]", "3", 3, 3),
    UNA("v", "V", "_", "0", 4, 3), UNA("b", "B", "~", "_", 5, 3), UNA("n", "N", "ñ", "<", 6, 3),
    UNA("m", "M", "¡", ">", 7, 3), UNA("@", "/", "¿", "@", 8, 3),
    HACE(LP_TE_PRINCIPIO, 9, 3, 1, 1),
    HACE(LP_TE_A_NUMEROS, 0, 4, 1, 1),
    HACE(LP_TE_A_SIGNOS, 1, 4, 1, 1),
    { { ",", ",", ",", "," }, LP_TE_ESCRIBE, 2, 4, 1, 1, DE_LA_COMA },
    { { " ", " ", " ", " " }, LP_TE_ESCRIBE, 3, 4, 4, 1, NULL },
    { { ".", ".", ".", "." }, LP_TE_ESCRIBE, 7, 4, 1, 1, DEL_PUNTO },
    HACE(LP_TE_IZQUIERDA, 8, 4, 1, 1),
    HACE(LP_TE_FINAL, 9, 4, 1, 1),
    HACE(LP_TE_DERECHA, 10, 4, 1, 1),
};
#define CUANTAS (sizeof TECLAS / sizeof TECLAS[0])
_Static_assert(CUANTAS <= LP_TE_TECLAS, "no caben");

#define LA_6 5  /* donde lo pone la fuente al pedir la contraseña de la wifi */
#define LA_Q 11

size_t lp_te_cuantas(void)
{
    return CUANTAS;
}

size_t lp_te_primera(bool direccion)
{
    return direccion ? LA_6 : LA_Q;
}

const char *lp_te_tecla(lp_te_capa capa, size_t i, lp_te_que *que)
{
    const tecla *t = &TECLAS[i < CUANTAS ? i : LA_Q];

    *que = t->que;
    return t->letra[capa];
}

static bool es_espacio(const tecla *t)
{
    return t->letra[0] != NULL && t->letra[0][0] == ' ';
}

/* El botón del mando de esa tecla; LP_TE_BOTONES, ninguno. [LEÍDO] nº 2, 0:21, y nº 10, 3:00. */
static lp_te_boton boton_de(const tecla *t)
{
    switch (t->que) {
    case LP_TE_A_MAYUSCULAS: return LP_TE_L2;
    case LP_TE_A_NUMEROS:    return LP_TE_R3;
    case LP_TE_BORRA:        return LP_TE_CUADRADO;
    case LP_TE_IZQUIERDA:    return LP_TE_L1;
    case LP_TE_DERECHA:      return LP_TE_R1;
    default:                 return es_espacio(t) ? LP_TE_TRIANGULO : LP_TE_BOTONES;
    }
}

size_t lp_te_atajo(lp_te_boton boton)
{
    size_t i = 0;

    while (i < CUANTAS && boton_de(&TECLAS[i]) != boton)
        i++;
    return i;
}

/* --- Las sugerencias --- */

static size_t en_la_barra(const lp_te_estado *e)
{
    const size_t vistas = e->pagina * LP_TE_FILA, quedan = e->sugerencias_n > vistas ? e->sugerencias_n - vistas : 0;

    return !e->sugiere ? 0 : quedan < LP_TE_FILA ? quedan : LP_TE_FILA;
}

static bool hay_mas(const lp_te_estado *e)
{
    return e->sugiere && e->sugerencias_n > (e->pagina + 1) * LP_TE_FILA;
}

bool lp_te_existe(const lp_te_estado *e, size_t i)
{
    if (i < LP_TE_SUGERENCIA)
        return i < CUANTAS;
    if (i < LP_TE_SUBE)
        return i - LP_TE_SUGERENCIA < en_la_barra(e);
    if (i < LP_TE_OPCION)
        return i == LP_TE_SUBE ? e->sugiere && e->pagina > 0 : hay_mas(e);
    return e->abierta > 0 && i < LP_TE_OPCION + LP_TE_OPCIONES;
}

/* Si lo que tenía el foco ya no está, la tecla de debajo. */
static void bajar_foco(const lp_te_estado *e, size_t *foco)
{
    if (!lp_te_existe(e, *foco))
        *foco = *foco >= LP_TE_SUBE ? 9 : *foco < LP_TE_SUGERENCIA ? LA_Q : (*foco - LP_TE_SUGERENCIA) * 9 / 5;
}

static void sin_sugerencias(lp_te_estado *e)
{
    e->sugerencias_n = e->pagina = 0;
}

void lp_te_sugerir(lp_te_estado *e, const char *const *palabras, size_t n, size_t *foco)
{
    sin_sugerencias(e);
    for (size_t i = 0; i < n && e->sugiere && e->sugerencias_n < LP_TE_SUGERENCIAS; i++) {
        const size_t largo = strlen(palabras[i]);
        bool vale = largo > 0 && largo < LP_TE_PALABRA;
        for (size_t k = 0; vale && k < e->sugerencias_n; k++)
            vale = strcmp(e->sugerencias[k], palabras[i]) != 0;
        if (vale)
            memcpy(e->sugerencias[e->sugerencias_n++], palabras[i], largo + 1);
    }
    bajar_foco(e, foco);
}

/* --- El texto y el cursor --- */

size_t lp_te_delante(const lp_te_estado *e, const char *texto)
{
    const size_t n = strlen(texto);

    return e->detras < n ? n - e->detras : 0;
}

/* Los bytes de la letra que acaba en «n». */
static size_t letra_antes(const char *texto, size_t n)
{
    size_t k = n;

    while (k > 0 && ((unsigned char)texto[--k] & 0xc0) == 0x80)
        ;
    return n - k;
}

static size_t letra_despues(const char *texto)
{
    size_t k = texto[0] != '\0';

    while (((unsigned char)texto[k] & 0xc0) == 0x80)
        k++;
    return k;
}

/* Cambia los «quita» bytes de delante del cursor por «pone». Si no cabe, no toca nada. */
static bool cambiar(const lp_te_estado *e, char *texto, size_t cabe, size_t quita, const char *pone)
{
    const size_t n = strlen(texto), aqui = lp_te_delante(e, texto), nuevos = strlen(pone);

    if (n - quita + nuevos >= cabe)
        return false;
    memmove(texto + aqui - quita + nuevos, texto + aqui, n - aqui + 1);
    memcpy(texto + aqui - quita, pone, nuevos);
    memset(texto + n - quita + nuevos, 0, cabe - (n - quita + nuevos)); /* que no quede nada de lo borrado */
    return true;
}

static bool de_palabra(char c)
{
    return ((unsigned char)c & 0x80) != 0 || (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

/* Desde el cursor hacia atrás. Una letra de más de un byte cuenta entera: ¡, ¿, … y € también, y no pasa nada. */
static size_t hasta_el_cursor(const lp_te_estado *e, const char *texto)
{
    const size_t aqui = lp_te_delante(e, texto);
    size_t k = aqui;

    while (k > 0 && de_palabra(texto[k - 1]))
        k--;
    return aqui - k;
}

size_t lp_te_palabra(const lp_te_estado *e, const char *texto, size_t *desde)
{
    const size_t n = e->sugiere && e->componiendo ? hasta_el_cursor(e, texto) : 0;

    *desde = lp_te_delante(e, texto) - n;
    return n;
}

static void escribir(lp_te_estado *e, char *texto, size_t cabe, const char *letra)
{
    const size_t aqui = lp_te_delante(e, texto);

    /* Al buscar, ni empezar por un espacio ni dos seguidos. */
    if (e->sugiere && letra[0] == ' ' && (aqui == 0 || texto[aqui - 1] == ' ' || texto[aqui] == ' '))
        return;
    if (cambiar(e, texto, cabe, 0, letra))
        e->componiendo = de_palabra(letra[0]);
}

static void mover_cursor(lp_te_estado *e, const char *texto, lp_te_que que)
{
    const size_t aqui = lp_te_delante(e, texto), n = strlen(texto);

    e->detras = n - aqui;
    if (que == LP_TE_IZQUIERDA)
        e->detras += letra_antes(texto, aqui);
    else if (que == LP_TE_DERECHA)
        e->detras -= letra_despues(texto + aqui);
    else
        e->detras = que == LP_TE_PRINCIPIO ? n : 0;
    e->componiendo = false;
}

static lp_te_capa tras(lp_te_capa capa, lp_te_que que)
{
    switch (que) {
    case LP_TE_A_MAYUSCULAS: return capa == LP_TE_MAYUSCULAS ? LP_TE_LETRAS : LP_TE_MAYUSCULAS;
    case LP_TE_A_SIGNOS:     return capa == LP_TE_SIGNOS ? LP_TE_LETRAS : LP_TE_SIGNOS;
    case LP_TE_A_NUMEROS:    return capa == LP_TE_NUMEROS ? LP_TE_LETRAS : LP_TE_NUMEROS;
    case LP_TE_ESCRIBE:      return capa == LP_TE_MAYUSCULAS ? LP_TE_LETRAS : capa;
    case LP_TE_LISTO:        return LP_TE_LETRAS;
    default:                 return capa;
    }
}

bool lp_te_recoger(lp_te_estado *e)
{
    const bool habia = e->abierta > 0;

    e->abierta = e->opcion = 0;
    return habia;
}

bool lp_te_mantener(lp_te_estado *e, char *texto, size_t i, bool escrita)
{
    if (i >= CUANTAS || TECLAS[i].opciones == NULL || e->abierta > 0)
        return false;
    const char *suya = TECLAS[i].letra[e->capa];
    const size_t n = strlen(suya), aqui = lp_te_delante(e, texto);
    if (escrita) {
        if (aqui < n || memcmp(texto + aqui - n, suya, n) != 0)
            return false; /* se ha pulsado para otra cosa: elegir una opción */
        cambiar(e, texto, strlen(texto) + 1, n, "");
        e->componiendo = hasta_el_cursor(e, texto) > 0;
    }
    e->abierta = i + 1;
    e->opcion = 0;
    return true;
}

size_t lp_te_enfocada(const lp_te_estado *e, size_t foco)
{
    return e->abierta > 0 ? LP_TE_OPCION + e->opcion : foco;
}

bool lp_te_pulsar(lp_te_estado *e, char *texto, size_t cabe, size_t i, size_t *foco)
{
    const size_t tenia = strlen(texto), estaba = lp_te_delante(e, texto);
    bool listo = false;

    if (!lp_te_existe(e, i))
        return false;
    if (i >= LP_TE_OPCION) {
        escribir(e, texto, cabe, TECLAS[e->abierta - 1].opciones[i - LP_TE_OPCION]);
        e->capa = tras(e->capa, LP_TE_ESCRIBE);
    } else if (i == LP_TE_SUBE || i == LP_TE_BAJA) {
        e->pagina += i == LP_TE_BAJA ? 1 : (size_t)-1;
    } else if (i >= LP_TE_SUGERENCIA) {
        cambiar(e, texto, cabe, hasta_el_cursor(e, texto), e->sugerencias[e->pagina * LP_TE_FILA + i - LP_TE_SUGERENCIA]);
        e->componiendo = false;
        sin_sugerencias(e);
    } else {
        const tecla *t = &TECLAS[i];
        const char *letra = t->letra[e->capa];
        if (letra != NULL) {
            escribir(e, texto, cabe, letra);
        } else if (t->que == LP_TE_BORRA) {
            cambiar(e, texto, cabe, letra_antes(texto, estaba), "");
            e->componiendo = hasta_el_cursor(e, texto) > 0;
        } else if (t->que >= LP_TE_IZQUIERDA) {
            mover_cursor(e, texto, t->que);
        }
        listo = t->que == LP_TE_LISTO;
        e->capa = tras(e->capa, t->que);
    }
    lp_te_recoger(e);
    if (strlen(texto) != tenia || lp_te_delante(e, texto) != estaba)
        sin_sugerencias(e); /* eran de lo de antes */
    bajar_foco(e, foco);
    return listo;
}

double lp_te_ancho(const char *texto, size_t delante, double mayuscula, lp_es_medidor medir, void *quien)
{
    char trozo[LP_ES_TEXTO];

    if (delante == 0)
        return 0;
    delante = delante < sizeof trozo - 2 ? delante : sizeof trozo - 2;
    memcpy(trozo, texto, delante);
    trozo[delante] = '\0';
    if (texto[delante - 1] != ' ')
        return medir(quien, trozo, mayuscula, LP_LETRA_FINA);
    /* Se mide la tinta, y un espacio no tiene: con algo detrás, sí cuenta. */
    trozo[delante] = '.';
    trozo[delante + 1] = '\0';
    return medir(quien, trozo, mayuscula, LP_LETRA_FINA) - medir(quien, ".", mayuscula, LP_LETRA_FINA);
}

/* --- El foco --- */

typedef struct {
    double x, y, ancho, alto; /* en columnas y filas */
} casilla;

#define DE_SUGERENCIA (COLUMNAS * LP_PIEL_JU_SUGERENCIAS_ANCHO / LP_LIENZO_ANCHO)

static casilla casilla_de(size_t i)
{
    if (i < CUANTAS)
        return (casilla){ TECLAS[i].columna, TECLAS[i].fila, TECLAS[i].columnas, TECLAS[i].filas };
    if (i < LP_TE_SUBE)
        return (casilla){ (double)(i - LP_TE_SUGERENCIA) * DE_SUGERENCIA / LP_TE_FILA, -1, DE_SUGERENCIA / LP_TE_FILA, 1 };
    return (casilla){ DE_SUGERENCIA, -1, COLUMNAS - DE_SUGERENCIA, 1 };
}

size_t lp_te_mover(lp_te_estado *e, size_t desde, lp_dir dir)
{
    const bool lados = dir == LP_DIR_IZQUIERDA || dir == LP_DIR_DERECHA;
    const double signo = dir == LP_DIR_DERECHA || dir == LP_DIR_ABAJO ? 1 : -1;
    size_t mejor = desde;
    double menos = HUGE_VAL;

    if (e->abierta > 0) {
        if (dir == LP_DIR_DERECHA && e->opcion + 1 < LP_TE_OPCIONES)
            e->opcion++;
        else if (dir == LP_DIR_IZQUIERDA && e->opcion > 0)
            e->opcion--;
        return desde;
    }
    if (!lp_te_existe(e, desde))
        return LA_Q;
    if (dir == LP_DIR_NINGUNA)
        return desde;
    const casilla yo = casilla_de(desde);
    const double cx = yo.x + yo.ancho / 2, cy = yo.y + yo.alto / 2;
    for (size_t i = 0; i < LP_TE_OPCION; i++) {
        if (i == desde || !lp_te_existe(e, i))
            continue;
        const casilla t = casilla_de(i);
        const double x = t.x + t.ancho / 2, y = t.y + t.alto / 2;
        const double media = lados ? (t.ancho + yo.ancho) / 2 : (t.alto + yo.alto) / 2;
        const double avance = signo * (lados ? x - cx : y - cy) - media; /* 0 = pegadas */
        const double cruce = fabs(lados ? y - cy : x - cx);
        const double fuera = fmax(0, cruce - (lados ? t.alto + yo.alto : t.ancho + yo.ancho) / 2 + 0.01);
        if (avance < -0.01 || (lados && fuera > 0))
            continue; /* a los lados, solo las de su fila */
        const double cuesta = avance + 3 * fuera + cruce / 100;
        if (cuesta < menos) {
            menos = cuesta;
            mejor = i;
        }
    }
    return mejor;
}

/* --- Poner piezas --- */

static lp_pieza *nueva(lp_teclado *e, lp_pz_que que, double x, double y)
{
    lp_pieza *p = &e->piezas[e->n < LP_TE_PIEZAS ? e->n++ : LP_TE_PIEZAS - 1];

    memset(p, 0, sizeof *p);
    p->que = que;
    p->x = x;
    p->y = y;
    p->alfa = 1;
    return p;
}

static lp_pieza *caja(lp_teclado *e, double x, double y, double ancho, double alto, double radio, uint32_t color)
{
    lp_pieza *p = nueva(e, LP_PZ_PASTILLA, x, y);

    p->ancho = ancho;
    p->alto = alto;
    p->radio = radio;
    p->color = color;
    return p;
}

static lp_pieza *escrito(lp_teclado *e, const char *que, double x, double base, double mayuscula, lp_es_letra letra)
{
    lp_pieza *p = nueva(e, LP_PZ_TEXTO, x, base);

    strncpy(p->texto, que, LP_ES_TEXTO - 1);
    p->mayuscula = mayuscula;
    p->letra = letra;
    p->color = 0xffffff;
    return p;
}

static lp_pieza *dibujado(lp_teclado *e, const lp_dibujo *que, double x, double y)
{
    lp_pieza *p = nueva(e, LP_PZ_DIBUJO, x - que->ancho / 2, y - que->alto / 2);

    p->dibujo = que;
    p->ancho = que->ancho;
    p->alto = que->alto;
    return p;
}

static void toque(lp_teclado *e, size_t indice, double x, double y, double ancho, double alto, const char *nombre)
{
    e->toques[e->toques_n++] = (lp_te_toque){ indice, x, y, ancho, alto, nombre };
}

lp_pieza lp_te_anillo(const lp_te_toque *q)
{
    lp_pieza p;

    memset(&p, 0, sizeof p);
    p.que = LP_PZ_PASTILLA;
    p.x = q->x + LP_PIEL_JU_TECLA_HUECO / 2;
    p.y = q->y + LP_PIEL_JU_TECLA_HUECO_Y / 2;
    p.ancho = q->ancho - LP_PIEL_JU_TECLA_HUECO;
    p.alto = q->alto - LP_PIEL_JU_TECLA_HUECO_Y;
    p.radio = LP_PIEL_JU_TECLA_RADIO;
    p.color = LP_PIEL_JU_TECLA_ANILLO;
    p.grosor = LP_PIEL_JU_FOCO_GROSOR;
    p.alfa = 1;
    return p;
}

double lp_te_se_apaga(double ms)
{
    static const double luz[] = LP_PIEL_JU_TECLA_SE_APAGA; /* uno por fotograma de 60 */
    const size_t n = sizeof luz / sizeof luz[0];
    const double u = fmax(0, ms) * 60 / 1000;
    const size_t i = (size_t)fmin(u, (double)(n - 1));

    return i + 1 < n ? luz[i] + (luz[i + 1] - luz[i]) * (u - (double)i) : 0;
}

/* El botón del mando que hace lo mismo, en la esquina de arriba a la derecha de su tecla. */
static void esquina(lp_teclado *e, lp_te_boton boton, double derecha, double arriba)
{
    static const char *const siglas[LP_TE_BOTONES] = { "L2", "R3", NULL, NULL, "L1", "R1" };
    lp_pieza *p;

    if (boton == LP_TE_BOTONES)
        return;
    if (siglas[boton] != NULL) {
        p = escrito(e, siglas[boton], derecha - LP_PIEL_JU_ESQUINA_X, arriba + LP_PIEL_JU_ESQUINA_BASE, LP_PIEL_JU_ESQUINA_MAYUSCULA,
                    LP_LETRA_GRUESA);
        p->ancla = 1;
    } else {
        p = dibujado(e, boton == LP_TE_CUADRADO ? &CUADRADO : &TRIANGULO, derecha - LP_PIEL_JU_ESQUINA_DIBUJO,
                     arriba + LP_PIEL_JU_ESQUINA_DIBUJO);
    }
    p->alfa = LP_PIEL_JU_ESQUINA_ALFA;
}

/* AB12: las siglas, estrechas, y debajo en cuál se está: la otra, apagada. */
static void cambio(lp_teclado *e, bool numeros, double x, double y)
{
    escrito(e, A_NUMEROS, x, y + LP_PIEL_JU_AB12_BASE, LP_PIEL_JU_TECLA_SIGLAS, LP_LETRA_FINA)->estrecha = LP_PIEL_JU_AB12_ESTRECHA;
    for (int i = 0; i < 2; i++) {
        const bool puesta = (i == 1) == numeros;
        escrito(e, i == 0 ? "A" : "1", x + (i == 0 ? LP_PIEL_JU_AB12_A_X : LP_PIEL_JU_AB12_1_X), y + LP_PIEL_JU_AB12_MENOR_BASE,
                LP_PIEL_JU_AB12_MENOR, puesta ? LP_LETRA_GRUESA : LP_LETRA_FINA)->alfa = puesta ? 1 : LP_PIEL_JU_AB12_ALFA;
    }
}

/* «derecha»: donde acaba la zona segura; las flechas se tocan hasta el borde de la pantalla, que son estrechas. */
static void barra(const lp_te_estado *e, const lp_lienzo *l, double arriba, double alto, lp_teclado *t)
{
    const double izquierda = l->seguro.x, derecha = l->seguro.x + l->seguro.ancho;
    const double flechas = derecha - (LP_LIENZO_ANCHO - LP_PIEL_JU_SUGERENCIAS_ANCHO), salto = (flechas - izquierda) / LP_TE_FILA;
    const double medio = arriba + alto / 2, fx = (flechas + derecha) / 2;
    const bool sube = lp_te_existe(e, LP_TE_SUBE), baja = lp_te_existe(e, LP_TE_BAJA);

    for (size_t i = 0; i < en_la_barra(e); i++) {
        const char *que = e->sugerencias[e->pagina * LP_TE_FILA + i];
        const double x = izquierda + (double)i * salto;
        escrito(t, que, x + salto / 2, medio + LP_PIEL_JU_SUGERENCIA_MAYUSCULA / 2, LP_PIEL_JU_SUGERENCIA_MAYUSCULA, LP_LETRA_MEDIA);
        toque(t, LP_TE_SUGERENCIA + i, x, arriba, salto, alto, que);
    }
    dibujado(t, &SUBE, fx, medio - LP_PIEL_JU_SUGERENCIAS_FLECHA)->alfa = sube ? LP_PIEL_JU_SUGERENCIAS_ALFA : LP_PIEL_JU_SUGERENCIAS_ALFA_SIN;
    dibujado(t, &BAJA, fx, medio + LP_PIEL_JU_SUGERENCIAS_FLECHA)->alfa = baja ? LP_PIEL_JU_SUGERENCIAS_ALFA : LP_PIEL_JU_SUGERENCIAS_ALFA_SIN;
    if (sube)
        toque(t, LP_TE_SUBE, flechas, arriba, (baja ? derecha : l->ancho) - flechas, baja ? alto / 2 : alto, TXT_SUBE);
    if (baja)
        toque(t, LP_TE_BAJA, flechas, arriba + (sube ? alto / 2 : 0), l->ancho - flechas, sube ? alto / 2 : alto, TXT_BAJA);
    if (sube || baja) {
        const size_t paginas = (e->sugerencias_n + LP_TE_FILA - 1) / LP_TE_FILA;
        const double trozo = alto / (double)paginas;
        caja(t, derecha - LP_PIEL_JU_SUGERENCIAS_BARRA, arriba + (double)e->pagina * trozo, LP_PIEL_JU_SUGERENCIAS_BARRA, trozo, 0,
             LP_PIEL_JU_SUGERENCIAS_BARRA_COLOR);
    }
}

/* [APROX] Encima de su tecla, en casillas del mismo ancho. */
static void opciones(const lp_te_estado *e, const lp_te_toque *suya, double izquierda, double derecha, lp_teclado *t)
{
    const tecla *k = &TECLAS[e->abierta - 1];
    const double salto = suya->ancho, ancho = salto * LP_TE_OPCIONES, y = suya->y - suya->alto;
    const double x = fmax(izquierda, fmin(suya->x + salto / 2 - ancho / 2, derecha - ancho));

    caja(t, x, y, ancho, suya->alto, LP_PIEL_JU_TECLA_RADIO, LP_PIEL_JU_TECLA_LISTO);
    for (size_t i = 0; i < LP_TE_OPCIONES; i++) {
        const double ox = x + (double)i * salto;
        escrito(t, k->opciones[i], ox + salto / 2, y + (suya->alto + LP_PIEL_JU_TECLA_MAYUSCULA) / 2 + LP_PIEL_JU_TECLA_BAJA,
                LP_PIEL_JU_TECLA_MAYUSCULA, LP_LETRA_MEDIA);
        toque(t, LP_TE_OPCION + i, ox, y, salto, suya->alto, k->opciones[i]);
    }
}

static const lp_dibujo *dibujo_de(const tecla *t, lp_te_capa capa)
{
    switch (t->que) {
    case LP_TE_BORRA:        return &BORRAR;
    case LP_TE_A_MAYUSCULAS: return capa == LP_TE_MAYUSCULAS ? &PUESTAS : &MAYUSCULAS;
    case LP_TE_PRINCIPIO:    return &ARRIBA;
    case LP_TE_FINAL:        return &ABAJO;
    case LP_TE_IZQUIERDA:    return &IZQUIERDA;
    case LP_TE_DERECHA:      return &DERECHA;
    default:                 return es_espacio(t) ? &ESPACIO : NULL;
    }
}

static const char *nombre_de(const tecla *t, lp_te_capa capa)
{
    switch (t->que) {
    case LP_TE_BORRA:        return TXT_BORRAR;
    case LP_TE_LISTO:        return TXT_LISTO;
    case LP_TE_A_MAYUSCULAS: return TXT_MAYUSCULAS;
    case LP_TE_A_SIGNOS:     return capa == LP_TE_SIGNOS ? TXT_LETRAS : TXT_SIGNOS;
    case LP_TE_A_NUMEROS:    return capa == LP_TE_NUMEROS ? TXT_LETRAS : TXT_NUMEROS;
    case LP_TE_PRINCIPIO:    return TXT_PRINCIPIO;
    case LP_TE_FINAL:        return TXT_FINAL;
    case LP_TE_IZQUIERDA:    return TXT_IZQUIERDA;
    case LP_TE_DERECHA:      return TXT_DERECHA;
    case LP_TE_ESCRIBE:      break;
    }
    return es_espacio(t) ? TXT_ESPACIO : t->letra[capa];
}

/* Las que no escriben una letra llevan fondo; en la última fila, todas. */
static uint32_t fondo_de(const tecla *t)
{
    switch (t->que) {
    case LP_TE_ESCRIBE:
    case LP_TE_A_SIGNOS:  return LP_PIEL_JU_TECLA_ESPACIO;
    case LP_TE_LISTO:     return LP_PIEL_JU_TECLA_LISTO;
    case LP_TE_PRINCIPIO:
    case LP_TE_FINAL:
    case LP_TE_IZQUIERDA:
    case LP_TE_DERECHA:   return LP_PIEL_JU_TECLA_CURSOR;
    default:              return LP_PIEL_JU_TECLA_BORRAR;
    }
}

/* Llena el ancho de la zona segura; el fondo, el de la pantalla, y se oscurece hacia la derecha. */
void lp_te_componer(const lp_te_estado *s, const lp_lienzo *l, double puntos, double techo, size_t foco, lp_teclado *e)
{
    const double dedo = DEDO / puntos, bajo = LP_LIENZO_ALTO - LP_PIEL_JU_TECLA_ABAJO;
    const double abajo = fmin(l->alto - bajo, l->seguro.y + l->seguro.alto);
    const double cabe = abajo - techo - 2 * LP_PIEL_JU_TECLADO_MARGEN;
    const double alto = fmin(fmax(LP_PIEL_JU_TECLA_FILA, dedo), fmax(LP_PIEL_JU_TECLA_FILA, cabe / (FILAS + s->sugiere)));
    const double izquierda = fmax(LP_PIEL_JU_TECLA_X, l->seguro.x);
    const double derecha = fmin(l->ancho - LP_PIEL_JU_TECLA_X, l->seguro.x + l->seguro.ancho);
    const double salto = (derecha - izquierda) / COLUMNAS, arriba = abajo - FILAS * alto;
    const lp_te_capa capa = s->capa;
    lp_pieza *fondo;

    e->n = e->toques_n = 0;
    e->arriba = arriba - LP_PIEL_JU_TECLADO_MARGEN - (s->sugiere ? alto : 0);
    fondo = caja(e, 0, e->arriba, l->ancho, l->alto - e->arriba, 0, LP_PIEL_JU_TECLADO_COLOR);
    fondo->cambia = true;
    fondo->hacia = LP_PIEL_JU_TECLADO_HACIA;
    if (s->sugiere) {
        fondo = caja(e, 0, e->arriba, l->ancho, alto, 0, LP_PIEL_JU_SUGERENCIAS_COLOR);
        fondo->cambia = true;
        fondo->hacia = LP_PIEL_JU_SUGERENCIAS_HACIA;
    }
    for (size_t i = 0; i < CUANTAS; i++) {
        const tecla *t = &TECLAS[i];
        const double x = izquierda + t->columna * salto, y = arriba + t->fila * alto;
        const double w = t->columnas * salto, a = t->filas * alto, cx = x + w / 2, cy = y + a / 2;
        const double dx = x + w - LP_PIEL_JU_TECLA_HUECO / 2, dy = y + LP_PIEL_JU_TECLA_HUECO_Y / 2;
        const bool siglas = t->que == LP_TE_A_SIGNOS;
        const lp_dibujo *que = dibujo_de(t, capa);
        const char *nombre = nombre_de(t, capa);
        if (t->letra[capa] == NULL || t->fila == FILAS - 1)
            caja(e, x + LP_PIEL_JU_TECLA_HUECO / 2, dy, w - LP_PIEL_JU_TECLA_HUECO, a - LP_PIEL_JU_TECLA_HUECO_Y,
                 LP_PIEL_JU_TECLA_RADIO, fondo_de(t));
        if (que != NULL) {
            dibujado(e, que, cx, cy);
        } else if (t->que == LP_TE_A_NUMEROS) {
            cambio(e, capa == LP_TE_NUMEROS, cx, cy);
        } else if (siglas) {
            escrito(e, capa == LP_TE_SIGNOS ? A_LETRAS : A_SIGNOS, cx, cy + LP_PIEL_JU_TECLA_SIGLAS / 2, LP_PIEL_JU_TECLA_SIGLAS,
                    LP_LETRA_FINA);
        } else {
            /* La coma y el punto, como «SYM»: más finos que las letras, y un poco más arriba. «Listo» es un botón. */
            const bool listo = t->que == LP_TE_LISTO, signo = t->opciones != NULL;
            const double alta = listo ? LP_PIEL_JU_TECLA_LISTO_MAYUSCULA : LP_PIEL_JU_TECLA_MAYUSCULA;
            const double baja = listo ? 0 : signo ? LP_PIEL_JU_TECLA_SIGNO_BAJA : LP_PIEL_JU_TECLA_BAJA;
            escrito(e, nombre, cx, cy + alta / 2 + baja, alta, listo ? LP_LETRA_GRUESA : signo ? LP_LETRA_FINA : LP_LETRA_MEDIA);
        }
        if (t->opciones != NULL)
            escrito(e, "…", cx + LP_PIEL_JU_TECLA_MAS_X, cy + LP_PIEL_JU_TECLA_MAS_BASE, LP_PIEL_JU_TECLA_MAS, LP_LETRA_GRUESA);
        esquina(e, boton_de(t), dx, dy);
        toque(e, i, x, y, w, a, nombre);
    }
    if (s->sugiere)
        barra(s, l, e->arriba, alto, e);
    if (s->abierta > 0)
        opciones(s, &e->toques[s->abierta - 1], izquierda, derecha, e);
    if (foco == LP_TE_NADIE)
        return;
    foco = lp_te_enfocada(s, foco);
    for (size_t i = 0; i < e->toques_n; i++)
        if (e->toques[i].indice == foco)
            e->piezas[e->n < LP_TE_PIEZAS ? e->n++ : LP_TE_PIEZAS - 1] = lp_te_anillo(&e->toques[i]);
}
