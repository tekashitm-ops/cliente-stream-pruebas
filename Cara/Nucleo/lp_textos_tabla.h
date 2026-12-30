/*
 * Tabla única de los textos que se ven. Sin guarda de inclusión: se incluye
 * definiendo antes LP_TEXTO(clave, texto, origen).
 *   LP_VISTO  leído en pantalla en las fuentes en español (estudio, punto 10.5).
 *   LP_TRAD   [TXT-trad]: redactado o traducido por nosotros, sin ver en ninguna fuente.
 */

/* Botones y navegación */
LP_TEXTO(LP_T_ACEPTAR,             "Aceptar",                  LP_VISTO)
LP_TEXTO(LP_T_CANCELAR,            "Cancelar",                 LP_VISTO)
LP_TEXTO(LP_T_VOLVER,              "Volver",                   LP_TRAD)
LP_TEXTO(LP_T_RECONECTAR,          "Volver a conectar",        LP_TRAD)
LP_TEXTO(LP_T_CAMBIAR_PESTANAS,    "Cambiar pestañas",         LP_VISTO)
LP_TEXTO(LP_T_PESTANA_CONECTAR,    "Conectar",                 LP_TRAD)
LP_TEXTO(LP_T_PESTANA_JUEGOS,      "Juegos",                   LP_TRAD)
LP_TEXTO(LP_T_PESTANA_BUSCAR,      "Buscar",                   LP_TRAD)
LP_TEXTO(LP_T_AJUSTES,             "Ajustes",                  LP_VISTO)
LP_TEXTO(LP_T_LICENCIAS,           "Licencias",                LP_TRAD)

/* El PC */
LP_TEXTO(LP_T_BUSCANDO_PC,         "Buscando el PC…",          LP_TRAD)
LP_TEXTO(LP_T_PC_APAGADO,          "El PC está apagado o no se encuentra.", LP_TRAD)
LP_TEXTO(LP_T_PC_DESPERTANDO,      "Avisando al PC para que se encienda…", LP_TRAD)
LP_TEXTO(LP_T_EMPAREJAR,           "Emparejar un PC",          LP_TRAD)
LP_TEXTO(LP_T_PC_ACTUALIZADO,      "Datos del PC actualizados.", LP_TRAD)

/* Juegos */
LP_TEXTO(LP_T_SIN_JUEGOS,          "Todavía no hay juegos. Conéctate al PC o añádelos a su lista.", LP_TRAD)
LP_TEXTO(LP_T_CERRAR_JUEGO,        "Cerrar juego",             LP_VISTO)
LP_TEXTO(LP_T_OTRO_JUEGO_ABIERTO,  "Hay otro juego abierto en el PC.", LP_TRAD)
LP_TEXTO(LP_T_JUEGOS_BIBLIOTECA,   "Juegos en streaming en tu biblioteca", LP_VISTO)
LP_TEXTO(LP_T_JUEGOS_NUBE,         "Juegos en la nube",        LP_TRAD)
LP_TEXTO(LP_T_SIN_NUBE,            "No hay juegos en la nube.", LP_TRAD)
LP_TEXTO(LP_T_BUSCAR_JUEGOS,       "Buscar juegos en streaming", LP_VISTO)
LP_TEXTO(LP_T_VER_TODO,            "Ver todo",                 LP_VISTO)
LP_TEXTO(LP_T_DESCONECTAR,         "Desconectar",              LP_TRAD)

/* El menú mientras se juega */
LP_TEXTO(LP_T_COMO_MENU,           "Mientras juegas, el menú se abre con el botón naranja del Backbone. Si no, desliza desde el borde izquierdo o pulsa a la vez las tres rayas, el de los tres puntos (···), L1 y R1.", LP_TRAD)
LP_TEXTO(LP_T_AVISO_CERRAR,        "El juego se cerrará. Perderás el progreso que no se haya guardado.", LP_VISTO)
LP_TEXTO(LP_T_AVISO_DESCONECTAR,    "El PC se desconectará.",   LP_TRAD)
LP_TEXTO(LP_T_RESOLUCION,          "Resolución máxima",        LP_VISTO)
LP_TEXTO(LP_T_RES_ALTA,            "1080p alta calidad",       LP_VISTO)
LP_TEXTO(LP_T_RES_ALTA_NOTA,       "Da prioridad a una mayor calidad de vídeo y utiliza más datos.", LP_VISTO)
LP_TEXTO(LP_T_RES_ESTANDAR,        "1080p estándar",           LP_VISTO)
LP_TEXTO(LP_T_RES_ESTANDAR_NOTA,   "Da prioridad al rendimiento estable.", LP_VISTO)
LP_TEXTO(LP_T_RES_720,             "720p",                     LP_VISTO)
LP_TEXTO(LP_T_RES_NOTA_RED,        "La resolución visualizada dependerá de la calidad de tu conexión de red.", LP_VISTO)
LP_TEXTO(LP_T_RES_NOTA_REINICIAR,  "Para aplicar el cambio, tendrás que reiniciar el juego.", LP_VISTO)
LP_TEXTO(LP_T_RES_APLICAR,         "Aplicar y reiniciar",      LP_VISTO)

/* Al abrir un juego, debajo de su nombre (nº 10, 3:40 y 3:43) */
LP_TEXTO(LP_T_JUEGO_PREPARANDO,    "Preparando tu juego…",     LP_VISTO)
LP_TEXTO(LP_T_JUEGO_EN_BREVE,      "El juego comienza en breve…", LP_VISTO)

/* Etapas de la conexión */
LP_TEXTO(LP_T_ETAPA_PREPARANDO,    "Preparando…",              LP_TRAD)
LP_TEXTO(LP_T_ETAPA_BUSCANDO,      "Localizando el PC…",       LP_TRAD)
LP_TEXTO(LP_T_ETAPA_CONECTANDO,    "Conectando…",              LP_TRAD)
LP_TEXTO(LP_T_ETAPA_VIDEO,         "Preparando la imagen…",    LP_TRAD)
LP_TEXTO(LP_T_ETAPA_SONIDO,        "Preparando el sonido…",    LP_TRAD)
LP_TEXTO(LP_T_ETAPA_MANDO,         "Preparando el mando…",     LP_TRAD)

/* Errores */
LP_TEXTO(LP_T_ERR_GENERICO,        "Algo ha fallado. Vuelve a intentarlo.", LP_TRAD)
LP_TEXTO(LP_T_ERR_PC,              "El PC ha respondido con un error.", LP_TRAD)
LP_TEXTO(LP_T_ERR_CONEXION,        "No se ha podido conectar con el PC.", LP_TRAD)
LP_TEXTO(LP_T_ERR_PUERTOS,         "No se ha podido conectar. Revisa el cortafuegos del PC. Fuera de casa, Tailscale tiene que estar activo en el iPhone y en el PC.", LP_TRAD)
LP_TEXTO(LP_T_ERR_RED_BLOQUEA,     "Esta red bloquea la conexión. Prueba con otra red.", LP_TRAD)
LP_TEXTO(LP_T_ERR_SOLO_RED_LOCAL,  "Solo se puede añadir un PC de tu red local.", LP_TRAD)
LP_TEXTO(LP_T_ERR_DIRECCION,       "La dirección del PC no es válida.", LP_TRAD)
LP_TEXTO(LP_T_ERR_SEGURIDAD,       "No se ha podido comprobar que sea tu PC.", LP_TRAD)
LP_TEXTO(LP_T_ERR_CANCELADO,       "Se ha cancelado.",         LP_TRAD)
LP_TEXTO(LP_T_ERR_PIN,             "El PIN no es correcto.",   LP_TRAD)
LP_TEXTO(LP_T_ERR_EMPAREJAR,       "No se ha podido emparejar con el PC.", LP_TRAD)
LP_TEXTO(LP_T_ERR_EMPAREJANDO_YA,  "El PC sigue con el intento anterior. Cancélalo en el PC o vuelve a probar en 5 minutos.", LP_TRAD)
LP_TEXTO(LP_T_ERR_SESION_ABIERTA,  "Cierra el juego abierto en el PC, o reinicia el PC, y vuelve a emparejar.", LP_TRAD)
LP_TEXTO(LP_T_ERR_SIN_EMPAREJAR,   "Este iPhone no está emparejado con el PC.", LP_TRAD)
LP_TEXTO(LP_T_ERR_MAS_4K,          "La gráfica del PC no admite más de 4K.", LP_TRAD)
LP_TEXTO(LP_T_ERR_LANZAR,          "No se ha podido abrir el juego.", LP_TRAD)
LP_TEXTO(LP_T_ERR_SIN_ESCRITORIO,  "El PC no ofrece su escritorio. Abre un juego desde «Juegos».", LP_TRAD)
LP_TEXTO(LP_T_ERR_SIN_PANTALLA,   "El PC no puede capturar la pantalla. Comprueba que tenga una conectada y encendida.", LP_TRAD)
LP_TEXTO(LP_T_ERR_REANUDAR,        "No se ha podido volver al juego.", LP_TRAD)
LP_TEXTO(LP_T_ERR_SIN_AUDIO,       "El PC no tiene un dispositivo de sonido que se pueda capturar.", LP_TRAD)
LP_TEXTO(LP_T_ERR_SIN_VIDEO,       "No llega imagen del PC. Revisa el cortafuegos del PC.", LP_TRAD)
LP_TEXTO(LP_T_ERR_RED_LENTA,       "La conexión va mal. Baja la calidad o usa una red más rápida.", LP_TRAD)
LP_TEXTO(LP_T_ERR_INICIO_PC,       "El PC no ha podido empezar. Cierra lo que tenga contenido protegido o reinícialo.", LP_TRAD)
LP_TEXTO(LP_T_ERR_CODIFICAR,       "El PC no puede preparar la imagen. Quita el HDR o cambia la resolución.", LP_TRAD)
LP_TEXTO(LP_T_ERR_CORTADA,         "Se ha perdido la conexión con tu PC.", LP_TRAD)
