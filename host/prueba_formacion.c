#include "../src/nexo.h"
/* Gestos de la pantalla frontal en una partida desechable. */
#include "../src/juego.h"
#include "host.h"
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>

static void cuadros(int n) { while (n--) host_cuadro(.05f); }
static void pulsa(u32 b)
{
    en.nue = en.rep = en.pul = b;
    cuadros(1);
    en.pul = 0;
    cuadros(1);
}
static void foto(const char *nombre)
{
    char ruta[128];
    snprintf(ruta, sizeof ruta, "build/shots/%s.png", nombre);
    host_sin_dibujo = 0; cuadros(1); host_captura(ruta); host_sin_dibujo = 1;
    printf("%s  %.1f s   %ld triángulos\n", nombre, pa.t, host_tris);
}

#include "../src/escolta.h"
#include "../src/avion.h"
int main(void)
{
    if (!access("build/libre.sav",F_OK)) return 2;
    setbuf(stdout,NULL);
    mkdir("build",0777); mkdir("build/shots",0777);
    juego_iniciar(); host_sin_dibujo=1; cuadros(16); partida_nueva(1); pa.hangar=1;
    Pila p={.nombre="Garra",.n=4};
    p.h[0].p=P_NARIZ; p.h[1].p=P_GORRION; p.h[2].p=P_DELTA; p.h[3].p=P_YUNQUE;
    plano_de_pila(&pa.actual,&p);
    ir_a(PT_HANGAR); cuadros(18); pulsa(B_START); cuadros(18);
    assert(en_vuelo && avion_es(&act.v) && !escolta_ver(0));
    foto("pista"); pulsa(B_CIRC); foto("patrulla"); pulsa(B_CRUZ); cuadros(35);
    for (int i=0;i<2;i++) {
        const Barco *b=escolta_ver(i);
        assert(b && b->v.n==4 && b->v.h[1].p==P_GORRION);
    }
    foto("trio"); pulsa(B_CRUZ);
    for (int i=0;i<170 && len(barco_vsup(&act))<155;i++) cuadros(1);
    assert(len(barco_vsup(&act))>=155);
    en.ly=.65f; cuadros(13); en.ly=0; cuadros(90);
    foto("escuadrilla");
    printf("h=%.1f m, v=%.1f m/s\n",barco_altura(&act,pa.t),len(barco_vsup(&act)));
    assert(act.estado==S_VUELO && barco_altura(&act,pa.t)>20);
    for (int i=0;i<2;i++) {
        const Barco *b=escolta_ver(i);
        assert(b && barco_altura(b,pa.t)>10 && b->v.h[2].comb<3.8);
    }
    pulsa(B_CIRC); pulsa(B_CRUZ);
    assert(!escolta_ver(0) && !escolta_ver(1));
    puts("OK formación con diseño propio desde el hangar");
    return 0;
}
