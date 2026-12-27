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
static void dedo(float x,float y)
{
    en.toque_nuevo = !en.toque; en.toque = 1;
    en.tx = x; en.ty = y; cuadros(1);
}
static void suelta(void) { en.toque = 0; en.pellizco = 0; cuadros(1); }
static void toca(float x,float y) { dedo(x,y); suelta(); }

int main(void)
{
    if (!access("build/campana.sav", F_OK) || !access("build/libre.sav", F_OK) ||
        !access("build/mandos.sav", F_OK)) return 2;
    setbuf(stdout, NULL);
    mkdir("build",0777); mkdir("build/shots",0777);
    juego_iniciar(); host_sin_dibujo = 1; cuadros(16);
    ir_a(PT_CONTROLES); cuadros(18); pulsa(B_L);
    toca(904,135); foto("ajustes"); assert(pref.camara == 110);
    pref.camara = 30; ajustes_leer(); assert(pref.camara == 110);
    pulsa(B_TRI); assert(pref.camara == 100);
    toca(902,433); assert(pref.grafica==1); foto("graficos");
    pref.grafica=0; ajustes_leer(); assert(pref.grafica==1);
    toca(902,433); assert(pref.grafica==2); pulsa(B_TRI); assert(!pref.grafica);
    pa.hangar = 1; pa.actual = pa.planos[0]; int piezas0 = pa.actual.n; ir_a(PT_HANGAR); cuadros(18);
    dedo(450,240); dedo(535,310); suelta(); assert(pa.actual.n == piezas0);
    toca(820,485); cuadros(18); assert(en_vuelo);
    foto("antes"); dedo(480,250); dedo(550,268); suelta(); foto("giro");
    toca(480,35); foto("telemetria"); toca(480,35);
    toca(480,464); foto("sas_tactil"); toca(245,282); assert(act.sas == SAS_PRO);
    toca(480,464); toca(480,110); assert(act.sas == SAS_FIJO);
    toca(392,464); assert(act.gas > .4 && act.gas < .6);
    toca(788,520); foto("mapaT"); pulsa(B_TRI);
    toca(899,520); toca(670,236); assert(act.nexp == 1); toca(899,520);
    toca(262,22); double t = pa.t; cuadros(8); assert(pa.t == t);
    toca(410,245);
    dedo(100,520); dedo(700,300); suelta(); assert(act.estado == S_POSADA);
    dedo(100,520); en.toque = 2; en.pellizco = 20; cuadros(1); suelta();
    assert(act.estado == S_POSADA);
    toca(100,520); cuadros(20); assert(act.estado == S_VUELO);
    V3 inicial=qrot(act.q,v3(0,0,1));
    dedo(480,464); dedo(508,435); cuadros(10); foto("brujula"); suelta();
    assert(dot(inicial,qrot(act.q,v3(0,0,1)))<.999 && act.sas==SAS_FIJO);
    dedo(480,464); en.toque=2; cuadros(2); dedo(525,470); suelta();
    toca(480,464); toca(245,282); assert(act.sas==SAS_PRO);
    puts("OK: ajustes, hangar, SAS, potencia, mapa, ciencia, pausa y despegue táctil");
    return 0;
}
