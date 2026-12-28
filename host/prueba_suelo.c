#include "../src/ruta.h"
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
enum { BAJA, ALTA, VIAJE, SIN_PATAS, POCO_GAS, NIX, ESCALA, CANCELA, VIAJE_NIX, CORTAS, MARCA, MARCA_NIX, LEJANA, POLAR, MAPA, BASE, INCLINADA };
static void elegir(int i)
{
    pulsa(B_START); pulsa(B_TRI);
    while (i--) pulsa(B_ABA);
}
static double masa(void) { return nave_masa(&act.v,NULL,NULL,NULL); }
static void ensayo(int caso)
{
    int marcado=caso>=MARCA;
    int viaje=caso==LEJANA || caso==VIAJE || caso==ESCALA || caso==VIAJE_NIX;
    int destino=caso==INCLINADA || caso==MARCA_NIX || caso==NIX || caso==VIAJE_NIX?GUIJA:NACAR;
    en_vuelo=0; partida_nueva(0);
    pa.tec[1]=pa.tec[5]=pa.tec[7]=pa.tec[8]=1;
    pa.hechos[OP_INICIO]=pa.hechos[OP_INICIO+1]=1;
    Pila p; Plano q;
    assert(pila_de_plano(&p,pa.planos+2));
    p.n=6;
    if (caso==ESCALA) {
        p.h[6]=p.h[5]; p.h[5]=p.h[4]; memset(&p.h[4],0,sizeof p.h[4]); p.h[4].p=P_S2; p.n=7;
    }
    if (caso==CORTAS) {
        p.h[6]=p.h[5]; memset(&p.h[5],0,sizeof p.h[5]); p.h[5].p=P_S3; p.n=7;
    }
    if (caso==SIN_PATAS) p.h[4].lat[0]=p.h[4].nlat[0]=0;
    plano_de_pila(&q,&p); assert(plano_sano(&q));
    Barco b; barco_en_rampa(&b,&q,0);
    b.t0=0; b.estado=S_VUELO; b.solares=1;
    b.piloto[0]=1; pa.pil[0].estado=2;
    b.cuerpo=viaje?(caso==ESCALA?GUIJA:BRISA):destino;
    circular(&b,viaje?82000:caso==ALTA?120000:25000,caso==ALTA?1.7:0,caso==ALTA?27:0);
    if (caso==INCLINADA) circular(&b,75000,2.1,43);
    b.v.h[p.n-1].est|=E_ENC;
    if (caso==POCO_GAS) b.v.h[4].comb=.01;
    assert(barco_guardar_flota(&b)==0); pilotar_flota(0); cuadros(125);
    int directo=caso==LEJANA || caso==MARCA;
    V3 objetivo={0};
    if (marcado) {
        pulsa(B_TRI); cuadros(4);
        if (caso==MAPA) pulsa(B_SELECT); else toca(358,28);
        if (viaje) pulsa(B_R);
        double inicio=pa.t;
        int x=caso==MARCA_NIX?360:caso==POLAR?490:550;
        int y=caso==POLAR?85:caso==LEJANA?328:217;
        V3 r;
        if (caso==BASE) {
            assert(mapa_superficie(destino,x,y,&r));
            pa.puestos[0]=(Puesto){.suelo=a_fijo(destino,r,pa.t),.tipo=EX_LAB,.cuerpo=destino};
        }
        toca(x,y);
        assert(mapa_superficie(destino,x,y,&r));
        objetivo=a_fijo(destino,r,pa.t);
        if (caso==MARCA || caso==LEJANA) foto(caso==MARCA?"zona22":"viaje22");
        assert(pa.t==inicio);
        if (caso==LEJANA) toca(540,480);
        else if (caso==MARCA) pulsa(B_TRI);
        else toca(790,480);
        assert(len(sub(zona_lunar(&pa,destino),objetivo))<1e-6);
        if (caso==BASE) {
            en_vuelo=0;
            assert(partida_cargar(0));
            assert(len(sub(zona_lunar(&pa,destino),objetivo))<1e-6);
            strcpy(b.nombre,"Segunda nave");
            b.piloto[0]=2; pa.pil[1].estado=2;
            circular(&b,40000,1.25,8);
            int i=barco_guardar_flota(&b);
            assert(i>0);
            pilotar_flota(i); cuadros(125);
            pulsa(B_TRI);
        }
        if (caso==MAPA) {
            pulsa(B_SELECT); pulsa(B_CUAD); pulsa(B_CIRC);
            assert(len(sub(zona_lunar(&pa,destino),objetivo))<1e-6);
            pulsa(B_SELECT); pulsa(B_CUAD); pulsa(B_CRUZ);
            assert(len(zona_lunar(&pa,destino))==0);
            puts("OK cancelar y borrar en el mapa"); return;
        }
        if (!directo) pulsa(B_TRI);
    }
    double inicial=masa();
    Etapa e[4]; assert(etapas(&act.v,9.81,e,4));
    printf("Inicio %s, %.1f m/s disponibles, %s\n",cuerpos[act.cuerpo].nombre,e[0].dv,
           ruta_apoyos(&act)?"sin patas":"con patas");
    if (directo) {
        foto(caso==LEJANA?"confirma22":"bajar22");
        if (caso==LEJANA) toca(655,422); else pulsa(B_CRUZ);
    } else if (viaje) {
        elegir(6); pulsa(B_CRUZ); pulsa(B_CUAD);
        if (caso!=VIAJE_NIX) toca(250,220);
        toca(750,305); foto(caso==VIAJE_NIX?"viajenix21":caso==ESCALA?"escala21":"viajar21");
        toca(655,422);
    } else {
        elegir(3);
        if (caso==BAJA || caso==SIN_PATAS) foto(caso==BAJA?"bajada21":"patas21");
        pulsa(B_CRUZ);
    }
    if (caso==POCO_GAS || caso==SIN_PATAS || caso==CORTAS) {
        assert(!vuelo_ruta() && !act.nodo && !act.gas && !act.empuje && fabs(masa()-inicial)<1e-6);
        puts("OK descenso bloqueado"); return;
    }
    assert(vuelo_ruta());
    if (caso==CANCELA) {
        pulsa(B_CIRC); cuadros(30);
        assert(!vuelo_ruta() && !act.nodo && !act.gas && !act.empuje && fabs(masa()-inicial)<1e-6);
        puts("OK descenso cancelado antes del encendido");
        return;
    }
    int sitio=0,orbita_previa=0;
    double contacto=0;
    for (int i=0;i<110000 && vuelo_ruta();i++) {
        int f=vuelo_ruta();
        if (act.cuerpo==destino && f==R_BAJA) orbita_previa=1;
        if (f==R_FINAL && barco_altura(&act,pa.t)<250 && !sitio) {
            sitio=1; if (caso==BAJA || caso==VIAJE) foto(caso==BAJA?"descenso21":"final21");
        }
        if (marcado && f==R_FINAL && sitio==1) {
            sitio=2; if (caso==MARCA) foto("ajuste22");
        }
        if (f==R_FINAL && barco_altura(&act,pa.t)>.3) contacto=len(barco_vsup(&act));
        if (caso==ALTA) host_cuadro(1.f/30); else cuadros(1);
        if (vuelo_ruta()!=f) printf("Fase %d en %s t %.1f h %.2f v %.2f\n",
            vuelo_ruta(),cuerpos[act.cuerpo].nombre,pa.t,barco_altura(&act,pa.t),len(barco_vsup(&act)));
    }
    printf("Final %d, h %.3f, v %.2f, %d apoyos, gas %.2f, gastado %.1f kg\n",
        act.estado,barco_altura(&act,pa.t),contacto,barco_apoyos(&act,pa.t),act.gas,(inicial-masa())*1000);
    cuadros(100);
    if (marcado) {
        char nombre[24]; snprintf(nombre,sizeof nombre,"llegada22_%d",caso); foto(nombre);
    } else foto(caso==BAJA?"suelo21":caso==ALTA?"noche21":caso==ESCALA?"escalasuelo21":caso==NIX?"nix21":caso==VIAJE_NIX?"suelo_nix21":"sira21");
    if (marcado) {
        double error=len(sub(objetivo,a_fijo(act.cuerpo,norm(act.r),pa.t)))*cuerpos[destino].radio;
        printf("Distancia al punto elegido %.2f m\n",error);
        assert(error<80);
        if (caso==BASE) assert(error>10);
    }
    assert(orbita_previa && sitio && act.estado==S_POSADA && act.cuerpo==destino);
    assert(act.patas && barco_apoyos(&act,pa.t)>=3 && contacto<2.6);
    assert(!act.gas && !act.nodo && !vuelo_ruta() && act.piloto[0]==(caso==BASE?2:1) && masa()<inicial-.001);
    if (destino==NACAR) assert(pa.logros&(1u<<FARO_SIRA));
    else assert(!(pa.logros&(1u<<FARO_SIRA)));
    if (caso!=BAJA && caso!=VIAJE) return;
    if (caso==VIAJE) {
        char msg[160];
        assert(experimentar(&act,pa.t,piezas[P_TERMO].exp-1,msg,sizeof msg));
        printf("%s\n",msg);
        assert(!(pa.logros&(1u<<FARO_DATOS_SIRA)));
    }
    double antes=masa();
    elegir(5); foto(caso==BAJA?"subir21":"despegar21"); pulsa(B_CRUZ);
    assert(vuelo_ruta());
    for (int i=0;i<40000 && vuelo_ruta();i++) cuadros(1);
    Orbita o=orbita(cuerpos[NACAR].mu,act.r,act.vel);
    printf("Tras despegue, Pe %.0f Ap %.0f, gastado %.1f kg\n",
           o.pe-cuerpos[NACAR].radio,o.ap-cuerpos[NACAR].radio,(antes-masa())*1000);
    foto(caso==BAJA?"orbita21":"salida21");
    assert(act.estado==S_VUELO && !act.patas && !act.gas && !act.nodo && !vuelo_ruta());
    assert(act.cuerpo==NACAR && o.pe>cuerpos[NACAR].radio+21000 && o.ap<cuerpos[NACAR].radio+27000);
    assert(masa()<antes-.001);
    if (caso!=VIAJE) return;
    cuadros(100);
    elegir(5); foto("volver21"); pulsa(B_CRUZ);
    assert(vuelo_ruta());
    int anterior=0;
    for (int i=0;i<85000 && vuelo_ruta();i++) {
        if (anterior!=vuelo_ruta()) {
            anterior=vuelo_ruta();
            printf("Vuelta %d en %s t %.1f h %.1f v %.2f\n",anterior,cuerpos[act.cuerpo].nombre,
                   pa.t,barco_altura(&act,pa.t),len(barco_vsup(&act)));
        }
        cuadros(1);
    }
    foto("talos21");
    assert(anterior==R_PARA && act.cuerpo==BRISA && act.estado==S_POSADA && act.piloto[0]==1);
    assert(!(pa.logros&(1u<<FARO_DATOS_SIRA)));
    pulsa(B_CIRC); pulsa(B_CRUZ); cuadros(70);
    assert(pa.logros&(1u<<FARO_DATOS_SIRA));
    assert(pa.pil[0].estado==1 && informe.ciencia>0);
    puts("OK regreso de Sira con cápsula, piloto y ciencia");
    faros_abrir(0); cuadros(4); pulsa(B_R);
    toca(160,330); cuadros(110); foto("hito21");
    double fondos=pa.fondos; float ciencia=pa.ciencia;
    pulsa(B_CRUZ); pulsa(B_CRUZ);
    assert((pa.cobrados&(1u<<FARO_DATOS_SIRA)) && pa.fondos==fondos+23000 && pa.ciencia==ciencia+45);
    puts("OK recompensa de Sira una sola vez");
}
int main(int argc,char **argv)
{
    if (!access("build/campana.sav",F_OK) || !access("build/libre.sav",F_OK) ||
        !access("build/mandos.sav",F_OK)) return 2;
    setbuf(stdout,NULL);
    mkdir("build",0777); mkdir("build/shots",0777);
    juego_iniciar(); host_sin_dibujo=1; cuadros(16);
    const char *casos[]={"baja","alta","viaje","patas","gas","nix","escala","cancela","viajenix","cortas","marca","marcanix","lejana","polar","mapa","base","inclinada"};
    int n=0;
    for (int i=0;i<LEN(casos);i++) if (argc==1 || !strcmp(argv[1],casos[i])) {
        printf("Ensayo %s\n",casos[i]);
        ensayo(i); n++;
    }
    if (!n) return 2;
    printf("OK %d ensayos de descenso\n",n);
    return 0;
}
