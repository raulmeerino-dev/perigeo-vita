#include "nave.h"
#include "avion.h"
#include "operaciones.h"
#define G0 9.80665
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
 {"sep_lateral","Desacoplador lateral","Sujeta lo que le pongas al costado y luego lo suelta.",C_ESTRUC,2,0.25f,0,0.9f,0.03f,0,0,0,0,260,3,F_SEP,0,0,0},
 {"camara_lince","Cámara Lince","Fotografía regiones y descubre puestos rivales.",C_CIENCIA,2,.22f,0,.6f,.025f,0,0,0,0,270,0,0,0,0,8},
 {"interceptor_azor","Misil Azor","Una salva por grupo. Se utiliza desde Operaciones en vuelo.",C_LATERAL,1,.34f,0,2.4f,.09f,0,0,0,0,690,2,0,0,0,0},
 {"bodega_pionera","Bodega Pionera","Sal de la nave para montar el rover, el laboratorio y los paneles.",C_ESTRUC,0,1.25f,1.25f,1.6f,.87f,0,0,0,0,2350,8,0,0,0,0},
 {"puerto_nexo","Puerto Nexo","Móntalo en la punta para acoplar dos vehículos y transferir combustible.",C_ESTRUC,0,1.25f,1.25f,.44f,.13f,0,0,0,0,1250,7,0,0,0,0},
 {"ala_delta","Ala Vencejo","Depósito alado con tren fijo. Despega de pista y frena al cortar gas.",C_TANQUE,0,1.25f,1.25f,4.8f,1.02f,3.8f,0,0,0,2200,6,0,0,0,0},
 {"jet_boreal","Jet Boreal","Turbina con toma de aire. Solo funciona en atmósfera. Usa combustible de los tanques.",C_MOTOR,0,1.25f,1.25f,1.8f,.93f,0,128,3050,3050,1550,6,F_JET,0,0,0},
 {"ala_milano","Ala Milano","Monta dos simétricas en un tanque. Su posición y ángulo cambian la sustentación.",C_LATERAL,1,3.9f,0,3.6f,.28f,0,0,0,0,420,6,0,9,0,0},
 {"tren_lince","Tren Rodal","Par de ruedas. Instala un tramo delante del tanque y otro detrás. Frena al cortar gas.",C_ESTRUC,0,1.25f,1.25f,.45f,.13f,0,0,0,0,320,6,0,0,0,0},
 {"torre_luz","Torre Centella","Torreta de apoyo. Necesita un segundo tripulante en cabina.",C_LATERAL,2,.45f,0,.77f,.125f,0,0,0,0,1250,11,0,0,0,0},
};
Evento eventos[48]; int neventos;
static Evento *evento(int tipo, const Barco *b)
{
    static Evento sobra; Evento *e = neventos < LEN(eventos) ? &eventos[neventos++] : &sobra; memset(e, 0, sizeof *e);
    e->tipo = tipo; if (b) { e->pos = b->r; e->vel = b->vel; e->q = b->q; } return e;
}
#define PZ(h) (&piezas[(h).p])
#define BIT(i) (1ull << (i))

/* --- montaje: del árbol a las posiciones --- */
int cuelga(int padre, int p, int como)
{
    const Pieza *a = &piezas[padre], *b = &piezas[p];
    if (como == J_LADO) return !(b->marcas & F_PUNTA) && !(b->marcas & F_ESCUDO) && (!(b->marcas & F_SEP) || p == P_SEPL) && (padre == P_SEPL ? !b->lado : !a->lado && !(a->marcas & (F_PUNTA | F_SEP | F_ESCUDO)));
    if (a->lado || b->lado || (como != J_ENCIMA && como != J_DEBAJO)) return 0;
    return como == J_ENCIMA ? !(a->marcas & F_PUNTA) : !(b->marcas & F_PUNTA);
}
/* Lo imprescindible para que nada se salga de las tablas. Vale igual para Nodo y para Hueco: h apunta al primero y t es lo que ocupa cada uno. */
static int arbol_ok(const void *h, int t, int n)
{
    int cop[MAXP], tot = 0; u8 oc[MAXP] = {0}; if (n < 0 || n > MAXP) return 0;
    for (int i = 0; i < n; i++) {
        const Nodo *x = (const Nodo *)((const char *)h + i * t); if (x->p >= NPIEZAS || x->ang >= PASO_ANG || x->sep > 101) return 0;
        if (!i) { if (x->como != J_RAIZ || x->num != 1) return 0; cop[0] = tot = 1; continue; }
        if (x->padre >= i || x->num < 1 || x->num > 8 || x->como < J_ENCIMA || x->como > J_LADO) return 0;
        const Nodo *y = (const Nodo *)((const char *)h + x->padre * t); int l = piezas[x->p].lado, m = piezas[y->p].lado;
        if (x->como == J_LADO) { if (y->p == P_SEPL ? l || x->num != 1 : m) return 0; }
        else { int e = x->como == J_ENCIMA, a = e ? 1 : 2; if (l || m || x->num != 1 || oc[x->padre] & a) return 0; oc[x->padre] |= a; oc[i] |= 3 - a; }
        cop[i] = cop[x->padre] * x->num; tot += cop[i]; if (tot > MAXI) return 0;
    }
    return 1;
}
int plano_sano(Plano *p) { p->nombre[sizeof p->nombre - 1] = 0; return arbol_ok(p->h, sizeof p->h[0], p->n); }
int nave_sana(Nave *v) { return arbol_ok(v->h, sizeof v->h[0], v->n); }
int plano_piezas(const Plano *p) { int c[MAXP], s = 0; for (int i = 0; i < p->n; i++) s += c[i] = i ? c[p->h[i].padre] * p->h[i].num : 1; return s; }

/* Grupo del desacoplador que corta la unión entre c y su padre, o -1. Un desacoplador se queda con lo de abajo (o con lo que sujeta) y suelta lo de arriba. */
static int corte(const Nave *v, int c)
{
    if (!c) return -1;
    const Hueco *h = &v->h[c], *a = &v->h[h->padre]; if (PZ(*h)->marcas & F_SEP && h->como != J_ENCIMA) return c;
    return PZ(*a)->marcas & F_SEP && h->como == J_ENCIMA ? h->padre : -1;
}
const Geo *nave_geo(const Nave *v)
{
    static Geo cache[8]; static u32 reloj_; uint64_t k[MAXP]; int n = v->n; Geo *g = &cache[0];
    for (int i = 0; i < n; i++) { memcpy(&k[i], &v->h[i], 8); k[i] &= 0xffffffffffffull; } /* pieza, padre, unión, copias, z y ángulo */
    for (int i = 0; i < LEN(cache); i++) { if (cache[i].uso && cache[i].n == n && !memcmp(cache[i].k, k, n * sizeof k[0])) { cache[i].uso = ++reloj_; return &cache[i]; } if (cache[i].uso < g->uso) g = &cache[i]; }
    memset(g, 0, sizeof *g); g->uso = ++reloj_; g->n = n; memcpy(g->k, k, n * sizeof k[0]);
    for (int i = 0; i < n; i++) {
        const Hueco *h = &v->h[i]; const Pieza *p = PZ(*h); g->arr[i] = g->aba[i] = -1; g->ini[i] = g->ni;
        if (!i) { g->ni = g->cop[0] = 1; continue; } /* la raíz, en el origen */
        int j = h->padre; const Pieza *a = PZ(v->h[j]); if (h->como == J_ENCIMA) { g->arr[j] = i; g->aba[i] = j; } else if (h->como == J_DEBAJO) { g->aba[j] = i; g->arr[i] = j; }
        g->reg[i] = corte(v, i) >= 0 ? ++g->nreg : g->reg[j];
        for (int c = 0; c < g->cop[j]; c++) for (int m = 0; m < h->num; m++) {
            if (g->ni >= MAXI) { g->sobra = 1; break; }
            const Inst *q = &g->in[g->ini[j] + c]; Inst *o = &g->in[g->ni++]; g->cop[i]++; o->g = i; o->a = q->a + h->ang * (float)(2 * M_PI / PASO_ANG); o->x = q->x; o->y = q->y;
            if (h->como == J_ENCIMA) o->z = q->z + a->alto; else if (h->como == J_DEBAJO) o->z = q->z - p->alto;
            else {
                float zc = h->z * PASO_Z, r = a->lado ? a->db : (a->db + (a->dt - a->db) * clampf(zc / a->alto + .5f, 0, 1)) / 2; if (a->lado) o->a = q->a; else o->a += 2 * M_PI * m / h->num;
                r += p->lado ? 0 : fmaxf(p->db, p->dt) / 2; o->x += r * cosf(o->a); o->y += r * sinf(o->a); o->z = q->z + (a->lado ? 0 : a->alto / 2) + zc - (p->lado ? 0 : p->alto / 2);
                /* Dos puntos de anclaje bajo el ala. Los laterales libres
                   conservan la posición marcada por quien edita la nave. */
                if (v->h[j].p == P_DELTA && h->p == P_AZOR && h->num == 2 && !h->ang) {
                    o->x = q->x + (m ? -1.83f : 1.83f); o->y = q->y - .37f;
                }
            }
        }
    }
    g->nreg++; if (!n) { g->nreg = 0; return g; }
    int b = 0; while (g->aba[b] >= 0) b = g->aba[b];
    float z0 = PZ(v->h[0])->lado ? -PZ(v->h[0])->alto / 2 : g->in[g->ini[b]].z; g->lo = 1e9f; g->hi = -1e9f;
    for (int i = 0; i < n; i++) { int c = i, d = i; while (g->arr[c] >= 0) c = g->arr[c]; while (g->aba[d] >= 0) d = g->aba[d]; g->cab[i] = c; g->bas[i] = d; }
    for (int i = 0; i < g->ni; i++) {
        Inst *o = &g->in[i]; const Pieza *p = PZ(v->h[o->g]); o->z -= z0; float d = sqrtf(o->x * o->x + o->y * o->y); g->r = fmaxf(g->r, p->lado ? d + p->db : d + fmaxf(p->db, p->dt) / 2);
        if (v->h[o->g].p == P_TREN) g->r = fmaxf(g->r, d + 1.77f);
        if (v->h[o->g].p == P_DELTA) g->r = fmaxf(g->r, d + 4.1f);
        float a = p->lado ? o->z - p->alto / 2 : o->z; if (!p->lado || p->empuje > 0 || n == 1) { g->lo = fminf(g->lo, a); g->hi = fmaxf(g->hi, a + p->alto); }
    }
    if (g->lo > g->hi) g->lo = g->hi = 0;
    return g;
}
static int copias(const Nave *v, int i) { return nave_geo(v)->cop[i]; }
static uint64_t rama(const Nave *v, int i) { uint64_t m = BIT(i); for (int k = i + 1; k < v->n; k++) if (m >> v->h[k].padre & 1) m |= BIT(k); return m; }
/* Trozo formado por los grupos de m con raíz en r. */
static void trozo(const Nave *v, uint64_t m, int r, Nave *o)
{
    u8 nue[MAXP] = {0}; Nave s; s.n = 0; for (int i = r; i < v->n; i++) if (m >> i & 1) { nue[i] = s.n; Hueco *h = &s.h[s.n++]; *h = v->h[i]; if (i == r) { h->padre = 0; h->como = J_RAIZ; h->num = 1; h->z = 0; h->ang = 0; } else h->padre = nue[h->padre]; }
    o->n = s.n; memcpy(o->h, s.h, s.n * sizeof s.h[0]);
}
void nave_de_plano(Nave *v, const Plano *p)
{
    memset(v, 0, sizeof *v); v->n = p->n;
    for (int i = 0; i < p->n; i++) { Hueco *h = &v->h[i]; memcpy(h, &p->h[i], sizeof p->h[i]); h->comb = PZ(*h)->comb; h->temp = 290; h->abla = PZ(*h)->marcas & F_ESCUDO ? PZ(*h)->extra : 0; }
    if (!(p->modo & PL_MANO)) etapas_auto(v);
}
int plano_precio(const Plano *p) { int c[MAXP], s = 0; for (int i = 0; i < p->n; i++) { c[i] = i ? c[p->h[i].padre] * p->h[i].num : 1; s += piezas[p->h[i].p].precio * c[i]; } return s; }
void plano_de_pila(Plano *p, const Pila *f)
{
    memset(p, 0, sizeof *p); memcpy(p->nombre, f->nombre, sizeof p->nombre); int tot = f->n; p->n = f->n;
    for (int i = 0; i < f->n; i++) { Nodo *h = &p->h[i]; h->p = f->h[i].p; h->sep = f->h[i].sep; h->num = 1; if (i) { h->padre = i - 1; h->como = J_DEBAJO; } }
    for (int i = 0; i < f->n; i++) for (int k = 0; k < 2; k++) if (f->h[i].lat[k] && f->h[i].nlat[k] && p->n < MAXP && tot + f->h[i].nlat[k] <= MAXI) { Nodo *h = &p->h[p->n++]; h->p = f->h[i].lat[k] - 1; h->padre = i; h->como = J_LADO; h->num = f->h[i].nlat[k]; h->ang = h->p==P_TORRE ? PASO_ANG/4 : k ? 6 : 0; tot += h->num; }
}
int pila_de_plano(Pila *f, const Plano *p)
{
    Nave v; const Geo *g; memset(f, 0, sizeof *f); memcpy(f->nombre, p->nombre, sizeof f->nombre); if (!p->n) return 1;
    if (p->modo & PL_MANO) return 0;
    memset(&v, 0, sizeof v); v.n = p->n; for (int i = 0; i < p->n; i++) memcpy(&v.h[i], &p->h[i], sizeof p->h[i]);
    g = nave_geo(&v); int fila[MAXP], vistos = 0; for (int i = g->cab[0]; i >= 0; i = g->aba[i]) { if (f->n >= MAXF || PZ(v.h[i])->lado) return 0; fila[i] = f->n; f->h[f->n].p = v.h[i].p; f->h[f->n++].sep = v.h[i].sep; vistos++; }
    for (int i = 0; i < p->n; i++) if (v.h[i].como == J_LADO) {
        int l = PZ(v.h[i])->lado - 1; if (l < 0 || v.h[i].p == P_SEPL || v.h[i].z || v.h[i].ang != (v.h[i].p==P_TORRE ? PASO_ANG/4 : l ? 6 : 0) || PZ(v.h[v.h[i].padre])->lado || v.h[v.h[i].padre].como == J_LADO) return 0;
        int j = fila[v.h[i].padre]; if (f->h[j].lat[l]) return 0;
        f->h[j].lat[l] = v.h[i].p + 1; f->h[j].nlat[l] = v.h[i].num; vistos++;
    }
    return vistos == p->n;
}

/* --- medidas --- */
float nave_alto(const Nave *v) { const Geo *g = nave_geo(v); return g->hi - g->lo; }
float hueco_z(const Nave *v, int i) { const Geo *g = nave_geo(v); return g->in[g->ini[i]].z - (PZ(v->h[i])->lado ? PZ(v->h[i])->alto / 2 : 0); }
float nave_ancho(const Nave *v) { return fmaxf(.6f, 2 * nave_geo(v)->r); }
static V3 centro(const Inst *o, const Pieza *p) { return p->lado ? v3(o->x + cosf(o->a) * p->db / 2, o->y + sinf(o->a) * p->db / 2, o->z) : v3(o->x, o->y, o->z + p->alto * (p->tripu ? .33f : .5f)); }
double nave_inercia(const Nave *v, V3 *com, double I[6])
{
    const Geo *g = nave_geo(v); double m = 0, s[6] = {0}; V3 c = v3(0, 0, 0);
    for (int i = 0; i < g->ni; i++) {
        const Hueco *h = &v->h[g->in[i].g]; const Pieza *p = PZ(*h); double q = h->p==P_AZOR && (h->est&E_USADO) ? .012 : p->masa + h->comb;
        if (h->p==P_PIONERA) q-=.26*!!(h->est&32)+.28*!!(h->est&64)+.15*!!(h->est&128);
        V3 r = centro(&g->in[i], p); m += q; c = mad(c, r, q); if (!I) continue;
        double d = (p->lado ? p->db : fmax(p->db, p->dt)) / 2, ax = q * d * d / 2, tr = ax / 2 + q * p->alto * p->alto / 12;
        if (h->p == P_DELTA) { s[1] += 2.4; s[2] += 2.4; } /* masa de las semialas */
        s[0] += q * (r.y * r.y + r.z * r.z) + tr; s[1] += q * (r.x * r.x + r.z * r.z) + tr; s[2] += q * (r.x * r.x + r.y * r.y) + ax; s[3] -= q * r.x * r.y; s[4] -= q * r.x * r.z; s[5] -= q * r.y * r.z;
    }
    if (m < .01) m = .01;
    c = mul(c, 1 / m); if (com) *com = c;
    if (I) { s[0] -= m * (c.y * c.y + c.z * c.z); s[1] -= m * (c.x * c.x + c.z * c.z); s[2] -= m * (c.x * c.x + c.y * c.y); s[3] += m * c.x * c.y; s[4] += m * c.x * c.z; s[5] += m * c.y * c.z; for (int i = 0; i < 3; i++) s[i] = fmax(s[i], .02); memcpy(I, s, sizeof s); }
    return m;
}
float nave_masa(const Nave *v, float *com, float *it, float *ia)
{
    V3 c; double I[6], m = nave_inercia(v, &c, it || ia ? I : NULL); if (com) *com = c.z;
    if (it) *it = (I[0] + I[1]) / 2;
    if (ia) *ia = I[2];
    return m;
}
static V3 por(const double I[6], V3 w) { return v3(I[0] * w.x + I[3] * w.y + I[4] * w.z, I[3] * w.x + I[1] * w.y + I[5] * w.z, I[4] * w.x + I[5] * w.y + I[2] * w.z); }
static void inversa(const double I[6], double o[6])
{
    double a = I[1] * I[2] - I[5] * I[5], b = I[4] * I[5] - I[3] * I[2], c = I[3] * I[5] - I[1] * I[4], d = I[0] * a + I[3] * b + I[4] * c; if (!(d > 1e-12)) { for (int i = 0; i < 6; i++) o[i] = i < 3 ? 1 / I[i] : 0; return; }
    o[0] = a / d; o[3] = b / d; o[4] = c / d; o[1] = (I[0] * I[2] - I[4] * I[4]) / d; o[5] = (I[3] * I[4] - I[0] * I[5]) / d; o[2] = (I[0] * I[1] - I[3] * I[3]) / d;
}
int nave_tripu(const Nave *v) { const Geo *g = nave_geo(v); int s = 0; for (int i = 0; i < v->n; i++) s += PZ(v->h[i])->tripu * g->cop[i]; return s; }
int nave_mando(const Nave *v) { for (int i = 0; i < v->n; i++) if (PZ(v->h[i])->cat == C_MANDO) return 1; return 0; }
int nave_marca(const Nave *v, int m) { int s = 0; for (int i = 0; i < v->n; i++) if (PZ(v->h[i])->marcas & m) s += copias(v, i); return s; }
float nave_energia(const Nave *v) { float s = 0; for (int i = 0; i < v->n; i++) if (PZ(v->h[i])->cat == C_MANDO || v->h[i].p == P_BAT) s += PZ(v->h[i])->extra * copias(v, i); return s; }

/* --- combustible y etapas --- */
int es_motor_activo(const Nave *v, int i) { return PZ(v->h[i])->empuje > 0 && nave_geo(v)->aba[i] < 0; } /* nada debajo: la tobera está libre */
static int propio(const Pieza *p) { return p->empuje > 0 && p->comb > 0; }                            /* lleva dentro su combustible */
static int deposito(const Pieza *p) { return p->empuje <= 0 && p->comb > 0; }
static float en_zona(const Nave *v, const Geo *g, int r) { float s = 0; for (int i = 0; i < v->n; i++) if (g->reg[i] == r && deposito(PZ(v->h[i]))) s += v->h[i].comb * g->cop[i]; return s; }
int motor_tira(const Nave *v, int i) { const Geo *g = nave_geo(v); return v->h[i].est & E_ENC && es_motor_activo(v, i) && (propio(PZ(v->h[i])) ? v->h[i].comb : en_zona(v, g, g->reg[i])) > 1e-6f; }
/* Saca q toneladas de los depósitos de una zona, primero los de abajo: el peso queda delante y la nave sigue estable. */
static void saca(Nave *v, const Geo *g, int r, float q)
{
    while (q > 0) { int j = -1; for (int i = 0; i < v->n; i++) if (g->reg[i] == r && deposito(PZ(v->h[i])) && v->h[i].comb > 0 && (j < 0 || g->in[g->ini[i]].z < g->in[g->ini[j]].z)) j = i;
        if (j < 0) return;
        float hay = v->h[j].comb * g->cop[j]; if (hay <= q) { q -= hay; v->h[j].comb = 0; } else { v->h[j].comb -= q / g->cop[j]; return; } }
}
static int suelta_algo(const Nave *v, int i) { return PZ(v->h[i])->marcas & F_SEP && !(v->h[i].est & E_USADO) && (v->h[i].como == J_DEBAJO || v->h[i].como == J_LADO || nave_geo(v)->arr[i] >= 0); }
int etapa_pide(int p, int k) { const Pieza *z = &piezas[p]; return k ? z->lado && z->empuje > 0 : z->empuje > 0 || z->marcas & (F_SEP | F_PARA); }
static int pendiente(const Nave *v, int i, int k)
{
    const Pieza *p = PZ(v->h[i]); int e = v->h[i].est; if (k) return p->lado && p->empuje > 0;
    return p->empuje > 0 ? !(e & E_ENC) : p->marcas & F_SEP ? suelta_algo(v, i) : p->marcas & F_PARA ? !(e & (E_ABIERTO | E_ROTO)) : 0;
}
int siguiente_etapa(const Nave *v) { int s = -1; for (int i = 0; i < v->n; i++) for (int k = 0; k < 2; k++) if (v->h[i].eta[k] > s && pendiente(v, i, k)) s = v->h[i].eta[k]; return s; }
int siguiente_accion(const Nave *v)
{
    int s = siguiente_etapa(v), a = ACC_NADA; if (s < 0) return a;
    for (int i = 0; i < v->n; i++) for (int k = 0; k < 2; k++) if (v->h[i].eta[k] == s && pendiente(v, i, k)) {
        const Pieza *p = PZ(v->h[i]); int c = k || (p->marcas & F_SEP && p->lado) ? ACC_LATERALES : p->marcas & F_SEP ? ACC_SEPARAR : p->empuje > 0 ? ACC_ENCENDER : ACC_PARACAIDAS; static const u8 pri[] = {0, 2, 3, 4, 1}; if (pri[c] > pri[a]) a = c; }
    return a;
}
/* Grupos que se separan en la etapa s: muere, los que van por su cuenta; el resultado, uniones que se cortan. */
static uint64_t cortes(const Nave *v, int s)
{
    const Geo *g = nave_geo(v); uint64_t m = 0; for (int i = 0; i < v->n; i++) {
        if (v->h[i].eta[1] == s && pendiente(v, i, 1)) m |= BIT(i);
        if (v->h[i].eta[0] == s && PZ(v->h[i])->marcas & F_SEP && suelta_algo(v, i)) { if (v->h[i].como == J_ENCIMA || !i) m |= BIT(g->arr[i]); else m |= BIT(i); } }
    return m;
}
static int valia(const Nave *v, uint64_t m) { int s = 0; for (int i = 0; i < v->n; i++) if (m >> i & 1) s = s > 1 || PZ(v->h[i])->tripu ? 2 : s | (PZ(v->h[i])->cat == C_MANDO); return s; }
/* Trozos que quedan al cortar uniones y quitar grupos. Devuelve cuántos; mejor: el que conserva el mando. */
static int reparte(const Nave *v, uint64_t muere, uint64_t corta, u8 *raiz, uint64_t *masc, int *mejor)
{
    int n = 0, de[MAXP], s = -1; *mejor = -1;
    for (int i = 0; i < v->n; i++) { if (muere >> i & 1) { de[i] = -1; continue; } int a = i ? de[v->h[i].padre] : -1; if (a < 0 || corta >> i & 1) { raiz[n] = i; masc[n] = 0; a = n++; } de[i] = a; masc[a] |= BIT(i); }
    for (int i = 0; i < n; i++) { int q = valia(v, masc[i]); if (q > s) { s = q; *mejor = i; } }
    return n;
}
void etapas_auto(Nave *v)
{
    const Geo *g = nave_geo(v); int nr = g->nreg, s = 0; struct { short pa, d; u8 lado; } r[MAXP]; memset(r, 0, sizeof r); u8 orden[MAXP], prof[MAXP] = {0}; int no = 0;
    for (int i = 0; i < v->n; i++) { v->h[i].eta[0] = v->h[i].eta[1] = 0; int d = corte(v, i); if (d >= 0) { int q = g->reg[i]; r[q].pa = g->reg[v->h[i].padre]; r[q].d = d; r[q].lado = v->h[i].como == J_LADO; } }
    /* Zonas de fuera adentro. Una zona lateral se enciende con la suya; las de la pila, cada una cuando le toca. */
    int tronco[MAXP]; for (int q = 0; q < nr; q++) { tronco[q] = q && r[q].lado ? tronco[r[q].pa] : q; prof[q] = q && r[q].lado ? prof[r[q].pa] + 1 : 0; }
    int pila[MAXP], np = 0; u8 hecha[MAXP] = {0}; if (nr) pila[np++] = 0;
    while (np) { /* recorrido en profundidad: antes, todo lo que cuelga */
        int t = pila[np - 1], mas = 0; for (int q = 1; q < nr; q++) if (tronco[q] == q && !hecha[q] && tronco[r[q].pa] == t) { hecha[q] = 1; pila[np++] = q; mas = 1; break; }
        if (!mas) { orden[no++] = t; np--; }
    }
    for (int o = 0; o < no; o++) {
        int t = orden[o], algo = 0, hondo = 0;
        for (int q = 1; q < nr; q++) if (tronco[q] == q && tronco[r[q].pa] == t) { v->h[r[q].d].eta[0] = s; algo = 1; }
        for (int i = 0; i < v->n; i++) if (tronco[g->reg[i]] == t) { if (prof[g->reg[i]] > hondo) hondo = prof[g->reg[i]]; if (PZ(v->h[i])->empuje > 0) { v->h[i].eta[0] = s; algo = 1; } }
        s += algo;
        for (int k = hondo; k >= 0; k--) { algo = 0;
            for (int i = 0; i < v->n; i++) if (tronco[g->reg[i]] == t && prof[g->reg[i]] == k && etapa_pide(v->h[i].p, 1)) { v->h[i].eta[1] = s; algo = 1; }
            for (int q = 1; q < nr; q++) if (tronco[q] == t && prof[q] == k + 1) { v->h[r[q].d].eta[0] = s; algo = 1; }
            s += algo; }
    }
    int para = 0; for (int i = 0; i < v->n; i++) if (PZ(v->h[i])->marcas & F_PARA) { v->h[i].eta[0] = s; para = 1; } s += para;
    for (int i = 0; i < v->n; i++) for (int k = 0; k < 2; k++) v->h[i].eta[k] = etapa_pide(v->h[i].p, k) ? s - 1 - v->h[i].eta[k] : 0;
}
int etapa_gastada(const Nave *v)
{
    int s = siguiente_etapa(v), motor = 0, tira = 0, otro = 0; if (s < 0) return 0;
    uint64_t c = cortes(v, s), m[MAXP]; u8 r[MAXP]; int mj; if (!c) return 0;
    reparte(v, 0, c, r, m, &mj); for (int i = 0; i < v->n; i++) if (v->h[i].est & E_ENC && es_motor_activo(v, i)) { int t = motor_tira(v, i); if (m[mj] >> i & 1) otro |= t; else { motor = 1; tira |= t; } }
    return motor ? !tira : !otro;
}
float nave_comb(const Nave *v, float *cabe)
{
    const Geo *g = nave_geo(v); float s = 0, c = 0; int sig = siguiente_etapa(v), hay = 0; u8 z[MAXP] = {0};
    for (int f = 0; f < 2 && !hay; f++) for (int i = 0; i < v->n; i++) { const Hueco *h = &v->h[i]; if (!es_motor_activo(v, i) || !(f ? !(h->est & E_ENC) && h->eta[0] == sig : h->est & E_ENC)) continue; hay = 1; if (propio(PZ(*h))) { s += h->comb * g->cop[i]; c += PZ(*h)->comb * g->cop[i]; } else z[g->reg[i]] = 1; }
    for (int i = 0; i < v->n; i++) if (z[g->reg[i]] && deposito(PZ(v->h[i]))) { s += v->h[i].comb * g->cop[i]; c += PZ(v->h[i])->comb * g->cop[i]; }
    if (cabe) *cabe = c;
    return s;
}
/* Motor que con este orden de etapas se tira sin haberse encendido antes (−1: ninguno). */
int motor_perdido(const Nave *v0)
{
    Nave v = *v0; for (int s; (s = siguiente_etapa(&v)) >= 0; ) {
        uint64_t c = cortes(&v, s), m[MAXP]; u8 r[MAXP]; int mj; if (c) { reparte(&v, 0, c, r, m, &mj); if (mj >= 0) { for (int i = 0; i < v.n; i++) if (!(m[mj] >> i & 1) && PZ(v.h[i])->empuje > 0 && !(v.h[i].est & E_ENC)) return v.h[i].p; } }
        for (int i = 0; i < v.n; i++) if (v.h[i].eta[0] == s) { if (PZ(v.h[i])->marcas & F_SEP) v.h[i].est |= E_USADO; else if (PZ(v.h[i])->empuje > 0) v.h[i].est |= E_ENC; else v.h[i].est |= E_ABIERTO; }
        if (c && mj >= 0) trozo(&v, m[mj], r[mj], &v);
        if (siguiente_etapa(&v) >= s) break; /* cada vuelta baja de etapa: siempre termina */
    }
    return -1;
}
int etapas(const Nave *v0, double gr, Etapa *e, int max)
{
    Nave v = *v0; int n = 0;
    for (int vuelta = 0; vuelta < 4 * MAXP && n < max && v.n; vuelta++) {
        int s = siguiente_etapa(&v), mj, arde = 0; if (!vuelta) for (int i = 0; i < v.n; i++) arde |= motor_tira(&v, i); /* en pleno vuelo, primero lo que ya está encendido */
        if (s < 0 && !arde) break;
        int s0 = s + arde; uint64_t c = arde ? 0 : cortes(&v, s), m[MAXP]; u8 r[MAXP]; if (c) { reparte(&v, 0, c, r, m, &mj); int ra = r[mj]; for (int i = 0; i < v.n; i++) if (PZ(v.h[i])->marcas & F_SEP && v.h[i].eta[0] == s) v.h[i].est |= E_USADO; trozo(&v, m[mj], ra, &v); }
        if (!arde) for (int i = 0; i < v.n; i++) if (v.h[i].eta[0] == s) { if (PZ(v.h[i])->empuje > 0) v.h[i].est |= E_ENC; else if (PZ(v.h[i])->marcas & F_PARA) v.h[i].est |= E_ABIERTO; else if (PZ(v.h[i])->marcas & F_SEP) v.h[i].est |= E_USADO; }
        /* arde hasta que se gasta lo que se va a soltar o, si no se suelta nada, hasta el final */
        s = siguiente_etapa(&v); c = s < 0 ? 0 : cortes(&v, s); mj = 0; m[0] = ~0ull; if (c) reparte(&v, 0, c, r, m, &mj);
        const Geo *g = nave_geo(&v); Etapa x; memset(&x, 0, sizeof x); x.eta = s0; float M = nave_masa(&v, NULL, NULL, NULL); x.masa = M; int van = 0;
        for (int k = 0; k < 4 * MAXP; k++) {
            float fl = 0, E = 0, E0 = 0, dt = 1e30f, gasto[MAXP] = {0}; int lleva = 0;
            for (int i = 0; i < v.n; i++) if (motor_tira(&v, i)) { const Pieza *p = PZ(v.h[i]); float f = p->empuje / (p->isp * G0); fl += f * g->cop[i]; if (!(p->marcas & F_JET)) E += p->empuje * g->cop[i]; E0 += p->empuje * p->isp0 / p->isp * g->cop[i]; lleva |= !(m[mj] >> i & 1); if (propio(p)) dt = fminf(dt, v.h[i].comb / f); else gasto[g->reg[i]] += f * g->cop[i]; }
            for (int q = 0; q < g->nreg; q++) if (gasto[q] > 0) dt = fminf(dt, en_zona(&v, g, q) / gasto[q]);
            if (!k) { van = lleva; x.emp = E; x.emp0 = E0; x.twr = E0 / (M * gr); }
            if (fl <= 0 || (van && !lleva)) break;
            float q = logf(M / fmaxf(M - fl * dt, 1e-3f)) / fl; x.dv += E * q; x.dv0 += E0 * q; M -= fl * dt; x.t += dt;
            for (int i = 0; i < v.n; i++) if (v.h[i].est & E_ENC && es_motor_activo(&v, i) && propio(PZ(v.h[i]))) { v.h[i].comb -= PZ(v.h[i])->empuje / (PZ(v.h[i])->isp * G0) * dt; if (v.h[i].comb < 2e-6f) v.h[i].comb = 0; }
            for (int z = 0; z < g->nreg; z++) if (gasto[z] > 0) { float h = en_zona(&v, g, z), y = gasto[z] * dt; saca(&v, g, z, h - y < 1e-5f ? h + 1 : y); }
        }
        if (x.t > 0) e[n++] = x;
    }
    return n;
}
static double masa_de(const Nave *v, uint64_t m, int r) { static Nave a; trozo(v, m, r, &a); return nave_masa(&a, NULL, NULL, NULL); }
float sep_prevista(const Nave *v, int i)
{
    double im = i >= 0 && i < v->n ? sep_impulso(v, i) : 0; uint64_t m[MAXP]; u8 r[MAXP]; int mj, c; if (im <= 0) return 0;
    c = v->h[i].como == J_ENCIMA || !i ? nave_geo(v)->arr[i] : i; if (reparte(v, 0, BIT(c), r, m, &mj) != 2) return 0;
    static Nave d; double md = 0, mk = masa_de(v, m[mj], r[mj]); int k = copias(v, c); trozo(v, m[!mj], r[!mj], &d); const Geo *g = nave_geo(&d); u8 seca[MAXP] = {0};
    for (int j = 0; j < d.n; j++) if (PZ(d.h[j])->empuje > 0 && !propio(PZ(d.h[j]))) seca[g->reg[j]] = 1;
    for (int j = 0; j < d.n; j++) { const Pieza *p = PZ(d.h[j]); if (p->lado && p->empuje > 0) continue; md += g->cop[j] * (p->masa + (propio(p) || seca[g->reg[j]] ? 0 : d.h[j].comb)); }
    return im / md + (k == 1 ? im / mk : 0);
}
/* Centro de presión con ángulos de ataque pequeños: aletas y cuerpos, con los mismos números que el vuelo. */
V3 nave_presion(const Nave *v)
{
    const Geo *g = nave_geo(v); V3 c = v3(0, 0, 0); double s = 0;
    for (int i = 0; i < g->ni; i++) { const Inst *o = &g->in[i]; const Pieza *p = PZ(v->h[o->g]); if (p->lado && p->empuje <= 0 && !(p->marcas & F_ALETA) && v->h[o->g].p!=P_ALA) continue; double k = (p->marcas & F_ALETA) || v->h[o->g].p==P_ALA ? .65 * p->extra : .06 * 1.1 * p->alto * (p->lado ? p->db : (p->db + p->dt) / 2) * (g->cab[o->g] == g->cab[0] ? 1 : .5); c = mad(c, p->lado ? centro(o, p) : v3(o->x, o->y, o->z + p->alto / 2), k); s += k; }
    return s > 0 ? mul(c, 1 / s) : c;
}
const char *plano_aviso(const Plano *p)
{
    if (!p->n) return "Coloca una cápsula para empezar";
    static Nave v; nave_de_plano(&v, p); const Geo *g = nave_geo(&v); int motor = 0, nada = 0;
    for (int i = 0; i < v.n; i++) {
        const Pieza *z = PZ(v.h[i]); motor |= z->empuje > 0; if (z->empuje > 0 && g->aba[i] >= 0 && !(PZ(v.h[g->aba[i]])->marcas & F_SEP)) return "Hay un motor tapado: pon un desacoplador debajo";
        if (z->marcas & F_SEP) { int util = 0; for (int k = 0; k < v.n; k++) util |= k != i && g->reg[k] == g->reg[i]; nada |= !util || (!z->lado && g->arr[i] < 0); }
    }
    if (!nave_mando(&v)) return "Falta una pieza de mando";
    if (nada) return "Hay un desacoplador que no suelta nada";
    if (!motor) return "Falta un motor";
    Etapa e[2]; int n = etapas(&v, 9.81, e, 1);
    int trenes=avion_trenes(&v), alas=0;
    for (int i=0;i<v.n;i++) if (v.h[i].p==P_ALA) alas+=g->cop[i];
    if (n && e[0].twr < (avion_es(&v)?.16f:1.05f)) return "No despega: le falta empuje o le sobra peso";
    if (trenes==1) return "Aviso: añade otro tren al otro lado del tanque";
    if (trenes && alas<2) return "Aviso: monta dos alas para volar en horizontal";
    return nave_tripu(&v) && !nave_marca(&v, F_PARA) && !avion_es(&v) ? "Aviso: sin paracaídas" : NULL;
}

/* --- barco --- */
static V3 arriba(const Barco *b) { return norm(b->r); }
static double sonido(int c) { return c == COBALTO ? 240 : c == VENDAVAL ? 850 : 320; }
/* El centro de masas se desplaza d en ejes de la nave: ella no se mueve, pero su punto de referencia sí. */
static void mueve_com(Barco *b, V3 d)
{
    V3 e = qrot(b->q, d); b->vel = add(b->vel, cross(qrot(b->q, b->w), e)); b->r = add(b->r, e);
    if (b->estado == S_POSADA) b->rf = add(b->rf, qrot(b->qf, d));
}
void barco_descargar(Barco *b,int i,int bit)
{
    V3 antes,despues;
    nave_inercia(&b->v,&antes,NULL);
    b->v.h[i].est|=bit;
    nave_inercia(&b->v,&despues,NULL);
    mueve_com(b,sub(despues,antes));
}
/* Quedan los soportes vacíos. Cada grupo simétrico sale como una salva
   representada por su centro de masas. Conservamos el momento lineal. */
void barco_soltar_azor(Barco *b,int i,V3 *pos,V3 *vel)
{
    V3 antes,despues;
    double m0=nave_inercia(&b->v,&antes,NULL);
    b->v.h[i].est|=E_USADO;
    double m=nave_inercia(&b->v,&despues,NULL);
    V3 impulso=qrot(b->q,v3(0,0,2.0));
    V3 brazo=qrot(b->q,mul(sub(antes,despues),m/(m0-m)));
    *pos=add(b->r,brazo);
    *vel=add(add(b->vel,cross(qrot(b->q,b->w),brazo)),impulso);
    mueve_com(b,sub(despues,antes));
    b->vel=mad(b->vel,impulso,-(m0-m)/m);
}
V3 barco_vsup(const Barco *b) { double w = cuerpos[b->cuerpo].giro; return sub(b->vel, v3(-w * b->r.y, w * b->r.x, 0)); }
/* Lo que puede tocar el suelo: los dos extremos de cada columna y los propulsores laterales. */
static int extremo(const Nave *v, const Geo *g, int i) { const Pieza *p = PZ(v->h[i]); return (g->aba[i] < 0) | (g->arr[i] < 0) << 1 | (p->lado && !(p->empuje > 0) && v->n > 1 ? -4 : 0); }
/* Solo se desplaza el extremo inferior del amortiguador. Tanto la malla
   como las colisiones utilizan esta carrera, con un tope mecánico. */
V3 pata_recorrido(const Inst *o, double base)
{
    double baja=clampd(o->z+PIE_Z-base+.50,0,2.50);
    /* Los motores cortos necesitan también una base de apoyo ancha.
       Abrir al menos 60 cm la zapata antes de extender el vástago. */
    return v3(fmax(.60,.48*baja),0,-baja);
}
V3 pata_pie(const Inst *o, double base)
{
    V3 d=pata_recorrido(o,base);
    return v3(o->x+(PIE_X+d.x)*cos(o->a),o->y+(PIE_X+d.x)*sin(o->a),o->z+PIE_Z+d.z);
}
int patas_cortas(const Nave *v)
{
    const Geo *g=nave_geo(v);
    /* En el hangar aún están debajo los lanzadores que se separarán. */
    for (int i=0;i<g->ni;i++) {
        const Inst *o=&g->in[i];
        if (!(PZ(v->h[o->g])->marcas&F_PATA)) continue;
        double base=INFINITY;
        for (int j=0;j<g->ni;j++) {
            const Inst *a=&g->in[j]; const Pieza *p=PZ(v->h[a->g]);
            if (g->reg[o->g]==g->reg[a->g] && (!p->lado || p->empuje>0))
                base=fmin(base,a->z-(p->lado?p->alto*.5:0));
        }
        if (pata_pie(o,base).z>base-.12) return 1;
    }
    return 0;
}
int barco_apoyos(const Barco *b, double t)
{
    if (!b->patas || b->estado!=S_POSADA || es_agua(b->cuerpo,a_fijo(b->cuerpo,norm(b->r),t))) return 0;
    const Geo *g=nave_geo(&b->v);
    V3 com; nave_inercia(&b->v,&com,NULL);
    int n=0;
    for (int i=0;i<g->ni;i++) {
        const Inst *o=&g->in[i];
        if (!(PZ(b->v.h[o->g])->marcas&F_PATA)) continue;
        V3 r=add(b->r,qrot(b->q,sub(pata_pie(o,g->lo),com)));
        double h=len(r)-cuerpos[b->cuerpo].radio-suelo(b->cuerpo,a_fijo(b->cuerpo,norm(r),t));
        if (h>-.18 && h<.08) n++;
    }
    return n;
}
double barco_altura(const Barco *b, double t)
{
    const Nave *v = &b->v; const Geo *g = nave_geo(v); V3 com, n = arriba(b), u = qrot(qconj(b->q), n); nave_inercia(v, &com, NULL); double s = sqrt(fmax(0, 1 - u.z * u.z)), baja = 0;
    double hs=suelo(b->cuerpo,a_fijo(b->cuerpo,n,t));
    double altura=len(b->r)-cuerpos[b->cuerpo].radio-hs;
    for (int i = 0; i < g->ni; i++) { /* extremo más bajo */
        const Inst *o = &g->in[i]; int e = extremo(v, g, o->g);
        int pieza=v->h[o->g].p;
        if (pieza==P_TREN || pieza==P_ALA) {
            for (int j=pieza==P_TREN?0:-1; j<(pieza==P_TREN?2:0); j++)
                baja=fmax(baja,-dot(sub(avion_contacto(o,j),com),u));
        }
        if (v->h[o->g].p == P_DELTA) {
            V3 origen = sub(v3(o->x, o->y, o->z), com);
            for (int j = 0; j < LEN(avion_apoyo); j++)
                baja = fmax(baja, -dot(add(origen, avion_apoyo[j]), u));
        }
        if (b->patas && (PZ(v->h[o->g])->marcas&F_PATA)) {
            V3 pie=sub(pata_pie(o,g->lo),com);
            double fondo=-dot(pie,u);
            if (altura<30) {
                V3 r=add(b->r,qrot(b->q,pie));
                fondo+=clampd((30-altura)/20,0,1)*(suelo(b->cuerpo,a_fijo(b->cuerpo,norm(r),t))-hs);
            }
            baja=fmax(baja,fondo);
        }
        if (e <= 0) continue;
        const Pieza *p = PZ(v->h[o->g]); double z = o->z - (p->lado ? p->alto / 2 : 0) - com.z, x = -(o->x - com.x) * u.x - (o->y - com.y) * u.y; if (p->lado) x -= (cosf(o->a) * u.x + sinf(o->a) * u.y) * p->db / 2;
        if (e & 1) baja = fmax(baja, x - z * u.z + s * p->db / 2);
        if (e & 2) baja = fmax(baja, x - (z + p->alto) * u.z + s * (p->lado ? p->db : p->dt) / 2);
    }
    return altura-baja;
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
    b->cuerpo = BRISA; b->t0 = -1; b->precio = plano_precio(p); b->energia = nave_energia(&b->v); b->sas = SAS_FIJO;
    V3 com; nave_inercia(&b->v, &com, NULL);
    /* +Y de la nave mira al norte y +X al sur-este: cabecear hacia abajo inclina al este */
    V3 z = base_dir, este = v3(-z.y, z.x, 0); b->qf = qbase(cross(mul(este, -1), z), mul(este, -1), z);
    b->rf = add(mul(z, cuerpos[BRISA].radio + BASE_H_M + 1.2 + com.z - nave_geo(&b->v)->lo), qrot(b->qf, v3(com.x, com.y, 0)));
    if (avion_es(&b->v)) avion_pista(b, com);
    b->estado = S_POSADA; barco_posado(b, t); b->qsas = b->q; b->tripu = nave_tripu(&b->v);
}
double empuje_disponible(const Barco *b)
{
    const Nave *v = &b->v; const Geo *g = nave_geo(v); double s = 0, p = b->qdin >= 0 ? densidad(b->cuerpo, len(b->r) - cuerpos[b->cuerpo].radio) / 1.225 : 0; int sig = siguiente_etapa(v), hay = 0;
    /* si aún no hay nada encendido, lo que se encenderá ahora */
    for (int f = 0; f < 2 && !hay; f++) for (int i = 0; i < v->n; i++) { const Hueco *h = &v->h[i]; const Pieza *m = PZ(*h); if (!es_motor_activo(v, i) || !(f ? h->eta[0] == sig && !(h->est & E_ENC) : motor_tira(v, i)) || (propio(m) ? h->comb : en_zona(v, g, g->reg[i])) <= 0) continue; hay = 1; s += g->cop[i] * ((m->marcas & F_JET) ? jet_empuje(p*1.225,len(barco_vsup(b))/sonido(b->cuerpo)) : m->empuje * (m->isp + (m->isp0 - m->isp) * p) / m->isp); }
    return s;
}
/* Impulso del desacoplador i en kN·s (masas en toneladas): hasta 2,4 el S, 9,6 el M y 1,6 cada lateral. Calibración de juego. */
double sep_impulso(const Nave *v, int i) { return i >= 0 && i < v->n && suelta_algo(v, i) ? (v->h[i].p == P_SEPM ? 9.6 : v->h[i].p == P_SEPL ? 1.6 : 2.4) * sep_porcentaje(v->h[i].sep) / 100 : 0; }
double sep_velocidad(const Nave *v, int i)
{
    double im = sep_impulso(v, i); if (im <= 0) return 0;
    int c = v->h[i].como == J_ENCIMA || !i ? nave_geo(v)->arr[i] : i, k = copias(v, c); double m = masa_de(v, rama(v, c), c), M = nave_masa(v, NULL, NULL, NULL) - m * k; return im / m + (k == 1 ? im / M : 0);
}
/* Rompe la nave: los grupos de muere desaparecen (tipo es su aviso) y se cortan las uniones de corta, que empujan si son de un desacoplador
   y muelle vale 1. La parte con tripulación o mando sigue siendo la nave; el resto se va como trozos. */
static void parte(Barco *b, uint64_t muere, uint64_t corta, int muelle, int tipo)
{
    enum { TR = 40 }; static Nave o, nv; static struct { Nave v; V3 com, J, L; double m, a; int de, k; V3 orig; } tr[TR]; int nt = 0, prim[MAXP], comp[MAXP]; uint64_t m[MAXP]; u8 r[MAXP]; int mj, nc;
    o = b->v; const Nave *v = &o; if (!v->n) return;
    V3 com0; nave_inercia(v, &com0, NULL); static Geo G; G = *nave_geo(v); const Geo *g = &G; V3 wm = qrot(b->q, b->w);
    int sueltos = 0; for (int i = 0; i < v->n; i++) if (muere >> i & 1) for (int k = 0; k < g->cop[i]; k++) {
        if (tipo == EV_ROTURA && sueltos) break;
        Evento *e = evento(tipo, b); trozo(v, BIT(i), i, &e->v); V3 c = qrot(b->q, sub(centro(&g->in[g->ini[i] + k], PZ(v->h[i])), com0)); e->pos = add(b->r, c); e->vel = add(b->vel, cross(wm, c)); e->w = b->w; e->q = qmul(b->q, qaxis(v3(0, 0, 1), g->in[g->ini[i] + k].a)); sueltos++; }
    nc = reparte(v, muere, corta, r, m, &mj);
    if (!nc) { b->v.n = 0; b->estado = S_PERDIDA; b->empuje = 0; evento(EV_PERDIDA, b); return; }
    for (int i = 0; i < v->n; i++) for (int c = 0; c < nc; c++) if (m[c] >> i & 1) comp[i] = c;
    for (int c = -1; c < nc; c++) { int q = c < 0 ? mj : c; if (c == mj) continue; /* el trozo 0 es la copia 0 de la parte con mando */
        if (c >= 0) prim[c] = nt; else prim[mj] = -1;
        for (int k = 0; k < g->cop[r[q]]; k++) {
            if (c < 0 && k) { if (k == 1) prim[mj] = nt; }
            if (nt >= TR) break;
            const Inst *a = &g->in[g->ini[r[q]] + k]; trozo(v, m[q], r[q], &tr[nt].v); const Geo *h = nave_geo(&tr[nt].v); V3 cc; tr[nt].m = nave_inercia(&tr[nt].v, &cc, NULL);
            tr[nt].a = a->a - h->in[0].a; tr[nt].orig = v3(a->x, a->y, a->z - h->in[0].z); tr[nt].com = add(tr[nt].orig, rotz(cc, tr[nt].a)); tr[nt].J = tr[nt].L = v3(0, 0, 0); tr[nt].de = q; tr[nt].k = k; nt++;
        } }
    #define TROZO(g_, k_) ({ int _c = comp[g_], _k = (k_), _x = g_; while (_x != r[_c]) { _k /= v->h[_x].num; _x = v->h[_x].padre; } _c == mj ? (_k ? prim[mj] + _k - 1 : 0) : prim[_c] + _k; })
    if (muelle) for (int c = 1; c < v->n; c++) if (corta >> c & 1) {
        int d = corte(v, c), pa = v->h[c].padre; double im = d >= 0 ? sep_impulso(v, d) : PZ(v->h[c])->lado ? 1.5 * (PZ(v->h[c])->masa + v->h[c].comb) : 0; if (im <= 0) continue;
        for (int k = 0; k < g->cop[c]; k++) {
            const Inst *a = &g->in[g->ini[c] + k]; int x = TROZO(c, k), y = TROZO(pa, k / v->h[c].num); V3 di = v->h[c].como == J_LADO ? v3(cosf(a->a), sinf(a->a), 0) : v3(0, 0, v->h[c].como == J_ENCIMA ? 1 : -1), pt = v3(a->x, a->y, v->h[c].como == J_LADO ? 0 : a->z);
            if (x >= nt || y >= nt) continue;
            if (v->h[c].como == J_LADO) pt.z = tr[x].com.z; /* el empujón pasa por el centro del que se va: no lo voltea */
            tr[x].J = mad(tr[x].J, di, im); tr[x].L = mad(tr[x].L, cross(sub(pt, tr[x].com), di), im); tr[y].J = mad(tr[y].J, di, -im); tr[y].L = mad(tr[y].L, cross(sub(pt, tr[y].com), di), -im);
        } }
    #undef TROZO
    for (int i = 1; i < nt; i++) { Evento *e = evento(EV_SEPARA, b); V3 c = qrot(b->q, sub(tr[i].com, com0)); e->v = tr[i].v; e->pos = add(b->r, c); e->vel = add(add(b->vel, cross(wm, c)), qrot(b->q, mul(tr[i].J, 1 / tr[i].m))); e->q = qmul(b->q, qaxis(v3(0, 0, 1), tr[i].a)); e->w = rotz(b->w, -tr[i].a); }
    /* la que sigue */
    nv = tr[0].v; double I[6], iv[6]; nave_inercia(&nv, NULL, I); inversa(I, iv); b->v = nv; mueve_com(b, sub(tr[0].com, com0));
    b->vel = add(b->vel, qrot(b->q, mul(tr[0].J, 1 / tr[0].m))); double a = tr[0].a; if (a != 0) { Q z = qaxis(v3(0, 0, 1), a); b->q = qmul(b->q, z); b->qf = qmul(b->qf, z); b->qsas = qmul(b->qsas, z); b->w = rotz(b->w, -a); }
    b->w = add(b->w, por(iv, rotz(tr[0].L, -a))); b->energia = fminf(b->energia, nave_energia(&b->v));
    if (!nave_mando(&b->v)) { b->estado = S_PERDIDA; b->empuje = 0; evento(EV_PERDIDA, b); }
}
static void revienta(Barco *b) { parte(b, ~0ull, 0, 0, EV_EXPLOTA); }
void barco_separar(Barco *b, int i, int explota)
{
    if (i < 0 || i >= b->v.n) return;
    if (explota) { parte(b, BIT(i), 0, 0, EV_EXPLOTA); return; } /* una rotura no dispara el muelle */
    if (!suelta_algo(&b->v, i)) return;
    int c = b->v.h[i].como == J_ENCIMA || !i ? nave_geo(&b->v)->arr[i] : i; uint64_t k = BIT(c); parte(b, 0, k, 1, EV_SEPARA);
}
void barco_etapa(Barco *b, double t)
{
    Nave *v = &b->v; int s = siguiente_etapa(v); if (b->estado == S_PERDIDA || s < 0) return;
    uint64_t c = cortes(v, s); if (c) {
        if (b->estado == S_POSADA) { b->estado = S_VUELO; b->qsas = b->q; if (b->t0 < 0) b->t0 = t; }
        parte(b, 0, c, 1, EV_SEPARA); for (int i = 0; i < v->n; i++) if (PZ(v->h[i])->marcas & F_SEP && v->h[i].eta[0] == s) v->h[i].est |= E_USADO;
        if (b->estado == S_PERDIDA) return;
    }
    int enc = 0, para = 0; for (int i = 0; i < v->n; i++) { Hueco *h = &v->h[i]; if (h->eta[0] != s || !pendiente(v, i, 0)) continue; if (PZ(*h)->empuje > 0) { h->est |= E_ENC; enc = 1; } else if (PZ(*h)->marcas & F_PARA) { h->est |= E_ABIERTO; para = 1; } }
    if (enc) { evento(EV_ENCENDIDO, b); if (b->t0 < 0 && b->gas <= 0) b->gas = 1; }
    if (para) evento(EV_PARA, b);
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
        V3 d;
        if (!op_rumbo(b,t,&d)) d=sub(sub(cuerpo_abs(cuerpo_objetivo(b),t),cuerpo_abs(b->cuerpo,t)),b->r);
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
        for (int i = 0; i < v->n; i++) if (PZ(v->h[i])->marcas & F_SOLAR) gasto -= luz * PZ(v->h[i])->extra * copias(v, i) * au * au * (1 - 0.6 * fabs(dot(eje, sol)));
    }
    b->energia = clampf((float)(b->energia - gasto * h), 0, nave_energia(v));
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
    int trip = nave_tripu(&b->v);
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


/* Impacto a vel m/s en el grupo i. Devuelve 1 si la nave ha cambiado. */
static int golpe(Barco *b, int i, double vel, double tol, int pata)
{
    if (vel <= tol) return 0;
    if (pata) { /* ceden las patas y se llevan parte de la energía */
        parte(b, BIT(i), 0, 0, EV_ROTURA); b->vel = mad(b->vel, barco_vsup(b), sqrt(1 - 0.5 * tol * tol / (vel * vel)) - 1); return 1;
    }
    if (vel > tol * 4) revienta(b);
    else { uint64_t m = BIT(i); if (vel > tol * 2.2) { if (i) m |= BIT(b->v.h[i].padre); for (int k = 1; k < b->v.n; k++) if (b->v.h[k].padre == i) m |= BIT(k); } parte(b, m, 0, 0, EV_EXPLOTA); }
    b->vel = mad(b->vel, barco_vsup(b), -0.35); return 1;
}
static void anade(V3 *fa, V3 *par, V3 en, V3 f) { *fa = add(*fa, f); *par = add(*par, cross(en, f)); }

static void paso(Barco *b, double t, double h, V3 mando)
{
    if (b->estado == S_POSADA) barco_posado(b, t);
    if (b->sas != SAS_FIJO) b->qsas = b->q; /* al volver a Estable se queda como esté */
    Nave *v = &b->v; if (!v->n) { b->estado = S_PERDIDA; return; }
    const Cuerpo *c = &cuerpos[b->cuerpo]; const Geo *g = nave_geo(v); double I[6], iv[6]; V3 com; float m = nave_inercia(v, &com, I), it = (I[0] + I[1]) / 2, ia = I[2];
    double alt = len(b->r) - c->radio, rho = densidad(b->cuerpo, alt), pres = rho / 1.225;
    V3 eje = qrot(b->q, v3(0, 0, 1)), up = arriba(b), par = v3(0, 0, 0);
    int trip = nave_tripu(v);
    ambiente(b, t, h, (trip ? 0.01 : 0.05) + (len(mando) > 0.02 || b->sas > SAS_FIJO ? 0.03 : 0), -1);
    int hay_e = b->energia > 0.01f || trip; if (!hay_e) mando = v3(0, 0, 0);
    if (b->cuerpo == VENDAVAL && alt < 15000) { revienta(b); return; } /* la presión lo aplasta */
    /* --- empuje y consumo --- */
    double F = 0, gim = 0; b->empuje = 0; float pide[MAXP] = {0}, da[MAXP];
    for (int f = 0; f < 2; f++) {
        for (int i = 0; i < v->n; i++) {
            Hueco *x = &v->h[i]; const Pieza *p = PZ(*x); if (!(x->est & E_ENC) || !es_motor_activo(v, i)) continue;
            float gas = p->marcas & F_SOLIDO ? 1 : hay_e ? b->gas : 0;
            float fuerza=p->empuje, isp=p->isp;
            if (p->marcas & F_JET) {
                double mach=len(barco_vsup(b))/sonido(b->cuerpo);
                fuerza=jet_empuje(rho,mach);
                isp=jet_isp(rho,mach);
                if (fuerza<=0 || isp<=0) continue;
            }
            float q=gas*fuerza/(isp*G0)*h, k;
            if (q<=0) continue;
            if (propio(p)) { if (!f || x->comb <= 0) continue; k = fminf(1, x->comb / q); x->comb = fmaxf(0, x->comb - q); }
            else if (!f) { pide[g->reg[i]] += q * g->cop[i]; continue; } else k = da[g->reg[i]];
            double e = k * gas * fuerza * (p->isp + (p->isp0 - p->isp) * pres) / p->isp; if (e <= 0) continue;
            for (int j = 0; j < g->cop[i]; j++) { const Inst *o = &g->in[g->ini[i] + j]; double lx = o->x - com.x + (p->lado ? cosf(o->a) * p->db / 2 : 0), ly = o->y - com.y + (p->lado ? sinf(o->a) * p->db / 2 : 0); F += e; par.x += ly * e; par.y -= lx * e; if (!(p->marcas & F_SOLIDO)) gim += e * (p->lado ? .03 : .045) * fabs(com.z - o->z); }
        }
        if (!f) for (int q = 0; q < g->nreg; q++) if (pide[q] > 0) { float hay = en_zona(v, g, q); da[q] = fminf(1, hay / pide[q]); saca(v, g, q, pide[q] >= hay ? hay + 1 : pide[q]); }
    }
    b->empuje = F;
    if (b->estado == S_POSADA) {
        double peso = m * c->mu / dot(b->r, b->r), ce = dot(eje, up); V3 c1; if (F > 0) { nave_inercia(v, &c1, NULL); mueve_com(b, sub(c1, com)); }
        if (F * ce <= peso * 1.01 && !(ce < 0.8 && F > (avion_trenes(v)?.04:.4) * peso)) { barco_posado(b, t + h); b->g = c->g / G0; b->qdin = b->mach = b->alerta = 0; return; }
        b->estado = S_VUELO; if (b->t0 < 0) b->t0 = t; b->qsas = b->q;
    }
    /* --- aerodinámica --- */
    V3 vs = barco_vsup(b), fa = v3(0, 0, 0); double vm = len(vs), qd = 0.5 * rho * vm * vm; b->qdin = qd; b->mach = vm / sonido(b->cuerpo); if (qd > 1500) b->solares = 0; /* los paneles se pliegan solos antes de romperse */
    Q iq = qconj(b->q); double ctl_aire = 0;
    if (rho > 0 && vm > 0.01) {
        V3 aire = mul(qrot(iq, vs), -1);                      /* viento visto desde la nave */
        double al = sqrt(aire.x * aire.x + aire.y * aire.y), mc = cd_mach(b->mach), area = 0, ab = 0; int cabeza = aire.z < 0, tapa = 0; /* cabeza: avanza de punta */
        float ancho[MAXP] = {0}; for (int i = 0; i < v->n; i++) ancho[g->cab[i]] = fmaxf(ancho[g->cab[i]], fmaxf(PZ(v->h[i])->db, PZ(v->h[i])->dt));
        /* resistencia de frente: una por columna, según cómo sea su extremo de delante; las de los lados van algo resguardadas */
        for (int i = 0; i < v->n; i++) {
            const Pieza *p = PZ(v->h[i]), *q = PZ(v->h[g->bas[i]]); int central = g->cab[0] == i; if (g->arr[i] >= 0 || (p->lado && !(p->empuje > 0))) continue;
            double d = ancho[i], a = M_PI * d * d / 4 * (central ? 1 : .6), cd = p->lado ? (cabeza ? .24 : .9) : cabeza ? (p->marcas & F_PUNTA || p->dt < p->db * 0.7 ? 0.24 : 0.75) : (q->marcas & F_ESCUDO || q->cat == C_MANDO ? 1.25 : 0.9);
            if (d > ab) ab = d;
            for (int k = 0; k < g->cop[i]; k++) { const Inst *o = &g->in[g->ini[i] + k]; area += a; anade(&fa, &par, v3(o->x - com.x, o->y - com.y, 0), v3(0, 0, cd * mc * a * 0.5 * rho * vm * aire.z / 1000)); }
        }
        for (int i = 0; i < g->ni; i++) { /* el giro también mueve el aire: amortigua */
            const Inst *o = &g->in[i]; const Pieza *p = PZ(v->h[o->g]);
            if (v->h[o->g].p==P_ALA) {
                /* Cada semiala tiene su propio viento e incidencia. Una
                   pareja a 0 y 180 grados comparte el mismo extradós. */
                double ang=remainder(o->a,M_PI);
                V3 cp=sub(centro(o,p),com);
                cp.z-=clampd(cp.z,-.72,.72);
                V3 local=rotz(sub(cross(b->w,cp),aire),-ang);
                V3 lift=avion_ala(local,.5*rho*dot(local,local),b->mach);
                anade(&fa,&par,cp,mul(rotz(lift,ang),.5));
                ctl_aire+=fmin(10,qd*.0009);
                par=mad(par,b->w,-fmin(4,qd*.000175));
                continue;
            }
            if (p->lado && !(p->empuje > 0) && !(p->marcas & F_ALETA)) continue;
            V3 e = sub(p->lado ? centro(o, p) : v3(o->x, o->y, o->z + p->alto / 2), com), w = sub(aire, cross(b->w, e));
            if (v->h[o->g].p == P_DELTA) {
                /* Elevones compensan el desplazamiento del centro de masa
                   dentro de la cuerda central. Fuera de ella sí hay par. */
                V3 cp = e; cp.z -= clampd(e.z, -.8, .8);
                anade(&fa, &par, cp, avion_ala(mul(aire, -1), qd, b->mach));
                ctl_aire += fmin(20, qd * .0018);
                par = mad(par, b->w, -fmin(8, qd * .00035));
            }
            if (p->marcas & F_ALETA) { V3 n = v3(-sinf(o->a), cosf(o->a), 0); anade(&fa, &par, e, mul(n, dot(w, n) * rho * vm * 1.3 * p->extra / 1000)); if (p->marcas & F_MANDOALETA) ctl_aire += qd * p->extra * 0.35 * fabs(e.z) / 1000; continue; }
            double s = p->alto * (p->lado ? p->db : (p->db + p->dt) / 2) * 1.1 * (g->cab[o->g] == g->cab[0] ? 1 : .5), k = 0.5 * rho * (sqrt(w.x * w.x + w.y * w.y) * s + vm * 0.12 * s) / 1000; anade(&fa, &par, e, v3(w.x * k, w.y * k, 0));
        }
        par = mad(par, v3(0, 0, b->w.z), -0.02 * rho * vm * area);
        /* paracaídas */
        double cda = 0; V3 ep = v3(0, 0, 0); uint64_t telas = 0, puntas = 0;
        for (int i = 0; i < v->n; i++) if (v->h[i].est & E_ABIERTO) { const Pieza *p = PZ(v->h[i]); telas |= BIT(i); if (!p->lado) puntas |= BIT(i); for (int k = 0; k < g->cop[i]; k++) { const Inst *o = &g->in[g->ini[i] + k]; cda += p->extra; ep = mad(ep, v3(o->x, o->y, o->z + p->alto * (p->lado ? .5f : 1)), p->extra); } }
        if (cda > 0) {
            if (vm > PARA_V && qd > PARA_Q) { /* rasgados */
                for (int i = 0; i < v->n; i++) if (telas >> i & 1) v->h[i].est = (v->h[i].est & ~E_ABIERTO) | E_ROTO;
                b->semi = 0; if (puntas && puntas != rama(v, 0)) parte(b, puntas, 0, 0, EV_ROTURA); else { Evento *e = evento(EV_ROTURA, b); int i = 0; while (!(telas >> i & 1)) i++; trozo(v, BIT(i), i, &e->v); }
                return;
            }
            /* Rizado hasta 1200 m; después se abre todo lo deprisa que aguanta la tripulación, unos 5 g. */
            double lleno = 0.5 * rho * vm * cda / 1000, tope = 5 * G0 * m / fmax(lleno * vm, 1e-6);
            b->semi = fminf(b->semi + 0.35f * (float)h, (float)fmin(barco_altura(b, t) < 1200 ? 1 : 0.01, tope));
            ep = sub(mul(ep, 1 / cda), com); ep.z += 2; V3 fp = mul(aire, lleno * b->semi); fa = add(fa, fp); par = add(par, cross(ep, mul(fp, 0.35)));
            par = add(par, mul(b->w, -it * 1.5));
        } else b->semi = 0;
        /* esfuerzo lateral: un cohete de lado a gran velocidad se parte */
        double lado = qd * al / (vm + 1) * (g->hi - g->lo) * ab / 1000, res = 260 * ab * ab; b->alerta = clampd(lado / res, 0, 2);
        if (lado > res && v->n > 2) { /* por la unión de la columna que más se acerca a la mitad del peso */
            int k = -1; double mejor = 1e30; for (int i = 1; i < v->n; i++) if (v->h[i].como != J_LADO) { double d = fabs(masa_de(v, rama(v, i), i) * g->cop[i] - m / 2); if (d < mejor) { mejor = d; k = i; } }
            if (k > 0) { evento(EV_ROTURA, b); parte(b, 0, BIT(k), 0, EV_SEPARA); return; }
        }
        /* calor: temperatura de remanso y transmisión según densidad. Delante quema; detrás de un escudo, casi nada. */
        double T0 = 250 + vm * vm / 1700, fl = 0.09 * sqrt(rho) * pow(vm / 1000, 1.2); int fr = cabeza ? g->cab[0] : g->bas[0]; tapa = v->h[fr].abla > 0;
        for (int i = 0; i < v->n; i++) {
            Hueco *x = &v->h[i]; int delante = i == (cabeza ? g->cab[i] : g->bas[i]) && !PZ(*x)->lado; double ex = i == fr ? 1 : tapa ? 0.05 : delante ? .3 : 0.13, q = (T0 - x->temp) * fl * ex * 60 / (6 + 10 * PZ(*x)->masa);
            if (delante && x->abla > 0 && x->temp > 900 && q > 0) { x->abla -= q * h * 0.004; q *= 0.10; }
            x->temp += clampd(q * h, -200, 200);
        }
    } else { b->alerta = 0; }
    for (int i = 0; i < v->n; i++) {
        Hueco *x = &v->h[i]; float max = PZ(*x)->marcas & F_ESCUDO ? 3000 : PZ(*x)->marcas & F_PUNTA ? 1400 : PZ(*x)->cat == C_MANDO ? 1100 : 1200; b->alerta = fmaxf(b->alerta, (x->temp - 500) / (max - 500));
        if (x->temp > max) { parte(b, BIT(i), 0, 0, EV_EXPLOTA); return; }
    }
    /* --- control --- */
    double rueda = 0; for (int i = 0; i < v->n; i++) if (PZ(v->h[i])->cat == C_MANDO) rueda += (5 + 4 * PZ(v->h[i])->masa) * g->cop[i];
    if (!hay_e) rueda = 0;
    V3 pc = v3(0, 0, 0); if (hay_e) par_mando(b, t, mando, rueda + gim + ctl_aire, rueda * 0.5 + gim * 0.12 + ctl_aire * 0.5, it, ia, &pc);
    if (len(mando) > 0.02) b->qsas = b->q;
    par = add(par, pc);
    /* --- fuerzas y contacto (ejes inerciales) --- */
    V3 f = add(mul(eje, F), qrot(b->q, fa)); V3 apoyo = v3(0, 0, 0); int toca = 0;
    if (alt < 9000) {
        double hs = suelo(b->cuerpo, a_fijo(b->cuerpo, up, t)), agua = es_agua(b->cuerpo, a_fijo(b->cuerpo, up, t)), alto = g->hi - g->lo + 2 * g->r;
        if (alt - hs < alto + 6) {
            /* normal del terreno */
            V3 e1 = norm(cross(v3(0.13, 0.2, 1), up)), e2 = cross(up, e1); double d = 2 / c->radio;
            double h1 = suelo(b->cuerpo, a_fijo(b->cuerpo, norm(mad(up, e1, d)), t)), h2 = suelo(b->cuerpo, a_fijo(b->cuerpo, norm(mad(up, e2, d)), t));
            V3 no = norm(sub(sub(up, mul(e1, (h1 - hs) / 2)), mul(e2, (h2 - hs) / 2))); int enbase = b->cuerpo == BRISA && len(sub(a_fijo(b->cuerpo, up, t), base_dir)) * c->radio < 20; if (enbase) hs += 1.2;
            static struct { V3 p; int i, pata; double tol; } pt[13 * MAXI]; int np = 0;
            #define ANILLO(ra, zz) for (int k = 0; k < 4; k++) { double an = o->a + M_PI / 2 * k; pt[np].p = v3(ox + (ra) * cos(an), oy + (ra) * sin(an), zz); pt[np].i = o->g; pt[np].pata = 0; pt[np++].tol = tol; }
            for (int i = 0; i < g->ni; i++) {
                const Inst *o = &g->in[i]; const Pieza *p = PZ(v->h[o->g]); int e = extremo(v, g, o->g);
                int pieza=v->h[o->g].p;
                if (pieza==P_TREN || pieza==P_ALA) {
                    for (int j=pieza==P_TREN?0:-1; j<(pieza==P_TREN?2:0); j++) {
                        pt[np].p=avion_contacto(o,j);
                        pt[np].i=o->g; pt[np].pata=j<0?0:2;
                        pt[np++].tol=j<0?6:9;
                    }
                }
                if (v->h[o->g].p == P_DELTA) for (int j = 0; j < LEN(avion_apoyo); j++) {
                    pt[np].p = add(v3(o->x, o->y, o->z), avion_apoyo[j]);
                    pt[np].i = o->g; pt[np].pata = j < 3 ? 2 : 0; pt[np++].tol = j < 3 ? 9 : 6;
                }
                /* las patas son telescópicas: bajan hasta pasar la tobera */
                if (p->marcas & F_PATA && b->patas) { pt[np].p = pata_pie(o,g->lo); pt[np].i = o->g; pt[np].pata = 1; pt[np++].tol = 13; }
                if (e <= 0) continue;
                double tol = agua ? 14 : p->cat == C_MANDO ? 9 : p->marcas & F_ESCUDO ? 11 : 7.5, ox = o->x + (p->lado ? cos(o->a) * p->db / 2 : 0), oy = o->y + (p->lado ? sin(o->a) * p->db / 2 : 0), z = o->z - (p->lado ? p->alto / 2 : 0);
                if (e & 1) ANILLO(p->db / 2, z)
                if (e & 2) ANILLO((p->lado ? p->db : p->dt) / 2, z + p->alto)
            }
            #undef ANILLO
            double kn = m * (agua ? 9 : 50), kd = m * (agua ? 2.5 : 3.2);
            for (int k = 0; k < np; k++) {
                V3 pl = sub(pt[k].p, com), pw = qrot(b->q, pl), P = add(b->r, pw); double pro = c->radio + hs - dot(P, up);
                V3 tang = sub(pw, mul(up, dot(pw, up))); pro -= dot(tang, no) / fmax(dot(no, up), 0.3);
                if (pro <= 0) continue;
                V3 vp = add(vs, qrot(b->q, cross(b->w, pl))); double vn = dot(vp, no);
                if (golpe(b, pt[k].i, -vn, pt[k].tol, pt[k].pata == 1)) return;
                toca++; double fn = fmax(0, kn * pro - kd * (vn > 0 ? 3 : 1) * vn); if (fn > m * 220) fn = m * 220;
                V3 vt = mad(vp, no, -vn); double vtm = len(vt), ff = fmin((agua ? 0.3 : 0.85) * fn, 0.25 * m * vtm / h / (1 + dot(pl, pl) * m / it)); V3 ft = vtm > 1e-6 ? mul(vt, -ff / vtm) : v3(0, 0, 0);
                if (pt[k].pata == 2 && !agua)
                    ft = avion_rodadura(eje, no, vt, fn, .25 * m / h / (1 + dot(pl, pl) * m / it), F <= 0);
                V3 fc = mad(ft, no, fn); apoyo = add(apoyo, fc); par = add(par, cross(pl, qrot(iq, fc)));
            }
            if (toca) { par = add(par, mul(b->w, -it * 1.2)); if (agua) apoyo = mad(apoyo, vs, -m * 0.8); }
        }
    }
    f = add(f, apoyo); V3 ac = mul(f, 1 / m); b->g += (len(ac) / G0 - b->g) * clampd(h * 6, 0, 1);
    /* --- integración: Verlet con gravedad centrada --- */
    double r2 = dot(b->r, b->r); V3 g1 = mul(up, -c->mu / r2); b->vel = mad(b->vel, add(ac, g1), h / 2); b->r = mad(b->r, b->vel, h);
    r2 = dot(b->r, b->r); V3 g2 = mul(b->r, -c->mu / (r2 * sqrt(r2))); b->vel = mad(b->vel, add(ac, g2), h / 2);
    /* Giro: el momento angular se conserva en ejes fijos y la velocidad sale de él, también en naves asimétricas. */
    inversa(I, iv); V3 L = qrot(b->q, mad(por(I, b->w), par, h)), w1 = b->w; Q q1 = b->q;
    for (int k = 0; k < 3; k++) { V3 wq = mul(add(b->w, w1), .5); double wl = len(wq); q1 = wl > 1e-12 ? qnorm(qmul(b->q, qaxis(mul(wq, 1 / wl), wl * h))) : b->q; w1 = por(iv, qrot(qconj(q1), L)); double wm = len(w1); if (wm > 8) w1 = mul(w1, 8 / wm); }
    b->w = w1; b->q = q1;
    if (F > 0) { V3 c1; nave_inercia(v, &c1, NULL); V3 d = sub(c1, com); d.z = 0; mueve_com(b, d); } /* a lo largo del eje ni se nota; de lado, con depósitos desiguales, sí */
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
    /* La carrera telescópica amplía el brazo de palanca. Limitar el
       paso de los amortiguadores como en el bucle de vuelo, también
       al simular fuera de cámara o con varios anillos de patas. */
    if (b->patas && h>1./240. && b->estado==S_VUELO && len(b->r)-c->radio<9000 &&
        barco_altura(b,t)<nave_alto(&b->v)+12) n=(int)ceil(h*240-.0001);
    for (int i = 0; i < n && b->estado != S_PERDIDA; i++) paso(b, t + h * i / n, h / n, mando);
}
