/* Vuela cohetes con un piloto automático y comprueba el resultado. */
#include "../src/nave.h"
static int mal; static void ver(int ok, const char *q, double x) { printf("%s %-56s %.6g\n", ok ? "OK " : "MAL", q, x); mal += !ok; }
static double T;
static void pon(Plano *p, int z, int l0, int n0, int l1, int n1) { int i = p->n++; p->h[i].p = z; p->h[i].lat[0] = l0 + 1; p->h[i].nlat[0] = n0; p->h[i].lat[1] = l1 + 1; p->h[i].nlat[1] = n1; if (!n0) p->h[i].lat[0] = 0; if (!n1) p->h[i].lat[1] = 0; }
static void info(const Plano *p) { Nave v; Etapa e[8]; nave_de_plano(&v, p); int n = etapas(&v, 9.81, e, 8); float com; printf("\n%s: %.1f t, %d fondos, alto %.1f m, aviso: %s\n", p->nombre, nave_masa(&v, &com, NULL, NULL), plano_precio(p), nave_alto(&v), plano_aviso(p) ? plano_aviso(p) : "-"); for (int i = 0; i < n; i++) printf("   etapa %d: dv %.0f  twr %.2f  %.0f s  %.1f t\n", i + 1, e[i].dv, e[i].twr, e[i].t, e[i].masa); }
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
        else for (int i = seg_inicio(&b->v); i < b->v.n; i++) if (b->v.h[i].est & E_LENC && b->v.h[i].lcomb <= 0) { barco_etapa(b, T); break; }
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
static int baja(Barco *b) /* entrada y aterrizaje con paracaídas */
{
    double ini = T, tmax = 0, gmax = 0; int para = 0; b->sas = SAS_RETRO;
    while (b->estado == S_VUELO && T - ini < 8000 && !perdida) {
        if (barco_en_railes(b)) { T += barco_railes(b, T, 1); continue; }
        double alt = barco_altura(b, T), v = len(barco_vsup(b)); if (!para && alt < 5000 && v < 280) { while (siguiente_accion(&b->v) == ACC_SEPARAR) barco_etapa(b, T); if (siguiente_accion(&b->v) == ACC_PARACAIDAS) { barco_etapa(b, T); para = 1; b->sas = SAS_NO; } }
        for (int i = 0; i < b->v.n; i++) if (b->v.h[i].temp > tmax) tmax = b->v.h[i].temp;
        if (b->g > gmax) gmax = b->g;
        int s = alt < 60 ? 8 : 1; for (int i = 0; i < s && b->estado == S_VUELO; i++) paso(b, 1 / 60.0 / s, v3(0, 0, 0));
    }
    printf("   bajada: %.0f s, T max %.0f K, G max %.1f, estado %d, piezas %d\n", T - ini, tmax, gmax, b->estado, b->v.n); return b->estado == S_POSADA;
}
int main(void)
{
    mundo_iniciar(); static Barco b;
    Plano a = {.nombre = "Primer salto"}; pon(&a, P_PARA, 0, 0, 0, 0); pon(&a, P_GORRION, 0, 0, 0, 0); pon(&a, P_PETARDO, P_ALETA, 3, 0, 0); info(&a);
    barco_en_rampa(&b, &a, T); for (int i = 0; i < 600; i++) paso(&b, 1 / 60.0, v3(0, 0, 0)); ver(b.estado == S_POSADA && b.v.n == 3, "quieta en la rampa 10 s", len(barco_vsup(&b)));
    barco_etapa(&b, T); double ap = 0; double ini = T; while (T - ini < 200 && dot(b.r, b.vel) >= 0 && !perdida) { paso(&b, 1 / 60.0, v3(0, 0, 0)); ap = fmax(ap, len(b.r) - 4e5); } ver(ap > 4000 && ap < 50000, "Primer salto: altura (m)", ap);
    ver(baja(&b), "Primer salto: vuelve entero", b.v.n);
    ver(!explo && !rotura, "sin roturas", explo + rotura);
    Plano d = {.nombre = "Golondrina"}; pon(&d, P_PARA, 0, 0, 0, 0); pon(&d, P_GORRION, 0, 0, P_TERMO, 1); pon(&d, P_ESCS, 0, 0, 0, 0); pon(&d, P_SEPS, 0, 0, 0, 0); pon(&d, P_S2, 0, 0, 0, 0); pon(&d, P_S1, 0, 0, 0, 0); pon(&d, P_CHISPA, 0, 0, 0, 0); pon(&d, P_SEPS, 0, 0, 0, 0); pon(&d, P_S3, 0, 0, 0, 0); pon(&d, P_S3, P_ALETA, 4, 0, 0); pon(&d, P_YUNQUE, 0, 0, 0, 0); info(&d);
    T = 5000; perdida = explo = rotura = 0; barco_en_rampa(&b, &d, T); ver(orbita_auto(&b, 72000), "Golondrina llega a órbita", rotura);
    b.sas = SAS_RETRO; for (int i = 0; i < 1500; i++) paso(&b, 1 / 60.0, v3(0, 0, 0)); ver(dot(qrot(b.q, v3(0, 0, 1)), norm(b.vel)) < -0.999, "SAS retrógrado alineado", dot(qrot(b.q, v3(0, 0, 1)), norm(b.vel)));
    Orbita o1 = orbita(cuerpos[BRISA].mu, b.r, b.vel); for (int i = 0; i < 2000; i++) T += barco_railes(&b, T, 50); Orbita o2 = orbita(cuerpos[BRISA].mu, b.r, b.vel); ver(fabs(o1.a - o2.a) < 1, "la órbita no deriva tras 100000 s (m)", o2.a - o1.a);
    b.gas = 1; for (int i = 0; i < 60 * 200; i++) { Orbita o = orbita(cuerpos[BRISA].mu, b.r, b.vel); if (o.pe < 4.22e5) break; paso(&b, 1 / 60.0, v3(0, 0, 0)); } b.gas = 0; paso(&b, 1 / 60.0, v3(0, 0, 0)); while (siguiente_accion(&b.v) == ACC_SEPARAR) barco_etapa(&b, T); explo = 0;
    ver(baja(&b) && !perdida, "vuelve de órbita con escudo", b.v.n);
    /* sin escudo, de órbita, no debe salir gratis */
    Plano g = {.nombre = "Cigüeña"}; pon(&g, P_PARA, 0, 0, 0, 0); pon(&g, P_GORRION, 0, 0, P_TERMO, 1); pon(&g, P_ESCS, 0, 0, 0, 0); pon(&g, P_SEPS, 0, 0, 0, 0); pon(&g, P_S3, P_PATA, 4, P_SOLAR, 2); pon(&g, P_CHISPA, 0, 0, 0, 0); pon(&g, P_SEPS, 0, 0, 0, 0); pon(&g, P_S3, 0, 0, 0, 0); pon(&g, P_CHISPA, 0, 0, 0, 0); pon(&g, P_SEPS, 0, 0, 0, 0); pon(&g, P_S3, 0, 0, 0, 0); pon(&g, P_S3, P_LTRU, 2, 0, 0); pon(&g, P_S2, P_ALETAM, 4, 0, 0); pon(&g, P_YUNQUE, 0, 0, 0, 0); info(&g);
    T = 9000; perdida = explo = rotura = 0; barco_en_rampa(&b, &g, T); ver(orbita_auto(&b, 72000), "Cigüeña llega a órbita", rotura);
    /* descenso en Guija */
    static Barco l; l = b; while (siguiente_accion(&l.v) == ACC_SEPARAR && l.v.n > 6) barco_etapa(&l, T); l.cuerpo = GUIJA; l.patas = 1; V3 n = norm(v3(0.3, 0.8, 0.1)); double hs = suelo(GUIJA, a_fijo(GUIJA, n, T)); l.r = mul(n, 1.4e5 + hs + 4000); l.vel = mad(v3(-cuerpos[GUIJA].giro * l.r.y, cuerpos[GUIJA].giro * l.r.x, 0), n, -20); l.estado = S_VUELO; l.sas = SAS_RETRO; l.v.h[l.v.n - 1].est |= E_ENC; l.gas = 0; V3 z = n, y = norm(cross(z, v3(0, 0, 1))); l.q = qbase(cross(y, z), y, z); l.w = v3(0, 0, 0); perdida = explo = 0; double i0 = T; 
    while (l.estado == S_VUELO && T - i0 < 600 && !perdida) { double al = barco_altura(&l, T), vv = -dot(barco_vsup(&l), norm(l.r)), m = nave_masa(&l.v, NULL, NULL, NULL), amax = empuje_disponible(&l) / m, q = al < 3 ? 1.5 : sqrt(2 * 0.55 * (amax - 1.5) * al) * 0.85 + 1; l.gas = al < 0.3 && vv < 2 ? 0 : clampd((vv - q) * 2 + 1.5 / amax, 0, 1); if (al < 15) l.sas = SAS_FIJO, apunta(&l, norm(l.r)); paso(&l, 1 / 240.0, v3(0, 0, 0)); }
    ver(l.estado == S_POSADA && !explo, "se posa en Guija con patas", dot(qrot(l.q, v3(0, 0, 1)), norm(l.r)));
    l.gas = 1; for (int i = 0; i < 600; i++) paso(&l, 1 / 60.0, v3(0, 0, 0)); ver(l.estado == S_VUELO && barco_altura(&l, T) > 100, "y vuelve a despegar (m)", barco_altura(&l, T));
    return mal ? 1 : 0;
}
