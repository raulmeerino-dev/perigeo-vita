#ifndef AVION_H
#define AVION_H
#include "nave.h"

void avion_plano(Plano *p);
int avion_es(const Nave *v);
void avion_pista(Barco *b, V3 com);
/* Coordenadas relativas a la base del depósito alado. Las tres primeras
   son las ruedas, las dos últimas detectan golpes de los marginales. */
extern const V3 avion_apoyo[5];
V3 avion_ala(V3 velocidad, double qd, double mach);
V3 avion_rodadura(V3 eje, V3 normal, V3 vt, double fn, double limite, int frena);
#endif
