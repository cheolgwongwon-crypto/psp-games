/*
 * tools/psp_preview.c - host-side screenshot + check + fuzz harness for
 * TREVOR PET PSP v1.4.0 Korean Edition
 *
 * Compiles the exact game.c / gfx.c / font_kr.h from source/ and the exact
 * PSP compositor (source/psp_compositor.h) that main_psp.c uses, drives the
 * game with the PSP button mapping (CROSS -> GK_A, CIRCLE -> GK_B,
 * SQUARE -> GK_X, TRIANGLE -> GK_Y, L/R, START, SELECT - exactly like
 * main_psp.c map_buttons()) and writes 480x272 PPM frames in the PSP
 * RGBA8888 memory layout (byte order R,G,B,A = word 0xAABBGGRR).
 *
 *   zig cc -O2 -std=c99 -Wall -Wextra -Werror -DTREVOR_PSP_PORT \
 *          -o build/psp_preview tools/psp_preview.c source/game.c source/gfx.c
 *
 *   ./build/psp_preview shots [dir]   -> 480x272 PPM screenshots
 *   ./build/psp_preview checks        -> PSP-key driven feature/save checks
 *   ./build/psp_preview fuzz [frames] -> random PSP pad fuzz + invariants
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
static int sfx_seen[40];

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
    memset(hud, 0, sizeof *hud);
    hud->state = (int)g->state;
    hud->stage = g->stage;
    hud->level = g->level;
    hud->coins = g->coins;
    hud->sound_on = g->sound_on;
    if (g->show_name_menu) hud->overlay = PSP_OVL_NAME;
    else if (g->show_shop) hud->overlay = PSP_OVL_SHOP;
    else if (g->show_stats) hud->overlay = PSP_OVL_STATS;
    else if (g->show_play_picker) hud->overlay = PSP_OVL_PICKER;
    else hud->overlay = PSP_OVL_NONE;
    hud->gift_active = g->gift_active;
    hud->play_pick = g->play_pick;
    hud->mg_mode = g->mg_mode;
    hud->mg_phase = g->mg_phase;
    hud->save_loaded = g->save_loaded;
    hud->save_toast_t = g->save_toast_t;
    hud->stats_page = g->stats_page;
    hud->name_mode = g->name_mode;
    hud->app_unclaimed = g->app_unclaimed;
    hud->secret_form = g->secret_form;
    hud->sleeping = g->sleeping;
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
        if (g->sfx[i] < (int)(sizeof sfx_seen / sizeof sfx_seen[0])) sfx_seen[g->sfx[i]]++;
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

/* ============================================================ mini-game autopilots (PSP keys) */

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

static void mem_goto(Game *g, int idx)
{
    int guard = 0;
    while (g->mem_cursor != idx && guard++ < 24) {
        int c = g->mem_cursor % MEM_COLS, r = g->mem_cursor / MEM_COLS;
        int tc = idx % MEM_COLS, tr = idx / MEM_COLS;
        if (r != tr) press(g, tr > r ? GK_DOWN : GK_UP);
        else press(g, tc > c ? GK_RIGHT : GK_LEFT);
    }
}

/* play a mini-game through the PSP pad until the result screen (or timeout) */
static void mg_play_out(Game *g)
{
    int guard = 0, jump_cd = 0;
    while (g->state == ST_PLAY && g->mg_phase == MG_PHASE_COUNT && guard++ < 400) idle(g, 1);
    guard = 0;
    while (g->state == ST_PLAY && g->mg_phase != MG_PHASE_RESULT && guard++ < 8000) {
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
        } else if (g->mg_mode == MG_MODE_MEMORY) {
            if (g->mem_flip_t > 0) { idle(g, 1); continue; }
            if (g->mem_flip_a >= 0) {
                int i, b = -1;
                for (i = 0; i < MEM_CARDS; i++) {
                    if (g->mem_state[i] == 0 && g->mem_card[i] == g->mem_card[g->mem_flip_a]) { b = i; break; }
                }
                if (b >= 0) { mem_goto(g, b); press(g, GK_A); idle(g, 1); }
                else idle(g, 1);
            } else {
                int i, a = -1, b = -1;
                for (i = 0; i < MEM_CARDS; i++) {
                    if (g->mem_state[i] != 0) continue;
                    if (a < 0) a = i;
                    else if (g->mem_card[i] == g->mem_card[a]) { b = i; break; }
                }
                if (a >= 0 && b >= 0) { mem_goto(g, a); press(g, GK_A); idle(g, 1); }
                else idle(g, 1);
            }
        } else if (g->mg_mode == MG_MODE_RHYTHM) {
            int i, do_press = 0;
            for (i = 0; i < RHY_NOTES; i++) {
                const MgNote *n = &g->rhy_notes[i];
                if (n->alive && !n->judged) {
                    int d = n->y - RHY_JUDGE_Y;
                    if (d < 0) d = -d;
                    if (d <= 6) { do_press = 1; break; }
                }
            }
            if (do_press) press(g, GK_A);
            else step(g, 0, 0);
        } else if (g->mg_mode == MG_MODE_RPS) {
            if (g->rps_reveal_t > 0) {
                idle(g, 1);
            } else {
                int want = g->rps_round % 3;
                int guard2 = 0;
                while (g->rps_pick != want && guard2++ < 4) press(g, GK_RIGHT);
                press(g, GK_A);
                idle(g, 1);
            }
        } else {
            int dir = g->mg_phase == MG_PHASE_RUN ? mg_ai_dir(g) : 0;
            uint16_t k = dir < 0 ? GK_LEFT : (dir > 0 ? GK_RIGHT : 0);
            step(g, 0, k);
        }
    }
}

/* select a mini-game card in the 3x2 picker with the D-pad and start it */
static void picker_choose(Game *g, int mode)
{
    int guard = 0;
    while (g->play_pick != mode && guard++ < 8) {
        int col = g->play_pick % 3, row = g->play_pick / 3;
        int tc = mode % 3, tr = mode / 3;
        if (row != tr) press(g, tr > row ? GK_DOWN : GK_UP);
        else press(g, tc > col ? GK_RIGHT : GK_LEFT);
    }
    press(g, GK_A);
}

/* finished-product / owner name keyboard: move the cursor (D-pad) to a focus */
static int name_goto_key(Game *g, int target)
{
    int guard = 0;
    while (g->show_name_menu && g->name_focus != target && guard++ < 80) {
        int f = g->name_focus;
        if (f < 4) {
            if (target < 4) press(g, target > f ? GK_RIGHT : GK_LEFT);
            else press(g, GK_DOWN);
            continue;
        }
        {
            int row = (f - 4) / 10, col = (f - 4) % 10;
            int trow = (target - 4) / 10, tcol = (target - 4) % 10;
            if (row < trow) press(g, GK_DOWN);
            else if (row > trow) press(g, GK_UP);
            else if (col < tcol) press(g, GK_RIGHT);
            else press(g, GK_LEFT);
        }
    }
    return g->name_focus == target;
}

/* type T R 4 2 on the product/owner mini keyboard (row0 A..J, row1 K..T,
 * row2 U..3, row3 4..9 + backspace + OK) */
static void name_type_TR42(Game *g)
{
    name_goto_key(g, 4 + 10 + 9); press(g, GK_A);   /* T */
    name_goto_key(g, 4 + 10 + 7); press(g, GK_A);   /* R */
    name_goto_key(g, 4 + 30 + 0); press(g, GK_A);   /* 4 */
    name_goto_key(g, 4 + 20 + 8); press(g, GK_A);   /* 2 */
}

/* ============================================================ shot helpers */

static void app_set(Game *g, int i, const char *name, int kind, int ver, int stars, int dl, int earned)
{
    AppSlot *a;
    if (i < 0 || i >= APP_SLOTS) return;
    a = &g->apps[i];
    memset(a, 0, sizeof *a);
    snprintf(a->name, sizeof a->name, "%s", name);
    a->kind = (uint8_t)kind;
    a->ver = (uint8_t)ver;
    a->stars = (uint8_t)stars;
    a->downloads = dl;
    a->earned = earned;
}

static void beauty_reset_state(Game *g)
{
    g->stage = PET_PRO;
    g->accessory = ACC_CROWN;
    g->wear_accessory = 0;
    g->acc_unlocked = (1u << ACC_CROWN);
    g->theme = THEME_MINT;
    g->theme_unlocked = (1u << THEME_MINT);
    g->level = 8; g->xp = 145; g->coins = 420; g->stars420 = 5;
    g->food = 88; g->happy = 86; g->energy = 80; g->clean = 92; g->sleeping = 0; g->mess = 0;
    g->mood = MOOD_HAPPY; g->pet_anim = 0; g->pet_anim_kind = ANIM_NONE;
    g->bubble_t = 0; g->bubble[0] = 0;
    g->show_stats = 0; g->show_shop = 0; g->show_play_picker = 0; g->stats_page = 0;
    g->show_name_menu = 0; g->prod_pending = 0; g->prod_show_t = 0;
    g->name_mode = NAME_MODE_PRODUCT; g->name_len = 0; g->name_cur[0] = 0; g->name_focus = 0;
    g->save_available = 1; g->save_dirty = 0; g->save_loaded = 0;
    g->save_request = 0; g->save_manual = 0; g->save_toast_t = 0;
    g->gift_active = 0; g->gift_t = 0; g->gift_timer = 60000;
    g->age_frames = 5200; g->care_streak = 16; g->total_pats = 31;
    g->play_count = 6; g->best_score = 44; g->best_jump = 39;
    g->best_memory = 31; g->best_rhythm = 52; g->best_rps = 44;
    g->ach_mask = (1u << ACH_COUNT) - 1u; g->ach_pop_t = 0;
    g->weather = WTH_CLEAR; g->weather_mode = 0; g->weather_t = 60000; g->weather_seen = 0x1F;
    g->furn_unlocked = 0; g->furn_placed = 0;
    g->secret_form = SECRET_NONE; g->evo_book = 0;
    g->state = ST_ROOM; g->mg_phase = MG_PHASE_COUNT; g->mg_mode = MG_MODE_CATCH;
    g->pop_t = 0; g->sparkle_t = 0; g->blink_anim = 0; g->blink_t = 120;
    g->mem_flip_a = -1; g->mem_flip_b = -1; g->mem_flip_t = 0;
    memset(g->apps, 0, sizeof g->apps);
    g->app_count = 0; g->app_unclaimed = 0; g->app_total_downloads = 0; g->app_total_earned = 0;
    g->app_income_t = APP_INCOME_FRAMES; g->app_sel = 0; g->app_msg_t = 0; g->app_msg[0] = 0;
    g->last_shorts_id = -1; g->shorts_seen_mask = 0; g->shorts_count = 0;
    snprintf(g->owner_name, sizeof g->owner_name, "%s", "권은우");
    g->owner_name_set = 1; g->owner_prompt_pending = 0;
    g->room_act = ACT_IDLE; g->act_t = 0; g->act_idle_t = 60000;
    g->coding_t = 0; g->prod_kind = 0;
    g->selected = 0;
    g->furn_unlocked = 0x3F; g->furn_placed = 0x3F;
}

/* ============================================================ scripted 480x272 shots */

static void run_shots(void)
{
    Game g, m;
    int guard, i;

    memset(sfx_seen, 0, sizeof sfx_seen);
    game_init(&g);
    g.rng = 0x13572468u;
    g.save_available = 1;
    g.gift_timer = 1000000;
    g.act_idle_t = 1000000;
    g.weather_t = 1000000;
    idle(&g, 30);
    shot(&g, "title");

    /* ---- title -> fresh egg in the mint attic (X = CROSS) ---- */
    press(&g, GK_A);
    idle(&g, 40);
    shot(&g, "egg_room");

    /* tap the egg with X (PET button) until it hatches */
    nav_room(&g, BTN_PET);
    for (i = 0; i < 12 && g.stage == PET_EGG; i++) {
        press(&g, GK_A);
        idle(&g, 26);
    }
    idle(&g, 150);
    printf("after egg: stage=%s\n", game_stage_name(g.stage));
    shot(&g, "baby_room");

    /* careful feeding / patting / cleaning with the D-pad + X */
    room_btn(&g, BTN_FEED); idle(&g, 95);
    room_btn(&g, BTN_FEED); idle(&g, 95);
    for (i = 0; i < 5; i++) { room_btn(&g, BTN_PET); idle(&g, 55); }
    room_btn(&g, BTN_CLEAN); idle(&g, 60);
    printf("after care: stage=%s lvl=%d xp=%d food=%d happy=%d energy=%d clean=%d\n",
           game_stage_name(g.stage), g.level, g.xp, g.food, g.happy, g.energy, g.clean);

    /* PLAY -> 5-game picker -> CATCH! -> result */
    room_btn(&g, BTN_PLAY);
    idle(&g, 3);
    shot(&g, "play_picker");
    press(&g, GK_A);                  /* card 0 = CATCH! */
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

    /* bedtime: lamp OFF -> night window, stars, Zzz, 쿨쿨 label */
    room_btn(&g, BTN_SLEEP);
    idle(&g, 170);
    shot(&g, "sleep_night");
    room_btn(&g, BTN_SLEEP);          /* 깨우기 */
    idle(&g, 60);

    /* ============ forced-state beauty shots ============ */
    beauty_reset_state(&g);
    g.accessory = ACC_SANTA; g.wear_accessory = 0;
    idle(&g, 2);
    shot(&g, "santa_hat");
    save_raw_ppm("top_santa", top_fb);     /* 256x192 raw attic for ICON0.PNG */

    /* SANTA via the SHOP keys (L -> DOWN x2 -> X buy/wear -> O close) */
    g.accessory = ACC_CROWN; g.wear_accessory = 0; g.acc_unlocked = (1u << ACC_CROWN); g.coins = 420;
    idle(&g, 2);
    press(&g, GK_L); idle(&g, 3);
    shot(&g, "shop_acc");
    press(&g, GK_DOWN); press(&g, GK_DOWN); idle(&g, 1);
    shot(&g, "shop_santa_selected");
    press(&g, GK_A); idle(&g, 4);
    shot(&g, "shop_santa_bought");
    press(&g, GK_B); idle(&g, 4);

    /* SHOP: theme tab -> GOLD 420 room */
    press(&g, GK_L); idle(&g, 2);
    press(&g, GK_R); idle(&g, 2);
    shot(&g, "shop_themes");
    press(&g, GK_RIGHT); press(&g, GK_DOWN); idle(&g, 1);
    shot(&g, "shop_gold_selected");
    press(&g, GK_A); idle(&g, 4);
    press(&g, GK_B); idle(&g, 5);
    shot(&g, "gold_theme");

    /* STATS (START) -> manual SAVE with TRIANGLE (△) -> SAVED! toast */
    press(&g, GK_START); idle(&g, 3);
    shot(&g, "stats_panel");
    press(&g, GK_Y);                  /* TRIANGLE = manual SAVE */
    if (g.save_request && g.save_manual) {
        game_save_done(&g, 1, 1);
        idle(&g, 2);
        shot(&g, "stats_saved");
    } else {
        printf("WARN: TRIANGLE did not request a manual save\n");
    }
    press(&g, GK_B); idle(&g, 2);

    /* drifting GIFT! event + SQUARE pop */
    g.gift_active = 1; g.gift_kind = 1; g.gift_x = 148; g.gift_y = 92;
    g.gift_vx = 1; g.gift_t = 240;
    idle(&g, 1);
    shot(&g, "gift_event");
    press(&g, GK_X); idle(&g, 5);
    shot(&g, "gift_popped");
    idle(&g, 36);

    /* ===== v1.3.0: 5-card mini-game picker (D-pad) + MEMORY! ===== */
    beauty_reset_state(&g); idle(&g, 2);
    room_btn(&g, BTN_PLAY); idle(&g, 3);
    press(&g, GK_RIGHT); press(&g, GK_RIGHT); idle(&g, 2);
    shot(&g, "play_picker_cards");
    press(&g, GK_A);                  /* starts MEMORY! (index 2) */
    idle(&g, MG_COUNT_FRAMES + 4);
    {
        int a = -1, b = -1;
        for (i = 0; i < MEM_CARDS; i++) {
            if (a < 0) a = i;
            else if (g.mem_card[i] == g.mem_card[a]) { b = i; break; }
        }
        mem_goto(&g, a); press(&g, GK_A); idle(&g, 3);
        mem_goto(&g, b); press(&g, GK_A); idle(&g, 8);
        for (i = 0; i < MEM_CARDS; i++) if (g.mem_state[i] == 0) { mem_goto(&g, i); break; }
        idle(&g, 8);
    }
    shot(&g, "memory_game");
    mg_play_out(&g); idle(&g, 2);
    shot(&g, "memory_result");
    press(&g, GK_B); idle(&g, 3);

    /* ===== v1.3.0: RHYTHM TAP! ===== */
    beauty_reset_state(&g); idle(&g, 2);
    room_btn(&g, BTN_PLAY); idle(&g, 2);
    picker_choose(&g, MG_MODE_RHYTHM);
    idle(&g, MG_COUNT_FRAMES + 4);
    {
        int f;
        for (f = 0; f < 440; f++) {
            int k, do_press = 0;
            for (k = 0; k < RHY_NOTES; k++) {
                const MgNote *n = &g.rhy_notes[k];
                if (n->alive && !n->judged) {
                    int d = n->y - RHY_JUDGE_Y;
                    if (d < 0) d = -d;
                    if (d <= 6) { do_press = 1; break; }
                }
            }
            if (do_press) press(&g, GK_A); else step(&g, 0, 0);
        }
        for (guard = 0; guard < 80; guard++) {
            int k, vis = 0;
            for (k = 0; k < RHY_NOTES; k++) {
                const MgNote *n = &g.rhy_notes[k];
                if (n->alive && !n->judged && n->y > 70 && n->y < 132) { vis = 1; break; }
            }
            if (vis) break;
            step(&g, 0, 0);
            for (k = 0; k < RHY_NOTES; k++) {
                const MgNote *n = &g.rhy_notes[k];
                if (n->alive && !n->judged) {
                    int d = n->y - RHY_JUDGE_Y;
                    if (d < 0) d = -d;
                    if (d <= 6) { press(&g, GK_A); break; }
                }
            }
        }
    }
    shot(&g, "rhythm_game");
    mg_play_out(&g); idle(&g, 2);
    shot(&g, "rhythm_result");
    press(&g, GK_B); idle(&g, 3);

    /* ===== v1.3.0: ROCK-PAPER-SCISSORS! ===== */
    beauty_reset_state(&g); idle(&g, 2);
    room_btn(&g, BTN_PLAY); idle(&g, 2);
    picker_choose(&g, MG_MODE_RPS);
    idle(&g, MG_COUNT_FRAMES + 4);
    press(&g, GK_A);       /* scissors */
    idle(&g, 10);
    shot(&g, "rps_game");
    mg_play_out(&g); idle(&g, 2);
    shot(&g, "rps_result");
    press(&g, GK_B); idle(&g, 3);

    /* ===== v1.3.0: furniture shop & furnished attic with weather ===== */
    beauty_reset_state(&g);
    g.weather_mode = 1; g.weather = WTH_RAIN;
    idle(&g, 2);
    press(&g, GK_L); idle(&g, 2);
    press(&g, GK_R); idle(&g, 2);
    press(&g, GK_R); idle(&g, 2);
    shot(&g, "shop_furn");
    press(&g, GK_B); idle(&g, 3);
    shot(&g, "room_furnished_rain");
    g.weather = WTH_RAINBOW; idle(&g, 2);
    shot(&g, "room_weather_rainbow");
    g.weather = WTH_SNOW; idle(&g, 2);
    shot(&g, "room_weather_snow");
    g.weather = WTH_CLEAR; g.weather_mode = 0;

    /* ===== v1.3.0: extended costume shop page 2 (TRIANGLE) + new costumes ===== */
    g.coins = 420;
    g.acc_unlocked = (1u << ACC_CROWN) | (1u << ACC_SANTA) | (1u << ACC_WIZHAT);
    g.wear_accessory = ACC_WIZHAT;
    idle(&g, 2);
    press(&g, GK_L); idle(&g, 2);
    press(&g, GK_Y); idle(&g, 2);       /* TRIANGLE -> costume page 2 */
    shot(&g, "shop_acc_page2");
    press(&g, GK_B); idle(&g, 2);
    shot(&g, "costume_wizard");
    g.wear_accessory = ACC_SPACEHELM; idle(&g, 2); shot(&g, "costume_space");
    g.wear_accessory = ACC_HALO; idle(&g, 2); shot(&g, "costume_halo");
    g.wear_accessory = 0;

    /* ===== v1.3.0: hidden evolutions ===== */
    beauty_reset_state(&g);
    g.accessory = ACC_NONE;
    g.secret_form = SECRET_KING; g.evo_book = 1u; idle(&g, 2); shot(&g, "secret_king");
    g.secret_form = SECRET_CYBER; g.evo_book = 3u; idle(&g, 2); shot(&g, "secret_cyber");
    g.secret_form = SECRET_SPACE; g.evo_book = 7u; idle(&g, 2); shot(&g, "secret_space");
    g.secret_form = SECRET_NONE; g.evo_book = 0;

    /* ===== v1.4.0: app gallery & passive income (4 stats tabs via D-pad) ===== */
    beauty_reset_state(&g); idle(&g, 2);
    press(&g, GK_START); idle(&g, 2);         /* 상태 tab */
    shot(&g, "stats_weather");
    press(&g, GK_RIGHT); idle(&g, 2);
    shot(&g, "stats_ach");
    press(&g, GK_RIGHT); idle(&g, 2);
    shot(&g, "stats_codex");
    press(&g, GK_RIGHT); idle(&g, 2);
    shot(&g, "apps_empty");

    /* populated gallery + unclaimed income */
    app_set(&g, 0, "트래버OS", APP_KIND_APP, 4, 5, 12840, 678);
    app_set(&g, 1, "420앱", APP_KIND_GAME, 12, 4, 99999, 4321);
    app_set(&g, 2, "민트게임", APP_KIND_ROBOT, 2, 3, 320, 84);
    app_set(&g, 3, "버그킬러", APP_KIND_TOOL, 1, 2, 45, 12);
    g.app_count = 4; g.app_sel = 0; g.app_unclaimed = 137; g.coins = 913;
    g.app_msg_t = 0; idle(&g, 1);
    shot(&g, "apps_gallery");

    /* START claims, X updates the selected app */
    press(&g, GK_START); idle(&g, 3);
    shot(&g, "apps_claimed");
    game_save_done(&g, 1, 0);
    press(&g, GK_DOWN); idle(&g, 1);
    press(&g, GK_A); idle(&g, 3);
    shot(&g, "apps_upgraded");
    game_save_done(&g, 1, 0);

    /* full 8-app gallery, page 2 */
    for (i = 4; i < APP_SLOTS; i++) app_set(&g, i, "트래버OS", i % 4, 3, 4, 5000 * i, 300 * i);
    g.app_count = APP_SLOTS; g.app_sel = 5; g.app_msg_t = 0; g.bubble_t = 0; g.pop_t = 0;
    idle(&g, 1);
    shot(&g, "apps_full_page2");
    press(&g, GK_B); idle(&g, 2);

    /* room income badge (CLAIM pill + 상태 corner badge) */
    g.app_unclaimed = 42; g.app_msg_t = 0; g.bubble_t = 0; g.pop_t = 0; idle(&g, 1);
    shot(&g, "income_badge");

    /* ===== v1.3.0/v1.4.0: autonomous coding -> showcase -> name menu -> release ===== */
    beauty_reset_state(&g);
    g.furn_placed = (1u << FURN_TV) | (1u << FURN_CONSOLE);
    idle(&g, 4);
    g.room_act = ACT_CODING; g.act_t = 240; g.coding_t = 380; g.act_idle_t = 60000; g.bubble_t = 0;
    idle(&g, 30);
    shot(&g, "act_coding");

    g.coding_t = ACT_CODING_TOTAL - 2; g.act_t = 60;
    idle(&g, 4);
    shot(&g, "product_showcase");
    idle(&g, 83);
    shot(&g, "product_prompt");
    idle(&g, 110);
    shot(&g, "name_menu");
    name_type_TR42(&g);
    idle(&g, 2);
    shot(&g, "name_menu_typed");
    press(&g, GK_START);               /* START = OK (출시!) */
    idle(&g, 4);
    shot(&g, "product_release");
    game_save_done(&g, 1, 0);

    /* TV / shorts / game autonomous activities */
    for (i = 0; i < 120 && g.room_act != ACT_TV; i++) {
        g.room_act = ACT_IDLE; g.act_idle_t = 1; g.bubble_t = 0;
        idle(&g, 1);
        if (g.room_act != ACT_TV) g.act_t = 0;
    }
    idle(&g, 40);
    shot(&g, "act_tv");
    for (i = 0; i < 120 && g.room_act != ACT_SHORTS; i++) {
        g.room_act = ACT_IDLE; g.act_idle_t = 1; g.bubble_t = 0;
        idle(&g, 1);
        if (g.room_act != ACT_SHORTS) g.act_t = 0;
    }
    idle(&g, 68);
    shot(&g, "act_shorts");
    for (i = 0; i < 160 && g.room_act != ACT_GAME; i++) {
        g.room_act = ACT_IDLE; g.act_idle_t = 1; g.bubble_t = 0;
        idle(&g, 1);
        if (g.room_act != ACT_GAME) g.act_t = 0;
    }
    idle(&g, 34);
    shot(&g, "act_game");

    /* shorts review bubble when a 쇼츠 session ends */
    beauty_reset_state(&g); idle(&g, 2);
    g.room_act = ACT_SHORTS; g.act_t = 2; g.act_idle_t = 60000; g.bubble_t = 0;
    idle(&g, 4);
    shot(&g, "shorts_review");

    /* codex page with the 쇼츠 history line */
    g.shorts_count = 12; g.last_shorts_id = 6; g.shorts_seen_mask = 0x3F;
    g.ach_mask = (1u << ACH_COUNT) - 1u;
    g.bubble_t = 0; g.pop_t = 0;
    press(&g, GK_START); idle(&g, 2);
    press(&g, GK_RIGHT); press(&g, GK_RIGHT); idle(&g, 2);
    shot(&g, "stats_codex_shorts");
    press(&g, GK_B); idle(&g, 2);

    /* v2 -> v3 migration: owner name prompt "앗... 당신은 이름이 뭐였죠?" */
    {
        Game src;
        unsigned char v3[SAVE_V3_SIZE], v2[SAVE_V2_SIZE];
        uint32_t crc;
        int n;
        game_init(&src);
        src.rng = 0x11112222u;
        press(&src, GK_A);
        src.stage = PET_PRO; src.level = 16; src.xp = 300; src.coins = 913; src.stars420 = 8;
        src.food = 86; src.happy = 88; src.energy = 80; src.clean = 90;
        src.care_streak = 12; src.best_score = 44; src.best_jump = 39; src.play_count = 7;
        src.ach_mask = (1u << ACH_COUNT) - 1u; src.evo_book = 7;
        src.secret_form = SECRET_SPACE; src.weather_seen = 0x1F;
        src.furn_unlocked = 0x3F; src.furn_placed = 0x3F;
        snprintf(src.product_name, sizeof src.product_name, "%s", "트래버OS");
        src.product_count = 6;
        n = game_export_save(&src, v3, (int)sizeof(v3));
        if (n != SAVE_V3_SIZE) printf("warn: v3 export %d\n", n);
        memcpy(v2, v3, SAVE_V2_SIZE);
        v2[4] = SAVE_V2_VERSION; v2[5] = 0; v2[6] = SAVE_V2_SIZE; v2[7] = 0;
        crc = game_crc32(v2 + 12, SAVE_V2_SIZE - 12);
        v2[8] = (unsigned char)(crc & 0xFFu);
        v2[9] = (unsigned char)((crc >> 8) & 0xFFu);
        v2[10] = (unsigned char)((crc >> 16) & 0xFFu);
        v2[11] = (unsigned char)((crc >> 24) & 0xFFu);
        game_init(&m);
        game_set_save_available(&m, 1);
        game_import_save(&m, v2, SAVE_V2_SIZE);
        m.rng = 0x1234ABCDu;
        m.act_idle_t = 60000; m.gift_timer = 60000; m.weather_t = 60000;
        press(&m, GK_A);
        idle(&m, 8);
        shot(&m, "owner_prompt");
        /* D-pad RIGHT -> 권은우 preset, X applies it, START = OK */
        press(&m, GK_RIGHT); idle(&m, 2);
        press(&m, GK_A); idle(&m, 2);
        shot(&m, "owner_typed");
        press(&m, GK_START); idle(&m, 4);
        shot(&m, "owner_confirmed");
        game_save_done(&m, 1, 0);
        /* apps tab: migrated gallery slot + owner name (권은우님) */
        press(&m, GK_START); idle(&m, 2);
        press(&m, GK_RIGHT); press(&m, GK_RIGHT); press(&m, GK_RIGHT); idle(&m, 2);
        m.app_unclaimed = 24; m.app_msg_t = 0;
        shot(&m, "apps_migrated_owner");
    }

    /* muted variant (SELECT toggles sound) */
    beauty_reset_state(&g); idle(&g, 2);
    press(&g, GK_SELECT); idle(&g, 2);
    shot(&g, "muted_room");
    press(&g, GK_SELECT); idle(&g, 2);

    printf("sfx counts:");
    for (i = 1; i < (int)(sizeof sfx_seen / sizeof sfx_seen[0]); i++)
        if (sfx_seen[i]) printf(" %d:%d", i, sfx_seen[i]);
    printf("\n");
}

/* ============================================================ fuzz */

static void run_fuzz(long frames, unsigned seed)
{
    Game g;
    uint32_t s = seed;
    long f;
    int renders = 0;

    game_init(&g);
    g.rng = seed ^ 0xA5A5A5A5u;

    for (f = 0; f < frames; f++) {
        uint16_t down = 0;
        int r;
        s = s * 1103515245u + 12345u;
        r = (int)((s >> 16) & 255u);
        if (r < 5) down = GK_A;
        else if (r < 8) down = GK_B;
        else if (r < 11) down = GK_START;
        else if (r < 14) down = GK_SELECT;
        else if (r < 28) down = GK_LEFT;
        else if (r < 42) down = GK_RIGHT;
        else if (r < 52) down = GK_UP;
        else if (r < 62) down = GK_DOWN;
        else if (r < 68) down = GK_L;
        else if (r < 74) down = GK_R;
        else if (r < 80) down = GK_X;
        else if (r < 86) down = GK_Y;
        step(&g, down, down);

        if (g.food < 0 || g.food > 100 || g.happy < 0 || g.happy > 100 ||
            g.energy < 0 || g.energy > 100 || g.clean < 0 || g.clean > 100) {
            printf("INVARIANT FAIL at frame %ld\n", f);
            exit(2);
        }
        if (g.level < 1 || g.level > 99 || g.xp < 0 || g.stars420 < 0 || g.coins < 0 ||
            g.care_streak < 0 || g.total_pats < 0) {
            printf("INVARIANT FAIL (range) at frame %ld level=%d xp=%d\n", f, g.level, g.xp);
            exit(2);
        }
        if (g.theme < 0 || g.theme >= THEME_COUNT ||
            g.wear_accessory < ACC_NONE || g.wear_accessory >= ACC_COUNT ||
            g.shop_tab < 0 || g.shop_tab >= SHOP_TAB_COUNT ||
            g.shop_sel < 0 || g.shop_sel >= game_shop_item_count(g.shop_tab) ||
            g.play_pick < 0 || g.play_pick >= MG_MODE_COUNT ||
            g.mg_mode < 0 || g.mg_mode >= MG_MODE_COUNT ||
            g.stats_page < 0 || g.stats_page >= ST_PAGE_COUNT ||
            g.app_count < 0 || g.app_count > APP_SLOTS ||
            g.app_unclaimed < 0 || g.app_unclaimed > APP_UNCLAIMED_MAX ||
            g.app_sel < 0 || g.app_sel >= APP_SLOTS ||
            (g.app_count > 0 && g.app_sel >= g.app_count) ||
            g.last_shorts_id < -1 || g.last_shorts_id >= SHORTS_REVIEW_COUNT ||
            g.shorts_count < 0 || g.shorts_count > 9999 ||
            g.app_msg_t < 0 || g.app_msg_t > 10000 ||
            g.name_mode < NAME_MODE_PRODUCT || g.name_mode > NAME_MODE_OWNER ||
            g.weather < 0 || g.weather >= WTH_COUNT ||
            g.secret_form < 0 || g.secret_form >= SECRET_COUNT ||
            g.mem_cursor < 0 || g.mem_cursor >= MEM_CARDS ||
            g.rps_pick < 0 || g.rps_pick > 2 ||
            g.rps_round < 0 || g.rps_round > RPS_ROUNDS || g.rps_reveal_t < 0 ||
            g.jump_h8 < 0 || g.jump_h8 > 100 * 8) {
            printf("INVARIANT FAIL (v1.3 state) at frame %ld theme=%d wear=%d tab=%d sel=%d h8=%d\n",
                   f, g.theme, g.wear_accessory, g.shop_tab, g.shop_sel, g.jump_h8);
            exit(2);
        }
        {
            int ai, bad_app = 0;
            for (ai = 0; ai < g.app_count && ai < APP_SLOTS; ai++) {
                const AppSlot *a = &g.apps[ai];
                if (a->kind >= APP_KIND_COUNT || a->ver < 1 || a->ver > APP_VER_MAX ||
                    a->stars < 1 || a->stars > 5 || a->downloads < 0 ||
                    a->downloads > APP_DOWNLOADS_MAX || a->earned < 0 || a->earned > APP_EARNED_MAX)
                    bad_app = 1;
            }
            if (bad_app || g.app_total_downloads < 0 || g.app_total_earned < 0) {
                printf("INVARIANT FAIL (v1.4 app) at frame %ld count=%d sel=%d\n", f, g.app_count, g.app_sel);
                exit(2);
            }
        }
        if ((f % 97) == 0) {
            compose(&g);
            renders++;
        }
    }
    printf("fuzz ok: %ld frames, %d renders, final stage=%s state=%d lvl=%d\n",
           frames, renders, game_stage_name(g.stage), (int)g.state, g.level);
}

/* ============================================================ checks */

static void check(int cond, const char *msg)
{
    if (!cond) {
        printf("CHECK FAILED: %s\n", msg);
        exit(3);
    }
    printf("check ok: %s\n", msg);
}

static int rows_pixels(const uint16_t rows[10])
{
    int y, x, n = 0;
    for (y = 0; y < 10; y++)
        for (x = 0; x < 10; x++)
            if (rows[y] & (1u << x)) n++;
    return n;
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
    int ok = (w == PSP_RGB(255, 206, 64));
    printf("  frame[44,240] (gold divider) = 0x%08X (expect %08X) %s\n",
           w, (unsigned)PSP_RGB(255, 206, 64), ok ? "OK" : "FAIL");
    return ok;
}

static void run_johab_checks(void)
{
    int cp, nonzero = 0, with_jong = 0, distinct_probe = 0;
    uint16_t rows[10], prev[10];
    int have_prev = 0;
    static uint16_t probe_fb[SCREEN_W * SCREEN_H];
    int lit = 0, i;

    for (cp = 0xAC00; cp <= 0xD7A3; cp++) {
        if (gfx_kr_compose((uint32_t)cp, rows) == 1 && rows_pixels(rows) >= 6) nonzero++;
        if ((cp - 0xAC00) % 28 != 0 && rows_pixels(rows) >= 10) with_jong++;
        if (((cp - 0xAC00) % 137) == 0) {
            if (!have_prev || memcmp(prev, rows, sizeof rows) != 0) distinct_probe++;
            memcpy(prev, rows, sizeof rows);
            have_prev = 1;
        }
    }
    check(nonzero == 11172, "all 11,172 modern Hangul syllables compose to 10x10 Johab glyphs");
    check(with_jong >= 10000, "syllables with a final consonant render a lower jong mask");
    check(distinct_probe > 70, "neighbouring Hangul syllables compose to distinct glyphs");
    check(gfx_glyph_exists(0xAC00) == 1 && gfx_glyph_exists(0x314C) == 1 &&
          gfx_glyph_exists(0x00B7) == 1 && gfx_glyph_exists('A') == 1,
          "Hangul syllables, ㅌ (U+314C), · (U+00B7) and ASCII all have glyphs");
    check(gfx_glyph_exists(0x2603) == 0, "unsupported code points are reported as missing (no tofu)");
    check(gfx_utf8_count("권팝 안녕하세요") == 8 && gfx_utf8_count("트래버 x 권은우 · 닭가슴살 · 쀍") == 20,
          "UTF-8 code point counting handles mixed Korean/ASCII");
    check(gfx_text_width("가", 1) == 10 && gfx_text_width("가나다", 1) == 32 && gfx_text_width("AB", 1) == 11,
          "Johab glyph advance is 11 px (10 px mask + 1 px gap)");
    memset(probe_fb, 0, sizeof probe_fb);
    gfx_text(probe_fb, 10, 20, "권은우 쿨쿨 깨우기", 0xFFFF, 1);
    for (i = 0; i < SCREEN_W * SCREEN_H; i++) if (probe_fb[i]) lit++;
    check(lit > 200, "gfx_text renders the Korean phrase into real pixels");
}

static void run_v140_checks(void)
{
    Game g, h, m;
    int i;

    /* ---------- 1. PSP pad: title -> egg -> hatch (CROSS/D-pad) ---------- */
    game_init(&g);
    g.rng = 0xC0FFEE11u;
    g.gift_timer = 1000000; g.weather_t = 1000000; g.act_idle_t = 1000000;
    idle(&g, 2);
    compose(&g);                              /* title frame for selftest_frame() */
    check(selftest_frame(), "480x272 compositor gold divider pixel is exact");
    press(&g, GK_A);
    g.gift_timer = 1000000; g.weather_t = 1000000; g.act_idle_t = 1000000;
    g.room_act = ACT_IDLE; g.act_t = 0; g.bubble_t = 0;
    check(g.state == ST_ROOM && g.stage == PET_EGG, "CROSS on title enters the room with an egg");
    {
        int before = g.sound_on;
        press(&g, GK_SELECT);
        check(g.sound_on != before, "SELECT toggles sound (mute)");
        press(&g, GK_SELECT);
        check(g.sound_on == before, "SELECT toggles sound back");
    }
    nav_room(&g, BTN_PET);
    for (i = 0; i < 12 && g.stage == PET_EGG; i++) { press(&g, GK_A); idle(&g, 30); }
    check(g.stage == PET_BABY && (g.ach_mask & (1u << ACH_HATCH)) != 0,
          "D-pad + CROSS taps the egg until it hatches a BABY (first achievement unlocks)");
    g.save_dirty = 0; g.save_request = 0;

    /* ---------- 2. 5-game picker via PSP pad ---------- */
    g.energy = 80; g.happy = 70; g.food = 80; g.clean = 80; g.ach_pop_t = 0;
    room_btn(&g, BTN_PLAY); idle(&g, 1);
    check(g.show_play_picker == 1 && g.play_pick == MG_MODE_CATCH, "PLAY opens the 5-game picker on CATCH!");
    press(&g, GK_RIGHT); check(g.play_pick == MG_MODE_JUMP, "picker RIGHT -> JUMP!");
    press(&g, GK_RIGHT); check(g.play_pick == MG_MODE_MEMORY, "picker RIGHT -> MEMORY!");
    press(&g, GK_DOWN);  check(g.play_pick == MG_MODE_RPS, "picker DOWN -> second row RPS!");
    press(&g, GK_LEFT);  check(g.play_pick == MG_MODE_RHYTHM, "picker LEFT -> RHYTHM!");
    press(&g, GK_UP);    check(g.play_pick == MG_MODE_CATCH, "picker UP -> back to first row (CATCH!)");
    press(&g, GK_B); idle(&g, 1);
    check(g.show_play_picker == 0, "CIRCLE cancels the picker");

    /* ---------- 3. each of the 5 mini-games can be played out with the PSP pad ---------- */
    {
        static const int modes[5] = { MG_MODE_CATCH, MG_MODE_JUMP, MG_MODE_MEMORY, MG_MODE_RHYTHM, MG_MODE_RPS };
        int mi;
        for (mi = 0; mi < 5; mi++) {
            g.energy = 80; g.happy = 70; g.food = 80; g.clean = 80; g.ach_pop_t = 0;
            g.gift_timer = 1000000; g.weather_t = 1000000; g.act_idle_t = 1000000;
            g.room_act = ACT_IDLE; g.act_t = 0;
            room_btn(&g, BTN_PLAY); idle(&g, 1);
            picker_choose(&g, modes[mi]);
            check(g.state == ST_PLAY && g.mg_mode == modes[mi] && g.mg_phase == MG_PHASE_COUNT,
                  "PSP picker starts the selected mini-game");
            idle(&g, MG_COUNT_FRAMES + 2);
            check(g.mg_phase == MG_PHASE_RUN, "countdown enters the run phase");
            mg_play_out(&g);
            check(g.mg_phase == MG_PHASE_RESULT, "PSP pad plays the mini-game to the result screen");
            if (modes[mi] == MG_MODE_RPS) check(g.rps_round == RPS_ROUNDS, "RPS finishes after 5 rounds");
            if (modes[mi] == MG_MODE_MEMORY) check(g.mem_matched == MEM_CARDS / 2, "MEMORY matches all 4 pairs");
            press(&g, GK_B);
            check(g.state == ST_ROOM, "CIRCLE returns to the room from the result screen");
            g.save_request = 0; g.save_dirty = 0;
        }
    }

    /* ---------- 4. stats 4 tabs via D-pad + weather cycle + TRIANGLE save + SQUARE reset ---------- */
    game_init(&g); g.rng = 0x22223333u;
    g.gift_timer = 1000000; g.weather_t = 1000000; g.act_idle_t = 1000000;
    press(&g, GK_A);
    g.gift_timer = 1000000; g.weather_t = 1000000; g.act_idle_t = 1000000;
    g.room_act = ACT_IDLE; g.act_t = 0; g.bubble_t = 0;
    g.stage = PET_KID; g.level = 4; g.xp = 60; g.coins = 100;
    g.food = 80; g.happy = 80; g.energy = 80; g.clean = 90;
    press(&g, GK_START); idle(&g, 2);
    check(g.show_stats == 1 && g.stats_page == 0, "START opens STATS on 상태");
    press(&g, GK_RIGHT); check(g.stats_page == 1, "RIGHT -> 업적");
    press(&g, GK_RIGHT); check(g.stats_page == 2, "RIGHT -> 도감");
    press(&g, GK_RIGHT); check(g.stats_page == 3, "RIGHT -> 앱");
    press(&g, GK_RIGHT); check(g.stats_page == 0, "RIGHT wraps 앱 -> 상태");
    press(&g, GK_LEFT);  check(g.stats_page == 3, "LEFT wraps 상태 -> 앱");
    press(&g, GK_LEFT);  check(g.stats_page == 2, "LEFT -> 도감");
    press(&g, GK_LEFT);  check(g.stats_page == 1, "LEFT -> 업적");
    press(&g, GK_LEFT);  check(g.stats_page == 0, "LEFT -> 상태");
    {
        int w0 = g.weather;
        press(&g, GK_UP); idle(&g, 2);
        check(g.weather != w0 && g.weather_mode == 1, "UP on the 상태 page cycles the weather preview into manual mode");
        for (i = 0; i < WTH_COUNT; i++) { press(&g, GK_DOWN); idle(&g, 1); }
        check((g.weather_seen & 0x1Fu) == 0x1Fu, "cycling through weather records all 5 weather types in the codex");
    }
    check((g.ach_mask & (1u << ACH_WEATHER)) != 0, "observing all 5 weather types unlocks the weather achievement");
    g.save_request = 0; g.save_manual = 0; g.save_toast_t = 0;
    press(&g, GK_Y);
    check(g.save_request == 1 && g.save_manual == 1, "TRIANGLE on 상태 requests a manual SAVE");
    game_save_done(&g, 1, 1); idle(&g, 2);
    check(g.save_toast_t > 0 && g.save_toast_ok == 1 && g.save_request == 0,
          "manual SAVE shows the SAVED! toast and clears the request");
    press(&g, GK_B); idle(&g, 1);
    check(g.show_stats == 0, "CIRCLE closes STATS");

    /* ---------- 5. app gallery via PSP keys: auto income, START jump, claim, update, owner menu ---------- */
    game_init(&g); g.rng = 0x33334444u;
    g.gift_timer = 1000000; g.weather_t = 1000000; g.act_idle_t = 1000000;
    press(&g, GK_A);
    g.gift_timer = 1000000; g.weather_t = 1000000; g.act_idle_t = 1000000;
    g.room_act = ACT_IDLE; g.act_t = 0; g.bubble_t = 0;
    g.stage = PET_KID; g.level = 4; g.xp = 60; g.coins = 100;
    g.food = 80; g.happy = 80; g.energy = 80; g.clean = 90;
    app_set(&g, 0, "트래버OS", APP_KIND_APP, 1, 2, 0, 0);
    app_set(&g, 1, "420앱", APP_KIND_GAME, 1, 2, 0, 0);
    g.app_count = 2; g.app_sel = 0; g.app_unclaimed = 0; g.app_income_t = APP_INCOME_FRAMES;
    g.app_total_downloads = 0; g.app_total_earned = 0; g.save_dirty = 0;
    idle(&g, APP_INCOME_FRAMES - 1);
    check(g.app_unclaimed == 0 && g.app_income_t == 1, "no passive app income before 15 s (900 frames)");
    idle(&g, 1);
    check(g.app_unclaimed == 4 && g.apps[0].downloads == 19 && g.apps[1].downloads == 16 &&
          g.apps[0].earned == 2 && g.apps[1].earned == 2 && g.app_income_t == APP_INCOME_FRAMES,
          "15 s tick adds downloads and unclaimed coins for every owned app");
    g.app_unclaimed = 137; g.coins = 100; g.save_request = 0; g.save_dirty = 0;
    press(&g, GK_START); idle(&g, 2);
    check(g.show_stats == 1 && g.stats_page == 3,
          "START in the room jumps straight to the 앱 tab while unclaimed income is waiting");
    press(&g, GK_START); idle(&g, 2);
    check(g.coins == 237 && g.app_unclaimed == 0 && g.save_request == 1 &&
          strcmp(g.app_msg, "수익 +137 코인!") == 0,
          "START on the 앱 tab claims all unclaimed coins (수익 +137 코인!) and auto-saves");
    game_save_done(&g, 1, 0);
    press(&g, GK_DOWN); idle(&g, 1);
    check(g.app_sel == 1, "DOWN selects the 2nd app");
    g.save_request = 0;
    press(&g, GK_A); idle(&g, 2);
    check(g.coins == 237 - 20 && g.apps[1].ver == 2 && g.apps[1].stars == 3 &&
          g.apps[1].downloads == 16 + 50 && g.save_request == 1 &&
          strstr(g.bubble, "420앱 v1.1 업데이트!") != NULL,
          "CROSS = 업데이트!: costs 20c, bumps v1.0 -> v1.1, stars 3, +50 downloads");
    game_save_done(&g, 1, 0);
    g.app_unclaimed = 0; g.coins = 20; g.save_request = 0;
    press(&g, GK_A); idle(&g, 1);
    check(g.apps[1].ver == 2 && g.coins == 20 && strcmp(g.app_msg, "코인 부족!") == 0,
          "update is denied with 코인 부족! when coins are short");
    /* TRIANGLE on the 앱 tab opens the owner-name menu (no touchscreen) */
    press(&g, GK_Y); idle(&g, 2);
    check(g.show_stats == 0 && g.show_name_menu == 1 && g.name_mode == NAME_MODE_OWNER &&
          strcmp(g.bubble, "앗... 당신은 이름이 뭐였죠?") == 0,
          "TRIANGLE on the 앱 tab opens the owner name menu (앗... 당신은 이름이 뭐였죠?)");
    press(&g, GK_RIGHT); idle(&g, 1);
    check(g.name_focus == 1, "owner menu RIGHT moves to the 권은우 preset");
    press(&g, GK_A); idle(&g, 1);
    check(strcmp(g.name_cur, "권은우") == 0 && g.name_len == 3, "CROSS applies the 권은우 owner preset");
    press(&g, GK_START); idle(&g, 1);
    check(g.show_name_menu == 0 && g.owner_name_set == 1 && g.owner_prompt_pending == 0 &&
          strcmp(g.owner_name, "권은우") == 0 && strcmp(g.bubble, "반가워요, 권은우!") == 0 && g.save_request == 1,
          "START confirms the owner name (반가워요, 권은우!) and auto-saves");
    game_save_done(&g, 1, 0);
    press(&g, GK_START); idle(&g, 2);
    press(&g, GK_RIGHT); press(&g, GK_RIGHT); press(&g, GK_RIGHT); idle(&g, 1);
    check(g.stats_page == 3, "D-pad RIGHT reaches the 앱 tab again");
    press(&g, GK_Y); idle(&g, 2);
    check(g.show_name_menu == 1 && g.name_mode == NAME_MODE_OWNER, "the owner name can be changed again later via TRIANGLE on the 앱 tab");
    press(&g, GK_B); idle(&g, 1);
    check(g.show_name_menu == 0 && g.owner_name_set == 1 && g.owner_prompt_pending == 0,
          "CIRCLE closes the owner menu without asking again");
    press(&g, GK_B); idle(&g, 1);

    /* ---------- 6. product name menu via PSP pad: type TR42, SQUARE backspace, START OK ---------- */
    app_set(&g, 0, "트래버OS", APP_KIND_APP, 1, 2, 0, 0); g.app_count = 1; g.app_sel = 0;
    g.app_unclaimed = 0; g.coins = 200; g.save_request = 0;
    g.stage = PET_PRO; g.pet_anim = 0; g.room_act = ACT_CODING; g.coding_t = ACT_CODING_TOTAL - 1;
    g.act_t = 50; g.act_idle_t = 60000; g.bubble_t = 0; g.ach_pop_t = 0;
    idle(&g, 3);
    check(g.prod_pending == 1 && g.prod_show_t > 0, "coding 100% starts the finished-product showcase");
    idle(&g, 195);
    check(g.show_name_menu == 1 && g.name_mode == NAME_MODE_PRODUCT,
          "after the showcase the product name menu opens automatically");
    name_type_TR42(&g);
    idle(&g, 1);
    check(strcmp(g.name_cur, "TR42") == 0 && g.name_len == 4, "D-pad + CROSS types T R 4 2 on the name keyboard");
    press(&g, GK_X); idle(&g, 1);
    check(strcmp(g.name_cur, "TR4") == 0 && g.name_len == 3, "SQUARE is backspace in the name menu");
    press(&g, GK_A); idle(&g, 1);
    check(strcmp(g.name_cur, "TR42") == 0, "typing 2 again restores TR42");
    {
        int coins_before = g.coins;
        press(&g, GK_START); idle(&g, 2);
        check(g.show_name_menu == 0 && g.product_count == 1 && strcmp(g.product_name, "TR42") == 0 &&
              g.app_count == 2 && strcmp(g.apps[1].name, "TR42") == 0 && g.apps[1].ver == 1 &&
              g.apps[1].stars == 2 && g.coins == coins_before + 42 && g.save_request == 1 &&
              strstr(g.bubble, "TR42 출시!") != NULL,
              "START = 출시!: TR42 joins the app gallery, +42 coins, auto-save");
    }
    game_save_done(&g, 1, 0);

    /* ---------- 7. SHOP via PSP pad: L/R tabs, TRIANGLE/SQUARE costume pages, furniture ---------- */
    g.coins = 500; g.stage = PET_KID; g.level = 4; g.xp = 60;
    g.acc_unlocked = 0; g.wear_accessory = 0; g.theme = THEME_MINT; g.theme_unlocked = (1u << THEME_MINT);
    g.furn_unlocked = 0; g.furn_placed = 0; g.show_stats = 0; g.show_name_menu = 0; g.pet_anim = 0;
    press(&g, GK_L);
    check(g.show_shop == 1 && g.shop_tab == SHOP_TAB_ACC, "L opens the SHOP on the costume tab");
    press(&g, GK_Y);
    check(g.shop_sel == 6, "TRIANGLE jumps the costume tab to page 2 (index 6)");
    press(&g, GK_X);
    check(g.shop_sel == 0, "SQUARE jumps back to costume page 1");
    press(&g, GK_R); check(g.shop_tab == SHOP_TAB_THEME, "R -> theme tab");
    press(&g, GK_R); check(g.shop_tab == SHOP_TAB_FURN, "R -> furniture tab");
    press(&g, GK_R); check(g.shop_tab == SHOP_TAB_TREAT, "R -> treat tab");
    press(&g, GK_L); check(g.shop_tab == SHOP_TAB_FURN, "L -> back to furniture tab");
    {
        int coins0 = g.coins;
        press(&g, GK_A);
        check((g.furn_unlocked & 1u) && (g.furn_placed & 1u) && g.coins == coins0 - PRICE_FURN_BED,
              "CROSS buys the cozy bed (90c) and places it in the attic");
        press(&g, GK_A);
        check(!(g.furn_placed & 1u), "CROSS on placed furniture removes it");
        press(&g, GK_A);
        check((g.furn_placed & 1u) != 0, "CROSS again puts it back");
        game_save_done(&g, 1, 0);
    }
    press(&g, GK_B);
    check(g.show_shop == 0, "CIRCLE closes the SHOP");

    /* ---------- 8. shorts review + hidden evolution + v3 save round-trip ---------- */
    check(g.shorts_count == 0 && g.owner_name_set == 1 && strcmp(g.owner_name, "권은우") == 0,
          "owner name persists after the earlier confirmation");    g.happy = 50; g.room_act = ACT_SHORTS; g.act_t = 3; g.act_idle_t = 60000; g.bubble_t = 0;
    idle(&g, 5);
    {
        int found = 0;
        for (i = 0; i < SHORTS_REVIEW_COUNT; i++)
            if (strcmp(g.bubble, game_shorts_review(i)) == 0) found = 1;
        check(g.room_act == ACT_IDLE && g.shorts_count == 1 && found &&
              (g.shorts_seen_mask & (1u << g.last_shorts_id)) != 0 && g.happy == 51,
              "finishing ACT_SHORTS shows one of the 10 review lines (+1 happy, codex recorded)");
    }
    g.stage = PET_PRO; g.level = 14; g.xp = 280; g.care_streak = 9;
    g.ach_mask = (1u << ACH_COUNT) - 1u; g.evo_book = 1u; g.secret_form = SECRET_NONE;
    idle(&g, 3);
    check(g.secret_form != SECRET_NONE && (g.evo_book & 4u) != 0,
          "PRO + high level + achievements discovers a hidden evolution");

    {
        unsigned char buf[SAVE_V3_SIZE + 8];
        unsigned char saved;
        int n;
        g.coins = 777; g.stage = PET_KID; g.level = 5; g.xp = 88;
        g.food = 71; g.happy = 66; g.energy = 44; g.clean = 90;
        g.theme = THEME_GOLD; g.theme_unlocked |= (1u << THEME_GOLD);
        g.acc_unlocked = (1u << ACC_SANTA) | (1u << ACC_HALO) | (1u << ACC_CROWN);
        g.wear_accessory = ACC_SANTA; g.acc_unlocked |= (1u << ACC_SANTA);
        g.best_jump = 39; g.stars420 = 7;
        g.furn_unlocked = 0x15; g.furn_placed = 0x11;
        g.ach_mask = (1u << ACH_HATCH) | (1u << ACH_KID) | (1u << ACH_COIN_420);
        g.evo_book = 0x3; g.secret_form = SECRET_NONE;
        g.weather = WTH_SNOW; g.weather_mode = 1; g.weather_seen = 0x0D; g.weather_t = 1234;
        g.best_memory = 31; g.best_rhythm = 52; g.best_rps = 44;
        g.memory_count = 2; g.rhythm_count = 3; g.rps_count = 4;
        str_copy(g.product_name, "트래버OS");
        g.product_count = 3;
        memset(g.apps, 0, sizeof g.apps);
        app_set(&g, 0, "트래버OS", APP_KIND_APP, 4, 5, 12345, 678);
        app_set(&g, 1, "420앱", APP_KIND_GAME, 12, 3, 999999, 4321);
        g.app_count = 2; g.app_unclaimed = 321;
        g.app_total_downloads = 55555; g.app_total_earned = 4999;
        g.last_shorts_id = 6; g.shorts_seen_mask = (1u << 6) | (1u << 1); g.shorts_count = 27;
        g.owner_name_set = 1; str_copy(g.owner_name, "권은우");

        n = game_export_save(&g, buf, (int)sizeof(buf));
        check(n == SAVE_V3_SIZE && n == SAVE_FILE_SIZE, "export produces the fixed 336-byte TRVP v3 save");
        check(buf[0] == 'T' && buf[1] == 'R' && buf[2] == 'V' && buf[3] == 'P', "save begins with TRVP magic");
        check(buf[4] == 3 && buf[5] == 0 && buf[6] == (SAVE_V3_SIZE & 0xFF) && buf[7] == (SAVE_V3_SIZE >> 8),
              "save header carries version 3 and byte size 336 (little-endian)");
        check(game_export_save(&g, buf, SAVE_V3_SIZE - 1) == 0, "a too-small export buffer is refused");

        saved = buf[150]; buf[150] ^= 0x5A;
        game_init(&h);
        check(game_import_save(&h, buf, n) == 0, "a corrupted v3 byte is rejected by CRC32");
        buf[150] = saved;
        check(game_import_save(&h, buf, n - 1) == 0 && game_import_save(&h, buf, n + 1) == 0,
              "truncated / oversized v3 saves are rejected");
        buf[4] = 4;
        check(game_import_save(&h, buf, n) == 0, "a future save version (v4) is safely ignored");
        buf[4] = 3;

        game_init(&h); game_set_save_available(&h, 1);
        check(game_import_save(&h, buf, n) == 1, "valid v3 save imports cleanly");
        check(h.state == ST_TITLE && h.save_loaded == 1 && h.save_available == 1,
              "loaded v3 save waits behind a CONTINUE title screen");
        check(h.coins == 777 && h.stage == PET_KID && h.xp == 88 && h.theme == THEME_GOLD &&
              h.wear_accessory == ACC_SANTA && h.best_jump == 39 && h.stars420 == 7,
              "progression, shop, theme and mini-game fields round-trip in v3");
        check(h.furn_unlocked == 0x15 && h.furn_placed == 0x11 &&
              h.ach_mask == ((1u << ACH_HATCH) | (1u << ACH_KID) | (1u << ACH_COIN_420)) &&
              h.evo_book == 0x3 && h.weather == WTH_SNOW && h.weather_mode == 1 && h.weather_t == 1234 &&
              h.best_memory == 31 && h.best_rhythm == 52 && h.best_rps == 44 &&
              h.product_count == 3 && strcmp(h.product_name, "트래버OS") == 0,
              "furniture, achievements, weather, records and product name round-trip in v3");
        check(h.app_count == 2 && strcmp(h.apps[0].name, "트래버OS") == 0 &&
              h.apps[0].kind == APP_KIND_APP && h.apps[0].ver == 4 && h.apps[0].stars == 5 &&
              h.apps[0].downloads == 12345 && h.apps[0].earned == 678 &&
              strcmp(h.apps[1].name, "420앱") == 0 && h.apps[1].ver == 12 && h.apps[1].stars == 3 &&
              h.apps[1].downloads == 999999 && h.apps[1].earned == 4321 &&
              h.app_unclaimed == 321 && h.app_total_downloads == 55555 && h.app_total_earned == 4999,
              "app gallery (8 slots) and unclaimed income round-trip in v3");
        check(h.last_shorts_id == 6 && h.shorts_count == 27 &&
              h.shorts_seen_mask == ((1u << 6) | (1u << 1)) &&
              h.owner_name_set == 1 && strcmp(h.owner_name, "권은우") == 0 && h.owner_prompt_pending == 0,
              "shorts reviews and owner name round-trip in v3 with no prompt on reload");
        press(&h, GK_A);
        check(h.state == ST_ROOM && h.save_loaded == 0 && h.stage == PET_KID && h.coins >= 777 &&
              strcmp(h.bubble, "권은우님, 어서 와!") == 0,
              "CROSS on CONTINUE resumes the saved room and greets the owner by name");
        idle(&h, 2);
        check(h.show_name_menu == 0 && h.owner_prompt_pending == 0,
              "a named v3 save never re-opens the owner name prompt");

        /* ---------- 9. legacy 192-byte v2 save migration -> v3 + owner prompt via PSP pad ---------- */
        {
            unsigned char v2[SAVE_V2_SIZE];
            uint32_t crc;
            int k, n2;
            unsigned char out3[SAVE_V3_SIZE];
            for (k = 0; k < SAVE_V2_SIZE; k++) v2[k] = buf[k];
            v2[4] = SAVE_V2_VERSION; v2[5] = 0; v2[6] = SAVE_V2_SIZE; v2[7] = 0;
            crc = game_crc32(v2 + 12, SAVE_V2_SIZE - 12);
            v2[8] = (unsigned char)(crc & 0xFFu);
            v2[9] = (unsigned char)((crc >> 8) & 0xFFu);
            v2[10] = (unsigned char)((crc >> 16) & 0xFFu);
            v2[11] = (unsigned char)((crc >> 24) & 0xFFu);
            game_init(&m); game_set_save_available(&m, 1);
            check(game_import_save(&m, v2, SAVE_V2_SIZE) == 1,
                  "legacy 192-byte v2 save imports and auto-migrates to v3");
            check(m.save_loaded == 1 && m.coins == 777 && m.stage == PET_KID &&
                  m.product_count == 3 && strcmp(m.product_name, "트래버OS") == 0,
                  "v2 migration keeps progression, shop, theme and last product name");
            check(m.app_count == 1 && strcmp(m.apps[0].name, "트래버OS") == 0 &&
                  m.apps[0].ver == 1 && m.apps[0].stars == 2,
                  "v2 migration auto-registers the last product as gallery slot 0");
            check(m.owner_name_set == 0 && m.owner_prompt_pending == 1, "v2 migration leaves the owner prompt pending");
            n2 = game_export_save(&m, out3, (int)sizeof(out3));
            check(n2 == SAVE_V3_SIZE && out3[4] == 3, "a migrated v2 save is re-exported as TRVP v3");
            press(&m, GK_A); idle(&m, 2);
            check(m.state == ST_ROOM && m.show_name_menu == 1 && m.name_mode == NAME_MODE_OWNER &&
                  strcmp(m.bubble, "앗... 당신은 이름이 뭐였죠?") == 0,
                  "after v2 migration the room says 앗... 당신은 이름이 뭐였죠? and opens the owner name menu");
            press(&m, GK_RIGHT); idle(&m, 1);
            check(m.name_focus == 1, "owner menu RIGHT moves to the 권은우 preset");
            press(&m, GK_A); idle(&m, 1);
            check(strcmp(m.name_cur, "권은우") == 0 && m.name_len == 3, "CROSS applies the 권은우 preset");
            press(&m, GK_START); idle(&m, 1);
            check(m.show_name_menu == 0 && m.owner_name_set == 1 && m.owner_prompt_pending == 0 &&
                  strcmp(m.owner_name, "권은우") == 0 && strcmp(m.bubble, "반가워요, 권은우!") == 0 &&
                  m.save_request == 1,
                  "START confirms the owner name (반가워요, 권은우!) and requests a save");
            game_save_done(&m, 1, 0);
            idle(&m, 4);
            check(m.show_name_menu == 0, "the owner prompt does not re-open after it was answered");
            {
                unsigned char out4[SAVE_V3_SIZE]; Game h2;
                int n4 = game_export_save(&m, out4, (int)sizeof(out4));
                game_init(&h2);
                check(n4 == SAVE_V3_SIZE && game_import_save(&h2, out4, n4) == 1 &&
                      h2.owner_name_set == 1 && strcmp(h2.owner_name, "권은우") == 0 &&
                      h2.owner_prompt_pending == 0 && h2.app_count == 1 &&
                      strcmp(h2.apps[0].name, "트래버OS") == 0,
                      "owner name + migrated gallery round-trip through v3 with no prompt on reload");
            }
            /* CIRCLE on the owner prompt falls back to 주인님 so it never repeats */
            game_init(&m); game_set_save_available(&m, 1);
            game_import_save(&m, v2, SAVE_V2_SIZE);
            press(&m, GK_A); idle(&m, 2);
            check(m.show_name_menu == 1 && m.name_mode == NAME_MODE_OWNER, "a second migrated save opens the owner prompt again");
            press(&m, GK_B); idle(&m, 1);
            check(m.show_name_menu == 0 && m.owner_name_set == 1 && strcmp(m.owner_name, "주인님") == 0 &&
                  m.owner_prompt_pending == 0 && strcmp(m.bubble, "반가워요, 주인님!") == 0,
                  "CIRCLE closes the owner prompt with the default 주인님 name");
        }

        /* ---------- 10. legacy 126-byte v1 save migration -> v3 ---------- */
        {
            unsigned char v1[SAVE_V1_SIZE];
            uint32_t crc;
            int k;
            for (k = 0; k < SAVE_V1_SIZE; k++) v1[k] = buf[k];
            v1[4] = 1; v1[5] = 0; v1[6] = SAVE_V1_SIZE; v1[7] = 0;
            crc = game_crc32(v1 + 12, SAVE_V1_SIZE - 12);
            v1[8] = (unsigned char)(crc & 0xFFu);
            v1[9] = (unsigned char)((crc >> 8) & 0xFFu);
            v1[10] = (unsigned char)((crc >> 16) & 0xFFu);
            v1[11] = (unsigned char)((crc >> 24) & 0xFFu);
            game_init(&m); game_set_save_available(&m, 1);
            check(game_import_save(&m, v1, SAVE_V1_SIZE) == 1,
                  "legacy 126-byte v1 save imports and auto-migrates to v3");
            check(m.save_loaded == 1 && m.coins == 777 && m.stage == PET_KID && m.xp == 88 &&
                  m.theme == THEME_GOLD && m.wear_accessory == ACC_SANTA && m.best_jump == 39,
                  "v1 migration keeps all legacy progression, shop and theme data");
            check(m.furn_unlocked == 0 && m.furn_placed == 0 && m.ach_mask == 0 &&
                  m.app_count == 0 && m.owner_name_set == 0 && m.owner_prompt_pending == 1 &&
                  m.last_shorts_id == -1 && m.shorts_count == 0,
                  "v1 migration initialises every v1.3.0/v1.4.0 field to safe defaults");
            {
                unsigned char out3[SAVE_V3_SIZE];
                int n2 = game_export_save(&m, out3, (int)sizeof(out3));
                check(n2 == SAVE_V3_SIZE && out3[4] == 3, "a migrated v1 save is re-exported as TRVP v3");
            }
            v1[120] ^= 0x33;
            game_init(&m);
            check(game_import_save(&m, v1, SAVE_V1_SIZE) == 0, "a corrupted v1 save is still rejected by CRC32");
        }
    }

    /* ---------- 11. SQUARE RESET EGG x2 wipes progress, gallery and owner ---------- */
    {
        game_init(&g); g.rng = 0x55556666u;
        g.gift_timer = 1000000; g.weather_t = 1000000; g.act_idle_t = 1000000;
        press(&g, GK_A);
        g.gift_timer = 1000000; g.weather_t = 1000000; g.act_idle_t = 1000000;
        g.room_act = ACT_IDLE; g.act_t = 0; g.bubble_t = 0;
        g.stage = PET_KID; g.level = 5; g.xp = 90; g.coins = 300;
        g.food = 80; g.happy = 80; g.energy = 80; g.clean = 90; g.sleeping = 0;
        app_set(&g, 0, "트래버OS", APP_KIND_APP, 3, 4, 500, 60);
        g.app_count = 1; g.app_unclaimed = 0; g.app_total_downloads = 500; g.app_total_earned = 60;
        g.shorts_count = 4; g.last_shorts_id = 2; g.shorts_seen_mask = 0x1F;
        g.owner_name_set = 1; g.owner_prompt_pending = 1;
        str_copy(g.owner_name, "권은우");
        g.furn_unlocked = 0x3F; g.furn_placed = 0x3F;
        g.acc_unlocked = 0x7FEu; g.theme = THEME_GOLD; g.theme_unlocked |= (1u << THEME_GOLD);
        g.ach_mask = (1u << ACH_COUNT) - 1u; g.evo_book = 7; g.secret_form = SECRET_SPACE;
        press(&g, GK_START); idle(&g, 2);
        check(g.show_stats == 1 && g.stats_page == 0, "STATS opens on 상태 when no income is waiting");
        press(&g, GK_X); idle(&g, 1);
        check(g.stats_confirm > 0 && g.show_stats == 1, "SQUARE on 상태 only arms RESET EGG");
        press(&g, GK_X); idle(&g, 2);
        check(g.stage == PET_EGG && g.show_stats == 0 && g.level == 1 && g.xp == 0 &&
              g.coins == 0 && g.acc_unlocked == 0 && g.theme == THEME_MINT &&
              g.furn_unlocked == 0 && g.furn_placed == 0 && g.ach_mask == 0 &&
              g.evo_book == 0 && g.secret_form == SECRET_NONE && g.save_request == 1,
              "second SQUARE press starts a fresh egg and clears coins/shop/furniture/achievements");
        check(g.app_count == 0 && g.app_unclaimed == 0 && g.shorts_count == 0 &&
              g.last_shorts_id == -1 && g.shorts_seen_mask == 0 && g.owner_name_set == 0 &&
              g.owner_prompt_pending == 0,
              "RESET also wipes the app gallery, unclaimed income, shorts reviews and owner name");
        game_save_done(&g, 1, 0);
    }

    /* ---------- 12. render smoke test for every panel ---------- */
    {
        static uint16_t fb_top[SCREEN_W * SCREEN_H], fb_bot[SCREEN_W * SCREEN_H];
        int lit;
        game_init(&g);
        g.state = ST_ROOM; g.stage = PET_KID;
        g.show_stats = 1; g.stats_page = 3; g.app_count = 0;
        compose(&g);
        lit = 0;
        for (i = 0; i < SCREEN_W * SCREEN_H; i++) if (bot_fb[i] != 0) lit++;
        check(lit > 30000, "empty app gallery page renders real pixels");
        app_set(&g, 0, "트래버OS", APP_KIND_APP, 4, 5, 12345, 678);
        app_set(&g, 1, "420앱", APP_KIND_GAME, 12, 3, 999999, 4321);
        g.app_count = 2; g.app_sel = 0; g.app_unclaimed = 137; g.app_msg_t = 30;
        snprintf(g.app_msg, sizeof g.app_msg, "%s", "수익 +137 코인!");
        str_copy(g.owner_name, "권은우"); g.owner_name_set = 1;
        compose(&g);
        lit = 0;
        for (i = 0; i < SCREEN_W * SCREEN_H; i++) if (bot_fb[i] != 0) lit++;
        check(lit > 30000, "populated app gallery + toast renders real pixels");
        (void)fb_top; (void)fb_bot;
    }
}

static void run_checks(void)
{
    check(selftest_channels(), "PSP_RGB packs 0xAABBGGRR (memory bytes R,G,B,A), no channel swap");
    run_johab_checks();
    run_v140_checks();
    printf("RESULT: ALL CHECKS PASSED\n");
}

int main(int argc, char **argv)
{
    if (argc >= 2 && strcmp(argv[1], "shots") == 0) {
        if (argc >= 3) out_dir = argv[2];
        run_shots();
        return 0;
    }
    if (argc >= 2 && strcmp(argv[1], "fuzz") == 0) {
        long frames = argc >= 3 ? atol(argv[2]) : 30000;
        run_fuzz(frames, 0xDEADBEEFu);
        return 0;
    }
    if (argc >= 2 && strcmp(argv[1], "checks") == 0) {
        run_checks();
        return 0;
    }
    printf("usage: %s shots [dir] | checks | fuzz [frames]\n", argv[0]);
    return 1;
}
