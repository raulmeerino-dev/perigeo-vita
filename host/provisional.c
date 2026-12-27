/* Pantallas vacías, para compilar un módulo antes de que existan los demás. */
#include "../src/juego.h"
#define FLOJA __attribute__((weak))
FLOJA void titulo_cuadro(float d) { (void)d; } FLOJA void base_cuadro(float d) { (void)d; } FLOJA void investiga_cuadro(float d) { (void)d; } FLOJA void contratos_cuadro(float d) { (void)d; }
FLOJA void seguimiento_cuadro(float d) { (void)d; } FLOJA void informe_cuadro(float d) { (void)d; } FLOJA void controles_cuadro(float d) { (void)d; } FLOJA void hangar_entrar(void) {} FLOJA void hangar_cuadro(float d) { (void)d; }
FLOJA Barco act; FLOJA int en_vuelo; FLOJA int lanzar(const Plano *p) { (void)p; return 0; } FLOJA void pilotar_flota(int i) { (void)i; } FLOJA void flota_avanza(double a, double b) { (void)a; (void)b; } FLOJA void vuelo_cuadro(float d) { (void)d; }
