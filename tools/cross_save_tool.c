/*
 * tools/cross_save_tool.c - DSi <-> PSP/PPSSPP cross-save byte test tool
 *
 * Compiled twice: once against ../trevor-pet-ds/source (DS v1.4.0 core) and
 * once against ../trevor-pet-psp/source (PSP v1.4.0 core).  The same source
 * produces the exact same deterministic TRVP v3 (336-byte) save and the same
 * field dump either way, proving the save format is byte-for-byte identical.
 *
 *   cross_save_tool gen    <out.sav>          build the rich test state -> v3 file
 *   cross_save_tool dump   <in.sav>           import (v1/v2/v3) + print every field
 *   cross_save_tool resave <in.sav> <out.sav> import then export as v3
 *   cross_save_tool advance <in.sav> <out.sav> import, press CROSS on CONTINUE,
 *                                              run 1 room frame, export as v3
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"

static void app_set(Game *g, int i, const char *name, int kind, int ver, int stars, int dl, int earned)
{
    AppSlot *a = &g->apps[i];
    memset(a, 0, sizeof *a);
    snprintf(a->name, sizeof a->name, "%s", name);
    a->kind = (uint8_t)kind;
    a->ver = (uint8_t)ver;
    a->stars = (uint8_t)stars;
    a->downloads = dl;
    a->earned = earned;
}

/* one deterministic "everything filled" save: 우주 트래버, 8 apps, shorts,
 * owner 권은우, furniture, costumes, weather, achievements, records */
static void build_rich(Game *g)
{
    game_init(g);
    g->rng = 0x1234ABCDu;
    g->stage = PET_PRO;
    g->accessory = ACC_CROWN;
    g->wear_accessory = ACC_HALO;
    g->acc_unlocked = (1u << ACC_CROWN) | (1u << ACC_SANTA) | (1u << ACC_HALO) | (1u << ACC_WIZHAT);
    g->theme = THEME_GOLD;
    g->theme_unlocked = (1u << THEME_MINT) | (1u << THEME_GOLD) | (1u << THEME_NIGHT);
    g->sound_on = 1;
    g->sleeping = 0;
    g->hatch_crack = 3;
    g->snack_kind = 2;
    g->level = 16;
    g->xp = 300;
    g->food = 86;
    g->happy = 88;
    g->energy = 80;
    g->clean = 90;
    g->hatch_t = 1200;
    g->age_frames = 5200;
    g->care_streak = 12;
    g->total_pats = 31;
    g->play_count = 7;
    g->best_score = 44;
    g->best_jump = 39;
    g->jump_count = 5;
    g->coins = 913;
    g->stars420 = 8;
    g->total_feeds = 20;
    g->total_cleans = 15;
    g->mess = 1;
    g->dec_food = 11;
    g->dec_happy = 12;
    g->dec_energy = 13;
    g->dec_clean = 14;
    g->enc_sleep = 2;
    g->furn_unlocked = 0x3F;
    g->furn_placed = 0x15;
    g->ach_mask = (1u << ACH_COUNT) - 1u;
    g->evo_book = 7;
    g->weather_seen = 0x1F;
    g->best_memory = 31;
    g->best_rhythm = 52;
    g->best_rps = 44;
    g->memory_count = 2;
    g->rhythm_count = 3;
    g->rps_count = 4;
    g->weather = WTH_SNOW;
    g->weather_mode = 1;
    g->weather_t = 1234;
    g->secret_form = SECRET_SPACE;          /* 우주 트래버 */
    snprintf(g->product_name, sizeof g->product_name, "%s", "트래버OS");
    g->product_count = 6;

    app_set(g, 0, "트래버OS", APP_KIND_APP, 4, 5, 12840, 678);
    app_set(g, 1, "420앱", APP_KIND_GAME, 12, 4, 99999, 4321);
    app_set(g, 2, "민트게임", APP_KIND_ROBOT, 2, 3, 320, 84);
    app_set(g, 3, "버그킬러", APP_KIND_TOOL, 1, 2, 45, 12);
    app_set(g, 4, "권은우앱", APP_KIND_APP, 7, 5, 123456, 7000);
    app_set(g, 5, "권팝", APP_KIND_ROBOT, 9, 1, 999999, 999999);
    app_set(g, 6, "대표님42", APP_KIND_GAME, 3, 2, 777, 55);
    app_set(g, 7, "주인님TV", APP_KIND_TOOL, 5, 4, 4321, 222);
    g->app_count = APP_SLOTS;
    g->app_sel = 0;
    g->app_unclaimed = 321;
    g->app_total_downloads = 55555;
    g->app_total_earned = 4999;

    g->last_shorts_id = 6;
    g->shorts_seen_mask = (1u << 6) | (1u << 1) | (1u << 9);
    g->shorts_count = 27;

    snprintf(g->owner_name, sizeof g->owner_name, "%s", "권은우");
    g->owner_name_set = 1;
    g->owner_prompt_pending = 0;
    g->save_available = 1;
}

static void dump_game(const Game *g, int in_len)
{
    int i;
    printf("input_bytes=%d\n", in_len);
    printf("stage=%d accessory=%d wear=%d theme=%d sound=%d sleeping=%d crack=%d snack=%d\n",
           g->stage, g->accessory, g->wear_accessory, g->theme, g->sound_on, g->sleeping,
           g->hatch_crack, g->snack_kind);
    printf("level=%d xp=%d food=%d happy=%d energy=%d clean=%d hatch_t=%d age=%d care=%d pats=%d "
           "play=%d best_score=%d best_jump=%d jump_count=%d coins=%d stars420=%d feeds=%d cleans=%d mess=%d\n",
           g->level, g->xp, g->food, g->happy, g->energy, g->clean, g->hatch_t, g->age_frames,
           g->care_streak, g->total_pats, g->play_count, g->best_score, g->best_jump, g->jump_count,
           g->coins, g->stars420, g->total_feeds, g->total_cleans, g->mess);
    printf("dec_food=%d dec_happy=%d dec_energy=%d dec_clean=%d enc_sleep=%d rng=%08X\n",
           g->dec_food, g->dec_happy, g->dec_energy, g->dec_clean, g->enc_sleep, g->rng);
    printf("acc_unlocked=%08X theme_unlocked=%08X furn_unlocked=%08X furn_placed=%08X ach_mask=%08X evo_book=%u\n",
           g->acc_unlocked, g->theme_unlocked, g->furn_unlocked, g->furn_placed, g->ach_mask, g->evo_book);
    printf("weather=%d weather_mode=%d weather_t=%d weather_seen=%08X secret_form=%d\n",
           g->weather, g->weather_mode, g->weather_t, g->weather_seen, g->secret_form);
    printf("best_memory=%d best_rhythm=%d best_rps=%d memory_count=%d rhythm_count=%d rps_count=%d\n",
           g->best_memory, g->best_rhythm, g->best_rps, g->memory_count, g->rhythm_count, g->rps_count);
    printf("product_count=%d product_name=[%s]\n", g->product_count, g->product_name);
    printf("app_count=%d app_unclaimed=%d app_total_downloads=%d app_total_earned=%d\n",
           g->app_count, g->app_unclaimed, g->app_total_downloads, g->app_total_earned);
    for (i = 0; i < g->app_count && i < APP_SLOTS; i++) {
        const AppSlot *a = &g->apps[i];
        printf("app[%d]=[%s] kind=%u ver=%u stars=%u dl=%d earned=%d\n",
               i, a->name, (unsigned)a->kind, (unsigned)a->ver, (unsigned)a->stars, a->downloads, a->earned);
    }
    printf("last_shorts_id=%d shorts_seen_mask=%u shorts_count=%d\n",
           g->last_shorts_id, g->shorts_seen_mask, g->shorts_count);
    printf("owner_name=[%s] owner_name_set=%d owner_prompt_pending=%d\n",
           g->owner_name, g->owner_name_set, g->owner_prompt_pending);
    printf("state=%d save_loaded=%d save_available=%d\n",
           (int)g->state, g->save_loaded, g->save_available);
}

static unsigned char *read_all(const char *path, int *out_len)
{
    FILE *f = fopen(path, "rb");
    unsigned char *buf;
    long n;
    if (!f) { perror(path); exit(2); }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = (unsigned char *)malloc((size_t)n + 1);
    if (!buf) { fclose(f); exit(2); }
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) { fclose(f); exit(2); }
    fclose(f);
    *out_len = (int)n;
    return buf;
}

static void write_all(const char *path, const void *buf, int n)
{
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(2); }
    if (fwrite(buf, 1, (size_t)n, f) != (size_t)n) { perror(path); exit(2); }
    fclose(f);
}

int main(int argc, char **argv)
{
    if (argc >= 3 && strcmp(argv[1], "gen") == 0) {
        Game g;
        unsigned char buf[SAVE_V3_SIZE];
        int n;
        build_rich(&g);
        n = game_export_save(&g, buf, (int)sizeof buf);
        if (n != SAVE_V3_SIZE) { fprintf(stderr, "gen failed: %d\n", n); return 1; }
        write_all(argv[2], buf, n);
        printf("gen %s: %d bytes, TRVP v%d, crc32=%02X%02X%02X%02X\n", argv[2], n, (int)buf[4],
               buf[11], buf[10], buf[9], buf[8]);
        return 0;
    }
    if (argc >= 3 && strcmp(argv[1], "dump") == 0) {
        int len = 0, ok;
        unsigned char *buf = read_all(argv[2], &len);
        Game g;
        game_init(&g);
        game_set_save_available(&g, 1);
        ok = game_import_save(&g, buf, len);
        printf("import_ok=%d\n", ok);
        if (ok) dump_game(&g, len);
        free(buf);
        return ok ? 0 : 3;
    }
    if (argc >= 4 && strcmp(argv[1], "resave") == 0) {
        int len = 0, ok, n;
        unsigned char *buf = read_all(argv[2], &len);
        unsigned char out[SAVE_V3_SIZE];
        Game g;
        game_init(&g);
        game_set_save_available(&g, 1);
        ok = game_import_save(&g, buf, len);
        if (!ok) { fprintf(stderr, "import failed (%d bytes)\n", len); free(buf); return 3; }
        n = game_export_save(&g, out, (int)sizeof out);
        if (n != SAVE_V3_SIZE) { fprintf(stderr, "export failed: %d\n", n); free(buf); return 4; }
        write_all(argv[3], out, n);
        printf("resave %s -> %s: %d bytes, TRVP v%d\n", argv[2], argv[3], n, (int)out[4]);
        free(buf);
        return 0;
    }
    if (argc >= 4 && strcmp(argv[1], "advance") == 0) {
        int len = 0, ok, n;
        unsigned char *buf = read_all(argv[2], &len);
        unsigned char out[SAVE_V3_SIZE];
        Game g;
        GameInput in;
        game_init(&g);
        game_set_save_available(&g, 1);
        ok = game_import_save(&g, buf, len);
        free(buf);
        if (!ok) { fprintf(stderr, "import failed\n"); return 3; }
        memset(&in, 0, sizeof in);
        in.keys_down = GK_A; in.keys_held = GK_A;
        game_update(&g, &in);
        memset(&in, 0, sizeof in);
        game_update(&g, &in);
        g.sfx_n = 0;
        n = game_export_save(&g, out, (int)sizeof out);
        if (n != SAVE_V3_SIZE) { fprintf(stderr, "export failed: %d\n", n); return 4; }
        write_all(argv[3], out, n);
        printf("advance %s -> %s: %d bytes, TRVP v%d\n", argv[2], argv[3], n, (int)out[4]);
        return 0;
    }
    fprintf(stderr, "usage: %s gen <out.sav> | dump <in.sav> | resave <in.sav> <out.sav> | advance <in.sav> <out.sav>\n", argv[0]);
    return 2;
}
