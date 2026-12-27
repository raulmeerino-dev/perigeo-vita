/* Economía, progresión y guardado de la campaña, sin interfaz. Uso: campana [grupo] */
#include "../src/juego.h"
#include <unistd.h>
#include "pila.h"
static int mal; static void ver(int ok, const char *q, double x) { printf("%s %-68s %.6g\n", ok ? "OK " : "MAL", q, x); mal += !ok; }
static char M[240]; static u32 S = 4711;
static void pon(Pila *p, int z, int l0, int n0, int l1, int n1) { int i = p->n++; p->h[i].p = z; p->h[i].lat[0] = n0 ? l0 + 1 : 0; p->h[i].nlat[0] = n0; p->h[i].lat[1] = n1 ? l1 + 1 : 0; p->h[i].nlat[1] = n1; }
/* Pone la nave en una situación de un cuerpo, sobre un punto al azar. */
static void lleva(Barco *b, int c, int sit)
{
    const Cuerpo *k = &cuerpos[c]; double h = sit == 0 ? 0 : sit == 1 ? k->atm * 0.1 : sit == 2 ? k->atm * 0.5 : sit == 3 ? k->atm + k->radio * 0.2 : k->atm + k->radio * 1.5; V3 n = norm(v3(azarf(&S) - .5, azarf(&S) - .5, (azarf(&S) - .5) * .8));
    b->cuerpo = c; b->t0 = fmax(b->t0, 1); b->estado = sit ? S_VUELO : S_POSADA; b->empuje = 0; b->r = mul(n, k->radio + h + (sit ? 0 : 2)); b->vel = sit >= 3 ? mul(norm(cross(v3(0, 0, 1), n)), sqrt(k->mu / len(b->r))) : v3(0, 0, 0); if (!sit) { b->rf = b->r; b->qf = b->q; }
}
static int revisa(Barco *b) { int n = 0; while (contratos_revisar(b, pa.t, M, sizeof M)) n++; return n; }
static int hay_tipo(int tipo, int c) { for (int i = 0; i < NCON; i++) if (pa.con[i].activo && pa.con[i].tipo == tipo && pa.con[i].cuerpo == c) return i + 1; return 0; }
static int hitos_hechos(void) { int n = 0; for (int i = 0; i < 32; i++) n += pa.hechos[i]; return n; }

static void nueva(void)
{
    partida_nueva(0); ver(pa.fondos > 0 && pa.tec[0] && pa.actual.n == 0, "partida nueva: sin nave montada (fondos)", pa.fondos); ver(pilotos_libres() >= 1, "hay pilotos", pilotos_libres()); int ok = 1; for (int i = 0; i < pa.nplanos; i++) { const char *a = plano_aviso(&pa.planos[i]); if (a) { ok = 0; printf("   %s: %s\n", pa.planos[i].nombre, a); } } ver(ok && pa.nplanos > 0, "los planos de fábrica vuelan", pa.nplanos);
    ver(plano_precio(&pa.planos[0]) <= 1600, "el más sencillo se paga con la ayuda mínima", plano_precio(&pa.planos[0])); for (int i = 0; i < pa.planos[0].n; i++) ok &= pieza_libre(pa.planos[0].h[i].p); ver(ok, "   y con las piezas del principio", ok);
    int suma = 0; for (int i = 0; i < NTEC; i++) { suma += tecs[i].coste; for (int k = 0; k < 2; k++) if (i && tecs[i].req[k] >= i) ok = 0; } ver(ok, "árbol sin ciclos, coste total", suma);
    ver(!investigar(1), "sin ciencia no se investiga", pa.ciencia); pa.ciencia = 1000; ver(!investigar(5) && pa.ciencia == 1000, "sin requisitos tampoco, y no cobra", pa.ciencia); ver(investigar(1) && pa.ciencia == 1000 - tecs[1].coste && !investigar(1), "investigar cobra una sola vez", pa.ciencia);
    for (int v = 0; v < NTEC; v++) for (int i = 0; i < NTEC; i++) { pa.ciencia = 1e6f; investigar(i); } for (int i = 0; i < NPIEZAS; i++) ok &= pieza_libre(i); ver(ok, "todas las piezas acaban disponibles", NPIEZAS);
}

/* --- guardado --- */
static u32 suma_(const void *d, int n) { const u8 *p = d; u32 c = ~0u; while (n--) { c ^= *p++; for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xedb88320u & (0u - (c & 1))); } return ~c; }
static union { Partida p; u8 b[sizeof(Partida) + 64]; } fich, orig;
static int lee_todo(void) { FILE *f = fopen("build/campana.sav", "rb"); int n = f ? (int)fread(fich.b, 1, sizeof fich.b, f) : 0; if (f) fclose(f); return n; }
static void escribe(int n) { FILE *f = fopen("build/campana.sav", "wb"); if (!f) { ver(0, "no se puede escribir en build/", 0); exit(1); } fwrite(fich.b, 1, n, f); fclose(f); }
static void guardado(void)
{
    unlink("build/campana.sav"); en_vuelo = 0; ver(!partida_hay(0) && !partida_cargar(0), "sin fichero no hay partida", 0);
    partida_nueva(0); pa.t = 12345.5; pa.ciencia = 17.25f; Plano p = pa.planos[1]; static Barco b; for (int i = 0; i < 3; i++) { barco_en_rampa(&b, &p, 0); embarcar(&b); lleva(&b, BRISA, i ? 3 : 0); b.usada = 1; experimentar(&b, pa.t, 0, M, sizeof M); b.sas = SAS_PRO; barco_guardar_flota(&b); }
    static Partida a; ver(partida_guardar(), "guarda (octetos)", sizeof(Partida)); a = pa; memset(&pa, 0x5a, sizeof pa); ver(partida_hay(0) && partida_cargar(0) && !memcmp(&a, &pa, sizeof a), "carga lo mismo, octeto a octeto y con flota", pa.nplanos);
    int n = lee_todo(); orig = fich; int malos = 0; a = pa; for (int k = 0; k < 60; k++) { escribe(k * n / 60); malos += partida_cargar(0) || partida_hay(0); } ver(!malos && !memcmp(&a, &pa, sizeof pa), "fichero truncado: rechazado y la partida en curso intacta", malos);
    for (int k = 0; k < 400; k++) { fich = orig; fich.b[azar(&S) % n] ^= 1 << azar(&S) % 8; escribe(n); malos += partida_cargar(0) || partida_hay(0); } ver(!malos && !memcmp(&a, &pa, sizeof pa), "un solo bit cambiado: rechazado", malos);
    fich = orig; fich.p.firma++; escribe(n); ver(!partida_hay(0) && !partida_cargar(0), "otra versión: rechazada", 0);
    /* Basura con la suma correcta: nada fuera de rango después de cargar. */
    int cargadas = 0, fuera = 0; for (int k = 0; k < 3000; k++) {
        fich = orig; Partida *q = &fich.p; for (int j = 0; j < 1 + (int)(azar(&S) % 40); j++) { int i = 4 + azar(&S) % (sizeof(Partida) - 8); fich.b[i] = azar(&S); if (azar(&S) % 4 == 0) { float nan = NAN; memcpy(fich.b + (i & ~3), &nan, 4); } }
        if (k % 3 == 0) { Barco *x = &q->flota[azar(&S) % 3]; switch (k / 3 % 8) { case 0: x->v.n = 200; break; case 1: x->cuerpo = -3; break; case 2: x->v.h[0].p = 250; break; case 3: x->v.h[1].padre = 99; break; case 4: x->piloto[0] = 60; break; case 5: x->nexp = 1000; break; case 6: x->r.x = NAN; break; case 7: q->nplanos = 400; break; } }
        u32 c = suma_(fich.b, sizeof(Partida)); memcpy(fich.b + sizeof(Partida), &c, 4); c = ~c; memcpy(fich.b + sizeof(Partida) + 4, &c, 4); escribe(n); if (!partida_cargar(0)) continue; cargadas++;
        fuera += !isfinite(pa.fondos) || !isfinite(pa.ciencia) || pa.nplanos < 0 || pa.nplanos > NPLANOS; for (int i = 0; i < pa.nplanos; i++) { Nave v; Etapa e[8]; nave_de_plano(&v, &pa.planos[i]); etapas(&v, 9.8, e, 8); plano_aviso(&pa.planos[i]); }
        for (int i = 0; i < NFLOTA; i++) if (pa.flota[i].usada) { Barco x = pa.flota[i]; if (x.v.n < 1 || x.v.n > MAXP || x.cuerpo < 0 || x.cuerpo >= NCUERPOS || !isfinite(len(x.r))) { fuera++; continue; } if (x.estado == S_VUELO && len(x.vel) < 1e6) { neventos = 0; barco_railes(&x, pa.t, 100); } for (int j = 0; j < NEXP; j++) ciencia_valor(&x, pa.t, j, NULL); revisa(&x); if (k & 1) recuperar(&x, pa.t); else perder(&x); }
        for (int i = 0; i < NCON; i++) if (pa.con[i].activo) contrato_texto(&pa.con[i], M, sizeof M);
    } ver(!fuera && cargadas > 300, "3000 ficheros con basura bien firmada: sin índices fuera (cargan)", cargadas);
    /* Un fallo en vuelo no puede dejar la campaña sin poder abrirse. */
    fich = orig; escribe(n); partida_cargar(0); pa.flota[1].r.x = NAN; pa.ciencia = -0.0005f; ver(partida_guardar() && partida_cargar(0) && !pa.flota[1].usada && pa.flota[0].usada && pa.flota[2].usada && pa.ciencia == 0, "una nave con NaN se retira y el resto se conserva", 1); ver(pilotos_libres() >= 1, "   y su piloto queda libre", pilotos_libres());
    partida_nueva(1); ver(partida_guardar() && partida_hay(1) && partida_cargar(1) && pa.libre, "modo libre aparte", pa.libre); unlink("build/libre.sav");
    partida_nueva(0); int l = pilotos_libres(); pa.pil[0].estado = 2; partida_guardar(); partida_cargar(0); ver(pilotos_libres() == l, "piloto de viaje sin nave: vuelve", pilotos_libres());
}

static void ciencia(void)
{
    partida_nueva(0); memset(pa.tec, 1, sizeof pa.tec); memset(pa.con, 0, sizeof pa.con); Pila p; memset(&p, 0, sizeof p); pon(&p, P_PARA, 0, 0, 0, 0); pon(&p, P_GORRION, 0, 0, P_ANT, 1); pon(&p, P_S1, 0, 0, P_BAT, 4); static Barco b; barco_en_rampa(&b, &p, 0); lleva(&b, GUIJA, 3); float total = exps[0].base * cuerpos[GUIJA].cien[3], c0 = pa.ciencia; V3 r = b.r;
    ver(experimentar(&b, 0, 0, M, sizeof M) && !experimentar(&b, 0, 0, M, sizeof M) && b.nexp == 1, "la misma medida no se repite a bordo", b.nexp); float x = transmitir(&b, M, sizeof M); ver(fabsf(x - total / 2) < 1e-3f, "enviar paga la mitad", x); ver(transmitir(&b, M, sizeof M) == 0, "enviarlo otra vez no paga nada", pa.ciencia);
    recuperar(&b, 0); ver(fabsf(pa.ciencia - c0 - total) < 1e-3f, "traerlo después paga solo la diferencia", pa.ciencia - c0);
    c0 = pa.ciencia; for (int i = 0; i < 6; i++) { barco_en_rampa(&b, &p, 0); lleva(&b, GUIJA, 3); b.r = r; experimentar(&b, 0, 0, M, sizeof M); if (i & 1) transmitir(&b, M, sizeof M); recuperar(&b, 0); } ver(fabsf(pa.ciencia - c0 - total * 0.25f) < 1e-2f, "repetir seis vuelos suma un 25 % y nada más", (pa.ciencia - c0) / total);
    barco_en_rampa(&b, &p, 0); int hechas = 0; for (int i = 0; i < 60; i++) { lleva(&b, 1 + i % 5, 3 + i / 5 % 2); b.energia = 200; hechas += experimentar(&b, 0, 0, M, sizeof M) > 0; transmitir(&b, M, sizeof M); } ver(b.nexp <= LEN(b.dat) && hechas > LEN(b.dat), "una sonda que envía nunca se queda sin memoria", hechas);
    int ok = 1; barco_en_rampa(&b, &p, 0); for (int c = 1; c < NCUERPOS; c++) for (int s = 0; s < NSIT; s++) if (cuerpos[c].atm > 0 || (s != 1 && s != 2)) { lleva(&b, c, s); if (situacion(&b) != s) { ok = 0; printf("   %s, situación %d: sale %d\n", cuerpos[c].nombre, s, situacion(&b)); } } b.cuerpo = GUIJA; b.estado = S_VUELO; b.r = v3(0, 0, cuerpos[GUIJA].radio - 500); ok &= situacion(&b) == 3; ver(ok, "situación bien en todos los cuerpos, también bajo el nivel cero", ok);
}

static void historia(void)
{
    /* Cumple los hitos en cuanto se ofrecen, en un orden al azar, y comprueba que nunca hay bloqueo. */
    int peor = 99, max_ab = 0; static Barco b; for (int v = 0; v < 200; v++) {
        partida_nueva(0); memset(pa.tec, 1, sizeof pa.tec); Plano p = pa.planos[0]; int vueltas = 0; while (hitos_hechos() < 18 && vueltas++ < 60) {
            int k[NCON], n = 0, ab = 0; for (int i = 0; i < NCON; i++) { ab += pa.con[i].activo; if (pa.con[i].activo && pa.con[i].hito) k[n++] = i; } if (ab > max_ab) max_ab = ab; if (!n) break;
            Contrato c = pa.con[k[azar(&S) % n]]; barco_en_rampa(&b, &p, pa.t); b.t0 = 1; embarcar(&b); switch (c.tipo) { case CT_ALTURA: lleva(&b, BRISA, 2); b.r = mul(norm(b.r), cuerpos[BRISA].radio + c.a + 500); break; case CT_ESPACIO: case CT_REGRESAR: lleva(&b, BRISA, 3); b.vel = v3(0, 0, 0); break; case CT_ORBITA: lleva(&b, c.cuerpo, 3); break; case CT_PASAR: lleva(&b, c.cuerpo, 4); b.vel = mul(b.vel, 5); break; case CT_POSAR: lleva(&b, c.cuerpo, 0); break; case CT_VOLVER: lleva(&b, c.cuerpo, c.cuerpo == BRISA ? 3 : 0); break; }
            int h = hitos_hechos(); revisa(&b); lleva(&b, BRISA, 0); recuperar(&b, pa.t); if (hitos_hechos() == h) { printf("   atascado en %s\n", contrato_texto(&c, M, sizeof M)); break; }
        } if (hitos_hechos() < peor) peor = hitos_hechos();
    } ver(peor == 18, "los 18 hitos, en 200 órdenes distintos", peor); ver(max_ab <= NCON, "contratos abiertos a la vez, como mucho", max_ab);
    partida_nueva(0); Plano p = pa.planos[0]; barco_en_rampa(&b, &p, 0); embarcar(&b); lleva(&b, BRISA, 3); int n = revisa(&b); ver(n >= 3, "contratos en una sola subida a órbita", n); lleva(&b, BRISA, 0); int h = hitos_hechos(); recuperar(&b, 0); ver(hitos_hechos() > h, "y más al volver con el piloto (hitos)", hitos_hechos());
    /* Una sonda no cobra por traer al piloto. */
    partida_nueva(0); memset(pa.hechos, 1, 3); memset(pa.con, 0, sizeof pa.con); contratos_reponer(); int habia = hay_tipo(CT_REGRESAR, BRISA); Plano s; memset(&s, 0, sizeof s); for (int i = 0; i < pa.nplanos; i++) { Nave v; nave_de_plano(&v, &pa.planos[i]); int t = 0; for (int j = 0; j < v.n; j++) t += piezas[v.h[j].p].tripu * (v.h[j].num > 0); if (!t) s = pa.planos[i]; } barco_en_rampa(&b, &s, 0); lleva(&b, BRISA, 3); revisa(&b); lleva(&b, BRISA, 0); recuperar(&b, 0); ver(s.n && habia && hay_tipo(CT_REGRESAR, BRISA), "volver con el piloto exige piloto", habia);
}

static int posible(const Contrato *c)
{
    const Cuerpo *k = &cuerpos[c->cuerpo]; if (c->pago <= 0 || !contrato_texto(c, M, sizeof M)[0] || strlen(M) > 90) return 0;
    switch (c->tipo) {
    case CT_ALTURA: return c->a <= (pa.tec[1] || c->hito ? 60000 : 24000);
    case CT_VELOCIDAD: return c->a <= (pa.tec[1] || c->hito ? 900 : 600) && c->b >= 15000;
    case CT_CIENCIA: { int s = (int)c->a; return s >= 0 && s < NSIT && k->cien[s] > 0 && (c->cuerpo == BRISA || s > 1 || pa.tec[8]) && !(c->cuerpo == VENDAVAL && s < 3) && c->cuerpo != LUMBRE; }
    case CT_SATELITE: return pa.tec[7] && c->a >= k->atm + 5000 && c->b - c->a >= 20000 && k->radio + c->b < k->soi * 0.5;
    } return c->hito > 0;
}
static void encargos(void)
{
    int malos = 0, n = 0, sin = 0, faciles = 0, tipos[10] = {0}; for (int v = 0; v < 3000; v++) {
        partida_nueva(0); for (int i = 1; i < NTEC; i++) if (azar(&S) % 2 && tec_disponible(i) == 1) pa.tec[i] = 1;
        for (int i = 0, m = azar(&S) % 18; i < m; i++) { memset(pa.con, 0, sizeof pa.con); contratos_reponer(); for (int j = 0; j < NCON; j++) if (pa.con[j].activo && pa.con[j].hito) { pa.hechos[pa.con[j].hito - 1] = 1; break; } }
        memset(pa.con, 0, sizeof pa.con); contratos_reponer(); int e = 0, f = 0; for (int i = 0; i < NCON; i++) if (pa.con[i].activo) { n++; if (!posible(&pa.con[i])) { if (malos < 5) printf("   imposible: %s\n", M); malos++; } if (!pa.con[i].hito) { e++; tipos[pa.con[i].tipo]++; f |= (pa.con[i].tipo == CT_ALTURA && pa.con[i].a <= 24000) || (pa.con[i].tipo == CT_VELOCIDAD && pa.con[i].a <= 600); } } sin += e < 3; faciles += f;
    } ver(!malos, "contratos ofrecidos que se pueden cumplir", n); ver(!sin, "siempre hay tres encargos (faltan)", sin); ver(faciles == 3000, "y uno al alcance de la nave más barata", faciles); printf("    altura %d, velocidad %d, ciencia %d, satélite %d\n", tipos[CT_ALTURA], tipos[CT_VELOCIDAD], tipos[CT_CIENCIA], tipos[CT_SATELITE]);
    Contrato c; memset(&c, 0, sizeof c); c.activo = 1; c.tipo = CT_SATELITE; c.cuerpo = VENDAVAL; c.a = 1200000; c.b = 2300000; contrato_texto(&c, M, sizeof M); ver(strstr(M, "1 200") && strstr(M, "2 300"), "los contratos separan los miles", 0);
    /* Reenviar lo ya enviado no sirve para cobrar un encargo nuevo. */
    partida_nueva(0); memset(pa.tec, 1, sizeof pa.tec); memset(pa.con, 0, sizeof pa.con); c.tipo = CT_CIENCIA; c.cuerpo = GUIJA; c.a = 3; c.b = 0; c.pago = 4000; Pila p; memset(&p, 0, sizeof p); pon(&p, P_GORRION, 0, 0, P_ANT, 1); static Barco b; barco_en_rampa(&b, &p, 0); lleva(&b, GUIJA, 3); b.energia = 60; experimentar(&b, 0, 0, M, sizeof M); transmitir(&b, M, sizeof M); pa.con[0] = c; transmitir(&b, M, sizeof M); revisa(&b); ver(pa.con[0].activo && pa.con[0].pago == 4000 && pa.con[0].tipo == CT_CIENCIA, "un envío viejo no cumple un encargo nuevo", 0);
    b.energia = 60; b.nexp = 0; b.enviados = 0; double f = pa.fondos; experimentar(&b, 0, 0, M, sizeof M); transmitir(&b, M, sizeof M); revisa(&b); ver(pa.fondos >= f + 4000, "uno nuevo sí", pa.fondos - f);
}

static void gente(void)
{
    static Barco b; int minimo = 99, bien = 1; partida_nueva(0); Plano p = pa.planos[0]; for (int i = 0; i < 300; i++) { barco_en_rampa(&b, &p, 0); b.t0 = 1; if (!embarcar(&b) || !b.piloto[0]) { minimo = 0; break; } if (i == 5) pa.fama = 21; int f0 = pa.fama; double d0 = pa.fondos; perder(&b); bien &= informe.fama == pa.fama - f0 && informe.fama <= 0 && informe.fondos == pa.fondos - d0; if (i == 5) bien &= informe.fama == -2; }
    ver(minimo, "300 vuelos perdidos seguidos: siempre queda quien vuele", pilotos_libres()); ver(bien, "el informe de una pérdida da la diferencia de fama (con 21: -2)", informe.fama); ver(pa.fama >= 0, "la fama no baja de cero", pa.fama);
    partida_nueva(0); int n = 0; for (int i = 0; i < 40; i++) { barco_en_rampa(&b, &p, 0); lleva(&b, BRISA, 3); b.usada = 1; if (!embarcar(&b)) break; if (barco_guardar_flota(&b) < 0) { perder(&b); break; } n++; } ver(n >= 2, "tripulaciones de viaje a la vez", n); perder(&pa.flota[1]); barco_en_rampa(&b, &p, 0); ver(embarcar(&b), "dar una nave por perdida libera plaza", pilotos_libres()); int dob = 0; for (int i = 0; i < NPILOTOS; i++) for (int j = 0; j < i; j++) dob += pa.pil[i].estado && pa.pil[j].estado && !strcmp(pa.pil[i].nombre, pa.pil[j].nombre); ver(!dob, "sin nombres repetidos", dob);
    partida_nueva(0); n = pilotos_libres(); barco_en_rampa(&b, &p, 0); embarcar(&b); int q = b.piloto[0] - 1; lleva(&b, BRISA, 0); recuperar(&b, 0); ver(pilotos_libres() >= n && q >= 0 && pa.pil[q].vuelos == 1, "al volver, piloto libre y con un vuelo más", pilotos_libres());
    partida_nueva(0); Pila g; memset(&g, 0, sizeof g); pon(&g, P_ALBATROS, 0, 0, 0, 0); for (int i = 0; i < 6; i++) pon(&g, P_S2, 0, 0, 0, 0); barco_en_rampa(&b, &g, 0); recuperar(&b, 0); int miles = 0; for (int i = 0; i < informe.n; i++) { char *z = strstr(informe.linea[i], " fondos"); if (z) { printf("    \"%s\"\n", informe.linea[i]); miles = z - informe.linea[i] > 5 && z[-4] == ' '; } } ver(miles, "el informe separa los miles", miles);
    pon(&g, P_ALBATROS, 0, 0, 0, 0); partida_nueva(0); barco_en_rampa(&b, &g, 0); ver(embarcar(&b) && b.piloto[3], "nave con más plazas de las que se apuntan", b.tripu);
    partida_nueva(0); Pila s; memset(&s, 0, sizeof s); pon(&s, P_S1, 0, 0, 0, 0); for (int i = 0; i < NFLOTA; i++) { barco_en_rampa(&b, &s, 0); lleva(&b, BRISA, 3); b.usada = 1; barco_guardar_flota(&b); } static Partida a; a = pa; ver(barco_guardar_flota(&b) == -1 && !memcmp(&a, &pa, sizeof pa), "flota llena: avisa y no pisa ninguna", -1); perder(&pa.flota[0]); ver(barco_guardar_flota(&b) == 0, "y al soltar una vuelve a caber", 0);
    /* Arruinado: siempre puede volver a lanzar, y la ayuda no sirve para enriquecerse. */
    partida_nueva(0); int precio = plano_precio(&pa.planos[0]), parado = 0; for (int i = 0; i < 200; i++) { if (pa.fondos < precio) { parado = 1; break; } pa.fondos -= pa.fondos > 5000 ? pa.fondos : precio; barco_en_rampa(&b, &pa.planos[0], 0); b.t0 = 1; b.usada = 1; embarcar(&b); if (i & 1) perder(&b); else { lleva(&b, BRISA, 3); if (barco_guardar_flota(&b) < 0) perder(&b); } en_vuelo = 0; partida_guardar(); } ver(!parado, "arruinado 200 veces: siempre puede volver a lanzar", pa.fondos);
    partida_nueva(0); double tope = 0; pa.fondos = 1700; for (int i = 0; i < 200; i++) { pa.fondos -= precio; barco_en_rampa(&b, &pa.planos[0], 0); embarcar(&b); recuperar(&b, 0); partida_guardar(); tope = fmax(tope, pa.fondos); } ver(tope <= 2500, "pedir la ayuda una y otra vez no enriquece (máximo)", tope);
    partida_nueva(0); pa.fondos = 10; barco_en_rampa(&b, &p, 0); embarcar(&b); en_vuelo = 1; partida_guardar(); ver(pa.fondos == 10, "sin ayudas a mitad de vuelo", pa.fondos); en_vuelo = 0; perder(&b); int dicho = 0; for (int i = 0; i < informe.n; i++) dicho |= strstr(informe.linea[i], "ayuda") != NULL; ver(dicho && pa.fondos == 2500, "la ayuda se explica en el informe", pa.fondos); pa.fondos = 1700; barco_en_rampa(&b, &p, 0); embarcar(&b); partida_guardar(); ver(pa.fondos == 1700, "y quien puede pagar la nave más barata no la recibe", pa.fondos);
}

/* --- 200 partidas simuladas --- */
/* Un vuelo tipo: qué hace falta, qué cuesta y por qué cuerpos y situaciones pasa. hito es el que solo da esa misión. */
typedef struct { const char *n; int tec[3], precio; struct { s8 c, s; } ruta[10]; int dif, hito; } Mision;
#define FIN {-1, 0}
static const Mision mis[] = {
    {"salto", {0, 0, 0}, 1500, {{BRISA, 1}, {BRISA, 2}, {BRISA, 0}, FIN}, 0, 1}, {"espacio", {1, 1, 1}, 3200, {{BRISA, 1}, {BRISA, 2}, {BRISA, 3}, {BRISA, 0}, FIN}, 1, 3}, {"órbita", {5, 2, 3}, 6600, {{BRISA, 1}, {BRISA, 2}, {BRISA, 3}, {BRISA, 4}, {BRISA, 0}, FIN}, 2, 5}, {"pasar por la luna", {5, 2, 3}, 7000, {{BRISA, 3}, {BRISA, 4}, {GUIJA, 4}, {BRISA, 0}, FIN}, 2, 6},
    {"orbitar la luna", {5, 2, 7}, 9000, {{BRISA, 4}, {GUIJA, 4}, {GUIJA, 3}, {BRISA, 0}, FIN}, 3, 7}, {"escapar", {5, 2, 7}, 8000, {{BRISA, 4}, {LUMBRE, 4}, FIN}, 2, 12}, {"posarse en la luna", {8, 7, 6}, 14000, {{BRISA, 4}, {GUIJA, 4}, {GUIJA, 3}, {GUIJA, 0}, {GUIJA, 0}, {BRISA, 0}, FIN}, 4, 9}, {"luna menor", {8, 7, 6}, 14000, {{BRISA, 4}, {NACAR, 4}, {NACAR, 3}, {NACAR, 0}, {NACAR, 0}, {BRISA, 0}, FIN}, 4, 11},
    {"pasar por el helado", {8, 7, 6}, 14000, {{BRISA, 4}, {LUMBRE, 4}, {COBALTO, 4}, {COBALTO, 3}, FIN}, 4, 13}, {"pasar por el interior", {8, 7, 6}, 14000, {{BRISA, 4}, {LUMBRE, 4}, {CENIZA, 4}, {CENIZA, 3}, FIN}, 4, 15}, {"pasar por el gigante", {8, 7, 6}, 14000, {{BRISA, 4}, {LUMBRE, 4}, {VENDAVAL, 4}, {VENDAVAL, 3}, FIN}, 4, 16}, {"ida y vuelta al helado", {13, 12, 11}, 35000, {{BRISA, 4}, {LUMBRE, 4}, {COBALTO, 4}, {COBALTO, 3}, {COBALTO, 2}, {COBALTO, 1}, {COBALTO, 0}, {BRISA, 0}, FIN}, 5, 17},
};
static int puede(const Mision *m) { for (int i = 0; i < 3; i++) if (!pa.tec[m->tec[i]]) return 0; return pa.fondos >= m->precio; }
typedef struct { int vuelos_tec[NTEC], fin, vuelos_hito[18], sequia, perdidas; } Curso;
/* habil 0..1: probabilidad de acierto, elección con cabeza y uso de los instrumentos. */
static Curso partida(double habil)
{
    Curso k; memset(&k, 0, sizeof k); partida_nueva(0); static Barco b; int ult = 0, veces[LEN(mis)] = {0}, vuelo;
    for (vuelo = 1; vuelo <= 400; vuelo++) {
        int el = 0; double mejor = -1; for (int i = 0; i < LEN(mis); i++) if (puede(&mis[i])) { double q = (!pa.hechos[mis[i].hito] ? 3 + i * 0.1 : 1.2) / (1 + veces[i]) + azarf(&S) * (1.5 - habil); if (azarf(&S) > habil) q = azarf(&S) * 2; if (pa.fondos < mis[i].precio * (habil > 0.7 ? 1.3 : 1.05)) q *= 0.3; if (q > mejor) { mejor = q; el = i; } }
        const Mision *m = &mis[el]; veces[el]++; pa.fondos -= m->precio; Pila p; memset(&p, 0, sizeof p); snprintf(p.nombre, sizeof p.nombre, "Vuelo"); pon(&p, P_PARA, 0, 0, 0, 0); pon(&p, P_GORRION, 0, 0, P_TERMO, pa.tec[1]);
        if (azarf(&S) < habil) { if (pa.tec[4]) pon(&p, P_S1, 0, 0, P_BARO, 1); if (pa.tec[9]) pon(&p, P_LAB, 0, 0, P_MAGNE, 1); if (pa.tec[14]) pon(&p, P_S1, 0, 0, P_SISMO, 1); }
        barco_en_rampa(&b, &p, pa.t); if (!embarcar(&b)) { ver(0, "sin piloto en la simulación", vuelo); return k; } b.t0 = pa.t + 1; double exito = habil + (1 - habil) * 0.35 * fmin(veces[el], 2) - m->dif * 0.07 * (1.1 - habil); int cae = azarf(&S) > exito ? 1 + (int)(azar(&S) % 4) : 99, viva = 1;
        for (int i = 0; m->ruta[i].c >= 0; i++) { if (i >= cae) { viva = 0; break; } lleva(&b, m->ruta[i].c, m->ruta[i].s); pa.t += 3000; if (m->ruta[i].s == 1) { b.r = mul(norm(b.r), cuerpos[b.cuerpo].radio + 9000); b.vel = add(cross(v3(0, 0, 2 * M_PI / cuerpos[b.cuerpo].dia), b.r), mul(norm(b.r), 660)); } revisa(&b); for (int e = 0; e < NEXP; e++) if (azarf(&S) < 0.35 + 0.65 * habil && ciencia_valor(&b, pa.t, e, NULL) > 0) experimentar(&b, pa.t, e, M, sizeof M); }
        if (viva && b.cuerpo == BRISA) { b.r = b.rf = mul(a_inercial(BRISA, rotz(base_dir, (azarf(&S) - .5) * 2), pa.t), cuerpos[BRISA].radio); if (azarf(&S) < 0.9) b.v.n = 2; recuperar(&b, pa.t); }
        else { if (viva && pa.tec[7]) { Hueco *a = &b.v.h[b.v.n++]; memset(a, 0, sizeof *a); a->p = P_ANT; a->padre = 1; a->como = J_LADO; a->num = 1; b.energia = 300; transmitir(&b, M, sizeof M); revisa(&b); } perder(&b); k.perdidas += !viva; }
        for (;;) { int t = -1; for (int i = 0; i < NTEC; i++) if (tec_disponible(i) == 1 && pa.ciencia >= tecs[i].coste && (t < 0 || tecs[i].coste < tecs[t].coste)) t = i; if (t < 0) break; investigar(t); k.vuelos_tec[t] = vuelo; if (vuelo - ult > k.sequia) k.sequia = vuelo - ult; ult = vuelo; }
        for (int i = 0; i < 18; i++) if (pa.hechos[i] && !k.vuelos_hito[i]) k.vuelos_hito[i] = vuelo;
        int fin = hitos_hechos() == 18; for (int i = 0; i < NTEC; i++) fin &= pa.tec[i]; if (fin) break;
    } k.fin = vuelo; return k;
}
static int orden(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }
static void ritmo(void)
{
    for (int j = 0; j < 2; j++) {
        static Curso c[100]; int f[100], nf = 0, seq[100], hf[100], pe = 0; for (int i = 0; i < 100; i++) { c[i] = partida(j ? 0.92 : 0.45); f[i] = c[i].fin; nf += f[i] <= 400; seq[i] = c[i].sequia; hf[i] = c[i].vuelos_hito[9]; pe += c[i].perdidas; } qsort(f, 100, sizeof(int), orden); qsort(seq, 100, sizeof(int), orden); qsort(hf, 100, sizeof(int), orden);
        printf("\n    jugador %s: campaña entera en %d vuelos (de %d a %d), %.1f naves perdidas; vuelve de la luna en el %d; racha más larga sin investigar: %d (peor %d)\n    vuelo en que se investiga cada técnica (mediana):\n", j ? "bueno" : "torpe", f[50], f[0], f[99], pe / 100., hf[50], seq[50], seq[99]);
        int t1 = 0, tu = 0; for (int t = 1; t < NTEC; t++) { int x[100]; for (int i = 0; i < 100; i++) x[i] = c[i].vuelos_tec[t] ? c[i].vuelos_tec[t] : 999; qsort(x, 100, sizeof(int), orden); if (t == 1) t1 = x[50]; if (x[50] > tu) tu = x[50]; printf("      %3d  %4d de ciencia  %s\n", x[50], tecs[t].coste, tecs[t].nombre); }
        ver(nf == 100, j ? "bueno: todas las partidas se completan" : "torpe: todas las partidas se completan", nf); ver(t1 <= (j ? 2 : 5), "   la primera técnica llega pronto (vuelo)", t1); /* Hay 12 misiones con hito propio: nadie baja mucho de ahí. Regalado sería acabar el árbol mucho antes que la historia. */
        ver(f[50] >= (j ? 12 : 25) && f[50] <= (j ? 40 : 100), "   duración de la campaña (vuelos)", f[50]); ver(tu * 100 >= f[50] * 80, "   la ciencia hace falta hasta el final (% en que llega la última)", tu * 100. / f[50]); ver(seq[50] <= (j ? 8 : 20), "   sin rachas largas en blanco (vuelos)", seq[50]);
    }
}
int main(int argc, char **argv)
{
    static const struct { const char *n; void (*f)(void); } g[] = {{"nueva", nueva}, {"guardado", guardado}, {"ciencia", ciencia}, {"historia", historia}, {"encargos", encargos}, {"gente", gente}, {"ritmo", ritmo}};
    mundo_iniciar(); for (int i = 0; i < LEN(g); i++) if (argc < 2 || !strcmp(argv[1], g[i].n)) { printf("\n[%s]\n", g[i].n); g[i].f(); }
    unlink("build/campana.sav"); printf("\n%s\n", mal ? "HAY FALLOS" : "Todo bien"); return mal ? 1 : 0;
}
