/* Genera data/p_<n>.jpg (mapas cilíndricos) con el mismo terreno que usa el juego. */
#include "../src/mundo.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
int main(void)
{
    mundo_iniciar();
    #pragma omp parallel for schedule(dynamic)
    for (int c = 0; c < NCUERPOS; c++) {
        int W = c == BRISA ? 2048 : 1024, H = W / 2; u8 *p = malloc(W * H * 3); double R = cuerpos[c].radio, e = M_PI / H;
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            double la = M_PI / 2 - (y + .5) * e, lo = (x + .5) * 2 * M_PI / W - M_PI; V3 n = v3(cos(la) * cos(lo), cos(la) * sin(lo), sin(la)), E = v3(-sin(lo), cos(lo), 0), N = cross(n, E); double h = altura(c, n), hx = altura(c, norm(mad(n, E, e))), hy = altura(c, norm(mad(n, N, e)));
            float gx = (hx - h) / (e * R), gy = (hy - h) / (e * R), o[3]; if (c == BRISA && h < 0) gx = gy = 0; color_suelo(c, n, h, sqrtf(gx * gx + gy * gy) * 2, o);
            float k = c == LUMBRE || c == VENDAVAL ? 1 : clampf(1 + (gx * 0.8f - gy * 0.5f) * 3.2f, 0.55f, 1.45f); /* algo de relieve */
            for (int i = 0; i < 3; i++) p[(y * W + x) * 3 + i] = (u8)(clampf(o[i] * k, 0, 1) * 255);
        }
        char f[64]; snprintf(f, sizeof f, "data/p_%d.jpg", c); stbi_write_jpg(f, W, H, 3, p, 88); free(p);
    }
    return 0;
}
