/* Juega vuelos completos moviendo solo la entrada, como un jugador. Uso: prueba [letras de abcdefhnopv | todo] [cuadros] */
#include "../src/juego.h"
#include "host.h"
#include <sys/stat.h>
#include <time.h>
#include "pila.h"
extern int pantalla; /* juego.c */
extern unsigned vuelo_rebobinados; /* Solo incrementa al restaurar un instante. */
static int mal, fotos = 1; static long ncua; static u32 pulsa, prev, cuenta;
static void ver(int ok, const char *q, double x) { printf("%s %-62s %.6g\n", ok ? "OK " : "MAL", q, x); fflush(stdout); mal += !ok; }
static double alt(void) { return len(act.r) - cuerpos[act.cuerpo].radio; }
static Orbita orb(void) { return orbita(cuerpos[act.cuerpo].mu, act.r, act.vel); }
static void cua(void)
{
    en.nue = pulsa & ~prev; cuenta = pulsa && pulsa == prev ? cuenta + 1 : 0; en.rep = en.nue | (cuenta > 22 && cuenta % 5 == 0 ? pulsa : 0); en.pul = pulsa; prev = pulsa; host_cuadro(1 / 60.f); ncua++;
    if (!isfinite(act.r.x + act.vel.y + act.q.w + act.w.z + pa.t + pa.fondos)) { printf("MAL números rotos en el cuadro %ld\n", ncua); exit(1); }
}
static void quieto(void) { pulsa = 0; en.lx = en.ly = en.rx = en.ry = 0; }
static void espera(double s) { for (int i = 0; i < s * 60; i++) cua(); }
static void boton(u32 b) { pulsa |= b; cua(); cua(); pulsa &= ~b; cua(); cua(); }
static void foto(const char *n) { if (!fotos) return; char s[80]; host_sin_dibujo = 0; cua(); snprintf(s, sizeof s, "build/shots/v_%s.png", n); host_captura(s); host_sin_dibujo = 1; }
static float inv(double x) { double l = 0, h = 1, a = fmin(fabs(x), 1); for (int i = 0; i < 20; i++) { double m = (l + h) / 2; if (m * (.3 + .7 * m * m) < a) l = m; else h = m; } return x < 0 ? -h : h; }
static double apunta(V3 d) /* lleva el morro a d con el stick izquierdo */
{
    V3 o = qrot(qconj(act.q), norm(d)); double s = hypot(o.x, o.y), a = atan2(s, o.z); if (a < .004) { en.lx = en.ly = 0; return a; } if (s < 1e-6) { en.lx = .5f; return a; }
    double v = fmin(a * 1.6, 1); en.lx = inv(-o.x / s * v); en.ly = inv(o.y / s * v); return a;
}
static int casa0; /* pilotos en casa al empezar */
static void nueva(void) { quieto(); prev = 0; partida_nueva(0); pa.hangar = 1; en_vuelo = 0; casa0 = pilotos_libres(); }
static int despega(int plano) { int k = lanzar(&pa.planos[plano]); espera(1.2); return k; }
static void sas(int m) { for (int i = 0; i < 12 && act.sas != m; i++) boton(B_CUAD); }
static void gas_tope(void) { boton(B_R); boton(B_R); }
static void gas_corta(void) { boton(B_L); boton(B_L); }

static void salto(void)
{
    puts("\n(a) Primer salto"); nueva(); double f0 = pa.fondos; int pr = plano_precio(&pa.planos[0]); ver(despega(0), "lanza", pa.fondos); ver(fabs(f0 - pa.fondos - pr) < .5, "cobra una vez", f0 - pa.fondos); ver(en_vuelo && act.estado == S_POSADA && act.t0 < 0, "en la rampa", alt()); foto("a1_rampa"); espera(3); ver(act.t0 < 0, "no despega solo", 0);
    boton(B_CIRC); espera(.3); foto("a2_acciones"); boton(B_CRUZ); ver(act.nexp == 1, "experimento en la rampa", act.nexp); boton(B_CIRC);
    boton(B_CRUZ); espera(8); ver(act.t0 >= 0 && act.estado == S_VUELO, "despega con X", alt()); foto("a3_subida"); double ap = 0; int para = 0; for (int i = 0; i < 60 * 400 && act.estado == S_VUELO; i++) { ap = fmax(ap, alt()); if (getenv("TRAZA") && i % 300 == 0) printf("  %.0f m  %.0f m/s q %.0f G %.1f\n", alt(), len(barco_vsup(&act)), act.qdin, act.g); double vs = dot(barco_vsup(&act), norm(act.r)), v = len(barco_vsup(&act)); if (!para && vs < -20 && !(v > PARA_V * .9 && act.qdin > 4500)) { foto("a4_antes_para"); boton(B_CRUZ); para = 1; espera(2); foto("a5_para"); boton(B_ARR); boton(B_ARR); } cua(); }
    ver(ap > 4000, "altura máxima (m)", ap); ver(act.estado == S_POSADA && en_pila(&act.v) == 3, "se posa entera", act.v.n); espera(1); foto("a6_posada"); double f1 = pa.fondos; float c1 = pa.ciencia; boton(B_CIRC); espera(.2); foto("a7_menu"); boton(B_CRUZ); espera(1); ver(!en_vuelo && informe.n > 0, "recuperada", informe.fondos); ver(pa.fondos > f1 && pa.ciencia > c1, "cobra piezas y ciencia", pa.ciencia); ver(pa.vuelos == 1 && pilotos_libres() == casa0, "vuelo contado y piloto en casa", pa.vuelos); for (int i = 0; i < informe.n; i++) printf("      %s\n", informe.linea[i]);
    static Partida q; q = pa; ver(partida_cargar(0) && fabs(pa.fondos - q.fondos) < 1e-6 && pa.ciencia == q.ciencia, "guardada", pa.fondos);
}
static void suelta_laterales(void) { if (siguiente_accion(&act.v) != ACC_LATERALES || !etapa_gastada(&act.v)) return; foto("z2_gastados"); boton(B_CRUZ); for (int i = 0; i < 4; i++) cua(); foto("z3_separan"); espera(.6); foto("z4_lejos"); }
/* Sube hasta órbita con sticks y botones. */
static int sube(double obj)
{
    boton(B_CRUZ); double t0 = pa.t; int f1 = 0, f2 = 0, f3 = 0; if (act.gas < .99) gas_tope();
    while (pa.t - t0 < 700 && en_vuelo && act.estado != S_PERDIDA) {
        double a = alt(), ang = a < 300 ? 0 : 88 * pow(clampd((a - 300) / 42000, 0, 1), .52) * M_PI / 180; V3 up = norm(act.r), es = norm(cross(v3(0, 0, 1), up)); apunta(add(mul(up, cos(ang)), mul(es, sin(ang)))); Orbita o = orb(); if (o.ap - cuerpos[BRISA].radio > obj) break;
        suelta_laterales();
        if (act.empuje <= 0 && act.estado == S_VUELO) { if (siguiente_accion(&act.v) == ACC_PARACAIDAS) return 0; espera(.6); if (!f2) { foto("b2_etapa"); f2 = 1; } boton(B_CRUZ); espera(.5); if (!f3) { foto("b3_separa"); f3 = 1; } }
        if (!f1 && a > 7000) { foto("b1_ascenso"); f1 = 1; } cua();
    }
    quieto(); gas_corta(); sas(SAS_PRO); espera(1); ver(act.gas == 0 && act.sas == SAS_PRO, "gas cortado con doble toque y SAS progrado", alt()); foto("b4_costa");
    for (int i = 0; i < 60 * 900 && en_vuelo; i++) { Orbita o = orb(); double x = o.tpe - o.per / 2, q = sqrt(o.mu / o.ap) - o.h / o.ap; if (x < 0) x += o.per; double tq = q * nave_masa(&act.v, NULL, NULL, NULL) / 60; if (x < tq / 2 + 2 || x > o.per * .9) break; if (i % 40 == 0 && x > tq / 2 + 30 && alt() < cuerpos[BRISA].atm) boton(B_ARR); if (x < tq / 2 + 20) while (i % 40 == 0 && i < 0) { } cua(); if (x < tq / 2 + 25) { boton(B_ABA); boton(B_ABA); boton(B_ABA); boton(B_ABA); boton(B_ABA); } }
    sas(SAS_FIJO); gas_tope(); double pe0 = -1e9; for (int i = 0; i < 60 * 400; i++) { Orbita o = orb(); double pe = o.pe - cuerpos[BRISA].radio; V3 up = norm(act.r), es = norm(cross(v3(0, 0, 1), up)); apunta(mad(es, up, clampd(-dot(act.vel, up) / 150, -.5, .5))); suelta_laterales(); if (pe > obj * .93 || (pe > 60000 && pe < pe0)) break; pe0 = pe; if (act.empuje <= 0 && i > 60) { if (siguiente_accion(&act.v) != ACC_SEPARAR && siguiente_accion(&act.v) != ACC_ENCENDER) break; espera(.6); boton(B_CRUZ); espera(.5); } cua(); }
    quieto(); gas_corta(); espera(1); Orbita o = orb(); printf("      órbita %.1f x %.1f km\n", (o.pe - cuerpos[BRISA].radio) / 1000, (o.ap - cuerpos[BRISA].radio) / 1000); return o.pe > cuerpos[BRISA].radio + cuerpos[BRISA].atm;
}
/* Nave de edición libre: aceleradores de tanque, motor y nariz sobre desacopladores laterales. */
static int nodo(Plano *p, int padre, int z, int como, int num, int dz, int ang) { Nodo *h = &p->h[p->n]; memset(h, 0, sizeof *h); h->p = z; h->padre = padre; h->como = como; h->num = num; h->z = dz; h->ang = ang; return p->n++; }
static Plano con_propulsores(int num)
{
    Plano p; memset(&p, 0, sizeof p); snprintf(p.nombre, sizeof p.nombre, "Gaviota"); p.modo = PL_LIBRE; p.n = 1; p.h[0].p = P_GORRION; p.h[0].num = 1; nodo(&p, 0, P_PARA, J_ENCIMA, 1, 0, 0); int s = nodo(&p, 0, P_SEPS, J_DEBAJO, 1, 0, 0), a = nodo(&p, s, P_S3, J_DEBAJO, 1, 0, 0), b = nodo(&p, a, P_S3, J_DEBAJO, 1, 0, 0); nodo(&p, b, P_YUNQUE, J_DEBAJO, 1, 0, 0);
    int d = nodo(&p, b, P_SEPL, J_LADO, num, 0, 9), l = nodo(&p, d, P_S2, J_LADO, 1, 0, 0); nodo(&p, l, P_NARIZ, J_ENCIMA, 1, 0, 0); nodo(&p, l, P_YUNQUE, J_DEBAJO, 1, 0, 0); nodo(&p, l, P_ALETA, J_LADO, 1, -25, 0); return p;
}
static void propulsores(void)
{
    puts("\n(z) Nave libre con aceleradores"); nueva(); pa.libre = 1; static Plano p; p = con_propulsores(2); ver(lanzar(&p), "lanza", plano_piezas(&p)); espera(1.2); foto("z1_rampa"); int m0 = act.v.n; ver(sube(72000), "llega a órbita con botones", 0); ver(act.v.n == m0 - 5 && act.estado == S_VUELO && nave_tripu(&act.v) == 1, "sueltos los dos aceleradores enteros y lo demás en su sitio", act.v.n); ver(len(act.w) < .1, "   sin girar (rad/s)", len(act.w)); foto("z5_orbita");
    ver(barco_guardar_flota(&act) >= 0 && partida_guardar() && partida_cargar(1), "se guarda y se lee en órbita", 0); ver(pa.flota[0].usada && pa.flota[0].v.n == act.v.n, "   con sus piezas", pa.flota[0].v.n);
    /* uno solo: pesa de lado y el SAS tiene que poder con ello o avisar, pero sin romper nada */
    nueva(); pa.libre = 1; p = con_propulsores(1); lanzar(&p); espera(1.2); boton(B_CRUZ); double wm = 0, inc = 0; for (int i = 0; i < 60 * 20 && en_vuelo && act.estado != S_PERDIDA; i++) { cua(); wm = fmax(wm, len(act.w)); inc = fmax(inc, acos(clampd(dot(qrot(act.q, v3(0, 0, 1)), norm(act.r)), -1, 1)) * 180 / M_PI); if (i == 240) foto("z6_torcida"); } printf("      un solo acelerador: %.2f rad/s y %.0f° como mucho, a %.0f m\n", wm, inc, alt()); ver(isfinite(len(act.r)), "nave asimétrica sin números raros", inc);
}
static void fila_a(int de, int a) { for (; de < a; de++) boton(B_ABA); for (; de > a; de--) boton(B_ARR); }
/* Lleva un valor del editor a su sitio con izquierda y derecha, L y R. */
static void ajusta(double *v, double obj, double fino, double grueso)
{
    for (int i = 0; i < 4000 && fabs(*v - obj) > fino * .6; i++) { double d = obj - *v, a = fabs(d); u32 b = d > 0 ? B_DER : B_IZQ, m = a > grueso * 1.02 ? B_R : a > fino * 10.2 ? 0 : B_L; if (a > grueso * 200) { pulsa = b | m; int k = 0; while ((obj - *v) * d > 0 && fabs(obj - *v) > grueso * 150 && k++ < 3000) cua(); pulsa = 0; cua(); } else { pulsa = m; cua(); boton(b); } }
    pulsa = 0; cua();
}
static int viaje(void) /* desde órbita: nodo hacia la luna, encendido y llegada */
{
    /* cálculo de la ventana: el jugador lo haría mirando el mapa */
    double mu = cuerpos[BRISA].mu, mejor = 1e18, bt = 0, bd = 0; Orbita o = orb(); static Tramo q[4]; for (double t = pa.t + 400; t < pa.t + 400 + o.per * 2.5; t += o.per / 240) { V3 r, v; kepler(mu, act.r, act.vel, t - pa.t, &r, &v); for (int k = -2; k < 5; k++) { double R = len(r), dv = sqrt(2 * mu * (1 / R - 1 / (R + cuerpos[GUIJA].a))) - len(v) + k * 4; int n = trayectoria(BRISA, r, mad(v, norm(v), dv), t, q, 4); if (n > 1 && q[1].cuerpo == GUIJA) { double e = fabs(q[1].o.pe - cuerpos[GUIJA].radio * 1.6); if (e < mejor) { mejor = e; bt = t; bd = dv; } } } }
    ver(bt > 0, "hay ventana hacia la luna", bd); if (!bt) return 0;
    boton(B_TRI); espera(.3); foto("b5_mapa"); boton(B_CUAD); ver(act.nodo, "nodo creado con cuadrado", act.nodo_t - pa.t); fila_a(1, 0); ajusta(&act.nodo_t, bt, 1, 120); fila_a(0, 1); ajusta(&act.nodo_dv.x, bd, .1, 10); ver(fabs(act.nodo_dv.x - bd) < .2 && fabs(act.nodo_t - bt) < 2, "nodo ajustado con la cruceta", act.nodo_dv.x); espera(.3); foto("b6_nodo"); en.ly = 1; espera(1.0); en.ly = 0; foto("b7_nodo_lejos"); boton(B_CUAD); boton(B_TRI); sas(SAS_NODO); ver(act.sas == SAS_NODO, "SAS en maniobra", act.sas);
    V3 resto0 = act.nodo_resto; ver(act.nodo_inic && fabs(len(resto0) - bd) < .3, "resto igual al nodo antes de encender", len(resto0));
    boton(B_TRI); boton(B_CRUZ); espera(.2); foto("b8_ir_hasta"); boton(B_CRUZ); boton(B_TRI); double lim = pa.t + 3 * o.per + 900; int c = 0; while (c++ < 60 * 200 && pa.t < act.nodo_t - 200 && pa.t < lim) cua(); espera(12); ver(act.nodo && pa.t < act.nodo_t && act.nodo_t - pa.t < 200, "ir hasta el nodo se detiene antes", act.nodo_t - pa.t); double e = acos(clampd(dot(qrot(act.q, v3(0, 0, 1)), norm(act.nodo_resto)), -1, 1)); ver(e < .03, "alineada con la maniobra (rad)", e); foto("b9_antes");
    double tq = bd * nave_masa(&act.v, NULL, NULL, NULL) / fmax(empuje_disponible(&act), 1); while (pa.t < act.nodo_t - tq / 2) cua(); gas_tope(); espera(3); foto("b10_quema"); for (int i = 0; i < 60 * 400 && act.nodo; i++) { cua(); if (act.empuje <= 0 && i > 30 && act.nodo) { espera(.6); if (siguiente_accion(&act.v) == ACC_PARACAIDAS) break; boton(B_CRUZ); espera(.4); } } ver(!act.nodo && act.gas == 0, "la maniobra se corta sola", len(act.nodo_resto)); espera(1); boton(B_TRI); espera(.4); for (int i = 0; i < 20; i++) { en.ly = 1; cua(); } en.ly = 0; foto("b11_transferencia");
    int n = trayectoria(act.cuerpo, act.r, act.vel, pa.t, q, 4); ver(n > 1 && q[1].cuerpo == GUIJA, "el encuentro previsto se mantiene, Pe (km)", n > 1 ? (q[1].o.pe - cuerpos[q[1].cuerpo].radio) / 1000 : 0); boton(B_CRUZ); boton(B_ARR); boton(B_CRUZ); for (int i = 0; i < 60 * 300 && act.cuerpo == BRISA; i++) { cua(); if (i % 600 == 599 && act.cuerpo == BRISA) { boton(B_CRUZ); boton(B_ARR); boton(B_CRUZ); } } ver(act.cuerpo == GUIJA, "llega a la esfera de la luna", alt() / 1000); espera(1); foto("b12_luna_mapa"); boton(B_TRI); espera(.5); foto("b13_luna"); return act.cuerpo == GUIJA;
}
static Barco orbitando; static Partida pa_orb;
static void golondrina(void) { puts("\n(b) Golondrina a la luna"); nueva(); pa.libre = 1; ver(despega(1), "lanza", 0); int k = sube(72000); ver(k, "llega a órbita", 0); espera(1); foto("b4b_orbita"); pa_orb = pa; orbitando = act; if (k) viaje(); }
static int a_orbita(void) /* repite el ascenso solo si hace falta */
{
    if (!orbitando.usada) { nueva(); pa.libre = 1; despega(1); if (!sube(72000)) return 0; pa_orb = pa; orbitando = act; } nueva(); pa = pa_orb; pa.flota[0] = orbitando; en_vuelo = 0; pilotar_flota(0); espera(1.2); return 1;
}
static int frena(void) /* de la órbita a la caída, con solo la cápsula */
{
    sas(SAS_RETRO); espera(10); ver(dot(qrot(act.q, v3(0, 0, 1)), norm(act.vel)) < -.995, "SAS retrógrado apunta atrás", 0); gas_tope(); for (int i = 0; i < 60 * 120 && orb().pe > cuerpos[BRISA].radio + 26000 && act.empuje >= 0; i++) cua(); gas_corta(); espera(.5);
    while (siguiente_accion(&act.v) == ACC_SEPARAR || siguiente_accion(&act.v) == ACC_ENCENDER) { espera(.5); boton(B_CRUZ); boton(B_CRUZ); espera(.5); if (en_pila(&act.v) <= 3) break; } ver(en_pila(&act.v) == 3, "cápsula suelta, con confirmación por el combustible", act.v.n); foto("c1_capsula"); boton(B_TRI); espera(.2); foto("c2_mapa"); boton(B_TRI);
    for (int i = 0; i < 7; i++) boton(B_ARR);
    return act.v.n == 3;
}
static void reentra(void)
{
    puts("\n(c) Reentrada"); if (!a_orbita()) { ver(0, "sin órbita", 0); return; } frena();
    double gm = 0, tm = 0; int f = 0, para = 0; for (int i = 0; i < 60 * 1500 && act.estado == S_VUELO && en_vuelo; i++) { cua(); if (alt() > cuerpos[BRISA].atm + 500 && i % 200 == 0) boton(B_ARR); gm = fmax(gm, act.g); for (int k = 0; k < act.v.n; k++) tm = fmax(tm, act.v.h[k].temp); if (!f && alt() < 33000) { foto("c3_reentrada"); f = 1; } if (!para && alt() < 7000 && len(barco_vsup(&act)) < 290) { boton(B_CRUZ); para = 1; espera(3); foto("c4_para"); } if (para && i % 200 == 0) boton(B_ARR); }
    printf("      G máxima %.1f, temperatura máxima %.0f K\n", gm, tm); ver(act.estado == S_POSADA, "vuelve entera de órbita", act.v.n); espera(.5); foto("c5_posada"); int h = pa.flota[0].usada; boton(B_CIRC); boton(B_CRUZ); espera(1); ver(!en_vuelo && !h, "recuperada", informe.ciencia);
}
static int cuantas(void) { int n = 0; for (int i = 0; i < NFLOTA; i++) n += pa.flota[i].usada; return n; }
static void guardar(void)
{
    puts("\n(d) Guardar, volver y retomar"); if (!a_orbita()) { ver(0, "sin órbita", 0); return; } boton(B_CUAD); boton(B_START); espera(.2); foto("d1_pausa"); double tp = pa.t; espera(1); ver(pa.t == tp, "la pausa para el tiempo", pa.t); double fo = pa.fondos; static Barco b; b = act; int pil = pilotos_libres(); boton(B_ABA); boton(B_CRUZ); espera(1); ver(!en_vuelo && cuantas() == 1, "la nave queda en la flota una vez", cuantas()); static Partida c; c = pa; memset(&pa, 0, sizeof pa); ver(partida_cargar(1) || partida_cargar(0), "carga", 0); ver(cuantas() == 1 && pa.fondos == c.fondos && pa.fondos == fo && pilotos_libres() == pil, "disco coherente", pa.fondos); Barco *g = NULL; for (int i = 0; i < NFLOTA; i++) if (pa.flota[i].usada) g = &pa.flota[i]; if (!g) return;
    ver(len(sub(g->r, b.r)) < 1e-6 && len(sub(g->vel, b.vel)) < 1e-9 && g->v.n == b.v.n && !memcmp(&g->v, &b.v, sizeof b.v) && !memcmp(g->piloto, b.piloto, 4), "misma nave, mismo sitio", len(sub(g->r, b.r))); double e0 = orbita(cuerpos[BRISA].mu, g->r, g->vel).a; double t0 = pa.t; for (int i = 0; i < 500; i++) { flota_avanza(pa.t, 700); pa.t += 700; } ver(fabs(orbita(cuerpos[BRISA].mu, g->r, g->vel).a - e0) < 1, "la flota sigue su órbita sin deriva (m)", pa.t - t0);
    pilotar_flota((int)(g - pa.flota)); espera(1); ver(en_vuelo && cuantas() == 0 && fabs(orb().a - e0) < 1, "retomada", orb().a - e0); int n = act.v.n; gas_tope(); espera(1); ver(act.empuje > 0, "y el motor responde", act.empuje); gas_corta(); boton(B_START); boton(B_ABA); boton(B_CRUZ); espera(1); ver(cuantas() == 1 && !en_vuelo && n == act.v.n, "otra vez en la flota", cuantas());
    /* posada en otro cuerpo */
    Barco *l = NULL; for (int i = 0; i < NFLOTA; i++) if (pa.flota[i].usada) l = &pa.flota[i]; if (!l) return; V3 u = norm(v3(-.3, -.8, .1)); l->cuerpo = GUIJA; l->estado = S_POSADA; l->nodo = 0; float com; nave_masa(&l->v, &com, NULL, NULL); l->rf = mul(u, cuerpos[GUIJA].radio + suelo(GUIJA, u) + com); V3 y = norm(cross(u, v3(0, 0, 1))); l->qf = qbase(cross(y, u), y, u); barco_posado(l, pa.t); pilotar_flota((int)(l - pa.flota)); espera(1.2); ver(en_vuelo && act.estado == S_POSADA && act.cuerpo == GUIJA, "retoma una nave posada en la luna", barco_altura(&act, pa.t)); foto("d2_luna"); for (int i = 0; i < 8; i++) boton(B_ARR); tp = pa.t; espera(2); ver(pa.t > tp + 20000, "acelera el tiempo en el suelo (s)", pa.t - tp); foto("d3_luna_noche"); for (int i = 0; i < 10; i++) boton(B_ABA); if (siguiente_accion(&act.v) == ACC_ENCENDER) boton(B_CRUZ); gas_tope(); espera(5); ver(act.estado == S_VUELO && alt() > 100, "despega de la luna", barco_altura(&act, pa.t)); foto("d4_despega_luna");
    boton(B_START); espera(.1); foto("d5_no_se_deja"); boton(B_ABA); boton(B_CRUZ); espera(.5); ver(en_vuelo, "no deja abandonar una nave que cae", 0); boton(B_START);
}
static void nodos(void) /* el resto de la maniobra siempre al día */
{
    puts("\n(n) Casos del nodo"); if (!a_orbita()) { ver(0, "sin órbita", 0); return; } boton(B_TRI); boton(B_CUAD); boton(B_DER); for (int i = 0; i < 30; i++) { pulsa = B_R; boton(B_DER); } pulsa = 0; espera(.3); ver(fabs(len(act.nodo_resto) - len(act.nodo_dv)) < .01 && act.nodo_dv.x > 100, "editar recalcula el resto", len(act.nodo_resto)); fila_a(1, 0); for (int i = 0; i < 40; i++) { pulsa = B_R; boton(B_DER); } pulsa = 0; espera(.3); int c; V3 r, v, d = nodo_dv_mundo(&act, pa.t, &c, &r, &v); ver(len(sub(d, act.nodo_resto)) < .5, "mover en el tiempo gira el resto", len(sub(d, act.nodo_resto))); boton(B_CUAD); boton(B_TRI);
    sas(SAS_NORMAL); espera(12); V3 dv0 = act.nodo_dv; gas_tope(); espera(2); gas_corta(); espera(1.5); d = nodo_dv_mundo(&act, pa.t, &c, &r, &v); ver(act.nodo && fabs(len(act.nodo_resto) - len(dv0)) < .01 && len(sub(d, act.nodo_resto)) < .5, "un empujón anterior no descuenta", len(act.nodo_resto));
    boton(B_START); boton(B_ABA); boton(B_CRUZ); espera(1); int k = -1; for (int i = 0; i < NFLOTA; i++) if (pa.flota[i].usada) k = i; if (k < 0) { ver(0, "no se guardó", 0); return; } flota_avanza(pa.t, 300); pa.t += 300; pilotar_flota(k); espera(1.5); d = nodo_dv_mundo(&act, pa.t, &c, &r, &v); ver(act.nodo && act.nodo_inic && len(sub(d, act.nodo_resto)) < .5, "tras guardar y retomar", len(act.nodo_resto));
    double nt = act.nodo_t; boton(B_TRI); boton(B_CRUZ); boton(B_CRUZ); boton(B_TRI); for (int i = 0; i < 60 * 60 && pa.t < nt - 80; i++) cua(); for (int i = 0; i < 60 * 300 && act.nodo && pa.t < nt + 2000; i++) { if (i % 30 == 0) boton(B_ARR); cua(); } ver(!act.nodo && act.sas != SAS_NODO, "si se pasa sin encender, se borra", pa.t - nt);
}
static void facil(void) { if (!pa.hangar) { espera(.5); foto("hangar_elige"); boton(B_DER); boton(B_CRUZ); espera(.3); } } /* primera visita: modo fácil */
static void desde_hangar(void)
{
    puts("\n(h) Del hangar al vuelo"); nueva(); pa.actual = pa.planos[0]; ir_a(PT_HANGAR); espera(2); foto("h1_hangar"); double f0 = pa.fondos; boton(B_START); espera(1.5); if (!en_vuelo) { foto("h2_dialogo"); boton(B_CRUZ); espera(1.5); } ver(en_vuelo && act.estado == S_POSADA && act.t0 < 0, "START en el hangar lanza", act.v.n); ver(fabs(f0 - pa.fondos - plano_precio(&pa.actual)) < .5, "cobra el plano actual", f0 - pa.fondos); foto("h3_vuelo"); espera(1); ver(act.t0 < 0, "ni el botón de lanzar enciende el motor", 0); boton(B_START); boton(B_ABA); boton(B_CRUZ); boton(B_CRUZ); espera(1.5); foto("h4_vuelta"); ver(!en_vuelo && pa.fondos == f0, "y la pausa devuelve al hangar", pa.fondos);
}
static void vistas(void) /* más capturas: menús llenos, laterales, sonda, SAS */
{
    puts("\n(v) Vistas"); nueva(); pa.libre = 1; despega(2); foto("g1_ciguena"); boton(B_CRUZ); espera(6); boton(B_CIRC); espera(.3); foto("g2_acciones"); boton(B_ABA); boton(B_ABA); boton(B_ABA); boton(B_CIRC); pulsa = B_CUAD; espera(.6); pulsa = B_CUAD | B_ABA; cua(); pulsa = B_CUAD; cua(); foto("g3_sas"); ver(act.sas == SAS_PRO, "mantener cuadrado y cruceta elige SAS", act.sas); pulsa = 0; cua(); ver(act.sas == SAS_PRO, "y soltar no lo cambia", act.sas); espera(20); foto("g4_subida"); boton(B_CRUZ); espera(.4); foto("g5_laterales"); boton(B_SELECT); espera(1); foto("g6_lejos"); en.rx = .7f; en.ry = .5f; espera(1); en.rx = en.ry = 0; foto("g7_camara");
    en_vuelo = 0; nueva(); pa.libre = 1; despega(3); foto("g8_sonda"); boton(B_CIRC); espera(.3); foto("g9_sonda_menu");
    en_vuelo = 0; nueva(); pa.libre = 1; Pila t; memset(&t, 0, sizeof t); snprintf(t.nombre, sizeof t.nombre, "Trío"); static const char *id[] = {"cap_albatros", "tanque_m2", "motor_titan"}; for (int i = 0; i < 3; i++) for (int z = 0; z < NPIEZAS; z++) if (!strcmp(piezas[z].id, id[i])) t.h[t.n++].p = z;
    lanzar(PLN(&t)); espera(1.2); boton(B_CRUZ); espera(5); foto("ga_tres"); act.piloto[3] = 4; foto("gb_cuatro"); act.piloto[2] = act.piloto[3] = 0; foto("gc_dos");
}
/* --- partida entera solo con botones --- */
static int cur[NCATS], cat_h; /* dónde está el catálogo del hangar */
static int libre_(int z) { return pa.tec[piezas[z].tec]; }
static int pon_pieza(const char *id)
{
    int z = 0, k = 0, pos = -1; while (z < NPIEZAS && strcmp(piezas[z].id, id)) z++; if (z == NPIEZAS || !libre_(z)) return 0;
    for (; cat_h != piezas[z].cat; cat_h = (cat_h + 1) % NCATS) boton(B_DER);
    for (int i = 0; i < NPIEZAS; i++) if (piezas[i].cat == cat_h && libre_(i)) { if (i == z) pos = k; k++; }
    for (; cur[cat_h] < pos; cur[cat_h]++) boton(B_ABA); for (; cur[cat_h] > pos; cur[cat_h]--) boton(B_ARR);
    Plano a = pa.actual; boton(B_CRUZ); return memcmp(&a, &pa.actual, sizeof a) != 0;
}
static int construye(const char **id, int n) /* vacía el hangar y monta la lista en orden */
{
    boton(B_TRI); boton(B_ARR); boton(B_ARR); boton(B_ARR); boton(B_CRUZ); cat_h = C_MANDO; ver(pantalla == PT_HANGAR && !pa.actual.n, "hangar vacío para empezar", pa.actual.n);
    int bien = 0; for (int i = 0; i < n; i++) { int k = pon_pieza(id[i]); if (!k) printf("      no entra %s\n", id[i]); bien += k; } return bien == n;
}
static int va_a(int p) { for (int i = 0; i < 180 && pantalla != p; i++) cua(); espera(.6); if (pantalla != p) printf("MAL pantalla %d y no %d\n", pantalla, p); return pantalla == p; }
static int titulo_a_base(int libre)
{
    remove("build/campana.sav"); remove("build/libre.sav"); quieto(); en_vuelo = 0; act.usada = 0; ir_a(PT_TITULO); va_a(PT_TITULO); foto(libre ? "o0_titulo" : "p0_titulo"); if (libre) boton(B_ABA); boton(B_CRUZ); int k = va_a(PT_BASE); ver(k && pa.libre == libre, "del título al centro espacial", pa.fondos); return k;
}
static void informe_a_base(void) { espera(3); boton(B_DER); boton(B_CRUZ); va_a(PT_BASE); }
static void anota(void) { boton(B_CIRC); espera(.1); boton(B_CRUZ); boton(B_CIRC); }
static int cae(void) /* hasta el suelo con el paracaídas */
{
    int para = 0, dato = 0; double ap = 0; for (int i = 0; i < 60 * 1500 && act.estado == S_VUELO && en_vuelo; i++) {
        cua(); ap = fmax(ap, alt()); if (alt() > cuerpos[BRISA].atm + 500 && i % 200 == 0) boton(B_ARR); double vs = dot(barco_vsup(&act), norm(act.r)), v = len(barco_vsup(&act));
        if (!dato && ap > 5000 && vs < 0) { anota(); dato = 1; }
        if (!para && vs < -20 && alt() < 9000 && !(v > PARA_V * .9 && act.qdin > 4500)) { boton(B_CRUZ); para = 1; espera(2); } if (para && i % 200 == 0) boton(B_ARR);
    }
    espera(1); return act.estado == S_POSADA;
}
static void campana_entera(void)
{
    puts("\n(p) Campaña entera, solo con botones"); if (!titulo_a_base(0)) return; foto("p1_centro"); boton(B_CRUZ); if (!va_a(PT_HANGAR)) return; facil();
    static const char *n1[] = {"cap_gorrion", "solido_petardo", "aleta", "para_punta"}; ver(construye(n1, 4), "nave propia montada con el catálogo", pa.actual.n); espera(.5); foto("p2_hangar"); double f0 = pa.fondos;
    boton(B_START); ver(va_a(PT_VUELO) && en_vuelo, "a la rampa", f0 - pa.fondos); foto("p3_rampa"); anota(); boton(B_CRUZ); ver(cae(), "despega, cae y se posa", act.v.n); foto("p4_suelo"); boton(B_CIRC); espera(.2); boton(B_CRUZ); ver(va_a(PT_INFORME), "recuperada, informe en pantalla", informe.ciencia); espera(2); foto("p5_informe");
    informe_a_base(); float c0 = pa.ciencia; boton(B_ABA); boton(B_ABA); boton(B_CRUZ); if (!va_a(PT_INVESTIGA)) return; foto("p6_investiga"); int t0 = 0, t1 = 0; for (int i = 0; i < NTEC; i++) t0 += pa.tec[i]; boton(B_CRUZ); espera(.5); boton(B_CRUZ); espera(1); foto("p7_nueva"); for (int i = 0; i < NTEC; i++) t1 += pa.tec[i];
    ver(t1 == t0 + 1 && pa.ciencia < c0, "tecnología investigada con lo ganado", c0 - pa.ciencia); if (t1 == t0) return; boton(B_CRUZ); espera(.3); boton(B_CUAD); if (!va_a(PT_HANGAR)) return; facil();
    ver(pa.tec[1] && pon_pieza("tanque_s1") + pon_pieza("motor_yunque") >= 1, "las piezas nuevas ya se pueden poner", pa.actual.n);
    static const char *n2[] = {"cap_gorrion", "tanque_s1", "tanque_s1", "aleta", "motor_yunque", "para_punta"}; ver(construye(n2, 6), "segunda nave, con motor líquido", pa.actual.n); foto("p8_segunda"); boton(B_START); if (!va_a(PT_VUELO)) return; ver(en_vuelo, "segundo vuelo", pa.fondos); boton(B_CRUZ); if (act.gas < .99) gas_tope(); ver(cae(), "despega, cae y se posa", act.v.n);
    boton(B_CIRC); espera(.2); boton(B_CRUZ); ver(va_a(PT_INFORME) && pa.vuelos == 2, "segundo informe", pa.ciencia); static Partida q; informe_a_base(); q = pa; ver(partida_cargar(0) && pa.fondos == q.fondos && pa.vuelos == q.vuelos, "todo guardado", pa.fondos);
}
static int sube(double obj);
static int frena(void);
static void orbita_propia(void)
{
    puts("\n(o) Nave propia, órbita y vuelta, solo con botones"); if (!titulo_a_base(1)) return; boton(B_CRUZ); if (!va_a(PT_HANGAR)) return; facil();
    static const char *n[] = {"cap_gorrion", "termometro", "escudo_s", "sep_s", "tanque_s3", "motor_chispa", "sep_s", "tanque_s3", "tanque_s3", "aleta_mando", "motor_yunque", "para_punta"}; ver(construye(n, 12), "nave propia de dos etapas", pa.actual.n); espera(.5); foto("o1_hangar");
    boton(B_START); if (!va_a(PT_VUELO)) return; foto("o2_rampa"); ver(sube(72000), "en órbita", 0); foto("o3_orbita"); espera(5); if (!frena()) return; ver(cae(), "vuelve entera de órbita", act.v.n); foto("o4_suelo"); boton(B_CIRC); espera(.2); boton(B_CRUZ); ver(va_a(PT_INFORME) && pa.vuelos == 1, "recuperada", informe.ciencia); espera(3); foto("o5_informe"); informe_a_base();
}
static void choque(void)
{
    puts("\n(e) Choque"); nueva(); double f0 = pa.fondos; despega(0); boton(B_CRUZ); for (int i = 0; i < 60 * 300 && act.estado != S_PERDIDA; i++) { cua(); if (i % 60 == 0 && i < 240) boton(B_ARR); } ver(act.estado == S_PERDIDA, "sin paracaídas se pierde", 0); espera(.15); foto("e1_explosion"); espera(4); foto("e2_perdida"); boton(B_CRUZ); espera(1); ver(en_vuelo && act.t0 < 0 && act.estado == S_POSADA, "vuelta a la rampa", 0); ver(fabs(f0 - pa.fondos - act.precio) < .5 && pilotos_libres() == casa0 - 1, "sin perder ni ganar", pa.fondos);
    boton(B_START); boton(B_ABA); espera(.1); foto("e3_pausa_rampa"); boton(B_CRUZ); boton(B_CRUZ); espera(1); ver(!en_vuelo && fabs(pa.fondos - f0) < .5 && pilotos_libres() == casa0, "volver al hangar lo devuelve todo", pa.fondos);
    despega(0); boton(B_CRUZ); for (int i = 0; i < 60 * 300 && act.estado != S_PERDIDA; i++) cua(); espera(4); boton(B_ABA); boton(B_ABA); boton(B_CRUZ); espera(1); int per = 0; for (int i = 0; i < NPILOTOS; i++) per += pa.pil[i].estado == 3; ver(!en_vuelo && per >= 1 && informe.n > 0 && !pa.hechos[2], "aceptar la pérdida cuesta nave y piloto", pa.fondos);
}
static void monos(int n)
{
    printf("\n(f) %d cuadros de pulsaciones al azar\n", n); u32 s = 0x51f15eed; static const u32 b[] = {B_CRUZ, B_CIRC, B_CUAD, B_TRI, B_ARR, B_ABA, B_IZQ, B_DER, B_L, B_R, B_START, B_SELECT}; long vu = 0, per = 0; double tmax = 0; int peor = 0; clock_t c0 = clock();
    nueva(); pa.libre = 1; memset(pa.tec, 1, sizeof pa.tec); for (int i = 0; i < n; i++) {
        if (!en_vuelo) { quieto(); espera(1); int k = -1; for (int j = 0; j < NFLOTA; j++) if (pa.flota[j].usada && azar(&s) % 3 == 0) k = j; if (cuantas() > 12) { for (int j = 0; j < NFLOTA; j++) memset(&pa.flota[j], 0, sizeof(Barco)); for (int j = 0; j < NPILOTOS; j++) if (pa.pil[j].estado == 2) pa.pil[j].estado = 1; k = -1; } if (k >= 0) pilotar_flota(k); else if (azar(&s) % 3 == 0 && orbitando.usada) { int j; for (j = 0; j < NFLOTA && pa.flota[j].usada; j++) { } pa.flota[j] = orbitando; memset(pa.flota[j].piloto, 0, 4); pilotar_flota(j); } else lanzar(&pa.planos[azar(&s) % 4]); vu++; quieto(); }
        unsigned antes = vuelo_rebobinados;
        if (azar(&s) % 6 == 0) pulsa = 0;
        if (azar(&s) % 5 == 0) pulsa ^= b[azar(&s) % LEN(b)];
        if (azar(&s) % 40 == 0) { en.lx = azarf(&s) * 2 - 1; en.ly = azarf(&s) * 2 - 1; en.rx = azarf(&s) * 2 - 1; en.ry = azarf(&s) * 2 - 1; } if (azar(&s) % 60 == 0) en.lx = en.ly = en.rx = en.ry = 0;
        en.toque = azar(&s) % 90 == 0 ? 2 : 0; en.pellizco = en.toque ? azarf(&s) * 60 - 30 : 0; int e0 = act.estado; clock_t c = clock(); double t0 = pa.t; cua(); double ms = (clock() - c) * 1e3 / CLOCKS_PER_SEC; if (ms > tmax) { tmax = ms; peor = i; } if (ms > 5 && getenv("LENTOS")) { Orbita o = orb(); static Tramo q[4]; clock_t k = clock(); int nq = trayectoria(act.cuerpo, act.r, act.vel, pa.t, q, 4); printf("  %d: %.1f ms, avanza %.0f s, cuerpo %d, alt %.0f, e %.3f, estado %d, flota %d; trayectoria %d tramos %.2f ms\n", i, ms, pa.t - t0, act.cuerpo, alt(), o.e, act.estado, cuantas(), nq, (clock() - k) * 1e3 / CLOCKS_PER_SEC); } per += act.estado == S_PERDIDA && e0 != S_PERDIDA;
        if (en_vuelo && pa.t < t0 - 1e-6 && act.t0 >= 0) {
            if (vuelo_rebobinados == antes + 1 && (pulsa & B_CRUZ))
                printf("OK  rebobinado confirmado en %d, de %.3f a %.3f s\n", i, t0, pa.t);
            else { printf("MAL el tiempo retrocede en %d\n", i); mal++; }
        }
        int vol = 0; for (int j = 0; j < NPILOTOS; j++) vol += pa.pil[j].estado == 2; int ab = 0; for (int j = 0; j < 4; j++) { ab += en_vuelo && act.piloto[j] > 0; for (int f = 0; f < NFLOTA; f++) ab += pa.flota[f].usada && pa.flota[f].piloto[j] > 0; } if (vol != ab) { printf("MAL pilotos descuadrados en %d: %d volando, %d a bordo\n", i, vol, ab); mal++; break; }
    }
    ver(1, "sin bloqueos ni números rotos; vuelos", vu); printf("      %ld pérdidas, cuadro peor %.1f ms (el %d), %.0f s en total\n", per, tmax, peor, (clock() - c0) / (double)CLOCKS_PER_SEC);
}
int main(int n, char **a)
{
    mkdir("build", 0777); mkdir("build/shots", 0777); const char *q = n > 1 ? a[1] : "todo"; int t = !strcmp(q, "todo"); host_sin_dibujo = 1; if (getenv("SINFOTOS")) fotos = 0;
    juego_iniciar(); clock_t c = clock(); if (t || strchr(q, 'a')) salto(); if (t || strchr(q, 'z')) propulsores(); if (t || strchr(q, 'b')) golondrina(); if (t || strchr(q, 'c')) reentra(); if (t || strchr(q, 'd')) guardar(); if (t || strchr(q, 'n')) nodos(); if (t || strchr(q, 'e')) choque(); if (t || strchr(q, 'p')) campana_entera(); if (t || strchr(q, 'o')) orbita_propia(); if (t || strchr(q, 'v')) vistas(); if (t || strchr(q, 'h')) desde_hangar(); if (t || strchr(q, 'f')) monos(n > 2 ? atoi(a[2]) : 20000);
    printf("\n%d fallos, %ld cuadros, %.1f s\n", mal, ncua, (clock() - c) / (double)CLOCKS_PER_SEC); return mal != 0;
}
