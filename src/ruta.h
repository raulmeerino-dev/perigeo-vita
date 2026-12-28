#ifndef RUTA_H
#define RUTA_H
#include "nave.h"
enum { R_FIN, R_PLANO, R_SALIDA, R_CORRIGE, R_TRANSITO, R_PERI, R_CAPTURA, R_BAJA, R_AFINA, R_FRENA, R_FINAL,
       R_SUBIR, R_CIRC, R_ESCAPE, R_VOLVER, R_AJUSTAR, R_SOLTA, R_REENTRA, R_PARA, R_CAPTURA_TALOS };
typedef struct {
    int fase, encuentro; /* índice de flota + 1 o NFLOTA + 1 para operación, + 2 para órbita */
    int luna,destino,aterrizar,solo_ascenso;
    double altura;
    V3 normal,normal_final;
    double salida,llegada,cuando;
    V3 impulso, sitio, marca;
    double pendiente,pendiente_inicial;
    const char *nombre;
} RutaNix;
static inline int ruta_luna(const RutaNix *p) { return p->luna==NACAR?NACAR:GUIJA; }
static inline V3 plano_lunar(int luna)
{
    return v3(0,-sin(cuerpos[luna].incl),cos(cuerpos[luna].incl));
}
double ruta_reserva_descenso(int luna);
const char *ruta_apoyos(const Barco *b);
void ruta_zona(RutaNix *p,int luna,V3 u);
void ruta_sitio(RutaNix *ruta,const Barco *b,double t);
const char *ruta_retorno(RutaNix *ruta,const Barco *b,double t);
int ruta_capsula(const Barco *b);
double ruta_presupuesto(const Barco *b);
const char *ruta_paso(RutaNix *ruta,const Barco *b,double t);
#endif
