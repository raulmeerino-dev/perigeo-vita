/* Viajes completos con piloto automático: comprueba que la campaña se puede volar con las piezas de cada nivel. */
#include "../src/nave.h"
#include "pila.h"
static int mal; static void ver(int ok, const char *q, double x) { printf("%s %-64s %.6g\n", ok ? "OK " : "MAL", q, x); mal += !ok; }
static double T; static const V3 CERO = {0, 0, 0}, Z = {0, 0, 1}; static Barco b; static double gastado; static int verboso;
static void pon(Pila *p, int z, int l0, int n0, int l1, int n1) { int i = p->n++; p->h[i].p = z; p->h[i].lat[0] = n0 ? l0 + 1 : 0; p->h[i].nlat[0] = n0; p->h[i].lat[1] = n1 ? l1 + 1 : 0; p->h[i].nlat[1] = n1; }
#define P0(z) pon(&p, z, 0, 0, 0, 0)
static double mu(void) { return cuerpos[b.cuerpo].mu; }
static double radio(void) { return cuerpos[b.cuerpo].radio; }
static Orbita orb(void) { return orbita(mu(), b.r, b.vel); }
static double masa(void) { return nave_masa(&b.v, NULL, NULL, NULL); }
static double dv_queda(void) { Etapa e[8]; int n = etapas(&b.v, 9.81, e, 8); double s = 0; for (int i = 0; i < n; i++) s += e[i].dv; return s; }
static int viva(void) { return b.estado != S_PERDIDA; }
static void paso(double h) { neventos = 0; if (b.empuje > 0) gastado += b.empuje / masa() * h; barco_paso(&b, T, h, CERO); T += h; }
static void hasta(double t) { while (T < t - 1e-6 && viva()) { neventos = 0; if (b.estado == S_POSADA) { barco_posado(&b, t); T = t; } else if (barco_en_railes(&b)) { double d = barco_railes(&b, T, t - T); T += d; } else paso(fmin(t - T, 1 / 30.)); } }
static void apunta(V3 d) { V3 z = norm(d), y = norm(cross(z, v3(0.01, 0.02, 1))); b.sas = SAS_FIJO; V3 zz = qrot(b.q, Z), e = cross(zz, z); double s = len(e); b.qsas = s < 1e-9 ? b.q : qmul(qaxis(mul(e, 1 / s), atan2(s, dot(zz, z))), b.q); (void)y; }
static int reaviva(void) { if (b.empuje > 0) return 1; int a = siguiente_accion(&b.v); if (a == ACC_PARACAIDAS || a == ACC_NADA) return 0; barco_etapa(&b, T); return 1; }
static void laterales(void) { if (siguiente_accion(&b.v) == ACC_LATERALES && etapa_gastada(&b.v)) barco_etapa(&b, T); }
/* Maniobra: centra la quemada en t y gasta dv (vector inercial) con el motor de verdad. */
static int quema(double t, V3 dv)
{
    double am = 0; Etapa e[8]; int n = etapas(&b.v, 9.81, e, 8); if (n) { const Pieza *m = &piezas[b.v.h[de_abajo(&b.v)].p]; am = m->empuje / masa(); } if (am <= 0) am = 5;
    double tb = len(dv) / am; hasta(t - tb / 2 - 60); b.gas = 0; while (T < t - tb / 2 && viva()) { apunta(dv); paso(1 / 30.); } b.nodo = b.nodo_inic = 1; b.nodo_resto = dv; b.gas = 1; int sin = 0;
    for (int i = 0; i < 60 * 1500 && viva(); i++) { double q = len(b.nodo_resto); if (q < 0.05 || dot(b.nodo_resto, dv) <= 0) break; if (q > 1) apunta(b.nodo_resto); b.gas = clampd(q / (0.4 * am), 0.02, 1); paso(1 / 60.); if (b.empuje <= 0) { if (++sin > 2 && !reaviva()) { b.gas = 0; b.nodo = 0; return 0; } } else sin = 0; }
    b.gas = 0; paso(1 / 60.); b.nodo = b.nodo_inic = 0; if (verboso) printf("      quemados %.0f m/s, quedan %.0f\n", len(dv), dv_queda()); return viva();
}
static int sube(double obj, double h0, double escala, double e)
{
    b.gas = 1; b.sas = SAS_FIJO; if (b.empuje <= 0 && !(b.v.h[de_abajo(&b.v)].est & E_ENC)) barco_etapa(&b, T); double ini = T;
    while (T - ini < 900 && viva()) {
        double alt = barco_altura(&b, T); V3 up = norm(b.r), este = norm(cross(Z, up)); if (b.cuerpo != BRISA) up = norm(b.r); Orbita o = orb(); double ang = alt < h0 ? 0 : 88 * pow(clampd((alt - h0) / escala, 0, 1), e) * M_PI / 180; apunta(add(mul(up, cos(ang)), mul(este, sin(ang))));
        if (o.ap - radio() > obj) break;
        paso(1 / 60.); if (b.estado == S_VUELO) { if (b.empuje <= 0) { if (!reaviva()) return 0; } else laterales(); }
    }
    b.gas = 0; paso(1 / 60.); while (len(b.r) - radio() < fmax(cuerpos[b.cuerpo].atm, 6000) && viva() && dot(b.r, b.vel) > 0) { b.sas = SAS_PRO; paso(1 / 30.); }
    Orbita o = orb(); if (o.ap < radio() + cuerpos[b.cuerpo].atm) return 0; double ta = o.tpe - o.per / 2; if (ta < 0) ta += o.per; V3 r, v; kepler(mu(), b.r, b.vel, ta, &r, &v); V3 h = norm(cross(r, v)), hor = cross(h, norm(r)); if (!quema(T + ta, sub(mul(hor, sqrt(mu() / len(r))), v))) return 0;
    o = orb(); if (verboso) printf("      órbita de %s %.1f x %.1f km, quedan %.0f m/s\n", cuerpos[b.cuerpo].nombre, (o.pe - radio()) / 1000, (o.ap - radio()) / 1000, dv_queda()); return viva() && o.pe > radio() + fmax(cuerpos[b.cuerpo].atm, 5000) * 0.98;
}
/* Posición en el instante ta, en el marco del padre del destino, dejando atrás la esfera de c. */
static V3 lejos(int c, V3 r, V3 v, double t, int destino, double ta)
{
    while (c != cuerpos[destino].padre) { Orbita o = orbita(cuerpos[c].mu, r, v); if (o.ap < cuerpos[c].soi) return v3(1e13, 1e13, 1e13); double lo = 0, hi = 3 * cuerpos[c].soi / 100; for (int i = 0; i < 70; i++) { double x = (lo + hi) / 2; V3 q; kepler(cuerpos[c].mu, r, v, x, &q, NULL); if (len(q) < cuerpos[c].soi * 1.0005 || x < 1) lo = x; else hi = x; } kepler(cuerpos[c].mu, r, v, hi, &r, &v); t += hi; V3 br, bv; cuerpo_estado(c, t, &br, &bv); r = add(r, br); v = add(v, bv); c = cuerpos[c].padre; }
    kepler(cuerpos[c].mu, r, v, ta - t, &r, NULL); return r;
}
/* Newton: dv en (c, r, v, t) para estar en el destino, sin contar su gravedad, en ta. */
static int punteria(int c, V3 r, V3 v, double t, int destino, double ta, V3 *dv)
{
    V3 meta; cuerpo_estado(destino, ta, &meta, NULL); double err = 1e30;
    for (int it = 0; it < 40; it++) {
        V3 f = sub(lejos(c, r, add(v, *dv), t, destino, ta), meta); err = len(f); if (err < 1e3) return 1; double e = 0.01; V3 J[3]; for (int k = 0; k < 3; k++) { V3 d = *dv; if (k == 0) d.x += e; else if (k == 1) d.y += e; else d.z += e; J[k] = mul(sub(sub(lejos(c, r, add(v, d), t, destino, ta), meta), f), 1 / e); }
        double D = dot(J[0], cross(J[1], J[2])); if (fabs(D) < 1e-9) return 0; V3 x = v3(dot(f, cross(J[1], J[2])) / D, dot(J[0], cross(f, J[2])) / D, dot(J[0], cross(J[1], f)) / D); double l = len(x), k = l > 60 ? 60 / l : 1; *dv = mad(*dv, x, -k); if (len(*dv) > 6000) return 0;
    }
    return err < 1e6;
}
static double t_llegada;
/* Sale de la órbita actual hacia destino (planeta o luna): barre momento de salida y duración, y afina con Newton. */
static int salir_a(int destino, double espera)
{
    int c = b.cuerpo, p = cuerpos[destino].padre; Orbita o = orb(); double mejor = 1e30, mt = 0, mta = 0; V3 mdv = CERO; double sm = cuerpos[p].mu;
    if (c == p) { /* luna */
        double a = (len(b.r) + cuerpos[destino].a) / 2, tof = M_PI * sqrt(a * a * a / sm), per = o.per;
        for (int i = 0; i < 720; i++) { double t = T + 200 + i * per / 60; V3 r, v, m; kepler(sm, b.r, b.vel, t - T, &r, &v); cuerpo_estado(destino, t + tof, &m, NULL); double al = dot(norm(r), norm(m)); double ob = sqrt(2 * sm * (1 / len(r) - 1 / (len(r) + cuerpos[destino].a))) - len(v), x = 1 + al; if (x < mejor && x < 0.02) { mejor = x; mt = t; mta = t + tof; mdv = mul(norm(v), ob); } if (mejor < 0.0005) break; }
        if (mejor > 0.02) return 0; V3 r, v; kepler(sm, b.r, b.vel, mt - T, &r, &v); double bueno = 1e30, bta = 0; V3 bd = CERO; for (int k = -8; k <= 8; k++) { V3 d = mdv; double ta = mta + k * 0.02 * tof; if (punteria(c, r, v, mt, destino, ta, &d) && len(d) < bueno) { bueno = len(d); bd = d; bta = ta; } } if (bueno > 5000) return 0; mdv = bd; mta = bta;
    } else {
        /* ventana: Lambert por disparo en la órbita de la estrella */
        double a = (cuerpos[c].a + cuerpos[destino].a) / 2, tof0 = M_PI * sqrt(a * a * a / sm); V3 vinf = CERO;
        for (int i = 0; i < 400; i++) { double t = T + i * espera / 400; V3 r, v, m; cuerpo_estado(c, t, &r, &v); cuerpo_estado(destino, t + tof0, &m, NULL); if (dot(norm(r), norm(m)) > -0.93) continue; for (int k = -3; k <= 3; k++) { double ta = t + tof0 * (1 + 0.05 * k); V3 d = mul(norm(v), sqrt(2 * sm * (1 / len(r) - 1 / (2 * a))) - len(v)); if (!punteria(p, r, v, t, destino, ta, &d)) continue; V3 u, w, mv; kepler(sm, r, add(v, d), ta - t, &u, &w); cuerpo_estado(destino, ta, &u, &mv); double l = len(d) + 0.7 * len(sub(w, mv)); if (l < mejor) { mejor = l; mt = t; mta = ta; vinf = d; } } }
        if (mejor > 1e29) return 0; if (verboso) printf("      ventana dentro de %.0f días, v infinito %.0f m/s, viaje de %.0f días\n", (mt - T) / 86400, len(vinf), (mta - mt) / 86400);
        /* salida: prograda en el punto de la órbita cuya asíntota apunta a vinf */
        double x = sqrt(dot(vinf, vinf) + 2 * mu() / len(b.r)) - len(b.vel); double t0 = mt; mejor = 1e30; for (int i = 0; i < 360; i++) { double t = t0 + i * o.per / 360; V3 r, v; kepler(mu(), b.r, b.vel, t - T, &r, &v); V3 w = mad(v, norm(v), x), r2, v2; kepler(mu(), r, w, 1e6, &r2, &v2); double e = len(sub(v2, vinf)); if (e < mejor) { mejor = e; mt = t; mdv = mul(norm(v), x); } }
        V3 r, v; kepler(mu(), b.r, b.vel, mt - T, &r, &v); if (!punteria(c, r, v, mt, destino, mta, &mdv)) return 0;
    }
    t_llegada = mta; if (verboso) printf("      salida a %s: %.0f m/s\n", cuerpos[destino].nombre, len(mdv)); return quema(mt, mdv);
}
static int corrige(int destino) { V3 d = CERO; if (!punteria(b.cuerpo, b.r, b.vel, T + 120, destino, t_llegada, &d)) { V3 r, v; kepler(mu(), b.r, b.vel, 120, &r, &v); d = CERO; if (!punteria(b.cuerpo, r, v, T + 120, destino, t_llegada, &d)) return 0; } V3 r, v; kepler(mu(), b.r, b.vel, 120, &r, &v); d = CERO; if (!punteria(b.cuerpo, r, v, T + 120, destino, t_llegada, &d)) return 0; if (verboso) printf("      corrección de %.1f m/s\n", len(d)); return len(d) < 0.1 || quema(T + 120, d); }
/* Dentro de la esfera de destino: ajusta el periapsis con un empujón lateral. */
static int periapsis(double obj)
{
    V3 r, v; kepler(mu(), b.r, b.vel, 120, &r, &v); V3 n = norm(cross(r, v)); if (n.z < 0 && b.cuerpo != BRISA) n = mul(n, 1); V3 l = norm(cross(n, r)); double lo = -400, hi = 400, mejor = 1e30, md = 0;
    for (int i = 0; i <= 8000; i++) { double x = lo + (hi - lo) * i / 8000; Orbita o = orbita(mu(), r, mad(v, l, x)); if (dot(cross(r, mad(v, l, x)), n) < 0) continue; double e = fabs(o.pe - obj) + 30 * fabs(x); if (e < mejor) { mejor = e; md = x; } }
    double x0 = md - 0.1, x1 = md + 0.1; for (int i = 0; i < 50; i++) { double x = (x0 + x1) / 2, s = orbita(mu(), r, mad(v, l, x1)).pe > orbita(mu(), r, mad(v, l, x0)).pe ? 1 : -1; if ((orbita(mu(), r, mad(v, l, x)).pe - obj) * s > 0) x1 = x; else x0 = x; } if (fabs(orbita(mu(), r, mad(v, l, x0)).pe - obj) < fabs(orbita(mu(), r, mad(v, l, md)).pe - obj)) md = x0;
    return fabs(md) < 0.03 || quema(T + 120, mul(l, md));
}
static int espera_cuerpo(int c, double max) { double f = T + max; while (b.cuerpo != c && T < f && viva()) { neventos = 0; if (barco_en_railes(&b)) T += barco_railes(&b, T, fmin(20000, f - T)); else paso(1 / 30.); } return b.cuerpo == c; }
static int captura(double alt) { if (!periapsis(radio() + alt)) return 0; Orbita o = orb(); if (o.tpe < 0) return 0; V3 r, v; kepler(mu(), b.r, b.vel, o.tpe, &r, &v); int ok = quema(T + o.tpe, mul(norm(v), sqrt(mu() / len(r)) - len(v))); o = orb(); if (verboso) printf("      captura en %s: %.1f x %.1f km\n", cuerpos[b.cuerpo].nombre, (o.pe - radio()) / 1000, (o.ap - radio()) / 1000); return ok && o.e < 1 && o.pe > radio() + fmax(cuerpos[b.cuerpo].atm, 4000); }
/* Baja a motor: retrógrado y gas según lo que hace falta para llegar parada. */
static int desciende(void)
{
    Orbita o = orb(); V3 r, v; kepler(mu(), b.r, b.vel, 200, &r, &v); double rp = radio() - 0.1 * radio(), va = sqrt(2 * mu() * (1 / len(r) - 1 / (len(r) + rp))); (void)o; if (!quema(T + 200, mul(norm(v), va - len(v)))) return 0;
    for (int k = 0; k < 3; k++) { int pata = 0; for (int i = 0; i < b.v.n; i++) pata |= b.v.h[i].p == P_PATA && nave_geo(&b.v)->reg[i] == nave_geo(&b.v)->reg[de_abajo(&b.v)]; if (!pata) barco_etapa(&b, T); } /* se posa la etapa con patas */
    b.sas = SAS_RETRO; b.patas = 1; double i0 = T; int on = 0;
    while (b.estado == S_VUELO && T - i0 < 6000) {
        if (barco_en_railes(&b)) { neventos = 0; T += barco_railes(&b, T, 0.5); continue; }
        if (b.v.n && nave_marca(&b.v, F_SEP) == 1 && dv_queda() < 0) return 0;
        b.sas = SAS_RETRO; double al = barco_altura(&b, T) - 4, vm = len(barco_vsup(&b)), g = mu() / dot(b.r, b.r), am = empuje_disponible(&b) / masa(), up = -dot(barco_vsup(&b), norm(b.r)); if (am <= 0) { if (!reaviva()) return 0; paso(1 / 60.); continue; }
        if (!(b.v.h[de_abajo(&b.v)].est & E_ENC)) barco_etapa(&b, T);
        double c = fmax(0.2, up / fmax(vm, 0.1)), nec = vm * vm * c / (2 * fmax(al - 3 * vm, 1)) + g * c; /* aceleración para parar a ras */
        if (al > 25) { if (nec > 0.65 * am) on = 1; if (nec < 0.4 * am) on = 0; b.gas = on ? clampd(nec / am * 1.05, 0, 1) : 0; }
        else { double q = 1.5 + 0.25 * fmax(al, 0); b.gas = clampd((vm - q) * 1.5 + g / am, 0, 1); if (up < 0.5) b.gas = clampd(0.6 * g / am, 0, 1); if (al < -3.6) b.gas = 0; }
        paso(1 / 60.);
    }
    b.gas = 0; if (verboso) printf("      %s en %s, vertical %.3f, quedan %.0f m/s\n", b.estado == S_POSADA ? "posada" : "NO posada", cuerpos[b.cuerpo].nombre, dot(qrot(b.q, Z), norm(b.r)), dv_queda()); return b.estado == S_POSADA && dot(qrot(b.q, Z), norm(b.r)) > 0.8;
}
/* Entrada en casa: suelta todo, escudo por delante y paracaídas. */
static int entra(void)
{
    b.sas = SAS_RETRO; double i0 = T; int pa = 0; if (barco_en_railes(&b)) { while (barco_en_railes(&b) && len(b.r) > radio() + 3e5 && T - i0 < 2e7) { neventos = 0; T += barco_railes(&b, T, 100); } } while (siguiente_accion(&b.v) == ACC_SEPARAR || siguiente_accion(&b.v) == ACC_ENCENDER) barco_etapa(&b, T); b.sas = SAS_RETRO; for (int i = 0; i < 1200; i++) { paso(1 / 30.); b.sas = SAS_RETRO; }
    while (b.estado == S_VUELO && T - i0 < 3e7) { if (barco_en_railes(&b)) { neventos = 0; T += barco_railes(&b, T, 5); b.sas = SAS_RETRO; continue; } if (!pa && barco_altura(&b, T) < 5000 && len(barco_vsup(&b)) < 280) { pa = 1; barco_etapa(&b, T); b.sas = SAS_NO; } paso(1 / 60.); }
    if (verboso) printf("      entrada: %s, piezas %d, escudo %.0f\n", b.estado == S_POSADA ? "en tierra" : "PERDIDA", b.v.n, busca_pieza(&b.v, P_ESCS) >= 0 ? b.v.h[busca_pieza(&b.v, P_ESCS)].abla : 0); return b.estado == S_POSADA;
}
static void a_casa_desde_orbita(void) { Orbita o = orb(); V3 r, v; kepler(mu(), b.r, b.vel, 200, &r, &v); double rp = radio() + 25000; quema(T + 200, mul(norm(v), sqrt(2 * mu() * (1 / len(r) - 1 / (len(r) + rp)) * rp / len(r)) - len(v))); (void)o; }
/* De una luna a casa: barre punto y dv de salida hasta que la trayectoria roza el aire. */
static int volver_de_luna(void)
{
    double per = orb().per, mejor = 1e30, mt = 0; V3 md = CERO; Tramo tr[4];
    for (int i = 0; i < 120; i++) for (int k = 0; k < 40; k++) { double t = 120 + i * per / 120, x = 40 + k * 8; if (x > mejor) break; V3 r, v; kepler(mu(), b.r, b.vel, t, &r, &v); V3 d = mul(norm(v), sqrt(2 * mu() / len(r)) - len(v) + x - 40); int n = trayectoria(b.cuerpo, r, add(v, d), T + t, tr, 2); if (n > 1 && tr[1].cuerpo == BRISA && tr[1].o.pe > 4.0e5 && tr[1].o.pe < 4.45e5 && x < mejor) { mejor = x; mt = T + t; md = d; } }
    if (mejor > 1e29) return 0; if (!quema(mt, md) || !espera_cuerpo(BRISA, 3e6)) return 0; return periapsis(radio() + 26000);
}
static void lanza(const Pila *p) { gastado = 0; barco_en_rampa(&b, p, T); Nave v; Etapa e[8]; nave_de_plano(&v, p); int n = etapas(&v, 9.81, e, 8); double d = 0; for (int i = 0; i < n; i++) d += e[i].dv; printf("\n%s: %.1f t, %d fondos, dv %.0f m/s, TWR %.2f%s%s\n", p->nombre, nave_masa(&v, NULL, NULL, NULL), plano_precio(p), d, e[0].twr, plano_aviso(p) ? ", " : "", plano_aviso(p) ? plano_aviso(p) : ""); }
static int nivel(const Pila *p) { int t = 0; for (int i = 0; i < p->n; i++) { if (piezas[p->h[i].p].tec > t) t = piezas[p->h[i].p].tec; for (int k = 0; k < 2; k++) if (p->h[i].lat[k] && piezas[p->h[i].lat[k] - 1].tec > t) t = piezas[p->h[i].lat[k] - 1].tec; } return t; }
static void nuevo(Pila *p, const char *n) { memset(p, 0, sizeof *p); snprintf(p->nombre, sizeof p->nombre, "%s", n); }
#define CASA (dv_queda())
static Pila golondrina(void) { Pila p; nuevo(&p, "Golondrina"); P0(P_PARA); pon(&p, P_GORRION, 0, 0, P_TERMO, 1); P0(P_ESCS); P0(P_SEPS); P0(P_S2); P0(P_S1); P0(P_CHISPA); P0(P_SEPS); P0(P_S3); pon(&p, P_S3, P_ALETA, 4, 0, 0); P0(P_YUNQUE); return p; }
static Pila ciguena(void) { Pila p; nuevo(&p, "Cigüeña"); P0(P_PARA); pon(&p, P_GORRION, 0, 0, P_TERMO, 1); P0(P_ESCS); P0(P_SEPS); pon(&p, P_S3, P_PATA, 4, P_SOLAR, 2); P0(P_CHISPA); P0(P_SEPS); P0(P_S3); P0(P_CHISPA); P0(P_SEPS); P0(P_S3); pon(&p, P_S3, P_LTRU, 2, 0, 0); pon(&p, P_S2, P_ALETAM, 4, 0, 0); P0(P_YUNQUE); return p; }
static Pila travesia(void) { Pila p; nuevo(&p, "Travesía"); P0(P_PARA); pon(&p, P_GORRION, 0, 0, P_TERMO, 1); P0(P_ESCS); P0(P_SEPS); pon(&p, P_S2, 0, 0, P_SOLAR, 2); pon(&p, P_S3, P_PATA, 4, P_ANT, 1); P0(P_CHISPA); P0(P_SEPS); P0(P_ADAPT); P0(P_M1); P0(P_COMETA); P0(P_SEPM); P0(P_M2); pon(&p, P_M3, P_ALETAM, 4, 0, 0); P0(P_TITAN); return p; }
static int despega(void) { return sube(75000, 300, 42000, 0.52); }

static void espacio(void)
{
    Pila p; nuevo(&p, "Salto al espacio"); P0(P_PARA); P0(P_GORRION); P0(P_S1); P0(P_S1); pon(&p, P_S1, P_ALETA, 3, 0, 0); P0(P_YUNQUE); lanza(&p); ver(nivel(&p) <= 1, "   solo piezas del segundo nivel", nivel(&p)); b.gas = 1; barco_etapa(&b, T); double ap = 0, i0 = T; int pa = 0;
    while (b.estado != S_PERDIDA && T - i0 < 1500) { if (b.estado == S_POSADA && T - i0 > 5) break; if (orb().ap > radio() + 62000) b.gas = 0; if (b.gas <= 0) b.sas = dot(b.r, b.vel) > 0 ? SAS_PRO : SAS_RETRO; if (barco_en_railes(&b)) { neventos = 0; T += barco_railes(&b, T, 1); ap = fmax(ap, len(b.r) - radio()); continue; } double al = barco_altura(&b, T), v = len(barco_vsup(&b)); if (!pa && T - i0 > 60 && dot(b.r, b.vel) < 0 && al < 6000 && v < 290) { pa = 1; barco_etapa(&b, T); } if (pa) { b.sas = SAS_NO; b.gas = al < 200 && v > 5 ? 0.12f : 0; } ap = fmax(ap, len(b.r) - radio()); paso(1 / 60.); }
    ver(ap > 50000 && b.estado == S_POSADA, "sale de la atmósfera y vuelve con el piloto (m)", ap);
}
static void orbita_casa(void) { Pila p = golondrina(); lanza(&p); ver(nivel(&p) <= 5, "   nivel de investigación", nivel(&p)); int ok = despega(); ver(ok, "órbita de casa, dv gastado", gastado); double q = CASA; ver(q > 900, "   sobra para pasar por la luna (m/s)", q); a_casa_desde_orbita(); ver(entra(), "   y vuelve", b.v.n); }
static void pasar_luna(void) { Pila p = golondrina(); lanza(&p); int ok = despega() && salir_a(GUIJA, 0); ok = ok && espera_cuerpo(GUIJA, 2e5); ver(ok, "pasa por la luna con la nave de órbita, dv gastado", gastado); ver(CASA > 100, "   margen (m/s)", CASA); }
static void luna(int c, const char *q, double alt)
{
    Pila p = ciguena(); char s[90]; lanza(&p); ver(nivel(&p) <= 8, "   nivel de investigación", nivel(&p)); int ok = despega() && salir_a(c, 0); if (ok && c == NACAR) { hasta(T + 0.4 * (t_llegada - T)); ok = corrige(c); } ok = ok && espera_cuerpo(c, 1e6); snprintf(s, sizeof s, "%s: llega", q); ver(ok, s, gastado); if (!ok) return; ok = captura(alt); snprintf(s, sizeof s, "%s: en órbita", q); ver(ok, s, gastado); if (!ok) return;
    ok = desciende(); snprintf(s, sizeof s, "%s: posada, queda dv", q); ver(ok, s, CASA); if (!ok) return; hasta(T + 3000); ok = sube(alt, 60, c == NACAR ? 6000 : 9000, 0.5); snprintf(s, sizeof s, "%s: despega y orbita, queda dv", q); ver(ok, s, CASA); if (!ok) return;
    ok = volver_de_luna(); snprintf(s, sizeof s, "%s: rumbo a casa, queda dv", q); ver(ok, s, CASA); double qd = CASA; if (!ok) return; ok = entra(); snprintf(s, sizeof s, "%s: en casa. dv total gastado", q); ver(ok && qd > 0, s, gastado); snprintf(s, sizeof s, "%s: margen (m/s)", q); ver(qd > 150, s, qd);
}
static int crucero(int c) { if (!espera_cuerpo(LUMBRE, 1e6)) return 0; hasta(T + 1e5); if (!corrige(c)) return 0; hasta(T + 0.6 * (t_llegada - T)); if (!corrige(c)) return 0; return espera_cuerpo(c, 1e8); }
static void planeta_lejano(int c, const char *q) { Pila p = golondrina(); if (c != CENIZA) p = ciguena(); char s[90]; lanza(&p); int ok = despega() && salir_a(c, 4e7) && crucero(c); snprintf(s, sizeof s, "%s: pasa cerca. dv gastado", q); ver(ok, s, gastado); snprintf(s, sizeof s, "%s: margen (m/s)", q); ver(CASA > 100, s, CASA); }
static void helado(void)
{
    Pila p = travesia(); lanza(&p); ver(nivel(&p) <= 13, "   nivel de investigación", nivel(&p)); int ok = despega() && salir_a(COBALTO, 2.5e7) && crucero(COBALTO); ver(ok, "planeta helado: llega. dv gastado", gastado); if (!ok) return; ok = captura(45000); ver(ok, "planeta helado: en órbita, queda dv", CASA); if (!ok) return; ok = desciende(); ver(ok, "planeta helado: posada en aire tenue, queda dv", CASA); if (!ok) return;
    hasta(T + 1e5); ok = sube(45000, 200, 16000, 0.5); ver(ok, "planeta helado: despega y orbita, queda dv", CASA); if (!ok) return; ok = salir_a(BRISA, 3e7) && crucero(BRISA) && periapsis(radio() + 24000); ver(ok, "planeta helado: vuelta a casa, queda dv", CASA); if (!ok) return; double qd = CASA; ok = entra(); ver(ok, "planeta helado: en tierra. dv total gastado", gastado); ver(qd > 100, "planeta helado: margen (m/s)", qd);
}
static void f_luna(void) { luna(GUIJA, "luna", 20000); } static void f_menor(void) { luna(NACAR, "luna menor", 15000); } static void f_ceniza(void) { planeta_lejano(CENIZA, "planeta interior"); } static void f_gigante(void) { planeta_lejano(VENDAVAL, "gigante"); }
int main(int argc, char **argv)
{
    static const struct { const char *n; void (*f)(void); } g[] = {{"espacio", espacio}, {"orbita", orbita_casa}, {"pasar", pasar_luna}, {"luna", f_luna}, {"menor", f_menor}, {"helado", helado}, {"interior", f_ceniza}, {"gigante", f_gigante}};
    mundo_iniciar(); verboso = argc > 1; for (int i = 0; i < LEN(g); i++) if (argc < 2 || !strcmp(argv[1], g[i].n)) { T = 1000; g[i].f(); }
    printf("\n%s\n", mal ? "HAY FALLOS" : "Todo bien"); return mal ? 1 : 0;
}
