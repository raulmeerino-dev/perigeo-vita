/* Piezas, naves y física de vuelo. */
#ifndef NAVE_H
#define NAVE_H
#include "mundo.h"
enum { C_MANDO, C_TANQUE, C_MOTOR, C_ESTRUC, C_LATERAL, C_CIENCIA, NCATS };
extern const char *categorias[NCATS];
enum { F_SOLIDO = 1, F_PARA = 2, F_SEP = 4, F_ESCUDO = 8, F_ALETA = 16, F_PATA = 32, F_SOLAR = 64, F_ANTENA = 128, F_PUNTA = 256, F_MANDOALETA = 512, F_NUCLEAR = 1024, F_JET = 2048 };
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
       P_ALETA, P_ALETAM, P_LPET, P_LTRU, P_LGEM, P_PATA, P_PARAL, P_SOLAR, P_BAT, P_ANT, P_TERMO, P_BARO, P_MAGNE, P_SISMO, P_SEPL, P_LINCE, P_AZOR, P_PIONERA, P_NEXO, P_DELTA, P_JET, P_ALA, P_TREN, P_TORRE, NPIEZAS };
extern const Pieza piezas[NPIEZAS];
/* Una nave es un árbol de grupos. Cada grupo son num copias iguales de una pieza repartidas alrededor de su padre,
   y cuelga entero de cada copia del padre. h[0] es la raíz y todo padre va antes que sus hijos.
   Ejes de la nave: +z hacia la nariz, z = 0 en la base de la columna de la raíz. Todas las piezas son paralelas a z. */
#define MAXP 64   /* grupos */
#define MAXI 128  /* piezas contando copias */
#define PASO_Z 0.05f  /* m por unidad de z */
#define PASO_ANG 72   /* unidades de ang en una vuelta */
#define PARA_V 450.0  /* un paracaídas se rasga por encima de esta velocidad... */
#define PARA_Q 6000.0 /* ...si además la presión dinámica (Pa) es mayor que esta */
enum { J_RAIZ, J_ENCIMA, J_DEBAJO, J_LADO };                       /* cómo va unido a su padre */
enum { E_ENC = 1, E_ABIERTO = 2, E_USADO = 4, E_ROTO = 16 };       /* motor, paracaídas, desacoplador, paracaídas rasgado */
enum { PL_MANO = 1, PL_LIBRE = 2 };                                /* etapas puestas a mano; hecho en edición libre */
/* Cero interno conserva el ajuste de fábrica en planos inicializados a cero. */
static inline u8 sep_ajuste(int pct) { return pct < 0 ? 1 : pct > 100 ? 101 : pct + 1; }
static inline int sep_porcentaje(u8 valor) { return valor && valor <= 101 ? valor - 1 : 50; }
/* z: altura del centro respecto al centro del padre. eta: etapa en la que actúa (0 es la última); eta[1], cuándo se suelta un propulsor lateral. */
typedef struct { u8 p, padre, como, num; s8 z; u8 ang, sep, eta[2]; } Nodo;
typedef struct { u8 p, padre, como, num; s8 z; u8 ang, sep, eta[2], est; float comb, temp, abla; } Hueco; /* comb, por copia */
typedef struct { int n; Hueco h[MAXP]; } Nave;
typedef struct { char nombre[24]; int n, modo; Nodo h[MAXP]; } Plano;
/* Modo fácil: una columna de arriba abajo con laterales repartidos. */
#define MAXF 24
typedef struct { char nombre[24]; int n; struct { u8 p, lat[2], nlat[2], sep; } h[MAXF]; } Pila;   /* lat: pieza + 1 */
void plano_de_pila(Plano *p, const Pila *f);                       /* el hueco i de la pila es el grupo i */
int pila_de_plano(Pila *f, const Plano *p);                        /* 0 si no es una columna sencilla */

typedef struct { u8 g; float x, y, z, a; } Inst;                   /* pieza de pila: centro de su base; lateral: punto de enganche a media altura. a: hacia dónde mira +x */
typedef struct { uint64_t k[MAXP]; int n, ni, nreg, sobra; u32 uso; Inst in[MAXI]; short ini[MAXP], cop[MAXP]; s8 arr[MAXP], aba[MAXP]; u8 reg[MAXP], cab[MAXP], bas[MAXP]; float lo, hi, r; } Geo;
/* arr, aba: grupo pegado encima y debajo, o -1. cab, bas: extremos de su columna. reg: zona de combustible, entre desacopladores.
   lo, hi, r: extremos en z y radio. Se guarda en caché: el puntero vale hasta unas cuantas llamadas después. */
const Geo *nave_geo(const Nave *v);
/* Centro de la suela de pata_abierta.glb en ejes locales, en metros. */
#define PIE_X .939f
#define PIE_Z (-1.135f)
V3 pata_recorrido(const Inst *o, double base);
V3 pata_pie(const Inst *o, double base);
int patas_cortas(const Nave *v);
int plano_sano(Plano *p);                                          /* 0 si está dañado: índices, uniones o demasiadas piezas */
int nave_sana(Nave *v);
int plano_piezas(const Plano *p);
int cuelga(int padre, int p, int como);                            /* ¿se puede unir así? */
double nave_inercia(const Nave *v, V3 *com, double I[6]);          /* t; I: xx yy zz xy xz yz respecto al centro de masas */
int nave_tripu(const Nave *v); int nave_mando(const Nave *v); float nave_energia(const Nave *v);
int nave_marca(const Nave *v, int marca);                          /* copias de piezas con esa marca */
float nave_comb(const Nave *v, float *cabe);                       /* combustible al alcance de los motores de la etapa actual */
int motor_tira(const Nave *v, int i);                              /* encendido, destapado y con combustible */

double sep_impulso(const Nave *v, int i);                          /* kN·s del desacoplador i con su ajuste, por copia */
double sep_velocidad(const Nave *v, int i);                        /* m/s con los que se alejan las dos partes */
float sep_prevista(const Nave *v, int i);                          /* lo mismo cuando lo que se suelta ya está gastado */
V3 nave_presion(const Nave *v);                                    /* por dónde la empuja el aire de lado */
void nave_de_plano(Nave *v, const Plano *p);
int plano_precio(const Plano *p);
float nave_masa(const Nave *v, float *com, float *it, float *ia); /* t; altura del centro de masas; inercias t·m² */
float nave_alto(const Nave *v);
float hueco_z(const Nave *v, int i);                               /* base del grupo i */
float nave_ancho(const Nave *v);
int es_motor_activo(const Nave *v, int i);                         /* motor sin tapar */
typedef struct { float dv, dv0, twr, masa, t, emp, emp0; int eta; } Etapa; /* emp, emp0: empuje inicial en vacío y al nivel del mar */
int motor_perdido(const Nave *v);                                   /* pieza que se suelta sin haberse usado, o -1 */
int etapas(const Nave *v, double g, Etapa *e, int max);            /* la primera es la que va antes */
enum { ACC_NADA, ACC_ENCENDER, ACC_LATERALES, ACC_SEPARAR, ACC_PARACAIDAS };
int siguiente_etapa(const Nave *v);                                /* número, o -1 si no queda nada */
int siguiente_accion(const Nave *v);
int etapa_gastada(const Nave *v);                                  /* lo que va a soltarse ya no tiene combustible */
void etapas_auto(Nave *v);                                         /* reparte las etapas como lo haría un ingeniero */
int etapa_pide(int p, int k);                                      /* ¿la pieza p usa eta[k]? */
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
    u8 referencia, objetivo, enlace; /* en el relleno final. Objetivo = cuerpo + 1, cero por defecto */
} Barco;
enum { EV_NADA, EV_ENCENDIDO, EV_SEPARA, EV_EXPLOTA, EV_PARA, EV_POSADA, EV_PERDIDA, EV_ROTURA, EV_SOI, EV_PATAS, EV_AGUA };
typedef struct { int tipo; Nave v; V3 pos, vel, w; Q q; } Evento;     /* v: el trozo que se va, con su centro de masas en pos; vacío en los demás avisos */
extern Evento eventos[48]; extern int neventos;           /* se vacían cada cuadro */
void barco_en_rampa(Barco *b, const Plano *p, double t);
void barco_etapa(Barco *b, double t);
void barco_descargar(Barco *b,int i,int bit);
void barco_soltar_azor(Barco *b, int i, V3 *pos, V3 *vel);
void barco_separar(Barco *b, int i, int explota);
/* Avanza h segundos. mando: cabeceo, guiñada, alabeo. */
void barco_paso(Barco *b, double t, double h, V3 mando);
int barco_en_railes(const Barco *b);                      /* sin aire ni empuje: puede ir con Kepler */
double barco_railes(Barco *b, double t, double dt);       /* devuelve lo avanzado */
void barco_posado(Barco *b, double t);                    /* coloca una nave posada según el giro del cuerpo */
int barco_apoyos(const Barco *b, double t);
double barco_altura(const Barco *b, double t);            /* sobre el terreno, desde la base */
V3 barco_vsup(const Barco *b);                            /* velocidad respecto al suelo */
int referencia_orbital(const Barco *b);
int cuerpo_objetivo(const Barco *b);
V3 barco_objetivo(const Barco *b, double t, int sas);
V3 nodo_dv_mundo(const Barco *b, double t, int *cuerpo, V3 *r, V3 *v); /* estado en el nodo y dv */
double empuje_disponible(const Barco *b);
#endif
