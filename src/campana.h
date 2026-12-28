/* Agencia persistente: investigación, ciencia, contratos, pilotos y flota. */
#ifndef CAMPANA_H
#define CAMPANA_H
#include "nave.h"
enum { NTEC = 16, NEXP = 8, NSIT = 5, NFLOTA = 16, NPILOTOS = 12, NCON = 12, NPLANOS = 12 };
typedef struct { const char *nombre, *desc; int coste, req[2]; float x, y; } Tec;
extern const Tec tecs[NTEC];
typedef struct { const char *nombre; float base; int tripu; u8 sit; const char *nota; } Experimento; /* sit: bits válidos */
extern const Experimento exps[NEXP];
extern const char *situaciones[NSIT];
enum { CT_ALTURA, CT_ESPACIO, CT_ORBITA, CT_VOLVER, CT_PASAR, CT_POSAR, CT_SATELITE, CT_CIENCIA, CT_VELOCIDAD, CT_REGRESAR };
typedef struct { u8 activo, tipo, cuerpo, hito; float a, b; int pago, cien, rep; u32 barco; } Contrato; /* hito + 1 si es de la historia */
typedef struct { char nombre[14]; u8 estado; u16 vuelos; } Piloto;                                    /* 0 vacío, 1 libre, 2 volando, 3 perdido */
enum { EX_ROVER=1, EX_LAB, EX_SOL, NPUESTOS=24 };
typedef struct { V3 suelo; double rumbo; int tipo,cuerpo; float bateria; int analizado; } Puesto;
enum { NHUELLAS=24, NGRUPOS=3 };
typedef struct { V3 centro; int cuerpo, impactos; } Huella;
typedef struct {
    u32 firma; int libre; double t; double fondos; float ciencia; int fama;
    u8 tec[NTEC], hechos[32]; u8 hecho[NEXP][NCUERPOS][NSIT][NZONAS];
    Contrato con[NCON]; Piloto pil[NPILOTOS]; Barco flota[NFLOTA]; Plano planos[NPLANOS]; int nplanos;
    u32 azar; int vuelos; Plano actual; int fase_ayuda, hangar; float volumen; /* hangar: 0 sin elegir, 1 fácil, 2 libre */
    Puesto puestos[NPUESTOS]; /* coordenadas fijas respecto al astro, incluso sin nave */
    u32 logros, cobrados; /* Programa Faros, un bit por objetivo */
    double observacion; /* ciencia acumulada por los observatorios en la flota */
    Huella huella[NHUELLAS];
    int nhuellas;
    u8 taller, rampa, grupo[NGRUPOS], configurado;
    u32 bajas_extra; u8 contacto_extra, catalogo17;
    V3 baliza[2]; /* direcciones fijas de Nix y Sira. Cero elige zona automática. */
} Partida;
static inline int luna_marcable(int c) { return c==GUIJA || c==NACAR; }
static inline V3 zona_lunar(const Partida *p,int c)
{
    return luna_marcable(c)?p->baliza[c==NACAR]:v3(0,0,0);
}
void marcar_impacto(int c,V3 r,double t);
double relieve_impacto(int c,V3 n,float *carbon,float *lava);
int coste_lanzamiento(const Plano *p);
int limite_hangar(void);
int limite_rampa(void);
int ensayos_termicos(const Barco *b);
void registrar_entrada(Barco *b);
extern Partida pa;
typedef struct { Partida p; Barco nave; double altmax,vmax; } Instante;
int rapido_escribe(const Instante *i);
int rapido_lee(Instante *i);
void rapido_borrar(int libre);
typedef struct { char linea[12][72]; int n; double fondos; float ciencia; int fama; } Informe;
extern Informe informe;
void partida_nueva(int libre);
int partida_guardar(void);
int partida_cargar(int libre);
int partida_hay(int libre);
int partida_resumen(int libre, Partida *p);
int pieza_libre(int p);
int tec_disponible(int t);                 /* 0 falta requisito, 1 se puede, 2 hecha */
int investigar(int t);
int situacion(const Barco *b);
/* Valor que daría ahora el experimento; <0 si no se puede (motivo en *porque). */
float ciencia_valor(const Barco *b, double t, int exp, const char **porque);
int barco_tiene_exp(const Barco *b, int exp);
int experimentar(Barco *b, double t, int exp, char *msg, int n);
float transmitir(Barco *b, char *msg, int n);
const char *contrato_texto(const Contrato *c, char *s, int n);
void contratos_reponer(void);
/* Revisa los contratos en vuelo; escribe en msg y devuelve 1 al cumplir alguno. */
int contratos_revisar(Barco *b, double t, char *msg, int n);
void recuperar(Barco *b, double t);        /* rellena informe y libera el barco */
void perder(Barco *b);
int barco_guardar_flota(const Barco *b);   /* índice o -1 */
int embarcar(Barco *b);
int pilotos_libres(void);
void planos_base(void);
#endif
