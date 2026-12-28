/* Hangar: construir la nave pieza a pieza, guardar planos y lanzar. Aquí va lo común y el modo fácil; la edición libre está en taller.c. */
#include "hangar.h"
#include "avion.h"
enum { AUTO, ENCIMA, CAMBIAR, DEBAJO };
enum { PON_NADA, PON_INSERTA, PON_CAMBIA, PON_LATERAL };
EstadoHangar hg = {.ref = BRISA, .giro = .6f, .alza = .14f, .dist = 12, .altu = 3, .zf = 1}; Cuentas cu;
static const char *donde_txt[] = {"Auto", "Encima", "Cambiar", "Debajo"};
static const u8 icono_cat[NCATS] = {P_GORRION, P_S2, P_YUNQUE, P_SEPS, P_LPET, P_TERMO}; const u8 simetrias[6] = {1, 2, 3, 4, 6, 8};
static int donde, sim = 3;
/* El modo fácil trabaja con una columna; la nave de verdad, pa.actual, es siempre un árbol. */
static Pila F;
#define A (&pa.actual)
#define P (&F)
#define PZ(i) (&piezas[P->h[i].p])

/* --- reglas de montaje --- */
static int admite(int p) { return !(piezas[p].marcas & (F_PUNTA | F_SEP | F_ESCUDO)); }
static int cabe(int l, int p, int n) { const Pieza *q = &piezas[l], *b = &piezas[p]; return q->empuje <= 0 || n < 2 || ((b->db + b->dt) / 2 + q->db) * sinf(M_PI / n) > q->db * .93f; }
static int encaja(int l, int p, int n) { int r = 1; for (int i = 0; i < LEN(simetrias); i++) if (simetrias[i] <= n && cabe(l, p, simetrias[i])) r = simetrias[i]; return r; }
/* Deja solo lo que se puede construir de verdad. */
static int sanea(Pila *p)
{
    Pila q; memset(&q, 0, sizeof q); snprintf(q.nombre, sizeof q.nombre, "%.*s", (int)sizeof q.nombre - 1, p->nombre); int n = p->n < 0 ? 0 : p->n > MAXF ? MAXF : p->n;
    for (int i = 0; i < n; i++) {
        int z = p->h[i].p; if (z >= NPIEZAS || piezas[z].lado || !pieza_libre(z)) continue;
        int j = q.n++; q.h[j].p = z; if (piezas[z].marcas & F_SEP && p->h[i].sep <= 101) q.h[j].sep = p->h[i].sep;
        for (int k = 0; k < 2; k++) { int l = p->h[i].lat[k] - 1, m = p->h[i].nlat[k]; if (l < 0 || !m || l == P_SEPL || l >= NPIEZAS || piezas[l].lado != k + 1 || !pieza_libre(l) || !admite(z)) continue; q.h[j].lat[k] = l + 1; q.h[j].nlat[k] = encaja(l, z, m); }
    }
    int d = memcmp(&q, p, sizeof q); *p = q; return d;
}
static int le_falta(const Plano *p) { for (int i = 0; i < p->n && i < MAXP; i++) if (p->h[i].p < NPIEZAS && !pieza_libre(p->h[i].p)) return p->h[i].p; return -1; } /* pieza sin investigar, o -1 */
/* Lo mismo para el árbol: fuera lo que no se pueda construir y todo lo que cuelgue de ello. */
static void poda(Plano *p)
{
    Plano q; memset(&q, 0, sizeof q); u8 nue[MAXP]; if (!plano_sano(p)) { snprintf(q.nombre, sizeof q.nombre, "Mi nave"); *p = q; return; }
    snprintf(q.nombre, sizeof q.nombre, "%s", p->nombre); q.modo = p->modo & (PL_MANO | PL_LIBRE);
    for (int i = 0; i < p->n; i++) { nue[i] = 255; if (!pieza_libre(p->h[i].p) || (i && nue[p->h[i].padre] == 255)) continue; nue[i] = q.n; Nodo *h = &q.h[q.n++]; *h = p->h[i]; if (i) h->padre = nue[h->padre]; if (!(piezas[h->p].marcas & F_SEP)) h->sep = 0; if (!(q.modo & PL_MANO)) h->eta[0] = h->eta[1] = 0; }
    *p = q;
}
/* Pasa la nave al modo fácil si cabe en él. */
static int a_facil(void) { Pila f; if (!pila_de_plano(&f, A)) return 0; F = f; sanea(&F); plano_de_pila(A, &F); hg.libre = 0; hg.sel = F.n ? F.n - 1 : 0; return 1; }
static void a_libre(void) { hg.libre = 1; taller_entrar(); }
static void segun_plano(void) { if (hg.libre || A->modo & PL_LIBRE || !a_facil()) a_libre(); }

/* --- deshacer --- */
typedef struct { Plano p; int sel; } Paso;
enum { NPASOS = 48 };
static Paso pasos[NPASOS]; static int npasos, paso, clave_ant; static double clave_t;
static void historia_nueva(void) { npasos = 1; paso = 0; pasos[0].p = *A; pasos[0].sel = hg.sel; clave_ant = 0; }
/* Los ajustes seguidos con la misma clave cuentan como un solo paso. */
void apunta(int clave)
{
    if (!hg.libre) plano_de_pila(A, &F);
    if (!memcmp(&pasos[paso].p, A, sizeof *A)) { pasos[paso].sel = hg.sel; return; }
    if (!(clave && clave == clave_ant && reloj - clave_t < 1 && paso > 0)) { if (paso == NPASOS - 1) memmove(pasos, pasos + 1, sizeof pasos[0] * (NPASOS - 1)); else paso++; }
    pasos[paso].p = *A; pasos[paso].sel = hg.sel; npasos = paso + 1; clave_ant = clave; clave_t = reloj; hg.brillo = 1;
}
void deshacer(int d)
{
    if (paso + d < 0 || paso + d >= npasos) { sonido(SO_NO); aviso(GRIS_, d < 0 ? "No hay nada que deshacer" : "No hay nada que rehacer"); return; }
    int s = d < 0 ? pasos[paso - 1].sel : pasos[paso + 1].sel; paso += d; *A = pasos[paso].p; segun_plano(); hg.sel = s < A->n ? s : 0; clave_ant = 0; sonido(SO_MOVER);
}

/* --- cambios en la nave --- */
static int destino(int z, int *i, const char **pq)
{
    const Pieza *q = &piezas[z]; *pq = NULL; *i = hg.sel;
    if (!pieza_libre(z)) { *pq = "Pieza sin investigar"; return PON_NADA; }
    if (q->lado) { if (!P->n) *pq = "Pon antes una pieza donde engancharlo"; else if (!admite(P->h[hg.sel].p)) *pq = "Ahí no se engancha: elige otra pieza con {A}"; return *pq ? PON_NADA : PON_LATERAL; }
    if (!P->n) { *i = 0; return PON_INSERTA; }
    int d = donde; const Pieza *s = PZ(hg.sel);
    if (d == AUTO) {
        if (q->marcas & F_PUNTA) { *i = 0; if (PZ(0)->marcas & F_PUNTA) return PON_CAMBIA; d = ENCIMA; }
        else d = s->empuje <= 0 || q->marcas & F_SEP ? DEBAJO : q->empuje > 0 ? CAMBIAR : ENCIMA;
    }
    if (d == CAMBIAR) return PON_CAMBIA;
    if (P->n >= MAXF) { *pq = "La nave ya tiene el máximo de piezas"; return PON_NADA; }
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
        P->h[i].p = z; ajusta_laterales(i); if (!punta) hg.sel = i; else if (a == PON_INSERTA) hg.sel++;
    }
    if (!P->nombre[0]) snprintf(P->nombre, sizeof P->nombre, "Mi nave");
    sonido(SO_PIEZA); apunta(0);
}
static void quitar(int ranura) /* -1: la pieza entera */
{
    if (!P->n) { sonido(SO_NO); return; }
    if (ranura >= 0) P->h[hg.sel].lat[ranura] = P->h[hg.sel].nlat[ranura] = 0;
    else { P->n--; memmove(&P->h[hg.sel], &P->h[hg.sel + 1], sizeof P->h[0] * (P->n - hg.sel)); memset(&P->h[P->n], 0, sizeof P->h[0]); if (hg.sel > 0) hg.sel--; }
    sonido(SO_VOLVER); apunta(0);
}
static void mover(int d)
{
    int j = hg.sel + d; if (!P->n || j < 0 || j >= P->n) { sonido(SO_NO); return; }
    Pila q = *P; P->h[hg.sel] = q.h[j]; P->h[j] = q.h[hg.sel]; hg.sel = j; sonido(SO_MOVER); apunta(0);
}
static void duplicar(void)
{
    if (!P->n || P->n >= MAXF) { sonido(SO_NO); aviso(ORO_, "La nave ya tiene el máximo de piezas"); return; }
    Pila q = *P; abre_hueco(hg.sel + 1); P->h[hg.sel + 1] = q.h[hg.sel]; hg.sel++; sonido(SO_PIEZA); apunta(0);
}
static void laterales(int k, int d)
{
    int l = P->h[hg.sel].lat[k] - 1, j = 0; if (l < 0) return;
    for (int i = 0; i < LEN(simetrias); i++) if (simetrias[i] <= P->h[hg.sel].nlat[k]) j = i;
    j += d; if (j < 0) { quitar(k); return; }
    if (j >= LEN(simetrias) || encaja(l, P->h[hg.sel].p, simetrias[j]) != simetrias[j]) { sonido(SO_NO); return; }
    P->h[hg.sel].nlat[k] = simetrias[j]; sonido(SO_MOVER); apunta(100 + hg.sel * 2 + k);
}
static void separacion(int d) { int a = sep_porcentaje(P->h[hg.sel].sep), b = a + d * 5; b = b < 0 ? 0 : b > 100 ? 100 : b; if (a == b) { sonido(SO_NO); return; } P->h[hg.sel].sep = sep_ajuste(b); sonido(SO_MOVER); apunta(200 + hg.sel); }

/* --- cálculos --- */
static void nota(int grave, const char *f, ...) __attribute__((format(printf, 2, 3)));
#include <stdarg.h>
static void nota(int g, const char *f, ...) { if (cu.nn >= LEN(cu.nota)) return; va_list a; va_start(a, f); vsnprintf(cu.nota[cu.nn].s, sizeof cu.nota[0].s, f, a); va_end(a); cu.nota[cu.nn++].grave = g; cu.impide |= g; }
float hangar_vel_separa(int i);
float hangar_vel_separa(int i) { return sep_prevista(&cu.v, i); } /* velocidad con la que se alejan las dos partes, con lo que se suelta ya gastado */
int hangar_avisa(const char *s);
int hangar_avisa(const char *s) { for (int i = 0; i < cu.nn; i++) if (strstr(cu.nota[i].s, s)) return 1; return 0; } /* para las pruebas */
static float orbitar(void) { const Cuerpo *c = &cuerpos[BRISA]; return ceilf((sqrt(c->mu / (c->radio + 1.4 * c->atm)) + .023 * c->atm) / 100) * 100; } /* con pérdidas típicas de ascenso */
/* Choques entre piezas de columnas distintas, como cilindros. */
static int chocan(const Nave *v, const Geo *g)
{
    for (int i = 0; i < g->ni; i++) for (int j = i + 1; j < g->ni; j++) {
        const Inst *a = &g->in[i], *b = &g->in[j]; const Pieza *p = &piezas[v->h[a->g].p], *q = &piezas[v->h[b->g].p]; if ((p->lado && p->empuje <= 0) || (q->lado && q->empuje <= 0) || v->h[b->g].padre == a->g || v->h[a->g].padre == b->g) continue;
        float ra = fmaxf(p->db, p->dt) / 2, rb = fmaxf(q->db, q->dt) / 2, za = a->z - (p->lado ? p->alto / 2 : 0), zb = b->z - (q->lado ? q->alto / 2 : 0), da = p->lado ? ra : 0, db = q->lado ? rb : 0; if (za + p->alto < zb + .06f || zb + q->alto < za + .06f) continue;
        if (hypotf(a->x + da * cosf(a->a) - b->x - db * cosf(b->a), a->y + da * sinf(a->a) - b->y - db * sinf(b->a)) < (ra + rb) * .93f - .02f) return p->lado && q->lado ? 2 : 1;
    }
    return 0;
}
void calcula(const Plano *p)
{
    static Plano ult; static int uref = -1, ulib, uhangar, urampa; static double ufon;
    if (uref == hg.ref && ufon == pa.fondos && ulib == pa.libre &&
        uhangar == limite_hangar() && urampa == limite_rampa() && !memcmp(&ult, p, sizeof ult)) return; /* solo si algo cambia */
    ult = *p; uref = hg.ref; ufon = pa.fondos; ulib = pa.libre; uhangar = limite_hangar(); urampa = limite_rampa();
    memset(&cu, 0, sizeof cu); nave_de_plano(&cu.v, p); Nave *v = &cu.v; const Geo *g = nave_geo(v); const Cuerpo *c = &cuerpos[hg.ref]; double gr = c->mu / (c->radio * c->radio), pr = densidad(hg.ref, 0) / 1.225, gc = cuerpos[BRISA].mu / (cuerpos[BRISA].radio * cuerpos[BRISA].radio);
    cu.precio = coste_lanzamiento(p); cu.piezas = g->ni; cu.masa = v->n ? nave_inercia(v, &cu.com, NULL) : 0; cu.alto = nave_alto(v); cu.lo = g->lo; cu.hi = g->hi; cu.ancho = nave_ancho(v); cu.ne = v->n ? etapas(v, gr, cu.e, LEN(cu.e)) : 0; cu.tripu = nave_tripu(v); cu.energia = nave_energia(v); if (!v->n) return;
    int ancha = 0, motor = 0, liq = 0, seco = -1, mando = nave_mando(v), s = siguiente_etapa(v); float F1 = 0;
    for (int i = 0; i < v->n; i++) {
        const Hueco *h = &v->h[i]; const Pieza *q = &piezas[h->p]; motor |= q->empuje > 0; liq |= q->empuje > 0 && !(q->marcas & F_SOLIDO);
        if (h->como == J_ENCIMA || h->como == J_DEBAJO) { const Pieza *o = &piezas[v->h[h->padre].p], *u = h->como == J_ENCIMA ? q : o, *l = h->como == J_ENCIMA ? o : q; cu.estrecho[i] = fabsf(u->db - l->dt) > .1f && !(u->marcas & F_PUNTA && u->db < l->dt); if (cu.estrecho[i]) ancha = i; }
        if (q->empuje > 0 && q->comb <= 0 && es_motor_activo(v, i)) { int t = 0; for (int k = 0; k < v->n; k++) t |= g->reg[k] == g->reg[i] && piezas[v->h[k].p].comb > 0 && piezas[v->h[k].p].empuje <= 0; if (!t) seco = i; }
        if (q->empuje > 0 && h->eta[0] == s && es_motor_activo(v, i)) for (int k = 0; k < g->cop[i]; k++) { const Inst *o = &g->in[g->ini[i] + k]; float d = q->lado ? q->db / 2 : 0; F1 += q->empuje; cu.cot = mad(cu.cot, v3(o->x + d * cosf(o->a), o->y + d * sinf(o->a), o->z - (q->lado ? q->alto / 2 : 0)), q->empuje); }
    }
    if (F1 > 0) cu.cot = mul(cu.cot, 1 / F1);
    cu.cop = nave_presion(v);
    for (int i = 0; i < cu.ne; i++) { Etapa *e = &cu.e[i]; cu.mar[i] = e->dv0; cu.ep[i] = (e->emp<=0 && e->emp0>0 ? e->emp0*jet_empuje(pr*1.225,0)/piezas[P_JET].empuje : e->emp + (e->emp0 - e->emp) * pr) / (e->masa * gr); cu.dv += e->dv; cu.dvmar += e->dv0; }
    float tierra = cu.ne ? cu.e[0].emp0 / (cu.e[0].masa * gc) : 1; const char *a = plano_aviso(p); int ch = chocan(v, g);
    if (a && strncmp(a, "Aviso", 5)) nota(1, "%s", a);
    else if (!cu.ne && motor) nota(1, "El motor no tiene combustible: pon un tanque encima");
    if (!pa.libre && cu.precio > pa.fondos) { char f[24]; dinero(f, sizeof f, ceil(cu.precio - pa.fondos)); nota(1, "Te faltan %s fondos", f); }
    if (cu.ne && seco >= 0) nota(0, "%s no tiene de dónde sacar combustible", piezas[v->h[seco].p].nombre);
    int extra = cu.precio - plano_precio(p);
    if (extra > 0) nota(0, "Refuerzo incluido +%d", extra);
    if (patas_cortas(v)) nota(0, "Patas demasiado altas. Bájalas para librar la tobera");
    int pista = avion_es(v);
    int alas=0,torre=0;
    for (int j=0;j<v->n;j++) {
        if (v->h[j].p==P_ALA) alas+=g->cop[j];
        if (v->h[j].p==P_TORRE) torre=1;
    }
    if (alas && avion_trenes(v)<2) nota(0,"Instala un Rodal delante y otro detrás del depósito");
    if (alas==1) nota(0,"Usa dos alas en simetría para equilibrar");
    if (torre && cu.tripu<2) nota(0,"Centella necesita dos plazas. Usa Garza o Albatros");
    if (!pista && cu.tripu && !nave_marca(v, F_PARA)) nota(0, "Sin paracaídas no hay vuelta");
    if (ancha) { const Hueco *h = &v->h[ancha], *o = &v->h[h->padre]; nota(0, "%s y %s no tienen el mismo ancho", piezas[h->como == J_ENCIMA ? h->p : o->p].nombre, piezas[h->como == J_ENCIMA ? o->p : h->p].nombre); }
    if (cu.ne) { int q = motor_perdido(v); if (q >= 0) nota(0, "%s se suelta sin haberse encendido", piezas[q].nombre); }
    if (cu.ne && siguiente_accion(v) != ACC_ENCENDER) nota(0, "La primera etapa no enciende ningún motor");
    if (!pista && cu.ne && tierra >= 1.05f && tierra < 1.2f) nota(0, "Despegue lento en Talos (%.2f). Mejor 1.3 o más", tierra);
    if (F1 > 0) { double d = hypot(cu.cot.x - cu.com.x, cu.cot.y - cu.com.y); if (d > .02 + .03 * fabs(cu.com.z - cu.cot.z)) nota(0, "El empuje no pasa por el centro de masas: se irá de lado"); }
    if (ch) nota(0, ch == 2 ? "Hay propulsores laterales que se tocan" : "Hay piezas que se atraviesan");
    if (!pista && cu.tripu && !nave_marca(v, F_ESCUDO) && cu.dv > orbitar() * .85f) nota(0, "Sin escudo térmico no vuelvas de una órbita");
    if (!cu.tripu && mando && !nave_marca(v, F_SOLAR)) nota(0, "Sin paneles solares la energía se acaba");
    if (!pista && cu.ne && !nave_marca(v, F_ALETA) && !liq) nota(0, "Unas aletas abajo la mantienen derecha");
}
void lanza(void)
{
    calcula(A); if (!A->n) { sonido(SO_NO); aviso(ORO_, "Empieza por una cápsula"); return; }
    for (int i = 0; i < cu.nn; i++) if (cu.nota[i].grave) { sonido(SO_NO); aviso(ROJO_, "%s", cu.nota[i].s); return; }
    lanzar(A);
}
static void salir(void) { sonido(SO_VOLVER); partida_guardar(); ir_a(PT_BASE); }

/* --- catálogo --- */
static int lista[NPIEZAS], nlista;
static void haz_lista(void)
{
    nlista = 0; for (int k = 0; k < 2; k++) for (int i = 0; i < NPIEZAS; i++) if (piezas[i].cat == hg.cat && (hg.libre || i != P_SEPL) && (k ? !pieza_libre(i) && tec_disponible(piezas[i].tec) == 1 : pieza_libre(i))) lista[nlista++] = i;
    if (hg.cursor[hg.cat] >= nlista) hg.cursor[hg.cat] = nlista ? nlista - 1 : 0;
}
int elegida(void) { return nlista ? lista[hg.cursor[hg.cat]] : -1; }
/* Acceso directo al catálogo, nunca instala piezas ni sustituye el plano. */
static int acceso_ala(void)
{
    if (hg.modo != CONSTRUIR || (hg.libre && taller_ocupado()) ||
        cu.ne || cu.v.n > 2 || cu.nn > 2 || avion_es(&cu.v)) return 0;
    int filas = 0;
    for (int i = 0; i < cu.nn; i++) filas += lineas(T_PEQ, cu.nota[i].s, DER_W - 41);
    return filas <= 5 && elegida() != P_DELTA;
}
static void buscar_ala(void)
{
    if (!pieza_libre(P_DELTA)) {
        aviso(ORO_, "Investiga %s", tecs[piezas[P_DELTA].tec].nombre);
        sonido(SO_NO);
        return;
    }
    hg.cat = C_TANQUE;
    hg.foco = 0;
    haz_lista();
    for (int i = 0; i < nlista; i++) if (lista[i] == P_DELTA) {
        hg.cursor[C_TANQUE] = i;
        sonido(SO_MOVER);
        break;
    }
}
static int desde_fila(int c, int n, int v) { int d = c - v / 2; return d > n - v ? (n > v ? n - v : 0) : d < 0 ? 0 : d; }
static double motor_superficie(const Pieza *p)
{
    if (p->marcas&F_JET) return jet_empuje(densidad(hg.ref,0),0);
    double pr=densidad(hg.ref,0)/1.225;
    return fmax(0,p->empuje*(p->isp+(p->isp0-p->isp)*pr)/p->isp);
}
static void resumen(int z, char *s, int n)
{
    const Pieza *p = &piezas[z]; if (!pieza_libre(z)) snprintf(s, n, "%s", tecs[p->tec].nombre); else if (p->empuje > 0) snprintf(s,n,"%s %.0f / Vacío %.0f kN",cuerpos[hg.ref].nombre,motor_superficie(p),p->marcas&F_JET?0.:p->empuje); else if (z == P_DELTA) snprintf(s, n, "Ala delta · Pista"); else if (p->comb > 0) snprintf(s, n, "%.0f t de combustible", p->comb);
    else if (p->tripu) snprintf(s, n, "%d piloto%s", p->tripu, p->tripu > 1 ? "s" : ""); else if (p->cat == C_MANDO) snprintf(s, n, "Sin piloto"); else snprintf(s, n, "%.0f kg", p->masa * 1000);
}
static void dato(float *y, const char *a, u32 c, const char *f, ...) __attribute__((format(printf, 4, 5)));
static void dato(float *y, const char *a, u32 c, const char *f, ...) { char s[96]; va_list v; va_start(v, f); vsnprintf(s, sizeof s, f, v); va_end(v); texto(T_PEQ, IZQ_X + 12, *y, GRIS_, IZQ, "%s", a); texto(T_PEQ, IZQ_X + IZQ_W - 12, *y, c, DER, "%s", s); *y += 20; }
static void ficha(int z, float y)
{
    const Pieza *p = &piezas[z]; y += parrafo(T_PEQ, IZQ_X + 12, y, IZQ_W - 24, CREMA_, z == P_DELTA ? "Ponla entre cabina y motor. Tu nave saldrá en pista con tren fijo." : p->desc) + 3;
    if (p->empuje > 0) {
        float izq = IZQ_X + 12, der = IZQ_X + IZQ_W - 12, centro = der - 62;
        double suelo = motor_superficie(p);
        rect(izq - 6, y, IZQ_W - 12, 20, PANEL2);
        texto(T_PEQ, izq, y, GRIS_, IZQ, "Entorno");
        texto(T_PEQ, centro, y, GRIS_, DER, "Empuje");
        texto(T_PEQ, der, y, GRIS_, DER, "Isp");
        y += 20;
        for (int i = 0; i < 2; i++) {
            u32 c = i ? CREMA_ : TURQ_;
            double f = i ? (p->marcas&F_JET ? 0 : p->empuje) : suelo;
            texto(T_PEQ, izq, y, c, IZQ, "%s", i ? "Vacío" : cuerpos[hg.ref].nombre);
            texto(T_PEQ, centro, y, c, DER, "%.1f kN", f);
            texto(T_PEQ, der, y, c, DER, "%.0f s", p->marcas&F_JET?jet_isp(i?0:densidad(hg.ref,0),0):p->isp * f / p->empuje);
            y += 20;
        }
    }
    if (z == P_DELTA) dato(&y, "Salida", TURQ_, "Pista de Talos");
    if (p->comb > 0) { if (p->empuje > 0) dato(&y, "Combustible", CREMA_, "%.1f t, %.0f s", p->comb, p->comb * p->isp * 9.80665f / p->empuje); else dato(&y, "Combustible", CREMA_, "%.1f t", p->comb); }
    if (p->tripu) dato(&y, "Tripulación", CREMA_, "%d", p->tripu);
    if (p->cat == C_MANDO || z == P_BAT) dato(&y, "Energía", CREMA_, "%.0f", p->extra);
    if (p->marcas & F_SOLAR) dato(&y, "Produce", CREMA_, "%.1f por segundo", p->extra);
    if (p->marcas & F_PARA) dato(&y, "Superficie", CREMA_, "%.0f m²", p->extra);
    if (p->marcas & F_ESCUDO) dato(&y, "Protección", CREMA_, "%.0f", p->extra);
    if (p->marcas & F_SEP) dato(&y, "Fuerza", CREMA_, "0 a 100 %%");
    if (p->comb > 0) dato(&y, "Masa vacío y lleno", CREMA_, "%.2f y %.2f t", p->masa, p->masa + p->comb); else if (p->masa < .1f) dato(&y, "Masa", CREMA_, "%.0f kg", p->masa * 1000); else dato(&y, "Masa", CREMA_, "%.2f t", p->masa);
    if (!p->lado && y <= ABAJO - (pieza_libre(z) ? 22 : 42)) { if (fabsf(p->db - p->dt) > .01f) dato(&y, "Ancho", CREMA_, "%.2f a %.2f m", p->dt, p->db); else dato(&y, "Ancho y alto", CREMA_, "%.2f x %.2f m", p->db, p->alto); }
    if (!pieza_libre(z) && y <= ABAJO - 20) dato(&y, "Investiga", TURQ_, "%s", tecs[p->tec].nombre);
}
void catalogo_dib(void)
{
    u32 vivo = hg.foco ? 0xff6a5038u : CORAL_, ti = hg.foco ? CREMA_ : 0xff1a1008u;
    char s[64]; panel(IZQ_X, ARRIBA, IZQ_W, ABAJO - ARRIBA); int c = hg.cursor[hg.cat], d0 = desde_fila(c, nlista, FILAS), y0 = ARRIBA + 76;
    for (int i = 0; i < NCATS; i++) rect(IZQ_X + 4 + i * 43.5f, ARRIBA + 4, 42, 42, i == hg.cat ? CORAL_ : 0xff3a2a20u);
    for (int i = 0; i < FILAS && d0 + i < nlista; i++) { int e = d0 + i == c; rect(IZQ_X + 4, y0 + i * 43, IZQ_W - 8, 41, e ? vivo : PANEL2); rect(IZQ_X + 5, y0 + i * 43 + 1, 39, 39, e ? 0x60000000u : 0x50000000u); }
    if (nlista > FILAS) { float h = FILAS * 43 - 2; rect(IZQ_X + IZQ_W - 3, y0, 2, h, 0xff4a3a30u); rect(IZQ_X + IZQ_W - 3, y0 + h * d0 / nlista, 2, h * FILAS / nlista, CREMA_); }
    for (int i = 0; i < NCATS; i++) pieza_dib(icono_cat[i], IZQ_X + 7 + i * 43.5f, ARRIBA + 7, 36, .7f);
    for (int i = 0; i < FILAS && d0 + i < nlista; i++) pieza_dib(lista[d0 + i], IZQ_X + 6, y0 + i * 43 + 2, 37, d0 + i == c ? fmod(reloj, 2 * M_PI) : .7f);
    for (int i = 0; i < FILAS && d0 + i < nlista; i++) if (!pieza_libre(lista[d0 + i])) rect(IZQ_X + 5, y0 + i * 43 + 1, 39, 39, 0xa0281a12u);
    for (int i = 0; i < NCATS; i++) if (i != hg.cat) rect(IZQ_X + 4 + i * 43.5f, ARRIBA + 4, 42, 42, 0x50281a12u);
    texto(T_NOR, IZQ_X + IZQ_W / 2, ARRIBA + 47, CREMA_, CEN, "{<}  %s  {>}", hg.cat == C_TANQUE ? "Tanques y alas" : categorias[hg.cat]);
    for (int i = 0; i < FILAS && d0 + i < nlista; i++) {
        int z = lista[d0 + i], e = d0 + i == c, l = pieza_libre(z); float y = y0 + i * 43; u32 k = e ? ti : l ? CREMA_ : 0xff8a7a6eu;
        char precio[32];
        dinero(precio, sizeof precio, piezas[z].precio);
        int motor = piezas[z].empuje > 0;
        float ancho = IZQ_W - 62;
        float nombre = ancho - (l && motor ? ancho_texto(T_PEQ, precio) + 6 : 0);
        int f = ancho_texto(T_NOR, piezas[z].nombre) > nombre ? T_PEQ : T_NOR;
        texto(f, IZQ_X + 50, y + (f == T_PEQ ? 0 : -2), k, IZQ, "%s", piezas[z].nombre);
        resumen(z, s, sizeof s);
        texto(T_PEQ, IZQ_X + 50, y + 20, e ? ti : l ? GRIS_ : TURQ_, IZQ, "%s", s);
        if (l) texto(T_PEQ, IZQ_X + IZQ_W - 12, y + (motor ? 2 : 20), e ? ti : ORO_, DER, "%s", precio);
    }
    if (!nlista) parrafo(T_PEQ, IZQ_X + 14, y0 + 6, IZQ_W - 28, GRIS_, "Aún no hay piezas de este tipo. Investiga para conseguirlas."); else ficha(elegida(), y0 + FILAS * 43 + 2);
}

/* --- opciones --- */
static int ops[14], nops, op;
static void haz_ops(void)
{
    nops = 0; if (P->n) { if (PZ(hg.sel)->marcas & F_SEP) ops[nops++] = OP_SEP; for (int k = 0; k < 2; k++) if (P->h[hg.sel].lat[k]) ops[nops++] = OP_LAT0 + k; ops[nops++] = OP_MOVER; ops[nops++] = OP_DUPLICAR; ops[nops++] = OP_QUITAR; }
    ops[nops++] = OP_MODO; ops[nops++] = OP_PLANOS; ops[nops++] = OP_NOMBRE; ops[nops++] = OP_NUEVA; ops[nops++] = OP_REF; ops[nops++] = OP_SALIR; if (op >= nops) op = nops - 1;
}
static void nombrar(int para, const char *s);
static void op_hacer(int o, int d)
{
    switch (o) {
    case OP_MOVER: mover(d); break; case OP_SEP: separacion(d); break; case OP_LAT0: case OP_LAT1: laterales(o - OP_LAT0, d); break;
    case OP_REF: do hg.ref = (hg.ref + d + NCUERPOS) % NCUERPOS; while (hg.ref == LUMBRE); sonido(SO_MOVER); break;
    }
}
static int planos_sel, planos_ini;
static void nueva(void)
{
    Plano v; memset(&v, 0, sizeof v); snprintf(v.nombre, sizeof v.nombre, "Mi nave"); if (hg.libre) v.modo = PL_LIBRE; *A = v; memset(&F, 0, sizeof F); memcpy(F.nombre, v.nombre, sizeof F.nombre); hg.foco = 0; hg.sel = 0; hg.cat = C_MANDO; donde = AUTO; hg.modo = CONSTRUIR; apunta(0); sonido(SO_ACEPTAR); aviso(TURQ_, "Nave nueva. {L} recupera la anterior");
}
/* Las opciones que valen igual en los dos modos. */
void op_comun(int o, int d)
{
    switch (o) {
    case OP_REF: op_hacer(o, d); break; case OP_PLANOS: hg.modo = PLANOS; planos_sel = planos_ini = 0; sonido(SO_ACEPTAR); break;
    case OP_NOMBRE: sonido(SO_ACEPTAR); nombrar(0, A->nombre); break; case OP_NUEVA: nueva(); break; case OP_SALIR: salir(); break;
    case OP_MODO:
        if (!hg.libre) a_libre(); else if (!a_facil()) { sonido(SO_NO); aviso(ORO_, A->modo & PL_MANO ? "Para el modo fácil, pon antes las etapas en automático" : "El modo fácil solo entiende cohetes de una columna"); return; }
        pa.hangar = hg.libre ? 2 : 1; hg.foco = 0; donde = AUTO; hg.modo = CONSTRUIR; apunta(0); sonido(SO_ACEPTAR); aviso(TURQ_, hg.libre ? "Modo avanzado: pon cada pieza donde quieras" : "Modo fácil: las piezas se colocan solas"); break;
    }
}
enum { OP_VE = 9 }; static int op_ini;
int op_lista(int *o, int n)
{
    int t = 0; if (en.rep & (B_ARR | B_ABA)) *o = menu_mover(*o, n);
    if (*o >= n) *o = n - 1;
    if (op_ini > *o) op_ini = *o;
    if (op_ini < *o - OP_VE + 1) op_ini = *o - OP_VE + 1;
    if (op_ini > n - OP_VE) op_ini = n > OP_VE ? n - OP_VE : 0;
    for (int i = 0; i < OP_VE && op_ini + i < n; i++) if (tocado(IZQ_X, ARRIBA + 44 + i * 38, IZQ_W, 38)) { t = *o == op_ini + i; *o = op_ini + i; }
    return t;
}
static void opciones_cuadro(void)
{
    haz_ops(); int o, x = op_lista(&op, nops); if (x) en.nue |= B_CRUZ;
    o = ops[op]; int d = en.rep & B_DER ? 1 : en.rep & B_IZQ ? -1 : 0; if (d) op_hacer(o, d);
    else if (en.nue & B_CRUZ) switch (o) {
        case OP_DUPLICAR: duplicar(); break; case OP_QUITAR: quitar(-1); break; case OP_PLANOS: case OP_NOMBRE: case OP_NUEVA: case OP_SALIR: case OP_MODO: op_comun(o, 1); break; default: op_hacer(o, 1); }
    else if (en.nue & (B_CIRC | B_TRI)) { hg.modo = CONSTRUIR; sonido(SO_VOLVER); }
    haz_ops(); for (int i = 0; i < nops && d; i++) if (ops[i] == o) op = i;
}
static const char *const op_nom[NOPS] = {"Mover", "Duplicar", "Quitar", "Separación", "", "", "Mis planos", "Cambiar nombre", "Crear desde cero", "Medir en", "Volver al centro", "", "Copias", "Altura", "Ángulo", "Hacer principal", "Orden de etapas", "Ver centros"};
static const char *const op_ay[NOPS] = {"Cambia la pieza de sitio en la nave.", "Otra igual, con todo lo que lleve colgado.", "También con {C} sin abrir este menú.", "Fuerza con la que se aleja lo que suelta.", "Cuántos lleva alrededor. Por debajo de uno se quitan.", "Cuántos lleva alrededor. Por debajo de uno se quitan.", "Guarda esta nave o abre otra.", "El nombre con el que despega.", "Empieza con el hangar vacío.", "Mundo para calcular el empuje/peso.", "La nave te espera aquí tal como está.",
    "", "Repartidas por igual alrededor.", "Sube o baja la pieza, de 5 en 5 cm.", "Gira alrededor de la nave, de 5 en 5 grados.", "Las demás pasan a colgar de esta pieza.", "Qué se enciende y qué se suelta en cada etapa.", "Masas, empuje y aire, sobre la nave."};
void op_dib(const int *lo, int n, int o, const char *(*nom)(int), const char *(*val)(int))
{
    panel(IZQ_X, ARRIBA, IZQ_W, ABAJO - ARRIBA); texto(T_TIT, IZQ_X + 14, ARRIBA + 5, CREMA_, IZQ, "Opciones"); if (n > OP_VE) texto(T_PEQ, IZQ_X + IZQ_W - 14, ARRIBA + 13, GRIS_, DER, "%d de %d", o + 1, n);
    for (int k = 0; k < OP_VE && op_ini + k < n; k++) { int i = op_ini + k, q = lo[i]; const char *s = nom ? nom(q) : NULL; if (!s) s = q == OP_MODO ? hg.libre ? "Pasar al modo fácil" : "Pasar a avanzado" : op_nom[q]; opcion(IZQ_X + 4, ARRIBA + 44 + k * 38, IZQ_W - 8, s, i == o, 1); }
    for (int k = 0; k < OP_VE && op_ini + k < n; k++) { int i = op_ini + k, q = lo[i]; char b[48]; const char *s = val ? val(q) : NULL; if (q == OP_REF) { snprintf(b, sizeof b, "{<} %s {>}", cuerpos[hg.ref].nombre); s = b; } if (s) texto(T_NOR, IZQ_X + IZQ_W - 12, ARRIBA + 49 + k * 38, i == o ? 0xff1a1008u : TURQ_, DER, "%s", s); }
    parrafo(T_PEQ, IZQ_X + 14, ABAJO - 60, IZQ_W - 28, GRIS_, lo[o] == OP_MODO ? hg.libre ? "Una columna de piezas que se colocan solas." : "Coge las piezas y ponlas donde quieras, también a los lados." : op_ay[lo[o]]);
}
static const char *facil_nom(int o) { return o == OP_LAT0 || o == OP_LAT1 ? piezas[P->h[hg.sel].lat[o - OP_LAT0] - 1].nombre : NULL; }
static const char *facil_val(int o)
{
    static char s[48]; if (o == OP_MOVER) return "sube {<} {>} baja";
    if (o == OP_SEP) snprintf(s, sizeof s, "{<} %d %% {>}", sep_porcentaje(P->h[hg.sel].sep)); else if (o == OP_LAT0 || o == OP_LAT1) snprintf(s, sizeof s, "{<} %d {>}", P->h[hg.sel].nlat[o - OP_LAT0]); else return NULL;
    return s;
}

/* --- planos, nombres y confirmación --- */
static char escrito[24]; static int para_que, tecla, mayus, confirma, elegido; /* para_que: 0 nombre, 1 guardar, 2 renombrar plano */
static const char *const letras[2][50] = {
 {"A","B","C","D","E","F","G","H","I","J","K","L","M","N","Ñ","O","P","Q","R","S","T","U","V","W","X","Y","Z","Á","É","Í","Ó","Ú","Ü","-",".","'","+","!","º"," ","0","1","2","3","4","5","6","7","8","9"},
 {"a","b","c","d","e","f","g","h","i","j","k","l","m","n","ñ","o","p","q","r","s","t","u","v","w","x","y","z","á","é","í","ó","ú","ü","-",".","'","+","!","º"," ","0","1","2","3","4","5","6","7","8","9"}};
static void nombrar(int q, const char *s) { para_que = q; snprintf(escrito, sizeof escrito, "%s", s); tecla = 0; mayus = !escrito[0]; hg.modo = NOMBRE; }
static void borra_letra(void) { int n = strlen(escrito); if (!n) { sonido(SO_NO); return; } do n--; while (n > 0 && ((u8)escrito[n] & 0xc0) == 0x80); escrito[n] = 0; if (!n) mayus = 1; sonido(SO_VOLVER); }
static void escribe(const char *l) { if (strlen(escrito) + strlen(l) >= sizeof escrito || (!escrito[0] && l[0] == ' ')) { sonido(SO_NO); return; } strcat(escrito, l); mayus = l[0] == ' '; sonido(SO_MOVER); }
static void guarda_en(int i) { poda(A); pa.planos[i] = *A; planos_sel = i + 2; hg.modo = PLANOS; sonido(SO_ACEPTAR); if (partida_guardar()) aviso(TURQ_, "Plano guardado: %s", A->nombre); else aviso(ROJO_, "No se ha podido escribir en la tarjeta"); }
static void guardar(void)
{
    for (int i = 0; i < pa.nplanos; i++) if (!strcmp(pa.planos[i].nombre, A->nombre)) { elegido = i; confirma = 1; hg.modo = CONFIRMAR; return; }
    if (pa.nplanos >= NPLANOS) { sonido(SO_NO); aviso(ORO_, "No caben más planos: borra alguno"); hg.modo = PLANOS; return; }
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
        if (para_que == 2) { memset(pa.planos[elegido].nombre, 0, sizeof escrito); snprintf(pa.planos[elegido].nombre, sizeof escrito, "%s", escrito); hg.modo = PLANOS; partida_guardar(); sonido(SO_ACEPTAR); return; }
        memset(A->nombre, 0, sizeof A->nombre); snprintf(A->nombre, sizeof A->nombre, "%s", escrito); memcpy(F.nombre, A->nombre, sizeof F.nombre); apunta(0); sonido(SO_ACEPTAR); if (para_que) guardar(); else hg.modo = CONSTRUIR;
    } else if (en.nue & B_CIRC) { hg.modo = para_que ? PLANOS : OPCIONES; sonido(SO_VOLVER); }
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
    *A = pa.planos[i]; poda(A); segun_plano(); hg.foco = 0; hg.modo = CONSTRUIR; donde = AUTO; apunta(0); sonido(SO_ACEPTAR); aviso(TURQ_, "Plano abierto. {L} recupera la anterior");
}
static void planos_cuadro(void)
{
    int n = pa.nplanos + 2, i; planos_sel = menu_mover(planos_sel >= n ? n - 1 : planos_sel, n); i = planos_sel - 2;
    if (planos_sel < planos_ini) planos_ini = planos_sel;
    if (planos_sel >= planos_ini + 11) planos_ini = planos_sel - 10;
    for (int k = 0; k < 11 && planos_ini + k < n; k++) if (tocado(40, 96 + k * 37, 480, 37)) { if (planos_sel == planos_ini + k) en.nue |= B_CRUZ; planos_sel = planos_ini + k; i = planos_sel - 2; break; }
    if (en.nue & B_CRUZ) { if (planos_sel == 0) { if (A->n) { sonido(SO_ACEPTAR); nombrar(1, A->nombre); } else { sonido(SO_NO); aviso(ORO_, "El hangar está vacío: no hay nada que guardar"); } } else if (planos_sel == 1) nueva(); else abrir(i); }
    else if (en.nue & B_CUAD && i >= 0) { elegido = i; confirma = 0; hg.modo = CONFIRMAR; sonido(SO_MOVER); }
    else if (en.nue & B_TRI && i >= 0) { elegido = i; sonido(SO_ACEPTAR); nombrar(2, pa.planos[i].nombre); }
    else if (en.nue & B_CIRC) { hg.modo = OPCIONES; sonido(SO_VOLVER); }
}
static void silueta(const Plano *p, float x, float y, float w, float h, u32 c, int liso) /* tumbada, con la punta a la derecha */
{
    static Nave v; nave_de_plano(&v, p); const Geo *g = nave_geo(&v); if (!v.n) return;
    float al = g->hi - g->lo + .1f, an = fmaxf(.6f, 2 * g->r), e = fminf(w / al, h / an);
    for (int lado = 1; lado >= 0; lado--) for (int i = 0; i < g->ni; i++) {
        const Inst *o = &g->in[i]; const Pieza *q = &piezas[v.h[o->g].p]; if (!q->lado != !lado || (q->lado && q->empuje <= 0)) continue;
        float l = q->alto * e, a = q->dt * e / 2, b = q->db * e / 2, z = x + w - (g->hi - o->z - (q->lado ? q->alto / 2 : q->alto)) * e, m = y + (o->y + (q->lado ? sinf(o->a) * q->db / 2 : 0)) * e; u32 k = liso ? c : q->empuje > 0 ? CORAL_ : q->marcas & F_SEP ? ORO_ : c;
        tri2(z, m - a, z, m + a, z - l + .6f, m + b, k); tri2(z, m - a, z - l + .6f, m + b, z - l + .6f, m - b, k); }
}
static void planos_dib(void)
{
    rect(0, 44, ANCHO, ALTO - 74, 0xc0100a06u); panel(32, 52, 496, 454); panel(536, 52, 392, 454); int n = pa.nplanos + 2; char s[24];
    for (int k = 0; k < 11 && planos_ini + k < n; k++) rect(40, 96 + k * 37, 480, 35, planos_ini + k == planos_sel ? CORAL_ : PANEL2);
    for (int k = 0; k < 11 && planos_ini + k < n; k++) if (planos_ini + k > 1) silueta(&pa.planos[planos_ini + k - 2], 360, 113.5f + k * 37, 150, 28, planos_ini + k == planos_sel ? 0xff3a2a20u : CREMA_, planos_ini + k == planos_sel);
    texto(T_TIT, 46, 57, CREMA_, IZQ, "Mis planos"); texto(T_PEQ, 516, 65, GRIS_, DER, "%d de %d", pa.nplanos, NPLANOS);
    for (int k = 0; k < 11 && planos_ini + k < n; k++) { int i = planos_ini + k, e = i == planos_sel; float y = 100 + k * 37; if (i < 2) texto(T_NOR, 52, y, e ? 0xff1a1008u : TURQ_, IZQ, i ? "Crear desde cero" : "Guardar esta nave"); else texto(T_NOR, 52, y, e ? 0xff1a1008u : le_falta(&pa.planos[i - 2]) >= 0 ? 0xff8a7a6eu : CREMA_, IZQ, "%s", pa.planos[i - 2].nombre); }
    const Plano *p = planos_sel == 0 ? A : planos_sel == 1 ? NULL : &pa.planos[planos_sel - 2];
    if (!p || !p->n) { texto(T_TIT, 732, 200, CREMA_, CEN, "Hangar vacío"); texto(T_PEQ, 732, 240, GRIS_, CEN, "Monta la nave a tu manera, pieza a pieza"); return; }
    Nave v; nave_de_plano(&v, p); Etapa e[16]; int ne = etapas(&v, 9.80665, e, 16), f = le_falta(p); float dv = 0, y = 104; for (int i = 0; i < ne; i++) dv += e[i].dv;
    nave_mini(&v, 548, 100, 180, 396, fmod(reloj * .5, 2 * M_PI)); texto(T_TIT, 732, 57, CREMA_, CEN, "%s", p->nombre); dinero(s, sizeof s, dv);
    #define DATO(a, ...) do { texto(T_PEQ, 744, y, GRIS_, IZQ, a); texto(T_NOR, 916, y + 18, CREMA_, DER, __VA_ARGS__); y += 48; } while (0)
    DATO("Delta-v", "%s m/s", s); DATO("Etapas", "%d", ne); DATO("Masa", "%.1f t", nave_masa(&v, NULL, NULL, NULL)); DATO("Altura", "%.1f m", nave_alto(&v)); dinero(s, sizeof s, coste_lanzamiento(p)); DATO("Precio", "%s", s);
    if (f >= 0) { texto(T_PEQ, 744, y + 4, ORO_, IZQ, "Falta investigar"); parrafo(T_PEQ, 744, y + 25, 172, CREMA_, tecs[piezas[f].tec].nombre); }
}
static void confirma_cuadro(void)
{
    if (en.nue & B_CRUZ || tocado(330, 300, 145, 40)) { if (confirma) { guarda_en(elegido); return; } aviso(TURQ_, "Plano borrado: %s", pa.planos[elegido].nombre); pa.nplanos--; memmove(&pa.planos[elegido], &pa.planos[elegido + 1], sizeof pa.planos[0] * (pa.nplanos - elegido)); memset(&pa.planos[pa.nplanos], 0, sizeof pa.planos[0]); partida_guardar(); sonido(SO_ACEPTAR); hg.modo = PLANOS; }
    else if (en.nue & B_CIRC || tocado(485, 300, 145, 40)) { hg.modo = PLANOS; sonido(SO_VOLVER); }
}
static void confirma_dib(void)
{
    rect(0, 44, ANCHO, ALTO - 74, 0xa0100a06u); panel(260, 190, 440, 166); rect(330, 300, 145, 40, CORAL_); rect(485, 300, 145, 40, PANEL2);
    texto(T_TIT, 480, 204, CREMA_, CEN, confirma ? "¿Sustituir este plano?" : "¿Borrar este plano?"); texto(T_NOR, 480, 246, ORO_, CEN, "%s", pa.planos[elegido].nombre);
    texto(T_NOR, 402, 307, 0xff1a1008u, CEN, confirma ? "{X} Sustituir" : "{X} Borrar"); texto(T_NOR, 557, 307, CREMA_, CEN, "{O} No");
}

/* --- vista de la nave --- */
Cam ojo(void) /* la misma cámara que escena_hangar */
{
    V3 m = v3(-cos(hg.giro) * cos(hg.alza), -sin(hg.giro) * cos(hg.alza), -sin(hg.alza)); Cam c = camara(v3(0, 0, 0), m, v3(0, 0, 1), .8f, .2f, 400); c.pos = mad(add(v3(0, 0, hg.altu), mul(m, -hg.dist)), c.d, hg.dist * .02); return c;
}
int proy(const Cam *c, float px, float py, float pz, float *x, float *y) { return proyecta(c, sub(v3(px, py, pz + hg.z0), c->pos), x, y); }
#define proy(c, z, x, y) proy(c, 0, 0, z, x, y)
static float medio_ancho(const Cam *c, float z, float r) { return r * c->f / fmax(len(sub(v3(0, 0, z), c->pos)), .5); }
void encuadra(float dt, float lo, float hi, float ancho)
{
    if (!hg.libre && origen(284, 80, 400, 360)) { hg.giro -= gesto.dx; hg.alza += gesto.dy; }
    hg.giro = fmodf(hg.giro + en.rx * dt * 2.4f, 2 * M_PI); hg.alza = clampf(hg.alza + en.ry * dt * 1.2f, hg.libre ? -.45f : -.05f, 1.2f); if (en.toque > 1) hg.zf = clampf(hg.zf - en.pellizco * .004f, .35f, 1.8f);
    float al = hi - lo, d = fmaxf(fmaxf(al * 1.85f + ancho * .5f, ancho * 2.2f + 1), 5), z = (lo + hi) / 2; int n = hg.libre ? A->n : P->n;
    if (hg.zoom && n) { const Pieza *p = &piezas[cu.v.h[hg.sel < cu.v.n ? hg.sel : 0].p]; z = hueco_z(&cu.v, hg.sel < cu.v.n ? hg.sel : 0) + p->alto / 2; d = fmaxf(p->alto * (hg.zoom == 1 ? 4.6f : 2.6f), fmaxf(p->db, .6f) * (hg.zoom == 1 ? 5.2f : 2.9f)) + p->db; if (d < 3) d = 3; }
    d *= hg.zf; z += hg.z0 - 24 * d / 643; float k = 1 - expf(-dt * 7); hg.dist += (d - hg.dist) * k; hg.altu += (z - hg.altu) * k;
}
static void nave_centro_dib(void)
{
    Cam c = ojo(); float x, y, x1, y1; int z = hg.modo == CONSTRUIR ? elegida() : -1;
    if (!P->n) {
        texto(T_TIT, MEDIO, 176, CREMA_, CEN, "Construye desde cero");
        texto(T_NOR, MEDIO, 214, CREMA_, CEN, z == P_DELTA ? "El ala va entre la cabina y el motor" : "Elige una cabina con {+} y pulsa {X}");
        texto(T_PEQ, MEDIO, 245, TURQ_, CEN, "Para un avión, busca el Ala Vencejo en Tanques"); return;
    }
    const Pieza *p = PZ(hg.sel); float b = hueco_z(&cu.v, hg.sel); if (!proy(&c, b, &x, &y) || !proy(&c, b + p->alto, &x1, &y1)) return;
    float w = medio_ancho(&c, b + p->alto / 2, fmaxf(p->db, p->dt) / 2) + 7, h; if (y1 > y) { h = y; y = y1; y1 = h; } y1 = clampf(y1 - 3, 78, 430); y = clampf(y + 3, 90, 438); if (w > 170) w = 170;
    u32 k = CORAL_; float q = fminf(9, (y - y1) / 2);
    for (int i = -1; i < 2; i += 2) { rect(x + i * w - 1, y1, 2, q, k); rect(x + i * w - 1, y - q, 2, q, k); rect(x + (i < 0 ? -w : w - 8), y1, 8, 2, k); rect(x + (i < 0 ? -w : w - 8), y - 2, 8, 2, k); }
    for (int i = 1; i < P->n; i++) if (cu.estrecho[i]) { float ax, ay, t = medio_ancho(&c, hueco_z(&cu.v, i - 1), fmaxf(PZ(i)->dt, PZ(i - 1)->db) / 2) + 4; if (proy(&c, hueco_z(&cu.v, i - 1), &ax, &ay) && ay > 80 && ay < 436) { rect(ax - t, ay - 1, 2 * t, 2, ORO_); tri2(ax + t + 4, ay + 6, ax + t + 16, ay + 6, ax + t + 10, ay - 6, ORO_); } }
    int i; const char *pq; if (z >= 0) { int a = destino(z, &i, &pq); if (a == PON_INSERTA) { float ax, ay, t = medio_ancho(&c, b, 1.0f) + 10 + 3 * sinf(reloj * 5); if (proy(&c, i ? hueco_z(&cu.v, i - 1) : cu.alto, &ax, &ay)) { ay = clampf(ay, 80, 438); if (t > 180) t = 180; rect(ax - t + 12, ay - 1.5f, 2 * t - 24, 3, TURQ_); tri2(ax - t, ay - 8, ax - t, ay + 8, ax - t + 13, ay, TURQ_); tri2(ax + t, ay - 8, ax + t, ay + 8, ax + t - 13, ay, TURQ_); } } }
    /* rótulo de la pieza elegida */
    int nl = 1; char l[3][64]; snprintf(l[0], 64, "%s", p->nombre); if (p->marcas & F_SEP) { if (hg.sel) { snprintf(l[nl++], 64, "Fuerza al %d %%", sep_porcentaje(P->h[hg.sel].sep)); snprintf(l[nl++], 64, "Se aleja a %.2f m/s", hangar_vel_separa(hg.sel)); } }
    else for (int j = 0; j < 2; j++) if (P->h[hg.sel].lat[j]) snprintf(l[nl++], 64, "%d x %s", P->h[hg.sel].nlat[j], piezas[P->h[hg.sel].lat[j] - 1].nombre);
    float an = 0; for (int j = 0; j < nl; j++) an = fmaxf(an, ancho_texto(j ? T_PEQ : T_NOR, l[j])); an += 20; float lat = 0; for (int j = 0; j < 1; j++) if (P->h[hg.sel].lat[0]) lat = medio_ancho(&c, b, piezas[P->h[hg.sel].lat[0] - 1].db);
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
/* Los cupos de campaña se pueden superar pagando. Los tramos y grupos
   del editor son límites duros y las simetrías solo cuentan una vez. */
static float capacidad_dib(float y)
{
    float x = DER_X + 12, r = DER_X + DER_W - 12;
    int h = limite_hangar(), t = limite_rampa();
    u32 hc = cu.piezas > h ? ORO_ : CREMA_, rc = t && cu.masa > t ? ORO_ : CREMA_;
    rect(x - 6, y, DER_W - 12, 47, PANEL2);
    if (pa.libre) {
        texto(T_PEQ, x, y + 2, GRIS_, IZQ, "Piezas");
        texto(T_PEQ, x, y + 24, GRIS_, IZQ, "Masa");
    } else {
        texto(T_PEQ, x, y + 2, GRIS_, IZQ, "Hangar N%d", pa.taller + 1);
        texto(T_PEQ, x, y + 24, GRIS_, IZQ, "Rampa N%d", pa.rampa + 1);
    }
    texto(T_PEQ, r, y + 2, hc, DER, "%d / %d piezas", cu.piezas, h);
    if (t) texto(T_PEQ, r, y + 24, rc, DER, "%.1f / %d t", cu.masa, t);
    else texto(T_PEQ, r, y + 24, rc, DER, pa.libre ? "%.1f t" : "%.1f t  ·  sin límite", cu.masa);
    y += 50;
    texto(T_PEQ, x, y, GRIS_, IZQ, hg.libre ? "Grupos %d/%d" : "Tramos %d/%d", hg.libre ? cu.v.n : P->n, hg.libre ? MAXP : MAXF);
    texto(T_PEQ, r, y, GRIS_, DER, "Alto %.1f m", cu.alto);
    char s[32]; dinero(s, sizeof s, cu.precio);
    texto(T_PEQ, x, y + 24, CREMA_, IZQ, "Coste total");
    texto(T_NOR, r, y + 20, !pa.libre && cu.precio > pa.fondos ? ROJO_ : ORO_, DER, "%s", s);
    return y + 50;
}

static void cifras_dib(void)
{
    int pista = avion_es(&cu.v);
    int vis = cu.ne > 6 ? 6 : cu.ne, compacto = vis > 4, h = compacto ? 21 : 27;
    float x = DER_X + 12, r = DER_X + DER_W - 12, cx = DER_X + DER_W / 2;
    float y = ARRIBA + 4, yl = ABAJO - 46;
    panel(DER_X, ARRIBA, DER_W, ABAJO - ARRIBA);
    rect(DER_X + 4, y, DER_W - 8, 29, PANEL2);
    texto(T_NOR, x + 7, y + 1, TURQ_, CEN, "{<}");
    texto(T_NOR, r - 7, y + 1, TURQ_, CEN, "{>}");
    texto(T_NOR, cx, y + 1, TURQ_, CEN, "Suelo de %s", cuerpos[hg.ref].nombre);
    y += 31;
    int turbina=cu.ne && cu.e[0].emp<=0 && cu.e[0].emp0>0;
    if (vis) {
        texto(T_PEQ, x, y, GRIS_, IZQ, "Etapa");
        texto(T_PEQ, x + 86, y, GRIS_, CEN, turbina?"Duración":"Delta-v");
        texto(T_PEQ, r, y, GRIS_, DER, "Empuje/peso");
        y += 22;
    } else {
        texto(T_PEQ, cx, y + 3, GRIS_, CEN, "Sin etapas de propulsión");
        y += 28;
    }
    char s[32];
    for (int i = 0; i < vis; i++) {
        float w = cu.ep[i]; int fuente = compacto ? T_PEQ : T_NOR;
        rect(x - 6, y, DER_W - 12, h - 1, PANEL2);
        rect(x - 6, y, 28, h - 1, 0xff3a2a20u);
        texto(fuente, x + 8, y, CREMA_, CEN, "%d", i + 1);
        dinero(s, sizeof s, cu.e[i].dv);
        if (turbina) texto(fuente,x+86,y,CREMA_,CEN,"%.0f s",cu.e[i].t);
        else texto(fuente, x + 86, y, CREMA_, CEN, "%s m/s", s);
        texto(fuente, r, y, i || pista ? CREMA_ : w < 1 ? ROJO_ : w < 1.2f ? ORO_ : TURQ_, DER, "%.2f", w);
        y += h;
    }
    y += 3;
    dinero(s, sizeof s, cu.dv);
    if (turbina) texto(T_PEQ,x,y+3,GRIS_,IZQ,"Solo con aire");
    else if (cu.ne > vis) texto(T_PEQ, x, y + 3, GRIS_, IZQ, "%d etapas", cu.ne);
    else texto(T_PEQ, x, y + 3, GRIS_, IZQ, "Delta-v vacío");
    if (turbina) texto(T_NOR,r,y,TURQ_,DER,"%.0f kN",cu.ep[0]*cu.e[0].masa*cuerpos[hg.ref].g);
    else texto(T_NOR, r, y, CREMA_, DER, "%s m/s", s);
    /* El lanzamiento sigue siendo desde Talos. La referencia solo modifica
       el empuje y el peso que se consultan en el banco de pruebas. */
    if (pista) {
        texto(T_PEQ, x, y + 24, TURQ_, IZQ, "Pista de Talos");
        if (vis) texto(T_PEQ, r, y + 24, GRIS_, DER, "Etapa 1  ·  %.0f s", cu.e[0].t);
    } else {
        float objetivo = orbitar();
        dinero(s, sizeof s, objetivo);
        texto(T_PEQ, x, y + 24, GRIS_, IZQ, "Órbita de Talos");
        texto(T_PEQ, r, y + 24, GRIS_, DER, "%s m/s", s);
        rect(x, y + 47, r - x, 4, 0xff3a2a20u);
        rect(x, y + 47, (r - x) * clampf(cu.dv / objetivo, 0, 1), 4, cu.dv >= objetivo ? TURQ_ : CORAL_);
    }
    y = capacidad_dib(y + 59);
    int i;
    for (i = 0; i < cu.nn; i++) {
        const Nota *n = &cu.nota[i];
        if (y + 21 * lineas(T_PEQ, n->s, DER_W - 41) > yl - (i < cu.nn - 1 ? 21 : 0)) break;
        u32 c = n->grave ? ROJO_ : ORO_;
        tri2(x, y + 16, x + 13, y + 16, x + 6.5f, y + 4, c);
        y += parrafo(T_PEQ, x + 19, y, DER_W - 41, n->grave ? 0xffb0b0ffu : CREMA_, n->s);
    }
    if (i < cu.nn) texto(T_PEQ, x + 19, y, GRIS_, IZQ, i ? "y %d aviso%s más" : "%d aviso%s", cu.nn - i, cu.nn - i > 1 ? "s" : "");
    if (acceso_ala()) {
        int libre = pieza_libre(P_DELTA);
        u32 k = libre ? TURQ_ : ORO_;
        rect(x - 6, 389, DER_W - 12, 63, PANEL2);
        rect(x - 6, 389, 3, 63, k);
        texto(T_NOR, x + 5, 394, k, IZQ, libre ? "Ver Ala Vencejo  {>}" : "¿Quieres un avión?");
        texto(T_PEQ, x + 5, 421, CREMA_, IZQ, libre ? "Tanques y alas  ·  Salida en pista" : "Investiga %s", tecs[piezas[P_DELTA].tec].nombre);
    }
    int listo = cu.v.n && !cu.impide;
    rect(DER_X + 4, yl, DER_W - 8, 42, listo ? CORAL_ : 0xff3a2a20u);
    if (listo && hg.brillo > 0) rect(DER_X + 4, yl, DER_W - 8, 42, conalfa(0x80ffffffu, hg.brillo));
    texto(T_TIT, cx, yl + 4, listo ? 0xff1a1008u : 0xff8a7a6eu, CEN, listo ? (pista ? "{S} A pista" : "{S} Lanzar") : (pista ? "A pista" : "Lanzar"));
}

/* --- cuadro --- */
void hangar_entrar(void)
{
    if (pa.nplanos < 0 || pa.nplanos > NPLANOS) pa.nplanos = 0;
    if (pa.hangar < 0 || pa.hangar > 2) pa.hangar = 0;
    poda(A); hg.libre = pa.hangar == 2; segun_plano(); if (!A->n) hg.cat = C_MANDO;
    hg.modo = pa.hangar ? CONSTRUIR : ELEGIR; hg.foco = 0; donde = AUTO; hg.zoom = 0; hg.zf = 1; op = op_ini = 0; historia_nueva(); calcula(A); hg.z0 = hangar_suelo(&cu.v); encuadra(10, cu.lo, A->n ? cu.hi : 3, A->n ? cu.ancho : 1.3f);
}
static int palanca(float v, float dt, int *dir, float *t) /* -1, 0, 1 con repetición */
{
    int d = v > .55f ? 1 : v < -.55f ? -1 : 0; if (d != *dir) { *dir = d; *t = .38f; return d; }
    if (d && (*t -= dt) <= 0) { *t = .11f; return d; }
    return 0;
}
int catalogo_cuadro(void)
{
    int c0 = hg.cat;
    if (en.rep & B_DER) hg.cat = (hg.cat + 1) % NCATS;
    if (en.rep & B_IZQ) hg.cat = (hg.cat + NCATS - 1) % NCATS;
    for (int i = 0; i < NCATS; i++) if (tocado(IZQ_X + 4 + i * 43.5f, ARRIBA, 43, 46)) hg.cat = i;
    if (hg.cat != c0) sonido(SO_MOVER);
    haz_lista(); hg.cursor[hg.cat] = menu_mover(hg.cursor[hg.cat], nlista); int d0 = desde_fila(hg.cursor[hg.cat], nlista, FILAS), t = 0;
    for (int i = 0; i < FILAS && d0 + i < nlista; i++) if (tocado(IZQ_X, ARRIBA + 76 + i * 43, IZQ_W, 43)) { if (hg.cursor[hg.cat] == d0 + i) t = 1; else sonido(SO_MOVER); hg.cursor[hg.cat] = d0 + i; break; }
    return t;
}
static void construir_cuadro(float dt)
{
    static int dv, dh; static float tv, th; int v = palanca(en.ly, dt, &dv, &tv), h = palanca(en.lx, dt, &dh, &th);
    int z; if (catalogo_cuadro()) en.nue |= B_CRUZ;
    static int ultima=-1;
    z = elegida();
    if (z!=ultima) {
        if (z==P_ALA || z==P_AZOR) sim=1;
        else if (z==P_TORRE) sim=0;
        ultima=z;
    }
    int lat = z >= 0 && piezas[z].lado;
    if (v && P->n) { int s = hg.sel + v; if (s >= 0 && s < P->n) { hg.sel = s; sonido(SO_MOVER); } }
    if (P->n && z >= 0) { int *q = lat ? &sim : &donde, n = lat ? LEN(simetrias) : 4; float w = lat ? 44 : 84; if (h && *q + h >= 0 && *q + h < n) { *q += h; sonido(SO_MOVER); } for (int k = 0; k < n; k++) if (tocado(MEDIO - n * w / 2 + k * w, 470, w, 36)) { *q = k; sonido(SO_MOVER); } }
    if (toque_breve(284, 80, 400, 360)) { Cam c = ojo(); float x, y0, y1; for (int i = 0; i < P->n; i++) { float b = hueco_z(&cu.v, i); if (proy(&c, b, &x, &y0) && proy(&c, b + PZ(i)->alto, &x, &y1) && gesto.y <= y0 && gesto.y > y1) { hg.sel = i; sonido(SO_MOVER); } } }
    if (tocado(DER_X, ABAJO - 48, DER_W, 48)) en.nue |= B_START;
    if (en.nue & B_START) lanza();
    else if (en.nue & B_CRUZ) { if (z >= 0) poner(z); else sonido(SO_NO); }
    else if (en.nue & B_CUAD) quitar(lat && P->n && P->h[hg.sel].lat[piezas[z].lado - 1] ? piezas[z].lado - 1 : -1);
    else if (en.nue & B_TRI) { hg.modo = OPCIONES; op = 0; sonido(SO_ACEPTAR); }
    else if (en.nue & B_CIRC) salir();
}
/* La primera vez se elige cómo se quiere construir. */
static int manera;
static void elegir_cuadro(void)
{
    if (en.rep & (B_IZQ | B_DER | B_ARR | B_ABA)) { manera = !manera; sonido(SO_MOVER); }
    for (int i = 0; i < 2; i++) if (tocado(150 + i * 340, 120, 320, 300)) { if (manera == i) en.nue |= B_CRUZ; manera = i; }
    if (en.nue & B_CRUZ) { pa.hangar = manera ? 1 : 2; if (manera) { if (!a_facil()) a_libre(); } else a_libre(); hg.modo = CONSTRUIR; historia_nueva(); sonido(SO_ACEPTAR); } else if (en.nue & B_CIRC) salir();
}
static void elegir_dib(void)
{
    static const char *n[2] = {"Modo avanzado", "Modo fácil"}, *d[2] = {"Pega cada pieza donde quieras, encima, debajo o al costado, con simetría y etapas a tu gusto.", "Elige una pieza y se colocará en la columna. Los laterales se reparten con simetría."};
    rect(0, 44, ANCHO, ALTO - 74, 0xa0100a06u); texto(T_TIT, 480, 70, CREMA_, CEN, "¿Cómo quieres construir?");
    for (int i = 0; i < 2; i++) { float x = 150 + i * 340; panel(x, 120, 320, 300); if (i == manera) marco(x, 120, 320, 300, 3, CORAL_); }
    static Nave v[2]; if (!v[0].n) { static const u8 q[2][6] = {{P_NARIZ, P_S2, P_YUNQUE, 0}, {P_PARA, P_GORRION, P_S2, P_YUNQUE}}; Pila f; memset(&f, 0, sizeof f); for (int i = 0; i < 4; i++) f.h[f.n++].p = q[1][i]; Plano p; plano_de_pila(&p, &f); nave_de_plano(&v[1], &p); int t = 2; Nodo *h = &p.h[p.n]; h->p = P_SEPL; h->padre = t; h->como = J_LADO; h->num = 2; h++; h->p = q[0][1]; h->padre = p.n; h->como = J_LADO; h->num = 1; h++; h->p = q[0][0]; h->padre = p.n + 1; h->como = J_ENCIMA; h->num = 1; h++; h->p = q[0][2]; h->padre = p.n + 1; h->como = J_DEBAJO; h->num = 1; p.n += 4; nave_de_plano(&v[0], &p); }
    for (int i = 0; i < 2; i++) nave_mini(&v[i], 170 + i * 340, 132, 280, 130, fmod(reloj * .5, 2 * M_PI));
    for (int i = 0; i < 2; i++) { float x = 150 + i * 340; texto(T_TIT, x + 160, 266, i == manera ? CORAL_ : CREMA_, CEN, "%s", n[i]); parrafo(T_PEQ, x + 20, 304, 280, CREMA_, d[i]); }
    texto(T_PEQ, 480, 436, GRIS_, CEN, "Puedes cambiar cuando quieras en las opciones del hangar");
}
void hangar_cuadro(float dt)
{
    if (hg.sel >= A->n) hg.sel = A->n ? A->n - 1 : 0;
    haz_lista(); int m = hg.modo; hg.brillo = fmaxf(0, hg.brillo - dt * 3);
    if (m == CONSTRUIR || m == OPCIONES || m == FASES) { if (hg.libre && taller_ocupado()) ; else if (en.nue & B_L) deshacer(-1); else if (en.nue & B_R) deshacer(1); if (en.nue & B_SELECT && !(hg.libre && taller_ocupado())) { hg.zoom = (hg.zoom + 1) % 3; hg.zf = 1; sonido(SO_MOVER); } }
    if (tocado(DER_X + 6, 389, DER_W - 12, 63) && acceso_ala()) buscar_ala();
    if ((m == CONSTRUIR || m == OPCIONES || m == FASES) && tocado(DER_X, ARRIBA, DER_W, 36))
        op_hacer(OP_REF, en.tx < DER_X + 64 ? -1 : 1);
    int taller = hg.libre && (m == CONSTRUIR || m == OPCIONES || m == FASES);
    if (taller) taller_cuadro(dt); else switch (m) { case CONSTRUIR: construir_cuadro(dt); break; case OPCIONES: if (en.nue & B_START) lanza(); else opciones_cuadro(); break; case PLANOS: planos_cuadro(); break; case NOMBRE: nombre_cuadro(); break; case ELEGIR: elegir_cuadro(); break; default: confirma_cuadro(); }
    if (hg.sel >= A->n) hg.sel = A->n ? A->n - 1 : 0;
    haz_lista(); taller = hg.libre && (hg.modo == CONSTRUIR || hg.modo == OPCIONES || hg.modo == FASES);
    if (taller) { taller_dib(); cifras_dib(); barra_agencia("Hangar  ·  Avanzado"); pie(taller_pie()); return; }
    if (!hg.libre) haz_ops();
    static const Nave nada; int tapada = hg.modo == PLANOS || hg.modo == CONFIRMAR || hg.modo == ELEGIR; calcula(A); hg.z0 = hangar_suelo(&cu.v); encuadra(dt, cu.lo, A->n ? cu.hi : 3, A->n ? cu.ancho : 1.3f);
    escena_hangar(tapada ? &nada : &cu.v, hg.giro, hg.alza, hg.dist, hg.altu, A->n && !hg.libre ? 1ull << hg.sel : 0, NULL);
    if (hg.modo == CONSTRUIR || hg.modo == OPCIONES) {
        nave_centro_dib(); if (P->n) { float w = ancho_texto(T_NOR, P->nombre) + 32; rect(MEDIO - w / 2, 50, w, 28, PANEL); texto(T_NOR, MEDIO, 51, CREMA_, CEN, "%s", P->nombre); }
        if (hg.modo == CONSTRUIR) { catalogo_dib(); tira_dib(); } else op_dib(ops, nops, op, facil_nom, facil_val);
        cifras_dib();
    } else if (hg.modo == PLANOS) planos_dib(); else if (hg.modo == NOMBRE) nombre_dib(); else if (hg.modo == ELEGIR) elegir_dib(); else { planos_dib(); confirma_dib(); }
    barra_agencia(hg.modo == CONSTRUIR || hg.modo == OPCIONES ? "Hangar  ·  Fácil" : "Hangar"); int z = elegida();
    (void)z; pie(hg.modo == OPCIONES ? "{L} {R} Deshacer    {S} Lanzar"
        : hg.modo == PLANOS ? planos_sel > 1 ? "{X} Abrir    {C} Borrar    {T} Cambiar nombre" : ""
        : hg.modo == NOMBRE ? "{X} Escribir    {C} Borrar    {T} Mayúsculas    {R} Espacio    {S} Aceptar"
        : hg.modo == CONFIRMAR || hg.modo == ELEGIR ? ""
        : !P->n ? "{X} Poner    {T} Opciones y planos    {L} Deshacer"
        : "{X} Poner    {A} Elegir pieza    {C} Quitar    {T} Opciones y planos    {L} {R} Deshacer");
}
