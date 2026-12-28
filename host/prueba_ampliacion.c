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

#include <stddef.h>
static void formato_anterior(const char *nombre,int rapido,int v)
{
    static unsigned char buf[sizeof(Instante)+8];
    int n=plat_cargar(nombre,buf,sizeof buf);
    int base=v==21?offsetof(Partida,baliza):offsetof(Partida,huella),dif=sizeof(Partida)-base;
    assert(n==(int)(rapido?sizeof(Instante):sizeof(Partida))+8);
    if (rapido) memmove(buf+base,buf+base+dif,n-8-base-dif);
    n-=dif;
    u32 firma=(v==21?0x56524730u:0x55524730u)+base;
    memcpy(buf,&firma,4);
    u32 crc=~0u;
    for (int i=0;i<n-8;i++) { crc^=buf[i]; for (int k=0;k<8;k++) crc=crc>>1^(0xedb88320u&(0u-(crc&1))); }
    memcpy(buf+n-4,&crc,4); crc=~crc; memcpy(buf+n-8,&crc,4);
    assert(plat_guardar(nombre,buf,n));
}
int main(void)
{
    if (!access("build/campana.sav",F_OK) || !access("build/salto_c.sav",F_OK)) return 2;
    setbuf(stdout,NULL);
    mkdir("build",0777); mkdir("build/shots",0777);
    juego_iniciar(); host_sin_dibujo=1; cuadros(16); partida_nueva(0);
    pa.t=222; pa.fondos=80000;
    static Instante i;
    i.p=pa; barco_en_rampa(&i.nave,pa.planos+1,pa.t);
    assert(partida_guardar() && rapido_escribe(&i));
    formato_anterior("campana.sav",0,16); formato_anterior("salto_c.sav",1,16);
    assert(partida_cargar(0) && pa.t==222 && pa.nhuellas==0);
    assert(rapido_lee(&i) && i.p.t==222 && !i.p.taller && i.nave.v.n);
    assert(partida_guardar() && rapido_escribe(&i));
    formato_anterior("campana.sav",0,21); formato_anterior("salto_c.sav",1,21);
    assert(partida_cargar(0) && pa.t==222 && !len(pa.baliza[0]));
    assert(rapido_lee(&i) && i.p.t==222 && i.nave.v.n && !len(i.p.baliza[1]));
    i.p.baliza[0]=v3(1,0,0); i.p.baliza[1]=v3(0,0,1);
    assert(rapido_escribe(&i) && rapido_lee(&i));
    assert(i.p.baliza[0].x==1 && i.p.baliza[1].z==1);
    puts("OK migración 0.21 y marcas en guardado rápido");
    assert(pa.nplanos>=10);
    for (int j=8;j<10;j++) {
        const Plano *q=pa.planos+j; Nave v; nave_de_plano(&v,q);
        Etapa e[10]; int net=etapas(&v,9.81,e,10); double dv=0;
        for (int k=0;k<net;k++) dv+=e[k].dv;
        printf("Plano %s, delta-v %.1f, %s\n",q->nombre,dv,plano_aviso(q)?plano_aviso(q):"OK");
        assert(net && !plano_aviso(q));
    }
    int antes=coste_lanzamiento(pa.planos+2);
    ir_a(PT_FAROS); cuadros(25); pulsa(B_R); foto("exploracion");
    toca(170,422); foto("obra"); pulsa(B_CRUZ); pulsa(B_CRUZ);
    assert(pa.taller==1 && pa.fondos==74400);
    toca(170,468); pulsa(B_CRUZ); pulsa(B_CRUZ);
    assert(pa.rampa==1 && partida_cargar(0) && pa.taller==1 && pa.rampa==1);
    assert(coste_lanzamiento(pa.planos+2)<antes);
    V3 n=norm(v3(1,.125,.35)),r=a_inercial(GUIJA,n,pa.t);
    double h=suelo(GUIJA,n);
    for (int j=0;j<3;j++) marcar_impacto(GUIJA,r,pa.t);
    float lava=0;
    assert(pa.nhuellas==1 && suelo(GUIJA,n)<h-5);
    relieve_impacto(GUIJA,n,NULL,&lava); assert(lava>.9f);
    assert(partida_guardar() && partida_cargar(0) && pa.huella[0].impactos==3);
    pulsa(B_CIRC); cuadros(20);
    Barco b; barco_en_rampa(&b,pa.planos+2,pa.t);
    b.t0=0; b.estado=S_VUELO; b.energia=100;
    b.r=mul(base_dir,cuerpos[BRISA].radio+82000);
    b.vel=mul(norm(cross(v3(0,0,1),b.r)),sqrt(cuerpos[BRISA].mu/len(b.r)));
    assert(barco_guardar_flota(&b)==0); pilotar_flota(0); cuadros(110);
    pulsa(B_CIRC); pulsa(B_TRI); cuadros(5); foto("grupos");
    assert(pa.configurado && pa.grupo[0]);
    double t0=pa.t;
    toca(390,269); assert(pa.grupo[0]&8);
    cuadros(8); assert(pa.t==t0);
    toca(469,445); cuadros(5);
    assert(act.patas && act.solares && act.sas==SAS_PRO && !act.gas);
    assert(partida_cargar(0) && (pa.grupo[0]&8));
    puts("OK migración v5, ampliaciones, relieve, grupos y guardado");
    return 0;
}
