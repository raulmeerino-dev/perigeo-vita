#include "../src/juego.h"
#include "../src/avion.h"
#include "../src/escolta.h"
#include <assert.h>

int main(void)
{
    juego_iniciar();
    Plano plano; Barco lider;
    avion_plano(&plano);
    strcpy(plano.nombre, "Milano");
    plano.h[4].p = P_BARO;
    double t = pa.t;
    barco_en_rampa(&lider, &plano, t);
    escolta_iniciar(&lider, t);
    assert(escolta_ver(0) && escolta_ver(1) && !escolta_ver(2));
    assert(escolta_ver(0)->v.h[4].p == P_BARO);
    assert(len(sub(escolta_ver(0)->r, escolta_ver(1)->r)) > 20);
    barco_etapa(&lider, t);
    lider.gas = 1;
    int antes = neventos;
    for (int j = 0; j < 360; j++) {
        double h = 1./30;
        barco_paso(&lider,t,h,v3(j >= 180 && j < 203 ? -.4 : 0, 0, 0));
        escolta_paso(&lider,t,h);
        t += h;
        assert(escolta_ver(0) && escolta_ver(1) && neventos == antes);
    }
    for (int i = 0; i < 2; i++) {
        const Barco *b = escolta_ver(i);
        double d = len(sub(b->r, lider.r));
        printf("Escolta %d  h=%.1f m  distancia %.1f m  reserva %.2f t\n",
               i+2, barco_altura(b,t), d, b->v.h[2].comb);
        assert(d > 9 && d < 50 && barco_altura(b,t) > 40);
        assert(b->empuje > 0 && b->v.h[2].comb < 3.1);
    }
    escolta_fin();
    assert(!escolta_ver(0) && !escolta_ver(1));
    return 0;
}
