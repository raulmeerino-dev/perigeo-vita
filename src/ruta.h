#ifndef RUTA_H
#define RUTA_H
#include "nave.h"
enum { R_FIN, R_PLANO, R_SALIDA, R_CORRIGE, R_TRANSITO, R_PERI, R_CAPTURA, R_BAJA, R_FRENA, R_FINAL };
typedef struct {
    int fase;
    double salida,llegada,cuando;
    V3 impulso;
    const char *nombre;
} RutaNix;
double ruta_presupuesto(const Barco *b);
const char *ruta_paso(RutaNix *ruta,const Barco *b,double t);
#endif
