/* Escenas de la LiveArea, sin texto. Las compila y monta tools/livearea.py. */
#include "../src/juego.h"
#include "host.h"
extern void host_limpia(void);
/* rumbo: inclinación en pantalla; ox, oy: desplazamiento del centro de la nave en fracciones de la distancia */
static void nave(const Nave *v, float dist, float rumbo, float giro, float ox, float oy, float gas)
{
    Cam c = camara(v3(0, 0, 0), v3(0, 1, 0), v3(0, 0, 1), .8f, .5f, 900); Luz l; memset(&l, 0, sizeof l);
    l.sol = norm(v3(-.75, -.5, .45)); l.luz = .92f; l.amb = .17f;
    Q q = qmul(qaxis(v3(0, 1, 0), rumbo), qmul(qaxis(v3(1, 0, 0), .32), qaxis(v3(0, 0, 1), giro)));
    plat_estado(1, 1, 0); nave_dib(v, v3(ox * dist, dist, oy * dist), q, &c, l, gas, 0, 1, 0, .55f, -1); plat_estado(0, 0, 0);
}
int main(int n, char **a)
{
    if (n < 2) return 1;
    char s[200]; juego_iniciar(); planos_base(); static Barco b; barco_en_rampa(&b, &pa.planos[1], 0); b.v.h[b.v.n - 1].est |= E_ENC;
    host_limpia(); escena_planeta(BRISA, 0, 1.15f, 2.05f, .46f); nave(&b.v, 31, .62f, .5f, -.21f, -.13f, 1); snprintf(s, sizeof s, "%s/portada.png", a[1]); host_captura(s);
    host_limpia(); escena_planeta(BRISA, 0, 1.15f, 2.05f, .50f); nave(&b.v, 36, .40f, .5f, -.47f, -.07f, 1); snprintf(s, sizeof s, "%s/fondo.png", a[1]); host_captura(s);
    host_limpia(); escena_planeta(BRISA, 0, .3f, 1.75f, .30f); snprintf(s, sizeof s, "%s/planeta.png", a[1]); host_captura(s);
    host_limpia(); escena_planeta(BRISA, 0, 1.15f, 2.6f, .22f); barco_en_rampa(&b, &pa.planos[0], 0); b.v.h[b.v.n - 1].est |= E_ENC; nave(&b.v, 8.2f, .62f, .5f, .05f, .05f, 1); snprintf(s, sizeof s, "%s/icono.png", a[1]); host_captura(s);
    return 0;
}
