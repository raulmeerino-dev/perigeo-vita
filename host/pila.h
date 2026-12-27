/* Las pruebas describen muchas naves como pilas: aquí se convierten solas al árbol del juego. */
#ifndef PILA_H
#define PILA_H
#include "../src/nave.h"
static inline const Plano *de_pila_(const void *f) { static Plano o[8]; static int k; Plano *p = &o[k++ & 7]; plano_de_pila(p, f); return p; }
static inline const Plano *igual_(const void *p) { return p; }
#define PLN(x) (_Generic((x), Pila *: de_pila_, const Pila *: de_pila_, default: igual_)(x))
#define barco_en_rampa(b, p, t) barco_en_rampa(b, PLN(p), t)
#define nave_de_plano(v, p) nave_de_plano(v, PLN(p))
#define plano_precio(p) plano_precio(PLN(p))
#define plano_aviso(p) plano_aviso(PLN(p))
/* Grupos de la pila principal: sin contar lo que va a los lados. */
static inline int en_pila(const Nave *v) { int s = 0; for (int i = 0; i < v->n; i++) s += v->h[i].como != J_LADO; return s; }
static inline int busca_pieza(const Nave *v, int p) { for (int i = 0; i < v->n; i++) if (v->h[i].p == p) return i; return -1; }
/* El motor de la pila que está en la base, o el último grupo de la columna. */
static inline int de_abajo(const Nave *v) { return nave_geo(v)->bas[0]; }
#endif
