#include "plat.h"
#include <psp2/audioout.h>
#include <psp2/ctrl.h>
#include <psp2/io/dirent.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/power.h>
#include <psp2/touch.h>
#include <vita2d.h>

int _newlib_heap_size_user = 96 * 1024 * 1024;

/* Globales de libvita2d: usamos sus shaders ya compilados con nuestras matrices. */
extern SceGxmVertexProgram *_vita2d_colorVertexProgram, *_vita2d_textureVertexProgram;
extern SceGxmFragmentProgram *_vita2d_colorFragmentProgram, *_vita2d_textureTintFragmentProgram;
extern const SceGxmProgramParameter *_vita2d_colorWvpParam, *_vita2d_textureWvpParam, *_vita2d_textureTintColorParam;

Entrada en;
static SceGxmContext *ctx;

/* --- memoria --- */
static u8 *bloque; static size_t blo_n, blo_u;
static void *gpu_mapa(size_t n, SceKernelMemBlockType tipo)
{
    void *p;
    SceUID id = sceKernelAllocMemBlock("perigeo", tipo, n, NULL);
    if (id < 0 || sceKernelGetMemBlockBase(id, &p) < 0) return NULL;
    if (sceGxmMapMemory(p, n, SCE_GXM_MEMORY_ATTRIB_READ) < 0) return NULL;
    return p;
}
void *plat_gpu(size_t n)
{
    n = (n + 15) & ~15u;
    if (blo_u + n > blo_n) {
        blo_n = n > 2u << 20 ? (n + 4095) & ~4095u : 2u << 20;
        bloque = gpu_mapa(blo_n, SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE); blo_u = 0;
        if (!bloque) { blo_n = 0; return NULL; }
    }
    void *p = bloque + blo_u; blo_u += n;
    return p;
}
/* Tres cuadros en vuelo: la GPU puede ir dos por detrás. */
#define CUADRO_N (3u << 20)
static u8 *anillo[3]; static int cual; static size_t cua_u;
void *plat_cuadro(size_t n)
{
    n = (n + 15) & ~15u;
    if (cua_u + n > CUADRO_N) return NULL;
    void *p = anillo[cual] + cua_u; cua_u += n;
    return p;
}

/* --- dibujo --- */
static vita2d_texture *tex[64]; static int ntex = 1;
int plat_textura(int w, int h, const u32 *px, int repetir)
{
    vita2d_texture *t = ntex < 64 ? vita2d_create_empty_texture(w, h) : NULL;
    if (!t) return 0;
    u8 *d = vita2d_texture_get_datap(t); int s = vita2d_texture_get_stride(t);
    for (int y = 0; y < h; y++) memcpy(d + y * s, px + y * w, w * 4);
    vita2d_texture_set_filters(t, SCE_GXM_TEXTURE_FILTER_LINEAR, SCE_GXM_TEXTURE_FILTER_LINEAR);
    SceGxmTextureAddrMode m = repetir ? SCE_GXM_TEXTURE_ADDR_REPEAT : SCE_GXM_TEXTURE_ADDR_CLAMP;
    sceGxmTextureSetUAddrMode(&t->gxm_tex, m);
    sceGxmTextureSetVAddrMode(&t->gxm_tex, SCE_GXM_TEXTURE_ADDR_CLAMP);
    tex[ntex] = t;
    return ntex++;
}
void plat_estado(int prueba, int escribe, int suma)
{
    sceGxmSetFrontDepthFunc(ctx, prueba ? SCE_GXM_DEPTH_FUNC_LESS_EQUAL : SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(ctx, escribe ? SCE_GXM_DEPTH_WRITE_ENABLED : SCE_GXM_DEPTH_WRITE_DISABLED);
    vita2d_set_blend_mode_add(suma);
}
static const u16 *indices(const u16 *i) { return i ? i : vita2d_get_linear_indices(); }
void plat_color(const M4 *m, const VC *v, const u16 *idx, int n)
{
    if (!v || n <= 0) return;
    void *u;
    sceGxmSetVertexProgram(ctx, _vita2d_colorVertexProgram);
    sceGxmSetFragmentProgram(ctx, _vita2d_colorFragmentProgram);
    if (sceGxmReserveVertexDefaultUniformBuffer(ctx, &u) < 0) return;
    sceGxmSetUniformDataF(u, _vita2d_colorWvpParam, 0, 16, m->m);
    sceGxmSetVertexStream(ctx, 0, v);
    sceGxmDraw(ctx, SCE_GXM_PRIMITIVE_TRIANGLES, SCE_GXM_INDEX_FORMAT_U16, indices(idx), n);
}
void plat_tex(const M4 *m, const VT *v, const u16 *idx, int n, int t, u32 c)
{
    if (!v || n <= 0 || t <= 0 || t >= ntex) return;
    void *u;
    float f[4] = {(c & 255) / 255.f, (c >> 8 & 255) / 255.f, (c >> 16 & 255) / 255.f, (c >> 24) / 255.f};
    sceGxmSetVertexProgram(ctx, _vita2d_textureVertexProgram);
    sceGxmSetFragmentProgram(ctx, _vita2d_textureTintFragmentProgram);
    if (sceGxmReserveVertexDefaultUniformBuffer(ctx, &u) < 0) return;
    sceGxmSetUniformDataF(u, _vita2d_textureWvpParam, 0, 16, m->m);
    if (sceGxmReserveFragmentDefaultUniformBuffer(ctx, &u) < 0) return;
    sceGxmSetUniformDataF(u, _vita2d_textureTintColorParam, 0, 4, f);
    sceGxmSetFragmentTexture(ctx, 0, &tex[t]->gxm_tex);
    sceGxmSetVertexStream(ctx, 0, v);
    sceGxmDraw(ctx, SCE_GXM_PRIMITIVE_TRIANGLES, SCE_GXM_INDEX_FORMAT_U16, indices(idx), n);
}

/* --- archivos --- */
void *plat_leer(const char *nombre, int *n)
{
    char r[128]; snprintf(r, sizeof r, "app0:data/%s", nombre);
    SceUID f = sceIoOpen(r, SCE_O_RDONLY, 0);
    if (f < 0) return NULL;
    int t = (int)sceIoLseek(f, 0, SCE_SEEK_END); sceIoLseek(f, 0, SCE_SEEK_SET);
    u8 *d = malloc(t + 1);
    int k = 0;
    while (d && k < t) { int l = sceIoRead(f, d + k, t - k); if (l <= 0) break; k += l; }
    sceIoClose(f);
    if (!d || k < t) { free(d); return NULL; }
    d[t] = 0; if (n) *n = t;
    return d;
}
#define CARPETA "ux0:data/perigeo/"
int plat_guardar(const char *nombre, const void *d, int n)
{
    char a[128], b[128];
    snprintf(a, sizeof a, CARPETA "%s", nombre); snprintf(b, sizeof b, CARPETA "%s.tmp", nombre);
    sceIoMkdir("ux0:data", 0777); sceIoMkdir("ux0:data/perigeo", 0777);
    SceUID f = sceIoOpen(b, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777);
    if (f < 0) return 0;
    int k = sceIoWrite(f, d, n);
    sceIoClose(f);
    if (k != n) return 0;
    sceIoRemove(a);               /* se escribe aparte para no perder la partida a medias */
    return sceIoRename(b, a) >= 0;
}
int plat_cargar(const char *nombre, void *d, int n)
{
    char a[128]; int k = 0;
    for (int i = 0; i < 2 && k <= 0; i++) {
        snprintf(a, sizeof a, CARPETA "%s%s", nombre, i ? ".tmp" : "");
        SceUID f = sceIoOpen(a, SCE_O_RDONLY, 0);
        if (f < 0) continue;
        k = sceIoRead(f, d, n); sceIoClose(f);
    }
    return k > 0 ? k : 0;
}

/* --- entrada --- */
static float eje(u8 v) { float x = (v - 127.5f) / 127.5f; return fabsf(x) < 0.18f ? 0 : (x - (x > 0 ? 0.18f : -0.18f)) / 0.82f; }
static void leer_entrada(void)
{
    static const u32 t[12] = {SCE_CTRL_CROSS, SCE_CTRL_CIRCLE, SCE_CTRL_SQUARE, SCE_CTRL_TRIANGLE, SCE_CTRL_UP, SCE_CTRL_DOWN,
                              SCE_CTRL_LEFT, SCE_CTRL_RIGHT, SCE_CTRL_LTRIGGER, SCE_CTRL_RTRIGGER, SCE_CTRL_START, SCE_CTRL_SELECT};
    static int cuenta; static float dist;
    SceCtrlData c; memset(&c, 128, sizeof c); c.buttons = 0;
    sceCtrlPeekBufferPositive(0, &c, 1);
    u32 b = 0;
    for (int i = 0; i < 12; i++) if (c.buttons & t[i]) b |= 1u << i;
    en.nue = b & ~en.pul;
    cuenta = b == en.pul && b ? cuenta + 1 : 0;
    en.rep = en.nue | (cuenta > 22 && cuenta % 5 == 0 ? b : 0);
    en.pul = b;
    en.lx = eje(c.lx); en.ly = eje(c.ly); en.rx = eje(c.rx); en.ry = eje(c.ry);
    SceTouchData d; memset(&d, 0, sizeof d);
    sceTouchPeek(SCE_TOUCH_PORT_FRONT, &d, 1);
    int k = d.reportNum;
    en.toque_nuevo = k == 1 && en.toque == 0; en.pellizco = 0;
    if (k > 0) { en.tx = d.report[0].x / 2.f; en.ty = d.report[0].y / 2.f; }
    if (k > 1) {
        float n = hypotf(d.report[0].x - d.report[1].x, d.report[0].y - d.report[1].y) / 2;
        if (en.toque > 1) en.pellizco = n - dist;
        dist = n;
    }
    en.toque = k;
}

static int hilo_audio(SceSize a, void *b)
{
    (void)a; (void)b;
    static int16_t buf[2][1024 * 2] __attribute__((aligned(64)));
    int p = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN, 1024, 48000, SCE_AUDIO_OUT_MODE_STEREO), i = 0;
    if (p < 0) return 0;
    for (;;) { audio_mezcla(buf[i], 1024); if (sceAudioOutOutput(p, buf[i]) < 0) break; i ^= 1; }
    return 0;
}

int main(void)
{
    scePowerSetArmClockFrequency(444); scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222); scePowerSetGpuXbarClockFrequency(166);
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
    vita2d_init_advanced_with_msaa(256 * 1024, SCE_GXM_MULTISAMPLE_4X);
    vita2d_set_clear_color(0xff000000);
    ctx = vita2d_get_context();
    for (int i = 0; i < 3; i++) if (!(anillo[i] = gpu_mapa(CUADRO_N, SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE))) sceKernelExitProcess(1);
    juego_iniciar();
    SceUID h = sceKernelCreateThread("audio", hilo_audio, 0x40, 0x8000, 0, 0, NULL);
    if (h >= 0) sceKernelStartThread(h, 0, NULL);
    u32 antes = sceKernelGetProcessTimeLow();
    while (!juego_salir) {
        u32 ahora = sceKernelGetProcessTimeLow();
        float dt = clampf((ahora - antes) / 1e6f, 0.005f, 0.05f); antes = ahora;
        leer_entrada();
        cual = (cual + 1) % 3; cua_u = 0;
        vita2d_start_drawing();
        plat_estado(0, 0, 0);
        vita2d_clear_screen();
        juego_cuadro(dt);
        plat_estado(0, 0, 0);
        vita2d_end_drawing();
        vita2d_swap_buffers();
    }
    vita2d_wait_rendering_done();
    sceKernelExitProcess(0);
    return 0;
}
