/* Ascenso con consignas de prueba al SAS. No se asignan posiciones ni velocidades. Ejecutar en un directorio de pruebas sin partidas. */
#include "../src/juego.h"
#include "host.h"
#include "../src/ruta.h"
#include "plataforma.h"
#include "../src/exterior.h"
#include "../src/operaciones.h"
#include <assert.h>
#include <sys/stat.h>
#include <unistd.h>

static void cuadros(int n) { while (n--) host_cuadro(.05f); }
static void pulsa(u32 b)
{
    en.nue = en.rep = en.pul = b;
    cuadros(1);
    en.pul = 0;
    cuadros(1);
}
static void foto(const char *nombre)
{
    char ruta[128];
    snprintf(ruta, sizeof ruta, "build/shots/%s.png", nombre);
    host_sin_dibujo = 0; cuadros(1); host_captura(ruta); host_sin_dibujo = 1;
    printf("%s  %.1f s   %ld triángulos\n", nombre, pa.t, host_tris);
}

static void apunta(double alza)
{
    V3 arriba = norm(act.r), este = norm(cross(v3(0,0,1), arriba));
    V3 objetivo = add(mul(arriba, cos(alza)), mul(este, sin(alza)));
    V3 eje = qrot(act.q, v3(0,0,1)), giro = cross(eje, objetivo);
    if (len(giro) > 1e-10) act.qsas = qmul(qaxis(norm(giro), atan2(len(giro), dot(eje, objetivo))), act.q);
    act.sas = SAS_FIJO;
}
static void elige(float x, float y, int s)
{
    en.nue = en.rep = en.pul = B_CUAD;
    en.lx = x; en.ly = y; cuadros(2);
    en.pul = 0; en.lx = en.ly = 0; cuadros(1);
    assert(act.sas == s);
}
static void etapa(void)
{
    if (siguiente_accion(&act.v)==ACC_LATERALES && etapa_gastada(&act.v)) pulsa(B_CRUZ);
    if (act.estado == S_VUELO && act.empuje == 0 && siguiente_accion(&act.v) == ACC_SEPARAR) pulsa(B_CRUZ);
}
int main(int argc,char **argv)
{
    if (access("build/libre.sav", F_OK) == 0) return 2;
    setbuf(stdout, NULL);
    mkdir("build", 0777); mkdir("build/shots", 0777);
    juego_iniciar(); host_sin_dibujo = 1; cuadros(16);
    partida_nueva(1); pa.hangar = 1; int estacion=argc>1 && !strcmp(argv[1],"bastion");
    int vuelta=argc>1 && !strcmp(argv[1],"vuelta");
    pa.actual = estacion?plataforma_prueba():pa.planos[vuelta?2:1];
    ir_a(PT_HANGAR); cuadros(18); pulsa(B_START); cuadros(18);
    assert(en_vuelo);
    const Cuerpo *c = &cuerpos[BRISA];
    foto("rampa"); pulsa(B_CRUZ); pulsa(B_R); pulsa(B_R); pulsa(B_ARR); pulsa(B_ARR);
    int espacio = 0;
    double t0=pa.t;
    while (pa.t-t0 < 500 && act.estado == S_VUELO) {
        double h = len(act.r) - c->radio;
        apunta(88 * M_PI / 180 * pow(clampd((h - 300) / 42000, 0, 1), .52));
        if (orbita(c->mu, act.r, act.vel).ap > c->radio + 72000) break;
        etapa(); cuadros(1);
    }
    printf("Corte a %.1f s, altura %.1f km\n", pa.t, (len(act.r)-c->radio)/1000);
    assert(act.estado == S_VUELO && pa.t-t0 < 500);
    pulsa(B_L); pulsa(B_L);
    elige(-1,0,SAS_PRO);
    pulsa(B_ARR); pulsa(B_ARR);
    while (pa.t-t0 < 2000 && act.estado == S_VUELO) {
        Orbita o = orbita(c->mu,act.r,act.vel);
        double t = o.tpe - o.per * .5;
        if (t < 0) t += o.per;
        double dur = (sqrt(c->mu/o.ap) - o.h/o.ap) * nave_masa(&act.v,NULL,NULL,NULL) / fmax(1,empuje_disponible(&act));
        if (!espacio && len(act.r) > c->radio + c->atm) { foto("espacio"); espacio = 1; }
        if (t < dur * .5 + 1 || t > o.per - 30) break;
        cuadros(1);
    }
    pulsa(B_R); pulsa(B_R);
    for (int i = 0; i < 3000 && act.estado == S_VUELO; i++) {
        apunta(M_PI / 2 - atan(clampd(-dot(act.vel,norm(act.r))/150,-.5,.5)));
        if (orbita(c->mu,act.r,act.vel).pe > c->radio + 67000) break;
        etapa(); cuadros(1);
    }
    pulsa(B_L); pulsa(B_L); cuadros(2);
    Orbita o = orbita(c->mu,act.r,act.vel);
    printf("Órbita %.1f x %.1f km tras %.1f s\n",(o.pe-c->radio)/1000,(o.ap-c->radio)/1000,pa.t);
    assert(espacio && barco_en_railes(&act) && o.pe > c->radio + c->atm && o.ap < c->soi);
    if (argc>1 && !strcmp(argv[1],"motor")) {
        double masa=nave_masa(&act.v,NULL,NULL,NULL),ap=o.ap;
        pulsa(B_TRI); pulsa(B_DER);
        assert(fabs(act.gas-.01)<.0001 && !act.nodo);
        en.toque=en.toque_nuevo=1; en.tx=124; en.ty=438; cuadros(2);
        en.toque=0; cuadros(8); foto("motor_mapa");
        assert(fabs(act.gas-.5)<.001 && act.empuje>0 && !act.nodo);
        assert(nave_masa(&act.v,NULL,NULL,NULL)<masa && orbita(c->mu,act.r,act.vel).ap>ap);
        en.toque=en.toque_nuevo=1; en.tx=56; en.ty=480; cuadros(1);
        en.toque=0; cuadros(2); assert(!act.gas && !act.empuje && !act.nodo);
        pulsa(B_DER); pulsa(B_DER|B_IZQ); assert(!act.gas);
        puts("OK control de empuje y consumo desde el mapa");
        return 0;
    }
    if (vuelta || (argc>1 && !strcmp(argv[1],"nix"))) {
        Etapa e[8]; int n=etapas(&act.v,9.81,e,8);
        for (int j=0;j<n;j++) printf("Etapa %d   %.2f m/s\n",j,e[j].dv);
        if (vuelta) {
            cuadros(15);
            while (n>1) {
                assert(siguiente_accion(&act.v)==ACC_SEPARAR);
                pulsa(B_CRUZ); pulsa(B_CRUZ); cuadros(12);
                if (siguiente_accion(&act.v)==ACC_ENCENDER) pulsa(B_CRUZ);
                cuadros(12);
                int restantes=etapas(&act.v,9.81,e,8);
                assert(restantes<n);
                n=restantes;
            }
            printf("Cigüeña, etapa lunar %.2f m/s\n",e[0].dv);
            assert(ruta_capsula(&act));
        }
        double masa=nave_masa(&act.v,NULL,NULL,NULL);
        cuadros(15); pulsa(B_START); pulsa(B_TRI); for (int boton=0;boton<5;boton++) pulsa(B_ABA); foto("salida_nix"); pulsa(B_CRUZ);
        assert(vuelo_ruta());
        int fase=0;
        for (int j=0;j<32000 && vuelo_ruta();j++) {
            if (fase!=vuelo_ruta()) {
                fase=vuelo_ruta();
                printf("Fase %d %s t %.2f h %.1f m\n",fase,cuerpos[act.cuerpo].nombre,pa.t,barco_altura(&act,pa.t));
                if (fase==7) foto("capturada");
            }
            cuadros(1);
        }
        foto("mision"); cuadros(120); foto("mision_fin");
        printf("Final %d, %s, altura %.2f, velocidad %.2f, consumo %.3f t\n",act.estado,cuerpos[act.cuerpo].nombre,barco_altura(&act,pa.t),len(barco_vsup(&act)),masa-nave_masa(&act.v,NULL,NULL,NULL));
        assert(fase==R_FINAL && act.cuerpo==GUIJA && act.estado==S_POSADA && act.piloto[0]);
        if (vuelta) {
            int piloto=act.piloto[0];
            Barco casco=act; casco.patas=0;
            printf("Apoyos %d, altura del casco %.3f, radar %.3f\n",
                   barco_apoyos(&act,pa.t),barco_altura(&casco,pa.t),barco_altura(&act,pa.t));
            assert(!patas_cortas(&act.v) && barco_apoyos(&act,pa.t)>=3 && barco_altura(&casco,pa.t)>.25);
            en.rx=.62f; en.ry=.17f; cuadros(7); en.rx=en.ry=0;
            foto("tren");
            assert(etapas(&act.v,9.81,e,8)==1);
            printf("Margen en Nix %.2f m/s\n",e[0].dv);
            pulsa(B_START); pulsa(B_TRI); for (int boton=0;boton<5;boton++) pulsa(B_ABA); foto("regreso"); pulsa(B_CRUZ);
            assert(vuelo_ruta()==R_SUBIR);
            int para=0,plasma=0;
            for (int j=0;j<50000 && vuelo_ruta();j++) {
                if (fase!=vuelo_ruta()) {
                    fase=vuelo_ruta();
                    printf("Regreso %d %s t %.2f h %.1f m\n",fase,cuerpos[act.cuerpo].nombre,pa.t,barco_altura(&act,pa.t));
                }
                if (!plasma && fase==R_REENTRA && barco_altura(&act,pa.t)<31500) {
                    foto("plasma"); plasma=1;
                }
                if (!para && fase==R_PARA && barco_altura(&act,pa.t)<440) { foto("paracaidas"); para=1; }
                cuadros(1);
            }
            foto("casa");
            assert(para && !vuelo_ruta() && act.cuerpo==BRISA && act.estado==S_POSADA && act.piloto[0]==piloto);
            puts("OK desde el hangar hasta Nix y de vuelta a Talos");
        }
        return 0;
    }
    if (estacion) {
        assert(!nave_tripu(&act.v));
        assert(op_plataforma(&act));
        act.solares=1;
        pulsa(B_START); pulsa(B_ABA); pulsa(B_CRUZ); cuadros(20);
        assert(!en_vuelo && pa.flota[0].usada && partida_cargar(1));
        V3 r0=pa.flota[0].r;
        flota_avanza(pa.t,120); pa.t+=120;
        assert(len(sub(r0,pa.flota[0].r))>150000);
        pilotar_flota(0); cuadros(120); foto("orbita_bastion");
        int grupos=0;
        for (int i=0;i<act.v.n;i++) if (act.v.h[i].p==P_AZOR) grupos++;
        assert(en_vuelo && grupos==2 && act.solares && act.energia>0);
        puts("OK: Bastión desde el hangar, ascenso, órbita, guardado y reanudación");
        return 0;
    }
    if (argc>1 && !strcmp(argv[1],"eva")) {
        assert(eva_permitida());
        pulsa(B_CIRC); pulsa(B_CRUZ); cuadros(10); assert(eva_activa());
        foto("paseo");
        V3 inicio=sub(eva_foco(),act.r);
        en.lx=.08f; en.ly=.07f; cuadros(1200); en.ly=en.lx=0;
        double deriva=len(sub(sub(eva_foco(),act.r),inicio));
        printf("EVA al salir en 60 s: %.6f m\n",deriva);
        assert(deriva<.05);
        en.ly=-1; cuadros(35); en.ly=0; cuadros(60);
        V3 parada=sub(eva_foco(),act.r);
        assert(len(sub(parada,inicio))>4); foto("paseo2");
        cuadros(600);
        deriva=len(sub(sub(eva_foco(),act.r),parada));
        printf("EVA tras frenar en 30 s: %.6f m\n",deriva);
        assert(deriva<.05);
        pulsa(B_TRI); en.lx=1; cuadros(10); en.lx=0;
        parada=sub(eva_foco(),act.r); cuadros(20);
        assert(len(sub(sub(eva_foco(),act.r),parada))>.5);
        en.toque_nuevo=en.toque=1; en.tx=480; en.ty=460; cuadros(1); en.toque=0;
        cuadros(60); parada=sub(eva_foco(),act.r); cuadros(100);
        assert(len(sub(sub(eva_foco(),act.r),parada))<.05);
        /* Un arrastre desde el botón del traje solo mueve la cámara. */
        en.toque_nuevo=en.toque=1; en.tx=480; en.ty=460; cuadros(1);
        en.tx=540; cuadros(1); en.toque=0; cuadros(1);
        en.lx=-1; cuadros(10); en.lx=0; cuadros(30);
        parada=sub(eva_foco(),act.r); cuadros(40);
        assert(len(sub(sub(eva_foco(),act.r),parada))<.05);
        pulsa(B_CUAD); cuadros(170); pulsa(B_CIRC); assert(!eva_activa() && act.piloto[0]);
        puts("OK: salida en órbita, propulsión, cable y regreso");
        return 0;
    }
    en.toque_nuevo=en.toque=1; en.tx=480; en.ty=464; cuadros(1); en.toque=0; cuadros(1);
    en.toque_nuevo=en.toque=1; en.tx=480; en.ty=282; cuadros(1); en.toque=0; cuadros(1);
    assert(act.sas == SAS_NO);
    pulsa(B_CUAD); assert(act.sas == SAS_FIJO);
    const int sas[] = {SAS_FIJO,SAS_NORMAL,SAS_RETRO,SAS_RADIALM,SAS_NO,SAS_ANTI,SAS_PRO,SAS_RADIAL};
    for (int j = 0; j < LEN(sas); j++) if (sas[j]) {
        elige(sin(j*M_PI/4), -cos(j*M_PI/4), sas[j]);
        cuadros(250);
        double acierto = dot(qrot(act.q,v3(0,0,1)), barco_objetivo(&act,pa.t,act.sas));
        printf("%s  producto escalar %.6f\n",nombre_sas[act.sas],acierto);
        assert(acierto > .995);
    }
    elige(-1,0,SAS_PRO); cuadros(220);
    en.nue = en.rep = en.pul = B_CUAD; cuadros(6); en.lx = -1; foto("rumbo");
    en.lx = 0; en.pul = 0; cuadros(1);
    foto("orbital");
    en.nue = en.rep = en.pul = B_SELECT; cuadros(12);
    en.pul = 0; foto("instrumentos");
    en.toque_nuevo = en.toque = 1; en.tx = 480; en.ty = 35; cuadros(1);
    en.toque = 0; cuadros(1);
    pulsa(B_CUAD | B_DER); assert(act.sas == SAS_OBJ && cuerpo_objetivo(&act) == GUIJA);
    pulsa(B_CUAD | B_IZQ); assert(act.sas == SAS_OPOST);
    pulsa(B_CUAD | B_R); assert(act.referencia == REF_SUP);
    pulsa(B_CUAD | B_R); assert(act.referencia == REF_ORB);
    pulsa(B_TRI); foto("mapa");
    /* Seleccionar una posición futura con un dedo y arrastrar el control de progrado. */
    V3 r;
    kepler(c->mu, act.r, act.vel, 140, &r, NULL);
    float x,y;
    assert(mapa_punto(BRISA,r,&x,&y) && x > 244);
    /* Al posar el segundo dedo debe seguir corriendo el reloj del mapa. */
    double previo = pa.t;
    en.toque_nuevo = en.toque = 1; en.tx = x; en.ty = y; cuadros(1);
    en.toque = 2; cuadros(1); en.toque = 0; cuadros(1);
    assert(pa.t > previo + .1);
    double t = pa.t;
    en.toque_nuevo = en.toque = 1; en.tx = x; en.ty = y; cuadros(1);
    en.toque = 0; cuadros(1); assert(pa.t - t < .1);
    double detenido = pa.t;
    cuadros(2); assert(pa.t == detenido);
    en.toque_nuevo = en.toque = 1;
    en.tx = clampf(x,386,876) + 57; en.ty = clampf(y,150,425); cuadros(1);
    en.tx += 45; cuadros(1); en.toque = 0; foto("maniobra");
    en.toque_nuevo = en.toque = 1; en.tx = 24; en.ty = 528; cuadros(1);
    en.toque = 0; cuadros(1);
    assert(act.nodo && fabs(act.nodo_t - t - 140) < 1 && act.nodo_dv.x > 80);
    pulsa(B_CUAD); pulsa(B_SELECT); pulsa(B_CRUZ);
    V3 v; int cuerpo;
    V3 dv = nodo_dv_mundo(&act,pa.t,&cuerpo,&r,&v);
    assert(orbita(c->mu,r,add(v,dv)).e < 1e-4);
    pulsa(B_CUAD); pulsa(B_ARR); pulsa(B_CRUZ);
    assert(!act.nodo);
    pulsa(B_CUAD); pulsa(B_DER | B_R); pulsa(B_CRUZ);
    assert(act.sas == SAS_NODO && act.nodo && act.nodo_dv.x == 10);
    pulsa(B_TRI); elige(0,1,SAS_NODO);
    pulsa(B_START); pulsa(B_ABA); pulsa(B_CRUZ);
    assert(!en_vuelo && pa.flota[0].usada);
    cuadros(20); assert(partida_cargar(1)); pilotar_flota(0); cuadros(20);
    assert(en_vuelo && act.nodo && act.piloto[0] == 1 && !pa.flota[0].usada);
    /* Encendido real tras la reanudación. El nodo no altera por sí solo la órbita. */
    assert(act.referencia == REF_ORB);
    pulsa(B_TRI); pulsa(B_CRUZ); pulsa(B_CRUZ);
    for (int i = 0; i < 500 && act.nodo_t - pa.t > 15.5; i++) cuadros(1);
    assert(act.nodo_t - pa.t > 14 && act.nodo_t - pa.t <= 15.5);
    pulsa(B_TRI);
    while (act.nodo_t - pa.t > .4) cuadros(1);
    double masa = nave_masa(&act.v, NULL, NULL, NULL);
    assert(dot(qrot(act.q,v3(0,0,1)),barco_objetivo(&act,pa.t,SAS_NODO)) > .995);
    pulsa(B_R); pulsa(B_R);
    for (int j=0; j<20 && len(act.nodo_resto)>1.5; j++) cuadros(1);
    pulsa(B_L); pulsa(B_L);
    printf("Impulso pendiente tras el encendido %.2f m/s\n",len(act.nodo_resto));
    assert(len(act.nodo_resto)<2 && nave_masa(&act.v,NULL,NULL,NULL) < masa);
    printf("OK: trayectoria continua, SAS, maniobra y reanudación. Pico %lu bytes\n",host_cua_max);
    return 0;
}
