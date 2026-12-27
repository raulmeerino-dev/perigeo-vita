/* Solo lectura. Se ejecuta sobre copias de las partidas de prueba de 0.11. */
#include "../src/juego.h"
#include <assert.h>
int main(void)
{
    juego_iniciar();
    assert(partida_hay(0) && partida_cargar(0));
    assert(pa.vuelos && pa.nplanos>=4 && pa.actual.n>=3 && pa.pil[0].estado==1);
    printf("Campaña recuperada: %d vuelos, %.1f ciencia\n",pa.vuelos,pa.ciencia);
    assert(partida_hay(1) && partida_cargar(1));
    Barco *b=pa.flota;
    assert(b->usada && b->nodo && b->piloto[0]==1 && b->v.n && b->referencia==REF_ORB);
    printf("Nave recuperada: %s con %s, nodo %.1f m/s\n",b->nombre,pa.pil[0].nombre,len(b->nodo_dv));
    return 0;
}
