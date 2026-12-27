/* Hangar: construir la nave pieza a pieza, guardar planos y lanzar. */
#include "juego.h"
enum { CONSTRUIR, OPCIONES, PLANOS, NOMBRE, CONFIRMAR };
enum { AUTO, ENCIMA, CAMBIAR, DEBAJO };
enum { PON_NADA, PON_INSERTA, PON_CAMBIA, PON_LATERAL };
enum { IZQ_X = 8, IZQ_W = 268, DER_X = 692, DER_W = 260, ARRIBA = 52, ABAJO = 506, MEDIO = 482, FILAS = 5 };
static const char *donde_txt[] = {"Auto", "Encima", "Cambiar", "Debajo"};
static const u8 icono_cat[NCATS] = {P_GORRION, P_S2, P_YUNQUE, P_SEPS, P_LPET, P_TERMO}, simetrias[] = {1, 2, 3, 4, 6, 8};
static int modo, cat, cursor[NCATS], sel, donde, sim = 3, ref = BRISA, zoom;
static float giro = .6f, alza = .14f, dist = 12, altu = 3, zf = 1, brillo;
#define P (&pa.actual)
#define PZ(i) (&piezas[P->h[i].p])

/* --- reglas de montaje --- */
static int admite(int p) { return !(piezas[p].marcas & (F_PUNTA | F_SEP | F_ESCUDO)); }
static int cabe(int l, int p, int n) { const Pieza *q = &piezas[l], *b = &piezas[p]; return q->empuje <= 0 || n < 2 || ((b->db + b->dt) / 2 + q->db) * sinf(M_PI / n) > q->db * .93f; }
static int encaja(int l, int p, int n) { int r = 1; for (int i = 0; i < LEN(simetrias); i++) if (simetrias[i] <= n && cabe(l, p, simetrias[i])) r = simetrias[i]; return r; }
/* Deja solo lo que se puede construir de verdad. */
static int sanea(Plano *p)
{
    Plano q; memset(&q, 0, sizeof q); snprintf(q.nombre, sizeof q.nombre, "%.*s", (int)sizeof q.nombre - 1, p->nombre); int n = p->n < 0 ? 0 : p->n > MAXP ? MAXP : p->n;
    for (int i = 0; i < n; i++) {
        int z = p->h[i].p; if (z >= NPIEZAS || piezas[z].lado || !pieza_libre(z)) continue;
        int j = q.n++; q.h[j].p = z; if (piezas[z].marcas & F_SEP && p->h[i].sep <= 101) q.h[j].sep = p->h[i].sep;
        for (int k = 0; k < 2; k++) { int l = p->h[i].lat[k] - 1, m = p->h[i].nlat[k]; if (l < 0 || !m || l >= NPIEZAS || piezas[l].lado != k + 1 || !pieza_libre(l) || !admite(z)) continue; q.h[j].lat[k] = l + 1; q.h[j].nlat[k] = encaja(l, z, m); }
    }
    int d = memcmp(&q, p, sizeof q); *p = q; return d;
}
static int le_falta(const Plano *p) /* pieza sin investigar, o -1 */
{
    for (int i = 0; i < p->n && i < MAXP; i++) { if (p->h[i].p < NPIEZAS && !pieza_libre(p->h[i].p)) return p->h[i].p; for (int k = 0; k < 2; k++) { int l = p->h[i].lat[k]; if (l && l <= NPIEZAS && !pieza_libre(l - 1)) return l - 1; } } return -1;
}

/* --- deshacer --- */
typedef struct { Plano p; int sel; } Paso;
enum { NPASOS = 48 };
static Paso pasos[NPASOS]; static int npasos, paso, clave_ant; static double clave_t;
static void historia_nueva(void) { npasos = 1; paso = 0; pasos[0].p = *P; pasos[0].sel = sel; clave_ant = 0; }
/* Los ajustes seguidos con la misma clave cuentan como un solo paso. */
static void apunta(int clave)
{
    if (!memcmp(&pasos[paso].p, P, sizeof *P)) { pasos[paso].sel = sel; return; }
    if (!(clave && clave == clave_ant && reloj - clave_t < 1 && paso > 0)) { if (paso == NPASOS - 1) memmove(pasos, pasos + 1, sizeof pasos[0] * (NPASOS - 1)); else paso++; }
    pasos[paso].p = *P; pasos[paso].sel = sel; npasos = paso + 1; clave_ant = clave; clave_t = reloj; brillo = 1;
}
static void deshacer(int d)
{
    if (paso + d < 0 || paso + d >= npasos) { sonido(SO_NO); aviso(GRIS_, d < 0 ? "No hay nada que deshacer" : "No hay nada que rehacer"); return; }
    int s = d < 0 ? pasos[paso - 1].sel : pasos[paso + 1].sel; paso += d; *P = pasos[paso].p; sel = s; clave_ant = 0; sonido(SO_MOVER);
}

/* --- cambios en la nave --- */
static int destino(int z, int *i, const char **pq)
{
    const Pieza *q = &piezas[z]; *pq = NULL; *i = sel;
    if (!pieza_libre(z)) { *pq = "Pieza sin investigar"; return PON_NADA; }
    if (q->lado) { if (!P->n) *pq = "Pon antes una pieza donde engancharlo"; else if (!admite(P->h[sel].p)) *pq = "Ahí no se engancha: elige otra pieza con {A}"; return *pq ? PON_NADA : PON_LATERAL; }
    if (!P->n) { *i = 0; return PON_INSERTA; }
    int d = donde; const Pieza *s = PZ(sel);
    if (d == AUTO) {
        if (q->marcas & F_PUNTA) { *i = 0; if (PZ(0)->marcas & F_PUNTA) return PON_CAMBIA; d = ENCIMA; }
        else d = s->empuje <= 0 || q->marcas & F_SEP ? DEBAJO : q->empuje > 0 ? CAMBIAR : ENCIMA;
    }
    if (d == CAMBIAR) return PON_CAMBIA;
    if (P->n >= MAXP) { *pq = "La nave ya tiene el máximo de piezas"; return PON_NADA; }
    *i += d == DEBAJO; return PON_INSERTA;
}
static void abre_hueco(int i) { memmove(&P->h[i + 1], &P->h[i], sizeof P->h[0] * (P->n - i)); memset(&P->h[i], 0, sizeof P->h[0]); P->n++; }
static void ajusta_laterales(int i)
{
    for (int k = 0; k < 2; k++) if (P->h[i].lat[k]) { if (admite(P->h[i].p)) P->h[i].nlat[k] = encaja(P->h[i].lat[k] - 1, P->h[i].p, P->h[i].nlat[k]); else P->h[i].lat[k] = P->h[i].nlat[k] = 0; }
    if (!(PZ(i)->marcas & F_SEP)) P->h[i].sep = 0;
}
static void poner(int z)
{
    int i; const char *pq; int a = destino(z, &i, &pq); if (!a) { sonido(SO_NO); if (!pieza_libre(z)) aviso(ORO_, "Falta investigar: %s", tecs[piezas[z].tec].nombre); else aviso(ORO_, "%s", pq); return; }
    if (a == PON_LATERAL) {
        int k = piezas[z].lado - 1, n = encaja(z, P->h[i].p, simetrias[sim]); if (n < simetrias[sim]) aviso(ORO_, "Aquí solo caben %d", n);
        if (P->h[i].lat[k] == z + 1 && P->h[i].nlat[k] == n) { sonido(SO_NO); aviso(GRIS_, "Ya lleva %d. {A} a los lados cambia cuántos", n); return; }
        P->h[i].lat[k] = z + 1; P->h[i].nlat[k] = n;
    } else {
        int punta = piezas[z].marcas & F_PUNTA && donde == AUTO && P->n;
        if (a == PON_INSERTA) abre_hueco(i);
        P->h[i].p = z; ajusta_laterales(i); if (!punta) sel = i; else if (a == PON_INSERTA) sel++;
    }
    if (!P->nombre[0]) snprintf(P->nombre, sizeof P->nombre, "Mi cohete");
    sonido(SO_PIEZA); apunta(0);
}
static void quitar(int ranura) /* -1: la pieza entera */
{
    if (!P->n) { sonido(SO_NO); return; }
    if (ranura >= 0) P->h[sel].lat[ranura] = P->h[sel].nlat[ranura] = 0;
    else { P->n--; memmove(&P->h[sel], &P->h[sel + 1], sizeof P->h[0] * (P->n - sel)); memset(&P->h[P->n], 0, sizeof P->h[0]); if (sel > 0) sel--; }
    sonido(SO_VOLVER); apunta(0);
}
static void mover(int d)
{
    int j = sel + d; if (!P->n || j < 0 || j >= P->n) { sonido(SO_NO); return; }
    Plano q = *P; P->h[sel] = q.h[j]; P->h[j] = q.h[sel]; sel = j; sonido(SO_MOVER); apunta(0);
}
static void duplicar(void)
{
    if (!P->n || P->n >= MAXP) { sonido(SO_NO); aviso(ORO_, "La nave ya tiene el máximo de piezas"); return; }
    Plano q = *P; abre_hueco(sel + 1); P->h[sel + 1] = q.h[sel]; sel++; sonido(SO_PIEZA); apunta(0);
}
static void laterales(int k, int d)
{
    int l = P->h[sel].lat[k] - 1, j = 0; if (l < 0) return;
    for (int i = 0; i < LEN(simetrias); i++) if (simetrias[i] <= P->h[sel].nlat[k]) j = i;
    j += d; if (j < 0) { quitar(k); return; }
    if (j >= LEN(simetrias) || encaja(l, P->h[sel].p, simetrias[j]) != simetrias[j]) { sonido(SO_NO); return; }
    P->h[sel].nlat[k] = simetrias[j]; sonido(SO_MOVER); apunta(100 + sel * 2 + k);
}
static void separacion(int d) { int a = sep_porcentaje(P->h[sel].sep), b = a + d * 5; b = b < 0 ? 0 : b > 100 ? 100 : b; if (a == b) { sonido(SO_NO); return; } P->h[sel].sep = sep_ajuste(b); sonido(SO_MOVER); apunta(200 + sel); }

/* --- cálculos --- */
typedef struct { int grave; char s[112]; } Nota;
static struct { Nave v; Etapa e[16]; float mar[16], ep[16]; int ne, precio, tripu, impide, nn, estrecho[MAXP]; float dv, dvmar, masa, alto, lo, hi, ancho, energia; Nota nota[14]; } cu;
static void nota(int grave, const char *f, ...) __attribute__((format(printf, 2, 3)));
#include <stdarg.h>
static void nota(int g, const char *f, ...) { if (cu.nn >= LEN(cu.nota)) return; va_list a; va_start(a, f); vsnprintf(cu.nota[cu.nn].s, sizeof cu.nota[0].s, f, a); va_end(a); cu.nota[cu.nn++].grave = g; cu.impide |= g; }
static int fin_tramo(int a) { int b = a + 1; while (b < P->n && !(PZ(b)->marcas & F_SEP)) b++; return b - 1; }
/* Velocidad con la que se alejan las dos mitades: arriba llena, abajo gastada. */
float hangar_vel_separa(int i);
float hangar_vel_separa(int i)
{
    if (i < 1) return 0;
    Nave v = cu.v; int b = fin_tramo(i); const Pieza *m = PZ(b);
    for (int k = i; k <= b; k++) { if (m->empuje > 0 && (m->marcas & F_SOLIDO ? k == b : !(PZ(k)->marcas & F_SOLIDO))) v.h[k].comb = 0; if (v.h[k].lat[0] && piezas[v.h[k].lat[0] - 1].empuje > 0) v.h[k].nlat[0] = 0; }
    v.n = b + 1; float m0 = nave_masa(&v, NULL, NULL, NULL); v.n = i; float m1 = nave_masa(&v, NULL, NULL, NULL), im = (P->h[i].p == P_SEPM ? 3.6f : .9f) * sep_porcentaje(P->h[i].sep) / 100;
    return im / m1 + im / (m0 - m1);
}
static float orbitar(void) { const Cuerpo *c = &cuerpos[BRISA]; return ceilf((sqrt(c->mu / (c->radio + 1.4 * c->atm)) + .023 * c->atm) / 100) * 100; } /* con pérdidas típicas de ascenso */
static void calcula(void)
{
    memset(&cu, 0, sizeof cu); nave_de_plano(&cu.v, P); const Cuerpo *c = &cuerpos[ref]; double g = c->mu / (c->radio * c->radio), pr = densidad(ref, 0) / 1.225;
    cu.precio = plano_precio(P); cu.masa = P->n ? nave_masa(&cu.v, NULL, NULL, NULL) : 0; cu.hi = cu.alto = nave_alto(&cu.v); cu.ancho = nave_ancho(&cu.v); cu.ne = P->n ? etapas(&cu.v, g, cu.e, LEN(cu.e)) : 0;
    int mando = -1, para = 0, esc = 0, aleta = 0, solar = 0, liq = 0, sep1 = P->n, roza = 0, chocan = 0; float up = -1e9f, z = cu.alto, tierra = 1;
    for (int i = 0; i < P->n; i++) {
        const Pieza *p = PZ(i); z -= p->alto; cu.tripu += p->tripu; if (p->cat == C_MANDO) { cu.energia += p->extra; if (mando < 0) mando = i; }
        if (p->marcas & F_SEP && i && sep1 == P->n) sep1 = i;
        para |= p->marcas & F_PARA; esc |= p->marcas & F_ESCUDO; liq |= p->empuje > 0 && !(p->marcas & F_SOLIDO);
        if (i) { const Pieza *u = PZ(i - 1); cu.estrecho[i] = fabsf(u->db - p->dt) > .1f && !(u->marcas & F_PUNTA && u->db < p->dt); }
        for (int k = 0; k < 2; k++) if (P->h[i].lat[k]) {
            const Pieza *l = &piezas[P->h[i].lat[k] - 1]; para |= l->marcas & F_PARA; aleta |= l->marcas & F_ALETA; solar |= l->marcas & F_SOLAR; if (P->h[i].lat[k] == P_BAT + 1) cu.energia += l->extra * P->h[i].nlat[k];
            if (l->empuje > 0) { float m = z + p->alto / 2, a = m - l->alto / 2, b = m + l->alto / 2; if (up > -1e8f && b > up + .05f) chocan = 1; up = a; cu.lo = fminf(cu.lo, a); cu.hi = fmaxf(cu.hi, b); if (a < -.05f) roza = 1; }
        }
    }
    for (int i = 0; i < cu.ne; i++) { /* el motor da el empuje en vacío y al nivel del mar mezclados: se separan aquí */
        Etapa *e = &cu.e[i]; int b = fin_tramo(e->desde), con = !i || cu.e[i - 1].desde != e->desde; const Pieza *m = PZ(b); float f = 0, f0 = 0, comb = 0;
        for (int k = e->desde; k <= b; k++) { if (!(PZ(k)->marcas & F_SOLIDO)) comb += PZ(k)->comb; int l = P->h[k].lat[0]; if (con && l && piezas[l - 1].empuje > 0) { f += piezas[l - 1].empuje * P->h[k].nlat[0]; f0 += piezas[l - 1].empuje * P->h[k].nlat[0] * piezas[l - 1].isp0 / piezas[l - 1].isp; } }
        if (m->empuje > 0 && (m->marcas & F_SOLIDO || comb > 0)) { f += m->empuje; f0 += m->empuje * m->isp0 / m->isp; }
        float r = f > 0 ? f0 / f : 1; cu.mar[i] = e->dv * r; cu.ep[i] = r > 0 ? e->twr / r * (1 + (r - 1) * pr) : e->twr; cu.dv += e->dv; cu.dvmar += cu.mar[i];
        if (!i) tierra = ref == BRISA ? e->twr : e->twr * g * cuerpos[BRISA].radio * cuerpos[BRISA].radio / cuerpos[BRISA].mu;
    }
    if (!P->n) return;
    const char *a = plano_aviso(P); int motor = 0; for (int i = 0; i < P->n; i++) motor |= PZ(i)->empuje > 0 || (P->h[i].lat[0] && piezas[P->h[i].lat[0] - 1].empuje > 0);
    if (a && strncmp(a, "Aviso", 5)) nota(1, "%s", a);
    else if (!cu.ne && motor) nota(1, "El motor no tiene combustible: pon un tanque encima");
    if (!pa.libre && cu.precio > pa.fondos) { char s[24]; dinero(s, sizeof s, ceil(cu.precio - pa.fondos)); nota(1, "Te faltan %s fondos", s); }
    if (cu.tripu && !para) nota(0, "Sin paracaídas no hay vuelta");
    if (mando >= sep1) nota(0, "La primera pieza que se separa se lleva el mando");
    int ancha = 0; for (int i = 1; i < P->n; i++) if (cu.estrecho[i]) ancha = i;
    if (ancha) nota(0, "%s y %s no tienen el mismo ancho", PZ(ancha - 1)->nombre, PZ(ancha)->nombre);
    if (cu.ne && seg_inicio(&cu.v) != cu.e[0].desde) nota(0, "La parte de abajo no tiene motor");
    if (cu.ne && tierra >= 1.05f && tierra < 1.2f) nota(0, "Despegue lento: mejor empuje/peso de 1.3 o más");
    if (chocan) nota(0, "Hay propulsores laterales que se tocan"); else if (roza) nota(0, "Los laterales rozan la rampa: súbelos");
    if (cu.tripu && !esc && cu.dv > orbitar() * .85f) nota(0, "Sin escudo térmico no vuelvas de una órbita");
    if (!cu.tripu && mando >= 0 && !solar) nota(0, "Sin paneles solares la energía se acaba");
    if (cu.ne && !aleta && !liq) nota(0, "Unas aletas abajo la mantienen derecha");
}
static void lanza(void)
{
    calcula(); if (!P->n) { sonido(SO_NO); aviso(ORO_, "Empieza por una cápsula"); return; }
    for (int i = 0; i < cu.nn; i++) if (cu.nota[i].grave) { sonido(SO_NO); aviso(ROJO_, "%s", cu.nota[i].s); return; }
    lanzar(P);
}
static void salir(void) { sonido(SO_VOLVER); partida_guardar(); ir_a(PT_BASE); }

/* --- catálogo --- */
static int lista[NPIEZAS], nlista;
static void haz_lista(void)
{
    nlista = 0; for (int k = 0; k < 2; k++) for (int i = 0; i < NPIEZAS; i++) if (piezas[i].cat == cat && (k ? !pieza_libre(i) && tec_disponible(piezas[i].tec) == 1 : pieza_libre(i))) lista[nlista++] = i;
    if (cursor[cat] >= nlista) cursor[cat] = nlista ? nlista - 1 : 0;
}
static int elegida(void) { return nlista ? lista[cursor[cat]] : -1; }
static int desde_fila(int c, int n, int v) { int d = c - v / 2; return d > n - v ? (n > v ? n - v : 0) : d < 0 ? 0 : d; }
static void resumen(int z, char *s, int n)
{
    const Pieza *p = &piezas[z]; if (!pieza_libre(z)) snprintf(s, n, "%s", tecs[p->tec].nombre); else if (p->empuje > 0) snprintf(s, n, "%.0f kN", p->empuje); else if (p->comb > 0) snprintf(s, n, "%.0f t de combustible", p->comb);
    else if (p->tripu) snprintf(s, n, "%d piloto%s", p->tripu, p->tripu > 1 ? "s" : ""); else if (p->cat == C_MANDO) snprintf(s, n, "Sin piloto"); else snprintf(s, n, "%.0f kg", p->masa * 1000);
}
static void dato(float *y, const char *a, u32 c, const char *f, ...) __attribute__((format(printf, 4, 5)));
static void dato(float *y, const char *a, u32 c, const char *f, ...) { char s[96]; va_list v; va_start(v, f); vsnprintf(s, sizeof s, f, v); va_end(v); texto(T_PEQ, IZQ_X + 12, *y, GRIS_, IZQ, "%s", a); texto(T_PEQ, IZQ_X + IZQ_W - 12, *y, c, DER, "%s", s); *y += 20; }
static void ficha(int z, float y)
{
    const Pieza *p = &piezas[z]; char s[24]; y += parrafo(T_PEQ, IZQ_X + 12, y, IZQ_W - 24, CREMA_, p->desc) + 3;
    if (p->empuje > 0) { dato(&y, "Empuje", CREMA_, "%.0f kN, mar %.0f", p->empuje, p->empuje * p->isp0 / p->isp); dato(&y, "Impulso esp.", CREMA_, "%.0f s, mar %.0f", p->isp, p->isp0); }
    if (p->comb > 0) { if (p->empuje > 0) dato(&y, "Combustible", CREMA_, "%.1f t, %.0f s", p->comb, p->comb * p->isp * 9.80665f / p->empuje); else dato(&y, "Combustible", CREMA_, "%.0f t", p->comb); }
    if (p->tripu) dato(&y, "Tripulación", CREMA_, "%d", p->tripu);
    if (p->cat == C_MANDO || z == P_BAT) dato(&y, "Energía", CREMA_, "%.0f", p->extra);
    if (p->marcas & F_SOLAR) dato(&y, "Produce", CREMA_, "%.1f por segundo", p->extra);
    if (p->marcas & F_PARA) dato(&y, "Superficie", CREMA_, "%.0f m²", p->extra);
    if (p->marcas & F_ESCUDO) dato(&y, "Protección", CREMA_, "%.0f", p->extra);
    if (p->marcas & F_SEP) dato(&y, "Fuerza", CREMA_, "ajustable, 0 a 100 %%");
    if (p->comb > 0) dato(&y, "Masa vacío y lleno", CREMA_, "%.2f y %.2f t", p->masa, p->masa + p->comb); else if (p->masa < .1f) dato(&y, "Masa", CREMA_, "%.0f kg", p->masa * 1000); else dato(&y, "Masa", CREMA_, "%.2f t", p->masa);
    if (!p->lado && y < ABAJO - 42) { if (fabsf(p->db - p->dt) > .01f) dato(&y, "Ancho", CREMA_, "%.2f a %.2f m", p->dt, p->db); else dato(&y, "Ancho y alto", CREMA_, "%.2f x %.2f m", p->db, p->alto); }
    if (pieza_libre(z)) { dinero(s, sizeof s, p->precio); dato(&y, "Precio", ORO_, "%s", s); } else dato(&y, "Investiga", TURQ_, "%s", tecs[p->tec].nombre);
}
static void catalogo_dib(void)
{
    char s[64]; panel(IZQ_X, ARRIBA, IZQ_W, ABAJO - ARRIBA); int c = cursor[cat], d0 = desde_fila(c, nlista, FILAS), y0 = ARRIBA + 76;
    for (int i = 0; i < NCATS; i++) rect(IZQ_X + 4 + i * 43.5f, ARRIBA + 4, 42, 42, i == cat ? CORAL_ : 0xff3a2a20u);
    for (int i = 0; i < FILAS && d0 + i < nlista; i++) { int e = d0 + i == c; rect(IZQ_X + 4, y0 + i * 43, IZQ_W - 8, 41, e ? CORAL_ : PANEL2); rect(IZQ_X + 5, y0 + i * 43 + 1, 39, 39, e ? 0x60000000u : 0x50000000u); }
    if (nlista > FILAS) { float h = FILAS * 43 - 2; rect(IZQ_X + IZQ_W - 3, y0, 2, h, 0xff4a3a30u); rect(IZQ_X + IZQ_W - 3, y0 + h * d0 / nlista, 2, h * FILAS / nlista, CREMA_); }
    for (int i = 0; i < NCATS; i++) pieza_dib(icono_cat[i], IZQ_X + 7 + i * 43.5f, ARRIBA + 7, 36, .7f);
    for (int i = 0; i < FILAS && d0 + i < nlista; i++) pieza_dib(lista[d0 + i], IZQ_X + 6, y0 + i * 43 + 2, 37, d0 + i == c ? fmod(reloj, 2 * M_PI) : .7f);
    for (int i = 0; i < FILAS && d0 + i < nlista; i++) if (!pieza_libre(lista[d0 + i])) rect(IZQ_X + 5, y0 + i * 43 + 1, 39, 39, 0xa0281a12u);
    for (int i = 0; i < NCATS; i++) if (i != cat) rect(IZQ_X + 4 + i * 43.5f, ARRIBA + 4, 42, 42, 0x50281a12u);
    texto(T_NOR, IZQ_X + IZQ_W / 2, ARRIBA + 47, CREMA_, CEN, "{<}  %s  {>}", categorias[cat]);
    for (int i = 0; i < FILAS && d0 + i < nlista; i++) {
        int z = lista[d0 + i], e = d0 + i == c, l = pieza_libre(z); float y = y0 + i * 43; u32 k = e ? 0xff1a1008u : l ? CREMA_ : 0xff8a7a6eu;
        texto(T_NOR, IZQ_X + 50, y - 2, k, IZQ, "%s", piezas[z].nombre); resumen(z, s, sizeof s); texto(T_PEQ, IZQ_X + 50, y + 20, e ? 0xff2a1a10u : l ? GRIS_ : TURQ_, IZQ, "%s", s);
        if (l) { dinero(s, sizeof s, piezas[z].precio); texto(T_PEQ, IZQ_X + IZQ_W - 12, y + 20, e ? 0xff1a1008u : ORO_, DER, "%s", s); }
    }
    if (!nlista) parrafo(T_PEQ, IZQ_X + 14, y0 + 6, IZQ_W - 28, GRIS_, "Aún no hay piezas de este tipo. Investiga para conseguirlas."); else ficha(elegida(), y0 + FILAS * 43 + 2);
}

/* --- opciones --- */
enum { OP_MOVER, OP_DUPLICAR, OP_QUITAR, OP_SEP, OP_LAT0, OP_LAT1, OP_PLANOS, OP_NOMBRE, OP_NUEVA, OP_REF, OP_SALIR };
static int ops[12], nops, op;
static void haz_ops(void)
{
    nops = 0; if (P->n) { if (PZ(sel)->marcas & F_SEP) ops[nops++] = OP_SEP; for (int k = 0; k < 2; k++) if (P->h[sel].lat[k]) ops[nops++] = OP_LAT0 + k; ops[nops++] = OP_MOVER; ops[nops++] = OP_DUPLICAR; ops[nops++] = OP_QUITAR; }
    ops[nops++] = OP_PLANOS; ops[nops++] = OP_NOMBRE; ops[nops++] = OP_NUEVA; ops[nops++] = OP_REF; ops[nops++] = OP_SALIR; if (op >= nops) op = nops - 1;
}
static void nombrar(int para, const char *s);
static void op_hacer(int o, int d)
{
    switch (o) {
    case OP_MOVER: mover(d); break; case OP_SEP: separacion(d); break; case OP_LAT0: case OP_LAT1: laterales(o - OP_LAT0, d); break;
    case OP_REF: do ref = (ref + d + NCUERPOS) % NCUERPOS; while (ref == LUMBRE); sonido(SO_MOVER); break;
    }
}
static int planos_sel, planos_ini;
static void nueva(void)
{
    Plano v; memset(&v, 0, sizeof v); snprintf(v.nombre, sizeof v.nombre, "Mi cohete"); *P = v; sel = 0; cat = C_MANDO; donde = AUTO; modo = CONSTRUIR; apunta(0); sonido(SO_ACEPTAR); aviso(TURQ_, "Nave nueva. {L} recupera la anterior");
}
static void opciones_cuadro(void)
{
    haz_ops(); int o; if (en.rep & (B_ARR | B_ABA)) op = menu_mover(op, nops);
    for (int i = 0; i < nops; i++) if (tocado(IZQ_X, ARRIBA + 44 + i * 38, IZQ_W, 38)) { if (op == i) en.nue |= B_CRUZ; op = i; }
    o = ops[op]; int d = en.rep & B_DER ? 1 : en.rep & B_IZQ ? -1 : 0; if (d) op_hacer(o, d);
    else if (en.nue & B_CRUZ) switch (o) {
        case OP_DUPLICAR: duplicar(); break; case OP_QUITAR: quitar(-1); break; case OP_PLANOS: modo = PLANOS; planos_sel = planos_ini = 0; sonido(SO_ACEPTAR); break;
        case OP_NOMBRE: sonido(SO_ACEPTAR); nombrar(0, P->nombre); break; case OP_NUEVA: nueva(); break; case OP_SALIR: salir(); break; default: op_hacer(o, 1); }
    else if (en.nue & (B_CIRC | B_TRI)) { modo = CONSTRUIR; sonido(SO_VOLVER); }
    haz_ops(); for (int i = 0; i < nops && d; i++) if (ops[i] == o) op = i;
}
static void opciones_dib(void)
{
    char s[80]; panel(IZQ_X, ARRIBA, IZQ_W, ABAJO - ARRIBA); texto(T_TIT, IZQ_X + 14, ARRIBA + 5, CREMA_, IZQ, "Opciones");
    static const char *n[] = {"Mover", "Duplicar pieza", "Quitar pieza", "Separación", "", "", "Mis planos", "Cambiar nombre", "Nave nueva", "Medir en", "Volver al centro"};
    static const char *ay[] = {"Cambia la pieza de sitio en la nave.", "Pone otra igual justo debajo.", "También con {C} desde el catálogo.", "Fuerza con la que se aleja la parte de abajo.", "Cuántos lleva alrededor. Por debajo de uno se quitan.", "Cuántos lleva alrededor. Por debajo de uno se quitan.", "Guarda esta nave o abre otra.", "El nombre con el que despega.", "Empieza con el hangar vacío.", "Mundo para calcular el empuje/peso.", "La nave te espera aquí tal como está."};
    for (int i = 0; i < nops; i++) { int o = ops[i]; opcion(IZQ_X + 4, ARRIBA + 44 + i * 38, IZQ_W - 8, o == OP_LAT0 || o == OP_LAT1 ? piezas[P->h[sel].lat[o - OP_LAT0] - 1].nombre : n[o], i == op, 1); }
    for (int i = 0; i < nops; i++) {
        int o = ops[i]; if (o == OP_MOVER) snprintf(s, sizeof s, "sube {<} {>} baja"); else if (o == OP_SEP) snprintf(s, sizeof s, "{<} %d %% {>}", sep_porcentaje(P->h[sel].sep)); else if (o == OP_LAT0 || o == OP_LAT1) snprintf(s, sizeof s, "{<} %d {>}", P->h[sel].nlat[o - OP_LAT0]); else if (o == OP_REF) snprintf(s, sizeof s, "{<} %s {>}", cuerpos[ref].nombre); else continue;
        texto(T_NOR, IZQ_X + IZQ_W - 12, ARRIBA + 49 + i * 38, i == op ? 0xff1a1008u : TURQ_, DER, "%s", s);
    }
    parrafo(T_PEQ, IZQ_X + 14, ABAJO - 46, IZQ_W - 28, GRIS_, ay[ops[op]]);
}

/* --- planos, nombres y confirmación --- */
static char escrito[24]; static int para_que, tecla, mayus, confirma, elegido; /* para_que: 0 nombre, 1 guardar, 2 renombrar plano */
static const char *const letras[2][50] = {
 {"A","B","C","D","E","F","G","H","I","J","K","L","M","N","Ñ","O","P","Q","R","S","T","U","V","W","X","Y","Z","Á","É","Í","Ó","Ú","Ü","-",".","'","+","!","º"," ","0","1","2","3","4","5","6","7","8","9"},
 {"a","b","c","d","e","f","g","h","i","j","k","l","m","n","ñ","o","p","q","r","s","t","u","v","w","x","y","z","á","é","í","ó","ú","ü","-",".","'","+","!","º"," ","0","1","2","3","4","5","6","7","8","9"}};
static void nombrar(int q, const char *s) { para_que = q; snprintf(escrito, sizeof escrito, "%s", s); tecla = 0; mayus = !escrito[0]; modo = NOMBRE; }
static void borra_letra(void) { int n = strlen(escrito); if (!n) { sonido(SO_NO); return; } do n--; while (n > 0 && ((u8)escrito[n] & 0xc0) == 0x80); escrito[n] = 0; if (!n) mayus = 1; sonido(SO_VOLVER); }
static void escribe(const char *l) { if (strlen(escrito) + strlen(l) >= sizeof escrito || (!escrito[0] && l[0] == ' ')) { sonido(SO_NO); return; } strcat(escrito, l); mayus = l[0] == ' '; sonido(SO_MOVER); }
static void guarda_en(int i) { sanea(P); pa.planos[i] = *P; planos_sel = i + 2; modo = PLANOS; sonido(SO_ACEPTAR); if (partida_guardar()) aviso(TURQ_, "Plano guardado: %s", P->nombre); else aviso(ROJO_, "No se ha podido escribir en la tarjeta"); }
static void guardar(void)
{
    for (int i = 0; i < pa.nplanos; i++) if (!strcmp(pa.planos[i].nombre, P->nombre)) { elegido = i; confirma = 1; modo = CONFIRMAR; return; }
    if (pa.nplanos >= NPLANOS) { sonido(SO_NO); aviso(ORO_, "No caben más planos: borra alguno"); modo = PLANOS; return; }
    guarda_en(pa.nplanos++);
}
static void nombre_cuadro(void)
{
    int f = tecla / 10, c = tecla % 10, a = tecla;
    c = (c + (en.rep & B_DER ? 1 : en.rep & B_IZQ ? 9 : 0)) % 10; f = (f + (en.rep & B_ABA ? 1 : en.rep & B_ARR ? 4 : 0)) % 5;
    tecla = f * 10 + c; if (tecla != a) sonido(SO_MOVER);
    for (int i = 0; i < 50; i++) if (tocado(230 + i % 10 * 50, 216 + i / 10 * 46, 48, 44)) { tecla = i; escribe(letras[!mayus][i]); return; }
    if (en.nue & B_START) {
        int n = strlen(escrito); while (n && escrito[n - 1] == ' ') escrito[--n] = 0;
        if (!n) { sonido(SO_NO); aviso(ORO_, "Escribe al menos una letra"); return; }
        if (para_que == 2) { memset(pa.planos[elegido].nombre, 0, sizeof escrito); snprintf(pa.planos[elegido].nombre, sizeof escrito, "%s", escrito); modo = PLANOS; partida_guardar(); sonido(SO_ACEPTAR); return; }
        memset(P->nombre, 0, sizeof P->nombre); snprintf(P->nombre, sizeof P->nombre, "%s", escrito); apunta(0); sonido(SO_ACEPTAR); if (para_que) guardar(); else modo = CONSTRUIR;
    } else if (en.nue & B_CIRC) { modo = para_que ? PLANOS : OPCIONES; sonido(SO_VOLVER); }
    else if (en.rep & B_CUAD) borra_letra(); else if (en.nue & B_TRI) { mayus = !mayus; sonido(SO_MOVER); } else if (en.nue & B_R) escribe(" "); else if (en.rep & B_CRUZ) escribe(letras[!mayus][tecla]);
}
static void nombre_dib(void)
{
    rect(0, 44, ANCHO, ALTO - 74, 0xa0100a06u); panel(214, 104, 532, 350); rect(230, 160, 500, 42, 0xff2a1d14u); rect(230, 200, 500, 2, CORAL_);
    for (int i = 0; i < 50; i++) rect(230 + i % 10 * 50, 216 + i / 10 * 46, 48, 44, i == tecla ? CORAL_ : PANEL2);
    texto(T_NOR, 230, 114, CREMA_, IZQ, para_que == 1 ? "Guardar la nave como" : "Nombre de la nave"); texto(T_PEQ, 730, 118, GRIS_, DER, "%d de %d", (int)strlen(escrito), (int)sizeof escrito - 1);
    float w = ancho_texto(T_TIT, escrito); texto(T_TIT, 242, 163, CREMA_, IZQ, "%s", escrito); if (fmod(reloj, 1) < .6) rect(244 + w, 168, 2, 26, CREMA_);
    for (int i = 0; i < 50; i++) texto(letras[0][i][0] == ' ' ? T_PEQ : T_NOR, 254 + i % 10 * 50, (letras[0][i][0] == ' ' ? 226 : 223) + i / 10 * 46, i == tecla ? 0xff1a1008u : CREMA_, CEN, "%s", letras[0][i][0] == ' ' ? "esp." : letras[!mayus][i]);
}
static void abrir(int i)
{
    int f = le_falta(&pa.planos[i]); if (f >= 0) { sonido(SO_NO); aviso(ORO_, "Falta investigar: %s", tecs[piezas[f].tec].nombre); return; }
    *P = pa.planos[i]; sanea(P); sel = P->n ? P->n - 1 : 0; modo = CONSTRUIR; donde = AUTO; apunta(0); sonido(SO_ACEPTAR); aviso(TURQ_, "Plano abierto. {L} recupera la anterior");
}
static void planos_cuadro(void)
{
    int n = pa.nplanos + 2, i; planos_sel = menu_mover(planos_sel >= n ? n - 1 : planos_sel, n); i = planos_sel - 2;
    if (planos_sel < planos_ini) planos_ini = planos_sel;
    if (planos_sel >= planos_ini + 11) planos_ini = planos_sel - 10;
    for (int k = 0; k < 11 && planos_ini + k < n; k++) if (tocado(40, 96 + k * 37, 480, 37)) { if (planos_sel == planos_ini + k) en.nue |= B_CRUZ; planos_sel = planos_ini + k; i = planos_sel - 2; break; }
    if (en.nue & B_CRUZ) { if (planos_sel == 0) { if (P->n) { sonido(SO_ACEPTAR); nombrar(1, P->nombre); } else { sonido(SO_NO); aviso(ORO_, "El hangar está vacío: no hay nada que guardar"); } } else if (planos_sel == 1) nueva(); else abrir(i); }
    else if (en.nue & B_CUAD && i >= 0) { elegido = i; confirma = 0; modo = CONFIRMAR; sonido(SO_MOVER); }
    else if (en.nue & B_TRI && i >= 0) { elegido = i; sonido(SO_ACEPTAR); nombrar(2, pa.planos[i].nombre); }
    else if (en.nue & B_CIRC) { modo = OPCIONES; sonido(SO_VOLVER); }
}
/* Con cientos de laterales el cuadro se queda sin memoria y desaparecería la interfaz: se dibujan menos. */
static const Nave *para_ver(const Nave *o, int fija)
{
    static Nave v; static short vert[NPIEZAS]; if (!vert[0]) for (int i = 0; i < NPIEZAS; i++) { int m = modelo(piezas[i].id); vert[i] = m < 0 ? 1 : modelos[m].nv; }
    v = *o; int s = 0; enum { TOPE = 110000 }; /* vértices de 16 bytes, de los 3 MB del cuadro */
    for (int i = 0; i < v.n; i++) { s += vert[v.h[i].p]; for (int k = 0; k < 2; k++) if (v.h[i].lat[k]) s += vert[v.h[i].lat[k] - 1] * v.h[i].nlat[k]; }
    for (int n = 8; n > 1 && s > TOPE; n--) for (int k = 1; k >= 0; k--) for (int i = 0; i < v.n && s > TOPE; i++) if (i != fija && v.h[i].lat[k] && v.h[i].nlat[k] == n) { s -= vert[v.h[i].lat[k] - 1]; v.h[i].nlat[k]--; }
    return &v;
}
static void silueta(const Plano *p, float x, float y, float w, float h, u32 c, int liso) /* tumbada, con la punta a la derecha */
{
    float al = .1f, an = .6f; for (int i = 0; i < p->n; i++) { al += piezas[p->h[i].p].alto; an = fmaxf(an, piezas[p->h[i].p].db); if (p->h[i].lat[0]) an = fmaxf(an, piezas[p->h[i].p].db + 2 * piezas[p->h[i].lat[0] - 1].db); }
    float e = fminf(w / al, h / an), z = x + w;
    for (int i = 0; i < p->n; i++) { const Pieza *q = &piezas[p->h[i].p]; float l = q->alto * e, a = q->dt * e / 2, b = q->db * e / 2, m = z - l / 2; u32 k = liso ? c : q->empuje > 0 ? CORAL_ : q->marcas & F_SEP ? ORO_ : c;
        if (p->h[i].lat[0]) { const Pieza *t = &piezas[p->h[i].lat[0] - 1]; float r = t->db * e, d = (q->db + q->dt) * e / 4; rect(m - t->alto * e / 2, y - d - r, t->alto * e, r - .5f, liso ? c : t->empuje > 0 ? CORAL_ : GRIS_); rect(m - t->alto * e / 2, y + d + .5f, t->alto * e, r - .5f, liso ? c : t->empuje > 0 ? CORAL_ : GRIS_); }
        tri2(z, y - a, z, y + a, z - l + .6f, y + b, k); tri2(z, y - a, z - l + .6f, y + b, z - l + .6f, y - b, k); z -= l; }
}
static void planos_dib(void)
{
    rect(0, 44, ANCHO, ALTO - 74, 0xc0100a06u); panel(32, 52, 496, 454); panel(536, 52, 392, 454); int n = pa.nplanos + 2; char s[24];
    for (int k = 0; k < 11 && planos_ini + k < n; k++) rect(40, 96 + k * 37, 480, 35, planos_ini + k == planos_sel ? CORAL_ : PANEL2);
    for (int k = 0; k < 11 && planos_ini + k < n; k++) if (planos_ini + k > 1) silueta(&pa.planos[planos_ini + k - 2], 360, 113.5f + k * 37, 150, 28, planos_ini + k == planos_sel ? 0xff3a2a20u : CREMA_, planos_ini + k == planos_sel);
    texto(T_TIT, 46, 57, CREMA_, IZQ, "Mis planos"); texto(T_PEQ, 516, 65, GRIS_, DER, "%d de %d", pa.nplanos, NPLANOS);
    for (int k = 0; k < 11 && planos_ini + k < n; k++) { int i = planos_ini + k, e = i == planos_sel; float y = 100 + k * 37; if (i < 2) texto(T_NOR, 52, y, e ? 0xff1a1008u : TURQ_, IZQ, i ? "Nave nueva" : "Guardar esta nave"); else texto(T_NOR, 52, y, e ? 0xff1a1008u : le_falta(&pa.planos[i - 2]) >= 0 ? 0xff8a7a6eu : CREMA_, IZQ, "%s", pa.planos[i - 2].nombre); }
    const Plano *p = planos_sel == 0 ? P : planos_sel == 1 ? NULL : &pa.planos[planos_sel - 2];
    if (!p || !p->n) { texto(T_TIT, 732, 200, CREMA_, CEN, "Hangar vacío"); texto(T_PEQ, 732, 240, GRIS_, CEN, "Monta la nave a tu manera, pieza a pieza"); return; }
    Nave v; nave_de_plano(&v, p); Etapa e[16]; int ne = etapas(&v, 9.80665, e, 16), f = le_falta(p); float dv = 0, y = 104; for (int i = 0; i < ne; i++) dv += e[i].dv;
    nave_mini(para_ver(&v, -1), 548, 100, 180, 396, fmod(reloj * .5, 2 * M_PI)); texto(T_TIT, 732, 57, CREMA_, CEN, "%s", p->nombre); dinero(s, sizeof s, dv);
    #define DATO(a, ...) do { texto(T_PEQ, 744, y, GRIS_, IZQ, a); texto(T_NOR, 916, y + 18, CREMA_, DER, __VA_ARGS__); y += 48; } while (0)
    DATO("Delta-v", "%s m/s", s); DATO("Etapas", "%d", ne); DATO("Masa", "%.1f t", nave_masa(&v, NULL, NULL, NULL)); DATO("Altura", "%.1f m", nave_alto(&v)); dinero(s, sizeof s, plano_precio(p)); DATO("Precio", "%s", s);
    if (f >= 0) { texto(T_PEQ, 744, y + 4, ORO_, IZQ, "Falta investigar"); parrafo(T_PEQ, 744, y + 25, 172, CREMA_, tecs[piezas[f].tec].nombre); }
}
static void confirma_cuadro(void)
{
    if (en.nue & B_CRUZ || tocado(330, 300, 145, 40)) { if (confirma) { guarda_en(elegido); return; } aviso(TURQ_, "Plano borrado: %s", pa.planos[elegido].nombre); pa.nplanos--; memmove(&pa.planos[elegido], &pa.planos[elegido + 1], sizeof pa.planos[0] * (pa.nplanos - elegido)); memset(&pa.planos[pa.nplanos], 0, sizeof pa.planos[0]); partida_guardar(); sonido(SO_ACEPTAR); modo = PLANOS; }
    else if (en.nue & B_CIRC || tocado(485, 300, 145, 40)) { modo = PLANOS; sonido(SO_VOLVER); }
}
static void confirma_dib(void)
{
    rect(0, 44, ANCHO, ALTO - 74, 0xa0100a06u); panel(260, 190, 440, 166); rect(330, 300, 145, 40, CORAL_); rect(485, 300, 145, 40, PANEL2);
    texto(T_TIT, 480, 204, CREMA_, CEN, confirma ? "¿Sustituir este plano?" : "¿Borrar este plano?"); texto(T_NOR, 480, 246, ORO_, CEN, "%s", pa.planos[elegido].nombre);
    texto(T_NOR, 402, 307, 0xff1a1008u, CEN, confirma ? "{X} Sustituir" : "{X} Borrar"); texto(T_NOR, 557, 307, CREMA_, CEN, "{O} No");
}

/* --- vista de la nave --- */
static Cam ojo(void) /* la misma cámara que escena_hangar */
{
    V3 m = v3(-cos(giro) * cos(alza), -sin(giro) * cos(alza), -sin(alza)); Cam c = camara(v3(0, 0, 0), m, v3(0, 0, 1), .8f, .2f, 400); c.pos = mad(add(v3(0, 0, altu), mul(m, -dist)), c.d, dist * .02); return c;
}
static int proy(const Cam *c, float z, float *x, float *y) { return proyecta(c, sub(v3(0, 0, z + .1), c->pos), x, y); }
static float medio_ancho(const Cam *c, float z, float r) { return r * c->f / fmax(len(sub(v3(0, 0, z), c->pos)), .5); }
static void encuadra(float dt)
{
    if (origen(284,80,400,360)) { giro -= gesto.dx; alza -= gesto.dy; }
    giro = fmodf(giro + en.rx * dt * 2.4f, 2 * M_PI); alza = clampf(alza + en.ry * dt * 1.2f, -.05f, 1.2f); if (en.toque > 1) zf = clampf(zf - en.pellizco * .004f, .35f, 1.8f);
    float al = P->n ? cu.hi - cu.lo : 3, an = P->n ? cu.ancho : 1.3f, d = fmaxf(fmaxf(al * 1.85f + an * .5f, an * 2.2f + 1), 5), z = P->n ? (cu.lo + cu.hi) / 2 : 1.2f;
    if (zoom && P->n) { const Pieza *p = PZ(sel); z = hueco_z(&cu.v, sel) + p->alto / 2; d = fmaxf(p->alto * (zoom == 1 ? 4.6f : 2.6f), p->db * (zoom == 1 ? 5.2f : 2.9f)) + p->db; }
    d *= zf; z -= 24 * d / 643; float k = 1 - expf(-dt * 7); dist += (d - dist) * k; altu += (z - altu) * k;
}
static void nave_centro_dib(void)
{
    Cam c = ojo(); float x, y, x1, y1; int z = modo == CONSTRUIR ? elegida() : -1;
    if (!P->n) {
        texto(T_TIT, MEDIO, 176, CREMA_, CEN, "Construye tu nave"); texto(T_NOR, MEDIO, 214, CREMA_, CEN, "Elige una cápsula con {+} y pulsa {X}"); texto(T_PEQ, MEDIO, 246, GRIS_, CEN, "Luego ve añadiendo piezas debajo"); return;
    }
    const Pieza *p = PZ(sel); float b = hueco_z(&cu.v, sel); if (!proy(&c, b, &x, &y) || !proy(&c, b + p->alto, &x1, &y1)) return;
    float w = medio_ancho(&c, b + p->alto / 2, fmaxf(p->db, p->dt) / 2) + 7, h; if (y1 > y) { h = y; y = y1; y1 = h; } y1 = clampf(y1 - 3, 78, 430); y = clampf(y + 3, 90, 438); if (w > 170) w = 170;
    u32 k = CORAL_; float q = fminf(9, (y - y1) / 2);
    for (int i = -1; i < 2; i += 2) { rect(x + i * w - 1, y1, 2, q, k); rect(x + i * w - 1, y - q, 2, q, k); rect(x + (i < 0 ? -w : w - 8), y1, 8, 2, k); rect(x + (i < 0 ? -w : w - 8), y - 2, 8, 2, k); }
    for (int i = 1; i < P->n; i++) if (cu.estrecho[i]) { float ax, ay, t = medio_ancho(&c, hueco_z(&cu.v, i - 1), fmaxf(PZ(i)->dt, PZ(i - 1)->db) / 2) + 4; if (proy(&c, hueco_z(&cu.v, i - 1), &ax, &ay) && ay > 80 && ay < 436) { rect(ax - t, ay - 1, 2 * t, 2, ORO_); tri2(ax + t + 4, ay + 6, ax + t + 16, ay + 6, ax + t + 10, ay - 6, ORO_); } }
    int i; const char *pq; if (z >= 0) { int a = destino(z, &i, &pq); if (a == PON_INSERTA) { float ax, ay, t = medio_ancho(&c, b, 1.0f) + 10 + 3 * sinf(reloj * 5); if (proy(&c, i ? hueco_z(&cu.v, i - 1) : cu.alto, &ax, &ay)) { ay = clampf(ay, 80, 438); if (t > 180) t = 180; rect(ax - t + 12, ay - 1.5f, 2 * t - 24, 3, TURQ_); tri2(ax - t, ay - 8, ax - t, ay + 8, ax - t + 13, ay, TURQ_); tri2(ax + t, ay - 8, ax + t, ay + 8, ax + t - 13, ay, TURQ_); } } }
    /* rótulo de la pieza elegida */
    int nl = 1; char l[3][64]; snprintf(l[0], 64, "%s", p->nombre); if (p->marcas & F_SEP) { if (sel) { snprintf(l[nl++], 64, "Fuerza al %d %%", sep_porcentaje(P->h[sel].sep)); snprintf(l[nl++], 64, "Se aleja a %.2f m/s", hangar_vel_separa(sel)); } }
    else for (int j = 0; j < 2; j++) if (P->h[sel].lat[j]) snprintf(l[nl++], 64, "%d x %s", P->h[sel].nlat[j], piezas[P->h[sel].lat[j] - 1].nombre);
    float an = 0; for (int j = 0; j < nl; j++) an = fmaxf(an, ancho_texto(j ? T_PEQ : T_NOR, l[j])); an += 20; float lat = 0; for (int j = 0; j < 1; j++) if (P->h[sel].lat[0]) lat = medio_ancho(&c, b, piezas[P->h[sel].lat[0] - 1].db);
    float lx = clampf(x + w + lat + 26, 284, DER_X - 8 - an), my = (y + y1) / 2, ah = 30 + 20 * (nl - 1) + (nl > 1 ? 3 : 0), ly = clampf(my - ah / 2, 82, 440 - ah);
    if (lx > x + w + 4) linea(x + w + 3, my, lx, ly + ah / 2, 1.5f, CORAL_);
    rect(lx, ly, an, ah, PANEL); rect(lx, ly, 3, ah, CORAL_); for (int j = 0; j < nl; j++) texto(j ? T_PEQ : T_NOR, lx + 11, ly + (j ? 8 + 20 * j : 1), j ? GRIS_ : CREMA_, IZQ, "%s", l[j]);
}
static void tira_dib(void) /* dónde o cuántas se van a poner */
{
    int z = elegida(), i; const char *pq; if (z < 0) return;
    char s[128]; int a = destino(z, &i, &pq), lat = piezas[z].lado, n = lat ? LEN(simetrias) : 4, act = lat ? sim : donde; float w = lat ? 44 : 84, x0 = MEDIO - n * w / 2; u32 c = CREMA_;
    if (a == PON_NADA) { snprintf(s, sizeof s, "%s", pq); c = ORO_; }
    else if (a == PON_LATERAL) { int m = encaja(z, P->h[i].p, simetrias[sim]); snprintf(s, sizeof s, "{X} Poner %d en %s", m, PZ(i)->nombre); }
    else if (!P->n) snprintf(s, sizeof s, "{X} Poner la primera pieza");
    else if (a == PON_CAMBIA) snprintf(s, sizeof s, "{X} Sustituir %s", PZ(i)->nombre);
    else if (!i) snprintf(s, sizeof s, "{X} Poner en la punta"); else snprintf(s, sizeof s, "{X} Poner debajo de %s", PZ(i - 1)->nombre);
    int f = ancho_texto(T_NOR, s) > 384 ? T_PEQ : T_NOR; panel(284, 446, 400, 60); if (P->n) for (int k = 0; k < n; k++) rect(x0 + k * w + 1, 477, w - 2, 24, k == act ? TURQ_ : PANEL2);
    texto(f, MEDIO, P->n ? 448 : 462, c, CEN, "%s", s); if (!P->n) return;
    texto(T_PEQ, x0 - 8, 478, GRIS_, DER, "{<}"); texto(T_PEQ, x0 + n * w + 8, 478, GRIS_, IZQ, "{>}");
    for (int k = 0; k < n; k++) { u32 q = k == act ? 0xff1a1008u : GRIS_; if (lat) texto(T_PEQ, x0 + (k + .5f) * w, 478, q, CEN, "%d", simetrias[k]); else texto(T_PEQ, x0 + (k + .5f) * w, 478, q, CEN, "%s", donde_txt[k]); }
}

/* --- cifras --- */
static void cifras_dib(void)
{
    enum { H = 42 }; char s[32], t[32]; int vis = cu.ne > 4 ? 4 : cu.ne; float x = DER_X + 10, r = DER_X + DER_W - 10, y = ARRIBA + 28; panel(DER_X, ARRIBA, DER_W, ABAJO - ARRIBA);
    for (int i = 0; i < vis; i++) { rect(DER_X + 4, y + i * H, DER_W - 8, H - 2, PANEL2); rect(DER_X + 4, y + i * H, 22, H - 2, 0xff3a2a20u); }
    float yt = y + (vis ? vis * H : 24) + 3, or = orbitar(), ba = yt + 42; rect(x, ba, DER_W - 20, 5, 0xff3a2a20u); rect(x, ba, (DER_W - 20) * clampf(cu.dv / or, 0, 1), 5, cu.dv >= or ? TURQ_ : CORAL_);
    int listo = P->n && !cu.impide; float yl = ABAJO - 46; rect(DER_X + 4, yl, DER_W - 8, 42, listo ? CORAL_ : 0xff3a2a20u); if (listo && brillo > 0) rect(DER_X + 4, yl, DER_W - 8, 42, conalfa(0x80ffffffu, brillo));
    texto(T_PEQ, x, ARRIBA + 5, GRIS_, IZQ, "Etapas"); texto(T_PEQ, r, ARRIBA + 5, GRIS_, DER, "Empuje/peso en %s", cuerpos[ref].nombre);
    if (!vis) texto(T_PEQ, x, y + 1, GRIS_, IZQ, P->n ? "Todavía sin empuje" : "La nave está vacía");
    for (int i = 0; i < vis; i++) { const Etapa *e = &cu.e[i]; float q = y + i * H, w = cu.ep[i]; dinero(s, sizeof s, e->dv); dinero(t, sizeof t, cu.mar[i]);
        texto(T_NOR, DER_X + 15, q + 6, CREMA_, CEN, "%d", i + 1); texto(T_NOR, DER_X + 32, q - 2, CREMA_, IZQ, "%s m/s", s); texto(T_NOR, r - 2, q - 2, i ? CREMA_ : w < 1 ? ROJO_ : w < 1.2f ? ORO_ : TURQ_, DER, "%.2f", w);
        texto(T_PEQ, DER_X + 32, q + 19, GRIS_, IZQ, "mar %s", t); texto(T_PEQ, r - 2, q + 19, GRIS_, DER, "%.0f s   %.1f t", e->t, e->masa); }
    dinero(s, sizeof s, cu.dv); texto(T_PEQ, x, yt + 1, GRIS_, IZQ, cu.ne > vis ? "Delta-v, %d etapas" : "Delta-v total", cu.ne); texto(T_NOR, r, yt - 3, CREMA_, DER, "%s m/s", s);
    dinero(s, sizeof s, or); texto(T_PEQ, x, yt + 21, cu.dv >= or ? TURQ_ : GRIS_, IZQ, cu.dv >= or ? "Llega para orbitar %s" : "Orbitar %s:", cuerpos[BRISA].nombre); if (cu.dv < or) texto(T_PEQ, r, yt + 21, GRIS_, DER, "unos %s", s);
    y = ba + 8; float mx = DER_X + DER_W / 2 + 8;
    #define PAR(X, A, ...) do { texto(T_PEQ, X, y, GRIS_, IZQ, A); texto(T_PEQ, (X) == x ? mx - 12 : r, y, CREMA_, DER, __VA_ARGS__); } while (0)
    PAR(x, "Masa", "%.1f t", cu.masa); PAR(mx, "Alto", "%.1f m", cu.alto); y += 20; PAR(x, "Pilotos", "%d", cu.tripu); PAR(mx, "Piezas", "%d/%d", P->n, MAXP); y += 20;
    dinero(s, sizeof s, cu.precio); texto(T_PEQ, x, y, GRIS_, IZQ, "Precio"); if (pa.libre) texto(T_PEQ, r, y, ORO_, DER, "%s", s); else { dinero(t, sizeof t, pa.fondos); texto(T_PEQ, r, y, cu.precio > pa.fondos ? ROJO_ : ORO_, DER, "%s de %s", s, t); } y += 24;
    int i, puestos = 0; for (i = 0; i < cu.nn; i++) { /* primero lo que impide volar: calcula() ya las deja en ese orden */
        float a = ancho_texto(T_PEQ, cu.nota[i].s) > DER_W - 40 ? 40 : 20; if (y + a > yl - (i < cu.nn - 1 ? 20 : 0)) break;
        u32 c = cu.nota[i].grave ? ROJO_ : ORO_; tri2(x, y + 16, x + 13, y + 16, x + 6.5f, y + 4, c); a = parrafo(T_PEQ, x + 19, y, DER_W - 38, cu.nota[i].grave ? 0xffb0b0ffu : CREMA_, cu.nota[i].s); y += a - 1; puestos++; }
    if (i < cu.nn) texto(T_PEQ, x + 19, y, GRIS_, IZQ, puestos ? "y %d aviso%s más" : "%d aviso%s", cu.nn - i, cu.nn - i > 1 ? "s" : ""); else if (P->n && !cu.nn) texto(T_PEQ, x, y, TURQ_, IZQ, "Todo listo para volar");
    texto(T_TIT, DER_X + DER_W / 2, yl + 4, listo ? 0xff1a1008u : 0xff8a7a6eu, CEN, listo ? "{S} Lanzar" : P->n ? "No puede volar" : "Lanzar");
}

/* --- cuadro --- */
void hangar_entrar(void)
{
    if (pa.nplanos < 0 || pa.nplanos > NPLANOS) pa.nplanos = 0;
    sanea(P); sel = P->n ? P->n - 1 : 0; if (!P->n) cat = C_MANDO;
    modo = CONSTRUIR; donde = AUTO; zoom = 0; zf = 1; historia_nueva(); calcula(); encuadra(10);
}
static int palanca(float v, float dt, int *dir, float *t) /* -1, 0, 1 con repetición */
{
    int d = v > .55f ? 1 : v < -.55f ? -1 : 0; if (d != *dir) { *dir = d; *t = .38f; return d; }
    if (d && (*t -= dt) <= 0) { *t = .11f; return d; }
    return 0;
}
static void construir_cuadro(float dt)
{
    static int dv, dh; static float tv, th; int v = palanca(en.ly, dt, &dv, &tv), h = palanca(en.lx, dt, &dh, &th), c0 = cat;
    if (en.rep & B_DER) cat = (cat + 1) % NCATS;
    if (en.rep & B_IZQ) cat = (cat + NCATS - 1) % NCATS;
    for (int i = 0; i < NCATS; i++) if (tocado(IZQ_X + 4 + i * 43.5f, ARRIBA, 43, 46)) cat = i;
    if (cat != c0) sonido(SO_MOVER);
    haz_lista(); cursor[cat] = menu_mover(cursor[cat], nlista); int d0 = desde_fila(cursor[cat], nlista, FILAS), z;
    for (int i = 0; i < FILAS && d0 + i < nlista; i++) if (tocado(IZQ_X, ARRIBA + 76 + i * 43, IZQ_W, 43)) { if (cursor[cat] == d0 + i) en.nue |= B_CRUZ; else sonido(SO_MOVER); cursor[cat] = d0 + i; break; }
    z = elegida(); int lat = z >= 0 && piezas[z].lado;
    if (v && P->n) { int s = sel + v; if (s >= 0 && s < P->n) { sel = s; sonido(SO_MOVER); } }
    if (P->n && z >= 0) { int *q = lat ? &sim : &donde, n = lat ? LEN(simetrias) : 4; float w = lat ? 44 : 84; if (h && *q + h >= 0 && *q + h < n) { *q += h; sonido(SO_MOVER); } for (int k = 0; k < n; k++) if (tocado(MEDIO - n * w / 2 + k * w, 470, w, 36)) { *q = k; sonido(SO_MOVER); } }
    if (toque_breve(284, 80, 400, 360)) { Cam c = ojo(); float x, y0, y1; for (int i = 0; i < P->n; i++) { float b = hueco_z(&cu.v, i); if (proy(&c, b, &x, &y0) && proy(&c, b + PZ(i)->alto, &x, &y1) && gesto.y <= y0 && gesto.y > y1) { sel = i; sonido(SO_MOVER); } } }
    if (tocado(DER_X, ABAJO - 48, DER_W, 48)) en.nue |= B_START;
    else if (tocado(DER_X, ARRIBA, DER_W, 28)) op_hacer(OP_REF, 1);
    if (en.nue & B_START) lanza();
    else if (en.nue & B_CRUZ) { if (z >= 0) poner(z); else sonido(SO_NO); }
    else if (en.nue & B_CUAD) quitar(lat && P->n && P->h[sel].lat[piezas[z].lado - 1] ? piezas[z].lado - 1 : -1);
    else if (en.nue & B_TRI) { modo = OPCIONES; op = 0; sonido(SO_ACEPTAR); }
    else if (en.nue & B_CIRC) salir();
}
void hangar_cuadro(float dt)
{
    if (sel >= P->n) sel = P->n ? P->n - 1 : 0;
    haz_lista(); int m = modo; brillo = fmaxf(0, brillo - dt * 3);
    if (m == CONSTRUIR || m == OPCIONES) { if (en.nue & B_L) deshacer(-1); else if (en.nue & B_R) deshacer(1); if (en.nue & B_SELECT) { zoom = (zoom + 1) % 3; zf = 1; sonido(SO_MOVER); } }
    switch (m) { case CONSTRUIR: construir_cuadro(dt); break; case OPCIONES: if (en.nue & B_START) lanza(); else opciones_cuadro(); break; case PLANOS: planos_cuadro(); break; case NOMBRE: nombre_cuadro(); break; default: confirma_cuadro(); }
    if (sel >= P->n) sel = P->n ? P->n - 1 : 0;
    haz_lista(); haz_ops(); calcula(); encuadra(dt); static const Nave nada; int tapada = modo == PLANOS || modo == CONFIRMAR;
    escena_hangar(tapada ? &nada : para_ver(&cu.v, sel), giro, alza, dist, altu, P->n ? sel : -1);
    if (modo == CONSTRUIR || modo == OPCIONES) {
        nave_centro_dib(); if (P->n) { float w = ancho_texto(T_NOR, P->nombre) + 32; rect(MEDIO - w / 2, 50, w, 28, PANEL); texto(T_NOR, MEDIO, 51, CREMA_, CEN, "%s", P->nombre); }
        if (modo == CONSTRUIR) { catalogo_dib(); tira_dib(); } else opciones_dib();
        cifras_dib();
    } else if (modo == PLANOS) planos_dib(); else if (modo == NOMBRE) nombre_dib(); else { planos_dib(); confirma_dib(); }
    barra_agencia("Hangar"); int z = elegida();
    pie(modo == OPCIONES ? "{^}{v} Elegir   {<}{>} Ajustar   {X} Hacer   {L} Deshacer   {R} Rehacer   {B} Girar   {E} Zoom   {S} Lanzar   {O} Volver"
        : modo == PLANOS ? planos_sel > 1 ? "{^}{v} Elegir   {X} Abrir   {C} Borrar   {T} Cambiar nombre   {O} Volver" : "{^}{v} Elegir   {X} Aceptar   {O} Volver"
        : modo == NOMBRE ? "{+} Letra   {X} Escribir   {C} Borrar   {T} Mayúsculas   {R} Espacio   {S} Aceptar   {O} Cancelar"
        : modo == CONFIRMAR ? "{X} Sí   {O} No"
        : !P->n ? "{+} Catálogo   {X} Poner   {T} Opciones y planos   {L} Deshacer   {O} Volver al centro"
        : z >= 0 && piezas[z].lado && P->h[sel].lat[piezas[z].lado - 1] ? "{+} Catálogo   {A} Pieza de la nave   {X} Poner   {C} Quitar laterales   {T} Opciones   {L}{R} Deshacer   {B} Girar   {E} Zoom"
        : "{+} Catálogo   {A} Pieza de la nave   {X} Poner   {C} Quitar   {T} Opciones   {L}{R} Deshacer   {B} Girar   {E} Zoom   {O} Salir");
}
