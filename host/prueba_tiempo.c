#include "../src/nexo.h"
/* Control del tiempo en una partida desechable. */
#include "../src/juego.h"
#include "host.h"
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
int main(void)
{
    if (!access("build/campana.sav", F_OK) || !access("build/libre.sav", F_OK) ||
        !access("build/mandos.sav", F_OK)) return 2;
    setbuf(stdout, NULL);
    mkdir("build",0777); mkdir("build/shots",0777);
    juego_iniciar(); host_sin_dibujo = 1; cuadros(16);
    partida_nueva(0);
    pa.tec[7]=pa.tec[1]=pa.tec[5]=1;
    Pila p={.nombre="Estela",.n=5}; Plano q;
    p.h[0].p=P_NEXO; p.h[1].p=P_MIRLO; p.h[2].p=P_S2; p.h[3].p=P_S1; p.h[4].p=P_CHISPA;
    p.h[1].lat[1]=P_ANT+1; p.h[1].nlat[1]=1;
    p.h[2].lat[1]=P_SOLAR+1; p.h[2].nlat[1]=2;
    p.h[3].lat[1]=P_BAT+1; p.h[3].nlat[1]=1;
    plano_de_pila(&q,&p); assert(plano_sano(&q));
    Barco b; barco_en_rampa(&b,&q,0);
    /* Escenario reproducible con dos naves sobre órbitas circulares. */
    b.t0=0; b.estado=S_VUELO; b.solares=1;
    b.r=mul(base_dir,cuerpos[BRISA].radio+82000);
    b.vel=mul(norm(cross(v3(0,0,1),b.r)),sqrt(cuerpos[BRISA].mu/len(b.r)));
    assert(barco_guardar_flota(&b)==0);
    strcpy(b.nombre,"Correo"); b.v.h[2].comb=.2;
    b.r=rotz(b.r,-.003); b.vel=rotz(b.vel,-.003);
    assert(barco_guardar_flota(&b)==1);
    pilotar_flota(1); cuadros(125);
    double tiempo=pa.t;
    vuelo_suspendido(); cuadros(10); assert(tiempo==pa.t); foto("pausa");
    pulsa(B_CUAD); foto("tiempo"); pulsa(B_CRUZ);
    Instante *i=malloc(sizeof *i); assert(i && rapido_lee(i) && i->p.t==tiempo);
    pulsa(B_START); cuadros(810); assert(pa.t>tiempo+40);
    pulsa(B_START); pulsa(B_CUAD); pulsa(B_ABA); pulsa(B_ABA); pulsa(B_CRUZ);
    foto("rebobinar"); pulsa(B_ABA); pulsa(B_CRUZ); pulsa(B_CRUZ);
    assert(pa.t>tiempo+12 && pa.t<tiempo+25);
    pulsa(B_START); cuadros(2);
    act.estado=S_PERDIDA; cuadros(55); foto("perdida");
    pulsa(B_CUAD); pulsa(B_ARR); pulsa(B_CRUZ); pulsa(B_CRUZ);
    assert(act.estado==S_VUELO && pa.t==tiempo && act.v.h[2].comb==i->nave.v.h[2].comb);
    pulsa(B_START); cuadros(4); assert(pa.t>tiempo);
    pulsa(B_START); pulsa(B_CUAD);
    pulsa(B_ABA); pulsa(B_ABA); pulsa(B_ABA); pulsa(B_CRUZ);
    cuadros(150); printf("Avance %.2f\n",pa.t-tiempo); assert(pa.t>tiempo+29 && pa.t<tiempo+39);
    pulsa(B_START); pulsa(B_ABA); pulsa(B_CRUZ); cuadros(28);
    assert(!en_vuelo); foto("centrorapido");
    pulsa(B_SELECT); pulsa(B_ARR); pulsa(B_CRUZ); cuadros(20);
    assert(en_vuelo && pa.t==tiempo);
    int modo=pa.libre; pa.libre=!modo; assert(!rapido_lee(i)); pa.libre=modo;
    rapido_borrar(modo); assert(!rapido_lee(i)); free(i);
    puts("OK: reposo, guardado rápido, rebobinado, pérdida, avance y carga desde la base");
    return 0;
}
