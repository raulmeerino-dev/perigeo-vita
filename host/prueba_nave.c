/* Casos sueltos de física de nave: cada uno aísla una regla. Los vuelos completos están en prueba_vuelo.c. */
#include "pila.h"
#include <time.h>
static int mal; static void ver(int ok, const char *q, double x) { printf("%s %-62s %.6g\n", ok ? "OK " : "MAL", q, x); mal += !ok; }
static double T; static const V3 CERO = {0, 0, 0}, Z = {0, 0, 1}; static Barco b;
static void pon(Pila *p, int z, int l0, int n0, int l1, int n1) { int i = p->n++; p->h[i].p = z; p->h[i].lat[0] = n0 ? l0 + 1 : 0; p->h[i].nlat[0] = n0; p->h[i].lat[1] = n1 ? l1 + 1 : 0; p->h[i].nlat[1] = n1; }
static Pila pila(int n, const int *z) { Pila p; memset(&p, 0, sizeof p); snprintf(p.nombre, sizeof p.nombre, "Prueba"); for (int i = 0; i < n; i++) pon(&p, z[i], 0, 0, 0, 0); return p; }
#define PILA(...) pila(LEN(((int[]){__VA_ARGS__})), (int[]){__VA_ARGS__})
static V3 eje(const Barco *x) { return qrot(x->q, Z); }
static void mira(Barco *x, V3 z) { z = norm(z); V3 y = norm(cross(z, v3(0.1, 0.2, 1))); x->q = x->qsas = qbase(cross(y, z), y, z); }
static int cuenta(int tipo) { int n = 0; for (int i = 0; i < neventos; i++) n += eventos[i].tipo == tipo; return n; }
static void paso(Barco *x, double h) { barco_paso(x, T, h, CERO); T += h; }
/* En vuelo sobre el punto n (ejes fijos), con la base a h metros, bajando a vz y de lado a vh respecto al suelo. */
static void suelta(Barco *x, const Plano *p, int c, V3 n, double h, double vz, double vh)
{
    barco_en_rampa(x, p, T); x->cuerpo = c; x->t0 = 0; x->estado = S_VUELO; x->sas = SAS_NO; float com; nave_masa(&x->v, &com, NULL, NULL);
    double hs = suelo(c, n), w = cuerpos[c].giro; n = a_inercial(c, n, T); x->r = mul(n, cuerpos[c].radio + hs + com + h); V3 e = norm(cross(Z, n));
    x->vel = mad(mad(v3(-w * x->r.y, w * x->r.x, 0), n, -vz), e, vh); mira(x, n); x->w = CERO; neventos = 0;
}
static void orbita_en(Barco *x, const Plano *p, int c, V3 r, V3 v) { barco_en_rampa(x, p, T); x->cuerpo = c; x->t0 = 0; x->estado = S_VUELO; x->r = r; x->vel = v; mira(x, v); x->w = CERO; neventos = 0; }
#define suelta(x, p, ...) suelta(x, PLN(p), __VA_ARGS__)
#define orbita_en(x, p, ...) orbita_en(x, PLN(p), __VA_ARGS__)
static V3 llano(void) { return rotz(base_dir, 0.005); }

static void contacto(void)
{
    Pila c = PILA(P_PARA, P_GORRION, P_ESCS); const double vs[] = {3, 8, 15, 40}, hs[] = {1 / 60., 1 / 30., 1 / 20.}; char s[90];
    for (int f = 0; f < 3; f++) for (int k = 0; k < 4; k++) {
        suelta(&b, &c, BRISA, llano(), 0.05, vs[k], 0); double g = 0; for (int i = 0; i < 20 / hs[f] && b.estado == S_VUELO; i++) { paso(&b, hs[f]); g = fmax(g, b.g); }
        int ok = k < 2 ? b.estado == S_POSADA && en_pila(&b.v) == 3 && g < 12 : b.estado == S_PERDIDA; snprintf(s, sizeof s, "toma a %.0f m/s, paso 1/%.0f: %s, pico g", vs[k], 1 / hs[f], k < 2 ? "entera" : "se pierde"); ver(ok, s, g);
    }
    suelta(&b, &c, BRISA, llano(), 300, 5, 6); neventos = 0; barco_etapa(&b, T); double v = 0, g = 0; while (b.estado == S_VUELO) { v = len(barco_vsup(&b)); paso(&b, 1 / 60.); g = fmax(g, b.g); if (barco_altura(&b, T) > 2) v = len(barco_vsup(&b)); } (void)v;
    ver(b.estado == S_POSADA && en_pila(&b.v) == 3 && g < 8, "paracaídas con viento cruzado: entera, pico g", g);
    /* agua */
    V3 mar = rotz(base_dir, 0.1); ver(es_agua(BRISA, mar), "hay mar al este (m de fondo)", altura(BRISA, mar)); suelta(&b, &c, BRISA, mar, 1, 7, 1); while (b.estado == S_VUELO && neventos < 30) paso(&b, 1 / 60.); ver(b.estado == S_POSADA && cuenta(EV_AGUA) == 1 && en_pila(&b.v) == 3, "amerizaje a 7 m/s", barco_altura(&b, T));
    /* patas: ceden antes que la nave */
    Pila l = PILA(P_GARZA, P_S1, P_COLIBRI); l.h[1].lat[0] = P_PATA + 1; l.h[1].nlat[0] = 4; V3 n = v3(0, 0, 1); double mejor = 9;
    for (int i = 0; i < 400; i++) { V3 q = norm(v3(sin(i * 1.7) * .4, cos(i * 2.3) * .4, 1)); double h = suelo(GUIJA, q), d = 3 / cuerpos[GUIJA].radio, x = hypot(suelo(GUIJA, norm(add(q, v3(d, 0, 0)))) - h, suelo(GUIJA, norm(add(q, v3(0, d, 0)))) - h) / 3; if (x < mejor) { mejor = x; n = q; } }
    suelta(&b, &l, GUIJA, n, 1, 11, 0); b.patas = 1; while (b.estado == S_VUELO && neventos < 30) paso(&b, 1 / 60.); ver(b.estado == S_POSADA && !cuenta(EV_ROTURA) && en_pila(&b.v) == 3, "las patas aguantan 11 m/s", barco_altura(&b, T));
    suelta(&b, &l, GUIJA, n, 1, 11, 0); neventos = 0; for (int i = 0; i < 1200 && b.estado == S_VUELO; i++) paso(&b, 1 / 60.); ver(en_pila(&b.v) < 3, "sin desplegarlas, la misma toma rompe", en_pila(&b.v));
    suelta(&b, &l, GUIJA, n, 1, 14, 0); b.patas = 1; paso(&b, 1 / 60.); while (b.estado == S_VUELO && neventos < 30) paso(&b, 1 / 60.); ver(cuenta(EV_ROTURA) >= 1, "a 14 m/s ceden", en_pila(&b.v));
    Pila m = l; m.h[1].nlat[0] = 8; m.h[0].lat[0] = P_PATA + 1; m.h[0].nlat[0] = 8; suelta(&b, &m, GUIJA, n, 1, 3, 0); b.patas = 1; while (b.estado == S_VUELO && T < 1e9 && neventos < 30) paso(&b, 1 / 60.); ver(b.estado == S_POSADA && en_pila(&b.v) == 3, "dieciséis patas no desbordan nada", en_pila(&b.v));
    /* pendiente: ancha aguanta, alta y estrecha vuelca */
    double pend = 0; V3 pn = n; for (int i = 0; i < 4000; i++) { V3 q = norm(v3(sin(i * 1.7), cos(i * 2.3), sin(i * .7) * .5)); double h = suelo(GUIJA, q), d = 3 / cuerpos[GUIJA].radio; V3 e1 = norm(cross(Z, q)), e2 = cross(q, e1); double x = hypot(suelo(GUIJA, norm(mad(q, e1, d))) - h, suelo(GUIJA, norm(mad(q, e2, d))) - h) / 3; if (x > pend && x < 0.42) { pend = x; pn = q; } }
    suelta(&b, &l, GUIJA, pn, 0.5, 0.5, 0); b.patas = 1;
    /* suelta mide desde la tobera. Dejar 50 cm bajo la zapata monte
       arriba para que el ensayo empiece en vuelo, sin penetrar el suelo. */
    b.r = mad(b.r, norm(b.r), .5 - barco_altura(&b, T));
    ver(fabs(barco_altura(&b, T)-.5)<.001, "en pendiente, caída libre de 50 cm desde las patas", barco_altura(&b, T));
    for (int i = 0; i < 6000 && b.estado == S_VUELO; i++) paso(&b, 1 / 60.);
    ver(b.estado == S_POSADA && dot(eje(&b), norm(b.r)) > 0.8, "en pendiente fuerte, con patas, sigue en pie (tangente)", pend);
    Pila al = PILA(P_GARZA, P_S3, P_S3, P_COLIBRI); suelta(&b, &al, GUIJA, pn, 0.5, 0.5, 0); for (int i = 0; i < 6000 && b.estado == S_VUELO; i++) paso(&b, 1 / 60.); ver(b.estado != S_VUELO && dot(eje(&b), norm(b.r)) < 0.6, "y una torre estrecha vuelca", dot(eje(&b), norm(b.r)));
    /* posada gira con el cuerpo, sin moverse del sitio */
    suelta(&b, &c, BRISA, llano(), 0.05, 1, 0); while (b.estado == S_VUELO) paso(&b, 1 / 60.); V3 f0 = a_fijo(BRISA, b.r, T); double a0 = barco_altura(&b, T); for (int i = 0; i < 5000; i++) paso(&b, 1); ver(len(sub(a_fijo(BRISA, b.r, T), f0)) < 1e-3 && fabs(barco_altura(&b, T) - a0) < 1e-3, "posada 5000 s: fija al suelo que gira (m)", len(sub(a_fijo(BRISA, b.r, T), f0)));
    /* gigante gaseoso: no hay dónde posarse */
    suelta(&b, &c, VENDAVAL, v3(1, 0, 0), 20000, 100, 0); for (int i = 0; i < 60 * 300 && b.estado == S_VUELO; i++) paso(&b, 1 / 60.); ver(b.estado == S_PERDIDA && len(b.r) > cuerpos[VENDAVAL].radio + 1000, "el gigante aplasta la nave antes de tocar fondo (m)", len(b.r) - cuerpos[VENDAVAL].radio);
}

static void rampa(void)
{
    Pila q = PILA(P_PARA, P_GORRION, P_S3, P_S3, P_S3, P_S3, P_S3, P_YUNQUE);
    barco_en_rampa(&b, &q, T); double a0 = barco_altura(&b, T), peor = 0; barco_etapa(&b, T); double t0 = T; float c0; nave_masa(&b.v, &c0, NULL, NULL);
    while (b.estado == S_POSADA && T - t0 < 300) { paso(&b, 1 / 60.); if (b.estado == S_POSADA) peor = fmax(peor, fabs(barco_altura(&b, T) - a0)); }
    ver(T - t0 > 5 && b.estado == S_VUELO, "con TWR < 1 espera en la rampa hasta aligerarse (s)", T - t0); ver(peor < 1e-3, "y la base no se mueve mientras gasta (m)", peor);
    for (int i = 0; i < 600; i++) paso(&b, 1 / 60.); ver(b.estado == S_VUELO && en_pila(&b.v) == 8 && barco_altura(&b, T) > 3, "después sube sin brincos (m)", barco_altura(&b, T));
    /* desacoplar en la rampa no deja la nave colgada en el aire */
    Pila s = PILA(P_PARA, P_GORRION, P_SEPS, P_S1, P_CHISPA); barco_en_rampa(&b, &s, T); b.gas = 0.01f; barco_etapa(&b, T); paso(&b, 1 / 60.); barco_etapa(&b, T); double alto = 0; for (int i = 0; i < 1200 && b.estado == S_VUELO; i++) { paso(&b, 1 / 60.); alto = barco_altura(&b, T); } ver(b.estado == S_POSADA && en_pila(&b.v) == 2 && alto < 1.5, "separar en la rampa: la cápsula cae al suelo (m)", alto);
    /* motor tapado */
    Pila t = PILA(P_GORRION, P_S1, P_YUNQUE, P_S1); t.h[2].lat[0] = 0; barco_en_rampa(&b, &t, T); barco_etapa(&b, T); for (int i = 0; i < 60; i++) paso(&b, 1 / 60.); ver(b.empuje <= 0 && b.estado == S_POSADA && plano_aviso(&t) && strstr(plano_aviso(&t), "tapado"), "un motor tapado no empuja y se avisa (kN)", b.empuje);
}

static void piezas_sueltas(void)
{
    int ok = 1; for (int z = 0; z < NPIEZAS; z++) if (piezas[z].cat != C_LATERAL && !piezas[z].lado) for (int k = 0; k < 2; k++) {
        Pila p = PILA(z); Etapa e[4]; barco_en_rampa(&b, &p, T); etapas(&b.v, 9.81, e, 4); plano_aviso(&p); if (k) suelta(&b, &p, BRISA, llano(), 200, 50, 30); neventos = 0; b.estado = k ? S_VUELO : S_POSADA; barco_etapa(&b, T); for (int i = 0; i < 1200 && b.estado != S_PERDIDA; i++) { if (neventos > 20) neventos = 0; paso(&b, 1 / 60.); }
        if (!isfinite(len(b.r)) || !isfinite(len(b.vel)) || !isfinite(len(b.w)) || !isfinite(b.q.w) || !isfinite(b.energia) || !isfinite(b.g)) { ok = 0; printf("   NaN con %s\n", piezas[z].id); }
    } ver(ok, "naves de una sola pieza: sin NaN", NPIEZAS);
    Pila g = PILA(P_GORRION); suelta(&b, &g, BRISA, llano(), 0.1, 5, 0); while (b.estado == S_VUELO) paso(&b, 1 / 60.); ver(b.estado == S_POSADA, "una cápsula sola se posa a 5 m/s", en_pila(&b.v));
}

static void propulsion(void)
{
    /* el dv integrado coincide con el que promete el hangar, también con laterales y nuclear */
    const struct { const char *n; Pila p; } c[] = {{"Yunque", PILA(P_GARZA, P_S3, P_YUNQUE)}, {"nuclear", PILA(P_GARZA, P_S3, P_S3, P_ATOMO)}, {"sólido", PILA(P_GARZA, P_TRUENO)}, {"laterales sólidos", PILA(P_GARZA, P_S3, P_YUNQUE)}, {"laterales líquidos", PILA(P_GARZA, P_S3, P_YUNQUE)}, {"laterales de distinta duración", PILA(P_GARZA, P_S3, P_S3, P_YUNQUE)}, {"laterales que duran más que el centro", PILA(P_GARZA, P_S1, P_S1, P_YUNQUE)}}; char s[90];
    for (int k = 0; k < LEN(c); k++) {
        Pila p = c[k].p; if (k >= 5) { p.h[1].lat[0] = P_LPET + 1; p.h[1].nlat[0] = 3; p.h[2].lat[0] = (k == 5 ? P_LTRU : P_LGEM) + 1; p.h[2].nlat[0] = 2; } else if (k >= 3) { p.h[1].lat[0] = (k == 3 ? P_LTRU : P_LGEM) + 1; p.h[1].nlat[0] = 2; } Nave v; nave_de_plano(&v, &p); Etapa e[4]; int n = etapas(&v, 9.81, e, 4); double prom = 0, dv = 0; for (int i = 0; i < n; i++) prom += e[i].dv;
        T = 0; orbita_en(&b, &p, LUMBRE, v3(3e10, 0, 0), v3(0, 5000, 0)); mira(&b, v3(0, 0, 1)); b.gas = 1; barco_etapa(&b, T); float m0 = nave_masa(&b.v, NULL, NULL, NULL);
        for (int i = 0; i < 60 * 1500; i++) { V3 a = b.vel; if (siguiente_accion(&b.v) == ACC_LATERALES && etapa_gastada(&b.v)) barco_etapa(&b, T); barco_paso(&b, T, 1 / 60., CERO); T += 1 / 60.; dv += dot(sub(b.vel, a), eje(&b)); if (b.empuje <= 0) break; }
        snprintf(s, sizeof s, "dv de %s frente a etapas(): error relativo", c[k].n); ver(fabs(dv - prom) / prom < 0.01 && nave_masa(&b.v, NULL, NULL, NULL) < m0, s, dv / prom - 1);
        if (k == 1) ver(prom > 4000, "   dv del nuclear con ocho toneladas (m/s)", prom);
        int neg = 0; for (int i = 0; i < b.v.n; i++) neg |= b.v.h[i].comb < 0; ver(!neg, "   ningún depósito negativo", neg);
    }
    /* el ajuste del desacoplador se nota */
    Pila j = PILA(P_PARA, P_GORRION, P_S2, P_S1, P_CHISPA, P_SEPS, P_S3, P_S3, P_YUNQUE); double vr[3]; for (int k = 0; k < 3; k++) { j.h[5].sep = sep_ajuste(k * 50); orbita_en(&b, &j, BRISA, v3(5e5, 0, 0), v3(0, 1700, 0)); double pr = sep_velocidad(&b.v, 5); V3 v0 = b.vel; barco_separar(&b, 5, 0); vr[k] = len(sub(b.vel, eventos[0].vel)); if (fabs(vr[k] - pr) > 1e-6 || (!k && len(sub(v0, b.vel)) > 1e-9)) vr[k] = -1; }
    ver(vr[0] == 0 && vr[1] > 0.3 && fabs(vr[2] - 2 * vr[1]) < 1e-6, "desacoplador al 0, 50 y 100 % en 15 t: m/s al 100 %", vr[2]);
    Pila a = PILA(P_GORRION, P_S1, P_CHISPA); Nave v; Etapa e[2]; nave_de_plano(&v, &a); etapas(&v, 9.81, e, 2); ver(fabs(e[0].dv0 / e[0].dv - 90 / 345.) < 1e-3, "dv a nivel del mar del Chispa: 90/345", e[0].dv0 / e[0].dv);
}

static V3 suma_p, suma_mr; static double suma_m; static void anade(double m, V3 r, V3 v) { suma_p = mad(suma_p, v, m); suma_mr = mad(suma_mr, r, m); suma_m += m; }
static void separacion(void)
{
    /* momento y centro de masas antes y después, girando y con laterales en las dos partes */
    for (int k = 0; k < 3; k++) {
        Pila p = PILA(P_PARA, P_GORRION, P_S2, P_CHISPA, P_SEPS, P_S3, P_S2, P_YUNQUE); p.h[2].lat[0] = P_PATA + 1; p.h[2].nlat[0] = 3; p.h[5].lat[0] = P_LTRU + 1; p.h[5].nlat[0] = 2; p.h[6].lat[1] = P_BAT + 1; p.h[6].nlat[1] = 4;
        orbita_en(&b, &p, BRISA, v3(5e5, 0, 0), v3(100, 1700, 50)); b.w = v3(0.3, -0.2, 0.1); double m0 = nave_masa(&b.v, NULL, NULL, NULL); V3 p0 = mul(b.vel, m0), r0 = b.r; neventos = 0; barco_etapa(&b, T); neventos = 0;
        if (k == 0) { barco_etapa(&b, T); } else barco_separar(&b, k == 1 ? 4 : 6, k == 2);
        suma_p = suma_mr = CERO; suma_m = 0; anade(nave_masa(&b.v, NULL, NULL, NULL), b.r, b.vel); for (int i = 0; i < neventos; i++) if (eventos[i].tipo == EV_SEPARA || eventos[i].tipo == EV_EXPLOTA) anade(nave_masa(&eventos[i].v, NULL, NULL, NULL), eventos[i].pos, eventos[i].vel);
        const char *n[] = {"soltar laterales", "separar etapa", "rotura"}; char s[90]; snprintf(s, sizeof s, "%s: masa total (t)", n[k]); ver(fabs(suma_m - m0) < 1e-4, s, suma_m - m0);
        snprintf(s, sizeof s, "%s: momento lineal, girando (kN·s)", n[k]); ver(len(sub(suma_p, p0)) < 5e-3, s, len(sub(suma_p, p0))); snprintf(s, sizeof s, "%s: centro de masas (m)", n[k]); ver(len(sub(mul(suma_mr, 1 / suma_m), r0)) < 1e-4, s, len(sub(mul(suma_mr, 1 / suma_m), r0)));
    }
}

/* Naves de edición libre: cualquier cosa colgada en cualquier sitio. */
static int cuelga_en(Plano *p, int padre, int z, int como, int num, float dz, int grados) { Nodo *h = &p->h[p->n]; memset(h, 0, sizeof *h); h->p = z; h->padre = padre; h->como = como; h->num = num; h->z = lrintf(dz / PASO_Z); h->ang = grados / 5; return p->n++; }
static Plano raiz(int z) { Plano p; memset(&p, 0, sizeof p); snprintf(p.nombre, sizeof p.nombre, "Libre"); p.n = 1; p.h[0].p = z; p.h[0].num = 1; return p; }
static V3 momento_ang(const Nave *v, V3 r, V3 vel, Q q, V3 w) { double I[6], m = nave_inercia(v, NULL, I); V3 l = v3(I[0] * w.x + I[3] * w.y + I[4] * w.z, I[3] * w.x + I[1] * w.y + I[5] * w.z, I[4] * w.x + I[5] * w.y + I[2] * w.z); return add(mul(cross(r, vel), m), qrot(q, l)); }
static void libre(void)
{
    /* cápsula en el centro, aceleradores de tres piezas en desacopladores laterales */
    Plano p = raiz(P_GORRION); cuelga_en(&p, 0, P_PARA, J_ENCIMA, 1, 0, 0); int sp = cuelga_en(&p, 0, P_SEPS, J_DEBAJO, 1, 0, 0), t = cuelga_en(&p, sp, P_S3, J_DEBAJO, 1, 0, 0), y = cuelga_en(&p, t, P_YUNQUE, J_DEBAJO, 1, 0, 0);
    int d = cuelga_en(&p, t, P_SEPL, J_LADO, 2, -.5f, 0), lt = cuelga_en(&p, d, P_S2, J_LADO, 1, 0, 0), lm = cuelga_en(&p, lt, P_YUNQUE, J_DEBAJO, 1, 0, 0), ln = cuelga_en(&p, lt, P_NARIZ, J_ENCIMA, 1, 0, 0); int al = cuelga_en(&p, lt, P_ALETA, J_LADO, 2, -.6f, 90);
    Nave v; nave_de_plano(&v, &p); const Geo *g = nave_geo(&v); ver(plano_sano(&p) && g->ni == 17 && plano_piezas(&p) == 17 && g->cop[al] == 4, "aceleradores de varias piezas: copias bien contadas", g->ni);
    V3 c; nave_inercia(&v, &c, NULL); ver(hypot(c.x, c.y) < 1e-5, "   repartidos por igual, el centro de masas queda en el eje (m)", hypot(c.x, c.y));
    ver(fabs(g->in[g->ini[lt]].x - (.625 + .25 + .625)) < 1e-4, "   el tanque lateral queda pegado a su desacoplador (m)", g->in[g->ini[lt]].x);
    ver(!plano_aviso(&p), plano_aviso(&p) ? plano_aviso(&p) : "   puede volar", 0); ver(v.h[y].eta[0] == v.h[lm].eta[0] && v.h[y].eta[0] == 3 && v.h[d].eta[0] == 2 && v.h[sp].eta[0] == 1 && v.h[1].eta[0] == 0, "   etapas solas: todos los motores, laterales, separar, paracaídas", v.h[y].eta[0]); (void)ln;
    Etapa e[8]; int n = etapas(&v, 9.81, e, 8); ver(n == 2 && fabs(e[0].t - 2 / (215 / (312 * 9.80665))) < .05, "   los laterales arden con lo suyo (s)", e[0].t);
    double prom = e[0].dv + e[1].dv, dv = 0; T = 0; orbita_en(&b, &p, LUMBRE, v3(3e10, 0, 0), v3(0, 5000, 0)); mira(&b, Z); b.gas = 1; barco_etapa(&b, T); int trozos = 0; double wm = 0;
    for (int i = 0; i < 60 * 300; i++) { if (siguiente_accion(&b.v) == ACC_LATERALES && etapa_gastada(&b.v)) { neventos = 0; barco_etapa(&b, T); trozos = cuenta(EV_SEPARA); } V3 a = b.vel; barco_paso(&b, T, 1 / 60., CERO); T += 1 / 60.; dv += dot(sub(b.vel, a), eje(&b)); wm = fmax(wm, len(b.w)); if (b.empuje <= 0) break; }
    ver(trozos == 2 && b.v.n == 5, "   se sueltan dos trozos enteros", trozos); ver(fabs(dv / prom - 1) < .01, "   dv volado frente a etapas()", dv / prom - 1); ver(wm < 1e-6, "   sin girar (rad/s)", wm);
    /* un solo acelerador: tira de lado, como debe ser */
    Plano q = p; q.h[d].num = 1; nave_de_plano(&v, &q); nave_inercia(&v, &c, NULL); ver(c.x > .3, "un solo acelerador: el centro de masas se va hacia él (m)", c.x);
    orbita_en(&b, &q, LUMBRE, v3(3e10, 0, 0), v3(0, 5000, 0)); b.sas = SAS_NO; b.gas = 1; for (int i = 0; i < v.n; i++) if (i != lm && piezas[v.h[i].p].empuje > 0) b.v.h[i].comb = 0; barco_etapa(&b, T); b.v.h[y].est = 0; for (int i = 0; i < 60; i++) paso(&b, 1 / 60.); ver(fabs(b.w.y) > .05 && b.w.y < 0, "   y encendido solo, la hace volcar hacia el otro lado (rad/s)", b.w.y);
    /* conservación al romper y soltar naves raras, girando */
    for (int k = 0; k < 4; k++) {
        orbita_en(&b, k == 3 ? &q : &p, BRISA, v3(5e5, 0, 0), v3(100, 1700, 50)); b.w = v3(0.3, -0.2, 0.4); double m0 = nave_masa(&b.v, NULL, NULL, NULL); V3 p0 = mul(b.vel, m0), r0 = b.r, v0 = b.vel, l0 = momento_ang(&b.v, CERO, CERO, b.q, b.w), l = CERO; barco_etapa(&b, T); neventos = 0;
        if (k == 1) barco_separar(&b, sp, 0); else if (k == 2) barco_separar(&b, t, 1); else barco_etapa(&b, T);
        suma_p = suma_mr = CERO; suma_m = 0; anade(nave_masa(&b.v, NULL, NULL, NULL), b.r, b.vel); l = add(l, momento_ang(&b.v, sub(b.r, r0), sub(b.vel, v0), b.q, b.w)); int tz = 0;
        for (int i = 0; i < neventos; i++) if (eventos[i].v.n) { Evento *x = &eventos[i]; anade(nave_masa(&x->v, NULL, NULL, NULL), x->pos, x->vel); l = add(l, momento_ang(&x->v, sub(x->pos, r0), sub(x->vel, v0), x->q, x->w)); tz++; }
        const char *nn[] = {"soltar dos aceleradores", "separar la cápsula", "revienta el tanque central", "soltar uno solo"}; char s[90]; snprintf(s, sizeof s, "%s: masa (t), %d trozos", nn[k], tz); ver(fabs(suma_m - m0) < 1e-4, s, suma_m - m0);
        snprintf(s, sizeof s, "   momento lineal (kN·s)"); ver(len(sub(suma_p, p0)) < 5e-3, s, len(sub(suma_p, p0))); ver(len(sub(mul(suma_mr, 1 / suma_m), r0)) < 1e-4, "   centro de masas (m)", len(sub(mul(suma_mr, 1 / suma_m), r0)));
        ver(len(sub(l, l0)) / len(l0) < .01, "   momento angular (relativo)", len(sub(l, l0)) / len(l0));
    }
    /* el mando puede ir en cualquier parte: aquí la raíz es el motor y la cápsula cuelga de un lateral */
    Plano r = raiz(P_YUNQUE); int s2 = cuelga_en(&r, 0, P_S2, J_ENCIMA, 1, 0, 0), dd = cuelga_en(&r, s2, P_SEPL, J_LADO, 1, 0, 45), cc = cuelga_en(&r, dd, P_GORRION, J_LADO, 1, 0, 0); cuelga_en(&r, cc, P_PARA, J_ENCIMA, 1, 0, 0);
    orbita_en(&b, &r, BRISA, v3(5e5, 0, 0), v3(100, 1700, 50)); V3 r0 = b.r; Q q0 = b.q; barco_etapa(&b, T); neventos = 0; barco_etapa(&b, T); ver(b.v.n == 3 && b.estado == S_VUELO && nave_tripu(&b.v) == 1 && cuenta(EV_SEPARA) == 1, "la cápsula lateral se queda con el mando al soltarse", b.v.n); ver(len(sub(b.r, r0)) < 3 && fabs(dot(qrot(b.q, Z), qrot(q0, Z)) - 1) < 1e-9, "   sin saltos (m)", len(sub(b.r, r0)));
    /* posada con un acelerador a un lado: se apoya y no se cae a través del suelo */
    suelta(&b, &p, BRISA, llano(), .3, .5, 0); for (int i = 0; i < 3000 && b.estado == S_VUELO; i++) paso(&b, 1 / 60.); ver(b.estado == S_POSADA && b.v.n == p.n && fabs(barco_altura(&b, T)) < .15, "se apoya en lo que toque el suelo (m)", barco_altura(&b, T));
    /* conversión con el modo fácil, ida y vuelta */
    Pila f = PILA(P_PARA, P_GORRION, P_S3, P_YUNQUE), f2; f.h[2].lat[0] = P_ALETA + 1; f.h[2].nlat[0] = 4; f.h[1].lat[1] = P_TERMO + 1; f.h[1].nlat[1] = 1; Plano u; plano_de_pila(&u, &f); ver(pila_de_plano(&f2, &u) && !memcmp(&f, &f2, sizeof f), "de fácil a libre y vuelta: idéntica", u.n); ver(!pila_de_plano(&f2, &p), "una nave libre no cabe en el modo fácil", 0);
}
/* Miles de naves al azar: nada se rompe, nada es NaN, y la masa cuadra. */
static void azarosas(void)
{
    int ver_q = 0, perdidos = 0, autos = 0;
    u32 S = 77; int malas = 0, hechas = 0, vuelan = 0; clock_t c0 = clock();
    for (int n = 0; n < 4000; n++) {
        Plano p = raiz(azar(&S) % P_ALETA); int quiero = 2 + azar(&S) % 20; for (int k = 0; k < 200 && p.n < quiero; k++) { int pa = azar(&S) % p.n, z = azar(&S) % NPIEZAS, co = 1 + azar(&S) % 3; if (!cuelga(p.h[pa].p, z, co)) continue; Plano q = p; cuelga_en(&q, pa, z, co, co == J_LADO && p.h[pa].p != P_SEPL ? 1 + azar(&S) % 6 : 1, (azarf(&S) - .5f) * piezas[p.h[pa].p].alto, 5 * (azar(&S) % 72)); if (plano_sano(&q)) p = q; }
        if (azar(&S) % 4 == 0) { p.modo = PL_MANO; for (int i = 0; i < p.n; i++) p.h[i].eta[0] = azar(&S) % 5, p.h[i].eta[1] = azar(&S) % 5; }
        Nave v; nave_de_plano(&v, &p); Etapa e[8]; int ne = etapas(&v, 9.81, e, 8); plano_aviso(&p); hechas++; vuelan += ne > 0; float ma = nave_masa(&v, NULL, NULL, NULL); for (int i = 0; i < ne; i++) if (!isfinite(e[i].dv) || !isfinite(e[i].t) || e[i].dv < 0 || e[i].masa > ma + .01f) malas++;
        if (n % 3 == 0) suelta(&b, &p, BRISA, llano(), 5, 1, 1); else if (n % 3 == 1) suelta(&b, &p, BRISA, llano(), 3000, -200, 20); else orbita_en(&b, &p, BRISA, v3(6e5, 0, 0), v3(0, 1700, 0));
        { Nave w; nave_de_plano(&w, &p); int q = motor_perdido(&w); ver_q |= q < -1 || q >= NPIEZAS || (q >= 0 && piezas[q].empuje <= 0); perdidos += q >= 0; int mandos = 0; for (int i = 0; i < p.n; i++) mandos += (piezas[p.h[i].p].cat == C_MANDO) * p.h[i].num; autos += q >= 0 && !(p.modo & PL_MANO) && mandos == 1 && piezas[p.h[0].p].cat == C_MANDO; }
        b.gas = 1; b.sas = azar(&S) % 3; for (int i = 0; i < 400 && b.estado != S_PERDIDA; i++) { if (i % 60 == 5) barco_etapa(&b, T); neventos = 0; float a = nave_masa(&b.v, NULL, NULL, NULL); paso(&b, 1 / 60.); if (!isfinite(len(b.r) + len(b.vel) + len(b.w) + b.q.w + b.g + b.energia) || !nave_sana(&b.v) || nave_masa(&b.v, NULL, NULL, NULL) > a + 1e-3) { malas++; printf("   nave %d mal en el cuadro %d\n", n, i); break; } }
    }
    ver(!ver_q && perdidos > 0, "motores que se tirarían sin usar, contados y sin colgarse", perdidos); ver(!autos, "   y nunca con etapas automáticas y la cápsula de raíz", autos);
    ver(!malas, "naves libres al azar, volando y rompiéndose", hechas); printf("    con motor útil: %d; %.1f s\n", vuelan, (clock() - c0) / (double)CLOCKS_PER_SEC);
}

static void giro(void)
{
    /* vuelco libre en el vacío: el momento angular inercial no cambia */
    Pila p = PILA(P_GARZA, P_S3, P_CHISPA); orbita_en(&b, &p, BRISA, v3(8e5, 0, 0), v3(0, 1400, 0)); b.sas = SAS_NO; b.w = v3(0.5, 0.2, 1.0); float com, it, ia; nave_masa(&b.v, &com, &it, &ia);
    V3 h0 = qrot(b.q, v3(it * b.w.x, it * b.w.y, ia * b.w.z)); double e0 = it * (b.w.x * b.w.x + b.w.y * b.w.y) + ia * b.w.z * b.w.z; for (int i = 0; i < 60 * 60; i++) paso(&b, 1 / 60.);
    V3 h1 = qrot(b.q, v3(it * b.w.x, it * b.w.y, ia * b.w.z)); double e1 = it * (b.w.x * b.w.x + b.w.y * b.w.y) + ia * b.w.z * b.w.z; ver(len(sub(h1, h0)) / len(h0) < 0.01, "momento angular en giro libre, 60 s", len(sub(h1, h0)) / len(h0)); ver(fabs(e1 / e0 - 1) < 0.01, "energía de rotación en giro libre", e1 / e0 - 1);
    /* aletas abajo estabilizan, arriba desestabilizan */
    double ang[2]; for (int k = 0; k < 2; k++) { Pila q = PILA(P_NARIZ, P_MIRLO, P_S1, P_S2, P_S1, P_YUNQUE); q.h[k ? 2 : 4].lat[0] = P_ALETA + 1; q.h[k ? 2 : 4].nlat[0] = 4; suelta(&b, &q, BRISA, llano(), 3000, -250, 0); V3 n = norm(b.r), e = norm(cross(Z, n)); mira(&b, mad(n, e, 0.06)); ang[k] = 0; for (int i = 0; i < 60 * 8; i++) { paso(&b, 1 / 60.); ang[k] = fmax(ang[k], acos(clampd(dot(eje(&b), norm(barco_vsup(&b))), -1, 1))); if (b.estado != S_VUELO) break; } }
    ver(ang[0] < 0.2, "aletas abajo: vuela derecha sin SAS (rad)", ang[0]); ver(ang[1] > 1, "aletas arriba: se da la vuelta (rad)", ang[1]);
    /* SAS */
    Pila c1 = PILA(P_GORRION), c2 = PILA(P_ALBATROS, P_M3, P_M3, P_M3, P_M3, P_M3, P_M3, P_TITAN); double peor = 0, resto = 0; Nave v; nave_de_plano(&v, &c2); printf("    nave grande: %.0f t\n", nave_masa(&v, NULL, NULL, NULL));
    for (int g = 0; g < 2; g++) for (int f = 0; f < 3; f++) for (int m = SAS_FIJO; m < NSAS; m++) {
        double h = f == 0 ? 1 / 60. : f == 1 ? 1 / 30. : 1 / 20.; orbita_en(&b, g ? &c2 : &c1, BRISA, v3(6e5, 0, 0), v3(200, 1500, 100)); b.sas = m; b.energia = 200; mira(&b, v3(0.2, 0.3, -1)); if (m == SAS_FIJO) { b.qsas = qmul(qaxis(norm(v3(1, 2, 3)), 1.5), b.q); } if (m == SAS_NODO) { b.nodo = 1; b.nodo_t = T + 4000; b.nodo_dv = v3(100, 30, 20); }
        double fin = g ? 900 : 60, pas = 0; int n = fin / h; float com_, it_; double A = (5 + 4 * piezas[b.v.h[0].p].masa) / (nave_masa(&b.v, &com_, &it_, NULL), it_); (void)A;
        double min = 9; for (int i = 0; i < n; i++) { paso(&b, h); double e; if (m == SAS_FIJO) { Q d = qmul(qconj(b.q), b.qsas); e = 2 * acos(fmin(1, fabs(d.w))); } else e = acos(clampd(dot(eje(&b), barco_objetivo(&b, T, m)), -1, 1)); if (e < min) min = e; if (min < 0.02) pas = fmax(pas, e); if (i == n - 1) { resto = fmax(resto, len(b.w)); if (e > 0.03) printf("   sin alinear: nave %d modo %d error %.3f\n", g, m, e); peor = fmax(peor, e); } }
        if (pas > 0.06) { printf("   rebote: nave %d modo %d %.3f\n", g, m, pas); peor = 9; }
    }
    ver(peor < 0.03, "SAS: ocho modos, 1 t y 200 t, tres pasos: error final (rad)", peor); ver(resto < 0.01, "SAS: sin oscilación al final (rad/s)", resto);
    Pila l = PILA(P_GARZA, P_S1, P_COLIBRI); suelta(&b, &l, GUIJA, v3(0, 0, 1), 50, 0.3, 0); b.sas = SAS_RETRO; b.gas = 0; ver(dot(barco_objetivo(&b, T, SAS_RETRO), norm(b.r)) > 0.99, "retrógrado casi parada: mira arriba, no se vuelca", dot(barco_objetivo(&b, T, SAS_RETRO), norm(b.r)));
    V3 r = v3(6e5, 1e5, 2e5), u = v3(300, 1400, 0), o = v3(0, 0, 0); (void)o; orbita_en(&b, &c1, BRISA, r, u); V3 pr = barco_objetivo(&b, T, SAS_PRO), no = barco_objetivo(&b, T, SAS_NORMAL), ra = barco_objetivo(&b, T, SAS_RADIAL); ver(fabs(dot(pr, no)) < 1e-9 && fabs(dot(pr, ra)) < 1e-9 && fabs(dot(no, ra)) < 1e-9 && dot(ra, r) > 0 && dot(no, cross(r, u)) > 0, "progrado, normal y radial: terna ortogonal con buen signo", dot(ra, norm(r)));
}

static void calor(void)
{
    double mu = cuerpos[BRISA].mu; const struct { const char *n; double ap, vinf; int escudo; } c[] = {{"de órbita baja, con escudo", 4.72e5, 0, 1}, {"de órbita baja, SIN escudo", 4.72e5, 0, 0}, {"de la luna, con escudo", 1.1e7, 0, 1}, {"de la luna, SIN escudo", 1.1e7, 0, 0}, {"interplanetaria, con escudo", 0, 950, 1}};
    for (int k = 0; k < LEN(c); k++) for (int pe = 20000; pe <= 30000; pe += 10000) {
        Pila p = c[k].escudo ? PILA(P_PARA, P_GORRION, P_ESCS) : PILA(P_PARA, P_GORRION); double rp = 4e5 + pe, v2 = c[k].ap > 0 ? mu * (2 / rp - 2 / (rp + c[k].ap)) : 2 * mu / rp + c[k].vinf * c[k].vinf; V3 r0 = v3(rp, 0, 0), v0 = v3(0, sqrt(v2), 0), r, v; double lo = 0, hi = 700;
        for (int i = 0; i < 60; i++) { double x = (lo + hi) / 2; kepler(mu, r0, v0, -x, &r, NULL); if (len(r) < 4.5e5) lo = x; else hi = x; } kepler(mu, r0, v0, -lo, &r, &v); orbita_en(&b, &p, BRISA, r, v); mira(&b, mul(v, -1)); b.sas = SAS_RETRO; double t0 = T, tm = 0, g = 0; int pa = 0;
        while (b.estado == S_VUELO && T - t0 < 4000) { if (neventos > 20) neventos = 0; if (barco_en_railes(&b)) { T += barco_railes(&b, T, 1); continue; } double alt = barco_altura(&b, T); if (!pa && alt < 6000 && len(barco_vsup(&b)) < 280) { pa = 1; barco_etapa(&b, T); b.sas = SAS_NO; } paso(&b, 1 / 60.); g = fmax(g, b.g); for (int i = 0; i < b.v.n; i++) if (piezas[b.v.h[i].p].cat == C_MANDO) tm = fmax(tm, b.v.h[i].temp); }
        char s[90]; snprintf(s, sizeof s, "reentrada %s, periapsis %d km: K en la cápsula", c[k].n, pe / 1000); ver(c[k].escudo ? b.estado == S_POSADA && en_pila(&b.v) == 3 && g < 9 : b.estado == S_PERDIDA, s, tm); if (c[k].escudo) printf("       escudo restante %.0f de 120, pico %.1f g\n", en_pila(&b.v) > 2 ? b.v.h[2].abla : 0, g);
    }
}

static void paracaidas(void)
{
    Pila p = PILA(P_PARA, P_GORRION, P_ESCS), q = PILA(P_GORRION, P_ESCS); q.h[0].lat[1] = P_PARAL + 1; q.h[0].nlat[1] = 2;
    for (int k = 0; k < 2; k++) {
        suelta(&b, k ? &q : &p, BRISA, llano(), 6000, 520, 0); float com0 = en_pila(&b.v); barco_etapa(&b, T); neventos = 0; paso(&b, 1 / 60.); int roto = cuenta(EV_ROTURA); double g = b.g; (void)com0;
        ver(roto == 1 && siguiente_accion(&b.v) == ACC_NADA && isfinite(g), k ? "laterales a 520 m/s: se rasgan y no se reabren" : "paracaídas a 520 m/s: se rasga y se pierde", roto);
        suelta(&b, k ? &q : &p, BRISA, llano(), 3000, 280, 0); barco_etapa(&b, T); double gm = 0, v = 0; neventos = 0; while (b.estado == S_VUELO && neventos < 30) { v = len(barco_vsup(&b)); paso(&b, 1 / 60.); gm = fmax(gm, b.g); }
        ver(b.estado == S_POSADA && !cuenta(EV_ROTURA) && gm < 9, "   abierto a 280 m/s: aguanta, pico g", gm); (void)v;
    }
    suelta(&b, &p, BRISA, llano(), 500, 60, 0); barco_etapa(&b, T); double v = 0; while (barco_altura(&b, T) > 3) { paso(&b, 1 / 60.); v = len(barco_vsup(&b)); } ver(v > 4.5 && v < 8, "velocidad de llegada con paracaídas (m/s)", v);
    suelta(&b, &p, COBALTO, v3(0, 0, 1), 4000, 200, 0); barco_etapa(&b, T); while (barco_altura(&b, T) > 3 && b.estado == S_VUELO) { paso(&b, 1 / 60.); v = len(barco_vsup(&b)); } ver(v > 7 && v < 25, "en el aire tenue frena, pero no basta solo (m/s)", v);
    Pila s = PILA(P_PARA, P_GORRION); orbita_en(&b, &s, GUIJA, v3(1.6e5, 0, 0), v3(0, 440, 0)); barco_etapa(&b, T); Orbita o = orbita(cuerpos[GUIJA].mu, b.r, b.vel); for (int i = 0; i < 6000; i++) paso(&b, 1 / 60.); ver(fabs(orbita(cuerpos[GUIJA].mu, b.r, b.vel).a - o.a) < 1, "sin aire el paracaídas no frena (m)", orbita(cuerpos[GUIJA].mu, b.r, b.vel).a - o.a);
}

static void energia(void)
{
    Pila p = PILA(P_MIRLO, P_S1); p.h[1].lat[1] = P_SOLAR + 1; p.h[1].nlat[1] = 2; orbita_en(&b, &p, LUMBRE, v3(1.5e10, 1e9, 0), v3(0, 8000, 0)); b.solares = 1; b.energia = 5; for (int i = 0; i < 600; i++) paso(&b, 1 / 60.); ver(isfinite(b.energia) && b.energia > 5, "paneles en órbita de la estrella: carga, sin NaN", b.energia);
    V3 sol = norm(mul(cuerpo_abs(BRISA, T), -1)), lado = norm(cross(Z, sol)); double r = 5e5, v = sqrt(cuerpos[BRISA].mu / r); float d[2]; for (int k = 0; k < 2; k++) { orbita_en(&b, &p, BRISA, mul(sol, k ? r : -r), mul(lado, v)); b.solares = 1; b.energia = 20; for (int i = 0; i < 300; i++) paso(&b, 1 / 60.); d[k] = b.energia - 20; } ver(d[0] < 0 && d[1] > 1, "a la sombra del planeta gasta; al sol carga", d[1] - d[0]);
    orbita_en(&b, &p, BRISA, mul(sol, -r), mul(lado, v)); b.solares = 0; b.energia = 0; b.gas = 1; mira(&b, lado); b.sas = SAS_RETRO; for (int i = 0; i < 600; i++) paso(&b, 1 / 60.); ver(len(b.w) < 1e-6, "sonda sin energía: no gira", len(b.w)); T += barco_railes(&b, T, 600); b.solares = 1; b.energia = 0; T += barco_railes(&b, T, 4000); ver(b.energia > 20, "en raíles los paneles la recargan", b.energia);
    suelta(&b, &p, BRISA, llano(), 3000, 200, 0); b.solares = 1; paso(&b, 1 / 60.); ver(!b.solares, "a gran velocidad en el aire los paneles se pliegan", b.qdin);
}

static void railes(void)
{
    Pila p = PILA(P_GORRION); double mu = cuerpos[BRISA].mu; Barco x, y; T = 0;
    orbita_en(&b, &p, BRISA, v3(6e5, 0, 0), v3(100, 1700, 300)); x = y = b; for (int i = 0; i < 3000 * 60; i++) barco_paso(&x, i / 60., 1 / 60., CERO); for (double t = 0; t < 3000;) t += barco_railes(&y, t, fmin(37, 3000 - t)); ver(len(sub(x.r, y.r)) < 5, "raíles frente a integración, 3000 s (m)", len(sub(x.r, y.r)));
    /* mismo resultado sea cual sea la aceleración del tiempo, cruzando a la luna y volviendo */
    double r0 = 4.7e5, ag = cuerpos[GUIJA].a, v = sqrt(2 * mu * (1 / r0 - 1 / (r0 + ag))); Tramo tr[4]; int nt = 0; double f = 0; for (int i = 0; i < 360; i++) { f = i * M_PI / 180; nt = trayectoria(BRISA, v3(r0 * cos(f), r0 * sin(f), 0), v3(-v * sin(f), v * cos(f), 0), 0, tr, 4); if (nt > 1 && tr[0].fin == FIN_ENCUENTRO && tr[1].fin == FIN_ESCAPE) break; }
    ver(nt > 2, "hay un sobrevuelo de la luna con salida, tramos", nt); V3 ref = CERO; double ds[] = {5, 300, 20000}, tent = 0, tsal = 0, fin = tr[1].t1 + 20000, peor = 0, pe = 0;
    for (int k = 0; k < 3; k++) { orbita_en(&x, &p, BRISA, tr[0].r, tr[0].v); int c = BRISA; for (double t = 0; t < fin;) { neventos = 0; t += barco_railes(&x, t, fmin(ds[k], fin - t)); if (x.cuerpo != c) { if (c == BRISA) tent = t; else tsal = t; c = x.cuerpo; } } pe = fmax(pe, fmax(fabs(tent - tr[0].t1), fabs(tsal - tr[1].t1))); if (!k) ref = x.r; else peor = fmax(peor, len(sub(ref, x.r))); }
    ver(pe < 1, "entra y sale de la luna cuando dice la predicción (s)", pe); ver(peor < 2000, "acelerar el tiempo no cambia el destino (m)", peor);
    /* interplanetario: el cruce con un planeta no se salta */
    /* Se parte de un punto a dos esferas de influencia del planeta helado, en rumbo de encuentro, y se retrocede 40 días. */
    double t1 = 2e7, t0 = t1 - 40 * 86400., so = cuerpos[COBALTO].soi; V3 pc, vc, r, u; cuerpo_estado(COBALTO, t1, &pc, &vc); V3 rad = norm(pc), tan = norm(vc); kepler(cuerpos[LUMBRE].mu, add(mad(pc, rad, -2 * so), mul(tan, 0.3 * so)), mad(vc, rad, 1100), t0 - t1, &r, &u); nt = trayectoria(LUMBRE, r, u, t0, tr, 4); int hay = tr[0].fin == FIN_ENCUENTRO && tr[0].destino == COBALTO; ver(hay, "la predicción ve el encuentro interplanetario (días)", (tr[0].t1 - t0) / 86400);
    double pasos[] = {600, 60000, 4e6}; for (int k = 0; k < 3 && hay; k++) { orbita_en(&x, &p, LUMBRE, r, u); double q = t0; for (int i = 0; i < 100000 && x.cuerpo == LUMBRE && q < tr[0].t1 + 1e6; i++) { neventos = 0; q += barco_railes(&x, q, pasos[k]); } ver(x.cuerpo == COBALTO && fabs(q - tr[0].t1) < 60, "llega al planeta helado cuando dice la predicción (s)", q - tr[0].t1); }
    /* la vuelta de la luna no se mete en el aire a grandes zancadas */
    double rp = 4.3e5, va = sqrt(2 * mu * (1 / 1.1e7 - 1 / (rp + 1.1e7))); orbita_en(&x, &p, BRISA, v3(1.1e7, 0, 0), v3(0, va, 0)); x.cuerpo = BRISA; double t = 1e4; /* lejos de las lunas en su momento */ for (int i = 0; i < 40000 && barco_en_railes(&x) && x.cuerpo == BRISA; i++) { neventos = 0; t += barco_railes(&x, t, 1000); } ver(x.cuerpo != BRISA || fabs(len(x.r) - 4.5e5) < 1, "los raíles paran justo al tocar el aire (m)", x.cuerpo == BRISA ? len(x.r) - 4.5e5 : 0);
    orbita_en(&x, &p, GUIJA, v3(1.6e5, 0, 0), v3(-400, 50, 0)); t = 0; while (barco_en_railes(&x)) t += barco_railes(&x, t, 60); ver(fabs(len(x.r) - 1.46e5) < 1, "y justo antes del relieve en una luna (m)", len(x.r) - 1.46e5);
    /* flota: tres años de una vez y a trozos */
    orbita_en(&x, &p, BRISA, v3(4.8e5, 0, 0), v3(0, 0, sqrt(mu / 4.8e5) * 1.02)); y = x; Orbita o = orbita(mu, x.r, x.vel); clock_t c0 = clock(); double anos = 3 * 365 * 86400.; int n = 0; for (t = 0; t < anos; n++) t += barco_railes(&x, t, 86400); for (t = 0; t < anos;) t += barco_railes(&y, t, anos - t); Orbita o1 = orbita(mu, x.r, x.vel); ver(fabs(o1.a - o.a) < 0.1 && fabs(o1.e - o.e) < 1e-7, "tres años en flota: la órbita no deriva (m)", o1.a - o.a); ver(len(sub(x.r, y.r)) < 500, "de golpe o día a día, mismo sitio (m)", len(sub(x.r, y.r))); ver(n < 1200, "llamadas por año de flota", n / 3.); printf("    %.1f ms\n", (clock() - c0) * 1e3 / CLOCKS_PER_SEC);
    orbita_en(&x, &p, LUMBRE, v3(1.7e10, 0, 0), v3(0, 7600, 500)); n = 0; for (t = 0; t < anos && n < 20000; n++) { neventos = 0; t += barco_railes(&x, t, anos - t); } ver(t >= anos && isfinite(len(x.r)), "tres años alrededor de la estrella, llamadas", n);
}

static void nodos(void)
{
    Pila p = PILA(P_GARZA, P_S1, P_COLIBRI); double mu = cuerpos[BRISA].mu; char s[90];
    for (int k = 0; k < 2; k++) {
        orbita_en(&b, &p, BRISA, v3(6e5, 0, 0), v3(100, k ? 3000 : 1900, 200)); b.nodo = 1; b.nodo_t = T + 900; b.nodo_dv = v3(50, -20, 30); V3 r, v, q, w; int c; V3 d = nodo_dv_mundo(&b, T, &c, &r, &v); kepler(mu, b.r, b.vel, 900, &q, &w);
        int ok = c == BRISA && len(sub(r, q)) < 1 && len(sub(v, w)) < 0.01 && fabs(dot(d, norm(v)) - 50) < 1e-6 && fabs(dot(d, norm(cross(r, v))) + 20) < 1e-6 && fabs(len(d) - sqrt(2500 + 400 + 900)) < 1e-6 && dot(cross(norm(v), norm(cross(r, v))), r) > 0; snprintf(s, sizeof s, "nodo en órbita %s: estado y ejes", k ? "hiperbólica" : "elíptica"); ver(ok, s, len(sub(r, q)));
        /* ejecutarlo de verdad */
        b.sas = SAS_NODO; double t0 = T; while (T < t0 + 890) { if (T - t0 < 60) paso(&b, 1 / 30.); else T += barco_railes(&b, T, fmin(20, t0 + 890 - T)); b.sas = SAS_NODO; } ver(dot(eje(&b), norm(d)) > 0.9995, "   el SAS apunta a la maniobra", dot(eje(&b), norm(d)));
        b.nodo_inic = 1; b.nodo_resto = d; b.gas = 1; barco_etapa(&b, T); V3 v0 = b.vel; (void)v0; int n = 0; while (len(b.nodo_resto) > 0.4 && n++ < 6000) { b.gas = len(b.nodo_resto) < 3 ? 0.1f : 1; paso(&b, 1 / 60.); } b.gas = 0; paso(&b, 1 / 60.); Orbita o = orbita(mu, b.r, b.vel), id = orbita(mu, r, add(v, d)); ver(len(b.nodo_resto) < 0.5 && fabs(o.e - id.e) < 0.005, "   quemada real frente a impulso ideal (excentricidad)", o.e - id.e);
    }
    /* un nodo más allá del cambio de esfera se mide en el cuerpo al que llega */
    double r0 = 4.7e5, ag = cuerpos[GUIJA].a, v = sqrt(2 * mu * (1 / r0 - 1 / (r0 + ag))); Tramo tr[4]; for (int i = 0; i < 360; i++) { double f = i * M_PI / 180; T = 0; trayectoria(BRISA, v3(r0 * cos(f), r0 * sin(f), 0), v3(-v * sin(f), v * cos(f), 0), 0, tr, 4); if (tr[0].fin == FIN_ENCUENTRO) break; } orbita_en(&b, &p, BRISA, tr[0].r, tr[0].v); b.nodo = 1; b.nodo_t = tr[0].t1 + 500; b.nodo_dv = v3(-10, 0, 0); int c; V3 r; nodo_dv_mundo(&b, 0, &c, &r, NULL); ver(c == GUIJA && len(r) < cuerpos[GUIJA].soi, "nodo tras el cambio de esfera", c);
}

static void rendimiento(void)
{
    struct timespec a, z; const char *n[] = {"subiendo en el aire", "en órbita con nodo", "junto al suelo"}; Pila p = PILA(P_PARA, P_GORRION, P_ESCS, P_SEPS, P_S3, P_CHISPA, P_SEPS, P_S3, P_S3, P_S3, P_S2, P_YUNQUE); p.h[8].lat[0] = P_LTRU + 1; p.h[8].nlat[0] = 2;
    for (int k = 0; k < 3; k++) { int N = 60000; clock_gettime(CLOCK_MONOTONIC, &a); for (int i = 0; i < N; i++) { if (i % 300 == 0) { if (k == 1) { orbita_en(&b, &p, BRISA, v3(5e5, 0, 0), v3(0, 1800, 0)); b.nodo = 1; b.nodo_t = T + 600; b.nodo_dv.x = 100; b.sas = SAS_NODO; } else suelta(&b, &p, BRISA, llano(), k ? 30 : 9000, k ? 2 : -400, 0); b.sas = k == 1 ? SAS_NODO : SAS_FIJO; } neventos = 0; paso(&b, 1 / 60.); } clock_gettime(CLOCK_MONOTONIC, &z); double seg = (z.tv_sec - a.tv_sec) + (z.tv_nsec - a.tv_nsec) / 1e9; char s[90]; snprintf(s, sizeof s, "pasos por segundo %s (en este PC)", n[k]); ver(N / seg > 20000, s, N / seg); }
}
int main(int argc, char **argv)
{
    static const struct { const char *n; void (*f)(void); } g[] = {{"contacto", contacto}, {"rampa", rampa}, {"piezas", piezas_sueltas}, {"propulsion", propulsion}, {"separacion", separacion}, {"libre", libre}, {"azar", azarosas}, {"giro", giro}, {"calor", calor}, {"paracaidas", paracaidas}, {"energia", energia}, {"railes", railes}, {"nodos", nodos}, {"rendimiento", rendimiento}};
    mundo_iniciar(); for (int i = 0; i < LEN(g); i++) if (argc < 2 || !strcmp(argv[1], g[i].n)) { printf("\n[%s]\n", g[i].n); T = 1000; g[i].f(); }
    printf("\n%s\n", mal ? "HAY FALLOS" : "Todo bien"); return mal ? 1 : 0;
}
