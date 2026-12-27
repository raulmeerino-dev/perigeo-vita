/* Comprueba la mecánica orbital. Sale con 1 si algo falla. */
#include "../src/mundo.h"
static int mal;
static void ver(int ok, const char *q, double x) { printf("%s %-52s %.6g\n", ok ? "OK " : "MAL", q, x); mal += !ok; }
int main(void)
{
    mundo_iniciar();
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
    /* transferencia a Guija: buscar la ventana barriendo la fase */
    double r0 = 4.7e5, ag = cuerpos[GUIJA].a, dv = sqrt(2 * mu * (1 / r0 - 1 / (r0 + ag))); int hay = 0; Tramo tr[4]; int nt = 0;
    for (int i = 0; i < 360 && !hay; i++) { double f = i * M_PI / 180; nt = trayectoria(BRISA, v3(r0 * cos(f), r0 * sin(f), 0), v3(-dv * sin(f), dv * cos(f), 0), 0, tr, 4); if (tr[0].fin == FIN_ENCUENTRO && tr[0].destino == GUIJA) hay = 1; }
    ver(hay, "encuentro con Guija hallado, tramos", nt);
    if (hay) {
        int c = BRISA; V3 p = tr[0].r, q = tr[0].v; double t = 0, paso = 20; int ok = 0;
        while (t < tr[0].t1 + 100) { kepler(cuerpos[c].mu, p, q, paso, &p, &q); t += paso; if (cambiar_soi(&c, &p, &q, t)) { ok = c == GUIJA; break; } }
        ver(ok && fabs(t - tr[0].t1) < 60, "el vuelo entra cuando dice la predicción (s)", t - tr[0].t1);
        ver(tr[1].fin == FIN_ESCAPE || tr[1].fin == FIN_IMPACTO, "segundo tramo coherente", tr[1].fin);
    }
    double vo = sqrt(cuerpos[LUMBRE].mu / cuerpos[BRISA].a); ver(vo > 5000 && vo < 12000, "velocidad orbital de Brisa", vo);
    for (int c = 0; c < NCUERPOS; c++) {
        double lo = 1e9, hi = -1e9; int agua = 0; for (int i = 0; i < 20000; i++) { V3 n = norm(v3(azarf(&s) - .5, azarf(&s) - .5, azarf(&s) - .5)); double z = altura(c, n); if (z < lo) lo = z; if (z > hi) hi = z; agua += z < 0; }
        printf("    %-9s soi %.3g m  alturas %.0f..%.0f  <0: %.0f%%\n", cuerpos[c].nombre, cuerpos[c].soi, lo, hi, agua / 200.0);
    }
    /* costa: qué hay al este de la base */
    for (int km = 0; km <= 120; km += 10) printf("%.0f ", altura(BRISA, rotz(base_dir, km * 1000 / cuerpos[BRISA].radio))); puts("m al este cada 10 km");
    for (int g = 0; g < 360; g += 6) { double l = g * M_PI / 180; int t = 0, e = 0; for (int k = 1; k < 8; k++) { V3 d = v3(cos(l - k * .02), sin(l - k * .02), 0); t += altura(BRISA, d) > 0; d = v3(cos(l + .05 + k * .02), sin(l + .05 + k * .02), 0); e += altura(BRISA, d) < 0; } if (t > 5 && e > 5) printf("candidata lon %.3f\n", l); }
    return mal ? 1 : 0;
}
