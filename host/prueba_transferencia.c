/* Transferencias completas desde el menú de vuelo en partidas desechables.
   Sin argumentos ejecuta todo. Ejemplos de casos sueltos: flota, velo, opuesta, reserva. */
#include "../src/juego.h"
#include "../src/nexo.h"
#include "../src/operaciones.h"
#include "host.h"
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>

static void cuadros(int n) { while (n--) host_cuadro(.05f); }
static void pulsa(u32 b)
{
    en.nue=en.rep=en.pul=b;
    cuadros(1);
    en.pul=0;
    cuadros(1);
}
static void foto(const char *nombre)
{
    char ruta[128];
    snprintf(ruta,sizeof ruta,"build/shots/%s.png",nombre);
    host_sin_dibujo=0; cuadros(1); host_captura(ruta); host_sin_dibujo=1;
    printf("%s  %.1f s   %ld triángulos\n",nombre,pa.t,host_tris);
}
static void circular(Barco *b,double altura,double fase,double inclinacion)
{
    double r=cuerpos[b->cuerpo].radio+altura;
    Q plano=qaxis(v3(1,0,0),inclinacion*M_PI/180);
    b->r=qrot(plano,rotz(v3(r,0,0),fase));
    b->vel=qrot(plano,rotz(v3(0,sqrt(cuerpos[b->cuerpo].mu/r),0),fase));
}
enum { FLOTA, VELO, OPUESTA, RESERVA, NIX, TALOS, LEJOS, LOBO, ALFIL };
static void preparar(int caso)
{
    en_vuelo=0; partida_nueva(0);
    pa.hechos[OP_INICIO]=pa.hechos[OP_INICIO+1]=1;
    pa.tec[1]=pa.tec[3]=pa.tec[4]=pa.tec[5]=pa.tec[6]=pa.tec[7]=1;
    if (caso==ALFIL) pa.tec[8]=1;
    Pila p={.nombre="Estela",.n=5}; Plano q;
    p.h[0].p=P_NARIZ; p.h[1].p=P_MIRLO; p.h[2].p=P_S2;
    p.h[3].p=P_S1; p.h[4].p=P_YUNQUE;
    p.h[1].lat[1]=(caso==VELO?P_LINCE:P_ANT)+1; p.h[1].nlat[1]=1;
    p.h[2].lat[1]=P_SOLAR+1; p.h[2].nlat[1]=2;
    p.h[3].lat[1]=P_BAT+1; p.h[3].nlat[1]=4;
    plano_de_pila(&q,&p); assert(plano_sano(&q));
    Barco b; barco_en_rampa(&b,&q,0);
    b.t0=0; b.estado=S_VUELO; b.solares=1;
    if (caso==NIX) { b.cuerpo=GUIJA; circular(&b,75000,2.1,0); }
    else if (caso==TALOS) circular(&b,105000,1.8,0);
    else if (caso==LEJOS) circular(&b,5700000,2.8,7);
    else if (caso==OPUESTA) circular(&b,82000,M_PI,0);
    else circular(&b,280000,2.35,4);
    assert(barco_guardar_flota(&b)==0);
    strcpy(b.nombre,"Correo");
    if (caso==TALOS) { b.cuerpo=GUIJA; circular(&b,41000,.5,0); }
    else { b.cuerpo=BRISA; circular(&b,82000,0,0); }
    if (caso!=LEJOS) b.v.h[4].est|=E_ENC;
    if (caso==RESERVA) {
        b.v.h[2].comb=.005f;
        b.v.h[3].comb=0;
    }
    assert((caso==LEJOS || motor_tira(&b.v,4)) && b.energia>600);
    int i=barco_guardar_flota(&b); assert(i>=0);
    pilotar_flota(i); cuadros(125);
    if (caso==NIX || caso==TALOS) return;
    assert(nexo_ejecutar(0) && nexo_activo());
    assert(!strcmp(nexo_meta(),"Estela"));
}
static void toca(int x,int y)
{
    en.toque_nuevo=en.toque=1; en.tx=x; en.ty=y; cuadros(1);
    en.toque_nuevo=en.toque=0; cuadros(1);
}
static void ordenar(const char *captura,int velo)
{
    pulsa(B_START); pulsa(B_TRI);
    for (int i=0;i<6;i++) pulsa(B_ABA);
    pulsa(B_CRUZ);
    if (velo==1) toca(260,193);
    if (velo==2 || velo==3) pulsa(B_ABA);
    if (velo==4) { pulsa(B_ABA); pulsa(B_ABA); }
    if (captura) foto(captura);
    if (velo==1) toca(630,409); else pulsa(B_CRUZ);
}
static void meta(int velo,V3 *r,V3 *v)
{
    if (velo) { assert(op_contacto(velo==ALFIL?16:velo==LOBO?9:2,pa.t,r,v)); return; }
    assert(pa.flota[0].usada);
    *r=pa.flota[0].r; *v=pa.flota[0].vel;
}
static double masa(void) { return nave_masa(&act.v,NULL,NULL,NULL); }
static void ensayar(int caso)
{
    preparar(caso);
    int velo=caso==VELO || caso==ALFIL || caso==LOBO?caso:0;
    if (caso==RESERVA) {
        double m0=masa();
        ordenar("reserva19",0); cuadros(6); foto("rechazo19");
        assert(!vuelo_encuentro() && !nexo_automatico() && !act.nodo);
        assert(!act.gas && !act.empuje && fabs(masa()-m0)<1e-6);
        puts("OK rechazo por combustible insuficiente sin encender");
        return;
    }
    if (caso==FLOTA) {
        cuadros(105);
        ordenar("selector19",0);
        assert(vuelo_encuentro());
        pulsa(B_CIRC); cuadros(102);
        assert(!vuelo_encuentro() && !nexo_automatico() && !act.gas && !act.nodo);
        puts("OK cancelación de la transferencia");
    }
    V3 r,v; meta(velo,&r,&v);
    int cambio=caso==NIX || caso==TALOS || caso==ALFIL;
    int astro=caso==NIX || caso==ALFIL?GUIJA:BRISA;
    double inicio=pa.t,m0=masa(),d0=len(sub(act.r,r));
    if (cambio) d0=len(sub(add(act.r,cuerpo_abs(act.cuerpo,pa.t)),add(r,cuerpo_abs(astro,pa.t))));
    const char *nombre=caso==ALFIL?"Dique Alfil":caso==LOBO?"Satélite Lobo":velo?"Satélite Velo":"Estela";
    printf("Destino %s, separación %.1f km y %.2f m/s\n",nombre,d0/1000,len(sub(act.vel,v)));
    assert(d0>500000);
    if (caso==OPUESTA) assert(dot(norm(act.r),norm(r))<-.999999);
    ordenar(caso==ALFIL?"selector_alfil19":caso==LOBO?"selector_lobo19":velo?"selector_velo19":caso==NIX?"selector_lunar19":caso==TALOS?"selector_regreso19":NULL,caso==ALFIL?4:caso==LOBO?3:velo?1:cambio?2:0);
    assert(vuelo_encuentro());
    if (!cambio) assert(nexo_meta() && !strcmp(nexo_meta(),nombre));
    if (caso!=ALFIL && caso!=LOBO) foto(caso==TALOS?"retorno19":cambio?"puente19":caso==LEJOS?"lejos19":velo?"viaje19":caso==OPUESTA?"opuesta19":"transferencia19");
    if (caso==FLOTA) { pulsa(B_TRI); foto("mapa19"); pulsa(B_TRI); }
    int ardio=0;
    for (int i=0;i<120000 && (vuelo_encuentro() || nexo_automatico());i++) {
        double t=pa.t;
        V3 anterior=act.r;
        int cuerpo=act.cuerpo, fase=vuelo_ruta();
        cuadros(1);
        if (cambio && vuelo_ruta()!=fase) printf("Fase %d, t %.1f, %s, altura %.1f km\n",vuelo_ruta(),pa.t,cuerpos[act.cuerpo].nombre,(len(act.r)-cuerpos[act.cuerpo].radio)/1000);
        assert(act.estado==S_VUELO && (cambio || act.cuerpo==BRISA));
        assert(len(act.r)>cuerpos[act.cuerpo].radio+cuerpos[act.cuerpo].atm);
        /* Por debajo de la velocidad de escape incluso a ras de Talos. */
        assert(pa.t>=t && (cuerpo!=act.cuerpo || len(sub(act.r,anterior))<3000*(pa.t-t)+1));
        if (!ardio && act.empuje>0) {
            ardio=1;
            if (!cambio && caso!=LEJOS && caso!=LOBO) foto(velo?"impulso_velo19":caso==OPUESTA?"impulso_opuesta19":"impulso19");
        }
    }
    meta(velo,&r,&v);
    double d=len(sub(act.r,r)),u=len(sub(act.vel,v));
    Orbita a=orbita(cuerpos[astro].mu,act.r,act.vel),b=orbita(cuerpos[astro].mu,r,v);
    printf("Final %.2f m a %.3f m/s tras %.1f s, gasto %.2f kg, diferencia de semiejes %.1f m\n",
           d,u,pa.t-inicio,(m0-masa())*1000,fabs(a.a-b.a));
    assert(act.cuerpo==astro);
    assert(!vuelo_encuentro() && !nexo_automatico() && !act.enlace && !act.gas);
    assert(ardio && masa()<m0-.001 && pa.t>inicio+100);
    assert(fabs(d-150)<5 && u<.75 && fabs(a.a-b.a)<1);
    assert(op_actual()==2);
    if (velo) assert(!strcmp(nexo_meta(),nombre));
    /* Que el primer paso cercano no oculte una deriva de fase. */
    V3 u1,u2; double mu=cuerpos[astro].mu;
    kepler(mu,act.r,act.vel,b.per,&u1,NULL);
    kepler(mu,r,v,b.per,&u2,NULL);
    printf("Tras una vuelta, separación %.3f m\n",len(sub(u1,u2)));
    assert(fabs(len(sub(u1,u2))-150)<5);
    foto(caso==ALFIL?"alfil19":caso==LOBO?"lobo19":caso==NIX?"nix19":caso==TALOS?"talos19":caso==LEJOS?"alta19":velo?"velo19":caso==OPUESTA?"fase19":"flota19");
}
int main(int argc,char **argv)
{
    if (!access("build/campana.sav",F_OK) || !access("build/libre.sav",F_OK) ||
        !access("build/mandos.sav",F_OK)) return 2;
    setbuf(stdout,NULL);
    mkdir("build",0777); mkdir("build/shots",0777);
    juego_iniciar(); host_sin_dibujo=1; cuadros(16);
    const char *casos[]={"flota","velo","opuesta","reserva","nix","talos","lejos","lobo","alfil"};
    int n=0;
    for (int i=0;i<LEN(casos);i++) if (argc==1 || !strcmp(argv[1],casos[i])) {
        printf("Ensayo %s\n",casos[i]);
        ensayar(i); n++;
    }
    if (!n) return 2;
    printf("OK %d ensayos de transferencia\n",n);
    return 0;
}
