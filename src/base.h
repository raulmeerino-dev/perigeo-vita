/* Tipos comunes y matemáticas. Matrices de vector fila: v' = v * M. */
#ifndef BASE_H
#define BASE_H
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define LEN(a) ((int)(sizeof(a) / sizeof((a)[0])))
typedef uint8_t u8; typedef int8_t s8; typedef uint16_t u16; typedef uint32_t u32;

typedef struct { double x, y, z; } V3;
typedef struct { double w, x, y, z; } Q;
typedef struct { float m[16]; } M4;

static inline V3 v3(double x, double y, double z) { V3 r = {x, y, z}; return r; }
static inline V3 add(V3 a, V3 b) { return v3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V3 sub(V3 a, V3 b) { return v3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V3 mul(V3 a, double s) { return v3(a.x * s, a.y * s, a.z * s); }
static inline V3 mad(V3 a, V3 b, double s) { return v3(a.x + b.x * s, a.y + b.y * s, a.z + b.z * s); }
static inline double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 cross(V3 a, V3 b) { return v3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline double len(V3 a) { return sqrt(dot(a, a)); }
static inline V3 norm(V3 a) { double l = len(a); return l > 1e-300 ? mul(a, 1 / l) : v3(0, 0, 1); }
static inline V3 lerp3(V3 a, V3 b, double t) { return mad(mul(a, 1 - t), b, t); }
static inline double clampd(double x, double a, double b) { return x < a ? a : x > b ? b : x; }
static inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float suave(float a, float b, float x) { x = clampf((x - a) / (b - a), 0, 1); return x * x * (3 - 2 * x); }
static inline V3 rotz(V3 a, double ang) { double c = cos(ang), s = sin(ang); return v3(a.x * c - a.y * s, a.x * s + a.y * c, a.z); }

static inline Q qmul(Q a, Q b)
{
    Q r = {a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z, a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
           a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w};
    return r;
}
static inline Q qconj(Q a) { Q r = {a.w, -a.x, -a.y, -a.z}; return r; }
static inline Q qnorm(Q a) { double l = 1 / sqrt(a.w * a.w + a.x * a.x + a.y * a.y + a.z * a.z); Q r = {a.w * l, a.x * l, a.y * l, a.z * l}; return r; }
static inline V3 qrot(Q q, V3 v)
{
    V3 u = v3(q.x, q.y, q.z), t = mul(cross(u, v), 2);
    return add(mad(v, t, q.w), cross(u, t));
}
static inline Q qaxis(V3 e, double a) { double s = sin(a / 2); Q r = {cos(a / 2), e.x * s, e.y * s, e.z * s}; return r; }
/* Base ortonormal (x,y,z como columnas) a cuaternión. */
static inline Q qbase(V3 x, V3 y, V3 z)
{
    double t = x.x + y.y + z.z; Q q;
    if (t > 0) { double s = sqrt(t + 1) * 2; q.w = s / 4; q.x = (y.z - z.y) / s; q.y = (z.x - x.z) / s; q.z = (x.y - y.x) / s; }
    else if (x.x > y.y && x.x > z.z) { double s = sqrt(1 + x.x - y.y - z.z) * 2; q.w = (y.z - z.y) / s; q.x = s / 4; q.y = (y.x + x.y) / s; q.z = (z.x + x.z) / s; }
    else if (y.y > z.z) { double s = sqrt(1 + y.y - x.x - z.z) * 2; q.w = (z.x - x.z) / s; q.x = (y.x + x.y) / s; q.y = s / 4; q.z = (z.y + y.z) / s; }
    else { double s = sqrt(1 + z.z - x.x - y.y) * 2; q.w = (x.y - y.x) / s; q.x = (z.x + x.z) / s; q.y = (z.y + y.z) / s; q.z = s / 4; }
    return qnorm(q);
}

static inline M4 m4id(void) { M4 r = {{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}}; return r; }
static inline M4 m4mul(M4 a, M4 b)
{
    M4 r;
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++)
        r.m[i * 4 + j] = a.m[i * 4] * b.m[j] + a.m[i * 4 + 1] * b.m[4 + j] + a.m[i * 4 + 2] * b.m[8 + j] + a.m[i * 4 + 3] * b.m[12 + j];
    return r;
}
/* Filas = ejes locales x,y,z en el mundo; última fila = posición. */
static inline M4 m4ejes(V3 x, V3 y, V3 z, V3 p)
{
    M4 r = {{x.x, x.y, x.z, 0, y.x, y.y, y.z, 0, z.x, z.y, z.z, 0, p.x, p.y, p.z, 1}};
    return r;
}
static inline M4 m4q(Q q, V3 p) { return m4ejes(qrot(q, v3(1, 0, 0)), qrot(q, v3(0, 1, 0)), qrot(q, v3(0, 0, 1)), p); }
static inline M4 m4escala(M4 a, float s) { for (int i = 0; i < 12; i++) if (i % 4 < 3) a.m[i] *= s; return a; }

static inline u32 rgba(int r, int g, int b, int a) { return (u32)r | (u32)g << 8 | (u32)b << 16 | (u32)a << 24; }
static inline u32 rgbaf(float r, float g, float b, float a)
{ return rgba((int)(clampf(r, 0, 1) * 255), (int)(clampf(g, 0, 1) * 255), (int)(clampf(b, 0, 1) * 255), (int)(clampf(a, 0, 1) * 255)); }
static inline u32 conalfa(u32 c, float a) { return (c & 0xffffff) | (u32)((c >> 24) * clampf(a, 0, 1)) << 24; }

static inline u32 azar(u32 *s) { *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5; return *s; }
static inline float azarf(u32 *s) { return (azar(s) & 0xffffff) / 16777216.0f; }
#endif
