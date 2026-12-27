/* Maneja el hangar solo con la entrada, como un jugador, y comprueba la nave en cada cuadro. */
#include "../src/juego.h"
#include "host.h"
#include <sys/stat.h>
static int mal, lanzadas; static Plano lanzada; static long cuadros;
int __wrap_lanzar(const Plano *p) { lanzadas++; lanzada = *p; return 0; }
static void ver(int ok, const char *f, double x) { printf("%s %-58s %.6g\n", ok ? "OK " : "MAL", f, x); mal += !ok; }
static void valido(void)
{
    const Plano *p = &pa.actual; int m = p->n < 0 || p->n > MAXP || pa.nplanos < 0 || pa.nplanos > NPLANOS || !memchr(p->nombre, 0, sizeof p->nombre);
    for (int i = 0; i < p->n && !m; i++) {
        int z = p->h[i].p; m |= z >= NPIEZAS || piezas[z].lado || !pieza_libre(z) || p->h[i].sep > 101 || (p->h[i].sep && !(piezas[z].marcas & F_SEP));
        for (int k = 0; k < 2; k++) { int l = p->h[i].lat[k], n = p->h[i].nlat[k]; if (!l && !n) continue; m |= !l || !n || l > NPIEZAS || piezas[l - 1].lado != k + 1 || !pieza_libre(l - 1) || !(n == 1 || n == 2 || n == 3 || n == 4 || n == 6 || n == 8) || piezas[z].marcas & (F_SEP | F_PUNTA | F_ESCUDO); }
    }
    for (int i = 0; i < pa.nplanos; i++) { const char *s = pa.planos[i].nombre; m |= !*s || !memchr(s, 0, 24); for (; *s && !m; s++) if ((u8)*s >= 0xc0) m |= ((u8)s[1] & 0xc0) != 0x80; else if ((u8)*s >= 0x80 && ((u8)s[-1] < 0xc0)) m = 1; }
    if (m) { printf("MAL plano no válido en el cuadro %ld\n", cuadros); abort(); }
}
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
int main(int c, char **v)
{
    int pasos = c > 1 ? atoi(v[1]) : 40000; mkdir("build", 0777); mkdir("build/shots", 0777); remove("build/campana.sav"); juego_iniciar(); host_sin_dibujo = 1;
    partida_nueva(0); ir_a(PT_HANGAR); cuadro(40); foto("inicio");

    /* desde cero, igual que el primer plano */
    nueva(); ver(pa.actual.n == 0, "nave nueva: hangar vacío", pa.actual.n); foto("vacio");
    pulsa(B_START); ver(!lanzadas, "vacía no despega", lanzadas);
    pon(P_GORRION); foto("capsula"); pon(P_PARA); pon(P_PETARDO); busca(P_ALETA); palo(-1, 0); pulsa(B_CRUZ); foto("primera");
    const Plano *o = &pa.planos[0]; ver(iguales(&pa.actual, o), "nave igual a la del primer plano", pa.actual.n); ver(!plano_aviso(&pa.actual), "sin avisos que impidan volar", 0);
    Nave a, b; Etapa ea[8], eb[8]; nave_de_plano(&a, &pa.actual); nave_de_plano(&b, o); int na = etapas(&a, 9.80665, ea, 8), nb = etapas(&b, 9.80665, eb, 8); ver(na == nb && na == 1 && !memcmp(ea, eb, sizeof ea[0] * na), "mismas etapas", ea[0].dv);
    pulsa(B_START); ver(lanzadas == 1 && iguales(&lanzada, o), "START la lanza", lanzadas);

    /* deshacer y rehacer */
    Plano fin = pa.actual; varias(B_L, 4); ver(pa.actual.n == 0, "cuatro pasos atrás: vacía otra vez", pa.actual.n); varias(B_R, 4); ver(!memcmp(&pa.actual, &fin, sizeof fin), "y cuatro adelante", pa.actual.n);

    /* aceleradores laterales, con partida libre y todas las piezas */
    partida_nueva(1); sal_y_entra(); nueva(); pon(P_GORRION); pon(P_PARA); foto("punta"); pon(P_ESCS); pon(P_SEPS); pon(P_S3); pon(P_CHISPA); pon(P_SEPS); pon(P_YUNQUE); pon(P_S3); pon(P_S3); foto("dos_etapas");
    ver(pa.actual.n == 10 && pa.actual.h[9].p == P_YUNQUE && pa.actual.h[8].p == P_S3, "los tanques se ponen encima del motor", pa.actual.n); ver(!plano_aviso(&pa.actual), "la nave de dos etapas puede volar", 0);
    static const int ns[] = {1, 2, 3, 4, 6, 8}; busca(P_LPET); for (int i = 0; i < 6; i++) palo(-1, 0);
    for (int i = 0; i < 6; i++) { pulsa(B_CRUZ); ver(pa.actual.h[8].lat[0] == P_LPET + 1 && pa.actual.h[8].nlat[0] == ns[i], "propulsores laterales con simetría", pa.actual.h[8].nlat[0]); palo(1, 0); } foto("laterales8");
    pon(P_LTRU); ver(pa.actual.h[8].nlat[0] == 6, "ocho grandes no caben: se quedan en seis", pa.actual.h[8].nlat[0]); foto("laterales");
    busca(P_TERMO); palo(-1, 0); palo(-1, 0); palo(-1, 0); palo(-1, 0); palo(-1, 0); pulsa(B_CRUZ); ver(pa.actual.h[8].lat[1] == P_TERMO + 1 && pa.actual.h[8].nlat[1] == 1, "termómetro en la ranura pequeña", pa.actual.h[8].nlat[1]);
    { Nave w; Etapa e[8]; nave_de_plano(&w, &pa.actual); int n = etapas(&w, 9.80665, e, 8); ver(n == 3 && e[0].desde == e[1].desde, "laterales, central y superior: tres etapas", n); }
    pulsa(B_CUAD); ver(!pa.actual.h[8].lat[1] && pa.actual.h[8].lat[0], "quitar solo el lateral elegido", 0); busca(P_LTRU); pulsa(B_CUAD); ver(!pa.actual.h[8].lat[0] && pa.actual.n == 10, "y luego los grandes", 0);

    /* separación */
    palo(0, -1); palo(0, -1); ver(pa.actual.h[6].p == P_SEPS, "desacoplador elegido con la palanca", 6); busca(P_S1); foto("separador"); int pct[] = {0, 50, 100}; double vel[3];
    pulsa(B_TRI);
    for (int k = 0; k < 3; k++) {
        varias(B_IZQ, 21); varias(B_DER, pct[k] / 5); ver(sep_porcentaje(pa.actual.h[6].sep) == pct[k], "ajuste de separación (%)", sep_porcentaje(pa.actual.h[6].sep));
        Barco w; barco_en_rampa(&w, &pa.actual, 0); for (int i = 6; i < 10; i++) w.v.h[i].comb = 0; V3 v0 = w.vel; neventos = 0; barco_separar(&w, 6, 0); vel[k] = len(sub(w.vel, eventos[0].vel)); (void)v0; if (k) foto(k == 1 ? "sep50" : "sep100");
        extern float hangar_vel_separa(int); ver(fabs(hangar_vel_separa(6) - vel[k]) < 1e-3, "la velocidad mostrada es la de barco_separar (m/s)", vel[k]);
    }
    ver(vel[0] < 1e-9 && fabs(vel[2] - 2 * vel[1]) < 1e-6 && vel[2] > 0, "0 no empuja y 100 es el doble que 50", vel[2]);
    pulsa(B_CIRC); pulsa(B_L); int s0 = sep_porcentaje(pa.actual.h[6].sep); ver(s0 != 100, "deshacer recupera el ajuste anterior", s0); pulsa(B_R); ver(sep_porcentaje(pa.actual.h[6].sep) == 100, "rehacer", 100);

    /* mover, duplicar, sustituir, encima */
    busca(P_S1); palo(0, 1); palo(0, 1); Plano q = pa.actual; int s8 = 8;
    pulsa(B_TRI); pulsa(B_IZQ); ver(pa.actual.h[7].p == q.h[8].p && pa.actual.h[8].p == q.h[7].p, "mover arriba", 7); pulsa(B_DER); pulsa(B_ABA); pulsa(B_CRUZ); ver(pa.actual.n == 11 && pa.actual.h[9].p == q.h[s8].p, "duplicar", pa.actual.n); foto("opciones"); pulsa(B_ABA); pulsa(B_CRUZ); ver(pa.actual.n == 10, "quitar", pa.actual.n); pulsa(B_CIRC);
    palo(1, 0); palo(1, 0); pulsa(B_CRUZ); ver(pa.actual.n == 10 && pa.actual.h[8].p == P_S1, "sustituir", pa.actual.h[8].p); palo(-1, 0); busca(P_S2); pulsa(B_CRUZ); ver(pa.actual.h[8].p == P_S2 && pa.actual.h[9].p == P_S1, "poner encima", pa.actual.h[8].p); palo(-1, 0);

    /* planos */
    int np = pa.nplanos; Plano mia = pa.actual; a_planos(); foto("planos_guardar"); pulsa(B_CRUZ); foto("nombre"); varias(B_CUAD, 12); pulsa(B_ARR); pulsa(B_ARR); foto("nombre2"); for (int i = 0; i < 30; i++) pulsa(B_CRUZ); pulsa(B_START); foto("planos");
    ver(pa.nplanos == np + 1 && iguales(&pa.planos[np], &mia), "plano guardado", pa.nplanos); printf("    nombre: «%s» (%d bytes)\n", pa.planos[np].nombre, (int)strlen(pa.planos[np].nombre)); { Partida *t = malloc(sizeof *t); *t = pa; ver(partida_cargar(1) && pa.nplanos == np + 1 && iguales(&pa.actual, &mia), "y está en el fichero de la partida", pa.nplanos); free(t); }
    pulsa(B_CIRC); pulsa(B_CIRC); nueva(); a_planos(); varias(B_ARR, 1); foto("planos_ultimo"); pulsa(B_CRUZ); ver(iguales(&pa.actual, &mia), "abrir devuelve la misma nave", pa.actual.n);
    a_planos(); pulsa(B_CRUZ); pulsa(B_START); foto("sustituir"); pulsa(B_CIRC); ver(pa.nplanos == np + 1, "mismo nombre: pregunta y no duplica", pa.nplanos);
    varias(B_ARR, 1); pulsa(B_CUAD); foto("borrar"); pulsa(B_CIRC); ver(pa.nplanos == np + 1, "decir que no conserva el plano", pa.nplanos); pulsa(B_CUAD); pulsa(B_CRUZ); ver(pa.nplanos == np, "borrado", pa.nplanos); pulsa(B_CIRC); pulsa(B_CIRC);

    /* persistencia y naves extremas */
    mia = pa.actual; sal_y_entra(); ver(!memcmp(&mia, &pa.actual, sizeof mia), "la nave sigue ahí al salir y volver", pa.actual.n);
    for (int i = 1; i < 4; i++) { a_planos(); varias(B_ABA, i + 2); pulsa(B_CRUZ); char n[16]; snprintf(n, sizeof n, "plano%d", i); foto(n); }
    nueva(); pon(P_ALBATROS); pon(P_ADAPT); pon(P_TITAN); foto("ancha"); for (int i = 0; i < 30; i++) pon(P_M3); ver(pa.actual.n == MAXP, "nunca pasa del máximo", pa.actual.n); foto("altisima"); ver(host_cua_max < 3u << 20, "memoria del cuadro (KB)", host_cua_max / 1024.);
    pulsa(B_SELECT); foto("cerca"); pulsa(B_SELECT); foto("detalle"); pulsa(B_SELECT);
    busca(P_LPET); for (int i = 0; i < 6; i++) palo(1, 0); for (int i = 0; i < 24; i++) { pulsa(B_CRUZ); palo(0, -1); } busca(P_SISMO); for (int i = 0; i < 24; i++) { pulsa(B_CRUZ); palo(0, 1); } foto("bestia"); a_planos(); foto("bestia_plano"); pulsa(B_CIRC); pulsa(B_CIRC); ver(host_cua_max < 2900u << 10, "memoria con la nave más cargada (KB)", host_cua_max / 1024.); pulsa(B_SELECT); foto("bestia_cerca"); pulsa(B_SELECT); pulsa(B_SELECT);

    /* táctil */
    nueva(); cat_ahora = cur[C_MANDO] = 0; toca(100, 145); toca(100, 145); ver(pa.actual.n == 1, "tocar una pieza la elige y otra vez la pone", pa.actual.n); int lt = lanzadas; pon(P_YUNQUE); pon(P_S1); pon(P_PARA); toca(820, 485); ver(lanzadas == lt + 1, "tocar Lanzar lanza", lanzadas);
    for (int i = 0; i < NCUERPOS - 3; i++) toca(800, 60); foto("otro_mundo"); toca(470, 200); int n1 = pa.actual.n; pulsa(B_CUAD); ver(pa.actual.n == n1 - 1, "tocar la nave elige una pieza", pa.actual.n);

    /* campaña con piezas por investigar */
    partida_nueva(0); pa.tec[1] = pa.tec[2] = 1; pa.fondos = 900; sal_y_entra(); busca(P_S1); foto("campana"); busca(P_YUNQUE); pulsa(B_ABA); foto("bloqueada"); Plano antes = pa.actual; pulsa(B_CRUZ); ver(!memcmp(&antes, &pa.actual, sizeof antes), "una pieza sin investigar no se pone", 0);
    a_planos(); varias(B_ABA, 4); foto("plano_falta"); pulsa(B_CRUZ); ver(!memcmp(&antes, &pa.actual, sizeof antes), "un plano con piezas sin investigar no se abre", 0); pulsa(B_CIRC); pulsa(B_CIRC); int lz = lanzadas; pulsa(B_START); ver(lanzadas == lz, "sin fondos no despega", pa.fondos);

    /* al azar */
    u32 az = 12345; lz = lanzadas; int lleno = 0;
    for (int t = 0; t < 4; t++) {
        partida_nueva(t & 1); if (t == 2) for (int i = 1; i < NTEC; i += 2) pa.tec[i] = 1;
        ir_a(PT_BASE); cuadro(40); ir_a(PT_HANGAR); cuadro(40);
        for (int i = 0; i < pasos / 4; i++) {
            u32 r = azar(&az) % 100, b = r < 26 ? B_CRUZ : r < 40 ? B_ABA : r < 52 ? B_ARR : r < 62 ? B_DER : r < 70 ? B_IZQ : r < 73 ? B_CUAD : r < 78 ? B_TRI : r < 80 ? B_CIRC : r < 84 ? B_L : r < 87 ? B_R : r < 89 ? B_SELECT : r < 91 ? B_START : 0; if (azar(&az) % 40 == 0) b |= 1u << (azar(&az) % 12);
            en.nue = en.rep = en.pul = b; if (azar(&az) % 6 == 0) { en.lx = azarf(&az) * 2 - 1; en.ly = azarf(&az) * 2 - 1; en.rx = azarf(&az) * 2 - 1; en.ry = azarf(&az) * 2 - 1; }
            if (azar(&az) % 9 == 0) { en.toque = 1 + azar(&az) % 2; en.toque_nuevo = 1; en.tx = azarf(&az) * 960; en.ty = azarf(&az) * 544; en.pellizco = azarf(&az) * 40 - 20; } else en.toque = 0;
            cuadro(1); lleno |= pa.actual.n == MAXP; if (i % 200 == 0) { ir_a(PT_HANGAR); if (i % 2000 == 0) { cuadro(40); } }
        }
        memset(&en, 0, sizeof en);
    }
    ver(1, "pulsaciones al azar sin una sola nave imposible (cuadros)", cuadros); printf("    lanzamientos al azar %d, nave llena %d, memoria máxima %lu KB\n", lanzadas - lz, lleno, host_cua_max / 1024);
    printf(mal ? "%d FALLOS\n" : "todo bien\n", mal); return mal != 0;
}
