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
static void dedo(float x,float y)
{
    en.toque_nuevo = !en.toque; en.toque = 1;
    en.tx = x; en.ty = y; cuadros(1);
}
static void suelta(void) { en.toque = 0; en.pellizco = 0; cuadros(1); }
static void toca(float x,float y) { dedo(x,y); suelta(); }


#include "../src/avion.h"
#include "../src/operaciones.h"
int main(void)
{
    if (!access("build/campana.sav",F_OK)) return 2;
    mkdir("build",0777); mkdir("build/shots",0777); setbuf(stdout,NULL);
    juego_iniciar(); host_sin_dibujo=1; cuadros(16); partida_nueva(0);
    ir_a(PT_BASE); cuadros(35); foto("agencia");
    pulsa(B_TRI); cuadros(20); assert(pantalla==PT_PROGRAMA); foto("programa");
    pulsa(B_CRUZ); cuadros(20); assert(pantalla==PT_CONTRATOS);
    pulsa(B_CIRC); cuadros(20); assert(pantalla==PT_PROGRAMA);
    toca(120,187); foto("nimbo"); pulsa(B_CRUZ); cuadros(20); assert(pantalla==PT_OPERACIONES);
    pulsa(B_CIRC); cuadros(20); toca(120,245); pulsa(B_CRUZ); cuadros(20); foto("encargos");
    pulsa(B_CIRC); cuadros(20); toca(120,310); pulsa(B_CRUZ); cuadros(20); assert(pantalla==PT_INVESTIGA);
    pulsa(B_CIRC); cuadros(20); toca(120,431); foto("mejoras"); pulsa(B_CRUZ); cuadros(20); assert(pantalla==PT_FAROS); foto("hangar_nivel");
    pulsa(B_CIRC); cuadros(20); assert(pantalla==PT_PROGRAMA);
    assert(pa.nplanos>=11 && !strcmp(pa.planos[10].nombre,"Milano"));
    pa.actual=pa.planos[10]; pa.hangar=1; pa.ciencia=800;
    assert(!pieza_libre(P_ALA) && !pieza_libre(P_JET));
    assert(investigar(1) && investigar(2) && investigar(3) && investigar(6));
    assert(pieza_libre(P_ALA) && pieza_libre(P_JET) && pieza_libre(P_TREN));
    assert(investigar(5) && investigar(8) && investigar(11) && pieza_libre(P_TORRE));
    pulsa(B_CUAD); cuadros(25); assert(pantalla==PT_HANGAR); foto("hangar_jet");
    pa.fondos=100000;
    pulsa(B_START); cuadros(20); assert(en_vuelo);
    double f=pa.fondos;
    pulsa(B_CIRC); pulsa(B_CRUZ); assert(pa.fondos==f-2*act.precio);
    pulsa(B_CIRC); pulsa(B_CRUZ); assert(pa.fondos==f);
    puts("OK campaña integrada, investigación, jet y presupuesto de escuadrilla");
    return 0;
}
