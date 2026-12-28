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

static void toca(int x,int y)
{
    en.toque_nuevo=en.toque=1; en.tx=x; en.ty=y; cuadros(1);
    en.toque_nuevo=en.toque=0; cuadros(1);
}
enum { IDA, VUELTA, FLOTA, ESCALAS, NIX, ALTA, PUENTE, TACTIL, BATERIA, SOLO };
static void ensayar(int caso)
{
    int origen=caso==VUELTA || caso==NIX?NACAR:(caso==ESCALAS || caso==PUENTE)?GUIJA:BRISA;
    int destino=caso==VUELTA?BRISA:caso==NIX?GUIJA:NACAR;
    en_vuelo=0; partida_nueva(0);
    pa.hechos[OP_INICIO]=pa.hechos[OP_INICIO+1]=1;
    pa.tec[1]=pa.tec[3]=pa.tec[4]=pa.tec[5]=pa.tec[6]=pa.tec[7]=1;
    if (caso==SOLO) { partida_nueva(0); pa.t=93200; }
    int con_nave=caso==FLOTA || caso==PUENTE;
    Pila p={.nombre="Estela",.n=5}; Plano q;
    p.h[0].p=P_NARIZ; p.h[1].p=P_MIRLO; p.h[2].p=P_S2;
    p.h[3].p=(caso==ESCALAS || caso==PUENTE || caso==NIX)?P_S2:P_S1; p.h[4].p=P_YUNQUE;
    p.h[1].lat[1]=P_ANT+1; p.h[1].nlat[1]=1;
    p.h[2].lat[1]=P_SOLAR+1; p.h[2].nlat[1]=2;
    if (caso==BATERIA) p.h[2].lat[1]=p.h[2].nlat[1]=0;
    p.h[3].lat[1]=P_BAT+1; p.h[3].nlat[1]=4;
    plano_de_pila(&q,&p); assert(plano_sano(&q));
    Barco b; barco_en_rampa(&b,&q,0);
    b.t0=0; b.estado=S_VUELO; b.solares=1;
    if (con_nave) {
        b.cuerpo=NACAR; circular(&b,75000,2.1,8);
        assert(barco_guardar_flota(&b)==0);
    }
    strcpy(b.nombre,"Correo");
    b.cuerpo=origen;
    circular(&b,origen==BRISA?82000:41000,caso==ALTA?2.3:0,caso==ALTA?9:0);
    b.v.h[4].est|=E_ENC;
    int i=barco_guardar_flota(&b); assert(i>=0);
    pilotar_flota(i); cuadros(125);
    double inicio=pa.t,m0=nave_masa(&act.v,NULL,NULL,NULL);
    pulsa(B_START); pulsa(B_TRI);
    for (int j=0;j<6;j++) pulsa(B_ABA);
    pulsa(B_CRUZ);
    if (caso==TACTIL) {
        toca(520,142);
        toca(270,218);
        toca(255,307);
        foto("tactil20");
        toca(615,419);
    } else {
        if (!con_nave && caso!=SOLO) pulsa(B_CUAD);
        if (caso!=VUELTA) pulsa(B_ABA);
        if (caso==ALTA || caso==SOLO) pulsa(B_DER);
        if (caso==SOLO) pulsa(B_DER);
        if (caso==IDA || caso==ESCALAS || caso==FLOTA)
            foto(caso==IDA?"selector20":caso==ESCALAS?"escala20":"destino20");
        if (caso==BATERIA) foto("bateria20");
        pulsa(B_CRUZ);
    }
    if (caso==BATERIA) {
        cuadros(10);
        assert(!vuelo_encuentro() && !act.nodo && !act.gas && !act.empuje);
        assert(fabs(m0-nave_masa(&act.v,NULL,NULL,NULL))<1e-6);
        pulsa(B_CIRC);
        puts("OK sin batería para llegar a Sira");
        return;
    }
    assert(vuelo_encuentro());
    int paso=0,ardio=0;
    for (int j=0;j<150000 && vuelo_encuentro();j++) {
        int fase=vuelo_ruta(),cuerpo=act.cuerpo;
        double t=pa.t;
        V3 r=act.r;
        cuadros(1);
        if (act.cuerpo==BRISA) paso=1;
        if (act.empuje>0) ardio=1;
        if (fase!=vuelo_ruta() || cuerpo!=act.cuerpo)
            printf("Fase %d, t %.1f, %s, altura %.3f km\n",vuelo_ruta(),pa.t,
                cuerpos[act.cuerpo].nombre,(len(act.r)-cuerpos[act.cuerpo].radio)/1000);
        assert(act.estado==S_VUELO && pa.t>=t);
        assert(act.cuerpo!=cuerpo || len(sub(act.r,r))<3000*(pa.t-t)+1);
    }
    const Cuerpo *c=cuerpos+act.cuerpo;
    Orbita o=orbita(c->mu,act.r,act.vel);
    double dm=m0-nave_masa(&act.v,NULL,NULL,NULL);
    printf("Final %s, Pe %.3f km, Ap %.3f km, gasto %.1f kg, tiempo %.1f s\n",
            c->nombre,(o.pe-c->radio)/1000,(o.ap-c->radio)/1000,dm*1000,pa.t-inicio);
    if (caso==IDA || caso==FLOTA) foto(caso==IDA?"sira20":"flota20");
    assert(act.cuerpo==destino && paso && ardio && dm>.001 && pa.t>inicio+100);
    assert(!vuelo_encuentro() && !act.nodo && !act.gas && !act.enlace);
    if (con_nave) {
        Barco *d=pa.flota;
        double dist=len(sub(act.r,d->r)),vel=len(sub(act.vel,d->vel));
        printf("Cita %.1f m, %.3f m/s\n",dist,vel);
        assert(fabs(dist-150)<5 && vel<.75);
        assert(fabs(o.a-orbita(c->mu,d->r,d->vel).a)<1);
    } else {
        double radio=c->radio+(destino==BRISA?100000:caso==ALTA?75000:caso==TACTIL?25000:caso==SOLO?120000:40000);
        assert(fabs(o.pe-radio)<3000 && fabs(o.ap-radio)<3000);
    }
}
int main(int argc,char **argv)
{
    if (!access("build/campana.sav",F_OK) || !access("build/libre.sav",F_OK) ||
        !access("build/mandos.sav",F_OK)) return 2;
    setbuf(stdout,NULL);
    mkdir("build",0777); mkdir("build/shots",0777);
    juego_iniciar(); host_sin_dibujo=1; cuadros(16);
    const char *casos[]={"ida","vuelta","flota","escalas","nix","alta","puente","tactil","bateria","solo"};
    int n=0;
    for (int i=0;i<LEN(casos);i++) if (argc==1 || !strcmp(argv[1],casos[i])) {
        printf("Ensayo %s\n",casos[i]);
        ensayar(i); n++;
    }
    if (!n) return 2;
    printf("OK %d ensayos de Sira\n",n);
    return 0;
}
