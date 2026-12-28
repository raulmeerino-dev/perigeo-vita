#ifndef TRANSFERENCIA_H
#define TRANSFERENCIA_H
#include "mundo.h"

/* Estados simultáneos, en el sistema inercial del astro común.
   Los impulsos se suman a la velocidad en los dos instantes absolutos. */
typedef struct { double salida,llegada; V3 dv1,dv2; } Transferencia;
int transferencia(int c,V3 r,V3 v,V3 meta,V3 vel,double ahora,Transferencia *plan);
/* Presupuesto de tiempo en segundos desde ahora, incluida la espera. */
int transferencia_limite(int c,V3 r,V3 v,V3 meta,V3 vel,double ahora,double duracion,Transferencia *plan);

/* Corrección inmediata. dt es el tiempo restante hasta la cita. */
int transferencia_ajuste(int c,V3 r,V3 v,V3 meta,V3 vel,double dt,V3 *dv1,V3 *dv2);
/* El objetivo gira con la luna. La llegada se fija a 10,5 km sobre el
   radio medio para que haya tiempo de frenar y buscar suelo firme. */
int transferencia_suelo(int c,V3 r,V3 v,V3 sitio,double t,double llegada,Transferencia *plan);
#endif
