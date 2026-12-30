/* La piel neutra de la pantalla de inicio: los mismos nombres que la otra, con valores y dibujos elegidos por nosotros.
 * Puntos del lienzo de 1920x1080; colores 0xRRGGBB. */
#ifndef LP_PIEL_INICIO_H
#define LP_PIEL_INICIO_H

#include "../Nucleo/lp_trazo.h"

#define LP_PIEL_BORDE_IZQUIERDA 80.0
#define LP_PIEL_BORDE_DERECHA 80.0
#define LP_PIEL_BORDE_ABAJO 1040.0
#define LP_PIEL_BORDE_ARRIBA 60.0
#define LP_PIEL_PESTANAS_X 90.0
#define LP_PIEL_PESTANAS_Y 70.0
#define LP_PIEL_PESTANAS_ANCHO 330.0
#define LP_PIEL_PESTANAS_ALTO 90.0
#define LP_PIEL_PESTANAS_COLOR 0x20262b
#define LP_PIEL_PESTANA_X 95.0
#define LP_PIEL_PESTANA_Y 75.0
#define LP_PIEL_PESTANA_LADO 80.0
#define LP_PIEL_PESTANA_SALTO 120.0
#define LP_PIEL_PESTANA_COLOR 0x3d6b62
#define LP_PIEL_PESTANA_APAGADA 0.6
#define LP_PIEL_PESTANA_BRILLO_SITIOS { 0.0, 0.15, 0.3, 0.45, 0.6, 0.75, 0.9, 1.0 }
#define LP_PIEL_PESTANA_BRILLO_LUCES { 0.0, 0.1, 0.2, 0.4, 0.6, 0.8, 0.9, 1.0 }
#define LP_PIEL_PESTANA_BRILLO_COLOR 0xc0ffe8
#define LP_PIEL_PESTANA_BRILLO_ALFA 0.08
/* El nombre de la que tiene el foco: debajo y centrado en ella, sin salirse por la izquierda del título. */
#define LP_PIEL_PESTANA_NOMBRE_X 90.0
#define LP_PIEL_PESTANA_NOMBRE_BASE 214.0
#define LP_PIEL_PESTANA_NOMBRE_MAYUSCULA 19.0
#define LP_PIEL_TITULO_X 90.0
#define LP_PIEL_TITULO_BASE 290.0
#define LP_PIEL_TITULO_MAYUSCULA 30.0
#define LP_PIEL_TITULO_LINEA 50.0
#define LP_PIEL_TITULO_HUECO 24.0
#define LP_PIEL_TITULO_EN_CURSO 130.0
#define LP_PIEL_AYUDA_Y 990.0
#define LP_PIEL_AYUDA_L1_X 90.0
#define LP_PIEL_AYUDA_R1_X 150.0
#define LP_PIEL_AYUDA_ANCHO 36.0
#define LP_PIEL_AYUDA_ALTO 26.0
#define LP_PIEL_AYUDA_RADIO 6.0
#define LP_PIEL_AYUDA_COLOR 0x9fb0ab
#define LP_PIEL_AYUDA_LETRA 0x14201d
#define LP_PIEL_AYUDA_LETRA_MAYUSCULA 14.0
#define LP_PIEL_AYUDA_TEXTO_X 205.0
#define LP_PIEL_AYUDA_TEXTO_BASE 1000.0
#define LP_PIEL_AYUDA_TEXTO_MAYUSCULA 21.0
#define LP_PIEL_BOTON_CENTRO_X 1670.0
#define LP_PIEL_BOTON_CENTRO_Y 985.0
#define LP_PIEL_BOTON_ANCHO 320.0
#define LP_PIEL_BOTON_ALTO 84.0
#define LP_PIEL_BOTON_COLOR 0xd8f3ea
#define LP_PIEL_BOTON_LETRA 0x0d1a17
#define LP_PIEL_BOTON_MAYUSCULA 21.0
#define LP_PIEL_BOTON_MARGEN 36.0
#define LP_PIEL_FOCO_SEPARA 10.0
#define LP_PIEL_FOCO_GROSOR 5.0
#define LP_PIEL_FOCO_COLOR 0x6fe0c0
#define LP_PIEL_CANCELAR_X 105.0
#define LP_PIEL_CANCELAR_Y 990.0
#define LP_PIEL_CANCELAR_LADO 30.0
#define LP_PIEL_CANCELAR_TEXTO_X 135.0
#define LP_PIEL_CANCELAR_TEXTO_BASE 1000.0
#define LP_PIEL_CANCELAR_MAYUSCULA 21.0
#define LP_PIEL_BARRA_DERECHA 1830.0
#define LP_PIEL_BARRA_CENTRO 90.0
#define LP_PIEL_BARRA_MAYUSCULA 21.0
#define LP_PIEL_BARRA_BATERIA_HUECO 40.0
#define LP_PIEL_BARRA_PORCENTAJE_HUECO 12.0
#define LP_PIEL_BARRA_WIFI_HUECO 40.0
#define LP_PIEL_BARRA_APAGADO 0.3
#define LP_PIEL_ORBE_X 960.0
#define LP_PIEL_ORBE_Y 520.0
#define LP_PIEL_ORBE_RADIO 320.0
#define LP_PIEL_ORBE_DENTRO 0x0e2b26
#define LP_PIEL_ORBE_BORDE 0x16453c
#define LP_PIEL_ORBE_LISO 0.4
#define LP_PIEL_ORBE_FILO 0x16453c
#define LP_PIEL_ORBE_FILO_DESDE 0.95
#define LP_PIEL_SUELO_DESDE 900.0
#define LP_PIEL_SUELO_HASTA 1080.0
#define LP_PIEL_HUECO 0xff000000u
#define LP_PIEL_HALO_ACABA 900.0
#define LP_PIEL_LANZA_SALE { 0.0, 120.0 }
#define LP_PIEL_LANZA_BARRA_SALE { 60.0, 160.0 }
#define LP_PIEL_LANZA_BARRA_VUELVE { 1800.0, 1900.0 }
#define LP_PIEL_LANZA_ENTRANTE { 1950.0, 2070.0 }
#define LP_PIEL_LANZA_ANIMACION 60.0
#define LP_PIEL_LANZA_LADO 88.0
#define LP_PIEL_LANZA_X 90.0
#define LP_PIEL_LANZA_Y 84.0
#define LP_PIEL_LANZA_RADIO 12.0
#define LP_PIEL_LANZA_HUECO 0x24322f
#define LP_PIEL_LANZA_TEXTO_X 204.0
#define LP_PIEL_LANZA_NOMBRE_BASE 128.0
#define LP_PIEL_LANZA_LINEA_BASE 168.0
#define LP_PIEL_LANZA_LINEA_MAYUSCULA 17.0
#define LP_PIEL_LANZA_ANCHO 620.0
#define LP_PIEL_PASO_ANIMACION 300.0

#define LP_PIEL_ESTRELLAS {\
    { 5.0, 16.0, 0x1c6656, 0x1c6656, 0.3, 2, 1 },\
    { 3.0, 16.0, 0x3fae94, 0x1c6656, 0.3, 2, 1 },\
    { 4.0, 20.0, 0x8fe6d0, 0x1f7a66, 0.4, 2, 1 },\
    { 5.0, 28.0, 0xd0fff2, 0x1f7a66, 0.4, 2, 1 },\
    { 9.0, 44.0, 0xffffff, 0x2a9a80, 0.5, 2, 1 },\
    { 10.0, 36.0, 0x8fe6d0, 0x2a9a80, 0.4, 2, 1 } }

#define LP_PIEL_ESTRELLAS_CAE 2.0

#define LP_PIEL_FONDO_X { 0.0, 1920.0 }
#define LP_PIEL_FONDO_Y { 0.0, 500.0, 900.0 }
#define LP_PIEL_FONDO { { 0x05090a, 0x05090a }, { 0x0c1415, 0x0c1415 }, { 0x101a1b, 0x101a1b } }
#define LP_PIEL_SUELO { 0x162324, 0x162324 }
#define LP_PIEL_HALO_RADIOS { 330.0, 400.0, 500.0, 600.0 }
#define LP_PIEL_HALO_UNO(c) { c, LP_PIEL_HUECO, LP_PIEL_HUECO, LP_PIEL_HUECO, c, LP_PIEL_HUECO, LP_PIEL_HUECO,\
      LP_PIEL_HUECO, c, LP_PIEL_HUECO, LP_PIEL_HUECO, LP_PIEL_HUECO, c, LP_PIEL_HUECO, LP_PIEL_HUECO, LP_PIEL_HUECO }
#define LP_PIEL_HALO { LP_PIEL_HALO_UNO(0x184840), LP_PIEL_HALO_UNO(0x143630), LP_PIEL_HALO_UNO(0x112622),\
      LP_PIEL_HALO_UNO(0x0f1c1b) }

#define LP_PIEL_PASO_AYUDA { 0.0, 200.0 }
#define LP_PIEL_PASO_PESTANAS { 0.0, 200.0 }
#define LP_PIEL_PASO_CUERPO { 0.0, 200.0 }
#define LP_PIEL_PASO_ENTRANTE { 200.0, 400.0 }

/* Dibujos sencillos, hechos aquí. */
#define LP_PIEL_BORROSO_RADIO 340.0
#define LP_PIEL_BORROSO_SITIOS { 0, 0.1, 0.2, 0.3, 0.4, 0.5, 0.6, 0.75, 0.9, 1 }
#define LP_PIEL_BORROSO_COLORES { 0x1f5a50, 0x1d554c, 0x1b5048, 0x194b43, 0x17463f, 0x15413b, 0x133c36, 0x113732, 0x10332e, 0x10332e }
#define LP_PIEL_BORROSO_ALFAS { 1, 1, 1, 1, 1, 1, 1, 0.9, 0.5, 0 }
#define LP_PIEL_BORROSO_ESTRELLAS {\
    { 16, 60, 0x2f8a78, 0x2f8a78, 0.5, 2, 0.0 }, { 16, 60, 0x2f8a78, 0x2f8a78, 0.5, 2, 0.0 }, { 16, 60, 0x2f8a78, 0x2f8a78, 0.5, 2, 0.1 },\
    { 16, 60, 0x2f8a78, 0x2f8a78, 0.5, 2, 0.4 }, { 18, 66, 0x3a9a86, 0x3a9a86, 0.5, 2, 0.6 }, { 18, 66, 0x3a9a86, 0x3a9a86, 0.5, 2, 0.6 } }
#define LP_PIEL_DIBUJO_WIFI_PUNTO { 30, 24, { { "O 15 21 3", 0, 0xffffff, 1 } } }
#define LP_PIEL_DIBUJO_WIFI_1 { 30, 24, { { "M 10 15 C 13 12.5 17 12.5 20 15", 3, 0xffffff, 1 } } }
#define LP_PIEL_DIBUJO_WIFI_2 { 30, 24, { { "M 5.5 10 C 11 5.5 19 5.5 24.5 10", 3, 0xffffff, 1 } } }
#define LP_PIEL_DIBUJO_WIFI_3 { 30, 24, { { "M 1.5 5 C 9 -1 21 -1 28.5 5", 3, 0xffffff, 1 } } }
#define LP_PIEL_DIBUJO_BATERIA { 40, 20, {\
    { "R 1 1 34 18 4", 2, 0xffffff, 1 }, { "R 36.5 6.5 3 7 1", 0, 0xffffff, 1 } } }
#define LP_PIEL_DIBUJO_CARGA_1 { 40, 20, { { "R 5 5 7 10 1", 0, 0xffffff, 1 } } }
#define LP_PIEL_DIBUJO_CARGA_2 { 40, 20, { { "R 14.5 5 7 10 1", 0, 0xffffff, 1 } } }
#define LP_PIEL_DIBUJO_CARGA_3 { 40, 20, { { "R 24 5 7 10 1", 0, 0xffffff, 1 } } }
#define LP_PIEL_DIBUJO_RAYO { 40, 20, { { "M 20 -2 L 12 11 L 17 11 L 15 22 L 24 8 L 19 8 Z", 0, 0xffd34d, 1 } } }
#define LP_PIEL_DIBUJO_CANCELAR { 30, 30, {\
    { "O 15 15 15", 0, 0x9fb0ab, 1 }, { "M 10 10 L 20 20 M 20 10 L 10 20", 3, 0x14201d, 1 } } }
#define LP_PIEL_DIBUJO_PESTANA_1 { 44, 36, {\
    { "R 1.5 1.5 41 25 3", 3, 0xffffff, 1 }, { "R 14 32 16 3 1", 0, 0xffffff, 1 } } }
#define LP_PIEL_DIBUJO_PC_SOLO { 44, 36, {\
    { "R 1.5 1.5 41 25 3", 3, 0xffffff, 1 }, { "R 14 32 16 3 1", 0, 0xffffff, 1 } } }
#define LP_PIEL_DIBUJO_PC_AVISO { 50, 42, {\
    { "R 1.5 1.5 41 25 3", 3, 0xffffff, 1 }, { "R 14 32 16 3 1", 0, 0xffffff, 1 },\
    { "O 40 32 9", 0, 0xff8a5c, 1 }, { "R 38.8 26.5 2.4 7 1 O 40 36.8 1.4", 0, 0x14201d, 1 } } }
#define LP_PIEL_DIBUJO_PC_SALIR { 60, 50, {\
    { "R 1.5 15.5 41 25 3", 3, 0xffffff, 1 }, { "R 14 46 16 3 1", 0, 0xffffff, 1 },\
    { "M 48 2 L 58 12 M 58 2 L 48 12", 3, 0xffffff, 1 } } }
#define LP_PIEL_DIBUJO_JUEGO { 36, 36, {\
    { "R 0 0 16 16 3 R 20 0 16 16 3 R 0 20 16 16 3 R 20 20 16 16 3", 0, 0xffffff, 1 } } }
#define LP_PIEL_DIBUJO_PESTANA_2 { 46, 30, {\
    { "M 11 28 C -1 28 -1 13 10 13 C 11 -1 31 -1 33 10 C 47 9 47 28 35 28 Z", 3, 0xffffff, 1 } } }
#define LP_PIEL_DIBUJO_PESTANA_3 { 34, 34, {\
    { "O 13 13 11 M 21 21 L 32 32", 4, 0xffffff, 1 } } }

#endif
