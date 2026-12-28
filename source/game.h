/*
 * game.h - TREVOR PET DS game state, logic and screen renderers (hardware-free)
 *
 * Everything in game.c / gfx.c is plain C with no libnds dependency, so the
 * exact same files are compiled into the NDS ROM and into the host preview
 * harness (tools/preview.c).
 */
#ifndef TREVOR_GAME_H
#define TREVOR_GAME_H

#include <stdint.h>
#include "gfx.h"

/* key bits - identical layout to the NDS keypad register / libnds KEY_* */
#define GK_A      0x0001
#define GK_B      0x0002
#define GK_SELECT 0x0004
#define GK_START  0x0008
#define GK_RIGHT  0x0010
#define GK_LEFT   0x0020
#define GK_UP     0x0040
#define GK_DOWN   0x0080
#define GK_R      0x0100
#define GK_L      0x0200
#define GK_X      0x0400
#define GK_Y      0x0800

/* sound effects queued by the game for the platform layer */
typedef enum {
    SFX_NONE = 0,
    SFX_MOVE,     /* cursor move */
    SFX_CLICK,    /* button confirm */
    SFX_DENY,     /* can't do that right now */
    SFX_FEED,     /* nom nom */
    SFX_PET,      /* pat / happy chirp */
    SFX_CLEAN,    /* broom sweep */
    SFX_SLEEP,    /* lullaby down */
    SFX_WAKE,     /* good morning up */
    SFX_HATCH,    /* egg crack + pop */
    SFX_EVOLVE,   /* evolution fanfare */
    SFX_LEVELUP,  /* level up arpeggio */
    SFX_CATCH,    /* mini-game heart catch */
    SFX_COIN,     /* coin / star / 420 ding */
    SFX_HIT,      /* bonk (raincloud / bug) */
    SFX_RESULT,   /* mini-game result jingle */
    SFX_GAMEON,   /* GO! */
    SFX_JUMP,     /* one-button hop */
    SFX_BUY,      /* shop purchase / equip */
    SFX_SAVE,     /* save confirmation */
    SFX_GIFT,     /* gift box pop */
    SFX_MUTE_ON,
    /* v1.3.0 sound effects */
    SFX_FLIP,     /* memory card flip */
    SFX_MATCH,    /* memory pair matched */
    SFX_PERFECT,  /* rhythm perfect hit */
    SFX_GOOD,     /* rhythm good hit */
    SFX_MISS,     /* rhythm miss */
    SFX_WIN,      /* rock-paper-scissors win */
    SFX_LOSE,     /* rock-paper-scissors lose */
    SFX_WEATHER,  /* weather preview change */
    SFX_ACH,      /* achievement unlocked */
    SFX_FEVER     /* 420 fever */
} SfxId;

typedef enum { ST_TITLE = 0, ST_ROOM, ST_PLAY } GameState;
typedef enum { PET_EGG = 0, PET_BABY, PET_KID, PET_PRO } PetStage;

/* v1.3.0: 10 purchasable costumes + 기본 (first 5 keep v1.1/v1.2 ids) */
typedef enum {
    ACC_NONE = 0,
    ACC_HEADPHONES, ACC_CROWN, ACC_SHADES, ACC_SANTA,
    ACC_CATEARS, ACC_WIZHAT, ACC_RIBBON, ACC_SPACEHELM, ACC_CHEFHAT, ACC_HALO,
    ACC_COUNT
} Accessory;

/* hidden evolutions (PRO branches discovered under special conditions) */
typedef enum {
    SECRET_NONE = 0, SECRET_KING, SECRET_CYBER, SECRET_SPACE, SECRET_COUNT
} SecretForm;

typedef enum { THEME_MINT = 0, THEME_BERRY, THEME_NIGHT, THEME_GOLD, THEME_COUNT } Theme;
typedef enum { SHOP_TAB_ACC = 0, SHOP_TAB_THEME, SHOP_TAB_FURN, SHOP_TAB_TREAT, SHOP_TAB_COUNT } ShopTab;
typedef enum {
    MOOD_EGG = 0, MOOD_HAPPY, MOOD_OKAY, MOOD_HUNGRY, MOOD_DIRTY,
    MOOD_BORED, MOOD_TIRED, MOOD_SLEEPING
} Mood;

/* v1.3.0 attic furniture */
enum { FURN_BED = 0, FURN_TV, FURN_PLANT, FURN_CONSOLE, FURN_AQUARIUM, FURN_NEON, FURN_COUNT };

/* v1.3.0 weather seen through the attic window */
enum { WTH_CLEAR = 0, WTH_RAIN, WTH_SNOW, WTH_SUNSET, WTH_RAINBOW, WTH_COUNT };

/* v1.3.0 achievements (bit order = merge bit in ach_mask) */
typedef enum {
    ACH_HATCH = 0, ACH_KID, ACH_PRO, ACH_SECRET, ACH_FIRST_GAME, ACH_HIGH_SCORE,
    ACH_COIN_420, ACH_FURN_COLLECTOR, ACH_FASHION, ACH_WEATHER, ACH_CARE_STREAK, ACH_STAR_420,
    ACH_COUNT
} Achievement;

/* room action buttons (3x2 grid on the bottom screen) */
enum { BTN_FEED = 0, BTN_PLAY, BTN_CLEAN, BTN_SLEEP, BTN_PET, BTN_STATS, BTN_COUNT };

/* touch layout (bottom screen, 256x192) */
#define BTN_W   80
#define BTN_H   64
#define BTN_X0  4
#define BTN_Y0  58
#define BTN_GAP 4

/* top-bar touch zones on the bottom screen */
#define SPK_X   233
#define SPK_Y   2
#define SPK_W   21
#define SPK_H   18

/* stats popup buttons (bottom screen) */
#define ST_SAVE_X    8
#define ST_SAVE_Y   160
#define ST_SAVE_W    78
#define ST_SAVE_H    26
#define ST_CLOSE_X  90
#define ST_CLOSE_Y  160
#define ST_CLOSE_W  78
#define ST_CLOSE_H  26
#define ST_RESET_X  172
#define ST_RESET_Y  160
#define ST_RESET_W  78
#define ST_RESET_H   26
#define ST_SHOP_X   196
#define ST_SHOP_Y    26
#define ST_SHOP_W    50
#define ST_SHOP_H    15

/* v1.4.0 stats tabs: 상태 / 업적 / 도감 / 앱 (4 tabs, 26 px each fits 2-syllable labels) */
#define ST_PAGE_COUNT 4
#define ST_TAB_X    132
#define ST_TAB_Y     27
#define ST_TAB_W     26
#define ST_TAB_H     15
#define ST_TAB_GAP    2

/* v1.4.0 apps page touch layout (stats panel page 3) */
#define APP_ROW_X     8
#define APP_ROW_W   240
#define APP_ROW_Y0   63
#define APP_ROW_H    29
#define APP_ROW_GAP   2
#define APP_ROWS_PAGE 3
/* on the apps page the bottom 3 slots become 수령! / 닫기 / 업데이트 */
#define APP_CLAIM_X  ST_SAVE_X
#define APP_CLAIM_Y  ST_SAVE_Y
#define APP_CLAIM_W  ST_SAVE_W
#define APP_CLAIM_H  ST_SAVE_H
#define APP_UPDATE_X ST_RESET_X
#define APP_UPDATE_Y ST_RESET_Y
#define APP_UPDATE_W ST_RESET_W
#define APP_UPDATE_H ST_RESET_H
/* owner name field on the apps summary line (tap to open the owner name menu) */
#define APP_OWNER_X  100
#define APP_OWNER_Y   45
#define APP_OWNER_W   74
#define APP_OWNER_H   14
/* weather row tap zone on the status page (cycle preview) */
#define ST_WTH_X    128
#define ST_WTH_Y     69
#define ST_WTH_W    118
#define ST_WTH_H     13

/* shop panel touch zones (bottom screen) */
#define SHOP_CLOSE_X 196
#define SHOP_CLOSE_Y  26
#define SHOP_CLOSE_W  50
#define SHOP_CLOSE_H  15
#define SHOP_TAB_X     4
#define SHOP_TAB_Y    45
#define SHOP_TAB_W    59
#define SHOP_TAB_H    18
#define SHOP_TAB_GAP   4
#define SHOP_ACT_X  124
#define SHOP_ACT_Y  157
#define SHOP_ACT_W  124
#define SHOP_ACT_H   28
#define SHOP_CARD_X0 8
#define SHOP_CARD_CW 116
#define SHOP_CARD_GAP 6
/* v1.3.0 accessory paging (2 cols x 3 rows = 6 cards per page) */
#define SHOP_ACC_PAGE 6
#define SHOP_ACC_COUNT 11
#define SHOP_FURN_COUNT 6
#define SHOP_PREV_X   8
#define SHOP_PREV_Y 168
#define SHOP_PREV_W  34
#define SHOP_PREV_H  18
#define SHOP_NEXT_X  74
#define SHOP_NEXT_Y 168
#define SHOP_NEXT_W  34
#define SHOP_NEXT_H  18

/* mini-game picker touch zones (bottom screen, 3x2 grid for 5 games) */
#define PP_CARD_W    78
#define PP_CARD_H    44
#define PP_X0         7
#define PP_Y0        68
#define PP_GAP_X      4
#define PP_GAP_Y      4
#define PP_CANCEL_X  70
#define PP_CANCEL_Y 164
#define PP_CANCEL_W 116
#define PP_CANCEL_H  20

/* floating GIFT! badge on the bottom top-bar */
#define GIFT_BADGE_X 145
#define GIFT_BADGE_Y   2
#define GIFT_BADGE_W  50
#define GIFT_BADGE_H  18

/* mini-game modes */
enum { MG_MODE_CATCH = 0, MG_MODE_JUMP, MG_MODE_MEMORY, MG_MODE_RHYTHM, MG_MODE_RPS, MG_MODE_COUNT };

/* JUMP! runner constants */
#define JUMP_PET_X    54
#define JUMP_GRAVITY   4      /* 1/8 px per frame^2 */
#define JUMP_VEL       68     /* 1/8 px per frame (up) */
#define JUMP_VEL2      58

/* MEMORY! card grid (2 rows x 4 columns on the top screen) */
#define MEM_COLS 4
#define MEM_ROWS 2
#define MEM_CARDS 8
#define MEM_CARD_W 48
#define MEM_CARD_H 56
#define MEM_GAP_X 8
#define MEM_GAP_Y 10
#define MEM_X0 20
#define MEM_Y0 44
#define MEM_FRAMES (45 * 60)

/* RHYTHM TAP! single-lane timing game */
#define RHY_NOTES 16
#define RHY_JUDGE_Y 142
#define RHY_LANE_X 108
#define RHY_LANE_W 40
#define RHY_NOTE_W 34
#define RHY_NOTE_H 14
#define RHY_BEAT 24
#define RHY_FEVER_COMBO 10
#define RHY_TAP_X 14
#define RHY_TAP_Y 84
#define RHY_TAP_W 228
#define RHY_TAP_H 74

/* ROCK-PAPER-SCISSORS! best-of-five */
#define RPS_ROUNDS 5
#define RPS_BTN_W 76
#define RPS_BTN_H 52
#define RPS_BTN_X0 8
#define RPS_BTN_Y 104
#define RPS_BTN_GAP 6
#define RPS_REVEAL_FRAMES 44

/* v1.3.0 autonomous attic activities (코딩 / TV / 쇼츠 / 게임) */
enum { ACT_IDLE = 0, ACT_CODING, ACT_TV, ACT_SHORTS, ACT_GAME, ACT_COUNT };
#define ACT_CODING_TOTAL 600       /* accumulated coding frames until 100% */
#define ACT_IDLE_MIN     110
#define ACT_IDLE_MAX     260

/* v1.4.0 app gallery & passive income */
#define APP_SLOTS        8
#define APP_NAME_MAX     NAME_MAX_LEN
#define APP_VER_MAX     99
#define APP_DOWNLOADS_MAX 999999
#define APP_EARNED_MAX  999999
#define APP_UNCLAIMED_MAX 9999
#define APP_TOTAL_MAX   99999999
#define APP_INCOME_FRAMES 900          /* 15 s at 60 Hz while awake in the attic */
#define APP_UP_COST_BASE 20
#define APP_UP_COST_STEP 12
enum { APP_KIND_ROBOT = 0, APP_KIND_APP, APP_KIND_GAME, APP_KIND_TOOL, APP_KIND_COUNT };

/* v1.4.0 shorts review lines (spoken when ACT_SHORTS ends) */
#define SHORTS_REVIEW_COUNT 10
#define SHORTS_COUNT_MAX   9999

/* finished-product naming menu (bottom screen) */
#define NAME_MAX_LEN      5
#define NAME_PRESET_COUNT 4
#define NAME_SYM_COUNT   57          /* 6-bit symbol table size (was 48) */
#define NAME_MODE_PRODUCT 0
#define NAME_MODE_OWNER   1
#define NAME_BOX_X   8
#define NAME_BOX_Y  26
#define NAME_BOX_W 240
#define NAME_BOX_H  22
#define NAME_PRESET_X0 6
#define NAME_PRESET_Y 53
#define NAME_PRESET_W 58
#define NAME_PRESET_H 22
#define NAME_PRESET_GAP 4
#define NAME_KEY_X0  9
#define NAME_KEY_Y0 82
#define NAME_KEY_W  22
#define NAME_KEY_H  17
#define NAME_KEY_DY 19
#define NAME_KEY_STEP 24

/* save file format: "TRVP" v3 (336 bytes) with v1 (126 bytes) and v2 (192
 * bytes) auto-migration.  All three share the v1 payload layout at bytes
 * 16..125, v2 keeps its block at 126..191, v3 appends its block at
 * 192..335; CRC32 covers bytes 12..size-1 (header) so older saves import
 * and upgrade in place without losing anything. */
#define SAVE_FILE_NAME "trevor_pet.sav"
#define SAVE_TMP_NAME  "trevor_pet.tmp"
#define SAVE_VERSION   3
#define SAVE_V1_VERSION 1
#define SAVE_V2_VERSION 2
#define SAVE_V1_SIZE   126
#define SAVE_V2_SIZE   192
#define SAVE_V3_SIZE   336
#define SAVE_FILE_SIZE SAVE_V3_SIZE
/* v3 block byte offsets (see game.c export/import) */
#define SAVE_V3_OFF       192
#define SAVE_V3_NAMES     192   /* 8 x u32 packed 5-symbol app names */
#define SAVE_V3_DOWNLOADS 224   /* 8 x u32 */
#define SAVE_V3_EARNED    256   /* 8 x u32 */
#define SAVE_V3_META     288   /* 8 x u16: kind(2) | ver(7)<<2 | stars(3)<<9 */
#define SAVE_V3_UNCLAIMED 304  /* u32 */
#define SAVE_V3_TOTALDL  308   /* u32 */
#define SAVE_V3_TOTALEARN 312  /* u32 */
#define SAVE_V3_SHORTS_COUNT 316 /* u16 */
#define SAVE_V3_SHORTS_LAST  318 /* u8, 0xFF = none */
#define SAVE_V3_SHORTS_MASK  320 /* u16 */
#define SAVE_V3_OWNER      322 /* u32 packed owner name */
#define SAVE_V3_OWNER_SET  326 /* u8 0/1 */

/* shop prices (coins) */
#define PRICE_ACC_CROWN   80
#define PRICE_ACC_SHADES 100
#define PRICE_ACC_PHONES  60
#define PRICE_ACC_SANTA  120
#define PRICE_ACC_CATEARS 70
#define PRICE_ACC_WIZHAT 150
#define PRICE_ACC_RIBBON 60
#define PRICE_ACC_SPACEHELM 180
#define PRICE_ACC_CHEFHAT 90
#define PRICE_ACC_HALO   140
#define PRICE_THEME_BERRY 70
#define PRICE_THEME_NIGHT 90
#define PRICE_THEME_GOLD 140
#define PRICE_FURN_BED    90
#define PRICE_FURN_TV    130
#define PRICE_FURN_PLANT  50
#define PRICE_FURN_CONSOLE 110
#define PRICE_FURN_AQUARIUM 80
#define PRICE_FURN_NEON  160
#define PRICE_TREAT_CAKE  10
#define PRICE_TREAT_GOLD  42

/* mini-game constants */
#define MG_ITEMS        14
#define MG_COUNT_FRAMES 180
#define MG_RUN_FRAMES   1200     /* 20 seconds at 60 fps */
#define MG_PET_MINX     16
#define MG_PET_MAXX     240
#define MG_CATCH_Y      152      /* item y where it reaches Trevor */
#define MG_FLOOR_Y      174      /* top-screen floor line in the mini-game */

/* mini-game touch buttons on the result screen */
#define MG_AGAIN_X 14
#define MG_AGAIN_Y 122
#define MG_AGAIN_W 108
#define MG_AGAIN_H 42
#define MG_DONE_X  134
#define MG_DONE_Y  122
#define MG_DONE_W  108
#define MG_DONE_H  42

enum { ITEM_NONE = 0, ITEM_HEART, ITEM_STAR, ITEM_420, ITEM_CLOUD, ITEM_BUG };
enum { MG_PHASE_COUNT = 0, MG_PHASE_RUN, MG_PHASE_RESULT };

/* pet animation kinds */
enum { ANIM_NONE = 0, ANIM_EAT, ANIM_PET, ANIM_CLEAN, ANIM_EVOLVE };

/* particle kinds */
enum { PT_NONE = 0, PT_HEART, PT_SPARK, PT_ZZZ, PT_STAR, PT_CRUMB, PT_SHELL };

#define MAX_PARTICLES 48

typedef struct {
    uint16_t keys_down;
    uint16_t keys_held;
    int touch;         /* 1 while the touchscreen is pressed */
    int touch_down;    /* 1 on the frame the press began */
    int tx, ty;        /* touch position in screen pixels */
} GameInput;

typedef struct {
    int16_t x, y;      /* top-screen pixels */
    int16_t vx, vy;    /* pixels per frame in 1/8 px fixed point */
    int16_t life, life0;
    uint8_t kind;      /* PT_* */
    uint8_t size;
    uint8_t tint;      /* 0 pink, 1 gold, 2 mint, 3 white */
} Particle;

typedef struct {
    int16_t x, y;      /* top-screen pixels */
    int16_t vy8;       /* fall speed, 1/8 px per frame */
    uint8_t kind;      /* ITEM_* */
    uint8_t alive;
    int16_t phase;
} MgItem;

/* v1.4.0 finished app in Trevor's gallery */
typedef struct {
    char name[32];     /* UTF-8, up to 5 symbols from name_syms */
    uint8_t kind;      /* APP_KIND_* (로봇/앱/게임기/공구) */
    uint8_t ver;       /* 1..99, displayed as v1.(ver-1) */
    uint8_t stars;     /* 1..5 */
    int downloads;     /* 0..999999 */
    int earned;        /* lifetime passive coins from this app */
} AppSlot;

/* RHYTHM TAP! falling note */
typedef struct {
    int16_t y;
    uint8_t kind;      /* 0 normal, 1 golden 420 */
    uint8_t alive;
    uint8_t judged;    /* 0 pending, 1 resolved */
} MgNote;

typedef struct {
    uint32_t rng;
    int sound_on;
    GameState state;
    int state_t;       /* frames spent in the current state */
    int frame;         /* global frame counter */

    /* pet */
    int stage;         /* PetStage */
    int accessory;     /* classic auto accessory chosen when evolving to PRO */
    int wear_accessory;/* 0 = AUTO classic, or Accessory worn on any stage */
    unsigned int acc_unlocked;   /* bit mask of purchased Accessory ids */
    int theme;                   /* Theme */
    unsigned int theme_unlocked; /* bit mask of purchased Theme ids */
    int level;
    int xp;
    int food, happy, energy, clean;   /* 0..100 */
    int sleeping;      /* lamp off / sleep mode */
    int hatch_t;       /* frames until the egg hatches */
    int hatch_crack;   /* 0..3 crack progress */
    int hatch_wobble;  /* frames left of the current wobble burst */
    int age_frames;    /* frames since hatch */
    int mood;          /* Mood (cached each frame) */

    int care_streak;
    int total_pats;
    int play_count;
    int best_score;
    int coins;
    int stars420;      /* 420 gold stars caught */
    int total_feeds;
    int total_cleans;
    int mess;          /* 0..3 dust bunnies on the floor */
    int mess_t;        /* frames until the next dust bunny */

    /* decay accumulators (frames) and idle hints */
    int dec_food, dec_happy, dec_energy, dec_clean, enc_sleep;
    int hint_t;

    /* animations */
    int pet_anim;       /* frames left */
    int pet_anim_kind;  /* ANIM_* */
    int blink_t, blink_anim;
    int bubble_t;
    int bubble_kind;    /* 0 normal, 1 happy, 2 warn, 3 sleep, 4 eat, 5 gold */
    char bubble[SBUF_CAP];   /* UTF-8 text (Korean: 3 bytes per syllable) */
    int snack_kind;     /* 0 onigiri, 1 cake, 2 golden carrot */

    /* bottom UI */
    int selected;       /* 0..5 highlighted button */
    int show_stats;
    int stats_confirm;  /* >0: RESET EGG armed (countdown frames) */
    int show_shop;
    int shop_tab;       /* SHOP_TAB_* */
    int shop_sel;       /* selected card in the current tab */
    int shop_msg_t;
    char shop_msg[SBUF_CAP];
    int show_play_picker;
    int play_pick;      /* 0..MG_MODE_COUNT-1 */

    /* floating attic gift event */
    int gift_timer;     /* frames until the next gift drifts in */
    int gift_active;
    int gift_kind;      /* 0 = gift box, 1 = golden 420 coin */
    int gift_x, gift_y, gift_vx, gift_t;

    /* SD-card save state + STATS toast */
    int save_available;
    int save_dirty;
    int save_request;   /* immediate auto-save requested */
    int save_manual;    /* manual SAVE button requested (show toast) */
    int save_loaded;    /* a valid save is waiting behind the title screen */
    int save_toast_t;
    int save_toast_ok;

    /* visuals */
    int sparkle_t;      /* evolution / hatch sparkle burst frames */
    int pop_x, pop_y, pop_t;
    char pop_txt[SBUF_CAP];
    uint8_t pop_tint;

    Particle pt[MAX_PARTICLES];

    /* mini-game */
    int mg_phase;       /* MG_PHASE_* */
    int mg_mode;        /* MG_MODE_* */
    int mg_t;
    int best_jump;      /* best JUMP! score */
    int jump_count;     /* JUMP! rounds played */
    int mg_score;
    int mg_coins;
    int mg_hearts;
    int mg_stars;
    int mg_420;
    int mg_combo;
    int mg_best_flag;   /* 1 = new personal best this round */
    int mg_hits;        /* hazards bonked */
    int mg_pet_x;       /* pet centre x on the top screen */
    int mg_stun;        /* frames left being dizzy */
    int mg_catch_t;     /* frames left of the happy "got it!" face */
    int mg_spawn_t;
    int mg_flash;       /* frames of white catch flash */
    int mg_shake;
    MgItem mg_items[MG_ITEMS];

    /* JUMP! runner state */
    int jump_h8;        /* height above floor, 1/8 px */
    int jump_v8;        /* vertical velocity, 1/8 px/frame (positive = up) */
    int jump_jumps;     /* jumps used since leaving the floor (max 2) */
    int jump_spawn_t;
    int jump_speed;     /* pixels per frame */

    /* ---- v1.3.0 additions ---- */
    /* hidden evolutions */
    int secret_form;              /* SecretForm currently shown */
    unsigned int evo_book;        /* discovered hidden evolution bits */

    /* weather */
    int weather;                  /* WTH_* */
    int weather_mode;             /* 0 auto cycle, 1 manual preview */
    int weather_t;                /* frames until the next auto weather */
    unsigned int weather_seen;    /* observed weather bit mask */

    /* furniture */
    unsigned int furn_unlocked;   /* purchased furniture bit mask */
    unsigned int furn_placed;     /* furniture placed in the attic bit mask */

    /* achievements */
    unsigned int ach_mask;        /* unlocked achievement bits */
    int ach_pop_t;                /* achievement banner frames left */
    int ach_pop_id;               /* Achievement shown in the banner */
    int ach_pop_coins;            /* reward shown in the banner */

    /* stats popup pages: 0 status, 1 achievements, 2 codex */
    int stats_page;

    /* new mini-game best records */
    int best_memory, best_rhythm, best_rps;
    int memory_count, rhythm_count, rps_count;

    /* MEMORY! state */
    uint8_t mem_card[MEM_CARDS];   /* pair id 0..3 per card */
    uint8_t mem_state[MEM_CARDS];  /* 0 hidden, 1 face-up, 2 matched */
    int mem_cursor;
    int mem_flip_a, mem_flip_b;    /* face-up indices (-1 when none) */
    int mem_flip_t;                /* mismatch flip-back timer */
    int mem_moves, mem_matched;

    /* RHYTHM TAP! state */
    MgNote rhy_notes[RHY_NOTES];
    int rhy_spawn_t;
    int rhy_beat;
    int rhy_perfect, rhy_good, rhy_miss, rhy_max_combo;
    int rhy_judge_t, rhy_judge_kind;   /* 0 none, 1 완벽, 2 좋음, 3 놓침 */
    int rhy_hit_flash;
    int rhy_fever;

    /* ROCK-PAPER-SCISSORS! state */
    int rps_round;
    int rps_win, rps_draw, rps_lose;
    int rps_my, rps_ai;            /* 0 scissors, 1 rock, 2 paper */
    int rps_pick;                  /* cursor 0..2 */
    int rps_reveal_t;              /* frames left showing both hands */
    int rps_streak;                /* consecutive wins */
    int rps_result;                /* 0 win, 1 draw, 2 lose of the last round */

    /* v1.3.0 autonomous attic activities (runtime only, not in save) */
    int room_act;                 /* ACT_* */
    int act_t;                    /* frames left in the current activity */
    int act_idle_t;               /* frames until the next activity starts */
    int coding_t;                 /* accumulated coding frames 0..ACT_CODING_TOTAL */
    int prod_kind;                /* finished product icon 0..3 */
    int prod_show_t;              /* showcase countdown before naming */
    int prod_pending;             /* 1 while the showcase waits to open the name menu */
    int show_name_menu;           /* 1 while the naming menu is open on the bottom screen */
    int name_len;                 /* symbols in name_cur 0..NAME_MAX_LEN */
    int name_focus;               /* 0..3 presets, 4..43 keyboard keys */
    char name_cur[32];            /* UTF-8 name being typed */
    /* last released product (persisted in TRVP v2 reserved bytes) */
    int product_count;            /* how many products Trevor has released */
    char product_name[32];        /* latest released product name (UTF-8) */

    /* ---- v1.4.0 app gallery, passive income, shorts reviews, owner name ---- */
    AppSlot apps[APP_SLOTS];
    int app_count;                /* filled slots 0..APP_SLOTS (FIFO order) */
    int app_unclaimed;            /* coins earned by apps waiting to be claimed */
    int app_total_downloads;      /* lifetime downloads across every app */
    int app_total_earned;         /* lifetime passive coins across every app */
    int app_income_t;             /* frames until the next 15 s income tick */
    int app_sel;                  /* selected slot on the 앱 tab */
    int app_msg_t;                /* apps page toast frames left */
    char app_msg[SBUF_CAP];       /* apps page toast text */
    int last_shorts_id;           /* last shorts review shown (0..9, -1 none) */
    unsigned int shorts_seen_mask;/* bit mask of shorts reviews already seen */
    int shorts_count;             /* total completed shorts watches (0..9999) */
    int name_mode;                /* NAME_MODE_PRODUCT / NAME_MODE_OWNER */
    char owner_name[32];          /* the human who owns this Trevor (UTF-8) */
    int owner_name_set;           /* 1 once the owner name was confirmed */
    int owner_prompt_pending;     /* 1 = ask "앗... 당신은 이름이 뭐였죠?" once in the room */

    /* queued sound effects for this frame */
    uint8_t sfx[12];
    int sfx_n;
} Game;

void game_init(Game *g);
void game_start_pet(Game *g);           /* title -> fresh egg in the attic */
void game_update(Game *g, const GameInput *in);
void game_render_top(Game *g, uint16_t *fb);
void game_render_bottom(Game *g, uint16_t *fb);

const char *game_stage_name(int stage);
const char *game_mood_name(int mood);
const char *game_acc_name(int acc);
const char *game_theme_name(int theme);
const char *game_furn_name(int idx);
const char *game_weather_name(int w);
const char *game_form_name(int form);
const char *game_ach_name(int id);
const char *game_ach_desc(int id);
int         game_ach_reward(int id);
const char *game_mg_name(int mode);
const char *game_shorts_review(int id); /* v1.4.0: one of the 10 shorts review lines */
int  game_app_upgrade_cost(int ver);    /* v1.4.0: coin cost to bump an app version */
int  game_xp_target(int stage);         /* xp needed for the next evolution */
int  game_evolve_level(int stage);      /* level needed for the next stage */
int  game_equipped_acc(const Game *g);  /* effective accessory shown on Trevor */
int  game_shop_price(int tab, int idx); /* price in coins (0 = free) */
int  game_shop_item_count(int tab);     /* number of cards in a shop tab */
int  game_secret_eligible(const Game *g, int form); /* hidden evo condition */
int  game_weather_count(void);          /* 5 */

/* SD-card save format helpers (hardware-free, testable on the host) */
int  game_export_save(const Game *g, void *buf, int bufsize);
int  game_import_save(Game *g, const void *buf, int len);
uint32_t game_crc32(const void *data, int len);
void game_save_done(Game *g, int ok, int manual);
void game_set_save_available(Game *g, int avail);

#endif /* TREVOR_GAME_H */
