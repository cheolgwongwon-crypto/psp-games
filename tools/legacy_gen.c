/*
 * tools/legacy_gen.c - generate authentic legacy TREVOR PET DS saves from the
 * real v1.1.0 (126-byte TRVP v1) and v1.3.0 (192-byte TRVP v2) game sources,
 * compiled by tools/cross_save_test.sh straight out of the trevor-pet-ds git
 * history, to prove the PSP loader migrates them to v3.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"

int main(int argc, char **argv)
{
    Game g;
    unsigned char buf[512];
    int n;
    FILE *f;
    if (argc < 2) { fprintf(stderr, "usage: %s <out.sav>\n", argv[0]); return 2; }
    game_init(&g);
    g.rng = 0x13579BDFu;
    g.stage = PET_PRO;
    g.accessory = ACC_CROWN;
    g.wear_accessory = ACC_SANTA;
    g.theme = THEME_GOLD;
    g.theme_unlocked = (1u << THEME_MINT) | (1u << THEME_GOLD);
    g.acc_unlocked = (1u << ACC_SANTA) | (1u << ACC_CROWN);
    g.level = 12;
    g.xp = 240;
    g.food = 88;
    g.happy = 86;
    g.energy = 80;
    g.clean = 92;
    g.care_streak = 16;
    g.total_pats = 31;
    g.play_count = 6;
    g.best_score = 44;
    g.best_jump = 39;
    g.coins = 420;
    g.stars420 = 5;
    g.age_frames = 5200;
#ifdef LEGACY_V130
    g.furn_unlocked = 0x3F;
    g.furn_placed = 0x15;
    g.ach_mask = (1u << 0) | (1u << 1) | (1u << 2);
    g.evo_book = 1;
    g.secret_form = SECRET_KING;
    g.weather = WTH_SNOW;
    g.weather_mode = 1;
    g.weather_t = 1234;
    g.weather_seen = 0x0F;
    g.best_memory = 31;
    g.best_rhythm = 52;
    g.best_rps = 44;
    g.memory_count = 2;
    g.rhythm_count = 3;
    g.rps_count = 4;
    g.product_count = 3;
    snprintf(g.product_name, sizeof g.product_name, "%s", "트래버OS");
#endif
    n = game_export_save(&g, buf, (int)sizeof buf);
    if (n <= 0) { fprintf(stderr, "export failed\n"); return 1; }
    f = fopen(argv[1], "wb");
    if (!f) { perror(argv[1]); return 2; }
    if (fwrite(buf, 1, (size_t)n, f) != (size_t)n) { perror(argv[1]); fclose(f); return 2; }
    fclose(f);
    printf("legacy_gen wrote %s: %d bytes, TRVP v%d\n", argv[1], n, (int)buf[4]);
    return 0;
}
