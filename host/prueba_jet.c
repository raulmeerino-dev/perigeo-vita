/* Enlazar con el juego de host. 'fotos' genera dos capturas de la simulación. */
#include "../src/juego.h"
#include "../src/avion.h"
#include "host.h"
#include <assert.h>
#include <sys/stat.h>

extern void host_limpia(void);
static void foto(Barco *b, double t, const char *ruta, float giro)
{
    Vista vi = {.giro = giro, .alza = .35, .dist = 12};
    host_limpia();
    escena_vuelo(b, t, &vi, 1);
    d2_fin();
    host_captura(ruta);
}

int main(int argc, char **argv)
{
    int fotos = argc > 1 && !strcmp(argv[1], "fotos");
    if (fotos) { mkdir("build", 0777); mkdir("build/shots", 0777); }
    juego_iniciar();
    Plano p; Pila pila; Barco b;
    avion_jet(&p);
    assert(plano_sano(&p) && !plano_aviso(&p));
    assert(pila_de_plano(&pila, &p));
    plano_de_pila(&p, &pila);
    double t = pa.t;
    barco_en_rampa(&b, &p, t);
    assert(avion_es(&b.v) && fabs(barco_altura(&b, t)) < .01);
    assert(fabs(dot(norm(b.r), qrot(b.q, v3(0,0,1)))) < .001);
    assert(dot(norm(b.r), qrot(b.q, v3(0,1,0))) > .999);
    assert(avion_trenes(&b.v)==2 && b.tripu==2);
    Etapa e[4];
    int n=etapas(&b.v,9.81,e,4);
    assert(n==1 && e[0].emp==0 && e[0].dv==0 && e[0].emp0>120 && e[0].t>700);
    assert(jet_empuje(1.225,0)==128 && jet_isp(1.225,0)==3050);
    assert(jet_empuje(.35,0)<jet_empuje(1.225,0));
    assert(jet_empuje(.35,1.3)>jet_empuje(.35,0));
    assert(jet_empuje(1.225,3.3)==0 && jet_isp(1.225,3.3)==0);
    assert(jet_empuje(0,0)==0 && jet_isp(0,0)==0);

    /* Sin aire ni empuje ni gasto, incluso con etapa activa y gas a fondo. */
    Barco vacio=b;
    barco_etapa(&vacio,t);
    vacio.estado=S_VUELO;
    vacio.gas=1;
    vacio.r=mul(norm(vacio.r),cuerpos[BRISA].radio+95000);
    double reserva=nave_masa(&vacio.v,NULL,NULL,NULL);
    assert(empuje_disponible(&vacio)==0);
    for (int j=0;j<20;j++) barco_paso(&vacio,t+j*.05,.05,v3(0,0,0));
    assert(vacio.empuje==0 && nave_masa(&vacio.v,NULL,NULL,NULL)==reserva);

    /* El tren y el ala son piezas distintas que se pueden quitar, intercambiar
       y reconstruir sin depender del nombre del plano. */
    Pila mod=pila;
    Plano q; Barco fijo;
    mod.h[3].lat[0]=mod.h[3].nlat[0]=0;
    plano_de_pila(&q,&mod); barco_en_rampa(&fijo,&q,t);
    assert(avion_es(&fijo.v) && plano_aviso(&q));
    mod.h[2].p=mod.h[4].p=P_S1;
    plano_de_pila(&q,&mod); barco_en_rampa(&fijo,&q,t);
    assert(!avion_es(&fijo.v) && !avion_trenes(&fijo.v));
    mod=pila; mod.h[3].lat[1]=P_TORRE+1; mod.h[3].nlat[1]=1;
    plano_de_pila(&q,&mod);
    assert(plano_sano(&q) && pila_de_plano(&mod,&q));
    assert(q.h[q.n-1].p==P_TORRE && q.h[q.n-1].ang==PASO_ANG/4);

    V3 v = v3(0,0,125);
    assert(avion_ala(v, 9000, .35).y > 0 && dot(avion_ala(v, 9000, .35), v) < 0);
    assert(len(avion_ala(v, 0, .35)) == 0);
    if (fotos) foto(&b, t, "build/shots/milano_pista.png", -2.35);
    double inicial = nave_masa(&b.v, NULL, NULL, NULL);
    barco_etapa(&b, t);
    b.gas = 1;
    for (int i = 0; i < 1080; i++) {
        barco_paso(&b, t, 1./60, v3(i >= 566 && i < 612 ? -.4 : 0, 0, 0));
        t += 1./60;
        if (i%60 == 59) printf("%d s  h=%.2f m  v=%.1f m/s  pitch=%.1f°  w=%.3f\n", (i+1)/60,
            barco_altura(&b, t), len(barco_vsup(&b)), asin(dot(norm(b.r), qrot(b.q, v3(0,0,1)))) * 180/M_PI, len(b.w));
        assert(b.estado == S_VUELO && b.v.n == p.n);
    }
    if (fotos) foto(&b, t, "build/shots/milano_vuelo.png", -.67);
    assert(barco_altura(&b, t) > 30 && len(barco_vsup(&b)) > 80);
    double final = nave_masa(&b.v, NULL, NULL, NULL);
    assert(final < inicial);
    b.gas = 0;
    barco_paso(&b, t, 1./30, v3(0,0,0));
    assert(b.empuje == 0 && nave_masa(&b.v, NULL, NULL, NULL) == final);
    printf("Milano OK, consumo %.1f kg\n", (inicial - final)*1000);
    /* Toma corta con motor cortado. El tren debe rodar y detenerse sin
       desprender piezas ni seguir desplazándose en el suelo. */
    barco_en_rampa(&b, &p, t);
    b.estado = S_VUELO;
    b.r = mad(b.r, norm(b.r), 1.5);
    b.vel = mad(b.vel, qrot(b.q, v3(0,0,1)), 52);
    for (int i = 0; i < 1800 && b.estado == S_VUELO; i++) {
        barco_paso(&b, t, 1./60, v3(0,0,0));
        t += 1./60;
    }
    assert(b.estado == S_POSADA && b.v.n == p.n && len(barco_vsup(&b)) < .1);
    assert(fabs(barco_altura(&b, t)) < .14);
    puts("Aterrizaje y frenada OK");
    return 0;
}
