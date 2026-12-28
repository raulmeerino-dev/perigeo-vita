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

int avion_es(const Nave *v)
{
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
    b->rf = add(mul(up, r - avion_apoyo[0].y), qrot(b->qf, v3(com.x, com.y, 0)));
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
