#include "campana.h"
#include <stddef.h>
#include "juego.h"
#include "nexo.h"
#include "avion.h"
/* El identificador de pareja ocupa relleno del barco de 0.13. */
_Static_assert(sizeof(Barco)==((offsetof(Barco,enlace)+7)&~(size_t)7),"tamaño del barco anterior");
#define VERSION 6   /* súbela si cambia el orden de piezas, cuerpos, técnicas o experimentos */
#define FIRMA (0x50524730u + (VERSION << 24) + (u32)sizeof(Partida))
#define AYUDA 2500  /* nadie se queda sin poder lanzar la nave más sencilla, de unos 1500 */
Partida pa; Informe informe; static int embarcados; /* se ha lanzado algo desde el último repaso de la caja */
const Tec tecs[NTEC] = {
 {"Primeros vuelos", "Con esto empieza todo.", 0, {-1, -1}, 0, 2},
 {"Motor líquido", "Se enciende, se regula y se apaga.", 5, {0, -1}, 1, 1},
 {"Volver enteros", "Escudo, separación y control de Azor.", 8, {0, -1}, 1, 3},
 {"Más combustible", "Tanques medianos y propulsores grandes.", 16, {1, -1}, 2, 1},
 {"Medir el aire", "Barómetro, baterías y óptica orbital Lince.", 14, {2, -1}, 2, 4},
 {"Rumbo a la órbita", "Motor de vacío, tanque largo y abordaje.", 40, {3, 2}, 3, 2},
 {"Vuelo estable", "Jet Boreal, alas Milano, tren Rodal, Vencejo y estabilizadores.", 36, {3, -1}, 3, 0.4f},
 {"Energía a bordo", "Sonda, paneles, antena, puerto Nexo e intercepción orbital.", 55, {4, -1}, 3, 4},
 {"Posarse lejos", "Garza, patas, Colibrí, Pionera y enlace con otros mundos.", 100, {5, -1}, 4, 2.6f},
 {"Ciencia orbital", "Semillas en órbita y magnetismo.", 110, {7, -1}, 4, 4},
 {"Cohetes pesados", "Diámetro grande y motor Titán.", 170, {6, 5}, 4, 1},
 {"Tripulación grande", "Albatros, paracaídas, torre Centella y carga de abordaje doble.", 180, {8, -1}, 5, 2.6f},
 {"Vacío de altura", "Motor Cometa y lateral líquido.", 270, {10, -1}, 5, 1},
 {"Superpesados", "El tanque más grande del catálogo.", 370, {12, -1}, 6, 0.6f},
 {"Oír las lunas", "Sismómetro.", 300, {9, 8}, 5, 4},
 {"Propulsión nuclear", "Motor Átomo: los planetas quedan cerca.", 560, {12, 14}, 6, 2.4f},
};
const Experimento exps[NEXP] = {
 {"Cuaderno de a bordo", 4, 1, 31, "El piloto anota lo que ve por la ventana."},
 {"Muestra de suelo", 22, 1, 1, "Una bolsita de suelo, bien etiquetada."},
 {"Termómetro", 5, 0, 31, "La temperatura queda registrada."},
 {"Barómetro", 6, 0, 7, "La presión queda registrada."},
 {"Semillas", 11, 0, 31, "Unas semillas brotan y otras se lo piensan."},
 {"Magnetómetro", 10, 0, 24, "El campo magnético dibuja una curva limpia."},
 {"Sismómetro", 18, 0, 1, "El suelo cruje muy, muy despacio."},
 {"Fotografía Lince", 8, 0, 30, "Relieve y nubes registrados en la película."},
};
const char *situaciones[NSIT] = {"en el suelo", "a baja altura", "a gran altura", "en órbita baja", "en el espacio alto"};

/* Hitos: historia de la agencia. Todos se pueden cumplir en un mismo vuelo. */
static const struct { u8 tipo, cuerpo; float a, b; int pago, cien, rep, req; } hitos[] = {
 {CT_ALTURA, BRISA, 5000, 0, 2500, 2, 1, -1}, {CT_ALTURA, BRISA, 20000, 0, 3500, 3, 1, 0}, {CT_ESPACIO, BRISA, 0, 0, 6000, 6, 2, 1},
 {CT_REGRESAR, BRISA, 0, 0, 5000, 5, 2, 2}, {CT_ORBITA, BRISA, 0, 0, 14000, 12, 4, 2}, {CT_VOLVER, BRISA, 0, 0, 12000, 12, 4, 4},
 {CT_PASAR, GUIJA, 0, 0, 18000, 15, 5, 4}, {CT_ORBITA, GUIJA, 0, 0, 24000, 18, 5, 6}, {CT_POSAR, GUIJA, 0, 0, 40000, 28, 8, 6},
 {CT_VOLVER, GUIJA, 0, 0, 45000, 32, 10, 8}, {CT_PASAR, NACAR, 0, 0, 26000, 18, 6, 6}, {CT_POSAR, NACAR, 0, 0, 48000, 32, 9, 10},
 {CT_PASAR, LUMBRE, 0, 0, 30000, 24, 6, 7}, {CT_PASAR, COBALTO, 0, 0, 60000, 40, 12, 12}, {CT_POSAR, COBALTO, 0, 0, 110000, 60, 18, 13},
 {CT_PASAR, CENIZA, 0, 0, 80000, 45, 14, 12}, {CT_PASAR, VENDAVAL, 0, 0, 120000, 70, 18, 13}, {CT_VOLVER, COBALTO, 0, 0, 200000, 100, 30, 14},
};
static const char *nombres[] = {"Mancha", "Frega", "Rin", "Zuri", "Miko", "Nuka", "Yuna", "Lino", "Oryn", "Mirto", "Garbo", "Tilda", "Vega", "Roko", "Jara", "Taro", "Sena", "Kumo", "Aki", "Neko"};
enum { INICIALES = 2 };

int pieza_libre(int p) { return pa.libre || pa.tec[piezas[p].tec]; }
int tec_disponible(int t) { if (pa.tec[t]) return 2; for (int i = 0; i < 2; i++) if (tecs[t].req[i] >= 0 && !pa.tec[tecs[t].req[i]]) return 0; return 1; }
int investigar(int t) { if (tec_disponible(t) != 1 || pa.ciencia + 1e-3f < tecs[t].coste) return 0; pa.ciencia -= tecs[t].coste; pa.tec[t] = 1; return 1; }
int pilotos_libres(void) { int n = 0; for (int i = 0; i < NPILOTOS; i++) n += pa.pil[i].estado == 1; return n; }
static void alta(int i, const char *nombre)
{
    Piloto *p = &pa.pil[i];
    memset(p, 0, sizeof *p);
    snprintf(p->nombre, sizeof p->nombre, "%s", nombre);
    p->estado = 1;
}
static void contratar_uno(void)
{
    /* Conservar el historial de bajas mientras queden plazas sin usar. */
    int i = -1;
    for (int j = 0; j < NPILOTOS; j++) {
        if (!pa.pil[j].estado) { i = j; break; }
        if (i < 0 && pa.pil[j].estado == 3) i = j;
    }
    if (i < 0) return;
    int candidatos = LEN(nombres) - INICIALES, inicio = azar(&pa.azar) % candidatos;
    for (int k = 0; k < candidatos; k++) {
        const char *n = nombres[INICIALES + (inicio + k) % candidatos];
        int j = 0;
        while (j < NPILOTOS && (!pa.pil[j].estado || strcmp(pa.pil[j].nombre, n))) j++;
        if (j == NPILOTOS) { alta(i, n); return; }
    }
}
int embarcar(Barco *b)
{
    int k = 0, plazas = b->tripu < LEN(b->piloto) ? b->tripu : LEN(b->piloto);
    memset(b->piloto, 0, sizeof b->piloto); embarcados = 1;
    while (pilotos_libres() < plazas) { int a = pilotos_libres(); contratar_uno(); if (pilotos_libres() == a) return 0; }
    for (int i = 0; i < NPILOTOS && k < plazas; i++) if (pa.pil[i].estado == 1) { pa.pil[i].estado = 2; b->piloto[k++] = i + 1; }
    return 1;
}
static Pila pila_;
static void pon(Pila *p, int z, int l0, int n0, int l1, int n1) { int i = p->n++; p->h[i].p = z; p->h[i].lat[0] = n0 ? l0 + 1 : 0; p->h[i].nlat[0] = n0; p->h[i].lat[1] = n1 ? l1 + 1 : 0; p->h[i].nlat[1] = n1; }
#define P0(z) pon(p, z, 0, 0, 0, 0)
/* Se añaden una sola vez. No se pisan diseños propios ni se reponen los borrados. */
#define CATALOGO13 (1<<23)
static void plano_extra(Partida *q,const Pila *p)
{
    if (q->nplanos>=NPLANOS) return;
    for (int i=0;i<q->nplanos;i++) if (!strcmp(q->planos[i].nombre,p->nombre)) return;
    plano_de_pila(&q->planos[q->nplanos++],p);
}
static void catalogo_base(Partida *q)
{
    if (q->fase_ayuda&CATALOGO13) return;
    Pila *p=&pila_;
    #define DISENO(n) memset(p,0,sizeof *p); snprintf(p->nombre,sizeof p->nombre,"%s",n)
    DISENO("Vigía");
    P0(P_PARA); pon(p,P_GORRION,0,0,P_LINCE,1); pon(p,P_PETARDO,P_ALETA,3,0,0);
    plano_extra(q,p);
    DISENO("Cernícalo");
    P0(P_PARA); pon(p,P_GORRION,0,0,P_LINCE,1); P0(P_ESCS); P0(P_SEPS);
    pon(p,P_S1,P_AZOR,2,0,0); pon(p,P_S1,P_ALETA,4,0,0); P0(P_YUNQUE);
    plano_extra(q,p);
    DISENO("Gavilán");
    P0(P_PARA); pon(p,P_GORRION,0,0,P_LINCE,1); P0(P_ESCS); P0(P_SEPS);
    pon(p,P_S3,P_AZOR,2,P_ANT,1); pon(p,P_S1,0,0,P_SOLAR,2); P0(P_CHISPA); P0(P_SEPS);
    P0(P_S3); pon(p,P_S3,P_LTRU,2,0,0); pon(p,P_S2,P_ALETA,4,0,0); P0(P_YUNQUE);
    plano_extra(q,p);
    DISENO("Argos");
    P0(P_PARA); pon(p,P_ALBATROS,0,0,P_PARAL,4); P0(P_ESCM); P0(P_SEPM);
    pon(p,P_M1,0,0,P_ANT,1); pon(p,P_M1,0,0,P_LINCE,2); P0(P_COMETA); P0(P_SEPM);
    pon(p,P_M2,P_AZOR,2,0,0); pon(p,P_M2,P_ALETAM,4,0,0); P0(P_TITAN);
    plano_extra(q,p);
    #undef DISENO
    q->fase_ayuda|=CATALOGO13;
}
static void catalogo_17(Partida *q)
{
    catalogo_base(q);
    if (q->catalogo17) return;
    if (q->nplanos<NPLANOS) {
        Plano avion; avion_plano(&avion);
        int existe=0;
        for (int i=0;i<q->nplanos;i++) if (!strcmp(q->planos[i].nombre,avion.nombre)) existe=1;
        if (!existe) q->planos[q->nplanos++]=avion;
    }
    Pila alcance={.nombre="Alción"}; Pila *p=&alcance;
    P0(P_NARIZ); P0(P_MIRLO); pon(p,P_S1,0,0,P_ANT,1);
    pon(p,P_S2,0,0,P_MAGNE,1); pon(p,P_S3,0,0,P_SOLAR,2); P0(P_ATOMO);
    P0(P_SEPS); P0(P_ADAPT); pon(p,P_M2,0,0,P_BAT,1); P0(P_COMETA);
    P0(P_SEPM); P0(P_M3); pon(p,P_M2,P_ALETAM,4,0,0); P0(P_TITAN);
    plano_extra(q,p); q->catalogo17=1;
}
static void planos_extra(Partida *q)
{
    catalogo_17(q);
    if (q->catalogo17>=2 || q->nplanos>=NPLANOS) return;
    Plano jet;
    avion_jet(&jet);
    q->catalogo17=2;
    for (int j=0;j<q->nplanos;j++)
        if (!strcmp(jet.nombre,q->planos[j].nombre)) return;
    q->planos[q->nplanos++]=jet;
}
void planos_base(void)
{
    memset(pa.planos, 0, sizeof pa.planos); pa.nplanos = 0; Pila *p = &pila_;
    #define NUEVO(n) memset(p, 0, sizeof *p); snprintf(p->nombre, sizeof p->nombre, "%s", n)
    #define LISTO plano_de_pila(&pa.planos[pa.nplanos++], p)
    NUEVO("Primer salto"); P0(P_PARA); P0(P_GORRION); pon(p, P_PETARDO, P_ALETA, 3, 0, 0); LISTO;
    NUEVO("Golondrina"); P0(P_PARA); pon(p, P_GORRION, 0, 0, P_TERMO, 1); P0(P_ESCS); P0(P_SEPS); P0(P_S2); P0(P_S1); P0(P_CHISPA); P0(P_SEPS); P0(P_S3); pon(p, P_S3, P_ALETA, 4, 0, 0); P0(P_YUNQUE); LISTO;
    NUEVO("Cigüeña"); P0(P_PARA); pon(p, P_GORRION, 0, 0, P_TERMO, 1); P0(P_ESCS); P0(P_SEPS); pon(p, P_S3, P_PATA, 4, P_SOLAR, 2); P0(P_CHISPA); P0(P_SEPS); P0(P_S3); P0(P_CHISPA); P0(P_SEPS); P0(P_S3); pon(p, P_S3, P_LTRU, 2, 0, 0); pon(p, P_S2, P_ALETAM, 4, 0, 0); P0(P_YUNQUE); LISTO;
    NUEVO("Correo orbital"); P0(P_NARIZ); pon(p, P_MIRLO, 0, 0, P_ANT, 1); pon(p, P_S1, 0, 0, P_SOLAR, 2); P0(P_CHISPA); P0(P_SEPS); P0(P_S3); pon(p, P_S2, P_ALETA, 4, 0, 0); P0(P_YUNQUE); LISTO;
    pa.fase_ayuda&=~CATALOGO13; pa.catalogo17=0; planos_extra(&pa);
}
void partida_nueva(int libre)
{
    memset(&pa, 0, sizeof pa); pa.firma = FIRMA; pa.libre = libre; pa.azar = 0x9e3779b9u ^ (u32)rand(); if (!pa.azar) pa.azar = 1; pa.tec[0] = 1; pa.fondos = 22000; pa.volumen = 0.8f; pa.t = 0;
    if (libre) { memset(pa.tec, 1, sizeof pa.tec); pa.fondos = 9999999; }
    for (int i = 0; i < INICIALES; i++) alta(i, nombres[i]);
    planos_base(); contratos_reponer(); embarcados = 0;
}
/* --- guardado: la Partida tal cual y detrás su suma de control. Todo lo que sirva de índice se comprueba al escribir y al leer. --- */
typedef struct { Partida p; u32 crc, no; } Fichero;
static const char *archivo(int libre) { return libre ? "libre.sav" : "campana.sav"; }
static u32 suma(const void *d, int n) { const u8 *p = d; u32 c = ~0u; while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xedb88320u & (0u - (c & 1))); } return ~c; }
static int plano_ok(Plano *p) { return plano_sano(p); }
static int finito(V3 a) { return isfinite(a.x) && isfinite(a.y) && isfinite(a.z); }
static int giro_ok(Q *q) { double l = q->w * q->w + q->x * q->x + q->y * q->y + q->z * q->z; if (!(l > 0.25 && l < 4)) return 0; if (fabs(l - 1) > 1e-6) *q = qnorm(*q); return 1; }
static float en_rango(float x, float a, float b) { return x >= a && x <= b ? x : x > b ? b : a; } /* NaN va al mínimo */
static int barco_ok(Barco *b)
{
    Nave *v = &b->v; b->nombre[sizeof b->nombre - 1] = 0; if (v->n < 1 || v->n > MAXP || b->cuerpo < 0 || b->cuerpo >= NCUERPOS || (b->estado != S_VUELO && b->estado != S_POSADA) || b->nexp < 0 || b->nexp > LEN(b->dat) || !isfinite(b->t0)) return 0;
    if (!finito(b->r) || !finito(b->vel) || !finito(b->w) || !finito(b->rf) || !giro_ok(&b->q) || len(b->r) > 1e13 || len(b->vel) > 1e7 || len(b->w) > 1e3 || len(b->rf) > 1e13 || (b->estado == S_POSADA ? !giro_ok(&b->qf) || len(b->rf) < cuerpos[b->cuerpo].radio * 0.9 : len(b->r) < cuerpos[b->cuerpo].radio * 0.9)) return 0;
    if (!nave_sana(v)) return 0;
    b->tripu = nave_tripu(v); for (int i = 0; i < v->n; i++) { Hueco *h = &v->h[i]; const Pieza *p = &piezas[h->p]; h->comb = en_rango(h->comb, 0, p->comb); h->temp = en_rango(h->temp, 200, 3000); h->abla = en_rango(h->abla, 0, 1000); }
    for (int i = 0; i < b->nexp; i++) { if (b->dat[i].exp >= NEXP || b->dat[i].cuerpo >= NCUERPOS || b->dat[i].sit >= NSIT || b->dat[i].zona >= NZONAS) return 0; b->dat[i].valor = en_rango(b->dat[i].valor, 0, 1000); }
    for (int i = 0; i < 4; i++) if (b->piloto[i] > NPILOTOS) return 0;
    if (b->sas < 0 || b->sas >= NSAS) b->sas = SAS_FIJO;
    if (!giro_ok(&b->qsas)) b->qsas = b->q;
    if (!isfinite(b->nodo_t) || !finito(b->nodo_dv) || !finito(b->nodo_resto)) { b->nodo = b->nodo_inic = 0; b->nodo_t = 0; b->nodo_dv = b->nodo_resto = v3(0, 0, 0); }
    b->gas = en_rango(b->gas, 0, 1); b->energia = en_rango(b->energia, 0, 1e6f); b->semi = en_rango(b->semi, 0, 1); 
    if (!isfinite(b->g + b->qdin + b->mach + b->empuje + b->alerta)) b->g = b->qdin = b->mach = b->empuje = b->alerta = 0;
    b->usada = 1; return 1;
}
/* 0 si no tiene arreglo. Una nave o un plano suelto en mal estado se retira sin perder la partida. */
static int repara(Partida *q)
{
    if (!isfinite(q->t) || q->t < 0 || !isfinite(q->fondos) || !isfinite(q->ciencia) || q->nplanos < 0 || q->nplanos > NPLANOS) return 0;
    for (int i=0;i<2;i++) {
        V3 u=q->baliza[i];
        if (!finito(u) || (len(u)>0 && fabs(len(u)-1)>.0001)) return 0;
    }
    if (q->nhuellas<0 || q->nhuellas>NHUELLAS || q->rampa>2 || q->taller>2) return 0;
    for (int i=0;i<q->nhuellas;i++) {
        const Huella *h=q->huella+i;
        if (h->cuerpo<=0 || h->cuerpo>=NCUERPOS || h->impactos<1 || h->impactos>5 ||
            !finito(h->centro) || fabs(len(h->centro)-1)>.0001) return 0;
    }
    for (int i=0;i<NPUESTOS;i++) {
        Puesto *p=q->puestos+i;
        if (p->tipo<EX_ROVER || p->tipo>EX_SOL || p->cuerpo<=0 || p->cuerpo>=NCUERPOS ||
            !finito(p->suelo) || fabs(len(p->suelo)-1)>.001 || !isfinite(p->rumbo) || !isfinite(p->bateria))
            memset(p,0,sizeof *p);
        else p->bateria=clampf(p->bateria,0,100);
    }
    if (!isfinite(q->observacion) || q->observacion<0 || q->observacion>12) q->observacion=0;
    q->libre = !!q->libre; q->volumen = en_rango(q->volumen, 0, 1); if (!q->azar) q->azar = 1;
    if (q->fama < 0) q->fama = 0;
    if (q->ciencia < 0) q->ciencia = 0;
    for (int i = 0; i < NTEC; i++) q->tec[i] = !!q->tec[i];
    q->tec[0] = 1; for (int i = 0; i < LEN(q->hechos); i++) q->hechos[i] = !!q->hechos[i];
    for (int i = 0; i < NCON; i++) { Contrato *c = &q->con[i]; if (c->activo && (c->tipo > CT_REGRESAR || c->cuerpo >= NCUERPOS || c->hito > LEN(hitos) || !isfinite(c->a) || !isfinite(c->b) || (c->tipo == CT_CIENCIA && !(c->a >= 0 && c->a < NSIT)))) memset(c, 0, sizeof *c); }
    if (!plano_ok(&q->actual)) memset(&q->actual, 0, sizeof q->actual);
    int n = 0; for (int i = 0; i < q->nplanos; i++) if (plano_ok(&q->planos[i])) { if (n != i) q->planos[n] = q->planos[i]; n++; }
    for (int i = n; i < NPLANOS; i++) memset(&q->planos[i], 0, sizeof(Plano));
    q->nplanos = n;
    /* Un piloto solo está de viaje si va en alguna nave, y en una sola. */
    int va[NPILOTOS] = {0};
    for (int i = 0; i < NFLOTA; i++) { Barco *b = &q->flota[i]; if (!b->usada) continue; if (!barco_ok(b)) { memset(b, 0, sizeof *b); continue; } for (int k = 0; k < 4; k++) if (b->piloto[k] && (va[b->piloto[k] - 1]++ || !q->pil[b->piloto[k] - 1].nombre[0])) b->piloto[k] = 0; }
    for (int i=0;i<NFLOTA;i++) {
        Barco *b=q->flota+i; if (!b->usada || !b->enlace) continue;
        int n=0;
        for (int j=0;j<NFLOTA;j++) {
            Barco *o=q->flota+j;
            if (o->usada && o->enlace==b->enlace && o->cuerpo==b->cuerpo && o->estado==S_VUELO) n++;
        }
        if (n!=2 || b->enlace>NFLOTA || b->estado!=S_VUELO) b->enlace=0;
    }
    for (int i = 0; i < NPILOTOS; i++) { Piloto *p = &q->pil[i]; p->nombre[sizeof p->nombre - 1] = 0; if (p->estado > 3 || !p->nombre[0]) memset(p, 0, sizeof *p); else if (va[i]) p->estado = 2; else if (p->estado == 2) p->estado = 1; }
    return 1;
}
static int en_apuros(void); static const char *ayuda_texto(void);
/* El punto rápido es independiente de la partida normal. Revalidamos la nave
   antes de devolverla al simulador, incluso tras comprobar la suma del fichero. */
typedef struct { Instante i; u32 crc, no; } Rapido;
static const char *ranura(int libre) { return libre?"salto_l.sav":"salto_c.sav"; }
void rapido_borrar(int libre) { u32 cero=0; plat_guardar(ranura(libre),&cero,sizeof cero); }
int rapido_escribe(const Instante *i)
{
    Rapido *f=malloc(sizeof *f);
    if (!f) return 0;
    f->i=*i;
    f->crc=suma(i,sizeof *i); f->no=~f->crc;
    int ok=plat_guardar(ranura(pa.libre),f,sizeof *f);
    free(f);
    return ok;
}
int rapido_lee(Instante *i)
{
    Rapido *f=malloc(sizeof *f);
    if (!f) return 0;
    Partida *p=&f->i.p;
    Barco *b=&f->i.nave;
    int n=plat_cargar(ranura(pa.libre),f,sizeof *f);
    int previa=n>=4 && p->firma==0x56524730u+offsetof(Partida,baliza);
    const int base=previa?offsetof(Partida,baliza):offsetof(Partida,huella),dif=sizeof(Partida)-base;
    if (n==(int)sizeof *f-dif && (previa || p->firma==0x55524730u+base)) {
        u32 sello[2]; memcpy(sello,(u8*)f+n-8,8);
        if (sello[0]!=suma(f,n-8) || sello[1]!=~sello[0]) { free(f); return 0; }
        memmove((u8*)f+base+dif,(u8*)f+base,n-base-8);
        memset((u8*)f+base,0,dif); p->firma=FIRMA;
        f->crc=suma(&f->i,sizeof f->i); f->no=~f->crc; n=sizeof *f;
    }
    int ok=n==(int)sizeof *f &&
        f->no==~f->crc && f->crc==suma(&f->i,sizeof f->i) &&
        p->firma==FIRMA && p->libre==pa.libre && barco_ok(b) &&
        isfinite(f->i.altmax) && isfinite(f->i.vmax);
    if (ok) {
        /* La nave activa no figura en la flota. Conservar su pareja y pilotos. */
        int pareja=-1;
        for (int j=0;j<NFLOTA;j++) if (b->enlace && p->flota[j].usada &&
            p->flota[j].enlace==b->enlace && p->flota[j].cuerpo==b->cuerpo) pareja=j;
        ok=repara(p);
        if (ok) planos_extra(p);
        if (pareja>=0 && p->flota[pareja].usada && b->enlace<=NFLOTA)
            p->flota[pareja].enlace=b->enlace;
        else b->enlace=0;
        for (int j=0;j<4;j++) if (b->piloto[j]) {
            Piloto *q=p->pil+b->piloto[j]-1;
            if (q->estado!=1) ok=0;
            q->estado=2;
        }
    }
    if (ok) *i=f->i;
    free(f); return ok;
}
int partida_guardar(void)
{
    if (pa.firma != FIRMA) return 0;
    if (!en_vuelo && embarcados) { embarcados = 0; if (en_apuros()) aviso(ORO_, "%s", ayuda_texto()); }
    Fichero *f = malloc(sizeof *f); if (!f) return 0;
    f->p = pa; int ok = repara(&f->p); f->crc = suma(&f->p, sizeof f->p); f->no = ~f->crc; ok = ok && plat_guardar(archivo(pa.libre), f, sizeof *f); free(f); return ok;
}
/* 0.11 usaba una pila de 24 piezas. Se convierte en memoria, también
   la flota con sus tripulaciones, combustible, experimentos y maniobras. */
typedef struct {
    u8 p,lat[2],nlat[2],est,sep;
    float comb,lcomb,temp,abla;
} Pieza11;
typedef struct {
    int usada; char nombre[24]; int n; Pieza11 h[24];
    u8 resto[sizeof(Barco)-offsetof(Barco,cuerpo)];
} Barco11;
typedef struct {
    u8 inicio[offsetof(Partida,flota)];
    Barco11 flota[NFLOTA]; Pila planos[NPLANOS]; int nplanos;
    u32 azar; int vuelos; Pila actual; int fase_ayuda; float volumen;
} Partida11;
static int convertir_plano(Plano *d,const Pila *p)
{
    if (p->n<0 || p->n>24) return 0;
    int grupos=p->n;
    for (int i=0;i<p->n;i++) {
        if (p->h[i].p>=P_SEPL || piezas[p->h[i].p].lado) return 0;
        for (int k=0;k<2;k++) if (p->h[i].nlat[k]) {
            int l=p->h[i].lat[k]-1;
            if (l<0 || l>=P_SEPL || piezas[l].lado!=k+1 || ++grupos>MAXP) return 0;
        }
    }
    plano_de_pila(d,p);
    return d->n==grupos && plano_sano(d);
}
static int convertir11(Partida *d,const Partida11 *q)
{
    if (q->nplanos<0 || q->nplanos>NPLANOS) return 0;
    memset(d,0,sizeof *d); memcpy(d,q->inicio,sizeof q->inicio);
    d->firma=FIRMA; d->nplanos=q->nplanos; d->azar=q->azar;
    d->vuelos=q->vuelos; d->fase_ayuda=q->fase_ayuda; d->volumen=q->volumen; d->hangar=1;
    if (!convertir_plano(&d->actual,&q->actual)) return 0;
    for (int i=0;i<d->nplanos;i++) if (!convertir_plano(&d->planos[i],&q->planos[i])) return 0;
    for (int j=0;j<NFLOTA;j++) {
        const Barco11 *b=&q->flota[j]; if (!b->usada) continue;
        if (b->n<1 || b->n>24) return 0;
        Pila pila={0}; pila.n=b->n;
        for (int i=0;i<b->n;i++) {
            const Pieza11 *x=b->h+i;
            pila.h[i].p=x->p; pila.h[i].sep=x->sep;
            memcpy(pila.h[i].lat,x->lat,2); memcpy(pila.h[i].nlat,x->nlat,2);
        }
        Plano p; if (!convertir_plano(&p,&pila)) return 0;
        Barco *v=&d->flota[j]; v->usada=1;
        memcpy(v->nombre,b->nombre,sizeof b->nombre);
        memcpy((u8*)v+offsetof(Barco,cuerpo),b->resto,sizeof b->resto);
        nave_de_plano(&v->v,&p);
        for (int i=0;i<p.n;i++) {
            Hueco *h=&v->v.h[i];
            const Pieza11 *x=b->h+(i<b->n?i:h->padre);
            if (i<b->n) {
                h->comb=x->comb; h->temp=x->temp; h->abla=x->abla;
                h->est=x->est&(E_ENC|E_ABIERTO|E_ROTO);
            } else if (piezas[h->p].empuje>0) {
                h->comb=x->lcomb; if (x->est&4) h->est|=E_ENC;
            } else if ((piezas[h->p].marcas&F_PARA) && (x->est&8)) h->est|=E_ABIERTO;
        }
        v->enlace=0;
        if (!barco_ok(v)) return 0;
    }
    return 1;
}
/* La suma puede faltar (fichero cortado justo ahí), pero si está tiene que cuadrar. */
static Fichero *leer(int libre)
{
    Fichero *f = malloc(sizeof *f); if (!f) return NULL;
    int n = plat_cargar(archivo(libre), f, sizeof *f); if ((n == (int)sizeof *f && f->no == ~f->crc && f->crc == suma(&f->p, sizeof f->p)) || n == (int)sizeof f->p) if (f->p.firma == FIRMA && repara(&f->p)) { f->p.libre = !!libre; planos_extra(&f->p); return f; }
    /* Importaciones por prefijo. La 0.13 termina después de los puestos. */
    int base12=offsetof(Partida,puestos),base13=offsetof(Partida,logros);
    int base16=offsetof(Partida,huella);
    int base21=offsetof(Partida,baliza);
    int base=f->p.firma==0x56524730u+(u32)base21?base21:f->p.firma==0x55524730u+(u32)base16?base16:f->p.firma==0x54524730u+(u32)base13?base13:base12;
    if ((n==base+8 || n==base) && (base==base21 || base==base16 || base==base13 || f->p.firma==0x53524730u+(u32)base12)) {
        u32 sello[2]={0};
        if (n>base) memcpy(sello,(u8*)f+base,8);
        if (n==base || (sello[0]==suma(f,base) && sello[1]==~sello[0])) {
            memset((u8*)&f->p+base,0,sizeof f->p-base);
            if (base<base16) for (int i=0;i<NFLOTA;i++) f->p.flota[i].enlace=0;
            f->p.firma=FIRMA;
            if (repara(&f->p)) { f->p.libre=!!libre; planos_extra(&f->p); return f; }
        }
    }
    if (n==(int)sizeof(Partida11)+8 && f->p.firma==0x52524730u+sizeof(Partida11)) {
        u32 sello[2]; memcpy(sello,(u8*)f+sizeof(Partida11),8);
        if (sello[0]==suma(f,sizeof(Partida11)) && sello[1]==~sello[0]) {
            Partida11 *ant=malloc(sizeof *ant);
            if (ant) {
                memcpy(ant,f,sizeof *ant); int ok=convertir11(&f->p,ant); free(ant);
                if (ok && repara(&f->p)) { f->p.libre=!!libre; planos_extra(&f->p); return f; }
            }
        }
    }
    free(f); return NULL;
}
int partida_resumen(int libre,Partida *p)
{
    Fichero *f=leer(libre);
    if (!f) return 0;
    *p=f->p; free(f); return 1;
}
int partida_hay(int libre) { Fichero *f = leer(libre); int ok = f != NULL; free(f); return ok; }
int partida_cargar(int libre) { Fichero *f = leer(libre); if (!f) return 0; pa = f->p; embarcados = 0; free(f); return 1; }

/* --- ciencia --- */
int situacion(const Barco *b)
{
    const Cuerpo *c = &cuerpos[b->cuerpo]; if (b->estado == S_POSADA) return 0;
    double h = len(b->r) - c->radio; if (c->atm > 0 && h < c->atm * 0.24) return 1;
    if (c->atm > 0 && h < c->atm) return 2;
    return h < c->radio * 0.7 + c->atm ? 3 : 4;
}
static int zona_de(const Barco *b, double t, int sit) { return sit == 0 || sit == 1 || sit == 3 ? zona(b->cuerpo, a_fijo(b->cuerpo, norm(b->r), t)) : Z_LLANO; }
int barco_tiene_exp(const Barco *b, int e)
{
    int trip = nave_tripu(&b->v);
    if (e == 0) return trip > 0;
    if (e == 1) return trip > 0 && (pa.libre || pa.tec[4]);
    for (int i = 0; i < b->v.n; i++) if (piezas[b->v.h[i].p].exp == e + 1) return 1;
    return 0;
}
/* Las piezas guardan exp + 1; los dos primeros experimentos no necesitan pieza. */
float ciencia_valor(const Barco *b, double t, int e, const char **pq)
{
    const char *x = NULL; int s = situacion(b), z = zona_de(b, t, s), c = b->cuerpo;
    if (!barco_tiene_exp(b, e)) x = "No va a bordo";
    else if (b->t0 < 0 && !(e == 0 || e == 2)) x = "Todavía no has despegado";
    else if (!(exps[e].sit >> s & 1)) x = "Aquí no se puede";
    else if (e == 3 && s > 0 && cuerpos[c].atm <= 0) x = "Aquí no hay aire";
    else if (e == 6 && s == 0 && es_agua(c, a_fijo(c, norm(b->r), t))) x = "Necesita suelo firme";
    else if (cuerpos[c].cien[s] <= 0) x = "Aquí no se puede";
    else for (int i = 0; i < b->nexp; i++) if (b->dat[i].exp == e && b->dat[i].cuerpo == c && b->dat[i].sit == s && b->dat[i].zona == z && !(b->enviados >> i & 1)) x = "Ya lo llevas anotado";
    if (!x && b->nexp >= LEN(b->dat) && !b->enviados) x = "No caben más datos";
    if (pq) *pq = x;
    if (x) return -1;
    int n = pa.hecho[e][c][s][z]; return exps[e].base * cuerpos[c].cien[s] * (n == 0 ? 1 : n == 1 ? 0.25f : 0);
}
int experimentar(Barco *b, double t, int e, char *msg, int n)
{
    const char *pq; float v = ciencia_valor(b, t, e, &pq);
    if (v < 0) { snprintf(msg, n, "%s: %s", exps[e].nombre, pq); return 0; }
    int s = situacion(b), k = b->nexp; if (k >= LEN(b->dat)) { k = -1; for (int i = 0; i < LEN(b->dat); i++) if (b->enviados >> i & 1 && (k < 0 || b->dat[i].valor < b->dat[k].valor)) k = i; } else b->nexp++; /* si no cabe, ocupa el sitio de lo ya enviado */
    b->enviados &= ~(1u << k); b->dat[k].exp = e; b->dat[k].cuerpo = b->cuerpo; b->dat[k].sit = s; b->dat[k].zona = zona_de(b, t, s); b->dat[k].valor = v;
    char d[48] = ""; if (s == 0 || s == 1 || s == 3) snprintf(d, sizeof d, ", sobre %s", zonas[b->dat[k].zona]);
    snprintf(msg, n, "%s  %s, %s%s. Vale %.1f", exps[e].nota, cuerpos[b->cuerpo].nombre, situaciones[s], d, v); return 1;
}
/* Cada medida se paga una sola vez: enviarla da la mitad y traerla después da la otra mitad. */
static float cobrar_datos(Barco *b, int envio)
{
    float s = 0; for (int i = 0; i < b->nexp; i++) {
        int ya = b->enviados >> i & 1; if (envio && ya) continue;
        float v = b->dat[i].valor;
        if (!ya) { u8 *h = &pa.hecho[b->dat[i].exp][b->dat[i].cuerpo][b->dat[i].sit][b->dat[i].zona]; v = exps[b->dat[i].exp].base * cuerpos[b->dat[i].cuerpo].cien[b->dat[i].sit] * (*h == 0 ? 1 : *h == 1 ? 0.25f : 0); if (*h < 2) ++*h; }
        if (envio) { v *= 0.5f; b->dat[i].valor = v; b->enviados |= 1u << i; }
        s += v; for (int j = 0; j < NCON; j++) if (pa.con[j].activo && pa.con[j].tipo == CT_CIENCIA && pa.con[j].cuerpo == b->dat[i].cuerpo && pa.con[j].a == b->dat[i].sit) pa.con[j].b = 1;
    }
    if (!envio) { b->nexp = 0; b->enviados = 0; }
    pa.ciencia += s; return s;
}
float transmitir(Barco *b, char *msg, int n)
{
    int ant = 0, nue = 0; for (int i = 0; i < b->v.n; i++) if (b->v.h[i].p == P_ANT) ant = 1;
    if (!ant) { snprintf(msg, n, "Hace falta una antena"); return 0; }
    for (int i = 0; i < b->nexp; i++) nue += !(b->enviados >> i & 1);
    if (!nue) { snprintf(msg, n, b->nexp ? "Todo está enviado: el resto se cobra al volver" : "No hay datos que enviar"); return 0; }
    float e = 12 * nue; if (b->energia < e) { snprintf(msg, n, "Falta energía: hacen falta %.0f", e); return 0; }
    b->energia -= e; float s = cobrar_datos(b, 1); snprintf(msg, n, "Datos enviados: %.1f de ciencia", s); return s;
}

/* --- contratos --- */
const char *contrato_texto(const Contrato *c, char *s, int n)
{
    const char *k = cuerpos[c->cuerpo].nombre; char lo[24], hi[24];
    switch (c->tipo) {
    case CT_ALTURA: snprintf(s, n, "Sube a %.0f km", c->a / 1000); break;
    case CT_VELOCIDAD: dinero(lo, sizeof lo, c->a); snprintf(s, n, "Supera %s m/s por debajo de %.0f km", lo, c->b / 1000); break;
    case CT_ESPACIO: snprintf(s, n, "Sal de la atmósfera de %s", k); break;
    case CT_ORBITA: snprintf(s, n, "Entra en órbita de %s", k); break;
    case CT_REGRESAR: snprintf(s, n, "Ve al espacio y vuelve con tu piloto"); break;
    case CT_VOLVER: snprintf(s, n, c->cuerpo == BRISA ? "Orbita %s y vuelve a casa" : "Pósate en %s y vuelve a casa", k); break;
    case CT_PASAR: if (c->cuerpo == LUMBRE) snprintf(s, n, "Escapa de %s hacia el espacio profundo", cuerpos[BRISA].nombre); else snprintf(s, n, "Pasa cerca de %s", k); break;
    case CT_POSAR: snprintf(s, n, "Pósate en %s", k); break;
    case CT_SATELITE: dinero(lo, sizeof lo, c->a / 1000); dinero(hi, sizeof hi, c->b / 1000); snprintf(s, n, "Deja una sonda en órbita de %s, entre %s y %s km", k, lo, hi); break;
    case CT_CIENCIA: snprintf(s, n, "Trae o envía ciencia de %s, %s", k, situaciones[(int)c->a]); break;
    default: s[0] = 0;
    }
    return s;
}
static int hay_hito(int h) { for (int i = 0; i < NCON; i++) if (pa.con[i].activo && pa.con[i].hito == h + 1) return 1; return 0; }
static int visto(int c) { static const s8 h[NCUERPOS] = {12, 15, 2, 6, 10, 13, 16}; return pa.hechos[h[c]]; }
static int es_facil(const Contrato *c) { return (c->tipo == CT_ALTURA && c->a <= 24000) || (c->tipo == CT_VELOCIDAD && c->a <= 600); }
void contratos_reponer(void)
{
    if (pa.libre) return;
    for (int h = 0; h < LEN(hitos); h++) if (!pa.hechos[h] && !hay_hito(h) && (hitos[h].req < 0 || pa.hechos[hitos[h].req])) {
        for (int i = 0; i < NCON; i++) if (!pa.con[i].activo) { Contrato c = {1, hitos[h].tipo, hitos[h].cuerpo, h + 1, hitos[h].a, hitos[h].b, hitos[h].pago, hitos[h].cien, hitos[h].rep, 0}; pa.con[i] = c; break; }
    }
    /* Encargos: siempre algo que se pueda hacer con lo investigado, y al menos uno al alcance de la nave más barata. */
    int enc = 0, facil = 0; for (int i = 0; i < NCON; i++) if (pa.con[i].activo && !pa.con[i].hito) { enc++; facil |= es_facil(&pa.con[i]); }
    for (int i = 0; i < NCON && enc < 3; i++) if (!pa.con[i].activo) {
        Contrato c; memset(&c, 0, sizeof c); c.activo = 1; int cu = BRISA; for (int k = 0; k < 4; k++) { int q = azar(&pa.azar) % NCUERPOS; if (q && visto(q)) cu = q; }
        float mu = cu == BRISA ? 1 : cu == GUIJA || cu == NACAR ? 2.6f : 6; int r = azar(&pa.azar) % 10, liq = pa.tec[1]; c.cuerpo = cu; if (enc == 2 && !facil) r = 7 + r % 3;
        if (pa.hechos[4] && pa.tec[7] && r < 4) { c.tipo = CT_SATELITE; double b = cuerpos[cu].atm + cuerpos[cu].radio * (0.15 + 0.9 * azarf(&pa.azar)); c.a = floor(b / 5000) * 5000; c.b = c.a + fmax(20000, floor(cuerpos[cu].radio * 0.12 / 5000) * 5000); c.pago = (int)(11000 * mu); c.cien = (int)(5 * mu); c.rep = 2; }
        else if (r < 7 && visto(cu)) { c.tipo = CT_CIENCIA; int s; do s = azar(&pa.azar) % NSIT; while (cuerpos[cu].cien[s] <= 0 || (cu != BRISA && s < 2 && !pa.tec[8]) || (cu == VENDAVAL && s < 3)); c.a = s; c.pago = (int)((s == 0 && cu == BRISA ? 1800 : 5200) * mu); c.cien = (int)(3 * mu); c.rep = 1; }
        else if (r < 8) { c.tipo = CT_VELOCIDAD; c.cuerpo = BRISA; c.a = 400 + 50 * (azar(&pa.azar) % (liq && facil ? 10 : 5)); c.b = 15000; c.pago = 3000 + (int)c.a * 3; c.cien = 2; c.rep = 1; }
        else { c.tipo = CT_ALTURA; c.cuerpo = BRISA; c.a = 8000 + 2000 * (azar(&pa.azar) % (liq && facil ? 18 : 9)); c.pago = 2000 + (int)(c.a / 12); c.cien = 1; c.rep = 1; }
        pa.con[i] = c; enc++; facil |= es_facil(&c);
    }
}
static void pagar(Contrato *c, char *msg, int n)
{
    char s[96]; pa.fondos += c->pago; pa.ciencia += c->cien; pa.fama += c->rep; if (c->hito) pa.hechos[c->hito - 1] = 1;
    snprintf(msg, n, "Contrato cumplido: %s", contrato_texto(c, s, sizeof s)); c->activo = 0;
}
int contratos_revisar(Barco *b, double t, char *msg, int n)
{
    const Cuerpo *k = &cuerpos[b->cuerpo]; double h = len(b->r) - k->radio; Orbita o = orbita(k->mu, b->r, b->vel); (void)t;
    int orb = b->estado == S_VUELO && o.e < 1 && o.pe > k->radio + (k->atm > 0 ? k->atm : 5000) && o.ap < k->soi, trip = nave_tripu(&b->v);
    if (b->t0 < 0) return 0;
    if (b->cuerpo != BRISA || h > k->atm) b->hitos |= 1u << b->cuerpo;           /* ha estado */
    if (orb) b->hitos |= 1u << (8 + b->cuerpo);
    if (b->estado == S_POSADA && b->cuerpo != BRISA) b->hitos |= 1u << (16 + b->cuerpo);
    int si = 0; for (int i = 0; i < NCON; i++) {
        Contrato *c = &pa.con[i]; int ok = 0, mio = c->cuerpo == b->cuerpo; if (!c->activo) continue;
        switch (c->tipo) {
        case CT_ALTURA: ok = mio && h > c->a; break;
        case CT_VELOCIDAD: ok = mio && h < c->b && len(barco_vsup(b)) > c->a; break;
        case CT_ESPACIO: ok = mio && h > k->atm; break;
        case CT_ORBITA: ok = mio && orb; break;
        case CT_PASAR: ok = mio; break;
        case CT_POSAR: ok = mio && b->estado == S_POSADA; break;
        case CT_SATELITE: ok = mio && orb && !trip && b->empuje <= 0 && o.pe - k->radio > c->a && o.ap - k->radio < c->b; break;
        case CT_CIENCIA: ok = c->b > 0; break;
        }
        if (ok) { pagar(c, msg, n); si = 1; break; }
    }
    if (si) contratos_reponer();
    return si;
}
static void anota(const char *f, ...) __attribute__((format(printf, 1, 2)));
#include <stdarg.h>
static void anota(const char *f, ...) { if (informe.n >= LEN(informe.linea)) return; va_list a; va_start(a, f); vsnprintf(informe.linea[informe.n++], sizeof informe.linea[0], f, a); va_end(a); }
static int en_apuros(void)
{
    if (pa.libre || pa.fondos >= AYUDA * 0.64) return 0; pa.fondos = AYUDA; return 1;
}
static const char *ayuda_texto(void) { static char s[64]; char d[16]; dinero(d, sizeof d, AYUDA); snprintf(s, sizeof s, "Una ayuda pública deja la caja en %s fondos", d); return s; }
static void socorro(void) { if (en_apuros()) anota("%s", ayuda_texto()); }
void recuperar(Barco *b, double t)
{
    char s[96]; memset(&informe, 0, sizeof informe); double f0 = pa.fondos; float c0 = pa.ciencia; int r0 = pa.fama, trip = nave_tripu(&b->v);
    double d = len(sub(a_fijo(BRISA, norm(b->r), t), base_dir)) * cuerpos[BRISA].radio / 1000, k = clampd(0.95 - d / 1600, 0.35, 0.95); int val = 0;
    for (int i = 0; i < b->v.n; i++) val += piezas[b->v.h[i].p].precio * nave_geo(&b->v)->cop[i];
    anota("%s aterrizó a %.0f km del centro espacial", b->nombre, d);
    if (b->t0 < 0) k = 1;
    if (!pa.libre) { pa.fondos += val * k; dinero(s, sizeof s, val * k); anota("Piezas recuperadas al %.0f %%: %s fondos", k * 100, s); }
    if (!pa.libre && b->t0>=0 && b->estado==S_POSADA && b->cuerpo==BRISA) {
        if (ensayos_termicos(b)==3) {
            faro(FARO_TERMICO);
            pa.ciencia+=3; anota("Perfil de reentrada completo    +3 ciencia");
            b->hitos&=~(7u<<24);
        }
        for (int j=0;j<b->nexp;j++) {
            if (b->dat[j].sit!=0 || b->dat[j].valor<=0) continue;
            if (b->dat[j].cuerpo==GUIJA) faro(FARO_MUESTRA);
            if (b->dat[j].cuerpo==NACAR) faro(FARO_DATOS_SIRA);
        }
    }
    if (b->nexp) { int n = b->nexp; float x = cobrar_datos(b, 0); anota("%d experimento%s: %.1f de ciencia", n, n > 1 ? "s" : "", x); }
    for (int i = 0; i < NCON; i++) { Contrato *c = &pa.con[i]; int ok = 0; if (!c->activo) continue;
        if (c->tipo == CT_REGRESAR) ok = trip && b->hitos >> BRISA & 1;
        else if (c->tipo == CT_VOLVER) ok = c->cuerpo == BRISA ? b->hitos >> (8 + BRISA) & 1 : b->hitos >> (16 + c->cuerpo) & 1;
        else if (c->tipo == CT_CIENCIA) ok = c->b > 0;
        if (ok) { contrato_texto(c, s, sizeof s); anota("Contrato: %s", s); char m[160]; pagar(c, m, sizeof m); } }
    for (int i = 0; i < 4; i++) if (b->piloto[i]) { Piloto *p = &pa.pil[b->piloto[i] - 1]; p->estado = 1; if (b->t0 >= 0) p->vuelos++; anota("%s vuelve con %d vuelo%s", p->nombre, p->vuelos, p->vuelos == 1 ? "" : "s"); }
    contratos_reponer(); socorro(); informe.fondos = pa.fondos - f0; informe.ciencia = pa.ciencia - c0; informe.fama = pa.fama - r0; b->usada = 0;
}
void perder(Barco *b)
{
    memset(&informe, 0, sizeof informe); double f0 = pa.fondos; int r0 = pa.fama; anota("Se ha perdido %s", b->nombre);
    for (int i = 0; i < 4; i++) if (b->piloto[i]) { Piloto *p = &pa.pil[b->piloto[i] - 1]; p->estado = 3; pa.fama = pa.fama > 2 ? pa.fama - 2 : 0; anota("%s no volverá a volar", p->nombre); }
    if (b->nexp) anota("Con la nave se pierde%s %d experimento%s", b->nexp > 1 ? "n" : "", b->nexp, b->nexp > 1 ? "s" : "");
    socorro(); informe.fondos = pa.fondos - f0; informe.fama = pa.fama - r0; b->usada = 0;
    while (pilotos_libres() < INICIALES) { int a = pilotos_libres(); contratar_uno(); if (pilotos_libres() == a) break; }
}
int barco_guardar_flota(const Barco *b) { for (int i = 0; i < NFLOTA; i++) if (!pa.flota[i].usada) { pa.flota[i] = *b; return i; } return -1; }
