/* Capturas del mundo 3D sin interfaz. */
#include "../src/juego.h"
#include "host.h"
#include <time.h>
extern void host_limpia(void);
static double ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static void foto(const char *n) { char s[80]; d2_fin(); snprintf(s, sizeof s, "build/shots/%s.png", n); host_captura(s); printf("%-12s %6ld tri %4d dibujos\n", n, host_tris, host_dib); }
#include <sys/stat.h>
int main(void)
{
    mkdir("build", 0777); mkdir("build/shots", 0777); double a = ms(); juego_iniciar(); printf("arranque %.0f ms\n", ms() - a); planos_base();
    host_limpia(); escena_base(0, 1, -1); foto("base");
    static Barco b; barco_en_rampa(&b, &pa.planos[1], 0); Vista v = {-2.2f, .12f, 30}; host_limpia(); escena_vuelo(&b, 0, &v, 1); foto("rampa");
    b.estado = S_VUELO; b.empuje = 200; b.gas = 1; b.v.h[b.v.n - 1].est |= E_ENC; V3 up = norm(b.r); b.r = mad(b.r, up, 3000); escena_reiniciar(); for (int i = 0; i < 120; i++) { b.r = mad(b.r, b.vel, 1 / 60.); b.r = mad(b.r, up, 3); escena_simular(&b, 0, 1 / 60.f); } v.dist = 45; v.alza = .3f; host_limpia(); escena_vuelo(&b, 0, &v, 1); foto("ascenso");
    b.r = mul(norm(b.r), 4.8e5); b.empuje = 0; escena_reiniciar(); v.dist = 25; v.alza = .35f; host_limpia(); escena_vuelo(&b, 0, &v, 1); foto("orbita");
    b.cuerpo = GUIJA; V3 n = norm(v3(-.3, -.8, .1)); b.r = mul(n, 1.4e5 + suelo(GUIJA, a_fijo(GUIJA, n, 0)) + 60); v.dist = 40; v.alza = .1f; host_limpia(); escena_vuelo(&b, 0, &v, 1); foto("guija");
    host_limpia(); escena_hangar(&b.v, .6f, .15f, 24, 7, 4); foto("hangar");
    host_limpia(); escena_planeta(BRISA, 0, .3f, 3.2f, .3f); foto("planeta"); host_limpia(); escena_planeta(VENDAVAL, 0, .3f, 5.0f, 0); foto("vendaval");
    b.cuerpo = BRISA; double r = 4.7e5, vv = sqrt(2 * cuerpos[BRISA].mu * (1 / r - 1 / (r + cuerpos[GUIJA].a))); static Tramo tr[4]; int nt = 0; for (int i = 0; i < 360; i++) { double f = i * M_PI / 180; b.r = v3(r * cos(f), r * sin(f), 0); b.vel = v3(-vv * sin(f), vv * cos(f), 0); nt = trayectoria(BRISA, b.r, b.vel, 0, tr, 4); if (tr[0].fin == FIN_ENCUENTRO) break; } VistaMapa m = {BRISA, 1, .7f, 3e7}; b.usada = 1; host_limpia(); escena_mapa(&b, 0, &m, tr, nt, NULL, 0); esfera_actitud(&b, 0, 480, 450, 70); for (int i = 0; i < 10; i++) pieza_dib(i, 10 + i * 94, 10, 88, .7f); foto("mapa"); return 0;
}
