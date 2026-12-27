#include "dib.h"
#include <stdarg.h>
#define STB_IMAGE_IMPLEMENTATION
#define STBI_NO_STDIO
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#include "stb_image.h"
const M4 M2D = {{2.f / ANCHO, 0, 0, 0, 0, -2.f / ALTO, 0, 0, 0, 0, 1, 0, -1, 1, 0.5f, 1}};
Modelo modelos[64]; int nmodelos;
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
void dib_iniciar(void)
{
    int n; u8 *d = plat_leer("fuente.bin", &n), *p = d;
    if (d) { for (int f = 0; f < 4; f++) { u32 k; u16 a, b; memcpy(&k, p, 4); memcpy(&a, p + 4, 2); memcpy(&b, p + 6, 2); p += 8; alto_f[f] = a; base_f[f] = b;
        for (u32 i = 0; i < k; i++, p += 18) { u16 q[5]; short o[2]; float av; memcpy(q, p, 10); memcpy(o, p + 10, 4); memcpy(&av, p + 14, 4); int s = hueco(q[0]); if (s) { Glifo g = {q[1], q[2], q[3], q[4], o[0], o[1], av}; glifos[f][s] = g; } } } free(d); }
    tfuente = textura_jpg("fuente.png", 1, 0);
    d = plat_leer("modelos.pak", &n); if (!d || memcmp(d, "PGM1", 4)) { free(d); return; }
    u32 k; memcpy(&k, d + 4, 4); p = d + 8;
    for (u32 i = 0; i < k && i < 64; i++) {
        Modelo *m = &modelos[nmodelos++]; memcpy(m->id, p, 24); m->id[23] = 0; memcpy(&m->nv, p + 24, 4); memcpy(&m->ni, p + 28, 4); p += 32;
        m->pos = malloc(m->nv * 12); m->nor = malloc(m->nv * 4); m->alb = malloc(m->nv * 4); m->idx = plat_gpu(m->ni * 2);
        for (int v = 0; v < m->nv; v++, p += 20) { memcpy(m->pos + v * 3, p, 12); memcpy(m->nor + v * 4, p + 12, 4); memcpy(m->alb + v * 4, p + 16, 4); float *q = m->pos + v * 3; m->alto = fmaxf(m->alto, q[2]); m->radio = fmaxf(m->radio, hypotf(q[0], q[1])); }
        memcpy(m->idx, p, m->ni * 2); p += (m->ni * 2 + 3) & ~3;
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

void modelo_dib(int i, const M4 *w, const Cam *c, const Luz *l)
{
    if (i >= 0) malla_dib(&modelos[i], w, c, l);
}
void malla_dib(const Modelo *m, const M4 *w, const Cam *c, const Luz *l)
{
    const float *W = w->m;
    float cx = W[12], cy = W[13], cz = W[14], r = m->radio + m->alto + 1, z = -(cx * c->at.x + cy * c->at.y + cz * c->at.z), esc = sqrtf(W[0] * W[0] + W[1] * W[1] + W[2] * W[2]); r *= esc;
    if (z < -r) return;
    if (z > r) { float x = cx * c->d.x + cy * c->d.y + cz * c->d.z, y = cx * c->ar.x + cy * c->ar.y + cz * c->ar.z; if (fabsf(x) - r * 1.3f > z * ANCHO / 2 / c->f || fabsf(y) - r * 1.2f > z * ALTO / 2 / c->f || r * c->f / z < 1.0f) return; }
    VC *v = plat_cuadro(m->nv * sizeof(VC)); if (!v) return;
    float sx = l->sol.x, sy = l->sol.y, sz = l->sol.z, L[3] = {(sx * W[0] + sy * W[1] + sz * W[2]) / esc, (sx * W[4] + sy * W[5] + sz * W[6]) / esc, (sx * W[8] + sy * W[9] + sz * W[10]) / esc};
    /* brillo: medio vector con la vista, constante para toda la pieza */
    float H[3] = {sx + c->at.x, sy + c->at.y, sz + c->at.z}, hl = 1 / sqrtf(H[0] * H[0] + H[1] * H[1] + H[2] * H[2] + 1e-6f), Hm[3] = {(H[0] * W[0] + H[1] * W[1] + H[2] * W[2]) * hl / esc, (H[0] * W[4] + H[1] * W[5] + H[2] * W[6]) * hl / esc, (H[0] * W[8] + H[1] * W[9] + H[2] * W[10]) * hl / esc};
    float am = l->amb, lu = l->luz, k = 1 - l->niebla, n0 = l->nc[0] * l->niebla * 255, n1 = l->nc[1] * l->niebla * 255, n2 = l->nc[2] * l->niebla * 255, em = l->emite * 255; const float g = 1 / 127.f;
    for (int j = 0; j < m->nv; j++) {
        const float *p = m->pos + j * 3; const s8 *n = m->nor + j * 4; const u8 *a = m->alb + j * 4; float d = (n[0] * L[0] + n[1] * L[1] + n[2] * L[2]) * g, e = 0;
        float s = (n[0] * Hm[0] + n[1] * Hm[1] + n[2] * Hm[2]) * g; if (d > 0 && s > 0.75f) { s = (s - 0.75f) * 4; s *= s; e = s * s * (u8)n[3] * lu * 0.8f; }
        float q = am * (0.82f + 0.18f * n[2] * g) + (d > 0 ? d * lu : 0); q *= k;
        float R = a[0] * q + e + n0 + em, G = a[1] * q + e + n1 + em * 0.3f, B = a[2] * q + e + n2 + em * 0.08f;
        v[j].x = p[0]; v[j].y = p[1]; v[j].z = p[2]; v[j].c = (u32)(R > 255 ? 255 : R) | (u32)(G > 255 ? 255 : G) << 8 | (u32)(B > 255 ? 255 : B) << 16 | 0xff000000u;
    }
    M4 t = m4mul(*w, c->vp); plat_color(&t, v, m->idx, m->ni);
}

/* --- 2D --- */
#define LOTE 1536
static VC *lote; static int nl;
void d2_fin(void) { if (nl) plat_color(&M2D, lote, NULL, nl); nl = 0; lote = NULL; }
static VC *hazsitio(int n) { if (lote && nl + n > LOTE) d2_fin(); if (!lote) { lote = plat_cuadro(LOTE * sizeof(VC)); nl = 0; if (!lote) return NULL; } VC *v = lote + nl; nl += n; return v; }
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
