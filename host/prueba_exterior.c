#include "../src/exterior.h"
#include "../src/operaciones.h"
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
    partida_nueva(1);
    /* Preparar un alunizaje ya concluido. A partir de aquí se usan los mandos. */
    Pila p={.nombre="Aurora",.n=4}; Plano plano;
    p.h[0].p=P_GARZA; p.h[1].p=P_PIONERA; p.h[2].p=P_S1; p.h[3].p=P_COLIBRI;
    p.h[2].lat[0]=P_PATA+1; p.h[2].nlat[0]=4;
    plano_de_pila(&plano,&p);
    Barco b; barco_en_rampa(&b,&plano,0);
    assert(embarcar(&b)); b.patas=1; b.t0=0; b.cuerpo=GUIJA;
    V3 u=a_fijo(GUIJA,norm(mul(cuerpo_abs(GUIJA,0),-1)),0);
    V3 x=norm(v3(-u.y,u.x,0)),com;
    nave_inercia(&b.v,&com,NULL);
    b.qf=qbase(x,cross(u,x),u);
    b.rf=mul(u,cuerpos[GUIJA].radio+suelo(GUIJA,u)+com.z-nave_geo(&b.v)->lo+.2);
    barco_posado(&b,0); assert(barco_guardar_flota(&b)==0); pilotar_flota(0); cuadros(18);
    assert(eva_permitida()); pulsa(B_CIRC); foto("salir"); pulsa(B_CRUZ); cuadros(8);
    assert(eva_activa()); foto("nix");
    float antes=nave_masa(&act.v,NULL,NULL,NULL);
    V3 pie=a_fijo(act.cuerpo,norm(eva_foco()),pa.t);
    en.lx=.09f; en.ly=.08f; cuadros(100); en.ly=en.lx=0;
    pulsa(B_TRI); cuadros(200); foto("kit");
    double deriva=len(sub(pie,a_fijo(act.cuerpo,norm(eva_foco()),pa.t)))*cuerpos[GUIJA].radio;
    printf("EVA a pie y en Expedición: %.6f m\n",deriva);
    assert(deriva<.001);
    toca(700,178); foto("montar"); cuadros(85);
    assert(pa.puestos[0].tipo==EX_ROVER);
    foto("rover"); pulsa(B_CRUZ); en.ly=-1; cuadros(60); en.ly=0; foto("conducir");
    assert(len(sub(pa.puestos[0].suelo,u))*cuerpos[GUIJA].radio>3);
    en.pul=B_CUAD; cuadros(24); en.pul=0;
    V3 aparcado=pa.puestos[0].suelo;
    en.ly=.07f; cuadros(200); en.ly=0;
    assert(len(sub(aparcado,pa.puestos[0].suelo))*cuerpos[GUIJA].radio<.001);
    pulsa(B_CRUZ);
    en.rx=-1; cuadros(7); en.rx=0;
    pulsa(B_TRI); toca(700,227); cuadros(5); foto("montar2");
    assert(pa.puestos[1].tipo==EX_LAB);
    en.rx=-1; cuadros(13); en.rx=0;
    pulsa(B_TRI); toca(700,275); foto("montar3"); cuadros(88); foto("alba");
    assert(pa.puestos[2].tipo==EX_SOL);
    assert(antes-nave_masa(&act.v,NULL,NULL,NULL)>.68);
    pulsa(B_TRI); toca(700,321); assert(act.nexp==1);
    pulsa(B_TRI); toca(700,367); assert(pa.puestos[1].analizado && pa.ciencia==35);
    en.pellizco=-185; en.toque=2; cuadros(1); suelta();
    en.ry=1; en.rx=1; cuadros(7); en.ry=en.rx=0;
    cuadros(100); foto("colonia");
    for (int j=0;j<90 && len(sub(eva_foco(),act.r))>4;j++) {
        V3 arriba=norm(eva_foco()),este=norm(v3(-arriba.y,arriba.x,0));
        V3 f=add(mul(este,cos(eva_camara().giro)),mul(cross(arriba,este),sin(eva_camara().giro)));
        V3 a=norm(sub(act.r,eva_foco())); en.lx=dot(cross(f,arriba),a); en.ly=-dot(f,a); cuadros(1);
    }
    en.lx=en.ly=0; pulsa(B_CIRC); assert(!eva_activa());
    assert(partida_cargar(1) && pa.puestos[1].analizado && pa.puestos[2].tipo==EX_SOL);
    assert((pa.flota[0].v.h[1].est&224)==224);
    puts("OK: actividad en Nix, rover, montaje, laboratorio, masa y persistencia");
    return 0;
}
