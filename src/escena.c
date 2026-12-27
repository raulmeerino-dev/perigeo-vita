#include "escena.h"
static int tp[NCUERPOS], tnubes, tactitud; static VT *esf[2]; static u16 *esfi[2]; static int esfn[2], esfv[2]; static const int EU[2] = {28, 72}, EV[2] = {14, 36};
static VC *estrellas; static int nestrellas; static u32 cuadro; static u32 sem = 12345;
float sacudida;
typedef struct { V3 p, v; float edad, vida, t0, t1; u8 c0[4], c1[4]; int suma; } Part;
static Part part[260]; static int npart;
typedef struct { int usado, lat, cuerpo; Hueco h; V3 p, v, w; Q q; float edad; } Resto; static Resto restos[20];

/* --- terreno --- */
enum { TN = 17, TV = TN * TN + 4 * (TN - 1), NTROZOS = 200 };
typedef struct { u32 clave; int cuerpo; u32 usado, luz; V3 centro; float radio; VC *v; s8 n[TV][3]; u8 a[TV][3]; } Trozo;
static Trozo *trozos; static u16 *tidx; static int tidxn;
static int cupo_crear, cupo_luz;

void escena_iniciar(void)
{
    char s[24]; for (int i = 0; i < NCUERPOS; i++) { snprintf(s, sizeof s, "p_%d.jpg", i); tp[i] = textura_jpg(s, 0, 1); }
    for (int k = 0; k < 2; k++) {
        int U = EU[k], V = EV[k], n = 0; esfv[k] = (U + 1) * (V + 1); esf[k] = plat_gpu(esfv[k] * sizeof(VT)); esfi[k] = plat_gpu(U * V * 12);
        for (int j = 0; j <= V; j++) for (int i = 0; i <= U; i++) { double la = M_PI / 2 - M_PI * j / V, lo = -M_PI + 2 * M_PI * i / U; VT q = {cos(la) * cos(lo), cos(la) * sin(lo), sin(la), (float)i / U, (float)j / V}; esf[k][j * (U + 1) + i] = q; }
        for (int j = 0; j < V; j++) for (int i = 0; i < U; i++) { int a = j * (U + 1) + i, b = a + U + 1; u16 q[6] = {a, a + 1, b + 1, a, b + 1, b}; memcpy(esfi[k] + n, q, 12); n += 6; }
        esfn[k] = n;
    }
    /* nubes y esfera de actitud, generadas al arrancar */
    int W = 512, H = 256; u32 *px = malloc(W * H * 4);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        double la = M_PI / 2 - M_PI * (y + .5) / H, lo = 2 * M_PI * (x + .5) / W - M_PI; float X = cos(la) * cos(lo) * 3, Y = cos(la) * sin(lo) * 3, Z = sin(la) * 5, f = 0, a = 1;
        X += 0.5f * ruido(X * 1.3f + 9, Y * 1.3f, Z); for (int o = 0; o < 5; o++) { f += a * ruido(X + 40, Y + 30, Z + 20); X *= 2.1f; Y *= 2.1f; Z *= 2.1f; a *= 0.55f; }
        px[y * W + x] = conalfa(0xffffffffu, 0.86f * suave(0.02f, 0.55f, f));
    }
    tnubes = plat_textura(W, H, px, 1);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float la = 90 - 180.f * (y + .5f) / H, lo = 360.f * (x + .5f) / W; int arr = la > 0; float r = arr ? 0.22f + la * 0.0012f : 0.62f + la * 0.002f, g = arr ? 0.52f + la * 0.001f : 0.36f + la * 0.0016f, b = arr ? 0.66f : 0.22f + la * 0.0012f;
        float d = fabsf(fmodf(fabsf(la) + 15, 30) - 15), e = fabsf(fmodf(lo + 22.5f, 45) - 22.5f) * cosf(la * M_PI / 180); int raya = (d < 0.7f && fabsf(la) > 5) || (e < 0.8f && fabsf(la) < 80) || (fabsf(fmodf(fabsf(la) + 5, 10) - 5) < 0.45f && e < 6); float n = fabsf(lo - 180) > 179 ? 1 : 0;
        if (raya) { r = r * .45f + .5f; g = g * .45f + .5f; b = b * .45f + .5f; }
        if (fabsf(la) < 1.1f) r = g = b = 0.97f;
        if ((lo < 1.4f || lo > 358.6f || n > 0) && la > -80) { r = 0.95f; g = 0.42f; b = 0.31f; }
        px[y * W + x] = rgbaf(r, g, b, 1);
    }
    tactitud = plat_textura(W, H, px, 1); free(px);
    /* estrellas y banda galáctica */
    nestrellas = 1100; estrellas = plat_gpu(nestrellas * 3 * sizeof(VC)); V3 eje = norm(v3(0.3, 0.55, 0.78));
    for (int i = 0; i < nestrellas; i++) {
        V3 n = norm(v3(azarf(&sem) - .5, azarf(&sem) - .5, azarf(&sem) - .5)); if (i > 380) n = norm(mad(n, eje, -dot(n, eje) * (0.80 + 0.2 * azarf(&sem))));
        V3 u = norm(cross(n, v3(0.1, 0.2, 1))), v = cross(n, u); float m = powf(azarf(&sem), 5), s = 0.42f + 0.75f * m, k = 0.35f + 0.65f * m + (i < 380 ? 0.12f : 0), q = azarf(&sem); u32 c = rgbaf(k * (q > .7f ? 1 : .85f), k * .9f, k * (q > .7f ? .75f : 1), 1);
        for (int j = 0; j < 3; j++) { V3 p = add(mul(n, 400), add(mul(u, s * cos(j * 2.094)), mul(v, s * sin(j * 2.094)))); VC w = {p.x, p.y, p.z, c}; estrellas[i * 3 + j] = w; }
    }
    /* índices de un trozo con faldón */
    trozos = calloc(NTROZOS, sizeof(Trozo)); tidx = plat_gpu(((TN - 1) * (TN - 1) + 4 * (TN - 1)) * 12); int n = 0;
    for (int y = 0; y < TN - 1; y++) for (int x = 0; x < TN - 1; x++) { int a = y * TN + x; u16 q[6] = {a, a + 1, a + TN + 1, a, a + TN + 1, a + TN}; memcpy(tidx + n, q, 12); n += 6; }
    int P = 4 * (TN - 1); for (int i = 0; i < P; i++) { int k = i % (TN - 1), l = i / (TN - 1), j = (i + 1) % P, k2 = j % (TN - 1), l2 = j / (TN - 1);
        #define BORDE(l, k) (l == 0 ? k : l == 1 ? k * TN + TN - 1 : l == 2 ? TN * TN - 1 - k : (TN - 1 - k) * TN)
        int a = BORDE(l, k), b = BORDE(l2, k2); u16 q[6] = {a, b, TN * TN + j, a, TN * TN + j, TN * TN + i}; memcpy(tidx + n, q, 12); n += 6; }
    tidxn = n; for (int i = 0; i < NTROZOS; i++) { trozos[i].v = plat_gpu(TV * sizeof(VC)); trozos[i].cuerpo = -1; }
}
static V3 cubo(int cara, double u, double v)
{
    u = tan(u * M_PI / 4); v = tan(v * M_PI / 4);
    switch (cara) { case 0: return norm(v3(1, u, v)); case 1: return norm(v3(-1, -u, v)); case 2: return norm(v3(-u, 1, v)); case 3: return norm(v3(u, -1, v)); case 4: return norm(v3(-v, u, 1)); default: return norm(v3(v, u, -1)); }
}
static Trozo *trozo(int c, int cara, int d, int x, int y, int crear)
{
    u32 k = (u32)cara << 29 | (u32)d << 25; k ^= (u32)x * 0x9E3779B1u ^ (u32)y * 0x85EBCA77u ^ (u32)d * 0xC2B2AE3Du; Trozo *v = NULL; if (!k) k = 1;
    for (int i = 0; i < NTROZOS; i++) { Trozo *t = &trozos[i]; if (t->clave == k && t->cuerpo == c) return t; if (!v || t->usado < v->usado) v = t; }
    /* Al arrancar, los huecos sin cuerpo nunca han llegado a la GPU. */
    if (!crear || cupo_crear <= 0 || (v->cuerpo >= 0 && v->usado + 2 >= cuadro)) return NULL;
    cupo_crear--; v->clave = k; v->cuerpo = c; v->usado = cuadro; v->luz = 0;
    double s = 2.0 / (1 << d), u0 = -1 + x * s, v0 = -1 + y * s, R = cuerpos[c].radio; v->centro = mul(cubo(cara, u0 + s / 2, v0 + s / 2), R);
    static V3 P[TN + 2][TN + 2]; static float HH[TN + 2][TN + 2];
    for (int j = 0; j < TN + 2; j++) for (int i = 0; i < TN + 2; i++) { V3 n = cubo(cara, u0 + s * (i - 1) / (TN - 1), v0 + s * (j - 1) / (TN - 1)); double h = altura(c, n); HH[j][i] = h; P[j][i] = mul(n, R + (c == BRISA && h < 0 ? 0 : h)); }
    float cel = R * M_PI / 2 / (1 << d) / (TN - 1); v->radio = 0;
    for (int j = 0; j < TN; j++) for (int i = 0; i < TN; i++) {
        V3 p = P[j + 1][i + 1], n = norm(cross(sub(P[j + 1][i + 2], P[j + 1][i]), sub(P[j + 2][i + 1], P[j][i + 1]))), up = norm(p); if (dot(n, up) < 0) n = mul(n, -1);
        int k2 = j * TN + i; V3 q = sub(p, v->centro); float l = len(q), o[3]; if (l > v->radio) v->radio = l;
        v->v[k2].x = q.x; v->v[k2].y = q.y; v->v[k2].z = q.z; float pe = sqrtf(fmaxf(0, 1 - dot(n, up) * dot(n, up))); color_suelo(c, up, HH[j + 1][i + 1], pe * 2, o);
        v->n[k2][0] = n.x * 127; v->n[k2][1] = n.y * 127; v->n[k2][2] = n.z * 127; for (int m = 0; m < 3; m++) v->a[k2][m] = o[m] * 255;
    }
    int P4 = 4 * (TN - 1); for (int i = 0; i < P4; i++) { int l = i / (TN - 1), kk = i % (TN - 1), a = BORDE(l, kk), b = TN * TN + i; V3 up = mul(norm(add(v->centro, v3(v->v[a].x, v->v[a].y, v->v[a].z))), -cel * 0.9 - 2); v->v[b] = v->v[a]; v->v[b].x += up.x; v->v[b].y += up.y; v->v[b].z += up.z; memcpy(v->n[b], v->n[a], 3); memcpy(v->a[b], v->a[a], 3); }
    return v;
}
typedef struct { int c; V3 cam, sol; const Cam *k; M4 rot; float dia, dens, nc[3]; double alt; int maxd; } Ter;
static void trozo_luz(Trozo *t, const Ter *T)
{
    float sx = T->sol.x, sy = T->sol.y, sz = T->sol.z; V3 o = sub(t->centro, T->cam); float ox = o.x, oy = o.y, oz = o.z, am = 0.07f + 0.30f * T->dia * (T->dens > 0 ? 1 : 0.12f), k = T->dens / 55000;
    for (int i = 0; i < TV; i++) {
        float d = (t->n[i][0] * sx + t->n[i][1] * sy + t->n[i][2] * sz) / 127.f, q = am + (d > 0 ? d * 0.95f : 0), x = t->v[i].x + ox, y = t->v[i].y + oy, z = t->v[i].z + oz, f = 0;
        if (k > 0) { f = sqrtf(x * x + y * y + z * z) * k; f = f / (1 + f); f *= 0.95f * T->dia; }
        float g = (1 - f) * q, R = t->a[i][0] * g + T->nc[0] * f, G = t->a[i][1] * g + T->nc[1] * f, B = t->a[i][2] * g + T->nc[2] * f;
        t->v[i].c = (u32)(R > 255 ? 255 : R) | (u32)(G > 255 ? 255 : G) << 8 | (u32)(B > 255 ? 255 : B) << 16 | 0xff000000u;
    }
    t->luz = cuadro;
}
static void ter_nodo(const Ter *T, int cara, int d, int x, int y)
{
    double s = 2.0 / (1 << d), R = cuerpos[T->c].radio, tam = R * M_PI / 2 / (1 << d); V3 n = cubo(cara, -1 + (x + .5) * s, -1 + (y + .5) * s); V3 o = sub(mul(n, R), T->cam); double dist = len(o), rad = tam * 0.78 + 3000;
    if (d >= 2) { /* horizonte y campo de visión */
        double hor = sqrt(fmax(0, 2 * R * fmax(T->alt, 5) + T->alt * T->alt)) + sqrt(2 * R * 4000); if (dist - rad > hor) return;
        V3 w = v3(o.x * T->rot.m[0] + o.y * T->rot.m[4], o.x * T->rot.m[1] + o.y * T->rot.m[5], o.z); double z = -dot(w, T->k->at); if (z < -rad) return;
        double lx = T->k->f / (ANCHO / 2), ly = T->k->f / (ALTO / 2); if (fabs(dot(w, T->k->d)) * lx - z > rad * (1 + lx) || fabs(dot(w, T->k->ar)) * ly - z > rad * (1 + ly)) return;
    }
    if (d < T->maxd && dist - tam * 0.7 < tam * 1.25) {
        int ok = 1; for (int i = 0; i < 4; i++) { Trozo *t = trozo(T->c, cara, d + 1, x * 2 + (i & 1), y * 2 + (i >> 1), 1); if (!t) ok = 0; else if (t->usado < cuadro) t->usado = cuadro - 1; }
        if (ok) { for (int i = 0; i < 4; i++) ter_nodo(T, cara, d + 1, x * 2 + (i & 1), y * 2 + (i >> 1)); return; }
    }
    Trozo *t = trozo(T->c, cara, d, x, y, 1); if (!t) return;
    if (!t->luz || (cupo_luz > 0 && cuadro - t->luz > 12)) { if (t->luz) cupo_luz--; trozo_luz(t, T); }
    t->usado = cuadro; V3 p = sub(t->centro, T->cam); M4 m = T->rot; m.m[12] = p.x * m.m[0] + p.y * m.m[4]; m.m[13] = p.x * m.m[1] + p.y * m.m[5]; m.m[14] = p.z; m = m4mul(m, T->k->vp); plat_color(&m, t->v, tidx, tidxn);
}

/* --- luz y cielo --- */
static V3 dir_sol(int c, V3 r, double t) { return norm(mul(add(cuerpo_abs(c, t), r), -1)); }
static float luz_en(int c, V3 r, V3 sol) { double D = len(r), R = cuerpos[c].radio, s = dot(mul(r, 1 / D), sol), h = D > R ? sqrt(1 - R * R / (D * D)) : 0; return c == LUMBRE ? 1 : suave(-h - 0.03f, -h + 0.05f, s); }
static float dens_cam(int c, double alt) { return cuerpos[c].atm > 0 ? (float)(exp(-fmax(alt, 0) / (cuerpos[c].atm * 0.17)) * clampd(cuerpos[c].rho0 * 3, 0, 1)) : 0; }
static void color_hor(int c, float dia, float *o) { const float *k = cuerpos[c].cielo; for (int i = 0; i < 3; i++) o[i] = (k[i] * 0.45f + 0.50f) * (0.04f + 0.96f * dia); }
static void brillo(const Cam *c, V3 dir, float r0, float r1, u32 c0, u32 c1, u32 c2)
{
    V3 u = norm(cross(dir, c->ar)), v = cross(dir, u); int N = 24; VC *q = plat_cuadro(N * 9 * sizeof(VC)); if (!q) return; int n = 0; V3 o = mul(dir, 300);
    for (int i = 0; i < N; i++) { V3 e[2]; for (int j = 0; j < 2; j++) { double a = 2 * M_PI * (i + j) / N; e[j] = add(mul(u, cos(a) * 300), mul(v, sin(a) * 300)); }
        V3 p[9] = {o, mad(o, e[0], r0), mad(o, e[1], r0), mad(o, e[0], r0), mad(o, e[0], r1), mad(o, e[1], r1), mad(o, e[0], r0), mad(o, e[1], r1), mad(o, e[1], r0)}; u32 k[9] = {c0, c1, c1, c1, c2, c2, c1, c2, c1}; for (int j = 0; j < 9; j++) { VC w = {p[j].x, p[j].y, p[j].z, k[j]}; q[n++] = w; } }
    plat_estado(0, 0, 1); plat_color(&c->vp, q, NULL, n); plat_estado(0, 0, 0);
}
/* P: centro respecto a la cámara. */
static void planeta(const Cam *cam, int c, V3 P, double t, V3 sol, int fino, float tenue)
{
    const Cuerpo *b = &cuerpos[c]; double D = len(P), k = 1000 / D, R = b->radio; if (dot(P, cam->at) > R) return;
    float px = (float)(R / D * cam->f); if (px < 0.6f && c != LUMBRE) { float x, y; if (proyecta(cam, P, &x, &y)) disco(x, y, 1.6f, rgbaf(b->cielo[0] * .5f + .5f, b->cielo[1] * .5f + .5f, b->cielo[2] * .5f + .5f, 0.9f)); d2_fin(); return; }
    int m = fino || px > 90; double g = cuerpo_giro(c, t); V3 pc = mul(P, k); double s = R * k; M4 w = m4ejes(v3(cos(g) * s, sin(g) * s, 0), v3(-sin(g) * s, cos(g) * s, 0), v3(0, 0, s), pc), mv = m4mul(w, cam->vp);
    /* Sin búfer de profundidad: solo se dibujan las caras que miran a la cámara. */
    int U = EU[m]; V3 cf = rotz(mul(P, -1 / R), -g); u16 *ix = plat_cuadro(esfn[m] * 2); if (!ix) return; int ni = 0;
    for (int i = 0; i < esfn[m]; i += 6) { const VT *a = &esf[m][esfi[m][i]], *q = &esf[m][esfi[m][i + 2]]; float X = (a->x + q->x) / 2, Y = (a->y + q->y) / 2, Z = (a->z + q->z) / 2; if (X * cf.x + Y * cf.y + Z * cf.z > 0.985f - 0.02f) { memcpy(ix + ni, esfi[m] + i, 12); ni += 6; } }
    plat_tex(&mv, esf[m], ix, ni, tp[c], rgbaf(tenue, tenue, tenue, 1)); if (c == LUMBRE) return;
    double alt = D - R;
    if (c == BRISA && alt > 9000) { M4 n = w; for (int i = 0; i < 11; i++) if (i % 4 < 3) n.m[i] *= 1.012f; n = m4mul(n, cam->vp); plat_tex(&n, esf[m], ix, ni, tnubes, rgbaf(1, 1, 1, clampf((alt - 9000) / 20000, 0, 1))); }
    VC *v = plat_cuadro(esfv[m] * sizeof(VC)); if (!v) return; V3 sf = rotz(sol, -g); float at = b->atm > 0 ? clampf(b->rho0 * 3, 0.4f, 1) : 0; const float *ci = b->cielo;
    for (int i = 0; i < esfv[m]; i++) {
        const VT *q = &esf[m][i]; float d = q->x * sf.x + q->y * sf.y + q->z * sf.z, lz = suave(-0.12f, 0.35f, d), no = 0.97f * (1 - lz), hz = 0;
        if (at > 0) { float ex = cf.x - q->x, ey = cf.y - q->y, ez = cf.z - q->z, l = 1 / sqrtf(ex * ex + ey * ey + ez * ez + 1e-9f), co = (ex * q->x + ey * q->y + ez * q->z) * l; co = 1 - clampf(co, 0, 1); hz = at * (0.10f + 0.72f * co * co * co); }
        float a = 1 - (1 - no) * (1 - hz), e = a > 0.001f ? hz * lz / a : 0, cr = 0.25f * suave(0.25f, 0.0f, fabsf(d + 0.02f)) * at; v[i].x = q->x; v[i].y = q->y; v[i].z = q->z; v[i].c = rgbaf(ci[0] * e + cr * .5f, ci[1] * e + cr * .2f, ci[2] * e, a);
    }
    (void)U; plat_color(&mv, v, ix, ni);
    /* halo del borde */
    if (b->atm > 0 && D > R * 1.0005) {
        double ce = 1 - R * R / (D * D), rr = R * sqrt(ce); V3 u = norm(cross(P, fabs(P.z) < D * .9 ? v3(0, 0, 1) : v3(1, 0, 0))), q = norm(cross(P, u)), o = mul(P, ce * k); int N = m ? 72 : 36; VC *h = plat_cuadro(N * 12 * sizeof(VC)); if (!h) return; int n = 0; double g0 = (b->atm * 0.35), g1 = b->atm * 1.05;
        for (int i = 0; i < N; i++) { VC e[2][3]; for (int j = 0; j < 2; j++) { double a = 2 * M_PI * (i + j) / N; V3 d = add(mul(u, cos(a)), mul(q, sin(a))); float lz = suave(-0.25f, 0.35f, dot(norm(mad(mul(P, -R * R / (D * D) * 1.0), d, rr)), sol)) * at; for (int l = 0; l < 3; l++) { V3 p = mad(o, d, (rr + (l == 0 ? -R * 0.002 : l == 1 ? g0 : g1)) * k); VC z = {p.x, p.y, p.z, rgbaf(ci[0] * .8f + .2f, ci[1] * .8f + .2f, ci[2] * .8f + .2f, lz * (l == 0 ? 0.85f : l == 1 ? 0.30f : 0))}; e[j][l] = z; } }
            for (int l = 0; l < 2; l++) { h[n++] = e[0][l]; h[n++] = e[1][l]; h[n++] = e[1][l + 1]; h[n++] = e[0][l]; h[n++] = e[1][l + 1]; h[n++] = e[0][l + 1]; } }
        plat_color(&cam->vp, h, NULL, n);
    }
}
static void anillos(const Cam *cam, V3 P, V3 sol, int delante)
{
    double D = len(P), k = 1000 / D, R = cuerpos[VENDAVAL].radio; V3 e1 = norm(v3(1, 0, 0.18)), e2 = norm(cross(v3(-0.18, 0, 1), e1)); static const float rr[7] = {1.35f, 1.5f, 1.72f, 1.78f, 1.95f, 2.15f, 2.3f}, al[7] = {0, .55f, .75f, .15f, .6f, .35f, 0}; int N = 72; VC *v = plat_cuadro(N * 36 * sizeof(VC)); if (!v) return; int n = 0;
    for (int i = 0; i < N; i++) { double a = 2 * M_PI * i / N, b = 2 * M_PI * (i + 1) / N; V3 d0 = add(mul(e1, cos(a)), mul(e2, sin(a))), d1 = add(mul(e1, cos(b)), mul(e2, sin(b))); int cerca = dot(d0, P) < 0; if (cerca != delante) continue; float so = dot(d0, sol) < -0.55f ? 0.25f : 1;
        for (int j = 0; j < 6; j++) { V3 p[4] = {mad(P, d0, R * rr[j]), mad(P, d1, R * rr[j]), mad(P, d1, R * rr[j + 1]), mad(P, d0, R * rr[j + 1])}; VC q[4]; for (int l = 0; l < 4; l++) { V3 z = mul(p[l], k); VC w = {z.x, z.y, z.z, rgbaf(.86f * so, .74f * so, .58f * so, al[l < 2 ? j : j + 1])}; q[l] = w; } v[n++] = q[0]; v[n++] = q[1]; v[n++] = q[2]; v[n++] = q[0]; v[n++] = q[2]; v[n++] = q[3]; } }
    plat_color(&cam->vp, v, NULL, n);
}
/* Fondo completo visto desde pos (relativa al cuerpo c). */
static void fondo(const Cam *lej, int c, V3 pos, double t, V3 sol, int con_cuerpo)
{
    const Cuerpo *b = &cuerpos[c]; double alt = len(pos) - b->radio; V3 up = norm(pos); plat_estado(0, 0, 0);
    float dens = dens_cam(c, alt), dia = suave(-0.14f, 0.12f, dot(up, sol)); if (dens * dia < 0.93f) plat_color(&lej->vp, estrellas, NULL, nestrellas * 3);
    V3 yo = add(cuerpo_abs(c, t), pos), P = mul(yo, -1); double ds = len(P); float ra = (float)(cuerpos[LUMBRE].radio / ds);
    if (c != LUMBRE) { V3 d = norm(P); brillo(lej, d, fmaxf(ra * 1.5f, 0.012f), fmaxf(ra * 24, 0.17f), 0xffe8faffu, 0xffc8f0ffu, 0x0040a0ffu); }
    for (int i = 1; i < NCUERPOS; i++) if (i != c && (cuerpos[i].padre == 0 || cuerpos[i].padre == c || i == cuerpos[c].padre || cuerpos[i].padre == cuerpos[c].padre)) { V3 q = sub(cuerpo_abs(i, t), yo); if (i == VENDAVAL && cuerpos[i].radio / len(q) * lej->f > 3) anillos(lej, q, sol, 0); planeta(lej, i, q, t, norm(mul(cuerpo_abs(i, t), -1)), 0, 1); if (i == VENDAVAL && cuerpos[i].radio / len(q) * lej->f > 3) anillos(lej, q, sol, 1); }
    if (dens > 0.004f) { /* bóveda */
        enum { A = 26, E = 12 }; VC *v = plat_cuadro((A + 1) * (E + 1) * sizeof(VC)); u16 *ix = plat_cuadro(A * E * 12); if (!v || !ix) return; V3 e1 = norm(cross(v3(0, 0.01, 1), up)), e2 = cross(up, e1); float ho[3]; color_hor(c, dia, ho); float oc = suave(0.42f, 0.0f, fabsf((float)dot(up, sol) + 0.02f)); V3 sh = norm(sub(sol, mul(up, dot(sol, up))));
        for (int j = 0; j <= E; j++) { double el = j == 0 ? -1.2 : j == 1 ? -0.22 : M_PI / 2 * pow((j - 2) / (double)(E - 2), 1.6); float h = 1 - suave(0, 1.1f, (float)el); h *= h; for (int i = 0; i <= A; i++) { double a = 2 * M_PI * i / A; V3 d = add(mul(add(mul(e1, cos(a)), mul(e2, sin(a))), cos(el)), mul(up, sin(el))); float s = fmaxf(0, (float)dot(norm(sub(d, mul(up, dot(d, up)))), sh)), na = oc * h * (0.25f + 0.75f * s * s * s), o[3];
            for (int m = 0; m < 3; m++) o[m] = b->cielo[m] * 0.72f * (0.03f + 0.97f * dia) * (1 - h) + ho[m] * h; o[0] += (0.98f - o[0]) * na * .85f; o[1] += (0.52f - o[1]) * na * .75f; o[2] += (0.30f - o[2]) * na * .6f; V3 p = mul(d, 300); float al = clampf(dens * (1.15f + h * 2.2f), 0, 1) * clampf(0.25f + dia + na, 0, 1); VC w = {p.x, p.y, p.z, rgbaf(o[0], o[1], o[2], al)}; v[j * (A + 1) + i] = w; } }
        int n = 0; for (int j = 0; j < E; j++) for (int i = 0; i < A; i++) { int q = j * (A + 1) + i; u16 z[6] = {q, q + 1, q + A + 2, q, q + A + 2, q + A + 1}; memcpy(ix + n, z, 12); n += 6; } plat_color(&lej->vp, v, ix, n);
        if (c != LUMBRE && dia > 0) { float k = dens * dia; brillo(lej, sol, 0.014f, 0.10f, rgbaf(1, .98f, .9f, k), rgbaf(1, .9f, .7f, k * .6f), 0); }
    }
    if (con_cuerpo && c != LUMBRE) { P = mul(pos, -1); if (c == VENDAVAL) anillos(lej, P, sol, 0); planeta(lej, c, P, t, sol, 1, 1); if (c == VENDAVAL) anillos(lej, P, sol, 1); }
    if (c == LUMBRE) { planeta(lej, 0, P, t, sol, 1, 1); brillo(lej, norm(P), ra, ra * 3, 0x20a0e0ffu, 0xa060c0ffu, 0); }
}
static void terreno(const Cam *cer, int c, V3 pos, double t, V3 sol, int precarga)
{
    if (c == LUMBRE || c == VENDAVAL) return;
    Ter T; memset(&T, 0, sizeof T); double g = cuerpo_giro(c, t); T.c = c; T.cam = rotz(pos, -g); T.sol = rotz(sol, -g); T.k = cer; T.alt = len(pos) - cuerpos[c].radio; M4 r = {{cos(g), sin(g), 0, 0, -sin(g), cos(g), 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}}; T.rot = r;
    T.dia = suave(-0.14f, 0.12f, dot(norm(pos), sol)); T.dens = dens_cam(c, T.alt * 0.5); color_hor(c, T.dia, T.nc); for (int i = 0; i < 3; i++) T.nc[i] *= 255; T.maxd = 0; while (cuerpos[c].radio * M_PI / 2 / (1 << T.maxd) / (TN - 1) > 6) T.maxd++;
    cupo_crear = precarga ? 170 : 3; cupo_luz = precarga ? 200 : 14; plat_estado(1, 1, 0); for (int f = 0; f < 6; f++) ter_nodo(&T, f, 0, 0, 0);
}

/* --- naves --- */
static int mod[NPIEZAS], mpata, msolar, mcampana, listos;
static void preparar(void) { if (listos) return; for (int i = 0; i < NPIEZAS; i++) mod[i] = modelo(piezas[i].id); mpata = modelo("pata_abierta"); msolar = modelo("solar_abierto"); mcampana = modelo("para_abierto"); listos = 1; }
static float osc(u32 k) { return sinf(cuadro * 1.7f + k * 2.1f) * 0.5f + sinf(cuadro * 0.93f + k) * 0.5f; }
static void llama(const Cam *cam, const M4 *w, float x, float y, float z, float r, float lar, float vac, u32 k, int solido, int nuclear)
{
    enum { N = 12, A = 6 }; VC *v = plat_cuadro(N * A * 6 * 2 * sizeof(VC)); if (!v) return; int n = 0; lar *= 1 + 0.07f * osc(k);
    for (int capa = 0; capa < 2; capa++) { float R = r * (capa ? 0.55f : 1), L = lar * (capa ? 0.55f : 1), ab = capa ? 0.25f * vac : vac;
        for (int j = 0; j < A; j++) { float t0 = (float)j / A, t1 = (float)(j + 1) / A, r0 = R * (1 + ab * 2.6f * sqrtf(t0) - (1 - vac) * t0 * 0.8f), r1 = R * (1 + ab * 2.6f * sqrtf(t1) - (1 - vac) * t1 * 0.8f), a0 = (1 - t0) * (1 - t0) * (capa ? 0.9f : 0.5f) * (1 - vac * 0.55f), a1 = (1 - t1) * (1 - t1) * (capa ? 0.9f : 0.5f) * (1 - vac * 0.55f);
            u32 q0, q1; if (nuclear) q0 = rgbaf(.55f, .75f, 1, a0), q1 = rgbaf(.45f, .5f, 1, a1); else if (solido) q0 = rgbaf(1, .8f - t0 * .3f, .45f - .3f * t0, a0), q1 = rgbaf(1, .8f - t1 * .3f, .45f - .3f * t1, a1); else q0 = rgbaf(1, .74f - t0 * .3f + vac * .1f, .42f + vac * .4f, a0), q1 = rgbaf(1, .74f - t1 * .4f + vac * .1f, .36f + vac * .4f, a1);
            for (int i = 0; i < N; i++) { float a = 2 * M_PI * i / N, b = 2 * M_PI * (i + 1) / N; VC p[4] = {{x + r0 * cosf(a), y + r0 * sinf(a), z - L * t0, q0}, {x + r0 * cosf(b), y + r0 * sinf(b), z - L * t0, q0}, {x + r1 * cosf(b), y + r1 * sinf(b), z - L * t1, q1}, {x + r1 * cosf(a), y + r1 * sinf(a), z - L * t1, q1}}; v[n++] = p[0]; v[n++] = p[1]; v[n++] = p[2]; v[n++] = p[0]; v[n++] = p[2]; v[n++] = p[3]; } } }
    M4 m = m4mul(*w, cam->vp); plat_estado(1, 0, 1); plat_color(&m, v, NULL, n); plat_estado(1, 1, 0);
}
static M4 mueve(const M4 *w, float x, float y, float z) { M4 r = *w; for (int i = 0; i < 3; i++) r.m[12 + i] += x * w->m[i] + y * w->m[4 + i] + z * w->m[8 + i]; return r; }
static M4 gira(const M4 *w, float a) { M4 r = *w; float c = cosf(a), s = sinf(a); for (int i = 0; i < 3; i++) { r.m[i] = w->m[i] * c + w->m[4 + i] * s; r.m[4 + i] = -w->m[i] * s + w->m[4 + i] * c; } return r; }
static float cal(const Hueco *h) { return clampf((h->temp - 650) / 900, 0, 0.75f); }
static void hueco_dib(const Hueco *h, const M4 *w, const Cam *c, Luz l, int patas, int solares, int solo_lat, int base_lat)
{
    const Pieza *p = &piezas[h->p]; l.emite = cal(h); if (!solo_lat) modelo_dib(mod[h->p], w, c, &l);
    for (int k = 0; k < 2; k++) if (h->lat[k]) { int q = h->lat[k] - 1, m = q == P_PATA && patas ? mpata : q == P_SOLAR && solares ? msolar : mod[q]; for (int i = 0; i < h->nlat[k]; i++) { float a = 2 * M_PI * i / h->nlat[k] + (k ? 0.55f : 0); M4 z = gira(w, a); z = mueve(&z, solo_lat ? 0 : (p->db + p->dt) / 4, 0, solo_lat && base_lat ? 0 : p->alto / 2); modelo_dib(m, &z, c, &l); } }
}
void nave_dib(const Nave *v, V3 pos, Q q, const Cam *c, Luz l, float gas, int patas, int solares, float semi, float aire, int resalta)
{
    preparar(); float com; nave_masa(v, &com, NULL, NULL); M4 w = m4q(q, pos); w = mueve(&w, 0, 0, -com); float z = 0, top = 0; int a = seg_inicio(v), u = v->n - 1;
    for (int i = u; i >= 0; i--) { M4 m = mueve(&w, 0, 0, z); Luz k = l; if (i == resalta) { k.amb += 0.35f + 0.12f * sinf(cuadro * 0.12f); } hueco_dib(&v->h[i], &m, c, k, patas, solares, 0, 0); z += piezas[v->h[i].p].alto; if (v->h[i].est & (E_ABIERTO | E_LABIERTO) && semi > 0) top = z; }
    if (top > 0) { M4 m = mueve(&w, 0, 0, top); float s = 0.25f + 0.75f * sqrtf(semi), e = 1.5f; for (int i = 0; i < 8; i++) m.m[i] *= e * s * (semi < 0.1f ? 0.55f : 1); for (int i = 8; i < 11; i++) m.m[i] *= e; modelo_dib(mcampana, &m, c, &l); }
    if (gas < 0) return;
    float vac = 1 - aire; if (u >= 0 && v->h[u].est & E_ENC && es_motor_activo(v, u)) {
        const Pieza *p = &piezas[v->h[u].p]; int s = p->marcas & F_SOLIDO; float g = s ? 1 : gas, comb = 0; for (int i = a; i <= u; i++) comb += v->h[i].comb;
        static const struct { u8 p; float r; } bo[] = {{P_YUNQUE, .5f}, {P_CHISPA, .58f}, {P_COLIBRI, .34f}, {P_ATOMO, .46f}, {P_TITAN, .8f}, {P_COMETA, 1.05f}, {P_PETARDO, .42f}, {P_TRUENO, .42f}}; float r = .5f; for (int i = 0; i < LEN(bo); i++) if (bo[i].p == v->h[u].p) r = bo[i].r;
        if (g > 0.01f && (s ? v->h[u].comb : comb) > 0) { float L = r * (9 + 9 * g) * (s ? 1.5f : 1); if (v->h[u].p == P_TITAN) for (int i = 0; i < 3; i++) llama(c, &w, .62f * cosf(i * 2.094f), .62f * sinf(i * 2.094f), 0.05f, .5f, L * .9f, vac, i, 0, 0); else llama(c, &w, 0, 0, 0.05f, r * .92f, L, vac, 1, s, p->marcas & F_NUCLEAR); }
    }
    z = 0; for (int i = u; i >= a; i--) { const Pieza *p = &piezas[v->h[i].p]; if (v->h[i].est & E_LENC && v->h[i].lcomb > 0) { const Pieza *q2 = &piezas[v->h[i].lat[0] - 1]; int s = q2->marcas & F_SOLIDO; if (s || gas > .01f) for (int k = 0; k < v->h[i].nlat[0]; k++) { float an = 2 * M_PI * k / v->h[i].nlat[0], d = p->db / 2 + q2->db / 2 + .06f; llama(c, &w, d * cosf(an), d * sinf(an), z + p->alto / 2 - q2->alto / 2, q2->db * .34f, q2->db * (s ? 9 : 7), vac, i * 4 + k, s, 0); } } z += p->alto; }
}

/* --- partículas y restos --- */
static void nueva(V3 p, V3 v, float vida, float t0, float t1, u32 c0, u32 c1, int suma) { Part *q = &part[npart++ % LEN(part)]; q->p = p; q->v = v; q->edad = 0; q->vida = vida; q->t0 = t0; q->t1 = t1; memcpy(q->c0, &c0, 4); memcpy(q->c1, &c1, 4); q->suma = suma; }
static V3 aire_v(int c, V3 r) { double w = cuerpos[c].giro; return v3(-w * r.y, w * r.x, 0); }
static V3 azv(float s) { return v3((azarf(&sem) - .5f) * s, (azarf(&sem) - .5f) * s, (azarf(&sem) - .5f) * s); }
static void explosion(V3 p, V3 v, float e) { for (int i = 0; i < 16; i++) nueva(add(p, azv(e)), add(v, azv(14 * e)), .5f + azarf(&sem) * .7f, e * .6f, e * 3.2f, 0xff80e0ffu, 0x002040e0u, 1); for (int i = 0; i < 12; i++) nueva(add(p, azv(e * 2)), add(v, azv(8 * e)), 1.4f + azarf(&sem) * 1.6f, e, e * 5, 0xc0404448u, 0x00505458u, 0); }
void escena_reiniciar(void) { memset(part, 0, sizeof part); memset(restos, 0, sizeof restos); sacudida = 0; }
void escena_eventos(const Barco *b, double t)
{
    (void)t; for (int i = 0; i < neventos; i++) { Evento *e = &eventos[i];
        if (e->tipo == EV_EXPLOTA) { explosion(e->pos, e->vel, piezas[e->h.p].db * .9f); sacudida = 1; }
        if (e->tipo == EV_SEPARA) { Resto *r = &restos[0]; for (int k = 0; k < LEN(restos); k++) { if (!restos[k].usado) { r = &restos[k]; break; } if (restos[k].edad > r->edad) r = &restos[k]; } memset(r, 0, sizeof *r); r->usado = 1; r->lat = e->lat; r->cuerpo = b->cuerpo; r->h = e->h; r->p = e->pos; r->v = e->vel; r->q = e->q; r->w = azv(0.35f); if (e->lat) r->v = add(r->v, azv(3)); for (int k = 0; k < 3; k++) nueva(add(e->pos, azv(1.5f)), add(e->vel, azv(5)), .6f, .4f, 2, 0x90d0d4d8u, 0x00c0c4c8u, 0); }
        if (e->tipo == EV_AGUA) for (int k = 0; k < 14; k++) nueva(add(e->pos, azv(3)), add(mad(e->vel, norm(e->pos), 4 + 5 * azarf(&sem)), azv(6)), 1.2f, .5f, 2.4f, 0xb0fff4e8u, 0x00fff4e8u, 0);
    }
}
void escena_simular(const Barco *b, double t, float dt)
{
    int c = b->cuerpo; double mu = cuerpos[c].mu; sacudida = fmaxf(0, sacudida - dt * 1.4f);
    for (int i = 0; i < LEN(part); i++) { Part *p = &part[i]; if (p->vida <= 0) continue; p->edad += dt; if (p->edad > p->vida) { p->vida = 0; continue; } p->p = mad(p->p, p->v, dt); double rho = densidad(c, len(p->p) - cuerpos[c].radio); if (rho > 0) p->v = lerp3(p->v, aire_v(c, p->p), clampd(rho * 2.2 * dt, 0, 1)); else p->v = mad(p->v, norm(p->p), -mu / dot(p->p, p->p) * dt); }
    for (int i = 0; i < LEN(restos); i++) { Resto *r = &restos[i]; if (!r->usado) continue; r->edad += dt; if (r->cuerpo != c || r->edad > 90 || len(sub(r->p, b->r)) > 6000) { r->usado = 0; continue; }
        double R = len(r->p), rho = densidad(c, R - cuerpos[c].radio); V3 va = sub(r->v, aire_v(c, r->p)); const Pieza *p = &piezas[r->lat ? r->h.lat[0] - 1 : r->h.p]; double m = p->masa + (r->lat ? r->h.lcomb : r->h.comb) + .02; r->v = mad(r->v, r->p, -mu / (R * R * R) * dt); r->v = mad(r->v, va, -fmin(.5 * rho * len(va) * p->db * p->alto * .9 / m / 1000 * dt, .5)); r->p = mad(r->p, r->v, dt); Q d = {0, r->w.x * dt / 2, r->w.y * dt / 2, r->w.z * dt / 2}; d = qmul(r->q, d); r->q.w += d.w; r->q.x += d.x; r->q.y += d.y; r->q.z += d.z; r->q = qnorm(r->q);
        if (R - cuerpos[c].radio < 9000 && R < cuerpos[c].radio + suelo(c, a_fijo(c, norm(r->p), t))) { explosion(r->p, aire_v(c, r->p), p->db); r->usado = 0; } }
    /* humo del motor */
    double alt = len(b->r) - cuerpos[c].radio, rho = densidad(c, alt); if (b->estado != S_PERDIDA && b->empuje > 0 && b->v.n) {
        V3 eje = qrot(b->q, v3(0, 0, 1)); float com; nave_masa(&b->v, &com, NULL, NULL); V3 bp = mad(b->r, eje, -com - 2.5); int a = seg_inicio(&b->v), sol = piezas[b->v.h[b->v.n - 1].p].marcas & F_SOLIDO; for (int i = a; i < b->v.n; i++) if (b->v.h[i].est & E_LENC && b->v.h[i].lcomb > 0) sol = 1; double agl = alt - suelo(c, a_fijo(c, norm(b->r), t)); static float ac;
        float e = clampf(sqrtf(b->empuje / 200), .4f, 2.2f); ac += dt * (rho > .02 ? (sol ? 34 : 15) : 0); while (ac > 1) { ac -= 1; float k = clampf(rho * 1.4f, .15f, .8f) * (sol ? .75f : .32f); nueva(add(mad(bp, eje, -6 * e * azarf(&sem)), azv(e)), add(mad(b->vel, eje, -32), azv(5)), sol ? 2.6f : 1.5f, e, e * (sol ? 6 : 4), rgbaf(.93f, .90f, .87f, k), rgbaf(.8f, .8f, .82f, 0), 0); }
        static float pol; if (agl < 45 && agl > -5) { V3 up = norm(b->r); pol += dt * 45; while (pol > 1) { pol -= 1; V3 d = azv(2); d = norm(sub(d, mul(up, dot(d, up)))); V3 s = mul(up, cuerpos[c].radio + alt - agl + .8); nueva(add(s, mul(d, 2 + 3 * azarf(&sem))), add(add(aire_v(c, b->r), mul(d, 16 + 16 * azarf(&sem))), mul(up, 2 + 2 * azarf(&sem))), rho > 0 ? 3.0f : 1.6f, 1.2f * e, 6 * e, rho > .3 ? 0xa8d4dce4u : 0x9080909cu, 0x00c0c8d0u, 0); } } }
    /* estela de reentrada */
    double vs = len(barco_vsup(b)); if (rho > 1e-5 && vs > 1100 && b->estado == S_VUELO) { float k = clampf(sqrt(rho) * pow(vs / 1000, 3) * .32, 0, 1); static float ar; ar += dt * 60 * k; V3 d = norm(barco_vsup(b)); while (ar > 1) { ar -= 1; nueva(add(mad(b->r, d, 1.2), azv(1.8f)), add(mad(b->vel, d, -90), azv(12)), .38f, .9f, .35f, rgbaf(1, .62f, .30f, .55f * k), rgbaf(1, .25f, .15f, 0), 1); } }
}
static void particulas(const Cam *c, V3 pos, float dia)
{
    for (int s = 0; s < 2; s++) { VC *v = plat_cuadro(LEN(part) * 18 * sizeof(VC)); if (!v) return; int n = 0;
        for (int i = 0; i < LEN(part); i++) { Part *p = &part[i]; if (p->vida <= 0 || p->suma != s) continue; V3 r = sub(p->p, pos); if (dot(r, c->at) > 0 || len(r) > 9000) continue; float t = p->edad / p->vida, R = p->t0 + (p->t1 - p->t0) * sqrtf(t), k[4]; for (int j = 0; j < 4; j++) k[j] = (p->c0[j] + (p->c1[j] - p->c0[j]) * t) / 255; if (!s) for (int j = 0; j < 3; j++) k[j] *= .18f + .82f * dia; u32 a = rgbaf(k[0], k[1], k[2], k[3]), b = a & 0xffffff;
            VC o = {r.x, r.y, r.z, a}; for (int j = 0; j < 6; j++) { v[n++] = o; for (int l = 0; l < 2; l++) { float an = 1.0472f * (j + l) + i; V3 q = add(r, add(mul(c->d, cosf(an) * R), mul(c->ar, sinf(an) * R))); VC w = {q.x, q.y, q.z, b}; v[n++] = w; } } }
        plat_estado(1, 0, s); plat_color(&c->vp, v, NULL, n); }
    plat_estado(1, 1, 0);
}

/* --- centro espacial --- */
static const struct { const char *id; float e, n, g; } edif[] = {{"plataforma", 0, 0, 0}, {"hangar", -330, 40, 0}, {"centro_investigacion", -300, -190, .5f}, {"seguimiento", -180, 210, -.4f}, {"control", -150, -170, 1.2f}};
static void base_dib(const Cam *c, V3 pos, double t, Luz l)
{
    static int me[5], ma[2], mr, ok; if (!ok) { for (int i = 0; i < 5; i++) me[i] = modelo(edif[i].id); ma[0] = modelo("arbol_1"); ma[1] = modelo("arbol_2"); mr = modelo("roca"); ok = 1; }
    V3 up = a_inercial(BRISA, base_dir, t), es = v3(-up.y, up.x, 0), no = v3(0, 0, 1); double R = cuerpos[BRISA].radio + BASE_H_M; V3 o = sub(mul(up, R), pos); if (len(o) > 16000) return;
    #define SITIO(e, n, g, m) do { double _e = (e), _n = (n), _c = cos(g), _s = sin(g); V3 _x = add(mul(es, _c), mul(no, _s)), _y = add(mul(es, -_s), mul(no, _c)); m = m4ejes(_x, _y, up, add(o, add(add(mul(es, _e), mul(no, _n)), mul(up, -(_e * _e + _n * _n) / 2 / R)))); } while (0)
    M4 m; for (int i = 0; i < 5; i++) { SITIO(edif[i].e, edif[i].n, edif[i].g, m); modelo_dib(me[i], &m, c, &l); }
    /* camino hasta la rampa y pistas */
    VC *v = plat_cuadro(24 * sizeof(VC)); if (v) { static const float q[4][4] = {{-300, -7, -12, 7}, {-160, -160, -146, 200}, {-300, -160, -286, 60}, {-900, 330, 300, 366}}; int n = 0; float k = (l.amb + l.luz * .7f); u32 cc = rgbaf(.40f * k, .39f * k, .37f * k, 1); for (int i = 0; i < 4; i++) { V3 p[4]; for (int j = 0; j < 4; j++) { double e = q[i][j == 1 || j == 2 ? 2 : 0], f = q[i][j > 1 ? 3 : 1]; p[j] = add(o, add(add(mul(es, e), mul(no, f)), mul(up, .35 - (e * e + f * f) / 2 / R))); } static const u8 z[6] = {0, 1, 2, 0, 2, 3}; for (int j = 0; j < 6; j++) { VC w = {p[z[j]].x, p[z[j]].y, p[z[j]].z, cc}; v[n++] = w; } } plat_color(&c->vp, v, NULL, n); }
    if (len(o) < 2600) { u32 s = 99; for (int i = 0; i < 110; i++) { double a = azarf(&s) * 6.283, d = 130 + 640 * sqrt(azarf(&s)), e = cos(a) * d - 130, n = sin(a) * d; int tipo = azar(&s) % 7; float es_ = .7f + azarf(&s) * .7f; if ((fabs(n) < 24 && e < 0) || (n > 310 && n < 385) || hypot(e, n) < 90) continue; int choca = 0; for (int j = 1; j < 5; j++) if (hypot(e - edif[j].e, n - edif[j].n) < 62) choca = 1; if (choca) continue; SITIO(e, n, a * 7, m); m = m4escala(m, es_); modelo_dib(tipo == 0 ? mr : ma[tipo & 1], &m, c, &l); } }
}

static Luz luz_de(int c, V3 r, V3 sol) { Luz l; memset(&l, 0, sizeof l); l.sol = sol; l.luz = luz_en(c, r, sol); double alt = len(r) - cuerpos[c].radio; float d = dens_cam(c, alt), dia = suave(-.14f, .12f, dot(norm(r), sol)); l.amb = .13f + .27f * d * dia + (alt < cuerpos[c].radio * .3 ? .07f * dia : 0); l.luz *= .95f; return l; }
void escena_vuelo(const Barco *b, double t, Vista *vi, int precarga)
{
    cuadro += 1; preparar(); V3 up = norm(b->r), sol = dir_sol(b->cuerpo, b->r, t), es = norm(cross(v3(0, 0, 1), up)), no = cross(up, es);
    V3 h = add(mul(es, cos(vi->giro)), mul(no, sin(vi->giro))), mira = norm(add(mul(h, cos(vi->alza)), mul(up, -sin(vi->alza)))); if (sacudida > 0) mira = norm(add(mira, azv(.018f * sacudida)));
    V3 pos = mad(b->r, mira, -vi->dist); const Cuerpo *k = &cuerpos[b->cuerpo]; double alt = len(pos) - k->radio; if (alt < 9000) { double s = suelo(b->cuerpo, a_fijo(b->cuerpo, norm(pos), t)) + 1.8; if (alt < s) { pos = mul(norm(pos), k->radio + s); alt = s; mira = norm(sub(b->r, pos)); } }
    float ce = clampf(vi->dist * .06f, .3f, 40); Cam lej = camara(pos, mira, up, .95f, .05f, 5000), cer = camara(pos, mira, up, .95f, ce, 260000);
    int cerca = alt < 45000 && b->cuerpo != LUMBRE && b->cuerpo != VENDAVAL; fondo(&lej, b->cuerpo, pos, t, sol, !cerca); if (cerca) terreno(&cer, b->cuerpo, pos, t, sol, precarga); else plat_estado(1, 1, 0);
    Luz l = luz_de(b->cuerpo, b->r, sol); if (b->cuerpo == BRISA && alt < 12000) base_dib(&cer, pos, t, l);
    if (b->estado != S_PERDIDA) nave_dib(&b->v, sub(b->r, pos), b->q, &cer, l, b->empuje > 0 ? b->gas : 0, b->patas, b->solares, b->semi, clampf(densidad(b->cuerpo, len(b->r) - k->radio) / 1.225f, 0, 1), -1);
    for (int i = 0; i < NFLOTA; i++) if (pa.flota[i].usada && pa.flota[i].cuerpo == b->cuerpo) { Barco *o = &pa.flota[i]; if (o->estado == S_POSADA) barco_posado(o, t); V3 d = sub(o->r, pos); if (len(d) < 12000) nave_dib(&o->v, d, o->q, &cer, l, -1, o->patas, o->solares, 0, 0, -1); }
    for (int i = 0; i < LEN(restos); i++) if (restos[i].usado) { Resto *r = &restos[i]; M4 m = m4q(r->q, sub(r->p, pos)); hueco_dib(&r->h, &m, &cer, l, 0, 0, r->lat, 1); }
    particulas(&cer, pos, clampf(l.luz + l.amb, 0, 1)); plat_estado(0, 0, 0);
    /* Solo los ocupantes de la nave activa, nunca los de las sondas. */
    int a_bordo = 0;
    for (int j = 0; j < LEN(b->piloto); j++) if (b->piloto[j] && b->piloto[j] <= NPILOTOS) a_bordo++;
    if (b->estado != S_PERDIDA) for (int j = 0; j < LEN(b->piloto); j++) {
        int id = b->piloto[j];
        if (!id || id > NPILOTOS) continue;
        float x = ANCHO - 8 - 80 * a_bordo--, y = ALTO - 135;
        rectv(x, y, 76, 96, PANEL2, PANEL);
        piloto_dib(id, x + 1, y + 1, 74, -.14f);
        texto(T_PEQ, x + 38, y + 73, CREMA_, CEN, "%s", pa.pil[id - 1].nombre);
    }
}
void escena_base(double t, float fase, int foco)
{
    cuadro += 1; preparar(); static float fe = -160, fn = 0, fd = 420; float te = foco < 0 ? -170 : edif[foco].e, tn = foco < 0 ? 0 : edif[foco].n, td = foco < 0 ? 430 : foco == 0 ? 95 : 130; fe += (te - fe) * .06f; fn += (tn - fn) * .06f; fd += (td - fd) * .06f;
    V3 up = a_inercial(BRISA, base_dir, t), es = v3(-up.y, up.x, 0), no = v3(0, 0, 1), sol = dir_sol(BRISA, mul(up, cuerpos[BRISA].radio), t); double R = cuerpos[BRISA].radio + BASE_H_M; V3 obj = add(mul(up, R + 14), add(mul(es, fe), mul(no, fn))); float g = .55f + .14f * sinf(fase * .11f); V3 mira = norm(add(add(mul(es, cosf(g) * .95f), mul(no, sinf(g) * .95f)), mul(up, -.27f))), pos = mad(obj, mira, -fd); pos = add(pos, mul(cross(mira, up), 0));
    pos = mad(pos, cross(mira, up), -fd * .20f); Cam lej = camara(pos, mira, up, .8f, .05f, 5000), cer = camara(pos, mira, up, .8f, 2, 200000); static int ya; fondo(&lej, BRISA, pos, t, sol, 0); terreno(&cer, BRISA, pos, t, sol, !ya); ya = 1; Luz l = luz_de(BRISA, pos, sol); base_dib(&cer, pos, t, l); plat_estado(0, 0, 0);
}
void escena_hangar(const Nave *v, float giro, float alza, float dist, float altu, int resalta)
{
    cuadro += 1; preparar(); d2_fin(); rectv(0, 0, ANCHO, ALTO, 0xff3c2c20u, 0xff20160fu); d2_fin();
    V3 mira = v3(-cos(giro) * cos(alza), -sin(giro) * cos(alza), -sin(alza)); double sala = fmax(30, dist + 8); /* las naves altas necesitan una sala mayor que la cámara */ Cam c0 = camara(v3(0, 0, 0), mira, v3(0, 0, 1), .8f, .2f, fmaxf(400, dist * 4)); V3 pos = add(v3(0, 0, altu), mul(mira, -dist)); pos = mad(pos, c0.d, dist * .02); Cam c = c0; c.pos = pos;
    plat_estado(1, 1, 0); /* suelo con rejilla y muros */
    VC *q = plat_cuadro(1200 * sizeof(VC)); int n = 0; if (q) {
        #define VV(X, Y, Z, C) do { VC w = {(float)((X) - pos.x), (float)((Y) - pos.y), (float)((Z) - pos.z), C}; q[n++] = w; } while (0)
        for (int i = 0; i < 24; i++) { double a = M_PI / 12 * i, b = M_PI / 12 * (i + 1), r = sala, al = sala * 1.55; u32 c1 = 0xff3a2d24u, c2 = 0xff2a1f17u, m1 = i % 6 == 0 ? 0xff5a463au : i & 1 ? 0xff352820u : 0xff392c23u, m2 = 0xff1c130du; VV(0, 0, 0, 0xff6e5a4cu); VV(r * cos(a), r * sin(a), 0, c1); VV(r * cos(b), r * sin(b), 0, c1); (void)c2; VV(r * cos(a), r * sin(a), 0, m1); VV(r * cos(b), r * sin(b), 0, m1); VV(r * cos(b), r * sin(b), al, m2); VV(r * cos(a), r * sin(a), 0, m1); VV(r * cos(b), r * sin(b), al, m2); VV(r * cos(a), r * sin(a), al, m2); }
        for (int k = 0; k < 2; k++) for (int i = 0; i < 48; i++) { double a = 2 * M_PI * i / 48, b = 2 * M_PI * (i + 1) / 48, r0 = k ? 8 : 3, r1 = r0 + (k ? .12 : .08); u32 cc = k ? 0xff4e6bf2u : 0xff8a7a6cu; VV(r0 * cos(a), r0 * sin(a), .02, cc); VV(r1 * cos(a), r1 * sin(a), .02, cc); VV(r1 * cos(b), r1 * sin(b), .02, cc); VV(r0 * cos(a), r0 * sin(a), .02, cc); VV(r1 * cos(b), r1 * sin(b), .02, cc); VV(r0 * cos(b), r0 * sin(b), .02, cc); }
        plat_color(&c.vp, q, NULL, n); }
    if (v->n) { Luz l; memset(&l, 0, sizeof l); l.sol = norm(add(add(mul(c.at, .55), mul(c.d, -.6)), v3(0, 0, .75))); l.luz = .82f; l.amb = .30f; float com; nave_masa(v, &com, NULL, NULL); Q id = {1, 0, 0, 0}; nave_dib(v, sub(v3(0, 0, com + .1), pos), id, &c, l, -1, 1, 0, 0, 1, resalta); }
    plat_estado(0, 0, 0);
}
void escena_planeta(int c, double t, float giro, float dist, float px)
{
    cuadro++; double g = cuerpo_giro(c, t) + giro; V3 up = v3(0, 0, 1), d = norm(v3(cos(g), sin(g), .28)), pos = mul(d, cuerpos[c].radio * dist), mira = norm(mul(pos, -1)); V3 der = norm(cross(mira, up)); mira = norm(mad(mira, der, -px)); Cam lej = camara(pos, mira, up, .8f, .05f, 5000); V3 sol = norm(add(add(mul(d, .45), mul(der, -.8)), v3(0, 0, .25)));
    plat_estado(0, 0, 0); plat_color(&lej.vp, estrellas, NULL, nestrellas * 3); planeta(&lej, c, mul(pos, -1), t, sol, 1, 1);
}
static void mini(const Nave *v, const Modelo *o, int piloto, float x, float y, float w, float h, float giro)
{
    d2_fin(); float al, an, lo = 0;
    if (v) { al = nave_alto(v); an = nave_ancho(v); }
    else {
        lo = 1e9f;
        for (int i = 0; i < o->nv; i++) lo = fminf(lo, o->pos[i * 3 + 2]);
        al = o->alto - lo; an = o->radio * 2;
    }
    float a = piloto ? .09f : .32f, D = (al + an) * 2 + 2;
    float esc = fminf(h / (al + an * a), w / (an * 1.05f)), k = esc * 2 / ALTO, kx = esc * 2 / ANCHO;
    M4 vp = {{0}}; V3 mi = v3(-cosf(a), 0, -sinf(a)), at = mul(mi, -1), d = v3(0, 1, 0), ar = cross(at, d); Cam c; memset(&c, 0, sizeof c); c.at = at; c.d = d; c.ar = ar; c.f = 300; V3 lejos = mul(mi, D); /* la nave delante de la cámara, para que modelo_dib no la descarte */
    vp.m[0] = d.x * kx; vp.m[4] = d.y * kx; vp.m[8] = d.z * kx; vp.m[1] = ar.x * k; vp.m[5] = ar.y * k; vp.m[9] = ar.z * k; vp.m[2] = -at.x / (2 * D) * .2f; vp.m[6] = -at.y / (2 * D) * .2f; vp.m[10] = -at.z / (2 * D) * .2f; vp.m[12] = (x + w / 2) * 2 / ANCHO - 1; vp.m[13] = 1 - (y + h / 2) * 2 / ALTO; vp.m[14] = .2f; vp.m[15] = 1; c.vp = vp;
    Luz l; memset(&l, 0, sizeof l); l.sol = norm(v3(.6, -.55, .6)); l.luz = .85f; l.amb = .32f; plat_estado(1, 1, 0); Q q = qaxis(v3(0, 0, 1), giro);
    /* limpia la profundidad del recuadro con un fondo lejano */
    VC f[6]; VC *z = plat_cuadro(sizeof f); if (z) { float X0 = x, X1 = x + w, Y0 = y, Y1 = y + h; VC g[6] = {{X0, Y0, .45f, 0}, {X1, Y0, .45f, 0}, {X1, Y1, .45f, 0}, {X0, Y0, .45f, 0}, {X1, Y1, .45f, 0}, {X0, Y1, .45f, 0}}; memcpy(z, g, sizeof g); plat_estado(0, 1, 0); plat_color(&M2D, z, NULL, 6); plat_estado(1, 1, 0); }
    if (v) { float com; nave_masa(v, &com, NULL, NULL); nave_dib(v, add(lejos, v3(0, 0, com - al / 2)), q, &c, l, -1, 0, 0, 0, 1, -1); }
    else {
        if (piloto) { l.amb = .48f; l.luz = .72f; }
        M4 mm = m4q(q, add(lejos, v3(0, 0, -lo - al / 2)));
        malla_dib(o, &mm, &c, &l);
    }
    plat_estado(0, 0, 0);
}
void pieza_dib(int p, float x, float y, float t, float g) { preparar(); if (mod[p] >= 0) mini(NULL, &modelos[mod[p]], 0, x, y, t, t, g); }
void nave_mini(const Nave *v, float x, float y, float w, float h, float g) { preparar(); mini(v, NULL, 0, x, y, w, h, g); }

/* La plaza se conserva en la partida. Compartimos malla, normales e índices
   y solo calculamos los colores una vez por recluta (unos 4,5 KiB). */
void piloto_dib(int id, float x, float y, float tam, float giro)
{
    static const u8 tonos[][2][3] = { /* pelaje y distintivos */
        {{157,169,188},{ 97,223,162}}, {{180,106, 56},{255,161, 52}},
        {{ 92, 83,116},{122,215,255}}, {{105, 78, 64},{240,103,116}},
        {{244,190,103},{170,154,255}}, {{102,127,148},{255,207, 72}},
        {{175,117,127},{156,240,217}}, {{ 64, 61, 79},{193,140,246}},
        {{244,219,168},{ 91,171,251}}, {{169,144,122},{145,207, 97}}
    };
    static u8 *colores[LEN(tonos)];
    if (id < 1 || id > NPILOTOS) return;
    int claro = !(id & 1), m = modelo(claro ? "piloto_arena" : "piloto");
    if (m < 0) return;
    Modelo o = modelos[m];
    if (id > 2) {
        int s = (id - 3) % LEN(tonos);
        if (!colores[s]) {
            u8 *dest = malloc(o.nv * 4);
            if (!dest) return;
            memcpy(dest, o.alb, o.nv * 4);
            for (int i = 0; i < o.nv; i++) {
                u8 *a = dest + i * 4;
                int r = a[0], v = a[1], b = a[2];
                /* Identificar manchas y distintivos por tono, conservando la oclusión. */
                int pelo = claro ? r > 154 && v * 100 >= 72*r && v * 100 < 81*r && b * 100 < 59*r
                                 : r > 105 && v * 100 > 50*r && v * 100 < 58*r && b * 100 < 31*r;
                int marca = claro ? v > 95 && r * 2 < v && b > v * .90f
                                  : !pelo && r > 145 && v * 100 < 71*r && b * 100 < 28*r;
                if (!pelo && !marca) continue;
                float luz = marca ? (claro ? v / 170.f : r / 231.f) : r / (claro ? 231.f : 181.f);
                for (int j = 0; j < 3; j++) a[j] = fminf(255, tonos[s][marca][j] * luz);
            }
            colores[s] = dest;
        }
        o.alb = colores[s];
    }
    mini(NULL, &o, 1, x, y, tam, tam, giro);
}

/* --- instrumentos --- */
void esfera_actitud(const Barco *b, double t, float x, float y, float r)
{
    d2_fin(); disco(x, y, r + 7, 0xf0281a12u); arco(x, y, r + 3, r + 7, 0, 6.2832f, 0xff6a5648u); d2_fin();
    /* La esfera está fija al horizonte: +Z arriba local, +X norte. Se ve desde la nave. */
    V3 up = norm(b->r), no = norm(sub(v3(0, 0, 1), mul(up, up.z))), oe = cross(up, no); Q iq = qconj(b->q); V3 X = qrot(iq, no), Y = qrot(iq, oe), Z = qrot(iq, up);
    /* pantalla: derecha = +X de la nave, arriba = +Y, hacia el ojo = +Z (el morro) */
    M4 w = {{0}}; float kx = r * 2 / ANCHO, ky = r * 2 / ALTO; V3 e[3] = {X, Y, Z}; for (int i = 0; i < 3; i++) { w.m[i * 4] = e[i].x * kx; w.m[i * 4 + 1] = e[i].y * ky; w.m[i * 4 + 2] = -e[i].z * .1f; } w.m[12] = x * 2 / ANCHO - 1; w.m[13] = 1 - y * 2 / ALTO; w.m[14] = .3f; w.m[15] = 1;
    u16 *ix = plat_cuadro(esfn[0] * 2); if (!ix) return; int n = 0; for (int i = 0; i < esfn[0]; i += 6) { const VT *a = &esf[0][esfi[0][i]], *q = &esf[0][esfi[0][i + 2]]; if ((a->x + q->x) * X.z + (a->y + q->y) * Y.z + (a->z + q->z) * Z.z > -.12f) { memcpy(ix + n, esfi[0] + i, 12); n += 6; } } plat_tex(&w, esf[0], ix, n, tactitud, 0xffffffffu);
    V3 v = referencia_orbital(b) ? b->vel : barco_vsup(b);
    V3 p = norm(v), nn = barco_objetivo(b,t,SAS_NORMAL), ra = cross(p, nn), nd = b->nodo ? barco_objetivo(b, t, SAS_NODO) : p; struct { V3 d; int k; } mk[7] = {{p, 0}, {mul(p, -1), 1}, {nn, 2}, {mul(nn, -1), 3}, {ra, 4}, {mul(ra, -1), 5}, {nd, 6}};
    if (b->sas == SAS_OBJ || b->sas == SAS_OPOST) {
        V3 q = qrot(iq, barco_objetivo(b, t, b->sas));
        if (q.z > 0) marco(x + q.x*r - 6, y - q.y*r - 6, 12, 12, 2, TURQ_);
    }
    for (int i = len(v) > .6 ? 0 : 6; i < (b->nodo ? 7 : 6); i++) { V3 q = qrot(iq, mk[i].d); if (q.z < 0.02) continue; float a = x + q.x * r, c = y - q.y * r, s = r * .11f; u32 k = i < 2 ? 0xff50e0d8u : i < 4 ? 0xffe070d0u : i < 6 ? 0xfff0c860u : 0xff4e8cffu;
        if (i == 6) { tri2(a, c - s * 1.3f, a - s, c, a + s, c, k); tri2(a, c + s * 1.3f, a - s, c, a + s, c, k); disco(a, c, s * .4f, 0xff20140eu); continue; }
        if (i == 2) { linea(a - s, c + s * .7f, a, c - s, 2.4f, k); linea(a, c - s, a + s, c + s * .7f, 2.4f, k); linea(a - s, c + s * .7f, a + s, c + s * .7f, 2.4f, k); continue; } if (i == 3) { linea(a - s, c - s * .7f, a, c + s, 2.4f, k); linea(a, c + s, a + s, c - s * .7f, 2.4f, k); linea(a - s, c - s * .7f, a + s, c - s * .7f, 2.4f, k); continue; }
        arco(a, c, s * .75f, s * .75f + 2.4f, 0, 6.2832f, k); if (i == 0) { disco(a, c, 2, k); linea(a - s * 1.6f, c, a - s * .8f, c, 2.4f, k); linea(a + s * .8f, c, a + s * 1.6f, c, 2.4f, k); linea(a, c - s * 1.6f, a, c - s * .8f, 2.4f, k); } if (i == 1) { linea(a - s * .5f, c - s * .5f, a + s * .5f, c + s * .5f, 2.4f, k); linea(a + s * .5f, c - s * .5f, a - s * .5f, c + s * .5f, 2.4f, k); } if (i == 4) for (int j = 0; j < 4; j++) { float an = .785f + j * 1.571f; linea(a + cosf(an) * s * .8f, c + sinf(an) * s * .8f, a + cosf(an) * s * 1.5f, c + sinf(an) * s * 1.5f, 2.2f, k); } if (i == 5) disco(a, c, s * .35f, k); }
    linea(x - r * .34f, y, x - r * .13f, y, 3.4f, ORO_); linea(x + r * .13f, y, x + r * .34f, y, 3.4f, ORO_); linea(x - r * .13f, y, x, y + r * .10f, 3.4f, ORO_); linea(x, y + r * .10f, x + r * .13f, y, 3.4f, ORO_); disco(x, y, 2.4f, ORO_); d2_fin();
}

/* --- mapa --- */
static V3 foco_pos(const Barco *b, int f, double t) { return f < 0 ? add(cuerpo_abs(b->cuerpo, t), b->r) : cuerpo_abs(f, t); }
static V3 mp_cam; static Cam mc; static const Barco *mb; static double mt;
int mapa_punto(int cuerpo, V3 r, float *x, float *y)
{
    V3 p = sub(add(cuerpo_abs(cuerpo, mt), r), mp_cam);
    return proyecta(&mc, p, x, y) && *x >= 0 && *x < ANCHO && *y >= 0 && *y < ALTO;
}

/* La curva usa anomalía verdadera, no segundos equidistantes. Se refina
   cerca del dedo para poder arrastrar también en órbitas excéntricas. */
double mapa_instante(const Barco *b, double t, float x, float y, float margen)
{
    Tramo tr;
    if (!trayectoria(b->cuerpo, b->r, b->vel, t, &tr, 1)) return -1;
    Orbita *o = &tr.o;
    double inicio = orbita_tiempo(o, o->nu), mejor = -1, centro = o->nu;
    double paso = 2 * M_PI / 240, ang = centro;
    V3 origen = sub(cuerpo_abs(b->cuerpo, mt), mp_cam);
    for (int j = 0; j < 3; j++) {
        for (int i = j ? -10 : 0; i <= (j ? 10 : 240); i++) {
            double a = centro + i * paso;
            if (a < o->nu || a > o->nu + 2*M_PI || 1 + o->e*cos(a) < 1e-8) continue;
            float px, py;
            if (!proyecta(&mc, add(origen, orbita_punto(o, a)), &px, &py)) continue;
            float d = hypotf(px-x, py-y);
            if (d >= margen) continue;
            double dt = orbita_tiempo(o, a) - inicio;
            if (dt < 0 && isfinite(o->per)) dt += o->per;
            if (!isfinite(dt) || dt < 1 || t + dt > tr.t1) continue;
            margen = d; mejor = t + dt; ang = a;
        }
        if (mejor < 0) break;
        centro = ang; paso *= .1;
    }
    return mejor;
}
static float tapado(V3 q) /* atenúa lo que queda detrás de un cuerpo */
{
    double D = len(q); V3 d = mul(q, 1 / D); for (int i = 0; i < NCUERPOS; i++) { V3 p = sub(cuerpo_abs(i, mt), mp_cam); double s = dot(p, d); if (s > 0 && s < D && len(sub(p, mul(d, s))) < cuerpos[i].radio) return .12f; } return 1;
}
static void ruta(const Orbita *o, V3 centro, double n0, double n1, u32 c, float g, int fund, int discontinua)
{
    enum { N = 120 }; float px = 0, py = 0; int ok = 0; for (int i = 0; i <= N; i++) { double u = n0 + (n1 - n0) * i / N; V3 q = add(centro, orbita_punto(o, u)); float x, y; int k = proyecta(&mc, sub(q, mp_cam), &x, &y) && fabsf(x) < 6000 && fabsf(y) < 6000; if (k && ok && (!discontinua || i % 3) && (fmaxf(x, px) > 0 && fminf(x, px) < ANCHO && fmaxf(y, py) > 0 && fminf(y, py) < ALTO)) linea(px, py, x, y, g, conalfa(c, tapado(sub(q, mp_cam)) * (fund ? .50f + .50f * i / N : 1))); px = x; py = y; ok = k; }
}
static void marca(V3 q, u32 c, const char *s, double val) { float x, y; if (!proyecta(&mc, sub(q, mp_cam), &x, &y) || x < -40 || x > ANCHO + 40 || y < -40 || y > ALTO + 40) return; tri2(x, y, x - 6, y - 11, x + 6, y - 11, c); if (val > 1e6) texto(T_PEQ, x, y - 33, c, CEN, "%s %.0f km", s, val / 1000); else if (val > 0) texto(T_PEQ, x, y - 33, c, CEN, "%s %.1f km", s, val / 1000); else texto(T_PEQ, x, y - 33, c, CEN, "%s", s); }
static void tramos(const Tramo *tr, int n, const u32 *col, int fund, double t)
{
    for (int i = 0; i < n; i++) { const Tramo *s = &tr[i]; const Orbita *o = &s->o; V3 ce = cuerpo_abs(s->cuerpo, i ? (cuerpos[s->cuerpo].padre == tr[0].cuerpo ? s->t0 : t) : t); double a = o->nu, b;
        if (s->fin == FIN_NADA && o->e < 1) b = a + 2 * M_PI; else { V3 r; kepler(o->mu, s->r, s->v, fmin(s->t1, s->t0 + 1e9) - s->t0, &r, NULL); b = atan2(dot(r, o->ey), dot(r, o->ex)); while (b < a) b += 2 * M_PI; if (s->t1 - s->t0 < o->per * .001) b = a; }
        ruta(o, ce, a, b, col[i % 4], i ? 2.2f : fund ? 2.5f : 3.2f, fund && !i, !fund); double R = cuerpos[s->cuerpo].radio; double na = b - a >= 2 * M_PI - .01 ? 1 : 0; double pp = 0; while (pp < a) pp += 2 * M_PI; double aa = M_PI; while (aa < a) aa += 2 * M_PI;
        /* En la edición las dos parejas de alturas están en los paneles.
           Dejar la curva libre para los controles táctiles del nodo. */
        if (fund && !mb->nodo) {
            if (o->pe > R * .3 && (na || pp <= b)) marca(add(ce, orbita_punto(o, 0)), col[i % 4], "Pe", o->pe - R);
            if (o->e < 1 && (na || aa <= b)) marca(add(ce, orbita_punto(o, M_PI)), col[i % 4], "Ap", o->ap - R);
        }
        if (s->fin == FIN_ENCUENTRO || s->fin == FIN_ESCAPE) { char z[48]; snprintf(z, sizeof z, s->fin == FIN_ESCAPE ? "Sale de %s" : "Llega a %s", cuerpos[s->fin == FIN_ESCAPE ? s->cuerpo : s->destino].nombre); marca(add(ce, orbita_punto(o, b)), col[(i + 1) % 4], z, 0); } }
}
void escena_mapa(const Barco *b, double t, VistaMapa *m, const Tramo *tr, int nt, const Tramo *tn, int nn)
{
    cuadro++; V3 f = foco_pos(b, m->foco, t), mira = norm(v3(-cos(m->giro) * cos(m->alza), -sin(m->giro) * cos(m->alza), -sin(m->alza))), up = v3(0, 0, 1); mp_cam = mad(f, mira, -m->dist); mt = t; mb = b; Cam lej = camara(mp_cam, mira, up, .8f, .05f, 5000); mc = lej; plat_estado(0, 0, 0); plat_color(&lej.vp, estrellas, NULL, nestrellas * 3); d2_fin();
    int c = m->foco < 0 ? b->cuerpo : m->foco; for (int i = 1; i < NCUERPOS; i++) { V3 r, v; cuerpo_estado(i, t, &r, &v); int p = cuerpos[i].padre; double esc = cuerpos[i].a / m->dist; if (esc < .02 || (p == BRISA && esc < .06)) continue; Orbita o = orbita(cuerpos[p].mu, r, v); ruta(&o, cuerpo_abs(p, t), o.nu - 2 * M_PI, o.nu, i == c ? 0xb0a89888u : 0x70a89888u, 1.6f, 1, 0); }
    d2_fin(); /* de lejos a cerca */
    int od[NCUERPOS]; for (int i = 0; i < NCUERPOS; i++) od[i] = i; for (int i = 0; i < NCUERPOS; i++) for (int j = i + 1; j < NCUERPOS; j++) if (len(sub(cuerpo_abs(od[i], t), mp_cam)) < len(sub(cuerpo_abs(od[j], t), mp_cam))) { int q = od[i]; od[i] = od[j]; od[j] = q; }
    for (int k = 0; k < NCUERPOS; k++) { int i = od[k]; V3 p = sub(cuerpo_abs(i, t), mp_cam); V3 sol = i ? norm(mul(cuerpo_abs(i, t), -1)) : v3(0, 0, 1); if (i == LUMBRE) { float ra = cuerpos[0].radio / len(p); if (dot(p, mira) > 0) brillo(&lej, norm(p), fmaxf(ra * 1.1f, .006f), fmaxf(ra * 5, .06f), 0xffe8faffu, 0xffa0e0ffu, 0x004090ffu); } if (i == VENDAVAL) anillos(&lej, p, sol, 0); planeta(&lej, i, p, t, sol, 0, 1); if (i == VENDAVAL) anillos(&lej, p, sol, 1); }
    static const u32 c1[4] = {0xfff0d060u, 0xff70b0ffu, 0xffc080f0u, 0xff80e090u}, c2[4] = {0xff4e8cffu, 0xff60d0f0u, 0xffd090e0u, 0xff90f0b0u}; if (b->estado == S_VUELO) { tramos(tr, nt, c1, 1, t); if (nn) tramos(tn, nn, c2, 0, t); }
    for (int i = 0; i < NCUERPOS; i++) { float x, y; V3 p = sub(cuerpo_abs(i, t), mp_cam); if (!proyecta(&lej, p, &x, &y)) continue; double esc = cuerpos[i].padre >= 0 ? cuerpos[i].a / m->dist : 9; if (cuerpos[i].padre == BRISA && esc < .06) continue; float r = cuerpos[i].radio / len(p) * lej.f; if (r < 200) texto(T_PEQ, x, y + fmaxf(r, 3) + 5, 0xffd0c8c0u, CEN, "%s", cuerpos[i].nombre); }
    for (int i = 0; i < NFLOTA; i++) if (pa.flota[i].usada) { Barco *q = &pa.flota[i]; if (q->estado == S_POSADA) barco_posado(q, t); float x, y; V3 p = sub(add(cuerpo_abs(q->cuerpo, t), q->r), mp_cam); if (len(q->r) / m->dist > .02 && proyecta(&lej, p, &x, &y)) { marco(x - 4, y - 4, 8, 8, 2, conalfa(0xffc0d0a0u, tapado(p))); } }
    float x, y; V3 p = sub(add(cuerpo_abs(b->cuerpo, t), b->r), mp_cam); if (b->usada && proyecta(&lej, p, &x, &y)) { u32 k = conalfa(0xffffffffu, fmaxf(tapado(p), .5f)); tri2(x, y - 9, x - 7, y + 6, x + 7, y + 6, k); tri2(x, y - 4, x - 4, y + 4, x + 4, y + 4, CORAL_); }
    if (b->nodo && b->estado == S_VUELO) { int cc; V3 r; nodo_dv_mundo(b, t, &cc, &r, NULL); V3 q = sub(add(cuerpo_abs(cc, t), r), mp_cam); if (proyecta(&lej, q, &x, &y)) { disco(x, y, 9, 0xff20140eu); arco(x, y, 6, 9, 0, 6.2832f, CORAL_); disco(x, y, 3, CREMA_); } }
    d2_fin();
}
