/* Probar con tools/referencia_vuelo.py --comparar. No requiere la interfaz. */
#include "../src/nave.h"
#include "pila.h"

int main(void)
{
    mundo_iniciar();
    if (fabs(cuerpos[LUMBRE].g-274.0)>1e-8 || fabs(cuerpos[GUIJA].g-1.624)>1e-8) return 1;
    for (int i=1;i<NCUERPOS;i++) {
        V3 r0,v0,r1,v1;
        cuerpo_estado(i,0,&r0,&v0);
        cuerpo_estado(i,2*M_PI/cuerpos[i].n,&r1,&v1);
        if (len(sub(r0,r1))>.01 || len(sub(v0,v1))>.001) return 1;
    }
    for (int pct=0; pct<=100; pct+=5) {
        Pila prueba={.n=3,.h={{.p=P_GARZA},{.p=P_SEPS},{.p=P_S1}}};
        prueba.h[1].sep=sep_ajuste(pct);
        Barco x={.estado=S_VUELO,.q={1,0,0,0}};
        nave_de_plano(&x.v,&prueba);
        neventos=0;
        double rel=sep_velocidad(&x.v,1);
        barco_separar(&x,1,0);
        if (neventos!=1 || fabs(x.vel.z-eventos[0].vel.z-rel)>1e-6 || fabs(x.vel.z-2.4/.9*pct/100.)>1e-5 ||
            fabs(.9*x.vel.z+1.17*eventos[0].vel.z)>1e-5) return 1;
    }
    double mu = cuerpos[BRISA].mu;
    V3 p = v3(480000, 0, 0), q, u;
    double vc = sqrt(mu / len(p));
    V3 v = v3(0, .8*vc, .6*vc);
    Orbita oc = orbita(mu,p,v);
    kepler(mu,p,v,oc.per,&q,&u);
    if (len(sub(q,p)) > .01 || len(sub(u,v)) > .001) return 1;
    double rp = 465000, ra = 610000;
    double vp = sqrt(mu * (2/rp - 2/(rp+ra)));
    p = v3(rp,0,0);
    v = v3(0,0,vp);
    Orbita oe = orbita(mu,p,v);
    kepler(mu,p,v,oe.per/2,&q,&u);
    if (fabs(len(q)-ra) > .01 || fabs(oe.pe-rp) > .01) return 1;
    Pila plano = {.n=3, .h={{.p=P_GARZA},{.p=P_S1},{.p=P_YUNQUE}}};
    Nave nave;
    Etapa etapa;
    nave_de_plano(&nave, &plano);
    if (etapas(&nave, 9.81, &etapa, 1) != 1) return 1;
    Barco b = {.estado=S_VUELO, .q={1,0,0,0}, .vel={0,0,1700}};
    b.v.n=3;
    b.v.h[0].p=P_GARZA;
    for (int i=0;i<3;i++) { b.v.h[i].num=1; if (i) { b.v.h[i].padre=i-1; b.v.h[i].como=J_DEBAJO; } }
    b.v.h[1].p=P_SEPS;
    b.v.h[2].p=P_S1;
    b.v.h[2].comb=.13f;
    neventos=0;
    barco_separar(&b,1,0);
    if (b.v.n!=1 || neventos!=1 || eventos[0].tipo!=EV_SEPARA || eventos[0].v.n!=2) return 1; /* se va de una pieza */
    printf("{\n");
    printf("\"mu_brisa_m3_s2\":%.16g,\n",mu);
    printf("\"circular_80km_velocidad_m_s\":%.16g,\n",len(v3(0,.8*vc,.6*vc)));
    printf("\"circular_80km_periodo_s\":%.16g,\n",oc.per);
    printf("\"circular_80km_escape_m_s\":%.16g,\n",sqrt(2*mu/480000));
    printf("\"elipse_65_210km_periapsis_m_s\":%.16g,\n",oe.h/oe.pe);
    printf("\"elipse_65_210km_apoapsis_m_s\":%.16g,\n",len(u));
    printf("\"elipse_65_210km_medio_periodo_s\":%.16g,\n",oe.per/2);
    printf("\"yunque_delta_v_m_s\":%.16g,\n",etapa.dv);
    printf("\"yunque_duracion_s\":%.16g,\n",etapa.t);
    printf("\"separacion_900kg_m_s\":%.16g,\n",b.vel.z);
    printf("\"separacion_300kg_m_s\":%.16g\n",eventos[0].vel.z);
    puts("}");
    return 0;
}
