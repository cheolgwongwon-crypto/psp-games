/*
 * tools/psp_preview.c - host-side screenshot harness for TREVOR PET PSP
 *
 * Compiles the exact game.c / gfx.c from source/ and the exact PSP
 * compositor (source/psp_compositor.h) that main_psp.c uses, drives the
 * game with the PSP button mapping (CROSS -> GK_A, CIRCLE -> GK_B,
 * SQUARE -> GK_X, TRIANGLE -> GK_Y, L/R, START, SELECT) and dumps 480x272
 * PPM frames in the PSP RGBA8888 memory layout (byte order R,G,B,A =
 * word 0xAABBGGRR).
 *
 *   zig cc -O2 -Wall -Wextra -o build/psp_preview tools/psp_preview.c source/game.c source/gfx.c
 *   mkdir -p shots && ./build/psp_preview shots
 *
 * Then tools/ppm2png.py converts every PPM in shots/ to PNG (1:1), and
 * tools/make_icons.py builds ICON0.PNG / PIC1.PNG from the frames.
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
static int sfx_seen[32];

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

static void fill_hud(PspHud *hud, const Game *g)
{
    hud->state = (int)g->state;
    hud->stage = g->stage;
    hud->level = g->level;
    hud->coins = g->coins;
    hud->sound_on = g->sound_on;
    if (g->show_shop) hud->overlay = PSP_OVL_SHOP;
    else if (g->show_stats) hud->overlay = PSP_OVL_STATS;
    else if (g->show_play_picker) hud->overlay = PSP_OVL_PICKER;
    else hud->overlay = PSP_OVL_NONE;
    hud->gift_active = g->gift_active;
    hud->play_pick = g->play_pick;
    hud->mg_mode = g->mg_mode;
    hud->mg_phase = g->mg_phase;
    hud->save_loaded = g->save_loaded;
    hud->save_toast_t = g->save_toast_t;
}

static void compose(Game *g)
{
    PspHud hud;
    game_render_top(g, top_fb);
    game_render_bottom(g, bot_fb);
    fill_hud(&hud, g);
    psp_compose(frame, top_fb, bot_fb, &hud);
}

static void shot(Game *g, const char *name)
{
    compose(g);
    save_frame_ppm(name);
}

static void collect_sfx(Game *g)
{
    int i;
    for (i = 0; i < g->sfx_n; i++) {
        if (g->sfx[i] < 32) sfx_seen[g->sfx[i]]++;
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

/* D-pad navigation between the 6 room buttons (3x2 grid, same rules as game.c) */
static void nav_room(Game *g, int idx)
{
    int guard = 0;
    while (g->selected != idx && guard++ < 12) {
        int s = g->selected;
        if (s / 3 != idx / 3) {
            if (idx / 3 < s / 3) press(g, GK_UP);
            else press(g, GK_DOWN);
        } else {
            int sc = s % 3, tc = idx % 3;
            if (tc == 0) press(g, GK_LEFT);
            else if (tc == 2) press(g, GK_RIGHT);
            else press(g, tc < sc ? GK_LEFT : GK_RIGHT);
        }
    }
}

static void room_btn(Game *g, int idx)
{
    nav_room(g, idx);
    press(g, GK_A);
}

/* greedy mini-game autopilot: chase goodies, dodge hazards */
static int mg_ai_dir(const Game *g)
{
    int target = g->mg_pet_x;
    int best = 100000;
    int i;
    for (i = 0; i < MG_ITEMS; i++) {
        const MgItem *it = &g->mg_items[i];
        int dx, d;
        if (!it->alive) continue;
        dx = it->x - g->mg_pet_x;
        if (it->kind == ITEM_HEART || it->kind == ITEM_STAR || it->kind == ITEM_420) {
            d = (dx < 0 ? -dx : dx) + (it->y < 70 ? 70 : 0);
            if (it->kind == ITEM_420) d -= 40;
            if (d < best) { best = d; target = it->x; }
        } else if ((dx < 0 ? -dx : dx) < 30 && it->y > 96 && it->y < MG_CATCH_Y + 34) {
            target = g->mg_pet_x + (dx >= 0 ? -1 : 1) * 56;
        }
    }
    if (target < g->mg_pet_x - 3) return -1;
    if (target > g->mg_pet_x + 3) return 1;
    return 0;
}

/* play a running mini-game until the result screen (or timeout) */
static void mg_play_out(Game *g)
{
    int guard = 0, jump_cd = 0;
    while (g->state == ST_PLAY && g->mg_phase != MG_PHASE_RESULT && guard++ < 4000) {
        if (g->mg_mode == MG_MODE_JUMP) {
            uint16_t jk = 0;
            if (g->mg_phase == MG_PHASE_RUN) {
                int need = 0, i;
                if (jump_cd > 0) jump_cd--;
                else {
                    for (i = 0; i < MG_ITEMS; i++) {
                        const MgItem *it = &g->mg_items[i];
                        if (!it->alive) continue;
                        if ((it->kind == ITEM_CLOUD || it->kind == ITEM_BUG) &&
                            it->x > JUMP_PET_X - 4 && it->x < JUMP_PET_X + 38 && g->jump_h8 < 100) need = 1;
                        if ((it->kind == ITEM_HEART || it->kind == ITEM_STAR || it->kind == ITEM_420) &&
                            it->x > JUMP_PET_X - 10 && it->x < JUMP_PET_X + 34 && g->jump_h8 < 200) need = 1;
                    }
                    if (need) { jk = GK_A; jump_cd = 11; }
                }
            }
            step(g, jk, jk);
        } else {
            int dir = g->mg_phase == MG_PHASE_RUN ? mg_ai_dir(g) : 0;
            uint16_t k = dir < 0 ? GK_LEFT : (dir > 0 ? GK_RIGHT : 0);
            step(g, 0, k);
        }
    }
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
    int ok = 1;
    int guard, i;

    if (argc > 1) out_dir = argv[1];
    memset(sfx_seen, 0, sizeof sfx_seen);
    ok &= selftest_channels();

    game_init(&g);
    g.rng = 0x13572468u;          /* fixed seed for reproducible screenshots */
    g.save_available = 1;
    g.gift_timer = 1000000;       /* keep random gifts out of the care script */
    idle(&g, 30);
    shot(&g, "title");
    ok &= selftest_frame();

    /* ---- title -> fresh egg in the mint attic (X = CROSS) ---- */
    press(&g, GK_A);
    idle(&g, 40);
    shot(&g, "egg_room");

    /* tap the egg with X (FEED/PET/CLEAN act as tap_egg while it is an egg)
     * until it is nearly hatched: DOWN -> PET button, then X x4 */
    nav_room(&g, BTN_PET);
    for (i = 0; i < 4; i++) { press(&g, GK_A); idle(&g, 14); }
    idle(&g, 420);                /* 3 cracks */
    shot(&g, "egg_cracking");
    idle(&g, 240);                /* hatches during this wait */
    printf("after egg: stage=%s\n", game_stage_name(g.stage));
    idle(&g, 150);
    shot(&g, "baby_room");

    /* careful feeding / patting / cleaning with the D-pad + X to reach KID */
    room_btn(&g, BTN_FEED); idle(&g, 95);
    room_btn(&g, BTN_FEED); idle(&g, 95);
    for (i = 0; i < 5; i++) { room_btn(&g, BTN_PET); idle(&g, 55); }
    room_btn(&g, BTN_CLEAN); idle(&g, 60);
    printf("after care: stage=%s lvl=%d xp=%d food=%d happy=%d energy=%d clean=%d\n",
           game_stage_name(g.stage), g.level, g.xp, g.food, g.happy, g.energy, g.clean);

    /* PLAY -> picker (LEFT = CATCH!) -> CATCH! mini-game */
    room_btn(&g, BTN_PLAY);
    idle(&g, 3);
    shot(&g, "play_picker");
    press(&g, GK_LEFT);           /* CATCH! */
    press(&g, GK_A);
    idle(&g, MG_COUNT_FRAMES + 4);
    idle(&g, 80);
    shot(&g, "catch_minigame");
    mg_play_out(&g);
    idle(&g, 2);
    shot(&g, "catch_result");
    printf("mg1: score=%d coins=%d stage=%s lvl=%d xp=%d\n",
           g.mg_score, g.coins, game_stage_name(g.stage), g.level, g.xp);
    press(&g, GK_B);
    idle(&g, 55);
    shot(&g, "kid_evolved");
    idle(&g, 140);

    /* bedtime: lamp OFF -> night window, stars, Zzz */
    room_btn(&g, BTN_SLEEP);
    idle(&g, 170);
    shot(&g, "sleep_night");
    room_btn(&g, BTN_SLEEP);      /* WAKE */
    idle(&g, 60);

    /* ============ v1.1.0 featured states (same setup as NDS preview) ============ */
    g.stage = PET_PRO; g.accessory = ACC_CROWN; g.wear_accessory = 0;
    g.acc_unlocked = 0; g.theme = THEME_MINT; g.theme_unlocked = (1u << THEME_MINT);
    g.level = 12; g.xp = 240; g.coins = 420; g.stars420 = 5;
    g.food = 88; g.happy = 86; g.energy = 80; g.clean = 92; g.sleeping = 0; g.mess = 0;
    g.mood = MOOD_HAPPY; g.pet_anim = 0; g.bubble_t = 0;
    g.show_stats = 0; g.show_shop = 0; g.show_play_picker = 0;
    g.save_available = 1; g.save_dirty = 0; g.save_loaded = 0;
    g.gift_active = 0; g.gift_t = 0; g.gift_timer = 1000000;
    g.age_frames = 5200; g.care_streak = 16; g.total_pats = 31;
    g.play_count = 6; g.best_score = 44; g.best_jump = 0;
    g.selected = 0;
    idle(&g, 3);
    shot(&g, "pro_room");

    /* SHOP: L opens it (accessories tab), D-pad to SANTA, X buys & wears it */
    press(&g, GK_L); idle(&g, 3);
    shot(&g, "shop");
    press(&g, GK_DOWN); press(&g, GK_DOWN); idle(&g, 1);
    shot(&g, "shop_santa_selected");
    press(&g, GK_A); idle(&g, 4);
    shot(&g, "shop_santa_bought");
    press(&g, GK_B); idle(&g, 4);
    shot(&g, "santa_hat");
    save_raw_ppm("top_santa", top_fb);     /* 256x192 raw attic for ICON0.PNG */

    /* SHOP: R switches to the THEME tab -> buy GOLD 420 room */
    press(&g, GK_L); idle(&g, 2);
    press(&g, GK_R); idle(&g, 2);
    shot(&g, "shop_themes");
    press(&g, GK_RIGHT); press(&g, GK_DOWN); idle(&g, 1);
    shot(&g, "shop_gold_selected");
    press(&g, GK_A); idle(&g, 4);
    press(&g, GK_B); idle(&g, 5);
    shot(&g, "gold_theme");

    /* STATS (START) -> manual SAVE with TRIANGLE -> SAVED! toast */
    press(&g, GK_START); idle(&g, 3);
    shot(&g, "stats_panel");
    press(&g, GK_Y);              /* TRIANGLE = manual SAVE request */
    printf("save request: request=%d manual=%d dirty=%d\n",
           g.save_request, g.save_manual, g.save_dirty);
    if (g.save_request && g.save_manual) {
        game_save_done(&g, 1, 1); /* main_psp.c would have written trevor_pet.sav */
        idle(&g, 2);
        shot(&g, "stats_saved");
    } else {
        ok = 0;
        printf("  FAIL: TRIANGLE did not request a manual save\n");
    }
    /* SQUARE in STATS arms RESET; SQUARE again would reset (check only) */
    press(&g, GK_X); idle(&g, 2);
    printf("stats_confirm armed: %d (expect > 0)\n", g.stats_confirm);
    if (g.stats_confirm <= 0) ok = 0;
    press(&g, GK_B); idle(&g, 2);
    g.stats_confirm = 0;

    /* drifting GIFT! event + SQUARE pop */
    g.gift_active = 1; g.gift_kind = 1; g.gift_x = 148; g.gift_y = 92;
    g.gift_vx = 1; g.gift_t = 240;
    idle(&g, 1);
    shot(&g, "gift_event");
    press(&g, GK_X); idle(&g, 5);
    shot(&g, "gift_popped");
    idle(&g, 36);

    /* PLAY picker (D-pad RIGHT = JUMP!) + JUMP! rooftop hop */
    g.energy = 82; g.happy = 78; g.gift_active = 0; g.pet_anim = 0; g.bubble_t = 0;
    g.selected = BTN_PLAY;
    idle(&g, 2);
    press(&g, GK_A); idle(&g, 3);
    shot(&g, "play_picker_jump");
    press(&g, GK_RIGHT);          /* JUMP! */
    press(&g, GK_A);
    idle(&g, MG_COUNT_FRAMES + 4);
    idle(&g, 76);
    press(&g, GK_A); idle(&g, 10);
    shot(&g, "jump_minigame");
    mg_play_out(&g); idle(&g, 2);
    printf("jump: score=%d best_jump=%d\n", g.mg_score, g.best_jump);
    shot(&g, "jump_result");
    press(&g, GK_B); idle(&g, 4);

    /* muted variant (SELECT toggles sound) */
    press(&g, GK_SELECT); idle(&g, 2);
    shot(&g, "muted_room");
    press(&g, GK_SELECT); idle(&g, 2);

    printf("sfx counts:");
    for (i = 1; i < 32; i++) if (sfx_seen[i]) printf(" %d:%d", i, sfx_seen[i]);
    printf("\n");

    guard = 0;
    (void)guard;
    printf("RESULT: %s\n", ok ? "ALL CHECKS PASSED" : "CHECK FAILED");
    return ok ? 0 : 1;
}
