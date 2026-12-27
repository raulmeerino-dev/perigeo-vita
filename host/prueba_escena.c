/* Capturas y comprobaciones del mundo 3D sin interfaz.
   Uso: prueba_escena [grupo...]   base vuelo cuerpos sol transicion mapa mini piezas movimiento actitud */
#include "../src/juego.h"
#include "../src/terreno.h"
#include "host.h"
#include <sys/stat.h>
#include <time.h>
#include "pila.h"
extern void host_limpia(void); extern const u32 *host_pixeles(void);
static double ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static int fallos; static long max_tri; static int max_dib;
static void cifras(void) { if (host_tris > max_tri) max_tri = host_tris; if (host_dib > max_dib) max_dib = host_dib; }
static void foto(const char *n) { char s[96]; d2_fin(); snprintf(s, sizeof s, "build/shots/%s.png", n); host_captura(s); cifras(); printf("%-14s %6ld tri %4d dibujos %2d trozos\n", n, host_tris, host_dib, terreno_dibujados); }
#define PRUEBA(x, ...) do { if (!(x)) { fallos++; printf("FALLO: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static Barco b; static Vista v;
static void vuelo(double t, int pre) { host_limpia(); escena_vuelo(&b, t, &v, pre); }
static void asienta(double t) { host_sin_dibujo = 1; for (int i = 0; i < 6; i++) vuelo(t, i == 0); host_sin_dibujo = 0; }
static void quieto(double t, const char *n) { asienta(t); vuelo(t, 0); foto(n); }
/* Coloca la nave en el cuerpo c con el sol a la altura el (seno), a h metros del suelo y con el morro arriba. */
static V3 sitio(int c, float el, double t, int k)
{
    V3 s = norm(mul(cuerpo_abs(c, t), -1)), u = norm(cross(s, v3(.1 + .3 * k, .2, 1))), w = cross(s, u); double a = .9 + 1.7 * k; return norm(add(mul(s, el), mul(add(mul(u, cos(a)), mul(w, sin(a))), sqrt(1 - el * el))));
}
static void coloca(int c, V3 n, double h, double t)
{
    b.cuerpo = c; b.r = mul(n, cuerpos[c].radio + suelo(c, a_fijo(c, n, t)) + h); V3 x = norm(cross(v3(0, 0, 1), n)); b.q = qbase(x, cross(n, x), n); b.vel = v3(-cuerpos[c].giro * b.r.y, cuerpos[c].giro * b.r.x, 0); b.estado = S_VUELO; b.empuje = 0; b.gas = 0; escena_reiniciar();
}
/* Suelo ausente: el fondo del cuadro se borra a magenta y bajo el horizonte no puede verse. */
static int magenta(u32 q) { return (q & 255) > 200 && (q >> 8 & 255) < 40 && (q >> 16 & 255) > 200; }
static int agujeros(int bajo) /* bajo: el suelo llena la parte inferior; si no, todo rayo que choque con el cuerpo (4 km por debajo de su nivel 0) debe dar en suelo */
{
    const u32 *p = host_pixeles(); int n = 0;
    if (bajo) { for (int y = ALTO * 6 / 10; y < ALTO; y++) for (int x = 0; x < ANCHO; x++) n += magenta(p[y * ANCHO + x]); return n; }
    V3 up = norm(b.r), es = norm(cross(v3(0, 0, 1), up)), no = cross(up, es), h = add(mul(es, cos(v.giro)), mul(no, sin(v.giro))), mira = norm(add(mul(h, cos(v.alza)), mul(up, -sin(v.alza)))), pos = mad(b.r, mira, -v.dist);
    Cam c = camara(pos, mira, up, .95f, 1, 1000); double R = cuerpos[b.cuerpo].radio - 4000, D2 = dot(pos, pos);
    for (int y = 0; y < ALTO; y++) for (int x = 0; x < ANCHO; x++) { if (!magenta(p[y * ANCHO + x])) continue; V3 d = norm(add(mul(mira, c.f), add(mul(c.d, x + .5 - ANCHO / 2), mul(c.ar, ALTO / 2 - y - .5)))); double k = -dot(pos, d); n += k > 0 && D2 - k * k < R * R; }
    return n;
}
extern u32 host_fondo;

static void g_base(void)
{
    host_limpia(); escena_base(0, 1, -1); foto("base_1er"); host_sin_dibujo = 1; for (int i = 0; i < 90; i++) { host_limpia(); escena_base(0, 1, -1); } host_sin_dibujo = 0; host_limpia(); escena_base(0, 1, -1); foto("base");
    static const double hs[4] = {6700, 7700, 8250, 13400}; static const char *nn[4] = {"base_tarde", "base_ocaso", "base_crepusc", "base_noche"};
    for (int k = 0; k < 4; k++) { host_sin_dibujo = 1; for (int i = 0; i < 12; i++) { host_limpia(); escena_base(hs[k], 1, -1); } host_sin_dibujo = 0; host_limpia(); escena_base(hs[k], 1, -1); foto(nn[k]); }
    for (int f = 0; f < 5; f++) { host_sin_dibujo = 1; for (int i = 0; i < 90; i++) { host_limpia(); escena_base(0, 1, f); } host_sin_dibujo = 0; char s[24]; snprintf(s, sizeof s, "base_f%d", f); host_limpia(); escena_base(0, 1, f); foto(s); }
}
static void g_vuelo(void)
{
    barco_en_rampa(&b, &pa.planos[1], 0); Vista r = {-2.2f, .12f, 30}; v = r; quieto(0, "rampa"); v.dist = 9; v.alza = .3f; quieto(0, "rampa_cerca"); v.dist = 140; v.alza = .25f; v.giro = 1; quieto(0, "rampa_lejos");
    v.giro = -2.2f; b.estado = S_VUELO; b.empuje = 200; b.gas = 1; b.v.h[de_abajo(&b.v)].est |= E_ENC; V3 up = norm(b.r); b.r = mad(b.r, up, 12); escena_reiniciar(); for (int i = 0; i < 90; i++) escena_simular(&b, 0, 1 / 60.f); v.dist = 34; v.alza = .12f; quieto(0, "despegue");
    static const double al[6] = {400, 3000, 9000, 20000, 30000, 34000}; for (int k = 0; k < 6; k++) { b.r = mul(up, 4e5 + al[k]); V3 q = b.r; escena_reiniciar(); b.vel = mul(up, 200 + al[k] / 50); for (int i = 0; i < 150; i++) { b.r = mad(b.r, b.vel, 1 / 60.); escena_simular(&b, 0, 1 / 60.f); } (void)q; v.dist = 45; v.alza = .3f; char s[24]; snprintf(s, sizeof s, "sube_%05.0f", al[k]); quieto(0, s); }
    b.empuje = 0; b.r = mul(up, 4.8e5); escena_reiniciar(); v.dist = 25; v.alza = .35f; quieto(0, "orbita"); v.alza = 1.2f; quieto(0, "orbita_abajo");
}
static void g_cuerpos(void)
{
    static const int cs[5] = {GUIJA, NACAR, CENIZA, COBALTO, BRISA}; static const double hs[5] = {4, 60, 1000, 10000, 40000}; nave_de_plano(&b.v, &pa.planos[1]);
    for (int k = 0; k < 5; k++) for (int n = 0; n < 2; n++) for (int h = 0; h < 5; h++) { coloca(cs[k], sitio(cs[k], n ? -.35f : .55f, 0, k), hs[h], 0); v.dist = 38; v.alza = h == 0 ? .10f : .22f; v.giro = .8f; char s[32]; snprintf(s, sizeof s, "c%d_%s_%05.0f", cs[k], n ? "noche" : "dia", hs[h]); quieto(0, s); }
}
static void g_sol(void) { static const float el[6] = {.35f, .15f, .05f, -.02f, -.1f, -.18f}; for (int k = 0; k < 6; k++) { coloca(BRISA, sitio(BRISA, el[k], 0, 1), k & 1 ? 2500 : 60, 0); V3 up = norm(b.r), s = norm(mul(cuerpo_abs(BRISA, 0), -1)), es = norm(cross(v3(0, 0, 1), up)), no = cross(up, es); v.giro = atan2(dot(s, no), dot(s, es)) + .35f; v.alza = .02f; v.dist = 40; char q[24]; snprintf(q, sizeof q, "sol_%d", k); quieto(0, q); } }
static void g_transicion(void)
{
    static const int cs[3] = {BRISA, GUIJA, COBALTO}; static const double hs[6] = {30000, 38000, 43000, 47000, 51500, 53000}; for (int k = 0; k < 3; k++) for (int h = 0; h < 6; h++) { coloca(cs[k], sitio(cs[k], .5f, 0, 2 + k), hs[h], 0); v.dist = 40; v.alza = .55f; v.giro = .8f; char s[32]; snprintf(s, sizeof s, "tr%d_%05.0f", cs[k], hs[h]); quieto(0, s); }
}
static void g_planetas(void) { static const int cs[6] = {CENIZA, BRISA, GUIJA, NACAR, COBALTO, VENDAVAL}; for (int k = 0; k < 6; k++) { char s[24]; host_limpia(); escena_planeta(cs[k], 0, .3f, cs[k] == VENDAVAL ? 5 : 3.2f, k == 1 ? .3f : 0); snprintf(s, sizeof s, "planeta_%d", cs[k]); foto(s); }
    b.cuerpo = VENDAVAL; b.r = add(mul(sitio(VENDAVAL, .5f, 0, 0), 1.1e7), v3(0, 0, 2e6)); b.vel = v3(0, 0, 0); b.empuje = 0; v.dist = 30; v.alza = .15f; v.giro = .5f; v.alza = .5f; quieto(0, "vendaval_orb"); b.r = mul(sitio(VENDAVAL, .6f, 0, 0), 4.3e6); v.alza = .4f; quieto(0, "vendaval_bajo"); }
static void g_mapa(void)
{
    memset(&b, 0, sizeof b); nave_de_plano(&b.v, &pa.planos[1]); b.usada = 1; b.estado = S_VUELO; b.cuerpo = BRISA; b.q = qaxis(v3(0, 0, 1), 0); double r = 4.7e5, vv = sqrt(2 * cuerpos[BRISA].mu * (1 / r - 1 / (r + cuerpos[GUIJA].a))); static Tramo tr[4], tn[4]; int nt = 0;
    for (int i = 0; i < 360; i++) { double f = i * M_PI / 180; b.r = v3(r * cos(f), r * sin(f), 0); b.vel = v3(-vv * sin(f), vv * cos(f), 0); nt = trayectoria(BRISA, b.r, b.vel, 0, tr, 4); if (tr[0].fin == FIN_ENCUENTRO) break; }
    b.nodo = 1; b.nodo_t = 1500; b.nodo_dv = v3(60, 0, 0); int c; V3 nr, nv; V3 dv = nodo_dv_mundo(&b, 0, &c, &nr, &nv); int nn = trayectoria(c, nr, add(nv, dv), 1500, tn, 4);
    static const struct { const char *n; int f; double d; } ms_[6] = {{"mapa_nave", -1, 4e6}, {"mapa_natal", BRISA, 3e7}, {"mapa_natal2", BRISA, 2.2e6}, {"mapa_luna", GUIJA, 3e6}, {"mapa_estrella", LUMBRE, 9e10}, {"mapa_nave2", -1, 3e5}};
    for (int k = 0; k < 6; k++) { VistaMapa m = {ms_[k].f, 1, .7f, ms_[k].d}; host_limpia(); double a = ms(); host_sin_dibujo = 1; for (int i = 0; i < 20; i++) { host_limpia(); escena_mapa(&b, 0, &m, tr, nt, tn, nn); } printf("  mapa: %.2f ms de CPU en el PC\n", (ms() - a) / 20); host_sin_dibujo = 0; host_limpia(); escena_mapa(&b, 0, &m, tr, nt, tn, nn); foto(ms_[k].n); }
    double o = 6e5, w = sqrt(cuerpos[BRISA].mu / o); b.r = v3(o, 0, 0); b.vel = v3(0, w * .98, w * .17); b.nodo = 0; nt = trayectoria(BRISA, b.r, b.vel, 0, tr, 4); VistaMapa m = {-1, 1, .7f, 2.2e6}; host_limpia(); escena_mapa(&b, 0, &m, tr, nt, NULL, 0); foto("mapa_circular");
}
static void g_mini(void)
{
    host_limpia(); for (int i = 0; i < NPIEZAS; i++) { float x = 8 + i % 10 * 95, y = 8 + i / 10 * 95; rect(x, y, 90, 90, PANEL2); pieza_dib(i, x + 4, y + 4, 82, .7f); d2_fin(); marco(x, y, 90, 90, 1, GRIS_); }
    for (int i = 0; i < pa.nplanos && i < 4; i++) { Nave n; nave_de_plano(&n, &pa.planos[i]); rect(8 + i * 150, 395, 140, 140, PANEL2); nave_mini(&n, 12 + i * 150, 399, 132, 132, .6f); }
    Pila p; memset(&p, 0, sizeof p); static const u8 q[9] = {P_PARA, P_ALBATROS, P_M3, P_COMETA, P_SEPM, P_M3, P_M3, P_M3, P_TITAN}; p.n = 9; for (int i = 0; i < 9; i++) p.h[i].p = q[i]; p.h[6].lat[0] = P_LGEM + 1; p.h[6].nlat[0] = 6; Nave n; nave_de_plano(&n, &p); rect(620, 395, 60, 140, PANEL2); nave_mini(&n, 620, 395, 60, 140, .6f);
    texto(T_NOR, 700, 395, CREMA_, IZQ, "{X} {O} {C} {T} {L} {R} {+}"); texto(T_NOR, 700, 425, CREMA_, IZQ, "{S} {E} {A} {B} {^}{v}{<}{>}"); texto(T_PEQ, 700, 458, CREMA_, IZQ, "{X} Aceptar  {O} Volver  {S} Menú"); texto(T_TIT, 700, 482, ORO_, IZQ, "Título {X} … → ñ"); foto("mini");
}
static void g_piezas(void)
{
    static const u8 mo[8] = {P_YUNQUE, P_CHISPA, P_COLIBRI, P_ATOMO, P_TITAN, P_COMETA, P_PETARDO, P_TRUENO}; char s[32];
    for (int k = 0; k < 8; k++) for (int e = 0; e < 2; e++) { Pila p; memset(&p, 0, sizeof p); int g = piezas[mo[k]].db > 2; p.n = 3; p.h[0].p = g ? P_ALBATROS : P_GORRION; p.h[1].p = g ? P_M1 : P_S1; p.h[2].p = mo[k]; nave_de_plano(&b.v, &p); coloca(BRISA, sitio(BRISA, .6f, 0, 1), e ? 1e5 : 700, 0); b.v.h[2].est |= E_ENC; b.gas = 1; b.empuje = 200; v.dist = g ? 17 : 11; v.alza = .1f; v.giro = 1; if (e == 0 && k != 0 && k != 4 && k < 6) continue; snprintf(s, sizeof s, "motor_%d_%s", k, e ? "vacio" : "aire"); quieto(0, s); }
    static const u8 la[3] = {P_LPET, P_LTRU, P_LGEM}; for (int k = 0; k < 3; k++) { Pila p; memset(&p, 0, sizeof p); p.n = 4; p.h[0].p = P_GORRION; p.h[1].p = P_S3; p.h[2].p = P_S3; p.h[3].p = P_YUNQUE; p.h[2].lat[0] = la[k] + 1; p.h[2].nlat[0] = k == 1 ? 3 : 4; nave_de_plano(&b.v, &p); coloca(BRISA, sitio(BRISA, .6f, 0, 1), 900, 0); for (int i = 0; i < b.v.n; i++) if (piezas[b.v.h[i].p].empuje > 0) b.v.h[i].est |= E_ENC; b.gas = 1; b.empuje = 600; v.dist = 24; v.alza = .05f; snprintf(s, sizeof s, "lateral_%d", k); quieto(0, s); }
    for (int k = 0; k < 4; k++) { Pila p; memset(&p, 0, sizeof p); p.n = 5; p.h[0].p = P_PARA; p.h[1].p = P_GORRION; p.h[2].p = P_BAT < NPIEZAS ? P_ESCS : 0; p.h[3].p = P_S1; p.h[4].p = P_COLIBRI; p.h[3].lat[0] = P_PATA + 1; p.h[3].nlat[0] = 4; p.h[1].lat[1] = P_SOLAR + 1; p.h[1].nlat[1] = 2; nave_de_plano(&b.v, &p); coloca(BRISA, sitio(BRISA, .5f, 0, 1), k == 3 ? 2.2 : 300, 0); b.v.h[0].est |= E_ABIERTO; b.semi = k == 3 ? 0 : (float[]){.05f, .4f, 1}[k]; b.patas = k > 1; b.solares = k > 1; v.dist = k == 3 ? 12 : 26; v.alza = .12f; snprintf(s, sizeof s, "para_%d", k); quieto(0, s); }
    b.semi = 0; b.patas = b.solares = 0; for (int k = 0; k < 2; k++) { coloca(BRISA, sitio(BRISA, k ? -.5f : .5f, 0, 1), 27000, 0); V3 up = norm(b.r), es = norm(cross(v3(0, 0, 1), up)); b.vel = add(mul(es, 2600), mul(up, -300)); V3 z = norm(mul(b.vel, -1)), x = norm(cross(up, z)); b.q = qbase(x, cross(z, x), z); for (int i = 0; i < b.v.n; i++) b.v.h[i].temp = 300 + 200 * i; for (int i = 0; i < 90; i++) { b.r = mad(b.r, b.vel, 1 / 60.); escena_simular(&b, 0, 1 / 60.f); } v.dist = 14; v.alza = .15f; v.giro = 1.2f; quieto(0, k ? "reentrada_n" : "reentrada"); }
}
/* Recorridos con el cupo normal de creación: cuenta agujeros, trabajo y saltos entre cuadros. */
static void recorrido(const char *n, int c, V3 d0, V3 dir, double h0, double h1, double vel, float seg)
{
    nave_de_plano(&b.v, &pa.planos[1]); coloca(c, d0, h0, 0); v.dist = 40; v.alza = .3f; v.giro = .5f; host_fondo = 0xffff00ffu; long peor = 0, tri = 0; int dib = 0, urg = 0, ntr = 0, N = (int)(seg * 60); double cpu = 0, cmax = 0; unsigned long mem = host_cua_max; V3 p = b.r; double ang = 0; host_cua_max = 0;
    for (int i = 0; i < N; i++) {
        double f = (double)i / N; ang += vel / cuerpos[c].radio / 60; V3 u = add(mul(norm(p), cos(ang)), mul(dir, sin(ang))); double R = cuerpos[c].radio; b.r = mul(u, R); b.r = mul(u, R + fmax(suelo(c, a_fijo(c, u, 0)), 0) + h0 + (h1 - h0) * f); v.giro += .004f;
        host_sin_dibujo = i % 12 != 0 && i > 3; double a = ms(); vuelo(0, 0); a = ms() - a; if (host_sin_dibujo) { cpu += a; cmax = fmax(cmax, a); }
        if (host_tris > tri) tri = host_tris; 
        if (host_dib > dib) dib = host_dib; 
        urg += terreno_urgente; ntr += terreno_creados;
        if (!host_sin_dibujo) { int k = agujeros(h0 + (h1 - h0) * f < 2500); if (k > peor) { peor = k; char s[64]; snprintf(s, sizeof s, "build/shots/agujero_%s.png", n); host_captura(s); } }
        cifras();
    }
    host_sin_dibujo = 0; host_fondo = 0xff000000u; vuelo(0, 0); char s[40]; snprintf(s, sizeof s, "mov_%s", n); foto(s);
    printf("  %-16s agujeros %ld px; tri %ld; dibujos %d; trozos creados %d; cargas de golpe %d; CPU %.2f ms (max %.2f); memoria %lu KB\n", n, peor, tri, dib, ntr, urg, cpu / N, cmax, host_cua_max / 1024); PRUEBA(peor <= 2, "%s: %ld px sin suelo", n, peor); if (mem > host_cua_max) host_cua_max = mem;
}
static void g_movimiento(void)
{
    V3 z = a_inercial(BRISA, base_dir, 0), e = v3(-z.y, z.x, 0), o = mul(e, -1);
    recorrido("bajo_2000", BRISA, z, o, 300, 300, 2000, 12); recorrido("alto_2000", BRISA, z, o, 12000, 12000, 2000, 10); recorrido("subida", BRISA, z, e, 30, 49000, 900, 25); recorrido("bajada", BRISA, z, o, 70000, 200, 1500, 25);
    V3 g = sitio(GUIJA, .5f, 0, 0), gd = norm(cross(g, v3(.2, .1, 1))); recorrido("luna_2000", GUIJA, g, gd, 400, 400, 2000, 10); /* en la cara oculta: visto en el cielo, el planeta natal pasaría por suelo */ V3 gr; cuerpo_estado(GUIJA, 0, &gr, NULL); g = norm(gr); gd = norm(cross(g, v3(.2, .1, 1))); recorrido("luna_baja", GUIJA, g, gd, 60000, 10, 400, 25);
    static const int cs[5] = {BRISA, GUIJA, NACAR, CENIZA, COBALTO}; long peor = 0; host_fondo = 0xffff00ffu; for (int i = 0; i < 25; i++) { int c = cs[(i * 3) % 5]; coloca(c, sitio(c, .5f, 0, i), 50 + 700 * (i % 4), 0); vuelo(0, 0); int k0 = agujeros(1); vuelo(0, 0); vuelo(0, 0); int k = agujeros(1) + k0; if (k > peor) { peor = k; host_captura("build/shots/agujero_cambio.png"); printf("  %d: cuerpo %d, %d px, %d trozos\n", i, c, k, terreno_dibujados); } if (i == 6) { host_captura("build/shots/cambio.png"); } } host_fondo = 0xff000000u; printf("  cambio de cuerpo sin aviso: %ld px sin suelo\n", peor); PRUEBA(peor == 0, "cambio de cuerpo: %ld px", peor);
}
/* Centro de los píxeles del color k (con holgura) dentro de la esfera de actitud. */
static int busca(u32 k, float x, float y, float r, float *cx, float *cy)
{
    const u32 *p = host_pixeles(); double sx = 0, sy = 0; int n = 0; for (int j = (int)(y - r); j <= y + r; j++) for (int i = (int)(x - r); i <= x + r; i++) { u32 q = p[j * ANCHO + i]; int d = 0; for (int s = 0; s < 24; s += 8) d += abs((int)(q >> s & 255) - (int)(k >> s & 255)); if (d < 24) { sx += i + .5; sy += j + .5; n++; } }
    if (n) { *cx = sx / n; *cy = sy / n; } return n;
}
static void g_actitud(void)
{
    static const char *no[8] = {"vertical", "norte", "este", "sur", "oeste", "noreste", "noroeste", "abajo"}; const float R = 100; host_limpia(); nave_de_plano(&b.v, &pa.planos[1]); float px[8], py[8], rx[8], ry[8], rz[8]; V3 pr[8]; b.nodo = 0;
    for (int k = 0; k < 8; k++) { /* cada vista, con su prógrado a un lado conocido */
        coloca(BRISA, norm(v3(.6, .5, .4)), 2e5, 0); V3 up = norm(b.r), nr = norm(sub(v3(0, 0, 1), mul(up, up.z))), es = norm(cross(v3(0, 0, 1), b.r)); V3 z = k == 0 ? up : k == 7 ? mul(up, -1) : k == 1 ? nr : k == 2 ? es : k == 3 ? mul(nr, -1) : k == 4 ? mul(es, -1) : norm(add(mul(up, .25), add(nr, mul(es, k == 5 ? 1 : -1))));
        V3 y = k == 0 || k == 7 ? nr : norm(sub(up, mul(z, dot(up, z)))), x = cross(y, z), dr = cross(z, y); b.q = qbase(x, y, z); rx[k] = dot(nr, dr); ry[k] = dot(nr, y); rz[k] = dot(nr, z); float a = k & 1 ? .5f : -.4f, c = k & 2 ? .3f : -.45f; pr[k] = v3(a, c, 0); b.vel = mul(norm(add(add(mul(dr, a), mul(y, c)), mul(z, sqrt(1 - a * a - c * c)))), 2200);
        px[k] = 130 + k % 4 * 233; py[k] = 130 + k / 4 * 260; esfera_actitud(&b, 0, px[k], py[k], R); texto(T_PEQ, px[k], py[k] + 110, CREMA_, CEN, "%s", no[k]); }
    foto("actitud");
    for (int k = 0; k < 8; k++) { float x, y; int n = busca(0xff50e0d8u, px[k], py[k], R, &x, &y); float ex = px[k] + (float)pr[k].x * R, ey = py[k] - (float)pr[k].y * R; printf("  %-10s prógrado en (%+.1f, %+.1f), esperado (%+.1f, %+.1f)\n", no[k], x - px[k], py[k] - y, ex - px[k], py[k] - ey); PRUEBA(n > 20 && hypotf(x - ex, y - ey) < 4, "actitud %s", no[k]);
        /* el meridiano rojo tiene que quedar hacia el norte */
        n = busca(0xff4f6bf2u, px[k], py[k], R - 2, &x, &y); x -= px[k]; y = py[k] - y; printf("  %-10s norte: %d px en (%+.1f, %+.1f), rumbo (%+.2f, %+.2f, %+.2f)\n", no[k], n, n ? x : 0, n ? y : 0, rx[k], ry[k], rz[k]);
        PRUEBA(rz[k] < -.5 ? n < 40 : fabsf(rz[k]) > .1f || k % 7 == 0 ? n > 40 && (fabsf(rx[k]) < .3f ? fabsf(x) < 6 : x * rx[k] > 15) && (k % 7 || y > 15) : 1, "norte en %s", no[k]); }
}
/* Centenares de laterales y todos los motores encendidos: la nave se aligera, pero ni suelo ni interfaz se quedan sin memoria. */
static void g_carga(void)
{
    Pila p; memset(&p, 0, sizeof p); p.n = MAXF; for (int i = 0; i < p.n; i++) { p.h[i].p = i == 0 ? P_ALBATROS : i % 6 == 5 ? P_TITAN : P_M2; if (i) { p.h[i].lat[0] = P_LGEM + 1; p.h[i].nlat[0] = 8; p.h[i].lat[1] = P_LPET + 1; p.h[i].nlat[1] = 8; } } nave_de_plano(&b.v, &p); int nl = 0; for (int i = 0; i < b.v.n; i++) nl += b.v.h[i].como == J_LADO ? nave_geo(&b.v)->cop[i] : 0;
    static const float di[3] = {40, 110, 400}; unsigned long mem = host_cua_max; for (int k = 0; k < 3; k++) { coloca(BRISA, sitio(BRISA, .6f, 0, 1), 400, 0); for (int i = 0; i < b.v.n; i++) b.v.h[i].est |= E_ENC; b.gas = 1; b.empuje = 9000; v.dist = di[k]; v.alza = .2f; v.giro = 1; host_cua_max = 0; host_fondo = 0xffff00ffu; asienta(0); vuelo(0, 0); int ag = agujeros(1); host_fondo = 0xff000000u; void *q = plat_cuadro(600 * 1024); esfera_actitud(&b, 0, 480, 440, 70); texto(T_NOR, 20, 20, CREMA_, IZQ, "Interfaz"); char s[24]; snprintf(s, sizeof s, "carga_%d", k); foto(s); printf("  %d laterales; %lu KB; quedan 600 KB: %s\n", nl, host_cua_max / 1024, q ? "sí" : "no"); PRUEBA(q && !ag, "carga %d", k); if (mem > host_cua_max) host_cua_max = mem; }
}
int main(int argc, char **argv)
{
    static const struct { const char *n; void (*f)(void); } gr[] = {{"base", g_base}, {"vuelo", g_vuelo}, {"cuerpos", g_cuerpos}, {"sol", g_sol}, {"transicion", g_transicion}, {"planetas", g_planetas}, {"mapa", g_mapa}, {"actitud", g_actitud}, {"carga", g_carga}, {"mini", g_mini}, {"piezas", g_piezas}, {"movimiento", g_movimiento}};
    mkdir("build", 0777); mkdir("build/shots", 0777); double a = ms(); juego_iniciar(); printf("arranque %.0f ms\n", ms() - a); planos_base();
    if (argc>2 && !strcmp(argv[2],"fluido")) pref.grafica=1;
    if (argc>2 && !strcmp(argv[2],"detalle")) pref.grafica=2;
    for (int i = 0; i < LEN(gr); i++) { int si = argc < 2; for (int k = 1; k < argc; k++) si |= !strcmp(argv[k], gr[i].n); if (si) { printf("[%s]\n", gr[i].n); gr[i].f(); } }
    printf("máximo: %ld triángulos, %d dibujos, %lu KB por cuadro; fallos: %d\n", max_tri, max_dib, host_cua_max / 1024, fallos); return fallos > 0;
}
