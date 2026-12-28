#include "../src/operaciones.h"
/* Gestos de la pantalla frontal en una partida desechable. */
#include "../src/juego.h"
#include "host.h"
#include "plataforma.h"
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
    partida_nueva(0); assert(pa.nplanos>=8);
    for (int i=4;i<8;i++) {
        const char *f=plano_aviso(pa.planos+i);
        printf("%s %s\n",pa.planos[i].nombre,f?f:"OK");
        assert(plano_sano(pa.planos+i) && !f);
    }
    ir_a(PT_BASE); cuadros(18); foto("centro");
    op_abrir(0); cuadros(18); foto("operaciones");

    assert(lanzar(pa.planos+4)); cuadros(18); pulsa(B_CRUZ);
    for (int i=0;i<1800 && barco_altura(&act,pa.t)<5500;i++) cuadros(1);
    printf("Vigía %.1f m\n",barco_altura(&act,pa.t));
    foto("vigia"); pulsa(B_CIRC); foto("acciones13"); pulsa(B_CRUZ);
    assert(op_en_curso()); cuadros(21); foto("intel"); cuadros(40);
    assert(op_actual()==1 && pa.ciencia>=8);
    en_vuelo=0; ir_a(PT_OPERACIONES); cuadros(112);
    pulsa(B_CRUZ); cuadros(22); assert(pantalla==PT_INVESTIGA);
    foto("proyectos"); float saldoCiencia=pa.ciencia;
    pulsa(B_CRUZ); cuadros(10); pulsa(B_CRUZ); cuadros(35);
    assert(pa.tec[2] && pa.ciencia==saldoCiencia-tecs[2].coste);
    pulsa(B_CRUZ); op_abrir(0); cuadros(25);
    pulsa(B_R); foto("arsenal"); int saldo=pa.fondos; pulsa(B_CUAD);
    assert(pa.fondos==saldo); pulsa(B_CUAD); cuadros(24); foto("silo");
    for (int i=0;i<1800 && op_actual()==1;i++) cuadros(1);
    foto("fuego"); cuadros(6); foto("onda"); cuadros(26); printf("Silo %.1f s, frente %d\n",pa.t,op_actual());
    assert(op_actual()==2 && pa.fondos==saldo-1200+4600);
    assert(partida_cargar(0) && op_actual()==2 && pa.tec[2]);
    partida_nueva(1); Barco b; V3 r,v;
    for (int id=0;id<8;id++) {
        assert(op_actual()==id);
        barco_en_rampa(&b,pa.planos+6,pa.t);
        b.estado=S_VUELO; b.t0=0; b.energia=60; b.cuerpo=id>=6?GUIJA:BRISA;
        assert(op_contacto(id,pa.t,&r,&v)); b.r=mad(r,norm(r),6500); b.vel=v;
        if (id==4 || id==5) {
            b.vel=mad(v,norm(r),400); assert(!op_empezar(&b,0)); b.vel=v;
        }
        float ciencia=pa.ciencia; double fondos=pa.fondos;
        assert(op_empezar(&b,id==5) && !op_empezar(&b,0));
        for (int j=0;j<8000 && op_en_curso();j++) {
            pa.t+=.05; op_contacto(id,pa.t,&r,&v); b.r=mad(r,norm(r),6500); b.vel=v;
            op_avanza(&b,pa.t);
        }
        printf("Orden %d t=%.1f, frente %d\n",id,pa.t,op_actual());
        assert(op_actual()==id+1 && !op_avanza(&b,pa.t));
        if (id==4) assert(pa.ciencia-ciencia==85);
        if (id==5) assert(pa.fondos-fondos==41000);
    }
    cuadros(108);
    Plano propia=plataforma_prueba();
    barco_en_rampa(&b,&propia,pa.t);
    b.solares=1;
    b.estado=S_VUELO; b.t0=0; b.energia=120;
    op_contacto(9,pa.t,&r,&v);
    /* Vista oblicua para comprobar que la lente centra un contacto en 3D. */
    b.r=mad(r,norm(add(v3(0,0,1),mad(mul(norm(v),.45),norm(r),.28))),1500); b.vel=v;
    assert(barco_guardar_flota(&b)==0); toca(122,204); pulsa(B_CRUZ); foto("bastion");
    assert(partida_cargar(1)); pulsa(B_TRI); cuadros(18); assert(en_vuelo);
    cuadros(122); foto("estacion"); float m=nave_masa(&act.v,NULL,NULL,NULL);
    op_ciclar(&act); V3 d;
    assert(op_rumbo(&act,pa.t,&d) && dot(norm(d),barco_objetivo(&act,pa.t,SAS_OBJ))>.999);
    assert(op_empezar(&act,0)); cuadros(6); foto("salva");
    pulsa(B_TRI); cuadros(5); foto("intercepcion"); pulsa(B_TRI);
    pulsa(B_SELECT); assert(op_remoto());
    Q orientacion=act.q;
    en.lx=.6f; cuadros(4); foto("telecontrol"); en.lx=0;
    assert(len(sub(qrot(act.q,v3(0,0,1)),qrot(orientacion,v3(0,0,1))))<.005);
    V3 f0,d0,u0,f1,d1,u1; float lejos,cerca;
    assert(op_camara(&act,&f0,&d0,&u0,&lejos));
    en.rx=.84f; en.ry=-.5f;
    assert(op_camara(&act,&f1,&d1,&u1,&cerca) && cerca<lejos && dot(d0,d1)<.7);
    foto("lateral"); en.rx=en.ry=0;
    assert(op_camara(&act,&f1,&d1,&u1,&cerca) && cerca==lejos);
    float potencia=act.gas;
    pulsa(B_R); assert(op_zoom()==4);
    toca(920,407); assert(op_zoom()==16);
    pulsa(B_R); assert(op_zoom()==64 && potencia==act.gas);
    assert(op_camara(&act,&f1,&d1,&u1,&cerca));
    op_contacto(9,pa.t,&r,&v); assert(dot(norm(sub(r,mad(f1,d1,-cerca))),d1)>.999999);
    foto("optica");
    en.rx=1; foto("flecha"); en.rx=0;
    pulsa(B_L); assert(op_zoom()==16);
    toca(835,406); assert(op_zoom()==1 && potencia==act.gas);
    pulsa(B_CIRC); assert(!op_remoto());
    toca(834,221); assert(op_remoto());
    dedo(544,246); cuadros(3); suelta(); foto("enlace");
    for (int j=0;j<600 && op_en_curso();j++) cuadros(1);
    assert(!op_en_curso() && op_remoto()); foto("orbital"); cuadros(5); foto("fragmentos"); cuadros(35); assert(!op_remoto());
    assert(nave_masa(&act.v,NULL,NULL,NULL)<m && !op_en_curso());
    assert(partida_cargar(1) && pa.flota[0].usada);
    int usados=0;
    for (int i=0;i<pa.flota[0].v.n;i++) {
        Hueco *h=pa.flota[0].v.h+i;
        if (h->p==P_AZOR && (h->est&E_USADO)) usados++;
    }
    assert(usados==1 && (pa.fase_ayuda&(1<<25)));
    /* Una suelta libre desde órbita circular no puede bajar a la base por arte de magia. */
    partida_nueva(1); pa.hechos[OP_INICIO]=1;
    barco_en_rampa(&b,pa.planos+6,pa.t); b.estado=S_VUELO; b.t0=0;
    op_contacto(1,pa.t,&r,&v); b.r=mul(norm(r),cuerpos[BRISA].radio+70000);
    b.vel=mul(norm(v),sqrt(cuerpos[BRISA].mu/len(b.r)));
    V3 sitio; double demora;
    assert(op_prever_caida(&b,pa.t,&sitio,&demora)==-1);
    assert(op_empezar(&b,1));
    pa.t+=181; op_avanza(&b,pa.t);
    assert(!op_en_curso() && op_actual()==1 && !op_empezar(&b,0));
    en_vuelo=0; partida_nueva(0); pa.hechos[OP_TEC]=1;
    ir_a(PT_OPERACIONES); cuadros(110); pulsa(B_L); toca(122,323); foto("patrullas");
    V3 antes,despues;
    for (int i=12;i<=13;i++) {
        int c=i==12?BRISA:GUIJA;
        assert(op_contacto(i,0,&r,&v)); antes=a_fijo(c,r,0);
        assert(op_contacto(i,40,&r,&v)); despues=a_fijo(c,r,40);
        assert(len(sub(antes,despues))>100);
    }
    saldo=pa.fondos; pulsa(B_CUAD); pulsa(B_CUAD);
    for (int j=0;j<1800 && pa.t<11;j++) cuadros(1);
    en.lx=.35; cuadros(3); foto("duna"); en.lx=0;
    for (int j=0;j<1600 && !(pa.fase_ayuda&(1<<28));j++) cuadros(1);
    foto("impacto"); cuadros(4); foto("chispa"); cuadros(4); foto("polvo");
    assert(pa.fase_ayuda&(1<<28)); cuadros(16); foto("crater"); cuadros(19);
    assert(partida_cargar(0) && pa.fondos==saldo-1200+5200 && pa.ciencia==12);
    assert(pa.nhuellas==1 && relieve_impacto(BRISA,pa.huella[0].centro,NULL,NULL)<-3);
    pulsa(B_CUAD); pulsa(B_CUAD); cuadros(8); assert(pa.fondos==saldo+4000);
    cuadros(60); pulsa(B_SELECT); foto("mareas");
    pulsa(B_CRUZ); assert(partida_cargar(0) && pa.contacto_extra==7);
    for (int i=14;i<16;i++) {
        assert(op_contacto(i,pa.t,&r,&v));
        printf("Mar %d h=%.1f\n",i,altura(BRISA,a_fijo(BRISA,norm(r),pa.t)));
        assert(es_agua(BRISA,a_fijo(BRISA,norm(r),pa.t)));
    }
    saldo=pa.fondos; pulsa(B_CUAD); pulsa(B_CUAD);
    for (int j=0;j<2100 && !(pa.bajas_extra&1u);j++) cuadros(1);
    foto("salitre"); cuadros(96);
    assert(partida_cargar(0) && pa.nhuellas==1 && pa.fondos==saldo-1200+6800);
    assert(!pa.contacto_extra && pa.bajas_extra==1 && (pa.fase_ayuda&(1u<<28)));
    toca(822,69); toca(122,323); foto("legado");
    assert(op_actual()==0);
    /* Los siete contactos extra se pueden resolver sin avanzar Nimbo.
       Las lecturas fuera de rango conservan una selección segura. */
    pa.contacto_extra=255;
    barco_en_rampa(&b,pa.planos+6,pa.t);
    assert(op_accion(&b,0) && !strcmp(op_accion(&b,0),"Reconocer con Lince"));
    for (int i=0;i<OP_NTEC;i++) pa.hechos[OP_TEC+i]=1;
    const int mundos[]={BRISA,GUIJA,NACAR,CENIZA,COBALTO,VENDAVAL};
    for (int id=15;id<=20;id++) {
        pa.contacto_extra=id-7;
        barco_en_rampa(&b,pa.planos+6,pa.t);
        b.t0=0; b.estado=S_VUELO; b.energia=60; b.cuerpo=mundos[id-15];
        assert(op_contacto(id,pa.t,&r,&v)); b.r=mad(r,norm(r),6500); b.vel=v;
        saldo=pa.fondos;
        assert(op_empezar(&b,id==20));
        for (int j=0;j<3700 && op_en_curso();j++) {
            pa.t+=.05; op_contacto(id,pa.t,&r,&v);
            b.r=mad(r,norm(r),6500); b.vel=v;
            op_avanza(&b,pa.t);
        }
        assert(!op_en_curso() && !pa.contacto_extra && op_actual()==0);
        assert(pa.fondos>saldo && pa.bajas_extra==(1u<<(id-13))-1);
        if (id==20) assert(pa.fondos==saldo+105000);
    }
    assert(partida_guardar() && partida_cargar(0) && pa.bajas_extra==127);
    partida_nueva(1); avisos_fuera(); pa.contacto_extra=7;
    barco_en_rampa(&b,pa.planos+6,pa.t);
    b.t0=0; b.estado=S_VUELO; b.energia=60;
    b.piloto[0]=1; pa.pil[0].estado=2;
    op_contacto(14,pa.t,&r,&v); b.r=mad(r,norm(r),1850); b.vel=v;
    Barco copia=b;
    int prevision=op_prever_caida(&b,pa.t,&sitio,&demora);
    assert(prevision>0 && demora>2 && demora<60 && len(sub(sitio,r))<250);
    assert(!memcmp(&copia,&b,sizeof b));
    assert(barco_guardar_flota(&b)==0); pilotar_flota(0); cuadros(25); foto("visor");
    assert(op_empezar(&act,1)); cuadros(3); foto("descenso"); pulsa(B_SELECT);
    assert(op_remoto()); cuadros(60); foto("caida");
    for (int j=0;j<800 && op_en_curso() && pa.t<demora-.7;j++) cuadros(1);
    foto("cubierta");
    for (int j=0;j<800 && op_en_curso();j++) cuadros(1);
    assert(!op_en_curso() && pa.bajas_extra==1);
    puts("OK: campaña, ciencia, silo, abordajes, Nix, mar, espacio profundo, plataforma y caída libre");
    return 0;
}
