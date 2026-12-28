/* Lo que comparten las pantallas. Cada módulo dibuja y maneja la suya. */
#ifndef JUEGO_H
#define JUEGO_H
#include "audio.h"
#include "campana.h"
#include "dib.h"
#include "escena.h"
#define NOMBRE_JUEGO "SPACE EMPEROR"
typedef struct { u8 camara, tacto, mando, zona, invertir, cabeceo, detalle, ocultar, grafica; } Preferencias;
typedef struct { float x,y,dx,dy; int tap; } Gesto;
extern Preferencias pref;
extern Gesto gesto;
void ajustes_leer(void);
void ajustes_panel(void);
float eje_vita(u8 valor);
void gesto_leer(int bloqueado);
void pie_activo(const char *s);
int origen(float x,float y,float w,float h);
int toque_breve(float x,float y,float w,float h);
enum { PT_TITULO, PT_BASE, PT_HANGAR, PT_INVESTIGA, PT_CONTRATOS, PT_SEGUIMIENTO, PT_VUELO, PT_INFORME, PT_CONTROLES, PT_OPERACIONES, PT_FAROS, PT_PROGRAMA };
void ir_a(int pantalla);             /* cambia al acabar el cuadro, con fundido */
extern int pantalla;
extern int pantalla_antes;           /* de dónde venimos */
extern int pantalla_nueva;           /* primer cuadro tras un cambio de pantalla */
extern double reloj;                 /* segundos reales desde el arranque, para animar */
void aviso(u32 color, const char *f, ...) __attribute__((format(printf, 2, 3))); /* mensaje de unos segundos, arriba */
void avisos_dib(float y);
void avisos_fuera(void);
void barra_agencia(const char *titulo);  /* franja superior de 44 px: título, fondos, ciencia, fama y fecha */
void pie(const char *ayuda);             /* franja inferior de 30 px, admite {X} {O} {C} {T} {L} {R} {S} {E} */
void panel(float x, float y, float w, float h);
int lineas(int f, const char *s, float w); /* en cuántas parte parrafo() */
void opcion(float x, float y, float w, const char *s, int sel, int activa); /* fila de menú de 38 px */
int menu_mover(int sel, int n);      /* arriba/abajo con sonido; da la vuelta */
int tocado(float x, float y, float w, float h);  /* toque nuevo dentro */
void dinero(char *s, int n, double v);           /* "12 340" */
void fecha(char *s, int n, double t);            /* "Día 3, 04:12" con días de Brisa */
void duracion(char *s, int n, double seg);       /* "1 h 04 min" / "3 min 12 s" */

/* pantallas.c */
void programa_cuadro(void);
void faros_abrir(int obras);
void programa_investigar(int tecnologia);
void titulo_cuadro(float dt); void base_cuadro(float dt); void investiga_cuadro(float dt); void contratos_cuadro(float dt);
void seguimiento_cuadro(float dt); void informe_cuadro(float dt); void controles_cuadro(float dt);
/* hangar.c */
void hangar_entrar(void); void hangar_cuadro(float dt);
/* vuelo.c */
extern Barco act;                    /* la nave que se pilota; fuera de pa.flota mientras tanto */
extern int en_vuelo;
int lanzar(const Plano *p);          /* comprueba, cobra, embarca y entra en vuelo; avisa y da 0 si no se puede */
void pilotar_flota(int i);           /* saca pa.flota[i] a act y entra en vuelo */
void flota_avanza(double t0, double dt); /* propaga las naves de la flota */
void vuelo_cuadro(float dt);
void vuelo_suspendido(void);
int vuelo_ruta(void);
int vuelo_encuentro(void);
int vuelo_rapido(void);
#endif
