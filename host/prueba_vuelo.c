/* Vuela cohetes con un piloto automático y comprueba el resultado. */
#include "../src/nave.h"
#include "pila.h"
static int mal; static void ver(int ok, const char *q, double x) { printf("%s %-56s %.6g\n", ok ? "OK " : "MAL", q, x); mal += !ok; }
static double T;
static void pon(Pila *p, int z, int l0, int n0, int l1, int n1) { int i = p->n++; p->h[i].p = z; p->h[i].lat[0] = l0 + 1; p->h[i].nlat[0] = n0; p->h[i].lat[1] = l1 + 1; p->h[i].nlat[1] = n1; if (!n0) p->h[i].lat[0] = 0; if (!n1) p->h[i].lat[1] = 0; }
static void info(const Pila *p) { Nave v; Etapa e[8]; nave_de_plano(&v, p); int n = etapas(&v, 9.81, e, 8); float com; printf("\n%s: %.1f t, %d fondos, alto %.1f m, aviso: %s\n", p->nombre, nave_masa(&v, &com, NULL, NULL), plano_precio(p), nave_alto(&v), plano_aviso(p) ? plano_aviso(p) : "-"); for (int i = 0; i < n; i++) printf("   etapa %d: dv %.0f  twr %.2f  %.0f s  %.1f t\n", i + 1, e[i].dv, e[i].twr, e[i].t, e[i].masa); }
static int perdida, explo, rotura; static void paso(Barco *b, double h, V3 m) { neventos = 0; barco_paso(b, T, h, m); T += h; for (int i = 0; i < neventos; i++) { perdida += eventos[i].tipo == EV_PERDIDA; explo += eventos[i].tipo == EV_EXPLOTA; rotura += eventos[i].tipo == EV_ROTURA; } }
static int sin_comb(const Barco *b) { return b->empuje <= 0; }
static void apunta(Barco *b, V3 d) { V3 z = norm(d), y = norm(cross(z, v3(0.01, 0.02, 1))); b->qsas = qbase(cross(y, z), y, z); V3 zz = qrot(b->q, v3(0, 0, 1)); Q giro; V3 e = cross(zz, z); double s = len(e); if (s < 1e-9) return; giro = qaxis(mul(e, 1 / s), atan2(s, dot(zz, z))); b->qsas = qmul(giro, b->q); }
static int orbita_auto(Barco *b, double obj)
{
    b->gas = 1; barco_etapa(b, T); double ini = T, qmax = 0;
    while (T - ini < 900 && !perdida) {
        const Cuerpo *c = &cuerpos[b->cuerpo]; double alt = len(b->r) - c->radio; V3 up = norm(b->r), este = norm(cross(v3(0, 0, 1), up)); Orbita o = orbita(c->mu, b->r, b->vel);
        double ang = alt < 300 ? 0 : 88 * pow(clampd((alt - 300) / 42000, 0, 1), 0.52); ang *= M_PI / 180; apunta(b, add(mul(up, cos(ang)), mul(este, sin(ang))));
        if (b->qdin > qmax) qmax = b->qdin;
        if (o.ap - c->radio > obj) break;
        if (b->estado == S_VUELO && sin_comb(b)) { if (siguiente_accion(&b->v) == ACC_PARACAIDAS) return 0; barco_etapa(b, T); }
        else if (siguiente_accion(&b->v) == ACC_LATERALES && etapa_gastada(&b->v)) barco_etapa(b, T);
        paso(b, 1 / 60.0, v3(0, 0, 0));
    }
    printf("   corte a %.0f s, alt %.1f km, qmax %.0f Pa\n", T - ini, (len(b->r) - cuerpos[BRISA].radio) / 1000, qmax);
    b->gas = 0; b->sas = SAS_PRO; double a = 0;
    while (!perdida && T - ini < 4000) { Orbita o = orbita(cuerpos[BRISA].mu, b->r, b->vel); a = o.tpe - o.per / 2; if (a < 0) a += o.per; double vc = sqrt(cuerpos[BRISA].mu / o.ap), va = o.h / o.ap; double m = nave_masa(&b->v, NULL, NULL, NULL), tq = (vc - va) * m / fmax(empuje_disponible(b), 1); if (a < tq / 2 + 1 || a > o.per - 30) break; if (barco_en_railes(b)) T += barco_railes(b, T, 0.5); else paso(b, 1 / 30.0, v3(0, 0, 0)); if (barco_en_railes(b)) for (int i = 0; i < 2; i++) { paso(b, 1 / 60.0, v3(0, 0, 0)); } }
    b->gas = 1; double pe0 = -1e9;
    for (int i = 0; i < 60 * 400 && !perdida; i++) { Orbita o = orbita(cuerpos[BRISA].mu, b->r, b->vel); double pe = o.pe - cuerpos[BRISA].radio; V3 up = norm(b->r), este = norm(cross(v3(0, 0, 1), up)); double vr = dot(b->vel, up); apunta(b, mad(este, up, clampd(-vr / 150, -0.5, 0.5))); b->sas = SAS_FIJO; if (pe > 60000 && pe < pe0) break; if (pe > obj * 0.93) break; pe0 = pe; if (sin_comb(b) && i > 5) { if (siguiente_accion(&b->v) == ACC_PARACAIDAS || siguiente_accion(&b->v) == ACC_NADA) break; barco_etapa(b, T); } paso(b, 1 / 60.0, v3(0, 0, 0)); }
    b->gas = 0; paso(b, 1 / 60.0, v3(0, 0, 0)); Orbita o = orbita(cuerpos[BRISA].mu, b->r, b->vel); printf("   órbita %.1f x %.1f km  inclinación %.2f\n", (o.pe - cuerpos[BRISA].radio) / 1000, (o.ap - cuerpos[BRISA].radio) / 1000, o.incl * 57.3);
    Etapa e[8]; int n = etapas(&b->v, 9.81, e, 8); double dv = 0; for (int i = 0; i < n; i++) dv += e[i].dv; printf("   dv restante %.0f m/s\n", dv);
    return o.pe > cuerpos[BRISA].radio + 50000;
}
static double ug, uv; /* de la última bajada: g máxima y velocidad de llegada */
static int baja(Barco *b) /* entrada y aterrizaje con paracaídas */
{
    double ini = T, tmax = 0, gmax = 0; int para = 0; b->sas = SAS_RETRO;
    while (b->estado == S_VUELO && T - ini < 8000 && !perdida) {
        if (barco_en_railes(b)) { T += barco_railes(b, T, 1); continue; }
        double alt = barco_altura(b, T), v = len(barco_vsup(b)); if (!para && alt < 5000 && v < 400) { while (siguiente_accion(&b->v) == ACC_SEPARAR) barco_etapa(b, T); if (siguiente_accion(&b->v) == ACC_PARACAIDAS) { barco_etapa(b, T); para = 1; b->sas = SAS_NO; } }
        for (int i = 0; i < b->v.n; i++) if (b->v.h[i].temp > tmax) tmax = b->v.h[i].temp;
        if (b->g > gmax) gmax = b->g;
        if (alt > 0.5) uv = v;
        int s = alt < 60 ? 8 : 1; for (int i = 0; i < s && b->estado == S_VUELO; i++) paso(b, 1 / 60.0 / s, v3(0, 0, 0));
    }
    ug = gmax; printf("   bajada: %.0f s, T max %.0f K, G max %.1f, estado %d, piezas %d\n", T - ini, tmax, gmax, b->estado, b->v.n); return b->estado == S_POSADA;
}
int main(void)
{
    mundo_iniciar(); static Barco b;
    Pila a = {.nombre = "Primer salto"}; pon(&a, P_PARA, 0, 0, 0, 0); pon(&a, P_GORRION, 0, 0, 0, 0); pon(&a, P_PETARDO, P_ALETA, 3, 0, 0); info(&a);
    barco_en_rampa(&b, &a, T); for (int i = 0; i < 600; i++) paso(&b, 1 / 60.0, v3(0, 0, 0)); ver(b.estado == S_POSADA && en_pila(&b.v) == 3 && b.v.n == 4, "quieta en la rampa 10 s", len(barco_vsup(&b)));
    barco_etapa(&b, T); double ap = 0; double ini = T; while (T - ini < 200 && (b.estado == S_POSADA || dot(b.r, b.vel) >= 0) && !perdida) { paso(&b, 1 / 60.0, v3(0, 0, 0)); ap = fmax(ap, len(b.r) - 4e5); } ver(ap > 4000 && ap < 50000, "Primer salto: altura (m)", ap);
    ver(baja(&b), "Primer salto: vuelve entero", b.v.n);
    ver(ug < 15, "   el paracaídas la voltea a gran velocidad sin pasarse (g)", ug); ver(uv > 3 && uv < 9, "   llega al suelo despacio (m/s)", uv);
    ver(!explo && !rotura, "sin roturas", explo + rotura);
    /* en el primer vuelo no hay una altura mala para abrir el paracaídas, ni con SAS ni sin él */
    int vivas = 0; double ab[] = {28000, 20000, 15000, 10000, 7000, 5000, 3000, 1500, 700}; for (int k = 0; k < 18; k++) { T = 0; barco_en_rampa(&b, &a, T); barco_etapa(&b, T); int cae = 0, abierto = 0; while (T < 900 && b.estado != S_PERDIDA && !(cae && b.estado == S_POSADA)) { if (b.estado == S_VUELO && dot(b.r, b.vel) < 0) cae = 1; if (cae && k > 8) b.sas = SAS_RETRO; if (cae && !abierto && barco_altura(&b, T) < ab[k % 9]) { barco_etapa(&b, T); abierto = 1; } paso(&b, 1 / 60., v3(0, 0, 0)); } vivas += b.estado == S_POSADA && en_pila(&b.v) == 3 && b.v.n == 4; } ver(vivas == 18, "Primer salto: se salva abriendo a cualquier altura", vivas); perdida = explo = rotura = 0;
    /* el mismo ascenso con pasos distintos */
    double fin[3][2]; for (int k = 0; k < 3; k++) { Pila e = {.nombre = "Paso"}; pon(&e, P_PARA, 0, 0, 0, 0); pon(&e, P_GORRION, 0, 0, 0, 0); pon(&e, P_S3, 0, 0, 0, 0); pon(&e, P_S3, P_ALETA, 4, 0, 0); pon(&e, P_YUNQUE, 0, 0, 0, 0); T = 0; barco_en_rampa(&b, &e, T); b.gas = 1; barco_etapa(&b, T); double h = k == 0 ? 1 / 60. : k == 1 ? 1 / 30. : 1 / 20.; for (int i = 0; i < (int)(60 / h + 0.5); i++) { V3 up = norm(b.r); apunta(&b, mad(up, norm(cross(v3(0, 0, 1), up)), T < 8 ? 0 : 0.3)); paso(&b, h, v3(0, 0, 0)); } fin[k][0] = len(b.r) - cuerpos[BRISA].radio; fin[k][1] = len(b.vel); }
    double da = fmax(fabs(fin[1][0] - fin[0][0]), fabs(fin[2][0] - fin[0][0])) / fin[0][0], dv = fmax(fabs(fin[1][1] - fin[0][1]), fabs(fin[2][1] - fin[0][1])) / fin[0][1]; ver(da < 0.02 && dv < 0.02 && fin[0][0] > 3000, "60 s de ascenso a 1/60, 1/30 y 1/20: diferencia (%)", fmax(da, dv) * 100);
    /* una nave muy alta y delgada: quieta en la rampa y sube recta */
    { Pila e = {.nombre = "Aguja"}; pon(&e, P_PARA, 0, 0, 0, 0); pon(&e, P_GORRION, 0, 0, 0, 0); for (int i = 0; i < 8; i++) pon(&e, P_S3, 0, 0, 0, 0); pon(&e, P_S3, P_LTRU, 4, 0, 0); pon(&e, P_YUNQUE, P_ALETAM, 4, 0, 0); info(&e); T = 0; perdida = explo = rotura = 0; barco_en_rampa(&b, &e, T); for (int i = 0; i < 1200; i++) paso(&b, 1 / 60., v3(0, 0, 0)); V3 z = qrot(b.q, v3(0, 0, 1)); ver(b.estado == S_POSADA && !rotura && dot(z, norm(b.r)) > 0.9999, "nave muy alta: quieta en la rampa", dot(z, norm(b.r)));
      b.gas = 1; barco_etapa(&b, T); for (int i = 0; i < 40 * 60; i++) paso(&b, 1 / 60., v3(0, 0, 0)); ver(b.estado == S_VUELO && !rotura && !explo && dot(qrot(b.q, v3(0, 0, 1)), norm(b.r)) > 0.98 && barco_altura(&b, T) > 500, "   y sube recta 40 s (m)", barco_altura(&b, T)); perdida = explo = rotura = 0; }
    Pila d = {.nombre = "Golondrina"}; pon(&d, P_PARA, 0, 0, 0, 0); pon(&d, P_GORRION, 0, 0, P_TERMO, 1); pon(&d, P_ESCS, 0, 0, 0, 0); pon(&d, P_SEPS, 0, 0, 0, 0); pon(&d, P_S2, 0, 0, 0, 0); pon(&d, P_S1, 0, 0, 0, 0); pon(&d, P_CHISPA, 0, 0, 0, 0); pon(&d, P_SEPS, 0, 0, 0, 0); pon(&d, P_S3, 0, 0, 0, 0); pon(&d, P_S3, P_ALETA, 4, 0, 0); pon(&d, P_YUNQUE, 0, 0, 0, 0); info(&d);
    T = 5000; perdida = explo = rotura = 0; barco_en_rampa(&b, &d, T); ver(orbita_auto(&b, 72000), "Golondrina llega a órbita", rotura);
    b.sas = SAS_RETRO; for (int i = 0; i < 1500; i++) paso(&b, 1 / 60.0, v3(0, 0, 0)); ver(dot(qrot(b.q, v3(0, 0, 1)), norm(b.vel)) < -0.999, "SAS retrógrado alineado", dot(qrot(b.q, v3(0, 0, 1)), norm(b.vel)));
    Orbita o1 = orbita(cuerpos[BRISA].mu, b.r, b.vel); for (int i = 0; i < 2000; i++) T += barco_railes(&b, T, 50); Orbita o2 = orbita(cuerpos[BRISA].mu, b.r, b.vel); ver(fabs(o1.a - o2.a) < 1, "la órbita no deriva tras 100000 s (m)", o2.a - o1.a);
    b.gas = 1; for (int i = 0; i < 60 * 200; i++) { Orbita o = orbita(cuerpos[BRISA].mu, b.r, b.vel); if (o.pe < 4.22e5) break; paso(&b, 1 / 60.0, v3(0, 0, 0)); } b.gas = 0; paso(&b, 1 / 60.0, v3(0, 0, 0)); while (siguiente_accion(&b.v) == ACC_SEPARAR) barco_etapa(&b, T); explo = 0;
    ver(baja(&b) && !perdida, "vuelve de órbita con escudo", b.v.n);
    /* sin escudo, de órbita, no debe salir gratis */
    Pila g = {.nombre = "Cigüeña"}; pon(&g, P_PARA, 0, 0, 0, 0); pon(&g, P_GORRION, 0, 0, P_TERMO, 1); pon(&g, P_ESCS, 0, 0, 0, 0); pon(&g, P_SEPS, 0, 0, 0, 0); pon(&g, P_S3, P_PATA, 4, P_SOLAR, 2); pon(&g, P_CHISPA, 0, 0, 0, 0); pon(&g, P_SEPS, 0, 0, 0, 0); pon(&g, P_S3, 0, 0, 0, 0); pon(&g, P_CHISPA, 0, 0, 0, 0); pon(&g, P_SEPS, 0, 0, 0, 0); pon(&g, P_S3, 0, 0, 0, 0); pon(&g, P_S3, P_LTRU, 2, 0, 0); pon(&g, P_S2, P_ALETAM, 4, 0, 0); pon(&g, P_YUNQUE, 0, 0, 0, 0); info(&g);
    T = 9000; perdida = explo = rotura = 0; barco_en_rampa(&b, &g, T); ver(orbita_auto(&b, 72000), "Cigüeña llega a órbita", rotura);
    /* descenso en la luna */
    static Barco l; l = b; while (siguiente_accion(&l.v) == ACC_SEPARAR && en_pila(&l.v) > 6) barco_etapa(&l, T); l.cuerpo = GUIJA; l.patas = 1; V3 n = norm(v3(0.3, 0.8, 0.1)); double hs = suelo(GUIJA, a_fijo(GUIJA, n, T)); l.r = mul(n, 1.4e5 + hs + 4000); l.vel = mad(v3(-cuerpos[GUIJA].giro * l.r.y, cuerpos[GUIJA].giro * l.r.x, 0), n, -20); l.estado = S_VUELO; l.sas = SAS_RETRO; l.v.h[de_abajo(&l.v)].est |= E_ENC; l.gas = 0; V3 z = n, y = norm(cross(z, v3(0, 0, 1))); l.q = qbase(cross(y, z), y, z); l.w = v3(0, 0, 0); perdida = explo = 0; double i0 = T; 
    while (l.estado == S_VUELO && T - i0 < 600 && !perdida) { double al = barco_altura(&l, T), vv = -dot(barco_vsup(&l), norm(l.r)), m = nave_masa(&l.v, NULL, NULL, NULL), amax = empuje_disponible(&l) / m, q = al < 3 ? 1.5 : sqrt(2 * 0.55 * (amax - 1.5) * al) * 0.85 + 1; l.gas = al < 0.3 && vv < 2 ? 0 : clampd((vv - q) * 2 + 1.5 / amax, 0, 1); if (al < 15) l.sas = SAS_FIJO, apunta(&l, norm(l.r)); paso(&l, 1 / 240.0, v3(0, 0, 0)); }
    printf("   %s\n", cuerpos[GUIJA].nombre); ver(l.estado == S_POSADA && !explo, "se posa en la luna con patas", dot(qrot(l.q, v3(0, 0, 1)), norm(l.r)));
    l.gas = 1; for (int i = 0; i < 600; i++) paso(&l, 1 / 60.0, v3(0, 0, 0)); ver(l.estado == S_VUELO && barco_altura(&l, T) > 100, "y vuelve a despegar (m)", barco_altura(&l, T));
    return mal ? 1 : 0;
}
