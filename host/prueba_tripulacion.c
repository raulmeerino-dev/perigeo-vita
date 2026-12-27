/* Ejecutar desde la raíz con host/compila.sh build/tripu host/prueba_tripulacion.c */
#include "../src/juego.h"
#include "host.h"
#undef NDEBUG
#include <assert.h>
#include <unistd.h>
#include <sys/stat.h>
#include "pila.h"
extern void host_limpia(void);

int main(void)
{
    juego_iniciar();
    assert(pilotos_libres() == 2 && modelo("piloto") >= 0 && modelo("piloto_arena") >= 0);
    assert(!strcmp(pa.pil[0].nombre, "Mancha") && !strcmp(pa.pil[1].nombre, "Frega"));
    static Barco b[5];
    Plano plano = pa.planos[1];
    plano.h[1].p = P_ALBATROS;
    for (int j = 0; j < 4; j++) {
        barco_en_rampa(&b[j], &plano, 0);
        assert(b[j].tripu == 3);
        assert(embarcar(&b[j]));
        assert(pilotos_libres() == 0);
        for (int k = 0; k < 3; k++) assert(b[j].piloto[k] == j * 3 + k + 1);
    }
    for (int i = 0; i < NPILOTOS; i++) {
        assert(pa.pil[i].estado == 2);
        for (int j = 0; j < i; j++) assert(strcmp(pa.pil[i].nombre, pa.pil[j].nombre));
    }
    b[4].tripu = 1;
    assert(!embarcar(&b[4]));
    mkdir("build/shots", 0777);
    host_limpia();
    Vista v = {-2.2f, .12f, 30};
    escena_vuelo(&b[0], 0, &v, 1);
    d2_fin();
    host_captura("build/shots/tripulacion.png");
    host_limpia();
    rectv(0, 0, ANCHO, ALTO, PANEL2, TINTA);
    for (int i = 0; i < NPILOTOS; i++) {
        float x = 20 + 154 * (i % 6), y = 55 + 226 * (i / 6);
        piloto_dib(i + 1, x, y, 150, -.16f);
        texto(T_NOR, x + 75, y + 158, CREMA_, CEN, "%s", pa.pil[i].nombre);
    }
    d2_fin();
    host_captura("build/shots/reclutas.png");
    b[0].t0 = 0;
    recuperar(&b[0], 5);
    assert(pilotos_libres() == 3 && pa.pil[0].vuelos == 1);
    perder(&b[1]);
    assert(pa.pil[3].estado == 3);
    b[4].tripu = 4;
    assert(embarcar(&b[4]) && pa.pil[3].vuelos == 0);
    /* Guardado en carpeta temporal, sin tocar las partidas locales. */
    char tmp[] = "/tmp/tripu-XXXXXX";
    assert(mkdtemp(tmp) && !chdir(tmp));
    assert(partida_guardar());
    partida_nueva(1);
    assert(pilotos_libres() == 2);
    assert(partida_cargar(0) && pa.pil[0].vuelos == 1 && !strcmp(pa.pil[0].nombre, "Mancha"));
    unlink("build/campana.sav"); rmdir("build"); assert(!chdir("/")); rmdir(tmp);
    puts("OK: dos iniciales, doce plazas, regreso, bajas, reemplazo y guardado");
    return 0;
}
