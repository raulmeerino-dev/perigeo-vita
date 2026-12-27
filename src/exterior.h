#ifndef EXTERIOR_H
#define EXTERIOR_H
#include "escena.h"
int eva_activa(void);
int eva_permitida(void);
void eva_fin(void);
void eva_salir(int piloto);
int eva_paso(float dt);
V3 eva_foco(void);
Vista eva_camara(void);
void eva_dib(const Barco *b,const Cam *cam,V3 pos,Luz luz,double t);
void eva_hud(void);
void eva_mapa(int cuerpo);
#endif
