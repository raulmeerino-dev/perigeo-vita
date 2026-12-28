#ifndef ESCOLTA_H
#define ESCOLTA_H
#include "nave.h"

/* La patrulla pertenece al vuelo de prueba en curso. El líder ya
   está en t+dt cuando se avanza a sus dos puntos. */
void escolta_iniciar(const Barco *lider, double t);
void escolta_paso(const Barco *lider, double t, double dt);
const Barco *escolta_ver(int i);
void escolta_fin(void);
#endif
