/*
 * tools/psp_preview.c - host-side screenshot harness for DERBY PSP
 *
 * Compiles the exact game.c / gfx.c from source/ and the exact PSP
 * compositor (source/psp_compositor.h) that main_psp.c uses, drives the
 * game with scripted PSP button presses and dumps 480x272 PPM frames in the
 * PSP RGBA8888 memory layout (byte order R,G,B,A = word 0xAABBGGRR).
 *
 *   zig cc -O2 -Wall -Wextra -o build/psp_preview tools/psp_preview.c source/game.c source/gfx.c
 *   mkdir -p shots && ./build/psp_preview shots
 *
 * Then tools/ppm2png.py converts every shots PPM to PNG, and tools/make_icons.py
 * builds ICON0.PNG / PIC1.PNG from the title frame.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../source/game.h"
#include "../source/psp_compositor.h"

static uint16_t top_fb[SCREEN_W * SCREEN_H];
static uint16_t bot_fb[SCREEN_W * SCREEN_H];
static uint32_t frame[PSP_BUF_W * PSP_SCREEN_H];
static const char *out_dir = "shots";
static int sfx_seen[16];

/* Write the composed 480x272 frame *exactly as the PSP VRAM would hold it*:
 * the PPM bytes are copied from the in-memory bytes of each uint32 word
 * (little-endian: byte0 = R, byte1 = G, byte2 = B, byte3 = A). */
static void save_frame_ppm(const char *name)
{
    char path[512];
    FILE *f;
    int y, x;
    snprintf(path, sizeof path, "%s/%s.ppm", out_dir, name);
    f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    fprintf(f, "P6\n%d %d\n255\n", PSP_SCREEN_W, PSP_SCREEN_H);
    for (y = 0; y < PSP_SCREEN_H; y++) {
        for (x = 0; x < PSP_SCREEN_W; x++) {
            uint32_t w = frame[y * PSP_BUF_W + x];
            const unsigned char *b = (const unsigned char *)&w;
            unsigned char px[3];
            px[0] = b[0];   /* R */
            px[1] = b[1];   /* G */
            px[2] = b[2];   /* B */
            fwrite(px, 1, 3, f);
        }
    }
    fclose(f);
    printf("shot %s\n", path);
}

/* save one raw DS screen (256x192 RGB555 -> PPM) for icon building */
static void save_raw_ppm(const char *name, const uint16_t *fb)
{
    char path[512];
    FILE *f;
    int i;
    snprintf(path, sizeof path, "%s/%s.ppm", out_dir, name);
    f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
    for (i = 0; i < SCREEN_W * SCREEN_H; i++) {
        uint16_t c = fb[i];
        int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
        unsigned char px[3];
        if (!(c & 0x8000)) r = g = b = 0;
        px[0] = (unsigned char)((r * 255) / 31);
        px[1] = (unsigned char)((g * 255) / 31);
        px[2] = (unsigned char)((b * 255) / 31);
        fwrite(px, 1, 3, f);
    }
    fclose(f);
}

static void shot(Game *g, const char *name)
{
    PspHud hud;
    game_render_top(g, top_fb);
    game_render_bottom(g, bot_fb);
    hud.bank = g->bank;
    hud.race_no = g->race_no;
    hud.state = (int)g->state;
    hud.sound_on = g->sound_on;
    psp_compose(frame, top_fb, bot_fb, &hud);
    save_frame_ppm(name);
}

static void collect_sfx(Game *g)
{
    int i;
    for (i = 0; i < g->sfx_n; i++) {
        if (g->sfx[i] < 16) sfx_seen[g->sfx[i]]++;
    }
    g->sfx_n = 0;
}

static void step(Game *g, uint16_t down, uint16_t held)
{
    GameInput in;
    memset(&in, 0, sizeof in);
    in.keys_down = down;
    in.keys_held = held;
    game_update(g, &in);
    collect_sfx(g);
}

static void idle(Game *g, int frames)
{
    int i;
    for (i = 0; i < frames; i++) step(g, 0, 0);
}

static void press(Game *g, uint16_t key)
{
    step(g, key, key);
    step(g, 0, 0);
}

static int selftest_channels(void)
{
    int ok = 1;
    uint32_t r = PSP_RGB(255, 0, 0);
    uint32_t b = PSP_RGB(0, 0, 255);
    const unsigned char *rb = (const unsigned char *)&r;
    const unsigned char *bb = (const unsigned char *)&b;
    printf("RGB channel check (PSP 8888 = 0xAABBGGRR, memory bytes R,G,B,A):\n");
    printf("  PSP_RGB(255,0,0) = 0x%08X -> bytes %02X %02X %02X %02X  (expect FF 00 00 FF) %s\n",
           r, rb[0], rb[1], rb[2], rb[3],
           (r == 0xFF0000FFu && rb[0] == 0xFF && rb[1] == 0 && rb[2] == 0 && rb[3] == 0xFF) ? "OK" : "FAIL");
    if (!(r == 0xFF0000FFu && rb[0] == 0xFF && rb[1] == 0 && rb[2] == 0 && rb[3] == 0xFF)) ok = 0;
    printf("  PSP_RGB(0,0,255) = 0x%08X -> bytes %02X %02X %02X %02X  (expect 00 00 FF FF) %s\n",
           b, bb[0], bb[1], bb[2], bb[3],
           (b == 0xFFFF0000u && bb[0] == 0 && bb[1] == 0 && bb[2] == 0xFF && bb[3] == 0xFF) ? "OK" : "FAIL");
    if (!(b == 0xFFFF0000u && bb[0] == 0 && bb[1] == 0 && bb[2] == 0xFF && bb[3] == 0xFF)) ok = 0;
    return ok;
}

static int selftest_frame(void)
{
    /* gold divider line: y = 44, any visible x -> C_GOLD = RGB(255,206,64) */
    uint32_t w = frame[44 * PSP_BUF_W + 240];
    const unsigned char *p = (const unsigned char *)&w;
    int ok = (w == PSP_RGB(255, 206, 64));
    printf("  frame[44,240] (gold divider) = 0x%08X -> bytes %02X %02X %02X %02X -> R=%d G=%d B=%d (expect 255,206,64) %s\n",
           w, p[0], p[1], p[2], p[3], p[0], p[1], p[2], ok ? "OK" : "FAIL");
    return ok;
}

int main(int argc, char **argv)
{
    Game g;
    int f, guard;
    int ok = 1;
    int i;

    if (argc > 1) out_dir = argv[1];
    memset(sfx_seen, 0, sizeof sfx_seen);
    ok &= selftest_channels();

    game_init(&g);
    /* fixed seed for reproducible screenshots (GOLD 420 wins this one) */
    g.rng = 2u * 2654435761u + 12345u;

    idle(&g, 30);
    shot(&g, "01_title");
    save_raw_ppm("top_title", top_fb);
    ok &= selftest_frame();

    /* start the game with X (CROSS -> GK_A) */
    press(&g, GK_A);
    idle(&g, 10);
    shot(&g, "02_bet");

    /* pick GOLD 420 (row 2: DOWN twice), raise bet 100 -> 500 (RIGHT x4) */
    press(&g, GK_DOWN);
    press(&g, GK_DOWN);
    for (i = 0; i < 4; i++) press(&g, GK_RIGHT);
    idle(&g, 4);
    shot(&g, "03_bet_sel");
    printf("after bet setup: state=%d sel=%d bet=%d bank=%d\n", g.state, g.sel, g.bet, g.bank);

    /* start race with X */
    press(&g, GK_A);
    idle(&g, 62);
    shot(&g, "04_countdown");
    idle(&g, 122);
    shot(&g, "05_go");

    /* race: cheer (X / O / L / R) whenever the gauge is full */
    {
        int got_cheer = 0;
        for (f = 0; f < 2400 && g.state == ST_RACE; f++) {
            uint16_t kd = (g.cheer_q8 >= 25600) ? GK_A : 0;
            if (kd && !got_cheer && f > 120) { shot(&g, "06b_cheer_ready"); got_cheer = 1; }
            step(&g, kd, kd);
            if (f == 240) shot(&g, "06_race");
            if (f == 900) shot(&g, "07_race_late");
        }
    }
    guard = 0;
    while (g.state == ST_RACE && guard++ < 4000) {
        uint16_t kd = (g.cheer_q8 >= 25600) ? GK_B : 0;
        step(&g, kd, kd);
    }
    idle(&g, 24);
    shot(&g, "08_result");
    printf("after race: state=%d bank=%d races=%d wins=%d best=%d winner=%d sel=%d profit=%d\n",
           g.state, g.bank, g.races, g.wins, g.best, g.winner, g.sel, g.last_profit);

    /* next race -> back to betting */
    press(&g, GK_A);
    idle(&g, 6);
    shot(&g, "09_bet_next");

    /* muted footer variant (SELECT toggles sound) */
    press(&g, GK_SELECT);
    idle(&g, 2);
    shot(&g, "10_muted_bet");

    printf("sfx counts:");
    for (i = 1; i < 16; i++) printf(" %d:%d", i, sfx_seen[i]);
    printf("\n");

    printf("RESULT: %s\n", ok ? "ALL CHECKS PASSED" : "CHECK FAILED");
    return ok ? 0 : 1;
}
