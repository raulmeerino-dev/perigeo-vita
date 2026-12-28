#include "dib.h"
#include <stdarg.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#include "stb_image.h"
const M4 M2D = {{2.f / ANCHO, 0, 0, 0, 0, -2.f / ALTO, 0, 0, 0, 0, 1, 0, -1, 1, 0.5f, 1}};
Modelo modelos[96]; int nmodelos;
static int tfuente;
typedef struct { u16 x, y, w, h; short ox, oy; float av; } Glifo;
static Glifo glifos[4][256]; static int alto_f[4], base_f[4];

int textura_jpg(const char *nombre, int alfa, int repetir)
{
    int n, w, h, k, t = 0; u8 *d = plat_leer(nombre, &n); if (!d) return 0;
    u8 *p = stbi_load_from_memory(d, n, &w, &h, &k, 4); free(d); if (!p) return 0;
    if (alfa) for (int i = 0; i < w * h; i++) { p[i * 4 + 3] = p[i * 4]; p[i * 4] = p[i * 4 + 1] = p[i * 4 + 2] = 255; }
    t = plat_textura(w, h, (u32 *)p, repetir); stbi_image_free(p); return t;
}
static int uc(const char **s)
{
    const u8 *p = (const u8 *)*s; int c = *p++;
    int k = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : 0; if (k) c &= 63 >> k;
    for (; k > 0; k--, p++) { if ((*p & 0xc0) != 0x80) { c = '?'; break; } c = c << 6 | (*p & 63); } /* un texto recortado puede partir una letra */
    *s = (const char *)p; return c;
}
static int hueco(int c) { return c < 256 ? c : c == 0x2013 ? 128 : c == 0x2026 ? 129 : c == 0x2192 ? 130 : c == 0x2190 ? 131 : 0; }
static u32 *tono_v; static float (*tono_n)[2];
static u32 mezcla32(u32 h, u32 a) { h = (h ^ a) * 0x9E3779B1u; return h ^ h >> 15; }
/* Ordena los triángulos por su lado mayor: de lejos basta con dibujar los primeros. tam: un valor cada 16 triángulos. */
typedef struct { float l; u16 i[3]; } Tri_;
static int por_lado(const void *a, const void *b) { float x = ((const Tri_ *)a)->l, y = ((const Tri_ *)b)->l; return x < y ? 1 : x > y ? -1 : 0; }
float *ordena_tris(const float *pos, int paso, u16 *idx, int ni)
{
    int n = ni / 3; Tri_ *t = malloc(n * sizeof *t + 1); float *r = malloc((n / 16 + 1) * 4);
    for (int i = 0; i < n; i++) { t[i].l = 0; for (int k = 0; k < 3; k++) { t[i].i[k] = idx[i * 3 + k]; const float *a = pos + idx[i * 3 + k] * paso, *b = pos + idx[i * 3 + (k + 1) % 3] * paso; float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2]; t[i].l = fmaxf(t[i].l, x * x + y * y + z * z); } }
    qsort(t, n, sizeof *t, por_lado); for (int i = 0; i < n; i++) { memcpy(idx + i * 3, t[i].i, 6); if (i % 16 == 0) r[i / 16] = sqrtf(t[i].l); }
    free(t); return r;
}
int tris_visibles(const float *lado, int ni, float min) { int a = 0, b = (ni / 3 + 15) / 16; while (a < b) { int m = (a + b) / 2; if (lado[m] >= min) a = m + 1; else b = m; } a *= 48; return a < ni ? a : ni; }
static void compacta(Modelo *m)
{
    m->lado = ordena_tris(m->pos, 3, m->idx, m->ni);
    /* vértices por orden de uso: los primeros triángulos solo necesitan los primeros vértices */
    int nt = m->ni / 48 + 2, k = 0; u16 *ord = malloc(m->nv * 2), *nue = malloc(m->nv * 2); m->vt = calloc(nt, 2); memset(nue, 255, m->nv * 2);
    for (int i = 0; i < m->ni; i++) { u16 *q = &m->idx[i]; if (nue[*q] == 65535) { ord[k] = *q; nue[*q] = k++; } *q = nue[*q]; m->vt[i / 48 + 1] = k; }
    float *po = malloc(k * 12); s8 *no = malloc(k * 4); u8 *al = malloc(k * 4); for (int i = 0; i < k; i++) { memcpy(po + i * 3, m->pos + ord[i] * 3, 12); memcpy(no + i * 4, m->nor + ord[i] * 4, 4); memcpy(al + i * 4, m->alb + ord[i] * 4, 4); }
    free(m->pos); free(m->nor); free(m->alb); free(ord); free(nue); m->pos = po; m->nor = no; m->alb = al; m->nv = k;
    enum { NH = 8192 }; static u16 tn[NH], tc[NH]; memset(tn, 0, sizeof tn); memset(tc, 0, sizeof tc); static int may;
    u32 *kn = malloc(m->nv * 4), *kc = malloc(m->nv * 8); m->vc = malloc(m->nv * 2); m->bajo = 1e9f;
    for (int v = 0; v < m->nv; v++) {
        u32 n, c; memcpy(&n, m->nor + v * 4, 4); memcpy(&c, m->alb + v * 4, 4); c &= 0xffffff; m->bajo = fminf(m->bajo, m->pos[v * 3 + 2]);
        u32 h = mezcla32(7, n) % NH; while (tn[h] && kn[tn[h] - 1] != n) h = (h + 1) % NH;
        if (!tn[h]) { kn[m->nn++] = n; tn[h] = m->nn; }
        u32 a = tn[h] - 1; h = mezcla32(mezcla32(7, a), c) % NH; while (tc[h] && (kc[tc[h] * 2 - 2] != a || kc[tc[h] * 2 - 1] != c)) h = (h + 1) % NH;
        if (!tc[h]) { kc[m->nc * 2] = a; kc[m->nc * 2 + 1] = c; tc[h] = ++m->nc; }
        m->vc[v] = tc[h] - 1;
    }
    m->un = malloc(m->nn * 16); m->cn = malloc(m->nc * 2); m->ca = malloc(m->nc * 3);
    for (int i = 0; i < m->nn; i++) { s8 q[4]; memcpy(q, kn + i, 4); for (int j = 0; j < 3; j++) m->un[i * 4 + j] = q[j] / 127.f; m->un[i * 4 + 3] = (u8)q[3]; }
    for (int i = 0; i < m->nc; i++) { m->cn[i] = kc[i * 2]; memcpy(m->ca + i * 3, kc + i * 2 + 1, 3); }
    free(kn); free(kc); if (m->nv > may) { may = m->nv; tono_v = realloc(tono_v, may * 4); tono_n = realloc(tono_n, may * 8); }
}
void dib_iniciar(void)
{
    int n; u8 *d = plat_leer("fuente.bin", &n), *p = d;
    if (d) { for (int f = 0; f < 4; f++) { u32 k; u16 a, b; memcpy(&k, p, 4); memcpy(&a, p + 4, 2); memcpy(&b, p + 6, 2); p += 8; alto_f[f] = a; base_f[f] = b;
        for (u32 i = 0; i < k; i++, p += 18) { u16 q[5]; short o[2]; float av; memcpy(q, p, 10); memcpy(o, p + 10, 4); memcpy(&av, p + 14, 4); int s = hueco(q[0]); if (s) { Glifo g = {q[1], q[2], q[3], q[4], o[0], o[1], av}; glifos[f][s] = g; } } } free(d); }
    tfuente = textura_jpg("fuente.png", 1, 0);
    d = plat_leer("modelos.pak", &n); if (!d || memcmp(d, "PGM1", 4)) { free(d); return; }
    u32 k; memcpy(&k, d + 4, 4); p = d + 8;
    for (u32 i = 0; i < k && i < LEN(modelos); i++) {
        Modelo *m = &modelos[nmodelos++]; memcpy(m->id, p, 24); m->id[23] = 0; memcpy(&m->nv, p + 24, 4); memcpy(&m->ni, p + 28, 4); p += 32;
        m->pos = malloc(m->nv * 12); m->nor = malloc(m->nv * 4); m->alb = malloc(m->nv * 4); m->idx = plat_gpu(m->ni * 2);
        for (int v = 0; v < m->nv; v++, p += 20) { memcpy(m->pos + v * 3, p, 12); memcpy(m->nor + v * 4, p + 12, 4); memcpy(m->alb + v * 4, p + 16, 4); float *q = m->pos + v * 3; m->alto = fmaxf(m->alto, q[2]); m->radio = fmaxf(m->radio, hypotf(q[0], q[1])); }
        memcpy(m->idx, p, m->ni * 2); p += (m->ni * 2 + 3) & ~3; compacta(m);
    }
    free(d);
}
int modelo(const char *id) { for (int i = 0; i < nmodelos; i++) if (!strcmp(modelos[i].id, id)) return i; return -1; }

Cam camara(V3 pos, V3 mira, V3 arriba, float fov, float ce, float le)
{
    Cam c; c.pos = pos; c.at = mul(norm(mira), -1); c.d = norm(cross(arriba, c.at)); c.ar = cross(c.at, c.d);
    M4 v = {{c.d.x, c.ar.x, c.at.x, 0, c.d.y, c.ar.y, c.at.y, 0, c.d.z, c.ar.z, c.at.z, 0, 0, 0, 0, 1}};
    float f = 1 / tanf(fov / 2); M4 p = {{f * ALTO / ANCHO, 0, 0, 0, 0, f, 0, 0, 0, 0, le / (ce - le), -1, 0, 0, ce * le / (ce - le), 0}};
    c.vp = m4mul(v, p); c.f = f * ALTO / 2; return c;
}
int proyecta(const Cam *c, V3 r, float *x, float *y) { double z = -dot(r, c->at); if (z < 1e-9 * (1 + len(r))) return 0; *x = ANCHO / 2 + dot(r, c->d) / z * c->f; *y = ALTO / 2 - dot(r, c->ar) / z * c->f; return 1; }

void modelo_luz(const Modelo *m, const float *L, const float *H, const Luz *l, u32 *o)
{
    float am = l->amb, w = l->calido, k = 1 - l->niebla, lu = l->luz * k, l1 = lu * (1 - .36f * w), l2 = lu * (1 - .62f * w), em = l->emite * 255, n0 = l->nc[0] * l->niebla * 255 + em, n1 = l->nc[1] * l->niebla * 255 + em * .3f, n2 = l->nc[2] * l->niebla * 255 + em * .08f; am *= k;
    for (int i = 0; i < m->nn; i++) { /* luz y brillo de cada normal */
        const float *n = m->un + i * 4; float d = n[0] * L[0] + n[1] * L[1] + n[2] * L[2], s = n[0] * H[0] + n[1] * H[1] + n[2] * H[2], e = 0;
        if (d < 0) d = 0; else if (s > .75f) { s = (s - .75f) * 4; s *= s; e = s * s * n[3] * lu * .8f; }
        tono_n[i][0] = d; tono_n[i][1] = e;
    }
    for (int i = 0; i < m->nc; i++) {
        const float *t = tono_n[m->cn[i]]; const u8 *a = m->ca + i * 3; float q = am * (.82f + .18f * m->un[m->cn[i] * 4 + 2]), d = t[0], e = t[1];
        float R = a[0] * (q + d * lu) + e + n0, G = a[1] * (q + d * l1) + e + n1, B = a[2] * (q + d * l2) + e + n2;
        o[i] = (u32)(R > 255 ? 255 : R) | (u32)(G > 255 ? 255 : G) << 8 | (u32)(B > 255 ? 255 : B) << 16 | 0xff000000u;
    }
}
/* Dirección del sol y vector medio en ejes de la matriz (con escala uniforme). */
static void ejes_luz(const float *W, const Cam *c, const Luz *l, float *L, float *H)
{
    float e = 1 / (W[0] * W[0] + W[1] * W[1] + W[2] * W[2]); e = sqrtf(e); float s[3] = {l->sol.x, l->sol.y, l->sol.z}, h[3] = {s[0] + c->at.x, s[1] + c->at.y, s[2] + c->at.z}, k = e / sqrtf(h[0] * h[0] + h[1] * h[1] + h[2] * h[2] + 1e-6f);
    for (int i = 0; i < 3; i++) { L[i] = (s[0] * W[i * 4] + s[1] * W[i * 4 + 1] + s[2] * W[i * 4 + 2]) * e; H[i] = (h[0] * W[i * 4] + h[1] * W[i * 4 + 1] + h[2] * W[i * 4 + 2]) * k; }
}
int cam_ve(const Cam *c, float cx, float cy, float cz, float r, float min)
{
    if (c->f <= 0) return 1; /* miniaturas */
    float z = -(cx * c->at.x + cy * c->at.y + cz * c->at.z); if (z < -r) return 0; if (z <= r) return 1;
    float x = cx * c->d.x + cy * c->d.y + cz * c->d.z, y = cx * c->ar.x + cy * c->ar.y + cz * c->ar.z;
    return (fabsf(x) - r * 1.4f) * c->f <= z * (ANCHO / 2) && (fabsf(y) - r * 1.2f) * c->f <= z * (ALTO / 2) && r * c->f >= min * z;
}
typedef struct { short m; u8 pr; int ni, nv; float c, s, x, y, z, e, a, v, dx, dz; } PL;
static PL pl[640]; static int npl; static long gasto; /* bytes de naves en este cuadro */
#define TOPE_NAVES 1200000L
#define TOPE_MINI 2000000L
void lote_cuadro(void) { gasto = 0; }
/* pr 0: imprescindible; 1 y 2: laterales, que se sacrifican si no caben. */
void lote_pieza(int m, float an, float x, float y, float z, float e, float a, int pr) { if (m < 0 || m >= nmodelos || npl == LEN(pl)) return; PL q = {m, pr, 0, 0, an ? cosf(an) : 1, an ? sinf(an) : 0, x, y, z, e, a, 0, 0, 0}; pl[npl++] = q; }
void lote_pata(int m,float an,float x,float y,float z,float e,float amb,V3 d)
{
    int i=npl;
    lote_pieza(m,an,x,y,z,e,amb,0);
    if (i<npl) { pl[i].dx=d.x; pl[i].dz=d.z; }
}
static int por_valor(const void *a, const void *b) { float x = ((const PL *)a)->v, y = ((const PL *)b)->v; return x < y ? 1 : x > y ? -1 : 0; }
void lote_dib(const M4 *w, const Cam *c, const Luz *l)
{
    const float *W = w->m; float L[3], H[3], esc = sqrtf(W[0] * W[0] + W[1] * W[1] + W[2] * W[2]); ejes_luz(W, c, l, L, H); M4 t = m4mul(*w, c->vp); int n = 0; long pide = 0, tope = c->f > 0 ? TOPE_NAVES : TOPE_MINI;
    for (int i = 0; i < npl; i++) {
        PL *p = &pl[i]; const Modelo *m = &modelos[p->m]; float z = p->z + (m->alto + m->bajo + p->dz) / 2, r = (m->radio + p->dx + (m->alto - m->bajo - p->dz) / 2) * esc, X = p->x * W[0] + p->y * W[4] + z * W[8] + W[12], Y = p->x * W[1] + p->y * W[5] + z * W[9] + W[13], Z = p->x * W[2] + p->y * W[6] + z * W[10] + W[14]; if (!cam_ve(c, X, Y, Z, r, 1.3f)) continue;
        float d = -(X * c->at.x + Y * c->at.y + Z * c->at.z) - r, px = c->f > 0 && d > 1 ? c->f * esc / d : 1e6f; p->ni = tris_visibles(m->lado, m->ni, 1.4f / px); if (!p->ni) continue; p->nv = m->vt[(p->ni + 47) / 48];
        /* de los laterales valen más los grandes y los que miran a la cámara */
        float cara = p->c * (W[0] * X + W[1] * Y + W[2] * Z) + p->s * (W[4] * X + W[5] * Y + W[6] * Z); p->v = p->pr ? (3 - p->pr) * fminf(px, 1e4f) * r * (cara <= 0 ? 1 : .3f) : 1e30f; pide += p->nv * 16 + p->ni * 2; pl[n++] = *p; }
    if (gasto + pide > tope) { qsort(pl, n, sizeof *pl, por_valor); long g = gasto; int k = 0; for (int i = 0; i < n; i++) { long b = pl[i].nv * 16 + pl[i].ni * 2; if (pl[i].pr && g + b > tope) continue; g += b; pl[k++] = pl[i]; } n = k; }
    for (int i = 0; i < n;) {
        int nv = 0, ni = 0, j = i; for (; j < n && nv + pl[j].nv < 65536; j++) { nv += pl[j].nv; ni += pl[j].ni; }
        VC *v = plat_cuadro(nv * sizeof(VC)); u16 *x = plat_cuadro(ni * 2); if (!v || !x) break;
        gasto += nv * 16 + ni * 2;
        for (int b = 0, q = 0; i < j; i++) {
            const PL *p = &pl[i]; const Modelo *m = &modelos[p->m]; Luz k = *l; k.emite = p->e; k.amb += p->a; float C = p->c, S = p->s, l1[3] = {L[0] * C + L[1] * S, L[1] * C - L[0] * S, L[2]}, h1[3] = {H[0] * C + H[1] * S, H[1] * C - H[0] * S, H[2]}; modelo_luz(m, l1, h1, &k, tono_v);
            const float *o = m->pos; const u16 *vc = m->vc; VC *d = v + b; for (int a = 0; a < p->nv; a++, o += 3) { VC z = {o[0] * C - o[1] * S + p->x, o[0] * S + o[1] * C + p->y, o[2] + p->z, tono_v[vc[a]]}; d[a] = z; }
            /* En la malla del tren la rodilla está a -0,489 y el pie
               a -1,075 m. Trasladar la zapata rígida y la punta del vástago. */
            if (p->dz<0) for (int a=0;a<p->nv;a++) if (m->pos[a*3+2]<-.80f) {
                d[a].x+=C*p->dx; d[a].y+=S*p->dx; d[a].z+=p->dz;
            }
            for (int a = 0; a < p->ni; a++) x[q + a] = m->idx[a] + b;
            q += p->ni; b += p->nv;
        }
        plat_color(&t, v, x, ni);
    }
    npl = 0;
}
/* Para mallas con colores propios (retratos): misma luz, pero vértice a vértice. */
void malla_dib(const Modelo *m, const M4 *w, const Cam *c, const Luz *l)
{
    const float *W = w->m; if (!cam_ve(c, W[12], W[13], W[14], (m->radio + m->alto + 1) * sqrtf(W[0] * W[0] + W[1] * W[1] + W[2] * W[2]), 1)) return;
    VC *v = plat_cuadro(m->nv * sizeof(VC)); if (!v) return; float L[3], H[3]; ejes_luz(W, c, l, L, H);
    float am = l->amb, lu = l->luz, k = 1 - l->niebla, em = l->emite * 255, n0 = l->nc[0] * l->niebla * 255 + em, n1 = l->nc[1] * l->niebla * 255 + em * .3f, n2 = l->nc[2] * l->niebla * 255 + em * .08f; const float g = 1 / 127.f;
    for (int j = 0; j < m->nv; j++) {
        const float *p = m->pos + j * 3; const s8 *n = m->nor + j * 4; const u8 *a = m->alb + j * 4; float d = (n[0] * L[0] + n[1] * L[1] + n[2] * L[2]) * g, s = (n[0] * H[0] + n[1] * H[1] + n[2] * H[2]) * g, e = 0; if (d > 0 && s > .75f) { s = (s - .75f) * 4; s *= s; e = s * s * (u8)n[3] * lu * .8f; }
        float q = (am * (.82f + .18f * n[2] * g) + (d > 0 ? d * lu : 0)) * k, R = a[0] * q + e + n0, G = a[1] * q + e + n1, B = a[2] * q + e + n2;
        VC z = {p[0], p[1], p[2], (u32)(R > 255 ? 255 : R) | (u32)(G > 255 ? 255 : G) << 8 | (u32)(B > 255 ? 255 : B) << 16 | 0xff000000u}; v[j] = z;
    }
    M4 t = m4mul(*w, c->vp); plat_color(&t, v, m->idx, m->ni);
}
void modelo_dib(int i, const M4 *w, const Cam *c, const Luz *l) { if (i < 0) return; lote_pieza(i, 0, 0, 0, 0, l->emite, 0, 0); lote_dib(w, c, l); }

/* --- 2D --- */
/* El lote crece de poco en poco mientras la memoria del cuadro sea contigua: muchos lotes cortos no la agotan. */
enum { TANDA = 96, LOTE = 60000 };
static VC *lote; static int nl, cabe;
void d2_fin(void) { if (nl) plat_color(&M2D, lote, NULL, nl); nl = cabe = 0; lote = NULL; }
static VC *hazsitio(int n)
{
    if (nl + n > cabe) {
        VC *v = nl + n <= LOTE ? plat_cuadro(TANDA * sizeof(VC)) : NULL;
        if (v && lote && v == lote + cabe) cabe += TANDA; else { d2_fin(); lote = v ? v : plat_cuadro(TANDA * sizeof(VC)); if (!lote) return NULL; cabe = TANDA; }
    }
    VC *v = lote + nl; nl += n; return v;
}
static inline void p2(VC *v, float x, float y, u32 c) { v->x = x; v->y = y; v->z = 0; v->c = c; }
void tri2(float ax, float ay, float bx, float by, float cx, float cy, u32 c) { VC *v = hazsitio(3); if (!v) return; p2(v, ax, ay, c); p2(v + 1, bx, by, c); p2(v + 2, cx, cy, c); }
static void cuad(float ax, float ay, float bx, float by, float cx, float cy, float dx, float dy, u32 c0, u32 c1) { VC *v = hazsitio(6); if (!v) return; p2(v, ax, ay, c0); p2(v + 1, bx, by, c0); p2(v + 2, cx, cy, c1); p2(v + 3, ax, ay, c0); p2(v + 4, cx, cy, c1); p2(v + 5, dx, dy, c1); }
void rectv(float x, float y, float w, float h, u32 a, u32 b) { cuad(x, y, x + w, y, x + w, y + h, x, y + h, a, b); }
void rect(float x, float y, float w, float h, u32 c) { rectv(x, y, w, h, c, c); }
void marco(float x, float y, float w, float h, float g, u32 c) { rect(x, y, w, g, c); rect(x, y + h - g, w, g, c); rect(x, y + g, g, h - 2 * g, c); rect(x + w - g, y + g, g, h - 2 * g, c); }
void linea(float x0, float y0, float x1, float y1, float g, u32 c) { float dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy); if (l < 1e-4f) return; dx *= g / 2 / l; dy *= g / 2 / l; cuad(x0 - dy, y0 + dx, x1 - dy, y1 + dx, x1 + dy, y1 - dx, x0 + dy, y0 - dx, c, c); }
void arco(float x, float y, float r0, float r1, float a0, float a1, u32 c)
{
    int n = (int)(fabsf(a1 - a0) * (6 + r1 * 0.16f)) + 1; if (n > 64) n = 64;
    float c0 = cosf(a0), s0 = sinf(a0); for (int i = 1; i <= n; i++) { float a = a0 + (a1 - a0) * i / n, cc = cosf(a), ss = sinf(a); cuad(x + r0 * c0, y + r0 * s0, x + r1 * c0, y + r1 * s0, x + r1 * cc, y + r1 * ss, x + r0 * cc, y + r0 * ss, c, c); c0 = cc; s0 = ss; }
}
void disco(float x, float y, float r, u32 c) { int n = 8 + (int)(r * 0.5f); if (n > 48) n = 48; for (int i = 0; i < n; i++) { float a = 2 * M_PI * i / n, b = 2 * M_PI * (i + 1) / n; tri2(x, y, x + r * cosf(a), y + r * sinf(a), x + r * cosf(b), y + r * sinf(b), c); } }

/* Iconos de botón dentro del texto: {X} {O} {C} {T} {L} {R} {S} {E} {+} {A} {B} */
static float icono(int f, float x, float y, char k, int dib)
{
    float h = alto_f[f] * 0.82f, r = h * 0.5f; int letra = k == 'L' || k == 'R' || k == 'S' || k == 'E' || k == 'A' || k == 'B'; float w = letra ? h * (k == 'E' ? 3.3f : k == 'S' ? 2.9f : 1.35f) : h;
    if (!dib) return w + 3;
    float cx = x + w / 2, cy = y + alto_f[f] * 0.5f, q = r * 0.46f, g = fmaxf(1.8f, h * 0.1f); u32 b = 0xff3a2a20u;
    if (letra) { rect(x, cy - r * 0.85f, w, r * 1.7f, b); marco(x, cy - r * 0.85f, w, r * 1.7f, 1, GRIS_); }
    else disco(cx, cy, r, b);
    if (k == 'X') { linea(cx - q, cy - q, cx + q, cy + q, g, 0xffe8b080u); linea(cx - q, cy + q, cx + q, cy - q, g, 0xffe8b080u); }
    else if (k == 'O') arco(cx, cy, q * 1.15f - g / 2, q * 1.15f + g / 2, 0, 6.2832f, 0xff6a6af0u);
    else if (k == 'C') marco(cx - q, cy - q, 2 * q, 2 * q, g, 0xffd890e0u);
    else if (k == 'T') { linea(cx - q * 1.1f, cy + q * 0.8f, cx, cy - q * 1.1f, g, 0xff90d890u); linea(cx, cy - q * 1.1f, cx + q * 1.1f, cy + q * 0.8f, g, 0xff90d890u); linea(cx - q * 1.1f, cy + q * 0.8f, cx + q * 1.1f, cy + q * 0.8f, g, 0xff90d890u); }
    else if (k == '+') { rect(cx - q * 1.3f, cy - q * 0.4f, q * 2.6f, q * 0.8f, CREMA_); rect(cx - q * 0.4f, cy - q * 1.3f, q * 0.8f, q * 2.6f, CREMA_); }
    else if (k == 'v') tri2(cx - q, cy - q * 0.5f, cx + q, cy - q * 0.5f, cx, cy + q * 0.8f, CREMA_); else if (k == '^') tri2(cx - q, cy + q * 0.5f, cx + q, cy + q * 0.5f, cx, cy - q * 0.8f, CREMA_);
    else if (k == '<') tri2(cx + q * 0.5f, cy - q, cx + q * 0.5f, cy + q, cx - q * 0.8f, cy, CREMA_); else if (k == '>') tri2(cx - q * 0.5f, cy - q, cx - q * 0.5f, cy + q, cx + q * 0.8f, cy, CREMA_);
    else { const char *s = k == 'S' ? "START" : k == 'E' ? "SELECT" : k == 'A' ? "I" : k == 'B' ? "D" : k == 'L' ? "L" : "R"; d2_fin(); texto(T_PEQ, cx, cy - alto_f[0] * 0.5f, CREMA_, CEN, "%s", s); }
    return w + 3;
}
float ancho_texto(int f, const char *s) { float w = 0; while (*s) { if (*s == '{' && s[1] && s[2] == '}') { w += icono(f, 0, 0, s[1], 0); s += 3; continue; } w += glifos[f][hueco(uc(&s))].av; } return w; }
float texto(int f, float x, float y, u32 col, int al, const char *fmt, ...)
{
    char b[320]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
    float w = ancho_texto(f, b); if (al == CEN) x -= w / 2; else if (al == DER) x -= w; x = floorf(x + 0.5f); y = floorf(y + 0.5f);
    const char *s = b; int n = 0; while (*s) { if (*s == '{' && s[1] && s[2] == '}') { s += 3; continue; } uc(&s); n++; }
    /* iconos primero, a su sitio */
    float cx = x; for (s = b; *s;) { if (*s == '{' && s[1] && s[2] == '}') { cx += icono(f, cx, y, s[1], 1); s += 3; } else cx += glifos[f][hueco(uc(&s))].av; }
    d2_fin(); if (!n) return w;
    VT *v = plat_cuadro(n * 6 * sizeof(VT)); if (!v) return w;
    int k = 0; cx = x; for (s = b; *s;) {
        if (*s == '{' && s[1] && s[2] == '}') { cx += icono(f, 0, 0, s[1], 0); s += 3; continue; }
        const Glifo *g = &glifos[f][hueco(uc(&s))];
        if (g->w) { float x0 = floorf(cx + 0.5f) + g->ox, y0 = y + g->oy, x1 = x0 + g->w, y1 = y0 + g->h, u0 = g->x / 1024.f, v0 = g->y / 512.f, u1 = (g->x + g->w) / 1024.f, v1 = (g->y + g->h) / 512.f;
            VT q[6] = {{x0, y0, 0, u0, v0}, {x1, y0, 0, u1, v0}, {x1, y1, 0, u1, v1}, {x0, y0, 0, u0, v0}, {x1, y1, 0, u1, v1}, {x0, y1, 0, u0, v1}}; memcpy(v + k, q, sizeof q); k += 6; }
        cx += g->av;
    }
    plat_tex(&M2D, v, NULL, k, tfuente, col); return w;
}
int parrafo(int f, float x, float y, float w, u32 c, const char *s)
{
    char l[320]; int n = 0, alto = 0, corte = 0; const char *p = s, *tras = s;
    while (1) {
        if (*p == ' ' || *p == '\n' || !*p) { l[n] = 0; if (ancho_texto(f, l) > w && corte) { l[corte] = 0; texto(f, x, y + alto, c, IZQ, "%s", l); alto += alto_f[f]; p = tras; n = corte = 0; continue; } corte = n; tras = *p ? p + 1 : p; if (*p != ' ') { texto(f, x, y + alto, c, IZQ, "%s", l); alto += alto_f[f]; if (!*p) break; p++; tras = p; n = corte = 0; continue; } }
        if (n < 318) l[n++] = *p;
        p++;
    }
    return alto;
}
