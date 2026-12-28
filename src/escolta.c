#include "escolta.h"
#include "avion.h"

/* Modelo reducido: cada punto conserva su posición, velocidad, actitud,
   empuje y combustible. Se omiten el giro por inercia, las averías por
   pieza y los contactos entre aviones. No produce eventos del jugador. */
typedef struct {
    Barco b;
    double masa, ancho, sustentacion, tren;
} Punto;
static Punto ala[2];

const Barco *escolta_ver(int i)
{
    return i >= 0 && i < 2 && ala[i].b.usada ? &ala[i].b : NULL;
}

void escolta_soltar(int i,int grupo,int energia,V3 *r,V3 *v)
{
    if (!escolta_ver(i)) return;
    Punto *p=ala+i;
    if (grupo<0 || grupo>=p->b.v.n || p->b.v.h[grupo].p!=P_AZOR ||
        (p->b.v.h[grupo].est&E_USADO) || p->b.energia<energia) return;
    barco_soltar_azor(&p->b,grupo,r,v);
    p->b.energia-=energia;
    p->masa=nave_inercia(&p->b.v,NULL,NULL);
}

void escolta_fin(void) { memset(ala, 0, sizeof ala); }

static V3 puesto(int i) { return v3((i ? -1 : 1)*ala[i].ancho, 0, -16); }

void escolta_iniciar(const Barco *lider, double t)
{
    escolta_fin();
    if (!lider || lider->cuerpo != BRISA || lider->estado != S_POSADA ||
        lider->t0 >= 0 || !avion_es(&lider->v)) return;
    for (int i = 0; i < 2; i++) {
        Punto *p = &ala[i]; Barco *b = &p->b;
        *b = *lider;
        memset(b->piloto, 0, sizeof b->piloto);
        b->usada = 1;
        snprintf(b->nombre, sizeof b->nombre, "Escolta %d", i+2);
        p->masa = nave_inercia(&b->v, NULL, NULL);
        p->ancho = fmax(11, nave_ancho(&b->v)+2);
        const Geo *g=nave_geo(&b->v);
        p->tren=1.2;
        for (int k=0;k<b->v.n;k++) {
            int z=b->v.h[k].p;
            if (z==P_ALA || z==P_DELTA) p->sustentacion+=(z==P_ALA?.5:1)*g->cop[k];
            if (z==P_TREN) p->tren=1.35;
        }
        b->rf = mul(norm(add(b->rf, qrot(b->qf, puesto(i)))), len(b->rf));
        barco_posado(b,t);
    }
}

static void avanza(Punto *p, const Barco *lider, V3 objetivo, double t, double h)
{
    Barco *b = &p->b;
    if (b->estado == S_POSADA) {
        barco_posado(b,t);
        if (lider->estado == S_POSADA) { barco_posado(b,t+h); return; }
        b->estado = S_VUELO;
        b->t0 = t;
    }
    const Cuerpo *c = &cuerpos[BRISA];
    V3 arriba = norm(b->r), vs = barco_vsup(b);
    double r = len(b->r), alt = r - c->radio, rho = densidad(BRISA,alt);
    double v = len(vs), qd = .5 * rho * v * v;
    b->qdin = qd; b->mach = v / 340;

    /* Correcciones pequeñas respecto del rumbo del líder. La separación
       se recupera con potencia y mando, sin fijar la posición en vuelo. */
    V3 err = sub(objetivo, b->r), dv = sub(lider->vel, b->vel);
    V3 local = qrot(qconj(lider->q), mad(dv, err, .45));
    double k = 1 / fmax(80,v);
    Q mando = qnorm((Q){1, clampd(-.5*k*local.y, -.06, .06),
                         clampd(.8*k*local.x, -.14, .14), 0});
    Q deseada = qmul(lider->q, mando);
    Q giro = qmul(qconj(b->q), deseada);
    V3 eje = v3(giro.x, giro.y, giro.z);
    if (len(eje) > .65*h)
        b->q = qnorm(qmul(b->q,qaxis(norm(eje), (giro.w<0 ? -1.3 : 1.3)*h)));
    else b->q = deseada;

    const Geo *g = nave_geo(&b->v);
    double m = p->masa;
    b->gas = lider->gas > 0 ? clampd(lider->gas + .028 * local.z, 0, 1) : 0;
    b->empuje = 0;
    for (int i = 0; i < b->v.n; i++) {
        Hueco *x = &b->v.h[i];
        const Pieza *motor = &piezas[x->p];
        if (motor->empuje <= 0 || !es_motor_activo(&b->v, i)) continue;
        if (lider->v.h[i].est & E_ENC) x->est |= E_ENC;
        if (!(x->est & E_ENC)) continue;
        double gas = motor->marcas & F_SOLIDO ? 1 : b->gas;
        int jet=motor->marcas&F_JET;
        double empuje=jet?jet_empuje(rho,b->mach):motor->empuje;
        double isp=jet?jet_isp(rho,b->mach):motor->isp;
        if (empuje<=0 || isp<=0) continue;
        double flujo = g->cop[i] * empuje / (isp * 9.80665);
        double resta = h * flujo * gas;
        for (int j = 0; j < b->v.n && resta > 0; j++) {
            Hueco *tanque = &b->v.h[j];
            if (tanque->comb <= 0 || g->reg[i] != g->reg[j]) continue;
            if (motor->comb > 0 ? i != j : piezas[tanque->p].empuje > 0) continue;
            double gasto = fmin(tanque->comb * g->cop[j], resta);
            tanque->comb -= gasto / g->cop[j];
            resta -= gasto; p->masa -= gasto;
        }
        gas -= resta / (h * flujo);
        b->empuje += gas * g->cop[i] * empuje * (jet?1:1 + (motor->isp0/motor->isp - 1)*rho/1.225);
    }
    V3 vel = qrot(qconj(b->q),vs);
    V3 f = mul(avion_ala(vel,qd,b->mach),p->sustentacion);
    double mach = b->mach;
    double cd = mach < .8 ? 1 : mach < 1.1 ? 1+1.3*(mach-.8)/.3 :
                mach < 3 ? 2.3-(mach-1.1)/1.9 : 1.3;
    f.z += b->empuje - .00014726 * cd * rho * v * vel.z;
    double roce = .0061 * rho * (hypot(vel.x, vel.y) + .12 * v);
    f.x -= vel.x * roce; f.y -= vel.y * roce;
    V3 a = mad(mul(qrot(b->q,f),1/m), arriba, -c->mu/(r*r));
    b->r = mad(b->r, mad(b->vel, a, .5*h), h);
    b->vel = mad(b->vel, a, h);
    if (alt < 9000) {
        arriba = norm(b->r);
        double altura = suelo(BRISA, a_fijo(BRISA, arriba, t+h)) + c->radio + p->tren;
        if (len(b->r) <= altura) {
            double vn = dot(b->vel, arriba);
            if (vn < -9) { b->usada = 0; return; }
            b->r = mul(arriba, altura);
            b->vel = mad(b->vel, arriba, -vn);
            double freno = b->empuje > 0 ? .016 : .28;
            if (v > .01) b->vel = mad(b->vel, vs, -fmin(1, freno * c->g * h / v));
        }
    }
}

void escolta_paso(const Barco *lider, double t, double dt)
{
    if (!ala[0].b.usada && !ala[1].b.usada) return;
    if (!lider || lider->estado == S_PERDIDA || lider->cuerpo != BRISA ||
        dt > .5 || dt < 0 || lider->v.n != ala[0].b.v.n || !avion_es(&lider->v)) { escolta_fin(); return; }
    if (dt == 0) return;
    int n = (int)ceil(dt * 30 - .00001);
    if (n < 1) n = 1;
    double h = dt/n;
    for (int i = 0; i < 2; i++) if (ala[i].b.usada) {
        V3 objetivo = add(lider->r, qrot(lider->q, puesto(i)));
        for (int j = 0; j < n && ala[i].b.usada; j++)
            avanza(&ala[i], lider, mad(objetivo, lider->vel, j*h-dt), t+j*h, h);
        if (len(sub(ala[i].b.r, lider->r)) > 4000) ala[i].b.usada = 0;
    }
}
