#include "campana.h"
#include "plat.h"
#define FIRMA (0x50524730u + (u32)sizeof(Partida))
Partida pa; Informe informe;
const Tec tecs[NTEC] = {
 {"Primeros vuelos", "Con esto empieza todo.", 0, {-1, -1}, 0, 2},
 {"Motor líquido", "Se enciende, se regula y se apaga.", 5, {0, -1}, 1, 1},
 {"Volver enteros", "Desacopladores y escudo térmico.", 8, {0, -1}, 1, 3},
 {"Más combustible", "Tanques medianos y propulsores grandes.", 16, {1, -1}, 2, 1},
 {"Medir el aire", "Barómetro y baterías.", 14, {2, -1}, 2, 4},
 {"Rumbo a la órbita", "Motor de vacío y tanque largo.", 30, {3, 2}, 3, 2},
 {"Vuelo estable", "Aletas móviles, cono y lateral grande.", 28, {3, -1}, 3, 0.4f},
 {"Energía a bordo", "Sonda, paneles solares y antena.", 38, {4, -1}, 3, 4},
 {"Posarse lejos", "Cabina Garza, patas y motor Colibrí.", 55, {5, -1}, 4, 2.6f},
 {"Ciencia orbital", "Semillas en órbita y magnetismo.", 60, {7, -1}, 4, 4},
 {"Cohetes pesados", "Diámetro grande y motor Titán.", 90, {6, 5}, 4, 1},
 {"Tripulación grande", "Cápsula Albatros y paracaídas laterales.", 95, {8, -1}, 5, 2.6f},
 {"Vacío de altura", "Motor Cometa y lateral líquido.", 130, {10, -1}, 5, 1},
 {"Superpesados", "El tanque más grande del catálogo.", 170, {12, -1}, 6, 0.6f},
 {"Oír las lunas", "Sismómetro.", 150, {9, 8}, 5, 4},
 {"Propulsión nuclear", "Motor Átomo: los planetas quedan cerca.", 260, {12, 14}, 6, 2.4f},
};
const Experimento exps[NEXP] = {
 {"Cuaderno de a bordo", 4, 1, 31, "El piloto anota lo que ve por la ventana."},
 {"Muestra de suelo", 22, 1, 1, "Una bolsita de suelo, bien etiquetada."},
 {"Termómetro", 5, 0, 31, "La temperatura queda registrada."},
 {"Barómetro", 6, 0, 7, "La presión queda registrada."},
 {"Semillas", 11, 0, 31, "Unas semillas brotan y otras se lo piensan."},
 {"Magnetómetro", 10, 0, 24, "El campo magnético dibuja una curva limpia."},
 {"Sismómetro", 18, 0, 1, "El suelo cruje muy, muy despacio."},
 {"", 0, 0, 0, ""},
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
    memset(b->piloto, 0, sizeof b->piloto);
    while (pilotos_libres() < plazas) { int a = pilotos_libres(); contratar_uno(); if (pilotos_libres() == a) return 0; }
    for (int i = 0; i < NPILOTOS && k < plazas; i++) if (pa.pil[i].estado == 1) { pa.pil[i].estado = 2; b->piloto[k++] = i + 1; }
    return 1;
}
static void pon(Plano *p, int z, int l0, int n0, int l1, int n1) { int i = p->n++; p->h[i].p = z; p->h[i].lat[0] = n0 ? l0 + 1 : 0; p->h[i].nlat[0] = n0; p->h[i].lat[1] = n1 ? l1 + 1 : 0; p->h[i].nlat[1] = n1; }
#define P0(z) pon(p, z, 0, 0, 0, 0)
void planos_base(void)
{
    memset(pa.planos, 0, sizeof pa.planos); pa.nplanos = 0; Plano *p;
    #define NUEVO(n) p = &pa.planos[pa.nplanos++]; snprintf(p->nombre, sizeof p->nombre, "%s", n)
    NUEVO("Primer salto"); P0(P_PARA); P0(P_GORRION); pon(p, P_PETARDO, P_ALETA, 3, 0, 0);
    NUEVO("Golondrina"); P0(P_PARA); pon(p, P_GORRION, 0, 0, P_TERMO, 1); P0(P_ESCS); P0(P_SEPS); P0(P_S2); P0(P_S1); P0(P_CHISPA); P0(P_SEPS); P0(P_S3); pon(p, P_S3, P_ALETA, 4, 0, 0); P0(P_YUNQUE);
    NUEVO("Cigüeña"); P0(P_PARA); pon(p, P_GORRION, 0, 0, P_TERMO, 1); P0(P_ESCS); P0(P_SEPS); pon(p, P_S3, P_PATA, 4, P_SOLAR, 2); P0(P_CHISPA); P0(P_SEPS); P0(P_S3); P0(P_CHISPA); P0(P_SEPS); P0(P_S3); pon(p, P_S3, P_LTRU, 2, 0, 0); pon(p, P_S2, P_ALETAM, 4, 0, 0); P0(P_YUNQUE);
    NUEVO("Correo orbital"); P0(P_NARIZ); pon(p, P_MIRLO, 0, 0, P_ANT, 1); pon(p, P_S1, 0, 0, P_SOLAR, 2); P0(P_CHISPA); P0(P_SEPS); P0(P_S3); pon(p, P_S2, P_ALETA, 4, 0, 0); P0(P_YUNQUE);
}
void partida_nueva(int libre)
{
    memset(&pa, 0, sizeof pa); pa.firma = FIRMA; pa.libre = libre; pa.azar = 0x9e3779b9u ^ (u32)rand(); if (!pa.azar) pa.azar = 1; pa.tec[0] = 1; pa.fondos = 22000; pa.volumen = 0.8f; pa.t = 0;
    if (libre) { memset(pa.tec, 1, sizeof pa.tec); pa.fondos = 9999999; }
    for (int i = 0; i < INICIALES; i++) alta(i, nombres[i]);
    planos_base(); pa.actual = pa.planos[0]; contratos_reponer();
}
static const char *archivo(int libre) { return libre ? "libre.sav" : "campana.sav"; }
int partida_guardar(void) { return pa.firma == FIRMA && plat_guardar(archivo(pa.libre), &pa, sizeof pa); }
int partida_hay(int libre) { u32 f = 0; return plat_cargar(archivo(libre), &f, 4) == 4 && f == FIRMA; }
int partida_cargar(int libre)
{
    Partida *q = malloc(sizeof *q); int ok = q && plat_cargar(archivo(libre), q, sizeof *q) == (int)sizeof *q && q->firma == FIRMA;
    if (ok) pa = *q;
    free(q); return ok;
}

/* --- ciencia --- */
int situacion(const Barco *b)
{
    const Cuerpo *c = &cuerpos[b->cuerpo]; if (b->estado == S_POSADA) return 0;
    double h = len(b->r) - c->radio; if (h < c->atm * 0.24) return 1;
    if (h < c->atm) return 2;
    return h < c->radio * 0.7 + c->atm ? 3 : 4;
}
static int zona_de(const Barco *b, double t, int sit) { return sit == 0 || sit == 1 || sit == 3 ? zona(b->cuerpo, a_fijo(b->cuerpo, norm(b->r), t)) : Z_LLANO; }
int barco_tiene_exp(const Barco *b, int e)
{
    int trip = 0; for (int i = 0; i < b->v.n; i++) trip += piezas[b->v.h[i].p].tripu;
    if (e == 0) return trip > 0;
    if (e == 1) return trip > 0 && (pa.libre || pa.tec[4]);
    for (int i = 0; i < b->v.n; i++) { if (piezas[b->v.h[i].p].exp == e + 1) return 1; int l = b->v.h[i].lat[1]; if (l && piezas[l - 1].exp == e + 1) return 1; }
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
    else for (int i = 0; i < b->nexp; i++) if (b->dat[i].exp == e && b->dat[i].cuerpo == c && b->dat[i].sit == s && b->dat[i].zona == z) x = "Ya lo llevas anotado";
    if (!x && b->nexp >= LEN(b->dat)) x = "No caben más datos";
    if (pq) *pq = x;
    if (x) return -1;
    int n = pa.hecho[e][c][s][z]; return exps[e].base * cuerpos[c].cien[s] * (n == 0 ? 1 : n == 1 ? 0.25f : 0);
}
int experimentar(Barco *b, double t, int e, char *msg, int n)
{
    const char *pq; float v = ciencia_valor(b, t, e, &pq);
    if (v < 0) { snprintf(msg, n, "%s: %s", exps[e].nombre, pq); return 0; }
    int s = situacion(b), k = b->nexp++; b->dat[k].exp = e; b->dat[k].cuerpo = b->cuerpo; b->dat[k].sit = s; b->dat[k].zona = zona_de(b, t, s); b->dat[k].valor = v;
    char d[48] = ""; if (s == 0 || s == 1 || s == 3) snprintf(d, sizeof d, ", sobre %s", zonas[b->dat[k].zona]);
    snprintf(msg, n, "%s  %s, %s%s. Vale %.1f", exps[e].nota, cuerpos[b->cuerpo].nombre, situaciones[s], d, v); return 1;
}
static float cobrar_datos(Barco *b, float k)
{
    float s = 0; for (int i = 0; i < b->nexp; i++) {
        u8 *h = &pa.hecho[b->dat[i].exp][b->dat[i].cuerpo][b->dat[i].sit][b->dat[i].zona]; float v = exps[b->dat[i].exp].base * cuerpos[b->dat[i].cuerpo].cien[b->dat[i].sit] * (*h == 0 ? 1 : *h == 1 ? 0.25f : 0);
        if (*h < 2) ++*h;
        s += v * k; for (int j = 0; j < NCON; j++) if (pa.con[j].activo && pa.con[j].tipo == CT_CIENCIA && pa.con[j].cuerpo == b->dat[i].cuerpo && pa.con[j].a == b->dat[i].sit) pa.con[j].b = 1;
    }
    b->nexp = 0; pa.ciencia += s; return s;
}
float transmitir(Barco *b, char *msg, int n)
{
    int ant = 0; for (int i = 0; i < b->v.n; i++) if (b->v.h[i].lat[1] == P_ANT + 1) ant = 1;
    if (!ant) { snprintf(msg, n, "Hace falta una antena"); return 0; }
    if (!b->nexp) { snprintf(msg, n, "No hay datos que enviar"); return 0; }
    float e = 12 * b->nexp; if (b->energia < e) { snprintf(msg, n, "Falta energía: hacen falta %.0f", e); return 0; }
    b->energia -= e; float s = cobrar_datos(b, 0.5f); snprintf(msg, n, "Datos enviados: %.1f de ciencia", s); return s;
}

/* --- contratos --- */
const char *contrato_texto(const Contrato *c, char *s, int n)
{
    const char *k = cuerpos[c->cuerpo].nombre;
    switch (c->tipo) {
    case CT_ALTURA: snprintf(s, n, "Sube a %.0f km", c->a / 1000); break;
    case CT_VELOCIDAD: snprintf(s, n, "Supera %.0f m/s por debajo de %.0f km", c->a, c->b / 1000); break;
    case CT_ESPACIO: snprintf(s, n, "Sal de la atmósfera de %s", k); break;
    case CT_ORBITA: snprintf(s, n, "Entra en órbita de %s", k); break;
    case CT_REGRESAR: snprintf(s, n, "Ve al espacio y vuelve con tu piloto"); break;
    case CT_VOLVER: snprintf(s, n, c->cuerpo == BRISA ? "Orbita %s y vuelve a casa" : "Pósate en %s y vuelve a casa", k); break;
    case CT_PASAR: if (c->cuerpo == LUMBRE) snprintf(s, n, "Escapa de %s hacia el espacio profundo", cuerpos[BRISA].nombre); else snprintf(s, n, "Pasa cerca de %s", k); break;
    case CT_POSAR: snprintf(s, n, "Pósate en %s", k); break;
    case CT_SATELITE: snprintf(s, n, "Deja una sonda en órbita de %s, entre %.0f y %.0f km", k, c->a / 1000, c->b / 1000); break;
    case CT_CIENCIA: snprintf(s, n, "Trae o envía ciencia de %s, %s", k, situaciones[(int)c->a]); break;
    default: s[0] = 0;
    }
    return s;
}
static int hay_hito(int h) { for (int i = 0; i < NCON; i++) if (pa.con[i].activo && pa.con[i].hito == h + 1) return 1; return 0; }
static int visto(int c) { static const s8 h[NCUERPOS] = {12, 15, 2, 6, 10, 13, 16}; return pa.hechos[h[c]]; }
void contratos_reponer(void)
{
    if (pa.libre) return;
    for (int h = 0; h < LEN(hitos); h++) if (!pa.hechos[h] && !hay_hito(h) && (hitos[h].req < 0 || pa.hechos[hitos[h].req])) {
        for (int i = 0; i < NCON; i++) if (!pa.con[i].activo) { Contrato c = {1, hitos[h].tipo, hitos[h].cuerpo, h + 1, hitos[h].a, hitos[h].b, hitos[h].pago, hitos[h].cien, hitos[h].rep, 0}; pa.con[i] = c; break; }
    }
    int enc = 0; for (int i = 0; i < NCON; i++) enc += pa.con[i].activo && !pa.con[i].hito;
    for (int i = 0; i < NCON && enc < 3; i++) if (!pa.con[i].activo) {
        Contrato c; memset(&c, 0, sizeof c); c.activo = 1; int cu = BRISA; for (int k = 0; k < 4; k++) { int q = azar(&pa.azar) % NCUERPOS; if (q && visto(q)) cu = q; }
        float mu = cu == BRISA ? 1 : cu == GUIJA || cu == NACAR ? 2.6f : 6; int r = azar(&pa.azar) % 10; c.cuerpo = cu;
        if (pa.hechos[4] && pa.tec[7] && r < 4) { c.tipo = CT_SATELITE; double b = cuerpos[cu].atm + cuerpos[cu].radio * (0.15 + 0.9 * azarf(&pa.azar)); c.a = floor(b / 5000) * 5000; c.b = c.a + fmax(20000, floor(cuerpos[cu].radio * 0.12 / 5000) * 5000); c.pago = (int)(11000 * mu); c.cien = (int)(5 * mu); c.rep = 2; }
        else if (r < 7 && visto(cu)) { c.tipo = CT_CIENCIA; int s; do s = azar(&pa.azar) % NSIT; while (cuerpos[cu].cien[s] <= 0 || (cu != BRISA && s == 0 && !pa.tec[8])); c.a = s; c.pago = (int)((s == 0 && cu == BRISA ? 1800 : 5200) * mu); c.cien = (int)(3 * mu); c.rep = 1; }
        else if (r < 8) { c.tipo = CT_VELOCIDAD; c.cuerpo = BRISA; c.a = 400 + 50 * (azar(&pa.azar) % 10); c.b = 15000; c.pago = 3000 + (int)c.a * 3; c.cien = 2; c.rep = 1; }
        else { c.tipo = CT_ALTURA; c.cuerpo = BRISA; c.a = 8000 + 2000 * (azar(&pa.azar) % 18); c.pago = 2000 + (int)(c.a / 12); c.cien = 1; c.rep = 1; }
        pa.con[i] = c; enc++;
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
    int orb = b->estado == S_VUELO && o.e < 1 && o.pe > k->radio + (k->atm > 0 ? k->atm : 5000) && o.ap < k->soi, trip = 0; for (int i = 0; i < b->v.n; i++) trip += piezas[b->v.h[i].p].tripu;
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
static void linea(const char *f, ...) __attribute__((format(printf, 1, 2)));
#include <stdarg.h>
static void linea(const char *f, ...) { if (informe.n >= LEN(informe.linea)) return; va_list a; va_start(a, f); vsnprintf(informe.linea[informe.n++], sizeof informe.linea[0], f, a); va_end(a); }
void recuperar(Barco *b, double t)
{
    char s[96]; memset(&informe, 0, sizeof informe); double f0 = pa.fondos; float c0 = pa.ciencia; int r0 = pa.fama, trip = 0; for (int i = 0; i < b->v.n; i++) trip += piezas[b->v.h[i].p].tripu;
    double d = len(sub(a_fijo(BRISA, norm(b->r), t), base_dir)) * cuerpos[BRISA].radio / 1000, k = clampd(0.95 - d / 1600, 0.35, 0.95); int val = 0;
    for (int i = 0; i < b->v.n; i++) { val += piezas[b->v.h[i].p].precio; for (int j = 0; j < 2; j++) if (b->v.h[i].lat[j]) val += piezas[b->v.h[i].lat[j] - 1].precio * b->v.h[i].nlat[j]; }
    linea("%s aterrizó a %.0f km del centro espacial", b->nombre, d);
    if (b->t0 < 0) k = 1;
    if (!pa.libre) { pa.fondos += val * k; linea("Piezas recuperadas al %.0f %%: %.0f fondos", k * 100, val * k); }
    if (b->nexp) { int n = b->nexp; float x = cobrar_datos(b, 1); linea("%d experimento%s: %.1f de ciencia", n, n > 1 ? "s" : "", x); }
    for (int i = 0; i < NCON; i++) { Contrato *c = &pa.con[i]; int ok = 0; if (!c->activo) continue;
        if (c->tipo == CT_REGRESAR) ok = trip && b->hitos >> BRISA & 1;
        else if (c->tipo == CT_VOLVER) ok = c->cuerpo == BRISA ? b->hitos >> (8 + BRISA) & 1 : b->hitos >> (16 + c->cuerpo) & 1;
        else if (c->tipo == CT_CIENCIA) ok = c->b > 0;
        if (ok) { contrato_texto(c, s, sizeof s); linea("Contrato: %s", s); char m[160]; pagar(c, m, sizeof m); } }
    for (int i = 0; i < 4; i++) if (b->piloto[i]) { Piloto *p = &pa.pil[b->piloto[i] - 1]; p->estado = 1; if (b->t0 >= 0) p->vuelos++; linea("%s vuelve con %d vuelo%s", p->nombre, p->vuelos, p->vuelos == 1 ? "" : "s"); }
    contratos_reponer(); informe.fondos = pa.fondos - f0; informe.ciencia = pa.ciencia - c0; informe.fama = pa.fama - r0; b->usada = 0;
}
void perder(Barco *b)
{
    memset(&informe, 0, sizeof informe); linea("Se ha perdido %s", b->nombre);
    for (int i = 0; i < 4; i++) if (b->piloto[i]) { Piloto *p = &pa.pil[b->piloto[i] - 1]; p->estado = 3; pa.fama -= 2; linea("%s no volverá a volar", p->nombre); }
    if (b->nexp) linea("Con la nave se pierden %d experimentos", b->nexp);
    informe.fama = pa.fama; b->usada = 0;
    while (pilotos_libres() < INICIALES) { int a = pilotos_libres(); contratar_uno(); if (pilotos_libres() == a) break; }
}
int barco_guardar_flota(const Barco *b) { for (int i = 0; i < NFLOTA; i++) if (!pa.flota[i].usada) { pa.flota[i] = *b; return i; } return -1; }
