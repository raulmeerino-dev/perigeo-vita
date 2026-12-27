/* Taller: edición libre. Las piezas se cogen, se llevan con el cursor y se pegan en cualquier hueco o costado de la nave. */
#include "hangar.h"
#define A (&pa.actual)
enum { VX0 = 288, VX1 = 680, VY0 = 84, VY1 = 440 };                       /* por dónde se mueve el cursor */
typedef struct { int ok, padre, como, inst, z, ang; } Ancla;              /* dónde se pegaría lo que se lleva */
static Plano mano, var[4], prueba; static Nave nmano[4]; static int lleva, del_catalogo, simet = 1, fino;  /* var[como]: lo mismo, con la raíz que toca para pegarlo así */
static Plano antes; static int antes_sel;                                 /* para cancelar */
static Ancla an; static int cogida, fija;                                 /* cogida: hay ancla; fija: elegida con la cruceta, no se busca otra hasta mover el cursor */
static float cx = MEDIO, cy = 262, fx, fy; static int sobre = -1, centros = 1, op, eop, eini;
static int dedo, entro; static float tx0, ty0, gx, ax;
int taller_ocupado(void) { return lleva; }

/* --- árboles --- */
static u8 inversa_[4] = {0, J_DEBAJO, J_ENCIMA, 0};
/* Cambia la raíz al grupo i. Solo se puede si el camino hasta él son uniones de punta con punta. */
static int reraiz(Plano *p, int i, u8 *mapa)
{
    int cam[MAXP], n = 0; for (int k = i; ; k = p->h[k].padre) { cam[n++] = k; if (!k) break; if (p->h[k].como == J_LADO) return 0; }
    Plano q = *p; int orden[MAXP], no = 0; u8 nue[MAXP]; memset(nue, 255, sizeof nue); s8 pad[MAXP]; u8 como[MAXP];
    for (int k = 0; k < p->n; k++) { pad[k] = k ? p->h[k].padre : -1; como[k] = p->h[k].como; }
    for (int k = 0; k + 1 < n; k++) { pad[cam[k + 1]] = cam[k]; como[cam[k + 1]] = inversa_[p->h[cam[k]].como]; }
    pad[i] = -1; como[i] = J_RAIZ; orden[no++] = i; for (int a = 0; a < no; a++) for (int k = 0; k < p->n; k++) if (pad[k] == orden[a]) orden[no++] = k;
    for (int a = 0; a < no; a++) nue[orden[a]] = a;
    for (int a = 0; a < no; a++) { int k = orden[a]; q.h[a] = p->h[k]; q.h[a].padre = a ? nue[pad[k]] : 0; q.h[a].como = como[k]; if (como[k] != J_LADO) { q.h[a].num = 1; q.h[a].z = 0; q.h[a].ang = 0; } }
    *p = q; if (mapa) memcpy(mapa, nue, sizeof nue);
    return 1;
}
static uint64_t rama(const Plano *p, int i) { uint64_t m = 1ull << i; for (int k = i + 1; k < p->n; k++) if (m >> p->h[k].padre & 1) m |= 1ull << k; return m; }
/* Saca de p los grupos de m a q (o los tira si q es NULL). r: la raíz de lo que sale. */
static void saca(Plano *p, uint64_t m, int r, Plano *q)
{
    u8 a[MAXP] = {0}, b[MAXP] = {0}; Plano s = *p, d; memset(&d, 0, sizeof d); memset(s.h, 0, sizeof s.h); s.n = 0;
    for (int i = 0; i < p->n; i++) { int fuera = m >> i & 1; Plano *o = fuera ? &d : &s; u8 *nue = fuera ? b : a; nue[i] = o->n; Nodo *h = &o->h[o->n++]; *h = p->h[i]; if (i != r) h->padre = nue[h->padre]; else if (fuera) { h->padre = 0; h->como = J_RAIZ; h->num = 1; h->z = 0; h->ang = 0; } }
    *p = s; if (q) *q = d;
}
/* Etapas a mano: sin huecos en la numeración. */
static void compacta(Plano *p)
{
    int usa[256] = {0}, nu[256], n = 0; for (int i = 0; i < p->n; i++) for (int k = 0; k < 2; k++) { if (etapa_pide(p->h[i].p, k)) usa[p->h[i].eta[k]] = 1; else p->h[i].eta[k] = 0; }
    for (int i = 0; i < 256; i++) nu[i] = usa[i] ? n++ : 0;
    for (int i = 0; i < p->n; i++) for (int k = 0; k < 2; k++) if (etapa_pide(p->h[i].p, k)) p->h[i].eta[k] = nu[p->h[i].eta[k]];
}
/* A lo recién puesto se le busca etapa comparando con el orden automático: con quien iría junto o, si no, justo antes del que le sigue. */
static void encaja_etapas(Plano *p, int viejos)
{
    static Nave v; Plano q = *p; q.modo &= ~PL_MANO; nave_de_plano(&v, &q); u8 lista[2 * MAXP]; int n = 0;
    for (int a = 255; a >= 0; a--) for (int i = viejos; i < p->n; i++) for (int k = 0; k < 2; k++) if (etapa_pide(p->h[i].p, k) && v.h[i].eta[k] == a) lista[n++] = i * 2 + k;
    u8 ya[2 * MAXP] = {0}; for (int i = 0; i < viejos; i++) ya[2 * i] = ya[2 * i + 1] = 1;
    for (int x = 0; x < n; x++) {
        int i = lista[x] / 2, k = lista[x] % 2, a = v.h[i].eta[k], igual = -1, sig = 256, m = 0, max = -1;
        for (int j = 0; j < p->n; j++) for (int l = 0; l < 2; l++) if (ya[2 * j + l] && etapa_pide(p->h[j].p, l)) { int b = v.h[j].eta[l], e = p->h[j].eta[l]; if (e > max) max = e; if (b == a) igual = e; if (b > a && b < sig) { sig = b; m = e; } }
        if (igual >= 0) p->h[i].eta[k] = igual; else if (sig == 256) p->h[i].eta[k] = max + 1; else { for (int j = 0; j < p->n; j++) for (int l = 0; l < 2; l++) if (ya[2 * j + l] && p->h[j].eta[l] >= m) p->h[j].eta[l]++; p->h[i].eta[k] = m; }
        ya[lista[x]] = 1; }
    compacta(p);
}

/* --- lo que se lleva --- */
static void prepara_mano(void)
{
    for (int c = J_ENCIMA; c <= J_LADO; c++) { var[c] = mano; if (c != J_LADO) { int k = 0, sig = 1; while (sig) { sig = 0; for (int i = 1; i < mano.n; i++) if (mano.h[i].padre == k && mano.h[i].como == (c == J_ENCIMA ? J_DEBAJO : J_ENCIMA)) { k = i; sig = 1; break; } } reraiz(&var[c], k, NULL); } nave_de_plano(&nmano[c], &var[c]); }
    lleva = 1; cogida = fija = 0;
}
static int libre_en(const Nave *v, const Geo *g, int i, int como) /* ¿puede colgar de i lo que se lleva? */
{
    int z = var[como].h[0].p; if (!cuelga(v->h[i].p, z, como)) return 0;
    if (como == J_ENCIMA) return g->arr[i] < 0; if (como == J_DEBAJO) return g->aba[i] < 0;
    if (v->h[i].p == P_SEPL) for (int k = i + 1; k < v->n; k++) if (v->h[k].padre == i) return 0;
    return 1;
}
/* Punto de unión y centro de la pieza una vez puesta. */
static void sitio(const Nave *v, const Geo *g, const Ancla *a, V3 *j, V3 *c)
{
    const Inst *o = &g->in[a->inst]; const Pieza *p = &piezas[v->h[o->g].p], *q = &piezas[var[a->como].h[0].p];
    if (a->como != J_LADO) { *j = v3(o->x, o->y, o->z + (a->como == J_ENCIMA ? p->alto : 0)); *c = *j; c->z += (a->como == J_ENCIMA ? 1 : -1) * q->alto / 2; return; }
    float zc = a->z * PASO_Z, t = o->a + (p->lado ? 0 : a->ang * (2 * M_PI / PASO_ANG)), r = p->lado ? p->db : (p->db + (p->dt - p->db) * clampf(zc / p->alto + .5f, 0, 1)) / 2, m = q->lado ? 0 : fmaxf(q->db, q->dt) / 2, z = o->z + (p->lado ? 0 : p->alto / 2) + zc;
    *j = v3(o->x + r * cosf(t), o->y + r * sinf(t), z); *c = v3(o->x + (r + m) * cosf(t), o->y + (r + m) * sinf(t), z);
}
static int proyV(const Cam *c, V3 p, float *x, float *y) { return proy(c, p.x, p.y, p.z, x, y); }
static V3 rayo(const Cam *c, float x, float y) { return norm(add(sub(mul(c->d, (x - ANCHO / 2) / c->f), mul(c->ar, (y - ALTO / 2) / c->f)), mul(c->at, -1))); }
/* Corte del rayo con un cilindro vertical. Devuelve la distancia o -1; si pasa de largo, falta es lo que sobra en metros y da el punto más cercano. */
static double cilindro(V3 O, V3 D, double x, double y, double z0, double z1, double r, double *falta)
{
    double ox = O.x - x, oy = O.y - y, a = D.x * D.x + D.y * D.y, b = ox * D.x + oy * D.y, c = ox * ox + oy * oy - r * r; *falta = 0; if (a < 1e-9) return -1;
    double q = b * b - a * c, t = q >= 0 ? (-b - sqrt(q)) / a : -b / a; if (q < 0) *falta = sqrt(fmax(0, c + r * r - b * b / a)) - r; if (t <= 0) return -1;
    double z = O.z + D.z * t; if (z < z0) { if (D.z > 1e-6 && q >= 0) { double k = (z0 - O.z) / D.z; if (k > t && k < (-b + sqrt(q)) / a) return k; } *falta = fmax(*falta, z0 - z); } if (z > z1) { if (D.z < -1e-6 && q >= 0) { double k = (z1 - O.z) / D.z; if (k > t && k < (-b + sqrt(q)) / a) return k; } *falta = fmax(*falta, z - z1); }
    return t;
}
static int senala(const Nave *v, float x, float y, float margen) /* pieza bajo el punto, o -1 */
{
    const Geo *g = nave_geo(v); Cam c = ojo(); V3 O = c.pos, D = rayo(&c, x, y); O.z -= hg.z0; int m = -1; double mt = 1e30, mf = 1e30;
    for (int i = 0; i < g->ni; i++) {
        const Inst *o = &g->in[i]; const Pieza *p = &piezas[v->h[o->g].p]; double f, r = p->lado ? fmaxf(p->db / 2, .12f) : (p->db + p->dt) / 4, k = p->lado ? p->db / 2 : 0, z = o->z - (p->lado ? p->alto / 2 : 0), t = cilindro(O, D, o->x + k * cos(o->a), o->y + k * sin(o->a), z, z + p->alto, r, &f); if (t < 0) continue;
        f *= c.f / t; if (p->lado && p->empuje <= 0) { t -= .25; f -= 5; } if (f < 0) f = 0; if (f > margen) continue; if (f < mf - .5 || (f < mf + .5 && t < mt)) { m = o->g; mt = t; mf = f; } }
    return m;
}
static int paso_ang(void) { return fino ? 1 : 3; }
static int redondo(float x, int p) { return (int)floorf(x / p + .5f) * p; }
/* El mejor sitio para pegar lo que se lleva, cerca del cursor. */
static void busca(void)
{
    const Nave *v = &cu.v; const Geo *g = nave_geo(v); Cam c = ojo(); Ancla m = {0}; float md = 1e9f, x, y; const Pieza *q = &piezas[mano.h[0].p];
    for (int i = 0; i < g->ni; i++) for (int k = J_ENCIMA; k <= J_LADO; k++) { int z = g->in[i].g; if ((k == J_LADO && v->h[z].p != P_SEPL) || !libre_en(v, g, z, k)) continue;
        Ancla a = {1, z, k, i, 0, 0}; V3 j, ce; sitio(v, g, &a, &j, &ce); float d = 1e9f; if (proyV(&c, j, &x, &y)) d = hypotf(x - cx, y - cy); if (proyV(&c, ce, &x, &y)) d = fminf(d, hypotf(x - cx, y - cy));
        const Pieza *p = &piezas[v->h[z].p]; float px = p->alto * c.f / hg.dist, tope = clampf(.45f * px + 16, 24, 52); if (cogida && an.padre == z && an.como == k) d *= .6f; if (d < tope && d < md) { md = d; m = a; } }
    if (md > 14) { /* un costado: el punto que toca el rayo o, si pasa cerca, el más próximo */
        V3 O = c.pos, D = rayo(&c, cx, cy); O.z -= hg.z0; double mt = 1e30, mf = 1e30; float ancho = q->lado ? q->db : fmaxf(q->db, q->dt);
        for (int i = 0; i < g->ni; i++) { int z = g->in[i].g; const Inst *o = &g->in[i]; const Pieza *p = &piezas[v->h[z].p]; if (p->lado || !libre_en(v, g, z, J_LADO)) continue;
            double f, t = cilindro(O, D, o->x, o->y, o->z, o->z + p->alto, (p->db + p->dt) / 4, &f); if (t < 0 || f > ancho + .5) continue;
            if (f < mf - .02 || (f < mf + .02 && t < mt)) { V3 H = mad(O, D, t); if (f > md * hg.dist / c.f && m.ok) continue; mt = t; mf = f; int e = fino ? 1 : 5; float zc = clampf(H.z - o->z - p->alto / 2, -p->alto / 2, p->alto / 2), flush = (p->alto - q->alto) / 2; int zi = redondo(zc / PASO_Z, e);
                if (!fino) { if (fabsf(zc) < .14f) zi = 0; else if (fabsf(zc - flush) < .14f) zi = lrintf(flush / PASO_Z); else if (fabsf(zc + flush) < .14f) zi = lrintf(-flush / PASO_Z); }
                Ancla a = {1, z, J_LADO, i, zi < -127 ? -127 : zi > 127 ? 127 : zi, ((redondo((atan2(H.y - o->y, H.x - o->x) - o->a) * PASO_ANG / (2 * M_PI), paso_ang()) % PASO_ANG) + PASO_ANG) % PASO_ANG}; m = a; md = 0; } } }
    cogida = m.ok; an = m;
}
/* La nave con la pieza ya puesta. */
static int pega(Plano *t, const Ancla *a)
{
    *t = *A; const Plano *m = &var[a->como]; if (t->n + m->n > MAXP) return 0;
    int b = t->n; for (int i = 0; i < m->n; i++) { Nodo *h = &t->h[t->n++]; *h = m->h[i]; if (i) h->padre += b; else { h->padre = a->padre; h->como = a->como; h->num = a->como == J_LADO && A->h[a->padre].p != P_SEPL ? simet : 1; h->z = a->como == J_LADO ? a->z : 0; h->ang = a->como == J_LADO && A->h[a->padre].p != P_SEPL ? a->ang : 0; } }
    if (!plano_sano(t)) return 0;
    if (t->modo & PL_MANO) encaja_etapas(t, b); else for (int i = b; i < t->n; i++) t->h[i].eta[0] = t->h[i].eta[1] = 0;
    t->modo |= PL_LIBRE; return 1;
}
/* Sitios posibles en orden, de arriba abajo, para ir saltando con la cruceta. */
static int sitios(Ancla *l, int max)
{
    const Nave *v = &cu.v; const Geo *g = nave_geo(v); int n = 0; float h[MAXP * 2]; const Pieza *q = &piezas[mano.h[0].p]; Cam c = ojo(); int frente = redondo(atan2(c.at.y, c.at.x) * PASO_ANG / (2 * M_PI), 3) + PASO_ANG;
    for (int i = 0; i < v->n; i++) for (int k = J_ENCIMA; k <= J_LADO; k++) { if (n >= max || !libre_en(v, g, i, k) || (k == J_LADO && !q->lado && v->h[i].p != P_SEPL && !(q->marcas & F_SEP))) continue;
        Ancla a = {1, i, k, g->ini[i], 0, k == J_LADO && v->h[i].p != P_SEPL ? cogida && an.como == J_LADO ? an.ang : (frente + (simet == 2 ? PASO_ANG / 4 : 0)) % PASO_ANG : 0}; V3 j, ce; sitio(v, g, &a, &j, &ce); float z = ce.z - .001f * i; int p = n++; while (p > 0 && h[p - 1] < z) { l[p] = l[p - 1]; h[p] = h[p - 1]; p--; } l[p] = a; h[p] = z; }
    return n;
}
static void al_ancla(void) { V3 j, c; float x, y; Cam k = ojo(); sitio(&cu.v, nave_geo(&cu.v), &an, &j, &c); if (proyV(&k, c, &x, &y)) { cx = clampf(x, VX0, VX1); cy = clampf(y, VY0, VY1); } fx = cx; fy = cy; }
static void salta(int d)
{
    static Ancla l[MAXP * 2]; int n = sitios(l, LEN(l)), k = -1; if (!n) { sonido(SO_NO); return; }
    for (int i = 0; i < n; i++) if (cogida && l[i].padre == an.padre && l[i].como == an.como) k = i;
    if (k < 0) k = d > 0 ? 0 : n - 1; else k = (k + d + n) % n;
    an = l[k]; cogida = fija = 1; al_ancla(); sonido(SO_MOVER);
}
static void gira(int d) { if (!cogida || an.como != J_LADO || A->h[an.padre].p == P_SEPL) { salta(d); return; } an.ang = (an.ang + d * paso_ang() + PASO_ANG) % PASO_ANG; fija = 1; al_ancla(); sonido(SO_MOVER); }
/* Primer sitio razonable al sacar una pieza del catálogo: así también se puede montar pulsando solo {X}. */
static void propone(void)
{
    static Ancla l[MAXP * 2]; int n = sitios(l, LEN(l)), m = -1; float mv = -1e9f; const Pieza *q = &piezas[mano.h[0].p]; const Geo *g = nave_geo(&cu.v);
    for (int i = 0; i < n; i++) {
        const Ancla *a = &l[i]; const Pieza *p = &piezas[cu.v.h[a->padre].p]; float v = 0; int central = g->cab[a->padre] == g->cab[0];
        if (a->padre == hg.sel) v += 6; if (central) v += 3; if (cu.v.h[a->padre].p == P_SEPL) v += 14;
        if (a->como == J_ENCIMA) v += q->marcas & F_PUNTA ? 9 : -4; else if (a->como == J_DEBAJO) v += q->marcas & F_PUNTA ? -20 : p->empuje > 0 && !(q->marcas & F_SEP) ? -3 : 4;
        else { v += p->cat == C_TANQUE ? 8 : p->empuje > 0 ? -8 : 0; if (q->marcas & (F_ALETA | F_PATA)) v -= g->in[g->ini[a->padre]].z * .5f; }
        if (a->como != J_LADO && fabsf((a->como == J_ENCIMA ? q->db - p->dt : p->db - q->dt)) > .1f) v -= 2;
        if (v > mv) { mv = v; m = i; } }
    if (m >= 0) { an = l[m]; if (an.como == J_LADO && q->marcas & (F_ALETA | F_PATA)) an.z = lrintf(-(piezas[A->h[an.padre].p].alto - q->alto) / 2 / PASO_Z); cogida = fija = 1; al_ancla(); }
}
static void saca_catalogo(int z)
{
    if (z < 0) { sonido(SO_NO); return; }
    if (!pieza_libre(z)) { sonido(SO_NO); aviso(ORO_, "Falta investigar: %s", tecs[piezas[z].tec].nombre); return; }
    antes = *A; antes_sel = hg.sel; memset(&mano, 0, sizeof mano); mano.n = 1; mano.h[0].p = z; mano.h[0].num = 1; del_catalogo = 1; prepara_mano(); calcula(A);
    static int ult = -1; if (z != ult) { ult = z; if (piezas[z].marcas & F_ALETA) simet = 4; else if (piezas[z].marcas & F_PATA) simet = 4; else if (piezas[z].lado == 1 || piezas[z].marcas & F_SOLAR || z == P_SEPL) simet = 2; else simet = 1; }
    hg.foco = 1; sonido(SO_MOVER); if (A->n) propone(); else { cx = MEDIO; cy = 262; }
}
static void coge(int i, int copia)
{
    if (i < 0 || i >= A->n) { sonido(SO_NO); return; }
    antes = *A; antes_sel = hg.sel; Plano r = *A; int n = A->h[i].num; Ancla de = {1, A->h[i].padre, A->h[i].como, 0, A->h[i].z, A->h[i].ang}; saca(&r, rama(A, i), i, &mano); simet = n; del_catalogo = copia;
    if (!copia) { *A = r; if (hg.sel >= A->n) hg.sel = 0; } prepara_mano(); calcula(A); hg.foco = 1; sonido(SO_MOVER);
    if (!copia && i && A->n) { an = de; an.inst = nave_geo(&cu.v)->ini[an.padre]; if (libre_en(&cu.v, nave_geo(&cu.v), an.padre, an.como)) { cogida = fija = 1; fx = cx; fy = cy; } }
}
static void suelta_todo(void) { lleva = cogida = fija = 0; dedo = 0; }
static void cancela(void) { *A = antes; hg.sel = antes_sel; suelta_todo(); sonido(SO_VOLVER); }
static void coloca(int sigue)
{
    int b = A->n; if (!b) { mano.modo = PL_LIBRE | (antes.modo & PL_MANO); snprintf(mano.nombre, sizeof mano.nombre, "%s", antes.nombre[0] ? antes.nombre : "Mi cohete"); *A = mano; u8 q[MAXP]; for (int i = 0; i < A->n; i++) if (piezas[A->h[i].p].cat == C_MANDO) { reraiz(A, i, q); break; } if (A->modo & PL_MANO) encaja_etapas(A, 0); b = 0; }
    else if (!cogida || !pega(&prueba, &an)) { sonido(SO_NO); aviso(ORO_, cogida ? "No caben tantas piezas" : "Acércala a la nave: a un extremo o a un costado"); return; }
    else *A = prueba;
    if (!A->nombre[0]) snprintf(A->nombre, sizeof A->nombre, "Mi cohete");
    hg.sel = b; sonido(SO_PIEZA); apunta(0);
    if (sigue && A->n < MAXP) { antes = *A; antes_sel = hg.sel; calcula(A); prepara_mano(); del_catalogo = 1; propone(); return; }
    int c = del_catalogo; suelta_todo(); sobre = b; hg.foco = !c;
}
static void borra(int i)
{
    if (i < 0 || i >= A->n) { sonido(SO_NO); return; }
    uint64_t m = rama(A, i); int n = __builtin_popcountll(m); saca(A, m, i, NULL); if (A->modo & PL_MANO) compacta(A); hg.sel = i && antes.n ? 0 : 0; sobre = -1; sonido(SO_VOLVER); apunta(0); if (n > 1) aviso(GRIS_, "Fuera con todo lo que llevaba. {L} lo recupera");
}

/* --- opciones --- */
static int ops[16], nops;
static void haz_ops(void)
{
    nops = 0; if (A->n) { const Nodo *h = &A->h[hg.sel]; const Pieza *p = &piezas[h->p];
        if (p->marcas & F_SEP) ops[nops++] = OP_SEP;
        if (h->como == J_LADO) { if (A->h[h->padre].p != P_SEPL) { ops[nops++] = OP_COPIAS; ops[nops++] = OP_GIRO; } ops[nops++] = OP_ALTURA; }
        ops[nops++] = OP_FASES; ops[nops++] = OP_DUPLICAR; ops[nops++] = OP_QUITAR; if (hg.sel) ops[nops++] = OP_RAIZ; }
    ops[nops++] = OP_CENTROS; ops[nops++] = OP_MODO; ops[nops++] = OP_PLANOS; ops[nops++] = OP_NOMBRE; ops[nops++] = OP_NUEVA; ops[nops++] = OP_REF; ops[nops++] = OP_SALIR; if (op >= nops) op = nops - 1;
}
static void ajusta(int o, int d)
{
    Plano q = *A; Nodo *h = &q.h[hg.sel]; const Pieza *p = &piezas[h->p], *b = &piezas[q.h[h->padre].p]; int clave = 1000 + hg.sel * 32 + o;
    if (o == OP_SEP) { int a = sep_porcentaje(h->sep) + d * 5; h->sep = sep_ajuste(a < 0 ? 0 : a > 100 ? 100 : a); }
    else if (o == OP_COPIAS) { int a = h->num + d; if (a < 1 || a > 8) { sonido(SO_NO); return; } h->num = a; }
    else if (o == OP_GIRO) h->ang = (h->ang + d + PASO_ANG) % PASO_ANG;
    else if (o == OP_ALTURA) { float lim = (b->alto + p->alto) / 2 - .1f; int z = h->z + d; if (fabsf(z * PASO_Z) > lim || z < -127 || z > 127) { sonido(SO_NO); return; } h->z = z; }
    if (!plano_sano(&q)) { sonido(SO_NO); aviso(ORO_, "No caben tantas piezas"); return; }
    if (!memcmp(&q, A, sizeof q)) { sonido(SO_NO); return; }
    *A = q; sonido(SO_MOVER); apunta(clave);
}
static void opciones(void)
{
    haz_ops(); if (op_lista(&op, nops)) en.nue |= B_CRUZ;
    int o = ops[op], d = en.rep & B_DER ? 1 : en.rep & B_IZQ ? -1 : 0, aj = o == OP_SEP || o == OP_COPIAS || o == OP_GIRO || o == OP_ALTURA;
    if (en.nue & B_START) { lanza(); return; }
    if (d && aj) ajusta(o, d); else if (d && o == OP_REF) op_comun(o, d); else if (d && o == OP_CENTROS) { centros = !centros; sonido(SO_MOVER); }
    else if (en.nue & B_CRUZ) switch (o) {
        case OP_SEP: case OP_COPIAS: case OP_GIRO: case OP_ALTURA: ajusta(o, 1); break; case OP_CENTROS: centros = !centros; sonido(SO_MOVER); break;
        case OP_FASES: hg.modo = FASES; eop = eini = 0; sonido(SO_ACEPTAR); break; case OP_DUPLICAR: hg.modo = CONSTRUIR; coge(hg.sel, 1); if (cu.v.n) propone(); break; case OP_QUITAR: borra(hg.sel); break;
        case OP_RAIZ: { u8 q[MAXP]; Plano n = *A; if (reraiz(&n, hg.sel, q)) { *A = n; hg.sel = 0; sonido(SO_ACEPTAR); apunta(0); aviso(TURQ_, "Ahora todo cuelga de %s", piezas[A->h[0].p].nombre); } else { sonido(SO_NO); aviso(ORO_, "Solo puede serlo una pieza de la columna principal"); } break; }
        default: op_comun(o, 1); }
    else if (en.nue & (B_CIRC | B_TRI)) { hg.modo = CONSTRUIR; sonido(SO_VOLVER); }
    if (hg.modo == OPCIONES) { haz_ops(); for (int i = 0; i < nops; i++) if (ops[i] == o) op = i; }
}
static const char *valor(int o)
{
    static char s[48]; const Nodo *h = &A->h[hg.sel]; if (o == OP_CENTROS) return centros ? "sí" : "no";
    if (o == OP_SEP) snprintf(s, sizeof s, "{<} %d %% {>}", sep_porcentaje(h->sep)); else if (o == OP_COPIAS) snprintf(s, sizeof s, "{<} %d {>}", h->num); else if (o == OP_GIRO) snprintf(s, sizeof s, "{<} %d° {>}", h->ang * 360 / PASO_ANG); else if (o == OP_ALTURA) snprintf(s, sizeof s, "{<} %+.2f m {>}", h->z * PASO_Z); else return NULL;
    return s;
}

/* --- orden de las etapas --- */
typedef struct { u8 g, k, e; } Accion; static Accion ac[2 * MAXP]; static int nac;
static void haz_acciones(void) { nac = 0; for (int e = 255; e >= 0; e--) for (int i = 0; i < cu.v.n; i++) for (int k = 0; k < 2; k++) if (cu.v.h[i].eta[k] == e && etapa_pide(cu.v.h[i].p, k)) { Accion a = {i, k, e}; ac[nac++] = a; } if (eop >= nac) eop = nac ? nac - 1 : 0; }
/* Un paso antes (+1) o después (-1): si comparte etapa se queda sola en una nueva; si está sola se une a la de al lado. */
static void mueve_accion(int d)
{
    if (!nac) return;
    Accion a = ac[eop]; int junto = 0, max = 0, e = a.e; for (int i = 0; i < nac; i++) { junto += ac[i].e == e; if (ac[i].e > max) max = ac[i].e; }
    Plano *p = A; for (int i = 0; i < p->n; i++) for (int k = 0; k < 2; k++) p->h[i].eta[k] = cu.v.h[i].eta[k];
    if (junto > 1) { for (int i = 0; i < nac; i++) if (ac[i].e > e || (d < 0 && ac[i].e == e)) p->h[ac[i].g].eta[ac[i].k]++; p->h[a.g].eta[a.k] = d > 0 ? e + 1 : e; }
    else if (e + d < 0 || e + d > max) { sonido(SO_NO); return; } else p->h[a.g].eta[a.k] = e + d;
    compacta(p); p->modo |= PL_MANO | PL_LIBRE; sonido(SO_MOVER); apunta(900 + a.g * 2 + a.k); calcula(A); haz_acciones(); for (int i = 0; i < nac; i++) if (ac[i].g == a.g && ac[i].k == a.k) eop = i;
}
enum { FILAS_E = 14 };
static int filas(int *f) /* renglón de cada acción: una línea por acción y otra por cabecera */ { int n = 0; for (int i = 0; i < nac; i++) { if (!i || ac[i].e != ac[i - 1].e) n++; f[i] = n++; } return n; }
static void fases(void)
{
    calcula(A); haz_acciones(); int f[2 * MAXP], n = filas(f); if (en.nue & B_START) { lanza(); return; }
    if (en.rep & (B_ARR | B_ABA) && nac) eop = menu_mover(eop, nac);
    for (int i = 0; i < nac; i++) if (f[i] >= eini && f[i] < eini + FILAS_E && tocado(IZQ_X, ARRIBA + 42 + (f[i] - eini) * 25, IZQ_W, 25)) { eop = i; sonido(SO_MOVER); }
    if (en.rep & B_IZQ) mueve_accion(1); else if (en.rep & B_DER) mueve_accion(-1);
    else if (en.nue & B_CUAD) { if (A->modo & PL_MANO) { A->modo &= ~PL_MANO; for (int i = 0; i < A->n; i++) A->h[i].eta[0] = A->h[i].eta[1] = 0; sonido(SO_ACEPTAR); apunta(0); aviso(TURQ_, "Etapas en automático"); } else sonido(SO_NO); }
    else if (en.nue & (B_CIRC | B_TRI | B_CRUZ)) { hg.modo = OPCIONES; sonido(SO_VOLVER); }
    if (nac) { n = filas(f); int a = f[eop]; if (a - 1 < eini) eini = a - 1; if (a >= eini + FILAS_E) eini = a - FILAS_E + 1; if (eini > n - FILAS_E) eini = n > FILAS_E ? n - FILAS_E : 0; hg.sel = ac[eop].g; }
}
static void fases_dib(void)
{
    panel(IZQ_X, ARRIBA, IZQ_W, ABAJO - ARRIBA); texto(T_TIT, IZQ_X + 14, ARRIBA + 2, CREMA_, IZQ, "Etapas"); texto(T_PEQ, IZQ_X + IZQ_W - 12, ARRIBA + 12, A->modo & PL_MANO ? ORO_ : TURQ_, DER, A->modo & PL_MANO ? "a mano" : "automáticas"); haz_acciones(); int f[2 * MAXP], y0 = ARRIBA + 42; filas(f);
    if (!nac) parrafo(T_PEQ, IZQ_X + 14, y0 + 4, IZQ_W - 28, GRIS_, "Aún no hay motores, desacopladores ni paracaídas que ordenar.");
    const Geo *g = nave_geo(&cu.v); for (int i = 0; i < nac; i++) { int r = f[i] - eini; if (r >= 0 && r < FILAS_E) rect(IZQ_X + 4, y0 + r * 25, IZQ_W - 8, 24, i == eop ? CORAL_ : PANEL2); }
    for (int i = 0; i < nac; i++) { int r = f[i] - eini; float y = y0 + r * 25;
        if ((!i || ac[i].e != ac[i - 1].e) && r - 1 >= 0 && r - 1 < FILAS_E) { int k = -1; for (int j = 0; j < cu.ne; j++) if (cu.e[j].eta == ac[i].e) k = j; texto(T_PEQ, IZQ_X + 10, y - 22, TURQ_, IZQ, "Etapa %d", ac[0].e - ac[i].e + 1); if (k >= 0) { char s[24]; dinero(s, sizeof s, cu.e[k].dv); texto(T_PEQ, IZQ_X + IZQ_W - 12, y - 22, GRIS_, DER, "%s m/s", s); } }
        if (r < 0 || r >= FILAS_E) continue;
        const Pieza *p = &piezas[cu.v.h[ac[i].g].p]; u32 c = i == eop ? 0xff1a1008u : CREMA_; int n = g->cop[ac[i].g]; const char *q = ac[i].k || p->marcas & F_SEP ? "Soltar" : p->empuje > 0 ? "Encender" : "Abrir"; char s[96]; if (n > 1) snprintf(s, sizeof s, "%s %d %s", q, n, p->nombre); else snprintf(s, sizeof s, "%s %s", q, p->nombre); if (ancho_texto(T_PEQ, s) > IZQ_W - 28) snprintf(s, sizeof s, "%.*s %s", (int)(q[0] == 'E' ? 4 : 3), q, p->nombre); texto(T_PEQ, IZQ_X + 14, y + 1, c, IZQ, "%s", s); }
    parrafo(T_PEQ, IZQ_X + 14, ABAJO - 58, IZQ_W - 28, GRIS_, "{<} la adelanta y {>} la retrasa. Entre dos etapas se queda sola.");
}

/* --- cuadro --- */
void taller_entrar(void) { suelta_todo(); sobre = -1; cx = MEDIO; cy = 262; hg.libre = 1; if (A->n && piezas[A->h[0].p].cat != C_MANDO) for (int i = 0; i < A->n; i++) if (piezas[A->h[i].p].cat == C_MANDO && reraiz(A, i, NULL)) break; if (A->n) A->modo |= PL_LIBRE; hg.sel = 0; }
static int dentro(float x, float y) { return x >= VX0 - 6 && x <= VX1 + 6 && y >= VY0 - 6 && y <= VY1 + 6; }
static void tactil(void)
{
    if (en.toque_nuevo && dentro(en.tx, en.ty)) { tx0 = en.tx; ty0 = en.ty; gx = hg.giro; ax = hg.alza; cx = en.tx; cy = en.ty; hg.foco = 1; fija = 0; entro = 1; if (lleva) dedo = 2; else { int k = senala(&cu.v, cx, cy, 14); dedo = k >= 0 ? 1 : 3; if (k >= 0) { hg.sel = sobre = k; sonido(SO_MOVER); } } }
    if (en.toque > 1) { if (dedo != 2) dedo = 0; return; }
    if (en.toque && dedo) {
        float d = hypotf(en.tx - tx0, en.ty - ty0);
        if (dedo == 1 && d > 14) { coge(hg.sel, 0); dedo = 2; fija = 0; }
        if (dedo == 2 && dentro(en.tx, en.ty)) { entro = 1; cx = clampf(en.tx, VX0, VX1); cy = clampf(en.ty, VY0, VY1); }
        if (dedo == 3) { hg.giro = gx - (en.tx - tx0) * .008f; hg.alza = clampf(ax + (en.ty - ty0) * .006f, -.45f, 1.2f); }
    } else if (!en.toque && dedo) { if (dedo == 2 && lleva && entro && (cogida || !A->n)) coloca(0); dedo = 0; }
}
static void construir(float dt)
{
    /* cursor */
    float l = hypotf(en.lx, en.ly), v = (40 + 420 * l * l) * dt; if (l > .05f) { cx = clampf(cx + en.lx * v, VX0, VX1); cy = clampf(cy + en.ly * v, VY0, VY1); hg.foco = 1; if (hypotf(cx - fx, cy - fy) > 16) fija = 0; }
    if (!lleva) {
        if (en.rep & (B_ARR | B_ABA | B_IZQ | B_DER)) hg.foco = 0;
        if (en.toque_nuevo && en.tx < IZQ_X + IZQ_W) { int a = elegida(), b = catalogo_cuadro(), c = elegida(); hg.foco = 0; if (b || (a != c && en.ty > ARRIBA + 76)) { saca_catalogo(c); dedo = 2; entro = 0; return; } } else catalogo_cuadro();
    }
    calcula(A); if (en.toque_nuevo && en.tx >= DER_X && en.ty >= ABAJO - 48 && en.ty < ABAJO) en.nue |= B_START; else if (tocado(DER_X, ARRIBA, DER_W, 28)) op_comun(OP_REF, 1);
    tactil(); if (lleva && tocado(284, 446, 400, 60)) { int k = (en.tx - (MEDIO - 132)) / 44; if (k >= 0 && k < 6 && en.ty > 474) { simet = simetrias[k]; sonido(SO_MOVER); } }
    if (en.nue & B_START) { if (lleva) { sonido(SO_NO); aviso(ORO_, "Coloca antes la pieza que llevas"); } else lanza(); return; }
    if (lleva) {
        calcula(A); if (!fija && dedo != 1) busca();
        if (en.rep & B_ARR) salta(-1); else if (en.rep & B_ABA) salta(1); else if (en.rep & (B_IZQ | B_DER)) gira(en.rep & B_DER ? 1 : -1);
        if (en.nue & (B_L | B_R)) { int k = 0; for (int i = 0; i < 6; i++) if (simetrias[i] <= simet) k = i; k += en.nue & B_R ? 1 : -1; if (k < 0 || k > 5) sonido(SO_NO); else { simet = simetrias[k]; sonido(SO_MOVER); } }
        if (en.nue & B_SELECT) { fino = !fino; sonido(SO_MOVER); aviso(CREMA_, fino ? "Ajuste fino: 5 cm y 5°" : "Ajuste normal: 25 cm y 15°"); }
        if (en.nue & B_CRUZ) coloca(0); else if (en.nue & B_TRI) coloca(1); else if (en.nue & B_CIRC) cancela(); else if (en.nue & B_CUAD) { int c = del_catalogo; suelta_todo(); if (A->modo & PL_MANO) compacta(A); sonido(SO_VOLVER); if (!c) apunta(0); }
        return;
    }
    if (hg.foco) { int k = senala(&cu.v, cx, cy, 12); if (k != sobre && k >= 0) hg.sel = k; sobre = k; } else sobre = -1;
    if (en.nue & B_CRUZ) { if (hg.foco && sobre >= 0) coge(sobre, 0); else if (!hg.foco) saca_catalogo(elegida()); else sonido(SO_NO); }
    else if (en.nue & B_CUAD) borra(hg.foco ? sobre : hg.sel);
    else if (en.nue & B_TRI) { hg.modo = OPCIONES; op = 0; sonido(SO_ACEPTAR); }
    else if (en.nue & B_CIRC) op_comun(OP_SALIR, 1);
}
void taller_cuadro(float dt) { calcula(A); if (hg.modo == OPCIONES) opciones(); else if (hg.modo == FASES) fases(); else construir(dt); }

/* --- dibujo --- */
static void marca(const Cam *c, V3 p, u32 col, int que) { float x, y; if (!proyV(c, p, &x, &y) || !dentro(x, y)) return; disco(x, y, 9, 0xc0100a06u); if (que == 0) { disco(x, y, 6.5f, col); disco(x, y, 2.5f, 0xff1a1008u); } else if (que == 1) tri2(x - 6, y - 4, x + 6, y - 4, x, y + 6, col); else { arco(x, y, 3.5f, 6.5f, 0, 2 * M_PI, col); } }
static void cartel(float x, float y, const char *a, const char *b, u32 col)
{
    float w = fmaxf(ancho_texto(T_NOR, a), b ? ancho_texto(T_PEQ, b) : 0) + 20, h = b ? 50 : 30, X = x + 24, Y = clampf(y - h - 12, VY0, VY1 - h); if (X + w > 686) X = x - 24 - w; if (X < 282) X = 282;
    rect(X, Y, w, h, PANEL); rect(X, Y, 3, h, col); texto(T_NOR, X + 11, Y + 1, CREMA_, IZQ, "%s", a); if (b) texto(T_PEQ, X + 11, Y + 27, GRIS_, IZQ, "%s", b);
}
static float z_sube = 0; static double raiz_z; static int raiz_p = -1; /* la nave se mide desde la base de su columna: al poner algo debajo cambia el origen, pero en pantalla no debe dar un salto */
void taller_dib(void)
{
    static double t0; float dt = clampf(reloj - t0, 0, .1f); t0 = reloj; int ed = hg.modo == CONSTRUIR; if (!ed) suelta_todo();
    if (hg.sel >= A->n) hg.sel = 0; if (hg.modo == OPCIONES) haz_ops();
    /* lo que se ve es la nave tal y como quedaría */
    int b = A->n, vale = 0; if (lleva && cogida && b) { vale = pega(&prueba, &an); calcula(vale ? &prueba : A); } else calcula(A);
    static Nave base; nave_de_plano(&base, A); const Geo *g = nave_geo(&base); float alza = lleva ? 1.2f + (nave_alto(&nmano[J_LADO])) : 0, quiere = hangar_suelo(&base) + (b ? alza : 0); /* con algo en la mano la nave cuelga, para poder pegar debajo */
    if (b && raiz_p == A->h[0].p) { float d = raiz_z - g->in[0].z; z_sube += d; } raiz_p = b ? A->h[0].p : -1; if (b) raiz_z = g->in[0].z;
    if (z_sube == 0) z_sube = quiere; z_sube += (quiere - z_sube) * (1 - expf(-dt * 9)); hg.z0 = z_sube;
    encuadra(dt, b ? g->lo - alza * .8f : 0, b ? g->hi + alza * .35f : 3, b ? nave_ancho(&base) + (lleva ? 2 * nave_ancho(&nmano[J_LADO]) : 0) : 1.3f);
    if (lleva && fija && cogida && dedo != 2) { calcula(A); V3 j, k; float x, y; Cam c = ojo(); sitio(&cu.v, nave_geo(&cu.v), &an, &j, &k); if (proyV(&c, k, &x, &y)) { cx = fx = clampf(x, VX0, VX1); cy = fy = clampf(y, VY0, VY1); } calcula(vale ? &prueba : A); }
    Cam c = ojo(); Montaje mo; memset(&mo, 0, sizeof mo); double dz = vale ? nave_geo(&base)->in[0].z - nave_geo(&cu.v)->in[0].z : 0; mo.z0 = hg.z0 + dz; uint64_t luz = 0; float x, y;
    if (vale) luz = ~0ull << b; else if (ed && !lleva && sobre >= 0) luz = 1ull << sobre; else if (!ed && b) luz = 1ull << hg.sel;
    if (lleva && !vale) { V3 D = rayo(&c, cx, cy), O = c.pos; O.z -= hg.z0; double t = dot(O, c.at) / fmax(-dot(D, c.at), .05); V3 q = v3(0, 0, 0); q = mad(O, D, dot(sub(O, v3(0, 0, hg.altu - hg.z0)), c.at) / fmax(-dot(D, c.at), .05)); (void)t; const Pieza *p = &piezas[mano.h[0].p]; q.z -= p->lado ? 0 : p->alto / 2; mo.n = 1; mo.s[0].v = &nmano[J_LADO]; mo.s[0].pos = q; mo.s[0].giro = 0; mo.s[0].brilla = 0; }
    escena_hangar(vale ? &cu.v : &base, hg.giro, hg.alza, hg.dist, hg.altu, luz, &mo);
    if (lleva && b) { /* huecos libres */ static Ancla l[MAXP * 2]; Cuentas *q = &cu; (void)q; if (vale) calcula(A); const Nave *v = &cu.v; const Geo *h = nave_geo(v); (void)l;
        for (int i = 0; i < h->ni; i++) for (int k = J_ENCIMA; k <= J_LADO; k++) { int z = h->in[i].g; if ((k == J_LADO && v->h[z].p != P_SEPL) || !libre_en(v, h, z, k)) continue; Ancla a = {1, z, k, i, 0, 0}; V3 j, ce; sitio(v, h, &a, &j, &ce); if (proyV(&c, j, &x, &y) && dentro(x, y)) { int e = cogida && an.padre == z && an.como == k; disco(x, y, e ? 7 : 5.5f, 0xb0100a06u); disco(x, y, e ? 5 : 3.5f, e ? CORAL_ : TURQ_); } }
        if (vale) calcula(&prueba); }
    if (centros && cu.v.n && hg.zoom < 2) { V3 s = v3(0, 0, dz); marca(&c, add(cu.cop, s), 0xfff0b060u, 2); if (cu.ne) marca(&c, add(cu.cot, s), CORAL_, 1); marca(&c, add(cu.com, s), ORO_, 0); }
    if (!b && !lleva) { texto(T_TIT, MEDIO, 176, CREMA_, CEN, "Construye tu nave"); texto(T_NOR, MEDIO, 214, CREMA_, CEN, "Elige una cápsula con {+} y cógela con {X}"); texto(T_PEQ, MEDIO, 246, GRIS_, CEN, "Luego lleva cada pieza con {A} adonde quieras"); }
    if (b && A->nombre[0]) { float w = ancho_texto(T_NOR, A->nombre) + 32; rect(MEDIO - w / 2, 50, w, 28, PANEL); texto(T_NOR, MEDIO, 51, CREMA_, CEN, "%s", A->nombre); }
    if (centros && b && hg.modo != CONSTRUIR) { const char *n[3] = {"Masas", "Empuje", "Aire"}; u32 k[3] = {ORO_, CORAL_, 0xfff0b060u}; for (int i = 0; i < 3; i++) { disco(330 + i * 110, 482, 5, k[i]); texto(T_PEQ, 342 + i * 110, 470, GRIS_, IZQ, "%s", n[i]); } }
    if (!ed) { if (b) { const Nodo *h = &A->h[hg.sel]; const Geo *q = nave_geo(&cu.v); const Inst *o = &q->in[q->ini[hg.sel]]; char s[64]; int sep = piezas[h->p].marcas & F_SEP; if (sep) snprintf(s, sizeof s, "Fuerza al %d %%, se aleja a %.2f m/s", sep_porcentaje(h->sep), sep_prevista(&cu.v, hg.sel)); if (proy(&c, o->x, o->y, o->z + (piezas[h->p].lado ? 0 : piezas[h->p].alto / 2), &x, &y)) cartel(clampf(x, VX0, VX1), clampf(y, VY0, VY1), piezas[h->p].nombre, sep ? s : NULL, CORAL_); }
        if (hg.modo == FASES) fases_dib(); else op_dib(ops, nops, op, NULL, valor);
        return; }
    /* cursor y rótulos */
    if (hg.foco || lleva) { u32 k = lleva ? cogida ? vale ? TURQ_ : ROJO_ : CREMA_ : sobre >= 0 ? CORAL_ : CREMA_; arco(cx, cy, 9, 12, 0, 2 * M_PI, 0x90100a06u); arco(cx, cy, 9.5f, 11.5f, 0, 2 * M_PI, k); disco(cx, cy, 2, k); }
    char s[128], q[128]; const Nodo *h = NULL; if (!lleva && sobre >= 0) { h = &A->h[sobre]; const Pieza *p = &piezas[h->p]; if (p->marcas & F_SEP) snprintf(q, sizeof q, "Fuerza %d %%, se aleja a %.2f m/s", sep_porcentaje(h->sep), sep_prevista(&cu.v, sobre)); else if (h->num > 1) snprintf(q, sizeof q, "%d iguales", h->num); cartel(cx, cy, p->nombre, p->marcas & F_SEP || h->num > 1 ? q : NULL, CORAL_); }
    panel(284, 446, 400, 60); u32 col = CREMA_;
    if (lleva) {
        const char *nm = piezas[mano.h[0].p].nombre; int costado = cogida && an.como == J_LADO && b && A->h[an.padre].p != P_SEPL;
        if (!b) snprintf(s, sizeof s, "{X} Empezar con %s", nm); else if (!cogida) { snprintf(s, sizeof s, "%s: llévala a un hueco o a un costado", nm); col = GRIS_; } else if (!vale) { snprintf(s, sizeof s, "No caben tantas piezas"); col = ORO_; }
        else if (costado) snprintf(s, sizeof s, simet > 1 ? "{X} Poner %d en %s, %d° %+.2f m" : "{X} Poner %.0d en %s, %d° %+.2f m", simet, piezas[A->h[an.padre].p].nombre, an.ang * 360 / PASO_ANG, an.z * PASO_Z); else snprintf(s, sizeof s, "{X} Poner %s de %s", an.como == J_ENCIMA ? "encima" : an.como == J_DEBAJO ? "debajo" : "al lado", piezas[A->h[an.padre].p].nombre);
        texto(ancho_texto(T_NOR, s) > 384 ? T_PEQ : T_NOR, MEDIO, 448, col, CEN, "%s", s);
        for (int i = 0; i < 6; i++) rect(MEDIO - 132 + i * 44 + 1, 477, 42, 24, simetrias[i] == simet ? TURQ_ : PANEL2);
        texto(T_PEQ, MEDIO - 140, 478, GRIS_, DER, "{L}"); texto(T_PEQ, MEDIO + 140, 478, GRIS_, IZQ, "{R}"); for (int i = 0; i < 6; i++) texto(T_PEQ, MEDIO - 132 + (i + .5f) * 44, 478, simetrias[i] == simet ? 0xff1a1008u : GRIS_, CEN, "%d", simetrias[i]);
    } else {
        int z = elegida(); if (hg.foco && sobre >= 0) snprintf(s, sizeof s, "{X} Coger %s", piezas[h->p].nombre); else if (hg.foco) snprintf(s, sizeof s, "Señala una pieza de la nave"); else if (z >= 0) snprintf(s, sizeof s, "{X} Coger %s", piezas[z].nombre); else snprintf(s, sizeof s, "Elige otra categoría");
        texto(ancho_texto(T_NOR, s) > 384 ? T_PEQ : T_NOR, MEDIO, 449, CREMA_, CEN, "%s", s); texto(T_PEQ, MEDIO, 478, GRIS_, CEN, hg.foco ? "Con todo lo que cuelga de ella. {+} vuelve al catálogo" : "{A} mueve el cursor por la nave");
    }
    catalogo_dib();
}
const char *taller_pie(void)
{
    return hg.modo == OPCIONES ? "{^}{v} Elegir   {<}{>} Ajustar   {X} Hacer   {L} Deshacer   {R} Rehacer   {B} Girar   {E} Zoom   {S} Lanzar   {O} Volver"
        : hg.modo == FASES ? "{^}{v} Elegir   {<} Antes   {>} Después   {C} Automático   {L}{R} Deshacer   {S} Lanzar   {O} Volver"
        : lleva ? "{A} Mover   {^}{v} Otro hueco   {<}{>} Girar   {X} Poner   {T} Poner y repetir   {L}{R} Simetría   {E} Ajuste   {C} Tirar   {O} Cancelar"
        : !A->n ? "{+} Catálogo   {X} Coger   {T} Opciones y planos   {L} Deshacer   {O} Volver al centro"
        : "{+} Catálogo   {A} Cursor   {X} Coger   {C} Borrar   {T} Opciones   {L}{R} Deshacer   {B} Girar   {E} Zoom   {S} Lanzar";
}
/* Para las pruebas, que manejan el taller desde fuera como un jugador. */
int taller_lleva(void); int taller_cursor(float *x, float *y); int taller_punto(int g, int j, float *x, float *y); int taller_cat(int *c); void taller_elige(int i); int taller_op(void);
int taller_lleva(void) { return lleva; }
int taller_cursor(float *x, float *y) { *x = cx; *y = cy; return cogida; }
int taller_punto(int g, int j, float *x, float *y) { calcula(A); const Geo *q = nave_geo(&cu.v); if (g < 0 || g >= cu.v.n) return 0; const Inst *o = &q->in[q->ini[g] + j]; const Pieza *p = &piezas[cu.v.h[g].p]; Cam c = ojo(); return proy(&c, o->x + (p->lado ? cosf(o->a) * p->db / 2 : 0), o->y + (p->lado ? sinf(o->a) * p->db / 2 : 0), o->z + (p->lado ? 0 : p->alto / 2), x, y); }
int taller_cat(int *c) { memcpy(c, hg.cursor, sizeof hg.cursor); return hg.cat; }
void taller_elige(int i) { hg.sel = i; hg.foco = 0; sobre = -1; }
int taller_op(void) { haz_ops(); return ops[op]; }
