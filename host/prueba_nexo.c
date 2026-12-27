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

int main(void)
{
    if (!access("build/campana.sav", F_OK) || !access("build/libre.sav", F_OK) ||
        !access("build/mandos.sav", F_OK)) return 2;
    setbuf(stdout, NULL);
    mkdir("build",0777); mkdir("build/shots",0777);
    juego_iniciar(); host_sin_dibujo = 1; cuadros(16);
    partida_nueva(0);
    pa.tec[7]=pa.tec[1]=pa.tec[5]=1;
    Pila p={.nombre="Estela",.n=5}; Plano q;
    p.h[0].p=P_NEXO; p.h[1].p=P_MIRLO; p.h[2].p=P_S2; p.h[3].p=P_S1; p.h[4].p=P_CHISPA;
    p.h[1].lat[1]=P_ANT+1; p.h[1].nlat[1]=1;
    p.h[2].lat[1]=P_SOLAR+1; p.h[2].nlat[1]=2;
    p.h[3].lat[1]=P_BAT+1; p.h[3].nlat[1]=1;
    plano_de_pila(&q,&p); assert(plano_sano(&q));
    Barco b; barco_en_rampa(&b,&q,0);
    /* Escenario reproducible con dos naves sobre órbitas circulares. */
    b.t0=0; b.estado=S_VUELO; b.solares=1;
    b.r=mul(base_dir,cuerpos[BRISA].radio+82000);
    b.vel=mul(norm(cross(v3(0,0,1),b.r)),sqrt(cuerpos[BRISA].mu/len(b.r)));
    assert(barco_guardar_flota(&b)==0);
    strcpy(b.nombre,"Correo"); b.v.h[2].comb=.2;
    b.r=rotz(b.r,-.003); b.vel=rotz(b.vel,-.003);
    assert(barco_guardar_flota(&b)==1);
    pilotar_flota(1); cuadros(125);
    assert(nexo_puerto(&act) && !nexo_activo());
    pulsa(B_CIRC); foto("puertos"); pulsa(B_CRUZ); cuadros(5);
    assert(nexo_activo());
    V3 original=act.vel;
    act.vel=mad(original,norm(act.r),50); assert(!nexo_ejecutar(0)); act.vel=original;
    cuadros(108); pulsa(B_TRI); foto("paso"); pulsa(B_TRI);
    pulsa(B_CIRC); pulsa(B_CRUZ); assert(nexo_automatico());
    pulsa(B_ARR); pulsa(B_ARR); pulsa(B_ARR);
    int cerca=0;
    for (int j=0;j<3200 && nexo_automatico();j++) {
        cuadros(1);
        double d=len(sub(act.r,pa.flota[0].r));
        if (!cerca && d<15) { foto("atracando"); cerca=1; }
    }
    printf("Final %.2f m a %.3f m/s en %.1f s. Combustible %.3f t\n",len(sub(act.r,pa.flota[0].r)),len(sub(act.vel,pa.flota[0].vel)),pa.t,act.v.h[2].comb);
    assert(act.enlace && act.enlace==pa.flota[0].enlace && act.v.h[2].comb<.2f);
    cuadros(110); foto("unidas");
    en.rx=1; cuadros(22); en.rx=0; foto("balizas");
    float antes=act.v.h[2].comb;
    double masa=nave_masa(&act.v,NULL,NULL,NULL)+nave_masa(&pa.flota[0].v,NULL,NULL,NULL);
    pulsa(B_CIRC); foto("bomba"); pulsa(B_CRUZ); cuadros(10);
    assert(fabs(act.v.h[2].comb-antes-.5)<.001);
    assert(fabs(masa-nave_masa(&act.v,NULL,NULL,NULL)-nave_masa(&pa.flota[0].v,NULL,NULL,NULL))<1e-5);
    pulsa(B_START); pulsa(B_ABA); pulsa(B_CRUZ); cuadros(28);
    assert(!en_vuelo && partida_cargar(0));
    assert(pa.flota[0].enlace && pa.flota[1].enlace==pa.flota[0].enlace);
    double d=len(sub(pa.flota[0].r,pa.flota[1].r));
    flota_avanza(pa.t,22000); pa.t+=22000;
    assert(fabs(len(sub(pa.flota[0].r,pa.flota[1].r))-d)<.005);
    assert(pa.observacion>=2 && (pa.logros&(1u<<FARO_CARGA)));
    cuadros(110); foto("centro14"); pulsa(B_CUAD); cuadros(26); foto("faros");
    double saldo=pa.fondos; pulsa(B_CRUZ); assert(pa.fondos>saldo); saldo=pa.fondos;
    pulsa(B_CRUZ); assert(pa.fondos==saldo); toca(130,234); cuadros(110); foto("faropuerto");
    toca(132,469); foto("observatorios"); float c=pa.ciencia;
    toca(698,439); assert(pa.ciencia>=c+2 && pa.observacion<1);
    pulsa(B_CIRC); cuadros(24); pilotar_flota(0); cuadros(24);
    assert(act.enlace && nexo_activo());
    pulsa(B_CIRC); pulsa(B_ABA); pulsa(B_ABA); pulsa(B_CRUZ);
    assert(!act.enlace && !pa.flota[1].enlace);
    cuadros(25); assert(len(sub(act.r,pa.flota[1].r))>d+.4);
    puts("OK: encuentro, captura, masa, persistencia, rotación de flota, ciencia y separación");
    return 0;
}
