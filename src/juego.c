#include "nexo.h"
#include "operaciones.h"
/* Arranque, cambio de pantallas y piezas comunes de la interfaz. */
#include "juego.h"
#include <stdarg.h>
int juego_salir, pantalla_antes = PT_TITULO, pantalla_nueva = 1; double reloj; /* pantalla_nueva: primer cuadro de la pantalla */
int pantalla = PT_TITULO; static int sigue = -1; static float fundido = 1;
static struct { char s[200]; u32 c; float t; } av[4];
void ir_a(int p) { if (sigue < 0) sigue = p; }
void aviso(u32 c, const char *f, ...) { char s[200]; va_list a; va_start(a, f); vsnprintf(s, sizeof s, f, a); va_end(a); for (int i = 0; i < 4; i++) if (av[i].t > 0 && !strcmp(av[i].s, s)) { av[i].t = 4.5f; return; } memmove(&av[1], &av[0], sizeof av[0] * 3); snprintf(av[0].s, sizeof av[0].s, "%s", s); av[0].c = c; av[0].t = 4.5f; }
void avisos_fuera(void) { for (int i = 0; i < 4; i++) av[i].t = 0; }
void avisos_dib(float y) { for (int i = 3; i >= 0; i--) if (av[i].t > 0) { float a = clampf(av[i].t * 2, 0, 1), w = ancho_texto(T_NOR, av[i].s) + 36; int f = T_NOR; if (w > 920) { f = T_PEQ; w = fminf(ancho_texto(f, av[i].s) + 36, 940); } rect(ANCHO / 2 - w / 2, y, w, 32, conalfa(0xff2e1f16u, a)); rect(ANCHO / 2 - w / 2, y, 4, 32, conalfa(av[i].c, a)); texto(f, ANCHO / 2, y + (f == T_NOR ? 3 : 6), conalfa(CREMA_, a), CEN, "%s", av[i].s); y += 36; } }
void dinero(char *s, int n, double v)
{
    char b[32]; if (!isfinite(v)) { snprintf(s, n, "-"); return; }
    int k = snprintf(b, sizeof b, "%.0f", fmin(floor(fabs(v)), 1e18)), j = 0; if (v <= -1 && n > 1) s[j++] = '-';
    for (int i = 0; i < k && j < n - 1; i++) { if (i && (k - i) % 3 == 0 && j < n - 2) s[j++] = ' '; s[j++] = b[i]; }
    s[j] = 0;
}
void fecha(char *s, int n, double t) { double d = cuerpos[BRISA].dia; long k = (long)(t / d); double r = t - k * d; snprintf(s, n, "Día %ld, %02d:%02d", k + 1, (int)(r / 3600), (int)fmod(r / 60, 60)); }
void duracion(char *s, int n, double t)
{
    double d = cuerpos[BRISA].dia; if (!isfinite(t)) { snprintf(s, n, "-"); return; } t = fabs(t);
    if (t < 60) snprintf(s, n, "%.0f s", t); else if (t < 3600) snprintf(s, n, "%d min %02d s", (int)(t / 60), (int)fmod(t, 60)); else if (t < d) snprintf(s, n, "%d h %02d min", (int)(t / 3600), (int)fmod(t / 60, 60)); else snprintf(s, n, "%d d %d h", (int)(t / d), (int)(fmod(t, d) / 3600));
}
void panel(float x, float y, float w, float h) { rect(x, y, w, h, PANEL); marco(x, y, w, h, 1, 0x50b5a698u); }
void barra_agencia(const char *ti)
{
    char a[32], b[40]; rect(0, 0, ANCHO, 44, PANEL); rect(0, 43, ANCHO, 1, 0x50b5a698u); texto(T_TIT, 16, 5, CREMA_, IZQ, "%s", ti); fecha(b, sizeof b, pa.t); float x = ANCHO - 16; x -= texto(T_NOR, x, 9, GRIS_, DER, "%s", b) + 26;
    if (pa.libre) { texto(T_NOR, x, 9, TURQ_, DER, "Modo libre"); return; }
    x -= texto(T_NOR, x, 9, CREMA_, DER, "Fama %d", pa.fama) + 24; x -= texto(T_NOR, x, 9, TURQ_, DER, "Ciencia %.1f", pa.ciencia) + 24;
    double f = fabs(pa.fondos); int e = f >= 1e12 ? 2 : f >= 1e8; dinero(a, sizeof a, pa.fondos / (e == 2 ? 1e12 : e ? 1e6 : 1)); texto(T_NOR, x, 9, pa.fondos < 0 ? ROJO_ : ORO_, DER, "Fondos %s%s", a, e == 2 ? " bill." : e ? " M" : "");
}
void pie(const char *s) { if (!s[0]) return; pie_activo(s); rect(0, ALTO - 30, ANCHO, 30, PANEL); texto(T_PEQ, 16, ALTO - 26, GRIS_, IZQ, "%s", s); }
void opcion(float x, float y, float w, const char *s, int sel, int ac) { rect(x, y, w, 36, sel ? CORAL_ : 0xb032211au); texto(T_NOR, x + 14, y + 5, sel ? 0xff1a1008u : ac ? CREMA_ : 0xff7a6c60u, IZQ, "%s", s); }
int menu_mover(int s, int n) { if (n < 1) return 0; int a = s; if (en.rep & B_ABA) s = (s + 1) % n; if (en.rep & B_ARR) s = (s + n - 1) % n; if (s != a) sonido(SO_MOVER); return s; }
int tocado(float x, float y, float w, float h) { return en.toque_nuevo && en.tx >= x && en.tx < x + w && en.ty >= y && en.ty < y + h; }

void juego_iniciar(void) { ajustes_leer(); mundo_iniciar(); dib_iniciar(); escena_iniciar(); partida_nueva(0); pa.vuelos = 0; }
void juego_cuadro(float dt)
{
    reloj += dt; for (int i = 0; i < 4; i++) av[i].t -= dt;
    Entrada original = en;
    gesto_leer(sigue >= 0 || pantalla_nueva);
    en.rx *= pref.camara * .01f;
    en.ry *= pref.camara * .01f * (pref.invertir ? -1 : 1);
    if (sigue >= 0) { fundido += dt * 5; en.nue = en.rep = 0; en.toque_nuevo = 0; if (fundido >= 1) { pantalla_antes = pantalla; pantalla = sigue; sigue = -1; fundido = 1; pantalla_nueva = 1; if (pantalla == PT_HANGAR) hangar_entrar(); } } else fundido = fmaxf(0, fundido - dt * 3.5f);
    int tema=pantalla==PT_OPERACIONES?3:1;
    if (pantalla==PT_VUELO) {
        double h=len(act.r)-cuerpos[act.cuerpo].radio;
        tema=op_en_curso() || op_remoto()?3:
             act.cuerpo!=BRISA && h<12000?5:
             act.estado==S_VUELO && h<cuerpos[act.cuerpo].atm && dot(act.r,act.vel)<0 && len(barco_vsup(&act))>600?4:2;
    }
    audio_musica(tema); if (pantalla != PT_VUELO) audio_vuelo(0, 1, 0, 0);
    switch (pantalla) {
    case PT_TITULO: titulo_cuadro(dt); break; case PT_BASE: base_cuadro(dt); break; case PT_HANGAR: hangar_cuadro(dt); break; case PT_INVESTIGA: investiga_cuadro(dt); break; case PT_CONTRATOS: contratos_cuadro(dt); break;
    case PT_FAROS: faros_cuadro(); break;
    case PT_PROGRAMA: programa_cuadro(); break;
    case PT_OPERACIONES: op_cuadro(dt); break; case PT_SEGUIMIENTO: seguimiento_cuadro(dt); break; case PT_VUELO: vuelo_cuadro(dt); break; case PT_INFORME: informe_cuadro(dt); break; default: controles_cuadro(dt); }
    pantalla_nueva = 0;
    en = original;
    if (pantalla != PT_VUELO) avisos_dib(52);
    if (fundido > 0) rect(0, 0, ANCHO, ALTO, conalfa(0xff000000u, fundido));
    d2_fin();
}
