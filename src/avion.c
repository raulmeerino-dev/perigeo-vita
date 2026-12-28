#include "avion.h"

void avion_plano(Plano *p)
{
    Pila f = {.nombre = "Vencejo X", .n = 4};
    f.h[0].p = P_NARIZ;
    f.h[1].p = P_GARZA;
    f.h[1].lat[1] = P_LINCE + 1; f.h[1].nlat[1] = 2;
    f.h[2].p = P_DELTA;
    f.h[2].lat[0] = P_AZOR + 1; f.h[2].nlat[0] = 2;
    f.h[3].p = P_YUNQUE;
    plano_de_pila(p, &f);
}

void avion_jet(Plano *p)
{
    Pila f = {.nombre = "Milano", .n = 6};
    f.h[0].p = P_NARIZ;
    f.h[1].p = P_GARZA;
    f.h[1].lat[0] = P_AZOR + 1; f.h[1].nlat[0] = 2;
    f.h[2].p = P_TREN;
    f.h[3].p = P_S3;
    f.h[3].lat[0] = P_ALA + 1; f.h[3].nlat[0] = 2;
    f.h[4].p = P_TREN;
    f.h[5].p = P_JET;
    plano_de_pila(p, &f);
}

/* Curvas de juego del turborreactor con tomas integradas. Menor caudal
   en altura, compresión dinámica en supersónico y pérdida de rendimiento
   por encima de Mach 2.8. No se quema combustible sin flujo de aire. */
double jet_empuje(double rho, double mach)
{
    if (rho<=.012 || mach>=3.2) return 0;
    double aire = sqrt(clampd(rho/1.225,0,1.25))*suave(.012,.065,rho);
    double velocidad = (1+.28*suave(.5,1.65,mach))*(1-suave(2.1,3.2,mach));
    return piezas[P_JET].empuje*aire*velocidad;
}
double jet_isp(double rho, double mach)
{
    if (rho<=.012 || mach>=3.2) return 0;
    return piezas[P_JET].isp0*(1-.38*suave(.55,2.8,mach));
}
int avion_trenes(const Nave *v)
{
    int n=0;
    for (int i=0;i<v->n;i++) if (v->h[i].p==P_TREN) {
        const Geo *g=nave_geo(v);
        if (g->cab[i]==g->cab[0]) n++;
    }
    return n;
}
V3 avion_contacto(const Inst *o, int rueda)
{
    V3 p = rueda<0 ? v3(3.9,0,-1.3) : v3(rueda?1.14:-1.14,-1.35,.225);
    return add(v3(o->x,o->y,o->z),rotz(p,o->a));
}

int avion_es(const Nave *v)
{
    if (avion_trenes(v)) return 1;
    for (int i = 0; i < v->n; i++) if (v->h[i].p == P_DELTA) {
        const Geo *g = nave_geo(v);
        if (g->cab[i] == g->cab[0]) return 1;
    }
    return 0;
}

const V3 avion_apoyo[5] = {
    {-1.16, -1.2, 1.1}, {1.16, -1.2, 1.1}, {0, -1.2, 4.3},
    {-4.1, 0, .56}, {4.1, 0, .56}
};

void avion_pista(Barco *b, V3 com)
{
    /* Pista de base_monta, rumbo este. Mismos ejes que la esfera de
       actitud, +x a babor, +y hacia arriba y +z hacia la nariz. */
    double r = cuerpos[BRISA].radio + BASE_H_M;
    V3 este = v3(-base_dir.y, base_dir.x, 0);
    V3 up = norm(add(mul(base_dir, r), add(mul(este, -840), v3(0, 0, 348))));
    V3 frente = norm(cross(v3(0, 0, 1), up));
    b->qf = qbase(cross(up, frente), up, frente);
    b->rf = add(mul(up, r + (avion_trenes(&b->v)?1.35:-avion_apoyo[0].y)), qrot(b->qf, v3(com.x, com.y, 0)));
}

V3 avion_ala(V3 v, double qd, double mach)
{
    /* Polar aproximada de ala delta de 18 m² con 4° de incidencia.
       La sustentación es perpendicular a la velocidad en todo alabeo. */
    if (qd <= 0 || dot(v,v) < .0001) return v3(0, 0, 0);
    V3 dir = norm(v), normal = cross(dir, v3(1, 0, 0));
    double alfa = atan2(-v.y, v.z) + .07;
    double perdida = suave(.26f, .66f, fabs(alfa));
    double cl = clampd(4 * alfa, -1.12, 1.12) * (1 - perdida) / sqrt(1 + .26 * mach * mach);
    double cd = .021 + .072 * cl * cl + .9 * dir.y * dir.y + .14 * dir.x * dir.x;
    return mul(sub(mul(normal, cl), mul(dir, cd)), qd * .018);
}

V3 avion_rodadura(V3 eje, V3 no, V3 vt, double fn, double limite, int frena)
{
    V3 lado = norm(cross(eje, no)), frente = cross(no, lado);
    double roz = (frena ? .28 : .016) * fn;
    double longitudinal = clampd(-dot(vt, frente) * limite, -roz, roz);
    double lateral = clampd(-dot(vt, lado) * limite, -.75 * fn, .75 * fn);
    return add(mul(frente, longitudinal), mul(lado, lateral));
}
