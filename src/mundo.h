/* Sistema solar, terreno y órbitas. */
#ifndef MUNDO_H
#define MUNDO_H
#include "base.h"
enum { LUMBRE, CENIZA, BRISA, GUIJA, NACAR, COBALTO, VENDAVAL, NCUERPOS };
static inline int sistema_talos(int c) { return c==BRISA || c==GUIJA || c==NACAR; }
static inline int hay_traslado(int a,int b) { return a==b || (sistema_talos(a) && sistema_talos(b)); }
typedef struct {
    const char *nombre;
    int padre;
    double radio, g, a, incl, fase;   /* fase: posición en t=0 */
    double dia;                       /* segundos; 0 = acoplado a su órbita */
    double atm, rho0, escala;         /* techo (m), densidad al nivel 0 y altura de escala */
    float cielo[3];
    float cien[5];                    /* ciencia: suelo, aire bajo, aire alto, espacio bajo, espacio alto */
    /* calculados */
    double mu, soi, n, giro, giro0;
} Cuerpo;
extern Cuerpo cuerpos[NCUERPOS];
void mundo_iniciar(void);
double densidad(int c, double h);
void cuerpo_estado(int c, double t, V3 *r, V3 *v);    /* respecto a su padre */
V3 cuerpo_abs(int c, double t);                       /* respecto a la estrella */
double cuerpo_giro(int c, double t);
static inline V3 a_fijo(int c, V3 r, double t) { return rotz(r, -cuerpo_giro(c, t)); }
static inline V3 a_inercial(int c, V3 r, double t) { return rotz(r, cuerpo_giro(c, t)); }

/* Terreno: n es unitario en ejes fijos al cuerpo. */
float ruido(float x, float y, float z);
double altura(int c, V3 n);                           /* puede ser negativa: fondo marino */
double suelo(int c, V3 n);                            /* superficie sólida o de agua */
int es_agua(int c, V3 n);
void color_suelo(int c, V3 n, double h, float pend, float *rgb);
enum { Z_LLANO, Z_MONTE, Z_AGUA, Z_COSTA, Z_POLO, Z_DESIERTO, Z_CRATER, Z_BASE, NZONAS };
extern const char *zonas[NZONAS];
int zona(int c, V3 n);
extern V3 base_dir;                                   /* centro espacial, ejes fijos de Talos */
#define BASE_H_M 65.0

/* Órbitas */
void kepler(double mu, V3 r0, V3 v0, double dt, V3 *r, V3 *v);
typedef struct { double a, e, incl, pe, ap, per, nu, mu, h; V3 ex, ey, en; double tpe; } Orbita;
Orbita orbita(double mu, V3 r, V3 v);                 /* tpe: segundos hasta el periapsis */
V3 orbita_punto(const Orbita *o, double nu);
double orbita_tiempo(const Orbita *o, double nu);     /* segundos desde el periapsis hasta nu */
enum { FIN_NADA, FIN_ESCAPE, FIN_ENCUENTRO, FIN_IMPACTO, FIN_AIRE };
typedef struct { int cuerpo, fin, destino; double t0, t1; V3 r, v; Orbita o; } Tramo;
/* Cónicas enlazadas desde (cuerpo, r, v, t). Devuelve el número de tramos. */
int trayectoria(int cuerpo, V3 r, V3 v, double t, Tramo *out, int max);
/* Si (r,v) ha cambiado de esfera de influencia, lo convierte. */
int cambiar_soi(int *cuerpo, V3 *r, V3 *v, double t);
#endif
