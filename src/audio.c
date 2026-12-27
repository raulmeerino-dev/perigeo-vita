/* Sonido sintetizado en el momento. Astra puede sustituirlo por grabaciones. */
#include "audio.h"
#include "plat.h"
volatile float audio_volumen = 0.8f;
static volatile float o_mot, o_air, o_vie; static volatile int o_sol, o_mus; static volatile u32 cola[8]; static volatile u32 ce, cl;
void sonido(int id) { if (ce - cl < 8) { cola[ce & 7] = id; ce++; } }
void audio_vuelo(float m, float a, int s, float v) { o_mot = m; o_air = a; o_sol = s; o_vie = v; }
void audio_musica(int c) { o_mus = c; }
static u32 r = 0x1234567; static inline float ru(void) { return (float)(int32_t)azar(&r) / 2147483648.f; }
static float sen[1025]; static inline float se(float f) { f -= floorf(f); f *= 1024; int i = (int)f; return sen[i] + (sen[i + 1] - sen[i]) * (f - i); }
typedef struct { int id; float t; float f, g; } Voz; static Voz voz[6];
static float efecto(Voz *v)
{
    static const float dur[] = {.05f, .16f, .14f, .18f, .5f, .7f, .8f, 2.4f, .7f, 1.1f, 1.3f, .14f, .35f}; float t = v->t, d = dur[v->id], e = 1 - t / d, s = 0; if (e <= 0) { v->id = -1; return 0; }
    #define TONO(hz) (v->f += (hz) / 48000.f, se(v->f))
    #define FILTRO(q) (v->g += (ru() - v->g) * (q))
    switch (v->id) {
    case SO_MOVER: s = TONO(880) * e * .16f; break; case SO_ACEPTAR: s = TONO(t < .06f ? 587 : 880) * e * .22f; break; case SO_VOLVER: s = TONO(t < .06f ? 587 : 392) * e * .2f; break; case SO_NO: s = TONO(165 - 160 * t) * e * .3f; break;
    case SO_SEPARA: s = FILTRO(.25f) * e * e * e * 1.2f + TONO(120 - 120 * t) * e * e * .5f; break; case SO_ENCIENDE: s = FILTRO(.06f + .2f * t) * e * 1.5f * fminf(1, t * 12); break;
    case SO_PARA: s = FILTRO(.12f) * e * e * 1.6f * fminf(1, t * 9); break; case SO_EXPLOTA: s = FILTRO(.02f + .28f * e * e * e) * e * e * 3.2f + TONO(62 - 14 * t) * e * e * .7f; break;
    case SO_CIENCIA: s = TONO(t < .12f ? 659 : t < .24f ? 784 : 988) * e * .2f; break; case SO_CONTRATO: s = (TONO(t < .15f ? 523 : t < .3f ? 659 : t < .45f ? 784 : 1047)) * e * .24f; break;
    case SO_INVESTIGA: s = TONO(392 * powf(2, floorf(t * 9) * .1667f)) * e * .2f; break; case SO_PIEZA: s = FILTRO(.4f) * e * e * .35f + TONO(300) * e * e * .2f; break; case SO_ALARMA: s = TONO(t < .16f ? 740 : 560) * .16f * fminf(1, e * 8); break; }
    v->t += 1 / 48000.f; return s;
}
void audio_mezcla(int16_t *out, int n)
{
    static int ini; if (!ini) { for (int i = 0; i < 1025; i++) sen[i] = sinf(i * 6.2831853f / 1024); for (int i = 0; i < 6; i++) voz[i].id = -1; ini = 1; }
    while (cl != ce) { int k = 0; for (int i = 0; i < 6; i++) { if (voz[i].id < 0) { k = i; break; } if (voz[i].t > voz[k].t) k = i; } Voz v = {(int)cola[cl & 7], 0, 0, 0}; voz[k] = v; cl++; }
    static float mot, air = 1, vie, l1, l2, l3, w1, w2, mus, fase[8], amp[4], bf, bt, ba; static int acorde, cual; static double tm; static float eco[2][24000]; static int ie;
    /* Acordes propios, lentos: base (cálida) y espacio (abierta). Notas en Hz. */
    static const float ac[2][4][4] = {{{130.8f, 196, 246.9f, 329.6f}, {110, 164.8f, 220, 277.2f}, {146.8f, 220, 277.2f, 370}, {98, 196, 246.9f, 293.7f}}, {{73.4f, 146.8f, 220, 329.6f}, {58.3f, 146.8f, 233.1f, 349.2f}, {65.4f, 130.8f, 196, 293.7f}, {87.3f, 130.8f, 220, 329.6f}}};
    for (int i = 0; i < n; i++) {
        mot += (o_mot - mot) * .0004f; air += (o_air - air) * .0002f; vie += (o_vie - vie) * .0002f; float x = ru();
        l1 += (x - l1) * (o_sol ? .10f : .045f); l2 += (l1 - l2) * .05f; l3 += (x - l3) * .3f; float m = (l1 * (.35f + .65f * air) * 1.5f + l2 * 5.5f + (o_sol && (r & 1023) < 3 ? x * .5f : 0) * air + l3 * .10f * air) * mot * (.25f + .75f * air);
        w1 += (x - w1) * .12f; w2 += (w1 - w2) * (.03f + .12f * vie); float s = m * .75f + (w1 - w2) * vie * 1.1f; for (int k = 0; k < 6; k++) if (voz[k].id >= 0) s += efecto(&voz[k]);
        int quiere = o_mus; mus += ((quiere && quiere == cual ? 1.f : 0.f) - mus) * .00004f; if (quiere != cual && mus < .02f) { cual = quiere; tm = 0; acorde = 0; }
        float L = 0, R = 0; if (cual) {
            const float *a = ac[cual - 1][acorde]; float T = cual == 1 ? 7 : 11; tm += 1 / 48000.; if (tm > T) { tm = 0; acorde = (acorde + 1) & 3; } float en_ = fminf(1, (float)tm * .7f) * fminf(1, (T - (float)tm) * .7f);
            for (int k = 0; k < 4; k++) { amp[k] += (en_ - amp[k]) * .0002f; fase[k] += a[k] / 48000; fase[k + 4] += a[k] * 1.003f / 48000; if (fase[k] > 64) fase[k] -= 64; if (fase[k + 4] > 64) fase[k + 4] -= 64; float p = (se(fase[k]) + .28f * se(fase[k] * 2) + .10f * se(fase[k] * 3)) * amp[k] * .040f, q = (se(fase[k + 4]) + .28f * se(fase[k + 4] * 2)) * amp[k] * .040f; L += p * (k & 1 ? 1.2f : .8f) + q * .5f; R += q * (k & 1 ? .8f : 1.2f) + p * .5f; }
            bt -= 1 / 48000.f; if (bt <= 0) { u32 z = azar(&r); bt = (cual == 1 ? .875f : 1.375f) * (1 + z % 3); bf = a[1 + z / 7 % 3] * (z & 64 ? 4 : 2); ba = .055f; fase[0] += 0; } static float bp; bp += bf / 48000; if (bp > 64) bp -= 64; ba *= .99993f; float c = se(bp) * ba; L += c * (.6f); R += c;
            float e0 = eco[0][ie], e1 = eco[1][ie]; eco[0][ie] = L * .55f + e1 * .46f; eco[1][ie] = R * .55f + e0 * .46f; ie = (ie + 1) % 24000; L += e0 * .6f; R += e1 * .6f; }
        float v = audio_volumen; L = (s + L * mus) * v; R = (s + R * mus) * v; L = L / (1 + fabsf(L)); R = R / (1 + fabsf(R)); out[i * 2] = (int16_t)(L * 30000); out[i * 2 + 1] = (int16_t)(R * 30000);
    }
}
