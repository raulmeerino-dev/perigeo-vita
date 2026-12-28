#ifndef DESTINOS_H
#define DESTINOS_H

int destinos_hay(void);
void destinos_abrir(void);
/* -2 orden rechazada, -1 vuelve al piloto, 0 sigue en el selector, 1 destino local, 2 + índice para un traslado Talos/Nix. */
int destinos_cuadro(void);

#endif
