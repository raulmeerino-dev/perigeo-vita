#include "terreno.h"
#include "juego.h"

/* --- luz del sol según su altura --- */
enum { NSOL = 512 };
static Sol1 tsol[2][NSOL + 1];
const Sol1 *sol_en(int c, float el) { return &tsol[cuerpos[c].atm > 0][(int)(clampf(el * .5f + .5f, 0, 1) * NSOL)]; }
static void sol_tabla(void)
{
    static const float ama[3] = {.17f, .19f, .22f}, amn[3] = {.12f, .145f, .21f}, oc[3] = {1.0f, .50f, .24f};
    for (int m = 0; m < 2; m++) for (int i = 0; i <= NSOL; i++) {
        Sol1 *s = &tsol[m][i]; float el = 2.f * i / NSOL - 1, ex = powf(.36f + .64f * fmaxf(el, 0), -.62f);
        s->dia = m ? suave(-.20f, .14f, el) : suave(-.03f, .03f, el); s->cal = m ? expf(-(el + .02f) * (el + .02f) / .016f) : 0;
        float vis = m ? suave(-.06f, .06f, el) : suave(-.02f, .02f, el), w = m ? 1 - suave(0, .34f, el) : 0;
        for (int j = 0; j < 3; j++) { s->s[j] = .84f * ex * vis * (1 + (oc[j] - 1) * w); s->a[j] = m ? amn[j] + ama[j] * s->dia * (.65f + .35f * ex) : .080f + .010f * s->dia; }
    }
}

/* --- atmósfera ---
   La profundidad óptica se mide en columnas verticales: 1 es mirar al cenit desde el nivel 0. */
static const float amp[3] = {.73f, .83f, .94f}, ocaso[3] = {.98f, .50f, .24f};
static float fuerza(int c) { return cuerpos[c].atm > 0 ? clampf(cuerpos[c].rho0 * 3, .22f, 1) : 0; }
static void betas(int c, float *b) { for (int i = 0; i < 3; i++) b[i] = -logf(1 - .80f * cuerpos[c].cielo[i]); }
float aire_rel(int c, double alt) { return cuerpos[c].atm > 0 ? expf(-fmaxf(alt, 0) / cuerpos[c].escala) : 0; }
/* Rayo desde el radio D que forma un ángulo th con la vertical hacia abajo, hasta la distancia s. */
static float rayo(int c, double D, double th, double s, float *med)
{
    const Cuerpo *b = &cuerpos[c]; double R = b->radio, T = R + b->atm, ct = cos(th), a = 0, q = D * D * (ct * ct - 1) + T * T; *med = 0;
    if (q <= 0) return 0;
    q = sqrt(q); if (D > T) { if (ct <= 0) return 0; a = D * ct - q; }
    if (D * ct + q < s) s = D * ct + q;
    if (s <= a) return 0;
    enum { N = 14 }; double h = (s - a) / N; float S = 0, M = 0;
    for (int i = 0; i < N; i++) { double u = a + (i + .5) * h, r = sqrt(D * D + u * u - 2 * D * u * ct); float e = expf(-fmaxf(r - R, 0) / b->escala); S += e; M += e * u; }
    *med = S > 0 ? M / S : 0; return S * h / b->escala;
}
/* El suelo cercano se ve más limpio que el cielo del fondo. */
static void color_bruma(const float *b, float t, float *E) { for (int j = 0; j < 3; j++) E[j] = 1 - expf(-b[j] * t); float m = (E[0] + E[1] + E[2]) / 3; for (int j = 0; j < 3; j++) E[j] += (m - E[j]) * .35f; E[3] = expf(-b[1] * t); }
static float bruma(float t) { return t * (.11f + .89f * t * t / (t * t + 100)); }
static inline void tono(const float *E, const Sol1 *s, float fase, float *o)
{
    float f = .5f + .5f * fase, w = s->cal * (.14f + .86f * f * f * f) * (.25f + .75f * E[0]), l = (.30f + .62f * s->dia) * w; w = 1 - w * .92f;
    for (int i = 0; i < 3; i++) o[i] = E[i] * (amp[i] * s->dia * w + ocaso[i] * l * E[0]);
    o[2] += E[2] * .055f; o[1] += E[1] * .030f; o[0] += E[0] * .016f;
}
void aire_dib(const Cam *k, int c, V3 P, V3 sol, float disco, int fino)
{
    enum { MR = 30, MA = 72 }; float fu = fuerza(c); if (disco <= 0 && fu <= 0) return;
    const Cuerpo *b = &cuerpos[c]; double R = b->radio, D = len(P); V3 a = mul(P, 1 / D), u = norm(cross(a, fabs(a.z) < .9 ? v3(0, 0, 1) : v3(1, 0, 0))), q = cross(a, u); D = fmax(D, R + 2);
    double alt = D - R, th[MR], thh = asin(R / D); float el0[MR], el1[MR], E[MR][4], be[3], md; int nr = 0, NA = fino ? MA : MA / 2; betas(c, be);
    if (disco > 0) {
        int n = fino ? 15 : 8; double ph = acos(R / D);
        for (int j = 0; j <= n; j++) { double p = ph * (1 - pow(1 - (double)j / n, 1.8)), x = D - R * cos(p), y = R * sin(p), s = sqrt(x * x + y * y); th[nr] = atan2(y, x); el0[nr] = cos(p); el1[nr] = sin(p); float t = fu > 0 ? bruma(rayo(c, D, th[nr], s, &md)) * fu : 0; color_bruma(be, t, E[nr++]); }
        th[nr - 1] *= 1 + .8f / (NA * (float)NA) * 8; /* cubre también las esquinas de la esfera */
    } else {
        int dentro = alt < b->atm, nl = !dentro ? (fino ? 13 : 6) : alt > 300 ? 10 : 1, ns = dentro ? 9 : 0; double tope = dentro ? alt : b->atm * .9;
        th[nr++] = thh - fmin(.16, thh * .05);
        for (int j = 0; j < nl + !dentro; j++) th[nr++] = asin(fmin(1, (R + tope * pow((double)j / nl, 1.4)) / D));
        for (int j = 0; j < ns; j++) th[nr++] = M_PI / 2 * (1 + pow((double)j / (ns - 1), 1.7));
        for (int j = 0; j < nr; j++) {
            float t = rayo(c, D, th[j ? j : 1], 1e12, &md) * fu; if (!dentro && j == nr - 1) t = 0;
            double x = D - md * cos(th[j]), y = md * sin(th[j]), r = sqrt(x * x + y * y); el0[j] = x / r; el1[j] = y / r; for (int i = 0; i < 3; i++) E[j][i] = 1 - expf(-be[i] * t); }
    }
    VC *v = plat_cuadro(nr * (NA + 1) * sizeof(VC)); u16 *ix = plat_cuadro((nr - 1) * NA * 12); if (!v || !ix) return;
    static u8 si[MR][MA + 1]; float as = -dot(a, sol), aw = -dot(a, k->at); V3 e[MA + 1]; float es[MA + 1], ew[MA + 1];
    for (int i = 0; i <= NA; i++) { double g = 2 * M_PI * i / NA; e[i] = add(mul(u, cos(g)), mul(q, sin(g))); es[i] = dot(e[i], sol); ew[i] = -dot(e[i], k->at); }
    for (int j = 0; j < nr; j++) {
        double C = cos(th[j]), S = sin(th[j]);
        for (int i = 0; i <= NA; i++) {
            if (!(si[j][i] = C * aw + S * ew[i] > .40)) continue;
            const Sol1 *s = sol_en(c, el0[j] * as + el1[j] * es[i]); float o[3], A; tono(E[j], s, -C * as + S * es[i], o);
            if (disco > 0) { float el = fmaxf(el0[j] * as + el1[j] * es[i], 0), l = fminf(1, s->a[1] + s->s[1] * el); A = 1 - l * E[j][3]; float r = s->s[0] * el - s->s[1] * el; o[0] += r * .35f * E[j][3]; if (fu <= 0) o[0] = o[1] = o[2] = 0; }
            else A = fminf(1, 2.1f * fmaxf(o[0], fmaxf(o[1], o[2])));
            float g = A > .002f ? 1 / A : 0; V3 p = add(mul(a, C * 300), mul(e[i], S * 300)); VC w = {p.x, p.y, p.z, rgbaf(o[0] * g, o[1] * g, o[2] * g, disco > 0 ? A * disco : A)}; v[j * (NA + 1) + i] = w;
        }
    }
    int n = 0; for (int j = 0; j < nr - 1; j++) for (int i = 0; i < NA; i++) if (si[j][i] && si[j][i + 1] && si[j + 1][i] && si[j + 1][i + 1]) { int z = j * (NA + 1) + i; u16 w[6] = {z, z + 1, z + NA + 2, z, z + NA + 2, z + NA + 1}; memcpy(ix + n, w, 12); n += 6; }
    plat_color(&k->vp, v, ix, n);
}

/* --- terreno ---
   Árbol por cara de un cubo. Las raíces de todos los cuerpos son fijas: siempre hay algo que dibujar. */
enum { TN = 17, TB = 4 * (TN - 1), TV = TN * TN + TB, NTROZOS = 230, NPED = 48 };
enum { MAX_GRANO = 12 };
static int presupuesto(void) { return pref.grafica==1?21:pref.grafica==2?36:30; }
#define PX_CELDA 50.f
#define PX_ERROR 3.5f
typedef struct {
    s8 cuerpo; u8 cara, d, luz; int x, y; short padre, hijo[4]; u32 usado, part; V3 centro, up; float radio, cel, err, hmin, hmax, elc, tau, alfa;
    unsigned foco;
    VC *v; VT *w; float p[TV][3]; s8 n[TV][4]; u8 a[TV][3];
} Trozo;
static Trozo *tz; static u16 *tidx; static int tidxn, tgrano; static u32 tc = 10; void terreno_tic(void) { tc++; }
static int raiz_de[NCUERPOS];
int terreno_cupo = 3, terreno_dibujados, terreno_creados, terreno_urgente;
int hay_terreno(int c) { return c != LUMBRE && c != VENDAVAL; }
static V3 cubo(int cara, double u, double v)
{
    u = tan(u * M_PI / 4); v = tan(v * M_PI / 4);
    switch (cara) { case 0: return norm(v3(1, u, v)); case 1: return norm(v3(-1, -u, v)); case 2: return norm(v3(-u, 1, v)); case 3: return norm(v3(u, -1, v)); case 4: return norm(v3(-v, u, 1)); default: return norm(v3(v, u, -1)); }
}
static int borde(int i) { int l = i / (TN - 1), k = i % (TN - 1); return l == 0 ? k : l == 1 ? k * TN + TN - 1 : l == 2 ? TN * TN - 1 - k : (TN - 1 - k) * TN; }
static void trozo_crea(Trozo *t, int c, int cara, int d, int x, int y, int padre)
{
    static V3 P[TN + 2][TN + 2]; static float H[TN + 2][TN + 2], Z[TN + 2][TN + 2]; double s = 2.0 / (1 << d), u0 = -1 + x * s, v0 = -1 + y * s, R = cuerpos[c].radio;
    t->cuerpo = c; t->cara = cara; t->d = d; t->x = x; t->y = y; t->padre = padre; t->luz = 0; t->foco=0; t->part = 0; for (int i = 0; i < 4; i++) t->hijo[i] = -1;
    t->hmin = 1e9f; t->hmax = -1e9f; t->cel = R * M_PI / 2 / (1 << d) / (TN - 1); t->up = cubo(cara, u0 + s / 2, v0 + s / 2);
    for (int j = 0; j < TN + 2; j++) for (int i = 0; i < TN + 2; i++) {
        V3 n = cubo(cara, u0 + s * (i - 1) / (TN - 1), v0 + s * (j - 1) / (TN - 1)); double h = altura(c, n), z = c == BRISA && h < 0 ? 0 : h; H[j][i] = h; Z[j][i] = z; P[j][i] = mul(n, R + z);
        if (i && j && i <= TN && j <= TN) { t->hmin = fminf(t->hmin, z); t->hmax = fmaxf(t->hmax, z); } }
    t->centro = mul(t->up, R + (t->hmin + t->hmax) / 2); t->radio = 0; float em = 0, er = 0;
    for (int j = 0; j < TN; j++) for (int i = 0; i < TN; i++) {
        V3 p = P[j + 1][i + 1], up = norm(p), n = norm(cross(sub(P[j + 1][i + 2], P[j + 1][i]), sub(P[j + 2][i + 1], P[j][i + 1]))), q = sub(p, t->centro); if (dot(n, up) < 0) n = mul(n, -1);
        float h = H[j + 1][i + 1], pe = sqrtf(fmaxf(0, 1 - dot(n, up) * dot(n, up))), o[3]; int k = j * TN + i; t->radio = fmaxf(t->radio, len(q));
        float e = fmaxf(fabsf(Z[j + 1][i] - 2 * Z[j + 1][i + 1] + Z[j + 1][i + 2]), fabsf(Z[j][i + 1] - 2 * Z[j + 1][i + 1] + Z[j + 2][i + 1])); em = fmaxf(em, e); er += e * e;
        color_suelo(c, up, c == BRISA && h >= 0 ? h + fminf(t->cel * .3f, 60) : h, pe * 2, o); /* sin playas dentadas de lejos */
        if (pa.nhuellas && t->cel<100) {
            float carbon=0,lava=0; relieve_impacto(c,up,&carbon,&lava);
            for (int a=0;a<3;a++) o[a]*=1-.78f*carbon;
            o[0]+=lava; o[1]+=.22f*lava;
        }
        t->p[k][0] = q.x; t->p[k][1] = q.y; t->p[k][2] = q.z; VT g = {q.x, q.y, q.z, i / 8.f, j < 9 ? .002f + j * .1245f : .998f - (j - 8) * .1245f}; t->w[k] = g;
        t->n[k][0] = n.x * 127; t->n[k][1] = n.y * 127; t->n[k][2] = n.z * 127; t->n[k][3] = clampf(h / 64, -127, 127); for (int m = 0; m < 3; m++) t->a[k][m] = o[m] * 255;
    }
    t->err = .10f * em + .22f * sqrtf(er / (TN * TN)) + t->cel * t->cel / (float)(8 * R);
    if (c == BRISA && t->hmax > 0 && t->hmin <= 0) t->err = fmaxf(t->err, t->cel * .11f); /* costa */
    float fal = t->err * 5 + t->cel * .12f + 1; for (int i = 0; i < TB; i++) { int a = borde(i), b = TN * TN + i; V3 q = v3(t->p[a][0], t->p[a][1], t->p[a][2]); q = mad(q, norm(add(t->centro, q)), -fal); t->p[b][0] = q.x; t->p[b][1] = q.y; t->p[b][2] = q.z; memcpy(t->n[b], t->n[a], 4); memcpy(t->a[b], t->a[a], 3); }
}
void terreno_iniciar(void)
{
    /* grano del suelo: ruido periódico, claro u oscuro según el signo */
    enum { G = 256 }; u32 *px = malloc(G * G * 4), s = 5; float *f = calloc(G * G, 4), m = 0;
    for (int o = 8; o <= 256; o *= 2) { static float q[256][256]; for (int j = 0; j < o; j++) for (int i = 0; i < o; i++) q[j][i] = azarf(&s) * 2 - 1; float a = o == 8 ? .5f : o < 64 ? .9f : 1.1f;
        for (int y = 0; y < G; y++) for (int x = 0; x < G; x++) { float u = (float)x * o / G, v = (float)y * o / G; int i = u, j = v; u -= i; v -= j; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); int i1 = (i + 1) % o, j1 = (j + 1) % o; f[y * G + x] += a * ((q[j][i] * (1 - u) + q[j][i1] * u) * (1 - v) + (q[j1][i] * (1 - u) + q[j1][i1] * u) * v); } }
    for (int i = 0; i < G * G; i++) m = fmaxf(m, fabsf(f[i])); for (int i = 0; i < G * G; i++) { float a = f[i] / m; px[i] = a > 0 ? rgbaf(1, .97f, .84f, a * .8f) : rgbaf(.03f, .04f, .03f, -a); }
    tgrano = plat_textura(G, G, px, 1); free(px); free(f);
    sol_tabla(); tz = calloc(NTROZOS, sizeof(Trozo)); tidx = plat_gpu(((TN - 1) * (TN - 1) + TB) * 12); int n = 0;
    for (int y = 0; y < TN - 1; y++) for (int x = 0; x < TN - 1; x++) { int a = y * TN + x; u16 q[6] = {a, a + 1, a + TN + 1, a, a + TN + 1, a + TN}, z[6] = {a, a + 1, a + TN, a + 1, a + TN + 1, a + TN}; memcpy(tidx + n, (x + y) & 1 ? z : q, 12); n += 6; }
    for (int i = 0; i < TB; i++) { int j = (i + 1) % TB, a = borde(i), b = borde(j); u16 q[6] = {a, b, TN * TN + j, a, TN * TN + j, TN * TN + i}; memcpy(tidx + n, q, 12); n += 6; }
    tidxn = n; for (int i = 0; i < NTROZOS; i++) { tz[i].v = plat_gpu(TV * sizeof(VC)); tz[i].w = plat_gpu(TN * TN * sizeof(VT)); tz[i].cuerpo = -1; tz[i].padre = -1; }
    n = 0; for (int c = 0; c < NCUERPOS; c++) if (hay_terreno(c)) { raiz_de[c] = n; for (int f = 0; f < 6; f++) trozo_crea(&tz[n++], c, f, 0, 0, 0, -1); }
}

enum { NTAU = 64 };
typedef struct {
    int c, atm; V3 cam, n, sol, vd, va, vt; const Cam *k; M4 rot; double alt, hor0, rocl; float lx, ly, nx, ny, esc, alfa; int prisa;
    V3 faro; unsigned foco; float brillo;
    float tau[NTAU + 2], s0, G[256], E[258][4];
} Ter;
static struct { short t; u8 i; float e; } ped[NPED]; static int nped;
static short lista[NTROZOS]; static int nlista; static float peor;
static void pide(int t, int i, float e)
{
    int k = nped; if (nped == NPED) { if (ped[NPED - 1].e >= e) return; k--; } else nped++;
    while (k > 0 && ped[k - 1].e < e) { ped[k] = ped[k - 1]; k--; }
    ped[k].t = t; ped[k].i = i; ped[k].e = e;
}
static float metrica(const Ter *T, const Trozo *t)
{
    double R = cuerpos[T->c].radio, l = (len(sub(T->n, t->up)) - t->cel * (TN - 1) * .62 / R) * R, v = T->alt > t->hmax ? T->alt - t->hmax : T->alt < t->hmin ? t->hmin - T->alt : 0; if (l < 0) l = 0;
    float d = sqrtf(l * l + v * v + 16), p = T->k->f / d * T->esc, b = t->err * p / PX_ERROR, a = t->cel * p / (PX_CELDA * (1 + clampf(.8f - b * 2, 0, .8f))); return a > b ? a : b; /* lo llano pide menos */
}
/* 0: tras el horizonte; 1: fuera del encuadre; 2: a la vista. */
static int visible(const Ter *T, const Trozo *t)
{
    V3 o = sub(t->centro, T->cam); double r = t->radio * 1.02 + 2, d = len(o), h = cuerpos[T->c].radio + t->hmax; if (d < r) return 2;
    if (d - r > T->hor0 + sqrt(fmax(0, h * h - T->rocl * T->rocl))) return 0;
    double z = -dot(o, T->vt); if (z < -r) return 1;
    return (fabs(dot(o, T->vd)) - z * T->lx) * T->nx > r || (fabs(dot(o, T->va)) - z * T->ly) * T->ny > r ? 1 : 2;
}
static void nodo(const Ter *T, int k, int fuera)
{
    Trozo *t = &tz[k]; t->usado = tc; int vis = visible(T, t); if (!vis) return;
    if (vis == 1) fuera = 1;
    float e = metrica(T, t) * (fuera ? T->prisa ? .05f : .42f : 1);
    if (e > (t->part + 1 >= tc ? .84f : 1) && t->cel > 7) {
        int faltan = 0; for (int i = 0; i < 4; i++) if (t->hijo[i] < 0) { faltan = 1; pide(k, i, e); } else tz[t->hijo[i]].usado = tc;
        if (faltan && !fuera && e > peor) peor = e;
        if (!faltan) { t->part = tc; for (int i = 0; i < 4; i++) nodo(T, t->hijo[i], fuera); return; }
    }
    if (!fuera) lista[nlista++] = k;
}
static void recorre(const Ter *T) { nped = nlista = 0; peor = 0; for (int f = 0; f < 6; f++) nodo(T, raiz_de[T->c] + f, 0); }
/* Crea los más urgentes. La memoria de un trozo no se reutiliza hasta que la GPU ha terminado con él. */
static int crea(int cupo)
{
    int h = 0; for (int p = 0; p < nped && h < cupo; p++) {
        int v = -1; for (int i = 0; i < NTROZOS; i++) { Trozo *t = &tz[i]; if (t->cuerpo < 0) { v = i; break; } if (t->padre < 0 || t->usado + 4 > tc || (v >= 0 && t->usado >= tz[v].usado)) continue; if ((t->hijo[0] & t->hijo[1] & t->hijo[2] & t->hijo[3]) == -1) v = i; }
        if (v < 0) break;
        Trozo *t = &tz[v], *q = &tz[ped[p].t]; int i = ped[p].i; if (t->cuerpo >= 0) for (int j = 0; j < 4; j++) if (tz[t->padre].hijo[j] == v) tz[t->padre].hijo[j] = -1;
        trozo_crea(t, q->cuerpo, q->cara, q->d + 1, q->x * 2 + (i & 1), q->y * 2 + (i >> 1), ped[p].t); t->usado = tc; q->hijo[i] = v; h++;
    }
    terreno_creados += h; return h;
}
static float tau_en(const Ter *T, float s) { float u = s / (s + T->s0) * NTAU; int i = (int)u; u -= i; return T->tau[i] + (T->tau[i + 1] - T->tau[i]) * u; }
/* La luz de trabajo se suma a la malla del terreno, de modo que sigue
   las laderas y no requiere otra pasada de dibujo. */
static unsigned foco_local(const Trozo *t,const Ter *T)
{
    if (!T->foco) return 0;
    V3 d=sub(T->faro,t->centro);
    double r=t->radio+115;
    return dot(d,d)<r*r?T->foco:0;
}
static void trozo_luz(Trozo *t, const Ter *T)
{
    t->foco=foco_local(t,T);
    V3 foco=sub(T->faro,t->centro);
    u32 alfa = (u32)(T->alfa * 255) << 24;
    V3 O = sub(t->centro, T->cam); float ox = O.x, oy = O.y, oz = O.z, sx = T->sol.x, sy = T->sol.y, sz = T->sol.z, ir = 1 / (float)cuerpos[T->c].radio, el0 = dot(t->up, T->sol); const Sol1 *ts = tsol[T->atm]; const float g = 1 / 127.f; VC *v = t->v;
    for (int i = 0; i < TV; i++) {
        float x = t->p[i][0], y = t->p[i][1], z = t->p[i][2], el = el0 + (x * sx + y * sy + z * sz) * ir; const Sol1 *s = &ts[(int)((el > 1 ? 1 : el < -1 ? -1 : el) * (NSOL / 2) + NSOL / 2)]; VC w = {x, y, z, 0};
        const s8 *n = t->n[i]; const u8 *a = t->a[i]; float d = (n[0] * sx + n[1] * sy + n[2] * sz) * g; if (d < 0) d = 0;
        float r0 = a[0] * (s->a[0] + s->s[0] * d), r1 = a[1] * (s->a[1] + s->s[1] * d), r2 = a[2] * (s->a[2] + s->s[2] * d);
        if (t->foco) {
            float dx=foco.x-x,dy=foco.y-y,dz=foco.z-z;
            float d2=dx*dx+dy*dy+dz*dz;
            if (d2<115*115) {
                float incidencia=fmaxf(0,(dx*n[0]+dy*n[1]+dz*n[2])*g/sqrtf(1+d2));
                float luz=T->brillo*(.26f+.74f*incidencia)*(1-d2/(115*115))/(1+.008f*d2);
                r0+=a[0]*luz*.82f; r1+=a[1]*luz*.94f; r2+=a[2]*luz;
            }
        }
        if (T->atm) {
            x += ox; y += oy; z += oz; float l = sqrtf(x * x + y * y + z * z) + 1, q = tau_en(T, l) * T->G[(u8)n[3]]; const float *E = T->E[(int)(q / (q + 1.5f) * 256)];
            float f = .5f + .5f * (x * sx + y * sy + z * sz) / l, c = s->cal * (.14f + .86f * f * f * f) * (.25f + .75f * E[0]), k = (.30f + .62f * s->dia) * c * E[0] * 255, m = s->dia * (1 - c * .92f) * 255;
            r0 = r0 * E[3] + E[0] * (amp[0] * m + ocaso[0] * k + 4.1f); r1 = r1 * E[3] + E[1] * (amp[1] * m + ocaso[1] * k + 7.6f); r2 = r2 * E[3] + E[2] * (amp[2] * m + ocaso[2] * k + 14.f);
        }
        w.c = (u32)(r0 > 255 ? 255 : r0) | (u32)(r1 > 255 ? 255 : r1) << 8 | (u32)(r2 > 255 ? 255 : r2) << 16 | alfa; v[i] = w;
    }
    t->luz = 1; t->alfa = T->alfa; t->elc = el0; t->tau = T->atm ? tau_en(T, len(O)) : 0;
}
/* Menos detalle si no cabe; con un suelo, porque cuando faltan trozos por crear la lista no encoge y no hay que hundirlo. */
static void ajusta(Ter *T, float *esc) { for (int i = 0; i < 12 && nlista > presupuesto() && *esc > .15f; i++) { T->esc = *esc *= .9f; recorre(T); } }
void terreno_dib(const Cam *k, int c, V3 pos, double t, V3 sol, int precarga, float opaco, const V3 *faro)
{
    static Ter T; static int antes = -1; static V3 cam0; static float esc = 1; static int urg; if (!hay_terreno(c)) return;
    /* Invalidar el árbol al cambiar la partida, también tras rebobinar.
       Los buffers gráficos siguen reservados. */
    static Huella anterior[NHUELLAS]; static int nh;
    if (nh!=pa.nhuellas || memcmp(anterior,pa.huella,nh*sizeof(Huella))) {
        nh=pa.nhuellas; memcpy(anterior,pa.huella,nh*sizeof(Huella));
        for (int i=0;i<NTROZOS;i++) {
            Trozo *q=tz+i;
            if (q->cuerpo<0) continue;
            if (q->padre<0) trozo_crea(q,q->cuerpo,q->cara,0,0,0,-1);
            else { q->cuerpo=-1; q->padre=-1; }
        }
        precarga=1;
    }
    const Cuerpo *b = &cuerpos[c]; double g = cuerpo_giro(c, t), R = b->radio, D = len(pos);
    T.c = c; T.atm = b->atm > 0; T.cam = rotz(pos, -g); T.n = mul(T.cam, 1 / D); T.sol = rotz(sol, -g); T.vd = rotz(k->d, -g); T.va = rotz(k->ar, -g); T.vt = rotz(k->at, -g); T.k = k; T.alt = D - R; T.esc = esc; T.alfa = opaco;
    static unsigned revision;
    static V3 anterior_faro;
    static float intensidad;
    T.foco=0;
    if (faro) {
        V3 p=rotz(*faro,-g);
        float brillo=1.1f*(1-suave(-.06f,.15f,dot(norm(p),T.sol)));
        if (!revision || len(sub(p,anterior_faro))>.18 || fabsf(intensidad-brillo)>.025f) {
            anterior_faro=p; intensidad=brillo; revision++;
        }
        T.foco=revision; T.faro=anterior_faro; T.brillo=intensidad;
    }
    M4 r = {{cos(g), sin(g), 0, 0, -sin(g), cos(g), 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}}; T.rot = r;
    /* el horizonte lo tapa, como mínimo, la esfera del punto más bajo */
    float lo = 0; for (int f = 0; f < 6; f++) lo = fminf(lo, tz[raiz_de[c] + f].hmin);
    T.rocl = R + (c == BRISA ? 0 : lo * 1.15); T.hor0 = sqrt(fmax(0, D * D - T.rocl * T.rocl)) + 500;
    T.lx = ANCHO / 2 / k->f; T.ly = ALTO / 2 / k->f; T.nx = 1 / sqrtf(1 + T.lx * T.lx); T.ny = 1 / sqrtf(1 + T.ly * T.ly);
    if (antes != c || len(sub(T.cam, cam0)) > 4000 + T.alt * .4 || urg) precarga = 1;
    if (precarga && esc < .7f) T.esc = esc = .7f;
    T.prisa = precarga; /* de golpe, solo lo que está a la vista */
    antes = c; cam0 = T.cam; recorre(&T); terreno_creados = 0; terreno_urgente = 0;
    if (precarga) { terreno_urgente = 1; for (int i = 0; i < 16 && peor > 1.3f && terreno_creados < 72; i++) { if (!crea(24)) break; /* el resto, en los cuadros siguientes */ recorre(&T); ajusta(&T, &esc); } }
    urg = precarga && peor > 1.3f;
    if (precarga) {} else if (crea(terreno_cupo)) recorre(&T);
    if (opaco <= 0) return;
    ajusta(&T, &esc);
    if (T.atm) {
        float md; T.s0 = 15000;
        /* La tabla óptica y la densidad de cada cota solo dependen del astro. */
        static int tabla=-1;
        static float dens[256];
        if (tabla!=c) {
            tabla=c;
            float fu=fuerza(c),be[3]; betas(c,be);
            for (int i=0;i<256;i++) dens[i]=expf(-(s8)i*64/(float)b->escala);
            for (int i=0;i<258;i++) {
                float u=fminf(i/256.f,.985f);
                color_bruma(be,bruma(1.5f*u/(1-u))*fu,T.E[i]);
            }
        }
        for (int i = 0; i <= NTAU; i++) { double u = fmin((double)i / NTAU, .97), s = u * T.s0 / (1 - u) + 1, Dc = fmax(D, R + 2), ct = clampd((Dc * Dc + s * s - R * R) / (2 * Dc * s), -1, 1); T.tau[i] = rayo(c, Dc, acos(ct), s, &md); if (i && T.tau[i] < T.tau[i - 1]) T.tau[i] = T.tau[i - 1]; }
        T.tau[NTAU + 1] = T.tau[NTAU]; float a = fmaxf(T.alt, 0) / b->escala, m0, da=expf(-a);
        for (int i = 0; i < 256; i++) { float x = (s8)i * 64 / (float)b->escala, dd = x - a; T.G[i] = fabsf(dd) < 1e-3f ? da : (da-dens[i]) / dd; }
        m0 = 1 / T.G[0]; for (int i = 0; i < 256; i++) T.G[i] *= m0;
    }
    /* luz: primero lo nuevo o muy cambiado; del resto, unos pocos por cuadro */
    float di[NTROZOS]; int cupo = precarga ? 60 : 6;
    for (int i = 0; i < nlista; i++) { Trozo *q = &tz[lista[i]]; float a = T.atm ? tau_en(&T, len(sub(q->centro, T.cam))) : 0; di[i] = !q->luz || q->foco!=foco_local(q,&T) ? 9 : fabsf(a - q->tau) / (1 + a) + fabsf((float)dot(q->up, T.sol) - q->elc) * 3 + fabsf(opaco - q->alfa) * 2; if (di[i] > .22f) { trozo_luz(q, &T); cupo--; di[i] = 0; } }
    while (cupo-- > 0) { int m = -1; for (int i = 0; i < nlista; i++) if (di[i] > .004f && (m < 0 || di[i] > di[m])) m = i; if (m < 0) break; trozo_luz(&tz[lista[m]], &T); di[m] = 0; }
    plat_estado(1, 1, 0); int ni = tidxn;
    if (opaco < 1) { /* fundido: de cerca a lejos y sin faldones, para que cada punto se mezcle una sola vez */
        ni = (TN - 1) * (TN - 1) * 6; for (int i = 1; i < nlista; i++) for (int j = i; j > 0 && len(sub(tz[lista[j]].centro, T.cam)) < len(sub(tz[lista[j - 1]].centro, T.cam)); j--) { short a = lista[j]; lista[j] = lista[j - 1]; lista[j - 1] = a; } }
    for (int i = 0; i < nlista; i++) { Trozo *q = &tz[lista[i]]; V3 p = sub(q->centro, T.cam); M4 m = T.rot; m.m[12] = p.x * m.m[0] + p.y * m.m[4]; m.m[13] = p.x * m.m[1] + p.y * m.m[5]; m.m[14] = p.z; m = m4mul(m, k->vp); plat_color(&m, q->v, tidx, ni); }
    /* grano sobre lo más cercano; a ras de suelo se acorta porque de lado centellea */
    float alc = clampf((float)(T.alt - suelo(c, T.n)) * 22, 420, 4200); int grano=pref.grafica==1?3:pref.grafica==2?12:10; short ce[MAX_GRANO]; float cd[MAX_GRANO]; int n = 0;
    for (int i = 0; i < nlista && opaco >= 1; i++) { Trozo *q = &tz[lista[i]]; if (c == BRISA && q->hmax <= 0) continue; float d = fmaxf(0, len(sub(q->centro, T.cam)) - q->radio); if (d > alc || (n == grano && d >= cd[n - 1])) continue; int j = n < grano ? n++ : n - 1; while (j > 0 && cd[j - 1] > d) { cd[j] = cd[j - 1]; ce[j] = ce[j - 1]; j--; } cd[j] = d; ce[j] = lista[i]; }
    plat_estado(1, 0, 0);
    for (int i = 0; i < n; i++) { Trozo *q = &tz[ce[i]]; float a = 1 - suave(alc * .2f, alc, cd[i]); if (a < .03f) continue;
        const Sol1 *z = sol_en(c, dot(q->up, T.sol)); float l = fmaxf(dot(q->up, T.sol), 0); V3 p = mul(sub(q->centro, T.cam), .9995); M4 m = m4escala(T.rot, .9995f); m.m[12] = p.x * r.m[0] + p.y * r.m[4]; m.m[13] = p.x * r.m[1] + p.y * r.m[5]; m.m[14] = p.z; m = m4mul(m, k->vp);
        plat_tex(&m, q->w, tidx, (TN - 1) * (TN - 1) * 6, tgrano, rgbaf((z->a[0] + z->s[0] * l) * .75f, (z->a[1] + z->s[1] * l) * .75f, (z->a[2] + z->s[2] * l) * .75f, a * .42f)); }
    plat_estado(1, 1, 0);
    terreno_dibujados = nlista; esc = fminf(1.8f, esc * (nlista < presupuesto() / 2 ? 1.05f : nlista < presupuesto() - 8 ? 1.012f : 1));
}
