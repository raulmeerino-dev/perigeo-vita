/* Aísla las dos formas de ataque nuevas. La formación parte de pista
   y cada avión se integra con su propio impulso y reserva. */
#include "../src/juego.h"
#include "../src/avion.h"
#include "../src/escolta.h"
#include "../src/operaciones.h"
#include "host.h"
#include <assert.h>
#include <sys/stat.h>

extern void host_limpia(void);
static void foto(const char *nombre,float giro,float alza,float dist)
{
    Vista vi={.giro=giro,.alza=alza,.dist=dist};
    host_limpia();
    escena_vuelo(&act,pa.t,&vi,1); d2_fin();
    op_hud(&act,0);
    host_captura(nombre);
}
static int usado(const Barco *b)
{
    assert(b);
    for (int i=0;i<b->v.n;i++) if (b->v.h[i].p==P_AZOR) return !!(b->v.h[i].est&E_USADO);
    return 0;
}
static void formacion(int vuelo)
{
    partida_nueva(1); pa.hechos[OP_INICIO]=1; op_reinicia();
    Plano plano; avion_plano(&plano);
    barco_en_rampa(&act,&plano,pa.t);
    en_vuelo=1; act.piloto[0]=1;
    if (!vuelo) {
        V3 r,v; assert(op_contacto(1,pa.t,&r,&v));
        act.rf=mul(a_fijo(BRISA,norm(r),pa.t),len(r)+1200);
        barco_posado(&act,pa.t);
    }
    escolta_iniciar(&act,pa.t);
    assert(op_accion(&act,3) && !op_empezar(&act,3));
    assert(!usado(&act) && !usado(escolta_ver(0)) && !usado(escolta_ver(1)));
    barco_etapa(&act,pa.t); act.gas=1;
    if (!vuelo) {
        act.estado=S_VUELO;
        escolta_paso(&act,pa.t,.01);
    }
    for (int i=0;vuelo && i<1200;i++) {
        double h=1./60;
        barco_paso(&act,pa.t,h,v3(i>=360 && i<406?-.4:0,0,0));
        escolta_paso(&act,pa.t,h); pa.t+=h;
    }
    printf("Altura %.0f m\n",barco_altura(&act,pa.t));
    assert(act.estado==S_VUELO && escolta_ver(0) && escolta_ver(1));
    float energia=escolta_ver(0)->energia;
    double m=nave_inercia(&escolta_ver(1)->v,NULL,NULL);
    assert(op_empezar(&act,3) && !op_empezar(&act,3));
    assert(usado(&act) && usado(escolta_ver(0)) && usado(escolta_ver(1)));
    assert(escolta_ver(0)->energia==energia-2 && nave_inercia(&escolta_ver(1)->v,NULL,NULL)<m);
    assert(!op_prever_caida(&act,pa.t,NULL,NULL));
    int completas=0;
    double fondos=pa.fondos;
    for (int i=0;i<3800 && op_en_curso();i++) {
        pa.t+=.05;
        completas+=op_avanza(&act,pa.t);
        if (vuelo && i==3) foto("build/shots/salva_triple.png",-.42,.22,67);
    }
    printf("Final t=%.1f, completas %d, frente %d\n",pa.t,completas,op_actual());
    assert(completas==1 && !op_avanza(&act,pa.t));
    assert(op_actual()==(vuelo?1:2));
    assert(pa.fondos==fondos+(vuelo?0:4600));
    escolta_fin();
    puts(vuelo?"OK formación, fallo sin premio":"OK tres consumos y una sola recompensa");
}
static void torreta(void)
{
    partida_nueva(1); op_reinicia();
    for (int i=0;i<3;i++) pa.hechos[OP_INICIO+i]=1;
    Pila p={.nombre="Prisma",.n=3};
    p.h[0].p=P_ALBATROS; p.h[1].p=P_M1; p.h[2].p=P_COMETA;
    p.h[1].lat[1]=P_TORRE+1; p.h[1].nlat[1]=1;
    Plano plano; plano_de_pila(&plano,&p);
    barco_en_rampa(&act,&plano,pa.t);
    act.estado=S_VUELO; act.t0=0; act.sas=SAS_PRO; act.energia=80;
    act.piloto[0]=1;
    V3 r,v; assert(op_contacto(3,pa.t,&r,&v));
    act.r=mad(r,norm(v),-5200); act.vel=v;
    act.q=qbase(norm(cross(r,v)),norm(r),norm(v));
    assert(!op_accion(&act,0) && op_accion(&act,2));
    assert(!op_empezar(&act,2) && act.energia==80);
    act.piloto[1]=2; act.energia=11;
    assert(!op_empezar(&act,2) && act.energia==11);
    act.energia=80; act.r=mad(r,norm(v),-7400);
    assert(!op_empezar(&act,2) && act.energia==80);
    act.r=mad(r,norm(v),-5200);
    assert(op_empezar(&act,2) && act.energia==68);
    en.nue=B_SELECT; assert(!op_mando() && !op_remoto()); en.nue=0;
    int completas=0;
    for (int i=0;i<60;i++) {
        pa.t+=.05; assert(op_contacto(3,pa.t,&r,&v));
        act.r=mad(r,norm(v),-5200); act.vel=v;
        completas+=op_avanza(&act,pa.t);
        if (i==19) foto("build/shots/centella.png",-.34,.28,14);
    }
    assert(completas==1 && op_actual()==4 && act.sas==SAS_PRO && act.energia==68);
    puts("OK Centella, segundo tripulante, alcance, batería y SAS");
}
int main(void)
{
    setbuf(stdout,NULL);
    mkdir("build",0777); mkdir("build/shots",0777);
    juego_iniciar(); formacion(1); formacion(0); torreta();
    return 0;
}
