#include "nexo.h"
#include "encuentro.h"
#include "destinos.h"
#include "cita.h"
#include "ruta.h"
#include "zona.h"
#include "avion.h"
#include "escolta.h"
#include "operaciones.h"
#include "exterior.h"
/* La pantalla de vuelo: pilotaje, tiempo, instrumentos, mapa y final de cada misión. */
#include "juego.h"
Barco act; int en_vuelo;

/* --- estado de la pantalla; nada de esto se guarda --- */
static const int niveles[] = {1, 2, 3, 4, 10, 50, 100, 1000, 10000, 100000};
enum { FISICOS = 3, NNIV = LEN(niveles), NTR = 4 };
enum { M_NO, M_ACCIONES, M_PAUSA, M_PERDIDA, M_TIEMPO, M_ATRAS, M_GUIA, M_GRUPOS, M_DESTINOS, M_ZONA };
static Partida antes; static int antes_ok; static Plano plano_antes;      /* para volver a la rampa sin ganar ni perder */
static int nivel, menu, msel, mapa, edita, esel, listado, lsel, primero, suelta_x, pide;
static double meta; static const char *meta_que;                          /* "ir hasta": instante al que se acelera */
static float t_etapa, t_pide, t_r, t_l, t_alarma, t_contrato, t_cad, t_tray, t_perdida, t_modo, t_rep;
static Vista vista; static float zoomf, tamano; static VistaMapa vmapa;
static Tramo tr[NTR], tn[NTR]; static int nt, nn, sucio, solapa;
static int nodo_ej, soltado; static V3 nodo_r; static double nodo_tq, nodo_min;
static Etapa et[8]; static int net; static float comb_f, calor, dvt, twr_f;
static char causa[120]; static double altmax, vmax; static int zona_v, sit_v, orbital;
static int consejo; static float t_consejo;

static double techo(int c) { return cuerpos[c].atm > 0 ? cuerpos[c].atm : 6000; }
static double alt_mar(void) { return len(act.r) - cuerpos[act.cuerpo].radio; }
static V3 eje_nave(void) { return qrot(act.q, v3(0, 0, 1)); }
static int tripulada(const Barco *b) { return nave_tripu(&b->v); }
/* Algún motor de combustible sólido entre los que tiran o, si aún no tira nada, entre los que se van a encender. */
static int con_solido(void) { int s = siguiente_etapa(&act.v), r = 0; for (int f = 0; f < 2 && !r; f++) for (int i = 0; i < act.v.n; i++) if (piezas[act.v.h[i].p].empuje > 0 && es_motor_activo(&act.v, i) && (f ? act.v.h[i].eta[0] == s : motor_tira(&act.v, i))) r |= piezas[act.v.h[i].p].marcas & F_SOLIDO ? 2 : 1; return r; } /* 1: líquidos, 2: sólidos */
static int lleva(int marca)
{
    return nave_marca(&act.v, marca);

}
static int para_cerrado(void)
{
    for (int i = 0; i < act.v.n; i++) if (piezas[act.v.h[i].p].marcas & F_PARA && !(act.v.h[i].est & (E_ABIERTO | E_ROTO))) return 1;
    return 0;
}
static float capacidad(void) { return nave_energia(&act.v); }
/* Con mucha presión y velocidad el aire rasga el paracaídas; se avisa con margen. */
static int para_arriesga(void) { double v = len(barco_vsup(&act)); return cuerpos[act.cuerpo].atm > 0 && ((v > PARA_V * .9 && act.qdin > PARA_Q * .8) || v > 700 || alt_mar() > cuerpos[act.cuerpo].atm); }
static int viva(void) { return act.energia > 0.01f || tripulada(&act); }
static void crono(char *s, int n, double t)
{
    double d = cuerpos[BRISA].dia; t = fabs(t); int k = t >= d ? snprintf(s, n, "%.0f d ", floor(t / d)) : 0, x = (int)fmod(t, d); snprintf(s + k, n - k, "%02d:%02d:%02d", x / 3600, x / 60 % 60, x % 60);
}
static void metros(char *s, int n, double m)
{
    double a = fabs(m); char b[32]; if (!isfinite(m)) { snprintf(s, n, "–"); return; }
    if (a < 1e4) { dinero(b, sizeof b, m); snprintf(s, n, "%s m", b); } else if (a < 1e6) snprintf(s, n, "%.*f km", a < 1e5 ? 2 : 1, m / 1000); else { dinero(b, sizeof b, m / 1000); snprintf(s, n, "%s km", b); }
}
static double t_ap(const Orbita *o) { if (!isfinite(o->per)) return INFINITY; double a = o->tpe - o->per / 2; return a < 0 ? a + o->per : a; }
/* Segundos hasta cruzar el radio R bajando; -1 si no lo cruza. */
static double t_radio(const Orbita *o, double R)
{
    if (o->pe >= R || o->ap <= R || o->e < 1e-9) return -1;
    double nu = acos(clampd((o->pe * (1 + o->e) / R - 1) / o->e, -1, 1)), t = -orbita_tiempo(o, nu) - orbita_tiempo(o, o->nu);
    if (t < 0) { if (!isfinite(o->per)) return -1; t += o->per; }
    return t;
}
static double t_quemado(double dv)
{
    double s = 0, ve = 3100; for (int i = 0; i < net && dv > 0; i++) { double d = et[i].dv; s += dv >= d ? et[i].t : et[i].t * (1 - exp(-dv / ve)) / (1 - exp(-d / ve)); dv -= d; }
    return s;
}

/* --- flota: las naves que no se pilotan siguen su órbita --- */
static int sin_encuentros(int c, const Orbita *o)
{
    if (o->e >= 1 || o->ap >= cuerpos[c].soi) return 0;
    for (int i = 1; i < NCUERPOS; i++) if (cuerpos[i].padre == c && o->ap > cuerpos[i].a - cuerpos[i].soi * 1.01 && o->pe < cuerpos[i].a + cuerpos[i].soi * 1.01) return 0;
    return 1;
}
void flota_avanza(double t0, double dt)
{
    if (dt <= 0) return;
    for (int i = 0; i < NFLOTA; i++) {
        Barco *b = &pa.flota[i]; if (!b->usada) continue;
        if (b->estado != S_VUELO) { barco_posado(b, t0 + dt); continue; }
        double hecho = 0; int cae = 0;
        for (int k = 0; k < 20000 && hecho < dt && !cae; k++) {
            const Cuerpo *c = &cuerpos[b->cuerpo]; Orbita o = orbita(c->mu, b->r, b->vel); double h = dt - hecho, R;
            if (!(o.pe > c->radio + c->atm && sin_encuentros(b->cuerpo, &o))) h = fmin(h, fmax(0.05, 0.04 * len(b->r) / fmax(len(b->vel), 1)));
            kepler(c->mu, b->r, b->vel, h, &b->r, &b->vel); hecho += h;
            if (cambiar_soi(&b->cuerpo, &b->r, &b->vel, t0 + hecho)) { if (b->sas > SAS_FIJO) b->sas = SAS_FIJO; b->qsas = b->q; }
            c = &cuerpos[b->cuerpo]; R = len(b->r) - c->radio; cae = c->atm > 0 ? R < c->atm * 0.97 : R < 9000 && R < suelo(b->cuerpo, a_fijo(b->cuerpo, norm(b->r), t0 + hecho));
        }
        if (cae) { Informe inf = informe; char s[32]; snprintf(s, sizeof s, "%s", b->nombre); int c = b->cuerpo; b->estado = S_PERDIDA; perder(b); informe = inf; aviso(ROJO_, "%s ha caído en %s", s, cuerpos[c].nombre); }
    }
    nexo_flota(); faros_avanzar(dt);
}

/* --- trayectoria prevista: cara, solo se rehace cuando la órbita cambia --- */
static void nodo_quita(void) { act.nodo = act.nodo_inic = nodo_ej = nn = edita = 0; }
static void recalcula(void)
{
    sucio = 0; t_tray = 0; nt = nn = solapa = 0; if (act.estado != S_VUELO || act.v.n < 1) { if (act.nodo) nodo_quita(); return; }
    nt = trayectoria(act.cuerpo, act.r, act.vel, pa.t, tr, NTR); solapa = !sin_encuentros(act.cuerpo, &tr[0].o);
    if (!act.nodo) return;
    int k = 0; while (k < nt - 1 && act.nodo_t > tr[k].t1) k++;
    int c = tr[k].cuerpo; V3 r, v; kepler(cuerpos[c].mu, tr[k].r, tr[k].v, act.nodo_t - tr[k].t0, &r, &v);
    V3 p = norm(v), n = norm(cross(r, v)), ra = cross(p, n), dv = add(add(mul(p, act.nodo_dv.x), mul(n, act.nodo_dv.y)), mul(ra, act.nodo_dv.z));
    nodo_r = k ? add(r, sub(cuerpo_abs(c, cuerpos[c].padre == tr[0].cuerpo ? tr[k].t0 : pa.t), cuerpo_abs(act.cuerpo, pa.t))) : r;
    if (nodo_ej) return;                                                  /* encendido en marcha: manda lo que queda por empujar */
    act.nodo_resto = dv; act.nodo_inic = 1; nodo_tq = t_quemado(len(dv)); if (len(dv) > 0.01) nn = trayectoria(c, r, add(v, dv), act.nodo_t, tn, NTR);
}
static double nodo_ini(void) { return act.nodo_t - nodo_tq / 2; }

/* --- entrada y salida --- */
static struct {
    int detalle, rueda_tactil, sas_pulsado, elegido, visible, arrastre;
    float demora, pulsacion_select, nx, ny, inicio_x, inicio_y;
    double inicio_valor;
    int dedo;
    float dx, dy;
} hud;
static Barco sin_editar;
static int guia;
/* En la ruta el cero se reserva para el aterrizaje. Los demás
   identificadores se guardan desplazados una posición. */
enum { DESTINO_ORBITA=NFLOTA+1, RUTA_ORBITA=DESTINO_ORBITA+1 };
static RutaNix ruta;
static Cita cita;
static int camara_libre;
static void iniciar_cita(int remoto);
int vuelo_encuentro(void) { return cita.fase || ruta.encuentro || nexo_automatico(); }
int vuelo_ruta(void) { return ruta.fase; }
enum { NATRAS=8 };
static Instante puntos[NATRAS], salto;
static int cabeza, cuantos, rapido_ok;
static const char *motivo[NATRAS];
static int indice_atras(int k) { return (cabeza+NATRAS-1-k)%NATRAS; }
static int grabable(void)
{
    return act.estado!=S_PERDIDA && !eva_activa() && !op_en_curso() &&
           !nexo_automatico() && !nodo_ej && !edita && act.v.n>0;
}
static void copia_instante(Instante *i)
{
    i->p=pa; i->nave=act; i->altmax=altmax; i->vmax=vmax;
    if (guia) i->nave.gas=i->nave.empuje=0;
}
static void recordar(const char *que)
{
    if (!grabable()) return;
    if (cuantos && pa.t-puntos[indice_atras(0)].p.t<(que?.25:12)) return;
    motivo[cabeza]=que?que:"Vuelo";
    copia_instante(puntos+cabeza);
    cabeza=(cabeza+1)%NATRAS;
    if (cuantos<NATRAS) cuantos++;
}

static void entra(void)
{
    escolta_fin(); encuentro_inicio();
    cita=(Cita){0}; guia=0; ruta=(RutaNix){0}; nexo_entrar(); eva_fin(); op_reinicia(); memset(&hud,0,sizeof hud); hud.detalle=pref.detalle;
    nivel = menu = msel = mapa = edita = listado = nodo_ej = pide = orbital = soltado = 0; meta = 0; sucio = primero = suelta_x = 1; causa[0] = 0; altmax = vmax = 0;
    t_etapa = t_pide = t_perdida = t_contrato = t_consejo = t_alarma = t_rep = 0; t_cad = 9; t_r = t_l = -9; t_modo = 9; consejo = -1;
    vista.giro = -2.2f; vista.alza = .12f;
    if (avion_es(&act.v)) { vista.giro = -.55f; vista.alza = .28f; }
    zoomf = 1; tamano = nave_alto(&act.v) + nave_ancho(&act.v) * .5f;
    vmapa.foco = act.cuerpo; vmapa.giro = atan2(act.r.y,act.r.x); vmapa.alza = 1.04f; vmapa.dist = len(act.r) * 4.4;
    if (act.estado == S_POSADA) {
        barco_posado(&act, pa.t);
        /* Solo las partidas anteriores con las zapatas ya bajo el suelo. */
        if (act.patas && act.t0>=0 && dot(qrot(act.q,v3(0,0,1)),norm(act.r))>.90 &&
            !es_agua(act.cuerpo,norm(act.rf))) {
            double h=barco_altura(&act,pa.t);
            if (h<-.22 && h>-.75) {
                act.rf=mad(act.rf,norm(act.rf),-h-.01);
                barco_posado(&act,pa.t);
            }
        }
    }
    act.w = v3(0, 0, 0); act.qsas = act.q; act.gas = act.empuje = 0; act.nodo_inic = 0; neventos = 0; en_vuelo = 1; escena_reiniciar(); net = etapas(&act.v, 9.80665, et, LEN(et)); if (pantalla!=PT_VUELO) ir_a(PT_VUELO);
}
static void inicio_historia(void)
{
    cabeza=cuantos=0; recordar("Inicio");
}
/* El reloj solo puede retroceder al recuperar un instante. */
unsigned vuelo_rebobinados;
static void restaura(const Instante *i)
{
    vuelo_rebobinados++;
    float volumen=pa.volumen;
    avisos_fuera();
    pa=i->p; pa.volumen=volumen; act=i->nave;
    entra();
    act=i->nave; altmax=i->altmax; vmax=i->vmax;
    menu=M_PAUSA; msel=0;
    aviso(TURQ_,"Instante recuperado. Pulsa START para seguir");
}
int vuelo_rapido(void)
{
    if (!rapido_lee(&salto)) return 0;
    antes_ok=0;
    restaura(&salto); inicio_historia();
    return 1;
}
static double sol_base(double t) { return dot(a_inercial(BRISA, base_dir, t), norm(mul(cuerpo_abs(BRISA, t), -1))); }
static int no_lanza(const char *s) { aviso(ROJO_, "%s", s); sonido(SO_NO); return 0; }
int lanzar(const Plano *q)
{
    char s[120], d[32]; Plano p = *q; const char *w = p.n < 0 || p.n > MAXP ? "El plano está dañado" : plano_aviso(&p); int leve = w && !strncmp(w, "Aviso", 5);
    if (en_vuelo) return no_lanza("Ya hay un vuelo en marcha");
    if (w && !leve) return no_lanza(w);
    if (!plano_sano(&p)) return no_lanza("El plano está dañado");
    for (int i = 0; i < p.n; i++) {
        int z = p.h[i].p;
        if (!pieza_libre(z)) { snprintf(s, sizeof s, "Falta investigar: %s", piezas[z].nombre); return no_lanza(s); }
    }
    int precio = coste_lanzamiento(&p); if (!pa.libre && pa.fondos < precio) { dinero(d, sizeof d, ceil(precio - pa.fondos)); snprintf(s, sizeof s, "Faltan %s fondos para este cohete", d); return no_lanza(s); }
    antes = pa; plano_antes = p; barco_en_rampa(&act, &p, pa.t);
    if (!embarcar(&act)) { pa = antes; act.usada = 0; return no_lanza("No hay pilotos para esta nave"); }
    Partida *con = malloc(sizeof *con); if (con) { *con = pa; pa = antes; partida_guardar(); pa = *con; free(con); } /* en disco, como si no se hubiera lanzado */
    act.precio=precio;
    if (!pa.libre) pa.fondos -= precio;
    if (sol_base(pa.t) < 0.1) { double t = pa.t; for (int i = 0; i < 2000 && sol_base(t) < 0.4; i++) t += 30; flota_avanza(pa.t, t - pa.t); pa.t = t; aviso(CREMA_, "Se espera a la mañana para despegar"); }
    if (leve) aviso(ORO_, "%s", w);
    antes_ok = 1; entra(); inicio_historia(); return 1;
}
void pilotar_flota(int i)
{
    if (en_vuelo || i < 0 || i >= NFLOTA || !pa.flota[i].usada) return;
    partida_guardar(); act = pa.flota[i]; memset(&pa.flota[i], 0, sizeof(Barco)); antes_ok = 0; entra(); inicio_historia();
}
static void deshace(int a_rampa)
{
    float vol = pa.volumen; pa = antes; pa.volumen = vol; act.usada = 0; en_vuelo = antes_ok = 0; partida_guardar(); if (a_rampa) { if (!lanzar(&plano_antes)) ir_a(PT_HANGAR); } else ir_a(PT_HANGAR);
}
/* NULL si la nave se puede dejar sola en la flota. */
static const char *no_se_deja(void)
{
    int hueco = 0; for (int i = 0; i < NFLOTA; i++) hueco |= !pa.flota[i].usada;
    if (act.estado == S_PERDIDA) return "La nave está perdida";
    if (vuelo_encuentro()) return "Encuentro en curso";
    if (eva_activa()) return "Vuelve a entrar en la nave";
    if (op_en_curso()) return "Operación en curso";
    if (act.t0 < 0) return "Aún no has despegado";
    if (!hueco) return "No caben más naves en la flota";
    if (act.estado == S_POSADA) return NULL;
    if (act.empuje > 0) return "Corta el motor antes";
    if (!barco_en_railes(&act)) return cuerpos[act.cuerpo].atm > 0 ? "Sigue dentro de la atmósfera" : "Vuela demasiado bajo";
    if (sucio) recalcula();
    for (int i = 0; i < nt; i++) if (tr[i].fin == FIN_AIRE || tr[i].fin == FIN_IMPACTO || tr[i].o.pe < cuerpos[tr[i].cuerpo].radio + techo(tr[i].cuerpo)) if (tr[i].fin != FIN_ESCAPE || tr[i].o.nu < 0) return "Su órbita acaba cayendo";
    return NULL;
}
/* Copia de seguridad en vuelo: en el disco la nave está en la flota, una sola vez. */
static int guarda_vuelo(void)
{
    if (no_se_deja()) return 0;
    Barco c = act; c.gas = c.empuje = 0; c.nodo_inic = 0; int i = barco_guardar_flota(&c); if (i < 0) return 0;
    int ok=partida_guardar(); memset(&pa.flota[i], 0, sizeof(Barco));
    return ok;
}
static void deja(void)
{
    act.gas = act.empuje = 0; act.nodo_inic = 0; if (barco_guardar_flota(&act) < 0) return;
    act.usada = 0; en_vuelo = antes_ok = 0; partida_guardar(); ir_a(PT_BASE);
}
static int recuperable(void) { return act.estado == S_POSADA && act.cuerpo == BRISA && act.t0 >= 0; }
static void recupera(void) { avisos_fuera(); recuperar(&act, pa.t); act.usada = 0; en_vuelo = antes_ok = 0; partida_guardar(); sonido(SO_CONTRATO); ir_a(PT_INFORME); }
static void da_por_perdida(void) { avisos_fuera(); perder(&act); act.usada = 0; en_vuelo = antes_ok = 0; partida_guardar(); ir_a(PT_INFORME); }

/* --- simulación --- */
static void mete_evento(int tipo) { if (neventos >= LEN(eventos)) return; Evento *e = &eventos[neventos++]; memset(e, 0, sizeof *e); e->tipo = tipo; e->pos = act.r; e->vel = act.vel; e->q = act.q; }
static void baja_nivel(int n, const char *por) { if (nivel > n || meta > 0) { nivel = nivel < n ? nivel : n; meta = 0; if (por) aviso(CREMA_, "%s", por); } }
static void sucesos(int desde, double v0, double agl)
{
    static const s8 son[] = {-1, SO_ENCIENDE, SO_SEPARA, SO_EXPLOTA, SO_PARA, -1, -1, SO_EXPLOTA, -1, -1, -1}; u32 ya = 0;
    for (int i = desde; i < neventos; i++) {
        Evento *e = &eventos[i]; int s = e->tipo < LEN(son) ? son[e->tipo] : -1; if (s >= 0 && !(ya >> s & 1)) { sonido(s); ya |= 1u << s; }
        if (e->tipo == EV_EXPLOTA && agl < 60) e->vel = add(v3(-cuerpos[act.cuerpo].giro * e->pos.y, cuerpos[act.cuerpo].giro * e->pos.x, 0), mul(norm(e->pos), 4)); /* el suelo para el fuego */
        if (e->tipo == EV_EXPLOTA && !causa[0]) { if (agl < nave_alto(&act.v) + 25) snprintf(causa, sizeof causa, "Chocó contra el suelo a %.0f m/s", v0); else snprintf(causa, sizeof causa, "El calor del aire a %.0f m/s la deshizo", v0); if (act.estado != S_PERDIDA) { aviso(ROJO_, "%s", agl < nave_alto(&act.v) + 25 ? "¡Golpe! Ha perdido piezas" : "¡El calor ha destruido una pieza!"); causa[0] = 0; } }
        if (e->tipo == EV_ROTURA) { int q = e->v.n ? piezas[e->v.h[0].p].marcas : 0; if (q & F_PARA) aviso(ROJO_, "El aire ha arrancado el paracaídas"); else if (q & F_PATA) aviso(ROJO_, "Han cedido las patas"); else { snprintf(causa, sizeof causa, "Se partió por ponerse de lado a %.0f m/s", v0); aviso(ROJO_, "Se ha partido por ponerse de lado"); } }
        if (e->tipo == EV_PARA) aviso(TURQ_, "Paracaídas fuera: se abre cerca del suelo");
        if (e->tipo == EV_POSADA || e->tipo == EV_AGUA) { sucio = 1; act.gas = 0; aviso(TURQ_, e->tipo == EV_AGUA ? "%s flota en el agua" : "%s se ha posado", act.nombre); baja_nivel(0, NULL); guarda_vuelo(); }
        if (e->tipo == EV_SOI) { act.qsas = act.q; if (act.sas > SAS_FIJO && act.sas != SAS_NODO) act.sas = SAS_FIJO; sucio = 1; escena_reiniciar(); vmapa.foco = act.cuerpo; vmapa.dist = fmax(cuerpos[act.cuerpo].radio * 5, fmin(len(act.r) * 2.4, 3e10)); baja_nivel(0, NULL); aviso(TURQ_, "Entras en la esfera de %s", cuerpos[act.cuerpo].nombre); }
    }
}
/* Sticks: con SAS se pide una velocidad de giro, igual de dócil en naves de una tonelada y de cien. */
static V3 mando_de(float cab, float gui, float ala)
{
    V3 e = v3(cab, gui, ala); if (act.sas == SAS_NO) { V3 m = e; if (fabs(act.w.x) > 1.6 && m.x * act.w.x > 0) m.x = 0; if (fabs(act.w.y) > 1.6 && m.y * act.w.y > 0) m.y = 0; if (fabs(act.w.z) > 2.5 && m.z * act.w.z > 0) m.z = 0; return m; }
    float it, ia, rueda = 0; nave_masa(&act.v, NULL, &it, &ia); for (int i = 0; i < act.v.n; i++) if (piezas[act.v.h[i].p].cat == C_MANDO) rueda += (5 + 4 * piezas[act.v.h[i].p].masa) * nave_geo(&act.v)->cop[i];
    double mx = rueda + act.empuje * .045 * nave_alto(&act.v) * .45 + 1, mz = mx * .5;
    return v3(clampd((e.x * .75 - act.w.x) * it * 5 / mx, -1, 1), clampd((e.y * .75 - act.w.y) * it * 5 / mx, -1, 1), clampd((e.z * 1.4 - act.w.z) * ia * 5 / mz, -1, 1));
}
static float curva(float x) { return x * (.3f + .7f * x * x); }
static void acaba_nodo(void) { act.gas = 0; aviso(TURQ_, "Maniobra completada"); sonido(SO_ACEPTAR); act.qsas = act.q; if (act.sas == SAS_NODO) act.sas = SAS_FIJO; nodo_quita(); sucio = 1; }
static void fisica(double T, V3 e)
{
    double alt = alt_mar(), agl = alt < 9000 ? barco_altura(&act, pa.t) : 1e9, hm = act.estado == S_VUELO && agl < nave_alto(&act.v) + 60 ? 1 / 240. : 1 / 60.; int n = (int)ceil(T / hm - 1e-6); if (n < 1) n = 1; if (n > 40) { n = 40; T = fmin(T, n * hm); }
    int precision=ruta.encuentro==RUTA_ORBITA || len(ruta.marca)>.5;
    double h = T / n; int tira = len(e) > .001;
    if (act.nodo && !nodo_ej && act.empuje > 0 && pa.t > nodo_ini() - 20) { nodo_ej = 1; nodo_min = 1e9; }
    for (int i = 0; i < n && act.estado != S_PERDIDA; i++) {
        int ev = neventos, sas = act.sas, pos = act.estado; float gas = act.gas; double v0 = len(barco_vsup(&act)); V3 resto = act.nodo_resto, m = v3(0, 0, 0);
        if (alt < 9000) agl = barco_altura(&act, pa.t);
        if (tira) { m = mando_de(e.x, e.y, e.z); act.sas = SAS_NO; soltado = 1; } else if (soltado) { act.qsas = act.q; if (len(act.w) < .02) soltado = 0; else if (act.sas != SAS_NO) act.sas = SAS_FIJO; }
        if (guia && nodo_ej) act.gas=fmin(act.gas,len(act.nodo_resto)*nave_masa(&act.v,NULL,NULL,NULL)/fmax(empuje_disponible(&act)*h,.0001));
        if (nodo_ej && act.empuje > 0) { double a = act.empuje / nave_masa(&act.v, NULL, NULL, NULL) / fmax(act.gas, .02f), q = len(act.nodo_resto) / (a * .5); if (q < act.gas) act.gas = fmaxf(q, precision?.003f:.03f); }
        barco_paso(&act, pa.t, h, m); pa.t += h; act.sas = sas;
        if (tira) act.qsas = act.q;
        if (!nodo_ej) act.nodo_resto = resto; else if (act.empuje > 0) { double q = len(act.nodo_resto); if (q < nodo_min) nodo_min = q; if (q < (precision?.015:.15) || (q > nodo_min + .3 && nodo_min < 3) || (nodo_min < 8 && dot(act.nodo_resto, eje_nave()) < 0)) { acaba_nodo(); gas = 0; } }
        act.gas = gas; if (act.estado == S_POSADA) barco_posado(&act, pa.t);
        if (act.t0 >= 0 && pos == S_POSADA && act.estado == S_VUELO) { sucio = 1; if (act.t0 > pa.t - h * 1.5) pa.vuelos++; }
        if (neventos > ev) { int c = act.cuerpo; sucesos(ev, v0, agl); if (act.cuerpo != c || nivel == 0) { if (neventos > 24) break; } }
    }
}
/* En raíles la nave no simula los giros: el SAS la lleva a su sitio en tiempo real. */
static void orienta(float dt)
{
    act.w = v3(0, 0, 0); if (act.sas > SAS_FIJO && viva()) { V3 z = eje_nave(), o = barco_objetivo(&act, pa.t, act.sas), e = cross(z, o); double s = len(e), a = atan2(s, dot(z, o)); if (s < 1e-6) e = qrot(act.q, v3(1, 0, 0)); if (a > 1e-5) act.q = qnorm(qmul(qaxis(norm(e), fmin(a, dt * 1.5)), act.q)); }
    act.qsas = act.q;
}
/* Próximo suceso que obliga a frenar el tiempo. */
static int soi; /* el suceso es un cambio de esfera, que ya se anuncia al ocurrir */
static double suceso(const char **q)
{
    double t = INFINITY; *q = NULL; soi = 0; if (act.estado != S_VUELO || !nt) return t;
    const Tramo *s = &tr[0]; if (s->fin == FIN_AIRE) { t = s->t1; *q = "Entrada en la atmósfera"; } else if (s->fin == FIN_ESCAPE || s->fin == FIN_ENCUENTRO) { t = s->t1; *q = "Cambio de esfera"; soi = 1; }
    if (cuerpos[act.cuerpo].atm <= 0) { double x = t_radio(&s->o, cuerpos[act.cuerpo].radio + 6000); if (x >= 0 && pa.t + x < t) { Orbita o = s->o; if (o.pe < cuerpos[act.cuerpo].radio + 3000 || act.cuerpo == LUMBRE) *q = "Te acercas al suelo"; else *q = "Vuelas muy bajo"; t = pa.t + x; soi = 0; } }
    if (act.nodo && !nodo_ej && nodo_ini() - 15 < t && nodo_ini() - 15 > pa.t) { t = nodo_ini() - 15; *q = "Prepara la maniobra"; soi = 0; }
    return t;
}
static int en_railes_ya(void) { return act.estado == S_POSADA ? act.empuje <= 0 : barco_en_railes(&act); }
static int cabe(int n, double queda) { return n <= FISICOS || niveles[n] * 1.2 <= queda; }
static void avanza(float dt, V3 e)
{
    double t0 = pa.t;
    if (act.estado == S_PERDIDA) { pa.t += dt; flota_avanza(t0, dt); if (alt_mar() < 9000) act.r = rotz(act.r, cuerpos[act.cuerpo].giro * dt); return; }
    const char *q; double ts = suceso(&q); int lib = en_railes_ya();
    if (meta > 0) { double x = fmin(meta, ts) - pa.t; if (x <= .05) { nivel = 0; int era = meta <= ts + 1; meta = 0; if (era && act.nodo && nodo_ini() > pa.t && nodo_ini() < pa.t + 20) aviso(ORO_, "Prepara la maniobra"); else if (era) aviso(TURQ_, "Has llegado: %s", meta_que); else if (q && !soi) aviso(CREMA_, "%s", q); } else { nivel = 0; for (int i = 1; i < NNIV; i++) if (i <= FISICOS ? niveles[i] * .7 <= x : lib && cabe(i, x)) nivel = i; } }
    if (nivel > FISICOS && !lib) baja_nivel(act.empuje > 0 ? 0 : FISICOS, NULL);
    while (nivel > FISICOS && !cabe(nivel, ts - pa.t)) nivel--;
    if (q && ts - pa.t < dt * niveles[nivel] * 1.5 && ts > pa.t) baja_nivel(0, soi ? NULL : q);
    double T = dt * niveles[nivel]; if (meta > 0) T = fmin(T, meta - pa.t + 1e-3);
    if (nivel <= FISICOS) { fisica(T, e); flota_avanza(t0, pa.t - t0); }
    else if (act.estado == S_POSADA) { barco_paso(&act, t0, fmin(T, 120), v3(0, 0, 0)); flota_avanza(t0, T); pa.t += T; if (act.estado == S_POSADA) barco_posado(&act, pa.t); }
    else {
        int c = act.cuerpo, ev = neventos, sas = act.sas; double hecho = 0; if (solapa) T = fmin(T, fmax(tr[0].t1 - pa.t, .05));
        for (int i = 0; i < 40 && hecho < T && act.cuerpo == c && barco_en_railes(&act); i++) hecho += barco_railes(&act, pa.t + hecho, T - hecho);
        if (sas == SAS_NODO && act.nodo) act.sas = sas;
        flota_avanza(t0, hecho); pa.t += hecho; if (act.cuerpo != c) sucesos(ev, 0, 1e9); else if (solapa && pa.t >= tr[0].t1 - .1) sucio = 1;
        act.empuje = 0; orienta(dt);
    }
}

/* --- órdenes --- */
static int no(const char *s) { aviso(ORO_, "%s", s); sonido(SO_NO); return 0; }
static int confirma(int id, const char *s) { if (pide == id && t_pide > 0) { pide = 0; return 1; } pide = id; t_pide = 2.5f; if (s) aviso(ORO_, "%s", s); sonido(SO_NO); return 0; }
static int nave_empuja(void) { for (int i = 0; i < act.v.n; i++) if (piezas[act.v.h[i].p].empuje > 0) return 1; return 0; }
static float comb_etapa(void)
{
    float m, c = nave_comb(&act.v, &m); return m > 0 ? c / m : 0;
}
static void etapa(void)
{
    int a = siguiente_accion(&act.v); double vs = len(barco_vsup(&act)), atm = cuerpos[act.cuerpo].atm;
    if (t_etapa > 0) return;
    if (a == ACC_NADA) { no("No quedan etapas"); return; }
    if (!viva()) { no("Sin energía: la sonda no responde"); return; }
    if ((a == ACC_SEPARAR || a == ACC_LATERALES) && act.t0 < 0 && !confirma(1, "Aún no has despegado: {X} otra vez para soltar")) return;
    if (a == ACC_LATERALES && !etapa_gastada(&act.v) && !confirma(1, "Los laterales aún empujan: {X} otra vez")) return;
    if (a == ACC_SEPARAR && !etapa_gastada(&act.v) && !confirma(1, "Aún queda combustible: {X} otra vez para soltar")) return;
    if (a == ACC_PARACAIDAS && act.estado != S_POSADA) {
        if (atm <= 0) { if (!confirma(1, "Aquí no hay aire: {X} otra vez para abrirlo")) return; }
        else if (para_arriesga() && !confirma(1, "Muy rápido o muy alto: {X} otra vez")) return;
    }
    if (a == ACC_PARACAIDAS && act.estado == S_POSADA && !confirma(1, "Solo queda el paracaídas: {X} otra vez para abrirlo")) return;
    int ev = neventos; nivel = nivel > FISICOS ? 0 : nivel; meta = 0; if (act.estado == S_POSADA) act.qsas = act.q;
    recordar("Antes de etapa");
    barco_etapa(&act, pa.t); sucesos(ev, vs, 1e9); t_etapa = .4f; sucio = 1; t_cad = 9; pide = 0;
}
static void abre_para(void)
{
    for (int i = 0; i < act.v.n; i++) if (piezas[act.v.h[i].p].marcas & F_PARA && !(act.v.h[i].est & E_ROTO)) act.v.h[i].est |= E_ABIERTO;
    int ev = neventos; mete_evento(EV_PARA); sucesos(ev, 0, 1e9);
}
static void mas_tiempo(int d)
{
    if (meta > 0) { meta = 0; nivel = 0; aviso(CREMA_, "Tiempo normal"); return; }
    if (d < 0) { if (nivel > 0) { nivel--; sonido(SO_MOVER); } return; }
    if (nivel >= NNIV - 1) return;
    if (nivel >= FISICOS) {
        const char *q; if (act.empuje > 0) { no("Con el motor encendido, hasta 4x"); return; }
        if (!en_railes_ya()) { no(cuerpos[act.cuerpo].atm > 0 ? "Dentro de la atmósfera, hasta 4x" : "Tan cerca del suelo, hasta 4x"); return; }
        if (!cabe(nivel + 1, suceso(&q) - pa.t)) { aviso(ORO_, "Falta muy poco: %s", q); sonido(SO_NO); return; }
        act.gas = 0;
    }
    nivel++; sonido(SO_MOVER);
}
static void pon_sas(int m) { act.sas = m; act.qsas = act.q; soltado = m == SAS_FIJO; t_modo = 0; sonido(SO_MOVER); }
static void ir_hasta(double t, const char *q) { if (t <= pa.t + 1) { no("Ya estás ahí"); return; } if (act.empuje > 0) { no("Corta el motor antes de acelerar"); return; } act.gas = 0; meta = t; meta_que = q; sonido(SO_ACEPTAR); }
/* Cuadro del HUD: más ligero que los de los menús y sin borde, para que se vea el vuelo. */
#define VIDRIO 0xb0281a12u
static void vidrio(float x, float y, float w, float h) { rect(x, y, w, h, VIDRIO); }
/* Sentido horario desde arriba. Los pares de vectores quedan enfrentados. */
static const int rueda[] = {SAS_FIJO, SAS_NORMAL, SAS_RETRO, SAS_RADIALM,
                            SAS_NODO, SAS_ANTI, SAS_PRO, SAS_RADIAL};

static void fija_sas(int sas)
{
    if (sas == SAS_NODO && !act.nodo) { no("Crea una maniobra en el mapa"); return; }
    if (!act.tripu && act.energia <= .01f) { no("Sonda sin energía"); return; }
    pon_sas(sas);
    meta = 0;
    nivel = 0;

}

static int selector(float dt)
{
    if (hud.rueda_tactil) {
        int s = -1;
        if (toque_breve(744,81,202,43)) op_ciclar(&act);
        else if (toque_breve(744,124,202,32)) s = SAS_OBJ;
        else if (toque_breve(744,156,202,31)) s = SAS_OPOST;
        else if (toque_breve(744,187,202,46)) act.referencia = (act.referencia+1)%3;
        else if (gesto.tap) {
            float x=gesto.x-480, y=gesto.y-282;
            if (hypotf(x,y)<76) s=act.sas?SAS_NO:SAS_FIJO;
            else if (fabsf(x)<303 && fabsf(y)<196) {
                if (hypotf(x,y)>150) x*=.75f;
                int k=(int)lroundf(atan2f(x,-y)*4/M_PI);
                s=rueda[(k+8)%8];
            } else hud.sas_pulsado = hud.rueda_tactil = 0;
        }
        if (s>=0) { fija_sas(s); hud.sas_pulsado = hud.rueda_tactil = 0; }
        if (en.nue & B_CUAD) hud.sas_pulsado = hud.rueda_tactil = 0;
        return 1;
    }
    if (en.nue & B_CUAD) {
        hud.sas_pulsado = 1;
        hud.elegido = -1;
        hud.demora = 0;
        nivel = 0;
        meta = 0;
    }
    if (!hud.sas_pulsado) return 0;
    if (!(en.pul & B_CUAD)) {
        if (hud.elegido >= 0) fija_sas(hud.elegido);
        else if (hud.demora < .24f) {
            int m=(act.sas+1)%NSAS;
            if (m==SAS_NODO && !act.nodo) m++;
            fija_sas(m);
        }
        hud.sas_pulsado = 0;
        return 1;
    }
    hud.demora += dt;
    if (en.nue & B_L) op_ciclar(&act);
    if (en.nue & B_R) act.referencia = (act.referencia + 1) % 3;
    if (en.nue & (B_L | B_R)) hud.demora = .25f;
    int d = !!(en.rep & B_ABA) - !!(en.rep & B_ARR);
    if (en.nue & (B_IZQ | B_DER)) hud.elegido = en.nue & B_IZQ ? SAS_OPOST : SAS_OBJ;
    else if (d) {
        int n = NSAS;
        int inicio = hud.elegido < 0 ? act.sas : hud.elegido;
        hud.elegido = (inicio + n + d) % n;
        if (!act.nodo && hud.elegido == SAS_NODO) hud.elegido += d;
        fija_sas(hud.elegido);
    } else if (hypotf(en.lx, en.ly) > .52f) {
        int k = (int)lroundf(atan2f(en.lx, -en.ly) * 4 / M_PI);
        int sas = rueda[(k + 8) % 8];
        if (hud.elegido != sas) sonido(SO_MOVER);
        hud.elegido = sas;
    }
    return 1;
}

static void dib_selector(void)
{
    const float x = 480, y = 282;
    rect(0, 60, ANCHO, 454, 0x870b0704u);
    disco(x, y, 156, 0xdf24170eu);
    for (int i = 0; i < 8; i++) {
        int s = rueda[i], sel = hud.elegido == s;
        float a = i * M_PI / 4 - M_PI / 2;
        float px = x + 224 * cosf(a), py = y + 168 * sinf(a);
        u32 color = s == SAS_FIJO ? TURQ_ : s <= SAS_RETRO ? ORO_ :
                    s <= SAS_ANTI ? 0xffe890dcu : s <= SAS_RADIALM ? 0xffffc179u : CORAL_;
        if (s == SAS_NODO && !act.nodo) color = GRIS_;
        arco(x, y, 85, 145, a - .37f, a + .37f, sel ? color : PANEL2);
        arco(x, y, 145, 149, a - .37f, a + .37f, color);
        float u = x + 114 * cosf(a), v = y + 114 * sinf(a);
        u32 tinta = sel ? TINTA : color;
        if (s == SAS_NORMAL || s == SAS_ANTI) {
            float h = s == SAS_NORMAL ? 10 : -10;
            tri2(u, v - h, u - 11, v + h, u + 11, v + h, tinta);
        } else if (s == SAS_NODO) {
            tri2(u, v - 13, u - 10, v, u + 10, v, tinta);
            tri2(u, v + 13, u - 10, v, u + 10, v, tinta);
        } else {
            arco(u, v, 9, 12, 0, 6.284f, tinta);
            if (s == SAS_RETRO || s == SAS_RADIALM) {
                linea(u - 5, v - 5, u + 5, v + 5, 2, tinta);
                linea(u - 5, v + 5, u + 5, v - 5, 2, tinta);
            } else disco(u, v, 3, tinta);
            if (s == SAS_RADIAL || s == SAS_RADIALM) for (int j = 0; j < 4; j++) {
                float q = j * M_PI / 2 + M_PI / 4;
                linea(u + 10*cosf(q), v + 10*sinf(q), u + 16*cosf(q), v + 16*sinf(q), 2, tinta);
            }
        }
        rect(px - 72, py - 17, 144, 34, sel ? color : PANEL);
        texto(T_NOR, px, py - 13, sel ? TINTA : color, CEN, "%s", nombre_sas[s]);
    }
    texto(T_TIT, x, y - 34, CREMA_, CEN, "SAS");
    texto(T_PEQ, x, y + 5, TURQ_, CEN, "%s", nombre_sas[act.sas]);
    vidrio(744, 81, 202, 152);
    const char *blanco=op_rumbo(&act,pa.t,NULL);
    texto(blanco?T_PEQ:T_NOR,757,91,blanco?CORAL_:CREMA_,IZQ,"{L}  %s",blanco?blanco:cuerpos[cuerpo_objetivo(&act)].nombre);
    texto(T_PEQ, 757, 129, hud.elegido == SAS_OBJ ? ORO_ : GRIS_, IZQ, "{>}  Objetivo");
    texto(T_PEQ, 757, 157, hud.elegido == SAS_OPOST ? ORO_ : GRIS_, IZQ, "{<}  Antiobjetivo");
    texto(T_PEQ, 757, 196, TURQ_, IZQ, "{R}  %s", act.referencia == REF_ORB ? "Órbita" : act.referencia == REF_SUP ? "Superficie" : "Automático");
    if (hud.rueda_tactil) pie("{C} Cerrar");
    else pie("{A} Elegir    Suelta {C} para fijar");
}

static void controles_vuelo(float dt, V3 *e)
{
    if (nexo_automatico() || act.enlace) {
        if (en.nue&B_CIRC) { menu=M_ACCIONES; msel=0; gesto.tap=0; en.nue=en.rep=0; }
        if (en.nue&B_TRI) { mapa=1; edita=listado=0; sucio=1; }
        if (en.nue&B_ARR) mas_tiempo(1);
        if (en.nue&B_ABA) mas_tiempo(-1);
        if (en.toque>1) zoomf=clampf(zoomf*expf(-en.pellizco*.006f),.4f,30);
        if (en.nue&(B_CRUZ|B_R|B_L)) aviso(ORO_,act.enlace?"{O} Abre Acciones para soltar el puerto":"{O} Acciones para cancelar");
        return;
    }
    if (selector(dt)) return;
    float k = pref.mando * .01f;
    *e = v3(clampf(-curva(en.ly)*k,-1,1)*(pref.cabeceo?-1:1), clampf(-curva(en.lx)*k,-1,1), (en.pul & B_DER ? 1 : 0) - (en.pul & B_IZQ ? 1 : 0)); if (en.pul & B_CUAD) e->z = 0;
    if (hud.dedo && (hud.dx || hud.dy)) {
        e->x=clampf(hud.dy*k,-1,1)*(pref.cabeceo?-1:1);
        e->y=clampf(-hud.dx*k,-1,1);
        if (viva() && act.estado==S_VUELO) {
            meta=0; nivel=0;
            if (act.sas>SAS_FIJO) pon_sas(SAS_FIJO);
        }
    }
    if (!viva()) *e = v3(0, 0, 0);
    if (nivel > FISICOS && len(*e) > .5) { t_rep += dt; if (t_rep > .5f) { t_rep = -4; aviso(ORO_, "Con el tiempo a %dx no se puede girar", niveles[nivel]); } }
    if (en.nue & (B_R | B_L)) {
        int alto = nivel > FISICOS && en.nue & B_R; if (alto) no("Baja el tiempo a 4x para empujar");
        if (en.nue & B_R) { if (!alto && reloj - t_r < .32) act.gas = 1; t_r = reloj; }
        if (en.nue & B_L) { if (reloj - t_l < .32) act.gas = 0; t_l = reloj; }
    }
    if (nivel <= FISICOS) { if (en.pul & B_R && reloj - t_r > .1) act.gas += dt * .75f; if (en.pul & B_L && reloj - t_l > .1) act.gas -= dt * .75f; act.gas = clampf(act.gas, 0, 1); }
    if (en.nue & B_ARR && !(en.pul & B_CUAD)) mas_tiempo(1);
    if (en.nue & B_ABA && !(en.pul & B_CUAD)) mas_tiempo(-1);
    if (en.nue & B_CRUZ && !suelta_x) etapa();
    if (en.pul & B_SELECT) {
        if (hud.pulsacion_select >= 0 && (hud.pulsacion_select += dt) >= .45f) {
            hud.detalle ^= 1;
            hud.pulsacion_select = -1;
        }
    } else {
        if (hud.pulsacion_select > 0) {
            zoomf = zoomf < .8f ? 1 : zoomf < 1.6f ? 2.4f : zoomf < 5 ? 9 : .6f;
            sonido(SO_MOVER);
        }
        hud.pulsacion_select = 0;
    }
    if (en.nue & B_TRI) { mapa = 1; edita = listado = 0; sucio = 1; sonido(SO_ACEPTAR); }
    if (en.nue & B_CIRC) { menu = M_ACCIONES; gesto.tap = 0; msel = 0; en.nue = en.rep = 0; sonido(SO_ACEPTAR); }
    if (en.toque > 1) zoomf = clampf(zoomf * expf(-en.pellizco * .006f), .4f, 30);
}

/* --- menú de acciones --- */
enum { A_RECUPERAR, A_PATAS, A_SOLAR, A_PARA, A_EXP, A_ENVIAR, A_OP, A_EVA, A_NEXO, A_ESCOLTA };
typedef struct { int que, exp, ok; char s[48], v[56]; } Accion;
static int acciones(Accion *a)
{
    int n = 0;
    #define ACC(q, x, o, t) do { a[n].que = q; a[n].exp = x; a[n].ok = o; snprintf(a[n].s, sizeof a[n].s, "%s", t); a[n].v[0] = 0; n++; } while (0)
    if (avion_es(&act.v) && act.cuerpo==BRISA && (act.t0<0 || escolta_ver(0) || escolta_ver(1))) {
        int activa=!!escolta_ver(0) || !!escolta_ver(1);
        ACC(A_ESCOLTA,activa,1,activa?"Disolver formación":"Formar escuadrilla");
        if (!activa) {
            if (pa.libre) strcpy(a[n-1].v,"+2 de tu diseño");
            else snprintf(a[n-1].v,sizeof a[0].v,"%d fondos",2*act.precio);
        }
    }
    if (recuperable()) { ACC(A_RECUPERAR, 0, 1, "Recuperar la nave"); snprintf(a[n - 1].v, sizeof a[0].v, "Fin del vuelo"); }
    for (int k=0;k<4;k++) {
        const char *s=nexo_opcion(k);
        if (s) ACC(A_NEXO,k,1,s);
    }
    if (nexo_automatico()) return n;
    for (int k=0;k<4 && !act.enlace;k++) {
        const char *s=op_accion(&act,k);
        if (s) ACC(A_OP,k,1,s);
    }
    if (act.t0>=0 && eva_permitida()) {
        for (int i=0;i<LEN(act.piloto);i++) if (act.piloto[i]) {
            ACC(A_EVA,i,1,"Salir de la nave");
            snprintf(a[n-1].v,sizeof a[0].v,"%s",pa.pil[act.piloto[i]-1].nombre);
        }
    }
    if (lleva(F_PATA)) {
        ACC(A_PATAS,0,act.estado==S_VUELO,act.patas?"Plegar las patas":"Sacar las patas");
        if (act.estado==S_POSADA) snprintf(a[n-1].v,sizeof a[0].v,"Solo en vuelo");
    }
    if (lleva(F_SOLAR)) ACC(A_SOLAR, 0, 1, act.solares ? "Plegar los paneles" : "Abrir los paneles");
    for (int i = 0; i < NEXP; i++) if (exps[i].nombre[0] && barco_tiene_exp(&act, i)) {
        const char *q; float v = ciencia_valor(&act, pa.t, i, &q); ACC(A_EXP, i, v >= 0, exps[i].nombre);
        if (v > 0) snprintf(a[n - 1].v, sizeof a[0].v, "%.1f de ciencia", v); else snprintf(a[n - 1].v, sizeof a[0].v, "%s", v < 0 ? q : "Ya no aporta nada");
    }
    if (lleva(F_PARA)) { int c = para_cerrado(); ACC(A_PARA, 0, c && act.t0 >= 0, "Abrir el paracaídas"); if (!a[n - 1].ok) snprintf(a[n - 1].v, sizeof a[0].v, "%s", c ? "Al caer" : "Ya está fuera"); }
    if (lleva(F_ANTENA)) { ACC(A_ENVIAR, 0, act.nexp > 0, "Enviar los datos"); if (act.nexp) snprintf(a[n - 1].v, sizeof a[0].v, "%d a bordo, a la mitad", act.nexp); else snprintf(a[n - 1].v, sizeof a[0].v, "No hay datos"); }
    if (eva_permitida() && act.t0<0) ACC(A_EVA,0,1,"Salir de la nave");
    #undef ACC
    return n;
}
static void hace(const Accion *a)
{
    char m[240] = ""; if (!viva() && !(a->que==A_NEXO && (act.enlace || nexo_automatico()))) { no("Sin energía: la sonda no responde"); return; }
    switch (a->que) {
    case A_ESCOLTA:
        if (a->exp) {
            if (!pa.libre && act.t0<0) pa.fondos+=2*act.precio;
            escolta_fin(); zoomf=1;
        }
        else {
            int precio=pa.libre?0:2*act.precio;
            if (pa.fondos<precio) { no("Faltan fondos para las dos escoltas"); return; }
            escolta_iniciar(&act,pa.t);
            if (!escolta_ver(0) || !escolta_ver(1)) return;
            pa.fondos-=precio;
            vista.giro=-.14f; vista.alza=.30f;
            zoomf=clampf(52/(tamano*2.25f),1,5);
            aviso(TURQ_,"Dos escoltas en pista");
        }
        sonido(SO_ACEPTAR); menu=M_NO; suelta_x=1; return;
    case A_NEXO:
        if (!act.enlace && !nexo_automatico() && nexo_activo() &&
            (a->exp==3 || (!a->exp && (!nexo_puerto(&act) || !nexo_puerto(nexo_seguida()))))) {
            iniciar_cita(-1); return;
        }
        if (nexo_ejecutar(a->exp)) {
            encuentro_inicio();
            nivel=0; meta=0; sucio=1; menu=M_NO; suelta_x=1;
            hud.sas_pulsado=hud.rueda_tactil=hud.dedo=0;
            guarda_vuelo();
        }
        return;
    case A_EVA:
        if (!eva_permitida()) return;
        guarda_vuelo(); eva_salir(act.piloto[a->exp]); menu=M_NO; nivel=0; meta=0; suelta_x=1;
        return;
    case A_OP:
        if (op_empezar(&act,a->exp)) { sucio=1; menu=M_NO; nivel=0; meta=0; }
        return;
    case A_RECUPERAR: menu = M_NO; recupera(); return;
    case A_PATAS:
        if (act.estado==S_POSADA) { no("Mueve las patas en vuelo"); return; }
        act.patas ^= 1; sonido(SO_TREN); return;
    case A_SOLAR: if (!act.solares && act.qdin > 400) { no("El aire arrancaría los paneles"); return; } act.solares ^= 1; sonido(SO_PIEZA); return;
    case A_PARA: if (!a->ok) { sonido(SO_NO); return; } if (para_arriesga() && !confirma(2, "Muy rápido o muy alto: {X} otra vez")) return; abre_para(); return;
    case A_EXP: { int ok = experimentar(&act, pa.t, a->exp, m, sizeof m); char *d = strstr(m, "  "); if (d) { *d = 0; aviso(TURQ_, "%s", d + 2); } aviso(ok ? TURQ_ : ORO_, "%s", m); sonido(ok ? SO_CIENCIA : SO_NO); return; }
    default: { float x = transmitir(&act, m, sizeof m); aviso(x > 0 ? TURQ_ : ORO_, "%s", m); sonido(x > 0 ? SO_CIENCIA : SO_NO); if (x > 0) guarda_vuelo(); }
    }
}
/* Lista con desplazamiento: devuelve la fila elegida al pulsar X, o -1. */
static void fila(float x, float y, float w, const char *s, const char *v, int sel, int ok)
{
    if (v && !ok && ancho_texto(T_NOR, s) + ancho_texto(T_PEQ, v) > w - 34) v = "Ahora no";
    rect(x, y, w, 32, sel ? CORAL_ : 0x90453022u); u32 c = sel ? 0xff1a1008u : ok ? CREMA_ : 0xff8c7e70u; texto(T_NOR, x + 12, y + 3, c, IZQ, "%s", s); if (v && v[0]) texto(T_PEQ, x + w - 12, y + 6, sel ? c : ok ? TURQ_ : 0xff8c7e70u, DER, "%s", v);
}
/* El panel se abre desde Acciones. Configurar pausa el reloj para
   que se puedan preparar las combinaciones sin perder el periapsis. */
enum { G_CORTE=1, G_RETRO=2, G_PRO=4, G_PATAS=8, G_SOL=16, G_RECOGE=32, G_DATOS=64, G_ENVIA=128 };
static int grupo;
static void ejecutar_grupo(int bits)
{
    if (!viva() || act.enlace || nexo_automatico()) { no("Nave sin control independiente"); return; }
    int hechas=0; char msg[160];
    nivel=0; meta=0;
    if ((bits&G_CORTE) && con_solido()!=2) { act.gas=0; hechas++; }
    if (act.estado==S_VUELO && (bits&(G_PRO|G_RETRO))) {
        pon_sas(bits&G_RETRO?SAS_RETRO:SAS_PRO); hechas++;
    }
    if ((bits&G_PATAS) && lleva(F_PATA) && act.estado==S_VUELO) {
        act.patas=1; sonido(SO_TREN); hechas++;
    }
    if (lleva(F_SOLAR)) {
        if (bits&G_RECOGE) { act.solares=0; hechas++; }
        else if ((bits&G_SOL) && act.qdin<=400) { act.solares=1; hechas++; }
    }
    if (bits&G_DATOS) for (int i=0;i<NEXP;i++)
        if (ciencia_valor(&act,pa.t,i,NULL)>0 && experimentar(&act,pa.t,i,msg,sizeof msg)) hechas++;
    if ((bits&G_ENVIA) && lleva(F_ANTENA) && transmitir(&act,msg,sizeof msg)>0) hechas++;
    if (!hechas) { no("Ninguna acción disponible ahora"); return; }
    menu=M_NO; suelta_x=1; sucio=1; sonido(SO_DATO);
    aviso(TURQ_,"Grupo %d   ·   %d acciones realizadas",grupo+1,hechas);
    guarda_vuelo();
}
static void grupos_dib(void)
{
    static const char *nom[]={"Cortar motor líquido","SAS retrógrado","SAS progrado","Extender patas",
                              "Abrir paneles","Recoger paneles","Registrar experimentos","Transmitir datos"};
    if (en.nue&(B_CIRC|B_START)) { menu=M_ACCIONES; msel=0; return; }
    if (en.nue&(B_L|B_R)) grupo=(grupo+(en.nue&B_R?1:2))%NGRUPOS;
    msel=menu_mover(msel,9);
    for (int i=0;i<3;i++) if (toque_breve(250+154*i,94,152,42)) grupo=i;
    u8 *bits=pa.grupo+grupo;
    int x=en.nue&B_CRUZ;
    for (int j=0;j<9;j++) if (toque_breve(250,142+36*j,460,35)) { msel=j; x=1; }
    if (x && msel==8) { ejecutar_grupo(*bits); return; }
    if (x) {
        *bits^=1u<<msel;
        if (msel==1 || msel==2) *bits&=~(1u<<(3-msel));
        if (msel==4 || msel==5) *bits&=~(1u<<(9-msel));
        sonido(SO_MOVER);
    }
    rect(0,0,960,544,0x990c0906u); panel(235,44,490,456);
    texto(T_NOR,251,56,CREMA_,IZQ,"Grupos de acciones");
    texto(T_PEQ,708,59,GRIS_,DER,"{L} {R}   Cambiar");
    for (int i=0;i<3;i++) {
        rect(250+154*i,94,152,40,i==grupo?TURQ_:PANEL2);
        texto(T_NOR,326+154*i,100,i==grupo?TINTA:GRIS_,CEN,"G%d",i+1);
    }
    for (int j=0;j<9;j++) {
        int y=142+36*j;
        rect(250,y,460,34,j==msel?CORAL_:PANEL2);
        u32 c=j==msel?TINTA:CREMA_;
        texto(T_NOR,262,y+3,c,IZQ,"%s",j==8?"Ejecutar grupo":nom[j]);
        texto(T_PEQ,697,y+6,j==msel?TINTA:(*bits>>j&1)?TURQ_:GRIS_,DER,"%s",j==8?"{X}":(*bits>>j&1)?"SÍ":"-");
    }
    pie("{X} Cambiar o ejecutar    {O} Acciones    ·    Solo se usan las disponibles");
}
static void menu_acciones(int maneja)
{
    Accion a[NEXP+24]; int n = acciones(a), vis = n < 5 ? n : 5; float w = 376, x = ANCHO - w - 8, y = 180, h = 48 + (vis ? vis : 1) * 35;
    if (maneja && !act.enlace && !nexo_automatico()) {
        rect(x,413,w,40,PANEL2);
        texto(T_NOR,x+w/2,419,TURQ_,CEN,"{T} Grupos de acciones");
        if ((en.nue&B_TRI) || toque_breve(x,413,w,40)) {
            if (!pa.configurado) {
                pa.grupo[0]=G_CORTE|G_PRO|G_SOL; pa.grupo[1]=G_CORTE|G_RETRO|G_RECOGE|G_PATAS;
                pa.grupo[2]=G_DATOS; pa.configurado=1;
            }
            msel=8; menu=M_GRUPOS; gesto.tap=0; return;
        }
    }
    if (maneja && gesto.tap) {
        int base = msel > 4 ? msel - 4 : 0;
        if (!origen(x, y, w, h)) en.nue |= B_CIRC;
        else for (int i = 0; i < vis && i + base < n; i++) if (toque_breve(x + 8, y + 40 + i * 35, w - 16, 34)) { msel = base + i; en.nue |= B_CRUZ; }
    }
    if (maneja) { if (n) { msel = msel >= n ? n - 1 : msel; msel = menu_mover(msel, n); } if (en.nue & B_CIRC) { menu = M_NO; sonido(SO_VOLVER); return; } if (en.nue & B_CRUZ && n && !suelta_x) { hace(&a[msel]); if (menu != M_ACCIONES) return; n = acciones(a); if (msel >= n) msel = n ? n - 1 : 0; } }
    int d = msel > 4 ? msel - 4 : 0; panel(x, y, w, h); char lugar[80]; snprintf(lugar, sizeof lugar, "%s, %s", cuerpos[act.cuerpo].nombre, zona_v >= 0 ? zonas[zona_v] : situaciones[sit_v]); texto(T_NOR, x + 14, y + 6, CREMA_, IZQ, "Acciones"); texto(T_PEQ, x + w - 14, y + 9, GRIS_, DER, "%s", lugar);
    if (!n) texto(T_NOR, x + 14, y + 40, GRIS_, IZQ, "Esta nave no tiene nada que hacer");
    for (int i = d; i < n && i < d + 5; i++) fila(x + 8, y + 40 + (i - d) * 35, w - 16, a[i].s, a[i].v, i == msel, a[i].ok);
    if (n > 5) { float a = n * 35 - 5, l = 5 * 35 - 5; rect(x + w - 5, y + 40 + l * d / n, 3, l * l / a, GRIS_); }
}

/* --- textos y cuadros de instrumentos --- */
static void cadencia(float dt)
{
    t_cad += dt; if (t_cad < .25f) return;
    t_cad = 0; net = etapas(&act.v, 9.80665, et, LEN(et)); dvt = 0; for (int i = 0; i < net; i++) dvt += et[i].dv;
    float m = nave_masa(&act.v, NULL, NULL, NULL);
    twr_f = empuje_disponible(&act) / (m * cuerpos[act.cuerpo].g);
    comb_f = comb_etapa(); sit_v = situacion(&act); zona_v = sit_v == 2 || sit_v == 4 ? -1 : zona(act.cuerpo, a_fijo(act.cuerpo, norm(act.r), pa.t));
    calor = 0; for (int i = 0; i < act.v.n; i++) { const Pieza *p = &piezas[act.v.h[i].p]; float m = p->marcas & F_ESCUDO ? 3000 : p->marcas & F_PUNTA ? 1400 : p->cat == C_MANDO ? 1100 : 1200; calor = fmaxf(calor, (act.v.h[i].temp - 300) / (m - 300)); }
    calor = clampf(calor, 0, 1); if (act.estado == S_POSADA) act.g = cuerpos[act.cuerpo].g / 9.80665;
}
/* Reloj de la misión y velocidad del tiempo; la cifra solo sale cuando se acelera. */
static void tiempo_dib(float x, float y)
{
    char s[40], d[16]; u32 c = nivel ? nivel > FISICOS ? TURQ_ : ORO_ : GRIS_; vidrio(x, y, 232, 30);
    for (int i = 0; i < NNIV; i++) { float a = x + 10 + i * 10; tri2(a, y + 9, a, y + 21, a + 8, y + 15, i <= nivel ? c : 0x50b5a698u); }
    if (nivel) { dinero(d, sizeof d, niveles[nivel]); texto(T_NOR, x + 222, y + 2, c, DER, "%sx", d); }
    else if (mapa) { fecha(s, sizeof s, pa.t); texto(T_PEQ, x + 222, y + 5, CREMA_, DER, "%s", s); }
    else if (act.t0 >= 0) { crono(s, sizeof s, pa.t - act.t0); texto(T_PEQ, x + 222, y + 5, CREMA_, DER, "%s", s); }
}
/* Retratos de la tripulación. Solo hablan si les pasa algo. */
static int ocupantes(void) { int n = 0; for (int i = 0; i < 4; i++) n += act.piloto[i] && act.piloto[i] <= NPILOTOS; return n; }
static void tripulacion_dib(float x, float y)
{
    int n = ocupantes(), k = 0; const char *e = NULL; float giro = nivel > FISICOS ? 0 : len(act.w), t = 50;
    int mal = calor > .7f || act.alerta > .75f; u32 c = !viva() || mal ? ROJO_ : ORO_;
    if (!viva()) e = "Sin señal"; else if (n) e = mal ? "¡Miau!" : giro > 1.5f ? "Mareo" : act.g > 5 ? "Aguanta" : NULL;
    float tiembla = act.empuje > 0 && !menu ? sinf(reloj * 47) * fminf(act.g * .25f, 1) : 0;
    for (int i = 0; i < 4; i++) if (act.piloto[i] && act.piloto[i] <= NPILOTOS) { float px = x + k++ * (t + 4); vidrio(px, y, t, t); if (e) rect(px, y + t - 2, t, 2, c); piloto_dib(act.piloto[i], px + 2, y + 2 + tiembla, t - 4, -.14f); }
    if (e) { float a = x + n * (t + 4); vidrio(a, y + 11, ancho_texto(T_PEQ, e) + 16, 28); texto(T_PEQ, a + 8, y + 14, c, IZQ, "%s", e); }
}
static void altura_dib(double vv)
{
    char s[40]; double alt = alt_mar(), agl = alt < 9000 ? barco_altura(&act, pa.t) : 1e9; int cerca = agl < 3000 && act.estado != S_PERDIDA; if (act.estado == S_POSADA || fabs(agl) < .5) agl = 0;
    if (act.estado == S_POSADA) return;
    if (!hud.detalle) {
        metros(s,sizeof s,cerca?agl:alt);
        vidrio(365,8,230,33);
        texto(T_PEQ,376,14,CREMA_,IZQ,"%s%s",cerca?"RAD ":"",s);
        texto(T_PEQ,584,14,cerca && vv<-6-agl*.25?ORO_:TURQ_,DER,fabs(vv)<10?"%+.1f m/s":"%+.0f m/s",fabs(vv)<.05?0:vv);
        return;
    }
    if (fabs(vv) < .05) vv = 0;
    int mal = cerca && act.semi < .5f && vv < -6 - agl * .25; u32 c = mal ? ROJO_ : CREMA_; char v[24]; snprintf(v, sizeof v, fabs(vv) < 99.95 ? "%.1f m/s" : "%.0f m/s", fabs(vv));
    vidrio(380, 8, 200, 58); metros(s, sizeof s, cerca ? agl : alt); texto(T_TIT, 480, 5, CREMA_, CEN, "%s", s);
    float w = ancho_texto(T_PEQ, v), x = cerca ? 390 : 480 - (w + 16) / 2, y = 52; if (vv > 0) tri2(x, y + 4, x + 10, y + 4, x + 5, y - 5, c); else if (vv < 0) tri2(x, y - 4, x + 10, y - 4, x + 5, y + 5, c);
    texto(T_PEQ, x + 16, 41, c, IZQ, "%s", v); if (cerca) texto(T_PEQ, 570, 41, GRIS_, DER, "del suelo");
}
/* Ap y Pe; Pe solo cuando existe, es decir, cuando no pasa por dentro del suelo. Devuelve dónde sigue la columna. */
static float orbita_dib(const Orbita *o)
{
    char s[40], d[40]; double R = cuerpos[act.cuerpo].radio; if (act.estado == S_POSADA) return 8;
    int cae = o->pe < R; float h = cae ? 32 : 58; vidrio(720, 8, 232, h);
    if (isfinite(o->ap)) { metros(s, sizeof s, o->ap - R); duracion(d, sizeof d, t_ap(o)); } else { snprintf(s, sizeof s, "escapa"); d[0] = 0; }
    texto(T_NOR, 730, 9, 0xfff0d060u, IZQ, "Ap"); texto(T_NOR, 760, 9, CREMA_, IZQ, "%s", s); texto(T_PEQ, 942, 13, GRIS_, DER, "%s", d);
    if (!cae) { metros(s, sizeof s, o->pe - R); duracion(d, sizeof d, o->tpe); texto(T_NOR, 730, 35, 0xfff0d060u, IZQ, "Pe"); texto(T_NOR, 760, 35, o->pe < R + cuerpos[act.cuerpo].atm ? ORO_ : CREMA_, IZQ, "%s", s); if (o->tpe >= 0) texto(T_PEQ, 942, 39, GRIS_, DER, "%s", d); }
    return 8 + h + 6;
}
static float nodo_dib(float x, float y, float w)
{
    char s[40], d[40]; double q = len(act.nodo_resto), ini = nodo_ini() - pa.t; int seco = q > dvt + 1; vidrio(x, y, w, 56); rect(x, y, 3, 56, CORAL_);
    texto(T_NOR, x + 12, y + 3, CREMA_, IZQ, "Maniobra"); texto(T_NOR, x + w - 10, y + 3, seco ? ROJO_ : CORAL_, DER, q < 100 ? "%.1f m/s" : "%.0f m/s", q);
    duracion(d, sizeof d, nodo_ej ? t_quemado(q) : nodo_tq); duracion(s, sizeof s, fabs(ini)); if (nodo_ej) snprintf(s, sizeof s, "%s", seco ? "Falta combustible" : "Corta sola al final");
    if (nodo_ej) texto(T_PEQ, x + 12, y + 31, seco ? ROJO_ : TURQ_, IZQ, "%s", s); else if (ini < 0) texto(T_PEQ, x + 12, y + 31, ORO_, IZQ, "¡Enciende!"); else texto(T_PEQ, x + 12, y + 31, ini < 60 ? ORO_ : CREMA_, IZQ, "en %s", s);
    if (!nodo_ej || !seco) texto(T_PEQ, x + w - 10, y + 31, seco ? ROJO_ : GRIS_, DER, seco ? "Falta combustible" : "%s", d); return y + 62;
}
static const Contrato *pendiente(void)
{
    const Contrato *m = NULL; if (pa.libre) return NULL; for (int i = 0; i < NCON; i++) { const Contrato *c = &pa.con[i]; if (!c->activo) continue; if (!m || (c->hito && (!m->hito || c->hito < m->hito))) m = c; } return m;
}
/* El contrato que toca: en la rampa y en la pausa. */
static void encargo_dib(float x, float y, float w)
{
    char s[120]; const Contrato *c = pendiente(); if (!c) return; contrato_texto(c, s, sizeof s); int l = lineas(T_PEQ, s, w - 22); if (l > 3) l = 3;
    vidrio(x, y, w, 10 + l * 21); rect(x, y, 3, 10 + l * 21, ORO_); parrafo(T_PEQ, x + 12, y + 4, w - 20, CREMA_, s);
}
static void etapas_dib(void)
{
    if (nexo_automatico() || act.enlace) {
        vidrio(8,490,232,46);
        texto(T_NOR,20,499,TURQ_,IZQ,act.enlace?"{O} Servicios de puerto":"{O} Asistencia Nexo");
        return;
    }
    static const char *acc[] = {"", "Encender", "Soltar laterales", "Soltar etapa", "Paracaídas"}; int n = net > 5 ? 5 : net, a = siguiente_accion(&act.v), posada = act.estado == S_POSADA, pie_ = n && (n > 1 || posada), seco = !n && !posada && nave_empuja();
    if (!hud.detalle) {
        if (a) {
            vidrio(8,501,166,35);
            texto(T_PEQ,18,508,comb_f<.005f && act.t0>=0?ORO_:CREMA_,IZQ,"{X} %s",acc[a]);
        }
        if (n || seco) {
            int y=a?467:502;
            vidrio(8,y,166,32);
            if (seco) texto(T_PEQ,18,y+6,ORO_,IZQ,"Sin combustible");
            else {
                rect(18,y+13,60,6,TINTA);
                rect(18,y+13,60*clampf(comb_f,0,1),6,comb_f<.15f?ORO_:TURQ_);
                if (et[0].emp<=0 && et[0].emp0>0)
                    texto(T_PEQ,164,y+6,CREMA_,DER,"%.0f s",et[0].t);
                else texto(T_PEQ,164,y+6,CREMA_,DER,"%.0f m/s",et[0].dv);
            }
        }
        return;
    }
    float w = 232, h = (a ? 34 : 0) + (pie_ ? 24 : 0) + (n ? n * 24 + 4 : seco ? 28 : 0), x = 8, y = ALTO - 8 - h; if (!h) return;
    vidrio(x, y, w, h);
    if (seco) texto(T_PEQ, x + 10, y + 4, ORO_, IZQ, "Sin combustible");
    for (int i = 0; i < n; i++) { float fy = y + 4 + (n - 1 - i) * 24, f = i ? 1 : clampf(comb_f, 0, 1); u32 c = i ? GRIS_ : CREMA_; if (!i) rect(x, fy - 1, 3, 23, TURQ_); texto(T_PEQ, x + 10, fy, c, IZQ, "%d", net - i); rect(x + 28, fy + 6, 98, 9, 0xff201610u); rect(x + 28, fy + 6, 98 * f, 9, i ? 0xff786450u : comb_f < .15f ? ORO_ : TURQ_); texto(T_PEQ, x + w - 10, fy, c, DER, "%.0f m/s", et[i].dv); }
    if (pie_) { float fy = y + 4 + n * 24; if (posada) { texto(T_PEQ, x + 10, fy, GRIS_, IZQ, "Empuje/peso"); texto(T_PEQ, x + 138, fy, twr_f < 1.05 ? ROJO_ : CREMA_, DER, "%.2f", twr_f); } else texto(T_PEQ, x + 10, fy, GRIS_, IZQ, "Total"); if (n > 1) texto(T_PEQ, x + w - 10, fy, CREMA_, DER, "%.0f m/s", dvt); }
    int apremia = act.empuje <= 0 && act.t0 >= 0 && !posada && comb_f < .005f; if (a) texto(T_NOR, x + 10, y + h - 31, apremia && fmod(reloj, .8) < .5 ? ORO_ : CREMA_, IZQ, "{X} %s", acc[a]);
}
/* Medidas que solo salen cuando importan y se quedan un momento más, para que no parpadeen. */
static void medidas_dib(float dt)
{
    static float ver[4]; float cap = capacidad(), en_ = cap > 0 ? act.energia / cap : 0, f[4] = {act.g / 12, act.qdin / 45000, calor, en_}; char s[4][24];
    int si[4] = {act.g > 3, act.qdin > 9000, calor > .2f, cap > 0 && (en_ < .5f || !tripulada(&act))}, n = 0; static const char *nom[] = {"Fuerza", "Presión", "Calor", "Energía"};
    u32 c[4] = {act.g > 9 ? ROJO_ : act.g > 5 ? ORO_ : TURQ_, act.alerta > .8f && calor < .7f ? ROJO_ : act.qdin > 25000 ? ORO_ : TURQ_, calor > .75f ? ROJO_ : calor > .45f ? ORO_ : TURQ_, en_ < .2f ? ROJO_ : TURQ_};
    snprintf(s[0], 24, "%.1f G", act.g); snprintf(s[1], 24, "%.0f kPa", act.qdin / 1000); snprintf(s[2], 24, "%.0f %%", calor * 100); snprintf(s[3], 24, "%.0f %%", en_ * 100);
    for (int i = 0; i < 4; i++) { ver[i] = si[i] ? 2 : primero ? 0 : ver[i] - dt; n += ver[i] > 0; }
    if (!n) return;
    float y = ALTO - 44 - (n * 24 + 6); vidrio(736, y, 216, n * 24 + 6); y += 4;
    for (int i = 0; i < 4; i++) if (ver[i] > 0) { texto(T_PEQ, 746, y, GRIS_, IZQ, "%s", nom[i]); rect(814, y + 6, 66, 9, 0xff201610u); rect(814, y + 6, 66 * clampf(f[i], 0, 1), 9, c[i]); texto(T_PEQ, 942, y, c[i] == ROJO_ ? ROJO_ : CREMA_, DER, "%s", s[i]); y += 24; }
}
/* Diez lecturas más, solo si se piden: SELECT mantenido o un toque en la altura. */
static void ampliado(const Orbita *o)
{
    double temp = 0; for (int i = 0; i < act.v.n; i++) temp = fmax(temp, act.v.h[i].temp);
    static const char *const nom[] = {"Masa", "Delta-v", "Empuje", "Fuerza", "Presión", "Temperatura", "Energía", "Inclinación", "Vuelta", "Datos"}; char v[10][40];
    snprintf(v[0], 40, "%.2f t", nave_masa(&act.v, NULL, NULL, NULL)); snprintf(v[1], 40, "%.0f m/s", dvt); snprintf(v[2], 40, "%.0f kN", act.empuje); snprintf(v[3], 40, "%.1f G", act.g); snprintf(v[4], 40, "%.1f kPa", act.qdin / 1000); snprintf(v[5], 40, "%.0f K", temp);
    snprintf(v[6], 40, "%.0f de %.0f", act.energia, capacidad()); snprintf(v[7], 40, "%.1f°", o->incl * 180 / M_PI); if (o->pe > cuerpos[act.cuerpo].radio && isfinite(o->per)) duracion(v[8], 40, o->per); else strcpy(v[8], "-"); snprintf(v[9], 40, "%d de %d", act.nexp, LEN(act.dat));
    vidrio(8, 100, 232, 248); for (int i = 0; i < 10; i++) { texto(T_PEQ, 18, 104 + 24 * i, GRIS_, IZQ, "%s", nom[i]); texto(T_PEQ, 230, 104 + 24 * i, CREMA_, DER, "%s", v[i]); }
}

static void esfera_dib(void)
{
    int orb = referencia_orbital(&act); if (orb != orbital) { orbital = orb; t_modo = 0; } double v = orb ? len(act.vel) : len(barco_vsup(&act)); if (act.estado == S_POSADA && !orb) v = 0;
    V3 up=norm(act.r), eje=eje_nave(), este=norm(v3(-up.y,up.x,0));
    if (len(este)<.5) este=v3(0,1,0);
    V3 norte=cross(up,este);
    double elev=asin(clampd(dot(eje,up),-1,1))*180/M_PI;
    /* En vertical el morro carece de azimut. La escala sigue el techo de cabina. */
    int vertical=fabs(elev)>89.5;
    V3 eje_ref=vertical?qrot(act.q,v3(0,1,0)):eje;
    double az=atan2(dot(eje_ref,este),dot(eje_ref,norte))*180/M_PI;
    if (az<0) az+=360;
    const char *card[]={"N","NE","E","SE","S","SO","O","NO"};
    int motor=nave_empuja();
    int compacta=!hud.detalle && !hud.dedo;
    int posada=compacta && act.estado==S_POSADA && act.t0>=0 && !act.gas;
    /* Los grados se desenvuelven antes de proyectarse para que la cinta
       permanezca continua al cruzar el norte en ambos sentidos. */
    int base=posada?533:compacta?405:390;
    float mitad=compacta?102:143, paso=compacta?1.50f:1.9f;
    int alto=compacta?31:40;
    vidrio(480-mitad,base-alto,2*mitad,alto);
    for (int i=-15;i<=15;i++) {
        int u=((int)round(az/5)+i)*5, deg=(u+360)%360;
        float dx=(u-az)*paso;
        if (fabsf(dx)>mitad-2) continue;
        float x=480+dx;
        int major=!(deg%30), marca=!(deg%90);
        int h=compacta?(major?8:4):(major?11:6);
        rect(x,base-h-1,major?2:1,h,marca?TURQ_:major?CREMA_:GRIS_);
        if (major && fabsf(dx)<mitad-14) {
            if (marca) texto(T_PEQ,x,base-alto+1,TURQ_,CEN,"%s",card[deg/45]);
            else texto(T_PEQ,x,base-alto+1,CREMA_,CEN,"%d",deg);
        }
    }
    tri2(475,base+1,485,base+1,480,base-5,ORO_);
    if (posada) return;
    if (compacta) {
        /* El mando conserva su área táctil aunque la esfera se contraiga. */
        esfera_actitud(&act,pa.t,480,464,45);
        vidrio(551,442,134,94);
        texto(T_PEQ,560,448,GRIS_,IZQ,"%s",orb?"Orb":"Sup");
        texto(T_PEQ,675,448,CREMA_,DER,v<10?"%.1f m/s":"%.0f m/s",v);
        if (vertical) texto(T_PEQ,560,470,TURQ_,IZQ,"Vertical");
        else texto(T_PEQ,560,470,TURQ_,IZQ,"%03d° %s",(int)lround(az)%360,card[(int)lround(az/45)%8]);
        texto(T_PEQ,675,470,CREMA_,DER,"%+d°",(int)lround(elev));
        texto(T_PEQ,560,501,!viva()?ROJO_:act.sas?TURQ_:GRIS_,IZQ,"{C} %s",!viva()?"Sin energía":act.sas?nombre_sas[act.sas]:"SAS");
        if (motor) {
            float gas=act.empuje>0 && con_solido()==2?1:act.gas;
            vidrio(386,406,11,115);
            rect(389,518-108*gas,5,108*gas,act.empuje>0?CORAL_:GRIS_);
            vidrio(325,501,58,33);
            texto(T_PEQ,354,507,CREMA_,CEN,"%.0f %%",100*gas);
        }
        return;
    }
    vidrio(560,396,152,140);
    texto(T_PEQ,570,400,GRIS_,IZQ,"%s",orb?"Órbita":"Suelo");
    texto(T_PEQ,702,400,CREMA_,DER,v<99.95?"%.1f m/s":"%.0f m/s",v);
    texto(T_PEQ,570,426,GRIS_,IZQ,"Rumbo");
    if (vertical) texto(T_PEQ,702,426,ORO_,DER,"Vertical");
    else texto(T_PEQ,702,426,TURQ_,DER,"%03d° %s",(int)lround(az)%360,card[(int)lround(az/45)%8]);
    texto(T_PEQ,570,452,GRIS_,IZQ,"Elevación");
    texto(T_PEQ,702,452,CREMA_,DER,"%+d°",(int)lround(elev));
    if (motor) texto(T_PEQ,570,478,GRIS_,IZQ,"Potencia");
    if (motor) texto(T_PEQ,702,478,ORO_,DER,"%.0f %%",100*(act.empuje>0 && con_solido()==2?1:act.gas));
    esfera_actitud(&act, pa.t, 480, 464, 64);
    if (motor) { rect(385, 407, 14, 114, 0x90b5a698u); rect(386, 408, 12, 112, 0xff201610u); float g = act.gas; int solido = act.empuje > 0 && con_solido() == 2; if (solido) g = 1; rect(388, 518 - 108 * g, 8, 108 * g, act.empuje > 0 ? CORAL_ : GRIS_); }
    if (hud.dedo && (hud.dx || hud.dy)) {
        float x=480+hud.dx*54,y=464+hud.dy*54;
        linea(480,464,x,y,3,ORO_); disco(x,y,8,TINTA); disco(x,y,5,ORO_);
    }
    if (viva()) { texto(T_NOR, 570, 505, act.sas == SAS_NO ? GRIS_ : t_modo < 1 ? CORAL_ : TURQ_, IZQ, "{C} %s", act.sas == SAS_NO ? "SAS" : nombre_sas[act.sas]); } else texto(T_NOR, 570, 505, ROJO_, IZQ, "Sin energía");
}
static int rueda_abierta(void) { return hud.sas_pulsado && (hud.demora >= .24f || hud.elegido >= 0); }
static void instrumentos(const Orbita *o, float dt)
{
    double vv = dot(barco_vsup(&act), norm(act.r)); tiempo_dib(8, 8); vidrio(246, 8, 32, 30); rect(256, 16, 4, 14, CREMA_); rect(264, 16, 4, 14, CREMA_); altura_dib(vv);
    if (rueda_abierta()) return;
    if (!pref.ocultar && (hud.detalle || act.g>5 || calor>.75 || act.alerta>.75 || !viva())) tripulacion_dib(8, 44);
    int entrada=act.v.n && act.estado==S_VUELO && alt_mar()<cuerpos[act.cuerpo].atm &&
                vv<0 && len(barco_vsup(&act))>600;
    int posada=act.estado==S_POSADA && act.t0>=0 && !act.gas;
    if (posada) {
        int n=barco_apoyos(&act,pa.t);
        int agua=es_agua(act.cuerpo,norm(act.rf));
        u32 c=act.patas && n<3 && !agua?ORO_:TURQ_;
        vidrio(351,8,258,54); rect(351,8,3,54,c);
        V3 marca=zona_lunar(&pa,act.cuerpo);
        if (len(marca)>.5) {
            double dist=2*cuerpos[act.cuerpo].radio*asin(fmin(1,.5*len(sub(marca,norm(act.rf)))));
            char s[32]; metros(s,sizeof s,dist);
            texto(T_NOR,480,10,CREMA_,CEN,"%s  ·  Zona %s",cuerpos[act.cuerpo].nombre,s);
        } else texto(T_NOR,480,10,CREMA_,CEN,"%s",cuerpos[act.cuerpo].nombre);
        if (act.patas && !agua)
            texto(T_PEQ,480,36,c,CEN,"TREN   ·   %d / %d apoyos",n,nave_marca(&act.v,F_PATA));
        else texto(T_PEQ,480,36,c,CEN,"%s",agua?"AMERIZAJE":"EN SUPERFICIE");
    }
    if ((entrada && (!avion_es(&act.v) || calor>.2)) || (hud.detalle && act.v.n && lleva(F_ESCUDO))) {
        const Hueco *h=act.v.h+nave_geo(&act.v)->bas[0];
        int escudo=piezas[h->p].marcas&F_ESCUDO;
        float queda=escudo?clampf(h->abla/piezas[h->p].extra,0,1):0;
        double coseno=dot(eje_nave(),norm(barco_vsup(&act)));
        u32 c=!queda?ROJO_:entrada && coseno>-.85?ORO_:TURQ_;
        const char *estado=!escudo?(lleva(F_ESCUDO)?"Cubierto":"Ausente"):!queda?"Agotado":
                           !entrada?"Listo":coseno>-.85?"Gira":"Alineado";
        int datos=entrada && barco_tiene_exp(&act,2);
        if (!hud.detalle) {
            vidrio(8,396,207,datos?53:33); rect(8,396,3,33,c);
            texto(T_PEQ,18,402,CREMA_,IZQ,"Escudo");
            texto(T_PEQ,205,402,c,DER,"%s  %.0f %%",estado,queda*100);
            if (datos) for (int j=0;j<3;j++) rect(18+j*64,434,58,5,(act.hitos>>(24+j))&1?TURQ_:0xff665446u);
        } else {
            int y=350;
            vidrio(8,y,232,datos?112:85); rect(8,y,3,85,c);
            texto(T_PEQ,20,y+6,CREMA_,IZQ,"ESCUDO");
            texto(T_PEQ,229,y+6,c,DER,"%s",estado);
            if (escudo) {
                for (int j=0;j<20;j++) rect(20+10.5f*j,y+34,8.5f,6,queda*20>j?c:TINTA);
                texto(T_PEQ,20,y+50,CREMA_,IZQ,"%.0f K",h->temp);
                texto(T_PEQ,229,y+50,c,DER,"%.0f %% material",queda*100);
            } else texto(T_PEQ,20,y+45,ORO_,IZQ,"%s",lleva(F_ESCUDO)?"Separa la etapa inferior":"Sin protección térmica");
            if (datos) {
                texto(T_PEQ,20,y+81,GRIS_,IZQ,"Perfil Ámbar");
                for (int j=0;j<3;j++) rect(163+j*24,y+88,18,8,(act.hitos>>(24+j))&1?TURQ_:0xff665446u);
            }
        }
    }
    int ala=avion_es(&act.v) && alt_mar()<cuerpos[act.cuerpo].atm && !act.nodo && !hud.detalle;
    int orbital=!ala && (alt_mar()>cuerpos[act.cuerpo].atm || (vv>0 && alt_mar()>5000) || act.nodo || hud.detalle);
    if (ala && !posada) {
        V3 a=qrot(qconj(act.q),barco_vsup(&act));
        float alfa=len(a)<5?0:atan2(-a.y,a.z)*180/M_PI;
        int n=!!escolta_ver(0)+!!escolta_ver(1);
        if (n || act.mach>.1 || fabsf(alfa+4)>15) {
            vidrio(752,8,200,33);
            texto(T_PEQ,763,14,CREMA_,IZQ,"Mach %.2f",act.mach);
            if (fabsf(alfa+4)>15) texto(T_PEQ,941,14,ORO_,DER,"Ataque %+.0f°",alfa);
            else if (n) texto(T_PEQ,941,14,TURQ_,DER,"Ala  %d/3",n+1);
            else texto(T_PEQ,941,14,TURQ_,DER,"%+.1f°",alfa);
        }
    }
    float y = orbital?orbita_dib(o):8; if (act.nodo) nodo_dib(720, y, 232); else if (!ala && menu == M_NO && hud.detalle) encargo_dib(720, y, 232);
    if (hud.detalle) ampliado(o);
    if (!(hud.detalle && lleva(F_ESCUDO)) && (hud.detalle || (!posada && !guia && (!entrada || net)))) etapas_dib();
    if (hud.detalle || act.alerta>.68f || calor>.55f || act.g>6 || (capacidad()>0 && act.energia<capacidad()*.15)) medidas_dib(dt);
    esfera_dib();
    vidrio(736, 506, 105, 30); texto(T_PEQ, 788, 511, CREMA_, CEN, "{T} Mapa"); vidrio(847, 506, 105, 30); texto(T_PEQ, 899, 511, CREMA_, CEN, guia?"{O} Cancelar":"{O} Acciones");
}

static int motor_regulable(void);
static int mapa_motor(void)
{
    return mapa && !edita && !listado && !guia && !nexo_automatico() && !act.enlace &&
           act.estado==S_VUELO && viva() && motor_regulable();
}
static void tactil(void)
{
    if (en.toque!=1 || menu!=M_NO || edita || mapa || hud.sas_pulsado) hud.dedo=0;
    hud.dx=hud.dy=0;
    if (menu != M_NO || edita || listado || hud.sas_pulsado) return;
    if (mapa_motor() && origen(8,390,232,114) && (gesto.tap || en.toque==1)) return;
    if (!mapa && en.toque_nuevo && en.toque==1 && origen(416,396,128,148)) hud.dedo=1;
    if (hud.dedo) {
        float x=en.tx-gesto.x,y=en.ty-gesto.y,r=hypotf(x,y);
        if (r>8) {
            float escala=clampf((r-8)/48,0,1)/r;
            hud.dx=x*escala; hud.dy=y*escala;
        }
        return;
    }
    if (toque_breve(0, 0, 124, 42)) en.nue |= B_ABA;
    else if (toque_breve(124, 0, 118, 42)) en.nue |= B_ARR;
    else if (mapa) {
        if (toque_breve(8, 44, 116, 32)) en.nue |= B_L; else if (toque_breve(124, 44, 116, 32)) en.nue |= B_R;
        else if (origen(0, 76, 960, 437)) { vmapa.giro -= gesto.dx; vmapa.alza = clampf(vmapa.alza + gesto.dy, -1.5f, 1.5f); }
    }
    else if (recuperable() && toque_breve(360, 300, 240, 36)) en.nue |= B_CIRC;
    else if (toque_breve(242, 0, 46, 44)) en.nue |= B_START;
    else if (toque_breve(380, 0, 200, 70) || (hud.detalle && toque_breve(8, 100, 232, 248))) hud.detalle ^= 1;
    else if (toque_breve(730, 500, 114, 44)) en.nue |= B_TRI;
    else if (toque_breve(844, 500, 116, 44)) en.nue |= B_CIRC;
    else if (!guia && (act.estado!=S_POSADA || act.t0<0 || hud.detalle) && toque_breve(0, 498, 244, 46)) en.nue |= nexo_automatico() || act.enlace ? B_CIRC : B_CRUZ;
    else if (toque_breve(416, 396, 128, 148) || toque_breve(560, 476, 152, 68)) { nivel = 0; meta = 0; hud.sas_pulsado = hud.rueda_tactil = 1; hud.demora = .3f; hud.elegido = -1; gesto.tap = 0; }
    else if (nave_empuja() && origen(350, 392, 64, 152)) { if (en.toque == 1) { act.gas = clampf((518 - en.ty) / 108, 0, 1); nivel = 0; meta = 0; } }
    else { vista.giro -= gesto.dx; vista.alza = clampf(vista.alza + gesto.dy, -1.4f, 1.4f); }
}

static void alertas(float dt)
{
    const char *s = NULL; double agl = act.estado == S_VUELO && alt_mar() < 9000 ? barco_altura(&act, pa.t) : 1e9, vv = dot(barco_vsup(&act), norm(act.r));
    if (calor > .8f) s = "¡Calor extremo!"; else if (act.alerta > .75f && calor < .6f) s = "¡Demasiado esfuerzo! Apunta hacia donde vas"; else if (vv < -25 && agl < -vv * 8 && act.semi < .3f) s = para_cerrado() && cuerpos[act.cuerpo].atm > 0 && !para_arriesga() ? "¡Suelo cerca! Abre el paracaídas" : "¡Suelo cerca! Frena"; else if (!viva()) s = "Sin energía: no responde";
    if (!s) return;
    float w = ancho_texto(T_NOR, s) + 40; if (fmod(reloj, .7) < .5) { rect(480 - w / 2, 314, w, 32, 0xd02020a0u); texto(T_NOR, 480, 317, CREMA_, CEN, "%s", s); }
    t_alarma -= dt; if (t_alarma <= 0 && viva()) { sonido(SO_ALARMA); t_alarma = 1.6f; }
}

/* --- consejos de los primeros vuelos: cada uno se aprende al cumplirlo --- */
enum { AY_DESPEGA, AY_INCLINA, AY_ETAPA, AY_CAE, AY_PARA, AY_BAJA, AY_RECUPERA, AY_AP, AY_CIRCULA, AY_ORBITA, AY_CIENCIA };
#define SABE(c) (pa.fase_ayuda >> (8 + (c)) & 1)
#define APRENDE(c) (pa.fase_ayuda |= 1 << (8 + (c)))
static void consejos(const Orbita *o, float dt)
{
    char s[240] = ""; int c = -1; double alt = alt_mar(), R = cuerpos[BRISA].radio, atm = cuerpos[BRISA].atm, vv = dot(barco_vsup(&act), norm(act.r)), cab = dot(eje_nave(), norm(act.r)); int a = siguiente_accion(&act.v), casa = act.cuerpo == BRISA, liq = con_solido() & 1, llega = dvt > 1500 || pa.hechos[2];
    if (avion_es(&act.v)) {
        if (casa && alt-BASE_H_M<18 && act.t0<0 && !escolta_ver(0)) {
            vidrio(8,102,232,90); rect(8,102,3,90,ORO_);
            texto(T_PEQ,20,108,ORO_,IZQ,"PISTA   /   090° E");
            texto(T_PEQ,20,135,CREMA_,IZQ,"{X} Arranca a plena potencia");
            texto(T_PEQ,20,161,CREMA_,IZQ,"Tira de {A} para despegar");
            {
                vidrio(8,196,232,34);
                texto(T_PEQ,20,201,TURQ_,IZQ,"{O} Formar escuadrilla");
            }
        }
        return;
    }
    if (pa.vuelos > 30) return;
    if (act.t0 >= 0) APRENDE(AY_DESPEGA);
    if (act.semi > .02f) APRENDE(AY_PARA);
    if (act.sas > SAS_FIJO || pa.hechos[4]) APRENDE(AY_ORBITA);
    if (act.nexp) APRENDE(AY_CIENCIA);
    if (casa && alt > 12000 && cab < .85 && act.empuje > 0) APRENDE(AY_INCLINA);
    if (pa.hechos[4]) { APRENDE(AY_AP); APRENDE(AY_CIRCULA); }
    if (act.estado == S_POSADA && casa && act.t0 < 0) { if (!SABE(AY_DESPEGA) || pa.vuelos < 2) { c = AY_DESPEGA; snprintf(s, sizeof s, "{X} enciende el motor. {A} inclina la nave y {B} mueve la cámara."); } else if (!SABE(AY_CIENCIA)) { c = AY_CIENCIA; snprintf(s, sizeof s, "{O} hace experimentos. Cada lugar y cada altura dan ciencia nueva."); } }
    else if (recuperable()) { if (pa.vuelos < 6) { c = AY_RECUPERA; snprintf(s, sizeof s, "¡De una pieza! Recupera la nave con {O} para cobrar."); } }
    else if (casa && act.estado == S_VUELO) {
        if (act.semi > .02f) { if (!SABE(AY_BAJA)) { c = AY_BAJA; snprintf(s, sizeof s, "El paracaídas se abre del todo a 1200 m. {^} acelera el tiempo."); if (nivel) APRENDE(AY_BAJA); } }
        else if (vv < -5 && alt < atm * .9 && a == ACC_PARACAIDAS && act.empuje <= 0 && !SABE(AY_PARA)) { c = AY_PARA; if (para_arriesga()) snprintf(s, sizeof s, "Espera a bajar de 400 m/s o el aire rasgará el paracaídas."); else snprintf(s, sizeof s, "¡Ahora! {X} abre el paracaídas."); }
        else if (act.empuje <= 0 && comb_f < .005f && (a == ACC_ENCENDER || a == ACC_SEPARAR) && vv > 0) { if (pa.vuelos < 8) { c = AY_ETAPA; snprintf(s, sizeof s, "Etapa vacía: suéltala con {X}."); } }
        else if (liq && llega && act.empuje > 0 && o->ap - R > atm * 1.4 && o->pe < R && !SABE(AY_AP)) { c = AY_AP; snprintf(s, sizeof s, "Ap ya está fuera del aire. Corta el gas: {L} dos veces."); }
        else if (liq && llega && act.empuje > 0 && alt > 1500 && alt < 40000 && !SABE(AY_INCLINA)) { c = AY_INCLINA; snprintf(s, sizeof s, "Inclínate al este con {A}: unos 45° al pasar de 12 km."); }
        else if (liq && llega && act.empuje <= 0 && o->ap - R > atm && o->pe - R < atm && vv > 0 && dvt > 200 && !SABE(AY_CIRCULA)) { c = AY_CIRCULA; snprintf(s, sizeof s, "Cerca del Ap, SAS en Progrado {C} y gas {R} hasta que Pe pase de %.0f km.", atm / 1000); }
        else if (o->pe - R > atm && isfinite(o->ap) && !SABE(AY_ORBITA)) { c = AY_ORBITA; snprintf(s, sizeof s, "¡En órbita! Para volver, frena en Retrógrado hasta dejar Pe en unos 30 km. {T} abre el mapa."); }
        else if (vv > 0 && act.empuje <= 0 && !llega && a == ACC_PARACAIDAS && !SABE(AY_PARA)) { c = AY_CAE; snprintf(s, sizeof s, "Sin motor, pero aún subes. Al caer, paracaídas con {X}."); }
    }
    if (c != consejo) { consejo = c; t_consejo = 0; } t_consejo += dt;
    if (c < 0 || t_consejo < .3f || t_consejo > 7) return;
    int l = lineas(T_PEQ, s, 208); vidrio(8, 102, 232, 12 + l * 21); rect(8, 102, 3, 12 + l * 21, TURQ_); parrafo(T_PEQ, 20, 107, 212, CREMA_, s);
}

/* --- pausa y pérdida --- */
enum { P_SEGUIR, P_CENTRO, P_RECUPERAR, P_RAMPA, P_HANGAR, P_CONTROLES, P_PERDER };
static void velo(void) { rect(0, 0, ANCHO, ALTO, 0x9014100cu); }
static int caja(const char *ti, const char *const *s, const char *const *v, const int *ok, int n, int extra)
{
    float w = 560, h = 62 + extra + n * 35, x = (ANCHO - w) / 2, y = (ALTO - h) / 2; msel = msel >= n ? n - 1 : menu_mover(msel, n); velo(); panel(x, y, w, h); rect(x, y, w, 3, CORAL_); texto(T_TIT, x + 20, y + 8, CREMA_, IZQ, "%s", ti);
    if (gesto.tap && menu == M_PAUSA && !origen(x, y, w, h)) en.nue |= B_CIRC;
    for (int i = 0; i < n; i++) if (toque_breve(x + 12, y + 50 + extra + i * 35, w - 24, 34)) { msel = i; en.nue |= B_CRUZ; }
    for (int i = 0; i < n; i++) fila(x + 12, y + 50 + extra + i * 35, w - 24, s[i], v[i], i == msel, ok[i]);
    return en.nue & B_CRUZ && !suelta_x;
}
static void abre_tiempo(void)
{
    rapido_ok=rapido_lee(&salto);
    menu=M_TIEMPO; msel=act.estado==S_PERDIDA?2:0; pide=0;
    sonido(SO_ACEPTAR);
}
static void tiempo_menu(void)
{
    int perdido=act.estado==S_PERDIDA;
    if (en.nue&(B_CIRC|B_START)) {
        menu=menu==M_ATRAS?M_TIEMPO:perdido?M_PERDIDA:M_PAUSA;
        msel=pide=0; return;
    }
    if (menu==M_ATRAS) {
        const char *s[NATRAS], *v[NATRAS]; int ok[NATRAS]; char info[NATRAS][128];
        for (int j=0;j<cuantos;j++) {
            int k=indice_atras(j); Instante *i=puntos+k; char a[32],h[32];
            duracion(a,sizeof a,pa.t-i->p.t);
            metros(h,sizeof h,len(i->nave.r)-cuerpos[i->nave.cuerpo].radio);
            snprintf(info[j],sizeof info[j],"%s   %s   ·   hace %s",cuerpos[i->nave.cuerpo].nombre,h,a);
            s[j]=motivo[k]; v[j]=pide==100+j?"Confirmar con {X}":info[j]; ok[j]=1;
        }
        if (caja("Rebobinar el vuelo",s,v,ok,cuantos,0) && confirma(100+msel,NULL)) {
            int k=indice_atras(msel);
            cabeza=(k+1)%NATRAS; cuantos-=msel; restaura(puntos+k);
        }
        return;
    }
    const char *s[]={"Guardado rápido","Cargar vuelo rápido","Rebobinar","Avanzar 30 s","Avanzar 5 min"};
    int libre=grabable(), avanzar=!perdido && libre && !act.empuje && !act.gas && !guia;
    int ok[]={libre,rapido_ok,cuantos>0,avanzar,avanzar};
    char h[32],etiqueta[80],n[32];
    crono(h,sizeof h,salto.p.t);
    snprintf(etiqueta,sizeof etiqueta,"%s   %s",salto.nave.nombre,h);
    snprintf(n,sizeof n,"%d puntos",cuantos);
    const char *v[]={!libre?"No disponible":pide==90?"Confirmar con {X}":"Guardar aquí",
        !rapido_ok?"Vacío":pide==91?"Confirmar con {X}":etiqueta,n,
        avanzar?"Con límites de vuelo":"Detén el empuje",avanzar?"Con límites de vuelo":"Detén el empuje"};
    if (!caja("Tiempo y guardado",s,v,ok,5,0)) return;
    if (!ok[msel]) { sonido(SO_NO); return; }
    if (msel==2) { menu=M_ATRAS; msel=pide=0; return; }
    if (msel>2) { menu=M_NO; ir_hasta(pa.t+(msel==3?30:300),"salto temporal"); return; }
    if (rapido_ok && !confirma(90+msel,NULL)) return;
    if (msel==1) { antes_ok=0; restaura(&salto); inicio_historia(); return; }
    copia_instante(&salto);
    if (!rapido_escribe(&salto)) { rapido_ok=rapido_lee(&salto); aviso(ROJO_,"No se pudo guardar"); return; }
    rapido_ok=1; sonido(SO_ACEPTAR); aviso(TURQ_,"Vuelo rápido guardado"); menu=M_PAUSA; msel=0;
}
static void menu_pausa(void)
{
    int id[8], ok[8], n = 0; const char *s[8], *v[8], *q = no_se_deja();
    #define OP(i, t, o, m) do { id[n] = i; s[n] = t; ok[n] = o; v[n++] = m; } while (0)
    OP(P_SEGUIR, "Seguir volando", 1, ""); if (recuperable()) OP(P_RECUPERAR, "Recuperar la nave", 1, "Fin del vuelo"); if (act.t0 >= 0) OP(P_CENTRO, "Volver al centro espacial", !q, q ? q : "La nave se queda en la flota");
    if (antes_ok) { if (act.t0 >= 0) OP(P_RAMPA, "Volver a la rampa", 1, pide == P_RAMPA + 10 ? "¿Seguro? {X} otra vez" : "Deshace el vuelo"); OP(P_HANGAR, "Volver al hangar", 1, pide == P_HANGAR + 10 ? "¿Seguro? {X} otra vez" : "Deshace el vuelo"); }
    OP(P_CONTROLES, "Ajustes y controles", 1, ""); if (!antes_ok && q && !recuperable() && !act.enlace && !nexo_automatico() && !eva_activa()) OP(P_PERDER, "Dar la nave por perdida", 1, pide == P_PERDER + 10 ? "¿Seguro? {X} otra vez" : tripulada(&act) ? "Se pierde el piloto" : "");
    #undef OP
    if ((en.nue&B_TRI) || toque_breve(488,24,272,44)) {
        menu=M_GUIA; msel=guia?4:0; return;
    }
    if ((en.nue&B_CUAD) || toque_breve(200,24,272,44)) { abre_tiempo(); return; }
    int x = caja(act.nombre, s, v, ok, n, 0); rect(200,24,272,44,PANEL); texto(T_NOR,336,32,TURQ_,CEN,"{C} Tiempo y guardado");
    rect(488,24,272,44,PANEL); texto(T_NOR,624,32,ORO_,CEN,"{T} Piloto automático");
    if (act.t0 >= 0) encargo_dib(200, (ALTO + 62 + n * 35) / 2.f + 8, 560); if (en.nue & (B_CIRC | B_START)) { menu = M_NO; sonido(SO_VOLVER); return; }
    if (!x) return;
    if (!ok[msel]) { sonido(SO_NO); return; }
    int k = id[msel]; if ((k == P_RAMPA || k == P_HANGAR || k == P_PERDER) && !confirma(k + 10, NULL)) return;
    sonido(SO_ACEPTAR); switch (k) { case P_SEGUIR: menu = M_NO; break; case P_CENTRO: menu = M_NO; deja(); break; case P_RECUPERAR: menu = M_NO; recupera(); break; case P_RAMPA: menu = M_NO; deshace(1); break; case P_HANGAR: menu = M_NO; deshace(0); break; case P_CONTROLES: ir_a(PT_CONTROLES); break; case P_PERDER: menu = M_NO; da_por_perdida(); break; }
}
static void menu_perdida(void)
{
    static const char *s[] = {"Volver a la rampa", "Volver al hangar", "Aceptar la pérdida"}, *v[] = {"Deshace el vuelo", "Deshace el vuelo", ""}, *s1[] = {"Continuar"}, *v1[] = {""}; static const int ok[] = {1, 1, 1}; char b[80], a[40];
    if ((en.nue&B_CUAD) || toque_breve(290,78,380,46)) { abre_tiempo(); return; }
    int x = antes_ok ? caja("Nave perdida", s, v, ok, 3, 78) : caja("Nave perdida", s1, v1, ok, 1, 78); float y = (ALTO - (62 + 78 + (antes_ok ? 3 : 1) * 35)) / 2.f + 48;
    rect(290,78,380,46,PANEL); texto(T_NOR,480,88,TURQ_,CEN,"{C} Rebobinar o cargar vuelo");
    texto(T_NOR, 220, y, ORO_, IZQ, "%s", causa[0] ? causa : "Se perdió el contacto"); if (act.t0 >= 0) crono(b, sizeof b, pa.t - act.t0); else snprintf(b, sizeof b, "00:00:00"); metros(a, sizeof a, altmax); texto(T_PEQ, 220, y + 28, GRIS_, IZQ, "Vuelo de %s. Altura máxima %s, velocidad máxima %.0f m/s", b, a, vmax);
    b[0] = 0; for (int i = 0; i < 4; i++) if (act.piloto[i] && act.piloto[i] <= NPILOTOS) { if (b[0]) strncat(b, ", ", sizeof b - strlen(b) - 1); strncat(b, pa.pil[act.piloto[i] - 1].nombre, sizeof b - strlen(b) - 1); } if (b[0]) texto(T_PEQ, 220, y + 49, GRIS_, IZQ, "A bordo: %s", b);
    if (!x) return;
    sonido(SO_ACEPTAR); int k = msel; menu = M_NO; if (antes_ok && k < 2) deshace(k == 0); else da_por_perdida();
}

/* --- mapa --- */
static void nodo_nuevo(void)
{
    if (act.estado != S_VUELO || !nt) { no("En el suelo no hay órbita que cambiar"); return; }
    const Orbita *o = &tr[0].o; double t = isfinite(o->per) && o->e > .005 ? t_ap(o) : isfinite(o->per) ? o->per / 6 : 600, lim = tr[0].fin != FIN_NADA ? tr[0].t1 - pa.t : INFINITY; if (t < 20 && isfinite(o->per)) t = o->per / 6; if (t > lim) t = lim * .5;
    act.nodo = 1; act.nodo_inic = nodo_ej = 0; act.nodo_t = pa.t + fmax(t, 5); act.nodo_dv = v3(0, 0, 0); sucio = 1; edita = 1; esel = 1; sonido(SO_ACEPTAR);
}
/* Incremento de esta pulsación: crece al mantener; L afina y R agranda. */
static double paso_ed(float dt, double fino, double medio, double grueso)
{
    static float t; static float cuenta; int d = (en.pul & B_DER ? 1 : 0) - (en.pul & B_IZQ ? 1 : 0); double u = en.pul & B_L ? fino : en.pul & B_R ? grueso : medio;
    if (!d) { t = 0; cuenta = 0; return 0; } if (t == 0) { t += dt; sonido(SO_MOVER); return d * u; }
    t += dt; if (t < .35f) return 0;
    cuenta += dt * (t < 1.5f ? 12 : t < 3 ? 30 : 60); int n = (int)cuenta; cuenta -= n; return d * u * n;
}
enum { N_TIEMPO, N_PRO, N_NOR, N_RAD, N_IR, N_BORRA, NFIL };
#define NOY 82   /* arriba del editor de maniobras */
static const u32 color_eje[] = {TURQ_, ORO_, 0xffe890dcu, 0xffffc179u};
static const float ux[] = {1,-1,.5f,-.5f,-.5f,.5f};
static const float uy[] = {0,0,-.866f,.866f,-.866f,.866f};

static void circularizar(Barco *b)
{
    int c; V3 r, v;
    nodo_dv_mundo(b, pa.t, &c, &r, &v);
    V3 p = norm(v), n = norm(cross(r, v)), radial = cross(p, n);
    V3 circular = mul(norm(cross(n, r)), sqrt(cuerpos[c].mu / len(r)));
    V3 cambio = sub(circular, v);
    b->nodo_dv = v3(dot(cambio, p), 0, dot(cambio, radial));
}

/* Piloto opcional. Solo actúa sobre SAS, patas y potencia de la etapa
   encendida y la secuencia de reentrada al volver de Nix. */
enum { G_NODO=1, G_FRENO, G_SUELO, G_VIAJE, G_ASCENSO, G_ENTRADA, G_CITA };
static double freno;
static int destino_guia;
static const char *orden;
static char tarea[80];
static int motor_regulable(void)
{
    int hay=0;
    for (int i=0;i<act.v.n;i++) if (motor_tira(&act.v,i)) {
        if (piezas[act.v.h[i].p].marcas&F_SOLIDO) return 0;
        hay=1;
    }
    return hay;
}
static void manual(const char *mensaje)
{
    if (cita.fase || ruta.fase || (guia==G_NODO && nodo_ej && mensaje)) nodo_quita();
    cita=(Cita){0}; ruta=(RutaNix){0};
    guia=0; meta=nivel=0; act.gas=0;
    act.sas=SAS_FIJO; act.qsas=act.q;
    if (mensaje) aviso(TURQ_,"%s",mensaje);
}
static int encuentra(const Tramo *s,int n)
{
    for (int i=1;i<n;i++) if (s[i-1].fin==FIN_ENCUENTRO) return i;
    return 0;
}
static const char *revisar_descenso(void)
{
    const char *error=ruta_apoyos(&act);
    if (error) return error;
    if (act.nodo || act.gas>0 || act.empuje>0) return "Corta gas y borra nodos";
    if (!lleva(F_SOLAR) && !tripulada(&act) && act.energia<120) return "Revisa batería";
    if (!viva() || !motor_regulable()) return "Activa motor líquido";
    if (empuje_disponible(&act)<3*nave_masa(&act.v,NULL,NULL,NULL)) return "Empuje insuficiente";
    if (!net || et[0].dv<ruta_reserva_descenso(act.cuerpo)) return "Falta combustible";
    return NULL;
}
static void tramo_nix(void)
{
    nivel=0; meta=0; act.gas=0;
    if (ruta.solo_ascenso && ruta.fase==R_CIRC) {
        const Cuerpo *c=cuerpos+act.cuerpo;
        Orbita a=orbita(c->mu,act.r,act.vel);
        manual(NULL);
        if (!isfinite(a.per) || a.pe<c->radio+6200 || a.ap>=c->soi) {
            no("Revisa el periapsis"); return;
        }
        aviso(TURQ_,"Órbita de %s   ·   %.1f km",c->nombre,(a.a-c->radio)/1000);
        guarda_vuelo();
        return;
    }
    if (ruta.encuentro && (ruta.fase==R_CAPTURA || ruta.fase==R_CAPTURA_TALOS)) {
        int id=ruta.encuentro-1;
        const Cuerpo *c=cuerpos+act.cuerpo;
        Orbita a=orbita(c->mu,act.r,act.vel);
        if (act.cuerpo!=(ruta.fase==R_CAPTURA_TALOS?BRISA:ruta_luna(&ruta)) ||
            !isfinite(a.per) || a.pe<c->radio+fmax(6000,c->atm) || a.ap>=c->soi) {
            manual("Captura incompleta. Revisa la órbita"); return;
        }
        if (act.cuerpo==BRISA && ruta.destino!=BRISA) {
            ruta=(RutaNix){.fase=R_FIN,.luna=ruta.destino,.destino=ruta.destino,
                .normal=ruta.normal_final,.normal_final=ruta.normal_final,
                .encuentro=ruta.encuentro,.altura=ruta.altura,.aterrizar=ruta.aterrizar};
            tramo_nix();
            return;
        }
        if (ruta.aterrizar) {
            net=etapas(&act.v,9.80665,et,LEN(et));
            const char *error=revisar_descenso();
            if (error) { manual(error); return; }
            recordar("Antes de bajar");
            ruta=(RutaNix){.fase=R_CAPTURA,.luna=act.cuerpo,.aterrizar=1,.marca=zona_lunar(&pa,act.cuerpo)};
            tramo_nix();
            return;
        }
        V3 r,v;
        manual(NULL);
        if (id==DESTINO_ORBITA) {
            aviso(TURQ_,"Órbita de %s   ·   %.1f km",c->nombre,(a.a-c->radio)/1000);
            guarda_vuelo();
            return;
        }
        if (id==NFLOTA) {
            if (!op_orbital(act.cuerpo,pa.t,&r,&v)) { no("Contacto perdido"); return; }
        } else {
            const Barco *b=pa.flota+id;
            if (!b->usada || b->estado!=S_VUELO || b->cuerpo!=act.cuerpo || b->enlace) {
                no("La nave cambió de órbita"); return;
            }
        }
        nexo_marcar(id);
        iniciar_cita(-1);
        return;
    }
    const char *error=ruta.fase>=R_SUBIR?ruta_retorno(&ruta,&act,pa.t):ruta_paso(&ruta,&act,pa.t);
    if (error) { manual(error); return; }
    orden=ruta.nombre;
    if (ruta.fase==R_TRANSITO || ruta.fase==R_VOLVER || ruta.fase==R_SOLTA) {
        guia=G_VIAJE; act.sas=SAS_FIJO; act.qsas=act.q;
        return;
    }
    if (ruta.fase==R_FINAL) {
        guia=G_SUELO; if (lleva(F_PATA)) act.patas=1;
        return;
    }
    V3 r,v;
    kepler(cuerpos[act.cuerpo].mu,act.r,act.vel,ruta.cuando-pa.t,&r,&v);
    V3 p=norm(v), n=norm(cross(r,v)), d=ruta.impulso;
    net=etapas(&act.v,9.80665,et,LEN(et));
    if (!net || len(d)>et[0].dv || ruta.cuando-pa.t<t_quemado(len(d))*.5+3) {
        manual("Ruta · Falta tiempo o combustible"); return;
    }
    act.nodo=1; act.nodo_t=ruta.cuando; act.nodo_inic=nodo_ej=0;
    act.nodo_dv=v3(dot(d,p),dot(d,n),dot(d,cross(p,n)));
    recalcula(); destino_guia=act.cuerpo; guia=G_NODO; act.sas=SAS_NODO;
}
/* Solo se permite activar la etapa siguiente cuando es exclusivamente
   de propulsión regulable. Nunca se desacopla nada durante la cita. */
int cita_motor(void)
{
    if (motor_regulable() && empuje_disponible(&act)>0) return 1;
    if (siguiente_accion(&act.v)!=ACC_ENCENDER) return 0;
    int etapa=siguiente_etapa(&act.v);
    for (int i=0;i<act.v.n;i++) {
        const Hueco *h=act.v.h+i;
        if (motor_tira(&act.v,i)) return 0;
        if (h->eta[0]==etapa && (piezas[h->p].marcas&(F_PARA|F_SEP|F_SOLIDO|F_JET))) return 0;
    }
    return 2;
}

static void tramo_cita(void)
{
    nivel=0; meta=0; act.gas=0;
    if (cita.fase==C_CIERRE) {
        manual(NULL);
        nexo_aproximar();
        return;
    }
    orden=cita.fase==C_SALIDA?"Salida orbital":cita.fase==C_CORRIGE?"Corrección":"Igualar órbita";
    double dv=len(cita.impulso),dt=cita.cuando-pa.t;
    net=etapas(&act.v,9.80665,et,LEN(et));
    if (!net || dv+1>et[0].dv || !motor_regulable()) {
        manual("Encuentro interrumpido. Falta combustible"); return;
    }
    if (dv<.16) { guia=G_CITA; act.sas=SAS_FIJO; act.qsas=act.q; return; }
    if (dt<t_quemado(dv)*.5+3) { manual("Empuje insuficiente para la maniobra"); return; }
    V3 r,v;
    kepler(cuerpos[act.cuerpo].mu,act.r,act.vel,dt,&r,&v);
    V3 p=norm(v), n=norm(cross(r,v)), d=cita.impulso;
    act.nodo=1; act.nodo_t=cita.cuando; act.nodo_inic=nodo_ej=0;
    act.nodo_dv=v3(dot(d,p),dot(d,n),dot(d,cross(p,n)));
    recalcula(); destino_guia=act.cuerpo; guia=G_NODO; act.sas=SAS_NODO;
}

static void traslado(int destino,int identificador,V3 normal,double altura)
{
    int escala=act.cuerpo!=BRISA && destino!=BRISA;
    ruta=(RutaNix){.fase=act.cuerpo==BRISA?R_FIN:R_CIRC,.encuentro=identificador,
                    .luna=act.cuerpo==BRISA?destino:act.cuerpo,.destino=destino,
                    .aterrizar=identificador==RUTA_ORBITA && destinos_aterrizar(),
                    .altura=altura,.normal=escala?plano_lunar(destino):normal,.normal_final=normal};
    act.objetivo=0;
    tramo_nix();
}

static void iniciar_cita(int remoto)
{
    menu=M_NO; suelta_x=1;
    if (guia || !grabable() || act.enlace) { no("Nave ocupada"); return; }
    int motor=cita_motor();
    net=etapas(&act.v,9.80665,et,LEN(et));
    Cita plan;
    int orbitar=remoto==DESTINO_ORBITA;
    const Barco *destino=remoto<0?nexo_seguida():remoto>=NFLOTA?NULL:pa.flota+remoto;
    double minimo,reserva=motor && net?et[0].dv:0;
    const char *error=orbitar?cita_traslado(destinos_astro(),reserva,&minimo):cita_plan(&plan,destino,-1,reserva);
    if (error) { no(error); return; }
    recordar(orbitar?"Antes del viaje":"Antes del encuentro");
    nivel=0; meta=0; sucio=1; soltado=0; listado=0;
    encuentro_inicio();
    camara_libre=0;
    if (!orbitar && plan.fase==C_CIERRE) { nexo_aproximar(); return; }
    if (motor==2) barco_etapa(&act,pa.t);
    if (lleva(F_SOLAR)) act.solares=1;
    if (orbitar) {
        if (destinos_aterrizar()) mapa=0;
        traslado(destinos_astro(),RUTA_ORBITA,v3(0,0,1),destinos_altura());
        return;
    }
    if (plan.fase==C_TRASLADO) {
        traslado(plan.cuerpo,destino?(int)(destino-pa.flota)+1:NFLOTA+1,plan.impulso,0);
        return;
    }
    cita=plan;
    tramo_cita();
}

static void menu_guia(void)
{
    if (en.nue&(B_CIRC|B_START)) { menu=M_PAUSA; msel=0; return; }
    if (sucio) recalcula();
    int k=encuentra(tr,nt);
    const Tramo *s=tr+k;
    const Orbita *o=&s->o;
    int listo=!guia && act.estado==S_VUELO && grabable() && !act.enlace && viva() && motor_regulable();
    int pe=k || (nt && o->e>=1);
    double t=nt?s->t0+(pe?o->tpe:t_ap(o)):0;
    double h=nt?(pe?o->pe:o->ap)-cuerpos[s->cuerpo].radio:0;
    int seguro=nt && isfinite(t) && t>pa.t+3 && t<s->t1+1 && h>techo(s->cuerpo);
    int cerca=act.estado==S_VUELO && alt_mar()<12000 && act.cuerpo!=LUMBRE && act.cuerpo!=VENDAVAL;
    double coste=ruta_presupuesto(&act);
    const char *bloqueo=guia?"Orden en marcha":!coste?"Órbita baja de Talos":act.nodo?"Borra el nodo":
        !listo?"Activa motor líquido":act.gas || act.empuje?"Corta potencia":
        !tripulada(&act) && !lleva(F_SOLAR) && act.energia<550?"Faltan paneles":
        empuje_disponible(&act)<5*nave_masa(&act.v,NULL,NULL,NULL)?"Empuje insuficiente":
        !net || et[0].dv<coste?"Falta combustible":NULL;
    int base=act.estado==S_POSADA,sira=act.cuerpo==NACAR;
    int vuelta=act.cuerpo==GUIJA || sira,ascender=sira && base;
    int bajar=vuelta && act.estado==S_VUELO && nt && isfinite(tr[0].o.per) &&
        tr[0].o.pe>cuerpos[act.cuerpo].radio+12000 && tr[0].o.ap<cuerpos[act.cuerpo].soi;
    const char *razon=bajar?revisar_descenso():NULL;
    if (ascender) {
        coste=350;
        bloqueo=guia?"Orden en marcha":!grabable() || act.enlace?"Nave ocupada":
            !viva() || !motor_regulable()?"Activa motor líquido":
            act.gas || act.empuje?"Corta potencia":dot(eje_nave(),norm(act.r))<.94?"Nave inclinada":
            empuje_disponible(&act)<3*nave_masa(&act.v,NULL,NULL,NULL)?"Empuje insuficiente":
            !net || et[0].dv<coste?"Falta combustible":NULL;
    } else if (vuelta) {
        coste=base?1120:440;
        bloqueo=guia?"Orden en marcha":!grabable() || act.enlace?"Nave ocupada":
            !base && (!nt || o->e>=1 || o->pe<cuerpos[act.cuerpo].radio+6200)?"Órbita lunar estable":
            act.nodo?"Borra el nodo":!viva() || !motor_regulable()?"Activa motor líquido":
            act.gas || act.empuje?"Corta potencia":!ruta_capsula(&act)?"Revisa cápsula":
            sira && !lleva(F_SOLAR) && act.energia<700?"Faltan paneles":
            base && dot(eje_nave(),norm(act.r))<.94?"Nave inclinada":
            empuje_disponible(&act)<5*nave_masa(&act.v,NULL,NULL,NULL)?"Empuje insuficiente":
            !net || et[0].dv<coste?"Falta combustible":NULL;
    }
    char descenso[72];
    if (bajar) snprintf(descenso,sizeof descenso,"~%.0f / %.0f m/s",
                        ruta_reserva_descenso(act.cuerpo),net?et[0].dv:0);
    char margen[72];
    snprintf(margen,sizeof margen,"~%.0f / %.0f m/s",coste,net?et[0].dv:0);
    int acercarse=destinos_hay() && !guia;
    const char *n[]={"Ejecutar maniobra","Entrar en órbita","Frenar 50 m/s",bajar?(len(zona_lunar(&pa,act.cuerpo))>.5?"Bajar a la marca":"Bajar a superficie"):"Aterrizar","Control manual",ascender?"Despegar a órbita":vuelta?"Volver a Talos":"Llévame a Nix","Viajes y encuentros"};
    int ok[]={listo && act.nodo && len(act.nodo_dv)>.2 && nodo_ini()>pa.t-1,
        listo && seguro && !act.nodo,listo && !act.nodo,listo && (bajar?!razon:cerca) && !act.nodo,1,!bloqueo,acercarse && !guia && !nexo_automatico()};
    char astro[72];
    snprintf(astro,sizeof astro,"%s   ·   %s",cuerpos[nt?s->cuerpo:act.cuerpo].nombre,pe?"en Pe":"en Ap");
    const char *v[]={act.nodo?"Orientar y encender":"Crea un nodo en el mapa",
        act.nodo?"Borra o ejecuta el nodo":seguro?astro:"Sin paso seguro",
        referencia_orbital(&act)?"Velocidad orbital":"Respecto al suelo",bajar?(razon?razon:descenso):cerca?"Descenso final":"Por debajo de 12 km",
        guia || nexo_automatico()?"Cancelar orden":"Volver al vuelo",bloqueo?bloqueo:margen,acercarse?"Elegir destino":""};
    int x=caja("Piloto automático",n,v,ok,acercarse?7:6,0);
    panel(200,434,560,54);
    texto(T_PEQ,480,440,(msel==6 || (msel==5?!bloqueo:listo))?TURQ_:ORO_,CEN,"%s",msel==6?"Calcula la salida, corrige el rumbo e iguala la órbita.":msel==3 && bajar?"Frena en órbita y busca suelo firme. Usa tres o más patas.":msel==5?(ascender?"Despega de Sira y circulariza a unos 24 km.":vuelta?"Separa el motor al llegar. Requiere escudo y paracaídas.":"Talos a Nix   ·   Salida, captura y alunizaje en una etapa"):listo?"Usa combustible de la etapa activa. No separa piezas.":"En vuelo, activa un motor líquido con combustible.");
    texto(T_PEQ,480,461,CREMA_,CEN,msel==6?"Elige una nave o una órbita. Corta el gas primero.":"{O} Cancela la orden en vuelo. Comprueba el margen de frenado.");
    if (!x) return;
    if (!ok[msel]) { sonido(SO_NO); return; }
    if (msel==6 && acercarse) {
        destinos_abrir(); menu=M_DESTINOS;
        return;
    }
    if (msel==4) { if (nexo_automatico()) nexo_ejecutar(0); if (guia) manual("Control manual"); menu=M_NO; return; }
    recordar("Antes de orden");
    if (msel==5) {
        if (lleva(F_SOLAR)) act.solares=1;
        if (vuelta) ruta.luna=act.cuerpo;
        if (vuelta && base) {
            ruta.solo_ascenso=ascender;
            ruta.fase=R_SUBIR; guia=G_ASCENSO; orden=ascender?"Despegue de Sira":"Despegue de Nix";
            ruta.salida=pa.t;
        } else {
            if (vuelta) ruta.fase=R_CIRC;
            tramo_nix();
        }
    } else if (msel<=1) {
        if (msel==1) {
            act.nodo=1; act.nodo_t=t; act.nodo_inic=0;
            act.nodo_dv=v3(0,0,0); circularizar(&act);
            if (len(act.nodo_dv)<.2) { nodo_quita(); aviso(TURQ_,"Órbita casi circular"); menu=M_NO; return; }
        }
        recalcula();
        if (nodo_ini()<pa.t-1 || !net || len(act.nodo_dv)>et[0].dv+1) {
            aviso(ORO_,"Falta tiempo o combustible. Revisa el nodo");
            menu=M_NO; mapa=1; return;
        }
        destino_guia=msel?s->cuerpo:-1;
        if (msel) snprintf(tarea,sizeof tarea,"Órbita de %s",cuerpos[destino_guia].nombre);
        else snprintf(tarea,sizeof tarea,"Maniobra");
        orden=tarea; guia=G_NODO; act.sas=SAS_NODO;
    } else if (msel==2) {
        orden="Frenando"; guia=G_FRENO;
        freno=fmin(50,fmax(0,len(referencia_orbital(&act)?act.vel:barco_vsup(&act))-2));
    } else if (bajar) {
        if (lleva(F_SOLAR)) act.solares=1;
        ruta=(RutaNix){.fase=R_CAPTURA,.luna=act.cuerpo,.aterrizar=1,.marca=zona_lunar(&pa,act.cuerpo)};
        tramo_nix();
    } else {
        orden="Aterrizaje"; guia=G_SUELO;
        if (lleva(F_PATA)) act.patas=1;
    }
    act.gas=0; menu=M_NO; nivel=0; meta=0; mapa=listado=0; soltado=0; suelta_x=1;
    sonido(SO_ACEPTAR);
}
static void ascenso_nix(void)
{
    nivel=0; meta=0;
    const Cuerpo *n=cuerpos+act.cuerpo;
    if (act.estado==S_PERDIDA || !viva() || !motor_regulable() || pa.t-ruta.salida>320) {
        manual("Ascenso interrumpido"); return;
    }
    double h=barco_altura(&act,pa.t);
    V3 u=norm(act.r),este=norm(v3(-u.y,u.x,0));
    if (h>35) act.patas=0;
    Orbita o=orbita(n->mu,act.r,act.vel);
    if (o.ap>n->radio+24000) {
        act.gas=0; guia=G_VIAJE;
        return;
    }
    double ang=1.53*sqrt(clampd((h-60)/9000,0,1));
    V3 dir=mad(mul(u,cos(ang)),este,sin(ang));
    V3 eje=eje_nave(),giro=cross(eje,dir);
    act.sas=SAS_FIJO; act.qsas=act.q;
    if (len(giro)>1e-8)
        act.qsas=qmul(qaxis(norm(giro),atan2(len(giro),dot(eje,dir))),act.q);
    act.gas=clampd((ruta.solo_ascenso?5:14)*nave_masa(&act.v,NULL,NULL,NULL)/fmax(.001,empuje_disponible(&act)),0,1);
}
static void entrar_talos(void)
{
    act.gas=0; meta=0; nivel=1;
    act.sas=ruta.fase==R_PARA?SAS_NO:SAS_RETRO;
    if (act.estado!=S_VUELO) return;
    double h=alt_mar();
    if (ruta.fase==R_REENTRA && h>cuerpos[BRISA].atm+50 && barco_en_railes(&act)) {
        Orbita o=orbita(cuerpos[BRISA].mu,act.r,act.vel);
        double dt=t_radio(&o,cuerpos[BRISA].radio+50000);
        if (dt>20) { meta=pa.t+dt-15; meta_que="reentrada"; }
    }
    if (h<9000) {
        double suelo=barco_altura(&act,pa.t);
        if (suelo<150) nivel=0;
        if (ruta.fase==R_REENTRA && suelo<4800 && len(barco_vsup(&act))<265 && !para_arriesga()) {
            if (!para_cerrado()) { manual("Paracaídas no disponible"); return; }
            abre_para(); act.sas=SAS_NO; ruta.fase=R_PARA; orden="Paracaídas";
        }
    }
}
static void guiar(float dt)
{
    if (ruta.encuentro && ruta.encuentro<=NFLOTA) {
        const Barco *b=pa.flota+ruta.encuentro-1;
        if (!b->usada || b->estado!=S_VUELO || b->cuerpo!=ruta.destino) {
            manual("El destino abandonó su órbita"); return;
        }
    }
    if (cita.fase) {
        V3 r,v;
        if (!cita_contacto(&cita,&r,&v)) { manual("Destino perdido"); return; }
        if (guia==G_CITA) {
            act.gas=0;
            if (act.empuje>0) return;
            if (cita.fase==C_FRENA && cita.cuando>pa.t+.1) {
                meta=cita.cuando; meta_que="encuentro"; return;
            }
            const char *error=cita_siguiente(&cita);
            if (error) manual(error);
            else tramo_cita();
            return;
        }
    }
    if (guia==G_ASCENSO) { ascenso_nix(); return; }
    if (guia==G_ENTRADA) { entrar_talos(); return; }
    if (act.estado!=S_VUELO) { manual(NULL); return; }
    if (!viva() || !motor_regulable()) { manual("Sin energía o sin motor. Control manual"); return; }
    double a=empuje_disponible(&act)/nave_masa(&act.v,NULL,NULL,NULL);
    if (!(a>.001)) { manual("Sin empuje"); return; }
    V3 eje=eje_nave();
    act.gas=0;
    if (guia==G_VIAJE) {
        if (act.empuje>0) return;
        if (ruta.fase==R_VOLVER && act.cuerpo==ruta_luna(&ruta) && pa.t<ruta.cuando-.1) {
            meta=ruta.cuando; meta_que="esfera de Talos"; return;
        }
        if (ruta.fase==R_SOLTA) {
            const Cuerpo *c=cuerpos+BRISA;
            Orbita o=orbita(c->mu,act.r,act.vel);
            if (alt_mar()>300000) {
                double d=t_radio(&o,c->radio+300000);
                if (d<0) { manual("Revisa la trayectoria de entrada"); return; }
                meta=pa.t+d+1; meta_que="separación"; return;
            }
            if (!ruta_capsula(&act) || o.pe<c->radio+17000 || o.pe>c->radio+33000) {
                manual("Revisa escudo y trayectoria"); return;
            }
            nivel=0; meta=0; act.solares=0; act.patas=0; recordar("Antes de separar");
            int ev=neventos;
            barco_etapa(&act,pa.t); sucesos(ev,0,1e9); sucio=1; t_cad=9;
            guia=G_ENTRADA; ruta.fase=R_REENTRA; orden="Reentrada";
            act.referencia=REF_SUP; act.sas=SAS_RETRO;
            return;
        }
        if (ruta.fase==R_TRANSITO && act.cuerpo==BRISA && pa.t<ruta.cuando-.1) {
            meta=ruta.cuando; meta_que=ruta_luna(&ruta)==NACAR?"esfera de Sira":"esfera de Nix"; return;
        }
        tramo_nix();
        return;
    }
    if (guia==G_NODO) {
        if (!act.nodo) { manual(NULL); return; }
        act.sas=SAS_NODO;
        double queda=nodo_ini()-pa.t;
        if (!nodo_ej && queda>16 && !act.empuje && barco_en_railes(&act)) {
            meta=nodo_ini()-15; meta_que="prepara la maniobra";
            return;
        }
        meta=0; nivel=0;
        if (queda>0 && !nodo_ej) return;
        if (destino_guia>=0 && act.cuerpo!=destino_guia) { manual("El encuentro ha cambiado"); return; }
        if (!nodo_ej && queda < -12) { manual("Se pasó el encendido"); return; }
        if (nodo_ej && pa.t>act.nodo_t+fmax(nodo_tq,15)) {
            manual("Maniobra interrumpida. Revisa el mapa"); nodo_quita(); return;
        }
        if (dot(eje,norm(act.nodo_resto))>.997 || nodo_ej) {
            if (!nodo_ej) { nodo_ej=1; nodo_min=1e9; }
            act.gas=1;
        }
        return;
    }
    nivel=0; meta=0;
    if (guia==G_FRENO) {
        act.sas=SAS_RETRO;
        if (freno<.1 || len(referencia_orbital(&act)?act.vel:barco_vsup(&act))<2) { manual("Frenado completado"); return; }
        if (dot(eje,barco_objetivo(&act,pa.t,SAS_RETRO))>.995)
            act.gas=clampd(freno/(a*dt),0,1);
        return;
    }
    /* Descenso regulado por altura real, margen de empuje y deriva lateral. */
    V3 z=norm(act.r),v=barco_vsup(&act);
    double g=cuerpos[act.cuerpo].mu/dot(act.r,act.r),vv=dot(v,z);
    if (a<g*1.03) { manual("El empuje no supera el peso"); return; }
    double h=fmax(0,barco_altura(&act,pa.t));
    /* Dejar que los apoyos se asienten sin pulsos de motor. */
    if (h<.28 && len(v)<2.6) return;
    double limite=fmin(90,sqrt(1.44+fmax(0,h-2)*fmin(4,(a-g)*.8)));
    double vertical=clampd(g+(-limite-vv)*1.5,0,a);
    V3 lateral=mad(v,z,-vv);
    /* Evitar tumbar la nave por una deriva leve durante la caída libre. */
    if (ruta.fase==R_FINAL && (h<1100 || len(ruta.marca)>.5)) {
        if (len(ruta.sitio)<.5) ruta_sitio(&ruta,&act,pa.t);
        V3 destino=a_inercial(act.cuerpo,ruta.sitio,pa.t);
        V3 error=mul(mad(destino,z,-dot(destino,z)),cuerpos[act.cuerpo].radio);
        double limite_lado=fmin(3.2,fmax(0,(h-12)*.032));
        if (len(ruta.marca)>.5) limite_lado=fmin(24,fmax(0,(h-9)*.026));
        lateral=mad(lateral,error,-fmin(.24,limite_lado/fmax(.001,len(error))));
    }
    double lado=fmin(len(lateral)*.55,a*.78);
    if (len(lateral)<8) lado=fmin(lado,vertical*.55);
    V3 fuerza=mul(z,vertical);
    if (lado>.001) fuerza=mad(fuerza,norm(lateral),-lado);
    V3 objetivo=len(fuerza)>.01?norm(fuerza):z;
    V3 x=qrot(act.q,v3(1,0,0)), y=cross(objetivo,x);
    if (len(y)<.01) y=cross(objetivo,qrot(act.q,v3(0,1,0)));
    y=norm(y);
    act.sas=SAS_FIJO; act.qsas=qbase(cross(y,objetivo),y,objetivo);
    if (dot(eje,objetivo)>.87) act.gas=clampd(len(fuerza)/a,0,1);
}
static void prevision(void)
{
    const Tramo *p=nn?tn:tr; int n=nn?nn:nt;
    if (!n) return;
    int k=encuentra(p,n); const Tramo *s=p+k;
    const Cuerpo *c=cuerpos+s->cuerpo;
    double h=s->o.pe-c->radio;
    int riesgo=s->fin==FIN_AIRE || s->fin==FIN_IMPACTO || (s->o.tpe>=0 && h<c->atm);
    int ligada=s->o.e<1 && s->o.ap<c->soi && !riesgo && s->fin==FIN_NADA;
    char hora[40],altura[32],detalle[96];
    const char *tipo=riesgo?(c->atm>0?"Atmósfera":"Impacto"):ligada?"Órbita cerrada":s->fin==FIN_ENCUENTRO?"Encuentro":k?"Sobrevuelo":"Escape";
    duracion(hora,sizeof hora,s->t0-pa.t); metros(altura,sizeof altura,h);
    if (k) snprintf(detalle,sizeof detalle,"Entrada en %s   ·   Pe %s",hora,altura);
    else if (!riesgo && !ligada && s->o.tpe>0 && h>0)
        snprintf(detalle,sizeof detalle,"Circularizar en Pe   %.0f m/s",fabs(s->o.h/s->o.pe-sqrt(c->mu/s->o.pe)));
    else snprintf(detalle,sizeof detalle,"Pe %s   ·   e %.3f",altura,s->o.e);
    u32 color=riesgo?ROJO_:ligada?TURQ_:ORO_;
    vidrio(284,8,392,64); rect(284,8,4,64,color);
    texto(T_NOR,480,12,color,CEN,"%s   ·   %s",c->nombre,tipo);
    texto(T_PEQ,480,40,CREMA_,CEN,"%s",detalle);
}

static void mover_nodo(Barco *b, double **valor)
{
    if (en.toque != 1) { hud.arrastre = 0; return; }
    if (en.toque_nuevo) {
        hud.arrastre = 0;
        if (en.ty>=449 && en.tx>=266 && en.tx<=694) return;
        if (en.ty < 68 || en.ty >= ALTO - 30 || (en.tx < 240 && en.ty >= NOY + 172)) return;
        if (en.tx < 240 && en.ty >= NOY + 36 && en.ty < NOY + 172) {
            esel = (int)((en.ty - NOY - 36) / 34);
            return;
        }
        hud.inicio_x = en.tx;
        hud.inicio_y = en.ty;
        if (hud.visible) for (int i = 0; i < 6; i++) {
            if (hypotf(en.tx-hud.nx-ux[i]*57, en.ty-hud.ny-uy[i]*57) > 24) continue;
            hud.arrastre = i + 2;
            esel = i / 2 + 1;
            hud.inicio_valor = *valor[esel];
            return;
        }
        hud.arrastre = mapa_instante(b,pa.t,en.tx,en.ty,35)>0 ? 1 : -1;
    }
    if (hud.arrastre >= 2) esel = (hud.arrastre-2)/2 + 1;
    if (hud.arrastre == 1) {
        double punto = mapa_instante(b, pa.t, en.tx, en.ty, 42);
        if (punto > 0) { b->nodo_t = punto; esel = 0; }
    } else if (hud.arrastre < 0) {
        vmapa.giro -= gesto.dx;
        vmapa.alza = clampf(vmapa.alza+gesto.dy,-1.5f,1.5f);
    } else if (hud.arrastre >= 2) {
        int i = hud.arrastre - 2;
        float delta = (en.tx-hud.inicio_x)*ux[i] + (en.ty-hud.inicio_y)*uy[i];
        double dv = delta * (1 + fabsf(delta) * .023f);
        *valor[i/2 + 1] = round(hud.inicio_valor + (i % 2 ? -dv : dv));
    }
}

static void mandos_nodo(void)
{
    float x,y;
    hud.visible = mapa_punto(act.cuerpo, nodo_r, &x, &y);
    if (!hud.visible) return;
    hud.nx = clampf(x, 386, 876);
    hud.ny = clampf(y, 150, 378);
    linea(x, y, hud.nx, hud.ny, 2, CREMA_);
    for (int i = 0; i < 6; i++) {
        float px = hud.nx + 57 * ux[i], py = hud.ny + 57 * uy[i];
        int eje = 1 + i / 2;
        u32 color = color_eje[eje];
        linea(hud.nx, hud.ny, px, py, 5, TINTA);
        linea(hud.nx, hud.ny, px, py, 2, color);
        disco(px, py, 17, TINTA);
        disco(px, py, 14, color);
        if (esel == eje) arco(px, py, 17, 19, 0, 6.284f, CREMA_);
        linea(px-6, py, px+6, py, 3, TINTA);
        if (!(i % 2)) linea(px, py-6, px, py+6, 3, TINTA);
    }
    disco(hud.nx, hud.ny, 12, TINTA);
    arco(hud.nx, hud.ny, 7, 10, 0, 6.284f, CREMA_);
    disco(hud.nx, hud.ny, 4, CORAL_);
}

static void nodo_edita(float dt)
{
    if (!act.nodo) { edita = 0; return; }
    double *valor[] = {&act.nodo_t,&act.nodo_dv.x,&act.nodo_dv.y,&act.nodo_dv.z};
    mover_nodo(&act,valor);
    if (hud.arrastre>0 && esel<=N_RAD) {
        if (esel) *valor[esel] = clampd(*valor[esel],-20000,20000);
        else act.nodo_t = clampd(act.nodo_t,pa.t+5,pa.t+4e8);
        sucio=1;
    }
    if ((en.nue&B_SELECT) || toque_breve(8,NOY+292,232,39)) {
        circularizar(&act);
        esel=N_PRO; sucio=1;
    }
    for (int i=N_IR;i<=N_BORRA;i++) if (toque_breve(14,NOY+36+34*i,220,34)) {
        esel=i; en.nue|=B_CRUZ;
    }
    esel = menu_mover(esel, NFIL); double x = esel == N_TIEMPO ? paso_ed(dt, 1, 10, 120) : esel <= N_RAD ? paso_ed(dt, .1, 1, 10) : 0;
    if (x != 0 && nodo_ej) { nodo_ej = 0; }
    if (x != 0) { double *d[] = {&act.nodo_t, &act.nodo_dv.x, &act.nodo_dv.y, &act.nodo_dv.z}; *d[esel] += x; if (esel) *d[esel] = clampd(round(*d[esel] * 10) / 10, -20000, 20000); else act.nodo_t = clampd(act.nodo_t, pa.t + 5, pa.t + 4e8); sucio = 1; act.nodo_inic = 0; }
    if (en.nue & B_CRUZ && !suelta_x) {
        if (esel == N_IR) { ir_hasta(nodo_ini() - 15, "prepara la maniobra"); edita = 0; } else if (esel == N_BORRA) { nodo_quita(); if (act.sas == SAS_NODO) pon_sas(SAS_FIJO); sonido(SO_VOLVER); return; }
        else { encuentro_confirmar(); edita=0; if (len(act.nodo_dv)>.01) pon_sas(SAS_NODO); else nodo_quita(); }
    }
}
static int foco_sig(int f, int d) { return (f + 1 + d + NCUERPOS + 1) % (NCUERPOS + 1) - 1; }
static void mapa_enfoca(int f) { vmapa.foco = f; int c = f < 0 ? act.cuerpo : f; vmapa.dist = c == LUMBRE ? cuerpos[BRISA].a * 3.2 : c == act.cuerpo ? fmax(cuerpos[c].radio * 4.5, len(act.r) * 2.6) : cuerpos[c].radio * 7; sonido(SO_MOVER); }
static int destinos(double *t, const char **s)
{
    int n = 0; if (act.estado != S_VUELO || !nt) return 0; const Orbita *o = &tr[0].o; if (act.nodo && !nodo_ej) { t[n] = nodo_ini() - 15; s[n++] = "Maniobra"; }
    double cita=nexo_paso_previsto();
    if (cita>pa.t+21) { t[n]=cita-20; s[n++]="Encuentro Nexo"; }
    if (isfinite(o->per)) { t[n] = pa.t + t_ap(o) - 1; s[n++] = "Punto más alto (Ap)"; } if (o->tpe > 1 && o->pe > cuerpos[act.cuerpo].radio) { t[n] = pa.t + o->tpe - 1; s[n++] = "Punto más bajo (Pe)"; }
    if (tr[0].fin == FIN_ENCUENTRO || tr[0].fin == FIN_ESCAPE) { t[n] = tr[0].t1 + 2; s[n++] = "Cambio de esfera"; } return n;
}
static int permite_zona(void)
{
    return sistema_talos(act.cuerpo) && !edita && !listado && !guia &&
           !act.enlace && !nexo_automatico() && !op_en_curso() && !nodo_ej;
}
static void controles_mapa(float dt)
{
    if (permite_zona() && ((en.nue&B_SELECT) || toque_breve(250,8,194,44))) {
        int c=luna_marcable(vmapa.foco)?vmapa.foco:act.cuerpo==NACAR?NACAR:GUIJA;
        zona_abrir(c); nivel=0; meta=0; menu=M_ZONA; gesto.tap=0; en.nue=0;
        return;
    }
    vmapa.dist = clampd(vmapa.dist * exp(en.ly * dt * 2.4 - (en.toque > 1 ? en.pellizco * .006 : 0)), cuerpos[vmapa.foco < 0 ? act.cuerpo : vmapa.foco].radio * (vmapa.foco < 0 ? .02 : 1.4), 3e11);
    if (en.nue & B_TRI || (en.nue & B_CIRC && !edita && !listado)) { if (edita && len(act.nodo_dv)<.01) nodo_quita(); mapa = edita = listado = 0; sonido(SO_VOLVER); return; }
    if (listado) { double t[5]; const char *s[5]; int n = destinos(t, s); for (int i=0;i<n;i++) if (toque_breve(298,210+i*35,364,34)) { lsel=i; en.nue|=B_CRUZ; }
        if (!n || en.nue & B_CIRC || toque_breve(290,210+35*n,380,40)) { listado = 0; sonido(SO_VOLVER); return; } if (lsel >= n) lsel = 0; lsel = menu_mover(lsel, n); if (en.nue & B_CRUZ && !suelta_x) { ir_hasta(t[lsel], s[lsel]); listado = 0; } return; }
    if (edita) {
        if (en.nue & (B_CUAD | B_CIRC)) {
            if (en.nue & B_CIRC) { act=sin_editar; encuentro_inicio(); }
            else { encuentro_confirmar(); if (len(act.nodo_dv)<.01) nodo_quita(); }
            edita=0; sucio=1; sonido(SO_VOLVER); return;
        }
        nodo_edita(dt); return;
    }
    if (mapa_motor()) {
        int izquierda=en.pul&B_IZQ,derecha=en.pul&B_DER;
        int dedo=en.toque==1 && origen(8,419,232,43);
        int corta=(izquierda && derecha) || (en.toque==1 && origen(8,462,111,42));
        int max=en.toque==1 && origen(129,462,111,42);
        if (izquierda || derecha || dedo || corta || max) {
            /* Un toque de cruceta ajusta un punto, mantener permite barrer.
               Al pedir motor se abandona la propagación en raíles. */
            nivel=0; meta=0;
            float paso=(en.nue&(B_DER|B_IZQ))?.01f:dt*.47f;
            act.gas=corta?0:max?1:dedo?clampf((en.tx-22)/204,0,1):
                clampf(act.gas+(derecha?paso:-paso),0,1);
            return;
        }
        if (toque_breve(8,390,232,114)) return;
    }
    if (en.nue & B_L) mapa_enfoca(foco_sig(vmapa.foco, -1));
    if (en.nue & B_R) mapa_enfoca(foco_sig(vmapa.foco, 1));
    if (en.nue & B_ARR) mas_tiempo(1);
    if (en.nue & B_ABA) mas_tiempo(-1);
    double punto = toque_breve(0,104,960,410) && act.estado==S_VUELO ?
        mapa_instante(&act, pa.t, gesto.x, gesto.y, 24) : -1;
    if ((en.nue&B_CUAD) || punto>0) {
        if (nexo_automatico() || act.enlace) { no(act.enlace?"Desacopla antes de planificar":"Cancela primero la aproximación"); return; }
        if (nodo_ej) { no("Termina el encendido antes de editar"); return; }
        encuentro_inicio(); sin_editar=act; hud.arrastre=hud.visible=0;
        if (act.nodo) { edita=1; esel=N_TIEMPO; sonido(SO_ACEPTAR); }
        else nodo_nuevo();
        if (edita) {
            meta=0; nivel=0;
            if (punto>0) { act.nodo_t=fmax(pa.t+5,punto); sucio=1; }
        }
    }
    if (en.nue & B_CRUZ && !suelta_x) { double t[5]; const char *s[5]; if (destinos(t, s)) { listado = 1; lsel = 0; sonido(SO_ACEPTAR); } else no(act.estado == S_POSADA ? "En el suelo, acelera con {^}" : "No hay adónde ir"); }
}
static float ficha(float x, float y, float w, const Tramo *s, int n, int plan)
{
    char a[40], b[40]; int l = 0; struct { char t[96]; u32 c; } f[8];
    for (int i = 0; i < n && l < 6; i++) {
        const Cuerpo *c = &cuerpos[s[i].cuerpo]; double pe = s[i].o.pe - c->radio;
        if (i) { duracion(b, sizeof b, s[i].t0 - pa.t); snprintf(f[l].t, sizeof f[l].t, "%s%s en %s", i > 1 && s[i].cuerpo == s[0].cuerpo ? "De vuelta a " : "", c->nombre, b); f[l++].c = CREMA_; if (s[i].cuerpo != LUMBRE && (s[i].o.nu < 0 || s[i].fin != FIN_ESCAPE)) { metros(a, sizeof a, pe); if (pe < 0) snprintf(f[l].t, sizeof f[l].t, "   choca con el suelo"); else snprintf(f[l].t, sizeof f[l].t, "   %s %s", pe < c->atm ? "entra en el aire," : "pasa a", a); f[l++].c = pe < c->atm || pe < 0 ? ORO_ : TURQ_; } }
        else if (plan) { metros(a, sizeof a, s[i].o.ap - c->radio); metros(b, sizeof b, pe); snprintf(f[l].t, sizeof f[l].t, "Ap %s", isfinite(s[i].o.ap) ? a : "escapa"); f[l++].c = CREMA_; snprintf(f[l].t, sizeof f[l].t, "Pe %s", pe < 0 ? "bajo el suelo" : b); f[l++].c = pe < c->atm ? ORO_ : CREMA_; }
    }
    if (!l) return y;
    vidrio(x, y, w, 32 + l * 21); texto(T_PEQ, x + 12, y + 5, plan ? CORAL_ : 0xfff0d060u, IZQ, plan ? "Tras la maniobra" : "Próximos encuentros"); for (int i = 0; i < l; i++) texto(T_PEQ, x + 12, y + 26 + i * 21, f[i].c, IZQ, "%s", f[i].t); return y + 38 + l * 21;
}
static void mapa_dib(const Orbita *o)
{
    char s[64], d[96]; escena_mapa(&act, pa.t, &vmapa, tr, nt, tn, nn);
    if (act.nodo && act.nodo_inic && act.estado == S_VUELO) { /* marca del nodo, con la cámara de escena_mapa */
        V3 mira = norm(v3(-cos(vmapa.giro) * cos(vmapa.alza), -sin(vmapa.giro) * cos(vmapa.alza), -sin(vmapa.alza))), base = cuerpo_abs(act.cuerpo, pa.t), f = vmapa.foco < 0 ? add(base, act.r) : cuerpo_abs(vmapa.foco, pa.t), p = mad(f, mira, -vmapa.dist); Cam c = camara(p, mira, v3(0, 0, 1), .8f, .05f, 5000); float x, y;
        if (proyecta(&c, sub(add(base, nodo_r), p), &x, &y) && x > -20 && x < ANCHO + 20 && y > -20 && y < ALTO + 20) { disco(x, y, 9, 0xff20140eu); arco(x, y, 6, 9, 0, 6.2832f, CORAL_); disco(x, y, 3, CREMA_); }
    }
    if (luna_marcable(vmapa.foco)) zona_dibujar(vmapa.foco);
    if (permite_zona()) {
        vidrio(250,8,194,41);
        texto(T_NOR,347,14,TURQ_,CEN,"{E} Aterrizaje");
    }
    tiempo_dib(8, 8); vidrio(8, 44, 232, 32); texto(T_NOR, 18, 47, CREMA_, IZQ, "%s", vmapa.foco < 0 ? act.nombre : cuerpos[vmapa.foco].nombre); texto(T_PEQ, 230, 50, GRIS_, DER, "{L} {R}");
    if (edita && act.nodo) {
        prevision();
        mandos_nodo();
        static const char *nom[] = {"Tiempo", "Progrado", "Normal", "Radial", "Ir hasta la maniobra", "Borrar la maniobra"};
        const float x=8, y=NOY, w=232;
        vidrio(x,y,w,NFIL*34+127);
        texto(T_NOR,x+12,y+5,CREMA_,IZQ,"Maniobra");
        texto(T_NOR,x+w-12,y+5,ORO_,DER,"%.1f m/s",len(act.nodo_dv));
        for (int i=0;i<NFIL;i++) {
            d[0]=0;
            if (i==N_TIEMPO) duracion(d,sizeof d,act.nodo_t-pa.t);
            else if (i<=N_RAD) snprintf(d,sizeof d,"%+.1f m/s",i==1?act.nodo_dv.x:i==2?act.nodo_dv.y:act.nodo_dv.z);
            float yy=y+36+i*34;
            u32 c=i<=N_RAD?color_eje[i]:CORAL_;
            rect(x+6,yy,w-12,32,i==esel?c:0x80453022u);
            rect(x+6,yy,4,32,c);
            texto(T_PEQ,x+18,yy+5,i==esel?TINTA:CREMA_,IZQ,"%s",nom[i]);
            texto(T_PEQ,x+w-14,yy+5,i==esel?TINTA:c,DER,"%s",d);
        }
        duracion(s,sizeof s,nodo_tq);
        if (len(act.nodo_dv)>dvt+1) texto(T_PEQ,20,y+246,ROJO_,IZQ,"Solo quedan %.0f m/s",dvt);
        else texto(T_PEQ,20,y+246,GRIS_,IZQ,"Encendido   %s",s);
        if (nn) texto(T_PEQ,20,y+271,CREMA_,IZQ,"Inclinación   %.1f°",tn[0].o.incl*180/M_PI);
        texto(T_NOR,20,y+297,TURQ_,IZQ,"{E} Circularizar");
    } else if (act.nodo) nodo_dib(8, 82, 232);
    float y = 8; if (act.estado == S_VUELO) { y = orbita_dib(o); if (o->pe >= cuerpos[act.cuerpo].radio) { vidrio(720, y, 232, 50); texto(T_PEQ, 730, y + 3, GRIS_, IZQ, "Inclinación"); texto(T_PEQ, 942, y + 3, CREMA_, DER, "%.1f°", o->incl * 180 / M_PI); duracion(s, sizeof s, o->per); texto(T_PEQ, 730, y + 24, GRIS_, IZQ, "Vuelta"); texto(T_PEQ, 942, y + 24, CREMA_, DER, "%s", isfinite(o->per) ? s : "no vuelve"); y += 56; } }
    y = ficha(720, y, 232, tr, nt, 0); if (nn) ficha(720, y, 232, tn, nn, 1);
    if (listado) { double t[5]; const char *q[5]; int n = destinos(t, q); panel(290, 170, 380, 50 + n * 35); texto(T_NOR, 306, 176, CREMA_, IZQ, "Avanzar hasta…"); for (int i = 0; i < n; i++) { duracion(s, sizeof s, t[i] - pa.t); fila(298, 210 + i * 35, 364, q[i], s, i == lsel, 1); } }
    if (mapa_motor()) {
        vidrio(8,390,232,114);
        rect(8,390,3,68,act.gas>0?ORO_:TURQ_);
        texto(T_PEQ,21,397,CREMA_,IZQ,"{<} MOTOR {>}");
        texto(T_PEQ,229,397,act.gas>0?ORO_:TURQ_,DER,"%.0f kN   %.0f %%",act.empuje,act.gas*100);
        rect(22,433,204,6,TINTA);
        rect(22,433,204*act.gas,6,ORO_);
        for (int j=0;j<=4;j++) rect(22+51*j,429,1,14,GRIS_);
        disco(22+204*act.gas,436,6,CREMA_);
        rect(12,462,107,38,PANEL2); rect(129,462,107,38,PANEL2);
        texto(T_PEQ,65,470,CORAL_,CEN,"CORTAR");
        texto(T_PEQ,182,470,TURQ_,CEN,"MÁXIMO");
    }
    if (guia) pie("{T} Volver a la nave     {O} Cancelar piloto automático"); else if (listado) pie("{X} Ir    {O} Cancelar"); else if (edita) pie("{X} Aceptar    {O} Deshacer    {<} {>} Ajustar    {L} Fino    {R} Grueso"); else pie(act.nodo ? "{C} Editar maniobra    {X} Avanzar hasta…    {L} {R} Centrar    {T} Nave" : "{C} Crear maniobra    {X} Avanzar hasta…    {L} {R} Centrar    {T} Nave");
}

/* --- cuadro --- */
static void sonido_motor(int mudo)
{
    float m = 0, a = clampf(densidad(act.cuerpo, alt_mar()) / 1.225f, 0, 1); int s = 0; if (!mudo && act.empuje > 0 && act.v.n) { m = clampf(.35f + act.empuje / 900, .35f, 1) * fmaxf(.25f, act.gas); s = con_solido() & 2; if (s) m = fmaxf(m, .6f); }
    audio_vuelo(m, a, s != 0, mudo ? 0 : clampf(act.qdin / 30000, 0, 1));
}
static int sana(void) { double x = act.r.x + act.r.y + act.r.z + act.vel.x + act.vel.y + act.vel.z + act.w.x + act.w.y + act.w.z + act.q.w + act.q.x + act.q.y + act.q.z + pa.t; return isfinite(x) && len(act.r) > 1; }
void vuelo_suspendido(void)
{
    if (!en_vuelo || act.estado==S_PERDIDA) return;
    if (edita) { act=sin_editar; edita=0; sucio=1; }
    nivel=0; meta=0; listado=0; pide=0;
    menu=M_PAUSA; msel=0; suelta_x=1;
    memset(&hud,0,sizeof hud); hud.detalle=pref.detalle;
    audio_vuelo(0,1,0,0);
}
/* Al entrar en formación, deja los dos vehículos en cuadro. El stick
   derecho y el gesto de cámara devuelven el control al jugador. */
static void encuadre_final(float dt,double horizonte)
{
    if (nexo_automatico()<2 || camara_libre || menu!=M_NO) return;
    if (hypot(en.rx,en.ry)>.18 || (en.toque==1 && fabs(gesto.dx)+fabs(gesto.dy)>.001)) {
        camara_libre=1;
        return;
    }
    V3 r,v;
    const Barco *b=nexo_seguida();
    if (b) r=b->r;
    else if (!op_orbital(act.cuerpo,pa.t,&r,&v)) return;
    V3 d=sub(r,act.r);
    if (len(d)>500 || len(d)<40) return;
    V3 up=norm(act.r),este=norm(cross(v3(0,0,1),up)),norte=cross(up,este);
    double giro=atan2(dot(d,norte),dot(d,este))-.33;
    double alza=.09-asin(clampd(dot(norm(d),up),-1,1))-.84*horizonte;
    double k=1-exp(-dt*2);
    vista.giro+=remainder(giro-vista.giro,2*M_PI)*k;
    vista.alza+=(clampd(alza,-1.5,1.5)-vista.alza)*k;
}

void vuelo_cuadro(float dt)
{
    static Barco buena; static double t_buena;
    if (!en_vuelo) { ir_a(PT_BASE); if (act.v.n) escena_vuelo(&act, pa.t, &vista, 0); d2_fin(); audio_vuelo(0, 1, 0, 0); return; }
    if (act.estado != S_PERDIDA && !eva_activa() && !op_remoto()) tactil();
    if (nexo_automatico() || act.enlace) { hud.rueda_tactil=hud.sas_pulsado=hud.dedo=0; }
    V3 e = v3(0, 0, 0); if (suelta_x && !(en.pul & B_CRUZ)) suelta_x = 0;
    if (en.nue & B_CRUZ && suelta_x) suelta_x = 0;
    t_etapa -= dt; t_pide -= dt; if (t_pide <= 0) pide = 0;
    t_modo += dt; if (act.estado == S_PERDIDA) { mapa = 0; if (menu < M_PERDIDA) menu = M_NO; t_perdida += dt; if (t_perdida > 2.4f && menu < M_PERDIDA) { menu = M_PERDIDA; msel = 0; suelta_x = 1; } }
    else if (menu == M_NO && en.nue & B_START) { if (edita) {act=sin_editar; edita=0; sucio=1;} menu = M_PAUSA; gesto.tap = 0; hud.sas_pulsado = hud.rueda_tactil = 0; hud.pulsacion_select = 0; msel = 0; sonido(SO_ACEPTAR); en.nue &= ~B_START; en.rep = 0; }
    int mandos = act.estado != S_PERDIDA && !eva_activa();
    if (menu==M_NO || menu==M_ACCIONES) {
        if (act.t0>=0) recordar(NULL);
        if (!eva_activa() && !op_remoto()) {
        float *g = mapa ? &vmapa.giro : &vista.giro, *z = mapa ? &vmapa.alza : &vista.alza; *g += en.rx * dt * (mapa ? 2.2f : -2.4f); if (fabsf(*g) > 6.2832f) *g -= copysignf(6.2832f, *g); *z = clampf(*z + en.ry * dt * (mapa ? -1.6f : 1.6f), mapa ? -1.5f : -1.3f, 1.5f);
        }
        if (mandos && !mapa && menu==M_NO && (op_mando() || op_remoto())) {
            nivel=0; meta=0; hud.pulsacion_select=hud.dedo=hud.sas_pulsado=0;
        }
        else if (guia) {
            if ((en.nue&(B_CIRC|B_CRUZ|B_CUAD|B_L|B_R|B_ABA)) ||
                (!mapa && (fabs(en.lx)>.25 || fabs(en.ly)>.25 || hud.dedo)) ||
                (ruta.fase && !mapa && !hud.detalle?toque_breve(8,108,232,92):toque_breve(302,84,356,cita.fase?65:42))) {
                manual("Control manual"); suelta_x=1;
            } else if (en.nue&B_TRI) mapa=!mapa;
        }
        else if (mandos) { if (mapa) controles_mapa(dt); else if (menu == M_ACCIONES) { e = v3(-curva(en.ly), -curva(en.lx), 0); if (!viva()) e = v3(0, 0, 0); } else controles_vuelo(dt, &e); }
        if (sana()) { buena = act; t_buena = pa.t; }
        if (sucio && (!edita || t_tray > .08f || !nt || !en.toque)) recalcula();
        if (nexo_automatico() || act.enlace) { act.gas=0; e=v3(0,0,0); }
        if (op_en_curso() || nexo_automatico()) { if (nivel>FISICOS) nivel=FISICOS; meta=0; }
        if (guia) guiar(dt);
        double previo=pa.t, empuje=guia==G_FRENO?act.gas*empuje_disponible(&act)/nave_masa(&act.v,NULL,NULL,NULL):0;
        if (!edita) avanza(dt, e);
        if (escolta_ver(0) || escolta_ver(1)) {
            escolta_paso(&act,previo,pa.t-previo);
            if (!escolta_ver(0) && !escolta_ver(1))
                aviso(ORO_,"Vuelo en solitario");
        }
        if (guia==G_FRENO) freno-=empuje*(pa.t-previo);
        if (ruta.fase && act.estado==S_POSADA && guia!=G_ASCENSO)
            manual(act.cuerpo==BRISA?"Talos · Bienvenidos a casa":act.cuerpo==NACAR?"Sira · Contacto confirmado":"Nix · Contacto confirmado");
        else if (ruta.fase && guia==G_NODO && !act.nodo && act.estado==S_VUELO) {
            guia=G_VIAJE; nivel=0; meta=0;
        } else if (cita.fase && guia==G_NODO && !act.nodo && act.estado==S_VUELO) {
            guia=G_CITA; nivel=0; meta=0;
        } else if (guia && guia!=G_ASCENSO && (act.estado!=S_VUELO || (guia==G_NODO && !act.nodo))) manual(NULL);
        if (nexo_paso(pa.t-previo)) { nivel=0; sucio=1; guarda_vuelo(); }
        if (nexo_automatico() && t_tray>.25f) sucio=1;
        if (eva_activa() && eva_paso(pa.t-previo)) {
            sucio=1; suelta_x=1; guarda_vuelo(); aviso(TURQ_,"De vuelta a bordo");
        }
        if (op_avanza(&act,pa.t)) {
            if (act.objetivo>NCUERPOS && !op_rumbo(&act,pa.t,NULL)) {
                act.objetivo=0;
                if (act.sas==SAS_OBJ || act.sas==SAS_OPOST) pon_sas(SAS_FIJO);
            }
            guarda_vuelo();
        }
        if (!sana()) { act = buena; act.w = v3(0, 0, 0); act.gas = act.empuje = 0; pa.t = t_buena; neventos = 0; sucio = 1; }   /* nunca se sigue con números rotos */
        t_tray += dt; int cambia = act.estado == S_VUELO && (act.empuje > 0 || act.qdin > .5 || (alt_mar() < techo(act.cuerpo) && !barco_en_railes(&act))); if (cambia && t_tray > (mapa || act.nodo ? .3f : 1)) sucio = 1;
        if (nt && act.estado == S_VUELO && tr[0].cuerpo == act.cuerpo) { tr[0].r = act.r; tr[0].v = act.vel; tr[0].t0 = pa.t; tr[0].o = orbita(cuerpos[act.cuerpo].mu, act.r, act.vel); if (tr[0].fin == FIN_NADA && !solapa) tr[0].t1 = pa.t + (isfinite(tr[0].o.per) ? tr[0].o.per : 1e9); else if (pa.t > tr[0].t1 + 5 && t_tray > .5f) sucio = 1; }
        if (!edita && act.nodo && !nodo_ej && act.empuje <= 0 && pa.t > act.nodo_t + fmax(60, nodo_tq)) { nodo_quita(); if (act.sas == SAS_NODO) { act.sas = SAS_FIJO; act.qsas = act.q; } aviso(ORO_, "La maniobra ha pasado de largo"); }
        if (nodo_ej && act.empuje <= 0 && len(act.nodo_resto) < 1) acaba_nodo();
        registrar_entrada(&act);
        if (!pa.libre && act.t0>=0 && act.estado!=S_PERDIDA) {
            if ((act.cuerpo==GUIJA || act.cuerpo==NACAR) && act.estado==S_POSADA) {
                int logro=act.cuerpo==NACAR?FARO_SIRA:FARO_TREN;
                if (!(pa.logros&(1u<<logro)) && barco_apoyos(&act,pa.t)>=3) faro(logro);
            }
            if (alt_mar()>=5000 && act.cuerpo==BRISA) faro(FARO_VUELO);
            if (act.cuerpo==GUIJA && act.estado==S_POSADA) faro(FARO_NIX);
            if (act.cuerpo==BRISA && barco_en_railes(&act) && nt && tr[0].o.pe>cuerpos[BRISA].radio+cuerpos[BRISA].atm &&
                tr[0].o.ap<cuerpos[BRISA].soi && tr[0].o.e<1) {
                faro(FARO_ORBITA);
                if (nexo_puerto(&act) && act.solares && nave_marca(&act.v,F_ANTENA) && nave_marca(&act.v,F_SOLAR)) faro(FARO_PUERTO);
            }
        }
        altmax = fmax(altmax, alt_mar()); vmax = fmax(vmax, len(barco_vsup(&act)));
        t_contrato += dt; if (t_contrato > .5f && act.estado != S_PERDIDA && act.t0 >= 0) { char m[200]; t_contrato = 0; if (contratos_revisar(&act, pa.t, m, sizeof m)) { char *d = strstr(m, ": "); if (d) { aviso(CREMA_, "%s", d + 2); d[0] = 0; } aviso(ORO_, "%s", m); sonido(SO_CONTRATO); guarda_vuelo(); } }
        escena_eventos(&act, pa.t); if (!edita) escena_simular(&act, pa.t, nivel > FISICOS ? dt : dt * niveles[nivel]); neventos = 0; cadencia(dt); sonido_motor(0);
    } else { neventos = 0; audio_vuelo(0, 1, 0, 0); }
    if (!en_vuelo) { escena_vuelo(&act, pa.t, &vista, 0); d2_fin(); return; }
    Orbita o = orbita(cuerpos[act.cuerpo].mu, act.r, act.vel);
    if (eva_activa()) {
        Vista fuera=eva_camara();
        escena_vuelo(&act,pa.t,&fuera,0); d2_fin();
        if (menu==M_NO) { eva_hud(); avisos_dib(105); }
    } else if (menu==M_ZONA) {
        int c=zona_editar(dt);
        if (c) {
            menu=M_NO; suelta_x=1;
            if (c>0) {
                int ir=c>=NCUERPOS;
                if (ir) c-=NCUERPOS;
                mapa_enfoca(c);
                V3 u=zona_lunar(&pa,c);
                if (len(u)>.5) {
                    V3 p=a_inercial(c,u,pa.t);
                    vmapa.giro=atan2(p.y,p.x); vmapa.alza=asin(clampd(p.z,-1,1));
                    vmapa.dist=cuerpos[c].radio*3.4;
                }
                if (guarda_vuelo())
                    aviso(TURQ_,"%s   ·   %s",cuerpos[c].nombre,len(u)>.5?"Zona fijada":"Zona automática");
                else aviso(ORO_,"Zona activa. Pendiente de guardar el vuelo");
                if (ir) {
                    en.nue=en.rep=0; gesto.tap=0;
                    if (c!=act.cuerpo) {
                        destinos_suelo(c); menu=M_DESTINOS;
                    } else if (isfinite(o.per) && o.pe>cuerpos[c].radio+12000 && o.ap<cuerpos[c].soi) {
                        menu=M_GUIA; msel=3;
                    } else no("Necesitas una órbita con Pe sobre 12 km");
                }
            }
        }
        avisos_dib(120);
    } else if (mapa) {
        mapa_dib(&o);
        if (!listado && act.nodo && !ruta.encuentro) encuentro_dib(nn?tn:tr,nn?nn:nt,edita);
        if (!edita && !listado && !act.nodo && !ruta.encuentro) {
            eva_mapa(vmapa.foco<0?act.cuerpo:vmapa.foco);
            if (nexo_activo()) { nexo_mapa(); nexo_hud(1); }
            else if (nexo_automatico()) { op_mapa(&act,pa.t); nexo_hud(1); }
            else { op_mapa(&act,pa.t); if (!act.nodo) op_hud(&act,1); }
        }
        avisos_dib(ruta.fase || cita.fase?156:guia?132:74);
    }
    else {
        float q = fmaxf(3, nave_alto(&act.v) + nave_ancho(&act.v) * .5f + (act.semi > .3f && act.estado == S_VUELO ? 9 : 0)); if (act.estado != S_PERDIDA) tamano += (q - tamano) * clampf(dt * 1.6f, 0, 1); vista.dist = clampf(tamano * 2.5f * zoomf, 5, 4000);
        /* Conserva el horizonte al subir sin cambiar el ángulo elegido a mano. */
        double horizonte = acos(clampd(cuerpos[act.cuerpo].radio/len(act.r),0,1));
        encuadre_final(dt,horizonte);
        Vista cam = vista;
        cam.alza = clampf(vista.alza + .84f*horizonte, -1.5f, 1.5f);
        cam.dist = fmaxf(5, vista.dist * .9f);
        escena_vuelo(&act, pa.t, &cam, primero); d2_fin();
        if (op_remoto() && act.estado!=S_PERDIDA) op_pantalla();
        else if (act.estado != S_PERDIDA) {
            instrumentos(&o, dt);
            if (!rueda_abierta() && !menu && !hud.detalle && !act.nodo) {
                if (nexo_activo() || nexo_automatico()) nexo_hud(0); else op_hud(&act,0);
            }
            if (rueda_abierta()) dib_selector();
            else { alertas(dt); if (!hud.detalle && menu == M_NO && !guia && (act.estado!=S_POSADA || (act.t0<0 && avion_es(&act.v)))) consejos(&o, dt); if (menu == M_ACCIONES) menu_acciones(1); }
            if (recuperable() && menu == M_NO) { rect(360, 300, 240, 36, CORAL_); texto(T_NOR, 480, 305, 0xff1a1008u, CEN, "{O} Recuperar la nave"); }
        }
        avisos_dib(ruta.fase || cita.fase?156:guia?132:74); primero = 0;
    }
    if (guia && menu==M_NO) {
        if (cita.fase) {
            panel(302,84,356,65); rect(302,84,3,65,TURQ_);
            char quedan[40];
            duracion(quedan,sizeof quedan,fmax(0,cita.ruta.llegada-pa.t));
            texto(T_PEQ,316,92,TURQ_,IZQ,"%s",cita.nombre);
            texto(T_PEQ,645,92,GRIS_,DER,"%s",quedan);
            texto(T_NOR,316,114,CREMA_,IZQ,"%s",orden);
            texto(T_PEQ,645,119,ORO_,DER,"{O} Cancelar");
        } else if (ruta.fase && !mapa && !hud.detalle) {
            vidrio(8,108,232,92); rect(8,108,3,92,TURQ_);
            int regreso=ruta.fase>=R_SUBIR;
            texto(T_PEQ,20,115,TURQ_,IZQ,"AUTO   /   %s",regreso && !ruta.solo_ascenso?"TALOS":ruta_luna(&ruta)==NACAR?"SIRA":"NIX");
            if (ruta.aterrizar || ruta.solo_ascenso) texto(T_PEQ,228,115,GRIS_,DER,ruta.aterrizar?"Suelo":"Órbita");
            else if (ruta.encuentro) texto(T_PEQ,228,115,GRIS_,DER,ruta.encuentro==RUTA_ORBITA?"Órbita":"Encuentro");
            else texto(T_PEQ,228,115,GRIS_,DER,"%d / %d",regreso?ruta.fase-R_SUBIR+1:ruta.fase-(ruta.fase>R_AFINA),regreso?8:9);
            texto(T_NOR,20,138,CREMA_,IZQ,"%s",orden);
            if (len(ruta.marca)>.5 && ruta.fase==R_FINAL) {
                double d=len(sub(a_fijo(act.cuerpo,norm(act.r),pa.t),ruta.marca))*cuerpos[act.cuerpo].radio;
                texto(T_PEQ,20,169,ORO_,IZQ,"Zona %.0f m",d);
            } else if (len(ruta.sitio)>.5 && !regreso) texto(T_PEQ,20,169,ORO_,IZQ,"Suelo %.1f°",ruta.pendiente);
            else if (net && ruta.fase<R_REENTRA) texto(T_PEQ,20,169,ORO_,IZQ,"%.0f m/s",et[0].dv);
            texto(T_PEQ,229,169,GRIS_,DER,"{O} Cancelar");
        } else {
            vidrio(302,84,356,42);
            texto(T_NOR,480,91,TURQ_,CEN,"%s    {O} Cancelar",orden);
        }
    }
    if (menu==M_GRUPOS) grupos_dib();
    else if (menu==M_DESTINOS) {
        int accion=destinos_cuadro();
        if (accion==-3) iniciar_cita(DESTINO_ORBITA);
        else if (accion>0) iniciar_cita(accion-2);
        if (accion==-1) { menu=M_GUIA; msel=6; }
        if (accion==-2) { menu=M_NO; suelta_x=1; }
    }
    else if (menu==M_GUIA) menu_guia();
    else if (menu == M_PAUSA) menu_pausa(); else if (menu == M_PERDIDA) menu_perdida(); else if (menu==M_TIEMPO || menu==M_ATRAS) tiempo_menu();
    d2_fin();
}
