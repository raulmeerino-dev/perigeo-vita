/* Mundo 3D: cielo, planetas, terreno, naves, partículas y mapa. */
#ifndef ESCENA_H
#define ESCENA_H
#include "campana.h"
#include "dib.h"
void escena_iniciar(void);
void edificio_mini(int taller,float giro);
void escena_estela(const Cam *cam,const M4 *m);
void escena_impacto(int cuerpo,V3 pos,V3 velocidad,float escala,int cerca);
void escena_reiniciar(void);                                  /* borra restos y partículas */
void escena_eventos(const Barco *b, double t);                /* convierte eventos en restos y fuego */
void escena_simular(const Barco *b, double t, float dt);
typedef struct { float giro, alza, dist; } Vista;
void escena_vuelo(const Barco *b, double t, Vista *v, int precarga);
void escena_base(double t, float fase, int foco);             /* centro espacial */
typedef struct { const Nave *v; V3 pos; float giro; int brilla; } Suelta;   /* conjunto suelto: pos y giro de su raíz, en ejes de la nave */
typedef struct { double z0; int n; Suelta s[2]; } Montaje;                /* z0: lo que sube la nave sobre el suelo */
double hangar_suelo(const Nave *v);                           /* lo que sube la nave para apoyarse */
void escena_hangar(const Nave *v, float giro, float alza, float dist, float altura, uint64_t resalta, const Montaje *mo);
void escena_planeta(int c, double t, float giro, float dist, float px); /* fondo de menús */
void nave_dib(const Nave *v, V3 p, Q q, const Cam *c, Luz l, float gas, int patas, int solares, float semi, float aire, uint64_t resalta); /* resalta: bit por grupo */
void pieza_dib(int p, float x, float y, float tam, float giro);  /* miniatura 3D */
void piloto_dib(int id, float x, float y, float tam, float giro); /* id de Barco.piloto, desde 1 */
void nave_mini(const Nave *v, float x, float y, float w, float h, float giro);
typedef struct { int foco; float giro, alza; double dist; } VistaMapa; /* foco: cuerpo, o -1 la nave */
void escena_mapa(const Barco *b, double t, VistaMapa *m, const Tramo *tr, int nt, const Tramo *tn, int nn);
int escena_localiza(V3 r,float *x,float *y);
int mapa_superficie(int cuerpo,float x,float y,V3 *u);
int mapa_visible(int cuerpo,V3 u,float *x,float *y);
int mapa_punto(int cuerpo, V3 r, float *x, float *y);
double mapa_instante(const Barco *b, double t, float x, float y, float margen);
void esfera_actitud(const Barco *b, double t, float x, float y, float r);
extern float sacudida;
#endif
