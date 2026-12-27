#ifndef RUTA_H
#define RUTA_H
#include "nave.h"
enum { R_FIN, R_PLANO, R_SALIDA, R_CORRIGE, R_TRANSITO, R_PERI, R_CAPTURA, R_BAJA, R_FRENA, R_FINAL,
       R_SUBIR, R_CIRC, R_ESCAPE, R_VOLVER, R_AJUSTAR, R_SOLTA, R_REENTRA, R_PARA };
typedef struct {
    int fase;
    double salida,llegada,cuando;
    V3 impulso, sitio;
    double pendiente,pendiente_inicial;
    const char *nombre;
} RutaNix;
void ruta_sitio(RutaNix *ruta,const Barco *b,double t);
const char *ruta_retorno(RutaNix *ruta,const Barco *b,double t);
int ruta_capsula(const Barco *b);
double ruta_presupuesto(const Barco *b);
const char *ruta_paso(RutaNix *ruta,const Barco *b,double t);
#endif
