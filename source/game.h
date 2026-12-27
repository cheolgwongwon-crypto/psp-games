/*
 * game.h - DERBY DS game state, logic and screen renderers (hardware-free)
 */
#ifndef DERBY_GAME_H
#define DERBY_GAME_H

#include <stdint.h>
#include "gfx.h"
#include "sprites.h"

#define NUM_HORSES 5
#define RACE_DIST_M 800
#define RACE_DIST_Q8 (RACE_DIST_M * 256)
#define START_BANK 1000
#define REFILL_AMOUNT 500
#define MIN_BET 10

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

/* sound effects queued by the game for the platform layer */
typedef enum {
    SFX_NONE = 0,
    SFX_MOVE,      /* cursor move */
    SFX_CLICK,     /* confirm / button */
    SFX_BET,       /* bet changed */
    SFX_DENY,      /* can't do that */
    SFX_COUNT,     /* countdown beep */
    SFX_GO,        /* start bell */
    SFX_CHEER,     /* player boost whoosh */
    SFX_FINISH,    /* horse crosses the line */
    SFX_WIN,       /* win fanfare */
    SFX_LOSE,      /* lose jingle */
    SFX_REFILL,    /* coin refill */
    SFX_MUTE_ON,
    SFX_MUTE_OFF
} SfxId;

typedef enum {
    ST_TITLE = 0,
    ST_BET,
    ST_RACE,
    ST_RESULT
} GameState;

typedef struct {
    uint16_t keys_down;
    uint16_t keys_held;
    int touch;         /* 1 while the touchscreen is pressed */
    int touch_down;    /* 1 on the frame the press began */
    int tx, ty;        /* touch position in screen pixels */
} GameInput;

#define MAX_PARTICLES 28
typedef struct {
    int32_t wx;        /* world x, Q12 metres */
    int16_t y;         /* screen y (px) */
    int16_t vy;        /* vertical drift, px per frame in 1/16 px */
    int16_t life;      /* frames left */
    int16_t life0;
    int8_t  size;
} Particle;

typedef struct {
    /* race-time dynamics */
    int32_t dist;      /* Q12 metres (4096 = 1 m) */
    int32_t speed;     /* Q12 m/s */
    int32_t stamina;   /* Q8 percent, 0..25600 */
    int32_t noise;     /* pace swing, Q8 multiplier offset */
    int16_t noise_t;   /* frames until next pace swing */
    int16_t surge_t;   /* frames of active surge left */
    int16_t surge_cd;  /* frames until next surge roll */
    int16_t boost_t;   /* player cheer boost frames left */
    int16_t kick;      /* late-race spurt active */
    int16_t kick_roll; /* has the 600m kick been rolled */
    int16_t finished;
    int16_t place;     /* 1..5 */
    int32_t finish_cs; /* finish time in centiseconds */
    int16_t frame;     /* gallop animation frame 0..3 */
    int16_t frame_t;   /* animation timer */
    int16_t dust_t;    /* dust spawn timer */
    /* per-race attributes */
    int16_t spd, sta, lck;  /* 0..100 */
    int16_t odds10;         /* odds x10, e.g. 24 = x2.4 */
    int16_t hist[3];        /* recent form: 0 none, 1 win, 2 loss (newest first) */
} Runner;

typedef struct {
    /* persistent session data */
    int bank;
    int races;
    int wins;
    int best;
    int bet;
    int sel;             /* picked horse 0..4 */
    int race_no;         /* 1-based race counter (for display) */
    int sound_on;
    uint32_t rng;

    GameState state;
    int state_t;         /* frames spent in the current state */
    int title_cam_q8;    /* title screen camera, Q8 px */

    Runner r[NUM_HORSES];

    /* race bookkeeping */
    int countdown_t;     /* frames until GO */
    int count_beep;      /* last countdown second announced */
    int race_t;          /* frames since GO */
    int finish_count;    /* how many crossed the line */
    int result_t;        /* delay before the result screen */
    int winner;          /* index of winner */
    int last_payout;     /* total returned (0 if lost) */
    int last_profit;     /* signed: +profit or -bet */
    int cheer_q8;        /* cheer gauge 0..25600 */
    int cheer_flash;     /* frames of "denied" flash */
    int confetti_t;
    int hold_key;        /* held bet key for auto-repeat */
    int hold_t;          /* auto-repeat timer */

    Particle particles[MAX_PARTICLES];

    /* queued sound effects for this frame */
    uint8_t sfx[12];
    int sfx_n;
} Game;

extern const char *const HORSE_NAMES[NUM_HORSES];
extern const HorseColors HORSE_COLORS[NUM_HORSES];

void game_init(Game *g);
void game_reset_session(Game *g);
void game_setup_race(Game *g);           /* randomise stats + odds, close betting */
void game_start_race(Game *g);           /* commit bet, enter countdown */
void game_update(Game *g, const GameInput *in);
void game_render_top(Game *g, uint16_t *fb);
void game_render_bottom(Game *g, uint16_t *fb);

#endif /* DERBY_GAME_H */
