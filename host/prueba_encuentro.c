#include "../src/nexo.h"
#include "../src/encuentro.h"
#include "../src/operaciones.h"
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
    partida_nueva(0); pa.hechos[OP_INICIO]=pa.hechos[OP_INICIO+1]=1;
    pa.tec[7]=pa.tec[1]=pa.tec[5]=1;
    Pila p={.nombre="Estela",.n=5}; Plano q;
    p.h[0].p=P_NARIZ; p.h[1].p=P_MIRLO; p.h[2].p=P_S2; p.h[3].p=P_S1; p.h[4].p=P_CHISPA;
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
    b.r=rotz(b.r,-.012); b.vel=rotz(b.vel,-.012);
    assert(barco_guardar_flota(&b)==1);
    pilotar_flota(1); cuadros(125);
    assert(!nexo_puerto(&act) && !nexo_activo());
    pulsa(B_CIRC); foto("buscar"); pulsa(B_CRUZ); cuadros(5);
    assert(nexo_activo());
    Tramo tr[3]; Paso p1;
    assert(trayectoria(act.cuerpo,act.r,act.vel,pa.t,tr,3));
    Barco *o=pa.flota;
    assert(paso_orbital(tr,pa.t,o->r,o->vel,pa.t,&p1));
    printf("Separación %.2f m a %.2f m/s\n",p1.distancia,p1.velocidad);
    assert(fabs(p1.distancia-len(sub(act.r,o->r)))<1);
    assert(!paso_orbital(tr,tr[0].t1+1,o->r,o->vel,pa.t,&p1));
    cuadros(100); pulsa(B_TRI); pulsa(B_CUAD); cuadros(6); assert(act.nodo);
    act.nodo_dv=v3(55,0,0); pulsa(B_DER); cuadros(6); foto("encuentro");
    toca(430,479); cuadros(5); foto("satelite");
    pulsa(B_CIRC); pulsa(B_TRI); assert(!act.nodo);
    V3 original=act.vel;
    act.vel=mad(original,norm(act.r),110); assert(!nexo_aproximar()); act.vel=original;
    cuadros(100); pulsa(B_CIRC); pulsa(B_CRUZ); assert(nexo_automatico());
    pulsa(B_ARR); pulsa(B_ARR);
    for (int j=0;j<14000 && nexo_automatico();j++) cuadros(1);
    double d=len(sub(act.r,o->r)), v=len(sub(act.vel,o->vel));
    printf("Final %.2f m a %.3f m/s en %.1f s. Combustible %.3f t\n",d,v,pa.t,act.v.h[2].comb);
    assert(!nexo_automatico() && !act.enlace && !o->enlace && act.v.h[2].comb<.2f);
    assert(fabs(d-150)<4 && v<.7); foto("pareja");
    /* Un segundo ensayo en la órbita de Velo, sin una nave de la flota marcada. */
    assert(nexo_activo());
    pulsa(B_TRI); pulsa(B_CUAD); cuadros(4); pulsa(B_L|B_R); pulsa(B_CRUZ); pulsa(B_TRI);
    assert(!nexo_activo() && !act.nodo && !strcmp(nexo_meta(),"Satélite Velo"));
    V3 r,w; assert(op_contacto(2,pa.t,&r,&w));
    act.r=rotz(r,-.005); act.vel=rotz(w,-.005); act.v.h[2].comb=.2;
    act.energia=0; assert(!nexo_aproximar()); act.energia=50;
    cuadros(100); pulsa(B_START); pulsa(B_TRI);
    for (int i=0;i<6;i++) pulsa(B_ABA);
    foto("ayuda"); pulsa(B_CRUZ); pulsa(B_CRUZ); assert(nexo_automatico());
    cuadros(12); pulsa(B_CIRC); pulsa(B_CRUZ); assert(!nexo_automatico());
    assert(nexo_aproximar());
    cuadros(105); foto("aproximando");
    for (int j=0;j<8000 && nexo_automatico();j++) cuadros(1);
    assert(op_contacto(2,pa.t,&r,&w)); d=len(sub(act.r,r)); v=len(sub(act.vel,w));
    printf("Velo %.2f m a %.3f m/s en %.1f s\n",d,v,pa.t);
    assert(fabs(d-150)<4 && v<.7 && !nexo_automatico() && op_actual()==2);
    puts("OK encuentro, aproximación sin puertos, cancelación y satélite");
    return 0;
}
