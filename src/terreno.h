/* Luz del sol, atmósfera y terreno por trozos. */
#ifndef TERRENO_H
#define TERRENO_H
#include "dib.h"
#include "mundo.h"
typedef struct { float s[3], a[3], dia, cal; } Sol1;     /* sol directo, ambiente, día 0..1 y calidez del ocaso */
const Sol1 *sol_en(int c, float el);                     /* el: seno de la altura del sol sobre el horizonte */
float aire_rel(int c, double alt);                       /* densidad visual, 1 a nivel 0 */
void terreno_iniciar(void);
void terreno_tic(void);                                  /* una vez por cuadro */
/* P: centro del cuerpo respecto a la cámara. disco 0: cielo y borde; >0: sombra y bruma sobre la esfera, con esa opacidad. */
void aire_dib(const Cam *k, int c, V3 P, V3 sol, float disco, int fino);
/* opaco: 1 normal, 0 solo va creando trozos, y en medio se funde con lo que haya detrás. */
void terreno_dib(const Cam *k, int c, V3 pos, double t, V3 sol, int precarga, float opaco, const V3 *faro);
int hay_terreno(int c);
extern int terreno_cupo, terreno_dibujados, terreno_creados, terreno_urgente;
#endif
