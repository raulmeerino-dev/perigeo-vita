#include "../src/nexo.h"
/* Órdenes de vuelo en una partida desechable. */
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
    b.v.h[4].est|=E_ENC;
    b.energia=200;
    assert(motor_tira(&b.v,4));
    assert(barco_guardar_flota(&b)==0); pilotar_flota(0); cuadros(125);
    double v=len(act.vel); double masa=nave_masa(&act.v,NULL,NULL,NULL);
    pulsa(B_START); foto("pausa14"); pulsa(B_TRI); foto("guia"); pulsa(B_ABA); pulsa(B_ABA); pulsa(B_CRUZ);
    cuadros(400);
    printf("Frenado %.2f m/s gasto %.3f t\n",v-len(act.vel),masa-nave_masa(&act.v,NULL,NULL,NULL));
    assert(masa>nave_masa(&act.v,NULL,NULL,NULL) && v-len(act.vel)>48 && v-len(act.vel)<52 && act.gas==0);
    pulsa(B_START); pulsa(B_TRI); pulsa(B_ABA); pulsa(B_ABA); pulsa(B_CRUZ);
    pulsa(B_CIRC); cuadros(15); assert(!act.gas);
    en_vuelo=0; partida_nueva(1);
    const Cuerpo *n=cuerpos+GUIJA;
    b.cuerpo=GUIJA;
    V3 arriba=v3(-1,0,0);
    b.r=mul(arriba,n->radio+suelo(GUIJA,a_fijo(GUIJA,arriba,0))+180);
    b.vel=add(v3(0,b.r.x*n->giro,0),v3(17,2,0));
    b.q=qaxis(v3(0,1,0),-M_PI/2);
    assert(barco_guardar_flota(&b)==0); pilotar_flota(0); cuadros(8);
    pulsa(B_START); pulsa(B_TRI); pulsa(B_ABA); pulsa(B_ABA); pulsa(B_ABA); pulsa(B_CRUZ);
    cuadros(130); foto("alunizaje");
    for (int j=0;j<1800 && act.estado==S_VUELO;j++) cuadros(1);
    printf("Nix estado %d altura %.2f, velocidad %.2f tiempo %.2f\n",act.estado,barco_altura(&act,pa.t),len(barco_vsup(&act)),pa.t);
    assert(act.estado==S_POSADA);
    cuadros(110); foto("nix14");
    en_vuelo=0; partida_nueva(1);
    V3 r,vn;
    cuerpo_estado(GUIJA,0,&r,&vn);
    double radio=n->soi*1.006,pe=n->radio+60000,vel=400;
    double tang=pe*sqrt(vel*vel+2*n->mu*(1/pe-1/radio))/radio;
    b.cuerpo=BRISA; b.r=add(r,v3(radio,0,0));
    b.vel=add(vn,v3(-sqrt(vel*vel-tang*tang),tang,0));
    b.solares=1;
    Tramo tr[4];
    int nt=trayectoria(BRISA,b.r,b.vel,0,tr,4);
    printf("%d tramos, encuentro %d en %.1f s. Pe %.1f km\n",nt,tr[0].fin,tr[0].t1,(tr[1].o.pe-n->radio)/1000);
    assert(nt>1 && tr[0].fin==FIN_ENCUENTRO);
    assert(barco_guardar_flota(&b)==0); pilotar_flota(0); cuadros(12);
    pulsa(B_TRI); pulsa(B_CUAD); cuadros(6); foto("encuentro14"); pulsa(B_CIRC); pulsa(B_TRI);
    pulsa(B_START); pulsa(B_TRI); pulsa(B_ABA); foto("captura14"); pulsa(B_CRUZ);
    assert(act.nodo); printf("Maniobra %.2f en %.1f s\n",len(act.nodo_dv),act.nodo_t);
    for (int j=0;j<6000 && act.nodo && act.estado==S_VUELO;j++) {
        cuadros(1);
        if (j==115) foto("capturando");
    }
    Orbita o=orbita(n->mu,act.r,act.vel);
    printf("Astro %d t %.2f e %.5f Pe %.1f km Ap %.1f km resto %.2f energía %.1f\n",act.cuerpo,pa.t,o.e,(o.pe-n->radio)/1000,(o.ap-n->radio)/1000,len(act.nodo_resto),act.energia);
    assert(act.cuerpo==GUIJA && act.estado==S_VUELO && !act.nodo && o.e<.03 && o.pe>n->radio+30000);
    cuadros(105); pulsa(B_TRI); pulsa(B_CUAD); cuadros(10); foto("orbita14");
    pulsa(B_DER); pulsa(B_R|B_DER); pulsa(B_CRUZ); pulsa(B_TRI);
    assert(act.nodo && len(act.nodo_dv)>1);
    pulsa(B_START); pulsa(B_TRI); pulsa(B_CRUZ);
    for (int j=0;j<3200 && act.nodo;j++) cuadros(1);
    printf("Nodo manual, resto %.3f m/s en %.2f s\n",len(act.nodo_resto),pa.t);
    assert(!act.nodo && !act.gas && len(act.nodo_resto)<.5);
    puts("OK: frenado, interrupción, descenso y captura desde la esfera de Talos");
    return 0;
}
