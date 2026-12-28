/* Dibujo 2D, texto y modelos. */
#ifndef DIB_H
#define DIB_H
#include "plat.h"
#define TINTA 0xff22140eu
#define PANEL 0xe632211au
#define PANEL2 0xf04a3427u
#define CREMA_ 0xffe0ebf4u
#define GRIS_ 0xffb5a698u
#define CORAL_ 0xff4e6bf2u
#define TURQ_ 0xffb4c04au
#define ORO_ 0xff4fb8f0u
#define ROJO_ 0xff4a4ae8u
typedef struct { char id[24]; int nv, ni; float *pos; s8 *nor; u8 *alb; u16 *idx; float alto, radio, bajo;
                 int nn, nc; float *un, *lado; u16 *cn, *vc, *vt; u8 *ca; } Modelo; /* normales y colores distintos: se ilumina cada uno una vez */
extern Modelo modelos[96]; extern int nmodelos;
int modelo(const char *id);
typedef struct { V3 pos, d, ar, at; M4 vp; float f; } Cam;     /* derecha, arriba, atrás; f: focal en píxeles */
Cam camara(V3 pos, V3 mira, V3 arriba, float fov, float cerca, float lejos);
int proyecta(const Cam *c, V3 rel, float *x, float *y);          /* rel: respecto a la cámara */
typedef struct { V3 sol; float luz, amb; float niebla; float nc[3]; float emite, calido; } Luz; /* calido: 0 mediodía, 1 ocaso */
void modelo_dib(int m, const M4 *mundo, const Cam *c, const Luz *l);
int cam_ve(const Cam *c, float x, float y, float z, float r, float min); /* esfera dentro del encuadre y de min píxeles o más */
/* Varias piezas rígidas en un solo dibujo: giro sobre Z y desplazamiento en ejes de w. */
void lote_pata(int m, float ang, float x, float y, float z, float e, float amb, V3 carrera);
void lote_pieza(int m, float ang, float x, float y, float z, float emite, float amb, int pr);
void lote_cuadro(void);
float *ordena_tris(const float *pos, int paso, u16 *idx, int ni);
int tris_visibles(const float *lado, int ni, float min);          /* índices con triángulos de lado >= min */
void lote_dib(const M4 *w, const Cam *c, const Luz *l);
void modelo_luz(const Modelo *m, const float *sol, const float *medio, const Luz *l, u32 *color); /* un color por cada m->nc */
void malla_dib(const Modelo *m, const M4 *mundo, const Cam *c, const Luz *l);
void dib_iniciar(void);
void d2_fin(void);                                               /* vacía lo pendiente */
void rect(float x, float y, float w, float h, u32 c);
void rectv(float x, float y, float w, float h, u32 arriba, u32 abajo);
void marco(float x, float y, float w, float h, float g, u32 c);
void linea(float x0, float y0, float x1, float y1, float g, u32 c);
void tri2(float ax, float ay, float bx, float by, float cx, float cy, u32 c);
void disco(float x, float y, float r, u32 c);
void arco(float x, float y, float r0, float r1, float a0, float a1, u32 c);
enum { T_PEQ, T_NOR, T_TIT, T_GRA };
enum { IZQ, CEN, DER };
float texto(int f, float x, float y, u32 c, int al, const char *fmt, ...) __attribute__((format(printf, 6, 7)));
float ancho_texto(int f, const char *s);
int parrafo(int f, float x, float y, float w, u32 c, const char *s); /* devuelve el alto */
extern const M4 M2D;
int textura_jpg(const char *nombre, int alfa, int repetir);
#endif
