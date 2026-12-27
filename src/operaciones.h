#ifndef OPERACIONES_H
#define OPERACIONES_H
#include "escena.h"
/* Dos rangos libres del registro de hitos de 0.12. */
enum { OP_INICIO=18, OP_TOTAL=8, OP_TEC=26, OP_NTEC=6 };
int op_actual(void);
const char *op_rumbo(const Barco *b,double t,V3 *d);
void op_ciclar(Barco *b);
int op_plataforma(const Barco *b);
void op_cuadro(float dt);
void op_reinicia(void);
int op_mando(void);
int op_remoto(void);
int op_camara(const Barco *b,V3 *foco,V3 *mira,V3 *vertical,float *dist);
void op_pantalla(void);
void movil_mini(float x,float y,float tam,float giro);
int op_contacto(int id,double t,V3 *r,V3 *v);
const char *op_accion(const Barco *b,int alternativa);
int op_empezar(Barco *b,int alternativa);
int op_avanza(Barco *b,double t);
int op_en_curso(void);
void op_hud(const Barco *b,int mapa);
void op_escena(const Barco *b,double t,const Cam *cam,V3 pos,Luz luz);
void op_mapa(const Barco *b,double t);
void puesto_mini(float x,float y,float tam,float giro);
#endif
