#ifndef ESCOLTA_H
#define ESCOLTA_H
#include "nave.h"

/* La patrulla pertenece al vuelo de prueba en curso. El líder ya
   está en t+dt cuando se avanza a sus dos puntos. */
void escolta_iniciar(const Barco *lider, double t);
void escolta_paso(const Barco *lider, double t, double dt);
const Barco *escolta_ver(int i);
/* Ejecutar solo después de comprobar el estado de ambos puntos. */
void escolta_soltar(int i,int grupo,int energia,V3 *r,V3 *v);
void escolta_fin(void);
#endif
