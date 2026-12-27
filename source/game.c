/*
 * game.c - DERBY DS game logic + dual screen renderer (no hardware access)
 *
 * DERBY PSP note: this file is a byte-for-byte copy of the DERBY DS
 * game.c, except for five on-screen button prompts that now name the PSP
 * buttons (X / O / L / R / START) instead of the NDS "A" and "TAP".
 * Nothing else in the logic or rendering was changed.
 */
#include "game.h"

/* ------------------------------------------------------------------ layout */
#define TRACK_TOP   78
#define LANE_H      21
#define LANE_Y(i)   (TRACK_TOP + (i) * LANE_H)
#define TRACK_BOT   183
#define BASE_X      164          /* screen x of the race leader's sprite */
#define ROW_X       6
#define ROW_W       246
#define ROW_Y0      18
#define ROW_STEP    24
#define ROW_H       23
#define FULL_Q8     25600
#define CHEER_REFILL 57          /* Q8 units per frame -> full in ~7.5 s */

#define DIST_1M     4096         /* Q12 fixed point metres */
#define RACE_DIST_Q (RACE_DIST_M * DIST_1M)

/* ------------------------------------------------------------------ colours */
#define C_WHITE    PIX15(31, 31, 31)
#define C_BLACK    PIX15(0, 0, 0)
#define C_GOLD     PIX15(31, 26, 6)
#define C_GOLD_DK  PIX15(18, 12, 2)
#define C_YELLOW   PIX15(31, 31, 6)
#define C_GRAY     PIX15(14, 16, 22)
#define C_LGRAY    PIX15(22, 24, 30)
#define C_RED      PIX15(29, 6, 6)
#define C_GREEN    PIX15(8, 28, 10)
#define C_ORANGE   PIX15(31, 16, 4)
#define C_CYAN     PIX15(6, 22, 31)
#define C_INK      PIX15(2, 3, 10)
#define C_NAVY     PIX15(2, 3, 9)
#define C_PANEL    PIX15(4, 7, 18)
#define C_PANEL_HI PIX15(11, 17, 38)
#define C_BORDER   PIX15(11, 16, 30)

/* ------------------------------------------------------------------ tables */
const char *const HORSE_NAMES[NUM_HORSES] = {
    "MINT COMET", "RED THUNDER", "GOLD 420", "SHADOW BYTE", "LUCKY STAR"
};

const HorseColors HORSE_COLORS[NUM_HORSES] = {
    /* MINT COMET - mint / teal */
    { PIX15(10, 24, 22), PIX15(20, 31, 28), PIX15(4, 13, 13), PIX15(28, 31, 30),
      PIX15(4, 28, 24), PIX15(31, 31, 31), PIX15(2, 24, 22), PIX15(1, 12, 12),
      PIX15(29, 31, 30), PIX15(14, 20, 20), PIX15(2, 4, 10) },
    /* RED THUNDER */
    { PIX15(26, 12, 4), PIX15(31, 18, 8), PIX15(12, 4, 1), PIX15(8, 4, 2),
      PIX15(28, 4, 4), PIX15(31, 26, 6), PIX15(29, 5, 5), PIX15(15, 2, 2),
      PIX15(31, 26, 6), PIX15(19, 13, 2), PIX15(31, 31, 31) },
    /* GOLD 420 */
    { PIX15(28, 20, 6), PIX15(31, 27, 14), PIX15(14, 9, 2), PIX15(30, 30, 28),
      PIX15(4, 8, 26), PIX15(31, 26, 6), PIX15(31, 24, 4), PIX15(17, 11, 2),
      PIX15(14, 4, 28), PIX15(7, 2, 14), PIX15(31, 31, 31) },
    /* SHADOW BYTE */
    { PIX15(4, 4, 7), PIX15(10, 10, 16), PIX15(1, 1, 2), PIX15(2, 2, 4),
      PIX15(4, 18, 30), PIX15(30, 30, 30), PIX15(2, 8, 28), PIX15(1, 4, 14),
      PIX15(6, 26, 30), PIX15(2, 12, 16), PIX15(31, 31, 31) },
    /* LUCKY STAR */
    { PIX15(22, 24, 28), PIX15(31, 31, 31), PIX15(10, 12, 18), PIX15(26, 26, 30),
      PIX15(28, 6, 20), PIX15(31, 28, 6), PIX15(28, 6, 20), PIX15(15, 2, 9),
      PIX15(31, 28, 8), PIX15(17, 13, 2), PIX15(2, 4, 10) }
};

/* bright accent colour per horse for text on dark panels */
static const uint16_t HORSE_ACCENT[NUM_HORSES] = {
    PIX15(12, 31, 28), PIX15(31, 14, 8), PIX15(31, 27, 8), PIX15(10, 24, 31), PIX15(31, 14, 28)
};

/* starting stat archetypes: {SPD, STA, LCK}; jittered every race */
static const int8_t BASE_STATS[NUM_HORSES][3] = {
    { 75, 63, 55 },   /* MINT COMET  : quick all-rounder */
    { 86, 44, 50 },   /* RED THUNDER : fast front-runner, fades late */
    { 72, 72, 60 },   /* GOLD 420    : balanced grinder */
    { 64, 92, 55 },   /* SHADOW BYTE : slow starter, strong closer */
    { 74, 65, 95 }    /* LUCKY STAR  : sprinter that lives on surges */
};

/* exp(-n * 0.10) * 10000, n = 0..60 : softmax weight for a power deficit of
 * n tenths of a logit. The power formula below was fitted with a multinomial
 * logistic regression over thousands of simulated races (tools/preview.c dump)
 * and checked so that displayed odds match the real win rates. */
static const uint16_t EXP_NEG[61] = {
    10000,  9048,  8187,  7408,  6703,  6065,  5488,  4966,  4493,  4066,
     3679,  3329,  3012,  2725,  2466,  2231,  2019,  1827,  1653,  1496,
     1353,  1225,  1108,  1003,   907,   821,   743,   672,   608,   550,
      498,   450,   408,   369,   334,   302,   273,   247,   224,   202,
      183,   166,   150,   136,   123,   111,   101,    91,    82,    74,
       67,    61,    55,    50,    45,    41,    37,    33,    30,    27,
       25
};

static const int8_t SIN64[64] = {
       0,   12,   25,   37,   49,   60,   71,   81,   90,   98,  106,  112,  117,  121,  124,  126,
     127,  126,  124,  121,  117,  112,  106,   98,   90,   81,   71,   60,   49,   37,   25,   12,
       0,  -12,  -25,  -37,  -49,  -60,  -71,  -81,  -90,  -98, -106, -112, -117, -121, -124, -126,
    -127, -126, -124, -121, -117, -112, -106,  -98,  -90,  -81,  -71,  -60,  -49,  -37,  -25,  -12
};

/* -------------------------------------------------------------------- rng */
static uint32_t rng_next(Game *g)
{
    uint32_t x = g->rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g->rng = x ? x : 0x1234567u;
    return g->rng;
}

static int rnd(Game *g, int lo, int hi)
{
    if (hi <= lo) return lo;
    return lo + (int)(rng_next(g) % (uint32_t)(hi - lo + 1));
}

static void q_sfx(Game *g, int id)
{
    if (g->sfx_n < (int)sizeof(g->sfx)) g->sfx[g->sfx_n++] = (uint8_t)id;
}

/* ----------------------------------------------------------------- helpers */
static int px_of(int32_t dq)
{
    return (int)((dq * 205) / 262144);   /* Q12 metres -> px (3.203 px per metre) */
}

static int32_t leader_dist(const Game *g)
{
    int i;
    int32_t m = 0;
    for (i = 0; i < NUM_HORSES; i++) if (g->r[i].dist > m) m = g->r[i].dist;
    return m;
}

static int runner_ahead(const Game *g, int a, int b)
{
    const Runner *ra = &g->r[a], *rb = &g->r[b];
    if (ra->finished && rb->finished) return ra->place < rb->place;
    if (ra->finished) return 1;
    if (rb->finished) return 0;
    if (ra->dist != rb->dist) return ra->dist > rb->dist;
    return a < b;
}

/* order[0] = leader ... order[4] = last */
static void rank_order(const Game *g, int *order)
{
    int i, j;
    for (i = 0; i < NUM_HORSES; i++) order[i] = i;
    for (i = 1; i < NUM_HORSES; i++) {
        int v = order[i];
        j = i - 1;
        while (j >= 0 && runner_ahead(g, v, order[j])) { order[j + 1] = order[j]; j--; }
        order[j + 1] = v;
    }
}

static void clear_particles(Game *g)
{
    int i;
    for (i = 0; i < MAX_PARTICLES; i++) { g->particles[i].life = 0; g->particles[i].life0 = 1; }
}

static void spawn_dust(Game *g, int lane, int32_t wx, int size)
{
    int i;
    for (i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &g->particles[i];
        if (p->life > 0) continue;
        p->wx = wx;
        p->y = (int16_t)((LANE_Y(lane) + 17) << 2);
        p->vy = -6 - rnd(g, 0, 6);
        p->life = 16 + rnd(g, 0, 8);
        p->life0 = p->life;
        p->size = (int8_t)size;
        return;
    }
}

static void update_particles(Game *g)
{
    int i;
    for (i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &g->particles[i];
        if (p->life <= 0) continue;
        p->life--;
        p->y = (int16_t)(p->y + (p->vy >> 1));
        p->vy = (int16_t)(p->vy + 2);
    }
}

/* ----------------------------------------------------------- odds & betting */
/* predicted race power (higher = stronger). Polynomial fit of win probability
 * against SPD / STA / LCK: speed and stamina dominate and reinforce each other,
 * luck (surge + kick rolls) is a small extra edge. */
static int horse_power(const Runner *r)
{
    int spd = r->spd, sta = r->sta, lck = r->lck;
    /* 1000 units = 1.0 logit of win probability */
    return (29205 * spd + 1092 * sta + 3102 * lck + 225 * spd * sta) / 100;
}

static void clamp_bet(Game *g)
{
    int minb;
    if (g->bank <= 0) { g->bank = 0; g->bet = 0; return; }
    minb = g->bank < MIN_BET ? g->bank : MIN_BET;
    if (g->bet < minb) g->bet = minb;
    if (g->bet > g->bank) g->bet = g->bank;
}

static void reset_runner_runtime(Game *g, int i)
{
    Runner *r = &g->r[i];
    r->dist = 0;
    r->speed = 0;
    r->stamina = FULL_Q8;
    r->noise = 0;
    r->noise_t = rnd(g, 30, 110);
    r->surge_t = 0;
    r->surge_cd = rnd(g, 150, 420);
    r->boost_t = 0;
    r->kick = 0;
    r->kick_roll = 0;
    r->finished = 0;
    r->place = 0;
    r->finish_cs = 0;
    r->frame = 0;
    r->frame_t = i * 3;
    r->dust_t = 0;
}

void game_setup_race(Game *g)
{
    int i;
    int32_t sumw = 0;
    int w[NUM_HORSES];
    int pw[NUM_HORSES];
    int pw_max = 0;

    for (i = 0; i < NUM_HORSES; i++) {
        Runner *r = &g->r[i];
        r->spd = (int16_t)gfx_clamp(BASE_STATS[i][0] + rnd(g, -5, 5), 30, 100);
        r->sta = (int16_t)gfx_clamp(BASE_STATS[i][1] + rnd(g, -5, 5), 30, 100);
        r->lck = (int16_t)gfx_clamp(BASE_STATS[i][2] + rnd(g, -16, 16), 25, 100);
        pw[i] = horse_power(r);
        if (pw[i] > pw_max) pw_max = pw[i];
    }
    for (i = 0; i < NUM_HORSES; i++) {
        int n = (pw_max - pw[i]) / 100;
        if (n > 60) n = 60;
        if (n < 0) n = 0;
        w[i] = EXP_NEG[n];
        sumw += w[i];
    }
    for (i = 0; i < NUM_HORSES; i++) {
        Runner *r = &g->r[i];
        /* odds = 0.88 / p_i, in tenths, clamped to x1.6 .. x6.5 */
        int o10 = (int)((88 * sumw + 5 * w[i]) / (10 * (int32_t)w[i]));
        if (o10 < 16) o10 = 16;
        if (o10 > 65) o10 = 65;
        r->odds10 = (int16_t)o10;
        reset_runner_runtime(g, i);
    }

    clear_particles(g);
    g->race_t = 0;
    g->finish_count = 0;
    g->result_t = 0;
    g->winner = -1;
    g->last_payout = 0;
    g->last_profit = 0;
    g->countdown_t = 180;
    g->count_beep = 3;
    g->cheer_q8 = FULL_Q8;
    g->cheer_flash = 0;
    g->hold_key = 0;
    g->hold_t = 0;
    clamp_bet(g);
    g->state = ST_BET;
    g->state_t = 0;
}

void game_reset_session(Game *g)
{
    int i, k;
    g->bank = START_BANK;
    g->races = 0;
    g->wins = 0;
    g->best = START_BANK;
    g->bet = 100;
    g->sel = 0;
    g->race_no = 1;
    for (i = 0; i < NUM_HORSES; i++)
        for (k = 0; k < 3; k++) g->r[i].hist[k] = 0;
    game_setup_race(g);
}

void game_init(Game *g)
{
    int i;
    g->rng = 0x9E3779B9u;
    g->sound_on = 1;
    g->sfx_n = 0;
    g->title_cam_q8 = 0;
    for (i = 0; i < (int)sizeof(*g); i++) ((uint8_t *)g)[i] = 0;
    g->rng = 0x9E3779B9u;
    g->sound_on = 1;
    game_reset_session(g);
    g->state = ST_TITLE;
    g->state_t = 0;
}

void game_start_race(Game *g)
{
    int i;
    if (g->bank <= 0 || g->bet <= 0) return;
    g->bank -= g->bet;
    g->countdown_t = 180;
    g->count_beep = 3;
    g->race_t = 0;
    g->finish_count = 0;
    g->result_t = 0;
    g->winner = -1;
    g->cheer_q8 = FULL_Q8;
    g->cheer_flash = 0;
    for (i = 0; i < NUM_HORSES; i++) reset_runner_runtime(g, i);
    clear_particles(g);
    g->state = ST_RACE;
    g->state_t = 0;
    q_sfx(g, SFX_COUNT);
}

static void do_refill(Game *g)
{
    g->bank += REFILL_AMOUNT;
    if (g->bet <= 0) g->bet = g->bank < 100 ? g->bank : 100;
    clamp_bet(g);
    q_sfx(g, SFX_REFILL);
}

static void try_cheer(Game *g)
{
    Runner *p = &g->r[g->sel];
    if (g->cheer_q8 >= FULL_Q8 && !p->finished) {
        g->cheer_q8 = 0;
        p->boost_t = 100;
        p->dust_t = 0;
        q_sfx(g, SFX_CHEER);
        spawn_dust(g, g->sel, p->dist - 260, 3);
        spawn_dust(g, g->sel, p->dist - 500, 2);
    } else {
        g->cheer_flash = 12;
        q_sfx(g, SFX_DENY);
    }
}

static void finish_race(Game *g)
{
    int i, w;
    w = -1;
    for (i = 0; i < NUM_HORSES; i++) if (g->r[i].place == 1) w = i;
    g->winner = w;
    if (w < 0) return;
    g->last_payout = (g->bet * g->r[w].odds10) / 10;
    if (w == g->sel) {
        g->bank += g->last_payout;
        g->wins++;
        g->last_profit = g->last_payout - g->bet;
    } else {
        g->last_profit = -g->bet;
    }
    g->races++;
    if (g->bank > g->best) g->best = g->bank;
    for (i = 0; i < NUM_HORSES; i++) {
        Runner *r = &g->r[i];
        r->hist[2] = r->hist[1];
        r->hist[1] = r->hist[0];
        r->hist[0] = (r->place == 1) ? 1 : 2;
    }
    g->state = ST_RESULT;
    g->state_t = 0;
    g->confetti_t = 0;
    g->hold_key = 0;
    g->hold_t = 0;
    q_sfx(g, w == g->sel ? SFX_WIN : SFX_LOSE);
}

/* ------------------------------------------------------------ race physics */
static void race_step(Game *g)
{
    int i;
    g->race_t++;

    for (i = 0; i < NUM_HORSES; i++) {
        Runner *r = &g->r[i];

        /* gallop animation 15 fps */
        if (++r->frame_t >= 4) { r->frame_t = 0; r->frame = (int16_t)((r->frame + 1) & 3); }
        if (r->finished) continue;

        /* random pace swings every ~1.2-2.5 s */
        if (--r->noise_t <= 0) {
            r->noise_t = (int16_t)rnd(g, 70, 150);
            r->noise = rnd(g, -8, 8);
        }
        /* natural surges (all horses, including the player's) */
        if (r->surge_t > 0) r->surge_t--;
        if (r->surge_cd > 0) r->surge_cd--;
        if (r->surge_t == 0 && r->surge_cd <= 0) {
            if (rnd(g, 0, 99) < 28 + r->lck / 2) {
                r->surge_t = (int16_t)rnd(g, 80, 150);
                r->surge_cd = (int16_t)rnd(g, 260, 430);
            } else {
                r->surge_cd = 45;
            }
        }
        if (r->boost_t > 0) r->boost_t--;

        /* late-race kick in the last 200 m */
        if (!r->kick_roll && r->dist >= 600 * DIST_1M) {
            r->kick_roll = 1;
            if (r->stamina > 20 * 256 && rnd(g, 0, 99) < 35 + r->lck / 2) r->kick = 1;
        }

        int32_t mult = 256 + r->noise;
        if (r->surge_t > 0) mult += 26;
        if (r->kick) mult += 18;
        if (r->boost_t > 0) mult += 16;

        int32_t vbase = ((2000 + r->spd * 5) * 4096) / 100;    /* Q12 m/s */
        int32_t target = (vbase * mult) >> 8;

        int32_t fat = 256;
        if (r->stamina < 25 * 256)
            fat = 256 - ((25 * 256 - r->stamina) * 72) / (25 * 256);
        target = (target * fat) >> 8;

        r->speed += (target - r->speed) >> 2;

        /* stamina drain (hundredths of a percent per second) */
        int drain = 310 - (r->sta - 40) * 3 / 2;
        if (drain < 180) drain = 180;
        if (r->surge_t > 0) drain = drain * 6 / 5;
        if (r->boost_t > 0) drain = drain * 6 / 5;
        if (r->kick) drain = drain * 5 / 4;
        r->stamina -= (drain * 256) / 6000;
        if (r->stamina < 0) r->stamina = 0;

        r->dist += r->speed / 60;

        /* sprint dust */
        if (r->surge_t > 0 || r->boost_t > 0) {
            if (--r->dust_t <= 0) {
                r->dust_t = 5;
                spawn_dust(g, i, r->dist - 230, r->boost_t > 0 ? 3 : 2);
            }
        }

        if (r->dist >= RACE_DIST_Q) {
            r->dist = RACE_DIST_Q;
            r->finished = 1;
            r->place = (int16_t)(++g->finish_count);
            r->finish_cs = (g->race_t * 100) / 60;
            q_sfx(g, SFX_FINISH);
        }
    }

    update_particles(g);

    if (g->finish_count >= NUM_HORSES) {
        if (++g->result_t >= 75) finish_race(g);
    }
}

/* --------------------------------------------------------------- main update */
static void toggle_sound(Game *g)
{
    g->sound_on = !g->sound_on;
    q_sfx(g, g->sound_on ? SFX_MUTE_ON : SFX_MUTE_OFF);
}

static void start_or_refill(Game *g)
{
    if (g->bank <= 0) { do_refill(g); return; }
    if (g->bet > 0 && g->bet <= g->bank) { q_sfx(g, SFX_CLICK); game_start_race(g); }
    else q_sfx(g, SFX_DENY);
}

static void bet_adjust(Game *g, int what)
{
    int old = g->bet;
    if (g->bank <= 0) { q_sfx(g, SFX_DENY); return; }
    if (what == 0) g->bet -= 100;
    else if (what == 1) g->bet += 100;
    else if (what == 2) g->bet /= 2;
    else g->bet = g->bank;
    clamp_bet(g);
    q_sfx(g, g->bet != old ? SFX_BET : SFX_DENY);
}

void game_update(Game *g, const GameInput *in)
{
    uint16_t kd = in->keys_down;
    uint16_t kh = in->keys_held;
    g->state_t++;
    if (g->state_t > 1000000) g->state_t = 1000000;

    /* global: SELECT toggles sound; header speaker icon on bottom screen */
    if (kd & GK_SELECT) toggle_sound(g);
    if (in->touch_down && g->state != ST_TITLE && g->state != ST_RESULT && in->ty < 18 && in->tx >= 226)
        toggle_sound(g);

    switch (g->state) {
    case ST_TITLE:
        g->title_cam_q8 += 320;
        if (g->title_cam_q8 > 360 * 256) g->title_cam_q8 -= 360 * 256;
        if ((kd & (GK_A | GK_START)) || in->touch_down) {
            q_sfx(g, SFX_CLICK);
            g->race_no = 1;
            game_setup_race(g);
        }
        break;

    case ST_BET: {
        int moved = 0;
        if (kd & GK_UP)   { g->sel = (g->sel + NUM_HORSES - 1) % NUM_HORSES; moved = 1; }
        if (kd & GK_DOWN) { g->sel = (g->sel + 1) % NUM_HORSES; moved = 1; }
        if (moved) q_sfx(g, SFX_MOVE);

        if (kd & GK_LEFT)  { bet_adjust(g, 0); g->hold_key = GK_LEFT;  g->hold_t = 20; }
        if (kd & GK_RIGHT) { bet_adjust(g, 1); g->hold_key = GK_RIGHT; g->hold_t = 20; }
        if (kd & GK_L)     bet_adjust(g, 2);
        if (kd & GK_R)     bet_adjust(g, 3);

        /* hold to repeat left/right */
        if (g->hold_key && (kh & g->hold_key) && !(kd & (GK_LEFT | GK_RIGHT))) {
            if (--g->hold_t <= 0) { g->hold_t = 5; bet_adjust(g, g->hold_key == GK_LEFT ? 0 : 1); }
        } else if (!(kh & (GK_LEFT | GK_RIGHT))) {
            g->hold_key = 0;
        }

        if (in->touch_down) {
            int tx = in->tx, ty = in->ty;
            if (ty >= ROW_Y0 && ty < ROW_Y0 + ROW_STEP * NUM_HORSES && tx >= ROW_X && tx <= ROW_X + ROW_W) {
                int row = (ty - ROW_Y0) / ROW_STEP;
                if (row >= NUM_HORSES) row = NUM_HORSES - 1;
                if (row != g->sel) { g->sel = row; q_sfx(g, SFX_MOVE); }
            } else if (ty >= 139 && ty <= 162) {
                int b = (tx - 4) / 63;
                if (tx < 4) b = 0;
                if (b < 0) b = 0;
                if (b > 3) b = 3;
                bet_adjust(g, b);
            } else if (ty >= 164) {
                start_or_refill(g);
            }
        }
        if (kd & (GK_A | GK_START)) start_or_refill(g);
        break;
    }

    case ST_RACE:
        if (g->countdown_t > 0) {
            g->countdown_t--;
            int sec = (g->countdown_t + 59) / 60;
            if (sec > 0 && sec < g->count_beep) { g->count_beep = sec; q_sfx(g, SFX_COUNT); }
            if (g->countdown_t == 0) q_sfx(g, SFX_GO);
            {
                int i;
                for (i = 0; i < NUM_HORSES; i++) {
                    Runner *r = &g->r[i];
                    if (++r->frame_t >= 10) { r->frame_t = 0; r->frame = (int16_t)((r->frame + 1) & 3); }
                }
            }
        } else {
            if ((kd & (GK_A | GK_B | GK_L | GK_R)) || (in->touch_down && in->ty >= 130)) try_cheer(g);
            race_step(g);
            if (g->cheer_q8 < FULL_Q8) {
                g->cheer_q8 += CHEER_REFILL;
                if (g->cheer_q8 > FULL_Q8) g->cheer_q8 = FULL_Q8;
            }
        }
        if (g->cheer_flash > 0) g->cheer_flash--;
        break;

    case ST_RESULT:
        g->confetti_t++;
        if (g->confetti_t > 14 && ((kd & (GK_A | GK_START | GK_B)) || in->touch_down)) {
            q_sfx(g, SFX_CLICK);
            g->race_no++;
            game_setup_race(g);
        }
        break;
    }
}

/* =================================================================== TOP */
static void draw_grandstand(uint16_t *fb, int x, int y, int w, int h, int seed)
{
    int i, cx, cy;
    static const uint16_t crowd[6] = {
        PIX15(31, 8, 8), PIX15(31, 26, 6), PIX15(10, 22, 31),
        PIX15(31, 31, 31), PIX15(12, 28, 12), PIX15(28, 12, 28)
    };
    for (i = 0; i < w; i++) {
        uint16_t c = (((i / 8) + seed) & 1) ? PIX15(28, 6, 6) : PIX15(30, 30, 30);
        gfx_vline(fb, x + i, y, y + 5, c);
    }
    gfx_hline(fb, x, x + w - 1, y, PIX15(18, 4, 4));
    gfx_hline(fb, x, x + w - 1, y + 6, PIX15(8, 8, 12));
    gfx_fill_rect(fb, x + 2, y + 7, w - 4, h - 7, PIX15(5, 6, 12));
    for (cy = y + 9; cy < y + h - 6; cy += 5) {
        for (cx = x + 5; cx < x + w - 5; cx += 4) {
            int hsh = (cx * 7 + cy * 13 + seed * 29) & 1023;
            if (hsh & 3) gfx_fill_rect(fb, cx, cy + (hsh & 1), 2, 2, crowd[(hsh >> 2) % 6]);
        }
    }
    gfx_fill_rect(fb, x, y + h - 5, w, 5, PIX15(22, 22, 26));
    gfx_hline(fb, x, x + w - 1, y + h - 5, PIX15(31, 31, 31));
    gfx_fill_rect(fb, x + 3, y + 7, 2, h - 7, PIX15(16, 16, 20));
    gfx_fill_rect(fb, x + w - 5, y + 7, 2, h - 7, PIX15(16, 16, 20));
    /* roof flags */
    gfx_vline(fb, x + 10, y - 8, y, PIX15(30, 30, 30));
    gfx_fill_rect(fb, x + 11, y - 8, 7, 5, PIX15(31, 26, 6));
    gfx_vline(fb, x + w - 12, y - 8, y, PIX15(30, 30, 30));
    gfx_fill_rect(fb, x + w - 19, y - 8, 7, 5, PIX15(8, 22, 31));
}

static void draw_marker(uint16_t *fb, int sx, int m)
{
    char buf[8];
    buf[0] = 0;
    str_cat_int(buf, m);
    str_cat(buf, "M");
    /* post */
    gfx_fill_rect(fb, sx - 1, 60, 3, 18, C_WHITE);
    gfx_vline(fb, sx + 1, 60, 77, PIX15(18, 20, 22));
    /* sign board */
    gfx_fill_round_rect(fb, sx - 15, 46, 31, 14, 3, C_WHITE);
    gfx_fill_round_rect(fb, sx - 14, 47, 29, 12, 2, PIX15(31, 31, 31));
    gfx_rect(fb, sx - 15, 46, 31, 14, PIX15(6, 14, 30));
    gfx_text_center(fb, sx, 50, buf, PIX15(4, 8, 24), 1);
    /* little blue flag on the post */
    gfx_fill_rect(fb, sx + 2, 60, 6, 4, PIX15(10, 18, 31));
}

static void draw_finish(uint16_t *fb, int fx)
{
    int y;
    /* checkered line on the turf */
    for (y = TRACK_TOP; y <= TRACK_BOT; y++) {
        uint16_t c = (((y - TRACK_TOP) >> 2) & 1) ? PIX15(30, 30, 30) : PIX15(3, 3, 4);
        gfx_hline(fb, fx - 2, fx + 1, y, c);
    }
    /* posts */
    gfx_fill_rect(fb, fx - 30, 56, 3, 22, C_WHITE);
    gfx_fill_rect(fb, fx + 27, 56, 3, 22, C_WHITE);
    /* banner */
    gfx_fill_round_rect(fb, fx - 34, 40, 68, 17, 4, PIX15(2, 2, 4));
    gfx_round_rect(fb, fx - 34, 40, 68, 17, 4, PIX15(2, 2, 4), C_GOLD);
    gfx_text_center(fb, fx, 45, "FINISH", C_GOLD, 1);
    /* checkered flags on top */
    gfx_vline(fb, fx - 30, 34, 40, PIX15(30, 30, 30));
    gfx_fill_rect(fb, fx - 34, 34, 5, 4, C_WHITE);
    gfx_fill_rect(fb, fx - 29, 34, 4, 4, PIX15(4, 4, 4));
    gfx_vline(fb, fx + 27, 34, 40, PIX15(30, 30, 30));
    gfx_fill_rect(fb, fx + 27, 34, 5, 4, PIX15(4, 4, 4));
    gfx_fill_rect(fb, fx + 32, 34, 4, 4, C_WHITE);
}

static void draw_gate(uint16_t *fb, int i, int closed)
{
    int gy = LANE_Y(i);
    gfx_fill_rect(fb, 200, gy + 2, 6, 19, PIX15(24, 24, 28));
    gfx_vline(fb, 200, gy + 2, gy + 20, PIX15(31, 31, 31));
    gfx_vline(fb, 205, gy + 2, gy + 20, PIX15(12, 12, 16));
    gfx_hline(fb, 200, 205, gy + 2, PIX15(31, 31, 31));
    gfx_hline(fb, 200, 205, gy + 20, PIX15(12, 12, 16));
    gfx_fill_circle(fb, 203, gy, 3, PIX15(2, 2, 4));
    gfx_fill_circle(fb, 203, gy, 2, closed ? PIX15(31, 4, 4) : PIX15(6, 30, 8));
    gfx_pixel(fb, 202, gy - 1, closed ? PIX15(31, 18, 14) : PIX15(22, 31, 18));
}

void game_render_top(Game *g, uint16_t *fb)
{
    int x, k, i;
    int cam_px;
    int32_t leader = leader_dist(g);
    int order[NUM_HORSES];

    if (g->state == ST_TITLE) cam_px = g->title_cam_q8 >> 8;
    else if (g->state == ST_BET) cam_px = -BASE_X;
    else if (g->state == ST_RESULT) cam_px = px_of(RACE_DIST_Q) - BASE_X;
    else cam_px = px_of(leader) - BASE_X;

    /* ---- sky */
    gfx_gradient_rect(fb, 0, 0, 256, 62, PIX15(3, 8, 25), PIX15(16, 27, 31));
    gfx_fill_circle(fb, 214, 24, 9, PIX15(31, 28, 16));
    gfx_fill_circle(fb, 214, 24, 7, PIX15(31, 31, 22));

    /* ---- clouds (parallax 1/16) */
    for (k = 0; k < 4; k++) {
        int cx = (k * 95 + 40 - (cam_px >> 4)) % 360;
        if (cx < 0) cx += 360;
        cx -= 45;
        if (cx > -30 && cx < 290)
            sprite_cloud(fb, cx, 16 + (k * 11) % 16, (k & 1) ? 1 : 2, PIX15(30, 31, 31), PIX15(20, 25, 31));
    }

    /* ---- far hills */
    for (x = 0; x < 256; x++) {
        int idx = ((x + (cam_px >> 3)) >> 1) & 63;
        int y = 55 + ((int)SIN64[idx] * 6) / 128;
        gfx_vline(fb, x, y, 77, PIX15(10, 22, 21));
    }
    /* ---- near hills */
    for (x = 0; x < 256; x++) {
        int idx = ((x + (cam_px >> 2)) >> 1) & 63;
        int y = 61 + ((int)SIN64[idx] * 5) / 128;
        gfx_vline(fb, x, y, 77, PIX15(8, 25, 12));
    }

    /* ---- grandstands (parallax 0.35) */
    {
        int gs = (cam_px * 35) >> 8;
        for (k = -1; k < 6; k++) {
            int sx = k * 224 - gs;
            if (sx > -132 && sx < 256) draw_grandstand(fb, sx, 38 + ((k & 1) ? 2 : 0), 130, 32, k + 3);
        }
    }

    /* ---- trees (parallax 0.2) */
    {
        int base = ((cam_px * 51) >> 8) % 64;
        if (base < 0) base += 64;
        for (x = -base; x < 290; x += 64) {
            gfx_fill_rect(fb, x + 17, 70, 2, 7, PIX15(10, 6, 2));
            gfx_fill_circle(fb, x + 18, 69, 6, PIX15(4, 18, 8));
            gfx_fill_circle(fb, x + 18, 67, 5, PIX15(6, 24, 10));
            gfx_fill_circle(fb, x + 16, 65, 3, PIX15(8, 28, 12));
        }
    }

    /* ---- back rail fence */
    gfx_hline(fb, 0, 255, 70, C_WHITE);
    gfx_hline(fb, 0, 255, 71, PIX15(20, 22, 24));
    gfx_hline(fb, 0, 255, 75, C_WHITE);
    gfx_hline(fb, 0, 255, 76, PIX15(20, 22, 24));
    {
        int wx0 = (cam_px / 8) * 8 - 8;
        int wx;
        for (wx = wx0; wx < cam_px + 256 + 8; wx += 8) {
            int sx = wx - cam_px;
            gfx_fill_rect(fb, sx, 64, 2, 14, C_WHITE);
            gfx_vline(fb, sx + 2, 66, 77, PIX15(18, 20, 22));
        }
    }

    /* ---- turf with mowing stripes */
    for (x = 0; x < 256; x++) {
        int wx = cam_px + x;
        uint16_t c = ((wx >> 4) & 1) ? PIX15(8, 28, 11) : PIX15(6, 24, 9);
        gfx_vline(fb, x, TRACK_TOP, TRACK_BOT, c);
    }
    for (i = 0; i < NUM_HORSES; i++)
        gfx_hline(fb, 0, 255, LANE_Y(i), PIX15(11, 31, 14));
    gfx_hline(fb, 0, 255, TRACK_BOT, PIX15(4, 18, 7));

    /* ---- distance markers + finish line */
    for (k = 1; k <= 3; k++) {
        int sx = px_of(k * 200 * DIST_1M) - cam_px;
        if (sx > -20 && sx < 276) draw_marker(fb, sx, k * 200);
    }
    {
        int fx = px_of(RACE_DIST_Q) - cam_px;
        if (fx > -40 && fx < 300) draw_finish(fb, fx);
    }

    /* ---- starting gates (closed while betting and during the countdown) */
    if (g->state == ST_BET) {
        for (i = 0; i < NUM_HORSES; i++) draw_gate(fb, i, 1);
    } else if (g->state == ST_RACE && g->countdown_t > 0) {
        for (i = 0; i < NUM_HORSES; i++) draw_gate(fb, i, 1);
    } else if (g->state == ST_RACE && g->race_t < 55) {
        for (i = 0; i < NUM_HORSES; i++) draw_gate(fb, i, 0);
    }

    /* ---- horses */
    {
        static const int8_t title_off[NUM_HORSES] = { -40, 14, -20, 30, -6 };
        for (i = 0; i < NUM_HORSES; i++) {
            int ox, oy, frame;
            oy = LANE_Y(i) - 3;
            if (g->state == ST_TITLE) {
                ox = BASE_X + title_off[i];
                frame = ((g->state_t >> 2) + i) & 3;
            } else if (g->state == ST_BET) {
                ox = BASE_X;
                frame = ((g->state_t >> 3) + i) & 3;
            } else {
                Runner *r = &g->r[i];
                ox = BASE_X + px_of(r->dist - leader);
                frame = r->frame;
            }
            if (ox > -40 && ox < 300)
                sprite_horse(fb, ox, oy, frame, &HORSE_COLORS[i], i + 1);
        }
    }

    /* ---- sprint dust particles */
    for (i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &g->particles[i];
        if (p->life <= 0) continue;
        int sx = BASE_X + px_of(p->wx - leader);
        if (sx < -6 || sx > 262) continue;
        int rad = 1 + (p->life * p->size) / p->life0;
        uint16_t c = gfx_mix(PIX15(28, 24, 16), PIX15(7, 26, 10), 16 - (p->life * 16) / p->life0);
        gfx_fill_circle(fb, sx, p->y >> 2, rad, c);
    }

    /* ---- picked horse marker */
    if (g->state == ST_BET) {
        int ay = LANE_Y(g->sel) - 13 + (((g->state_t >> 3) & 1) ? 2 : 0);
        int ax = BASE_X + 17;
        int tw = gfx_text_width(HORSE_NAMES[g->sel], 1);
        gfx_fill_round_rect(fb, ax - tw / 2 - 3, ay - 13, tw + 7, 11, 3, PIX15(2, 3, 10));
        gfx_round_rect(fb, ax - tw / 2 - 3, ay - 13, tw + 7, 11, 3, PIX15(2, 3, 10), C_GOLD_DK);
        sprite_arrow_down(fb, ax, ay, C_GOLD, C_GOLD_DK);
        gfx_text(fb, ax - tw / 2 + 1, ay - 11, HORSE_NAMES[g->sel], HORSE_ACCENT[g->sel], 1);
    } else if (g->state == ST_RACE && g->countdown_t == 0) {
        Runner *pr = &g->r[g->sel];
        int ox = BASE_X + px_of(pr->dist - leader);
        if (ox > -20 && ox < 290)
            sprite_arrow_down(fb, ox + 17, LANE_Y(g->sel) - 12, C_GOLD, C_GOLD_DK);
    }

    /* ---- foreground apron + rail */
    gfx_fill_rect(fb, 0, 184, 256, 8, PIX15(4, 17, 7));
    gfx_hline(fb, 0, 255, 185, PIX15(28, 28, 28));
    gfx_hline(fb, 0, 255, 186, PIX15(13, 15, 15));
    {
        int wx0 = (cam_px / 16) * 16 - 16;
        int wx;
        for (wx = wx0; wx < cam_px + 256 + 16; wx += 16) {
            int sx = wx - cam_px + 8;
            gfx_fill_rect(fb, sx, 184, 3, 8, C_WHITE);
            gfx_vline(fb, sx + 3, 184, 191, PIX15(18, 20, 22));
        }
    }

    /* ---- top HUD bar */
    if (g->state == ST_BET || g->state == ST_RACE || g->state == ST_RESULT) {
        char buf[32];
        gfx_fill_rect(fb, 0, 0, 256, 12, PIX15(2, 3, 8));
        gfx_hline(fb, 0, 255, 11, PIX15(9, 12, 24));
        buf[0] = 0; str_cat(buf, "RACE "); str_cat_int(buf, g->race_no);
        gfx_text(fb, 4, 2, buf, C_WHITE, 1);

        if (g->state == ST_RACE) {
            if (g->countdown_t > 0) {
                gfx_text_center(fb, 100, 2, "800M", PIX15(18, 22, 32), 1);
                gfx_text_right(fb, 252, 2, "GOOD LUCK!", C_GOLD, 1);
            } else {
                int cs = (g->race_t * 100) / 60;
                buf[0] = 0; str_cat(buf, "T "); str_cat_time(buf, cs);
                gfx_text_center(fb, 100, 2, buf, C_YELLOW, 1);
                rank_order(g, order);
                buf[0] = 0; str_cat(buf, "1ST "); str_cat(buf, HORSE_NAMES[order[0]]);
                gfx_text_right(fb, 252, 2, buf, C_GOLD, 1);
            }
        } else if (g->state == ST_BET) {
            gfx_text_center(fb, 112, 2, "800M DERBY", PIX15(16, 20, 30), 1);
            buf[0] = 0; str_cat(buf, "PICK "); str_cat(buf, HORSE_NAMES[g->sel]);
            gfx_text_right(fb, 252, 2, buf, C_GOLD, 1);
        } else {
            gfx_text_right(fb, 252, 2, "FINISHED", C_GOLD, 1);
        }
    }

    /* ---- countdown overlay */
    if (g->state == ST_RACE) {
        if (g->countdown_t > 0) {
            int sec = (g->countdown_t + 59) / 60;
            char nb[2];
            nb[0] = (char)('0' + sec); nb[1] = 0;
            /* little flash as each second starts */
            int flash = (g->countdown_t % 60) > 48;
            gfx_round_rect(fb, 48, 36, 104, 82, 8, PIX15(3, 5, 14), C_GOLD);
            gfx_round_rect(fb, 49, 37, 102, 80, 7, PIX15(3, 5, 14), PIX15(10, 14, 28));
            gfx_text_center_shadow(fb, 100, 44, nb, flash ? C_WHITE : C_YELLOW, C_GOLD_DK, 6);
            gfx_text_center(fb, 100, 102, "GET READY!", C_WHITE, 1);
        } else if (g->race_t <= 48) {
            int sc = g->race_t < 30 ? 5 : 4;
            gfx_round_rect(fb, 48, 48, 104, 56, 8, PIX15(3, 5, 14), PIX15(16, 31, 16));
            gfx_round_rect(fb, 49, 49, 102, 54, 7, PIX15(3, 5, 14), PIX15(10, 22, 14));
            gfx_text_center_shadow(fb, 100, 58, "GO!", PIX15(20, 31, 18), PIX15(2, 8, 4), sc);
        }
    }
}

/* ================================================================= BOTTOM */
static void draw_sound_icon(uint16_t *fb, const Game *g, int x, int y)
{
    gfx_fill_round_rect(fb, x, y, 22, 14, 3, PIX15(6, 9, 22));
    gfx_round_rect(fb, x, y, 22, 14, 3, PIX15(6, 9, 22), PIX15(14, 20, 38));
    sprite_speaker(fb, x + 3, y + 1, g->sound_on, C_WHITE, PIX15(15, 17, 26));
}

static void render_bottom_title(Game *g, uint16_t *fb)
{
    int i, k;
    char buf[40];

    gfx_gradient_rect(fb, 0, 0, 256, 192, PIX15(3, 5, 18), PIX15(2, 15, 13));

    /* twinkling stars */
    for (k = 0; k < 26; k++) {
        int sx = (k * 97 + 13) % 250 + 3;
        int sy = (k * 53 + 7) % 84 + 4;
        int tw = (g->state_t / 6 + k * 5) % 14;
        if (tw < 9) gfx_pixel(fb, sx, sy, tw < 4 ? PIX15(31, 31, 22) : PIX15(12, 16, 24));
    }
    /* logo */
    gfx_text_center_shadow(fb, 128, 24, "DERBY DS", C_GOLD, PIX15(16, 6, 2), 3);
    gfx_text_center(fb, 128, 26, "DERBY DS", PIX15(31, 30, 16), 3);
    gfx_text_center(fb, 128, 50, "HORSE RACING SIMULATOR", PIX15(18, 28, 30), 1);

    /* the five runners' colours with saddle numbers */
    for (i = 0; i < NUM_HORSES; i++) {
        int cx = 48 + i * 40;
        int cy = 74;
        gfx_fill_circle(fb, cx, cy, 9, HORSE_COLORS[i].cloth);
        gfx_circle(fb, cx, cy, 9, C_WHITE);
        buf[0] = (char)('1' + i); buf[1] = 0;
        gfx_text(fb, cx - 2, cy - 3, buf, HORSE_COLORS[i].ink, 1);
    }

    /* start prompt (blinks) */
    if (((g->state_t / 22) & 1) == 0)
        gfx_text_center_shadow(fb, 128, 100, "PRESS X OR START TO PLAY", C_YELLOW, C_INK, 1);
    else
        gfx_text_center(fb, 128, 100, "PRESS X OR START TO PLAY", PIX15(24, 22, 8), 1);

    /* session stats box */
    gfx_round_rect(fb, 30, 116, 196, 46, 6, PIX15(4, 8, 22), PIX15(12, 18, 40));
    buf[0] = 0; str_cat(buf, "BANK "); str_cat_comma(buf, g->bank); str_cat(buf, " G");
    gfx_text(fb, 42, 124, buf, C_WHITE, 1);
    buf[0] = 0; str_cat(buf, "RACES "); str_cat_int(buf, g->races); str_cat(buf, "   WINS "); str_cat_int(buf, g->wins);
    gfx_text(fb, 42, 135, buf, PIX15(18, 26, 30), 1);
    buf[0] = 0; str_cat(buf, "BEST "); str_cat_comma(buf, g->best); str_cat(buf, " G");
    gfx_text(fb, 42, 146, buf, C_GOLD, 1);

    buf[0] = 0; str_cat(buf, "SELECT: SOUND "); str_cat(buf, g->sound_on ? "ON" : "OFF");
    gfx_text_center(fb, 128, 169, buf, PIX15(16, 20, 30), 1);
    gfx_text_center(fb, 128, 180, "V1.0.1", PIX15(12, 16, 24), 1);
}

static void stat_bar(uint16_t *fb, int x, int y, int w, int val, uint16_t col)
{
    int fw = (w * val) / 100;
    if (fw > w) fw = w;
    if (fw < 1) fw = 1;
    gfx_fill_rect(fb, x, y, w, 5, PIX15(2, 3, 8));
    gfx_fill_rect(fb, x, y, fw, 5, col);
    gfx_hline(fb, x, x + w - 1, y + 5 - 1, gfx_shade(col, 12, 16));
}

static void render_bottom_bet(Game *g, uint16_t *fb)
{
    int i, k;
    char buf[48];
    static const char *BTN[4] = { "-100", "+100", "HALF", "ALL" };
    int minb = g->bank < MIN_BET ? g->bank : MIN_BET;

    gfx_gradient_rect(fb, 0, 0, 256, 192, PIX15(2, 4, 13), PIX15(2, 9, 11));

    /* header */
    gfx_fill_rect(fb, 0, 0, 256, 18, PIX15(1, 2, 7));
    gfx_hline(fb, 0, 255, 17, PIX15(11, 16, 30));
    gfx_text(fb, 4, 1, "BANK", PIX15(14, 18, 28), 1);
    buf[0] = 0; str_cat_comma(buf, g->bank); str_cat(buf, "G");
    gfx_text(fb, 4, 9, buf, C_WHITE, 1);
    buf[0] = 0; str_cat(buf, "BET "); str_cat_comma(buf, g->bet); str_cat(buf, "G");
    gfx_text_center(fb, 124, 2, buf, C_YELLOW, 2);
    draw_sound_icon(fb, g, 230, 2);

    /* horse rows */
    for (i = 0; i < NUM_HORSES; i++) {
        Runner *r = &g->r[i];
        int y0 = ROW_Y0 + i * ROW_STEP;
        int selected = (i == g->sel);
        uint16_t bg = selected ? C_PANEL_HI : C_PANEL;
        uint16_t bd = selected ? C_GOLD : C_BORDER;
        gfx_round_rect(fb, ROW_X, y0, ROW_W, ROW_H, 5, bg, bd);

        /* number badge */
        gfx_fill_circle(fb, 20, y0 + 11, 9, HORSE_COLORS[i].cloth);
        gfx_circle(fb, 20, y0 + 11, 9, selected ? C_WHITE : PIX15(16, 20, 30));
        buf[0] = (char)('1' + i); buf[1] = 0;
        gfx_text(fb, 18, y0 + 8, buf, HORSE_COLORS[i].ink, 1);
        /* name */
        gfx_text(fb, 31, y0 + 2, HORSE_NAMES[i], selected ? C_WHITE : C_LGRAY, 1);
        /* form (last 3 results) */
        for (k = 0; k < 3; k++) {
            char fc = '-';
            uint16_t fcol = PIX15(10, 12, 20);
            if (r->hist[k] == 1) { fc = 'W'; fcol = PIX15(10, 30, 12); }
            else if (r->hist[k] == 2) { fc = 'L'; fcol = PIX15(28, 9, 8); }
            buf[0] = fc; buf[1] = 0;
            gfx_text(fb, 32 + k * 6, y0 + 12, buf, fcol, 1);
        }
        /* stat bars */
        gfx_text(fb, 104, y0 + 2, "SPD", PIX15(22, 24, 34), 1);
        stat_bar(fb, 122, y0 + 3, 68, r->spd, C_ORANGE);
        gfx_text(fb, 104, y0 + 9, "STA", PIX15(22, 24, 34), 1);
        stat_bar(fb, 122, y0 + 10, 68, r->sta, C_GREEN);
        gfx_text(fb, 104, y0 + 16, "LCK", PIX15(22, 24, 34), 1);
        stat_bar(fb, 122, y0 + 17, 68, r->lck, C_CYAN);
        /* odds */
        buf[0] = 'x'; buf[1] = (char)('0' + r->odds10 / 10); buf[2] = '.';
        buf[3] = (char)('0' + r->odds10 % 10); buf[4] = 0;
        gfx_text_center_shadow(fb, 222, y0 + 4, buf, C_YELLOW, C_INK, 2);
    }

    /* bet buttons */
    for (k = 0; k < 4; k++) {
        int bx = 4 + k * 63;
        int enabled = 1;
        if (g->bank <= 0) enabled = 0;
        else if (k == 0 || k == 2) enabled = (g->bet > minb);
        else enabled = (g->bet < g->bank);
        uint16_t fill = enabled ? PIX15(14, 22, 44) : PIX15(5, 7, 14);
        uint16_t bd = enabled ? PIX15(24, 34, 62) : PIX15(8, 11, 20);
        uint16_t tc = enabled ? C_WHITE : PIX15(11, 13, 20);
        gfx_round_rect(fb, bx, 139, 60, 24, 5, fill, bd);
        gfx_text_center(fb, bx + 30, 147, BTN[k], tc, 1);
    }

    /* big action button */
    if (g->bank <= 0) {
        gfx_round_gradient(fb, 4, 165, 248, 26, 7, PIX15(31, 28, 8), PIX15(23, 14, 2), C_WHITE);
        gfx_text_center(fb, 128, 171, "REFILL +500G", PIX15(10, 4, 0), 2);
    } else {
        int ready = (g->bet > 0);
        gfx_round_gradient(fb, 4, 165, 248, 26, 7,
                           ready ? PIX15(12, 31, 14) : PIX15(8, 12, 14),
                           ready ? PIX15(3, 19, 8) : PIX15(4, 7, 8),
                           ready ? C_WHITE : PIX15(16, 20, 22));
        gfx_text_center_shadow(fb, 128, 171, "START RACE (X)", ready ? C_WHITE : PIX15(14, 16, 18), PIX15(1, 6, 2), 2);
    }
}

static void render_bottom_race(Game *g, uint16_t *fb)
{
    int k, i;
    char buf[48];
    int order[NUM_HORSES];
    int32_t leader = leader_dist(g);

    gfx_gradient_rect(fb, 0, 0, 256, 192, PIX15(2, 4, 13), PIX15(2, 9, 11));

    /* header */
    gfx_fill_rect(fb, 0, 0, 256, 18, PIX15(1, 2, 7));
    gfx_hline(fb, 0, 255, 17, PIX15(11, 16, 30));
    buf[0] = 0; str_cat(buf, "RACE "); str_cat_int(buf, g->race_no);
    gfx_text(fb, 4, 1, buf, C_WHITE, 1);
    gfx_text(fb, 4, 9, HORSE_NAMES[g->sel], HORSE_ACCENT[g->sel], 1);
    if (g->countdown_t > 0) {
        gfx_text_center(fb, 122, 2, "GET READY", PIX15(18, 22, 34), 2);
    } else {
        int cs = (g->race_t * 100) / 60;
        buf[0] = 0; str_cat_time(buf, cs); str_cat(buf, "S");
        gfx_text_center(fb, 126, 2, buf, C_YELLOW, 2);
    }
    draw_sound_icon(fb, g, 230, 2);

    /* live standings */
    rank_order(g, order);
    for (k = 0; k < NUM_HORSES; k++) {
        i = order[k];
        Runner *r = &g->r[i];
        int y0 = 20 + k * 22;
        int picked = (i == g->sel);
        gfx_round_rect(fb, 6, y0, 246, 21, 4, picked ? C_PANEL_HI : PIX15(4, 7, 16),
                       picked ? C_GOLD : PIX15(10, 14, 26));
        /* rank badge */
        uint16_t bcol = (k == 0) ? PIX15(31, 26, 4) : (k == 1) ? PIX15(24, 26, 30)
                        : (k == 2) ? PIX15(23, 12, 4) : PIX15(10, 12, 18);
        gfx_fill_circle(fb, 19, y0 + 10, 8, bcol);
        buf[0] = (char)('1' + k); buf[1] = 0;
        gfx_text(fb, 17, y0 + 7, buf, (k < 3) ? C_INK : PIX15(20, 22, 28), 1);
        /* name */
        gfx_text(fb, 32, y0 + 3, HORSE_NAMES[i], picked ? C_WHITE : PIX15(24, 26, 32), 1);
        /* progress bar */
        gfx_fill_rect(fb, 104, y0 + 8, 88, 5, PIX15(2, 3, 8));
        int pw = (int)((r->dist * 88) / RACE_DIST_Q);
        if (pw < 1) pw = 1;
        if (pw > 88) pw = 88;
        gfx_fill_rect(fb, 104, y0 + 8, pw, 5, HORSE_ACCENT[i]);
        gfx_hline(fb, 104, 104 + pw - 1, y0 + 8, gfx_mix(HORSE_ACCENT[i], C_WHITE, 8));
        /* gap / time */
        if (g->countdown_t > 0) {
            gfx_text_right(fb, 250, y0 + 7, "---", PIX15(16, 20, 30), 1);
        } else if (r->finished) {
            buf[0] = 0; str_cat_time(buf, (int)r->finish_cs); str_cat(buf, "S");
            gfx_text_right(fb, 250, y0 + 7, buf, C_WHITE, 1);
        } else if (r->dist >= leader) {
            gfx_text_right(fb, 250, y0 + 7, "LEAD", C_GOLD, 1);
        } else {
            int dq = leader - r->dist;         /* Q12 metres behind */
            int dm = (int)((dq * 10) / DIST_1M); /* tenths of a metre */
            buf[0] = '+'; buf[1] = (char)('0' + (dm / 10) % 100);
            if (dm / 10 >= 10) { buf[1] = (char)('0' + (dm / 100)); buf[2] = (char)('0' + ((dm / 10) % 10)); buf[3] = '.'; buf[4] = (char)('0' + dm % 10); buf[5] = 'M'; buf[6] = 0; }
            else { buf[2] = '.'; buf[3] = (char)('0' + dm % 10); buf[4] = 'M'; buf[5] = 0; }
            gfx_text_right(fb, 250, y0 + 7, buf, PIX15(20, 24, 32), 1);
        }
    }

    /* cheer panel */
    if (g->countdown_t > 0) {
        gfx_round_rect(fb, 6, 132, 244, 58, 8, PIX15(5, 7, 16), PIX15(13, 17, 32));
        gfx_text_center(fb, 128, 143, "GET READY...", PIX15(22, 24, 32), 2);
        gfx_text_center(fb, 128, 166, "HOLD YOUR CHEER FOR THE START!", PIX15(13, 16, 26), 1);
    } else {
        int ready = (g->cheer_q8 >= FULL_Q8);
        uint16_t bd = ready ? (((g->state_t >> 4) & 1) ? C_WHITE : PIX15(31, 31, 16)) : PIX15(16, 20, 36);
        if (g->cheer_flash > 0 && (g->cheer_flash & 2)) bd = C_RED;
        gfx_round_gradient(fb, 6, 132, 244, 58, 8,
                           ready ? PIX15(31, 28, 8) : PIX15(9, 14, 30),
                           ready ? PIX15(24, 14, 2) : PIX15(4, 6, 15), bd);
        if (ready) gfx_text_center_shadow(fb, 128, 138, "CHEER! (X / O)", PIX15(10, 4, 0), PIX15(31, 31, 16), 2);
        else gfx_text_center(fb, 128, 138, "CHARGING", PIX15(18, 22, 36), 2);
        /* gauge */
        gfx_fill_round_rect(fb, 20, 162, 216, 14, 4, PIX15(2, 3, 8));
        {
            int gw = (g->cheer_q8 * 212) / FULL_Q8;
            if (gw > 2) {
                uint16_t gc = ready ? PIX15(31, 31, 22) : (g->cheer_q8 > 20000 ? PIX15(31, 26, 6) : PIX15(8, 24, 14));
                gfx_fill_round_rect(fb, 22, 164, gw, 10, 3, gc);
            }
        }
        gfx_round_rect_line(fb, 20, 162, 216, 14, 4, PIX15(20, 26, 48));
        if (ready) gfx_text_center(fb, 128, 180, "BOOST READY - PRESS X / O / L / R", PIX15(12, 6, 0), 1);
        else gfx_text_center(fb, 128, 180, "RECHARGING CHEER POWER", PIX15(14, 18, 30), 1);
    }
}

static void render_bottom_result(Game *g, uint16_t *fb)
{
    int k, i;
    char buf[48];
    int order[NUM_HORSES];
    int won = (g->winner == g->sel);

    gfx_gradient_rect(fb, 0, 0, 256, 192, PIX15(2, 4, 13), PIX15(2, 11, 9));

    gfx_text_center(fb, 128, 2, "WINNER", PIX15(16, 18, 26), 1);
    gfx_text_center_shadow(fb, 128, 11, HORSE_NAMES[g->winner], won ? PIX15(31, 30, 14) : C_WHITE, PIX15(8, 6, 12), 2);

    buf[0] = 0;
    if (won) { str_cat(buf, "+"); str_cat_int(buf, g->last_profit); str_cat(buf, "G  WIN!"); }
    else { str_cat_int(buf, g->last_profit); str_cat(buf, "G  LOSS"); }
    gfx_text_center_shadow(fb, 128, 30, buf, won ? PIX15(12, 31, 14) : PIX15(31, 12, 9), PIX15(2, 2, 4), 2);

    /* final rankings */
    rank_order(g, order);
    for (k = 0; k < NUM_HORSES; k++) {
        i = order[k];
        Runner *r = &g->r[i];
        int y0 = 48 + k * 13;
        int picked = (i == g->sel);
        if (picked) {
            gfx_fill_round_rect(fb, 3, y0 - 1, 250, 12, 3, PIX15(10, 15, 36));
            gfx_round_rect(fb, 3, y0 - 1, 250, 12, 3, PIX15(10, 15, 36), C_GOLD);
        } else if (k == 0) {
            gfx_fill_round_rect(fb, 3, y0 - 1, 250, 12, 3, PIX15(14, 12, 4));
        }
        uint16_t bcol = (k == 0) ? PIX15(31, 26, 4) : (k == 1) ? PIX15(24, 26, 30)
                        : (k == 2) ? PIX15(23, 12, 4) : PIX15(10, 12, 18);
        gfx_fill_circle(fb, 14, y0 + 4, 5, bcol);
        buf[0] = (char)('1' + k); buf[1] = 0;
        gfx_text(fb, 13, y0 + 1, buf, (k < 3) ? C_INK : PIX15(20, 22, 28), 1);
        gfx_text(fb, 24, y0, HORSE_NAMES[i], picked ? C_GOLD : (k == 0 ? C_YELLOW : C_LGRAY), 1);
        buf[0] = 0; str_cat_time(buf, (int)r->finish_cs); str_cat(buf, "S");
        gfx_text_right(fb, 250, y0, buf, picked ? C_WHITE : PIX15(22, 24, 30), 1);
    }

    /* session line */
    buf[0] = 0; str_cat(buf, "BANK "); str_cat_comma(buf, g->bank); str_cat(buf, "G");
    gfx_text(fb, 6, 117, buf, C_WHITE, 1);
    buf[0] = 0; str_cat(buf, "R"); str_cat_int(buf, g->races); str_cat(buf, " W"); str_cat_int(buf, g->wins);
    gfx_text_center(fb, 128, 117, buf, PIX15(20, 26, 34), 1);
    buf[0] = 0; str_cat(buf, "BEST "); str_cat_comma(buf, g->best); str_cat(buf, "G");
    gfx_text_right(fb, 250, 117, buf, C_GOLD, 1);

    /* winning horse trots in the middle */
    sprite_horse(fb, 111, 126, (g->state_t >> 2) & 3, &HORSE_COLORS[g->winner], g->winner + 1);

    /* next race button */
    gfx_round_gradient(fb, 4, 156, 248, 33, 8, PIX15(12, 31, 14), PIX15(3, 19, 8), C_WHITE);
    gfx_text_center_shadow(fb, 128, 165, "NEXT RACE (X / O)", C_WHITE, PIX15(1, 6, 2), 2);

    /* confetti on a win */
    if (won) {
        static const uint16_t cc[5] = { PIX15(31, 8, 8), PIX15(31, 26, 6), PIX15(8, 28, 12), PIX15(10, 22, 31), PIX15(31, 14, 28) };
        for (k = 0; k < 14; k++) {
            int cx = (k * 73 + 19) % 252 + 2;
            int cy = ((k * 41 + 11) + g->confetti_t * (1 + (k & 1))) % 150;
            gfx_fill_rect(fb, cx, cy, 2, 2, cc[k % 5]);
        }
    }
}

void game_render_bottom(Game *g, uint16_t *fb)
{
    switch (g->state) {
        case ST_TITLE:  render_bottom_title(g, fb); break;
        case ST_BET:    render_bottom_bet(g, fb); break;
        case ST_RACE:   render_bottom_race(g, fb); break;
        case ST_RESULT: render_bottom_result(g, fb); break;
        default:        gfx_clear(fb, C_NAVY); break;
    }
}
