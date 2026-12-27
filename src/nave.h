/* Piezas, naves y física de vuelo. */
#ifndef NAVE_H
#define NAVE_H
#include "mundo.h"
enum { C_MANDO, C_TANQUE, C_MOTOR, C_ESTRUC, C_LATERAL, C_CIENCIA, NCATS };
extern const char *categorias[NCATS];
enum { F_SOLIDO = 1, F_PARA = 2, F_SEP = 4, F_ESCUDO = 8, F_ALETA = 16, F_PATA = 32, F_SOLAR = 64, F_ANTENA = 128, F_PUNTA = 256, F_MANDOALETA = 512, F_NUCLEAR = 1024 };
typedef struct {
    const char *id, *nombre, *desc; int cat, lado;     /* lado: 0 pila, 1 lateral grande, 2 lateral pequeño */
    float db, dt, alto;                                /* diámetros abajo y arriba */
    float masa, comb;                                  /* toneladas, sin combustible y de combustible */
    float empuje, isp, isp0;                           /* kN; vacío y nivel del mar */
    int precio, tec, marcas; float extra; int tripu;   /* extra: energía, área de paracaídas... */
    int exp;                                           /* experimento + 1 */
} Pieza;
enum { P_GORRION, P_ALBATROS, P_GARZA, P_MIRLO, P_PARA, P_NARIZ, P_S1, P_S2, P_S3, P_M1, P_M2, P_M3, P_ADAPT, P_PETARDO, P_TRUENO,
       P_YUNQUE, P_CHISPA, P_COLIBRI, P_ATOMO, P_TITAN, P_COMETA, P_SEPS, P_SEPM, P_ESCS, P_ESCM, P_LAB,
       P_ALETA, P_ALETAM, P_LPET, P_LTRU, P_LGEM, P_PATA, P_PARAL, P_SOLAR, P_BAT, P_ANT, P_TERMO, P_BARO, P_MAGNE, P_SISMO, NPIEZAS };
extern const Pieza piezas[NPIEZAS];
#define MAXP 24
#define PARA_V 450.0  /* un paracaídas se rasga por encima de esta velocidad... */
#define PARA_Q 6000.0 /* ...si además la presión dinámica (Pa) es mayor que esta */
enum { E_ENC = 1, E_ABIERTO = 2, E_LENC = 4, E_LABIERTO = 8 };
/* Cero interno conserva el ajuste de fábrica en planos inicializados a cero. */
static inline u8 sep_ajuste(int pct) { return pct < 0 ? 1 : pct > 100 ? 101 : pct + 1; }
static inline int sep_porcentaje(u8 valor) { return valor && valor <= 101 ? valor - 1 : 50; }
typedef struct { u8 p, lat[2], nlat[2], est, sep; float comb, lcomb, temp, abla; } Hueco;   /* lat: pieza + 1 */
typedef struct { int n; Hueco h[MAXP]; } Nave;                                      /* de arriba abajo */
typedef struct { char nombre[24]; int n; struct { u8 p, lat[2], nlat[2], sep; } h[MAXP]; } Plano;

double sep_impulso(const Nave *v, int i);                          /* kN·s del desacoplador i con su ajuste */
double sep_velocidad(const Nave *v, int i);                        /* m/s con los que se alejan las dos partes */
void nave_de_plano(Nave *v, const Plano *p);
int plano_precio(const Plano *p);
float nave_masa(const Nave *v, float *com, float *it, float *ia); /* t; centro desde la base; inercias t·m² */
float nave_alto(const Nave *v);
float hueco_z(const Nave *v, int i);                               /* base del hueco i */
float nave_ancho(const Nave *v);
int seg_inicio(const Nave *v);                                     /* primer hueco del segmento inferior */
int es_motor_activo(const Nave *v, int i);                         /* motor de pila sin tapar */
typedef struct { float dv, dv0, twr, masa, t; int desde; } Etapa;
int etapas(const Nave *v, double g, Etapa *e, int max);            /* la primera es la que va antes */
enum { ACC_NADA, ACC_ENCENDER, ACC_LATERALES, ACC_SEPARAR, ACC_PARACAIDAS };
int siguiente_accion(const Nave *v);
const char *plano_aviso(const Plano *p);                           /* NULL si puede volar */

enum { SAS_NO, SAS_FIJO, SAS_PRO, SAS_RETRO, SAS_NORMAL, SAS_ANTI, SAS_RADIAL, SAS_RADIALM, SAS_NODO, SAS_OBJ, SAS_OPOST, NSAS };
enum { REF_AUTO, REF_SUP, REF_ORB };
extern const char *nombre_sas[NSAS];
enum { S_VUELO, S_POSADA, S_PERDIDA };
typedef struct {
    int usada; char nombre[24]; Nave v; int cuerpo, estado; double t0; /* despegue; <0 si no ha despegado */
    V3 r, vel, w; Q q; V3 rf; Q qf;                       /* rf, qf: posición y giro fijos al suelo si está posada */
    float gas, energia; int patas, solares, precio, tripu; u8 piloto[4]; int sas; Q qsas;
    u32 hitos;                                            /* bits: por cuerpo, ha pasado / orbitado / posado */
    int nexp; struct { u8 exp, cuerpo, sit, zona; float valor; } dat[24]; u32 enviados; /* bit i: dat[i] ya se transmitió y valor es lo que falta por cobrar al volver */
    int nodo; double nodo_t; V3 nodo_dv, nodo_resto; int nodo_inic; /* dv: progrado, normal, radial */
    /* telemetría */
    float g, qdin, mach, empuje, alerta; float semi;      /* semi: apertura del paracaídas 0..1 */
    u8 referencia, objetivo; /* en el relleno final. Objetivo = cuerpo + 1, cero por defecto */
} Barco;
enum { EV_NADA, EV_ENCENDIDO, EV_SEPARA, EV_EXPLOTA, EV_PARA, EV_POSADA, EV_PERDIDA, EV_ROTURA, EV_SOI, EV_PATAS, EV_AGUA };
typedef struct { int tipo, lat; Hueco h; V3 pos, vel; Q q; float z; } Evento;
extern Evento eventos[32]; extern int neventos;           /* se vacían cada cuadro */
void barco_en_rampa(Barco *b, const Plano *p, double t);
void barco_etapa(Barco *b, double t);
void barco_separar(Barco *b, int i, int explota);
/* Avanza h segundos. mando: cabeceo, guiñada, alabeo. */
void barco_paso(Barco *b, double t, double h, V3 mando);
int barco_en_railes(const Barco *b);                      /* sin aire ni empuje: puede ir con Kepler */
double barco_railes(Barco *b, double t, double dt);       /* devuelve lo avanzado */
void barco_posado(Barco *b, double t);                    /* coloca una nave posada según el giro del cuerpo */
double barco_altura(const Barco *b, double t);            /* sobre el terreno, desde la base */
V3 barco_vsup(const Barco *b);                            /* velocidad respecto al suelo */
int referencia_orbital(const Barco *b);
int cuerpo_objetivo(const Barco *b);
V3 barco_objetivo(const Barco *b, double t, int sas);
V3 nodo_dv_mundo(const Barco *b, double t, int *cuerpo, V3 *r, V3 *v); /* estado en el nodo y dv */
double empuje_disponible(const Barco *b);
#endif
