#ifndef NEXO_H
#define NEXO_H
#include "campana.h"

enum { FARO_VUELO, FARO_ORBITA, FARO_EVA, FARO_PUERTO, FARO_UNION, FARO_CARGA, FARO_NIX, FARO_LAB, FARO_TREN, FARO_TERMICO, FARO_MUESTRA, FARO_RED, FARO_SIRA, FARO_DATOS_SIRA, NFAROS };
void faro(int i);
void faros_cuadro(void);
int faros_pendientes(void);
void faros_avanzar(double dt);

int nexo_puerto(const Barco *b);
void nexo_entrar(void);
void nexo_flota(void);
int nexo_paso(double dt);
int nexo_activo(void);
int nexo_automatico(void);
const char *nexo_rumbo(const Barco *b,V3 *d);
const char *nexo_opcion(int i);
int nexo_ejecutar(int i);
void nexo_baliza(V3 pos);
void nexo_hud(int mapa);
void nexo_mapa(void);
int nexo_hay_destino(void);
void nexo_marcar(int i);
const char *nexo_meta(void);
int nexo_aproximar(void);
const Barco *nexo_seguida(void);
double nexo_paso_previsto(void);
V3 nexo_foco(void);
#endif
