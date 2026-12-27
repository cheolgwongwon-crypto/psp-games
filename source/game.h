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
    SFX_MUTE_ON
} SfxId;

typedef enum { ST_TITLE = 0, ST_ROOM, ST_PLAY } GameState;
typedef enum { PET_EGG = 0, PET_BABY, PET_KID, PET_PRO } PetStage;
typedef enum { ACC_NONE = 0, ACC_HEADPHONES, ACC_CROWN, ACC_SHADES, ACC_SANTA } Accessory;
typedef enum { THEME_MINT = 0, THEME_BERRY, THEME_NIGHT, THEME_GOLD, THEME_COUNT } Theme;
typedef enum { SHOP_TAB_ACC = 0, SHOP_TAB_THEME, SHOP_TAB_TREAT, SHOP_TAB_COUNT } ShopTab;
typedef enum {
    MOOD_EGG = 0, MOOD_HAPPY, MOOD_OKAY, MOOD_HUNGRY, MOOD_DIRTY,
    MOOD_BORED, MOOD_TIRED, MOOD_SLEEPING
} Mood;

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

/* shop panel touch zones (bottom screen) */
#define SHOP_CLOSE_X 196
#define SHOP_CLOSE_Y  26
#define SHOP_CLOSE_W  50
#define SHOP_CLOSE_H  15
#define SHOP_TAB_X    8
#define SHOP_TAB_Y   45
#define SHOP_TAB_W   76
#define SHOP_TAB_H   18
#define SHOP_TAB_GAP  4
#define SHOP_ACT_X  124
#define SHOP_ACT_Y  157
#define SHOP_ACT_W  124
#define SHOP_ACT_H   28
#define SHOP_CARD_X0 8
#define SHOP_CARD_CW 116
#define SHOP_CARD_GAP 6

/* mini-game picker touch zones (bottom screen) */
#define PP_CATCH_X  12
#define PP_CATCH_Y  84
#define PP_CATCH_W 112
#define PP_CATCH_H  66
#define PP_JUMP_X  132
#define PP_JUMP_Y   84
#define PP_JUMP_W  112
#define PP_JUMP_H   66
#define PP_CANCEL_X 70
#define PP_CANCEL_Y 158
#define PP_CANCEL_W 116
#define PP_CANCEL_H  24

/* floating GIFT! badge on the bottom top-bar */
#define GIFT_BADGE_X 145
#define GIFT_BADGE_Y   2
#define GIFT_BADGE_W  50
#define GIFT_BADGE_H  18

/* mini-game modes */
enum { MG_MODE_CATCH = 0, MG_MODE_JUMP };

/* JUMP! runner constants */
#define JUMP_PET_X    54
#define JUMP_GRAVITY   4      /* 1/8 px per frame^2 */
#define JUMP_VEL       68     /* 1/8 px per frame (up) */
#define JUMP_VEL2      58

/* save file format: "TRVP" v1, 126 bytes, CRC32 over bytes 12..125 */
#define SAVE_FILE_NAME "trevor_pet.sav"
#define SAVE_TMP_NAME  "trevor_pet.tmp"
#define SAVE_VERSION   1
#define SAVE_FILE_SIZE 126

/* shop prices (coins) */
#define PRICE_ACC_CROWN   80
#define PRICE_ACC_SHADES 100
#define PRICE_ACC_PHONES  60
#define PRICE_ACC_SANTA  120
#define PRICE_THEME_BERRY 70
#define PRICE_THEME_NIGHT 90
#define PRICE_THEME_GOLD 140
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
    char bubble[20];
    int snack_kind;     /* 0 onigiri, 1 cake, 2 golden carrot */

    /* bottom UI */
    int selected;       /* 0..5 highlighted button */
    int show_stats;
    int stats_confirm;  /* >0: RESET EGG armed (countdown frames) */
    int show_shop;
    int shop_tab;       /* SHOP_TAB_* */
    int shop_sel;       /* selected card in the current tab */
    int shop_msg_t;
    char shop_msg[24];
    int show_play_picker;
    int play_pick;      /* 0 = CATCH!, 1 = JUMP! */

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
    char pop_txt[8];
    uint8_t pop_tint;

    Particle pt[MAX_PARTICLES];

    /* mini-game */
    int mg_phase;       /* MG_PHASE_* */
    int mg_mode;        /* MG_MODE_CATCH / MG_MODE_JUMP */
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
int  game_xp_target(int stage);         /* xp needed for the next evolution */
int  game_evolve_level(int stage);      /* level needed for the next stage */
int  game_equipped_acc(const Game *g);  /* effective accessory shown on Trevor */
int  game_shop_price(int tab, int idx); /* price in coins (0 = free) */

/* SD-card save format helpers (hardware-free, testable on the host) */
int  game_export_save(const Game *g, void *buf, int bufsize);
int  game_import_save(Game *g, const void *buf, int len);
uint32_t game_crc32(const void *data, int len);
void game_save_done(Game *g, int ok, int manual);
void game_set_save_available(Game *g, int avail);

#endif /* TREVOR_GAME_H */
