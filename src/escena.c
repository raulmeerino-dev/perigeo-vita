#include "juego.h"
#include "nexo.h"
#include "operaciones.h"
#include "exterior.h"
#include "escolta.h"
#include "escena.h"
#include "terreno.h"
static int tp[NCUERPOS], tnubes, tactitud; static VT *esf[2]; static u16 *esfi[2]; static int esfn[2], esfv[2]; static const int EU[2] = {28, 72}, EV[2] = {14, 36};
static VC *estrellas; static int nestrellas; static u32 cuadro; static u32 sem = 12345;
float sacudida;
static void tic(void) { cuadro++; terreno_tic(); lote_cuadro(); }
typedef struct { V3 p, v; float edad, vida, t0, t1; u8 c0[4], c1[4]; int suma; } Part;
enum { FRAGMENTO=2 };
typedef struct { V3 p, v; float edad, escala; int cuerpo, cerca; } Pulso;
static Pulso pulsos[4]; static unsigned npulso;
static Part part[260]; static unsigned npart;
typedef struct { int usado, cuerpo; Nave n; float masa, area, punta; V3 p, v, w; Q q; float edad; } Resto; static Resto restos[20]; /* trozos enteros de nave */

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
        float d = fabsf(fmodf(fabsf(la) + 15, 30) - 15), e = fabsf(fmodf(lo + 22.5f, 45) - 22.5f) * cosf(la * M_PI / 180); int raya = (d < 0.7f && fabsf(la) > 5) || (e < 0.8f && fabsf(la) < 80) || (fabsf(fmodf(fabsf(la) + 5, 10) - 5) < 0.45f && e < 6); 
        if (raya) { r = r * .45f + .5f; g = g * .45f + .5f; b = b * .45f + .5f; }
        if (fabsf(la) < 1.1f) r = g = b = 0.97f;
        if (fabsf(lo - 180) < 1.4f && la > -80) /* meridiano norte */ { r = 0.95f; g = 0.42f; b = 0.31f; }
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
    terreno_iniciar();
}

/* --- luz y cielo --- */
static V3 dir_sol(int c, V3 r, double t) { return norm(mul(add(cuerpo_abs(c, t), r), -1)); }
static void brillo(const Cam *c, V3 dir, float r0, float r1, u32 c0, u32 c1, u32 c2)
{
    if (-dot(dir, c->at) < .3 - r1) return;
    enum { N = 24 }; VC *q = plat_cuadro((2 * N + 1) * sizeof(VC)); u16 *x = plat_cuadro(N * 18); if (!q || !x) return;
    V3 u = norm(cross(dir, c->ar)), v = cross(dir, u), o = mul(dir, 300); VC w = {o.x, o.y, o.z, c0}; q[0] = w; int n = 0;
    for (int i = 0; i < N; i++) { double a = 2 * M_PI * i / N; V3 e = add(mul(u, cos(a) * 300), mul(v, sin(a) * 300)); for (int j = 0; j < 2; j++) { V3 p = mad(o, e, j ? r1 : r0); VC z = {p.x, p.y, p.z, j ? c2 : c1}; q[1 + i * 2 + j] = z; }
        int k = (i + 1) % N; u16 z[9] = {0, 1 + i * 2, 1 + k * 2, 1 + i * 2, 2 + i * 2, 2 + k * 2, 1 + i * 2, 2 + k * 2, 1 + k * 2}; memcpy(x + n, z, 18); n += 9; }
    plat_estado(0, 0, 1); plat_color(&c->vp, q, x, n); plat_estado(0, 0, 0);
}
static void sol_dib(const Cam *k, V3 P, float cal)
{
    float ra = (float)(cuerpos[LUMBRE].radio / len(P)); if (ra > .2f) return;
    V3 d = norm(P); float g = 1 - .30f * cal, b = 1 - .55f * cal, n = fmaxf(ra, .0075f);
    brillo(k, d, n * 5, fmaxf(n * 20, .16f), rgbaf(.55f, .47f * g, .30f * b, 1), rgbaf(.20f, .155f * g, .07f * b, 1), 0); brillo(k, d, n * 1.25f, n * 2.6f, rgbaf(1, 1, .96f, 1), rgbaf(1, .93f * g, .76f * b, 1), 0);
}
/* Esfera con textura. P: centro respecto a la cámara; k: opacidad; nubes: opacidad de la capa de nubes. */
static void esfera(const Cam *cam, int c, V3 P, double t, int m, int tex, double esc, u32 tinte)
{
    double D = len(P), R = cuerpos[c].radio * esc, k = 1000 / D, g = cuerpo_giro(c, t), s = R * k; V3 pc = mul(P, k), a = rotz(mul(P, -1 / R), -g), f = rotz(mul(cam->at, -1), -g);
    M4 w = m4ejes(v3(cos(g) * s, sin(g) * s, 0), v3(-sin(g) * s, cos(g) * s, 0), v3(0, 0, s), pc), mv = m4mul(w, cam->vp); u16 *ix = plat_cuadro(esfn[m] * 2); if (!ix) return;
    int n = 0; float ax = a.x, ay = a.y, az = a.z, fx = f.x, fy = f.y, fz = f.z, mar = m ? .10f : .25f, fr = esc > 1 ? 1 + fminf(.02f, (float)(D / R - 1) * .15f) : 1;
    for (int i = 0; i < esfn[m]; i += 6) { /* solo caras de frente y dentro del encuadre */
        const VT *p = &esf[m][esfi[m][i]], *q = &esf[m][esfi[m][i + 2]]; float x = (p->x + q->x) / 2, y = (p->y + q->y) / 2, z = (p->z + q->z) / 2; if (x * ax + y * ay + z * az <= (x * x + y * y + z * z) * fr) continue;
        x -= ax; y -= ay; z -= az; if (x * fx + y * fy + z * fz + mar < .66f * sqrtf(x * x + y * y + z * z)) continue;
        memcpy(ix + n, esfi[m] + i, 12); n += 6; }
    plat_tex(&mv, esf[m], ix, n, tex, tinte);
}
static void nubes(const Cam *cam, V3 P, double t, float k, u32 rgb) { double h = len(P) / cuerpos[BRISA].radio; if (k > .01f) esfera(cam, BRISA, P, t, pref.grafica!=1, tnubes, 1 + .006 * (1 - suave(1.06f, 1.16f, (float)h)), /* de lejos, a ras: así no asoman por el borde */ (rgb & 0xffffff) | (u32)(k * 255) << 24); }
static void planeta(const Cam *cam, int c, V3 P, double t, V3 sol, int fino, float k)
{
    const Cuerpo *b = &cuerpos[c]; double D = len(P), R = b->radio; if (dot(P, cam->at) > R * 1.1) return;
    float px = (float)(R / D * cam->f), f = sol_en(c, dot(sol, mul(P, -1 / D)))->dia * .5f + .5f; if (px < 1.3f && c != LUMBRE) { float x, y; if (proyecta(cam, P, &x, &y)) disco(x, y, 1.7f, rgbaf(b->cielo[0] * .5f + .5f, b->cielo[1] * .5f + .5f, b->cielo[2] * .5f + .5f, k * f)); d2_fin(); return; }
    int m = fino || px > 70; if (k >= 1 && px > 6 && c != LUMBRE) aire_dib(cam, c, P, sol, 0, m);
    esfera(cam, c, P, t, m, tp[c], 1, conalfa(0xffffffffu, k)); if (c == LUMBRE) return;
    if (c == BRISA && px > 6) nubes(cam, P, t, k * clampf((D - R - 9000) / 20000, 0, 1), 0xffffffu);
    aire_dib(cam, c, P, sol, k, m);
}
static void anillos(const Cam *cam, V3 P, V3 sol, int delante)
{
    enum { N = 96, B = 13 }; static const float rr[B] = {1.28f, 1.34f, 1.46f, 1.52f, 1.55f, 1.70f, 1.86f, 1.90f, 1.94f, 2.06f, 2.17f, 2.20f, 2.30f}, al[B] = {0, .22f, .34f, .30f, .72f, .82f, .70f, .08f, .10f, .62f, .50f, .22f, 0}, br[B] = {.6f, .6f, .66f, .7f, .95f, 1, .92f, .8f, .8f, .88f, .82f, .7f, .7f};
    double D = len(P), k = 1000 / D, R = cuerpos[VENDAVAL].radio; V3 e1 = norm(v3(1, 0, .18)), e2 = norm(cross(v3(-.18, 0, 1), e1)); VC *v = plat_cuadro((N + 1) * B * sizeof(VC)); u16 *x = plat_cuadro(N * B * 12); if (!v || !x) return;
    int n = 0; u8 ce[N + 1]; float luz = .45f + .55f * fminf(1, fabsf((float)dot(sol, cross(e1, e2))) * 2.5f); if (dot(sol, cross(e1, e2)) * dot(P, cross(e1, e2)) > 0) luz *= .62f; /* por la cara sin sol */
    for (int i = 0; i <= N; i++) { double a = 2 * M_PI * i / N; V3 d = add(mul(e1, cos(a)), mul(e2, sin(a))); ce[i] = dot(d, P) < 0; float s = dot(d, sol);
        for (int j = 0; j < B; j++) { float r = rr[j], so = s < 0 ? suave(.97f, 1.04f, r * sqrtf(fmaxf(0, 1 - s * s))) : 1, q = (.10f + .90f * so) * luz * br[j]; V3 z = mul(mad(P, d, R * r), k); VC w = {z.x, z.y, z.z, rgbaf(.93f * q, .82f * q, .66f * q, al[j])}; v[i * B + j] = w; } }
    for (int i = 0; i < N; i++) if ((ce[i] | ce[i + 1]) == delante) for (int j = 0; j < B - 1; j++) { int q = i * B + j; u16 z[6] = {q, q + 1, q + B + 1, q, q + B + 1, q + B}; memcpy(x + n, z, 12); n += 6; }
    plat_color(&cam->vp, v, x, n);
}
static void cuerpo_dib(const Cam *cam, int c, V3 P, double t, V3 sol, int fino)
{
    int an = c == VENDAVAL && cuerpos[c].radio / len(P) * cam->f > 3; if (an) anillos(cam, P, sol, 0);
    planeta(cam, c, P, t, sol, fino, 1); if (an) anillos(cam, P, sol, 1);
}
/* Todo lo que hay detrás del terreno, visto desde pos (relativa al cuerpo c). */
static void fondo(const Cam *lej, int c, V3 pos, double t, V3 sol, int con_cuerpo)
{
    double alt = len(pos) - cuerpos[c].radio; plat_estado(0, 0, 0); const Sol1 *s = sol_en(c, dot(norm(pos), sol)); float dens = aire_rel(c, alt);
    if (dens * s->dia < .75f) plat_color(&lej->vp, estrellas, NULL, nestrellas * 3);
    V3 yo = add(cuerpo_abs(c, t), pos); sol_dib(lej, mul(yo, -1), dens * s->cal);
    int o[NCUERPOS], n = 0; V3 p[NCUERPOS];
    for (int i = 0; i < NCUERPOS; i++) { if (i == c ? !con_cuerpo : i == LUMBRE || !(cuerpos[i].padre == 0 || cuerpos[i].padre == c || i == cuerpos[c].padre || cuerpos[i].padre == cuerpos[c].padre)) continue;
        V3 q = i == c ? mul(pos, -1) : sub(cuerpo_abs(i, t), yo); int k = n++; while (k > 0 && len(p[k - 1]) < len(q)) { p[k] = p[k - 1]; o[k] = o[k - 1]; k--; } p[k] = q; o[k] = i; }
    for (int i = 0; i < n; i++) cuerpo_dib(lej, o[i], p[i], t, o[i] == LUMBRE ? sol : norm(mul(cuerpo_abs(o[i], t), -1)), o[i] == c);
    if (!con_cuerpo) { aire_dib(lej, c, mul(pos, -1), sol, 0, 1); float k = dens * s->dia; if (k > .02f) sol_dib(lej, mul(yo, -1), s->cal); }
    if (c == LUMBRE) { double ds = len(pos); float ra = (float)(cuerpos[0].radio / ds); if (ra < .8f) brillo(lej, norm(mul(pos, -1)), ra, ra * 2.2f, 0x20a0e0ffu, 0xff3070a0u, 0); }
}

/* --- naves --- */
typedef struct { int n; float x[4], y[4], z, r[4]; } Boca; /* toberas medidas en el propio modelo */
static Boca boca[NPIEZAS]; static int mod[NPIEZAS], mpata, msolar, mcampana, listos;
static int raizde(short *p, int i) { while (p[i] != i) i = p[i] = p[p[i]]; return i; }
static void medir_boca(int p)
{
    enum { MX = 700 }; static short a[MX], de[4096]; static u16 q[MX]; Boca *b = &boca[p]; const Modelo *m = &modelos[mod[p]]; int n = 0; float lim = m->bajo + fminf(.3f, piezas[p].alto * .25f); b->z = m->bajo;
    if (m->nv > LEN(de)) return;
    for (int i = 0; i < m->nv; i++) { de[i] = -1; if (m->pos[i * 3 + 2] < lim && n < MX) { de[i] = n; a[n] = n; q[n++] = i; } }
    for (int i = 0; i < n; i++) for (int j = 0; j < i; j++) { const float *u = m->pos + q[i] * 3, *v = m->pos + q[j] * 3; if (fabsf(u[0] - v[0]) + fabsf(u[1] - v[1]) + fabsf(u[2] - v[2]) < 2e-3f) { a[raizde(a, i)] = raizde(a, j); break; } }
    for (int i = 0; i < m->ni; i += 3) { int x = de[m->idx[i]], y = de[m->idx[i + 1]], z = de[m->idx[i + 2]]; if (x >= 0 && y >= 0) a[raizde(a, x)] = raizde(a, y); if (y >= 0 && z >= 0) a[raizde(a, y)] = raizde(a, z); if (x >= 0 && z >= 0) a[raizde(a, x)] = raizde(a, z); }
    for (int k = 0; k < n && b->n < 4; k++) if (raizde(a, k) == k) { float x0 = 9, x1 = -9, y0 = 9, y1 = -9; for (int i = 0; i < n; i++) { const float *u = m->pos + q[i] * 3; if (raizde(a, i) != k || u[2] > m->bajo + .05f) continue; x0 = fminf(x0, u[0]); x1 = fmaxf(x1, u[0]); y0 = fminf(y0, u[1]); y1 = fmaxf(y1, u[1]); }
        float r = fminf(x1 - x0, y1 - y0) / 2; if (r < .12f) continue; b->x[b->n] = (x0 + x1) / 2; b->y[b->n] = (y0 + y1) / 2; b->r[b->n++] = r * .97f; }
}
static void preparar(void)
{
    if (listos) return;
    listos = 1; for (int i = 0; i < NPIEZAS; i++) { mod[i] = modelo(piezas[i].id); if (mod[i] >= 0 && piezas[i].empuje > 0) medir_boca(i); if (!boca[i].n) { boca[i].n = 1; boca[i].r[0] = piezas[i].db * .35f; boca[i].z = 0; } }
    mpata = modelo("pata_abierta"); msolar = modelo("solar_abierto"); mcampana = modelo("para_abierto");
}
static float osc(u32 k) { return sinf(cuadro * 1.7f + k * 2.1f) * 0.5f + sinf(cuadro * 0.93f + k) * 0.5f; }
/* Capas de revolución sobre -Z local, sumadas; el borde se apaga visto de canto para que no se note la malla. */
typedef struct { float z, r; float c[3], a; } Aro;
static void chorro(const Cam *cam, const M4 *w, float x, float y, const Aro *o, int capas, int na, int N)
{
    float cs[13], sn[13]; for (int i = 0; i <= N; i++) { cs[i] = cosf(2 * M_PI * i / N); sn[i] = sinf(2 * M_PI * i / N); }
    VC *v = plat_cuadro(capas * na * (N + 1) * sizeof(VC)); u16 *ix = plat_cuadro(capas * (na - 1) * N * 12); if (!v || !ix) return;
    int n = 0, m = 0; const float *W = w->m; float ox = W[12] + x * W[0] + y * W[4], oy = W[13] + x * W[1] + y * W[5], oz = W[14] + x * W[2] + y * W[6], vx = ox * W[0] + oy * W[1] + oz * W[2], vy = ox * W[4] + oy * W[5] + oz * W[6], vz = ox * W[8] + oy * W[9] + oz * W[10], h = sqrtf(vx * vx + vy * vy) + 1e-4f, canto = h / sqrtf(h * h + vz * vz); vx /= h; vy /= h;
    float f[13]; for (int i = 0; i <= N; i++) { float d = fabsf(cs[i] * vx + sn[i] * vy); f[i] = 1 + (d * sqrtf(d) * 1.25f - 1) * canto; }
    for (int c = 0; c < capas; c++) { int b0 = m;
        for (int j = 0; j < na; j++, o++) for (int i = 0; i <= N; i++) { VC p = {x + o->r * cs[i], y + o->r * sn[i], o->z, rgbaf(o->c[0], o->c[1], o->c[2], o->a * f[i])}; v[m++] = p; }
        for (int j = 0; j < na - 1; j++) for (int i = 0; i < N; i++) { int q = b0 + j * (N + 1) + i; u16 z[6] = {q, q + 1, q + N + 2, q, q + N + 2, q + N + 1}; memcpy(ix + n, z, 12); n += 6; } }
    M4 t = m4mul(*w, cam->vp); plat_estado(1, 0, 1); plat_color(&t, v, ix, n); plat_estado(1, 1, 0);
}
static int llamas, llamas_i; /* bocas encendidas de la nave que se dibuja */
/* Nace en el borde de la tobera. En el vacío se abre; con aire es estrecha y con rombos de choque. */
static void llama(const Cam *cam, const M4 *w, float x, float y, float z, float r, float lar, float vac, u32 k, int solido, int nuclear)
{
    enum { A = 9 }; static const float tt[A] = {0, .05f, .12f, .20f, .30f, .42f, .56f, .76f, 1}, rad[3] = {1, .80f, .52f}, la[3] = {1, .62f, .36f}, op[3] = {.50f, .65f, .95f}; Aro o[3 * A], *q = o; lar *= 1 + .06f * osc(k); z += .03f;
    if (llamas > 12 && llamas_i++ % (1 + llamas / 80)) return; /* con muchas bocas, chorros más simples y no todos */
    float col[3][3] = {{1, .42f, .14f}, {1, .66f, .30f}, {1, .93f, .78f}}; static const float nu[3][3] = {{.35f, .40f, 1}, {.5f, .6f, 1}, {.85f, .92f, 1}}, va[3][3] = {{.42f, .50f, .95f}, {.80f, .74f, .95f}, {1, .96f, .92f}}; if (nuclear==F_JET) {
        const float azul[3][3]={{.14f,.38f,1},{.29f,.69f,1},{.86f,.98f,1}};
        memcpy(col,azul,sizeof col);
        lar*=.28f; vac=0;
    } else if (nuclear) memcpy(col, nu, sizeof nu); else if (!solido) for (int j = 0; j < 9; j++) (&col[0][0])[j] += ((&va[0][0])[j] - (&col[0][0])[j]) * vac * .85f;
    for (int c = 0; c < 3; c++) for (int j = 0; j < A; j++, q++) { float t = tt[j], ab = vac * (c == 0 ? 1 : c == 1 ? .55f : .2f), al = (1 - t) * op[c] * (1 - .55f * vac * suave(0, .3f, t)); al *= c ? 1 - t * .5f : 1 - t; if (c && !solido) al *= 1 + .35f * (1 - vac) * cosf(j * 3.14159f);
        q->z = z - lar * la[c] * t; q->r = r * rad[c] * (1 + ab * 2.7f * sqrtf(t) - (1 - vac) * t * (solido ? .35f : .72f)); q->a = al; q->c[0] = col[c][0]; q->c[1] = col[c][1] * (1 - .35f * t); q->c[2] = col[c][2] * (1 - (nuclear || vac > .5f ? .2f : .5f) * t); }
    if (llamas > 12) { for (int c = 0; c < 2; c++) for (int j = 0; j < 5; j++) o[c * 5 + j] = o[(c + 1) * A + j * 2]; chorro(cam, w, x, y, o, 2, 5, 6); return; }
    chorro(cam, w, x, y, o, 3, A, 12);
}
/* Envoltura de plasma: d es el sentido de la marcha, k su intensidad. */
static void ondas(const Cam *cam,V3 pos,int c)
{
    for (int i=0;i<LEN(pulsos);i++) {
        Pulso *p=pulsos+i;
        if (!p->escala || p->cuerpo!=c) continue;
        V3 r=sub(p->p,pos);
        float t=p->edad, radio=p->escala*(1+21*sqrtf(t));
        if (len(r)>1500 || t>.82f) continue;
        /* Casquete de condensación y frente de presión, solo con aire. */
        V3 z=norm(p->p),x=norm(cross(z,fabs(z.z)<.9?v3(0,0,1):v3(1,0,0)));
        M4 w=m4ejes(x,cross(z,x),z,r);
        Aro a[10]; float f=1-suave(.05,.82,t);
        for (int j=0;j<10;j++) {
            float u=j/9.f,ang=u*1.68f;
            a[j]=(Aro){radio*cosf(ang)*.68f,radio*sinf(ang),{.82f,.92f,1},f*(j==8?.26f:j==7?.08f:j==9?0:.026f)};
        }
        chorro(cam,&w,0,0,a,1,10,12);
    }
}
static void plasma(const Cam *cam, const Barco *b, V3 pos, V3 d, float k)
{
    float com; nave_masa(&b->v, &com, NULL, NULL); com -= nave_geo(&b->v)->lo; V3 e = qrot(b->q, v3(0, 0, 1)); float al = nave_alto(&b->v), an = nave_ancho(&b->v), c = dot(e, d), s = sqrtf(fmaxf(0, 1 - c * c)), fr = fmaxf(c * (al - com), -c * com) + an * .45f * s, r = an * .55f + s * al * .33f, L = (al * .8f + r * 7) * (.6f + .6f * k) * (1 + .05f * osc(9));
    V3 x = norm(cross(d, fabs(d.z) < .9 ? v3(0, 0, 1) : v3(1, 0, 0))), centro = mad(b->r, e, s * (al / 2 - com)); M4 w = m4ejes(x, cross(d, x), d, sub(centro, pos));
    /* Capa de choque brillante, envoltura y filamentos en la estela.
       El eje es el viento relativo, incluso cuando la nave derrapa. */
    static const float tt[9]={0,.009,.026,.057,.12,.23,.42,.71,1};
    static const float rr[9]={.04,.59,.98,1.14,1.27,1.37,1.42,1.38,1.06};
    static const float aa[9]={.8,1,.96,.80,.52,.33,.2,.08,0};
    float flujo=suave(.035f,.84f,k);
    float a=clampf(k*1.35f,0,1);
    Aro o[27];
    for (int l=0;l<3;l++) for (int j=0;j<9;j++) {
        Aro *q=o+9*l+j;
        float u=tt[j],blanco=1-suave(0,.15,u);
        q->z=fr+r*(.14+.068*l)-L*u*(l==0?.45f:l==1?1.18f:.86f);
        q->r=r*rr[j]*(.87f+.13f*l);
        q->a=aa[j]*a*(l==0?.84f:l==1?.47f:.24f);
        q->c[0]=l==2?.4f:1;
        q->c[1]=l==2?.57f:.17f+.47f*blanco+.21f*flujo;
        q->c[2]=l==2?1:.05f+blanco*.32f*flujo;
    }
    chorro(cam,&w,0,0,o,3,9,12);
    enum { HILOS=18, N=7 };
    VC *v=plat_cuadro(HILOS*N*2*sizeof *v);
    u16 *ix=plat_cuadro(HILOS*(N-1)*6*sizeof *ix);
    if (!v || !ix) return;
    int nv=0,ni=0;
    for (int i=0;i<HILOS;i++) {
        float ang=i*2.39996f,cs=cosf(ang),sn=sinf(ang);
        float largo=L*(.5f+.13f*(i%7)+.09f*sinf(i+reloj*18));
        for (int j=0;j<N;j++) {
            float u=(float)j/(N-1),ancho=r*(.032f+.13f*u);
            float radio=r*(1.02f+.58f*u+.16f*u*sinf(ang+u*7-reloj*17));
            float z=fr-.13f*r-u*u*largo;
            float luz=(1-u)*a*(.27f+.21f*sinf(ang+reloj*12-u*5));
            int k=nv;
            for (int f=-1;f<=1;f+=2) v[nv++]=(VC){cs*radio-f*sn*ancho,sn*radio+f*cs*ancho,z,rgbaf(1,.52f-.34f*u,.1f,luz)};
            if (j) { u16 q[6]={k-2,k-1,k,k,k-1,k+1}; memcpy(ix+ni,q,sizeof q); ni+=6; }
        }
    }
    M4 m=m4mul(w,cam->vp);
    plat_estado(1,0,1); plat_color(&m,v,ix,ni); plat_estado(1,1,0);
}
static M4 mueve(const M4 *w, float x, float y, float z) { M4 r = *w; for (int i = 0; i < 3; i++) r.m[12 + i] += x * w->m[i] + y * w->m[4 + i] + z * w->m[8 + i]; return r; }
static float cal(const Hueco *h) { return clampf((h->temp - 650) / 900, 0, 0.75f); }
/* Todas las piezas en un lote; primero las de la pila, para que si falta memoria se pierdan los detalles. w: ejes de la nave. */
static void piezas_lote(const Nave *v, int patas, int solares, uint64_t resalta)
{
    const Geo *g = nave_geo(v); static const u8 vez[3] = {0, 1, 2};
    for (int que = 0; que < 3; que++) for (int i = 0; i < g->ni; i++) { const Inst *o = &g->in[i]; const Hueco *h = &v->h[o->g]; if (piezas[h->p].lado != vez[que] || (h->p==P_AZOR && (h->est&E_USADO))) continue;
        if (h->p==P_PATA && patas) {
            lote_pata(mpata,o->a,o->x,o->y,o->z,cal(h),0,pata_recorrido(o,g->lo));
            continue;
        }
        lote_pieza(h->p == P_SOLAR && solares ? msolar : mod[h->p], o->a, o->x, o->y, o->z, cal(h) + (resalta >> o->g & 1 ? .16f + .06f * sinf(cuadro * .12f) : 0), resalta >> o->g & 1 ? .15f : 0, que); }
}
void nave_dib(const Nave *v, V3 pos, Q q, const Cam *c, Luz l, float gas, int patas, int solares, float semi, float aire, uint64_t resalta)
{
    preparar(); V3 com; nave_inercia(v, &com, NULL); M4 w = m4q(q, pos); w = mueve(&w, -com.x, -com.y, -com.z); const Geo *g = nave_geo(v);
    piezas_lote(v, patas, solares, resalta); lote_dib(&w, c, &l);
    if (semi > 0) for (int i = 0; i < g->ni; i++) { /* cada campana sale plegada y se va llenando */
        const Inst *o = &g->in[i]; const Pieza *p = &piezas[v->h[o->g].p]; if (!(p->marcas & F_PARA) || !(v->h[o->g].est & E_ABIERTO)) continue;
        M4 m = mueve(&w, o->x, o->y, o->z + (p->lado ? p->alto / 2 : p->alto) - .05f); float tam = p->lado ? 1.35f : 1.7f, an = (.16f + .84f * semi * sqrtf(semi)) * tam, la = (.55f + .45f * suave(0, .35f, semi)) * tam, os = 1 + .025f * osc(3 + i); for (int k = 0; k < 8; k++) m.m[k] *= an * os; for (int k = 8; k < 11; k++) m.m[k] *= la; Luz k = l; k.amb += .10f; modelo_dib(mcampana, &m, c, &k); }
    if (gas < 0) return;
    u8 tira[MAXP]; llamas = llamas_i = 0; for (int i = 0; i < v->n; i++) { tira[i] = motor_tira(v, i); if (tira[i]) llamas += g->cop[i] * boca[v->h[i].p].n; }
    float vac = 1 - suave(0, .6f, aire); for (int i = 0; i < g->ni; i++) { const Inst *o = &g->in[i]; if (!tira[o->g]) continue; int z = v->h[o->g].p, s = piezas[z].marcas & F_SOLIDO; const Boca *b = &boca[z]; float e = s ? 1 : gas, C = cosf(o->a), S = sinf(o->a); if (e <= .01f) continue;
        for (int j = 0; j < b->n; j++) llama(c, &w, o->x + b->x[j] * C - b->y[j] * S, o->y + b->x[j] * S + b->y[j] * C, o->z + b->z, b->r[j], (b->r[j] * 5 + 1) * (.8f + 1.5f * e) * (s ? 1.5f : 1), vac, i * 4 + j, s, piezas[z].marcas & (F_NUCLEAR|F_JET)); }
}

void escena_estela(const Cam *cam,const M4 *m)
{
    llama(cam,m,0,0,-1.18f,.12f,1.7f,.8f,9,0,0);
}

/* --- partículas y restos --- */
static void nueva(V3 p, V3 v, float vida, float t0, float t1, u32 c0, u32 c1, int suma) { Part *q = &part[npart++ % LEN(part)]; q->p = p; q->v = v; q->edad = 0; q->vida = vida; q->t0 = t0; q->t1 = t1; memcpy(q->c0, &c0, 4); memcpy(q->c1, &c1, 4); q->suma = suma; }
static V3 aire_v(int c, V3 r) { double w = cuerpos[c].giro; return v3(-w * r.y, w * r.x, 0); }
static V3 azv(float s) { return v3((azarf(&sem) - .5f) * s, (azarf(&sem) - .5f) * s, (azarf(&sem) - .5f) * s); }
static void explosion(V3 p, V3 v, float e) { for (int i = 0; i < 16; i++) nueva(add(p, azv(e)), add(v, azv(14 * e)), .5f + azarf(&sem) * .7f, e * .6f, e * 3.2f, 0xff80e0ffu, 0x002040e0u, 1); for (int i = 0; i < 12; i++) nueva(add(p, azv(e * 2)), add(v, azv(8 * e)), 1.4f + azarf(&sem) * 1.6f, e, e * 5, 0xc0404448u, 0x00505458u, 0); }
/* Una sola reserva de partículas para destello, chispas y polvo.
   En órbita los fragmentos conservan la velocidad del contacto. */
void escena_impacto(int cuerpo,V3 p,V3 v,float e,int cerca)
{
    double h=len(p)-cuerpos[cuerpo].radio;
    int tierra=h<12000 && h-suelo(cuerpo,a_fijo(cuerpo,norm(p),pa.t))<8*e;
    int aire=densidad(cuerpo,h)>.0001;
    V3 z=norm(p),x=norm(cross(v3(0,0,1),z)),y=cross(z,x);
    if (aire) pulsos[npulso++%LEN(pulsos)]=(Pulso){p,aire_v(cuerpo,p),0,e,cuerpo,cerca};
    nueva(p,v,.19f,e*1.5f,e*6,0xf0ffffffu,0x0053baffu,1);
    /* Bolsas de gases calientes con velocidades distintas. */
    if (aire) for (int i=0;i<12;i++) {
        V3 d=norm(azv(1)); d=norm(mad(d,z,.75));
        nueva(mad(p,d,e*1.2),mad(v,d,e*5),.72f+azarf(&sem)*.6f,e*1.2f,e*3.3f,
              0xc81842ffu,0x00021556u,1);
    }
    for (int i=0;i<32;i++) {
        V3 d=norm(azv(1));
        if (tierra) d=mad(d,z,fmax(0,-1.7*dot(d,z)));
        float vida=.28f+azarf(&sem)*.68f;
        nueva(mad(p,d,e*.84),mad(v,d,e*(3+7*azarf(&sem))),vida,e*.63f,e*2.7f,
            i%3?0xab275cffu:0xd08acbffu,0x00001bb9u,1);
        float empuje=e*(8+14*azarf(&sem));
        for (int j=0;j<3;j++)
            nueva(p,mad(v,d,empuje*(1-j*.07)),vida*1.6f,e*(.35f-.08f*j),e*.04f,
                j?0xfe3da3ffu:0xffd0ffffu,0x00105fffu,1);
    }
    /* Chapas desprendidas. La misma reserva que el polvo, sin colisiones. */
    for (int i=0;i<18;i++) {
        V3 d=norm(azv(1));
        if (tierra) d=norm(mad(d,z,.3+fabs(dot(d,z))));
        nueva(mad(p,d,e*.6),mad(v,d,e*(6+azarf(&sem)*9)),1.6f+azarf(&sem),
              e*(.13f+azarf(&sem)*.21f),6+azarf(&sem)*10,0,0,FRAGMENTO);
    }
    if (tierra) for (int i=0;i<30;i++) {
        float a=2*M_PI*i/30;
        V3 d=mad(mul(x,cos(a)),y,sin(a));
        nueva(mad(p,d,e),mad(mad(v,d,(11+azarf(&sem)*2)*e),z,e),1.25f,e*.8f,e*2.7f,
            0xe499b3c9u,0x00748091u,0);
    }
    if (aire) for (int i=0;i<18;i++) {
        nueva(add(p,azv(e*3)),add(mad(v,z,e*12),azv(e*16)),2+azarf(&sem),e,e*5,
            0xdc343336u,0x00414145u,0);
    }
    if (cerca) sacudida=.72f;
}
void escena_reiniciar(void) { memset(pulsos,0,sizeof pulsos); memset(part, 0, sizeof part); memset(restos, 0, sizeof restos); sacudida = 0; }
void escena_eventos(const Barco *b, double t)
{
    (void)t; for (int i = 0; i < neventos; i++) { Evento *e = &eventos[i];
        if (e->tipo == EV_EXPLOTA) { escena_impacto(b->cuerpo,e->pos, e->vel, e->v.n ? clampf(nave_ancho(&e->v) * .9f, .6f, 3) : 1.2f,1); sacudida = 1; }
        if (e->tipo == EV_SEPARA && e->v.n) { Resto *r = &restos[0]; for (int k = 0; k < LEN(restos); k++) { if (!restos[k].usado) { r = &restos[k]; break; } if (restos[k].edad > r->edad) r = &restos[k]; } memset(r, 0, sizeof *r); r->usado = 1; r->cuerpo = b->cuerpo; r->n = e->v; r->masa = nave_masa(&e->v, NULL, NULL, NULL); r->area = nave_alto(&e->v) * nave_ancho(&e->v) * .7f; r->punta = nave_ancho(&e->v) * nave_ancho(&e->v) * .25f; r->p = e->pos; r->v = e->vel; r->q = e->q; r->w = add(e->w, azv(0.25f)); for (int k = 0; k < 3; k++) nueva(add(e->pos, azv(1.5f)), add(e->vel, azv(5)), .6f, .4f, 2, 0x90d0d4d8u, 0x00c0c4c8u, 0); }
        if (e->tipo == EV_AGUA) for (int k = 0; k < 14; k++) nueva(add(e->pos, azv(3)), add(mad(e->vel, norm(e->pos), 4 + 5 * azarf(&sem)), azv(6)), 1.2f, .5f, 2.4f, 0xb0fff4e8u, 0x00fff4e8u, 0);
    }
}
void escena_simular(const Barco *b, double t, float dt)
{
    int c = b->cuerpo; double mu = cuerpos[c].mu; sacudida = fmaxf(0, sacudida - dt * 1.4f);
    for (int i=0;i<LEN(pulsos);i++) {
        Pulso *p=pulsos+i; if (!p->escala) continue;
        p->p=mad(p->p,p->v,dt); p->edad+=dt;
        if (p->cerca && p->edad>=.13f) { sonido(SO_ONDA); p->cerca=0; }
        if (p->edad>.82f || p->cuerpo!=c) p->escala=0;
    }
    for (int i = 0; i < LEN(part); i++) { Part *p = &part[i]; if (p->vida <= 0) continue; p->edad += dt; if (p->edad > p->vida) { p->vida = 0; continue; } p->p = mad(p->p, p->v, dt); double rho = densidad(c, len(p->p) - cuerpos[c].radio); if (rho > 0) p->v = lerp3(p->v, aire_v(c, p->p), clampd(rho * (p->suma==FRAGMENTO?.45:2.2) * dt, 0, 1));
        if (rho<=0 || p->suma==FRAGMENTO) p->v = mad(p->v, norm(p->p), -mu / dot(p->p, p->p) * dt);
    }
    for (int i = 0; i < LEN(restos); i++) { Resto *r = &restos[i]; if (!r->usado) continue; r->edad += dt; if (r->cuerpo != c || r->edad > 90 || len(sub(r->p, b->r)) > 6000) { r->usado = 0; continue; }
        double R = len(r->p), rho = densidad(c, R - cuerpos[c].radio); V3 va = sub(r->v, aire_v(c, r->p)); double m = r->masa + .02, de_lado = len(cross(qrot(r->q, v3(0, 0, 1)), norm(va))); r->v = mad(r->v, r->p, -mu / (R * R * R) * dt); r->v = mad(r->v, va, -fmin(.5 * rho * len(va) * (r->punta + (r->area - r->punta) * de_lado) / m / 1000 * dt, .5)); r->p = mad(r->p, r->v, dt); Q d = {0, r->w.x * dt / 2, r->w.y * dt / 2, r->w.z * dt / 2}; d = qmul(r->q, d); r->q.w += d.w; r->q.x += d.x; r->q.y += d.y; r->q.z += d.z; r->q = qnorm(r->q);
        if (R - cuerpos[c].radio < 9000 && R < cuerpos[c].radio + suelo(c, a_fijo(c, norm(r->p), t))) { explosion(r->p, aire_v(c, r->p), clampf(nave_ancho(&r->n), .6f, 3)); r->usado = 0; } }
    /* humo del motor */
    double alt = len(b->r) - cuerpos[c].radio, rho = densidad(c, alt); if (b->estado != S_PERDIDA && b->empuje > 0 && b->v.n) {
        V3 eje = qrot(b->q, v3(0, 0, 1)), com; nave_inercia(&b->v, &com, NULL); const Geo *g = nave_geo(&b->v); int sol = 0; V3 bo[MAXI]; int nb = 0;
        for (int i = 0; i < b->v.n; i++) if (motor_tira(&b->v, i)) { sol |= piezas[b->v.h[i].p].marcas & F_SOLIDO; for (int k = 0; k < g->cop[i]; k++) { const Inst *o = &g->in[g->ini[i] + k]; bo[nb++] = add(b->r, qrot(b->q, sub(v3(o->x, o->y, o->z - (piezas[b->v.h[i].p].lado ? piezas[b->v.h[i].p].alto / 2 : 0) - 2.5), com))); } }
        if (!nb) bo[nb++] = mad(b->r, eje, g->lo - com.z - 2.5);
        double agl = alt - suelo(c, a_fijo(c, norm(b->r), t)); static float ac;
        float e = clampf(sqrtf(b->empuje / 200), .4f, 2.2f); ac += dt * (rho > .02 ? (sol ? 48 : 34) : 0); while (ac > 1) { ac -= 1; float k = clampf(rho * 1.4f, .15f, .8f) * (sol ? .60f : .20f); nueva(add(mad(bo[azar(&sem) % nb], eje, -6 * e * azarf(&sem)), azv(e)), add(mad(b->vel, eje, -32), azv(5)), sol ? 2.6f : 1.2f, e, e * (sol ? 6 : 4), rgbaf(.93f, .90f, .87f, k), rgbaf(.8f, .8f, .82f, 0), 0); }
        static float pol; if (agl < 45 && agl > -5) { V3 up = norm(b->r); pol += dt * 45; while (pol > 1) { pol -= 1; V3 d = azv(2); d = norm(sub(d, mul(up, dot(d, up)))); V3 s = mul(up, cuerpos[c].radio + alt - agl + .8); nueva(add(s, mul(d, 2 + 3 * azarf(&sem))), add(add(aire_v(c, b->r), mul(d, 16 + 16 * azarf(&sem))), mul(up, 2 + 2 * azarf(&sem))), rho > 0 ? 3.0f : 1.6f, 1.2f * e, 6 * e, rho > .3 ? 0xa8d4dce4u : 0x9080909cu, 0x00c0c8d0u, 0); } } }
    /* estela de reentrada */
    double vs = len(barco_vsup(b)); if (rho > 1e-5 && vs > 1100 && b->estado == S_VUELO) { float k = clampf(sqrt(rho) * pow(vs / 1000, 3) * .32, 0, 1); static float ar; ar += dt * 60 * k; V3 d = norm(barco_vsup(b)); while (ar > 1) { ar -= 1; nueva(add(mad(b->r, d, 1.2), azv(1.8f)), add(mad(b->vel, d, -90), azv(12)), .24f, .5f, .15f, rgbaf(1, .62f, .30f, .55f * k), rgbaf(1, .25f, .15f, 0), 1); } }
}
/* Hasta 48 fragmentos a la vez. Una sola llamada de dibujo y 9 KiB
   temporales como máximo. Cada cara gira en el espacio de la escena. */
static void fragmentos(const Cam *cam, V3 pos, V3 sol)
{
    enum { MAX_CHAPAS=48 };
    VC *v=NULL; int n=0;
    for (int i=0;i<LEN(part) && n<MAX_CHAPAS*12;i++) {
        const Part *p=part+i;
        if (p->suma!=FRAGMENTO || p->vida<=0) continue;
        V3 r=sub(p->p,pos);
        if (dot(r,cam->at)>0 || dot(r,r)>600*600) continue;
        if (!v && !(v=plat_cuadro(MAX_CHAPAS*12*sizeof *v))) return;
        float escala=p->t0*clampf((p->vida-p->edad)*4,0,1);
        Q q=qmul(qaxis(v3(0,0,1),i*2.4),qaxis(v3(.6,0,.8),p->t1*p->edad+i));
        V3 x=qrot(q,v3(escala,0,0)), y=qrot(q,v3(0,escala*.52,0)), z=qrot(q,v3(0,0,escala*.42));
        V3 a[4]={sub(r,x),add(r,x),add(r,y),add(sub(r,y),z)};
        static const int cara[4][3]={{0,2,1},{0,1,3},{1,2,3},{2,0,3}};
        float calor=clampf(1-p->edad*1.35f,0,1);
        for (int j=0;j<4;j++) {
            const int *f=cara[j];
            V3 normal=norm(cross(sub(a[f[1]],a[f[0]]),sub(a[f[2]],a[f[0]])));
            float l=.14f+.61f*fmax(0,dot(normal,sol));
            u32 color=rgbaf(fminf(1,l+calor),l*.92f+calor*.23f,l*.85f,1);
            for (int k=0;k<3;k++) {
                V3 b=a[f[k]]; v[n++]=(VC){b.x,b.y,b.z,color};
            }
        }
    }
    if (n) { plat_estado(1,1,0); plat_color(&cam->vp,v,NULL,n); }
}
static void particulas(const Cam *c, V3 pos, float dia)
{
    for (int s = 0; s < 2; s++) { VC *v = plat_cuadro(LEN(part) * 18 * sizeof(VC)); if (!v) return; int n = 0;
        for (int i = 0; i < LEN(part); i++) { Part *p = &part[i]; if (p->vida <= 0 || p->suma != s) continue; V3 r = sub(p->p, pos); if (dot(r, c->at) > 0 || len(r) > 9000) continue; float t = p->edad / p->vida, R = p->t0 + (p->t1 - p->t0) * sqrtf(t), k[4]; for (int j = 0; j < 4; j++) k[j] = (p->c0[j] + (p->c1[j] - p->c0[j]) * t) / 255; if (!s) for (int j = 0; j < 3; j++) k[j] *= .18f + .82f * dia; u32 a = rgbaf(k[0], k[1], k[2], k[3]), b = a & 0xffffff;
            VC o = {r.x, r.y, r.z, a}; for (int j = 0; j < 6; j++) { v[n++] = o; for (int l = 0; l < 2; l++) { float an = 1.0472f * (j + l) + i; V3 q = add(r, add(mul(c->d, cosf(an) * R), mul(c->ar, sinf(an) * R))); VC w = {q.x, q.y, q.z, b}; v[n++] = w; } } }
        plat_estado(1, 0, s); plat_color(&c->vp, v, NULL, n); }
    plat_estado(1, 1, 0);
}

/* --- centro espacial ---
   Todo el conjunto va en mallas fijas en ejes este, norte y arriba; solo se repinta al cambiar la luz. */
static const struct { const char *id; float e, n, g; } edif[] = {{"plataforma", 0, 0, 0}, {"hangar", -330, 40, 0}, {"centro_investigacion", -300, -190, .5f}, {"seguimiento", -180, 210, -.4f}, {"control", -150, -170, 1.2f}};
enum { NARB = 120, NGR = LEN(edif) + 6 };
typedef struct { short m, g; float c, s, k, x, y, z; int v; } Copia;
static Copia copia[NARB + LEN(edif)]; static int ncopia, copia_i;
static struct { VC *v; u16 *x; int nv, ni; float cx, cy, cz, r, *lado; } grupo[NGR];
#define RAMPA_Z 1.2f /* barco_en_rampa deja la nave a esa altura */
static VC *suelo_v; static int suelo_n; static u32 suelo_c[1600];
static double hundido(double e, double n) { return -(e * e + n * n) / 2 / (cuerpos[BRISA].radio + BASE_H_M); }
static void losa(const float (*p)[2], float r, float g, float b)
{
    static const u8 z[6] = {0, 1, 2, 0, 2, 3}; if (suelo_n + 6 > LEN(suelo_c)) return;
    for (int j = 0; j < 6; j++) { const float *q = p[z[j]]; VC w = {q[0], q[1], .05f + hundido(q[0], q[1]), 0}; suelo_v[suelo_n] = w; suelo_c[suelo_n++] = rgbaf(r, g, b, 1); }
}
static void tira(float e0, float n0, float e1, float n1, float an, float r, float g, float b)
{
    float de = e1 - e0, dn = n1 - n0, l = hypotf(de, dn), x = -dn / l * an / 2, y = de / l * an / 2; int k = (int)(l / 120) + 1;
    for (int i = 0; i < k; i++) { float a = (float)i / k, c = (float)(i + 1) / k, p[4][2] = {{e0 + de * a - x, n0 + dn * a - y}, {e0 + de * c - x, n0 + dn * c - y}, {e0 + de * c + x, n0 + dn * c + y}, {e0 + de * a + x, n0 + dn * a + y}}; losa(p, r, g, b); }
}
static void redondo(float e, float n, float r0, float r1, float r, float g, float b) { for (int i = 0; i < 32; i++) { float a = 2 * M_PI * i / 32, c = 2 * M_PI * (i + 1) / 32, p[4][2] = {{e + r0 * cosf(a), n + r0 * sinf(a)}, {e + r1 * cosf(a), n + r1 * sinf(a)}, {e + r1 * cosf(c), n + r1 * sinf(c)}, {e + r0 * cosf(c), n + r0 * sinf(c)}}; losa(p, r, g, b); } }
static void pone(int m, int g, float e, float n, float a, float k) { if (m < 0 || ncopia == LEN(copia)) return; Copia q = {m, g, cosf(a), sinf(a), k, e, n, hundido(e, n), 0}; if (!g) q.z = RAMPA_Z; copia[ncopia++] = q; }
static void base_monta(void)
{
    for (int i = 0; i < LEN(edif); i++) pone(modelo(edif[i].id), i, edif[i].e, edif[i].n, edif[i].g, 1);
    int ma[2] = {modelo("arbol_1"), modelo("arbol_2")}, mr = modelo("roca"); u32 s = 99;
    /* árboles en bosquecillos, lejos de edificios y pistas */
    for (int i = 0, k = 0; i < 900 && k < NARB; i++) {
        static float be, bn; if (i % 9 == 0) { double a = azarf(&s) * 6.283, d = 150 + 640 * sqrt(azarf(&s)); be = cos(a) * d - 150; bn = sin(a) * d; }
        float d = 46 * sqrtf(azarf(&s)), a = azarf(&s) * 6.283f, e = be + cosf(a) * d, n = bn + sinf(a) * d; int tipo = azar(&s) % 9, no = (fabsf(n) < 24 && e < 20 && e > -420) || (n > 300 && n < 400) || hypotf(e, n) < 95 || (e > -195 && e < -110 && fabsf(n) < 240) || (e < -260 && e > -340 && n > -190 && n < 60); float es_ = .7f + azarf(&s) * .7f;
        for (int j = 1; j < LEN(edif); j++) if (hypotf(e - edif[j].e, n - edif[j].n) < 66) no = 1;
        if (no) continue;
        pone(tipo == 0 ? mr : ma[tipo & 1], LEN(edif) + (int)((atan2f(n, e + 150) / 6.2832f + .5f) * 5.999f), e, n, a * 7, es_); k++; }
    for (int i = 0; i < ncopia; i++) { grupo[copia[i].g].nv += modelos[copia[i].m].nv; grupo[copia[i].g].ni += modelos[copia[i].m].ni; }
    for (int g = 0; g < NGR; g++) if (grupo[g].nv) {
        grupo[g].v = plat_gpu(grupo[g].nv * sizeof(VC)); grupo[g].x = plat_gpu(grupo[g].ni * 2); int v = 0, x = 0; float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f}; if (!grupo[g].v || !grupo[g].x) { grupo[g].ni = 0; continue; }
        for (int i = 0; i < ncopia; i++) if (copia[i].g == g) { Copia *q = &copia[i]; const Modelo *m = &modelos[q->m]; q->v = v;
            for (int j = 0; j < m->nv; j++) { const float *p = m->pos + j * 3; VC w = {q->x + q->k * (p[0] * q->c - p[1] * q->s), q->y + q->k * (p[0] * q->s + p[1] * q->c), q->z + q->k * p[2], 0xff808080u}; grupo[g].v[v + j] = w; float t[3] = {w.x, w.y, w.z}; for (int l = 0; l < 3; l++) { lo[l] = fminf(lo[l], t[l]); hi[l] = fmaxf(hi[l], t[l]); } }
            for (int j = 0; j < m->ni; j++) grupo[g].x[x + j] = m->idx[j] + v;
            v += m->nv; x += m->ni; }
        grupo[g].lado = ordena_tris((float *)grupo[g].v, 4, grupo[g].x, grupo[g].ni);
        grupo[g].cx = (lo[0] + hi[0]) / 2; grupo[g].cy = (lo[1] + hi[1]) / 2; grupo[g].cz = (lo[2] + hi[2]) / 2; grupo[g].r = sqrtf((hi[0] - lo[0]) * (hi[0] - lo[0]) + (hi[1] - lo[1]) * (hi[1] - lo[1]) + (hi[2] - lo[2]) * (hi[2] - lo[2])) / 2; }
    suelo_v = plat_gpu(sizeof(suelo_c) / 4 * sizeof(VC)); if (!suelo_v) return;
    /* explanadas, caminos y pista: lo último se pinta encima */
    const float q[3] = {.43f, .42f, .40f}, a[3] = {.20f, .20f, .22f}, w[3] = {.86f, .85f, .80f}, o[3] = {.80f, .58f, .16f};
    tira(-300, 0, -12, 0, 13, q[0], q[1], q[2]); tira(-153, -190, -153, 330, 10, q[0], q[1], q[2]); tira(-300, -190, -300, 0, 10, q[0], q[1], q[2]); tira(-153, -168, -300, -190, 8, q[0], q[1], q[2]);
    tira(-385, 40, -275, 40, 84, .47f, .46f, .43f); redondo(-300, -190, 0, 30, .47f, .46f, .43f); redondo(-180, 210, 0, 27, .47f, .46f, .43f); redondo(-150, -170, 0, 27, .47f, .46f, .43f);
    redondo(0, 0, 0, 30, .40f, .39f, .38f); redondo(0, 0, 29, 30.4f, o[0], o[1], o[2]); tira(-260, 0, -40, 0, .7f, o[0], o[1], o[2]);
    tira(-960, 348, 380, 348, 46, .47f, .46f, .43f); tira(-950, 348, 370, 348, 36, a[0], a[1], a[2]); for (int i = 0; i < 24; i++) tira(-905 + i * 52, 348, -881 + i * 52, 348, 1.2f, w[0], w[1], w[2]);
    for (int k = 0; k < 2; k++) for (int i = 0; i < 8; i++) tira(k ? 335 : -940, 334 + i * 4, k ? 362 : -913, 334 + i * 4, 1.8f, w[0], w[1], w[2]);
}
static void base_dib(const Cam *c, V3 pos, double t, Luz l)
{
    static int montada, hecha; static V3 luz0; static float f0[3];
    V3 up = a_inercial(BRISA, base_dir, t), es = v3(-up.y, up.x, 0), no = v3(0, 0, 1), o = sub(mul(up, cuerpos[BRISA].radio + BASE_H_M), pos); double D = len(o); if (D > 16000) return;
    /* La geometría se reserva una sola vez, al entrar en alcance. */
    if (!montada) { base_monta(); montada = 1; }
    /* repintado: todo de golpe la primera vez y unas pocas copias por cuadro después */
    V3 so = v3(dot(l.sol, es), dot(l.sol, no), dot(l.sol, up)); l.niebla = clampf((float)(D - 300) / 30000, 0, .45f); for (int i = 0; i < 3; i++) l.nc[i] = (cuerpos[BRISA].cielo[i] * .5f + .4f) * sol_en(BRISA, so.z)->dia;
    float cam_l = len(sub(so, luz0)) + fabsf(f0[0] - l.luz) + fabsf(f0[1] - l.amb) + fabsf(f0[2] - l.niebla); if (cam_l > .15f) hecha = 0; /* salto de hora o de lugar: todo a la vez */
    if (!hecha || cam_l > .015f) { copia_i = 0; luz0 = so; f0[0] = l.luz; f0[1] = l.amb; f0[2] = l.niebla; }
    static u32 col[8192]; static const float H[3] = {0, 0, 0};
    for (int k = hecha ? 14 : ncopia; k > 0 && copia_i < ncopia; k--, copia_i++) { const Copia *q = &copia[copia_i]; const Modelo *m = &modelos[q->m]; if (!grupo[q->g].ni || m->nc > LEN(col)) continue; float L[3] = {so.x * q->c + so.y * q->s, so.y * q->c - so.x * q->s, so.z}; Luz lu = l; if (q->g >= LEN(edif)) lu.amb += .14f; modelo_luz(m, L, H, &lu, col); VC *v = grupo[q->g].v + q->v; for (int j = 0; j < m->nv; j++) v[j].c = col[m->vc[j]]; }
    hecha = 1; M4 w = m4ejes(es, no, up, o), wv = m4mul(w, c->vp);
    if (suelo_v) { /* un 0,2 % más cerca de la cámara: misma imagen y sin pelear con el terreno */
        static float k0[3]; const Sol1 *s = sol_en(BRISA, so.z); float k[3]; int cambia = 0; for (int i = 0; i < 3; i++) { k[i] = s->a[i] + s->s[i] * fmaxf(so.z, 0); cambia |= fabsf(k[i] - k0[i]) > .006f; }
        if (cambia) { memcpy(k0, k, sizeof k); for (int i = 0; i < suelo_n; i++) { u32 a = suelo_c[i]; suelo_v[i].c = rgbaf((a & 255) / 255.f * k[0], (a >> 8 & 255) / 255.f * k[1], (a >> 16 & 255) / 255.f * k[2], 1); } }
        M4 z = w; for (int i = 0; i < 15; i++) if (i % 4 < 3) z.m[i] *= .998f; z = m4mul(z, c->vp); plat_estado(1, 0, 0); plat_color(&z, suelo_v, NULL, suelo_n); plat_estado(1, 1, 0); }
    for (int g = 0; g < NGR; g++) if (grupo[g].ni && (g < LEN(edif) || D < 6000)) { const float *W = w.m; float x = grupo[g].cx, y = grupo[g].cy, z = grupo[g].cz, X = x * W[0] + y * W[4] + z * W[8] + W[12], Y = x * W[1] + y * W[5] + z * W[9] + W[13], Z = x * W[2] + y * W[6] + z * W[10] + W[14]; if (cam_ve(c, X, Y, Z, grupo[g].r, 1.5f)) plat_color(&wv, grupo[g].v, grupo[g].x, tris_visibles(grupo[g].lado, grupo[g].ni, (g < LEN(edif) ? 2 : 3) * fmaxf(0, sqrtf(X * X + Y * Y + Z * Z) - grupo[g].r) / c->f)); }
}

/* Focos encendidos de noche: un punto y su charco de luz. */
static void focos(const Cam *k, V3 pos, double t, V3 sol)
{
    static const short f[][3] = {{-24, -24, 9}, {24, 24, 9}, {-24, 24, 9}, {24, -24, 9}, {-60, 9, 7}, {-100, -9, 7}, {-140, 9, 7}, {-190, -9, 7}, {-235, 9, 7}, {-274, 74, 9}, {-274, 6, 9}, {-150, -120, 7}, {-160, 60, 7}, {-160, 130, 7}, {-180, 184, 7}, {-153, -144, 8}, {-292, -158, 8}, {-310, -90, 7}, {-300, -40, 7}, {-153, 290, 7}};
    V3 up = a_inercial(BRISA, base_dir, t), es = v3(-up.y, up.x, 0), no = v3(0, 0, 1), o = sub(mul(up, cuerpos[BRISA].radio + BASE_H_M), pos); float n = 1 - suave(-.06f, .10f, dot(up, sol)); double D = len(o); if (n <= 0 || D > 9000) return;
    enum { N = 8 }; VC *v = plat_cuadro(LEN(f) * 2 * (N + 1) * sizeof(VC)); u16 *x = plat_cuadro(LEN(f) * 2 * N * 6); if (!v || !x) return; int m = 0, q = 0;
    for (int i = 0; i < LEN(f); i++) for (int l = 0; l < 2; l++) { V3 c = add(o, add(add(mul(es, f[i][0]), mul(no, f[i][1])), mul(up, l ? f[i][2] : .1))); float r = l ? 1.1f + (float)D * .0016f : 17; u32 k0 = l ? rgbaf(1, .93f, .75f, n) : rgbaf(.62f, .50f, .30f, .42f * n); V3 a = l ? k->d : es, b = l ? k->ar : no; if (!l) c = mul(c, .997);
        VC w = {c.x, c.y, c.z, k0}; int b0 = m; v[m++] = w; for (int j = 0; j < N; j++) { double g = 2 * M_PI * j / N; V3 p = add(c, add(mul(a, cos(g) * r), mul(b, sin(g) * r))); VC z = {p.x, p.y, p.z, k0 & 0xffffff}; v[m++] = z; x[q++] = b0; x[q++] = b0 + 1 + j; x[q++] = b0 + 1 + (j + 1) % N; } }
    plat_estado(1, 0, 1); plat_color(&k->vp, v, x, q); plat_estado(1, 1, 0);
}
static Luz luz_de(int c, V3 r, V3 sol)
{
    Luz l; memset(&l, 0, sizeof l); double D = len(r), R = cuerpos[c].radio, h = D > R ? sqrt(1 - R * R / (D * D)) : 0; float el = dot(r, sol) / D, d = aire_rel(c, D - R); const Sol1 *s = sol_en(c, el);
    l.sol = sol; l.luz = .95f * (c == LUMBRE ? 1 : suave(-.03f, .05f, el + h)); l.luz += (fminf(s->s[0], .82f) - l.luz) * d; l.calido = (1 - suave(0, .34f, el)) * d; l.amb = .17f + (.03f + .15f * d) * s->dia; return l;
}
/* Sombra de la nave sobre el suelo: ayuda a medir la altura al posarse. */
static void sombra(const Cam *k, const Barco *b, V3 pos, double t, V3 sol)
{
    int c = b->cuerpo; V3 up = norm(b->r); double R = cuerpos[c].radio, el = dot(up, sol), alt = len(b->r) - R; if (el < .10 || alt > 12000) return;
    double h = alt - suelo(c, a_fijo(c, up, t)); if (h > 450) return;
    float com; nave_masa(&b->v, &com, NULL, NULL); com -= nave_geo(&b->v)->lo; V3 e = qrot(b->q, v3(0, 0, 1)), p[2] = {mad(b->r, e, -com), mad(b->r, e, nave_alto(&b->v) - com)}; float an = nave_ancho(&b->v) * .55f, a = .55f * (1 - h / 450);
    for (int i = 0; i < 2; i++) { double z = len(p[i]) - R - suelo(c, a_fijo(c, norm(p[i]), t)); p[i] = mad(p[i], sol, -z / el); p[i] = mul(norm(p[i]), R + suelo(c, a_fijo(c, norm(p[i]), t)) + .12); }
    V3 d = sub(p[1], p[0]), n = norm(p[0]); d = sub(d, mul(n, dot(d, n))); d = len(d) > an ? norm(d) : norm(cross(n, k->d)); V3 q = cross(n, d); p[0] = mad(p[0], d, -an * .5); p[1] = mad(p[1], d, an * .5);
    VC *v = plat_cuadro(12 * sizeof(VC)); if (!v) return; static const s8 z[12] = {0, 1, 4, 0, 4, 3, 1, 2, 5, 1, 5, 4}; float bo = 1.25f + h * .006f; u32 co = (u32)(a * 255) << 24;
    for (int i = 0; i < 12; i++) { int j = z[i] / 3, l = z[i] % 3 - 1; V3 s = mul(sub(mad(p[j], q, l * an * bo), pos), .996); VC w = {s.x, s.y, s.z, l ? 0 : co}; v[i] = w; }
    plat_estado(1, 0, 0); plat_color(&k->vp, v, NULL, 12); plat_estado(1, 1, 0);
}
static void balizas(const Barco *b,const Cam *k,V3 pos,double t)
{
    if (b->energia<=0 || len(sub(b->r,pos))>140 || !nexo_puerto(b)) return;
    V3 com; nave_inercia(&b->v,&com,NULL);
    double z=hueco_z(&b->v,nave_geo(&b->v)->cab[0])+.15;
    VC *v=plat_cuadro(8*24*sizeof(VC)); if (!v) return;
    int n=0;
    for (int i=0;i<8;i++) {
        double a=i*M_PI/4;
        V3 p=add(sub(b->r,pos),qrot(b->q,sub(v3(.65*cos(a),.65*sin(a),z),com)));
        u32 col=b->enlace?TURQ_:i%2?ORO_:CREMA_;
        float r=.118f+.035f*cosf(4*t-a);
        for (int j=0;j<8;j++) {
            v[n++]=(VC){p.x,p.y,p.z,col};
            for (int h=0;h<2;h++) {
                double d=(j+h)*M_PI/4;
                V3 q=mad(mad(p,k->d,cos(d)*r),k->ar,sin(d)*r);
                v[n++]=(VC){q.x,q.y,q.z,col&0xffffff};
            }
        }
    }
    plat_estado(1,0,1); plat_color(&k->vp,v,NULL,n); plat_estado(1,1,0);
}
static Cam cam_contactos;
int escena_localiza(V3 r,float *x,float *y)
{
    return proyecta(&cam_contactos,sub(r,cam_contactos.pos),x,y);
}

void escena_vuelo(const Barco *b, double t, Vista *vi, int precarga)
{
    tic(); preparar(); int c = b->cuerpo; V3 up = norm(b->r), sol = dir_sol(c, b->r, t), es = norm(cross(v3(0, 0, 1), up)), no = cross(up, es);
    V3 h = add(mul(es, cos(vi->giro)), mul(no, sin(vi->giro))), mira = norm(add(mul(h, cos(vi->alza)), mul(up, -sin(vi->alza)))); if (sacudida > 0) mira = norm(add(mira, azv(.018f * sacudida)));
    int servicio=b==&act && en_vuelo && (act.enlace || nexo_automatico());
    V3 foco=b==&act && eva_activa()?eva_foco():servicio?nexo_foco():b->r;
    float distancia=vi->dist;
    V3 vertical=up;
    int enlace=op_camara(b,&foco,&mira,&vertical,&distancia);
    /* Reservar sitio para las zapatas sobre la brújula. */
    if (!enlace && !servicio && b==&act && !eva_activa()) {
        if (escolta_ver(0) || escolta_ver(1))
            foco=mad(foco,up,-.17*distancia);
        else if (b->patas) foco=mad(foco,up,-.14*distancia);
    }
    if (enlace) {
        up=norm(foco); sol=dir_sol(c,foco,t);
        if (fabs(dot(mira,vertical))>.9999) vertical=v3(0,0,1);
    }
    V3 pos = mad(foco, mira, -distancia); const Cuerpo *k = &cuerpos[c]; double alt = len(pos) - k->radio; if (alt < 9000 && hay_terreno(c)) { double s = suelo(c, a_fijo(c, norm(pos), t)) + 1.8; if (alt < s) { pos = mul(norm(pos), k->radio + s); alt = s; mira = norm(sub(foco, pos)); } }
    float fov=enlace?2*atanf(tanf(.475f)/op_zoom()):.95f;
    float ce = clampf(distancia * .06f, .3f, 40); Cam lej = camara(pos, mira, vertical, fov, .05f, 5000), cer = camara(pos, mira, vertical, fov, ce, 290000);
    cam_contactos=cer;
    /* entre 36 y 52 km el terreno se funde sobre la esfera con textura */
    float f = hay_terreno(c) ? 1 - suave(36000, 52000, alt) : 0; fondo(&lej, c, pos, t, sol, f < 1); Luz l = luz_de(c, enlace?foco:b->r, sol);
    int trabajo=!enlace && b->estado!=S_PERDIDA && b->patas && b->energia>0 &&
        (c==NACAR || c==GUIJA) && alt<9000 && dot(norm(b->r),sol)<.15 &&
        len(b->r)-k->radio-suelo(c,a_fijo(c,norm(b->r),t))<115;
    if (alt < 80000) terreno_dib(&cer, c, pos, t, sol, precarga, f, trabajo?&b->r:NULL);
    if (c == BRISA && f > 0) { const Sol1 *s = sol_en(c, dot(up, sol)); float q = fmaxf(dot(up, sol), 0); plat_estado(0, 0, 0); nubes(&lej, mul(pos, -1), t, f * clampf((alt - 9000) / 20000, 0, 1), rgbaf(s->a[0] * 1.5f + s->s[0] * q, s->a[1] * 1.5f + s->s[1] * q, s->a[2] * 1.5f + s->s[2] * q, 0)); }
    plat_estado(1, 1, 0); if (c == BRISA && alt < 12000) { base_dib(&cer, pos, t, l); focos(&cer, pos, t, sol); }
    const Barco *contacto=b==&act?nexo_seguida():NULL;
    V3 orbital,vel;
    int proximidad=b==&act && b->estado==S_VUELO && op_orbital(c,t,&orbital,&vel) && len(sub(orbital,b->r))<350;
    if (trabajo || servicio || proximidad || (contacto && len(sub(contacto->r,b->r))<350)) {
        /* Luz de trabajo de las cámaras de atraque durante el eclipse. */
        float f=1-suave(.05f,.52f,l.luz);
        l.amb+=.15f*f;
        if (f>0) {
            l.sol=norm(lerp3(l.sol,norm(mad(mul(mira,-1),cer.ar,.6)),f));
            l.luz+=.41f*f;
        }
    }
    if (b->estado != S_PERDIDA && !(enlace && b==&act)) { sombra(&cer, b, pos, t, sol); nave_dib(&b->v, sub(b->r, pos), b->q, &cer, l, b->empuje > 0 ? b->gas : 0, b->patas, b->solares, b->semi, clampf(densidad(c, len(b->r) - k->radio) / 1.225f, 0, 1), 0);
        V3 vs = barco_vsup(b); double ve = len(vs), rho = densidad(c, len(b->r) - k->radio); if (ve > 900 && rho > 1e-5) { float q = clampf(sqrt(rho) * pow(ve / 1000, 3) * .32, 0, 1); if (q > .03f) plasma(&cer,b,pos,mul(vs,1/ve),sqrtf(q)); } }
    if (b==&act && !enlace && en_vuelo) for (int i=0;i<2;i++) {
        const Barco *o=escolta_ver(i);
        if (!o || o->cuerpo!=c) continue;
        V3 d=sub(o->r,pos);
        if (!cam_ve(&cer,d.x,d.y,d.z,nave_alto(&o->v)+nave_ancho(&o->v),1)) continue;
        if (len(d)<100) sombra(&cer,o,pos,t,sol);
        nave_dib(&o->v,d,o->q,&cer,l,o->empuje>0?o->gas:0,o->patas,o->solares,0,1,0);
    }
    for (int i = 0; i < NFLOTA; i++) if (pa.flota[i].usada && pa.flota[i].cuerpo == c) { Barco *o = &pa.flota[i]; if (o->estado == S_POSADA) barco_posado(o, t); V3 d = sub(o->r, pos); if (len(d) < 12000) nave_dib(&o->v, d, o->q, &cer, l, -1, o->patas, o->solares, 0, 0, 0); }
    for (int i = 0; i < LEN(restos); i++) if (restos[i].usado) { Resto *r = &restos[i]; nave_dib(&r->n, sub(r->p, pos), r->q, &cer, l, -1, 0, 0, 0, 1, 0); }
    if (servicio) {
        balizas(&act,&cer,pos,t);
        for (int i=0;i<NFLOTA;i++) {
            const Barco *o=pa.flota+i;
            if (o->usada && o->cuerpo==act.cuerpo && (act.enlace?o->enlace==act.enlace:act.objetivo==128+i))
                balizas(o,&cer,pos,t);
        }
    }
    eva_dib(b,&cer,pos,l,t);
    if ((en_vuelo && b==&act) || enlace) op_escena(b,t,&cer,pos,l);
    fragmentos(&cer,pos,sol);
    ondas(&cer,pos,c);
    particulas(&cer, pos, clampf(l.luz + l.amb, 0, 1)); plat_estado(0, 0, 0);
}
void escena_base(double t, float fase, int foco)
{
    tic(); preparar(); static float fe = -160, fn = 0, fd = 420; float te = foco < 0 ? -170 : edif[foco].e, tn = foco < 0 ? 0 : edif[foco].n, td = foco < 0 ? 430 : foco == 0 ? 95 : 130; fe += (te - fe) * .06f; fn += (tn - fn) * .06f; fd += (td - fd) * .06f;
    V3 up = a_inercial(BRISA, base_dir, t), es = v3(-up.y, up.x, 0), no = v3(0, 0, 1), sol = dir_sol(BRISA, mul(up, cuerpos[BRISA].radio), t); double R = cuerpos[BRISA].radio + BASE_H_M; V3 obj = add(mul(up, R + 14), add(mul(es, fe), mul(no, fn))); float g = .55f + .14f * sinf(fase * .11f); V3 mira = norm(add(add(mul(es, cosf(g) * .95f), mul(no, sinf(g) * .95f)), mul(up, -.27f))), pos = mad(obj, mira, -fd); pos = add(pos, mul(cross(mira, up), 0));
    pos = mad(pos, cross(mira, up), -fd * .20f); Cam lej = camara(pos, mira, up, .8f, .05f, 5000), cer = camara(pos, mira, up, .8f, 2, 200000); static int ya; fondo(&lej, BRISA, pos, t, sol, 0); terreno_dib(&cer, BRISA, pos, t, sol, !ya, 1, NULL); ya = 1; Luz l = luz_de(BRISA, pos, sol); base_dib(&cer, pos, t, l); focos(&cer, pos, t, sol); plat_estado(0, 0, 0);
}
/* La nave descansa en el suelo aunque algún lateral baje más que ella. */
double hangar_suelo(const Nave *v) { return .1 - (v->n ? nave_geo(v)->lo : 0); }
void escena_hangar(const Nave *v, float giro, float alza, float dist, float altu, uint64_t resalta, const Montaje *mo)
{
    tic(); preparar(); d2_fin(); rectv(0, 0, ANCHO, ALTO, 0xff3c2c20u, 0xff20160fu); d2_fin();
    V3 mira = v3(-cos(giro) * cos(alza), -sin(giro) * cos(alza), -sin(alza)); double sala = fmax(30, dist + 8); /* las naves altas necesitan una sala mayor que la cámara */ Cam c0 = camara(v3(0, 0, 0), mira, v3(0, 0, 1), .8f, .2f, fmaxf(400, dist * 4)); V3 pos = add(v3(0, 0, altu), mul(mira, -dist)); pos = mad(pos, c0.d, dist * .02); Cam c = c0; c.pos = pos;
    plat_estado(1, 1, 0); /* suelo con rejilla y muros */
    VC *q = plat_cuadro(1200 * sizeof(VC)); int n = 0; if (q) {
        #define VV(X, Y, Z, C) do { VC w = {(float)((X) - pos.x), (float)((Y) - pos.y), (float)((Z) - pos.z), C}; q[n++] = w; } while (0)
        for (int i = 0; i < 24; i++) { double a = M_PI / 12 * i, b = M_PI / 12 * (i + 1), r = sala, al = sala * 1.55; u32 c1 = 0xff3a2d24u, c2 = 0xff2a1f17u, m1 = i % 6 == 0 ? 0xff5a463au : i & 1 ? 0xff352820u : 0xff392c23u, m2 = 0xff1c130du; VV(0, 0, 0, 0xff6e5a4cu); VV(r * cos(a), r * sin(a), 0, c1); VV(r * cos(b), r * sin(b), 0, c1); (void)c2; VV(r * cos(a), r * sin(a), 0, m1); VV(r * cos(b), r * sin(b), 0, m1); VV(r * cos(b), r * sin(b), al, m2); VV(r * cos(a), r * sin(a), 0, m1); VV(r * cos(b), r * sin(b), al, m2); VV(r * cos(a), r * sin(a), al, m2); }
        for (int k = 0; k < 2; k++) for (int i = 0; i < 48; i++) { double a = 2 * M_PI * i / 48, b = 2 * M_PI * (i + 1) / 48, r0 = k ? 8 : 3, r1 = r0 + (k ? .12 : .08); u32 cc = k ? 0xff4e6bf2u : 0xff8a7a6cu; VV(r0 * cos(a), r0 * sin(a), .02, cc); VV(r1 * cos(a), r1 * sin(a), .02, cc); VV(r1 * cos(b), r1 * sin(b), .02, cc); VV(r0 * cos(a), r0 * sin(a), .02, cc); VV(r1 * cos(b), r1 * sin(b), .02, cc); VV(r0 * cos(b), r0 * sin(b), .02, cc); }
        plat_color(&c.vp, q, NULL, n); }
    { Luz l; memset(&l, 0, sizeof l); l.sol = norm(add(add(mul(c.at, .55), mul(c.d, -.6)), v3(0, 0, .75))); l.luz = .82f; l.amb = .30f; V3 com; Q id = {1, 0, 0, 0}; double z0 = mo ? mo->z0 : hangar_suelo(v);
        if (v->n) { nave_inercia(v, &com, NULL); com.z += z0; nave_dib(v, sub(com, pos), id, &c, l, -1, 1, 0, 0, 1, resalta); }
        for (int i = 0; mo && i < mo->n; i++) { const Suelta *s = &mo->s[i]; if (!s->v->n) continue; const Inst *r = &nave_geo(s->v)->in[0]; nave_inercia(s->v, &com, NULL); V3 d = rotz(v3(com.x - r->x, com.y - r->y, com.z - r->z), s->giro); d.z += z0; nave_dib(s->v, sub(add(s->pos, d), pos), qaxis(v3(0, 0, 1), s->giro), &c, l, -1, 1, 0, 0, 1, s->brilla ? ~0ull : 0); } }
    plat_estado(0, 0, 0);
}
void escena_planeta(int c, double t, float giro, float dist, float px)
{
    tic(); double g = cuerpo_giro(c, t) + giro; V3 up = v3(0, 0, 1), d = norm(v3(cos(g), sin(g), .28)), pos = mul(d, cuerpos[c].radio * dist), mira = norm(mul(pos, -1)); V3 der = norm(cross(mira, up)); mira = norm(mad(mira, der, -px)); Cam lej = camara(pos, mira, up, .8f, .05f, 5000); V3 sol = norm(add(add(mul(d, .45), mul(der, -.8)), v3(0, 0, .25)));
    plat_estado(0, 0, 0); plat_color(&lej.vp, estrellas, NULL, nestrellas * 3); cuerpo_dib(&lej, c, mul(pos, -1), t, sol, 1);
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
    M4 vp = {{0}}; V3 mi = v3(-cosf(a), 0, -sinf(a)), at = mul(mi, -1), d = v3(0, 1, 0), ar = cross(at, d); Cam c; memset(&c, 0, sizeof c); c.at = at; c.d = d; c.ar = ar; c.f = 0; V3 lejos = mul(mi, D); /* f = 0: nada se descarta ni se simplifica */
    vp.m[0] = d.x * kx; vp.m[4] = d.y * kx; vp.m[8] = d.z * kx; vp.m[1] = ar.x * k; vp.m[5] = ar.y * k; vp.m[9] = ar.z * k; vp.m[2] = -at.x / (2 * D) * .2f; vp.m[6] = -at.y / (2 * D) * .2f; vp.m[10] = -at.z / (2 * D) * .2f; vp.m[12] = (x + w / 2) * 2 / ANCHO - 1; vp.m[13] = 1 - (y + h / 2) * 2 / ALTO; vp.m[14] = .2f; vp.m[15] = 1; c.vp = vp;
    Luz l; memset(&l, 0, sizeof l); l.sol = norm(v3(.6, -.55, .6)); l.luz = .85f; l.amb = .32f; plat_estado(1, 1, 0); Q q = qaxis(v3(0, 0, 1), giro);
    /* limpia la profundidad del recuadro con un fondo lejano */
    VC f[6]; VC *z = plat_cuadro(sizeof f); if (z) { float X0 = x, X1 = x + w, Y0 = y, Y1 = y + h; VC g[6] = {{X0, Y0, .45f, 0}, {X1, Y0, .45f, 0}, {X1, Y1, .45f, 0}, {X0, Y0, .45f, 0}, {X1, Y1, .45f, 0}, {X0, Y1, .45f, 0}}; memcpy(z, g, sizeof g); plat_estado(0, 1, 0); plat_color(&M2D, z, NULL, 6); plat_estado(1, 1, 0); }
    if (v) { V3 com; nave_inercia(v, &com, NULL); com.z -= nave_geo(v)->lo + al / 2; nave_dib(v, add(lejos, rotz(com, giro)), q, &c, l, -1, 0, 0, 0, 1, 0); }
    else {
        if (piloto) { l.amb = .48f; l.luz = .72f; }
        M4 mm = m4q(q, add(lejos, v3(0, 0, -lo - al / 2)));
        malla_dib(o, &mm, &c, &l);
    }
    plat_estado(0, 0, 0);
}
void movil_mini(float x,float y,float tam,float giro)
{
    preparar();
    int m=modelo("rover_tejon");
    if (m>=0) mini(NULL,&modelos[m],0,x,y,tam,tam,giro);
}
void puesto_mini(float x,float y,float tam,float giro)
{
    preparar();
    int m=modelo("puesto_nimbo");
    if (m>=0) mini(NULL,&modelos[m],0,x,y,tam,tam,giro);
}
void edificio_mini(int taller,float giro)
{
    int m=modelo(taller?"hangar":"plataforma");
    if (m>=0) mini(NULL,modelos+m,0,523,98,292,131,giro);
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
    /* Se mira hacia el morro (+Z) con +Y arriba: la derecha de la pantalla es -X. */
    M4 w = {{0}}; float kx = r * 2 / ANCHO, ky = r * 2 / ALTO; V3 e[3] = {X, Y, Z}; for (int i = 0; i < 3; i++) { w.m[i * 4] = -e[i].x * kx; w.m[i * 4 + 1] = e[i].y * ky; w.m[i * 4 + 2] = -e[i].z * .1f; } w.m[12] = x * 2 / ANCHO - 1; w.m[13] = 1 - y * 2 / ALTO; w.m[14] = .3f; w.m[15] = 1;
    u16 *ix = plat_cuadro(esfn[0] * 2); if (!ix) return; int n = 0; for (int i = 0; i < esfn[0]; i += 6) { const VT *a = &esf[0][esfi[0][i]], *q = &esf[0][esfi[0][i + 2]]; if ((a->x + q->x) * X.z + (a->y + q->y) * Y.z + (a->z + q->z) * Z.z > -.12f) { memcpy(ix + n, esfi[0] + i, 12); n += 6; } } plat_tex(&w, esf[0], ix, n, tactitud, 0xffffffffu);
    /* Los puntos cardinales pertenecen al horizonte local y giran con él. */
    V3 puntos[4]={X,mul(Y,-1),mul(X,-1),Y};
    for (int i=0;i<4;i++) if (puntos[i].z>=-1e-4) {
        float a=x-puntos[i].x*r*.81f, c=y-puntos[i].y*r*.81f;
        if (hypotf(a-x,c-y)<r*.29f) continue;
        disco(a,c,10,0xdb21170eu);
        texto(T_PEQ,a,c-11,i?CREMA_:ORO_,CEN,"%c","NESO"[i]);
    }
    V3 v = referencia_orbital(b) ? b->vel : barco_vsup(b); V3 p = norm(v), nn = barco_objetivo(b,t,SAS_NORMAL), ra = cross(p, nn), nd = b->nodo ? barco_objetivo(b, t, SAS_NODO) : p; struct { V3 d; int k; } mk[7] = {{p, 0}, {mul(p, -1), 1}, {nn, 2}, {mul(nn, -1), 3}, {ra, 4}, {mul(ra, -1), 5}, {nd, 6}};
    for (int i = len(v) > .6 ? 0 : 6; i < (b->nodo ? 7 : 6); i++) { V3 q = qrot(iq, mk[i].d); if (q.z < 0.02) continue; float a = x - q.x * r, c = y - q.y * r, s = r * .11f; u32 k = i < 2 ? 0xff50e0d8u : i < 4 ? 0xffe070d0u : i < 6 ? 0xfff0c860u : 0xff4e8cffu;
        if (i == 6) { tri2(a, c - s * 1.3f, a - s, c, a + s, c, k); tri2(a, c + s * 1.3f, a - s, c, a + s, c, k); disco(a, c, s * .4f, 0xff20140eu); continue; }
        if (i == 2) { linea(a - s, c + s * .7f, a, c - s, 2.4f, k); linea(a, c - s, a + s, c + s * .7f, 2.4f, k); linea(a - s, c + s * .7f, a + s, c + s * .7f, 2.4f, k); continue; } if (i == 3) { linea(a - s, c - s * .7f, a, c + s, 2.4f, k); linea(a, c + s, a + s, c - s * .7f, 2.4f, k); linea(a - s, c - s * .7f, a + s, c - s * .7f, 2.4f, k); continue; }
        arco(a, c, s * .75f, s * .75f + 2.4f, 0, 6.2832f, k); if (i == 0) { disco(a, c, 2, k); linea(a - s * 1.6f, c, a - s * .8f, c, 2.4f, k); linea(a + s * .8f, c, a + s * 1.6f, c, 2.4f, k); linea(a, c - s * 1.6f, a, c - s * .8f, 2.4f, k); } if (i == 1) { linea(a - s * .5f, c - s * .5f, a + s * .5f, c + s * .5f, 2.4f, k); linea(a + s * .5f, c - s * .5f, a - s * .5f, c + s * .5f, 2.4f, k); } if (i == 4) for (int j = 0; j < 4; j++) { float an = .785f + j * 1.571f; linea(a + cosf(an) * s * .8f, c + sinf(an) * s * .8f, a + cosf(an) * s * 1.5f, c + sinf(an) * s * 1.5f, 2.2f, k); } if (i == 5) disco(a, c, s * .35f, k); }
    V3 contacto;
    if (op_rumbo(b,t,&contacto)) {
        V3 q=qrot(iq,norm(contacto));
        if (q.z<0) q=norm(v3(q.x,q.y,0));
        marco(x-q.x*r*.92f-6,y-q.y*r*.92f-6,12,12,2,CORAL_);
    }
    linea(x - r * .34f, y, x - r * .13f, y, 3.4f, ORO_); linea(x + r * .13f, y, x + r * .34f, y, 3.4f, ORO_); linea(x - r * .13f, y, x, y + r * .10f, 3.4f, ORO_); linea(x, y + r * .10f, x + r * .13f, y, 3.4f, ORO_); disco(x, y, 2.4f, ORO_); d2_fin();
}

/* --- mapa --- */
static V3 foco_pos(const Barco *b, int f, double t) { return f < 0 ? add(cuerpo_abs(b->cuerpo, t), b->r) : cuerpo_abs(f, t); }
static V3 mp_cam, mp_c[NCUERPOS]; static Cam mc;
/* El mapa dibuja esferas de radio medio. El rayo sale de la cámara
   del último cuadro y corta exclusivamente el hemisferio visible. */
int mapa_superficie(int cuerpo,float x,float y,V3 *u)
{
    if (!(mc.f>0)) return 0;
    V3 d=norm(mad(mad(mul(mc.at,-1),mc.d,(x-ANCHO*.5)/mc.f),mc.ar,(ALTO*.5-y)/mc.f));
    V3 p=mp_c[cuerpo];
    double r=cuerpos[cuerpo].radio,s=dot(p,d),h=r*r-dot(cross(p,d),cross(p,d));
    if (h<0 || s<=sqrt(h)) return 0;
    *u=norm(sub(mul(d,s-sqrt(h)),p));
    return 1;
}
int mapa_visible(int cuerpo,V3 u,float *x,float *y)
{
    double radio=cuerpos[cuerpo].radio;
    return dot(u,mp_c[cuerpo]) < -radio && mapa_punto(cuerpo,mul(u,radio),x,y);
}
int mapa_punto(int cuerpo, V3 r, float *x, float *y)
{
    V3 p = add(mp_c[cuerpo],r);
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
    V3 origen = mp_c[b->cuerpo];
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
    double D = len(q); V3 d = mul(q, 1 / D); for (int i = 0; i < NCUERPOS; i++) { V3 p = mp_c[i]; double s = dot(p, d); if (s > 0 && s < D) { V3 e = sub(p, mul(d, s)); if (dot(e, e) < cuerpos[i].radio * cuerpos[i].radio) return .12f; } } return 1;
}
static double exc(const Orbita *o, double nu) { double k = floor((nu + M_PI) / (2 * M_PI)); nu -= k * 2 * M_PI; return 2 * atan2(sqrt(1 - o->e) * sin(nu / 2), sqrt(1 + o->e) * cos(nu / 2)) + k * 2 * M_PI; }
/* Las elipses se recorren por anomalía excéntrica: puntos bien repartidos aunque sean muy alargadas. */
static void ruta(const Orbita *o, V3 centro, double n0, double n1, u32 c, float g, int fund)
{
    enum { N = 128 }; float px = 0, py = 0; int ok = 0, el = o->e < 1 && isfinite(o->a); double b = el ? o->a * sqrt(1 - o->e * o->e) : 0; if (el) { n0 = exc(o, n0); n1 = exc(o, n1); } centro = sub(centro, mp_cam);
    for (int i = 0, k = 0, m = 1; i <= N; i++, k = 0) for (; k < (i ? m : 1); k++) { /* los tramos largos en pantalla se parten */
        double f = i ? (i - 1 + (k + 1.) / m) / N : 0, u = n0 + (n1 - n0) * f; V3 q = add(centro, el ? add(mul(o->ex, o->a * (cos(u) - o->e)), mul(o->ey, b * sin(u))) : orbita_punto(o, u)); float x, y; int v = proyecta(&mc, q, &x, &y) && fabsf(x) < 6000 && fabsf(y) < 6000;
        if (i && m == 1) { float d = v && ok ? hypotf(x - px, y - py) : 0; if (d > 24 && fmaxf(x, px) > 0 && fminf(x, px) < ANCHO && fmaxf(y, py) > 0 && fminf(y, py) < ALTO) { m = (int)fminf(d / 12 + 1, 24); k = -1; continue; } }
        if ((fund >= 0 || i % 4 < 3) && v && ok && fmaxf(x, px) > 0 && fminf(x, px) < ANCHO && fmaxf(y, py) > 0 && fminf(y, py) < ALTO) linea(px, py, x, y, g, conalfa(c, tapado(q) * (fund > 0 ? .25f + .75f * f : 1))); px = x; py = y; ok = v; if (k == m - 1) { m = 1; break; } }
}
/* Rótulos: cada uno busca un hueco libre cerca de su sitio; si no lo hay, no se pone. */
static struct { float x, y, w; } rot[40]; static int nrot;
static void rotulo(float x, float y, float dy, u32 c, const char *s)
{
    float w = ancho_texto(T_PEQ, s) + 6, h = 19; if (nrot == LEN(rot)) return;
    for (int k = 0; k < 4; k++, y += dy) { int libre = 1; for (int i = 0; i < nrot; i++) if (fabsf(rot[i].x - x) < (rot[i].w + w) / 2 && fabsf(rot[i].y - y) < h) libre = 0; if (!libre) continue;
        rot[nrot].x = x; rot[nrot].y = y; rot[nrot++].w = w; texto(T_PEQ, x + 1, y + 1, 0xc0100a06u, CEN, "%s", s); texto(T_PEQ, x, y, c, CEN, "%s", s); return; }
}
static void marca(V3 q, V3 centro, u32 c, const char *s, double val)
{
    float x, y, cx, cy; if (!proyecta(&mc, sub(q, mp_cam), &x, &y) || x < -40 || x > ANCHO + 40 || y < -40 || y > ALTO + 40) return;
    if (proyecta(&mc, sub(centro, mp_cam), &cx, &cy) && hypotf(x - cx, y - cy) < 14) return; /* órbita diminuta: solo estorbaría */
    char z[64]; if (val >= 1e9) snprintf(z, sizeof z, "%s %.1f M km", s, val / 1e9); else if (val > 1e6) snprintf(z, sizeof z, "%s %.0f km", s, val / 1000); else if (val > 0) snprintf(z, sizeof z, "%s %.1f km", s, val / 1000); else snprintf(z, sizeof z, "%s", s);
    tri2(x, y, x - 6, y - 11, x + 6, y - 11, c); rotulo(x, y - 33, -20, c, z);
}
static void tramos(const Tramo *tr, int n, const u32 *col, int fund, double t, int apsides)
{
    for (int i = 0; i < n; i++) { const Tramo *s = &tr[i]; const Orbita *o = &s->o; V3 ce = cuerpo_abs(s->cuerpo, i ? (cuerpos[s->cuerpo].padre == tr[0].cuerpo ? s->t0 : t) : t); double a = o->nu, b;
        if (s->fin == FIN_NADA && o->e < 1) b = a + 2 * M_PI; else { V3 r; kepler(o->mu, s->r, s->v, fmin(s->t1, s->t0 + 1e9) - s->t0, &r, NULL); b = atan2(dot(r, o->ey), dot(r, o->ex)); while (b < a) b += 2 * M_PI; if (s->t1 - s->t0 < o->per * .001) b = a; }
        ruta(o, ce, a, b, col[i % 4], i ? 2.2f : 2.6f, fund ? !i : -1); double R = cuerpos[s->cuerpo].radio; double na = b - a >= 2 * M_PI - .01 ? 1 : 0; double pp = 0; while (pp < a) pp += 2 * M_PI; double aa = M_PI; while (aa < a) aa += 2 * M_PI;
        if (apsides && o->pe > R * .3 && (na || pp <= b)) marca(add(ce, orbita_punto(o, 0)), ce, col[i % 4], "Pe", o->pe - R); if (apsides && o->e < 1 && (na || aa <= b)) marca(add(ce, orbita_punto(o, M_PI)), ce, col[i % 4], "Ap", o->ap - R);
        if (s->fin == FIN_ENCUENTRO || s->fin == FIN_ESCAPE) { char z[48]; snprintf(z, sizeof z, s->fin == FIN_ESCAPE ? "Sale de %s" : "Llega a %s", cuerpos[s->fin == FIN_ESCAPE ? s->cuerpo : s->destino].nombre); marca(add(ce, orbita_punto(o, b)), ce, col[(i + 1) % 4], z, 0); } }
}
void escena_mapa(const Barco *b, double t, VistaMapa *m, const Tramo *tr, int nt, const Tramo *tn, int nn)
{
    tic(); V3 f = foco_pos(b, m->foco, t), mira = norm(v3(-cos(m->giro) * cos(m->alza), -sin(m->giro) * cos(m->alza), -sin(m->alza))), up = v3(0, 0, 1); mp_cam = mad(f, mira, -m->dist); nrot = 0; for (int i = 0; i < NCUERPOS; i++) mp_c[i] = sub(cuerpo_abs(i, t), mp_cam); Cam lej = camara(mp_cam, mira, up, .8f, .05f, 5000); mc = lej; plat_estado(0, 0, 0); plat_color(&lej.vp, estrellas, NULL, nestrellas * 3); d2_fin();
    int c = m->foco < 0 ? b->cuerpo : m->foco; for (int i = 1; i < NCUERPOS; i++) { V3 r, v; cuerpo_estado(i, t, &r, &v); int p = cuerpos[i].padre; double esc = cuerpos[i].a / m->dist; if (esc < .02 || (p == BRISA && esc < .06)) continue; Orbita o = orbita(cuerpos[p].mu, r, v); ruta(&o, cuerpo_abs(p, t), o.nu - 2 * M_PI, o.nu, i == c ? 0xb0a89888u : 0x70a89888u, 1.6f, 1); }
    d2_fin(); /* de lejos a cerca */
    int od[NCUERPOS]; for (int i = 0; i < NCUERPOS; i++) od[i] = i; for (int i = 0; i < NCUERPOS; i++) for (int j = i + 1; j < NCUERPOS; j++) if (len(mp_c[od[i]]) < len(mp_c[od[j]])) { int q = od[i]; od[i] = od[j]; od[j] = q; }
    for (int k = 0; k < NCUERPOS; k++) { int i = od[k]; V3 p = mp_c[i]; V3 sol = i ? norm(mul(cuerpo_abs(i, t), -1)) : v3(0, 0, 1); if (i == LUMBRE) { float ra = cuerpos[0].radio / len(p); if (dot(p, mira) > 0) brillo(&lej, norm(p), fmaxf(ra * 1.1f, .006f), fmaxf(ra * 5, .06f), 0xffe8faffu, 0xffa0e0ffu, 0x004090ffu); } cuerpo_dib(&lej, i, p, t, sol, 0); }
    static const u32 c1[4] = {0xfff0d060u, 0xff70b0ffu, 0xffc080f0u, 0xff80e090u}, c2[4] = {0xff4e8cffu, 0xff60d0f0u, 0xffd090e0u, 0xff90f0b0u}; if (b->estado == S_VUELO) { tramos(tr, nt, c1, 1, t, !b->nodo); if (nn) tramos(tn, nn, c2, 0, t, 0); }
    for (int i = 0; i < NCUERPOS; i++) { float x, y; V3 p = mp_c[i]; if (!proyecta(&lej, p, &x, &y)) continue; double esc = cuerpos[i].padre >= 0 ? cuerpos[i].a / m->dist : 9; if (cuerpos[i].padre == BRISA && esc < .06) continue; float r = cuerpos[i].radio / len(p) * lej.f; if (r < 200) rotulo(x, y + fmaxf(r, 3) + 5, 19, 0xffd0c8c0u, cuerpos[i].nombre); }
    for (int i = 0; i < NFLOTA; i++) if (pa.flota[i].usada) { Barco *q = &pa.flota[i]; if (q->estado == S_POSADA) barco_posado(q, t); float x, y; V3 p = sub(add(cuerpo_abs(q->cuerpo, t), q->r), mp_cam); if (len(q->r) / m->dist > .02 && proyecta(&lej, p, &x, &y)) { marco(x - 4, y - 4, 8, 8, 2, conalfa(0xffc0d0a0u, tapado(p))); } }
    float x, y; V3 p = sub(add(cuerpo_abs(b->cuerpo, t), b->r), mp_cam); if (b->usada && proyecta(&lej, p, &x, &y)) { u32 k = conalfa(0xffffffffu, fmaxf(tapado(p), .5f)); tri2(x, y - 9, x - 7, y + 6, x + 7, y + 6, k); tri2(x, y - 4, x - 4, y + 4, x + 4, y + 4, CORAL_); }
    if (b->nodo && !b->nodo_inic && b->estado == S_VUELO) { /* con el nodo ya iniciado lo pinta vuelo.c */ int cc; V3 r; nodo_dv_mundo(b, t, &cc, &r, NULL); V3 q = sub(add(cuerpo_abs(cc, t), r), mp_cam); if (proyecta(&lej, q, &x, &y)) { disco(x, y, 9, 0xff20140eu); arco(x, y, 6, 9, 0, 6.2832f, CORAL_); disco(x, y, 3, CREMA_); } }
    d2_fin();
}
