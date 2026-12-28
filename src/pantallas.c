#include "nexo.h"
#include "operaciones.h"
/* Título, centro espacial, investigación, contratos, seguimiento, informe y ayuda. */
#include "juego.h"
#include <stdarg.h>
#define OSCURO 0xff1a1008u
#define APAGADO 0xff8a7a6cu
#define BORDE 0x50b5a698u
static Entrada real_;                  /* la entrada verdadera mientras hay un diálogo encima */

/* --- piezas comunes --- */
static char *tmp(void) { static char b[32][200]; static int i; i = (i + 1) % LEN(b); return b[i]; }
static const char *fmt(const char *f, ...) __attribute__((format(printf, 1, 2)));
static const char *fmt(const char *f, ...) { char *s = tmp(); va_list a; va_start(a, f); vsnprintf(s, 200, f, a); va_end(a); return s; }
static const char *fon(double v) { char *s = tmp(); if (fabs(v) >= 1e9) { dinero(s, 120, v / 1e6); strcat(s, " M"); } else dinero(s, 120, v); return s; }
static const char *dura(double v) { char *s = tmp(); duracion(s, 60, v); return s; }
static const char *km(double m) { if (!isfinite(m)) return "-"; return fabs(m) >= 1e9 ? fmt("%.1f M km", m / 1e9) : fabs(m) >= 1e5 ? fmt("%s km", fon(m / 1e3)) : fmt("%.1f km", m / 1e3); }
static const char *enc(const Contrato *c) { char *s = tmp(); contrato_texto(c, s, 200); return s; }
/* Recorta con puntos suspensivos lo que no quepa en w. */
static const char *corta(int f, const char *t, float w)
{
    if (ancho_texto(f, t) <= w) return t;
    char *s = tmp(); snprintf(s, 190, "%s", t); int n = strlen(s);
    while (n > 0) { do n--; while (n > 0 && ((u8)s[n] & 0xc0) == 0x80); while (n > 0 && s[n - 1] == ' ') n--; strcpy(s + n, "…"); if (ancho_texto(f, s) <= w) break; }
    return s;
}
/* Líneas que ocupará un párrafo; parte igual que parrafo(). */
int lineas(int f, const char *s, float w)
{
    int n = 1; char l[320]; int k = 0, hay = 0;
    while (*s) {
        int k0 = k; while (*s && *s != ' ' && *s != '\n' && k < 318) l[k++] = *s++;
        l[k] = 0; if (hay && ancho_texto(f, l) > w) { n++; memmove(l, l + k0, k - k0 + 1); k -= k0; }
        hay = 1; if (k >= 318) { n++; k = hay = 0; }
        if (*s == '\n') { n++; k = hay = 0; s++; } else if (*s == ' ') { l[k++] = ' '; s++; }
    }
    return n;
}
static void caja(float x, float y, float w, float h, u32 c) { rect(x, y, w, h, c); marco(x, y, w, h, 1, BORDE); }
static void visto(float x, float y, float r, u32 c) { linea(x - r, y, x - r * .25f, y + r * .75f, 2.6f, c); linea(x - r * .25f, y + r * .75f, x + r, y - r * .75f, 2.6f, c); }
static void barra(float x, float y, float w, float h, float v, u32 c) { rect(x, y, w, h, 0xff20150eu); rect(x, y, w * clampf(v, 0, 1), h, c); }
/* Fila de menú con dato a la derecha. Devuelve 1 si la tocan. */
static int fila(float x, float y, float w, float h, const char *s, const char *der, u32 cd, int sel, int ac)
{
    rect(x, y, w, h, sel ? CORAL_ : 0xd0281a12u); if (!sel) rect(x, y, 3, h, ac ? 0xff6a5648u : 0xff33261eu);
    float d = der && *der ? texto(T_PEQ, x + w - 12, y + h / 2 - 10, sel ? OSCURO : cd, DER, "%s", der) + 10 : 0;
    texto(T_NOR, x + 16, y + h / 2 - 14, sel ? OSCURO : ac ? CREMA_ : APAGADO, IZQ, "%s", corta(T_NOR, s, w - 30 - d));
    return tocado(x, y, w, h);
}
static void fondo_menu(void)
{
    rectv(0, 0, ANCHO, ALTO, 0xff35241au, 0xff170e09u);
    for (int i = 0; i < 4; i++) arco(ANCHO + 40, ALTO + 120, 300 + i * 130, 301.5f + i * 130, 3.0f, 4.9f, 0x18b5a698u);
    float a = 3.2f + fmod(reloj * .02, 1.6); disco(ANCHO + 40 + 430.7f * cosf(a), ALTO + 120 + 430.7f * sinf(a), 4, 0x60b4c04au);
}
static void guarda(int avisa) { if (partida_guardar()) { if (avisa) aviso(TURQ_, "Partida guardada"); } else aviso(ROJO_, "No se ha podido guardar. Comprueba el espacio de la tarjeta"); }

/* --- diálogo: la última opción siempre es la que no hace nada --- */
static struct { int id, sel, n; u32 color; char ti[72], tx[320]; const char *op[3]; float t; } dlg;
static void pregunta(int id, u32 color, const char *ti, const char *tx, int sel, const char *a, const char *b, const char *c)
{ dlg.id = id; dlg.sel = sel; dlg.color = color; dlg.t = 0; snprintf(dlg.ti, sizeof dlg.ti, "%s", ti); snprintf(dlg.tx, sizeof dlg.tx, "%s", tx); dlg.op[0] = a; dlg.op[1] = b; dlg.op[2] = c; dlg.n = c ? 3 : 2; }
static void empieza(void) { if (pantalla_nueva) dlg.id = 0; real_ = en; if (dlg.id) memset(&en, 0, sizeof en); }
static int dialogo(float dt)           /* id * 4 + opción al elegir; -1 si no */
{
    en = real_; if (!dlg.id) return -1;
    int r = -1; dlg.t += dt; const float w = 580, x = (ANCHO - w) / 2;
    float ht = lineas(T_NOR, dlg.tx, w - 56) * 27, h = 68 + ht + 16 + dlg.n * 42 + 14, y = floorf((ALTO - h) / 2);
    rect(0, 0, ANCHO, ALTO, 0xa0100804u); rect(x, y, w, h, 0xff2e1f16u); marco(x, y, w, h, 1, 0x90b5a698u); rect(x, y, w, 4, dlg.color);
    texto(T_TIT, x + 28, y + 20, CREMA_, IZQ, "%s", corta(T_TIT, dlg.ti, w - 56)); parrafo(T_NOR, x + 28, y + 62, w - 56, 0xffd0c4b8u, dlg.tx);
    dlg.sel = menu_mover(dlg.sel, dlg.n); float yo = y + 68 + ht + 16; if (dlg.t < .12f) en.nue = en.toque_nuevo = 0; /* el botón que lo abre no contesta */
    int x_ = en.nue & B_CRUZ;
    for (int i = 0; i < dlg.n; i++) if (fila(x + 28, yo + i * 42, w - 56, 38, dlg.op[i], NULL, 0, i == dlg.sel, 1)) { dlg.sel = i; x_ = 1; }
    if (en.nue & B_CIRC) { sonido(SO_VOLVER); r = dlg.id * 4 + dlg.n - 1; dlg.id = 0; }
    else if (x_) { sonido(dlg.sel == dlg.n - 1 ? SO_VOLVER : SO_ACEPTAR); r = dlg.id * 4 + dlg.sel; dlg.id = 0; }
    en.nue = en.rep = 0; en.toque_nuevo = 0; return r;
}

/* --- partidas guardadas --- */
enum { G_NO, G_BIEN, G_MAL };
static struct { int estado, vuelos, fama; double t, fondos; } guardada[2];
static int plano_bien(const Plano *p) { Plano q = *p; return memchr(p->nombre, 0, sizeof p->nombre) && plano_sano(&q); }
static int barco_sano(const Barco *b)
{
    if (!b->usada) return 1;
    if (!memchr(b->nombre, 0, sizeof b->nombre) || b->v.n < 1 || b->v.n > MAXP || b->cuerpo < 0 || b->cuerpo >= NCUERPOS || b->estado < 0 || b->estado > S_PERDIDA || b->nexp < 0 || b->nexp > LEN(b->dat) || b->sas < 0 || b->sas >= NSAS) return 0;
    if (!isfinite(len(b->r) + len(b->vel) + len(b->w) + len(b->rf) + b->q.w + b->q.x + b->q.y + b->q.z + b->t0 + b->energia) || (b->estado == S_VUELO && len(b->r) < 1)) return 0;
    Nave v = b->v; if (!nave_sana(&v)) return 0;
    for (int i = 0; i < 4; i++) if (b->piloto[i] > NPILOTOS) return 0;
    for (int i = 0; i < b->nexp; i++) if (b->dat[i].exp >= NEXP || b->dat[i].cuerpo >= NCUERPOS || b->dat[i].sit >= NSIT || b->dat[i].zona >= NZONAS) return 0;
    return 1;
}
static int partida_sana(const Partida *q)
{
    if (!isfinite(q->t) || q->t < 0 || !isfinite(q->fondos) || !isfinite(q->ciencia) || !isfinite(q->volumen) || q->nplanos < 0 || q->nplanos > NPLANOS || !plano_bien(&q->actual)) return 0;
    for (int i = 0; i < NPLANOS; i++) if (!plano_bien(&q->planos[i])) return 0;
    for (int i = 0; i < NFLOTA; i++) if (!barco_sano(&q->flota[i])) return 0;
    for (int i = 0; i < NPILOTOS; i++) if (q->pil[i].estado > 3 || !memchr(q->pil[i].nombre, 0, sizeof q->pil[i].nombre)) return 0;
    for (int i = 0; i < NCON; i++) { const Contrato *c = &q->con[i]; if (c->activo && (c->tipo > CT_REGRESAR || c->cuerpo >= NCUERPOS || c->hito > LEN(q->hechos) || !isfinite(c->a + c->b) || (c->tipo == CT_CIENCIA && !(c->a >= 0 && c->a < NSIT)))) return 0; }
    return 1;
}
static void mira_partida(int libre)
{
    static const char *arch[2] = {"campana.sav", "libre.sav"}; Partida *q = malloc(sizeof *q); guardada[libre].estado = G_NO; if (!q) return;
    int n = plat_cargar(arch[libre], q, sizeof *q);
    if (n > 0) { int ok = partida_resumen(libre,q) && partida_sana(q); guardada[libre].estado = ok ? G_BIEN : G_MAL; if (ok) { guardada[libre].vuelos = q->vuelos; guardada[libre].fama = q->fama; guardada[libre].t = q->t; guardada[libre].fondos = q->fondos; } }
    free(q);
}
static float vol_guardado = -1;
static void volumen_leer(void) { float v; if (vol_guardado < 0) { vol_guardado = plat_cargar("ajustes.sav", &v, 4) == 4 && v >= 0 && v <= 1 ? v : .8f; audio_volumen = vol_guardado; } }
static void volumen_guardar(void) { float v = audio_volumen; if (v != vol_guardado) { plat_guardar("ajustes.sav", &v, 4); vol_guardado = v; } }

/* --- título --- */
enum { D_NUEVA = 1, D_LIBRE, D_LIBRE_BORRA, D_LANZAR, D_SALIR, D_INVESTIGA, D_RECUPERA, D_PERDER, D_SALTO };
static void entra_partida(void) { pa.volumen = audio_volumen; en_vuelo = 0; escena_reiniciar(); volumen_guardar(); ir_a(PT_BASE); }
static void estrena(int libre) { srand((unsigned)(reloj * 1e4) + 7); partida_nueva(libre); rapido_borrar(libre); entra_partida(); }
static void continua(int libre) { mira_partida(libre); if (guardada[libre].estado == G_BIEN && partida_cargar(libre)) entra_partida(); else { sonido(SO_NO); aviso(ROJO_, "No se puede leer la partida"); } }
void titulo_cuadro(float dt)
{
    enum { CONT, NUEVA, LIBRE, AYUDA, VOL, SALIR, N }; static int sel; static float giro = .3f; const float X = 56, Y = 238, W = 372, H = 42;
    static const char *s[N] = {"Continuar campaña", "Nueva campaña", "Modo libre", "Ajustes y controles", "Volumen", "Salir del juego"};
    static const char *ay[N] = {"", "Empieza una agencia con poco dinero y muchas ideas.", "Todas las piezas, sin dinero ni investigación. Partida aparte.", "", "", ""};
    if (pantalla_nueva) { volumen_leer(); mira_partida(0); mira_partida(1); if (pantalla_antes != PT_CONTROLES) sel = guardada[0].estado == G_BIEN ? CONT : NUEVA; }
    empieza(); giro += dt * .012f; escena_planeta(BRISA, 0, giro, 3.0f, .34f); plat_estado(0, 0, 0); rectv(0, 0, ANCHO, 90, 0x60000000u, 0x00000000u);
    float lw = ancho_texto(T_GRA, NOMBRE_JUEGO), u = fmod(reloj * .09, 1); texto(T_GRA, X + 2, 63, 0x90000000u, IZQ, "%s", NOMBRE_JUEGO); texto(T_GRA, X, 60, CREMA_, IZQ, "%s", NOMBRE_JUEGO);
    rect(X, 140, lw, 2, 0x80b5a698u); rect(X, 139, lw * u, 4, CORAL_); disco(X + lw * u, 141, 10, conalfa(CORAL_, .35f)); disco(X + lw * u, 141, 5, CREMA_);
    texto(T_NOR, X, 154, 0xffd8ccc0u, IZQ, "Construye cohetes. Explora. Vuelve a casa.");
    const char *d[N] = {NULL}; char f[40]; int bien = guardada[0].estado == G_BIEN, mal = guardada[0].estado == G_MAL, x = 0;
    if (bien) { fecha(f, sizeof f, guardada[0].t); char *c = strchr(f, ','); if (c) *c = 0; d[CONT] = f; } else d[CONT] = mal ? "No se puede leer" : "Sin partida";
    d[LIBRE] = guardada[1].estado == G_BIEN ? "Partida en curso" : guardada[1].estado == G_MAL ? "No se puede leer" : NULL;
    int a = sel; sel = menu_mover(sel, N); if (a == VOL && sel != VOL) volumen_guardar();
    for (int i = 0; i < N; i++) if (fila(X, Y + i * H, W, 38, s[i], d[i], (i == CONT && mal) || (i == LIBRE && guardada[1].estado == G_MAL) ? ROJO_ : GRIS_, i == sel, i != CONT || bien)) { sel = i; x = i != VOL; }
    int vs = (int)(audio_volumen * 10 + .5f); for (int i = 0; i < 10; i++) rect(X + 210 + i * 15, Y + VOL * H + 11, 11, 16, i < vs ? (sel == VOL ? OSCURO : TURQ_) : sel == VOL ? 0x501a1008u : 0xff4a382cu);
    if (tocado(X + 200, Y + VOL * H, W - 200, 38)) { audio_volumen = clampf(ceilf((en.tx - X - 210) / 15) / 10, 0, 1); sonido(SO_MOVER); }
    if (sel == VOL && en.rep & (B_IZQ | B_DER)) { audio_volumen = clampf((vs + (en.rep & B_DER ? 1 : -1)) / 10.f, 0, 1); sonido(SO_MOVER); }
    pie(sel == VOL ? "{<} {>} Cambiar el volumen" : fmt("%s", sel == CONT && bien ? fmt("%d vuelo%s, %s fondos, fama %d", guardada[0].vuelos, guardada[0].vuelos == 1 ? "" : "s", fon(guardada[0].fondos), guardada[0].fama) : sel == CONT && mal ? "La partida está dañada o es de otra versión." : ay[sel]));
    if (en.nue & B_CRUZ || x) {
        if (sel != VOL) sonido(sel == CONT && !bien ? SO_NO : SO_ACEPTAR);
        switch (sel) {
        case CONT: if (bien) continua(0); else if (mal) pregunta(D_NUEVA, ROJO_, "La partida no se puede leer", "El fichero está dañado o es de otra versión del juego. Sigue en su sitio: solo se borrará si empiezas una campaña nueva.", 1, "Borrarla y empezar otra", "Dejarla como está", NULL); break;
        case NUEVA: if (!bien && !mal) estrena(0); else pregunta(D_NUEVA, ROJO_, "¿Empezar de cero?", bien ? fmt("Se borrará la campaña guardada, con %d vuelo%s y %s fondos. No se puede deshacer.", guardada[0].vuelos, guardada[0].vuelos == 1 ? "" : "s", fon(guardada[0].fondos)) : "Hay una campaña guardada que no se puede leer. Si empiezas otra, ese fichero se borrará.", 1, "Borrarla y empezar", "Cancelar", NULL); break;
        case LIBRE: if (guardada[1].estado == G_NO) estrena(1); else if (guardada[1].estado == G_BIEN) pregunta(D_LIBRE, TURQ_, "Modo libre", "Tienes una partida libre en curso.", 0, "Continuar", "Empezar otra", "Cancelar"); else pregunta(D_LIBRE_BORRA, ROJO_, "La partida no se puede leer", "La partida libre está dañada o es de otra versión. Si empiezas otra, ese fichero se borrará.", 1, "Borrarla y empezar", "Cancelar", NULL); break;
        case AYUDA: ir_a(PT_CONTROLES); break; case SALIR: volumen_guardar(); juego_salir = 1; break; }
    }
    switch (dialogo(dt)) { case D_NUEVA * 4: estrena(0); break; case D_LIBRE_BORRA * 4: estrena(1); break; case D_LIBRE * 4: continua(1); break;
    case D_LIBRE * 4 + 1: pregunta(D_LIBRE_BORRA, ROJO_, "¿Empezar de cero?", "Se borrará la partida libre guardada, con sus naves y diseños. No se puede deshacer.", 1, "Borrarla y empezar", "Cancelar", NULL); break; }
}

/* --- archivo científico: zonas de cada cuerpo, muestreadas poco a poco --- */
static u8 hay_zona[NCUERPOS];
static void explora_zonas(void)
{
    enum { M = 700 }; static int k; hay_zona[BRISA] |= 1 << Z_BASE;
    for (int j = 0; j < 5 && k < M * NCUERPOS; j++, k++) { int c = k % NCUERPOS, i = k / NCUERPOS; if (i && (c == LUMBRE || c == VENDAVAL)) continue; double z = 1 - (2. * i + 1) / M, a = i * 2.39996, r = sqrt(1 - z * z); hay_zona[c] |= 1 << zona(c, v3(r * cos(a), r * sin(a), z)); }
}
static int por_zonas(int s) { return s == 0 || s == 1 || s == 3; }
static int cabe_exp(int e, int c, int s) { return exps[e].base > 0 && exps[e].sit >> s & 1 && cuerpos[c].cien[s] > 0 && !(e == 3 && s > 0 && cuerpos[c].atm <= 0); }
static int zonas_de(int e, int c, int s)
{
    int m = por_zonas(s) ? hay_zona[c] : 1 << Z_LLANO; if (e == 6) m &= ~(1 << Z_AGUA);
    for (int z = 0; z < NZONAS; z++) if (pa.hecho[e][c][s][z]) m |= 1 << z;
    return m;
}
static float queda(int e, int c, int s, int z) { int n = pa.hecho[e][c][s][z]; return exps[e].base * cuerpos[c].cien[s] * (n == 0 ? 1 : n == 1 ? .25f : 0); }
static float hecho_cuerpo(int c, float *falta)
{
    float si = 0, no = 0; for (int e = 0; e < NEXP; e++) for (int s = 0; s < NSIT; s++) if (cabe_exp(e, c, s)) { int m = zonas_de(e, c, s); for (int z = 0; z < NZONAS; z++) if (m >> z & 1) { int n = pa.hecho[e][c][s][z]; float v = exps[e].base * cuerpos[c].cien[s]; no += queda(e, c, s, z); si += n == 0 ? 0 : n == 1 ? v : v * 1.25f; } }
    if (falta) *falta = no;
    return si > 0 ? si / (si + no) : 0;
}

/* --- centro espacial --- */
static Contrato historia[32]; static int nhistoria;
static void saca_historia(void) /* los hitos viven en campana.c: se le piden de uno en uno y se deja la partida como estaba */
{
    if (nhistoria) return;
    Contrato con[NCON]; u8 he[sizeof pa.hechos]; u32 az = pa.azar; int li = pa.libre; memcpy(con, pa.con, sizeof con); memcpy(he, pa.hechos, sizeof he); pa.libre = 0;
    for (int h = 0; h < LEN(historia); h++) { memset(pa.hechos, 1, sizeof pa.hechos); pa.hechos[h] = 0; memset(pa.con, 0, sizeof pa.con); contratos_reponer(); for (int i = 0; i < NCON; i++) if (pa.con[i].activo && pa.con[i].hito == h + 1) { historia[h] = pa.con[i]; nhistoria = h + 1; } }
    memcpy(pa.con, con, sizeof con); memcpy(pa.hechos, he, sizeof he); pa.azar = az; pa.libre = li;
}
static int cuenta_flota(void) { int n = 0; for (int i = 0; i < NFLOTA; i++) n += pa.flota[i].usada != 0; return n; }
static int al_alcance(int t) { return !pa.libre && tec_disponible(t) == 1 && pa.ciencia + 1e-3f >= tecs[t].coste; }
static int tec_barata(void) { int k = -1; for (int i = 0; i < NTEC; i++) if (al_alcance(i) && (k < 0 || tecs[i].coste < tecs[k].coste)) k = i; return k; }
/* Contratos activos, primero los de la historia. */
static int ordena_con(int *o, int *nh) { int n = 0; *nh = 0; for (int h = 1; h >= 0; h--) for (int i = 0; i < NCON; i++) if (pa.con[i].activo && (pa.con[i].hito != 0) == h) { o[n++] = i; *nh += h; } return n; }
/* En el centro siempre es de día: la hora real solo mueve la luz entre el mediodía y la tarde, que da de frente a los edificios. */
static double hora_clara(double t)
{
    V3 up = a_inercial(BRISA, base_dir, t), s = mul(cuerpo_abs(BRISA, t), -1); double h = atan2(up.y, up.x) - atan2(s.y, s.x), w = cuerpos[BRISA].giro - cuerpos[BRISA].n; if (!(fabs(w) > 1e-9)) return t;
    h -= 2 * M_PI * floor((h + M_PI) / (2 * M_PI)); return t + (h * .2 + .5 - h) / w;
}
static const char *siguiente_paso(void)
{
    int k, o[NCON], nh; if (pa.libre) return "Todo está abierto: construye lo que quieras y lánzalo.";
    if (!pa.vuelos) return "Entra en el hangar y lanza tu primer cohete. Los contratos se cumplen volando.";
    if ((k = tec_barata()) >= 0) return fmt("Tienes ciencia para investigar \"%s\".", tecs[k].nombre);
    if (ordena_con(o, &nh) && nh) return fmt("%s. Paga %s fondos.", enc(&pa.con[o[0]]), fon(pa.con[o[0]].pago));
    return "Explora: el archivo científico dice qué falta por medir.";
}
/* Un solo recorrido por la agencia y un único árbol de investigación. */
static int tec_pedida=-1;
void programa_investigar(int tecnologia)
{
    tec_pedida=tecnologia;
    ir_a(PT_INVESTIGA);
}
void programa_cuadro(void)
{
    enum { CIVIL, HISTORIA, LIBRES, CIENCIA, PREMIOS, OBRAS, N };
    static int sel;
    int orden[NCON],nh,nc=ordena_con(orden,&nh),nt=0,hechos=0;
    for (int i=0;i<NTEC;i++) nt+=pa.tec[i]!=0;
    for (int i=0;i<OP_INICIO;i++) hechos+=pa.hechos[i]!=0;
    int n=faros_pendientes(),barata=tec_barata();
    if (pantalla_nueva && pantalla_antes==PT_BASE) sel=n?PREMIOS:CIVIL;
    sel=menu_mover(sel,N);
    int abrir=en.nue&B_CRUZ;
    for (int i=0;i<N;i++) if (tocado(20,103+62*i,336,56)) {
        abrir=i==sel; sel=i;
    }
    const char *nom[N]={"Exploración","Historia de Nimbo","Encargos libres",
                        "Investigación","Hitos y premios","Instalaciones"};
    const char *datos[N]={fmt("%d activos",nc),fmt("%d / %d",op_actual(),OP_TOTAL),
        fmt("%d libres",op_restantes()),fmt("%d / %d",nt,NTEC),n?fmt("%d por cobrar",n):"Al día",
        fmt("Nv. %d · %d",pa.taller+1,pa.rampa+1)};
    const char *titulo[N]={nc?enc(pa.con+orden[0]):"Exploración libre",op_mision(0),op_mision(1),
        barata>=0?tecs[barata].nombre:"Árbol tecnológico",n?"Hay premios disponibles":"Próximos hitos","Hangar y rampa"};
    const char *texto1[N]={
        "Cumple varios contratos en un mismo vuelo. Al completarlos, los fondos y la ciencia se suman automáticamente.",
        "Sigue la historia de la agencia rival. Puedes dejarla y volver cuando quieras. Se cobra al terminar cada encargo.",
        "Elige un contacto en tierra, mar o espacio. Fíjalo para verlo en vuelo. Cambiar de objetivo conserva tu historia.",
        "Gasta la ciencia de cualquier vuelo en este árbol. Cada avance sirve tanto para explorar como para las operaciones.",
        "Recoge aquí los premios por tus logros y la ciencia que generan tus observatorios en órbita.",
        "Invierte fondos para aumentar la capacidad. Si superas la de tu instalación, puedes pagar un refuerzo por lanzamiento."};
    const int pieza[N]={P_GORRION,P_LINCE,P_AZOR,P_JET,P_TERMO,P_TITAN};
    const char *boton[N]={"Ver contratos","Abrir historia","Elegir objetivo","Abrir árbol","Ver y cobrar","Mejorar instalaciones"};
    fondo_menu(); barra_agencia("Campaña");
    texto(T_PEQ,22,62,TURQ_,IZQ,"AGENCIA    /    %d vuelos",pa.vuelos);
    for (int i=0;i<N;i++) {
        int y=103+i*62;
        rect(20,y,336,56,i==sel?PANEL2:PANEL);
        rect(20,y,4,56,i==sel?CORAL_:i<3?TURQ_:GRIS_);
        texto(T_NOR,36,y+14,i==sel?CREMA_:GRIS_,IZQ,"%s",nom[i]);
        texto(T_PEQ,342,y+18,i==PREMIOS && n?ORO_:TURQ_,DER,"%s",datos[i]);
    }
    panel(374,60,566,449);
    texto(T_PEQ,396,76,TURQ_,IZQ,"%s",sel<3?"VUELOS":"DESARROLLO");
    texto(T_PEQ,916,76,GRIS_,DER,"%s",nom[sel]);
    if (sel==OBRAS) edificio_mini(1,reloj*.28f);
    else pieza_dib(pieza[sel],596,106,120,reloj*.45f);
    texto(T_TIT,396,231,CREMA_,IZQ,"%s",corta(T_TIT,titulo[sel],518));
    parrafo(T_NOR,396,278,512,GRIS_,texto1[sel]);
    const char *dato=sel==CIVIL && nc?fmt("+%d fondos   ·   +%d ciencia",pa.con[orden[0]].pago,pa.con[orden[0]].cien):
        sel==CIENCIA && barata>=0?fmt("Disponible por %d de ciencia",tecs[barata].coste):
        sel==CIENCIA?"Registra experimentos y recupera la nave":
        sel==HISTORIA?"El progreso civil es independiente":
        sel==LIBRES?"Usa tu diseño o una plataforma en órbita":
        sel==PREMIOS?fmt("Observatorios   %.1f / 12 ciencia",pa.observacion):
        sel==OBRAS?fmt("%d piezas    ·    %s",limite_hangar(),limite_rampa()?fmt("%d toneladas",limite_rampa()):"Sin recargo por masa"):"Todos los contratos resueltos";
    texto(T_PEQ,396,385,ORO_,IZQ,"%s",dato);
    rect(396,427,522,56,CORAL_);
    texto(T_NOR,657,440,OSCURO,CEN,"{X} %s",boton[sel]);
    texto(T_PEQ,24,484,GRIS_,IZQ,"Exploración    %d / %d",hechos,OP_INICIO);
    barra(185,490,166,7,(float)hechos/OP_INICIO,TURQ_);
    pie("{^} {v} Elegir     {X} Abrir     {C} Construir     {O} Centro espacial");
    if (en.nue&B_CIRC) { ir_a(PT_BASE); return; }
    if (en.nue&B_CUAD) { ir_a(PT_HANGAR); return; }
    if (!abrir && !tocado(396,427,522,56)) return;
    sonido(SO_ACEPTAR);
    switch (sel) {
        case CIVIL: ir_a(PT_CONTRATOS); break;
        case HISTORIA: case LIBRES: op_abrir(sel==LIBRES); break;
        case CIENCIA: programa_investigar(-1); break;
        case PREMIOS: case OBRAS: faros_abrir(sel==OBRAS); break;
    }
}
void base_cuadro(float dt)
{
    enum { HANGAR, RAMPA, PROGRAMA, SEG, AYUDA, GUARDA, SALIR, N }; static const s8 foco[N] = {1, 0, 4, 3, -1, -1, -1}; static int sel, movido; static float t; static Nave nv; static double hora;
    if (pantalla_nueva) { if (pantalla_antes == PT_TITULO || pantalla_antes == PT_VUELO || pantalla_antes == PT_INFORME) { sel = HANGAR; movido = 0; } t = 0; saca_historia(); nave_de_plano(&nv, &pa.actual); hora = hora_clara(pa.t); guarda(0); }
    empieza(); t += dt; explora_zonas(); int a = sel; sel = menu_mover(sel, N); if (sel != a) movido = 1;
    escena_base(hora, reloj, t < 1.6f && !movido ? -1 : foco[sel]); plat_estado(0, 0, 0); barra_agencia("Centro espacial");
    const float X=16,Y=56,W=292,H=41;
    int x=en.nue&B_CRUZ,nf=cuenta_flota(),precio=coste_lanzamiento(&pa.actual);
    const char *nom=pa.actual.nombre[0]?pa.actual.nombre:"Sin nombre";
    const char *s[N]={"Construir","Lanzar",pa.libre?"{T} Operaciones":"{T} Campaña",
                      "Seguimiento","Ajustes y controles","Guardar","Guardar y salir"};
    int n=pa.libre?0:faros_pendientes();
    const char *d[N]={NULL,pa.actual.n?corta(T_PEQ,nom,154):"Sin nave",
                       n?fmt("%d por cobrar",n):NULL,nf?fmt("%d nave%s",nf,nf==1?"":"s"):NULL};
    for (int i=0;i<N;i++) if (fila(X,Y+i*(H+2),W,H,s[i],d[i],i==PROGRAMA?ORO_:GRIS_,i==sel,i!=RAMPA||pa.actual.n))
        { sel=i; movido=x=1; }
    if (en.nue&B_TRI) {sel=PROGRAMA; x=1;}
    if (n) {
        rect(16,380,292,44,PANEL); rect(16,380,4,44,ORO_);
        texto(T_NOR,32,388,CREMA_,IZQ,"{C} Recoger premios");
        texto(T_PEQ,286,391,ORO_,DER,"%d",n);
        if ((en.nue&B_CUAD) || tocado(16,380,292,44)) ir_a(PT_FAROS);
    }
    rect(16,431,292,44,PANEL);
    texto(T_NOR,162,439,TURQ_,CEN,"{E} Cargar vuelo rápido");
    if ((en.nue&B_SELECT) || tocado(16,431,292,44))
        pregunta(D_SALTO,ORO_,"¿Cargar vuelo rápido?","Volverás al instante guardado, incluidos flota, fondos y ciencia. Se perderán los cambios posteriores.",1,"Cargar","Cancelar",NULL);
    /* ficha del edificio */
    const float fx = 716, fw = 228, fy = 56; static const char *ti[N] = {"Hangar", "Plataforma", "Investigación", "Control de misión", "Seguimiento"};
    static const char *tx[N] = {"Elige un diseño o monta el tuyo pieza a pieza. Desde aquí mismo se lanza.", "No hay ninguna nave preparada. Pasa antes por el hangar.", "Cambia ciencia por piezas nuevas y consulta el archivo.", "Los encargos en marcha. Varios caben en un mismo vuelo.", "Tus naves siguen ahí fuera. Aquí las pilotas o las recuperas."};
    if (sel == RAMPA && pa.actual.n) {
        caja(fx, fy, fw, 304, PANEL); texto(T_NOR, fx + 14, fy + 9, CREMA_, IZQ, "%s", corta(T_NOR, nom, fw - 28)); nave_mini(&nv, fx + 14, fy + 44, fw - 28, 152, reloj * .5); Etapa e[8]; int n = etapas(&nv, cuerpos[BRISA].g, e, 8), tri = nave_tripu(&nv); float dv = 0; for (int i = 0; i < n; i++) dv += e[i].dv;
        struct { const char *a, *b; u32 c; } l[4] = {{"Precio", pa.libre ? "Gratis" : fon(precio), pa.libre || pa.fondos >= precio ? ORO_ : ROJO_}, {"Masa", fmt("%.1f t", nave_masa(&nv, NULL, NULL, NULL)), CREMA_}, {"Delta-v total", fmt("%s m/s", fon(dv)), CREMA_}, {"Tripulación", tri ? fmt("%d", tri) : "Ninguna", CREMA_}};
        for (int i = 0; i < 4; i++) { texto(T_PEQ, fx + 14, fy + 206 + i * 23, GRIS_, IZQ, "%s", l[i].a); texto(T_PEQ, fx + fw - 14, fy + 206 + i * 23, l[i].c, DER, "%s", l[i].b); }
    } else if (sel == RAMPA) { float h = 54 + lineas(T_PEQ, tx[sel], fw - 28) * 21; caja(fx, fy, fw, h, PANEL); texto(T_NOR, fx + 14, fy + 9, CREMA_, IZQ, "%s", ti[sel]); parrafo(T_PEQ, fx + 14, fy + 42, fw - 28, 0xffd0c4b8u, tx[sel]); }

    /* resumen */
    int per = 0; for (int i = 0; i < NPILOTOS; i++) per += pa.pil[i].estado == 3; char tr_[80]; int lib = pilotos_libres(); snprintf(tr_, sizeof tr_, "%d piloto%s en casa", lib, lib == 1 ? "" : "s"); if (per) snprintf(tr_ + strlen(tr_), sizeof tr_ - strlen(tr_), ", %d en el recuerdo", per);
    rect(16, 492, 928, 36, PANEL); rect(16, 492, 4, 36, CORAL_); float w = texto(T_PEQ, 930, 500, per ? ROJO_ : GRIS_, DER, "%s", tr_); texto(T_NOR, 32, 496, CREMA_, IZQ, "%s", corta(T_NOR, siguiente_paso(), 880 - w));

    int sale = en.nue & B_CIRC;
    if (x) {
        const char *av = plano_aviso(&pa.actual); int leve = av && !strncmp(av, "Aviso", 5); if (leve) av = NULL; int no = sel == RAMPA && (av || (!pa.libre && pa.fondos < precio)); sonido(no ? SO_NO : SO_ACEPTAR);
        switch (sel) {
        case HANGAR: ir_a(PT_HANGAR); break; case PROGRAMA: if (pa.libre) op_abrir(0); else ir_a(PT_PROGRAMA); break; case SEG: ir_a(PT_SEGUIMIENTO); break; case AYUDA: ir_a(PT_CONTROLES); break; case GUARDA: guarda(1); break; case SALIR: sale = 1; break;
        case RAMPA: if (!pa.actual.n) aviso(ORO_, "Construye antes una nave en el hangar"); else if (av) aviso(ORO_, "%s", av); else if (no) aviso(ORO_, "Faltan %s fondos para lanzar \"%s\"", fon(ceil(precio - pa.fondos)), nom);
            else pregunta(D_LANZAR, CORAL_, fmt("Lanzar \"%s\"", nom), leve ? "No lleva paracaídas: quien viaja dentro no podrá volver." : pa.libre ? "La nave espera en la plataforma." : fmt("Cuesta %s fondos. Al recuperarla vuelve buena parte.", fon(precio)), 0, "Lanzar", "Revisarla en el hangar", "Cancelar");
            break; }
    }
    if (sale) { if (partida_guardar()) { sonido(SO_VOLVER); ir_a(PT_TITULO); } else { sonido(SO_NO); pregunta(D_SALIR, ROJO_, "No se ha podido guardar", "Si sales ahora perderás lo que has hecho desde el último guardado.", 1, "Salir sin guardar", "Seguir jugando", NULL); } }
    switch (dialogo(dt)) { case D_SALTO * 4: if (!vuelo_rapido()) aviso(ORO_, "No hay un vuelo rápido válido"); break; case D_LANZAR * 4: lanzar(&pa.actual); break; case D_LANZAR * 4 + 1: ir_a(PT_HANGAR); break; case D_SALIR * 4: ir_a(PT_TITULO); break; }
}

/* --- investigación --- */
static int piezas_de(int t, int *o) { int n = 0; for (int i = 0; i < NPIEZAS && n < 10; i++) if (piezas[i].tec == t) o[n++] = i; return n; }
static void fila_piezas(int t, float x, float y, float w, float tam, int centra)
{
    int o[10], n = piezas_de(t, o); if (!n) return;
    float p = fminf(w / n, 164); tam = fminf(tam, p - 8); if (centra) x += (w - p * n) / 2;
    for (int i = 0; i < n; i++) { pieza_dib(o[i], x + i * p + (p - tam) / 2, y, tam, reloj * .7 + i); texto(T_PEQ, x + i * p + p / 2, y + tam + 4, CREMA_, CEN, "%s", corta(T_PEQ, piezas[o[i]].nombre, p - 8)); }
}
enum { NW = 114, NH = 58 };
static void sitio(int t, float *x, float *y)
{
    static float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; if (x1 < x0) for (int i = 0; i < NTEC; i++) { x0 = fminf(x0, tecs[i].x); x1 = fmaxf(x1, tecs[i].x); y0 = fminf(y0, tecs[i].y); y1 = fmaxf(y1, tecs[i].y); }
    *x = 20 + (tecs[t].x - x0) / (x1 - x0) * (ANCHO - 40 - NW); *y = 90 + (tecs[t].y - y0) / (y1 - y0) * (346 - 90 - NH);
}
static int vecino(int t, float dx, float dy)
{
    int k = t; float mejor = 1e9f, x, y, a, b; sitio(t, &x, &y);
    for (int i = 0; i < NTEC; i++) { sitio(i, &a, &b); float p = (a - x) * dx + (b - y) * dy, q = fabsf((a - x) * dy) + fabsf((b - y) * dx), c = p + q * 2.2f; if (p >= 8 && (dy == 0 || q < 200) && c < mejor) { mejor = c; k = i; } }
    return k;
}
static int con_ciencia(int t) { return pa.ciencia + 1e-3f >= tecs[t].coste; }
static void nodo_dib(int t, int sel)
{
    float x, y; sitio(t, &x, &y); int e = tec_disponible(t), ya = e == 1 && con_ciencia(t);
    rect(x, y, NW, NH, e == 2 ? 0xff4a4a1eu : ya ? 0xff3a2a60u : e == 1 ? 0xff2c3a46u : 0xff241a14u);
    u32 b = e == 2 ? TURQ_ : ya ? CORAL_ : e == 1 ? ORO_ : 0xff4a3c32u; marco(x, y, NW, NH, ya ? 2 : 1, ya ? conalfa(b, .75f + .25f * sinf(reloj * 3.5)) : b);
    if (sel) marco(x - 4, y - 4, NW + 8, NH + 8, 3, CREMA_);
    int n = lineas(T_PEQ, tecs[t].nombre, NW - 14); parrafo(T_PEQ, x + 8, y + (n > 1 ? 1 : 5), NW - 14, e ? CREMA_ : APAGADO, tecs[t].nombre);
    if (e == 2) visto(x + NW - 13, y + NH - 12, 5, TURQ_); else texto(T_PEQ, x + NW - 7, y + NH - 21, e == 0 ? APAGADO : ya ? 0xff9aa8ffu : ORO_, DER, "%d", tecs[t].coste);
}
static void arbol_dib(int sel)
{
    for (int ps = 0; ps < 2; ps++) for (int t = 0; t < NTEC; t++) for (int k = 0; k < 2; k++) if (tecs[t].req[k] >= 0) {
        int r = tecs[t].req[k], m = r == sel || t == sel; if (m != ps) continue;
        float ax, ay, bx, by; sitio(r, &ax, &ay); sitio(t, &bx, &by); ax += NW; ay += NH / 2.f; by += NH / 2.f; float mx = fminf(ax + 8, (ax + bx) / 2), nx = fmaxf(bx - 8, (ax + bx) / 2);
        u32 c = m ? (pa.tec[r] ? CREMA_ : GRIS_) : pa.tec[r] ? (pa.tec[t] ? 0xffa0a83eu : 0xff6a7cd8u) : 0xff5a4a3eu; float g = m ? 3 : 2; linea(ax, ay, mx, ay, g, c); linea(mx, ay, nx, by, g, c); linea(nx, by, bx, by, g, c); }
    for (int t = 0; t < NTEC; t++) nodo_dib(t, t == sel);
}
static void ficha_tec(int t)
{
    const float Y = 362, H = 146; int e = tec_disponible(t), ya = con_ciencia(t); caja(16, Y, 928, H, PANEL); rect(16, Y, 4, H, e == 2 ? TURQ_ : e == 0 ? 0xff6a5648u : ya ? CORAL_ : ORO_);
    texto(T_TIT, 36, Y + 6, CREMA_, IZQ, "%s", corta(T_TIT, tecs[t].nombre, 380)); parrafo(T_PEQ, 36, Y + 44, 380, GRIS_, tecs[t].desc);
    if (e == 2) { visto(44, Y + 110, 7, TURQ_); texto(T_NOR, 60, Y + 96, TURQ_, IZQ, "Investigada"); }
    else if (e == 0) { const char *f[2]; int n = 0; for (int k = 0; k < 2; k++) if (tecs[t].req[k] >= 0 && !pa.tec[tecs[t].req[k]]) f[n++] = tecs[tecs[t].req[k]].nombre; texto(T_NOR, 36, Y + 84, APAGADO, IZQ, "Cuesta %d de ciencia", tecs[t].coste); texto(T_PEQ, 36, Y + 114, ORO_, IZQ, "%s", corta(T_PEQ, n > 1 ? fmt("Antes: %s y %s", f[0], f[1]) : fmt("Antes: %s", n ? f[0] : ""), 392)); }
    else { texto(T_NOR, 36, Y + 84, ya ? TURQ_ : ORO_, IZQ, "Cuesta %d. Tienes %.1f", tecs[t].coste, pa.ciencia); if (ya) texto(T_NOR, 36, Y + 111, CREMA_, IZQ, "{X} Investigar"); else { barra(36, Y + 121, 230, 10, pa.ciencia / tecs[t].coste, ORO_); texto(T_PEQ, 276, Y + 114, ORO_, IZQ, "Faltan %.1f", tecs[t].coste - pa.ciencia); } }
    fila_piezas(t, 440, Y + 12, 494, 98, 0);
}
static void archivo(void)
{
    static int c = BRISA, fi, s = 1; const float gx = 206, cw = 147, gy = 150, fh = 28; int ne = 0, ex[NEXP]; for (int e = 0; e < NEXP; e++) if (exps[e].base > 0) ex[ne++] = e;
    int a = fi * NSIT + s + c * 100; if (en.nue & (B_CUAD | B_TRI)) c = (c + (en.nue & B_TRI ? 1 : NCUERPOS - 1)) % NCUERPOS;
    fi = (fi + ne + !!(en.rep & B_ABA) - !!(en.rep & B_ARR)) % ne; s = (s + NSIT + !!(en.rep & B_DER) - !!(en.rep & B_IZQ)) % NSIT;
    const float tw = (ANCHO - 28.f) / NCUERPOS; for (int i = 0; i < NCUERPOS; i++) { float x = 16 + i * tw; int k = i == c; rect(x, 86, tw - 4, 30, k ? CORAL_ : 0xd0281a12u); float p = hecho_cuerpo(i, NULL) * 100, w = texto(T_PEQ, x + tw - 12, 90, k ? OSCURO : GRIS_, DER, "%d %%", p > 0 && p < 1 ? 1 : (int)p); texto(T_PEQ, x + 8, 90, k ? OSCURO : CREMA_, IZQ, "%s", corta(T_PEQ, cuerpos[i].nombre, tw - 26 - w)); if (tocado(x, 86, tw - 4, 30)) c = i; }
    caja(16, 122, 928, 28 + ne * fh + 3, PANEL); for (int i = 0; i < NSIT; i++) texto(T_PEQ, gx + i * cw + cw / 2, 126, i == s ? CREMA_ : GRIS_, CEN, "%s", corta(T_PEQ, situaciones[i], cw - 6));
    for (int i = 0; i < ne; i++) { float y = gy + i * fh; if (i & 1) rect(17, y, 926, fh, 0x18ffffffu); texto(T_PEQ, 28, y + 5, i == fi ? CREMA_ : GRIS_, IZQ, "%s", corta(T_PEQ, exps[ex[i]].nombre, gx - 34));
        for (int j = 0; j < NSIT; j++) { float x = gx + j * cw; if (tocado(x, y, cw, fh)) { fi = i; s = j; }
            if (!cabe_exp(ex[i], c, j)) { rect(x + cw / 2 - 5, y + fh / 2 - 1, 10, 2, 0xff5a4a3eu); continue; }
            int m = zonas_de(ex[i], c, j), n = 0, k = 0; for (int z = 0; z < NZONAS; z++) n += m >> z & 1;
            float p = n == 1 ? 40 : 11, x0 = x + (cw - (n * (p + 4) - 4)) / 2; for (int z = 0; z < NZONAS; z++) if (m >> z & 1) { int h = pa.hecho[ex[i]][c][j][z]; float px = x0 + k++ * (p + 4), py = y + fh / 2 - 6; rect(px, py, p, 12, h >= 2 ? TURQ_ : h ? ORO_ : 0xff4a382cu); if (!h) marco(px, py, p, 12, 1, 0xff8a7a6cu); } }
    }
    marco(gx + s * cw + 1, gy + fi * fh, cw - 2, fh, 2, CORAL_); if (a != fi * NSIT + s + c * 100) sonido(SO_MOVER);
    int e = ex[fi]; const float Y = 384; float falta; caja(16, Y, 928, 124, PANEL); hecho_cuerpo(c, &falta);
    float w = texto(T_PEQ, 930, Y + 10, TURQ_, DER, "%s", falta > .05f ? fmt("Por descubrir en %s: %.0f", cuerpos[c].nombre, falta) : "Todo estudiado"); texto(T_NOR, 30, Y + 7, CREMA_, IZQ, "%s", corta(T_NOR, fmt("%s, %s, %s", exps[e].nombre, cuerpos[c].nombre, situaciones[s]), 880 - w));
    if (!cabe_exp(e, c, s)) texto(T_PEQ, 30, Y + 40, APAGADO, IZQ, "%s", c == LUMBRE && s < 3 ? "Nadie baja ahí y lo cuenta." : cuerpos[c].atm <= 0 && (s == 1 || s == 2) ? "Aquí no hay aire: del suelo se pasa a la órbita." : e == 3 && cuerpos[c].atm <= 0 ? "No hay aire que medir." : "Este experimento no sirve en esa situación.");
    else if (!por_zonas(s)) { int h = pa.hecho[e][c][s][Z_LLANO]; texto(T_PEQ, 30, Y + 40, h >= 2 ? TURQ_ : h ? ORO_ : CREMA_, IZQ, "%s", h >= 2 ? "Estudiado del todo" : fmt("%s: vale %.1f de ciencia", h ? "Repetirlo una vez más" : "Sin hacer", queda(e, c, s, Z_LLANO))); }
    else { int m = zonas_de(e, c, s); float x = 30, y = Y + 40; for (int z = 0; z < NZONAS; z++) if (m >> z & 1) { int h = pa.hecho[e][c][s][z]; const char *t = h >= 2 ? zonas[z] : fmt("%s: %.1f", zonas[z], queda(e, c, s, z)); float l = ancho_texto(T_PEQ, t) + 24; if (x + l > 930) { x = 30; y += 24; } if (h >= 2) visto(x + 6, y + 10, 5, TURQ_); else disco(x + 6, y + 11, 4, h ? ORO_ : 0xff8a7a6cu); texto(T_PEQ, x + 16, y, h >= 2 ? TURQ_ : h ? ORO_ : CREMA_, IZQ, "%s", t); x += l + 14; } }
    int p = -1; for (int i = 0; i < NPIEZAS; i++) if (piezas[i].exp == e + 1) p = i;
    const char *como = e == 0 ? "Solo necesita un piloto a bordo." : e == 1 ? (pa.libre || pa.tec[4] ? "Lleva un piloto que baje a recogerla." : fmt("Investiga antes \"%s\" y lleva un piloto.", tecs[4].nombre)) : p < 0 ? "" : pieza_libre(p) ? fmt("Lleva a bordo: %s.", piezas[p].nombre) : fmt("Investiga antes \"%s\".", tecs[piezas[p].tec].nombre);
    texto(T_PEQ, 30, Y + 95, GRIS_, IZQ, "%s", corta(T_PEQ, fmt("%s  %s", exps[e].nota, como), 900));
}
void investiga_cuadro(float dt)
{
    static int tab, sel, fiesta = -1; static float tf; if (pantalla_nueva) { fiesta = -1; tab = 0; int k = tec_barata(); if (k >= 0) sel = k; else for (int i = 0; i < NTEC && tec_disponible(sel) == 2; i++) if (tec_disponible(i) == 1) sel = i; }
    if (pantalla_nueva && tec_pedida>=0) {
        sel=tec_pedida; tec_pedida=-1;
        while (tec_disponible(sel)==0) {
            int r=tecs[sel].req[0];
            sel=r>=0 && !pa.tec[r]?r:tecs[sel].req[1];
        }
    }
    empieza(); explora_zonas(); Entrada e0 = en; if (fiesta >= 0) memset(&en, 0, sizeof en);
    fondo_menu(); barra_agencia("Investigación"); if (en.nue & (B_L | B_R)) { tab ^= 1; sonido(SO_MOVER); }
    static const char *tn[2] = {"Árbol", "Archivo científico"}; float x = 16; x += texto(T_PEQ, x, 54, GRIS_, IZQ, "{L}") + 6; for (int i = 0; i < 2; i++) { float w = ancho_texto(T_PEQ, tn[i]) + 28; rect(x, 51, w, 27, i == tab ? CORAL_ : 0xd0281a12u); texto(T_PEQ, x + 14, 54, i == tab ? OSCURO : CREMA_, IZQ, "%s", tn[i]); if (tocado(x, 51, w, 27) && tab != i) { tab = i; en.toque_nuevo = 0; sonido(SO_MOVER); } x += w + 4; } texto(T_PEQ, x + 4, 54, GRIS_, IZQ, "{R}");
    struct { const char *s; u32 c; } le[2][4] = {{{"Hecha", TURQ_}, {"A tu alcance", CORAL_}, {"Falta ciencia", ORO_}, {"Bloqueada", APAGADO}}, {{"Completo", TURQ_}, {"Queda repetirlo", ORO_}, {"Por hacer", APAGADO}, {NULL, 0}}}; x = 940; for (int i = 3; i >= 0; i--) if (le[tab][i].s) { x -= texto(T_PEQ, x, 54, GRIS_, DER, "%s", le[tab][i].s) + 16; rect(x, 60, 10, 10, le[tab][i].c); x -= 18; }
    if (!tab) {
        int a = sel, t2 = 0; if (en.rep & B_DER) sel = vecino(sel, 1, 0); else if (en.rep & B_IZQ) sel = vecino(sel, -1, 0); else if (en.rep & B_ABA) sel = vecino(sel, 0, 1); else if (en.rep & B_ARR) sel = vecino(sel, 0, -1);
        for (int i = 0; i < NTEC; i++) { float u, v; sitio(i, &u, &v); if (tocado(u, v, NW, NH)) { t2 = sel == i; sel = i; break; } }
        if (sel != a) sonido(SO_MOVER);
        arbol_dib(sel); ficha_tec(sel); pie("{X} Investigar    {C} Al hangar");
        if (en.nue & B_CRUZ || t2) { int e = tec_disponible(sel); if (e == 1 && con_ciencia(sel)) { sonido(SO_ACEPTAR); pregunta(D_INVESTIGA, TURQ_, tecs[sel].nombre, fmt("Cuesta %d de ciencia. Te quedarán %.1f.", tecs[sel].coste, fmaxf(0, pa.ciencia - tecs[sel].coste)), 0, "Investigar", "Ahora no", NULL); }
            else { sonido(SO_NO); if (e == 2) aviso(TURQ_, "Ya está investigada"); else if (e == 1) aviso(ORO_, "Faltan %.1f de ciencia. Haz experimentos y tráelos a casa", tecs[sel].coste - pa.ciencia); else aviso(ORO_, "Primero hay que investigar lo que va delante"); } }
        else if (en.nue & B_CUAD) { sonido(SO_ACEPTAR); ir_a(PT_HANGAR); }
    } else { archivo(); pie("{C} {T} Cambiar de mundo"); }
    if (en.nue & B_CIRC) { sonido(SO_VOLVER); ir_a(pantalla_antes==PT_OPERACIONES?PT_OPERACIONES:pantalla_antes==PT_PROGRAMA?PT_PROGRAMA:PT_BASE); }
    en = e0;
    if (fiesta >= 0) {
        tf += dt; float k = suave(0, .35f, tf); d2_fin(); rect(0, 0, ANCHO, ALTO, conalfa(0xfa100804u, k)); for (int i = 0; i < 3; i++) { float r = (tf - i * .16f) * 520; if (r > 0 && r < 620) arco(480, 210, r, r + 5, 0, 6.2832f, conalfa(i & 1 ? CORAL_ : TURQ_, 1 - r / 620)); }
        if (tf < 1.6f) for (int i = 0; i < 26; i++) { float an = i * 2.399f, r = (60 + i * 7 % 150) * sqrtf(tf) * 2.2f; disco(480 + cosf(an) * r * 1.5f, 200 + sinf(an) * r + tf * tf * 26, 3.5f, conalfa(i % 3 == 0 ? ORO_ : i % 3 == 1 ? CORAL_ : TURQ_, 1.6f - tf)); }
        int o[10], n = piezas_de(fiesta, o); texto(T_NOR, 480, 112, conalfa(TURQ_, k), CEN, "Investigación terminada"); texto(T_TIT, 480, 142, conalfa(CREMA_, k), CEN, "%s", tecs[fiesta].nombre);
        if (tf > .25f) { if (n) texto(T_NOR, 480, 196, GRIS_, CEN, "%s", n == 1 ? "Pieza nueva en el hangar" : "Piezas nuevas en el hangar"); fila_piezas(fiesta, 130, 240, 700, 124, 1); }
        texto(T_NOR, 480, 430, CREMA_, CEN, "{X} Seguir    {C} Construir en el hangar"); if (tf > .4f && (en.nue & (B_CRUZ | B_CIRC | B_CUAD) || en.toque_nuevo)) { if (en.nue & B_CUAD) ir_a(PT_HANGAR); sonido(SO_ACEPTAR); fiesta = -1; int t = tec_barata(); if (t >= 0) sel = t; }
        real_.nue = real_.rep = 0; real_.toque_nuevo = 0;
    }
    if (dialogo(dt) == D_INVESTIGA * 4) { if (investigar(sel)) { fiesta = sel; tf = 0; sonido(SO_INVESTIGA); guarda(0); } else sonido(SO_NO); }
}

/* --- contratos --- */
static const char *consejo(const Contrato *c)
{
    const Cuerpo *k = &cuerpos[c->cuerpo];
    switch (c->tipo) {
    case CT_ALTURA: return "Vale un vuelo recto hacia arriba. Prepara también la bajada.";
    case CT_VELOCIDAD: return "Acelera pronto, mientras aún haya aire. Vigila el calor.";
    case CT_ESPACIO: return fmt("El aire se acaba a %.0f km de altura.", k->atm / 1000);
    case CT_ORBITA: return fmt("La órbita entera debe quedar por encima de %.0f km.", (k->atm > 0 ? k->atm : 5000) / 1000);
    case CT_REGRESAR: return fmt("Pasa de %.0f km con piloto y frena la caída con paracaídas. Se cobra al recuperar la nave.", k->atm / 1000);
    case CT_VOLVER: return "Se cobra al recuperar la nave en casa. Guarda combustible para el regreso.";
    case CT_PASAR: return c->cuerpo == LUMBRE ? "Acelera en órbita hasta que la trayectoria deje de cerrarse." : fmt("Basta con entrar en su zona de influencia: %s a la redonda.", km(k->soi));
    case CT_POSAR: return k->atm > 0 ? "Frena en el aire y llega despacio al suelo." : "Sin aire no sirven los paracaídas: frena con el motor y usa patas.";
    case CT_SATELITE: return "Sin tripulación y con el motor parado. La órbita entera debe caber entre esas alturas.";
    case CT_CIENCIA: return "Haz allí cualquier experimento. Tráelo a casa o envíalo con una antena.";
    }
    return "";
}
/* Pasos del encargo, con lo que ya haya adelantado alguna nave de la flota. */
static int pasos(const Contrato *c, const char **s, int *ok)
{
    const char *k = cuerpos[c->cuerpo].nombre, *quien = NULL; int bit = c->tipo == CT_REGRESAR ? BRISA : c->cuerpo == BRISA ? 8 + BRISA : 16 + c->cuerpo; ok[0] = ok[1] = 0;
    if (c->tipo == CT_CIENCIA) { s[0] = "Hacer un experimento allí"; s[1] = "Traerlo o enviarlo"; for (int i = 0; i < NFLOTA; i++) if (pa.flota[i].usada) for (int j = 0; j < pa.flota[i].nexp; j++) if (pa.flota[i].dat[j].cuerpo == c->cuerpo && pa.flota[i].dat[j].sit == c->a) quien = pa.flota[i].nombre; if (quien) s[0] = fmt("Experimento hecho (%s)", quien); ok[1] = c->b > 0; ok[0] = quien || ok[1]; return 2; }
    if (c->tipo != CT_REGRESAR && c->tipo != CT_VOLVER) { return 0; }
    for (int i = 0; i < NFLOTA; i++) if (pa.flota[i].usada && pa.flota[i].hitos >> bit & 1 && (c->tipo != CT_REGRESAR || pa.flota[i].tripu)) quien = pa.flota[i].nombre;
    s[0] = c->tipo == CT_REGRESAR ? "Llegar al espacio con piloto" : c->cuerpo == BRISA ? fmt("Entrar en órbita de %s", k) : fmt("Posarse en %s", k); if (quien) s[0] = fmt("%s (%s)", s[0], quien);
    s[1] = "Recuperar la nave en casa"; ok[0] = quien != NULL; return 2;
}
void contratos_cuadro(float dt)
{
    static int sel; int o[NCON], nh, n = ordena_con(o, &nh); if (pantalla_nueva) { sel = 0; saca_historia(); }
    empieza(); fondo_menu(); barra_agencia("Contratos"); if (sel >= n) sel = n ? n - 1 : 0;
    if (!n) { caja(230, 180, 500, 150, PANEL); texto(T_TIT, 480, 200, CREMA_, CEN, "Sin contratos"); texto(T_NOR, 480, 246, GRIS_, CEN, "%s", pa.libre ? "En el modo libre vuelas por gusto." : "Vuela y aparecerán encargos nuevos."); texto(T_NOR, 480, 284, CREMA_, CEN, "{X} Al hangar"); }
    else {
        sel = menu_mover(sel, n); const float X = 16, W = 560; float y = 52; int h = 0; for (int i = 0; i < nhistoria; i++) h += pa.hechos[i] != 0;
        for (int i = 0; i < n; i++) {
            const Contrato *c = &pa.con[o[i]]; if (i == 0 || i == nh) { int ho = i < nh; if (i) y += 6; texto(T_PEQ, X + 2, y + 2, ho ? CORAL_ : ORO_, IZQ, "%s", ho ? "Historia de la agencia" : "Encargos"); if (ho) texto(T_PEQ, X + W, y + 2, GRIS_, DER, "%d de %d hitos", h, nhistoria); y += 25; }
            int s = i == sel; rect(X, y, W, 30, s ? CORAL_ : 0xd0281a12u); rect(X, y, 4, 30, c->hito ? CORAL_ : ORO_); float w = texto(T_PEQ, X + W - 10, y + 5, s ? OSCURO : ORO_, DER, "%s", fon(c->pago)); texto(T_PEQ, X + 14, y + 5, s ? OSCURO : CREMA_, IZQ, "%s", corta(T_PEQ, enc(c), W - 40 - w)); if (tocado(X, y, W, 30) && i != sel) { sel = i; sonido(SO_MOVER); } y += 32; }
        const Contrato *c = &pa.con[o[sel]]; const float px = 592, pw = 352, iz = px + 18, an = pw - 36; caja(px, 56, pw, 376, PANEL); rect(px, 56, pw, 4, c->hito ? CORAL_ : ORO_); y = 68; float w = texto(T_PEQ, iz, y, c->hito ? CORAL_ : ORO_, IZQ, "%s", c->hito ? "Historia" : "Encargo"); texto(T_PEQ, px + pw - 18, y, GRIS_, DER, "%s", corta(T_PEQ, cuerpos[c->cuerpo].nombre, an - w - 12)); y += 26;
        y += parrafo(T_NOR, iz, y, an, CREMA_, enc(c)) + 6; y += parrafo(T_PEQ, iz, y, an, GRIS_, consejo(c)) + 10;
        rect(iz, y, an, 1, BORDE); y += 7; struct { const char *a, *b; u32 c; } r[3] = {{"Pago", fmt("%s fondos", fon(c->pago)), ORO_}, {"Ciencia", fmt("+%d", c->cien), TURQ_}, {"Fama", fmt("+%d", c->rep), CREMA_}}; for (int i = 0; i < 3; i++) { texto(T_NOR, iz, y, GRIS_, IZQ, "%s", r[i].a); texto(T_NOR, px + pw - 18, y, r[i].c, DER, "%s", r[i].b); y += 27; }
        const char *ps[2]; int ok[2], np = pasos(c, ps, ok); y += 5; if (np) rect(iz, y, an, 1, BORDE); y += 7; for (int i = 0; i < np; i++) { if (ok[i]) visto(iz + 8, y + 11, 7, TURQ_); else marco(iz + 2, y + 5, 12, 12, 2, APAGADO); texto(T_PEQ, iz + 26, y, ok[i] ? TURQ_ : CREMA_, IZQ, "%s", corta(T_PEQ, ps[i], an - 26)); y += 24; }
        if (pa.vuelos < 3) { caja(px, 440, pw, 68, 0xf0281a12u); parrafo(T_PEQ, iz, 453, an, 0xffd0c4b8u, "Se cumplen volando, sin aceptarlos antes. Un mismo vuelo puede cumplir varios."); }
    }
    pie("{X} Al hangar"); if (en.nue & B_CRUZ) { sonido(SO_ACEPTAR); ir_a(PT_HANGAR); } else if (en.nue & B_CIRC) { sonido(SO_VOLVER); ir_a(pantalla_antes==PT_PROGRAMA?PT_PROGRAMA:PT_BASE); } dialogo(dt);
}

/* --- seguimiento --- */
static const double ritmo[] = {0, 10, 60, 600, 3600, 21600, 216000};
static float energia_max(const Nave *v) { return nave_energia(v); }
static double lejos(const Barco *b, int f) { if (f < 0) return clampd(len(b->r) * 2.6, cuerpos[b->cuerpo].radio * 3, 1e11); double d = cuerpos[f].radio * 5; for (int i = 1; i < NCUERPOS; i++) if (cuerpos[i].padre == f && f != LUMBRE) d = fmax(d, cuerpos[i].a * 2.3); return f == LUMBRE ? cuerpos[BRISA].a * 2.7 : d; }
static double cerca_de(const Barco *b) { return b->estado == S_VUELO ? clampd(len(b->r) * 5, cuerpos[b->cuerpo].radio * 5, 1e11) : cuerpos[b->cuerpo].radio * 5; }
/* Giro con el que el cuerpo se ve por su lado iluminado. */
static float lado_claro(int c, float g) { if (c <= LUMBRE) return g; V3 p = cuerpo_abs(c, pa.t); return atan2(-p.y, -p.x) + .7; }
/* Avanza el reloj con toda la flota y se para si a alguna le pasa algo. */
static int avanza(double d)
{
    struct { int u, c, e; } a[NFLOTA]; for (int i = 0; i < NFLOTA; i++) { a[i].u = pa.flota[i].usada; a[i].c = pa.flota[i].cuerpo; a[i].e = pa.flota[i].estado; }
    while (d > 0) {
        double h = fmin(d, 1200); int para = 0; flota_avanza(pa.t, h); pa.t += h; d -= h;
        for (int i = 0; i < NFLOTA; i++) if (a[i].u) { const Barco *b = &pa.flota[i]; if (b->usada && b->cuerpo == a[i].c && b->estado == a[i].e) continue;
            para = 1; if (!b->usada || b->estado == S_PERDIDA) sonido(SO_ALARMA); /* flota_avanza ya dice qué ha pasado */ else { sonido(SO_CONTRATO); if (b->cuerpo != a[i].c) aviso(TURQ_, "\"%s\" entra en la zona de %s", b->nombre, cuerpos[b->cuerpo].nombre); else aviso(TURQ_, "\"%s\" %s", b->nombre, b->estado == S_POSADA ? "ha tocado suelo" : "vuelve a volar"); } }
        if (para) return 1; }
    return 0;
}
void seguimiento_cuadro(float dt)
{
    static int sel, vel, foco, nt, trs; static VistaMapa m; static double dist; static Tramo tr[3]; static float tt; static Barco nadie, copia; static Nave nv; int o[NFLOTA], n = 0;
    if (pantalla_nueva) { vel = 0; trs = -1; sel = 0; memset(&nadie, 0, sizeof nadie); nadie.cuerpo = BRISA; nadie.estado = S_POSADA; nadie.r = v3(cuerpos[BRISA].radio, 0, 0); m.alza = .55f; foco = BRISA; dist = lejos(&nadie, foco); for (int i = NFLOTA - 1; i >= 0; i--) if (pa.flota[i].usada) { foco = pa.flota[i].cuerpo; dist = cerca_de(&pa.flota[i]); } m.foco = foco; m.dist = dist * 2; m.giro = lado_claro(foco, .9f); }
    empieza(); if (dlg.id) vel = 0;
    if (en.nue & B_DER && vel < LEN(ritmo) - 1) { vel++; sonido(SO_MOVER); }
    if (en.nue & B_IZQ && vel > 0) { vel--; sonido(SO_MOVER); }
    if (en.nue & B_START && vel) { vel = 0; sonido(SO_VOLVER); }
    if (vel && avanza(ritmo[vel] * dt)) { vel = 0; trs = -1; }
    for (int i = 0; i < NFLOTA; i++) if (pa.flota[i].usada) o[n++] = i;
    if (sel >= n) sel = n ? n - 1 : 0;
    int a = sel; sel = menu_mover(sel, n);
    for (int i = 0; i < n; i++) if (tocado(16, 88 + i * 26, 262, 26) && i != sel) { sel = i; sonido(SO_MOVER); }
    Barco *b = n ? &pa.flota[o[sel]] : &nadie; if (sel != a) { foco = b->cuerpo; dist = cerca_de(b); }
    int df = !!(en.nue & B_R) - !!(en.nue & B_L); if (df) { foco += df; if (foco >= NCUERPOS) foco = n ? -1 : 0; if (foco < (n ? -1 : 0)) foco = NCUERPOS - 1; dist = lejos(b, foco); sonido(SO_MOVER); }
    if (!n && foco < 0) { foco = BRISA; dist = lejos(b, foco); }
    if (origen(285,45,675,465)) { m.giro -= gesto.dx; m.alza += gesto.dy; }
    m.giro = remainderf(m.giro + en.rx * dt * 2.2f, 6.2831853f); m.alza = clampf(m.alza - en.ry * dt * 1.6f, -1.5f, 1.5f); dist *= exp(en.ly * dt * 2.4 - (en.toque > 1 ? en.pellizco * .006 : 0));
    dist = clampd(dist, foco < 0 ? 4e4 : cuerpos[foco].radio * 1.8, 1.5e11); if (m.foco != foco) { m.foco = foco; m.dist = dist * 1.6; m.giro = lado_claro(foco < 0 ? b->cuerpo : foco, m.giro); } m.dist *= pow(dist / m.dist, fminf(1, dt * 7));
    tt -= dt; if (!n || b->estado != S_VUELO) { nt = 0; trs = -1; } else if (trs != o[sel] || (vel && tt <= 0)) { nt = trayectoria(b->cuerpo, b->r, b->vel, pa.t, tr, 3); trs = o[sel]; tt = .7f; }
    copia = *b; copia.nodo = 0; if (n && copia.estado == S_POSADA) barco_posado(&copia, pa.t);
    escena_mapa(&copia, pa.t, &m, tr, nt, NULL, 0); plat_estado(0, 0, 0); barra_agencia("Seguimiento");

    caja(16, 56, 262, n ? 38 + n * 26 : 104, PANEL); texto(T_PEQ, 30, 62, GRIS_, IZQ, "Flota"); texto(T_PEQ, 264, 62, n == NFLOTA ? ORO_ : GRIS_, DER, "%d de %d", n, NFLOTA);
    if (!n) parrafo(T_PEQ, 30, 92, 234, APAGADO, "Aquí saldrán las naves que dejes en órbita o posadas.");
    for (int i = 0; i < n; i++) { const Barco *q = &pa.flota[o[i]]; float y = 88 + i * 26; int s = i == sel; if (s) rect(20, y, 254, 25, CORAL_); disco(34, y + 12.5f, 4, s ? OSCURO : q->estado == S_POSADA ? ORO_ : TURQ_); float w = texto(T_PEQ, 266, y + 2, s ? OSCURO : GRIS_, DER, "%s", corta(T_PEQ, cuerpos[q->cuerpo].nombre, 90)); texto(T_PEQ, 46, y + 2, s ? OSCURO : CREMA_, IZQ, "%s", corta(T_PEQ, q->nombre, 210 - w)); }
    const float rx = 614; caja(rx, 56, 330, 30, PANEL); texto(T_PEQ, rx + 12, 60, vel ? ORO_ : GRIS_, IZQ, "{<} {>}  %s", vel ? fmt("%s por segundo", vel == 1 ? "10 s" : vel == 2 ? "1 min" : vel == 3 ? "10 min" : vel == 4 ? "1 h" : vel == 5 ? "6 h" : "10 días") : "Tiempo detenido"); for (int i = 1; i < LEN(ritmo); i++) tri2(rx + 224 + i * 14, 64, rx + 224 + i * 14, 78, rx + 235 + i * 14, 71, i <= vel ? ORO_ : 0xff4a382cu);
    int casa = b->estado == S_POSADA && b->cuerpo == BRISA;
    if (n) {
        const float X = 294, Y = 372, W = 650; caja(X, Y, W, 136, PANEL); nv = b->v; if (nv.n) nave_mini(&nv, X + 8, Y + 8, 92, 120, reloj * .5); const float x = X + 112;
        const char *es, *l2 = "", *k = cuerpos[b->cuerpo].nombre; u32 ce = TURQ_; const Cuerpo *cu = &cuerpos[b->cuerpo];
        if (b->estado == S_POSADA) { ce = ORO_; int rampa = b->t0 < 0 && casa; es = rampa ? "En la plataforma" : fmt("Posada en %s", k); if (!rampa) l2 = fmt("Sobre %s", zonas[zona(b->cuerpo, a_fijo(b->cuerpo, norm(copia.r), pa.t))]); else l2 = ""; }
        else { Orbita r = orbita(cu->mu, b->r, b->vel); int cae = r.pe < cu->radio + cu->atm; if (r.e >= 1 || (b->cuerpo != LUMBRE && r.ap > cu->soi)) { es = fmt("Se aleja de %s", k); l2 = fmt("Pe %s", km(r.pe - cu->radio)); } else { es = cae ? fmt("Cae hacia %s", k) : fmt("En órbita de %s", k); l2 = fmt("Ap %s    Pe %s    Vuelta %s", km(r.ap - cu->radio), km(r.pe - cu->radio), dura(r.per)); } if (cae) ce = ROJO_; }
        float w = texto(T_PEQ, X + W - 14, Y + 9, ce, DER, "%s", corta(T_PEQ, es, 240)); texto(T_NOR, x, Y + 6, CREMA_, IZQ, "%s", corta(T_NOR, b->nombre, W - 140 - w)); texto(T_PEQ, x, Y + 34, CREMA_, IZQ, "%s", corta(T_PEQ, l2, W - 126));
        char tp[100] = ""; int np = 0; for (int i = 0; i < 4; i++) if (b->piloto[i] && b->piloto[i] <= NPILOTOS) { size_t q = strlen(tp); snprintf(tp + q, sizeof tp - q, "%s%s", np++ ? ", " : "", pa.pil[b->piloto[i] - 1].nombre); }
        if (np) { texto(T_PEQ, x, Y + 58, GRIS_, IZQ, "Tripulación"); texto(T_PEQ, x + 92, Y + 58, CREMA_, IZQ, "%s", corta(T_PEQ, tp, W - 226)); }
        float em = energia_max(&b->v), ev = em > 0 ? clampf(b->energia / em, 0, 1) : 0; texto(T_PEQ, x, Y + 82, GRIS_, IZQ, "Energía"); barra(x + 92, Y + 88, 130, 10, ev, ev > .25f ? TURQ_ : ROJO_); texto(T_PEQ, x + 232, Y + 82, ev > .25f ? CREMA_ : ROJO_, IZQ, "%.0f %%", ev * 100);
        if (b->nexp) texto(T_PEQ, X + W - 14, Y + 82, TURQ_, DER, "%d experimento%s a bordo", b->nexp, b->nexp > 1 ? "s" : "");
        if (nt > 0 && tr[0].fin != FIN_NADA) { const char *s = tr[0].fin == FIN_ENCUENTRO ? fmt("Llega a %s", cuerpos[tr[0].destino].nombre) : tr[0].fin == FIN_ESCAPE ? fmt("Sale de %s", k) : tr[0].fin == FIN_AIRE ? "Entra en el aire" : "Choca con el suelo"; texto(T_PEQ, x, Y + 106, tr[0].fin >= FIN_IMPACTO ? ROJO_ : ORO_, IZQ, "%s", corta(T_PEQ, fmt("%s dentro de %s", s, dura(fmax(0, tr[0].t1 - pa.t))), W - 126)); }
    }
    const char *mi = corta(T_PEQ, foco < 0 ? "la nave" : cuerpos[foco].nombre, 150); pie(n ? fmt("{X} Pilotar    {C} %s    {L} {R} Centro: %s", casa ? "Recuperar" : "Dar por perdida", mi) : fmt("{X} Al hangar    {L} {R} Centro: %s", mi));
    int tri = 0; for (int i = 0; i < 4; i++) tri += b->piloto[i] != 0;
    if (en.nue & B_CRUZ) { sonido(SO_ACEPTAR); vel = 0; if (n) pilotar_flota(o[sel]); else ir_a(PT_HANGAR); }
    else if ((en.nue&B_CUAD) && n && b->enlace) aviso(ORO_,"Desacopla las naves primero");
    else if (en.nue & B_CUAD && n) { sonido(SO_ACEPTAR); if (casa) pregunta(D_RECUPERA, TURQ_, fmt("Recuperar \"%s\"", b->nombre), "Recibes parte de su valor y toda la ciencia que lleve. La nave deja la flota.", 0, "Recuperar", "Cancelar", NULL); else pregunta(D_PERDER, ROJO_, fmt("Dar por perdida \"%s\"", b->nombre), tri ? fmt("Desaparece de la flota con %d a bordo, que no volver%s. La agencia pierde fama. No se puede deshacer.", tri, tri > 1 ? "án" : "á") : "Desaparece de la flota con todo lo que lleva. No se puede deshacer.", 1, "Darla por perdida", "Cancelar", NULL); }
    else if (en.nue & B_CIRC) { sonido(SO_VOLVER); ir_a(PT_BASE); }
    int r = dialogo(dt); if (n && r == D_RECUPERA * 4) { recuperar(b, pa.t); trs = -1; ir_a(PT_INFORME); }
    if (n && r == D_PERDER * 4) { perder(b); trs = -1; guarda(0); if (tri) ir_a(PT_INFORME); else aviso(ORO_, "\"%s\" ya no figura en la flota", b->nombre); }
}

/* --- informe --- */
void informe_cuadro(float dt)
{
    static float t; static int sel, ult, viene; static const char *bo[3] = {"Volver al hangar", "Centro espacial", "Seguimiento"}; static const int ir[3] = {PT_HANGAR, PT_BASE, PT_SEGUIMIENTO};
    if (pantalla_nueva) { t = 0; sel = 0; ult = 0; viene = pantalla_antes == PT_SEGUIMIENTO; guarda(0); }
    empieza(); t += dt; int nb = viene ? 3 : 2, n = informe.n < 0 ? 0 : informe.n > LEN(informe.linea) ? LEN(informe.linea) : informe.n, perdida = n > 0 && !strncmp(informe.linea[0], "Se ha perdido", 13);
    escena_planeta(BRISA, 0, .3f + reloj * .012, 3.4f, 0); plat_estado(0, 0, 0); rect(0, 0, ANCHO, ALTO, 0x90100804u); barra_agencia("Informe de misión");
    const float X = 60, W = 840, Y = 58, H = 448; caja(X, Y, W, H, PANEL); rect(X, Y, W, 4, perdida ? ROJO_ : TURQ_); texto(T_TIT, X + 28, Y + 14, perdida ? ROJO_ : CREMA_, IZQ, "%s", perdida ? "Nave perdida" : "De vuelta en casa");
    int f = n > 8 ? T_PEQ : T_NOR; float al = n > 8 ? 22 : 32, y = Y + 58; for (int i = 0; i < n; i++, y += al) { float a = suave(i * .16f, i * .16f + .25f, t); if (a <= 0) break; const char *s = informe.linea[i]; int c = !strncmp(s, "Contrato", 8); if (c) visto(X + 36, y + al / 2 - 2, 7, conalfa(ORO_, a)); else disco(X + 36, y + al / 2 - 2, 3, conalfa(GRIS_, a)); texto(f, X + 54, y, conalfa(c ? ORO_ : CREMA_, a), IZQ, "%s", corta(f, s, W - 84)); }
    if (!n) texto(T_NOR, X + 28, y, GRIS_, IZQ, "Sin novedades.");
    float t0 = fminf(n * .16f + .2f, 1.6f), k = suave(t0, t0 + 1.4f, t), yb = Y + 326; struct { const char *s; double v; u32 c; } c[3] = {{"Fondos", informe.fondos, ORO_}, {"Ciencia", informe.ciencia, TURQ_}, {"Fama", informe.fama, CREMA_}};
    for (int i = 0; i < 3; i++) { float w = (W - 56 - 24) / 3, x = X + 28 + i * (w + 12); double v = c[i].v * k; const char *s = pa.libre && !i ? "Gratis" : i == 1 ? (c[i].v == 0 ? "0" : fmt("%+.1f", v)) : fmt("%s%s", c[i].v > 0 ? "+" : "", fon(v)); rect(x, yb, w, 58, 0xff20150eu); float l = texto(T_NOR, x + 14, yb + 16, GRIS_, IZQ, "%s", c[i].s); int g = ancho_texto(T_TIT, s) > w - 40 - l ? T_NOR : T_TIT; texto(g, x + w - 14, yb + (g == T_TIT ? 11 : 16), c[i].v < 0 ? ROJO_ : c[i].c, DER, "%s", s); }
    int paso = (int)(k * 14); if (paso > ult) { ult = paso; if (informe.fondos != 0 || informe.ciencia != 0 || informe.fama != 0) sonido(paso == 14 ? (perdida ? SO_VOLVER : SO_CONTRATO) : SO_MOVER); }
    int a = sel, x = en.nue & B_CRUZ; if (en.rep & B_DER) sel = (sel + 1) % nb; if (en.rep & B_IZQ) sel = (sel + nb - 1) % nb; if (a != sel) sonido(SO_MOVER);
    for (int i = 0; i < nb; i++) { float w = (W - 56 - 12 * (nb - 1)) / nb; if (fila(X + 28 + i * (w + 12), Y + H - 52, w, 38, bo[i], NULL, 0, i == sel, 1)) { sel = i; x = 1; } }

    if (x) { if (k < 1) t = t0 + 5; else { sonido(SO_ACEPTAR); ir_a(ir[sel]); } } else if (en.nue & B_CIRC) { sonido(SO_VOLVER); ir_a(PT_BASE); }
    dialogo(dt);
}

/* --- controles --- */
typedef struct { const char *b, *s; } Tecla;
static const Tecla t_vuelo[] = {{"{A}", "Cabeceo y guiñada"}, {"{<} {>}", "Alabeo: girar sobre el eje"}, {"{R}", "Más potencia. Dos veces: toda"}, {"{L}", "Menos potencia. Dos veces: corta"}, {"{X}", "Siguiente etapa"}, {"{C}", "SAS. Mantén y elige con {A}. {L} objetivo, {R} referencia"}, {"{O}", "Acciones: ciencia, patas, paneles…"}, {"{T}", "Mapa"}, {"{^} {v}", "Velocidad del tiempo"}, {"{B}", "Girar la cámara"}, {"{E}", "Zoom. Mantén para ver datos"}, {"{S}", "Pausa"}};
static const Tecla t_mapa[] = {{"{C}", "Editar nodo. También puedes tocar la órbita"}, {"{X}", "Avanzar el tiempo hasta un punto"}, {"{^} {v}", "Velocidad del tiempo"}, {"{L} {R}", "Cambiar lo que hay en el centro"}, {"{A}", "Acercar y alejar"}, {"{B}", "Girar el mapa"}, {"{T}", "Volver a la nave"}, {"{S}", "Pausa"}, {"{E}", "En edición, circularizar"}, {"{<} {>}", "Ajustar eje. {L} fino y {R} grueso"}};
static const Tecla t_hangar[] = {{"{+}", "Elegir en el catálogo. Con una pieza: otro hueco, girar"}, {"{A}", "Mover el cursor o la pieza"}, {"{X}", "Coger y poner"}, {"{T}", "Opciones. Con una pieza: poner y repetir"}, {"{C}", "Quitar"}, {"{L} {R}", "Simetría. Sin pieza: deshacer y rehacer"}, {"{B}", "Girar la cámara"}, {"{E}", "Ajuste fino. Sin pieza: zoom"}, {"{S}", "Lanzar"}, {"{O}", "Cancelar o volver"}};
void controles_cuadro(float dt)
{
    enum { PG = 6 }; static const char *ti[PG] = {"Vuelo", "Mapa", "Hangar", "Llegar a órbita", "Volver a casa", "Ajustes"}; static const struct { const Tecla *t; int n; } pt[3] = {{t_vuelo, LEN(t_vuelo)}, {t_mapa, LEN(t_mapa)}, {t_hangar, LEN(t_hangar)}}; static int p, vuelve;
    if (pantalla_nueva) { p = 0; vuelve = pantalla_antes == PT_CONTROLES ? PT_TITULO : pantalla_antes; }
    empieza(); int a = p; if (en.rep & (B_R | (p == 5 ? 0 : B_DER))) p = (p + 1) % PG; else if (en.rep & (B_L | (p == 5 ? 0 : B_IZQ))) p = (p + PG - 1) % PG;
    fondo_menu(); rect(0, 0, ANCHO, 44, PANEL); rect(0, 43, ANCHO, 1, BORDE); texto(T_TIT, 16, 5, CREMA_, IZQ, "Ajustes y controles");
    float x = 16; x += texto(T_NOR, x, 60, GRIS_, IZQ, "{L}") + 8; for (int i = 0; i < PG; i++) { float w = ancho_texto(T_NOR, ti[i]) + 32; rect(x, 57, w, 34, i == p ? CORAL_ : 0xd0281a12u); texto(T_NOR, x + 16, 60, i == p ? OSCURO : CREMA_, IZQ, "%s", ti[i]); if (tocado(x, 57, w, 34)) p = i; x += w + 5; } texto(T_NOR, x + 4, 60, GRIS_, IZQ, "{R}"); if (a != p) sonido(SO_MOVER);
    caja(16, 102, 928, 402, PANEL);
    if (p == 5) { if (p != a) en.rep = 0; ajustes_panel(); }
    else if (p < 3) { int n = pt[p].n, m = (n + 1) / 2; for (int i = 0; i < n; i++) { float cx = i < m ? 36 : 488, y = 122 + (i % m) * 61; rect(cx, y, 436, 50, 0x30000000u); texto(T_NOR, cx + 58, y + 11, CREMA_, CEN, "%s", pt[p].t[i].b); int l = lineas(T_NOR, pt[p].t[i].s, 308); parrafo(l > 1 ? T_PEQ : T_NOR, cx + 120, y + (l > 1 ? 14 : 11), 312, 0xffe0d4c8u, pt[p].t[i].s); } }
    else {
        double at = cuerpos[BRISA].atm / 1000; const char *s[6];
        if (p == 3) { s[0] = "Sube recto con toda la potencia hasta unos 100 m/s."; s[1] = fmt("Inclina poco a poco hacia el este (90°): a 45° cuando pases de %.0f km.", at * .2); s[2] = "Sigue tumbando la nave y suelta cada etapa vacía con {X}. Mira el mapa con {T}."; s[3] = fmt("Cuando el punto más alto (Ap) pase de %.0f km, apaga el motor.", at + 20); s[4] = "Espera a llegar al Ap y enciende en progrado, el sentido de la marcha."; s[5] = fmt("Cuando el punto más bajo (Pe) también pase de %.0f km, estás en órbita.", at); }
        else { s[0] = "Pon el SAS en retrógrado: la nave mira hacia atrás y el motor frena."; s[1] = fmt("Frena en órbita hasta que el Pe baje a unos %.0f km.", at * .5); s[2] = "Suelta todo menos la cápsula y su escudo térmico."; s[3] = "Entra con el escudo por delante. El aire hace el resto."; s[4] = "Abre el paracaídas por debajo de 400 m/s."; s[5] = "Ya en el suelo, recupera la nave: cobras piezas, ciencia y contratos."; }
        for (int i = 0; i < 6; i++) { float y = 116 + i * 64; disco(58, y + 26, 18, CORAL_); texto(T_NOR, 58, y + 12, OSCURO, CEN, "%d", i + 1); if (i < 5) rect(57, y + 49, 2, 18, 0xff6a5648u); int l = lineas(T_NOR, s[i], 830); parrafo(T_NOR, 92, y + (l > 1 ? 0 : 12), 830, CREMA_, s[i]); }
    }
 if (en.nue & (B_CIRC | (p == 5 ? 0 : B_CRUZ) | B_START)) { sonido(SO_VOLVER); ir_a(vuelve); } dialogo(dt);
}
