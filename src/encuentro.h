#ifndef ENCUENTRO_H
#define ENCUENTRO_H
#include "mundo.h"
typedef struct { double t,distancia,velocidad; V3 nave,otra; } Paso;
int paso_orbital(const Tramo *s,double desde,V3 r,V3 v,double ahora,Paso *p);
void encuentro_dib(const Tramo *tr,int n,int edita);
void encuentro_inicio(void);
void encuentro_confirmar(void);
#endif
