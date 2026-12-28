/*
 * tools/psp_stub/psp_runtime.c - tiny "fake PSP" host runtime (TREVOR PET PSP)
 *
 * Lets the REAL source/main_psp.c run on a PC (compiled with
 * -DPSP_HOST_TEST -Dmain=psp_main and -I tools/psp_stub):
 *
 *   - sceDisplaySetFrameBuf captures the VRAM buffers main_psp.c draws
 *   - sceCtrlReadBufferPositive feeds a scripted sequence of button frames
 *   - sceKernelCreateThread/StartThread run the exit-callback thread and
 *     the audio thread as real pthreads
 *   - at the end of the script the runtime fires the registered exit
 *     callback (exactly like pressing HOME) and verifies that the main loop
 *     stops, the audio channel is released and sceKernelExitGame() is called
 *   - trevor_pet.sav is written into the process cwd by main_psp.c itself,
 *     so the run also checks the real Memory Stick save file (TRVP v3, 336 B)
 *   - sceAudioOutputPannedBlocking records peak/RMS stats and the first
 *     seconds of PCM so the synth output can be inspected
 *
 * Build:
 *   zig cc -O2 -std=gnu17 -DPSP_HOST_TEST -I tools/psp_stub -c source/main_psp.c -o build/main_psp_host.o
 *   zig cc -O2 -std=gnu17 -I tools/psp_stub tools/psp_stub/psp_runtime.c \
 *          build/main_psp_host.o source/game.c source/gfx.c -o build/psp_host_test
 *   ./build/psp_host_test build/host
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>

#include "pspkernel.h"
#include "pspdisplay.h"
#include "pspctrl.h"
#include "pspaudio.h"

int psp_main(void);   /* source/main_psp.c compiled with -Dmain=psp_main */

#define HOST_W 512
#define HOST_H 272
#define HOST_FB_WORDS (HOST_W * HOST_H)
#define MAX_SCRIPT 2810
#define AUDIO_CHUNK 512
#define AUDIO_CAP_FRAMES (344 * AUDIO_CHUNK)   /* first ~4 s of stereo PCM (whole chunks) */

static uint32_t *g_vram;

typedef struct {
    int used;
    SceKernelThreadEntry entry;
    SceSize arglen;
    void *argp;
    pthread_t pt;
    char name[32];
} HostThread;

static HostThread g_threads[8];

static pthread_mutex_t g_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_cv = PTHREAD_COND_INITIALIZER;
static int g_exit_requested;
static int g_cb_done;
static SceKernelCallbackFunction g_cb_func;
static void *g_cb_arg;
static int g_exit_registered;

static unsigned int g_script[MAX_SCRIPT];
static int g_script_len = MAX_SCRIPT;
static int g_frame;               /* index of the current pad read */

static int g_setfb_calls;
static int g_setfb_bad;
static int g_mode_w = -1, g_mode_h = -1;

static int g_audio_reserved, g_audio_released, g_audio_bufs;
static int g_audio_peak;
static long long g_audio_sumabs, g_audio_nonzero;
static int g_audio_cap_frames;
static int16_t g_audio_cap[AUDIO_CAP_FRAMES * 2];

static int g_exitgame_called;
static const char *g_outdir = ".";

static uint64_t now_us(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000ull + (uint64_t)ts.tv_nsec / 1000ull;
}

uint32_t *psp_host_vram(void)
{
    return g_vram;
}

static void capture_ppm(const char *path, const uint32_t *fb)
{
    FILE *f = fopen(path, "wb");
    int y, x;
    long nz = 0;
    if (!f) { perror(path); return; }
    fprintf(f, "P6\n480 272\n255\n");
    for (y = 0; y < 272; y++) {
        for (x = 0; x < 480; x++) {
            uint32_t w = fb[y * HOST_W + x];
            const unsigned char *b = (const unsigned char *)&w;
            if (w) nz++;
            fwrite(b, 1, 3, f);   /* byte0=R byte1=G byte2=B (0xAABBGGRR little-endian) */
        }
    }
    fclose(f);
    printf("host frame %s (%ld non-zero pixels)\n", path, nz);
}

/* ------------------------------------------------------------------ kernel */

SceUID sceKernelCreateThread(const char *name, SceKernelThreadEntry entry,
                             int initPriority, int stackSize, SceUInt attr, void *option)
{
    int i;
    (void)initPriority; (void)stackSize; (void)attr; (void)option;
    for (i = 0; i < 8; i++) if (!g_threads[i].used) break;
    if (i == 8) return -1;
    memset(&g_threads[i], 0, sizeof g_threads[i]);
    g_threads[i].used = 1;
    g_threads[i].entry = entry;
    snprintf(g_threads[i].name, sizeof g_threads[i].name, "%s", name ? name : "thread");
    return 0x100 + i;
}

static void *thread_trampoline(void *arg)
{
    HostThread *t = (HostThread *)arg;
    t->entry(t->arglen, t->argp);
    return 0;
}

int sceKernelStartThread(SceUID thid, SceSize arglen, void *argp)
{
    int i = thid - 0x100;
    if (i < 0 || i >= 8 || !g_threads[i].used) return -1;
    g_threads[i].arglen = arglen;
    g_threads[i].argp = argp;
    if (pthread_create(&g_threads[i].pt, 0, thread_trampoline, &g_threads[i]) != 0) return -1;
    return 0;
}

int sceKernelExitThread(int status)
{
    (void)status;
    pthread_exit(0);
}

int sceKernelCreateCallback(const char *name, SceKernelCallbackFunction func, void *arg)
{
    (void)name;
    g_cb_func = func;
    g_cb_arg = arg;
    return 0x200;
}

int sceKernelRegisterExitCallback(int cbid)
{
    if (cbid != 0x200 || !g_cb_func) return -1;
    g_exit_registered = 1;
    return 0;
}

/* the exit-callback thread sits here until HOME is "pressed" */
int sceKernelSleepThreadCB(void)
{
    pthread_mutex_lock(&g_mu);
    while (!g_exit_requested) pthread_cond_wait(&g_cv, &g_mu);
    if (g_cb_func) g_cb_func(0, 0, g_cb_arg);
    g_cb_done = 1;
    pthread_cond_broadcast(&g_cv);
    pthread_mutex_unlock(&g_mu);
    return 0;
}

int sceKernelDelayThread(SceUInt delay)
{
    usleep(delay);
    return 0;
}

void sceKernelExitGame(void)
{
    g_exitgame_called = 1;
}

unsigned int sceKernelGetSystemTimeLow(void)
{
    return (unsigned int)now_us();
}

SceInt64 sceKernelGetSystemTimeWide(void)
{
    return (SceInt64)now_us();
}

long sceKernelLibcTime(long *t)
{
    long now = (long)time(0);
    if (t) *t = now;
    return now;
}

/* ----------------------------------------------------------------- display */

int sceDisplaySetMode(int mode, int width, int height)
{
    (void)mode;
    g_mode_w = width;
    g_mode_h = height;
    return 0;
}

int sceDisplaySetFrameBuf(void *topaddr, int bufferwidth, int pixelformat, int sync)
{
    int n;
    (void)sync;
    if (topaddr != g_vram && topaddr != g_vram + HOST_FB_WORDS) g_setfb_bad++;
    if (bufferwidth != HOST_W) g_setfb_bad++;
    if (pixelformat != PSP_DISPLAY_PIXEL_FORMAT_8888) g_setfb_bad++;
    g_setfb_calls++;
    n = g_setfb_calls;
    if (n == 15 || n == 60 || n == 300 || n == 660 || n == 705 || n == 712 || n == 780 || n == 845) {
        char path[700];
        snprintf(path, sizeof path, "%s/host_%04d.ppm", g_outdir, n);
        capture_ppm(path, (const uint32_t *)topaddr);
    }
    return 0;
}

int sceDisplayWaitVblankStart(void)
{
    usleep(1000);        /* ~60 fps pacing for the test, and yields to threads */
    return 0;
}

/* -------------------------------------------------------------- controller */

int sceCtrlSetSamplingCycle(int cycle) { (void)cycle; return 0; }
int sceCtrlSetSamplingMode(int mode) { (void)mode; return 0; }

int sceCtrlReadBufferPositive(SceCtrlData *pad_data, int count)
{
    unsigned int btn = 0;
    int f = g_frame;
    (void)count;

    if (f < g_script_len) {
        btn = g_script[f];
    } else {
        /* end of the script: press HOME -> deliver the exit callback */
        pthread_mutex_lock(&g_mu);
        g_exit_requested = 1;
        pthread_cond_broadcast(&g_cv);
        while (!g_cb_done) pthread_cond_wait(&g_cv, &g_mu);
        pthread_mutex_unlock(&g_mu);
        btn = 0;
    }

    memset(pad_data, 0, sizeof *pad_data);
    pad_data->TimeStamp = (unsigned int)f;
    pad_data->Buttons = btn;
    pad_data->Lx = 0x80;
    pad_data->Ly = 0x80;
    g_frame++;
    return 1;
}

/* ------------------------------------------------------------------- audio */

int sceAudioChReserve(int channel, int samplecount, int format)
{
    if (channel != PSP_AUDIO_NEXT_CHANNEL || samplecount != AUDIO_CHUNK) return -1;
    if (format != PSP_AUDIO_FORMAT_STEREO) return -1;
    g_audio_reserved = 1;
    return 0;                 /* channel 0 */
}

int sceAudioChRelease(int channel)
{
    (void)channel;
    g_audio_released = 1;
    return 0;
}

int sceAudioOutputPannedBlocking(int channel, int leftvol, int rightvol, void *buf)
{
    const int16_t *pcm = (const int16_t *)buf;
    int i;
    (void)leftvol; (void)rightvol;
    if (channel != 0 || g_audio_released) return -1;

    g_audio_bufs++;
    for (i = 0; i < AUDIO_CHUNK * 2; i++) {
        int v = pcm[i];
        int a = v < 0 ? -v : v;
        if (a > g_audio_peak) g_audio_peak = a;
        if (a) g_audio_nonzero++;
        g_audio_sumabs += a;
    }
    if (g_audio_cap_frames + AUDIO_CHUNK <= AUDIO_CAP_FRAMES) {
        memcpy(g_audio_cap + g_audio_cap_frames * 2, pcm, (size_t)AUDIO_CHUNK * 2 * sizeof(int16_t));
        g_audio_cap_frames += AUDIO_CHUNK;
    }
    usleep(2000);             /* stand-in for "blocked until the buffer plays" */
    return 0;
}

/* ------------------------------------------------------------------ driver */

int main(int argc, char **argv)
{
    int i, rc, ok = 1;
    uint64_t t0, t1;
    FILE *f;

    if (argc > 1) g_outdir = argv[1];

    g_vram = (uint32_t *)calloc((size_t)HOST_FB_WORDS * 2, sizeof(uint32_t));
    if (!g_vram) { fprintf(stderr, "out of memory\n"); return 2; }

    /* scripted PSP button presses: g_script[frame] = buttons held that frame */
    memset(g_script, 0, sizeof g_script);
    g_script[20]  = PSP_CTRL_CROSS;                     /* title -> fresh egg room */
    g_script[24]  = PSP_CTRL_DOWN;                      /* select SLEEP */
    g_script[26]  = PSP_CTRL_RIGHT;                     /* select PET */
    g_script[30]  = PSP_CTRL_CROSS;                     /* tap egg x4 */
    g_script[42]  = PSP_CTRL_CROSS;
    g_script[54]  = PSP_CTRL_CROSS;
    g_script[66]  = PSP_CTRL_CROSS;
    /* egg hatches around frame 626 -> auto-save trevor_pet.sav */
    g_script[700] = PSP_CTRL_START;                     /* open STATS */
    g_script[710] = PSP_CTRL_TRIANGLE;                  /* manual SAVE */
    g_script[720] = PSP_CTRL_CIRCLE;                    /* close STATS */
    g_script[730] = PSP_CTRL_LTRIGGER;                  /* open SHOP */
    g_script[736] = PSP_CTRL_DOWN;                      /* SHADES */
    g_script[738] = PSP_CTRL_DOWN;                      /* SANTA */
    g_script[744] = PSP_CTRL_CROSS;                     /* try buy (0 coins -> deny) */
    g_script[752] = PSP_CTRL_CIRCLE;                    /* close SHOP */
    g_script[760] = PSP_CTRL_SELECT;                    /* mute */
    g_script[790] = PSP_CTRL_SELECT;                    /* unmute */
    g_script[800] = PSP_CTRL_CROSS;                     /* PET Trevor */
    g_script[820] = PSP_CTRL_SQUARE;                    /* quick gift pop (none active) */
    g_script[825] = PSP_CTRL_RTRIGGER;                  /* open SHOP via R */
    g_script[832] = PSP_CTRL_CIRCLE;                    /* close SHOP */
    g_script_len = MAX_SCRIPT;                          /* end of script -> HOME */

    t0 = now_us();
    rc = psp_main();
    t1 = now_us();

    for (i = 0; i < 8; i++) {
        if (g_threads[i].used) pthread_join(g_threads[i].pt, 0);
    }

    if (g_audio_cap_frames > 0) {
        char path[700];
        snprintf(path, sizeof path, "%s/host_audio.raw", g_outdir);
        f = fopen(path, "wb");
        if (f) {
            fwrite(g_audio_cap, sizeof(int16_t), (size_t)g_audio_cap_frames * 2, f);
            fclose(f);
            printf("captured audio %s (%d frames)\n", path, g_audio_cap_frames);
        }
    }

    printf("=== TREVOR PET PSP host run (real main_psp.c on fake PSP runtime) ===\n");
    printf("wall time          : %.2f s, psp_main() returned %d\n", (double)(t1 - t0) / 1e6, rc);
    printf("pad reads / frames : %d\n", g_frame);
    printf("display mode       : %dx%d (expect 480x272)\n", g_mode_w, g_mode_h);
    printf("SetFrameBuf calls  : %d, bad args: %d\n", g_setfb_calls, g_setfb_bad);
    printf("exit callback      : registered=%d invoked=%d\n", g_exit_registered, g_cb_done);
    printf("sceKernelExitGame  : called=%d\n", g_exitgame_called);
    printf("audio channel      : reserved=%d released=%d buffers=%d\n",
           g_audio_reserved, g_audio_released, g_audio_bufs);
    printf("audio stats        : peak=%d (max 32767), nonzero samples=%lld, mean|s|=%lld\n",
           g_audio_peak, g_audio_nonzero,
           g_audio_bufs ? g_audio_sumabs / ((long long)g_audio_bufs * AUDIO_CHUNK * 2) : 0);

    /* the real save file written by main_psp.c into the cwd */
    {
        unsigned char sav[512];
        size_t sn = 0;
        FILE *sf = fopen("trevor_pet.sav", "rb");
        if (sf) { sn = fread(sav, 1, sizeof sav, sf); fclose(sf); }
        printf("save file          : trevor_pet.sav %zu bytes, magic %.4s ver %u (expect 336, TRVP v3)\n",
               sn, sn >= 4 ? (const char *)sav : "----", sn > 4 ? (unsigned)sav[4] : 0u);

#define CHECK(cond, msg) do { int _c = (cond) ? 1 : 0; printf("  [%s] %s\n", _c ? "PASS" : "FAIL", msg); if (!_c) ok = 0; } while (0)
        CHECK(rc == 0, "main() returned 0");
        CHECK(g_mode_w == 480 && g_mode_h == 272, "sceDisplaySetMode(480, 272)");
        CHECK(g_setfb_bad == 0, "every SetFrameBuf used VRAM double-buffer, stride 512, format 8888");
        CHECK(g_setfb_calls > 820, "main loop ran > 820 frames");
        CHECK(g_exit_registered == 1, "exit callback registered");
        CHECK(g_cb_done == 1 && g_exitgame_called == 1, "HOME/exit callback stopped the loop and called sceKernelExitGame()");
        CHECK(g_audio_reserved == 1, "sceAudioChReserve(512, stereo)");
        CHECK(g_audio_bufs > 50, "audio thread fed sceAudioOutputPannedBlocking");
        CHECK(g_audio_released == 1, "audio channel released on exit");
        CHECK(g_audio_peak > 1000 && g_audio_peak <= 32767, "synth produced audible, non-clipping PCM");
        CHECK(sn == 336 && sav[0] == 'T' && sav[1] == 'R' && sav[2] == 'V' && sav[3] == 'P' && sav[4] == 3,
              "Memory Stick save written by main_psp.c (trevor_pet.sav, TRVP v3, 336 bytes)");
#undef CHECK
    }

    printf("HOST RUN RESULT: %s\n", ok ? "ALL CHECKS PASSED" : "CHECK FAILED");
    free(g_vram);
    return ok ? 0 : 1;
}
