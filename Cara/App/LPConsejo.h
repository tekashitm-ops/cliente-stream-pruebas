/* Los consejos de dentro del orbe mientras conecta: qué dice cada uno, qué piezas lo forman y cuánto se ve en cada
 * instante. En C para probarlo en Linux (tests/test_consejos.py) y verlo sin simulador. Lo pinta LPEscenaVista. */
#ifndef LP_CONSEJO_H
#define LP_CONSEJO_H

#include "LPEscena.h"

#define LP_CONSEJOS 3
#define LP_CONSEJO_RENGLONES 4

/* La frase entera. */
const char *lp_consejo_frase(int cual);

typedef struct {
    lp_pieza piezas[1 + LP_CONSEJO_RENGLONES]; /* el dibujo y un renglón en cada una */
    size_t n;
} lp_consejo;

/* Con el centro del orbe en (x, y). Los renglones los parte aquí, para que el bloque quede centrado. */
void lp_consejo_componer(int cual, double x, double y, lp_es_medidor medir, void *quien, lp_consejo *consejo);

/* «ms» cuenta desde que arranca la animación, como en LPConectandoDibujo. Se van turnando y vuelven a empezar. */
double lp_consejo_luz(int cual, double ms);
/* Para animarlo sin reloj: el primero entra una vez, de 0 a 1 en «dura» (con lo que tarda en llegar), y hasta «desde» se
 * queda; desde ahí, lo que dice lp_consejo_luz se repite cada «vuelta». */
double lp_consejo_entra(double ms);
double lp_consejo_entra_dura(void);
double lp_consejo_desde(void);
double lp_consejo_vuelta(void);

#endif
