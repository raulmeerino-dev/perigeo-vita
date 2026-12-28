#ifndef DESTINOS_H
#define DESTINOS_H

int destinos_hay(void);
void destinos_abrir(void);
void destinos_suelo(int c);
int destinos_aterrizar(void);
int destinos_astro(void);
double destinos_altura(void);
/* -3 órbita, -2 orden rechazada, -1 vuelve al piloto, 0 sigue en el selector, 1 destino local, 2 + índice para un traslado. */
int destinos_cuadro(void);

#endif
