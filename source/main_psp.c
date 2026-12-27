/*
 * main_psp.c - DERBY PSP (Sony PSP / PSP-1000..3000, PPSSPP) platform layer
 *
 * The complete game (game.c / gfx.c) is shared byte-for-byte with the
 * Nintendo DS version: it renders into two 256x192 RGB555 framebuffers.
 * This file adds the PSP-specific parts:
 *
 *   - Display : 480x272, 32-bit RGBA8888 VRAM (0xAABBGGRR words), double
 *               buffered at 0x04000000 / +0x88000, frame-paced by
 *               sceDisplayWaitVblankStart() -> smooth 60 fps, no tearing.
 *   - Compositor: psp_compositor.h turns the two DS screens into a
 *               widescreen side-by-side layout with header/footer.
 *   - Controls: D-pad, analog nub, Cross/O, L/R triggers, START, SELECT.
 *   - Audio   : software PSG synth (psp_audio.h) on a low-priority
 *               sceAudio thread (44.1 kHz stereo, 512-sample buffers).
 *   - Exit    : HOME button is handled through the standard exit callback,
 *               then the audio channel is released and sceKernelExitGame()
 *               returns to the XMB cleanly.
 */
#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspaudio.h>
#include <stdint.h>

#include "game.h"
#include "psp_compositor.h"
#include "psp_audio.h"

PSP_MODULE_INFO("DERBY PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define AUDIO_SAMPLES 512                          /* 44.1 kHz stereo chunk (multiple of 64) */
#define FB_WORDS      (PSP_BUF_W * PSP_SCREEN_H)   /* 512 x 272 RGBA8888 words */

/* The two VRAM framebuffers. On the real PSP they are the uncached VRAM
 * alias at 0x04000000. In the host test build (tools/psp_stub) they point
 * at a plain array so main_psp.c can be executed on a PC. */
#ifdef PSP_HOST_TEST
extern uint32_t *psp_host_vram(void);
#define PSP_VRAM0 ((uint32_t *)psp_host_vram())
#else
#define PSP_VRAM0 ((uint32_t *)0x04000000u)
#endif

static uint16_t top_fb[SCREEN_W * SCREEN_H];
static uint16_t bot_fb[SCREEN_W * SCREEN_H];

static Game game_data;

static SfxQueue g_sfxq;            /* main thread -> audio thread */
static PspSynth g_synth;           /* owned by the audio thread only */
static int16_t audio_buf[AUDIO_SAMPLES * 2];

static volatile int g_running = 1;      /* main loop flag (exit callback clears it) */
static volatile int g_sound_on = 1;     /* mirrors game_data.sound_on for the audio thread */
static volatile int g_audio_run = 1;    /* audio thread loop flag */

/* ------------------------------------------------------------ exit callback */

static int exit_callback(int arg1, int arg2, void *common)
{
    (void)arg1;
    (void)arg2;
    (void)common;
    g_running = 0;
    return 0;
}

static int callback_thread(SceSize args, void *argp)
{
    int cbid;
    (void)args;
    (void)argp;
    cbid = sceKernelCreateCallback("DERBY PSP Exit Callback", exit_callback, 0);
    sceKernelRegisterExitCallback(cbid);
    /* Sleeps until the HOME button / exit request fires the callback. */
    sceKernelSleepThreadCB();
    return 0;
}

static void setup_callbacks(void)
{
    int thid = sceKernelCreateThread("derby_exit_thread", callback_thread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0) sceKernelStartThread(thid, 0, 0);
}

/* ------------------------------------------------------------- audio thread */

static int audio_thread(SceSize args, void *argp)
{
    int ch;
    (void)args;
    (void)argp;

    ch = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, AUDIO_SAMPLES, PSP_AUDIO_FORMAT_STEREO);
    if (ch < 0) return 0;          /* no audio channel: the game still plays silently */

    synth_init(&g_synth, SYNTH_RATE);

    while (g_audio_run) {
        int id;
        if (g_sound_on) {
            while ((id = sfxq_pop(&g_sfxq)) != 0) synth_trigger(&g_synth, id);
        } else {
            /* mute takes effect at once: drop pending events, stop all voices */
            sfxq_clear(&g_sfxq);
            synth_reset(&g_synth);
        }
        synth_render(&g_synth, audio_buf, AUDIO_SAMPLES);
        /* blocks ~11.6 ms while the previous buffer plays: paces this loop */
        sceAudioOutputPannedBlocking(ch, PSP_AUDIO_VOLUME_MAX, PSP_AUDIO_VOLUME_MAX, audio_buf);
    }

    sceAudioChRelease(ch);
    return 0;
}

/* ----------------------------------------------------------------- RNG seed */

static uint32_t seed_mix(uint32_t acc, uint32_t v)
{
    acc ^= v;
    acc *= 0x9E3779B1u;
    acc ^= acc >> 15;
    return acc;
}

/* Fresh seed from the PSP RTC, the microsecond system clock, the held
 * buttons and a frame counter - stirred on the title screen every frame. */
static uint32_t seed_from_system(uint32_t keys, uint32_t frame)
{
    uint32_t t = (uint32_t)sceKernelLibcTime(0);
    uint32_t lo = (uint32_t)sceKernelGetSystemTimeLow();
    uint32_t hi = (uint32_t)((uint64_t)sceKernelGetSystemTimeWide() >> 32);
    uint32_t s = seed_mix(t ^ 0x13579BDFu, lo);
    s = seed_mix(s, hi);
    s = seed_mix(s, keys);
    s = seed_mix(s, frame);
    return s ^ 0xA5A5F00Du;
}

/* --------------------------------------------------------------- controller */

static uint16_t map_buttons(const SceCtrlData *pad)
{
    uint32_t b = pad->Buttons;
    uint16_t k = 0;

    if (b & PSP_CTRL_UP)        k |= GK_UP;
    if (b & PSP_CTRL_DOWN)      k |= GK_DOWN;
    if (b & PSP_CTRL_LEFT)      k |= GK_LEFT;
    if (b & PSP_CTRL_RIGHT)     k |= GK_RIGHT;
    if (b & PSP_CTRL_CROSS)     k |= GK_A;      /* X : confirm / start / cheer */
    if (b & PSP_CTRL_CIRCLE)    k |= GK_B;      /* O : back / next race / cheer */
    if (b & PSP_CTRL_LTRIGGER)  k |= GK_L;      /* L : HALF bet / cheer */
    if (b & PSP_CTRL_RTRIGGER)  k |= GK_R;      /* R : ALL  bet / cheer */
    if (b & PSP_CTRL_START)     k |= GK_START;
    if (b & PSP_CTRL_SELECT)    k |= GK_SELECT; /* sound mute toggle */

    /* the analog nub doubles as a D-pad (generous deadzone, centre = 0x80) */
    if (pad->Ly + 0x38 < 0x80)      k |= GK_UP;
    else if (pad->Ly > 0x80 + 0x38) k |= GK_DOWN;
    if (pad->Lx + 0x38 < 0x80)      k |= GK_LEFT;
    else if (pad->Lx > 0x80 + 0x38) k |= GK_RIGHT;

    return k;
}

/* --------------------------------------------------------------------- main */

int main(void)
{
    GameInput in;
    SceCtrlData pad;
    PspHud hud;
    uint16_t prev_buttons = 0;
    uint32_t frame_count = 0;
    int last_sound_on;
    int cur = 0;
    int i;
    uint32_t *vram[2];

    setup_callbacks();

    /* ---- display: 480x272, 32-bit RGBA8888, double buffered ---- */
    sceDisplaySetMode(0, PSP_SCREEN_W, PSP_SCREEN_H);
    vram[0] = PSP_VRAM0;
    vram[1] = PSP_VRAM0 + FB_WORDS;

    for (i = 0; i < FB_WORDS * 2; i++) vram[0][i] = PSP_RGB(8, 12, 32);
    sceDisplaySetFrameBuf(vram[0], PSP_BUF_W, PSP_DISPLAY_PIXEL_FORMAT_8888,
                          PSP_DISPLAY_SETBUF_NEXTFRAME);
    sceDisplayWaitVblankStart();

    /* ---- controller: analog sampling so the nub works too ---- */
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    /* ---- audio thread (lower priority than the main thread = 0x20) ---- */
    sfxq_reset(&g_sfxq);
    {
        int ath = sceKernelCreateThread("derby_audio", audio_thread, 0x28, 0x4000, 0, 0);
        if (ath >= 0) sceKernelStartThread(ath, 0, 0);
    }

    /* ---- game ---- */
    game_init(&game_data);
    game_data.rng ^= seed_from_system(0, frame_count);
    if (game_data.rng == 0) game_data.rng = 0x1234567u;
    last_sound_on = game_data.sound_on;
    g_sound_on = game_data.sound_on;

    while (g_running) {
        uint16_t kh, kd;

        sceCtrlReadBufferPositive(&pad, 1);
        kh = map_buttons(&pad);
        kd = (uint16_t)(kh & (uint16_t)~prev_buttons);
        prev_buttons = kh;

        in.keys_down = kd;
        in.keys_held = kh;
        in.touch = 0;           /* the PSP has no touchscreen */
        in.touch_down = 0;
        in.tx = 0;
        in.ty = 0;

        /* keep stirring the RNG on the title screen so the exact moment the
         * player presses X/START decides the first race's stats and odds */
        if (game_data.state == ST_TITLE) {
            game_data.rng ^= seed_from_system(kh, frame_count);
            if (game_data.rng == 0) game_data.rng = 0x1234567u;
        }
        frame_count++;

        game_update(&game_data, &in);

        /* mute toggle (SELECT or the on-screen speaker) takes effect at once */
        if (game_data.sound_on != last_sound_on) {
            last_sound_on = game_data.sound_on;
            g_sound_on = game_data.sound_on;
        }
        if (game_data.sound_on) {
            for (i = 0; i < game_data.sfx_n; i++) sfxq_push(&g_sfxq, game_data.sfx[i]);
        }
        game_data.sfx_n = 0;

        game_render_top(&game_data, top_fb);
        game_render_bottom(&game_data, bot_fb);

        hud.bank = game_data.bank;
        hud.race_no = game_data.race_no;
        hud.state = (int)game_data.state;
        hud.sound_on = game_data.sound_on;
        psp_compose(vram[cur], top_fb, bot_fb, &hud);

        /* flip: wait for vblank, then show the buffer we just drew */
        sceDisplayWaitVblankStart();
        sceDisplaySetFrameBuf(vram[cur], PSP_BUF_W, PSP_DISPLAY_PIXEL_FORMAT_8888,
                              PSP_DISPLAY_SETBUF_NEXTFRAME);
        cur ^= 1;
    }

    /* ---- clean shutdown (HOME button) ---- */
    g_audio_run = 0;
    sceKernelDelayThread(50000);    /* give the audio thread time to release its channel */
    sceKernelExitGame();
    return 0;
}
