/* Vuelo de la nave activa. La agencia y la flota comparten el mismo reloj. */
#include "juego.h"

Barco act;
int en_vuelo;
enum { PILOTA, PAUSA, ACCIONES, CIENCIA, MANIOBRA, ABANDONO, SIN_NAVE };
static const int ritmos[] = {1, 2, 4, 10, 50, 100, 500, 1000, 10000};
static struct {
    Vista cam;
    VistaMapa mapa;
    int modo, sel, cartografia, ritmo, zoom, sas_pulsado;
    double parar, ultima_l, ultima_r;
    float perdida, demora, altura_camara;
    int elegido;
    Barco borrador;
} f;

static int negar(const char *s)
{
    aviso(ORO_, "%s", s);
    sonido(SO_NO);
    return 0;
}

static void modo(int m)
{
    f.modo = m;
    f.sel = 0;
    f.ritmo = 0;
    f.parar = 0;
    f.sas_pulsado = 0;
}

static void entrar(void)
{
    memset(&f, 0, sizeof f);
    f.cam = (Vista){-2.2f, .12f, fmaxf(8, nave_alto(&act.v) * 1.85f)};
    f.altura_camara = nave_alto(&act.v);
    f.mapa = (VistaMapa){act.cuerpo, atan2(act.r.y, act.r.x), .4f, len(act.r) * 3.6};
    f.ultima_l = f.ultima_r = -1;
    neventos = 0;
    escena_reiniciar();
    en_vuelo = 1;
    ir_a(PT_VUELO);
}

int lanzar(const Plano *p)
{
    if (en_vuelo) return 0;
    if (!p || p->n < 1 || p->n > MAXP) return negar("Prepara una nave en el hangar");
    for (int i = 0; i < p->n; i++) {
        if (p->h[i].p >= NPIEZAS || !pieza_libre(p->h[i].p)) return negar("Falta investigar una pieza");
        for (int k = 0; k < 2; k++) {
            int l = p->h[i].lat[k];
            if (l > NPIEZAS || (l && !pieza_libre(l - 1))) return negar("Falta investigar un lateral");
        }
    }
    const char *error = plano_aviso(p);
    if (error && strncmp(error, "Aviso", 5)) return negar(error);
    if (!pa.libre && pa.fondos < plano_precio(p)) return negar("No hay fondos para este lanzamiento");
    int plazas = 0, disponibles = 0;
    for (int i = 0; i < NFLOTA; i++) plazas += !pa.flota[i].usada;
    if (!plazas) return negar("Flota completa. Recupera una nave en Seguimiento");
    for (int i = 0; i < NPILOTOS; i++) disponibles += pa.pil[i].estado != 2;
    Barco b;
    barco_en_rampa(&b, p, pa.t);
    if (b.tripu > LEN(b.piloto)) return negar("Máximo de cuatro tripulantes por nave");
    if (b.tripu > disponibles || !embarcar(&b)) return negar("No hay pilotos disponibles");
    act = b;
    if (!pa.libre) pa.fondos -= b.precio;
    pa.vuelos++;
    entrar();
    if (error) aviso(ORO_, "%s", error);
    return 1;
}

void pilotar_flota(int i)
{
    if (en_vuelo || i < 0 || i >= NFLOTA || !pa.flota[i].usada) return;
    act = pa.flota[i];
    pa.flota[i].usada = 0;
    if (act.estado == S_POSADA) barco_posado(&act, pa.t);
    entrar();
}

/* El fichero guarda la nave en seguimiento, nunca en dos sitios a la vez. */
static void guardar(int salir)
{
    int i = barco_guardar_flota(&act);
    if (i < 0) { negar("No queda espacio en la flota"); return; }
    if (!partida_guardar()) {
        pa.flota[i].usada = 0;
        negar("No se pudo guardar. Comprueba el espacio de la tarjeta");
        return;
    }
    if (salir) {
        en_vuelo = act.usada = 0;
        ir_a(PT_BASE);
    } else {
        pa.flota[i].usada = 0;
        aviso(TURQ_, "Guardado. Puedes retomar la nave en Seguimiento");
    }
}

static void informe_final(int perdida)
{
    if (perdida) perder(&act);
    else recuperar(&act, pa.t);
    en_vuelo = 0;
    if (!partida_guardar()) negar("No se pudo guardar el informe");
    ir_a(PT_INFORME);
}

static double paso(const Barco *b, double t)
{
    if (b->estado == S_VUELO && len(b->r) < cuerpos[b->cuerpo].radio + 9000 &&
        barco_altura(b, t) < 60) return 1. / 480;
    return 1. / 60;
}

static void contratos(Barco *b, double t)
{
    char msg[160];
    if (contratos_revisar(b, t, msg, sizeof msg)) {
        aviso(TURQ_, "%s", msg);
        sonido(SO_CONTRATO);
    }
}

void flota_avanza(double t0, double dt)
{
    for (int i = 0; i < NFLOTA; i++) {
        Barco *b = &pa.flota[i];
        if (!b->usada) continue;
        double t = t0, fin = t0 + dt;
        while (t < fin - 1e-8 && b->estado != S_PERDIDA) {
            neventos = 0;
            if (b->estado == S_POSADA) { barco_posado(b, fin); break; }
            if (barco_en_railes(b)) t += barco_railes(b, t, fin - t);
            else {
                double h = fmin(fin - t, paso(b, t));
                barco_paso(b, t, h, v3(0, 0, 0));
                t += h;
            }
        }
        if (b->estado == S_PERDIDA) {
            aviso(ROJO_, "Se ha perdido %s", b->nombre);
            perder(b);
        } else contratos(b, fin);
    }
    neventos = 0;
}

static void sucesos(void)
{
    escena_eventos(&act, pa.t);
    int rotura = 0, separa = 0;
    for (int i = 0; i < neventos; i++) {
        switch (eventos[i].tipo) {
        case EV_ENCENDIDO: sonido(SO_ENCIENDE); break;
        case EV_SEPARA: separa = 1; break;
        case EV_EXPLOTA: rotura = 1; break;
        case EV_ROTURA: rotura = 1; aviso(ROJO_, eventos[i].z ? "Paracaídas roto" : "Fallo estructural"); break;
        case EV_PARA: sonido(SO_PARA); act.sas = SAS_NO; break;
        case EV_AGUA: case EV_POSADA:
            f.ritmo = 0; act.gas = 0;
            aviso(TURQ_, act.cuerpo == BRISA ? "En tierra. Pulsa {O} para recuperar" : "Aterrizaje en %s", cuerpos[act.cuerpo].nombre);
            break;
        case EV_SOI:
            f.ritmo = 0; f.parar = 0; act.qsas = act.q;
            aviso(TURQ_, "En la esfera de influencia de %s", cuerpos[act.cuerpo].nombre);
            break;
        }
    }
    if (rotura) sonido(SO_EXPLOTA);
    else if (separa) sonido(SO_SEPARA);
    neventos = 0;
}

static void simular(float dt, V3 mando)
{
    double inicio = pa.t;
    int rapido = f.ritmo > 2 && barco_en_railes(&act);
    if (!rapido && f.ritmo > 2) f.ritmo = 2;
    if (f.parar && f.parar <= pa.t) { f.parar = 0; f.ritmo = 0; }
    double queda = dt * ritmos[f.ritmo];
    if (f.parar) queda = fmin(queda, f.parar - pa.t);
    if (rapido) {
        pa.t += barco_railes(&act, pa.t, queda);
        if (!barco_en_railes(&act) || (f.parar && pa.t >= f.parar - 1e-5)) {
            f.ritmo = 0; f.parar = 0;
            aviso(TURQ_, "Tiempo normal");
        }
    } else {
        while (queda > 1e-8 && act.estado != S_PERDIDA) {
            double h = fmin(queda, paso(&act, pa.t));
            barco_paso(&act, pa.t, h, mando);
            pa.t += h;
            queda -= h;
        }
    }
    sucesos();
    if (act.estado == S_PERDIDA) {
        modo(SIN_NAVE); f.cartografia = 0;
    } else {
        contratos(&act, pa.t);
        if (act.nodo && !act.nodo_inic && pa.t >= act.nodo_t) {
            act.nodo_resto = nodo_dv_mundo(&act, pa.t, NULL, NULL, NULL);
            act.nodo_inic = 1;
            f.ritmo = 0;
        }
    }
    flota_avanza(inicio, pa.t - inicio);
    if (rapido) escena_reiniciar();
    else escena_simular(&act, pa.t, pa.t - inicio);
}

static void tiempo(void)
{
    int d = !!(en.nue & B_ARR) - !!(en.nue & B_ABA);
    if (d) {
        f.parar = 0;
        int max = barco_en_railes(&act) ? LEN(ritmos) - 1 : 2;
        if (d > 0 && f.ritmo >= max) negar(max == 2 ? "Para acelerar más sal de la atmósfera y corta el motor" : "Velocidad máxima");
        else if (d > 0 || f.ritmo) f.ritmo += d;
    }
    if (act.nodo && !act.nodo_inic && f.ritmo > 2 && act.nodo_t > pa.t) {
        double limite = act.nodo_t - 15;
        if (limite <= pa.t) { f.ritmo = 0; f.parar = 0; }
        else if (!f.parar || f.parar > limite) f.parar = limite;
    }
}

/* Sentido horario desde arriba. Los pares de vectores quedan enfrentados. */
static const int rueda[] = {SAS_FIJO, SAS_NORMAL, SAS_RETRO, SAS_RADIALM,
                            SAS_NODO, SAS_ANTI, SAS_PRO, SAS_RADIAL};

static void fija_sas(int sas)
{
    if (sas == SAS_NODO && !act.nodo) { negar("Crea una maniobra en el mapa"); return; }
    if (!act.tripu && act.energia <= .01f) { negar("Sonda sin energía"); return; }
    act.qsas = act.q;
    act.sas = sas;
    f.parar = 0;
    f.ritmo = 0;
    sonido(sas ? SO_ACEPTAR : SO_VOLVER);
}

static int selector(float dt)
{
    if (en.nue & B_CUAD) {
        f.sas_pulsado = 1;
        f.elegido = -1;
        f.demora = 0;
        f.ritmo = 0;
        f.parar = 0;
    }
    if (!f.sas_pulsado) return 0;
    if (!(en.pul & B_CUAD)) {
        if (f.elegido >= 0) fija_sas(f.elegido);
        else if (f.demora < .24f) fija_sas(act.sas ? SAS_NO : SAS_FIJO);
        f.sas_pulsado = 0;
        return 1;
    }
    f.demora += dt;
    int d = !!(en.nue & B_ARR) - !!(en.nue & B_ABA);
    if (d) {
        int n = act.nodo ? NSAS : NSAS - 1;
        int inicio = f.elegido < 0 ? act.sas : f.elegido;
        f.elegido = (inicio + n + d) % n;
        sonido(SO_MOVER);
    } else if (hypotf(en.lx, en.ly) > .52f) {
        int k = (int)lroundf(atan2f(en.lx, -en.ly) * 4 / M_PI);
        int sas = rueda[(k + 8) % 8];
        if (f.elegido != sas) sonido(SO_MOVER);
        f.elegido = sas;
    }
    return 1;
}

static void dib_selector(void)
{
    const float x = 480, y = 282;
    rect(0, 60, ANCHO, 454, 0x870b0704u);
    disco(x, y, 156, 0xdf24170eu);
    for (int i = 0; i < 8; i++) {
        int s = rueda[i], sel = f.elegido == s;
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
    pie("{A} Elegir rumbo     Suelta {C} para fijarlo     Toque corto en {C} para activar o desactivar");
}

static V3 pilotaje(float dt)
{
    if (selector(dt)) return v3(0, 0, 0);
    static const float zoom[] = {1.85f, 3.6f, 7.f, 1.25f};
    if (en.nue & B_SELECT) {
        f.zoom = (f.zoom + 1) % LEN(zoom);
        f.cam.dist = fmaxf(5, nave_alto(&act.v) * zoom[f.zoom]);
    }
    f.cam.giro = remainderf(f.cam.giro + en.rx * dt * 2, 2 * M_PI);
    f.cam.alza = clampf(f.cam.alza - en.ry * dt * 1.6f, -1.4f, 1.4f);
    if (en.toque > 1) f.cam.dist = clampf(f.cam.dist * expf(-en.pellizco * .006f), 5, 800);
    V3 mando = v3(en.ly, en.lx, !!(en.pul & B_DER) - !!(en.pul & B_IZQ));
    if (len(mando) > .02 || (en.pul & (B_R | B_L)) || (en.nue & B_CRUZ)) {
        f.parar = 0;
        if (f.ritmo > 2) f.ritmo = 0;
    }
    tiempo();
    act.gas = clampf(act.gas + dt * .7f * (!!(en.pul & B_R) - !!(en.pul & B_L)), 0, 1);
    if (en.nue & B_R) { if (reloj - f.ultima_r < .33) act.gas = 1; f.ultima_r = reloj; }
    if (en.nue & B_L) { if (reloj - f.ultima_l < .33) act.gas = 0; f.ultima_l = reloj; }
    if (en.nue & B_CRUZ) {
        if (!siguiente_accion(&act.v)) negar("No quedan etapas");
        else barco_etapa(&act, pa.t);
    }
    if (act.nodo && !act.nodo_inic && act.gas > 0 && act.nodo_t - pa.t < 90 && act.sas == SAS_NODO) {
        act.nodo_resto = nodo_dv_mundo(&act, pa.t, NULL, NULL, NULL);
        act.nodo_inic = 1;
    }
    return mando;
}

static double proximo(void)
{
    Orbita o = orbita(cuerpos[act.cuerpo].mu, act.r, act.vel);
    if (!isfinite(o.per)) return 120;
    double ap = o.tpe - o.per * .5;
    if (ap < 0) ap += o.per;
    return fmax(1, fmin(o.tpe, ap));
}

static void mapa_mando(float dt)
{
    VistaMapa *m = &f.mapa;
    int d = !!(en.nue & B_R) - !!(en.nue & B_L);
    if (d) {
        m->foco += d;
        if (m->foco >= NCUERPOS) m->foco = -1;
        if (m->foco < -1) m->foco = NCUERPOS - 1;
        m->dist = m->foco < 0 ? 2e5 : cuerpos[m->foco].radio * 4;
    }
    m->giro = remainderf(m->giro + en.rx * dt * 2, 2 * M_PI);
    m->alza = clampf(m->alza - en.ry * dt * 1.5f, -1.5f, 1.5f);
    m->dist *= exp(en.ly * dt * 2.4 - (en.toque > 1 ? en.pellizco * .006 : 0));
    m->dist = clampd(m->dist, m->foco < 0 ? 4e4 : cuerpos[m->foco].radio * 1.8, 1.5e11);
    tiempo();
    if (en.nue & (B_CUAD | B_CRUZ)) {
        if (!barco_en_railes(&act)) { negar("Necesitas volar sin empuje fuera de la atmósfera"); return; }
        if (en.nue & B_CUAD) {
            modo(MANIOBRA);
            f.borrador = act;
            if (!act.nodo || act.nodo_inic) {
                f.borrador.nodo = 1;
                f.borrador.nodo_inic = 0;
                f.borrador.nodo_dv = v3(0, 0, 0);
                f.borrador.nodo_t = pa.t + proximo();
            }
        } else if (f.parar) modo(PILOTA);
        else {
            double faltan = act.nodo && !act.nodo_inic ? act.nodo_t - pa.t - 15 : proximo() - 5;
            if (faltan <= 0) { negar("Ya estás cerca del punto"); return; }
            f.parar = pa.t + faltan;
            f.ritmo = faltan > 600 ? 7 : 5;
        }
    }
}

static void editar(void)
{
    Barco *b = &f.borrador;
    f.sel = menu_mover(f.sel, 4);
    int d = (!!(en.rep & B_DER) - !!(en.rep & B_IZQ)) * (en.pul & B_R ? 100 : en.pul & B_L ? 10 : 1);
    double *valor[] = {&b->nodo_t, &b->nodo_dv.x, &b->nodo_dv.y, &b->nodo_dv.z};
    double *a = valor[f.sel];
    *a = f.sel ? clampd(*a + d, -50000, 50000) : clampd(*a + d, pa.t + 1, pa.t + 1e9);
    if (en.nue & B_CRUZ) {
        act.nodo = 1; act.nodo_inic = 0;
        act.nodo_t = b->nodo_t;
        act.nodo_dv = b->nodo_dv;
        act.sas = SAS_NODO;
        modo(PILOTA);
        aviso(TURQ_, "Rumbo de maniobra fijado. El encendido es manual");
    } else if (en.nue & B_CUAD) {
        act.nodo = act.nodo_inic = 0;
        if (act.sas == SAS_NODO) { act.sas = SAS_FIJO; act.qsas = act.q; }
        modo(PILOTA);
    } else if (en.nue & B_CIRC) modo(PILOTA);
}

static int lleva(int marca)
{
    for (int i = 0; i < act.v.n; i++) for (int k = 0; k < 2; k++) {
        int l = act.v.h[i].lat[k];
        if (l && (piezas[l - 1].marcas & marca)) return 1;
    }
    return 0;
}

static int casa(void) { return act.estado == S_POSADA && act.cuerpo == BRISA; }

static void menu(void)
{
    char msg[192];
    if (en.nue & (B_CIRC | B_START)) { modo(PILOTA); return; }
    int lista[NEXP], n = 0;
    if (f.modo == CIENCIA) {
        for (int i = 0; i < NEXP; i++) if (barco_tiene_exp(&act, i)) lista[n++] = i;
        if (!n) { negar("No hay instrumentos a bordo"); modo(ACCIONES); return; }
    } else n = f.modo == PAUSA ? 6 : f.modo == ABANDONO ? 2 : 5;
    f.sel = menu_mover(f.sel, n);
    if (!(en.nue & B_CRUZ)) return;
    sonido(SO_ACEPTAR);
    if (f.modo == PAUSA) {
        switch (f.sel) {
        case 0: modo(PILOTA); break;
        case 1: guardar(0); break;
        case 2: ir_a(PT_CONTROLES); break;
        case 3:
            if (act.t0 < 0) negar("Recupera la nave en la rampa");
            else if (!barco_en_railes(&act) && act.estado != S_POSADA) negar("Espera al aterrizaje o corta el motor en el espacio");
            else guardar(1);
            break;
        case 4: if (casa()) informe_final(0); else negar("Aterriza en Talos para recuperar la nave"); break;
        case 5: modo(ABANDONO); break;
        }
    } else if (f.modo == ABANDONO) {
        if (f.sel) informe_final(1); else modo(PAUSA);
    } else if (f.modo == CIENCIA) {
        int ok = experimentar(&act, pa.t, lista[f.sel], msg, sizeof msg);
        if (ok) { sonido(SO_CIENCIA); modo(PILOTA); }
        aviso(ok ? TURQ_ : ORO_, "%s", msg);
    } else {
        switch (f.sel) {
        case 0: modo(CIENCIA); break;
        case 1: transmitir(&act, msg, sizeof msg); aviso(ORO_, "%s", msg); modo(PILOTA); break;
        case 2: if (lleva(F_PATA)) { act.patas ^= 1; modo(PILOTA); } else negar("La nave no tiene patas"); break;
        case 3: if (lleva(F_SOLAR)) { act.solares ^= 1; modo(PILOTA); } else negar("La nave no tiene paneles"); break;
        case 4: if (casa()) informe_final(0); else negar("Aterriza en Talos para recuperar la nave"); break;
        }
    }
}

static void dib_menu(void)
{
    const char *pausa[] = {"Continuar", "Guardar vuelo", "Controles y guía", "Dejar en Seguimiento", "Recuperar nave", "Dar por perdida"};
    const char *acciones[] = {"Hacer un experimento", "Transmitir datos", act.patas ? "Recoger patas" : "Desplegar patas",
                              act.solares ? "Recoger paneles" : "Desplegar paneles", "Recuperar nave"};
    const char *baja[] = {"Cancelar", "Perder nave y tripulación"};
    const char *tit[] = {"", "Pausa", "Acciones", "Experimentos", "Maniobra", "¿Abandonar la nave?"};
    const char **op = f.modo == PAUSA ? pausa : f.modo == ABANDONO ? baja : acciones;
    int n = f.modo == PAUSA ? LEN(pausa) : f.modo == ABANDONO ? 2 : LEN(acciones);
    rect(0, 0, ANCHO, ALTO, 0x82080100u);
    panel(260, 98, 440, 346);
    texto(T_TIT, 284, 111, CREMA_, IZQ, "%s", tit[f.modo]);
    if (f.modo == CIENCIA) {
        int k = 0;
        for (int i = 0; i < NEXP; i++) if (barco_tiene_exp(&act, i)) {
            const char *pq;
            float v = ciencia_valor(&act, pa.t, i, &pq);
            char s[120];
            if (pq) snprintf(s, sizeof s, "%s   ·   %s", exps[i].nombre, pq);
            else snprintf(s, sizeof s, "%s   ·   %.1f de ciencia", exps[i].nombre, v);
            opcion(276, 152 + 38 * k, 408, s, f.sel == k, v >= 0);
            k++;
        }
    } else for (int i = 0; i < n; i++) opcion(276, 152 + 40 * i, 408, op[i], f.sel == i, 1);
    pie("{^} {v} Elegir      {X} Aceptar      {O} Volver");
}

static void dib_mapa(void)
{
    Barco *b = f.modo == MANIOBRA ? &f.borrador : &act;
    Tramo tr[4], tn[4];
    int nt = 0, nn = 0;
    if (b->estado == S_VUELO) {
        nt = trayectoria(b->cuerpo, b->r, b->vel, pa.t, tr, 4);
        if (b->nodo && !b->nodo_inic) {
            int c; V3 r, v;
            V3 dv = nodo_dv_mundo(b, pa.t, &c, &r, &v);
            nn = trayectoria(c, r, add(v, dv), b->nodo_t, tn, 4);
        }
    }
    escena_mapa(b, pa.t, &f.mapa, tr, nt, tn, nn);
    plat_estado(0, 0, 0);
    if (f.modo == MANIOBRA) {
        char s[4][64];
        snprintf(s[0], 64, "Dentro de %.0f s", b->nodo_t - pa.t);
        snprintf(s[1], 64, "Progrado   %+.0f m/s", b->nodo_dv.x);
        snprintf(s[2], 64, "Normal   %+.0f m/s", b->nodo_dv.y);
        snprintf(s[3], 64, "Radial   %+.0f m/s", b->nodo_dv.z);
        panel(12, 118, 258, 228);
        texto(T_NOR, 26, 129, ORO_, IZQ, "Maniobra   %.0f m/s", len(b->nodo_dv));
        for (int j = 0; j < 4; j++) opcion(22, 168 + j * 40, 238, s[j], j == f.sel, 1);
        pie("{<}{>} Ajustar    {L} x10    {R} x100    {X} Confirmar    {C} Borrar    {O} Cancelar");
    } else {
        panel(12, 462, 250, 40);
        texto(T_NOR, 22, 468, CREMA_, IZQ, "{L}  %s  {R}", f.mapa.foco < 0 ? "Nave" : cuerpos[f.mapa.foco].nombre);
        pie(f.parar ? "{X} Detener avance     {T} Volver" : "{X} Avanzar al nodo o ápside     {C} Maniobra     {A} Zoom     {B} Girar     {T} Volver");
    }
}

static void indicador(int x, const char *nombre, const char *s, u32 c)
{
    texto(T_PEQ, x, 6, GRIS_, IZQ, "%s", nombre);
    texto(T_NOR, x, 26, c, IZQ, "%s", s);
}

static void distancia(char *s, size_t n, double h)
{
    if (!isfinite(h)) snprintf(s, n, "Escape");
    else if (fabs(h) < 10000) snprintf(s, n, "%.0f m", h);
    else if (fabs(h) < 1e7) snprintf(s, n, "%.1f km", h / 1e3);
    else snprintf(s, n, "%.2f Mm", h / 1e6);
}

static void instrumentos(void)
{
    static const char *accion[] = {"Sin etapas", "Encender", "Soltar laterales", "Separar", "Paracaídas"};
    char s[64];
    const Cuerpo *c = &cuerpos[act.cuerpo];
    Orbita o = orbita(c->mu, act.r, act.vel);
    double h = len(act.r) - c->radio;
    int orb = h > fmax(c->atm, 9000);
    rect(0, 0, ANCHO, 60, PANEL);
    rect(0, 59, ANCHO, 1, 0x60959b9eu);
    indicador(16, c->nombre, act.nombre, CREMA_);
    distancia(s, sizeof s, h); indicador(236, "ALTITUD", s, CREMA_);
    snprintf(s, sizeof s, "%.0f m/s", len(orb ? act.vel : barco_vsup(&act)));
    indicador(370, orb ? "ORBITAL" : "SUPERFICIE", s, CREMA_);
    distancia(s, sizeof s, o.ap - c->radio); indicador(508, "APOAPSIS", s, TURQ_);
    distancia(s, sizeof s, o.pe - c->radio); indicador(646, "PERIAPSIS", s, o.pe < c->radio + c->atm ? ORO_ : TURQ_);
    duracion(s, sizeof s, act.t0 < 0 ? 0 : pa.t - act.t0);
    indicador(786, "TIEMPO", s, CREMA_);
    texto(T_NOR, 944, 24, ORO_, DER, "x%d", ritmos[f.ritmo]);
    if (act.nodo && f.modo != MANIOBRA) {
        panel(635, 74, 313, 40);
        texto(T_NOR, 935, 80, ORO_, DER, "Nodo  %+.0f s    %.1f m/s", act.nodo_t - pa.t,
              len(act.nodo_inic ? act.nodo_resto : act.nodo_dv));
    }
    if (f.cartografia) return;
    esfera_actitud(&act, pa.t, 302, 433, 64);
    float capacidad = 0, queda = 0;
    for (int i = seg_inicio(&act.v); i < act.v.n; i++) {
        const Hueco *p = &act.v.h[i];
        capacidad += piezas[p->p].comb;
        queda += p->comb;
        if (p->lat[0]) {
            capacidad += piezas[p->lat[0] - 1].comb * p->nlat[0];
            queda += p->lcomb * p->nlat[0];
        }
    }
    float fr = capacidad ? clampf(queda / capacidad, 0, 1) : 0;
    panel(12, 354, 205, 151);
    texto(T_NOR, 26, 364, CREMA_, IZQ, "{X}  %s", accion[siguiente_accion(&act.v)]);
    texto(T_PEQ, 26, 398, GRIS_, IZQ, "Combustible");
    texto(T_PEQ, 201, 398, CREMA_, DER, "%.0f %%", 100 * fr);
    rect(26, 423, 175, 6, PANEL2); rect(26, 423, 175 * fr, 6, fr < .15f ? CORAL_ : TURQ_);
    texto(T_PEQ, 26, 436, GRIS_, IZQ, "Potencia");
    texto(T_PEQ, 201, 436, CREMA_, DER, "%.0f %%", act.gas * 100);
    rect(26, 461, 175, 6, PANEL2); rect(26, 461, 175 * act.gas, 6, ORO_);
    texto(T_PEQ, 26, 474, CREMA_, IZQ, "Energía %.0f   ·   %.1f g", act.energia, act.g);
    panel(12, 274, 205, 74);
    texto(T_PEQ, 26, 281, act.sas ? TURQ_ : GRIS_, IZQ, "{C} %s", nombre_sas[act.sas]);
    texto(T_PEQ, 26, 314, GRIS_, IZQ, "Vertical");
    texto(T_PEQ, 201, 314, CREMA_, DER, "%+.1f m/s", dot(norm(act.r), act.vel));
    if (act.alerta > .7f) texto(T_NOR, 480, 128, ROJO_, CEN, "PELIGRO ESTRUCTURAL");
    if (h < 10000) {
        char radar[64];
        distancia(radar, sizeof radar, fmax(0, barco_altura(&act, pa.t)));
        panel(791, 124, 157, 38);
        texto(T_PEQ, 935, 131, CREMA_, DER, "Suelo   %s", radar);
    }
    pie("{O} Acciones     {T} Mapa     {L}{R} Potencia     {^}{v} Tiempo     {E} Zoom     {S} Pausa");
}

void vuelo_cuadro(float dt)
{
    if (!en_vuelo) return;
    neventos = 0;
    if (f.modo == SIN_NAVE) {
        f.perdida += dt;
        escena_simular(&act, pa.t, dt);
        if (f.perdida > 2.5f || (en.nue & B_CRUZ)) { informe_final(1); return; }
    } else if (f.modo == MANIOBRA) editar();
    else if (f.modo != PILOTA) menu();
    else if (en.nue & B_START) modo(PAUSA);
    else if ((en.nue & B_TRI) || (f.cartografia && (en.nue & B_CIRC))) {
        f.sas_pulsado = 0;
        f.cartografia ^= 1;
    }
    else if (!f.cartografia && (en.nue & B_CIRC)) modo(ACCIONES);
    else {
        V3 mando = v3(0, 0, 0);
        if (f.cartografia) mapa_mando(dt);
        else mando = pilotaje(dt);
        if (f.modo == PILOTA) simular(dt, mando);
    }
    if (!en_vuelo) return;
    if (f.cartografia) dib_mapa();
    else {
        /* Mantén el horizonte en cuadro y reencuadra al desprender etapas. */
        float alto = nave_alto(&act.v);
        if (alto > 0 && f.altura_camara > alto && !f.zoom)
            f.cam.dist = fmaxf(7, f.cam.dist * alto / f.altura_camara);
        if (alto > 0) f.altura_camara = alto;
        Vista vista = f.cam;
        float horizonte = acos(clampd(cuerpos[act.cuerpo].radio / len(act.r), 0, 1));
        vista.alza = clampf(vista.alza + .84f * horizonte, -1.5f, 1.5f);
        escena_vuelo(&act, pa.t, &vista, pantalla_nueva);
    }
    if (f.modo == SIN_NAVE) {
        texto(T_TIT, 480, 155, ROJO_, CEN, "Nave perdida");
        audio_vuelo(0, 0, 0, 0);
        return;
    }
    instrumentos();
    int abierto = f.sas_pulsado && (f.demora >= .24f || f.elegido >= 0);
    if (abierto) dib_selector();
    if (f.modo != PILOTA && f.modo != MANIOBRA) dib_menu();
    if (!abierto) avisos_dib(68);
    int solido = act.v.n && (piezas[act.v.h[act.v.n - 1].p].marcas & F_SOLIDO);
    float aire = clampf(densidad(act.cuerpo, len(act.r) - cuerpos[act.cuerpo].radio) / 1.225, 0, 1);
    audio_vuelo(f.modo == PILOTA && act.empuje > 0 ? (solido ? 1 : act.gas) : 0, aire,
                solido, f.modo == PILOTA ? clampf(act.qdin / 44000, 0, 1) : 0);
}
