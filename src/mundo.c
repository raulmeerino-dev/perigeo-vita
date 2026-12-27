#include "mundo.h"
#include "campana.h"
#define GR (M_PI / 180)
Cuerpo cuerpos[NCUERPOS] = {
 {"Helión", -1, 6.0e7, 274.0, 0, 0, 0, 2.0e6, 0, 0, 0, {0, 0, 0}, {0, 0, 0, 6, 5}, 0, 0, 0, 0, 0},
 {"Vulkar", 0, 1.8e5, 3.70, 5.5e9, 2 * GR, 2.1, 4.0e5, 0, 0, 0, {0, 0, 0}, {10, 0, 0, 7, 6}, 0, 0, 0, 0, 0},
 {"Talos", 0, 4.0e5, 9.80665, 1.2e10, 0, 0.6, 21600, 5.0e4, 1.225, 5500, {0.36f, 0.60f, 0.86f}, {0.3f, 0.6f, 0.9f, 1.2f, 1.6f}, 0, 0, 0, 0, 0},
 {"Nix", 2, 1.4e5, 1.624, 1.1e7, 0, 1.9, 0, 0, 0, 0, {0, 0, 0}, {4, 0, 0, 3, 2}, 0, 0, 0, 0, 0},
 {"Sira", 2, 7.0e4, 0.5, 2.9e7, 6 * GR, 4.4, 0, 0, 0, 0, {0, 0, 0}, {5, 0, 0, 4, 3}, 0, 0, 0, 0, 0},
 {"Iskar", 0, 2.5e5, 3.71, 2.0e10, 1 * GR, 3.0, 40000, 3.0e4, 0.09, 6500, {0.50f, 0.56f, 0.80f}, {9, 6, 6, 6, 5}, 0, 0, 0, 0, 0},
 {"Orvantis", 0, 4.0e6, 10.44, 5.0e10, 1.5 * GR, 5.2, 30000, 2.0e5, 0.6, 24000, {0.80f, 0.62f, 0.42f}, {0, 10, 10, 8, 7}, 0, 0, 0, 0, 0},
};
const char *zonas[NZONAS] = {"las llanuras", "las montañas", "el mar", "la costa", "el polo", "el desierto", "un cráter", "el centro espacial"};
V3 base_dir;

/* --- ruido de gradiente --- */
static u8 perm[512];
static const s8 grad[16][3] = {{1,1,0},{-1,1,0},{1,-1,0},{-1,-1,0},{1,0,1},{-1,0,1},{1,0,-1},{-1,0,-1},{0,1,1},{0,-1,1},{0,1,-1},{0,-1,-1},{1,1,0},{0,-1,1},{-1,1,0},{0,-1,-1}};
static inline float gd(int h, float x, float y, float z) { const s8 *g = grad[h & 15]; return g[0] * x + g[1] * y + g[2] * z; }
static inline float mz(float a, float b, float t) { return a + (b - a) * t; }
float ruido(float x, float y, float z)
{
    int X = (int)floorf(x), Y = (int)floorf(y), Z = (int)floorf(z);
    x -= X; y -= Y; z -= Z; X &= 255; Y &= 255; Z &= 255;
    float u = x * x * x * (x * (x * 6 - 15) + 10), v = y * y * y * (y * (y * 6 - 15) + 10), w = z * z * z * (z * (z * 6 - 15) + 10);
    int A = perm[X] + Y, AA = perm[A] + Z, AB = perm[A + 1] + Z, B = perm[X + 1] + Y, BA = perm[B] + Z, BB = perm[B + 1] + Z;
    return mz(mz(mz(gd(perm[AA], x, y, z), gd(perm[BA], x - 1, y, z), u), mz(gd(perm[AB], x, y - 1, z), gd(perm[BB], x - 1, y - 1, z), u), v),
              mz(mz(gd(perm[AA + 1], x, y, z - 1), gd(perm[BA + 1], x - 1, y, z - 1), u), mz(gd(perm[AB + 1], x, y - 1, z - 1), gd(perm[BB + 1], x - 1, y - 1, z - 1), u), v), w);
}
/* La posición se pasa en doble y se reduce por octava: así no tiembla de cerca. */
static float oct(V3 p, double f)
{
    double x = p.x * f, y = p.y * f, z = p.z * f;
    return ruido((float)(x - 256 * floor(x / 256)), (float)(y - 256 * floor(y / 256)), (float)(z - 256 * floor(z / 256)));
}
static float fbm(V3 p, double f, int n, float k) { float s = 0, a = 1; for (int i = 0; i < n; i++) { s += a * oct(p, f); a *= k; f *= 2.03; } return s; }
static float cresta(V3 p, double f, int n) { float s = 0, a = 0.6f, w = 1; for (int i = 0; i < n; i++) { float r = 1 - fabsf(oct(p, f)) * 1.6f; if (r < 0) r = 0; r *= r * w; s += r * a; w = clampf(r * 1.6f, 0, 1); a *= 0.5f; f *= 2.07; } return s; }

/* Cráteres: una rejilla 3D de centros por tamaño. */
static float crateres(V3 n, double f, int sem)
{
    V3 p = mul(n, f); int X = (int)floor(p.x), Y = (int)floor(p.y), Z = (int)floor(p.z); float s = 0;
    for (int k = 0; k < 27; k++) {
        int x = X + k % 3 - 1, y = Y + k / 3 % 3 - 1, z = Z + k / 9 - 1;
        u32 h = (u32)x * 73856093u ^ (u32)y * 19349663u ^ (u32)z * 83492791u ^ (u32)sem * 2654435761u;
        h = (h ^ h >> 13) * 1274126177u; h ^= h >> 16;
        if (h & 1) continue;
        V3 c = v3(x + (h >> 1 & 255) / 255.0, y + (h >> 9 & 255) / 255.0, z + (h >> 17 & 255) / 255.0);
        V3 cu = mul(norm(c), f);
        float r = 0.22f + (h >> 25 & 15) * 0.02f, d = (float)len(sub(p, cu)) / r;
        if (fabs(len(c) - f) > 0.5 || d > 1.7f) continue;
        if (d < 1) s += (d * d * 1.25f - 1) * r;
        else { float e = (1.7f - d) / 0.7f; s += 0.25f * e * e * r; }
    }
    return s;
}

static double altura_natural(int c, V3 n)
{
    switch (c) {
    case BRISA: {
        float cont = fbm(n, 1.7, 5, 0.52f) + 0.06f;
        double d = len(sub(n, base_dir)) * cuerpos[BRISA].radio;
        float mar = cont < 0 ? -1 : 1;
        double h = mar * 2600 * powf(fabsf(cont), 1.35f);
        if (cont > -0.05f && d > 7000) {
            float mm = suave(0.02f, 0.28f, fbm(v3(n.x + 7, n.y, n.z), 4.1, 3, 0.5f) + cont * 0.5f);
            if (mm > 0.01f) h += mm * suave(-0.05f, 0.12f, cont) * 3400 * cresta(n, 22, 7) * 0.75f;
            h += 45 * fbm(n, 190, 6, 0.5f);
        } else if (cont <= -0.05f) h += 60 * fbm(n, 40, 2, 0.5f);
        if (d < 26000) { double k = suave(7000, 26000, (float)d); h = BASE_H_M * (1 - k) + h * k; }
        return h;
    }
    case GUIJA: {
        double h = 1300 * fbm(n, 1.9, 4, 0.5f) + 60 * fbm(n, 150, 5, 0.5f);
        return h + 5200 * crateres(n, 3.3, 1) + 1900 * crateres(n, 11, 2) + 420 * crateres(n, 47, 3) + 90 * crateres(n, 230, 4);
    }
    case NACAR: return 1700 * fbm(n, 2.3, 4, 0.45f) + 700 * powf(fabsf(fbm(n, 9, 3, 0.5f)), 1.5f) + 260 * crateres(n, 16, 7) + 14 * fbm(n, 260, 4, 0.5f);
    case CENIZA: {
        float r = cresta(n, 6, 6);
        return 1500 * fbm(n, 2.1, 4, 0.5f) + 1600 * r * suave(-0.1f, 0.3f, oct(n, 3.1)) + 2500 * crateres(n, 6, 11) + 40 * fbm(n, 170, 5, 0.5f);
    }
    case COBALTO: {
        float canon = suave(0.0f, 0.10f, fabsf(oct(n, 2.6) + 0.25f * oct(n, 8)));
        return 2300 * fbm(n, 1.5, 4, 0.5f) - 1700 * (1 - canon) + 1500 * suave(0.1f, 0.5f, oct(n, 3.3)) * cresta(n, 14, 6) + 32 * fbm(n, 170, 5, 0.5f);
    }
    default: return 0;
    }
}
double altura(int c,V3 n)
{
    double h=altura_natural(c,n);
    return pa.nhuellas?h+relieve_impacto(c,n,NULL,NULL):h;
}
int es_agua(int c, V3 n) { return c == BRISA && altura(c, n) < 0; }
double suelo(int c, V3 n) { double h = altura(c, n); return c == BRISA && h < 0 ? 0 : h; }

static void mzc(float *o, const float *b, float t) { for (int i = 0; i < 3; i++) o[i] += (b[i] - o[i]) * t; }
void color_suelo(int c, V3 n, double h, float pend, float *o)
{
    float lat = fabsf((float)n.z), v = fbm(n, 60, 3, 0.55f), f = fbm(n, 900, 2, 0.6f);
    switch (c) {
    case BRISA: {
        if (h < 0) {
            float hondo[3] = {0.045f, 0.13f, 0.27f}, bajo[3] = {0.12f, 0.42f, 0.50f};
            memcpy(o, bajo, 12); mzc(o, hondo, suave(0, 700, (float)-h));
            float hielo[3] = {0.82f, 0.88f, 0.92f}; mzc(o, hielo, suave(0.90f, 0.93f, lat + v * 0.04f));
            return;
        }
        float prado[3] = {0.42f, 0.54f, 0.24f}, bosque[3] = {0.21f, 0.37f, 0.18f}, seco[3] = {0.70f, 0.56f, 0.34f};
        float roca[3] = {0.40f, 0.36f, 0.33f}, nieve[3] = {0.93f, 0.95f, 0.97f}, arena[3] = {0.80f, 0.71f, 0.50f};
        float hum = fbm(v3(n.x, n.y + 5, n.z), 3.1, 3, 0.5f);
        memcpy(o, prado, 12); mzc(o, bosque, suave(-0.05f, 0.30f, hum + v * 0.35f));
        double db = len(sub(n, base_dir)) * cuerpos[BRISA].radio; if (db < 6000) mzc(o, prado, 0.75f * (1 - suave(900, 6000, (float)db)));
        mzc(o, seco, suave(0.02f, 0.32f, -hum + 0.22f - fabsf(lat - 0.28f) * 1.4f));
        mzc(o, arena, 1 - suave(12, 45, (float)h + v * 15));
        mzc(o, roca, suave(0.35f, 0.75f, pend + v * 0.2f)); mzc(o, roca, suave(1500, 2400, (float)h + v * 500));
        mzc(o, nieve, suave(2500, 3100, (float)h + lat * 1800 + v * 600)); mzc(o, nieve, suave(0.86f, 0.93f, lat + v * 0.08f));
        break;
    }
    case GUIJA: { float a[3] = {0.52f, 0.49f, 0.46f}, b[3] = {0.30f, 0.28f, 0.29f}, d[3] = {0.70f, 0.66f, 0.60f}; memcpy(o, a, 12); mzc(o, b, suave(0.0f, 0.35f, fbm(n, 2.4, 3, 0.5f))); mzc(o, d, suave(0.3f, 0.8f, pend) * 0.6f); break; }
    case NACAR: { float a[3] = {0.80f, 0.77f, 0.80f}, b[3] = {0.62f, 0.72f, 0.74f}, d[3] = {0.90f, 0.78f, 0.74f}; memcpy(o, a, 12); mzc(o, b, suave(0, 0.4f, fbm(n, 3.4, 3, 0.5f))); mzc(o, d, suave(0.05f, 0.4f, fbm(n, 5.1, 3, 0.5f))); break; }
    case CENIZA: { float a[3] = {0.40f, 0.34f, 0.32f}, b[3] = {0.24f, 0.21f, 0.22f}, d[3] = {0.70f, 0.38f, 0.22f}; memcpy(o, a, 12); mzc(o, b, suave(0, 0.4f, fbm(n, 4, 3, 0.5f))); mzc(o, d, 0.75f * suave(0.18f, 0.02f, fabsf(fbm(n, 5, 3, 0.55f)))); break; }
    case COBALTO: { float a[3] = {0.27f, 0.36f, 0.55f}, b[3] = {0.52f, 0.60f, 0.72f}, d[3] = {0.20f, 0.22f, 0.40f}, i[3] = {0.88f, 0.92f, 0.96f}; memcpy(o, a, 12); mzc(o, b, suave(0, 1800, (float)h + v * 700)); mzc(o, d, suave(-600, -1900, (float)h)); mzc(o, i, suave(0.78f, 0.86f, lat + v * 0.1f)); break; }
    case VENDAVAL: {
        float y = (float)n.z + 0.025f * fbm(n, 3, 4, 0.55f), k = 0.5f + 0.5f * sinf(y * 21 + 1.8f * sinf(y * 7)), q = 0.5f + 0.5f * sinf(y * 47 + 2);
        float a[3] = {0.80f, 0.60f, 0.40f}, b[3] = {0.93f, 0.84f, 0.68f}, d[3] = {0.55f, 0.33f, 0.26f};
        memcpy(o, a, 12); mzc(o, b, k); mzc(o, d, q * 0.45f);
        float ox = (float)(n.x - 0.80), oy = (float)(n.y - 0.48), oz = (float)(n.z + 0.36) * 1.9f, t[3] = {0.45f, 0.62f, 0.62f}; mzc(o, t, suave(0.26f, 0.12f, sqrtf(ox * ox + oy * oy + oz * oz))); return;
    }
    default: { float a[3] = {1.0f, 0.80f, 0.42f}, b[3] = {1, 0.95f, 0.75f}; memcpy(o, a, 12); mzc(o, b, 0.5f + fbm(n, 8, 4, 0.6f)); return; }
    }
    float k = 1 + 0.20f * v + 0.14f * f; for (int i = 0; i < 3; i++) o[i] = clampf(o[i] * k, 0, 1);
}
int zona(int c, V3 n)
{
    if (c == VENDAVAL || c == LUMBRE) return Z_LLANO;
    double h = altura(c, n);
    if (c == BRISA && len(sub(n, base_dir)) * cuerpos[c].radio < 6000) return Z_BASE;
    if (fabs(n.z) > 0.87) return Z_POLO;
    if (c == BRISA) {
        if (h < 0) return Z_AGUA;
        if (h < 40) return Z_COSTA;
        if (h > 1300) return Z_MONTE;
        float o[3]; color_suelo(c, n, 300, 0, o);
        return o[0] > 0.52f ? Z_DESIERTO : Z_LLANO;
    }
    if (h > 1300) return Z_MONTE;
    return h < -500 ? Z_CRATER : Z_LLANO;
}

void mundo_iniciar(void)
{
    u32 s = 20261227; for (int i = 0; i < 256; i++) perm[i] = i;
    for (int i = 255; i > 0; i--) { int j = azar(&s) % (i + 1); u8 t = perm[i]; perm[i] = perm[j]; perm[j] = t; }
    memcpy(perm + 256, perm, 256);
    for (int i = 0; i < NCUERPOS; i++) {
        Cuerpo *c = &cuerpos[i]; c->mu = c->g * c->radio * c->radio;
        if (c->padre >= 0) { Cuerpo *p = &cuerpos[c->padre]; c->n = sqrt(p->mu / (c->a * c->a * c->a)); c->soi = c->a * pow(c->mu / p->mu, 0.4); }
        else c->soi = 1e30;
        c->giro = c->dia > 0 ? 2 * M_PI / c->dia : c->n;
        c->giro0 = 0;
    }
    /* La base queda en el ecuador, en una costa con mar al este. En t=0 allí es media mañana. */
    double lon = 1.361; base_dir = v3(cos(lon), sin(lon), 0.0);
    double sol = cuerpos[BRISA].fase + M_PI; /* dirección de la estrella */
    cuerpos[BRISA].giro0 = sol - lon - 0.75;
}
double densidad(int c, double h)
{
    const Cuerpo *b = &cuerpos[c];
    if (b->atm <= 0 || h >= b->atm) return 0;
    if (h < 0) h = 0;
    return b->rho0 * exp(-h / b->escala) * (h > b->atm * 0.8 ? (b->atm - h) / (b->atm * 0.2) : 1);
}
double cuerpo_giro(int c, double t) { const Cuerpo *b = &cuerpos[c]; return fmod(b->giro * t + b->giro0 + (b->dia > 0 ? 0 : b->fase), 2 * M_PI); }
void cuerpo_estado(int c, double t, V3 *r, V3 *v)
{
    const Cuerpo *b = &cuerpos[c];
    if (b->padre < 0) { if (r) *r = v3(0, 0, 0); if (v) *v = v3(0, 0, 0); return; }
    double u = fmod(b->fase + b->n * t, 2 * M_PI), C = cos(u), S = sin(u), ci = cos(b->incl), si = sin(b->incl);
    if (r) *r = v3(b->a * C, b->a * S * ci, b->a * S * si);
    if (v) { double w = b->a * b->n; *v = v3(-w * S, w * C * ci, w * C * si); }
}
V3 cuerpo_abs(int c, double t) { V3 s = v3(0, 0, 0), r; for (; c > 0; c = cuerpos[c].padre) { cuerpo_estado(c, t, &r, NULL); s = add(s, r); } return s; }

/* --- Kepler con variable universal --- */
static void stumpff(double z, double *c, double *s)
{
    if (z > 1e-3) { double q = sqrt(z); *c = (1 - cos(q)) / z; *s = (q - sin(q)) / (q * z); }
    else if (z < -1e-3) { double q = sqrt(-z); *c = (cosh(q) - 1) / -z; *s = (sinh(q) - q) / (q * -z); }
    else { *c = 0.5 - z / 24 + z * z / 720; *s = 1.0 / 6 - z / 120 + z * z / 5040; }
}
void kepler(double mu, V3 r0, V3 v0, double dt, V3 *r, V3 *v)
{
    if (dt == 0 || dot(r0, r0) <= 0) { *r = r0; if (v) *v = v0; return; }
    double R = len(r0), v2 = dot(v0, v0), vr = dot(r0, v0) / R, al = 2 / R - v2 / mu, sm = sqrt(mu);
    if (al > 0) { double T = 2 * M_PI / (sm * al * sqrt(al)); dt = fmod(dt, T); }
    double lo, hi, x;
    /* f(x) es creciente: se acota y se refina con Newton protegido por bisección. */
    #define FX(x, F, D) do { double _z = al * (x) * (x), C, S; stumpff(_z, &C, &S); F = R * vr / sm * (x) * (x) * C + (1 - al * R) * (x) * (x) * (x) * S + R * (x) - sm * dt; \
        D = R * vr / sm * (x) * (1 - _z * S) + (1 - al * R) * (x) * (x) * C + R; } while (0)
    double F, D; x = al > 0 ? sm * al * dt : sm * dt / R;
    if (al <= 0 && dt != 0) { double lim = fabs(dt) * sm / R; double k = al < -1e-14 ? log(1 + fabs(dt) * sm * pow(-al, 1.5) * 2 + 1) / sqrt(-al) + 1 / sqrt(-al) : lim; if (fabs(x) > k) x = dt > 0 ? k : -k; }
    double paso = fabs(x) * 0.5 + sqrt(R); lo = hi = x;
    FX(x, F, D);
    if (F > 0) { for (int i = 0; i < 80 && F > 0; i++) { hi = lo; lo -= paso; paso *= 2; FX(lo, F, D); } }
    else for (int i = 0; i < 80 && F < 0; i++) { lo = hi; hi += paso; paso *= 2; FX(hi, F, D); }
    if (x < lo || x > hi) x = 0.5 * (lo + hi);
    for (int i = 0; i < 60; i++) {
        FX(x, F, D);
        if (F > 0) hi = x; else lo = x;
        double nx = x - F / D;
        if (!(nx > lo && nx < hi)) nx = 0.5 * (lo + hi);
        if (fabs(nx - x) <= 1e-13 * (fabs(x) + 1)) { x = nx; break; }
        x = nx;
    }
    #undef FX
    double z = al * x * x, C, S; stumpff(z, &C, &S);
    double f = 1 - x * x / R * C, g = dt - x * x * x / sm * S;
    V3 rr = mad(mul(r0, f), v0, g); double r1 = fmax(len(rr), 1e-3);
    double fd = sm / (r1 * R) * x * (z * S - 1), gd_ = 1 - x * x / r1 * C;
    if (v) *v = mad(mul(r0, fd), v0, gd_);
    *r = rr;
}
/* Segundos desde el periapsis; s = r·v / raíz de mu. Vale también para órbitas radiales y parabólicas. */
static double desde_pe(double mu, double e, double al, double p, double R, double s)
{
    if (e < 1e-9) return 0;
    if (al * R > 1e-9) { double q = s * sqrt(al); return (atan2(q, 1 - R * al) - q) / (al * sqrt(al * mu)); }
    if (al * R < -1e-9) { double q = s * sqrt(-al); return (q - asinh(q / e)) / (-al * sqrt(-al * mu)); }
    return (p * s + s * s * s / 3) / (2 * sqrt(mu));
}
Orbita orbita(double mu, V3 r, V3 v)
{
    Orbita o; V3 h = cross(r, v); double R = len(r), v2 = dot(v, v), rv = dot(r, v), al = 2 / R - v2 / mu; o.mu = mu; o.h = len(h);
    int recta = o.h <= 1e-9 * R * sqrt(v2); if (recta) { h = cross(r, cross(v3(0, 0, 1), r)); if (dot(h, h) < 1e-12 * R * R * R * R) h = v3(1, 0, 0); }
    o.en = norm(h);
    V3 e = sub(mul(r, v2 / mu - 1 / R), mul(v, rv / mu)); o.e = recta ? 1 : len(e);
    o.ex = recta ? mul(r, -1 / R) : o.e > 1e-9 ? mul(e, 1 / o.e) : norm(r); o.ey = cross(o.en, o.ex);
    int ce = al * R > 1e-9; double p = o.h * o.h / mu;
    if (ce && o.e > 1 - 1e-10) o.e = 1 - 1e-10;
    if (!ce && o.e < 1) o.e = 1;
    o.a = al != 0 ? 1 / al : INFINITY; o.pe = ce && recta ? o.a * (1 - o.e) : p / (1 + o.e);
    o.ap = ce ? o.a * (1 + o.e) : INFINITY; o.per = ce ? 2 * M_PI * sqrt(o.a * o.a * o.a / mu) : INFINITY;
    o.incl = acos(clampd(o.en.z, -1, 1)); o.nu = atan2(dot(r, o.ey), dot(r, o.ex));
    o.tpe = -desde_pe(mu, o.e, al, p, R, rv / sqrt(mu)); if (ce && o.tpe < 0) o.tpe += o.per;
    return o;
}
V3 orbita_punto(const Orbita *o, double nu) { double r = o->pe * (1 + o->e) / fmax(1 + o->e * cos(nu), 1e-12); return add(mul(o->ex, r * cos(nu)), mul(o->ey, r * sin(nu))); }
double orbita_tiempo(const Orbita *o, double nu)
{
    if (o->e < 1) { double E = 2 * atan2(sqrt(1 - o->e) * sin(nu / 2), sqrt(1 + o->e) * cos(nu / 2)); return (E - o->e * sin(E)) * sqrt(o->a * o->a * o->a / o->mu); }
    if (o->e - 1 < 1e-9 || !isfinite(o->a)) { double D = tan(clampd(nu, -3.14, 3.14) / 2), p = 2 * o->pe; return (D + D * D * D / 3) * sqrt(p * p * p / o->mu) / 2; }
    double t = sqrt((o->e - 1) / (o->e + 1)) * tan(nu / 2); t = clampd(t, -1 + 1e-15, 1 - 1e-15);
    double H = 2 * atanh(t); return (o->e * sinh(H) - H) * sqrt(-o->a * o->a * o->a / o->mu);
}
/* Segundos desde el periapsis hasta el radio R, subiendo (o -1). */
static double cruce(const Orbita *o, double R)
{
    if (R < o->pe || R > o->ap) return -1;
    double p = o->pe * (1 + o->e), al = 1 / o->a; return desde_pe(o->mu, o->e, al, p, R, sqrt(fmax(0, 2 * R - p - al * R * R)));
}
static double dist_a(const Tramo *s, int c, double t) { V3 r, b; kepler(cuerpos[s->cuerpo].mu, s->r, s->v, t - s->t0, &r, NULL); cuerpo_estado(c, t, &b, NULL); return len(sub(r, b)); }
static double entrada_soi(const Tramo *s, int c, double t1)
{
    const Cuerpo *b = &cuerpos[c];
    if (s->o.pe > b->a + b->soi || s->o.ap < b->a - b->soi) return -1;
    double per = fmin(s->o.per, 2 * M_PI / b->n), T = t1 - s->t0, h = fmin(per / 90, T / 24); int n = (int)(T / h) + 1; if (n > 400) n = 400;
    h = T / n;
    double a = dist_a(s, c, s->t0), m = dist_a(s, c, s->t0 + h), tm = s->t0 + h;
    if (a < b->soi) { a = b->soi * 1.0001; }
    for (int i = 2; i <= n + 1; i++) {
        double t = s->t0 + h * i, d = i <= n ? dist_a(s, c, t) : 1e300;
        if ((m <= a && m <= d) || m < b->soi) {
            double lo = tm - h, hi = fmin(tm + h, t1), dm = m, tt = tm;
            if (m >= b->soi) {
                for (int k = 0; k < 36; k++) { double x = lo + (hi - lo) * 0.382, y = lo + (hi - lo) * 0.618; if (dist_a(s, c, x) < dist_a(s, c, y)) hi = y; else lo = x; }
                tt = 0.5 * (lo + hi); dm = dist_a(s, c, tt);
            }
            if (dm < b->soi) {
                double x = fmax(s->t0, tm - h), y = tt;
                if (dist_a(s, c, x) > b->soi) { for (int k = 0; k < 44; k++) { double z = 0.5 * (x + y); if (dist_a(s, c, z) < b->soi) y = z; else x = z; } return y; }
            }
        }
        a = m; m = d; tm = t;
    }
    return -1;
}
int trayectoria(int cuerpo, V3 r, V3 v, double t, Tramo *out, int max)
{
    int n = 0;
    while (n < max) {
        Tramo *s = &out[n++]; const Cuerpo *b = &cuerpos[cuerpo];
        s->cuerpo = cuerpo; s->r = r; s->v = v; s->t0 = t; s->fin = FIN_NADA; s->destino = -1; s->o = orbita(b->mu, r, v);
        double tp = isfinite(s->o.per) && s->o.tpe > s->o.per / 2 ? s->o.per - s->o.tpe : -s->o.tpe; /* segundos desde el periapsis */
        double fin = isfinite(s->o.per) ? s->o.per : 1e12, x;
        if (b->padre >= 0 && s->o.ap > b->soi * 1.0005 && (x = cruce(&s->o, b->soi * 1.0005)) > 0) { double dt = x - tp; if (dt < 0 && isfinite(s->o.per)) dt += s->o.per; if (dt >= 0) { fin = fmin(fin, dt); s->fin = FIN_ESCAPE; s->destino = b->padre; } }
        else if (!isfinite(fin) || fin > 1e11) fin = 2e8;
        double lim = b->radio + b->atm;
        if (s->o.pe < lim && (len(r) > lim || tp > 0) && (x = cruce(&s->o, lim)) > 0) {
            double dt = -x - tp; if (dt < 0 && isfinite(s->o.per)) dt += s->o.per;
            if (dt >= 0 && dt < fin) { fin = dt; s->fin = b->atm > 0 ? FIN_AIRE : FIN_IMPACTO; }
        }
        s->t1 = t + fin;
        for (int c = 1; c < NCUERPOS; c++) if (cuerpos[c].padre == cuerpo) { double e = entrada_soi(s, c, s->t1); if (e > 0) { s->t1 = e; s->fin = FIN_ENCUENTRO; s->destino = c; } }
        if (s->fin != FIN_ESCAPE && s->fin != FIN_ENCUENTRO) break;
        kepler(b->mu, r, v, s->t1 - t, &r, &v); t = s->t1;
        V3 br, bv;
        if (s->fin == FIN_ESCAPE) { cuerpo_estado(cuerpo, t, &br, &bv); r = add(r, br); v = add(v, bv); cuerpo = b->padre; }
        else { cuerpo_estado(s->destino, t, &br, &bv); r = sub(r, br); v = sub(v, bv); cuerpo = s->destino; }
    }
    return n;
}
int cambiar_soi(int *c, V3 *r, V3 *v, double t)
{
    const Cuerpo *b = &cuerpos[*c]; V3 br, bv; double d = len(*r);
    if (b->padre >= 0 && d > b->soi * 1.0005) { cuerpo_estado(*c, t, &br, &bv); *r = add(*r, br); *v = add(*v, bv); *c = b->padre; return 1; }
    for (int i = 1; i < NCUERPOS; i++) if (cuerpos[i].padre == *c && fabs(d - cuerpos[i].a) < cuerpos[i].soi) {
        cuerpo_estado(i, t, &br, &bv);
        if (len(sub(*r, br)) < cuerpos[i].soi) { *r = sub(*r, br); *v = sub(*v, bv); *c = i; return 1; }
    }
    return 0;
}
