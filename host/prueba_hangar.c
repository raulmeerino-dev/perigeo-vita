/* Maneja el hangar solo con la entrada, como un jugador, y comprueba la nave en cada cuadro. */
#include "../src/hangar.h"
#include "../src/avion.h"
#include "host.h"
#include "pila.h"
#include <sys/stat.h>
static int mal, lanzadas; static Plano lanzada; static long cuadros;
int __wrap_lanzar(const Plano *p) { lanzadas++; lanzada = *p; return 0; }
static void ver(int ok, const char *f, double x) { printf("%s %-58s %.6g\n", ok ? "OK " : "MAL", f, x); mal += !ok; }
static void valido(void)
{
    Plano q = pa.actual, *p = &q; int m = pa.nplanos < 0 || pa.nplanos > NPLANOS || !memchr(p->nombre, 0, sizeof p->nombre) || !plano_sano(p);
    for (int i = 0; i < p->n && !m; i++) { int z = p->h[i].p; m |= !pieza_libre(z) || (p->h[i].sep && !(piezas[z].marcas & F_SEP)); if (i && p->h[i].como == J_LADO) m |= !cuelga(p->h[p->h[i].padre].p, z, J_LADO); }
    for (int i = 0; i < pa.nplanos; i++) { const char *s = pa.planos[i].nombre; m |= !*s || !memchr(s, 0, 24); for (; *s && !m; s++) if ((u8)*s >= 0xc0) m |= ((u8)s[1] & 0xc0) != 0x80; else if ((u8)*s >= 0x80 && ((u8)s[-1] < 0xc0)) m = 1; }
    if (m) { printf("MAL plano no válido en el cuadro %ld\n", cuadros); abort(); }
}
static const Pila *facil_(void) { static Pila f[4]; static int k; k = (k + 1) & 3; if (!pila_de_plano(&f[k], &pa.actual)) memset(&f[k], 0, sizeof f[k]); return &f[k]; }
#define AC facil_()
static void cuadro(int n) { while (n-- > 0) { host_cuadro(1 / 60.f); cuadros++; valido(); } }
static void pulsa(u32 b) { en.nue = en.rep = en.pul = b; cuadro(1); en.pul = 0; cuadro(1); }
static void varias(u32 b, int n) { while (n-- > 0) pulsa(b); }
static void palo(float x, float y) { en.lx = x; en.ly = y; cuadro(1); en.lx = en.ly = 0; cuadro(1); }
static void toca(float x, float y) { en.toque = en.toque_nuevo = 1; en.tx = x; en.ty = y; cuadro(1); en.toque = 0; cuadro(1); }
static void foto(const char *n) { char s[80]; cuadro(60); host_sin_dibujo = 0; host_cuadro(1 / 60.f); host_sin_dibujo = 1; snprintf(s, sizeof s, "build/shots/h_%s.png", n); host_captura(s); }
/* El catálogo empieza en la categoría y pieza que se recuerda; se busca como lo haría el jugador. */
static int cat_ahora, cur[NCATS];
static int orden(int z) { int k = 0; for (int i = 0; i < z; i++) k += piezas[i].cat == piezas[z].cat && pieza_libre(i); return k; }
static int visibles(int c) { int k = 0; for (int i = 0; i < NPIEZAS; i++) k += piezas[i].cat == c && (pieza_libre(i) || tec_disponible(piezas[i].tec) == 1); return k; }
static void busca(int z)
{
    while (cat_ahora != piezas[z].cat) { pulsa(B_DER); cat_ahora = (cat_ahora + 1) % NCATS; }
    if (cur[cat_ahora] >= visibles(cat_ahora)) cur[cat_ahora] = visibles(cat_ahora) - 1;
    while (cur[cat_ahora] != orden(z)) { int d = cur[cat_ahora] < orden(z) ? 1 : -1; pulsa(d > 0 ? B_ABA : B_ARR); cur[cat_ahora] += d; }
}
static void pon(int z) { busca(z); pulsa(B_CRUZ); }
static int iguales(const Plano *a, const Plano *b) { return a->n == b->n && !memcmp(a->h, b->h, sizeof a->h[0] * a->n); }
static void nueva(void) { pulsa(B_TRI); varias(B_ARR, 3); pulsa(B_CRUZ); cat_ahora = C_MANDO; }
static void a_planos(void) { pulsa(B_TRI); varias(B_ARR, 5); pulsa(B_CRUZ); }
static void sal_y_entra(void) { ir_a(PT_BASE); cuadro(40); ir_a(PT_HANGAR); cuadro(40); }
/* --- edición libre --- */
static void anda(float x, float y) { extern int taller_cursor(float *, float *); float cx, cy; for (int i = 0; i < 400; i++) { taller_cursor(&cx, &cy); float dx = x - cx, dy = y - cy, l = hypotf(dx, dy); if (l < 2) break; float k = l < 30 ? .3f : .9f; en.lx = dx / l * k; en.ly = dy / l * k; cuadro(1); } en.lx = en.ly = 0; cuadro(1); }
static void sac(int z) { busca(z); pulsa(B_CRUZ); cuadro(50); }
static int cuenta_p(int z) { int s = 0; for (int i = 0; i < pa.actual.n; i++) s += pa.actual.h[i].p == z; return s; }
static void apunta_a(int g, float dx, float dy) { extern int taller_punto(int, int, float *, float *); float x, y; for (int i = 0; i < 3; i++) { cuadro(40); taller_punto(g, 0, &x, &y); anda(x + dx, y + dy); } }
static int donde_p(int z) { for (int i = 0; i < pa.actual.n; i++) if (pa.actual.h[i].p == z) return i; return -1; }
static void libre(void)
{
    extern int taller_lleva(void), taller_punto(int g, int j, float *x, float *y), taller_cursor(float *, float *); memset(&en, 0, sizeof en);
    partida_nueva(1); sal_y_entra(); foto("elige"); pulsa(B_CRUZ); ver(pa.hangar == 2, "la primera vez se elige: modo libre", pa.hangar); cat_ahora = -1; { extern int taller_cat(int *); cat_ahora = taller_cat(cur); }
    pulsa(B_TRI); varias(B_ARR, 3); pulsa(B_CRUZ); { extern int taller_cat(int *); cat_ahora = taller_cat(cur); } ver(!pa.actual.n, "nave nueva", 0); foto("libre_vacio");
    /* solo con el botón X: cada pieza se propone en su sitio */
    static const int z[] = {P_GORRION, P_PARA, P_SEPS, P_S3, P_S3, P_YUNQUE}; for (int i = 0; i < 6; i++) { sac(z[i]); ver(taller_lleva(), piezas[z[i]].nombre, i); if (i == 3) foto("libre_llevando"); pulsa(B_CRUZ); }
    ver(pa.actual.n == 6 && !plano_aviso(&pa.actual) && !taller_lleva(), "cohete montado solo con X", pa.actual.n); Pila f; ver(pila_de_plano(&f, &pa.actual) && f.h[0].p == P_PARA && f.h[1].p == P_GORRION && f.h[2].p == P_SEPS && f.h[5].p == P_YUNQUE, "   en su orden", f.n); foto("libre_columna");
    /* aceleradores propios: desacoplador lateral, tanque, motor y nariz */
    sac(P_SEPL); int t = donde_p(P_S3); apunta_a(t, 12, 8); foto("libre_costado"); pulsa(B_CRUZ); int d = donde_p(P_SEPL); ver(d > 0 && pa.actual.h[d].como == J_LADO && pa.actual.h[d].num == 2 && piezas[pa.actual.h[pa.actual.h[d].padre].p].cat == C_TANQUE, "desacopladores a los lados, de dos en dos", d);
    sac(P_S2); pulsa(B_CRUZ); int a = donde_p(P_S2); ver(a > 0 && pa.actual.h[a].padre == d && pa.actual.h[a].como == J_LADO, "   sujetan un tanque", a); sac(P_YUNQUE); foto("libre_motor"); pulsa(B_CRUZ); ver(pa.actual.h[pa.actual.n - 1].padre == a && pa.actual.h[pa.actual.n - 1].como == J_DEBAJO, "   con su motor debajo", pa.actual.h[pa.actual.n - 1].padre); sac(P_NARIZ); pulsa(B_CRUZ); ver(pa.actual.h[pa.actual.n - 1].padre == a && pa.actual.h[pa.actual.n - 1].como == J_ENCIMA, "   y su nariz encima", 0);
    sac(P_ALETA); foto("libre_aleta"); pulsa(B_CRUZ); ver(cuenta_p(P_ALETA) == 1, "aletas", pa.actual.h[donde_p(P_ALETA)].num); foto("libre_nave"); ver(!plano_aviso(&pa.actual), "puede volar", 0); ver(plano_piezas(&pa.actual) == 6 + 2 * 4 + (pa.actual.h[donde_p(P_ALETA)].num * nave_geo(&(Nave){0})->n + 0) + pa.actual.h[donde_p(P_ALETA)].num * (pa.actual.h[donde_p(P_ALETA)].padre == a ? 2 : 1), "piezas contadas", plano_piezas(&pa.actual));
    /* coger de la nave se lleva todo lo que cuelga; cancelar lo devuelve; tirar lo borra; deshacer lo recupera */
    Plano q = pa.actual; d = donde_p(P_SEPL); a = donde_p(P_S2); apunta_a(a, 0, 0); foto("libre_senala"); pulsa(B_CRUZ); ver(taller_lleva() && pa.actual.n < q.n - 2 && cuenta_p(P_S2) == 0, "coger el tanque se lleva motor y nariz", pa.actual.n); foto("libre_cogido"); pulsa(B_CIRC); ver(!memcmp(&q, &pa.actual, sizeof q), "cancelar lo deja como estaba", pa.actual.n);
    apunta_a(donde_p(P_S2), 0, 0); pulsa(B_CUAD); ver(cuenta_p(P_S2) == 0, "borrar quita la rama entera", pa.actual.n); pulsa(B_L); ver(!memcmp(&q, &pa.actual, sizeof q), "deshacer la devuelve", pa.actual.n);
    apunta_a(donde_p(P_S2), 0, 0); pulsa(B_CRUZ); pulsa(B_CRUZ); ver(plano_piezas(&pa.actual) == plano_piezas(&q) && pa.actual.n == q.n, "soltarlo donde estaba no cambia nada", pa.actual.n);
    /* simetría y ángulo con botones */
    sac(P_LPET); apunta_a(donde_p(P_S3), 10, 0); for (int i = 0; i < 6; i++) pulsa(B_L); pulsa(B_R); pulsa(B_R); int g0 = pa.actual.n; pulsa(B_DER); pulsa(B_CRUZ); ver(pa.actual.h[g0].p == P_LPET && pa.actual.h[g0].num == 3, "simetría de tres con R", pa.actual.h[g0].num); foto("libre_tres"); pulsa(B_L);
    /* uno solo: avisa de que se va de lado */
    sac(P_LPET); apunta_a(donde_p(P_S3), 10, 0); for (int i = 0; i < 6; i++) pulsa(B_L); pulsa(B_CRUZ); foto("libre_torcida"); pulsa(B_L);
    { Plano z = pa.actual; z.h[donde_p(P_SEPL)].num = 1; extern void calcula(const Plano *); extern int hangar_avisa(const char *); calcula(&z); ver(hangar_avisa("de lado"), "con un solo acelerador avisa de que se irá de lado", 0); calcula(&pa.actual); ver(!hangar_avisa("de lado"), "   y con dos no", 0); }
    /* opciones: altura, copias, ángulo */
    { extern void taller_elige(int); taller_elige(donde_p(P_SEPL)); } pulsa(B_TRI); foto("libre_opciones"); d = donde_p(P_SEPL); int sp = sep_porcentaje(pa.actual.h[d].sep); pulsa(B_DER); ver(sep_porcentaje(pa.actual.h[d].sep) == sp + 5, "fuerza del desacoplador lateral", sep_porcentaje(pa.actual.h[d].sep)); pulsa(B_ABA); pulsa(B_DER); ver(pa.actual.h[d].num == 3, "copias", pa.actual.h[d].num); pulsa(B_IZQ); pulsa(B_ABA); int an = pa.actual.h[d].ang; pulsa(B_DER); ver(pa.actual.h[d].ang == (an + 1) % 72, "ángulo", pa.actual.h[d].ang); pulsa(B_ABA); int zz = pa.actual.h[d].z; pulsa(B_ARR); pulsa(B_ABA); pulsa(B_IZQ); ver(pa.actual.h[d].z == zz - 1, "altura", pa.actual.h[d].z);
    /* etapas a mano */
    pulsa(B_ABA); pulsa(B_CRUZ); foto("libre_etapas"); Nave v; nave_de_plano(&v, &pa.actual); ver(!(pa.actual.modo & PL_MANO), "al entrar siguen automáticas", 0); pulsa(B_DER); ver(pa.actual.modo & PL_MANO, "mover una acción las pasa a mano", 0); nave_de_plano(&v, &pa.actual); foto("libre_etapas2"); varias(B_DER, 3); varias(B_ABA, 2); varias(B_IZQ, 5); foto("libre_etapas3"); { extern int hangar_avisa(const char *); ver(hangar_avisa("sin haberse encendido"), "avisa del motor que se tira sin usar", 0); } ver(plano_sano(&pa.actual), "y sigue siendo una nave válida", 0); { int max = 0, usa[256] = {0}, hueco = 0; for (int i = 0; i < pa.actual.n; i++) for (int k = 0; k < 2; k++) if (etapa_pide(pa.actual.h[i].p, k)) { usa[pa.actual.h[i].eta[k]] = 1; if (pa.actual.h[i].eta[k] > max) max = pa.actual.h[i].eta[k]; } for (int i = 0; i <= max; i++) hueco |= !usa[i]; ver(!hueco, "sin etapas vacías", max + 1); }
    pulsa(B_CIRC); pulsa(B_CIRC); sac(P_TERMO); pulsa(B_CRUZ); sac(P_LPET); apunta_a(donde_p(P_S3), 10, 0); pulsa(B_CRUZ); ver(pa.actual.modo & PL_MANO && !plano_aviso(&pa.actual), "añadir con etapas a mano las conserva", pa.actual.modo); foto("libre_mano");
    { extern void taller_elige(int); taller_elige(1); } pulsa(B_TRI); for (int i = 0; i < 12; i++) { extern int taller_op(void); if (taller_op() == 16) break; pulsa(B_ABA); } pulsa(B_CRUZ); pulsa(B_CUAD); ver(!(pa.actual.modo & PL_MANO), "vuelta a automático", pa.actual.modo); pulsa(B_CIRC); pulsa(B_CIRC);
    /* cambiar de modo */
    pulsa(B_TRI); for (int i = 0; i < 16; i++) { extern int taller_op(void); if (taller_op() == 11) break; pulsa(B_ABA); } pulsa(B_CRUZ); ver(pa.hangar == 2, "el modo fácil rechaza esta nave", pa.hangar); pulsa(B_CIRC); int lz = lanzadas; pulsa(B_START); ver(lanzadas == lz + 1, "START la lanza", lanzadas);
    int previos=pa.nplanos; a_planos(); pulsa(B_CRUZ); varias(B_CUAD, 24); pulsa(B_CRUZ); pulsa(B_CRUZ); pulsa(B_START); foto("libre_planos"); ver(pa.nplanos == previos+1, "plano libre guardado", pa.nplanos); pulsa(B_CIRC); pulsa(B_CIRC); q = pa.actual; sal_y_entra(); ver(!memcmp(&q, &pa.actual, sizeof q), "y sigue ahí al volver", pa.actual.n);
    a_planos(); varias(B_ABA, 2); pulsa(B_CRUZ); foto("libre_primer"); ver(pa.hangar == 2 && piezas[pa.actual.h[0].p].cat == C_MANDO, "un plano sencillo se abre en libre con la cápsula de raíz", pa.actual.h[0].p);
    pulsa(B_TRI); for (int i = 0; i < 16; i++) { extern int taller_op(void); if (taller_op() == 11) break; pulsa(B_ABA); } pulsa(B_CRUZ); ver(pa.hangar == 1 && AC->n == 3, "y ese sí pasa al modo fácil", AC->n); foto("facil_de_nuevo"); pulsa(B_TRI); varias(B_ARR, 6); pulsa(B_CRUZ); ver(pa.hangar == 2, "y de vuelta al libre", pa.hangar);
    /* con el dedo: tocar una pieza del catálogo, arrastrarla y soltarla */
    pulsa(B_TRI); varias(B_ARR, 3); pulsa(B_CRUZ); toca(100, 145); ver(taller_lleva(), "tocar el catálogo coge la pieza", taller_lleva()); toca(480, 260); ver(pa.actual.n == 1, "tocar el centro la deja", pa.actual.n);
}
int main(int c, char **v)
{
    int pasos = c > 1 ? atoi(v[1]) : 40000; mkdir("build", 0777); mkdir("build/shots", 0777); remove("build/campana.sav"); juego_iniciar(); host_sin_dibujo = 1;
    partida_nueva(0); pa.hangar = 1; ir_a(PT_HANGAR); cuadro(40); foto("inicio");

    /* desde cero, igual que el primer plano */
    nueva(); ver(AC->n == 0, "nave nueva: hangar vacío", AC->n); foto("vacio");
    pulsa(B_START); ver(!lanzadas, "vacía no despega", lanzadas);
    pon(P_GORRION); foto("capsula"); pon(P_PARA); pon(P_PETARDO); busca(P_ALETA); palo(-1, 0); pulsa(B_CRUZ); foto("primera");
    const Plano *o = &pa.planos[0]; ver(iguales(&pa.actual, o), "nave igual a la del primer plano", AC->n); ver(!plano_aviso(&pa.actual), "sin avisos que impidan volar", 0);
    Nave a, b; Etapa ea[8], eb[8]; nave_de_plano(&a, &pa.actual); nave_de_plano(&b, o); int na = etapas(&a, 9.80665, ea, 8), nb = etapas(&b, 9.80665, eb, 8); ver(na == nb && na == 1 && !memcmp(ea, eb, sizeof ea[0] * na), "mismas etapas", ea[0].dv);
    pulsa(B_START); ver(lanzadas == 1 && iguales(&lanzada, o), "START la lanza", lanzadas);

    /* deshacer y rehacer */
    Plano fin = pa.actual; varias(B_L, 4); ver(AC->n == 0, "cuatro pasos atrás: vacía otra vez", AC->n); varias(B_R, 4); ver(!memcmp(&pa.actual, &fin, sizeof fin), "y cuatro adelante", AC->n);

    /* aceleradores laterales, con partida libre y todas las piezas */
    partida_nueva(1); pa.hangar = 1; sal_y_entra(); nueva(); pon(P_GORRION); pon(P_PARA); foto("punta"); pon(P_ESCS); pon(P_SEPS); pon(P_S3); pon(P_CHISPA); pon(P_SEPS); pon(P_YUNQUE); pon(P_S3); pon(P_S3); foto("dos_etapas");
    busca(P_CHISPA); foto("motor_talos");
    float ep = cu.ep[0];
    toca(920, 65); foto("motor_nix");
    ver(hg.ref == GUIJA && cu.ep[0] > ep, "Nix cambia el empuje/peso al tocar la flecha derecha", cu.ep[0]);
    toca(710, 65); ver(hg.ref == BRISA && cu.ep[0] == ep, "volver a Talos con la izquierda", cu.ep[0]);
    ver(AC->n == 10 && AC->h[9].p == P_YUNQUE && AC->h[8].p == P_S3, "los tanques se ponen encima del motor", AC->n); ver(!plano_aviso(&pa.actual), "la nave de dos etapas puede volar", 0);
    static const int ns[] = {1, 2, 3, 4, 6, 8}; busca(P_LPET); for (int i = 0; i < 6; i++) palo(-1, 0);
    for (int i = 0; i < 6; i++) { pulsa(B_CRUZ); ver(AC->h[8].lat[0] == P_LPET + 1 && AC->h[8].nlat[0] == ns[i], "propulsores laterales con simetría", AC->h[8].nlat[0]); palo(1, 0); } foto("laterales8");
    pon(P_LTRU); ver(AC->h[8].nlat[0] == 6, "ocho grandes no caben: se quedan en seis", AC->h[8].nlat[0]); foto("laterales");
    {
        static Partida original;
        original = pa;
        pa.libre = 0; pa.fondos = 100000; memset(pa.tec, 1, sizeof pa.tec);
        foto("refuerzo");
        ver(cu.precio > plano_precio(&pa.actual), "rampa inicial cobra el refuerzo", cu.precio);
        pa.rampa = 1; foto("rampa");
        ver(cu.precio == plano_precio(&pa.actual), "mejorar la rampa quita el recargo del mismo plano", cu.precio);
        pa = original;
    }
    busca(P_TERMO); palo(-1, 0); palo(-1, 0); palo(-1, 0); palo(-1, 0); palo(-1, 0); pulsa(B_CRUZ); ver(AC->h[8].lat[1] == P_TERMO + 1 && AC->h[8].nlat[1] == 1, "termómetro en la ranura pequeña", AC->h[8].nlat[1]);
    { Nave w; Etapa e[8]; nave_de_plano(&w, &pa.actual); int n = etapas(&w, 9.80665, e, 8); ver(n == 3 && e[0].twr > e[1].twr, "laterales, central y superior: tres etapas", n); }
    pulsa(B_CUAD); ver(!AC->h[8].lat[1] && AC->h[8].lat[0], "quitar solo el lateral elegido", 0); busca(P_LTRU); pulsa(B_CUAD); ver(!AC->h[8].lat[0] && AC->n == 10, "y luego los grandes", 0);

    /* separación */
    palo(0, -1); palo(0, -1); ver(AC->h[6].p == P_SEPS, "desacoplador elegido con la palanca", 6); busca(P_S1); foto("separador"); int pct[] = {0, 50, 100}; double vel[3];
    pulsa(B_TRI);
    for (int k = 0; k < 3; k++) {
        varias(B_IZQ, 21); varias(B_DER, pct[k] / 5); ver(sep_porcentaje(AC->h[6].sep) == pct[k], "ajuste de separación (%)", sep_porcentaje(AC->h[6].sep));
        Barco w; barco_en_rampa(&w, &pa.actual, 0); for (int i = 6; i < 10; i++) w.v.h[i].comb = 0; V3 v0 = w.vel; neventos = 0; barco_separar(&w, 6, 0); vel[k] = len(sub(w.vel, eventos[0].vel)); (void)v0; if (k) foto(k == 1 ? "sep50" : "sep100");
        extern float hangar_vel_separa(int); ver(fabs(hangar_vel_separa(6) - vel[k]) < 1e-3, "la velocidad mostrada es la de barco_separar (m/s)", vel[k]);
    }
    ver(vel[0] < 1e-9 && fabs(vel[2] - 2 * vel[1]) < 1e-6 && vel[2] > 0, "0 no empuja y 100 es el doble que 50", vel[2]);
    pulsa(B_CIRC); pulsa(B_L); int s0 = sep_porcentaje(AC->h[6].sep); ver(s0 != 100, "deshacer recupera el ajuste anterior", s0); pulsa(B_R); ver(sep_porcentaje(AC->h[6].sep) == 100, "rehacer", 100);

    /* mover, duplicar, sustituir, encima */
    busca(P_S1); palo(0, 1); palo(0, 1); Pila q = *AC; int s8 = 8;
    pulsa(B_TRI); pulsa(B_IZQ); ver(AC->h[7].p == q.h[8].p && AC->h[8].p == q.h[7].p, "mover arriba", 7); pulsa(B_DER); pulsa(B_ABA); pulsa(B_CRUZ); ver(AC->n == 11 && AC->h[9].p == q.h[s8].p, "duplicar", AC->n); foto("opciones"); pulsa(B_ABA); pulsa(B_CRUZ); ver(AC->n == 10, "quitar", AC->n); pulsa(B_CIRC);
    palo(1, 0); palo(1, 0); pulsa(B_CRUZ); ver(AC->n == 10 && AC->h[8].p == P_S1, "sustituir", AC->h[8].p); palo(-1, 0); busca(P_S2); pulsa(B_CRUZ); ver(AC->h[8].p == P_S2 && AC->h[9].p == P_S1, "poner encima", AC->h[8].p); palo(-1, 0);

    /* planos */
    int np = pa.nplanos; Plano mia = pa.actual; a_planos(); foto("planos_guardar"); pulsa(B_CRUZ); foto("nombre"); varias(B_CUAD, 12); pulsa(B_ARR); pulsa(B_ARR); foto("nombre2"); for (int i = 0; i < 30; i++) pulsa(B_CRUZ); pulsa(B_START); foto("planos");
    ver(pa.nplanos == np + 1 && iguales(&pa.planos[np], &mia), "plano guardado", pa.nplanos); printf("    nombre: «%s» (%d bytes)\n", pa.planos[np].nombre, (int)strlen(pa.planos[np].nombre)); { Partida *t = malloc(sizeof *t); *t = pa; ver(partida_cargar(1) && pa.nplanos == np + 1 && iguales(&pa.actual, &mia), "y está en el fichero de la partida", pa.nplanos); free(t); }
    pulsa(B_CIRC); pulsa(B_CIRC); nueva(); a_planos(); varias(B_ARR, 1); foto("planos_ultimo"); pulsa(B_CRUZ); ver(iguales(&pa.actual, &mia), "abrir devuelve la misma nave", AC->n);
    a_planos(); pulsa(B_CRUZ); pulsa(B_START); foto("sustituir"); pulsa(B_CIRC); ver(pa.nplanos == np + 1, "mismo nombre: pregunta y no duplica", pa.nplanos);
    varias(B_ARR, 1); pulsa(B_CUAD); foto("borrar"); pulsa(B_CIRC); ver(pa.nplanos == np + 1, "decir que no conserva el plano", pa.nplanos); pulsa(B_CUAD); pulsa(B_CRUZ); ver(pa.nplanos == np, "borrado", pa.nplanos); pulsa(B_CIRC); pulsa(B_CIRC);

    /* persistencia y naves extremas */
    mia = pa.actual; sal_y_entra(); ver(!memcmp(&mia, &pa.actual, sizeof mia), "la nave sigue ahí al salir y volver", AC->n);
    for (int i = 1; i < 4; i++) { a_planos(); varias(B_ABA, i + 2); pulsa(B_CRUZ); char n[16]; snprintf(n, sizeof n, "plano%d", i); foto(n); }
    nueva(); pon(P_ALBATROS); pon(P_ADAPT); pon(P_TITAN); foto("ancha"); for (int i = 0; i < 30; i++) pon(P_M3); ver(AC->n == MAXF, "nunca pasa del máximo", AC->n); foto("altisima"); ver(host_cua_max < 3u << 20, "memoria del cuadro (KB)", host_cua_max / 1024.);
    pulsa(B_SELECT); foto("cerca"); pulsa(B_SELECT); foto("detalle"); pulsa(B_SELECT);
    busca(P_LPET); for (int i = 0; i < 6; i++) palo(1, 0); for (int i = 0; i < 24; i++) { pulsa(B_CRUZ); palo(0, -1); } busca(P_SISMO); for (int i = 0; i < 24; i++) { pulsa(B_CRUZ); palo(0, 1); } foto("bestia"); a_planos(); foto("bestia_plano"); pulsa(B_CIRC); pulsa(B_CIRC); ver(host_cua_max < 2900u << 10, "memoria con la nave más cargada (KB)", host_cua_max / 1024.); pulsa(B_SELECT); foto("bestia_cerca"); pulsa(B_SELECT); pulsa(B_SELECT);

    /* táctil */
    nueva(); cat_ahora = cur[C_MANDO] = 0; toca(100, 145); toca(100, 145); ver(AC->n == 1, "tocar una pieza la elige y otra vez la pone", AC->n); int lt = lanzadas; pon(P_YUNQUE); pon(P_S1); pon(P_PARA); toca(820, 485); ver(lanzadas == lt + 1, "tocar Lanzar lanza", lanzadas);
    for (int i = 0; i < NCUERPOS - 3; i++) toca(800, 60); foto("otro_mundo"); toca(470, 200); int n1 = AC->n; pulsa(B_CUAD); ver(AC->n == n1 - 1, "tocar la nave elige una pieza", AC->n);

    busca(P_TITAN); foto("titan_orvantis");
    toca(920, 65); toca(920, 65);
    /* Avión propio sin abrir ningún plano. El acceso táctil solo busca el ala. */
    nueva(); cuadro(180); foto("desde_cero");
    ver(!pa.actual.n, "crear desde cero deja la mesa vacía", pa.actual.n);
    cat_ahora = hg.cat; memcpy(cur, hg.cursor, sizeof cur);
    pon(P_GORRION); toca(820, 411); foto("ala_delta");
    ver(pa.actual.n == 1 && elegida() == P_DELTA, "el acceso al ala no la coloca por su cuenta", elegida());
    cat_ahora = hg.cat; memcpy(cur, hg.cursor, sizeof cur);
    pulsa(B_CRUZ); pon(P_YUNQUE); pon(P_NARIZ); foto("avion_aviso");
    ver(AC->n == 4 && AC->h[0].p == P_NARIZ && AC->h[1].p == P_GORRION && AC->h[2].p == P_DELTA && AC->h[3].p == P_YUNQUE, "avión propio con cabina, ala, motor y cono", pa.actual.n);
    int vuelos = lanzadas;
    pulsa(B_START);
    ver(lanzadas == vuelos + 1 && iguales(&lanzada, &pa.actual), "START envía el montaje propio a pista", lanzadas);
    Barco avion; barco_en_rampa(&avion, &lanzada, 0);
    double inclinacion = dot(norm(avion.rf), qrot(avion.qf, v3(0, 0, 1)));
    ver(avion_es(&avion.v) && fabs(inclinacion) < .001, "en pista la nariz queda horizontal", inclinacion);
    { extern int hangar_avisa(const char *); ver(avion_es(&cu.v) && !hangar_avisa("paracaídas"), "tren fijo en vez del aviso de paracaídas", cu.piezas); }
    /* Deshacer el cono demasiado ancho, montar un paracaídas de 625 mm
       y verificar que se conserva el diseño propio, incluido el tren. */
    pulsa(B_L); pon(P_PARA); busca(P_YUNQUE); cuadro(180); foto("avion_propio");
    ver(AC->n == 4 && AC->h[0].p == P_PARA && avion_es(&cu.v) && !cu.impide, "cambiar el morro sin perder ala ni motor", cu.piezas);

    /* campaña con piezas por investigar */
    partida_nueva(0); pa.hangar = 1; pa.tec[1] = pa.tec[2] = 1; pa.fondos = 900; sal_y_entra();
    /* Al abrir una partida sin nave el hangar vuelve a Mando. */
    cat_ahora = hg.cat; memcpy(cur, hg.cursor, sizeof cur);
    busca(P_S1); foto("campana"); busca(P_YUNQUE); pulsa(B_ABA); foto("bloqueada"); ver(elegida() == P_TRUENO && !pieza_libre(elegida()), "el catálogo muestra el sólido pendiente de investigar", elegida()); Plano antes = pa.actual; pulsa(B_CRUZ); ver(!memcmp(&antes, &pa.actual, sizeof antes), "una pieza sin investigar no se pone", 0);
    a_planos(); varias(B_ABA, 4); foto("plano_falta"); pulsa(B_CRUZ); ver(!memcmp(&antes, &pa.actual, sizeof antes), "un plano con piezas sin investigar no se abre", 0); pulsa(B_CIRC); pulsa(B_CIRC); int lz = lanzadas; pulsa(B_START); ver(lanzadas == lz, "sin fondos no despega", pa.fondos);

    libre();
    /* al azar */
    u32 az = 12345; lz = lanzadas; int lleno = 0;
    for (int t = 0; t < 4; t++) {
        partida_nueva(t & 1); pa.hangar = t < 2 ? 1 : 2; if (t == 2) for (int i = 1; i < NTEC; i += 2) pa.tec[i] = 1;
        ir_a(PT_BASE); cuadro(40); ir_a(PT_HANGAR); cuadro(40);
        for (int i = 0; i < pasos / 4; i++) {
            u32 r = azar(&az) % 100, b = r < 26 ? B_CRUZ : r < 40 ? B_ABA : r < 52 ? B_ARR : r < 62 ? B_DER : r < 70 ? B_IZQ : r < 73 ? B_CUAD : r < 78 ? B_TRI : r < 80 ? B_CIRC : r < 84 ? B_L : r < 87 ? B_R : r < 89 ? B_SELECT : r < 91 ? B_START : 0; if (azar(&az) % 40 == 0) b |= 1u << (azar(&az) % 12);
            en.nue = en.rep = en.pul = b; if (azar(&az) % 6 == 0) { en.lx = azarf(&az) * 2 - 1; en.ly = azarf(&az) * 2 - 1; en.rx = azarf(&az) * 2 - 1; en.ry = azarf(&az) * 2 - 1; }
            if (azar(&az) % 9 == 0) { en.toque = 1 + azar(&az) % 2; en.toque_nuevo = 1; en.tx = azarf(&az) * 960; en.ty = azarf(&az) * 544; en.pellizco = azarf(&az) * 40 - 20; } else en.toque = 0;
            cuadro(1); lleno |= pa.actual.n == MAXP || plano_piezas(&pa.actual) == MAXI; if (i % 200 == 0) { ir_a(PT_HANGAR); if (i % 2000 == 0) { cuadro(40); } }
        }
        memset(&en, 0, sizeof en);
    }
    ver(1, "pulsaciones al azar sin una sola nave imposible (cuadros)", cuadros); printf("    lanzamientos al azar %d, nave llena %d, memoria máxima %lu KB\n", lanzadas - lz, lleno, host_cua_max / 1024);
    printf(mal ? "%d FALLOS\n" : "todo bien\n", mal); return mal != 0;
}
