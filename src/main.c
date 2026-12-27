/* Prueba técnica: 3D con profundidad usando los shaders ya compilados de vita2d,
 * para que el juego no necesite libshacccg.suprx en la consola. */
#include <math.h>
#include <string.h>
#include <psp2/ctrl.h>
#include <psp2/kernel/processmgr.h>
#include <vita2d.h>

/* Globales que exporta libvita2d; no están en su cabecera pública. */
extern float _vita2d_ortho_matrix[16];

typedef struct { float m[16]; } Mat; /* vector fila: v' = v * M */

static Mat mul(Mat a, Mat b)
{
    Mat r;
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += a.m[i * 4 + k] * b.m[k * 4 + j];
            r.m[i * 4 + j] = s;
        }
    return r;
}

static Mat perspectiva(float fov, float aspecto, float cerca, float lejos)
{
    Mat r = {{0}};
    float f = 1.0f / tanf(fov * 0.5f);
    r.m[0] = f / aspecto;
    r.m[5] = f;
    r.m[10] = lejos / (cerca - lejos);
    r.m[11] = -1;
    r.m[14] = cerca * lejos / (cerca - lejos);
    return r;
}

/* Mismo convenio que vita2d: vector fila, traslación en m[12..14]. */
static void poner_matriz(Mat a)
{
    memcpy(_vita2d_ortho_matrix, a.m, sizeof a.m);
}

static void profundidad(int activa)
{
    SceGxmContext *c = vita2d_get_context();
    sceGxmSetFrontDepthFunc(c, activa ? SCE_GXM_DEPTH_FUNC_LESS_EQUAL : SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(c, activa ? SCE_GXM_DEPTH_WRITE_ENABLED : SCE_GXM_DEPTH_WRITE_DISABLED);
}

static void cubo(Mat vista_proy, float a, float x)
{
    static const signed char cara[6][3] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
    vita2d_color_vertex *v = vita2d_pool_memalign(36 * sizeof *v, 16);
    if (!v) return;
    float c = cosf(a), s = sinf(a);
    int n = 0;
    for (int k = 0; k < 6; k++) {
        float N[3] = {cara[k][0], cara[k][1], cara[k][2]};
        float U[3] = {N[1], N[2], N[0]}, V[3] = {N[2], N[0], N[1]};
        float nx = N[0] * c + N[2] * s, luz = 0.25f + 0.75f * fmaxf(0, nx * 0.6f + N[1] * 0.8f);
        static const signed char q[6][2] = {{-1,-1},{1,-1},{1,1},{-1,-1},{1,1},{-1,1}};
        for (int i = 0; i < 6; i++, n++) {
            float p[3];
            for (int j = 0; j < 3; j++) p[j] = N[j] + U[j] * q[i][0] + V[j] * q[i][1];
            v[n].x = p[0] * c + p[2] * s + x;
            v[n].y = p[1];
            v[n].z = -p[0] * s + p[2] * c;
            v[n].color = k < 2 ? RGBA8((int)(242 * luz), (int)(107 * luz), (int)(78 * luz), 255)
                               : RGBA8((int)(47 * luz), (int)(166 * luz), (int)(160 * luz), 255);
        }
    }
    poner_matriz(vista_proy);
    vita2d_draw_array(SCE_GXM_PRIMITIVE_TRIANGLES, v, n);
}

int main(void)
{
    vita2d_init_advanced_with_msaa(1024 * 1024, SCE_GXM_MULTISAMPLE_4X);
    vita2d_set_clear_color(RGBA8(14, 20, 34, 255));
    float orto[16];
    memcpy(orto, _vita2d_ortho_matrix, sizeof orto);
    Mat proy = perspectiva(0.9f, 960.0f / 544.0f, 0.5f, 100.0f);
    Mat vista = {{1,0,0,0, 0,0.94f,0.34f,0, 0,-0.34f,0.94f,0, 0,0,-7,1}};
    Mat vp = mul(vista, proy);
    float a = 0;
    for (;;) {
        SceCtrlData mando;
        memset(&mando, 0, sizeof mando);
        sceCtrlPeekBufferPositive(0, &mando, 1);
        if (mando.buttons & SCE_CTRL_START) break;
        a += 0.02f;
        vita2d_start_drawing();
        profundidad(0);
        memcpy(_vita2d_ortho_matrix, orto, sizeof orto);
        vita2d_clear_screen();
        profundidad(1);
        cubo(vp, a, -0.8f);  /* los dos cubos se cruzan: sin profundidad se vería mal */
        cubo(vp, -a, 0.8f);
        profundidad(0);
        memcpy(_vita2d_ortho_matrix, orto, sizeof orto);
        vita2d_draw_rectangle(24, 24, 60, 6, RGBA8(242, 107, 78, 255));
        vita2d_end_drawing();
        vita2d_swap_buffers();
    }
    vita2d_fini();
    sceKernelExitProcess(0);
    return 0;
}
