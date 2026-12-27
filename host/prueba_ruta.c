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
int main(int argc,char **argv)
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
    int tripulada=argc>1;
    if (tripulada) {
        assert(pila_de_plano(&p,pa.planos+2)); p.n=6; plano_de_pila(&q,&p);
        assert(plano_sano(&q));
    }
    Barco b; barco_en_rampa(&b,&q,0);
    /* El único estado preparado es la órbita inicial. */
    b.t0=0; b.estado=S_VUELO; b.solares=1;
    b.r=mul(base_dir,cuerpos[BRISA].radio+82000);
    b.vel=mul(norm(cross(v3(0,0,1),b.r)),sqrt(cuerpos[BRISA].mu/len(b.r)));
    if (tripulada) {
        pa.t=4800; b.piloto[0]=1; pa.pil[0].estado=2;
        b.r=mul(rotz(base_dir,1.3),cuerpos[BRISA].radio+112000);
        V3 v=norm(cross(v3(0,0,1),b.r));
        b.vel=mul(qrot(qaxis(norm(b.r),.066),v),1.015*sqrt(cuerpos[BRISA].mu/len(b.r)));
    }
    b.v.h[p.n-1].est|=E_ENC;
    b.energia=200;
    assert(motor_tira(&b.v,p.n-1));
    assert(barco_guardar_flota(&b)==0); pilotar_flota(0); cuadros(125);
    if (argc>2) {
        pulsa(B_START); pulsa(B_TRI); pulsa(B_ARR); pulsa(B_CRUZ); assert(vuelo_ruta());
        pulsa(B_CIRC); assert(!vuelo_ruta() && !act.nodo && !act.gas);
        act.v.h[4].comb=.02; cuadros(10);
        pulsa(B_START); pulsa(B_TRI); pulsa(B_ARR); pulsa(B_CRUZ);
        assert(!vuelo_ruta()); puts("OK cancelación y combustible insuficiente"); return 0;
    }
    (void)argv;
    double masa=nave_masa(&act.v,NULL,NULL,NULL);
    pulsa(B_START); pulsa(B_TRI); pulsa(B_ARR); foto("llevame"); pulsa(B_CRUZ);
    assert(vuelo_ruta());
    int anterior=-1,captura=0;
    for (int i=0;i<35000 && vuelo_ruta();i++) {
        if (anterior!=vuelo_ruta()) {
            anterior=vuelo_ruta();
            Orbita o=orbita(cuerpos[act.cuerpo].mu,act.r,act.vel);
            if (act.cuerpo==GUIJA && o.pe>cuerpos[GUIJA].radio && o.ap<cuerpos[GUIJA].soi) captura=1;
            printf("fase %d t %.1f %s h %.1f v %.2f gastado %.4f t dv %.2f Pe %.1f\n",anterior,pa.t,cuerpos[act.cuerpo].nombre,barco_altura(&act,pa.t),len(barco_vsup(&act)),masa-nave_masa(&act.v,NULL,NULL,NULL),len(act.nodo_dv),o.pe-cuerpos[act.cuerpo].radio);
            char f[20]; snprintf(f,sizeof f,"ruta%d",anterior); foto(f);
        }
        if (tripulada) host_cuadro(1.f/30); else cuadros(1);
    }
    printf("Final %d estado %d %s t %.2f h %.2f v %.3f energia %.1f gastado %.3f\n",vuelo_ruta(),act.estado,cuerpos[act.cuerpo].nombre,pa.t,barco_altura(&act,pa.t),len(barco_vsup(&act)),act.energia,masa-nave_masa(&act.v,NULL,NULL,NULL));
    foto("contacto");
    assert(captura && act.cuerpo==GUIJA && act.estado==S_POSADA && !vuelo_ruta() && !act.gas);
    assert(masa-nave_masa(&act.v,NULL,NULL,NULL)>1);
    if (tripulada) assert(act.patas && act.piloto[0]==1);
    cuadros(115); foto("reposo");
    puts("OK viaje completo");
    return 0;
}
