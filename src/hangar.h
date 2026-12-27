/* Lo que comparten el hangar (hangar.c, con el modo fácil) y el taller de edición libre (taller.c). */
#ifndef HANGAR_H
#define HANGAR_H
#include "juego.h"
enum { CONSTRUIR, OPCIONES, PLANOS, NOMBRE, CONFIRMAR, FASES, ELEGIR };
enum { IZQ_X = 8, IZQ_W = 268, DER_X = 692, DER_W = 260, ARRIBA = 52, ABAJO = 506, MEDIO = 482, FILAS = 5 };
enum { OP_MOVER, OP_DUPLICAR, OP_QUITAR, OP_SEP, OP_LAT0, OP_LAT1, OP_PLANOS, OP_NOMBRE, OP_NUEVA, OP_REF, OP_SALIR, OP_MODO, OP_COPIAS, OP_ALTURA, OP_GIRO, OP_RAIZ, OP_FASES, OP_CENTROS, NOPS };
typedef struct { int modo, libre, sel, cat, cursor[NCATS], ref, zoom, foco; float giro, alza, dist, altu, zf, brillo, z0; } EstadoHangar; /* foco: 0 catálogo, 1 nave. z0: lo que sube la nave para no tocar el suelo */
extern EstadoHangar hg;
typedef struct { int grave; char s[112]; } Nota;
typedef struct { Nave v; Etapa e[16]; float mar[16], ep[16]; int ne, precio, tripu, impide, nn, piezas, estrecho[MAXP]; float dv, dvmar, masa, alto, lo, hi, ancho, energia; Nota nota[14]; V3 com, cot, cop; } Cuentas; /* centros de masas, de empuje y de presión */
extern Cuentas cu;
extern const u8 simetrias[6];
void calcula(const Plano *p);
void apunta(int clave);              /* anota el cambio para poder deshacerlo */
void deshacer(int d);
void lanza(void);
int elegida(void);                   /* pieza señalada en el catálogo, o -1 */
int catalogo_cuadro(void);           /* 1 si se ha tocado con el dedo la que ya estaba elegida */
void catalogo_dib(void);
void op_comun(int o, int d);         /* las opciones que valen en los dos modos */
int op_lista(int *op, int n);        /* elige con la cruceta o el dedo; 1 si se ha tocado la elegida */
void op_dib(const int *ops, int n, int op, const char *(*nombre)(int), const char *(*valor)(int));
Cam ojo(void);
int proy(const Cam *c, float x, float y, float z, float *px, float *py); /* de ejes de la nave a la pantalla */
void encuadra(float dt, float lo, float hi, float ancho);
/* taller.c */
void taller_entrar(void); void taller_cuadro(float dt); void taller_dib(void); const char *taller_pie(void); int taller_ocupado(void);
#endif
