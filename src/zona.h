#ifndef ZONA_H
#define ZONA_H
#include "escena.h"
void zona_abrir(int c);
/* -1 cancelar, cero editar, cuerpo guardar, cuerpo + NCUERPOS viajar. */
int zona_editar(float dt);
void zona_dibujar(int c);
#endif
