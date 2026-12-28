#ifndef CITA_H
#define CITA_H
#include "transferencia.h"
#include "nave.h"

enum { C_SALIDA=1, C_CORRIGE, C_FRENA, C_CIERRE, C_TRASLADO };
typedef struct {
    int fase, cuerpo;
    const char *nombre;
    Transferencia ruta;
    double cuando;
    V3 impulso;
} Cita;
int cita_motor(void);
int cita_vecino(void);
const char *cita_satelite(int *astro,V3 *r,V3 *v);
int cita_contacto(const Cita *c,V3 *r,V3 *v);
const char *cita_plan(Cita *c,const Barco *b,int encargo,double reserva);
const char *cita_siguiente(Cita *c);
#endif
