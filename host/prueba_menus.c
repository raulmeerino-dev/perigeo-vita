/* Menús: flujo completo con la entrada, datos extremos, partidas dañadas, pulsaciones al azar y capturas.
   Uso: menus [flujo|fotos|azar N] */
#include "../src/juego.h"
#include "host.h"
#include <sys/stat.h>
#include <unistd.h>
#define FLOJA __attribute__((weak))
/* Dobles mínimos mientras no esté vuelo.c; con él, manda el suyo. */
static int lanzadas, pilotadas = -1;
FLOJA int lanzar(const Plano *p) { lanzadas++; if (!pa.libre) pa.fondos -= plano_precio(p); pa.vuelos++; return 1; }
FLOJA void pilotar_flota(int i) { pilotadas = i; }
FLOJA void flota_avanza(double t0, double dt) { for (int i = 0; i < NFLOTA; i++) if (pa.flota[i].usada && pa.flota[i].estado == S_VUELO) { double t = t0, q = dt; for (int k = 0; k < 50 && q > 1e-3; k++) { double h = barco_railes(&pa.flota[i], t, q); if (h <= 0) break; t += h; q -= h; } } }

static int fallos, hechas; static void ok(int c, const char *s) { hechas++; if (!c) { fallos++; printf("FALLO: %s\n", s); } }
static void cuadros(int n) { while (n--) host_cuadro(1 / 60.f); }
static void pulsa(u32 b) { en.nue = en.rep = en.pul = b; host_cuadro(1 / 60.f); en.pul = 0; cuadros(1); }
static void ve(u32 b) { pulsa(b); cuadros(40); }          /* con cambio de pantalla */
static void baja(int n) { while (n--) pulsa(B_ABA); }
static void toca(float x, float y) { en.toque = en.toque_nuevo = 1; en.tx = x; en.ty = y; host_cuadro(1 / 60.f); en.toque = 0; cuadros(1); }
static int existe(const char *f) { return access(f, F_OK) == 0; }
static void foto(const char *n) { char s[80]; int sd = host_sin_dibujo; host_sin_dibujo = 0; host_cuadro(1 / 60.f); host_sin_dibujo = sd; snprintf(s, sizeof s, "build/shots/%s.png", n); host_captura(s); if (host_cua_max > 2900000) printf("%s: memoria del cuadro casi llena, %lu\n", n, host_cua_max); host_cua_max = 0; }
static Barco nave(int plano, const char *nom, int cuerpo, double alt, double e, double nu, int trip)
{
    Barco b; barco_en_rampa(&b, &pa.planos[plano], pa.t); snprintf(b.nombre, sizeof b.nombre, "%s", nom); b.usada = 1; b.t0 = 1; b.estado = S_VUELO; b.cuerpo = cuerpo;
    double r = cuerpos[cuerpo].radio + alt, v = sqrt(cuerpos[cuerpo].mu / r * (1 + e)); b.r = v3(r * cos(nu), r * sin(nu), 0); b.vel = v3(-v * sin(nu), v * cos(nu), v * .1); if (trip) embarcar(&b); return b;
}
static void posa(Barco *b, int c, V3 n) { b->cuerpo = c; b->estado = S_POSADA; b->r = mul(a_inercial(c, norm(n), pa.t), cuerpos[c].radio + suelo(c, norm(n))); b->rf = a_fijo(c, b->r, pa.t); b->qf = b->q; b->vel = v3(0, 0, 0); barco_posado(b, pa.t); }

static u32 huella(void) { u32 h = 2166136261u; FILE *f = fopen("build/campana.sav", "rb"); int c; if (!f) return 0; while ((c = fgetc(f)) != EOF) h = (h ^ c) * 16777619u; fclose(f); return h; }
static void titulo_otra_vez(void) { ir_a(PT_TITULO); cuadros(40); }

static void flujo(void)
{
    remove("build/campana.sav"); remove("build/libre.sav"); remove("build/ajustes.sav"); juego_iniciar(); cuadros(40);
    ve(B_CRUZ); ok(existe("build/campana.sav"), "nueva campaña guarda al llegar al centro"); ok(!pa.libre && pa.fondos == 22000, "campaña nueva"); ok(pa.actual.n == 0, "sin nave montada"); pa.actual = pa.planos[0];
    /* cada pantalla desde el centro y vuelta */
    pa.ciencia = 47.5f; pa.hechos[0] = pa.hechos[1] = 1; pa.vuelos = 3; pa.t = 100000; pa.pil[0].vuelos = 2;
    pa.flota[0] = nave(1, "Exploradora", BRISA, 9e4, .01, 0, 1); pa.flota[1] = nave(3, "Correo", GUIJA, 3e4, 0, 1, 0); int gorr = pa.flota[0].piloto[0]; ok(gorr > 0, "la nave lleva piloto");
    baja(2); ve(B_CRUZ); ok(pantalla==PT_PROGRAMA,"el centro reúne la campaña");
    baja(3); ve(B_CRUZ); float c0 = pa.ciencia; ve(B_CRUZ); ok(pa.ciencia == c0 && !pa.tec[1], "investigar pide confirmación"); ve(B_CIRC); ok(!pa.tec[1], "cancelar no investiga");
    ve(B_CRUZ); ve(B_CRUZ); ok(pa.tec[1] == 1 && pa.ciencia == c0 - tecs[1].coste, "investigar gasta la ciencia exacta"); ve(B_CRUZ); ok(pa.ciencia == c0 - tecs[1].coste, "cerrar la celebración no gasta más");
    ve(B_CRUZ); ve(B_CRUZ); int n = 0; float g = 0; for (int i = 0; i < NTEC; i++) { n += pa.tec[i]; g += pa.tec[i] ? tecs[i].coste : 0; } ok(n == 3 && fabsf(c0 - g - pa.ciencia) < 1e-3f, "segunda investigación, coste exacto"); ve(B_CRUZ);
    pa.ciencia = 0; for (int i = 0; i < 40; i++) { static const u32 d[4] = {B_DER, B_ABA, B_IZQ, B_ARR}; pulsa(d[i * 7 / 3 & 3]); pulsa(B_CRUZ); } int n2 = 0; for (int i = 0; i < NTEC; i++) n2 += pa.tec[i]; ok(n2 == n && pa.ciencia == 0, "sin ciencia no se investiga nada"); pa.ciencia = 12.25f;
    pulsa(B_R); for (int i = 0; i < 30; i++) pulsa(i % 3 ? B_DER : i % 2 ? B_TRI : B_ABA); ve(B_CIRC);
    pulsa(B_ARR); pulsa(B_ARR); pulsa(B_ARR); ve(B_CRUZ);
    ok(pantalla==PT_CONTRATOS,"exploración abre los contratos");
    baja(3); ve(B_CIRC); ve(B_CIRC); baja(1); ve(B_CRUZ);
    double t0 = pa.t, r0 = len(pa.flota[0].r); pulsa(B_DER); pulsa(B_DER); pulsa(B_DER); cuadros(60); ok(pa.t > t0 + 300, "el tiempo avanza en seguimiento"); ok(fabs(len(pa.flota[0].r) - r0) < 1e5 && pa.flota[0].usada, "la flota sigue en órbita"); pulsa(B_START); t0 = pa.t; cuadros(20); ok(pa.t == t0, "START detiene el tiempo");
    ve(B_CUAD); ok(pa.flota[0].usada, "dar por perdida pide confirmación"); ve(B_CRUZ); ok(pa.flota[0].usada, "por defecto no se pierde nada");
    baja(1); ve(B_CUAD); pulsa(B_ARR); ve(B_CRUZ); ok(!pa.flota[1].usada && pa.flota[0].usada, "dar por perdida la sonda elegida");
    /* recuperar */
    pa.flota[2] = nave(1, "Regreso", BRISA, 0, 0, 0, 1); posa(&pa.flota[2], BRISA, add(base_dir, v3(0, 0, .02))); pa.flota[2].hitos = 1u << BRISA | 1u << (8 + BRISA); pa.flota[2].nexp = 1; pa.flota[2].dat[0].exp = 2; pa.flota[2].dat[0].sit = 3; pa.flota[2].dat[0].cuerpo = BRISA; double f0 = pa.fondos; cuadros(2);
    baja(1); ve(B_CUAD); ok(pa.flota[2].usada, "recuperar pide confirmación"); ve(B_CRUZ); ok(!pa.flota[2].usada && pa.fondos > f0, "recuperar paga"); cuadros(240); ok(informe.n > 0, "hay informe");
    pulsa(B_DER); ve(B_CRUZ);
    /* guardar, salir, continuar */
    double f1 = pa.fondos, t1 = pa.t; float ci = pa.ciencia; int fa = pa.fama; Partida *q = malloc(sizeof *q); ve(B_CIRC); *q = pa; partida_nueva(0); pa.fondos = 1; pa.t = 5; ve(B_CRUZ);
    ok(pa.fondos == f1 && pa.t == t1 && pa.ciencia == ci && pa.fama == fa, "continuar conserva fondos, tiempo, ciencia y fama"); q->volumen = pa.volumen; ok(!memcmp(q, &pa, sizeof pa), "continuar conserva la partida byte a byte"); free(q);
    int l0 = lanzadas; pulsa(B_ABA); cuadros(4); pulsa(B_CRUZ); ok(lanzadas == l0, "lanzar pide confirmación"); cuadros(12); ve(B_CIRC); ok(lanzadas == l0, "cancelar no lanza");
    { Plano b = pa.actual; int q = -1; for (int i = 0; i < b.n; i++) if (piezas[b.h[i].p].marcas & F_PARA) q = i; ok(q >= 0, "el plano de prueba lleva paracaídas"); if (q >= 0) { for (int i = 0; i < b.n; i++) if (i != q && b.h[i].padre > q) b.h[i].padre--; memmove(&b.h[q], &b.h[q + 1], (b.n - q - 1) * sizeof b.h[0]); b.n--; }
      const char *w = plano_aviso(&b); ok(w && !strncmp(w, "Aviso", 5), "sin paracaídas solo avisa"); Plano g = pa.actual; pa.actual = b; pulsa(B_CRUZ); cuadros(12); pulsa(B_ABA); ve(B_CRUZ); pa.actual = g; ir_a(PT_BASE); cuadros(40); ok(pantalla_antes == PT_HANGAR, "un aviso leve no impide preparar el lanzamiento"); }
    pa.fondos = 10; pulsa(B_CRUZ); cuadros(12); pulsa(B_CRUZ); ok(lanzadas == l0 && pa.fondos == 10, "sin fondos no se lanza"); pa.fondos = 22000; pulsa(B_CRUZ); cuadros(12); pulsa(B_CRUZ); if (!en_vuelo) ok(lanzadas == l0 + 1, "lanzar desde el centro"); else { /* con vuelo.c de verdad */
        ok(pa.fondos < 22000, "el lanzamiento se cobra"); cuadros(60); ir_a(PT_CONTROLES); cuadros(40); ve(B_CIRC); ok(pantalla_antes == PT_CONTROLES && en_vuelo, "los controles vuelven al vuelo"); cuadros(20);
        en_vuelo = 0; act.usada = 0; memset(pa.flota, 0, sizeof pa.flota); pa.flota[3] = nave(1, "Relevo", BRISA, 9e4, .01, 0, 1); ir_a(PT_SEGUIMIENTO); cuadros(40); double t2 = pa.t; for (int i = 0; i < 4; i++) pulsa(B_DER); cuadros(30); ok(pa.t > t2 + 1000 && pa.flota[3].usada, "el tiempo avanza con la flota real"); ve(B_CRUZ); ok(en_vuelo && !strcmp(act.nombre, "Relevo") && !pa.flota[3].usada, "pilotar desde seguimiento");
        printf("con vuelo.c, el flujo acaba aquí\n"); return; }
    /* nueva campaña con otra guardada */
    ve(B_CIRC); u32 h0 = huella(); baja(1); ve(B_CRUZ); ve(B_CRUZ); ok(huella() == h0, "cancelar no borra la campaña"); ve(B_CRUZ); ve(B_CIRC); ok(huella() == h0, "círculo tampoco"); ve(B_CRUZ); pulsa(B_ARR); ve(B_CRUZ); ok(huella() != h0 && pa.vuelos == 0 && pa.fondos == 22000 && !pa.tec[1], "confirmar empieza de cero");
    /* modo libre aparte */
    pa.fondos = 777; ve(B_CIRC); h0 = huella(); baja(2); ve(B_CRUZ); ok(pa.libre && existe("build/libre.sav") && huella() == h0, "el modo libre tiene su propia partida"); ok(pieza_libre(P_ATOMO), "todo abierto"); pa.t = 4321; ve(B_CIRC); pulsa(B_CRUZ); cuadros(60); ok(!pa.libre && pa.fondos == 777, "vuelve la campaña"); ve(B_CIRC); baja(2); pulsa(B_CRUZ); cuadros(12); ve(B_CRUZ); ok(pa.libre && pa.t == 4321, "continuar la partida libre"); ve(B_CIRC);
    /* ficheros dañados: cortado, basura, versión distinta y datos imposibles */
    static u8 bien[sizeof(Partida)], mal[sizeof(Partida)]; ok(plat_cargar("campana.sav", bien, sizeof bien) == (int)sizeof bien, "leer la partida");
    for (int k = 0; k < 6; k++) {
        int l = sizeof mal; memcpy(mal, bien, sizeof mal); Partida *m = (Partida *)mal; if (k == 0) l /= 2; else if (k == 1) for (int i = 0; i < l; i++) mal[i] = i * 31 >> 3; else if (k == 2) m->firma++; else if (k == 3) { m->flota[4].usada = 1; m->flota[4].v.n = 999; } else if (k == 4) m->fondos = NAN; else l = 3;
        plat_guardar("campana.sav", mal, l); h0 = huella(); titulo_otra_vez(); pa.fondos = 5; pulsa(B_ARR); pulsa(B_CRUZ); cuadros(12); ok(huella() == h0 && pa.fondos == 5, "partida dañada: no carga y no se toca"); ve(B_CRUZ); ok(huella() == h0, "partida dañada: dejarla como está"); pulsa(B_ABA); ve(B_CRUZ); ve(B_CRUZ); ok(huella() == h0, "partida dañada: nueva campaña pregunta antes");
    }
    plat_guardar("campana.sav", bien, sizeof bien); titulo_otra_vez(); pa.fondos = 1; ve(B_CRUZ); ok(pa.fondos == 777, "la buena vuelve a cargar");
    /* tarjeta llena o protegida */
    remove("build/campana.sav"); mkdir("build/campana.sav", 0777); pulsa(B_CIRC); cuadros(40); ok(pantalla_antes == PT_TITULO, "si no puede guardar, no sale sin preguntar"); ve(B_CRUZ); ok(pantalla_antes == PT_TITULO, "por defecto se sigue jugando"); pulsa(B_CIRC); cuadros(12); pulsa(B_ARR); ve(B_CRUZ); ok(pantalla_antes == PT_BASE, "salir sin guardar, si se confirma"); rmdir("build/campana.sav"); plat_guardar("campana.sav", bien, sizeof bien);
    /* tocando */
    titulo_otra_vez(); toca(200, 238 + 3 * 42 + 10); cuadros(40); toca(300, 70); ve(B_CIRC); pa.fondos = 1; toca(200, 250); cuadros(60); ok(pa.fondos == 777, "se puede entrar tocando"); toca(100, 56 + 2 * 39 + 5); cuadros(40); toca(60, 160); toca(200, 62); toca(300, 200); ve(B_CIRC);
    /* volumen */
    titulo_otra_vez(); baja(4); for (int i = 0; i < 20; i++) pulsa(B_IZQ); ok(audio_volumen == 0, "volumen a cero"); pulsa(B_DER); pulsa(B_DER); ok(fabsf(audio_volumen - .2f) < 1e-4f, "volumen dos puntos"); baja(1); float v = 0; ok(plat_cargar("ajustes.sav", &v, 4) == 4 && fabsf(v - .2f) < 1e-4f, "el volumen se guarda"); pulsa(B_CRUZ); ok(juego_salir, "salir del juego"); juego_salir = 0; audio_volumen = .8f;
}

static void agencia(int k)                                /* 0 inicio, 1 avanzada, 2 extrema, 3 en números rojos */
{
    partida_nueva(0); pa.hechos[0] = 0; if (!k) return;
    for (int i = 0; i < NTEC; i++) pa.tec[i] = i < (k == 2 ? NTEC : 8); pa.ciencia = k == 1 ? 71.4f : k == 2 ? 987654.3f : 0; pa.fondos = k == 1 ? 148230 : k == 2 ? 1.234e15 : -45210; pa.fama = k == 2 ? 123456 : k == 3 ? -8 : 23; pa.vuelos = 41; pa.t = k == 2 ? 3e9 : 9.1e5;
    for (int i = 0; i < (k == 2 ? 17 : 8); i++) pa.hechos[i] = 1;
    memset(pa.con, 0, sizeof pa.con); contratos_reponer();
    for (int i = 0; i < NPILOTOS; i++) if (pa.pil[i].estado == 1) pa.pil[i].vuelos = 3 + i * 5; pa.pil[7].estado = 3; snprintf(pa.pil[7].nombre, 14, "Lino");
    for (int e = 0; e < NEXP; e++) for (int s = 0; s < NSIT; s++) for (int z = 0; z < (s == 2 || s == 4 ? 1 : NZONAS); z++) { pa.hecho[e][BRISA][s][z] = k == 2 ? 2 : (e * 3 + s * 5 + z) % 4 == 0 ? 2 : (e + s + z) % 3 == 0; if (e < 3) pa.hecho[e][GUIJA][s][z] = (e + z) % 3 == 0; }
    if (k == 3) return;
    int n = k == 2 ? NFLOTA : 5; static const u8 cu[8] = {BRISA, GUIJA, BRISA, NACAR, LUMBRE, COBALTO, VENDAVAL, CENIZA};
    for (int i = 0; i < n; i++) { int c = cu[i & 7]; char nm[24]; snprintf(nm, sizeof nm, k == 2 ? "WWWWWWWWWWWWWWWWWWWWW%02d" : i == 0 ? "Golondrina II" : i == 1 ? "Relé de prueba" : i == 2 ? "Correo orbital" : i == 3 ? "Cigüeña" : "Viaje largo", i); double al = c == LUMBRE ? 1.1e10 : cuerpos[c].radio * (.25 + .1 * (i % 5)) + cuerpos[c].atm; pa.flota[i] = nave(i % 4 ? i % 4 : 1, nm, c, al, i % 5 == 4 ? .05 : .12, i, i % 3 == 0 && i < 9); pa.flota[i].energia *= (i % 7) / 6.f; pa.flota[i].nexp = i % 4; }
    posa(&pa.flota[1], GUIJA, v3(.3, .9, .1)); posa(&pa.flota[2], BRISA, add(base_dir, v3(0, .01, .03))); if (k == 1) pa.flota[1].hitos = 1u << (16 + GUIJA);
    if (k == 2) { memset(pa.con, 0, sizeof pa.con); static const u8 ti[12] = {CT_POSAR, CT_ORBITA, CT_VOLVER, CT_PASAR, CT_PASAR, CT_REGRESAR, CT_SATELITE, CT_SATELITE, CT_CIENCIA, CT_VELOCIDAD, CT_ALTURA, CT_CIENCIA}, cc[12] = {COBALTO, GUIJA, VENDAVAL, VENDAVAL, LUMBRE, BRISA, VENDAVAL, COBALTO, VENDAVAL, BRISA, BRISA, COBALTO}; for (int i = 0; i < NCON; i++) { Contrato c = {1, ti[i], cc[i], i < 6 ? i + 1 : 0, ti[i] == CT_CIENCIA ? 4 : 6250000, 6730000, i == 0 ? 2000000000 : 200000, 100, 30, 0}; pa.con[i] = c; } }
}
static void fotos(void)
{
    juego_iniciar(); remove("build/campana.sav"); remove("build/libre.sav"); cuadros(90); foto("titulo_nuevo"); baja(3); foto("titulo_volumen");
    static const char *nk[4] = {"inicio", "media", "extrema", "roja"}; char s[64];
    #define F(a) do { snprintf(s, sizeof s, "%s_%s", nk[k], a); foto(s); } while (0)
    for (int k = 0; k < 4; k++) {
        agencia(k); ir_a(PT_TITULO); cuadros(40); ir_a(PT_BASE); cuadros(30); F("base_general"); cuadros(150); F("base"); for (int i = 0; i < 4; i++) { baja(1); cuadros(100); if (k == 1 || i == 0) { snprintf(s, sizeof s, "%s_base%d", nk[k], i + 1); foto(s); } }
        if (k == 1) { ve(B_CIRC); cuadros(120); foto("titulo_seguir"); baja(1); pulsa(B_CRUZ); cuadros(12); foto("titulo_borrar"); ve(B_CIRC); pulsa(B_ARR); ve(B_CRUZ); pulsa(B_ABA); pulsa(B_CRUZ); cuadros(20); foto("lanzar"); ve(B_CIRC); }
        ir_a(PT_INVESTIGA); cuadros(40); F("investiga"); if (k == 1) { pulsa(B_CRUZ); cuadros(12); foto("investiga_pregunta"); pulsa(B_CRUZ); cuadros(30); foto("investiga_fiesta1"); cuadros(70); foto("investiga_fiesta2"); pulsa(B_CRUZ); for (int i = 0; i < 5; i++) pulsa(B_DER); foto("investiga_bloqueada"); }
        pulsa(B_R); cuadros(20); F("archivo"); if (k == 1) { pulsa(B_ABA); pulsa(B_ABA); pulsa(B_TRI); foto("archivo_luna"); }
        ir_a(PT_CONTRATOS); cuadros(40); F("contratos"); for (int i = 0; i < 6; i++) { pulsa(B_ARR); if (k == 1 || k == 2) { snprintf(s, sizeof s, "%s_contratos%d", nk[k], i); if (i < 4) foto(s); } }
        ir_a(PT_SEGUIMIENTO); cuadros(100); F("seguimiento"); if (k == 1 || k == 2) for (int i = 0; i < 4; i++) { baja(1); if (i == 1) { pulsa(B_DER); pulsa(B_DER); } cuadros(60); snprintf(s, sizeof s, "%s_seguimiento%d", nk[k], i); foto(s); } if (k == 1) { pulsa(B_CUAD); cuadros(12); foto("perder"); ve(B_CIRC); for (int i = 0; i < 4; i++) { pulsa(B_TRI); cuadros(60); snprintf(s, sizeof s, "mapa%d", i); foto(s); } }
        if (k == 1) { pa.hechos[8] = 0; recuperar(&pa.flota[2], pa.t); ir_a(PT_INFORME); cuadros(70); foto("informe_contando"); cuadros(200); foto("informe"); perder(&pa.flota[0]); ir_a(PT_BASE); cuadros(40); ir_a(PT_SEGUIMIENTO); cuadros(40); ir_a(PT_INFORME); cuadros(240); foto("informe_perdida"); }
        if (k == 2) { memset(&informe, 0, sizeof informe); informe.n = 12; for (int i = 0; i < 12; i++) snprintf(informe.linea[i], 72, "Contrato: %.61s", "Deja una sonda en órbita de Orvantis, entre 6250 y 6730 km ñññññññññ"); informe.fondos = -2.3e12; informe.ciencia = 98765; informe.fama = -123456; ir_a(PT_INFORME); cuadros(260); foto("informe_extremo"); }
    }
    for (int i = 0; i < 5; i++) { if (!i) { ir_a(PT_CONTROLES); cuadros(40); } else pulsa(B_R); snprintf(s, sizeof s, "ayuda%d", i); foto(s); }
    partida_nueva(1); ir_a(PT_BASE); cuadros(130); foto("libre_base"); ir_a(PT_CONTRATOS); cuadros(40); foto("libre_contratos"); ir_a(PT_INVESTIGA); cuadros(40); foto("libre_investiga"); pa.t += 10800; ir_a(PT_BASE); cuadros(130); foto("base_noche"); partida_nueva(1); pa.actual.n = 0; ir_a(PT_HANGAR); cuadros(40); ir_a(PT_BASE); cuadros(40); baja(1); cuadros(60); foto("base_sin_nave"); remove("build/campana.sav"); partida_nueva(0); u32 basura[64] = {7}; plat_guardar("campana.sav", basura, sizeof basura);  plat_guardar("campana.sav", basura, sizeof basura); ir_a(PT_TITULO); cuadros(40); pulsa(B_ARR); pulsa(B_CRUZ); cuadros(12); foto("titulo_danada"); remove("build/campana.sav"); mkdir("build/campana.sav", 0777); ir_a(PT_BASE); cuadros(60); pulsa(B_CIRC); cuadros(12); foto("sin_guardar"); rmdir("build/campana.sav");
}
static void al_azar(int n)
{
    juego_iniciar(); u32 z = 20261227; int vistas[PT_PROGRAMA+1] = {0}, volando = 0; host_sin_dibujo = 1;
    for (int i = 0; i < n; i++) {
        if (i % 3000 == 0) { agencia(i / 3000 % 4); if (i / 3000 % 5 == 4) { pa.libre = 1; memset(pa.con, 0, sizeof pa.con); } ir_a(i / 3000 % 9); if (i / 3000 % 9 == PT_HANGAR || i / 3000 % 9 == PT_VUELO) ir_a(PT_BASE); }
        if (azar(&z) % 4 == 0) { u32 b = 1u << azar(&z) % 12; if (b == B_CIRC && azar(&z) % 3) b = B_CRUZ; en.nue = en.rep = en.pul = b; if (azar(&z) % 9 == 0) en.nue |= 1u << azar(&z) % 12; } else if (azar(&z) % 6 == 0) en.pul = 0;
        if (azar(&z) % 11 == 0) { en.toque = en.toque_nuevo = 1; en.tx = azarf(&z) * ANCHO; en.ty = azarf(&z) * ALTO; } else en.toque = 0;
        en.lx = azarf(&z) * 2 - 1; en.ry = azarf(&z) * 2 - 1; host_cuadro(i % 7 ? 1 / 60.f : .05f); if (juego_salir) juego_salir = 0;
        if (i % 3000 == 1500 && !en_vuelo) ir_a(PT_BASE);
        if (pantalla_antes<0 || pantalla_antes>=LEN(vistas)) { ok(0,"pantalla fuera de rango"); break; }
        vistas[pantalla_antes]++; volando += en_vuelo; if (!isfinite(pa.fondos) || !isfinite(pa.ciencia) || pa.ciencia < -1e-2f || !isfinite(pa.t)) { ok(0, "la agencia sigue teniendo sentido"); break; }
    }
    host_sin_dibujo = 0; printf("%d cuadros al azar, %d en vuelo; cuadros tras cada pantalla:", n, volando); for (int i = 0; i < LEN(vistas); i++) printf(" %d", vistas[i]); puts("");
}
int main(int n, char **a)
{
    const char *m = n > 1 ? a[1] : "flujo"; mkdir("build", 0777); mkdir("build/shots", 0777);
    if (!strcmp(m, "fotos")) { host_sin_dibujo = 1; fotos(); } else if (!strcmp(m, "azar")) al_azar(n > 2 ? atoi(a[2]) : 30000); else { host_sin_dibujo = 1; flujo(); }
    printf("%d comprobaciones, %d fallos\n", hechas, fallos); return fallos != 0;
}
