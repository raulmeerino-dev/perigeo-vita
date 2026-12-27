#include "nave.h"
#define G0 9.80665
#define E_ROTO 16   /* paracaídas rasgado: ya no se abre */
const char *categorias[NCATS] = {"Mando", "Tanques", "Motores", "Estructura", "Laterales", "Ciencia"};
const char *nombre_sas[NSAS] = {"Manual", "Estable", "Progrado", "Retrógrado", "Normal", "Antinormal", "Radial fuera", "Radial dentro", "Maniobra", "Objetivo", "Antiobjetivo"};
const Pieza piezas[NPIEZAS] = {
 {"cap_gorrion","Cápsula Gorrión","Un piloto, sin lujos. Aguanta caídas suaves.",C_MANDO,0,1.25f,0.625f,1.05f,0.85f,0,0,0,0,600,0,0,60,1,0},
 {"cap_albatros","Cápsula Albatros","Tres pilotos y sitio para estirar las patas.",C_MANDO,0,2.5f,1.25f,1.75f,2.7f,0,0,0,0,3800,11,0,200,3,0},
 {"cab_garza","Cabina Garza","Cabina ligera para posarse donde no hay aire.",C_MANDO,0,1.25f,1.25f,1.3f,0.9f,0,0,0,0,2600,8,0,90,2,0},
 {"sonda_mirlo","Sonda Mirlo","Vuela sola mientras tenga energía.",C_MANDO,0,1.25f,1.25f,0.35f,0.12f,0,0,0,0,650,7,0,40,0,0},
 {"para_punta","Paracaídas","Va en la punta. Ábrelo por debajo de 400 m/s.",C_ESTRUC,0,0.625f,0.3f,0.45f,0.1f,0,0,0,0,420,0,F_PARA|F_PUNTA,560,0,0},
 {"nariz_s","Cono de nariz","Corta el aire y ahorra combustible.",C_ESTRUC,0,1.25f,0.1f,1.3f,0.06f,0,0,0,0,240,6,F_PUNTA,0,0,0},
 {"tanque_s1","Tanque S1","Una tonelada de combustible.",C_TANQUE,0,1.25f,1.25f,0.9f,0.12f,1,0,0,0,280,1,0,0,0,0},
 {"tanque_s2","Tanque S2","Dos toneladas de combustible.",C_TANQUE,0,1.25f,1.25f,1.8f,0.24f,2,0,0,0,480,3,0,0,0,0},
 {"tanque_s3","Tanque S3","Cuatro toneladas de combustible.",C_TANQUE,0,1.25f,1.25f,3.6f,0.47f,4,0,0,0,820,5,0,0,0,0},
 {"tanque_m1","Tanque M1","Ocho toneladas, diámetro grande.",C_TANQUE,0,2.5f,2.5f,1.9f,0.9f,8,0,0,0,1700,10,0,0,0,0},
 {"tanque_m2","Tanque M2","Dieciséis toneladas.",C_TANQUE,0,2.5f,2.5f,3.8f,1.8f,16,0,0,0,3100,10,0,0,0,0},
 {"tanque_m3","Tanque M3","Treinta y dos toneladas.",C_TANQUE,0,2.5f,2.5f,7.5f,3.5f,32,0,0,0,5800,13,0,0,0,0},
 {"adaptador","Adaptador","Une diámetros y lleva tres toneladas.",C_TANQUE,0,2.5f,1.25f,1.6f,0.4f,3,0,0,0,900,10,0,0,0,0},
 {"solido_petardo","Sólido Petardo","Se enciende y no se apaga. Directo y barato.",C_MOTOR,0,1.25f,1.25f,2,0.45f,1.4f,85,205,180,300,0,F_SOLIDO,0,0,0},
 {"solido_trueno","Sólido Trueno","Mucho empuje durante medio minuto largo.",C_MOTOR,0,1.25f,1.25f,5.5f,1.1f,6,280,220,195,950,3,F_SOLIDO,0,0,0},
 {"motor_yunque","Motor Yunque","Fuerte a nivel del mar. Para despegar.",C_MOTOR,0,1.25f,1.25f,1.5f,1.25f,0,215,312,270,1150,1,0,0,0,0},
 {"motor_chispa","Motor Chispa","Tobera ancha: brilla en el vacío, no abajo.",C_MOTOR,0,1.25f,1.25f,1.1f,0.5f,0,60,345,90,900,5,0,0,0,0},
 {"motor_colibri","Motor Colibrí","Bajito y ligero. Ideal para posarse.",C_MOTOR,0,1.25f,1.25f,0.5f,0.18f,0,28,325,240,700,8,0,0,0,0},
 {"motor_atomo","Motor Átomo","Nuclear. Empuja poco y rinde muchísimo.",C_MOTOR,0,1.25f,1.25f,3,2.6f,0,70,820,190,9500,15,F_NUCLEAR,0,0,0},
 {"motor_titan","Motor Titán","Levanta cohetes de cien toneladas.",C_MOTOR,0,2.5f,2.5f,2.8f,5.5f,0,1550,315,285,10500,10,0,0,0,0},
 {"motor_cometa","Motor Cometa","Etapa superior de diámetro grande.",C_MOTOR,0,2.5f,2.5f,2.2f,1.7f,0,260,355,100,5200,12,0,0,0,0},
 {"sep_s","Desacoplador S","Suelta todo lo que tiene debajo.",C_ESTRUC,0,1.25f,1.25f,0.2f,0.05f,0,0,0,0,200,2,F_SEP,0,0,0},
 {"sep_m","Desacoplador M","Separación para diámetro grande.",C_ESTRUC,0,2.5f,2.5f,0.35f,0.25f,0,0,0,0,650,10,F_SEP,0,0,0},
 {"escudo_s","Escudo térmico S","Se gasta para que tú no te quemes.",C_ESTRUC,0,1.25f,1.25f,0.2f,0.18f,0,0,0,0,350,2,F_ESCUDO,120,0,0},
 {"escudo_m","Escudo térmico M","Escudo de diámetro grande.",C_ESTRUC,0,2.5f,2.5f,0.3f,0.7f,0,0,0,0,1300,11,F_ESCUDO,120,0,0},
 {"lab_semillas","Laboratorio de semillas","Germinan distinto en cada lugar. Va en la pila.",C_CIENCIA,0,1.25f,1.25f,0.8f,0.25f,0,0,0,0,1400,9,0,0,0,5},
 {"aleta","Aletas","Mantienen la punta hacia delante.",C_LATERAL,1,0.55f,0,1,0.02f,0,0,0,0,60,0,F_ALETA,0.55f,0,0},
 {"aleta_mando","Aletas con mando","Se mueven: controlan el cohete en el aire.",C_LATERAL,1,0.6f,0,1.2f,0.04f,0,0,0,0,210,6,F_ALETA|F_MANDOALETA,0.7f,0,0},
 {"lat_petardo","Lateral Petardo","Un empujón extra que se suelta al gastarse.",C_LATERAL,1,0.62f,0,3,0.35f,1.6f,105,205,182,420,3,F_SOLIDO,0,0,0},
 {"lat_trueno","Lateral Trueno","Propulsor sólido grande.",C_LATERAL,1,1.25f,0,6.5f,1.3f,7,310,222,198,1300,6,F_SOLIDO,0,0,0},
 {"lat_gemelo","Lateral Gemelo","Líquido, con tanque y motor propios.",C_LATERAL,1,1.25f,0,8,2.2f,8,230,312,272,2900,12,0,0,0,0},
 {"pata_plegada","Patas","Aguantan aterrizajes de hasta 12 m/s.",C_LATERAL,1,0.3f,0,1.2f,0.03f,0,0,0,0,240,8,F_PATA,0,0,0},
 {"para_lateral","Paracaídas lateral","Para bajar cargas pesadas.",C_LATERAL,2,0.25f,0,0.5f,0.08f,0,0,0,0,460,11,F_PARA,420,0,0},
 {"solar_plegado","Paneles solares","Dan energía cuando les da la luz de la estrella.",C_LATERAL,2,0.15f,0,0.6f,0.02f,0,0,0,0,400,7,F_SOLAR,1.2f,0,0},
 {"bateria","Batería","Reserva para sondas y transmisiones.",C_LATERAL,2,0.15f,0,0.3f,0.02f,0,0,0,0,180,4,0,150,0,0},
 {"antena","Antena","Envía ciencia sin volver a casa.",C_LATERAL,2,0.3f,0,0.8f,0.02f,0,0,0,0,350,7,F_ANTENA,0,0,0},
 {"termometro","Termómetro","Mide la temperatura en cualquier parte.",C_CIENCIA,2,0.1f,0,0.3f,0.005f,0,0,0,0,150,1,0,0,0,3},
 {"barometro","Barómetro","Solo sirve donde hay aire o suelo.",C_CIENCIA,2,0.1f,0,0.3f,0.005f,0,0,0,0,220,4,0,0,0,4},
 {"magnetometro","Magnetómetro","Lee el campo magnético desde el espacio.",C_CIENCIA,2,0.2f,0,1,0.02f,0,0,0,0,900,9,0,0,0,6},
 {"sismometro","Sismómetro","Escucha el interior. Necesita suelo firme.",C_CIENCIA,2,0.25f,0,0.4f,0.04f,0,0,0,0,1600,14,0,0,0,7},
};
Evento eventos[32]; int neventos;
static Evento *evento(int tipo, const Barco *b)
{
    static Evento sobra; Evento *e = neventos < 32 ? &eventos[neventos++] : &sobra; memset(e, 0, sizeof *e);
    e->tipo = tipo; if (b) { e->pos = b->r; e->vel = b->vel; e->q = b->q; } return e;
}
#define PZ(h) (&piezas[(h).p])
static const Pieza *lat(const Hueco *h, int k) { return h->lat[k] && h->nlat[k] ? &piezas[h->lat[k] - 1] : NULL; }

void nave_de_plano(Nave *v, const Plano *p)
{
    memset(v, 0, sizeof *v); v->n = p->n;
    for (int i = 0; i < p->n; i++) {
        Hueco *h = &v->h[i]; h->p = p->h[i].p; memcpy(h->lat, p->h[i].lat, 2); memcpy(h->nlat, p->h[i].nlat, 2);
        h->sep = p->h[i].sep;
        h->comb = piezas[h->p].comb; h->temp = 290; h->abla = piezas[h->p].marcas & F_ESCUDO ? piezas[h->p].extra : 0;
        const Pieza *l = lat(h, 0); if (l) h->lcomb = l->comb;
    }
}
int plano_precio(const Plano *p)
{
    int s = 0; for (int i = 0; i < p->n; i++) { s += piezas[p->h[i].p].precio; for (int k = 0; k < 2; k++) if (p->h[i].lat[k]) s += piezas[p->h[i].lat[k] - 1].precio * p->h[i].nlat[k]; }
    return s;
}
float nave_alto(const Nave *v) { float s = 0; for (int i = 0; i < v->n; i++) s += PZ(v->h[i])->alto; return s; }
float hueco_z(const Nave *v, int i) { float s = 0; for (int k = v->n - 1; k > i; k--) s += PZ(v->h[k])->alto; return s; }
float nave_ancho(const Nave *v)
{
    float a = 0.6f; for (int i = 0; i < v->n; i++) { const Pieza *p = PZ(v->h[i]), *l = lat(&v->h[i], 0); float d = fmaxf(p->db, p->dt) + (l ? 2 * l->db : 0); if (d > a) a = d; } return a;
}
float nave_masa(const Nave *v, float *com, float *it, float *ia)
{
    float m = 0, mz = 0, z = 0, m2 = 0, ax = 0;
    for (int i = v->n - 1; i >= 0; i--) {
        const Hueco *h = &v->h[i]; const Pieza *p = PZ(*h); float r = p->db * 0.5f;
        #define SUMA(ma, zc, al, ra2) do { float _m = (ma), _z = (zc), _a = (al); m += _m; mz += _m * _z; m2 += _m * (_z * _z + _a * _a / 12); ax += _m * (ra2); } while (0)
        SUMA(p->masa + h->comb, z + p->alto * (p->tripu ? 0.33f : 0.5f), p->alto, r * r * 0.5f);
        for (int k = 0; k < 2; k++) { const Pieza *l = lat(h, k); if (l) { float d = r + l->db * 0.5f; SUMA(h->nlat[k] * (l->masa + (k ? 0 : h->lcomb)), z + p->alto * 0.5f, l->alto, d * d); } }
        z += p->alto;
    }
    if (m < 0.01f) m = 0.01f;
    float c = mz / m; if (com) *com = c;
    if (it) *it = fmaxf(m2 - m * c * c + ax * 0.5f, 0.02f);
    if (ia) *ia = fmaxf(ax, 0.02f);
    return m;
}
int seg_inicio(const Nave *v) { for (int i = v->n - 1; i > 0; i--) if (PZ(v->h[i])->marcas & F_SEP && i < v->n) return i; return 0; }
int es_motor_activo(const Nave *v, int i)
{
    if (PZ(v->h[i])->empuje <= 0) return 0;
    return i == v->n - 1; /* nada debajo: la tobera está libre */
}
static float comb_seg(const Nave *v, int a) { float s = 0; for (int i = a; i < v->n; i++) if (!(PZ(v->h[i])->marcas & F_SOLIDO)) s += v->h[i].comb; return s; }
int siguiente_accion(const Nave *v)
{
    int a = seg_inicio(v), n = v->n; if (!n) return ACC_NADA;
    int lat_enc = 0, lat_hay = 0;
    for (int i = a; i < n; i++) { const Pieza *l = lat(&v->h[i], 0); if (l && l->empuje > 0) { lat_hay = 1; if (!(v->h[i].est & E_LENC)) lat_enc = 1; } }
    if ((es_motor_activo(v, n - 1) && !(v->h[n - 1].est & E_ENC)) || lat_enc) return ACC_ENCENDER;
    if (lat_hay) return ACC_LATERALES;
    if (PZ(v->h[a])->marcas & F_SEP) return ACC_SEPARAR;
    for (int i = 0; i < n; i++) { const Pieza *l = lat(&v->h[i], 1); if ((PZ(v->h[i])->marcas & F_PARA && !(v->h[i].est & (E_ABIERTO | E_ROTO))) || (l && l->marcas & F_PARA && !(v->h[i].est & E_LABIERTO))) return ACC_PARACAIDAS; }
    return ACC_NADA;
}
/* Ejecuta la acción sobre la nave sin física: para calcular etapas. */
static void quitar_laterales(Nave *v, int a) { for (int i = a; i < v->n; i++) { const Pieza *l = lat(&v->h[i], 0); if (l && l->empuje > 0) { v->h[i].lat[0] = v->h[i].nlat[0] = 0; v->h[i].lcomb = 0; v->h[i].est &= ~E_LENC; } } }
int etapas(const Nave *v0, double g, Etapa *e, int max)
{
    Nave v = *v0; int n = 0;
    while (v.n > 0 && n < max) {
        int a = seg_inicio(&v), b = v.n - 1;
        const Pieza *m = es_motor_activo(&v, b) ? PZ(v.h[b]) : NULL; int sol = m && m->marcas & F_SOLIDO; float fm = m ? m->empuje / (m->isp * G0) : 0; /* t/s */
        for (int fase = 0; fase < 2 && n < max; fase++) {
            /* De apagado en apagado: cada motor dura lo suyo. Los laterales se sueltan todos a la vez, al gastarse el último. */
            float masa = nave_masa(&v, NULL, NULL, NULL), M = masa, comb = m ? (sol ? v.h[b].comb : comb_seg(&v, a)) : 0, c0 = comb, t = 0, dv = 0, dv0 = 0, twr = 0; int con_lat = 0;
            for (int k = 0; k < 2 * MAXP; k++) {
                float fl = 0, E = 0, E0 = 0, dt = 1e30f; int lats = 0;
                if (comb > 1e-6f) { fl = fm; E = m->empuje; E0 = E * m->isp0 / m->isp; dt = comb / fm; }
                for (int i = a; i <= b; i++) { const Pieza *l = lat(&v.h[i], 0); if (l && l->empuje > 0 && v.h[i].lcomb > 1e-6f) { float f = l->empuje / (l->isp * G0), q = v.h[i].nlat[0]; lats = 1; fl += f * q; E += l->empuje * q; E0 += l->empuje * l->isp0 / l->isp * q; dt = fminf(dt, v.h[i].lcomb / f); } }
                if (!k) { con_lat = lats; twr = E0 / (masa * g); }
                if (fl <= 0 || (con_lat && !lats)) break;
                float r = logf(M / (M - fl * dt)) / fl; dv += E * r; dv0 += E0 * r; M -= fl * dt; t += dt;
                if (comb > 1e-6f) comb = fmaxf(0, comb - fm * dt);
                for (int i = a; i <= b; i++) { const Pieza *l = lat(&v.h[i], 0); if (l && l->empuje > 0 && v.h[i].lcomb > 0) v.h[i].lcomb = fmaxf(0, v.h[i].lcomb - l->empuje / (l->isp * G0) * dt); }
            }
            if (t <= 0) break;
            e[n].masa = masa; e[n].dv = dv; e[n].dv0 = dv0; e[n].twr = twr; e[n].t = t; e[n].desde = a; n++;
            if (sol) v.h[b].comb = comb; else if (c0 > 0) for (int i = a; i <= b; i++) if (!(PZ(v.h[i])->marcas & F_SOLIDO)) v.h[i].comb *= comb / c0;
            if (!con_lat) break;
            quitar_laterales(&v, a);
        }
        if (!(PZ(v.h[a])->marcas & F_SEP)) break;
        v.n = a;
    }
    return n;
}
const char *plano_aviso(const Plano *p)
{
    int mando = 0, motor = 0, para = 0, trip = 0; Nave v; nave_de_plano(&v, p);
    if (!p->n) return "Coloca una cápsula para empezar";
    for (int i = 0; i < p->n; i++) {
        const Pieza *z = &piezas[p->h[i].p]; mando |= z->cat == C_MANDO; trip |= z->tripu; motor |= z->empuje > 0; para |= z->marcas & F_PARA;
        if (z->empuje > 0 && i < p->n - 1 && !(piezas[p->h[i + 1].p].marcas & F_SEP)) return "Hay un motor tapado: pon un desacoplador debajo";
        for (int k = 0; k < 2; k++) if (p->h[i].lat[k]) { motor |= piezas[p->h[i].lat[k] - 1].empuje > 0; para |= piezas[p->h[i].lat[k] - 1].marcas & F_PARA; }
    }
    if (!mando) return "Falta una pieza de mando";
    if (piezas[p->h[p->n - 1].p].marcas & F_SEP) return "El desacoplador de abajo no suelta nada";
    if (!motor) return "Falta un motor";
    Etapa e[8]; int n = etapas(&v, 9.81, e, 8);
    if (n && e[0].twr < 1.05f) return "No despega: le falta empuje o le sobra peso";
    return trip && !para ? "Aviso: sin paracaídas" : NULL;
}

/* --- barco --- */
static float capacidad(const Nave *v)
{
    float s = 0; for (int i = 0; i < v->n; i++) { if (PZ(v->h[i])->cat == C_MANDO) s += PZ(v->h[i])->extra; const Pieza *l = lat(&v->h[i], 1); if (l == &piezas[P_BAT]) s += l->extra * v->h[i].nlat[1]; } return s;
}
static V3 arriba(const Barco *b) { return norm(b->r); }
static double sonido(int c) { return c == COBALTO ? 240 : c == VENDAVAL ? 850 : 320; }
/* El centro de masas se desplaza d por el eje: la nave no se mueve, pero su punto de referencia sí. */
static void mueve_com(Barco *b, double d)
{
    V3 e = qrot(b->q, v3(0, 0, 1)); b->vel = mad(b->vel, cross(qrot(b->q, b->w), e), d); b->r = mad(b->r, e, d);
    if (b->estado == S_POSADA) b->rf = mad(b->rf, qrot(b->qf, v3(0, 0, 1)), d);
}
static void quitar_punta(Barco *b, int tipo)
{
    Nave *v = &b->v; float c0, c1; nave_masa(v, &c0, NULL, NULL); Evento *e = evento(tipo, b); e->h = v->h[0]; e->z = tipo == EV_ROTURA ? 1 : nave_alto(v) - 0.3f;
    memmove(&v->h[0], &v->h[1], sizeof(Hueco) * (v->n - 1)); v->n--; nave_masa(v, &c1, NULL, NULL); mueve_com(b, c1 - c0);
}
V3 barco_vsup(const Barco *b) { double w = cuerpos[b->cuerpo].giro; return sub(b->vel, v3(-w * b->r.y, w * b->r.x, 0)); }
double barco_altura(const Barco *b, double t)
{
    float com; nave_masa(&b->v, &com, NULL, NULL); V3 n = arriba(b);
    const Nave *v = &b->v; double c = dot(qrot(b->q, v3(0, 0, 1)), n), s = sqrt(fmax(0, 1 - c * c));
    double baja = v->n ? fmax(c * com + s * PZ(v->h[v->n - 1])->db / 2, -c * (nave_alto(v) - com) + s * PZ(v->h[0])->dt / 2) : 0; /* extremo más bajo */
    return len(b->r) - cuerpos[b->cuerpo].radio - suelo(b->cuerpo, a_fijo(b->cuerpo, n, t)) - baja;
}
void barco_posado(Barco *b, double t)
{
    double g = cuerpo_giro(b->cuerpo, t), w = cuerpos[b->cuerpo].giro; b->r = rotz(b->rf, g);
    b->vel = v3(-w * b->r.y, w * b->r.x, 0); b->q = qmul(qaxis(v3(0, 0, 1), g), b->qf); b->w = v3(0, 0, 0);
}
static void posar(Barco *b, double t)
{
    double g = cuerpo_giro(b->cuerpo, t); b->rf = rotz(b->r, -g); b->qf = qmul(qaxis(v3(0, 0, 1), -g), b->q); b->estado = S_POSADA; barco_posado(b, t);
}
void barco_en_rampa(Barco *b, const Plano *p, double t)
{
    memset(b, 0, sizeof *b); b->usada = 1; snprintf(b->nombre, sizeof b->nombre, "%s", p->nombre); nave_de_plano(&b->v, p);
    b->cuerpo = BRISA; b->t0 = -1; b->precio = plano_precio(p); b->energia = capacidad(&b->v); b->sas = SAS_FIJO;
    float com; nave_masa(&b->v, &com, NULL, NULL);
    V3 z = base_dir, este = v3(-z.y, z.x, 0), norte = v3(0, 0, 1);
    b->rf = mul(z, cuerpos[BRISA].radio + BASE_H_M + 1.2 + com);
    /* +Y de la nave mira al norte y +X al sur-este: cabecear hacia abajo inclina al este */
    (void)norte; b->qf = qbase(v3(0, 0, -1), mul(este, -1), z); b->qf = qbase(cross(mul(este, -1), z), mul(este, -1), z);
    b->estado = S_POSADA; barco_posado(b, t); b->qsas = b->q;
    for (int i = 0; i < b->v.n; i++) b->tripu += piezas[b->v.h[i].p].tripu;
}
double empuje_disponible(const Barco *b)
{
    const Nave *v = &b->v; double s = 0, p = b->qdin >= 0 ? densidad(b->cuerpo, len(b->r) - cuerpos[b->cuerpo].radio) / 1.225 : 0; int a = seg_inicio(v);
    if (v->n && es_motor_activo(v, v->n - 1)) { const Pieza *m = PZ(v->h[v->n - 1]); if (m->marcas & F_SOLIDO ? v->h[v->n - 1].comb > 0 : comb_seg(v, a) > 0) s += m->empuje * (m->isp + (m->isp0 - m->isp) * p) / m->isp; }
    for (int i = a; i < v->n; i++) { const Pieza *l = lat(&v->h[i], 0); if (l && l->empuje > 0 && v->h[i].est & E_LENC && v->h[i].lcomb > 0) s += v->h[i].nlat[0] * l->empuje * (l->isp + (l->isp0 - l->isp) * p) / l->isp; }
    return s;
}
/* Impulso del desacoplador i en kN·s (masas en toneladas): hasta 2,4 el S y 9,6 el M. Calibración de juego. */
double sep_impulso(const Nave *v, int i) { return i > 0 && i < v->n && PZ(v->h[i])->marcas & F_SEP ? (v->h[i].p == P_SEPM ? 9.6 : 2.4) * sep_porcentaje(v->h[i].sep) / 100 : 0; }
double sep_velocidad(const Nave *v, int i)
{
    double im = sep_impulso(v, i); if (im <= 0) return 0;
    Nave a = *v; double m = nave_masa(v, NULL, NULL, NULL); a.n = i; double m1 = nave_masa(&a, NULL, NULL, NULL); return im / m1 + im / (m - m1);
}
/* Todo desde el hueco i hacia abajo se va; impulso en kN·s, igual y opuesto en las dos partes. */
static void soltar(Barco *b, int i, int tipo, double impulso)
{
    Nave *v = &b->v; if (i < 0 || i >= v->n) return;
    float com0, com1 = 0; double m0 = nave_masa(v, &com0, NULL, NULL); float corte = i > 0 ? hueco_z(v, i - 1) : 0;
    V3 eje = qrot(b->q, v3(0, 0, 1)), giro = cross(qrot(b->q, b->w), eje); int total = v->n;
    v->n = i; double m1 = i ? nave_masa(v, &com1, NULL, NULL) : 0; v->n = total;
    for (int k = i; k < v->n; k++) {
        Evento *e = evento(tipo, b); e->h = v->h[k]; e->z = hueco_z(v, k); double z = e->z - com0;
        e->pos = mad(b->r, eje, z); e->vel = mad(mad(b->vel, giro, z), eje, -impulso / (m0 - m1));
    }
    v->n = i;
    if (!i) { b->estado = S_PERDIDA; b->empuje = 0; evento(EV_PERDIDA, b); return; }
    mueve_com(b, corte + com1 - com0); b->vel = mad(b->vel, eje, impulso / m1);
    int mando = 0; for (int k = 0; k < i; k++) mando |= PZ(v->h[k])->cat == C_MANDO;
    if (!mando) { b->estado = S_PERDIDA; b->empuje = 0; evento(EV_PERDIDA, b); }
    b->energia = fminf(b->energia, capacidad(v));
}
void barco_separar(Barco *b, int i, int explota)
{
    soltar(b, i, explota ? EV_EXPLOTA : EV_SEPARA, explota ? 0 : sep_impulso(&b->v, i)); /* una rotura no dispara el muelle */
}
void barco_etapa(Barco *b, double t)
{
    Nave *v = &b->v; int acc = siguiente_accion(v), a = seg_inicio(v);
    if (b->estado == S_PERDIDA || acc == ACC_NADA) return;
    if (acc == ACC_LATERALES) {
        float com0, com1; nave_masa(v, &com0, NULL, NULL); V3 eje = qrot(b->q, v3(0, 0, 1)), giro = cross(qrot(b->q, b->w), eje);
        for (int i = a; i < v->n; i++) { const Pieza *l = lat(&v->h[i], 0); if (l && l->empuje > 0) { Evento *e = evento(EV_SEPARA, b); e->h = v->h[i]; e->lat = 1; e->z = hueco_z(v, i) + PZ(v->h[i])->alto / 2; e->pos = mad(b->r, eje, e->z - com0); e->vel = mad(b->vel, giro, e->z - com0); } }
        quitar_laterales(v, a); nave_masa(v, &com1, NULL, NULL); mueve_com(b, com1 - com0);
        return;
    }
    if (acc == ACC_PARACAIDAS) {
        for (int i = 0; i < v->n; i++) { const Pieza *l = lat(&v->h[i], 1); if (PZ(v->h[i])->marcas & F_PARA && !(v->h[i].est & E_ROTO)) v->h[i].est |= E_ABIERTO; if (l && l->marcas & F_PARA) v->h[i].est |= E_LABIERTO; }
        evento(EV_PARA, b); return;
    }
    if (acc == ACC_SEPARAR) { if (b->estado == S_POSADA) { b->estado = S_VUELO; b->qsas = b->q; if (b->t0 < 0) b->t0 = t; } barco_separar(b, a, 0); a = seg_inicio(v); }
    if (!v->n) return;
    int enc = 0; Hueco *u = &v->h[v->n - 1];
    if (es_motor_activo(v, v->n - 1) && !(u->est & E_ENC)) { u->est |= E_ENC; enc = 1; }
    for (int i = a; i < v->n; i++) { const Pieza *l = lat(&v->h[i], 0); if (l && l->empuje > 0) { v->h[i].est |= E_LENC; enc = 1; } }
    if (enc) { evento(EV_ENCENDIDO, b); if (b->t0 < 0 && b->gas <= 0) b->gas = 1; }
}
V3 nodo_dv_mundo(const Barco *b, double t, int *c, V3 *r, V3 *v)
{
    int cc = b->cuerpo; V3 rr = b->r, vv = b->vel; Tramo tr[4]; int n = trayectoria(cc, rr, vv, t, tr, 4);
    int k = 0; while (k < n - 1 && b->nodo_t > tr[k].t1) k++;
    cc = tr[k].cuerpo; kepler(cuerpos[cc].mu, tr[k].r, tr[k].v, b->nodo_t - tr[k].t0, &rr, &vv);
    V3 p = norm(vv), nn = norm(cross(rr, vv)), ra = cross(p, nn);
    if (c) *c = cc;
    if (r) *r = rr;
    if (v) *v = vv;
    return add(add(mul(p, b->nodo_dv.x), mul(nn, b->nodo_dv.y)), mul(ra, b->nodo_dv.z));
}
int referencia_orbital(const Barco *b)
{
    if (b->referencia == REF_SUP || b->referencia == REF_ORB) return b->referencia == REF_ORB;
    return len(b->r) - cuerpos[b->cuerpo].radio >= fmax(cuerpos[b->cuerpo].atm * .7, 9000);
}
int cuerpo_objetivo(const Barco *b)
{
    if (b->objetivo && b->objetivo <= NCUERPOS) return b->objetivo - 1;
    return b->cuerpo == BRISA ? GUIJA : BRISA;
}
V3 barco_objetivo(const Barco *b, double t, int s)
{
    int sup = !referencia_orbital(b); V3 v = sup ? barco_vsup(b) : b->vel; double vm = len(v);
    V3 p = vm > 0.5 ? norm(v) : arriba(b), n = norm(cross(b->r, p));
    if (len(cross(arriba(b),p)) < 1e-5) n = norm(cross(b->r,b->vel));
    /* Al posarse la velocidad se anula: el retrógrado pasa poco a poco a ser la vertical. */
    if (s == SAS_RETRO && sup && vm < 4) return dot(v, b->r) >= 0 ? arriba(b) : norm(sub(mul(arriba(b), 4 - vm), v));
    switch (s) {
    case SAS_OBJ: case SAS_OPOST: {
        V3 d = sub(sub(cuerpo_abs(cuerpo_objetivo(b), t), cuerpo_abs(b->cuerpo, t)), b->r);
        return mul(norm(d), s == SAS_OBJ ? 1 : -1);
    }
    case SAS_PRO: return p; case SAS_RETRO: return mul(p, -1); case SAS_NORMAL: return n; case SAS_ANTI: return mul(n, -1);
    case SAS_RADIAL: return cross(p, n); case SAS_RADIALM: return cross(n, p);
    case SAS_NODO: if (b->nodo) {
        /* Buscar los tramos cuesta: la dirección solo se recalcula de vez en cuando. */
        static struct { const Barco *b; int c; double t, nt; V3 dv, d; } k; V3 d = b->nodo_resto;
        if (!b->nodo_inic) {
            if (k.b != b || k.c != b->cuerpo || k.nt != b->nodo_t || len(sub(k.dv, b->nodo_dv)) > 0 || fabs(t - k.t) > (b->empuje > 0 || b->qdin > 0 ? 0.25 : 5)) { k.d = nodo_dv_mundo(b, t, NULL, NULL, NULL); k.b = b; k.c = b->cuerpo; k.t = t; k.nt = b->nodo_t; k.dv = b->nodo_dv; }
            d = k.d;
        }
        if (len(d) > 0.01) return norm(d); }
    }
    return qrot(b->q, v3(0, 0, 1));
}

/* Energía y temperatura de fondo. media: fracción de sol en tramos largos, <0 para mirar la sombra ahora. */
static void ambiente(Barco *b, double t, double h, double gasto, double media)
{
    Nave *v = &b->v; int c = b->cuerpo, pl = c; while (cuerpos[pl].padre > 0) pl = cuerpos[pl].padre;
    double au = cuerpos[BRISA].a / fmax(c == LUMBRE ? len(b->r) : cuerpos[pl].a, 1);
    if (b->solares) {
        V3 sol = norm(mul(add(cuerpo_abs(c, t), b->r), -1)), up = arriba(b), eje = qrot(b->q, v3(0, 0, 1)); double R = cuerpos[c].radio / len(b->r);
        double luz = c == LUMBRE ? 1 : media >= 0 ? media : dot(up, sol) > -sqrt(fmax(0, 1 - R * R));
        for (int i = 0; i < v->n; i++) { const Pieza *l = lat(&v->h[i], 1); if (l && l->marcas & F_SOLAR) gasto -= luz * l->extra * v->h[i].nlat[1] * au * au * (1 - 0.6 * fabs(dot(eje, sol))); }
    }
    b->energia = clampf((float)(b->energia - gasto * h), 0, capacidad(v));
    double T = 290 * sqrt(au), k = 1 - exp(-0.004 * h);
    for (int i = 0; i < v->n; i++) { double x = v->h[i].temp, q = x / 1000; if (h < 1) x -= 6 * q * q * q * q * h; else x = 1000 / cbrt(1 / (q * q * q) + 0.018 * h); v->h[i].temp = fmax(200, x + (T - x) * k); }
}
static double techo(int c) { return cuerpos[c].radio + (c == LUMBRE ? 6e8 : cuerpos[c].atm > 0 ? cuerpos[c].atm : 6000); }
int barco_en_railes(const Barco *b) { return b->estado == S_VUELO && len(b->r) > techo(b->cuerpo) && b->empuje <= 0; }
/* ¿Hay que parar aquí? Aire o suelo cerca, salida de la esfera o entrada en la de una luna. */
static int frontera(int c, V3 r, double t, unsigned lunas)
{
    double d = len(r); if (d <= techo(c) || (c && d > cuerpos[c].soi * 1.0005)) return 1;
    for (int i = 1; i < NCUERPOS; i++) if (lunas >> i & 1) { V3 q; cuerpo_estado(i, t, &q, NULL); if (len(sub(r, q)) < cuerpos[i].soi) return 1; }
    return 0;
}
double barco_railes(Barco *b, double t, double dt)
{
    double hecho = 0; if (!(dt > 0)) return 0;
    if (b->estado != S_VUELO) { if (b->estado == S_POSADA) barco_posado(b, t + dt); return dt; }
    int c = b->cuerpo, dentro = len(b->r) <= techo(c); const Cuerpo *k = &cuerpos[c]; Orbita o = orbita(k->mu, b->r, b->vel); unsigned lunas = 0;
    for (int i = 1; i < NCUERPOS; i++) if (cuerpos[i].padre == c && o.ap > cuerpos[i].a - cuerpos[i].soi && o.pe < cuerpos[i].a + cuerpos[i].soi) lunas |= 1u << i;
    int libre = o.e < 1 && o.pe > techo(c) && (!c || o.ap < k->soi) && !lunas;
    for (int i = 0; i < 24 && hecho < dt; i++) {
        double h = dt - hecho, vm = fmax(len(b->vel), 1), T = t + hecho;
        if (!libre) {
            h = fmin(h, 0.04 * len(b->r) / vm);
            for (int j = 1; j < NCUERPOS; j++) if (lunas >> j & 1) { V3 q; cuerpo_estado(j, T, &q, NULL); double d = len(sub(b->r, q)) - cuerpos[j].soi; h = fmin(h, fmax(d, 0.05 * cuerpos[j].soi) / (vm + cuerpos[j].n * cuerpos[j].a)); }
        }
        V3 r, v; kepler(k->mu, b->r, b->vel, h, &r, &v);
        if (!libre && !dentro && frontera(c, r, T + h, lunas)) { /* justo en el borde, dé igual lo largo que sea el paso */
            double lo = 0, hi = h; for (int j = 0; j < 40 && hi - lo > 1e-6; j++) { double x = 0.5 * (lo + hi); kepler(k->mu, b->r, b->vel, x, &r, NULL); if (frontera(c, r, T + x, lunas)) hi = x; else lo = x; }
            h = hi; kepler(k->mu, b->r, b->vel, h, &r, &v);
        }
        b->r = r; b->vel = v; hecho += h;
        if (cambiar_soi(&b->cuerpo, &b->r, &b->vel, t + hecho)) { evento(EV_SOI, b); if (b->sas > SAS_FIJO) b->sas = SAS_FIJO; b->qsas = b->q; break; }
        if (!barco_en_railes(b)) break;
    }
    int trip = 0; for (int i = 0; i < b->v.n; i++) trip += PZ(b->v.h[i])->tripu;
    ambiente(b, t + hecho, hecho, trip ? 0.004 : 0.01, hecho > o.per / 8 ? 1 - asin(clampd(k->radio / o.a, 0, 1)) / M_PI : -1);
    b->qdin = b->mach = b->alerta = 0; b->g = 0; return hecho;
}

static double cd_mach(double m) { return m < 0.8 ? 1 : m < 1.1 ? 1 + 1.3 * (m - 0.8) / 0.3 : m < 3 ? 2.3 - 1.0 * (m - 1.1) / 1.9 : 1.3; }
static void par_mando(const Barco *b, double t, V3 mando, double mx, double mz, double it, double ia, V3 *par)
{
    V3 w = b->w; /* ejes de la nave */
    if (len(mando) > 0.02 || b->sas == SAS_NO) {
        *par = v3(mando.x * mx, mando.y * mx, mando.z * mz);
        if (b->sas != SAS_NO) { if (fabs(mando.x) < 0.02) par->x = clampd(-w.x * it * 3, -mx, mx); if (fabs(mando.y) < 0.02) par->y = clampd(-w.y * it * 3, -mx, mx); if (fabs(mando.z) < 0.02) par->z = clampd(-w.z * ia * 3, -mz, mz); }
        return;
    }
    V3 e;
    if (b->sas == SAS_FIJO) { Q d = qmul(qconj(b->q), b->qsas); if (d.w < 0) { d.w = -d.w; d.x = -d.x; d.y = -d.y; d.z = -d.z; } e = v3(2 * d.x, 2 * d.y, 2 * d.z); }
    else { V3 o = qrot(qconj(b->q), barco_objetivo(b, t, b->sas)); e = cross(v3(0, 0, 1), o); double s = len(e), a = atan2(s, o.z); e = s > 1e-6 ? mul(e, a / s) : v3(o.z < 0 ? M_PI : 0, 0, 0); }
    double am = mx / it, az = mz / ia, k; V3 q; /* velocidad de giro que aún permite frenar a tiempo */
    #define OBJ(x, A) (k = fabs(x), ((x) < 0 ? -1 : 1) * fmin(fmin(sqrt(1.1 * (A) * k), 1.6 * k), 0.8))
    q.x = OBJ(e.x, am); q.y = OBJ(e.y, am); q.z = OBJ(e.z, az);
    #undef OBJ
    par->x = clampd((q.x - w.x) * it * 6, -mx, mx); par->y = clampd((q.y - w.y) * it * 6, -mx, mx); par->z = clampd((q.z - w.z) * ia * 6, -mz, mz);
}

/* Impacto a vel m/s en el hueco i. Devuelve 1 si la nave ha cambiado. */
static int golpe(Barco *b, int i, double vel, double tol, int pata)
{
    if (vel <= tol) return 0;
    if (pata) { /* ceden las patas y se llevan parte de la energía */
        Evento *e = evento(EV_ROTURA, b); e->h = b->v.h[i]; e->lat = 1; b->v.h[i].lat[0] = b->v.h[i].nlat[0] = 0;
        b->vel = mad(b->vel, barco_vsup(b), sqrt(1 - 0.5 * tol * tol / (vel * vel)) - 1); return 1;
    }
    if (!i && b->v.n > 1 && vel < tol * 2.2 && PZ(b->v.h[0])->cat != C_MANDO) quitar_punta(b, EV_EXPLOTA);
    else barco_separar(b, vel > tol * 4 ? 0 : vel > tol * 2.2 ? (i > 1 ? i - 1 : 0) : i, 1);
    b->vel = mad(b->vel, barco_vsup(b), -0.35); return 1;
}

static void paso(Barco *b, double t, double h, V3 mando)
{
    if (b->estado == S_POSADA) barco_posado(b, t);
    if (b->sas != SAS_FIJO) b->qsas = b->q; /* al volver a Estable se queda como esté */
    Nave *v = &b->v; const Cuerpo *c = &cuerpos[b->cuerpo]; float com, it, ia, m = nave_masa(v, &com, &it, &ia);
    int a = seg_inicio(v), u = v->n - 1;
    double alt = len(b->r) - c->radio, rho = densidad(b->cuerpo, alt), pres = rho / 1.225;
    V3 eje = qrot(b->q, v3(0, 0, 1)), up = arriba(b);
    int trip = 0; for (int i = 0; i < v->n; i++) trip += PZ(v->h[i])->tripu;
    ambiente(b, t, h, (trip ? 0.01 : 0.05) + (len(mando) > 0.02 || b->sas > SAS_FIJO ? 0.03 : 0), -1);
    int hay_e = b->energia > 0.01f || trip; if (!hay_e) mando = v3(0, 0, 0);
    if (b->cuerpo == VENDAVAL && alt < 15000) { barco_separar(b, 0, 1); return; } /* la presión lo aplasta */
    /* --- empuje y consumo --- */
    double F = 0, gim = 0; b->empuje = 0;
    if (u >= 0 && v->h[u].est & E_ENC && es_motor_activo(v, u)) {
        const Pieza *p = PZ(v->h[u]); int sol = p->marcas & F_SOLIDO; float g = sol ? 1 : hay_e ? b->gas : 0, f = g * p->empuje / (p->isp * G0) * h, hay = sol ? v->h[u].comb : comb_seg(v, a);
        if (f > 0 && hay > 0) {
            double k = f > hay ? hay / f : 1; f = fminf(f, hay); F += k * g * p->empuje * (p->isp + (p->isp0 - p->isp) * pres) / p->isp; if (!sol) gim += F * 0.045 * com;
            if (sol) v->h[u].comb -= f; else { /* primero los tanques de abajo: el peso queda delante y la nave sigue estable */
                for (int i = u; i >= a && f > 0; i--) if (!(PZ(v->h[i])->marcas & F_SOLIDO)) { float x = fminf(f, v->h[i].comb); v->h[i].comb -= x; f -= x; }
            }
        }
    }
    for (int i = a; i <= u; i++) if (v->h[i].est & E_LENC) {
        const Pieza *l = lat(&v->h[i], 0); if (!l) continue;
        float g = l->marcas & F_SOLIDO ? 1 : b->gas, f = g * l->empuje / (l->isp * G0) * h; if (f <= 0 || v->h[i].lcomb <= 0) continue;
        float k = fminf(1, v->h[i].lcomb / f); v->h[i].lcomb = fmaxf(0, v->h[i].lcomb - f); double e = k * g * l->empuje * (l->isp + (l->isp0 - l->isp) * pres) / l->isp * v->h[i].nlat[0]; F += e; if (!(l->marcas & F_SOLIDO)) gim += e * 0.03 * com;
    }
    b->empuje = F;
    if (b->estado == S_POSADA) {
        double peso = m * c->mu / dot(b->r, b->r), ce = dot(eje, up); float c1; if (F > 0) { nave_masa(v, &c1, NULL, NULL); mueve_com(b, c1 - com); }
        if (F * ce <= peso * 1.01 && !(ce < 0.8 && F > 0.4 * peso)) { barco_posado(b, t + h); b->g = c->g / G0; b->qdin = b->mach = b->alerta = 0; return; }
        b->estado = S_VUELO; if (b->t0 < 0) b->t0 = t; b->qsas = b->q;
    }
    /* --- aerodinámica --- */
    V3 vs = barco_vsup(b), fa = v3(0, 0, 0), par = v3(0, 0, 0); double vm = len(vs), qd = 0.5 * rho * vm * vm; b->qdin = qd; b->mach = vm / sonido(b->cuerpo); if (qd > 1500) b->solares = 0; /* los paneles se pliegan solos antes de romperse */
    Q iq = qconj(b->q); double ctl_aire = 0;
    if (rho > 0 && vm > 0.01) {
        V3 aire = mul(qrot(iq, vs), -1);                      /* viento visto desde la nave */
        double lx = aire.x, ly = aire.y, al = sqrt(lx * lx + ly * ly), mc = cd_mach(b->mach), z = 0;
        float ab = 0; for (int i = 0; i < v->n; i++) { float d = fmaxf(PZ(v->h[i])->db, PZ(v->h[i])->dt); if (d > ab) ab = d; }
        double area = M_PI * ab * ab / 4; const Pieza *pt = PZ(v->h[0]); int cabeza = aire.z < 0; /* avanza de punta */
        double punta = pt->marcas & F_PUNTA || pt->dt < pt->db * 0.7 ? 0.24 : 0.75, base = PZ(v->h[u])->marcas & F_ESCUDO || PZ(v->h[u])->cat == C_MANDO ? 1.25 : 0.9;
        for (int i = 0; i <= u; i++) { const Pieza *l = lat(&v->h[i], 0); if (l && l->empuje > 0) area += 0.6 * v->h[i].nlat[0] * M_PI * l->db * l->db / 4; }
        double cz = -(cabeza ? punta : base) * mc * area * 0.5 * rho * vm * fabs(aire.z) * (cabeza ? 1 : -1); /* kN tras /1000 */
        fa.z += cz / 1000;
        for (int i = u; i >= 0; i--) {
            const Pieza *p = PZ(v->h[i]), *l = lat(&v->h[i], 0); double zc = z + p->alto / 2 - com, s = p->alto * (p->db + p->dt) / 2 * 1.1;
            double wx = lx - b->w.y * zc, wy = ly + b->w.x * zc; /* el giro también mueve el aire: amortigua */
            double k = 0.5 * rho * (sqrt(wx * wx + wy * wy) * s + vm * 0.12 * s) / 1000;
            if (l && l->marcas & F_ALETA) { k += 0.5 * rho * vm * 2.6 * l->extra * v->h[i].nlat[0] * 0.5 / 1000; if (l->marcas & F_MANDOALETA) ctl_aire += qd * l->extra * v->h[i].nlat[0] * 0.35 * fabs(zc) / 1000; }
            V3 f = v3(wx * k, wy * k, 0); fa = add(fa, f); par = add(par, cross(v3(0, 0, zc), f));
            z += p->alto;
        }
        par = mad(par, v3(0, 0, b->w.z), -0.02 * rho * vm * area);
        /* paracaídas */
        int ab_ = 0; double cda = 0, zp = 0;
        z = 0; for (int i = u; i >= 0; i--) { const Pieza *p = PZ(v->h[i]), *l = lat(&v->h[i], 1); if (v->h[i].est & E_ABIERTO) { cda += p->extra; zp = z + p->alto; ab_ = 1; } if (v->h[i].est & E_LABIERTO && l) { cda += l->extra * v->h[i].nlat[1]; zp = fmax(zp, z + p->alto); ab_ = 1; } z += p->alto; }
        if (ab_) {
            if (vm > PARA_V && qd > PARA_Q) { /* rasgados */
                for (int i = 0; i < v->n; i++) { const Pieza *l = lat(&v->h[i], 1); if (v->h[i].est & E_ABIERTO) v->h[i].est |= E_ROTO; if (v->h[i].est & E_LABIERTO && l && l->marcas & F_PARA) v->h[i].lat[1] = v->h[i].nlat[1] = 0; v->h[i].est &= ~(E_ABIERTO | E_LABIERTO); }
                b->semi = 0; if (v->h[0].est & E_ROTO && v->n > 1) quitar_punta(b, EV_ROTURA); else evento(EV_ROTURA, b)->z = 1;
                return;
            }
            /* Rizado hasta 1200 m; después se abre todo lo deprisa que aguanta la tripulación, unos 5 g. */
            double lleno = 0.5 * rho * vm * cda / 1000, tope = 5 * G0 * m / fmax(lleno * vm, 1e-6);
            b->semi = fminf(b->semi + 0.35f * (float)h, (float)fmin(barco_altura(b, t) < 1200 ? 1 : 0.01, tope));
            V3 fp = mul(aire, lleno * b->semi); fa = add(fa, fp); par = add(par, cross(v3(0, 0, zp + 2 - com), mul(fp, 0.35)));
            par = add(par, mul(b->w, -it * 1.5));
        } else b->semi = 0;
        /* esfuerzo lateral: un cohete de lado a gran velocidad se parte */
        double lado = qd * al / (vm + 1) * nave_alto(v) * ab / 1000, res = 260 * ab * ab; b->alerta = clampd(lado / res, 0, 2);
        if (lado > res && v->n > 2) { int k = v->n / 2; for (int i = 1; i < v->n; i++) if (PZ(v->h[i])->marcas & F_SEP) k = i; evento(EV_ROTURA, b); soltar(b, k, EV_SEPARA, 0); return; }
        /* calor: temperatura de remanso y transmisión según densidad */
        double T0 = 250 + vm * vm / 1700, fl = 0.09 * sqrt(rho) * pow(vm / 1000, 1.2); int fr = cabeza ? 0 : u, tapa = v->h[fr].abla > 0;
        for (int i = 0; i < v->n; i++) {
            Hueco *x = &v->h[i]; double ex = i == fr ? 1 : tapa ? 0.05 : 0.13, q = (T0 - x->temp) * fl * ex * 60 / (6 + 10 * PZ(*x)->masa);
            if (i == fr && x->abla > 0 && x->temp > 900 && q > 0) { x->abla -= q * h * 0.004; q *= 0.10; }
            x->temp += clampd(q * h, -200, 200);
        }
    } else { b->alerta = 0; }
    for (int i = 0; i < v->n; i++) {
        Hueco *x = &v->h[i];  float max = PZ(*x)->marcas & F_ESCUDO ? 3000 : PZ(*x)->marcas & F_PUNTA ? 1400 : PZ(*x)->cat == C_MANDO ? 1100 : 1200; b->alerta = fmaxf(b->alerta, (x->temp - 500) / (max - 500));
        if (x->temp > max) { if (i == 0 && v->n > 1 && PZ(*x)->cat != C_MANDO) quitar_punta(b, EV_EXPLOTA); else barco_separar(b, i, 1); return; }
    }
    /* --- control --- */
    double rueda = 0; for (int i = 0; i < v->n; i++) if (PZ(v->h[i])->cat == C_MANDO) rueda += 5 + 4 * PZ(v->h[i])->masa; if (!hay_e) rueda = 0;
    V3 pc = v3(0, 0, 0); if (hay_e) par_mando(b, t, mando, rueda + gim + ctl_aire, rueda * 0.5 + gim * 0.12 + ctl_aire * 0.5, it, ia, &pc);
    if (len(mando) > 0.02) b->qsas = b->q;
    par = add(par, pc);
    /* --- fuerzas y contacto (ejes inerciales) --- */
    V3 f = add(mul(eje, F), qrot(b->q, fa)); V3 apoyo = v3(0, 0, 0); int toca = 0;
    if (alt < 9000) {
        double hs = suelo(b->cuerpo, a_fijo(b->cuerpo, up, t)), agua = es_agua(b->cuerpo, a_fijo(b->cuerpo, up, t)), alto = nave_alto(v);
        if (alt - hs < alto + 6) {
            /* normal del terreno */
            V3 e1 = norm(cross(v3(0.13, 0.2, 1), up)), e2 = cross(up, e1); double d = 2 / c->radio;
            double h1 = suelo(b->cuerpo, a_fijo(b->cuerpo, norm(mad(up, e1, d)), t)), h2 = suelo(b->cuerpo, a_fijo(b->cuerpo, norm(mad(up, e2, d)), t));
            V3 no = norm(sub(sub(up, mul(e1, (h1 - hs) / 2)), mul(e2, (h2 - hs) / 2))); int enbase = b->cuerpo == BRISA && len(sub(a_fijo(b->cuerpo, up, t), base_dir)) * c->radio < 20; if (enbase) hs += 1.2;
            struct { V3 p; int i, pata; double tol; } pt[48]; int np = 0, apoyos = 0; double z = 0; for (int i = a; i <= u; i++) { const Pieza *l = lat(&v->h[i], 0); apoyos |= l && l->marcas & F_PATA; }
            #define PUNTO(x, y, zz, t_, pa_) do { if (np < LEN(pt)) { pt[np].p = v3(x, y, zz); pt[np].i = i; pt[np].pata = pa_; pt[np++].tol = t_; } } while (0)
            for (int i = u; i >= 0; i--) {
                const Pieza *p = PZ(v->h[i]), *l = lat(&v->h[i], 0); double r = p->db / 2; double tol = b->patas && apoyos ? 13 : agua ? 14 : p->cat == C_MANDO ? 9 : p->marcas & F_ESCUDO ? 11 : 7.5;
                if (i == u) for (int k = 0; k < 4; k++) { double an = M_PI / 2 * k; PUNTO(r * cos(an), r * sin(an), z, tol, 0); }
                z += p->alto;
                if (i == 0 || i == a) for (int k = 0; k < 4; k++) { double an = M_PI / 2 * k; PUNTO(p->dt / 2 * cos(an), p->dt / 2 * sin(an), z, tol, 0); }
                /* las patas son telescópicas: bajan hasta pasar la tobera */
                if (l && l->marcas & F_PATA && b->patas) { double pie = z - p->alto / 2 - 1.15; if (pie > -0.1 && pie < 2.4) pie = -0.1; for (int k = 0; k < v->h[i].nlat[0]; k++) { double an = 2 * M_PI * k / v->h[i].nlat[0]; PUNTO((r + 0.95) * cos(an), (r + 0.95) * sin(an), pie, 13, 1); } }
            }
            #undef PUNTO
            double kn = m * (agua ? 9 : 50), kd = m * (agua ? 2.5 : 3.2);
            for (int k = 0; k < np; k++) {
                V3 pl = pt[k].p; pl.z -= com; V3 pw = qrot(b->q, pl), P = add(b->r, pw); double pro = c->radio + hs - dot(P, up);
                V3 tang = sub(pw, mul(up, dot(pw, up))); pro -= dot(tang, no) / fmax(dot(no, up), 0.3);
                if (pro <= 0) continue;
                V3 vp = add(vs, qrot(b->q, cross(b->w, pl))); double vn = dot(vp, no);
                if (golpe(b, pt[k].i, -vn, pt[k].tol, pt[k].pata)) return;
                toca++; double fn = fmax(0, kn * pro - kd * (vn > 0 ? 3 : 1) * vn); if (fn > m * 220) fn = m * 220;
                V3 vt = mad(vp, no, -vn); double vtm = len(vt), ff = fmin((agua ? 0.3 : 0.85) * fn, 0.25 * m * vtm / h / (1 + pl.z * pl.z * m / it)); V3 ft = vtm > 1e-6 ? mul(vt, -ff / vtm) : v3(0, 0, 0);
                V3 fc = mad(ft, no, fn); apoyo = add(apoyo, fc); par = add(par, cross(pl, qrot(iq, fc)));
            }
            if (toca) { par = add(par, mul(b->w, -it * 1.2)); if (agua) apoyo = mad(apoyo, vs, -m * 0.8); }
        }
    }
    f = add(f, apoyo); V3 ac = mul(f, 1 / m); b->g += (len(ac) / G0 - b->g) * clampd(h * 6, 0, 1);
    /* --- integración: Verlet con gravedad centrada --- */
    double r2 = dot(b->r, b->r); V3 g1 = mul(up, -c->mu / r2); b->vel = mad(b->vel, add(ac, g1), h / 2); b->r = mad(b->r, b->vel, h);
    r2 = dot(b->r, b->r); V3 g2 = mul(b->r, -c->mu / (r2 * sqrt(r2))); b->vel = mad(b->vel, add(ac, g2), h / 2);
    /* Giro: el par y luego la precesión exacta de un cuerpo de revolución, que no gana ni pierde energía. */
    V3 w0 = b->w; b->w = add(w0, v3(par.x / it * h, par.y / it * h, par.z / ia * h)); double pr = (ia / it - 1) * b->w.z * h; b->w = rotz(b->w, pr);
    double wm = len(b->w); if (wm > 8) b->w = mul(b->w, 8 / wm);
    V3 wq = mul(add(w0, b->w), 0.5); double wl = len(wq); if (wl > 1e-12) b->q = qnorm(qmul(b->q, qaxis(mul(wq, 1 / wl), wl * h)));
    if (b->nodo && b->nodo_inic && F > 0) b->nodo_resto = mad(b->nodo_resto, eje, -F / m * h);
    if (cambiar_soi(&b->cuerpo, &b->r, &b->vel, t + h)) evento(EV_SOI, b);
    /* --- posada --- */
    static double quieto; static const Barco *quien; if (quien != b) { quien = b; quieto = 0; }
    if (toca >= 2 && F <= 0 && len(barco_vsup(b)) < 0.35 && len(b->w) < 0.12) quieto += h; else if (toca && F <= 0 && len(barco_vsup(b)) < 0.12) quieto += h; else quieto = 0;
    if (quieto > 0.8) { quieto = 0; int ag = es_agua(b->cuerpo, a_fijo(b->cuerpo, up, t)); posar(b, t + h); b->g = c->g / G0; b->qdin = b->mach = b->alerta = 0; evento(ag ? EV_AGUA : EV_POSADA, b); }
}
void barco_paso(Barco *b, double t, double h, V3 mando)
{
    /* Con aire o suelo cerca, pasos de 1/60 como mucho: así vuela igual a cualquier ritmo de imagen. */
    const Cuerpo *c = &cuerpos[b->cuerpo]; int n = len(b->r) - c->radio < fmax(c->atm, 9000) ? (int)ceil(h * 60 - 0.05) : (int)ceil(h * 10); if (n < 1) n = 1;
    for (int i = 0; i < n && b->estado != S_PERDIDA; i++) paso(b, t + h * i / n, h / n, mando);
}
