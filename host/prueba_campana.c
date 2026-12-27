/* Recorrido de campaña con mandos. Ejecutar en un directorio de pruebas sin partidas. */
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
    if (access("build/campana.sav", F_OK) == 0 || access("build/libre.sav", F_OK) == 0) {
        puts("Usa una carpeta de pruebas sin partidas"); return 2;
    }
    setbuf(stdout, NULL);
    mkdir("build", 0777); mkdir("build/shots", 0777);
    juego_iniciar(); host_sin_dibujo = 1; cuadros(16);
    ir_a(PT_HANGAR); cuadros(18); foto("taller");
    double fondos = pa.fondos;
    pulsa(B_START); cuadros(18);
    assert(en_vuelo && act.estado == S_POSADA && act.piloto[0] == 1);
    assert(pa.fondos == fondos - plano_precio(&pa.actual));
    assert(len(sub(act.r, a_inercial(BRISA, act.rf, pa.t))) < 1e-4);
    foto("primer_salto");
    pulsa(B_CRUZ); cuadros(80);
    assert(act.estado == S_VUELO && act.empuje > 0);
    foto("ignicion");
    pulsa(B_START); double t = pa.t; cuadros(15); assert(pa.t == t);
    pulsa(B_ABA); pulsa(B_CRUZ); pulsa(B_CIRC);
    assert(!pa.flota[0].usada);
    pulsa(B_ARR); pulsa(B_ARR);
    for (int i = 0; i < 500 && dot(act.r, act.vel) >= 0; i++) cuadros(1);
    printf("Apogeo %.1f m\n", barco_altura(&act, pa.t));
    assert(pa.hechos[0] && act.estado == S_VUELO);
    foto("apogeo");
    pulsa(B_CIRC); pulsa(B_CRUZ); pulsa(B_CRUZ);
    assert(act.nexp == 1);
    en.nue = en.rep = en.pul = B_CUAD; cuadros(7);
    en.lx = 1; foto("sas");
    en.pul = 0; en.lx = 0; cuadros(1);
    assert(act.sas == SAS_RETRO);
    pulsa(B_ARR); pulsa(B_ARR);
    for (int i = 0; i < 5000 && (barco_altura(&act, pa.t) > 5000 || len(barco_vsup(&act)) >= 280) && act.estado == S_VUELO; i++) cuadros(1);
    printf("Apertura a %.0f m y %.1f m/s\n", barco_altura(&act, pa.t), len(barco_vsup(&act)));
    assert(len(barco_vsup(&act)) < 300);
    pulsa(B_CRUZ); pulsa(B_SELECT); pulsa(B_SELECT); cuadros(20); foto("descenso");
    for (int i = 0; i < 3500 && act.estado == S_VUELO; i++) cuadros(1);
    printf("Estado al volver %d   altura %.2f m\n", act.estado, barco_altura(&act, pa.t));
    assert(act.estado == S_POSADA);
    float ciencia = pa.ciencia;
    pulsa(B_CIRC); pulsa(B_ARR); pulsa(B_CRUZ); cuadros(45); foto("regreso");
    assert(!en_vuelo && pa.pil[0].estado == 1 && pa.pil[0].vuelos == 1 && pa.ciencia > ciencia);
    assert(partida_cargar(0) && pa.pil[0].vuelos == 1 && !pa.flota[0].usada);
    printf("OK: hangar, rampa, vuelo, contrato, experimento, aterrizaje, informe y guardado. Pico %lu bytes\n", host_cua_max);
    return 0;
}
