/* Escribe en build/audio un WAV de cada sonido y mide pico, nivel, componente continua, saltos y coste.
   gcc -O2 -Isrc -o build/pa host/prueba_audio.c src/audio.c -lm && build/pa */
#include "../src/audio.h"
#include "../src/plat.h"
#include <sys/stat.h>
#include <time.h>
#define FS 48000
static int16_t buf[FS * 130 * 2]; static int nb; static double coste, peor; static long bloques; static int malos;
static double seg(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
static void corre(float s) { for (int k = (int)(s * FS / 1024 + .5f); k > 0 && nb + 1024 <= FS * 130; k--) { double a = seg(); audio_mezcla(buf + nb * 2, 1024); a = seg() - a; coste += a; if (a > peor) peor = a; bloques++; nb += 1024; } }
static void wav(const char *n)
{
    char r[80]; snprintf(r, sizeof r, "build/audio/%s.wav", n); FILE *f = fopen(r, "wb"); if (!f) exit(1);
    u32 d = nb * 4, c[11] = {0x46464952, d + 36, 0x45564157, 0x20746d66, 16, 0x20001, FS, FS * 4, 0x100004, 0x61746164, d}; fwrite(c, 4, 11, f); fwrite(buf, 4, nb, f); fclose(f);
}
/* salto: mayor segunda diferencia frente a su media local (un chasquido destaca sobre su entorno) */
static void mide(const char *n, float max_pico)
{
    double e = 0, m = 0; int pico = 0, tope = 0, corte = 0; for (int i = 0; i < nb * 2; i++) { int x = buf[i], a = abs(x); if (a > pico) pico = a; if (a >= 32440) tope++; e += (double)x * x; m += x; }
    double peor_r = 0; int donde = 0; float loc = 40; for (int i = 2; i < nb; i++) { int x = buf[i * 2] - 2 * buf[i * 2 - 2] + buf[i * 2 - 4]; float a = abs(x); if (a / (loc + 60) > peor_r && a > 300) { peor_r = a / (loc + 60); donde = i; } loc += (a - loc) * .01f; }
    if (nb) corte = abs(buf[nb * 2 - 2]);
    double rms = 20 * log10(sqrt(e / (nb * 2)) / 32768 + 1e-9), p = pico / 32768., cc = m / (nb * 2) / 32768; int mal = p > max_pico || tope || fabs(cc) > .002; malos += mal;
    printf("%-16s pico %.3f  rms %6.1f dB  tope %d  continua %+.5f  salto %4.1fx en %.3f s  final %d%s\n", n, p, rms, tope, cc, peor_r, donde / (float)FS, corte, mal ? "  <-- REVISAR" : ""); wav(n);
}
static void calla(void) { audio_vuelo(0, 1, 0, 0); audio_musica(0); nb = 0; corre(6); nb = 0; }
int main(void)
{
    static const char *nom[] = {"mover", "aceptar", "volver", "no", "separa", "enciende", "paracaidas", "explota", "ciencia", "contrato", "investiga", "pieza", "alarma", "tren", "onda", "dato"};
    static const float mot[] = {.1f, .4f, 1}; char s[40]; mkdir("build", 0777); mkdir("build/audio", 0777); audio_volumen = 1; calla();
    corre(1); mide("silencio", .0001f);
    for (int i = 0; i < LEN(nom); i++) { calla(); corre(.1f); sonido(i); corre(i == SO_EXPLOTA ? 4 : 1.8f); mide(nom[i], i == SO_EXPLOTA ? .95f : .75f); }
    for (int v = 0; v < 3; v++) for (int i = 0; i < 3; i++) { calla(); audio_vuelo(mot[i], v == 1 ? 0 : 1, v == 2, 0); corre(3); audio_vuelo(0, v == 1 ? 0 : 1, v == 2, 0); corre(1); snprintf(s, sizeof s, "motor%s_%d", v == 1 ? "_vacio" : v == 2 ? "_solido" : "", (int)(mot[i] * 100)); mide(s, .95f); }
    for (int i = 0; i < 3; i++) { calla(); audio_vuelo(0, 1, 0, mot[i]); corre(4); snprintf(s, sizeof s, "viento_%d", (int)(mot[i] * 100)); mide(s, .8f); }
    calla(); audio_musica(1); corre(125); mide("musica_base", .6f); calla(); audio_musica(2); corre(85); mide("musica_espacio", .6f);
    for (int i=3;i<=5;i++) { calla(); audio_musica(i); corre(36); mide(i==3?"frente":i==4?"reentrada":"exploracion",.6f); }
    calla(); audio_musica(2); corre(2); sonido(SO_ENCIENDE); audio_vuelo(1, 1, 1, .5f); corre(3); for (int i = 0; i < 10; i++) sonido(SO_SEPARA); sonido(SO_EXPLOTA); corre(.3f); sonido(SO_EXPLOTA); sonido(SO_ALARMA); corre(2); audio_vuelo(0, 1, 0, 0); corre(3); mide("todo_junto", .999f);
    calla(); for (int i = 0; i < 40; i++) { sonido(SO_MOVER); corre(.043f); } corre(.5f); mide("menu_rapido", .75f);
    printf("coste medio %.1f us y peor %.1f us por bloque de 1024 (21333 us de sonido): %.2f %% de un núcleo de este equipo\n", coste / bloques * 1e6, peor * 1e6, coste / bloques / (1024. / FS) * 100);
    printf("%s\n", malos ? "HAY SONIDOS QUE REVISAR" : "todo dentro de los límites"); return malos != 0;
}
