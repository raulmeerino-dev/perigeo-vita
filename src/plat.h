/* Frontera con el sistema: plat_vita.c en la consola, host/plat_host.c en las pruebas. */
#ifndef PLAT_H
#define PLAT_H
#include "base.h"
#define ANCHO 960
#define ALTO 544
typedef struct { float x, y, z; u32 c; } VC;
typedef struct { float x, y, z, u, v; } VT;

enum { B_CRUZ = 1, B_CIRC = 2, B_CUAD = 4, B_TRI = 8, B_ARR = 16, B_ABA = 32, B_IZQ = 64, B_DER = 128,
       B_L = 256, B_R = 512, B_START = 1024, B_SELECT = 2048 };
typedef struct {
    u32 pul, nue;             /* pulsados y recién pulsados */
    u32 rep;                  /* recién pulsados, con repetición al mantener */
    float lx, ly, rx, ry;     /* -1..1 con zona muerta; y positiva hacia abajo */
    int toque, toque_nuevo;   /* dedos en pantalla */
    float tx, ty, pellizco;   /* primer dedo; cambio de distancia entre dos dedos */
} Entrada;
extern Entrada en;

void *plat_gpu(size_t n);              /* memoria fija visible por la GPU */
void *plat_cuadro(size_t n);           /* memoria de este fotograma; NULL si se agota */
int plat_textura(int w, int h, const u32 *px, int repetir);
void plat_estado(int prueba, int escribe, int suma);
void plat_color(const M4 *m, const VC *v, const u16 *idx, int n);
void plat_tex(const M4 *m, const VT *v, const u16 *idx, int n, int tex, u32 tinte);
/* idx == NULL: vértices en orden, n como mucho 65535 */

void *plat_leer(const char *nombre, int *n);              /* de los datos del juego; free() */
int plat_guardar(const char *nombre, const void *d, int n);
int plat_cargar(const char *nombre, void *d, int n);      /* devuelve bytes leídos */

void juego_iniciar(void);
void juego_cuadro(float dt);           /* lógica y dibujo */
extern int juego_salir;
void audio_mezcla(int16_t *out, int n); /* estéreo, 48 kHz, desde otro hilo */
#endif
