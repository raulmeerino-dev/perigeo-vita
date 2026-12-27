/* Comprueba la mecánica orbital. Sale con 1 si algo falla. */
#include "../src/mundo.h"
static int mal;
static void ver(int ok, const char *q, double x) { printf("%s %-52s %.6g\n", ok ? "OK " : "MAL", q, x); mal += !ok; }
static int finito(V3 a) { return isfinite(a.x) && isfinite(a.y) && isfinite(a.z); }
static V3 acel(double mu, V3 r) { double d = len(r); return mul(r, -mu / (d * d * d)); }
/* Referencia independiente: Runge-Kutta de cuarto orden con paso según la distancia. */
static void rk4(double mu, V3 *r, V3 *v, double dt)
{
    double t = 0; while (t < dt) {
        double h = fmin(dt - t, 0.002 * sqrt(pow(len(*r), 3) / mu)); V3 k1 = *v, a1 = acel(mu, *r), k2 = mad(*v, a1, h / 2), a2 = acel(mu, mad(*r, k1, h / 2)), k3 = mad(*v, a2, h / 2), a3 = acel(mu, mad(*r, k2, h / 2)), k4 = mad(*v, a3, h), a4 = acel(mu, mad(*r, k3, h));
        *r = mad(*r, add(add(k1, k4), mul(add(k2, k3), 2)), h / 6); *v = mad(*v, add(add(a1, a4), mul(add(a2, a3), 2)), h / 6); t += h;
    }
}
static void especiales(void)
{
    double mu = cuerpos[BRISA].mu, R = 6e5, vc = sqrt(mu / R), ve = vc * sqrt(2);
    const struct { const char *n; V3 r, v; } c[] = {
        {"circular ecuatorial", {R, 0, 0}, {0, vc, 0}}, {"casi circular", {R, 0, 0}, {1e-9, vc * (1 + 1e-10), 0}}, {"circular polar", {R, 0, 0}, {0, 0, vc}}, {"circular retrógrada", {0, R, 0}, {vc, 0, 0}},
        {"elíptica inclinada", {R, 1e4, 2e4}, {100, vc * 1.1, 500}}, {"muy excéntrica", {R, 0, 0}, {10, ve * 0.9999, 0}}, {"casi parabólica, dentro", {R, 0, 0}, {0, ve * (1 - 1e-10), 0}}, {"parabólica", {R, 0, 0}, {0, ve, 0}}, {"parabólica bajando", {R, 0, 0}, {-ve * 0.6, ve * 0.8, 0}},
        {"casi parabólica, fuera", {R, 0, 0}, {0, 0, ve * (1 + 1e-10)}}, {"hiperbólica", {R, 0, 0}, {0, ve * 1.3, 200}}, {"hiperbólica bajando", {9e6, 1e6, 0}, {-900, 0, 100}},
        {"radial subiendo", {R, 0, 0}, {vc, 0, 0}}, {"radial por el eje z", {0, 0, R}, {0, 0, vc}}, {"radial cayendo", {9e5, 9e5, 0}, {-300, -300, 0}}, {"radial de escape", {0, R, 0}, {0, ve * 1.2, 0}}, {"radial parabólica", {0, R, 0}, {0, ve, 0}}, {"en reposo", {R, 0, 0}, {0, 0, 0}},
    };
    for (int i = 0; i < LEN(c); i++) {
        Orbita o = orbita(mu, c[i].r, c[i].v); V3 r, v, q = c[i].r, w = c[i].v; char s[80]; double dt = fabs(dot(cross(c[i].r, c[i].v), v3(1, 1, 1))) < 1 ? 150 : 5000;
        int ok = isfinite(o.a) + isfinite(o.e) + isfinite(o.incl) + isfinite(o.pe) + isfinite(o.nu) + isfinite(o.tpe) + isfinite(o.h) + finito(o.ex) + finito(o.ey) + finito(o.en) >= 9 && !isnan(o.ap) && !isnan(o.per) && !isnan(o.a) && (o.e < 1) == isfinite(o.per);
        for (double f = -3; f <= 3; f += 0.5) ok &= finito(orbita_punto(&o, f)) && isfinite(orbita_tiempo(&o, f));
        kepler(mu, c[i].r, c[i].v, o.tpe, &r, &v); double e = o.pe > 1 ? fabs(len(r) - o.pe) / o.pe : len(r) / R; ok &= e < 1e-4;
        kepler(mu, c[i].r, c[i].v, dt, &r, &v); rk4(mu, &q, &w, dt); double d = len(sub(r, q)) / len(q); ok &= d < 1e-7 && finito(v);
        const double ts[] = {-1e9, -1e5, 1e-6, 1e5, 1e9}; for (int k = 0; k < LEN(ts); k++) { kepler(mu, c[i].r, c[i].v, ts[k], &r, &v); ok &= finito(r) && finito(v); }
        Tramo tr[4]; int n = trayectoria(BRISA, c[i].r, c[i].v, 1000, tr, 4); for (int k = 0; k < n; k++) ok &= finito(tr[k].r) && finito(tr[k].v) && isfinite(tr[k].t1) && tr[k].t1 >= tr[k].t0;
        snprintf(s, sizeof s, "%s: sin NaN, periapsis e integración", c[i].n); ver(ok, s, d);
    }
    /* caída libre desde el reposo: solución exacta */
    double r0 = 6e5, r1 = 4e5, x = r1 / r0, te = sqrt(r0 * r0 * r0 / (2 * mu)) * (acos(sqrt(x)) + sqrt(x * (1 - x))); V3 a, b; kepler(mu, v3(0, r0, 0), v3(0, 0, 0), te, &a, &b); ver(fabs(len(a) - r1) < 1e-3, "caída libre desde el reposo (m)", len(a) - r1);
    Tramo tr[4]; trayectoria(BRISA, v3(0, 6e5, 0), v3(0, 0, 0), 0, tr, 4); x = 4.5 / 6; te = sqrt(r0 * r0 * r0 / (2 * mu)) * (acos(sqrt(x)) + sqrt(x * (1 - x))); ver(tr[0].fin == FIN_AIRE && fabs(tr[0].t1 - te) < 0.1, "la predicción de una caída vertical acierta (s)", tr[0].t1 - te);
    /* desde dentro del aire, subiendo, también se anuncia la vuelta */
    trayectoria(BRISA, v3(4.2e5, 0, 0), v3(900, 900, 0), 0, tr, 4); kepler(mu, tr[0].r, tr[0].v, tr[0].t1, &a, &b); ver(tr[0].fin == FIN_AIRE && fabs(len(a) - 4.5e5) < 1 && dot(a, b) < 0, "salto desde el aire: vuelve a entrar (m)", len(a) - 4.5e5);
}
static void esferas(void)
{
    double ep = 0, ev = 0; int cambios = 0; u32 s = 99;
    for (int i = 0; i < 4000; i++) {
        int c = 1 + azar(&s) % (NCUERPOS - 1), dentro = i & 1, k = dentro ? cuerpos[c].padre : c; double t = azarf(&s) * 1e8; V3 br, bv, n = norm(v3(azarf(&s) - .5, azarf(&s) - .5, azarf(&s) - .5)), q = mul(n, cuerpos[c].soi * (dentro ? 0.999 : 1.001)), v = mul(norm(v3(azarf(&s) - .5, azarf(&s) - .5, azarf(&s) - .5)), 800);
        cuerpo_estado(c, t, &br, &bv); if (dentro) { q = add(q, br); v = add(v, bv); }
        V3 w0 = v, w1, x, a0 = add(cuerpo_abs(k, t), q); for (int j = k; j > 0; j = cuerpos[j].padre) { cuerpo_estado(j, t, NULL, &x); w0 = add(w0, x); }
        cambios += cambiar_soi(&k, &q, &v, t) && k == (dentro ? c : cuerpos[c].padre);
        w1 = v; V3 a1 = add(cuerpo_abs(k, t), q); for (int j = k; j > 0; j = cuerpos[j].padre) { cuerpo_estado(j, t, NULL, &x); w1 = add(w1, x); }
        ep = fmax(ep, len(sub(a0, a1))); ev = fmax(ev, len(sub(w0, w1)));
    }
    ver(cambios == 4000, "cambios de esfera hechos, en los dos sentidos", cambios); ver(ep < 1e-3, "sin salto de posición absoluta (m)", ep); ver(ev < 1e-8, "sin salto de velocidad absoluta (m/s)", ev);
}
int main(void)
{
    mundo_iniciar(); especiales(); esferas();
    double mu = cuerpos[BRISA].mu, peor = 0, pe = 0; u32 s = 7;
    for (int i = 0; i < 20000; i++) {
        V3 r = mul(norm(v3(azarf(&s) - .5, azarf(&s) - .5, azarf(&s) - .5)), 4.1e5 + azarf(&s) * 2e7);
        V3 v = mul(norm(v3(azarf(&s) - .5, azarf(&s) - .5, azarf(&s) - .5)), sqrt(2 * mu / len(r)) * (0.1 + 1.6 * azarf(&s)));
        double dt = (azarf(&s) - .3) * 2e5; V3 a, b, c, d; kepler(mu, r, v, dt, &a, &b); kepler(mu, a, b, -dt, &c, &d);
        double E0 = dot(v, v) / 2 - mu / len(r), E1 = dot(b, b) / 2 - mu / len(a);
        double er = fabs(E1 - E0) / (dot(v, v) / 2 + mu / len(r)); if (er > peor) peor = er;
        double h = len(sub(cross(r, v), cross(a, b))) / len(cross(r, v)); if (h > pe) pe = h;
    }
    ver(peor < 1e-7, "energía conservada, 20000 casos", peor); ver(pe < 1e-6, "momento angular conservado", pe);
    /* comparación con integración numérica */
    V3 r = v3(5e5, 0, 0), v = v3(0, 2000, 300), R = r, W = v, a, b; double h = 0.05;
    for (int i = 0; i < 40000; i++) { V3 g = mul(R, -mu / pow(len(R), 3)); W = mad(W, g, h / 2); R = mad(R, W, h); g = mul(R, -mu / pow(len(R), 3)); W = mad(W, g, h / 2); }
    kepler(mu, r, v, 2000, &a, &b); ver(len(sub(a, R)) < 5, "Kepler frente a integración (m)", len(sub(a, R)));
    Orbita o = orbita(mu, r, v); kepler(mu, r, v, o.tpe, &a, &b); ver(fabs(len(a) - o.pe) < 1, "tiempo al periapsis (m)", len(a) - o.pe);
    /* transferencia a Nix: buscar la ventana barriendo la fase */
    double r0 = 4.7e5, ag = cuerpos[GUIJA].a, dv = sqrt(2 * mu * (1 / r0 - 1 / (r0 + ag))); int hay = 0; Tramo tr[4]; int nt = 0;
    for (int i = 0; i < 360 && !hay; i++) { double f = i * M_PI / 180; nt = trayectoria(BRISA, v3(r0 * cos(f), r0 * sin(f), 0), v3(-dv * sin(f), dv * cos(f), 0), 0, tr, 4); if (tr[0].fin == FIN_ENCUENTRO && tr[0].destino == GUIJA) hay = 1; }
    ver(hay, "encuentro con Nix hallado, tramos", nt);
    if (hay) {
        int c = BRISA; V3 p = tr[0].r, q = tr[0].v; double t = 0, paso = 20; int ok = 0;
        while (t < tr[0].t1 + 100) { kepler(cuerpos[c].mu, p, q, paso, &p, &q); t += paso; if (cambiar_soi(&c, &p, &q, t)) { ok = c == GUIJA; break; } }
        ver(ok && fabs(t - tr[0].t1) < 60, "el vuelo entra cuando dice la predicción (s)", t - tr[0].t1);
        ver(tr[1].fin == FIN_ESCAPE || tr[1].fin == FIN_IMPACTO, "segundo tramo coherente", tr[1].fin);
    }
    double vo = sqrt(cuerpos[LUMBRE].mu / cuerpos[BRISA].a); ver(vo > 5000 && vo < 12000, "velocidad orbital de Talos", vo);
    for (int c = 0; c < NCUERPOS; c++) {
        double lo = 1e9, hi = -1e9; int agua = 0; for (int i = 0; i < 20000; i++) { V3 n = norm(v3(azarf(&s) - .5, azarf(&s) - .5, azarf(&s) - .5)); double z = altura(c, n); if (z < lo) lo = z; if (z > hi) hi = z; agua += z < 0; }
        printf("    %-9s soi %.3g m  alturas %.0f..%.0f  <0: %.0f%%\n", cuerpos[c].nombre, cuerpos[c].soi, lo, hi, agua / 200.0);
    }
    /* costa: qué hay al este de la base */
    for (int km = 0; km <= 120; km += 10) printf("%.0f ", altura(BRISA, rotz(base_dir, km * 1000 / cuerpos[BRISA].radio))); puts("m al este cada 10 km");
    for (int g = 0; g < 360; g += 6) { double l = g * M_PI / 180; int t = 0, e = 0; for (int k = 1; k < 8; k++) { V3 d = v3(cos(l - k * .02), sin(l - k * .02), 0); t += altura(BRISA, d) > 0; d = v3(cos(l + .05 + k * .02), sin(l + .05 + k * .02), 0); e += altura(BRISA, d) < 0; } if (t > 5 && e > 5) printf("candidata lon %.3f\n", l); }
    return mal ? 1 : 0;
}
