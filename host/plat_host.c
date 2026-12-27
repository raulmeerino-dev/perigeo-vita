/* Plataforma de pruebas: dibuja por software y guarda capturas. No va en el .vpk. */
#include "../src/plat.h"
#include "host.h"
#include <sys/stat.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#ifdef HOST_ESCALA      /* capturas a varias veces el tamaño de la consola, para reducirlas después */
#undef ANCHO
#undef ALTO
#define ANCHO (960 * HOST_ESCALA)
#define ALTO (544 * HOST_ESCALA)
#endif
Entrada en;
static u32 fb[ANCHO * ALTO]; static float zb[ANCHO * ALTO];
static struct { int w, h, rep; u32 *px; } T[64]; static int nt = 1;
static int zt, zw, suma; long host_tris; int host_dib;
static u8 *cua; static size_t cu; size_t host_cua_max;
int host_sin_dibujo;
#define CUADRO_N (3u << 20)
void *plat_gpu(size_t n) { void *p = NULL; if (posix_memalign(&p, 16, n)) abort(); memset(p, 0, n); return p; }
void *plat_cuadro(size_t n) { n = (n + 15) & ~15u; if (!cua) cua = malloc(CUADRO_N); if (cu + n > CUADRO_N) return NULL; void *p = cua + cu; cu += n; if (cu > host_cua_max) host_cua_max = cu; return p; }
int plat_textura(int w, int h, const u32 *px, int rep) { if (nt >= 64) return 0; T[nt].w = w; T[nt].h = h; T[nt].rep = rep; T[nt].px = malloc(w * h * 4); memcpy(T[nt].px, px, w * h * 4); return nt++; }
void plat_estado(int a, int b, int c) { zt = a; zw = b; suma = c; }
typedef struct { float x, y, z, w, a[4]; } P;
static void muestra(int t, float u, float v, float *o)
{
    int w = T[t].w, h = T[t].h; u = u * w - .5f; v = v * h - .5f;
    int x0 = floorf(u), y0 = floorf(v); float fx = u - x0, fy = v - y0; o[0] = o[1] = o[2] = o[3] = 0;
    for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) {
        int x = x0 + i, y = y0 + j; float k = (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
        x = T[t].rep ? ((x % w) + w) % w : x < 0 ? 0 : x >= w ? w - 1 : x; y = y < 0 ? 0 : y >= h ? h - 1 : y;
        u32 c = T[t].px[y * w + x]; for (int q = 0; q < 4; q++) o[q] += k * (c >> (8 * q) & 255) / 255.f;
    }
}
static void tri(P *p, int t, const float *tinte)
{
    float x[3], y[3], z[3], iw[3];
    for (int i = 0; i < 3; i++) { iw[i] = 1 / p[i].w; x[i] = (p[i].x * iw[i] + 1) * ANCHO / 2; y[i] = (1 - p[i].y * iw[i]) * ALTO / 2; z[i] = p[i].z * iw[i]; }
    float A = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]); if (fabsf(A) < 1e-6f) return;
    int x0 = fmaxf(0, floorf(fminf(x[0], fminf(x[1], x[2])))), x1 = fminf(ANCHO - 1, ceilf(fmaxf(x[0], fmaxf(x[1], x[2]))));
    int y0 = fmaxf(0, floorf(fminf(y[0], fminf(y[1], y[2])))), y1 = fminf(ALTO - 1, ceilf(fmaxf(y[0], fmaxf(y[1], y[2]))));
    for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) {
        float px = i + .5f, py = j + .5f, b[3];
        b[0] = ((x[1] - px) * (y[2] - py) - (x[2] - px) * (y[1] - py)) / A; b[1] = ((x[2] - px) * (y[0] - py) - (x[0] - px) * (y[2] - py)) / A; b[2] = 1 - b[0] - b[1];
        if (b[0] < 0 || b[1] < 0 || b[2] < 0) continue;
        float Z = b[0] * z[0] + b[1] * z[1] + b[2] * z[2]; int k = j * ANCHO + i;
        if (zt && Z > zb[k]) continue;
        if (zw) zb[k] = Z;
        float W = b[0] * iw[0] + b[1] * iw[1] + b[2] * iw[2], c[4];
        for (int q = 0; q < 4; q++) c[q] = (b[0] * p[0].a[q] * iw[0] + b[1] * p[1].a[q] * iw[1] + b[2] * p[2].a[q] * iw[2]) / W;
        if (t) { float o[4]; muestra(t, c[0], c[1], o); for (int q = 0; q < 4; q++) c[q] = o[q] * tinte[q]; }
        u32 d = fb[k], r = 0xff000000;
        for (int q = 0; q < 3; q++) { float s = (d >> (8 * q) & 255) / 255.f; s = suma ? s + c[q] * c[3] : s * (1 - c[3]) + c[q] * c[3]; r |= (u32)(clampf(s, 0, 1) * 255 + .5f) << (8 * q); }
        fb[k] = r;
    }
}
static P mezcla(P a, P b, float t) { P r; float *q = (float *)&r, *x = (float *)&a, *y = (float *)&b; for (int i = 0; i < 8; i++) q[i] = x[i] + (y[i] - x[i]) * t; return r; }
static void recorta(P *p, int t, const float *tinte)
{
    P o[4]; int n = 0;
    for (int i = 0; i < 3; i++) { P a = p[i], b = p[(i + 1) % 3]; if (a.z >= 0) o[n++] = a; if ((a.z >= 0) != (b.z >= 0)) o[n++] = mezcla(a, b, a.z / (a.z - b.z)); }
    for (int i = 0; i < n; i++) if (o[i].w < 1e-6f) return;
    for (int i = 2; i < n; i++) { P q[3] = {o[0], o[i - 1], o[i]}; tri(q, t, tinte); }
}
static P trans(const M4 *M, float x, float y, float z) { const float *m = M->m; P r = {x * m[0] + y * m[4] + z * m[8] + m[12], x * m[1] + y * m[5] + z * m[9] + m[13], x * m[2] + y * m[6] + z * m[10] + m[14], x * m[3] + y * m[7] + z * m[11] + m[15], {0}}; return r; }
void plat_color(const M4 *m, const VC *v, const u16 *idx, int n)
{
    if (!v) return;
    host_tris += n / 3; host_dib++;
    if (host_sin_dibujo) return;
    for (int i = 0; i + 2 < n; i += 3) { P p[3]; for (int k = 0; k < 3; k++) { const VC *q = v + (idx ? idx[i + k] : i + k); p[k] = trans(m, q->x, q->y, q->z); for (int c = 0; c < 4; c++) p[k].a[c] = (q->c >> (8 * c) & 255) / 255.f; } recorta(p, 0, NULL); }
}
void plat_tex(const M4 *m, const VT *v, const u16 *idx, int n, int t, u32 c)
{
    if (!v || t <= 0) return;
    host_tris += n / 3; host_dib++;
    if (host_sin_dibujo) return;
    float f[4]; for (int i = 0; i < 4; i++) f[i] = (c >> (8 * i) & 255) / 255.f;
    for (int i = 0; i + 2 < n; i += 3) { P p[3]; for (int k = 0; k < 3; k++) { const VT *q = v + (idx ? idx[i + k] : i + k); p[k] = trans(m, q->x, q->y, q->z); p[k].a[0] = q->u; p[k].a[1] = q->v; } recorta(p, t, f); }
}
void host_cuadro(float dt)
{
    cu = 0; host_tris = 0; host_dib = 0;
    if (!host_sin_dibujo) for (int i = 0; i < ANCHO * ALTO; i++) { fb[i] = 0xff000000; zb[i] = 1; }
    plat_estado(0, 0, 0); juego_cuadro(dt); en.nue = en.rep = 0; en.toque_nuevo = 0;
}
void host_captura(const char *r) { stbi_write_png(r, ANCHO, ALTO, 4, fb, ANCHO * 4); }
void *plat_leer(const char *nombre, int *n)
{
    char r[256]; snprintf(r, sizeof r, "data/%s", nombre); FILE *f = fopen(r, "rb"); if (!f) { snprintf(r, sizeof r, "build/data/%s", nombre); f = fopen(r, "rb"); } if (!f) return NULL;
    fseek(f, 0, SEEK_END); int t = ftell(f); rewind(f); u8 *d = malloc(t + 1); if (fread(d, 1, t, f) != (size_t)t) abort(); d[t] = 0; fclose(f); if (n) *n = t; return d;
}
int plat_guardar(const char *nombre, const void *d, int n) { char r[256]; mkdir("build", 0777); snprintf(r, sizeof r, "build/%s", nombre); FILE *f = fopen(r, "wb"); if (!f) return 0; int k = fwrite(d, 1, n, f); fclose(f); return k == n; }
int plat_cargar(const char *nombre, void *d, int n) { char r[256]; snprintf(r, sizeof r, "build/%s", nombre); FILE *f = fopen(r, "rb"); if (!f) return 0; int k = fread(d, 1, n, f); fclose(f); return k; }
u32 host_fondo = 0xff000000u; /* para detectar lo que nadie pinta */
void host_limpia(void) { cu = 0; host_tris = 0; host_dib = 0; if (!host_sin_dibujo) for (int i = 0; i < ANCHO * ALTO; i++) { fb[i] = host_fondo; zb[i] = 1; } plat_estado(0, 0, 0); }
const u32 *host_pixeles(void) { return fb; }
