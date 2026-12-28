#ifndef OPERACIONES_H
#define OPERACIONES_H
#include "escena.h"
/* Dos rangos libres del registro de hitos de 0.12. */
enum { OP_INICIO=18, OP_TOTAL=8, OP_TEC=26, OP_NTEC=6 };
int op_actual(void);
int op_destinos(int c,int vecino,int *ids,int capacidad);
const char *op_candidato(int id,int *astro,V3 *r,V3 *v);
int op_marcar_orbita(int id);
const char *op_orbital(int cuerpo,double t,V3 *r,V3 *v);
void op_abrir(int opcionales);
const char *op_mision(int opcionales);
int op_restantes(void);
const char *op_rumbo(const Barco *b,double t,V3 *d);
void op_ciclar(Barco *b);
int op_plataforma(const Barco *b);
void op_cuadro(float dt);
void op_reinicia(void);
int op_mando(void);
int op_remoto(void);
float op_zoom(void);
int op_camara(const Barco *b,V3 *foco,V3 *mira,V3 *vertical,float *dist);
void op_pantalla(void);
void movil_mini(float x,float y,float tam,float giro);
int op_contacto(int id,double t,V3 *r,V3 *v);
const char *op_accion(const Barco *b,int alternativa);
int op_empezar(Barco *b,int alternativa);
int op_avanza(Barco *b,double t);
/* 0 no disponible, -1 fuera de horizonte, 1 superficie, 2 contacto.
   Lugar con la orientación actual del astro y tiempo restante en segundos. */
int op_prever_caida(const Barco *b,double t,V3 *lugar,double *segundos);
int op_en_curso(void);
void op_hud(const Barco *b,int mapa);
void op_escena(const Barco *b,double t,const Cam *cam,V3 pos,Luz luz);
void op_mapa(const Barco *b,double t);
void puesto_mini(float x,float y,float tam,float giro);
#endif
