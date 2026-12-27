/* Todo el sonido se sintetiza aquí, en su hilo y sin reservar memoria. Se trabaja en tramos de 32 muestras:
   los parámetros se calculan por tramo y las ganancias se interpolan dentro de él. Efectos, música y sala
   van a 24 kHz y se doblan al mezclar; motor y viento, a 48 kHz. */
#include "audio.h"
#include "plat.h"
#define FM 48000.f
#define FL 24000.f
enum { TRAMO = 32, MEDIO = TRAMO / 2, NVOZ = 8, NNOTA = 20 };
volatile float audio_volumen = 0.8f;
static volatile float o_mot, o_air = 1, o_vie; static volatile int o_sol, o_mus;
static int cola[16]; static u32 ce, cl;     /* escribe el juego, lee el hilo de sonido */
void sonido(int id)
{
    u32 e = __atomic_load_n(&ce, __ATOMIC_RELAXED);
    if (id < 0 || id > SO_DATO || e - __atomic_load_n(&cl, __ATOMIC_ACQUIRE) >= LEN(cola)) return;
    cola[e % LEN(cola)] = id; __atomic_store_n(&ce, e + 1, __ATOMIC_RELEASE);
}
void audio_vuelo(float m, float a, int s, float v) { o_mot = clampf(m, 0, 1); o_air = clampf(a, 0, 1); o_sol = s; o_vie = clampf(v, 0, 1); }
void audio_musica(int c) { o_mus = c < 0 || c > 5 ? 0 : c; }

/* --- piezas básicas --- */
static float seno[1025], calida[1025], tono[128];
static u32 rs = 0x1234567;
static inline float blanco_de(u32 *s) { return (float)(int32_t)azar(s) * (1 / 2147483648.f); }
static float blanco(void) { return blanco_de(&rs); }
static inline float onda(const float *t, u32 f) { u32 i = f >> 22; float a = t[i]; return a + (t[i + 1] - a) * ((f & 0x3fffff) * (1 / 4194304.f)); }
static inline u32 paso(float hz) { return (u32)(hz * (4294967296.f / FM)); }
static inline float corte(float hz) { float x = 6.2831853f * hz / FM; return x / (1 + x); }       /* un polo */
static void iniciar(void)
{
    static const float h[6] = {1, .42f, .22f, .10f, .05f, .02f};
    for (int i = 0; i <= 1024; i++) { float a = i * 6.2831853f / 1024, c = 0; for (int k = 0; k < 6; k++) c += h[k] * sinf(a * (k + 1)); seno[i] = sinf(a); calida[i] = c * .72f; }
    for (int i = 0; i < 128; i++) tono[i] = 440 * powf(2, (i - 69) / 12.f);
}

/* --- notas: FM suave de dos operadores; la envolvente es la resta de dos caídas, así que nace en cero --- */
typedef struct { u32 f, d, g, e; float a, b, ca, ind, pan; int bus; } Nota;
static Nota notas[NNOTA];
static void toca(float hz, float vol, float dura, float razon, float ind, float pan, int bus)
{
    Nota *n = NULL; for (int i = 0; i < NNOTA && !n; i++) if (notas[i].a == 0) n = &notas[i];
    if (!n) return;
    Nota q = {0, paso(hz) * 2, 0, paso(hz * razon) * 2, vol, vol, expf(-TRAMO / FM / dura), ind / vol, pan, bus}; *n = q;
}
static void notas_tramo(float *L, float *R, float *ML, float *MR, int n)
{
    static const float cb = .8266f; /* 3,5 ms */
    for (int i = 0; i < NNOTA; i++) {
        Nota *q = &notas[i]; if (q->a == 0) continue;
        float *A = q->bus ? ML : L, *B = q->bus ? MR : R, e = q->a - q->b; q->a *= q->ca; q->b *= cb; const float de = (q->a - q->b - e) / n, k = q->ind * 6.8e8f, gl = 1 - q->pan, gr = 1 + q->pan;
        u32 f = q->f, g = q->g; const u32 d = q->d, dg = q->e;
        for (int j = 0; j < n; j++) { e += de; f += d; g += dg; float y = onda(seno, f + (u32)(int32_t)(onda(seno, g) * e * k)) * e; A[j] += y * gl; B[j] += y * gr; }
        q->f = f; q->g = g; if (q->a < 1.5e-4f && q->b < 1e-5f) q->a = q->b = 0;
    }
}

/* --- efectos: ruido filtrado que cambia de corte, un cuerpo grave que cae de tono y notas --- */
typedef struct { float dur, at; float ra, rc, f0, f1, ft; float ba, bc, h0, h1, ht; } Efecto;
static const Efecto efe[] = {
    [SO_SEPARA]   = {.7f, .0015f, 1.1f, .055f, 3200, 260, .05f, .40f, .13f, 150, 46, .05f},
    [SO_ENCIENDE] = {1.1f, .10f, 1.0f, .26f, 300, 1500, .16f, .40f, .20f, 48, 72, .12f},
    [SO_PARA]     = {1.2f, .07f, 1.1f, .22f, 1900, 420, .16f, .45f, .10f, 95, 48, .06f},
    [SO_EXPLOTA]  = {3.2f, .002f, 2.3f, .55f, 4200, 130, .22f, .85f, .50f, 88, 34, .22f},
    [SO_PIEZA]    = {.25f, .001f, .30f, .012f, 2600, 700, .02f, .26f, .045f, 210, 120, .02f},
    [SO_TREN]     = {.65f,.015f,.48f,.12f,1650,340,.07f,.23f,.09f,240,74,.065f},
    [SO_ONDA]     = {2.1f,.012f,1.3f,.6f,720,75,.22f,.45f,.34f,68,31,.18f},
    [SO_DATO]     = {0},
};
typedef struct { float t, hz, vol, dura; } Paso;
#define FIN {-1, 0, 0, 0}
static const Paso melo[][8] = {
    [SO_MOVER]     = {{0, 1174.7f, .085f, .022f}, FIN},
    [SO_ACEPTAR]   = {{0, 587.3f, .085f, .09f}, {.07f, 880, .095f, .13f}, FIN},
    [SO_VOLVER]    = {{0, 587.3f, .080f, .07f}, {.07f, 440, .080f, .11f}, FIN},
    [SO_NO]        = {{0, 196, .17f, .06f}, {.13f, 174.6f, .17f, .09f}, FIN},
    [SO_SEPARA]    = {{0, 437, .05f, .10f}, {0, 1130, .025f, .06f}, FIN},
    [SO_ENCIENDE]  = {FIN}, [SO_PARA] = {FIN}, [SO_EXPLOTA] = {FIN},
    [SO_CIENCIA]   = {{0, 740, .075f, .20f}, {.10f, 987.8f, .075f, .22f}, {.20f, 1480, .070f, .45f}, FIN},
    [SO_CONTRATO]  = {{0, 440, .09f, .16f}, {.14f, 587.3f, .09f, .16f}, {.28f, 740, .09f, .18f}, {.42f, 880, .10f, .55f}, {.42f, 587.3f, .06f, .55f}, FIN},
    [SO_INVESTIGA] = {{0, 493.9f, .07f, .18f}, {.09f, 587.3f, .07f, .18f}, {.18f, 740, .07f, .20f}, {.27f, 987.8f, .07f, .22f}, {.40f, 1174.7f, .075f, .60f}, {.40f, 740, .05f, .60f}, FIN},
    [SO_PIEZA]     = {{.0f, 523, .03f, .03f}, FIN},
    [SO_TREN]      = {{.47f,116,.085f,.06f},{.51f,184,.05f,.03f},FIN},
    [SO_ONDA]      = {FIN},
    [SO_DATO]      = {{0,880,.058f,.07f},{.12f,1320,.04f,.16f},FIN},
    [SO_ALARMA]    = {{0, 740, .11f, .06f}, {.16f, 587.3f, .11f, .07f}, FIN},
};
typedef struct { int id, k; float t, a, r, b, l1, l2; u32 f; } Voz;
static Voz voz[NVOZ];
static void efectos_tramo(float *s, int n)
{
    const float dt = n / FL;
    for (int i = 0; i < NVOZ; i++) {
        Voz *v = &voz[i]; if (v->id < 0) continue;
        const Efecto *e = &efe[v->id < LEN(efe) ? v->id : 0]; const Paso *p = melo[v->id];
        while (p[v->k].t >= 0 && v->t >= p[v->k].t) { const Paso *q = &p[v->k++]; toca(q->hz, q->vol, q->dura, v->id == SO_SEPARA ? 1.41f : 2, v->id == SO_NO || v->id == SO_ALARMA ? 1.3f : .7f, 0, 0); }
        if (e->dur > 0) {
            float q = expf(-v->t / e->ft), g = corte(2 * (e->f1 + (e->f0 - e->f1) * q)), fin = clampf((e->dur - v->t) * 12, 0, 1), at = 1 - expf(-(v->t + dt) / e->at);
            float r1 = e->ra * expf(-(v->t + dt) / e->rc) * at * fin, b1 = e->ba * expf(-(v->t + dt) / e->bc) * at * fin, dr = (r1 - v->r) / n, db = (b1 - v->b) / n;
            u32 d = 2 * paso(e->h1 + (e->h0 - e->h1) * expf(-v->t / e->ht));
            float l1 = v->l1, l2 = v->l2, r = v->r, b = v->b; u32 f = v->f, x = rs;
            for (int j = 0; j < n; j++) { l1 += (blanco_de(&x) - l1) * g; l2 += (l1 - l2) * g; r += dr; b += db; f += d; s[j] += l2 * r + onda(calida, f) * b; }
            v->l1 = l1; v->l2 = l2; v->r = r; v->b = b; v->f = f; rs = x;
        }
        v->t += dt; if (v->t >= e->dur && p[v->k].t < 0) v->id = -1;
    }
}
static void efectos_nuevos(void)
{
    u32 e = __atomic_load_n(&ce, __ATOMIC_ACQUIRE);
    for (; cl != e; __atomic_store_n(&cl, cl + 1, __ATOMIC_RELEASE)) {
        int id = cola[cl % LEN(cola)], k = -1;
        for (int i = 0; i < NVOZ; i++) { if (voz[i].id < 0) k = i; else if (voz[i].id == id && voz[i].t < .04f) { k = -1; break; } }   /* varios iguales a la vez son uno */
        if (k >= 0) { Voz v = {id, 0, 0, 0, 0, 0, 0, 0, 0}; voz[k] = v; }
    }
}

/* --- motor y viento --- */
static void motor_tramo(float *L, float *R, int n)
{
    static float mot, air = 1, vie, sol, tur, tur0, raf, raf0, g0, gv0; static float zm[8], zv[4]; static int cta;
    mot += (o_mot - mot) * .020f; air += (o_air - air) * .012f; vie += (o_vie - vie) * .010f; sol += ((o_sol ? 1.f : 0.f) - sol) * .02f;
    if ((cta = (cta + 1) & 63) == 0) { tur0 = blanco(); raf0 = blanco(); }
    tur += (tur0 - tur) * .03f; raf += (raf0 - raf) * .006f; u32 s = rs;
    float g = mot < .002f ? 0 : (.30f + .70f * mot) * fminf(1, mot * 6) * (1 + .22f * tur) * (.42f + .58f * air), gv = vie < .002f ? 0 : vie * (.75f + .5f * raf);
    if (g > 0 || g0 > 0) {
        const float dg = (g - g0) / n, fg = 6.2831853f * (52 + 34 * mot) / FM, fc = 6.2831853f * (165 + 150 * mot + 60 * sol) / FM, a1 = corte(900 + 2600 * mot * air), a2 = corte(420), rug = (.05f + .30f * air) * (.45f + .55f * mot), chi = sol * air * 3.2f;
        float l1 = zm[0], b1 = zm[1], l2 = zm[2], b2 = zm[3], h1 = zm[4], h2 = zm[5], h3 = zm[6], k1 = zm[7], q = g0;
        for (int j = 0; j < n; j++) {
            float x = blanco_de(&s), y = blanco_de(&s);
            l1 += fg * b1; b1 += fg * (x - l1 - .75f * b1); l2 += fc * b2; b2 += fc * (x - l2 - 1.1f * b2);
            h1 += (x - h1) * a1; h2 += (y - h2) * a1; h3 += ((h1 + h2) * .5f - h3) * a2; q += dg;
            float m = l1 * 5.2f + l2 * 3.9f, c = l2 > 0 ? l2 - .22f : -l2 - .22f; k1 += ((c > 0 ? c : 0) - k1) * .2f;   /* k1: chisporroteo del combustible sólido */
            m = m > 1.5f ? 1.5f : m < -1.5f ? -1.5f : m; m = m * (.56f - .083f * m * m) + k1 * chi * x - h3 * rug;
            L[j] += (m + h1 * rug) * q; R[j] += (m + h2 * rug) * q;
        }
        zm[0] = l1; zm[1] = b1; zm[2] = l2; zm[3] = b2; zm[4] = h1; zm[5] = h2; zm[6] = h3; zm[7] = k1; g0 = g;
    }
    if (gv > 0 || gv0 > 0) {
        const float d = (gv - gv0) / n * .42f, f = 6.2831853f * (260 + 900 * vie + 160 * raf) / FM; float l1 = zv[0], b1 = zv[1], l2 = zv[2], b2 = zv[3], q = gv0 * .42f;
        for (int j = 0; j < n; j++) { q += d; l1 += f * b1; b1 += f * (blanco_de(&s) - l1 - .7f * b1); l2 += f * b2; b2 += f * (blanco_de(&s) - l2 - .7f * b2); L[j] += b1 * q; R[j] += b2 * q; }
        zv[0] = l1; zv[1] = b1; zv[2] = l2; zv[3] = b2; gv0 = gv;
    }
    rs = s;
}

/* --- música: dos piezas propias, con acordes tenidos, bajo y notas sueltas. Alturas en MIDI. --- */
typedef struct { u8 n[4], bajo; } Acorde;
static const Acorde base_ac[8] = {{{50, 57, 64, 66}, 38}, {{47, 54, 62, 64}, 35}, {{55, 59, 62, 66}, 43}, {{52, 57, 61, 66}, 45}, {{52, 55, 59, 66}, 40}, {{54, 57, 61, 64}, 42}, {{55, 59, 62, 69}, 43}, {{57, 62, 64, 69}, 45}};
static const Acorde esp_ac[6] = {{{50, 57, 64, 69}, 38}, {{46, 53, 57, 64}, 34}, {{53, 60, 57, 67}, 41}, {{48, 55, 62, 69}, 36}, {{43, 50, 58, 69}, 43}, {{45, 52, 60, 67}, 33}};
static const struct { float t; u8 n; } tema[] = {{0, 78}, {1.5f, 76}, {2, 74}, {4.5f, 71}, {6, 74}, {7, 76}, {8, 78}, {9, 74}, {10.5f, 71}, {12, 73}, {13.5f, 76}, {14.5f, 69},
    {16, 79}, {17, 78}, {18, 76}, {19, 71}, {20.5f, 73}, {21.5f, 76}, {22.5f, 81}, {24, 83}, {25.5f, 81}, {26.5f, 78}, {28, 76}, {30, 74}, {31, 76}};
typedef struct { u32 fi, fd, di, dd; float a, m; } Tenida;
static Tenida ten[8]; static int turno; static u32 bajo_f, bajo_d; static float bajo_a, bajo_m;
static void acorde(const Acorde *a, float nivel)
{
    turno ^= 4; for (int i = 0; i < 4; i++) {
        ten[(turno ^ 4) | i].m = 0; Tenida *t = &ten[turno | i]; float f = tono[a->n[i]], k = .0011f + .0004f * i;
        t->di = paso(f * (1 + k)) * 2; t->dd = paso(f * (1 - k)) * 2; t->m = nivel * (1.15f - .11f * i);
    }
    bajo_m = nivel * 1.15f; bajo_d = paso(tono[a->bajo]) * 2;
}
static void musica_calla(void) { for (int i = 0; i < 8; i++) ten[i].a = ten[i].m = 0; bajo_a = bajo_m = 0; for (int i = 0; i < NNOTA; i++) if (notas[i].bus) notas[i].a = notas[i].b = 0; }
/* Tres ambientes originales sobre el sintetizador de la consola.
   El banco y el máximo de voces son compartidos con el resto del juego. */
static const Acorde ambiente[3][4]={
    {{{45,52,55,59},33},{{48,52,58,62},36},{{43,50,53,60},31},{{44,51,57,59},32}},
    {{{50,53,57,64},38},{{46,53,55,62},34},{{43,50,57,58},31},{{45,52,55,61},33}},
    {{{53,60,67,69},41},{{52,59,62,69},40},{{48,55,62,65},36},{{50,57,60,64},38}}
};
static void musica_guion(int cual, int n)
{
    static int de; static float t; static int ac, vuelta, k, medio; static float sig;
    if (cual != de) { de = cual; t = 0; ac = vuelta = k = 0; medio = 0; sig = 5; musica_calla(); if (cual) acorde(cual>=3?ambiente[cual-3]:cual == 1 ? base_ac : esp_ac, cual>=3?.021f:.026f); }
    if (!cual) return;
    if (cual>=3) {
        /* Pulsos cortos en el frente, compás ternario al entrar y
           campanas espaciadas al pisar otro mundo. */
        const int pasos=cual==4?12:16;
        t+=n/FM*(cual==3?7.2f:cual==4?5.0f:2.f);
        if (t>=pasos) {
            t-=pasos; k=0;
            if (++ac==4) { ac=0; vuelta=(vuelta+1)&3; }
            acorde(&ambiente[cual-3][ac],.021f);
        }
        if (k>t) return;
        const Acorde *a=&ambiente[cual-3][ac]; int j=k++;
        if (cual==3) {
            if (!(j%4) || j==7 || j==14) toca(tono[a->bajo],.064f,.12f,1,.85f,0,1);
            if ((j&3)==2 || (vuelta && j==13)) toca(tono[a->n[(j/4+vuelta)&3]+12],.031f,.21f,2.01f,1.6f,j<8?-.4f:.4f,1);
        } else if (cual==4) {
            if (j==0 || j==2 || j==6) toca(tono[a->bajo+12],.046f,.16f,1.5f,.5f,0,1);
            if (j==4 || j==9) toca(tono[a->n[(ac+vuelta+j)&3]+12],.026f,.62f,2,.6f,j==4?-.5f:.5f,1);
        } else if (j==0 || j==5 || j==8 || (vuelta && j==14)) {
            toca(tono[a->n[(j+ac+vuelta)&3]+(j==5?24:12)],.033f,1.13f,3.01f,.55f,j<8?-.48f:.48f,1);
        }
        return;
    }
    if (cual == 1) {                                   /* 66 pulsos por minuto; cuatro vueltas distintas de 32 pulsos */
        t += n / FM * 1.1f; if (t >= 32) { t -= 32; k = ac = medio = 0; vuelta = (vuelta + 1) & 3; acorde(base_ac, .027f); }
        if ((int)(t / 4) != ac) { ac = (int)(t / 4) & 7; acorde(&base_ac[ac], .027f); }
        for (; k < LEN(tema) && t >= tema[k].t; k++) {
            if (vuelta == 2 || (vuelta == 0 && k % 5 == 3)) continue;
            toca(tono[tema[k].n - (vuelta == 3 ? 12 : 0)], .040f + .008f * blanco(), 1.1f, 2, .9f, (k & 1 ? .35f : -.25f), 1);
        }
        for (; t >= medio * .5f + .02f; medio++) if (vuelta >= 2 && medio % 8 != 5 && medio % 8 != 7) {
            static const u8 arp[8] = {0, 2, 1, 3, 2, 0, 1, 0}; toca(tono[base_ac[ac].n[arp[medio & 7]] + 12], .015f + .004f * blanco(), .35f, 1, .5f, medio & 1 ? .5f : -.5f, 1);
        }
    } else {                                           /* sin pulso: acordes de doce segundos y destellos de dos notas */
        t += n / FM; if (t >= 12) { t -= 12; ac = (ac + 1) % 6; acorde(&esp_ac[ac], .026f); }
        if ((sig -= n / FM) <= 0) {
            u32 z = azar(&rs) >> 8; int m = esp_ac[ac].n[1 + z % 3] + 24; medio ^= 1;
            toca(tono[m], .022f + .006f * blanco(), 1.8f, 3, .45f, medio ? .5f : -.5f, 1); sig = medio ? .75f : 3.2f + (z >> 4) % 8 * .55f;
        }
    }
}
static void musica_tramo(float *L, float *R, int n)
{
    static float lfo, z[4]; static u32 dr; lfo += n / FL * .07f; if (lfo > 1) lfo -= 1;
    const float g = 2 * corte(850 + 350 * onda(seno, (u32)(lfo * 4294967040.f))); int hay = bajo_a > 1e-6f || bajo_m > 0;
    for (int j = 0; j < n; j++) L[j] = R[j] = 0;
    for (int i = 0; i < 8; i++) {
        Tenida *t = &ten[i]; if (t->m <= 0 && t->a < 1e-5f) { t->a = 0; continue; }
        const float d = (t->m - t->a) * .0009f / n; float a = t->a; u32 fi = t->fi, fd = t->fd; const u32 di = t->di, dd = t->dd; hay = 1;
        for (int j = 0; j < n; j++) { a += d; fi += di; fd += dd; L[j] += onda(calida, fi) * a; R[j] += onda(calida, fd) * a; }
        t->a = a; t->fi = fi; t->fd = fd;
    }
    if (!hay) return;
    const float d = (bajo_m - bajo_a) * .0012f / n; dr += (int32_t)(bajo_d - dr) / 64;
    float a = bajo_a, l1 = z[0], r1 = z[1], l2 = z[2], r2 = z[3]; u32 f = bajo_f; const u32 df = dr;
    for (int j = 0; j < n; j++) {
        a += d; f += df; float b = (onda(seno, f) + .38f * onda(seno, f * 2)) * a, p = L[j], q = R[j];
        l1 += (p + .35f * q - l1) * g; r1 += (q + .35f * p - r1) * g; l2 += (l1 - l2) * g; r2 += (r1 - r2) * g; L[j] = l2 + b; R[j] = r2 + b;
    }
    bajo_a = a; bajo_f = f; z[0] = l1; z[1] = r1; z[2] = l2; z[3] = r2;
}

/* --- reverberación: red de cuatro retardos con amortiguación --- */
static void sala(const float *s, float *L, float *R, int n)
{
    enum { A = 797, B = 1069, C = 1453, D = 1849 };
    static float za[A], zb[B], zc[C], zd[D], z[4]; static int pa, pb, pc, pd; float a = z[0], b = z[1], c = z[2], d = z[3];
    for (int j = 0; j < n; j++) {
        a += (za[pa] - a) * .62f; b += (zb[pb] - b) * .62f; c += (zc[pc] - c) * .62f; d += (zd[pd] - d) * .62f;
        float m = (a + b + c + d) * .5f, x = s[j] + 1e-15f;
        za[pa] = x + (a - m) * .87f; zb[pb] = x + (b - m) * .87f; zc[pc] = x + (c - m) * .87f; zd[pd] = x + (d - m) * .87f;
        if (++pa == A) pa = 0;
        if (++pb == B) pb = 0;
        if (++pc == C) pc = 0;
        if (++pd == D) pd = 0;
        L[j] += a - c; R[j] += b - d;
    }
    z[0] = a; z[1] = b; z[2] = c; z[3] = d;
}
static inline int16_t limita(float x)
{
    float a = x < 0 ? -x : x; if (a > .6f) { a = (a - .6f) * 2.5f; a = .6f + .39f * a / (1 + a); x = x < 0 ? -a : a; }
    return (int16_t)(x * 32767);
}

/* total: par */
void audio_mezcla(int16_t *out, int total)
{
    static int ini, cual; static float mus, vol, dl, dr, xl, xr, ul, ur; if (!ini) { iniciar(); for (int i = 0; i < NVOZ; i++) voz[i].id = -1; vol = audio_volumen; ini = 1; }
    efectos_nuevos();
    while (total > 1) {
        const int n = total < TRAMO ? total & ~1 : TRAMO, h = n / 2; float L[TRAMO], R[TRAMO], l[MEDIO], r[MEDIO], s[MEDIO] = {0}, ml[MEDIO], mr[MEDIO], rv[MEDIO];
        int quiere = o_mus; float meta = quiere == cual && cual ? 1 - .45f * o_mot * (.4f + .6f * o_air) : 0, m0 = mus;
        mus += clampf(meta - mus, -.0006f, .0004f); if (quiere != cual && mus < .001f) { cual = quiere; mus = 0; }
        musica_guion(cual, n); musica_tramo(ml, mr, h); efectos_tramo(s, h); for (int j = 0; j < h; j++) l[j] = r[j] = s[j];
        notas_tramo(l, r, ml, mr, h);
        float dm = (mus - m0) / h; for (int j = 0; j < h; j++) { m0 += dm; float p = ml[j] * m0, q = mr[j] * m0; rv[j] = (p + q) * .20f + (l[j] + r[j]) * .05f; l[j] += p; r[j] += q; }
        sala(rv, l, r, h);
        for (int j = 0; j < h; j++) { float a = l[j], b = r[j]; L[j * 2] = (ul + a) * .5f; R[j * 2] = (ur + b) * .5f; L[j * 2 + 1] = a; R[j * 2 + 1] = b; ul = a; ur = b; }
        motor_tramo(L, R, n);
        float v = vol, p = dl, q = dr, a = xl, b = xr; vol += (clampf(audio_volumen, 0, 1) - vol) * .02f; const float dv = (vol - v) / n;
        for (int j = 0; j < n; j++) {
            float x = L[j], y = R[j]; v += dv; p = x - a + p * .9985f + 1e-18f; a = x; q = y - b + q * .9985f + 1e-18f; b = y;   /* quita la componente continua */
            out[j * 2] = limita(p * v); out[j * 2 + 1] = limita(q * v);
        }
        dl = p; dr = q; xl = a; xr = b; out += n * 2; total -= n;
    }
}
