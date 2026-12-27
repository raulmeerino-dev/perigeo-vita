#include "juego.h"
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

/* Símbolos que lee vita-elf-create: montón de newlib y pila del hilo principal (256 KB por defecto). */
unsigned int _newlib_heap_size_user = 96 * 1024 * 1024;
unsigned int sceUserMainThreadStackSize = 1024 * 1024;

/* Globales de libvita2d: usamos sus shaders ya compilados con nuestras matrices. */
extern SceGxmVertexProgram *_vita2d_colorVertexProgram, *_vita2d_textureVertexProgram;
extern SceGxmFragmentProgram *_vita2d_colorFragmentProgram, *_vita2d_textureTintFragmentProgram;
extern const SceGxmProgram color_v_gxp_start, color_f_gxp_start, texture_v_gxp_start, texture_tint_f_gxp_start;
extern const SceGxmProgramParameter *_vita2d_colorWvpParam, *_vita2d_textureWvpParam, *_vita2d_textureTintColorParam;

Entrada en;
static SceGxmContext *ctx;

/* --- memoria --- */
static void *gpu_mapa(size_t n, SceKernelMemBlockType tipo)
{
    void *p; size_t al = tipo == SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW ? 256 * 1024 : 4096; n = (n + al - 1) & ~(al - 1);
    SceUID id = sceKernelAllocMemBlock("space_emperor", tipo, n, NULL);
    if (id < 0) return NULL;
    if (sceKernelGetMemBlockBase(id, &p) < 0 || sceGxmMapMemory(p, n, SCE_GXM_MEMORY_ATTRIB_READ) < 0) { sceKernelFreeMemBlock(id); return NULL; }
    return p;
}
static void *gpu_pide(size_t n, SceKernelMemBlockType tipo) { void *p = gpu_mapa(n, tipo); return p ? p : gpu_mapa(n, SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW); }
/* Con caché, como la reserva temporal de vita2d: el terreno y las esferas se releen con la CPU cada cuadro. */
#define BLOQUE (1u << 20)
void *plat_gpu(size_t n)
{
    static u8 *bloque; static size_t usado = BLOQUE;
    n = (n + 63) & ~63u;
    if (n >= BLOQUE / 2) return gpu_pide(n, SCE_KERNEL_MEMBLOCK_TYPE_USER_RW);
    if (usado + n > BLOQUE) {
        u8 *b = gpu_pide(BLOQUE, SCE_KERNEL_MEMBLOCK_TYPE_USER_RW); if (!b) return NULL;
        bloque = b; usado = 0;
    }
    void *p = bloque + usado; usado += n;
    return p;
}
/* Un anillo por imagen de vita2d (3). La GPU apunta en `nota` el último cuadro acabado de cada uno
   y no se vuelve a escribir en él hasta entonces. */
#define CUADRO_N (3u << 20)
enum { NCUADROS = 3 };
static u8 *anillo[NCUADROS]; static SceGxmNotification nota[NCUADROS]; static int cual, pendiente[NCUADROS]; static size_t cua_u;
void *plat_cuadro(size_t n)
{
    n = (n + 15) & ~15u;
    if (n > CUADRO_N - cua_u) return NULL;
    void *p = anillo[cual] + cua_u; cua_u += n;
    return p;
}
static int cuadros_iniciar(void)
{
    volatile unsigned int *z = sceGxmGetNotificationRegion();
    for (int i = 0; i < NCUADROS; i++) {
        if (!(anillo[i] = gpu_pide(CUADRO_N, SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE))) return 0;
        nota[i].address = z + i; nota[i].value = 0; z[i] = 0;
    }
    return 1;
}
static void cuadro_empieza(void)
{
    cual = (cual + 1) % NCUADROS; cua_u = 0;
    if (pendiente[cual]) sceGxmNotificationWait(&nota[cual]);
    pendiente[cual] = 0;
    vita2d_start_drawing();
}
static void cuadro_acaba(void)
{
    nota[cual].value++;
    pendiente[cual] = sceGxmEndScene(ctx, NULL, &nota[cual]) >= 0; /* lo mismo que vita2d_end_drawing, con aviso */
    vita2d_swap_buffers();
}

/* --- dibujo --- */
/* La suma de libvita2d no cuenta el alfa en la versión de VitaSDK, así que creamos la nuestra: src·alfa + dst. */
static SceGxmFragmentProgram *fcolor[2], *ftex[2]; static int sumando;
static SceGxmFragmentProgram *programa_suma(const SceGxmProgram *frag, const SceGxmProgram *vert)
{
    static const SceGxmBlendInfo mezcla = {.colorMask = SCE_GXM_COLOR_MASK_ALL, .colorFunc = SCE_GXM_BLEND_FUNC_ADD, .alphaFunc = SCE_GXM_BLEND_FUNC_ADD,
        .colorSrc = SCE_GXM_BLEND_FACTOR_SRC_ALPHA, .colorDst = SCE_GXM_BLEND_FACTOR_ONE, .alphaSrc = SCE_GXM_BLEND_FACTOR_ZERO, .alphaDst = SCE_GXM_BLEND_FACTOR_ONE};
    SceGxmShaderPatcher *sp = vita2d_get_shader_patcher(); SceGxmShaderPatcherId id; SceGxmFragmentProgram *p = NULL;
    if (sceGxmShaderPatcherRegisterProgram(sp, frag, &id) < 0 ||
        sceGxmShaderPatcherCreateFragmentProgram(sp, id, SCE_GXM_OUTPUT_REGISTER_FORMAT_UCHAR4, SCE_GXM_MULTISAMPLE_4X, &mezcla, vert, &p) < 0) return NULL;
    return p;
}
static void programas_iniciar(void)
{
    vita2d_set_blend_mode_add(0);
    fcolor[0] = _vita2d_colorFragmentProgram; ftex[0] = _vita2d_textureTintFragmentProgram;
    if (!(fcolor[1] = programa_suma(&color_f_gxp_start, &color_v_gxp_start))) fcolor[1] = fcolor[0];
    if (!(ftex[1] = programa_suma(&texture_tint_f_gxp_start, &texture_v_gxp_start))) ftex[1] = ftex[0];
}
static vita2d_texture *tex[64]; static int ntex = 1;
int plat_textura(int w, int h, const u32 *px, int repetir)
{
    vita2d_texture *t = ntex < 64 ? vita2d_create_empty_texture(w, h) : NULL;
    if (!t) return 0;
    u8 *d = vita2d_texture_get_datap(t); int s = vita2d_texture_get_stride(t);
    for (int y = 0; y < h; y++) memcpy(d + y * s, px + y * w, w * 4);
    vita2d_texture_set_filters(t, SCE_GXM_TEXTURE_FILTER_LINEAR, SCE_GXM_TEXTURE_FILTER_LINEAR);
    SceGxmTextureAddrMode m = repetir && !(w & (w - 1)) && !(h & (h - 1)) ? SCE_GXM_TEXTURE_ADDR_REPEAT : SCE_GXM_TEXTURE_ADDR_CLAMP;
    sceGxmTextureSetUAddrMode(&t->gxm_tex, m);
    sceGxmTextureSetVAddrMode(&t->gxm_tex, SCE_GXM_TEXTURE_ADDR_CLAMP);
    tex[ntex] = t;
    return ntex++;
}
void plat_estado(int prueba, int escribe, int suma)
{
    sceGxmSetFrontDepthFunc(ctx, prueba ? SCE_GXM_DEPTH_FUNC_LESS_EQUAL : SCE_GXM_DEPTH_FUNC_ALWAYS);
    sceGxmSetFrontDepthWriteEnable(ctx, escribe ? SCE_GXM_DEPTH_WRITE_ENABLED : SCE_GXM_DEPTH_WRITE_DISABLED);
    sumando = !!suma;
}
static const u16 *indices(const u16 *i) { return i ? i : vita2d_get_linear_indices(); }
void plat_color(const M4 *m, const VC *v, const u16 *idx, int n)
{
    if (!v || n <= 0) return;
    void *u;
    sceGxmSetVertexProgram(ctx, _vita2d_colorVertexProgram);
    sceGxmSetFragmentProgram(ctx, fcolor[sumando]);
    if (sceGxmReserveVertexDefaultUniformBuffer(ctx, &u) < 0) return;
    sceGxmSetUniformDataF(u, _vita2d_colorWvpParam, 0, 16, m->m);
    sceGxmSetVertexStream(ctx, 0, v);
    sceGxmDraw(ctx, SCE_GXM_PRIMITIVE_TRIANGLES, SCE_GXM_INDEX_FORMAT_U16, indices(idx), n);
}
void plat_tex(const M4 *m, const VT *v, const u16 *idx, int n, int t, u32 c)
{
    if (!v || n <= 0 || t <= 0 || t >= ntex) return;
    void *u, *q;
    float f[4] = {(c & 255) / 255.f, (c >> 8 & 255) / 255.f, (c >> 16 & 255) / 255.f, (c >> 24) / 255.f};
    sceGxmSetVertexProgram(ctx, _vita2d_textureVertexProgram);
    sceGxmSetFragmentProgram(ctx, ftex[sumando]);
    if (sceGxmReserveVertexDefaultUniformBuffer(ctx, &u) < 0) return;
    sceGxmSetUniformDataF(u, _vita2d_textureWvpParam, 0, 16, m->m);
    if (sceGxmReserveFragmentDefaultUniformBuffer(ctx, &q) < 0) return;
    sceGxmSetUniformDataF(q, _vita2d_textureTintColorParam, 0, 4, f);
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
/* Partidas: cabecera con tamaño y suma, escritura aparte y copia anterior. En cualquier corte queda
   un fichero entero: se lee el primero válido de nombre, nombre.tmp y nombre.bak. */
#define CARPETA "ux0:data/perigeo/"
enum { SELLO = 0x56415345 };
static u32 huella(const u8 *d, int n) { u32 h = 2166136261u; while (n--) h = (h ^ *d++) * 16777619u; return h; }
static int apunta(SceUID f, const void *d, int n) { const u8 *p = d; while (n > 0) { int k = sceIoWrite(f, p, n); if (k <= 0) return 0; p += k; n -= k; } return 1; }
static int lee(SceUID f, void *d, int n) { u8 *p = d; while (n > 0) { int k = sceIoRead(f, p, n); if (k <= 0) return 0; p += k; n -= k; } return 1; }
int plat_guardar(const char *nombre, const void *d, int n)
{
    char a[128], t[136], c[136]; u32 h[3] = {SELLO, (u32)n, huella(d, n)};
    snprintf(a, sizeof a, CARPETA "%s", nombre); snprintf(t, sizeof t, "%s.tmp", a); snprintf(c, sizeof c, "%s.bak", a);
    sceIoMkdir("ux0:data", 0777); sceIoMkdir("ux0:data/perigeo", 0777);
    SceUID f = sceIoOpen(t, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777);
    if (f < 0) return 0;
    int ok = apunta(f, h, sizeof h) && apunta(f, d, n);
    if (ok) sceIoSyncByFd(f, 0);
    if (sceIoClose(f) < 0) ok = 0;
    if (!ok) { sceIoRemove(t); return 0; }
    sceIoRemove(c); sceIoRename(a, c);
    return sceIoRename(t, a) >= 0;
}
int plat_cargar(const char *nombre, void *d, int n)
{
    static const char *fin[3] = {"", ".tmp", ".bak"}; int k = 0;
    for (int i = 0; i < 3 && !k; i++) {
        char r[128]; u32 h[3]; snprintf(r, sizeof r, CARPETA "%s%s", nombre, fin[i]);
        SceUID f = sceIoOpen(r, SCE_O_RDONLY, 0);
        if (f < 0) continue;
        if (lee(f, h, sizeof h) && h[0] == SELLO && h[1] > 0 && h[1] < 4u << 20) {
            u8 *q = malloc(h[1]);
            if (q && lee(f, q, h[1]) && huella(q, h[1]) == h[2]) { k = n < (int)h[1] ? n : (int)h[1]; memcpy(d, q, k); }
            free(q);
        }
        sceIoClose(f);
    }
    return k;
}

/* --- entrada --- */
static void leer_entrada(float dt, int olvida)
{
    static const u32 t[12] = {SCE_CTRL_CROSS, SCE_CTRL_CIRCLE, SCE_CTRL_SQUARE, SCE_CTRL_TRIANGLE, SCE_CTRL_UP, SCE_CTRL_DOWN,
                              SCE_CTRL_LEFT, SCE_CTRL_RIGHT, SCE_CTRL_LTRIGGER, SCE_CTRL_RTRIGGER, SCE_CTRL_START, SCE_CTRL_SELECT};
    static float espera, dist; static int dedo;
    SceCtrlData c; memset(&c, 0, sizeof c); c.lx = c.ly = c.rx = c.ry = 128;
    if (sceCtrlPeekBufferPositive(0, &c, 1) < 0) { c.buttons = 0; c.lx = c.ly = c.rx = c.ry = 128; }
    u32 b = 0;
    for (int i = 0; i < 12; i++) if (c.buttons & t[i]) b |= 1u << i;
    if (olvida) en.pul = b;       /* lo que ya venía pulsado al abrir o reanudar no cuenta */
    en.rep = en.nue = b & ~en.pul;
    if (b != en.pul || !b) espera = 0.38f; else if ((espera -= dt) <= 0) { en.rep = b; espera += 0.085f; }
    en.pul = b;
    en.lx = eje_vita(c.lx); en.ly = eje_vita(c.ly); en.rx = eje_vita(c.rx); en.ry = eje_vita(c.ry);
    SceTouchData d; memset(&d, 0, sizeof d);
    int k = sceTouchPeek(SCE_TOUCH_PORT_FRONT, &d, 1) < 0 ? 0 : (int)d.reportNum, j = 0;
    en.toque_nuevo = k == 1 && en.toque == 0 && !olvida; en.pellizco = 0;
    for (int i = 0; i < k; i++) if (d.report[i].id == dedo) j = i;   /* sigue al mismo dedo si se levanta otro */
    if (k > 0) { dedo = d.report[j].id; en.tx = clampf(d.report[j].x / 2.f, 0, ANCHO - 1); en.ty = clampf(d.report[j].y / 2.f, 0, ALTO - 1); }
    if (k > 1) {
        float n = hypotf(d.report[0].x - d.report[1].x, d.report[0].y - d.report[1].y) / 2;
        if (en.toque == k) en.pellizco = n - dist;
        dist = n;
    }
    en.toque = k;
}

/* --- sonido --- */
static int audio_fin, dormido;
static int hilo_audio(SceSize a, void *b)
{
    (void)a; (void)b;
    enum { N = 1024 };
    static int16_t buf[2][N * 2] __attribute__((aligned(64)));
    int p = -1, i = 0;
    while (!__atomic_load_n(&audio_fin, __ATOMIC_ACQUIRE)) {
        if (__atomic_load_n(&dormido, __ATOMIC_ACQUIRE)) {
            if (p>=0) { sceAudioOutReleasePort(p); p=-1; }
            sceKernelDelayThread(100000);
            continue;
        }
        if (p < 0 && (p = sceAudioOutOpenPort(SCE_AUDIO_OUT_PORT_TYPE_MAIN, N, 48000, SCE_AUDIO_OUT_MODE_STEREO)) < 0) { sceKernelDelayThread(500000); continue; }
        audio_mezcla(buf[i], N);
        if (sceAudioOutOutput(p, buf[i]) < 0) { sceAudioOutReleasePort(p); p = -1; }
        i ^= 1;
    }
    if (p >= 0) { sceAudioOutOutput(p, NULL); sceAudioOutReleasePort(p); }
    return 0;
}

static void relojes(void)
{
    scePowerSetArmClockFrequency(444); scePowerSetBusClockFrequency(222);
    scePowerSetGpuClockFrequency(222); scePowerSetGpuXbarClockFrequency(166);
}
/* El temporizador de reposo pertenece al sistema. La notificación se atiende
   en el hilo del juego, entre cuadros, sin tocar GPU ni disco en el callback. */
static int despertar;
static int energia(int id, int n, int flags, void *datos)
{
    (void)id; (void)n; (void)datos;
    if (flags & (SCE_POWER_CB_SYSTEM_SUSPEND | SCE_POWER_CB_APP_SUSPEND))
        __atomic_store_n(&dormido,1,__ATOMIC_RELEASE);
    if (flags & (SCE_POWER_CB_SYSTEM_RESUME | SCE_POWER_CB_APP_RESUME | SCE_POWER_CB_AFTER_SYSTEM_RESUME)) {
        __atomic_store_n(&dormido,0,__ATOMIC_RELEASE);
        despertar=1;
    }
    return 0;
}

int main(void)
{
    relojes();
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG_WIDE);
    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
    vita2d_init_advanced_with_msaa(256 * 1024, SCE_GXM_MULTISAMPLE_4X);
    vita2d_set_clear_color(0xff000000);
    ctx = vita2d_get_context();
    if (!ctx || !cuadros_iniciar()) sceKernelExitProcess(1);
    programas_iniciar(); juego_iniciar();
    SceUID h = sceKernelCreateThread("audio", hilo_audio, 0x40, 0x10000, 0, SCE_KERNEL_CPU_MASK_USER_1, NULL);
    if (h >= 0) sceKernelStartThread(h, 0, NULL);
    SceUID cb=sceKernelCreateCallback("Reposo",0,energia,NULL);
    int registrado=cb>=0 && scePowerRegisterCallback(cb)>=0;
    SceUInt64 antes = sceKernelGetProcessTimeWide(); int primero = 1;
    while (!juego_salir) {
        if (registrado) sceKernelCheckCallback();
        if (__atomic_load_n(&dormido,__ATOMIC_ACQUIRE)) {
            sceKernelDelayThreadCB(100000);
            continue;
        }
        SceUInt64 ahora = sceKernelGetProcessTimeWide(); int parada = primero || despertar || ahora - antes > 1500000;
        float dt = parada ? 1 / 60.f : clampf((float)(ahora - antes) / 1e6f, 0.001f, 0.05f);
        if (parada && !primero && en_vuelo) vuelo_suspendido();
        antes = ahora; primero = despertar = 0;
        if (parada) relojes();
        leer_entrada(dt, parada);
        cuadro_empieza();
        plat_estado(0, 0, 0);
        vita2d_clear_screen();
        juego_cuadro(dt);
        plat_estado(0, 0, 0);
        cuadro_acaba();
    }
    if (registrado) scePowerUnregisterCallback(cb);
    if (cb>=0) sceKernelDeleteCallback(cb);
    __atomic_store_n(&audio_fin, 1, __ATOMIC_RELEASE);
    if (h >= 0) { sceKernelWaitThreadEnd(h, NULL, NULL); sceKernelDeleteThread(h); }
    vita2d_wait_rendering_done(); sceGxmDisplayQueueFinish();
    sceKernelExitProcess(0);
    return 0;
}
