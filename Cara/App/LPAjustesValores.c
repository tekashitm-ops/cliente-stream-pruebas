/* Tabla y cuenta copiadas de Limelight/ViewControllers/SettingsViewController.m
 * (Moonlight iOS, Copyright (c) 2014 Moonlight Stream; licencia GPLv3, LICENSE.txt). */
#include "LPAjustesValores.h"

#include <math.h>
#include <stdlib.h>

/* [C, nº 6, 4:01-4:04] siete pulsaciones cortas: del 8,0 al 11,4 % de la barra, 10,2 de media. */
#define BRILLO_PASO 0.1

const int lp_aj_kbps[] = {
    500, 1000, 1500, 2000, 2500, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000,
    12000, 15000, 18000, 20000, 30000, 40000, 50000, 60000, 70000, 80000, 100000,
    120000, 150000,
};
const size_t lp_aj_cuantos_kbps = sizeof lp_aj_kbps / sizeof lp_aj_kbps[0];

size_t lp_aj_kbps_cerca(int kbps)
{
    size_t cual = 0;
    for (size_t i = 1; i < lp_aj_cuantos_kbps; i++)
        if (abs(lp_aj_kbps[i] - kbps) < abs(lp_aj_kbps[cual] - kbps))
            cual = i;
    return cual;
}

int lp_aj_kbps_por_defecto(int ancho, int alto, int fps)
{
    static const struct { long pixeles; int factor; } tabla[] = {
        { 640L * 360, 1 }, { 854L * 480, 2 }, { 1280L * 720, 5 }, { 1920L * 1080, 10 },
        { 2560L * 1440, 20 }, { 3840L * 2160, 40 },
    };
    const size_t n = sizeof tabla / sizeof tabla[0];
    long pixeles = (long)ancho * alto;

    /* Por encima de 60 imágenes los datos ya no suben en proporción. */
    float por_fps = (fps <= 60 ? fps : (sqrtf(fps / 60.f) * 60.f)) / 30.f;

    float por_tamano = (float)tabla[n - 1].factor;
    for (size_t i = 0; i < n; i++) {
        if (pixeles <= tabla[i].pixeles) {
            if (pixeles == tabla[i].pixeles || i == 0)
                por_tamano = (float)tabla[i].factor;
            else
                por_tamano = ((float)(pixeles - tabla[i - 1].pixeles) / (tabla[i].pixeles - tabla[i - 1].pixeles))
                    * (tabla[i].factor - tabla[i - 1].factor) + tabla[i - 1].factor;
            break;
        }
    }

    int kbps = (int)round(por_tamano * por_fps) * 1000;
    return kbps < 100000 ? kbps : 100000;
}

/* A décimas enteras: si no, sumar y restar no vuelve al mismo sitio. */
double lp_aj_brillo(double ahora, int lado)
{
    const double nuevo = round((ahora + lado * BRILLO_PASO) * 100) / 100;
    return nuevo > 0 ? (nuevo < 1 ? nuevo : 1) : 0;
}
