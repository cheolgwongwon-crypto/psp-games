/*
 * game.c - TREVOR PET DS: 민트 '트래버(ㅌ)' 다락방 다마고치
 *
 * Hardware-free game logic and software renderers for both 256x192 screens.
 * The exact same file is compiled for the Nintendo DSi (libnds) and for the
 * host preview harness (tools/preview.c).
 *
 * Layout
 *   top screen    : cozy mint attic room with Trevor (or the mini-game field)
 *   bottom screen : retro touch tamagotchi console (stats, 6 action buttons,
 *                   title card, stats popup, mini-game controls)
 */
#include "game.h"
#include "sprites.h"

/* ============================================================ palette */

/* --- attic room --- */
#define C_WALL_TOP    PIX15(20, 28, 26)
#define C_WALL_BOT    PIX15(17, 26, 24)
#define C_WALL_STRIPE PIX15(18, 27, 25)
#define C_WOOD_LT     PIX15(23, 17, 10)
#define C_WOOD_MID    PIX15(19, 13, 7)
#define C_WOOD_DK     PIX15(13, 8, 5)
#define C_WOOD_DKST   PIX15(9, 6, 3)
#define C_FLOOR_LT    PIX15(22, 15, 8)
#define C_FLOOR_DK    PIX15(18, 11, 6)
#define C_FLOOR_SEAM  PIX15(15, 9, 5)
#define C_RUG         PIX15(30, 28, 25)
#define C_RUG_RIM     PIX15(26, 24, 19)
#define C_CUSHION     PIX15(30, 28, 24)
#define C_CUSHION_DK  PIX15(24, 20, 15)
#define C_CUSHION_CRL PIX15(27, 15, 12)
#define C_CUSHION_TL  PIX15(11, 22, 20)
#define C_BAG         PIX15(11, 22, 20)
#define C_BAG_HI      PIX15(15, 26, 24)
#define C_BAG_DK      PIX15(7, 17, 15)
#define C_MONEY       PIX15(15, 26, 17)
#define C_MONEY_DK    PIX15(9, 19, 11)
#define C_SKY_TOP     PIX15(14, 24, 30)
#define C_SKY_BOT     PIX15(25, 29, 31)
#define C_SUN         PIX15(31, 27, 12)
#define C_SUN_GLOW    PIX15(31, 29, 21)
#define C_CLOUD_DAY   PIX15(31, 31, 31)
#define C_NIGHT_TOP   PIX15(3, 4, 11)
#define C_NIGHT_BOT   PIX15(6, 8, 17)
#define C_MOON        PIX15(31, 29, 22)
#define C_STARW       PIX15(31, 31, 30)
#define C_HOUSE_WALL  PIX15(28, 26, 21)
#define C_HOUSE_ROOF  PIX15(22, 10, 7)
#define C_HOUSE_WIN   PIX15(31, 26, 13)
#define C_HILL        PIX15(8, 22, 9)
#define C_HILL_DK     PIX15(6, 16, 7)
#define C_BULB        PIX15(31, 27, 15)
#define C_BULB_GLOW   PIX15(28, 20, 8)
#define C_WIRE        PIX15(7, 5, 4)
#define C_GOLD        PIX15(31, 25, 7)
#define C_GOLD_HI     PIX15(31, 29, 19)
#define C_GOLD_DK     PIX15(24, 18, 4)
#define C_GOLD_LINE   PIX15(13, 8, 2)
#define C_TREE        PIX15(8, 19, 11)
#define C_TREE_HI     PIX15(12, 25, 14)
#define C_TREE_DK     PIX15(5, 14, 8)
#define C_GIFT        PIX15(27, 9, 9)
#define C_GIFT_HI     PIX15(31, 17, 15)
#define C_CORK        PIX15(26, 22, 16)
#define C_CORK_FRAME  PIX15(17, 11, 6)
#define C_NOTE_Y      PIX15(31, 28, 17)
#define C_NOTE_B      PIX15(20, 26, 29)
#define C_NOTE_P      PIX15(31, 22, 25)
#define C_NOTE_W      PIX15(31, 30, 28)
#define C_PIN         PIX15(30, 8, 8)
#define C_CRT         PIX15(29, 28, 25)
#define C_CRT_SH      PIX15(23, 22, 19)
#define C_SCR_TOP     PIX15(11, 22, 30)
#define C_SCR_BOT     PIX15(6, 15, 26)
#define C_TASKBAR     PIX15(17, 18, 24)
#define C_WIN_R       PIX15(31, 8, 6)
#define C_WIN_G       PIX15(10, 24, 8)
#define C_WIN_B       PIX15(6, 16, 29)
#define C_WIN_Y       PIX15(31, 26, 8)
#define C_KEY         PIX15(27, 26, 30)
#define C_KEY_SH      PIX15(20, 19, 24)
#define C_KEY_PINK    PIX15(31, 12, 19)
#define C_KEY_PINK_HI PIX15(31, 20, 25)
#define C_LAMP_LIT    PIX15(31, 28, 18)
#define C_LAMP_LIT_HI PIX15(31, 30, 25)
#define C_LAMP_OFF    PIX15(13, 12, 17)
#define C_LAMP_BASE   PIX15(21, 19, 14)
#define C_DUST        PIX15(15, 14, 17)
#define C_DUST_HI     PIX15(21, 20, 23)

/* --- attic wallpaper themes (v1.1.0 shop) --- */
typedef struct {
    uint16_t wall_top, wall_bot, wall_stripe;
    uint16_t floor_lt, floor_dk, floor_seam;
    uint16_t rug, rug_rim;
    uint16_t cushion, cushion_dk, cushion_crl, cushion_tl;
    uint16_t bag, bag_hi, bag_dk;
} RoomPal;

static const RoomPal room_pals[THEME_COUNT] = {
    /* MINT - classic Trevor mint attic */
    {
        PIX15(20, 28, 26), PIX15(17, 26, 24), PIX15(18, 27, 25),
        PIX15(22, 15, 8),  PIX15(18, 11, 6),  PIX15(15, 9, 5),
        PIX15(30, 28, 25), PIX15(26, 24, 19),
        PIX15(30, 28, 24), PIX15(24, 20, 15), PIX15(27, 15, 12), PIX15(11, 22, 20),
        PIX15(11, 22, 20), PIX15(15, 26, 24), PIX15(7, 17, 15)
    },
    /* BERRY - cozy pink berry pastel room */
    {
        PIX15(29, 20, 26), PIX15(25, 16, 22), PIX15(31, 22, 28),
        PIX15(25, 17, 11), PIX15(20, 12, 8),  PIX15(16, 9, 6),
        PIX15(31, 27, 29), PIX15(27, 19, 24),
        PIX15(31, 25, 28), PIX15(24, 16, 20), PIX15(31, 13, 21), PIX15(14, 24, 23),
        PIX15(25, 11, 21), PIX15(30, 18, 27), PIX15(17, 6, 13)
    },
    /* NIGHT - retro purple-indigo gamer attic */
    {
        PIX15(12, 10, 27), PIX15(8, 8, 22),   PIX15(16, 13, 31),
        PIX15(15, 13, 22), PIX15(10, 8, 16),  PIX15(7, 6, 11),
        PIX15(23, 19, 31), PIX15(15, 12, 23),
        PIX15(26, 22, 32), PIX15(16, 13, 24), PIX15(31, 11, 24), PIX15(8, 25, 28),
        PIX15(10, 14, 29), PIX15(19, 25, 31), PIX15(5, 7, 17)
    },
    /* GOLD - golden 420 luxury attic */
    {
        PIX15(29, 22, 9),  PIX15(26, 18, 6),  PIX15(31, 25, 12),
        PIX15(24, 18, 9),  PIX15(19, 12, 5),  PIX15(14, 9, 3),
        PIX15(31, 27, 15), PIX15(26, 20, 7),
        PIX15(31, 28, 18), PIX15(24, 18, 8),  PIX15(31, 13, 14), PIX15(11, 25, 23),
        PIX15(23, 18, 6),  PIX15(31, 26, 12), PIX15(14, 10, 3)
    }
};

static const RoomPal *room_pal(const Game *g)
{
    int t = g->theme;
    if (t < 0 || t >= THEME_COUNT) t = THEME_MINT;
    return &room_pals[t];
}

/* --- Trevor the mint ㅌ --- */
#define C_PET_HI      PIX15(7, 27, 23)      /* #3CE0C0 */
#define C_PET_BODY    PIX15(3, 22, 19)      /* #1CB89B */
#define C_PET_LO      PIX15(2, 17, 15)
#define C_PET_LINE    PIX15(2, 15, 13)      /* #0D7F6B */
#define C_PET_GLOSS   PIX15(19, 31, 29)
#define C_PET_EYE     PIX15(2, 4, 5)
#define C_PET_EYE2    PIX15(4, 8, 9)
#define C_WHITE       PIX15(31, 31, 31)
#define C_BLUSH       gfx_mix(C_PET_BODY, PIX15(31, 13, 20), 10)
#define C_MOUTH       PIX15(1, 8, 7)
#define C_TONGUE      PIX15(31, 15, 19)
#define C_EGG_HI      PIX15(31, 31, 30)
#define C_EGG         PIX15(27, 31, 29)
#define C_EGG_LO      PIX15(20, 29, 26)
#define C_EGG_SPECK   PIX15(7, 27, 23)
#define C_EGG_SPECK2  PIX15(3, 22, 19)
#define C_CROWN_BODY  PIX15(31, 25, 7)
#define C_CROWN_HI    PIX15(31, 29, 19)
#define C_CROWN_LO    PIX15(24, 18, 4)
#define C_CROWN_LINE  PIX15(13, 8, 2)
#define C_PHONE_BODY  PIX15(9, 11, 19)
#define C_PHONE_HI    PIX15(17, 19, 28)
#define C_PHONE_LINE  PIX15(3, 4, 8)
#define C_SHADE_FRAME PIX15(5, 26, 23)
#define C_SHADE_LENS  PIX15(3, 10, 13)
#define C_SHADE_GLINT PIX15(22, 31, 29)
#define C_JEWEL_R     PIX15(31, 6, 8)
#define C_JEWEL_B     PIX15(8, 16, 30)
#define C_JEWEL_G     PIX15(8, 26, 16)
#define C_CAKE        PIX15(31, 29, 24)
#define C_CARROT      PIX15(31, 17, 5)
#define C_CARROT_HI   PIX15(31, 25, 10)
#define C_LEAF        PIX15(9, 24, 11)

/* --- v1.3.0 accessory colours --- */
#define C_CAT_FUR     PIX15(6, 24, 21)
#define C_CAT_HI      PIX15(16, 31, 28)
#define C_CAT_IN      PIX15(31, 17, 22)
#define C_WIZ_BODY    PIX15(16, 8, 30)
#define C_WIZ_HI      PIX15(25, 18, 31)
#define C_WIZ_LO      PIX15(8, 3, 17)
#define C_RIBBON_B    PIX15(31, 10, 19)
#define C_RIBBON_HI   PIX15(31, 20, 26)
#define C_RIBBON_LO   PIX15(20, 5, 11)
#define C_HELM_TINT   PIX15(19, 29, 31)
#define C_HELM_WHITE  PIX15(28, 31, 31)
#define C_HELM_DK     PIX15(8, 15, 22)
#define C_HALO        PIX15(31, 28, 12)
#define C_HALO_HI     PIX15(31, 31, 25)

/* --- v1.3.0 hidden evolution palettes --- */
#define C_SPACE_HI    PIX15(24, 21, 31)
#define C_SPACE_BODY  PIX15(12, 10, 25)
#define C_SPACE_LO    PIX15(6, 5, 15)
#define C_SPACE_LINE  PIX15(3, 2, 9)
#define C_CYBER_HI    PIX15(7, 31, 28)
#define C_CYBER_BODY  PIX15(4, 12, 20)
#define C_CYBER_LO    PIX15(2, 6, 11)
#define C_CYBER_LINE  PIX15(24, 7, 24)
#define C_CYBER_NEON  PIX15(7, 31, 29)
#define C_CYBER_PINK  PIX15(31, 11, 22)

/* --- v1.3.0 weather colours --- */
#define C_RAIN_TOP    PIX15(9, 13, 21)
#define C_RAIN_BOT    PIX15(19, 23, 29)
#define C_RAIN_CLOUD  PIX15(16, 19, 26)
#define C_RAIN_CLOUD2 PIX15(23, 26, 31)
#define C_RAIN_DROP   PIX15(17, 25, 31)
#define C_RAIN_HILL   PIX15(6, 14, 12)
#define C_SNOW_TOP    PIX15(15, 20, 30)
#define C_SNOW_BOT    PIX15(24, 29, 32)
#define C_SNOW_HILL   PIX15(27, 30, 31)
#define C_SNOW_CLOUD  PIX15(30, 31, 31)
#define C_SET_TOP     PIX15(13, 8, 24)
#define C_SET_BOT     PIX15(31, 17, 7)
#define C_SET_SUN     PIX15(31, 25, 10)
#define C_SET_GLOW    PIX15(31, 18, 6)
#define C_SET_CLOUD   PIX15(28, 13, 16)
#define C_RB_RED      PIX15(31, 8, 8)
#define C_RB_ORG      PIX15(31, 18, 5)
#define C_RB_YEL      PIX15(31, 28, 7)
#define C_RB_GRN      PIX15(9, 26, 10)
#define C_RB_BLU      PIX15(7, 15, 31)
#define C_RB_IND      PIX15(14, 9, 28)
#define C_RB_VIO      PIX15(23, 11, 29)

/* --- v1.3.0 furniture colours --- */
#define C_FURN_WOOD   PIX15(20, 13, 7)
#define C_FURN_WOODH  PIX15(27, 19, 11)
#define C_FURN_DK     PIX15(10, 6, 3)
#define C_FURN_BLANK  PIX15(31, 27, 29)
#define C_FURN_BLANK2 PIX15(27, 15, 22)
#define C_FURN_TV     PIX15(15, 16, 22)
#define C_FURN_TVHI   PIX15(25, 26, 31)
#define C_FURN_SCR    PIX15(10, 26, 24)
#define C_FURN_POT    PIX15(26, 11, 6)
#define C_FURN_POTHI  PIX15(31, 19, 12)
#define C_FURN_WATER  PIX15(7, 20, 29)
#define C_FURN_WATER2 PIX15(13, 28, 31)
#define C_FURN_FISH   PIX15(31, 16, 7)
#define C_FURN_CON    PIX15(28, 27, 31)
#define C_FURN_CONDK  PIX15(17, 16, 22)
#define C_NEON_PINK   PIX15(31, 9, 24)
#define C_NEON_CYAN   PIX15(8, 31, 31)
#define C_NEON_BOARD  PIX15(6, 5, 12)

/* --- bottom console --- */
#define C_CONSOLE     PIX15(3, 4, 9)
#define C_CONSOLE_LN  PIX15(2, 3, 8)
#define C_PANEL       PIX15(4, 5, 10)
#define C_BARBG       PIX15(1, 2, 5)
#define C_TXT         PIX15(31, 31, 31)
#define C_TXT_DIM     PIX15(17, 19, 26)
#define C_TXT_MINT    PIX15(12, 29, 25)
#define C_TXT_DARK    PIX15(1, 2, 5)
#define C_MINT        PIX15(7, 27, 23)
#define C_MINT_HI     PIX15(19, 31, 29)
#define C_MINT_DK     PIX15(2, 15, 13)
#define C_ST_FOOD     PIX15(31, 15, 5)
#define C_ST_HAPPY    PIX15(31, 11, 21)
#define C_ST_ENERGY   PIX15(31, 26, 7)
#define C_ST_CLEAN    PIX15(9, 28, 26)
#define C_WARN        PIX15(31, 6, 6)

/* --- mini-game field --- */
#define C_MG_TOP      PIX15(22, 30, 28)
#define C_MG_BOT      PIX15(28, 31, 30)

/* ============================================================ small utils */

static int imax(int a, int b) { return a > b ? a : b; }
static int iclamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static int iabs(int v) { return v < 0 ? -v : v; }

static int isqrt_i(int v)
{
    int s = 0;
    if (v <= 0) return 0;
    while ((s + 1) * (s + 1) <= v) s++;
    return s;
}

/* horizontal inset of a rounded rectangle row (same geometry as gfx.c) */
static int rrect_inset(int dy, int h, int r)
{
    int d = dy;
    int a, rr, s, inset;
    if (dy >= h - r) d = h - 1 - dy;
    if (r <= 0 || d >= r) return 0;
    a = 2 * (r - d) - 1;
    rr = 4 * r * r - a * a;
    if (rr <= 0) return r;
    s = isqrt_i(rr);
    inset = r - (s + 1) / 2;
    return inset < 0 ? 0 : inset;
}

static uint32_t rng_next(Game *g)
{
    uint32_t x = g->rng;
    if (x == 0) x = 0x1234567u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g->rng = x;
    return x;
}

static int rng_range(Game *g, int lo, int hi)
{
    uint32_t r;
    if (hi <= lo) return lo;
    r = rng_next(g);
    return lo + (int)(r % (uint32_t)(hi - lo + 1));
}

/* triangle wave: 0 -> amp -> 0 over `period` frames */
static int tri_wave(int t, int period, int amp)
{
    int p = period > 0 ? period : 1;
    int x = t % p;
    int half;
    int v;
    if (x < 0) x += p;
    half = p / 2;
    if (half <= 0) return 0;
    v = x < half ? x : p - x;
    return (v * amp) / half;
}

static void say(Game *g, const char *s, int kind, int frames)
{
    str_copy(g->bubble, s);
    g->bubble_kind = kind;
    g->bubble_t = frames;
}

static void sfx_play(Game *g, int id)
{
    if (g->sfx_n < 12) g->sfx[g->sfx_n++] = (uint8_t)id;
}

static void set_pop(Game *g, int x, int y, const char *s, int tint)
{
    str_copy(g->pop_txt, s);
    g->pop_x = x;
    g->pop_y = y;
    g->pop_t = 34;
    g->pop_tint = (uint8_t)tint;
}

static void save_mark(Game *g)
{
    g->save_dirty = 1;
}

static void save_now(Game *g)
{
    g->save_dirty = 1;
    g->save_request = 1;
}

static void shop_say(Game *g, const char *s, int frames)
{
    str_copy(g->shop_msg, s);
    g->shop_msg_t = frames;
}

static void fmt_int(char *dst, int v)
{
    str_copy(dst, "");
    str_cat_int(dst, v);
}

static void fmt_mmss(char *dst, int frames)
{
    int secs = frames / 60;
    int ss;
    if (secs < 0) secs = 0;
    ss = secs % 60;
    str_copy(dst, "");
    str_cat_int(dst, secs / 60);
    str_cat(dst, ":");
    if (ss < 10) str_cat(dst, "0");
    str_cat_int(dst, ss);
}

/* ============================================================ v1.4.0 app income maths */

static int app_kind_rank(int kind)
{
    static const int r[APP_KIND_COUNT] = { 2, 3, 2, 1 };   /* 로봇 / 앱 / 게임기 / 공구 */
    if (kind < 0 || kind >= APP_KIND_COUNT) return 1;
    return r[kind];
}

/* downloads earned by one app during one 15 s passive-income cycle */
static int app_cycle_downloads(const AppSlot *a)
{
    return 4 + (int)a->ver * 2 + app_kind_rank(a->kind) * 3 + (int)a->stars * 2;
}

/* coins earned by one app during one 15 s passive-income cycle */
static int app_cycle_coins(const AppSlot *a)
{
    return 1 + ((int)a->ver - 1) / 2 + ((int)a->stars - 1) / 2 + app_kind_rank(a->kind) / 2;
}

/* coin cost to update an app from `ver` to ver+1 (0 = already at max) */
static int app_upgrade_cost(int ver)
{
    if (ver >= APP_VER_MAX) return 0;
    if (ver < 1) ver = 1;
    return APP_UP_COST_BASE + (ver - 1) * APP_UP_COST_STEP;
}

/* ============================================================ shape helpers */

static void draw_sparkle(uint16_t *fb, int cx, int cy, int r, uint16_t col)
{
    if (r < 1) r = 1;
    gfx_hline(fb, cx - r, cx + r, cy, col);
    gfx_vline(fb, cx, cy - r, cy + r, col);
    if (r >= 2) {
        gfx_pixel(fb, cx - 1, cy - 1, col);
        gfx_pixel(fb, cx + 1, cy - 1, col);
        gfx_pixel(fb, cx - 1, cy + 1, col);
        gfx_pixel(fb, cx + 1, cy + 1, col);
        gfx_pixel(fb, cx, cy, C_WHITE);
    }
}

/* two round lobes + a downward triangle */
static void draw_heart(uint16_t *fb, int cx, int cy, int r, uint16_t col, uint16_t hi)
{
    int i, hh;
    if (r <= 0) return;
    gfx_fill_circle(fb, cx - r + 1, cy - r / 2, r, col);
    gfx_fill_circle(fb, cx + r - 1, cy - r / 2, r, col);
    hh = r + r / 2;
    for (i = 0; i <= hh; i++) {
        int half = (2 * r - 2) * (hh - i) / hh;
        gfx_hline(fb, cx - half, cx + half, cy - r / 2 + 1 + i, col);
    }
    if (hi) gfx_fill_circle(fb, cx - r, cy - r, r / 3 > 0 ? r / 3 : 1, hi);
}

/* 5-point star via 10-vertex polygon scan test */
static void fill_star(uint16_t *fb, int cx, int cy, int R, uint16_t col)
{
    static const int16_t vx_u[10] = { 0, 253, 974, 409, 602, 0, -602, -409, -974, -253 };
    static const int16_t vy_u[10] = { -1000, -348, -316, 133, 828, 430, 828, 133, -316, -348 };
    int vx[10], vy[10];
    int i, j, x, y;
    if (R <= 0) return;
    for (i = 0; i < 10; i++) {
        vx[i] = cx + (vx_u[i] * R) / 1000;
        vy[i] = cy + (vy_u[i] * R) / 1000;
    }
    for (y = cy - R; y <= cy + R; y++) {
        for (x = cx - R; x <= cx + R; x++) {
            int inside = 0;
            for (i = 0, j = 9; i < 10; j = i++) {
                if (((vy[i] > y) != (vy[j] > y)) &&
                    (x < vx[i] + (vx[j] - vx[i]) * (y - vy[i]) / (vy[j] - vy[i])))
                    inside = !inside;
            }
            if (inside) gfx_pixel(fb, x, y, col);
        }
    }
}

static void tri_up_fill(uint16_t *fb, int cx, int base_y, int half_w, int height, uint16_t col)
{
    int i;
    for (i = 0; i < height; i++) {
        int yy = base_y - height + 1 + i;
        int hw = (half_w * (i + 1)) / height;
        gfx_hline(fb, cx - hw, cx + hw, yy, col);
    }
}

static void tri_down_fill(uint16_t *fb, int cx, int top_y, int half_w, int height, uint16_t col)
{
    int i;
    for (i = 0; i < height; i++) {
        int hw = half_w - (half_w * (i + 1)) / height;
        gfx_hline(fb, cx - hw, cx + hw, top_y + i, col);
    }
}

/* clipped drawing (for the attic window scene) */
static void clip_hline(uint16_t *fb, int x0, int x1, int y, uint16_t col,
                       int cx0, int cy0, int cx1, int cy1)
{
    if (y < cy0 || y > cy1) return;
    if (x0 < cx0) x0 = cx0;
    if (x1 > cx1) x1 = cx1;
    if (x0 > x1) return;
    gfx_hline(fb, x0, x1, y, col);
}

static void clip_ellipse(uint16_t *fb, int cx, int cy, int rx, int ry, uint16_t col,
                         int cx0, int cy0, int cx1, int cy1)
{
    int dy;
    if (rx <= 0 || ry <= 0) return;
    for (dy = -ry; dy <= ry; dy++) {
        int hw = isqrt_i(rx * rx * (ry * ry - dy * dy)) / ry;
        clip_hline(fb, cx - hw, cx + hw, cy + dy, col, cx0, cy0, cx1, cy1);
    }
}

static void clip_rect(uint16_t *fb, int x, int y, int w, int h, uint16_t col,
                      int cx0, int cy0, int cx1, int cy1)
{
    int yy;
    for (yy = y; yy < y + h; yy++) clip_hline(fb, x, x + w - 1, yy, col, cx0, cy0, cx1, cy1);
}

/* ============================================================ ASCII sprites */

static uint16_t spr_col(char c)
{
    switch (c) {
        case 'W': return PIX15(31, 31, 31);
        case 'K': return PIX15(2, 3, 5);
        case 'R': return PIX15(31, 8, 14);
        case 'P': return PIX15(31, 14, 20);
        case 'p': return PIX15(31, 24, 27);
        case 'Y': return PIX15(31, 25, 7);
        case 'y': return PIX15(31, 29, 17);
        case 'O': return PIX15(30, 14, 4);
        case 'o': return PIX15(31, 22, 11);
        case 'G': return PIX15(10, 24, 10);
        case 'g': return PIX15(5, 15, 7);
        case 'C': return PIX15(7, 27, 23);
        case 'c': return PIX15(20, 31, 29);
        case 'B': return PIX15(9, 20, 29);
        case 'b': return PIX15(4, 8, 17);
        case 'D': return PIX15(12, 13, 18);
        case 'd': return PIX15(20, 21, 26);
        case 'S': return PIX15(31, 29, 25);
        case 'M': return PIX15(19, 13, 7);
        case 'm': return PIX15(9, 6, 3);
        case 'U': return PIX15(14, 8, 22);
        case 'u': return PIX15(24, 16, 30);
        case 'T': return PIX15(2, 15, 13);
        default: return 0;
    }
}

static void draw_spr(uint16_t *fb, int x, int y, const Spr *s, int scale)
{
    int r, c;
    if (scale < 1) scale = 1;
    for (r = 0; r < s->h; r++) {
        const char *row = s->rows[r];
        for (c = 0; c < s->w; c++) {
            char ch = row[c];
            uint16_t col;
            if (ch == '.' || ch == ' ' || ch == 0) continue;
            col = spr_col(ch);
            if (!col) continue;
            if (scale == 1) gfx_pixel(fb, x + c, y + r, col);
            else gfx_fill_rect(fb, x + c * scale, y + r * scale, scale, scale, col);
        }
    }
}

/* ============================================================ particles */

static void spawn_pt(Game *g, int kind, int x, int y, int vx8, int vy8, int life, int size, int tint)
{
    int i;
    for (i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &g->pt[i];
        if (p->kind == PT_NONE) {
            p->kind = (uint8_t)kind;
            p->x = (int16_t)x;
            p->y = (int16_t)y;
            p->vx = (int16_t)vx8;
            p->vy = (int16_t)vy8;
            p->life = (int16_t)life;
            p->life0 = (int16_t)life;
            p->size = (uint8_t)size;
            p->tint = (uint8_t)tint;
            return;
        }
    }
}

static void spawn_hearts(Game *g, int x, int y, int n)
{
    int i;
    for (i = 0; i < n; i++) {
        spawn_pt(g, PT_HEART,
                 x + rng_range(g, -18, 18), y + rng_range(g, -8, 6),
                 rng_range(g, -6, 6), -rng_range(g, 12, 24),
                 rng_range(g, 42, 72), rng_range(g, 2, 3), rng_range(g, 0, 1));
    }
}

static void spawn_sparkles_at(Game *g, int x, int y, int n, int spread)
{
    int i;
    for (i = 0; i < n; i++) {
        spawn_pt(g, PT_SPARK,
                 x + rng_range(g, -spread, spread), y + rng_range(g, -spread, spread),
                 rng_range(g, -18, 18), rng_range(g, -20, 6),
                 rng_range(g, 24, 46), rng_range(g, 1, 2), rng_range(g, 0, 2));
    }
}

static void update_particles(Game *g)
{
    int i;
    for (i = 0; i < MAX_PARTICLES; i++) {
        Particle *p = &g->pt[i];
        if (p->kind == PT_NONE) continue;
        p->x = (int16_t)(p->x + p->vx / 8);
        p->y = (int16_t)(p->y + p->vy / 8);
        if (p->kind == PT_HEART) {
            p->vx = (int16_t)(p->vx * 7 / 8);
        } else if (p->kind == PT_ZZZ) {
            p->vx = (int16_t)(p->vx + tri_wave(g->frame + i * 13, 30, 6) - 3);
        } else if (p->kind == PT_CRUMB || p->kind == PT_SHELL) {
            p->vy = (int16_t)(p->vy + 2);
            if (p->y > 186) p->life = 1;
        } else {
            p->vy = (int16_t)(p->vy + 1);
            p->vx = (int16_t)(p->vx * 15 / 16);
        }
        p->life--;
        if (p->life <= 0) p->kind = PT_NONE;
    }
}

static void draw_particles(const Game *g, uint16_t *fb)
{
    int i;
    for (i = 0; i < MAX_PARTICLES; i++) {
        const Particle *p = &g->pt[i];
        if (p->kind == PT_NONE) continue;
        switch (p->kind) {
            case PT_HEART: {
                uint16_t c = p->tint ? PIX15(31, 14, 20) : PIX15(31, 8, 15);
                uint16_t hi = p->tint ? C_WHITE : PIX15(31, 26, 28);
                draw_heart(fb, p->x, p->y, p->size, c, hi);
                break; }
            case PT_SPARK: {
                uint16_t c = p->tint == 1 ? C_GOLD_HI : (p->tint == 2 ? C_MINT_HI : C_WHITE);
                draw_sparkle(fb, p->x, p->y, p->size + 1, c);
                break; }
            case PT_ZZZ:
                gfx_text_shadow(fb, p->x, p->y, "z", C_TXT, C_MINT_DK, p->size);
                break;
            case PT_STAR:
                fill_star(fb, p->x, p->y, p->size + 2, C_GOLD);
                fill_star(fb, p->x, p->y, 2, C_GOLD_HI);
                break;
            case PT_CRUMB:
                gfx_fill_circle(fb, p->x, p->y, p->size,
                                p->tint == 1 ? C_GOLD : (p->tint == 2 ? C_DUST : C_CAKE));
                break;
            case PT_SHELL:
                gfx_fill_circle(fb, p->x, p->y, p->size, C_PET_BODY);
                gfx_pixel(fb, p->x, p->y, C_PET_HI);
                break;
            default: break;
        }
    }
}

/* ============================================================ mask drawing */

#define PET_MW 96
#define PET_MH 90
#define PET_PAD 19
#define PET_PADT 20

static uint8_t pet_mask_buf[PET_MW * PET_MH];
static uint8_t acc_mask_buf[52 * 30];

static void m_clear(uint8_t *m, int mw, int mh)
{
    int i;
    for (i = 0; i < mw * mh; i++) m[i] = 0;
}

static void m_rrect(uint8_t *m, int mw, int mh, int x, int y, int w, int h, int r, int v)
{
    int row;
    if (w <= 0 || h <= 0) return;
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;
    for (row = 0; row < h; row++) {
        int in = rrect_inset(row, h, r);
        int xl = x + in, xr = x + w - 1 - in;
        int yy = y + row, px;
        if (yy < 0 || yy >= mh) continue;
        if (xl < 0) xl = 0;
        if (xr >= mw) xr = mw - 1;
        for (px = xl; px <= xr; px++) m[yy * mw + px] = (uint8_t)v;
    }
}

static void m_ellipse(uint8_t *m, int mw, int mh, int cx, int cy, int rx, int ry, int v)
{
    int dy;
    if (rx <= 0 || ry <= 0) return;
    for (dy = -ry; dy <= ry; dy++) {
        int yy = cy + dy;
        int hw, xl, xr, px;
        if (yy < 0 || yy >= mh) continue;
        hw = isqrt_i(rx * rx * (ry * ry - dy * dy)) / ry;
        xl = cx - hw;
        xr = cx + hw;
        if (xl < 0) xl = 0;
        if (xr >= mw) xr = mw - 1;
        for (px = xl; px <= xr; px++) m[yy * mw + px] = (uint8_t)v;
    }
}

static void m_tri_up(uint8_t *m, int mw, int mh, int cx, int base_y, int half_w, int height, int v)
{
    int i;
    if (height <= 0) return;
    for (i = 0; i < height; i++) {
        int yy = base_y - height + 1 + i;
        int hw = (half_w * (i + 1)) / height;
        int xl = cx - hw, xr = cx + hw, px;
        if (yy < 0 || yy >= mh) continue;
        if (xl < 0) xl = 0;
        if (xr >= mw) xr = mw - 1;
        for (px = xl; px <= xr; px++) m[yy * mw + px] = (uint8_t)v;
    }
}

/* draw a mask with 2px top bevel highlight, bottom bevel shade and a 1px
 * outline around the whole silhouette */
static void m_blit(uint16_t *fb, const uint8_t *m, int mw, int mh, int ox, int oy,
                   uint16_t col_hi, uint16_t col_body, uint16_t col_lo, uint16_t col_line)
{
    int x, y;
    for (y = 0; y < mh; y++) {
        for (x = 0; x < mw; x++) {
            int sx = ox + x, sy = oy + y;
            int v = m[y * mw + x];
            if ((unsigned)sx >= (unsigned)SCREEN_W || (unsigned)sy >= (unsigned)SCREEN_H) continue;
            if (v) {
                int up1 = (y > 0) ? m[(y - 1) * mw + x] : 0;
                int up2 = (y > 1) ? m[(y - 2) * mw + x] : 0;
                int dn1 = (y < mh - 1) ? m[(y + 1) * mw + x] : 0;
                int dn2 = (y < mh - 2) ? m[(y + 2) * mw + x] : 0;
                uint16_t c;
                if (!up1 || !up2) c = col_hi;
                else if (!dn1 || !dn2) c = col_lo;
                else c = col_body;
                fb[sy * SCREEN_W + sx] = c;
            } else {
                int n = 0;
                if (x > 0 && m[y * mw + x - 1]) n = 1;
                else if (x < mw - 1 && m[y * mw + x + 1]) n = 1;
                else if (y > 0 && m[(y - 1) * mw + x]) n = 1;
                else if (y < mh - 1 && m[(y + 1) * mw + x]) n = 1;
                else if (x > 0 && y > 0 && m[(y - 1) * mw + x - 1]) n = 1;
                else if (x < mw - 1 && y > 0 && m[(y - 1) * mw + x + 1]) n = 1;
                else if (x > 0 && y < mh - 1 && m[(y + 1) * mw + x - 1]) n = 1;
                else if (x < mw - 1 && y < mh - 1 && m[(y + 1) * mw + x + 1]) n = 1;
                if (n) fb[sy * SCREEN_W + sx] = col_line;
            }
        }
    }
}

/* --- eyes & mouth --- */
enum { EYE_OPEN = 0, EYE_BLINK, EYE_HAPPY, EYE_SLEEPY, EYE_SURPRISED, EYE_SAD };
enum { MOUTH_SMILE = 0, MOUTH_FLAT, MOUTH_OPEN, MOUTH_O, MOUTH_FROWN };

/* side: -1 for the left eye, +1 for the right eye (brow direction) */
static void draw_eyes(uint16_t *fb, int ex, int ey, int rx, int ry, int kind, int side)
{
    switch (kind) {
        case EYE_OPEN: {
            int gr = rx >= 3 ? 2 : 1;
            gfx_fill_ellipse(fb, ex, ey, rx, ry, C_PET_EYE);
            gfx_fill_circle(fb, ex - rx / 2, ey - ry / 2, gr, C_WHITE);
            if (rx >= 3) gfx_fill_circle(fb, ex + 1, ey + ry / 2, 1, C_PET_EYE2);
            break; }
        case EYE_BLINK:
            gfx_fill_rect(fb, ex - rx, ey, rx * 2 + 1, 2, C_PET_EYE);
            break;
        case EYE_HAPPY: {
            int i;
            for (i = -rx; i <= rx; i++) {
                int yy = ey - 1 + (i * i * 3) / (rx * rx + 1);
                gfx_vline(fb, ex + i, yy, yy + 1, C_PET_EYE);
            }
            break; }
        case EYE_SLEEPY:
            gfx_fill_rect(fb, ex - rx, ey + (ry > 3 ? 1 : 0), rx * 2 + 1, 2, C_PET_EYE);
            break;
        case EYE_SURPRISED:
            gfx_fill_circle(fb, ex, ey, rx + 1, C_WHITE);
            gfx_circle(fb, ex, ey, rx + 1, C_PET_EYE);
            gfx_fill_circle(fb, ex, ey, rx > 2 ? rx - 1 : rx, C_PET_EYE);
            break;
        case EYE_SAD: {
            int yl = ey - ry - (side > 0 ? 2 : 1);
            int yr = ey - ry - (side > 0 ? 1 : 2);
            gfx_fill_ellipse(fb, ex, ey + 1, rx, ry > 1 ? ry - 1 : 1, C_PET_EYE);
            gfx_fill_circle(fb, ex - rx / 2, ey, 1, C_WHITE);
            gfx_line(fb, ex - rx, yl, ex + rx, yr, C_PET_EYE);
            break; }
        default: break;
    }
}

static void draw_mouth(uint16_t *fb, int mx, int my, int kind, int small)
{
    switch (kind) {
        case MOUTH_SMILE:
            if (small) {
                gfx_pixel(fb, mx - 1, my, C_MOUTH);
                gfx_pixel(fb, mx, my + 1, C_MOUTH);
                gfx_pixel(fb, mx + 1, my, C_MOUTH);
            } else {
                gfx_pixel(fb, mx - 2, my, C_MOUTH);
                gfx_pixel(fb, mx - 1, my + 1, C_MOUTH);
                gfx_pixel(fb, mx, my + 1, C_MOUTH);
                gfx_pixel(fb, mx + 1, my + 1, C_MOUTH);
                gfx_pixel(fb, mx + 2, my, C_MOUTH);
            }
            break;
        case MOUTH_FLAT:
            gfx_hline(fb, mx - (small ? 1 : 2), mx + (small ? 1 : 2), my + 1, C_MOUTH);
            break;
        case MOUTH_OPEN:
            if (small) {
                gfx_fill_ellipse(fb, mx, my + 1, 2, 2, C_MOUTH);
            } else {
                gfx_fill_ellipse(fb, mx, my + 2, 3, 3, C_MOUTH);
                gfx_fill_ellipse(fb, mx, my + 3, 2, 1, C_TONGUE);
            }
            break;
        case MOUTH_O:
            gfx_fill_circle(fb, mx, my + 2, small ? 1 : 2, C_MOUTH);
            break;
        case MOUTH_FROWN:
            if (small) {
                gfx_pixel(fb, mx - 1, my + 1, C_MOUTH);
                gfx_pixel(fb, mx, my, C_MOUTH);
                gfx_pixel(fb, mx + 1, my + 1, C_MOUTH);
            } else {
                gfx_pixel(fb, mx - 2, my + 1, C_MOUTH);
                gfx_pixel(fb, mx - 1, my, C_MOUTH);
                gfx_pixel(fb, mx, my, C_MOUTH);
                gfx_pixel(fb, mx + 1, my, C_MOUTH);
                gfx_pixel(fb, mx + 2, my + 1, C_MOUTH);
            }
            break;
        default: break;
    }
}

/* paint an ellipse only where the current pet mask is solid (for blush) */
static void mask_ellipse_paint(uint16_t *fb, int ox, int oy, int mcx, int mcy, int rx, int ry, uint16_t col)
{
    int dy, dx;
    if (rx <= 0 || ry <= 0) return;
    for (dy = -ry; dy <= ry; dy++) {
        for (dx = -rx; dx <= rx; dx++) {
            int mx2 = mcx + dx, my2 = mcy + dy;
            if (mx2 < 0 || mx2 >= PET_MW || my2 < 0 || my2 >= PET_MH) continue;
            if (dx * dx * rx * rx + dy * dy * ry * ry > rx * rx * ry * ry) continue;
            if (!pet_mask_buf[my2 * PET_MW + mx2]) continue;
            gfx_pixel(fb, ox + mx2, oy + my2, col);
        }
    }
}

/* ============================================================ v1.3.0 costumes */

static void draw_cat_ears(uint16_t *fb, int cx, int top_y, int w)
{
    int hw = imax(12, (w * 36) / 100);
    int h = imax(10, (w * 26) / 100);
    int lx = cx - hw + 3, rx = cx + hw - 3;
    int i;
    for (i = 0; i < h; i++) {
        int half = 1 + (hw * i) / h;
        int yy = top_y - h + 1 + i;
        /* left ear */
        gfx_hline(fb, lx - half, lx + half + 1, yy, C_PET_LINE);
        gfx_hline(fb, lx - half + 1, lx + half, yy, C_CAT_FUR);
        /* right ear */
        gfx_hline(fb, rx - half - 1, rx + half, yy, C_PET_LINE);
        gfx_hline(fb, rx - half, rx + half - 1, yy, C_CAT_FUR);
    }
    /* pink inner ears */
    for (i = 0; i < h / 2; i++) {
        int half = imax(1, (hw / 3) * (i + 1) / (h / 2));
        gfx_hline(fb, lx - half, lx + half, top_y - h / 2 + i, C_CAT_IN);
        gfx_hline(fb, rx - half, rx + half, top_y - h / 2 + i, C_CAT_IN);
    }
    gfx_pixel(fb, lx - 1, top_y - h + 2, C_CAT_HI);
    gfx_pixel(fb, rx, top_y - h + 2, C_CAT_HI);
}

static void draw_wizhat(uint16_t *fb, int cx, int top_y, int w)
{
    int hw = imax(16, (w * 40) / 100);
    int H = imax(20, (w * 56) / 100);
    int brim_y = top_y - 2;
    int band = imax(4, w / 10);
    int i;
    for (i = 0; i < H; i++) {
        int yy = brim_y - 1 - i;
        int half = (hw - 2) * (H - 1 - i) / (H > 1 ? H - 1 : 1) + 1;
        int ccx = cx + ((H - 1 - i) * (H - 1 - i) * (w / 5)) / (H * H + 1);
        gfx_hline(fb, ccx - half - 1, ccx + half + 1, yy, C_WIZ_LO);
        gfx_hline(fb, ccx - half, ccx + half, yy, C_WIZ_BODY);
        if (i > 1 && half > 2 && (i & 1)) gfx_hline(fb, ccx - half + 2, ccx - half / 2, yy, C_WIZ_HI);
    }
    /* gold band + buckle + star sparkle */
    gfx_fill_round_rect(fb, cx - hw + 2, brim_y - 2, (hw - 2) * 2, band, 2, C_GOLD);
    gfx_fill_rect(fb, cx - 2, brim_y - 2, 4, band, C_GOLD_HI);
    gfx_pixel(fb, cx, brim_y, C_JEWEL_B);
    /* wide floppy brim */
    gfx_fill_ellipse(fb, cx, brim_y + 1, hw + 3, imax(3, w / 14), C_WIZ_LO);
    gfx_fill_ellipse(fb, cx, brim_y, hw + 2, imax(2, w / 16), C_WIZ_BODY);
    gfx_hline(fb, cx - hw, cx + hw - 2, brim_y - 1, C_WIZ_HI);
    draw_sparkle(fb, cx + (w * 14) / 100, brim_y - H + 4, 2, C_GOLD_HI);
}

static void draw_ribbon(uint16_t *fb, int cx, int top_y, int w)
{
    int rw = imax(12, (w * 32) / 100);
    int rh = imax(8, (w * 20) / 100);
    int y = top_y - rh / 2 - 1;
    int kx = cx + rw / 3;
    /* bow loops */
    gfx_fill_ellipse(fb, cx - rw + 2, y, rw / 2 + 2, rh / 2 + 1, C_RIBBON_LO);
    gfx_fill_ellipse(fb, cx + rw - 2, y, rw / 2 + 2, rh / 2 + 1, C_RIBBON_LO);
    gfx_fill_ellipse(fb, cx - rw + 2, y, rw / 2, rh / 2, C_RIBBON_B);
    gfx_fill_ellipse(fb, cx + rw - 2, y, rw / 2, rh / 2, C_RIBBON_B);
    gfx_fill_ellipse(fb, cx - rw + 1, y - 1, rw / 4, rh / 4, C_RIBBON_HI);
    gfx_fill_ellipse(fb, cx + rw - 3, y - 1, rw / 4, rh / 4, C_RIBBON_HI);
    /* tails + knot */
    gfx_line(fb, cx, y + 1, cx - rw / 2, y + rh, C_RIBBON_LO);
    gfx_line(fb, cx, y + 1, cx + rw / 2, y + rh, C_RIBBON_LO);
    gfx_fill_circle(fb, cx, y, imax(2, rh / 3), C_RIBBON_LO);
    gfx_fill_circle(fb, cx, y, imax(1, rh / 4), C_RIBBON_B);
    gfx_pixel(fb, cx - 1, y - 1, C_WHITE);
    (void)kx;
}

static void draw_spacehelmet(uint16_t *fb, int cx, int top_y, int w, int h)
{
    int R = (w * 64) / 100 + 4;
    int RY = (h * 70) / 100 + 4;
    int cy = top_y + h / 3;
    int i;
    /* big translucent-looking glass dome outline */
    for (i = 0; i <= R; i++) {
        int t = R * R - i * i;
        int dy = t > 0 ? isqrt_i(t * RY * RY / (R * R)) : 0;
        int sx = cx + i, sx2 = cx - i;
        gfx_fill_rect(fb, sx2, cy - dy - 1, 2, 3, C_HELM_TINT);
        gfx_fill_rect(fb, sx, cy - dy - 1, 2, 3, C_HELM_TINT);
        if (i < R * 3 / 4) {
            gfx_pixel(fb, sx2, cy + dy + 1, C_HELM_DK);
            gfx_pixel(fb, sx, cy + dy + 1, C_HELM_DK);
        }
    }
    /* bright glint arc on upper-left */
    gfx_line(fb, cx - R / 2, cy - RY / 2, cx - R / 4, cy - RY * 3 / 4, C_HELM_WHITE);
    gfx_line(fb, cx - R / 2 + 1, cy - RY / 2, cx - R / 4 + 1, cy - RY * 3 / 4, C_HELM_WHITE);
    gfx_line(fb, cx - R / 3, cy - RY / 2 + 2, cx - R / 3 + 2, cy - RY / 2 - 3, C_HELM_WHITE);
    /* tiny antenna */
    gfx_vline(fb, cx + R - 2, cy - RY - 5, cy - RY, C_HELM_TINT);
    gfx_fill_circle(fb, cx + R - 2, cy - RY - 7, 2, C_NEON_PINK);
    gfx_pixel(fb, cx + R - 3, cy - RY - 8, C_WHITE);
}

static void draw_chefhat(uint16_t *fb, int cx, int top_y, int w)
{
    int hw = imax(12, (w * 34) / 100);
    int bh = imax(5, w / 10);
    int puff = imax(6, hw / 2 + 1);
    int by = top_y - bh - puff + 1;
    /* tall band */
    gfx_fill_round_rect(fb, cx - hw + 2, top_y - bh, hw * 2 - 4, bh + 2, 2, C_WHITE);
    gfx_hline(fb, cx - hw + 4, cx + hw - 5, top_y - 1, PIX15(21, 22, 27));
    /* three puffy clouds on top */
    gfx_fill_circle(fb, cx, by + 1, puff, PIX15(20, 21, 26));
    gfx_fill_circle(fb, cx - hw + 4, by + 4, puff - 1, PIX15(20, 21, 26));
    gfx_fill_circle(fb, cx + hw - 4, by + 4, puff - 1, PIX15(20, 21, 26));
    gfx_fill_circle(fb, cx, by, puff - 1, C_WHITE);
    gfx_fill_circle(fb, cx - hw + 4, by + 3, puff - 2, C_WHITE);
    gfx_fill_circle(fb, cx + hw - 4, by + 3, puff - 2, C_WHITE);
    gfx_fill_ellipse(fb, cx, by + puff, hw - 1, 3, C_WHITE);
    gfx_pixel(fb, cx - 2, by - 1, PIX15(24, 25, 28));
}

static void draw_halo(uint16_t *fb, int cx, int top_y, int w)
{
    int hw = imax(12, (w * 36) / 100);
    int cy = top_y - 10;
    int i;
    for (i = -hw; i <= hw; i++) {
        int yy = cy - (hw * hw - i * i) / (hw * 3 + 1);
        gfx_fill_rect(fb, cx + i, yy, 1, 2, C_HALO);
        gfx_pixel(fb, cx + i, yy, C_HALO_HI);
    }
    draw_sparkle(fb, cx - hw - 3, cy - 1, 2, C_HALO_HI);
    draw_sparkle(fb, cx + hw + 3, cy - 1, 2, C_HALO_HI);
}

/* small height allowance so the speech bubble clears the taller outfits */
static int acc_top_extra(int acc)
{
    switch (acc) {
        case ACC_CROWN: return 15;
        case ACC_SANTA: return 10;
        case ACC_CATEARS: return 9;
        case ACC_WIZHAT: return 24;
        case ACC_RIBBON: return 7;
        case ACC_SPACEHELM: return 20;
        case ACC_CHEFHAT: return 12;
        case ACC_HALO: return 12;
        default: return 0;
    }
}

/* hidden evolution extras (drawn on top of the mint body) */
static void draw_cyber_visor(uint16_t *fb, int cx, int top_y, int w, int h)
{
    int exL = cx - (w * 21) / 100;
    int exR = cx + (w * 21) / 100;
    int ey = top_y + (h * 47) / 100;
    int vw = exR - exL + 12;
    int vx = exL - 6;
    /* dark frame, glowing cyan lens, magenta rim + scanline */
    gfx_fill_round_rect(fb, vx - 2, ey - 7, vw + 4, 14, 5, C_CYBER_PINK);
    gfx_fill_round_rect(fb, vx, ey - 5, vw, 10, 4, PIX15(3, 8, 13));
    gfx_fill_round_rect(fb, vx + 2, ey - 4, vw - 4, 8, 3, C_CYBER_NEON);
    gfx_hline(fb, vx + 4, vx + vw - 5, ey - 1, PIX15(20, 31, 31));
    gfx_hline(fb, vx + 4, vx + vw / 2, ey, C_WHITE);
    gfx_fill_rect(fb, cx - 1, ey - 5, 2, 10, PIX15(3, 8, 13));
    gfx_fill_circle(fb, cx, ey, 2, C_CYBER_PINK);
    gfx_pixel(fb, vx + 4, ey - 3, C_WHITE);
}

static void draw_space_body_stars(uint16_t *fb, int ox, int oy, int w, int h)
{
    int i;
    static const int8_t star_pos[][2] = {
        { 18, 22 }, { 74, 18 }, { 30, 58 }, { 66, 62 }, { 48, 34 }, { 82, 48 }, { 12, 46 }, { 56, 78 }
    };
    for (i = 0; i < 8; i++) {
        int mx = PET_PAD + (w * star_pos[i][0]) / 100;
        int my = PET_PADT + (h * star_pos[i][1]) / 100;
        int sx = ox + mx, sy = oy + my;
        if (mx < 0 || mx >= PET_MW || my < 0 || my >= PET_MH) continue;
        if (!pet_mask_buf[my * PET_MW + mx]) continue;
        if (i & 1) {
            gfx_pixel(fb, sx, sy, C_WHITE);
            gfx_pixel(fb, sx - 1, sy, PIX15(25, 23, 31));
            gfx_pixel(fb, sx + 1, sy, PIX15(25, 23, 31));
            gfx_pixel(fb, sx, sy - 1, PIX15(25, 23, 31));
            gfx_pixel(fb, sx, sy + 1, PIX15(25, 23, 31));
        } else {
            gfx_pixel(fb, sx, sy, C_GOLD_HI);
        }
    }
}

static void draw_space_dome(uint16_t *fb, int cx, int top_y, int w, int h)
{
    int R = (w * 66) / 100 + 4;
    int RY = (h * 55) / 100 + 4;
    int cy = top_y + h / 2;
    int i;
    for (i = -R; i <= R; i++) {
        int t = R * R - i * i;
        int dy = t > 0 ? isqrt_i(t * RY * RY / (R * R)) : 0;
        if (dy > 0) {
            gfx_pixel(fb, cx + i, cy - dy, C_HELM_TINT);
            gfx_pixel(fb, cx + i, cy - dy - 1, C_HELM_WHITE);
        }
        if (i < R * 2 / 3) gfx_pixel(fb, cx + i, cy + dy, C_HELM_DK);
    }
    gfx_line(fb, cx - R / 2, cy - RY / 2, cx - R / 4, cy - RY * 3 / 4, C_HELM_WHITE);
    gfx_line(fb, cx - R / 2 + 2, cy - RY / 2 + 1, cx - R / 4 + 2, cy - RY * 3 / 4 + 1, C_HELM_WHITE);
    /* little ringed planet accent */
    gfx_fill_circle(fb, cx + R - 3, cy - RY - 5, 3, C_GOLD);
    gfx_line(fb, cx + R - 8, cy - RY - 3, cx + R + 2, cy - RY - 7, C_NEON_PINK);
    draw_sparkle(fb, cx - R + 1, cy - RY - 6, 2, C_WHITE);
}

/* tiny leaf sprout on BABY's head */
static void draw_sprout(uint16_t *fb, int cx, int top_y)
{
    gfx_vline(fb, cx, top_y - 5, top_y, C_TREE_DK);
    gfx_vline(fb, cx + 1, top_y - 5, top_y, C_LEAF);
    gfx_fill_ellipse(fb, cx - 5, top_y - 7, 5, 3, C_TREE_DK);
    gfx_fill_ellipse(fb, cx + 5, top_y - 8, 5, 3, C_TREE_DK);
    gfx_fill_ellipse(fb, cx - 5, top_y - 7, 4, 2, C_TREE_HI);
    gfx_fill_ellipse(fb, cx + 5, top_y - 8, 4, 2, C_LEAF);
    gfx_pixel(fb, cx - 6, top_y - 8, C_MINT_HI);
}

/* --- PRO accessories --- */
static void draw_crown(uint16_t *fb, int cx, int top_y)
{
    m_clear(acc_mask_buf, 52, 30);
    m_rrect(acc_mask_buf, 52, 30, 6, 19, 40, 9, 3, 1);        /* band */
    m_tri_up(acc_mask_buf, 52, 30, 26, 21, 7, 15, 1);         /* centre peak */
    m_tri_up(acc_mask_buf, 52, 30, 11, 21, 5, 11, 1);         /* left peak */
    m_tri_up(acc_mask_buf, 52, 30, 41, 21, 5, 11, 1);         /* right peak */
    m_blit(fb, acc_mask_buf, 52, 30, cx - 26, top_y - 24,
           C_CROWN_HI, C_CROWN_BODY, C_CROWN_LO, C_CROWN_LINE);
    gfx_fill_circle(fb, cx, top_y, 2, C_JEWEL_R);
    gfx_pixel(fb, cx - 1, top_y - 1, C_WHITE);
    gfx_fill_circle(fb, cx - 12, top_y + 1, 1, C_JEWEL_B);
    gfx_fill_circle(fb, cx + 12, top_y + 1, 1, C_JEWEL_G);
}

static void draw_headphones(uint16_t *fb, int cx, int top_y, int w)
{
    int R = w / 2 + 2;
    int cy = top_y + R;
    int x;
    int cupw = imax(8, w / 6);
    int cuph = imax(14, w / 3);
    int cupy = top_y + (w * 9) / 20;
    int lx, rx2, i;
    for (x = -R; x <= R; x++) {
        int yy = isqrt_i(R * R - x * x);
        int sx = cx + x, sy = cy - yy;
        gfx_fill_rect(fb, sx, sy - 1, 1, 4, C_PHONE_LINE);
        gfx_fill_rect(fb, sx, sy, 1, 2, C_PHONE_BODY);
        if ((x & 3) == 0) gfx_pixel(fb, sx, sy, C_PHONE_HI);
    }
    lx = cx - R - cupw / 2 + 3;
    rx2 = cx + R - cupw / 2 - 2;
    for (i = 0; i < 2; i++) {
        int x0 = i == 0 ? lx : rx2;
        gfx_fill_round_rect(fb, x0, cupy, cupw, cuph, 4, C_PHONE_LINE);
        gfx_fill_round_rect(fb, x0 + 1, cupy + 1, cupw - 2, cuph - 2, 3, C_PHONE_BODY);
        gfx_fill_round_rect(fb, x0 + 2, cupy + 2, cupw - 4, 3, 1, C_PHONE_HI);
        gfx_fill_circle(fb, x0 + cupw / 2, cupy + cuph / 2, 2, C_MINT);
        gfx_pixel(fb, x0 + cupw / 2 - 1, cupy + cuph / 2 - 1, C_WHITE);
    }
}

static void draw_santa_hat(uint16_t *fb, int cx, int top_y, int w)
{
    int hw = imax(13, (w * 34) / 100);
    int H = imax(12, (w * 29) / 100);
    int brim_y = top_y - 4;
    int band_h = imax(6, w / 9);
    int i, x;
    int tipx = cx + (hw * 3) / 4;
    int tipy = brim_y - H;

    /* floppy red cap: leaning cone with a dark outline and soft highlight */
    for (i = 0; i < H; i++) {
        int t16 = (i * 16) / (H > 1 ? H - 1 : 1);
        int yy = brim_y - 1 - i;
        int half = (hw - 1) - ((hw - 2) * t16) / 16;
        int ccx = cx + (hw * 3 * t16 * t16) / (4 * 16 * 16);
        uint16_t edge = PIX15(20, 2, 4);
        uint16_t fill = PIX15(29, 5, 7);
        uint16_t hi = PIX15(31, 17, 15);
        gfx_hline(fb, ccx - half - 1, ccx + half + 1, yy, edge);
        gfx_hline(fb, ccx - half, ccx + half, yy, fill);
        if (i > 1 && i < H - 1) {
            int hl = half / 2;
            gfx_hline(fb, ccx - hl, ccx - hl / 3, yy, hi);
        }
    }
    /* fluffy white pom-pom at the drooping tip */
    {
        int pr = imax(3, hw / 4);
        gfx_fill_circle(fb, tipx, tipy, pr + 1, PIX15(18, 19, 24));
        gfx_fill_circle(fb, tipx, tipy, pr, C_WHITE);
        gfx_fill_circle(fb, tipx - 1, tipy - 1, pr > 2 ? pr - 2 : 1, C_WHITE);
    }
    /* thick fluffy white brim */
    gfx_fill_round_rect(fb, cx - hw - 1, brim_y - 1, hw * 2 + 2, band_h + 2, 4, PIX15(18, 19, 24));
    gfx_fill_round_rect(fb, cx - hw, brim_y, hw * 2, band_h, 3, C_WHITE);
    gfx_hline(fb, cx - hw + 3, cx + hw - 4, brim_y + band_h - 2, PIX15(21, 22, 27));
    for (x = cx - hw + 3; x < cx + hw - 3; x += 5)
        gfx_pixel(fb, x, brim_y + 2, PIX15(26, 27, 30));
}

static void draw_shades(uint16_t *fb, int cx, int top_y, int w, int h)
{
    int bx = cx - w / 2;
    int exL = bx + (w * 29) / 100;
    int exR = bx + (w * 57) / 100;
    int ey = top_y + (h * 44) / 100;
    int lw = imax(4, (w * 10) / 100);
    int lh = imax(4, (h * 14) / 100);
    int i;
    for (i = 0; i < 2; i++) {
        int ex = i == 0 ? exL : exR;
        gfx_fill_round_rect(fb, ex - lw - 1, ey - lh - 1, (lw + 1) * 2 + 1, (lh + 1) * 2 + 1, 4, C_SHADE_FRAME);
        gfx_fill_round_rect(fb, ex - lw + 1, ey - lh + 1, (lw - 1) * 2 + 1, (lh - 1) * 2 + 1, 3, C_SHADE_LENS);
        gfx_line(fb, ex - lw + 2, ey + lh / 2, ex + lw / 2, ey - lh + 2, C_SHADE_GLINT);
        gfx_line(fb, ex - lw / 2, ey + lh / 2, ex + lw - 2, ey - lh / 2, C_SHADE_GLINT);
    }
    /* bridge + temples */
    gfx_fill_rect(fb, exL + lw + 2, ey - lh + 2, exR - exL - 2 * lw - 4, 3, C_SHADE_FRAME);
    gfx_fill_rect(fb, bx, ey - lh + 2, exL - lw - 1 - bx, 3, C_SHADE_FRAME);
    gfx_fill_rect(fb, exR + lw + 2, ey - lh + 2, bx + w - (exR + lw + 2), 3, C_SHADE_FRAME);
}

/*
 * pet_draw - the hero: a chubby mint ㅌ with soft bevel shading.
 *   cx     : horizontal centre on screen
 *   bottom : screen y of the bottom of its feet
 *   w, h   : body box size (BABY 30x22, KID 48x36, PRO 58x42)
 *   eyes   : EYE_*
 *   mouth  : MOUTH_*
 *   access : ACC_*
 *   form   : SECRET_* hidden evolution (0 = classic mint Trevor)
 *   arm_up : 1 = left arm raised / waving
 *   blush  : 1 = draw pink cheeks
 */
static void pet_draw(uint16_t *fb, int cx, int bottom, int w, int h, int eyes, int mouth,
                     int access, int form, int arm_up, int blush)
{
    int bx = PET_PAD, by = PET_PADT;
    int rad, gap, t, y1, y2, stem, mid_end, sr;
    int fr, fry, ar, step, i;
    int ox, oy;
    int exL, exR, ey, erx, ery, mx, my, small;
    int gx, gy, grx, gry, dx, dy;
    uint16_t p_hi = C_PET_HI, p_body = C_PET_BODY, p_lo = C_PET_LO, p_line = C_PET_LINE, p_gloss = C_PET_GLOSS;

    if (form == SECRET_KING) {
        p_hi = C_GOLD_HI; p_body = C_GOLD; p_lo = C_GOLD_DK; p_line = C_GOLD_LINE; p_gloss = C_WHITE;
    } else if (form == SECRET_CYBER) {
        p_hi = C_CYBER_HI; p_body = C_CYBER_BODY; p_lo = C_CYBER_LO; p_line = C_CYBER_LINE; p_gloss = C_CYBER_NEON;
    } else if (form == SECRET_SPACE) {
        p_hi = C_SPACE_HI; p_body = C_SPACE_BODY; p_lo = C_SPACE_LO; p_line = C_SPACE_LINE; p_gloss = C_WHITE;
    }

    /* golden king: royal crimson cape behind the body */
    if (form == SECRET_KING) {
        int cw = w + 14;
        int cy = bottom - h + 6;
        gfx_fill_round_rect(fb, cx - cw / 2, cy, cw, h - 4, 9, PIX15(20, 4, 6));
        gfx_fill_round_rect(fb, cx - cw / 2 + 2, cy + 1, cw - 4, h - 8, 8, C_GIFT);
        gfx_fill_round_rect(fb, cx - cw / 2 + 4, cy + 2, cw - 8, 4, 2, C_GIFT_HI);
        gfx_hline(fb, cx - cw / 2 + 4, cx + cw / 2 - 5, bottom - 3, C_GOLD);
        for (i = cx - cw / 2 + 6; i < cx + cw / 2 - 6; i += 6) gfx_pixel(fb, i, bottom - 4, C_GOLD_HI);
    }

    m_clear(pet_mask_buf, PET_MW, PET_MH);

    /* --- ㅌ body: rounded blob with two rounded slots cut from the right --- */
    rad = (h * 34) / 100;
    if (rad < 5) rad = 5;
    gap = h / 9;
    if (gap < 3) gap = 3;
    t = (h - 2 * gap) / 3;
    if (t < 3) t = 3;
    gap = (h - 3 * t) / 2;
    if (gap < 2) gap = 2;
    y1 = t;
    y2 = 2 * t + gap;

    m_rrect(pet_mask_buf, PET_MW, PET_MH, bx, by, w, h, rad, 1);
    stem = (w * 27) / 100;
    if (stem < 6) stem = 6;
    mid_end = (w * 68) / 100;
    sr = gap / 2;
    /* upper slot (long) and lower slot (short -> shorter middle bar) */
    m_rrect(pet_mask_buf, PET_MW, PET_MH, bx + stem - sr, by + y1, w - stem + sr + 6, gap, sr, 0);
    m_rrect(pet_mask_buf, PET_MW, PET_MH, bx + mid_end - sr, by + y2, w - mid_end + sr + 6, gap, sr, 0);

    /* --- feet --- */
    fr = imax(4, (w * 10) / 100);
    fry = imax(3, (h * 9) / 100);
    m_ellipse(pet_mask_buf, PET_MW, PET_MH, bx + (w * 28) / 100, by + h + 1, fr, fry, 1);
    m_ellipse(pet_mask_buf, PET_MW, PET_MH, bx + (w * 72) / 100, by + h + 1, fr, fry, 1);

    /* --- arms --- */
    ar = imax(3, (h * 10) / 100);
    m_ellipse(pet_mask_buf, PET_MW, PET_MH, bx + w - 1, by + (h * 58) / 100, ar, ar + 2, 1);
    if (arm_up) {
        step = imax(2, h / 10);
        for (i = 0; i < 4; i++) {
            int ax = bx + 2 - i * step;
            int ay = by + (h * 42) / 100 - i * step;
            m_ellipse(pet_mask_buf, PET_MW, PET_MH, ax, ay, ar + (i == 3 ? 0 : 1), ar + 1, 1);
        }
    } else {
        m_ellipse(pet_mask_buf, PET_MW, PET_MH, bx - 1, by + (h * 62) / 100, ar, ar + 2, 1);
    }

    ox = cx - (bx + w / 2);
    oy = bottom - (by + h + fry);
    m_blit(fb, pet_mask_buf, PET_MW, PET_MH, ox, oy, p_hi, p_body, p_lo, p_line);

    /* hidden forms: star freckles across the space body */
    if (form == SECRET_SPACE) draw_space_body_stars(fb, ox, oy, w, h);

    /* --- glossy shine on the upper-left --- */
    gx = bx + (w * 24) / 100;
    gy = by + (h * 10) / 100;
    grx = imax(2, (w * 8) / 100);
    gry = imax(1, (h * 4) / 100);
    for (dy = -gry; dy <= gry; dy++) {
        for (dx = -grx; dx <= grx; dx++) {
            int vx = gy + dy, vy = gx + dx;
            if (vx < 0 || vx >= PET_MH || vy < 0 || vy >= PET_MW) continue;
            if (dx * dx * grx * grx + dy * dy * gry * gry > grx * grx * gry * gry) continue;
            if (pet_mask_buf[vx * PET_MW + vy]) gfx_pixel(fb, ox + vy, oy + vx, p_gloss);
        }
    }

    /* --- face --- */
    exL = bx + (w * 29) / 100;
    exR = bx + (w * 57) / 100;
    ey = by + (h * 47) / 100;
    erx = imax(2, (w * 7) / 100);
    ery = imax(3, (h * 13) / 100);
    mx = (exL + exR) / 2;
    my = by + (h * 62) / 100;
    small = w < 36;

    if (access != ACC_SHADES && !(form == SECRET_CYBER && eyes == EYE_OPEN)) {
        draw_eyes(fb, ox + exL, oy + ey, erx, ery, eyes, -1);
        draw_eyes(fb, ox + exR, oy + ey, erx, ery, eyes, 1);
    }
    if (blush) {
        int brx = imax(2, w / 14);
        int bry = imax(1, h / 16);
        mask_ellipse_paint(fb, ox, oy, exL - erx - 2, ey + ery, brx, bry, C_BLUSH);
        mask_ellipse_paint(fb, ox, oy, exR + erx + 2, ey + ery, brx, bry, C_BLUSH);
    }
    draw_mouth(fb, ox + mx, oy + my, mouth, small);

    /* BABY gets a little sprout on top unless an accessory hides it */
    if (h <= 26 && access == ACC_NONE && form == SECRET_NONE) draw_sprout(fb, cx, oy + by);

    /* --- hidden evolution signature look --- */
    if (form == SECRET_CYBER && access != ACC_SHADES) {
        draw_cyber_visor(fb, cx, oy + by, w, h);
    }
    if (form == SECRET_SPACE && access == ACC_NONE) {
        draw_space_dome(fb, cx, oy + by, w, h);
    }
    if (form == SECRET_KING && (access == ACC_NONE || access == ACC_CROWN)) {
        draw_crown(fb, cx, oy + by);
    }

    /* --- worn accessories (classic PRO or shop dress-up on any stage) --- */
    if (access == ACC_SHADES) {
        draw_shades(fb, cx, oy + by, w, h);
    } else if (access == ACC_CROWN) {
        draw_crown(fb, cx, oy + by);
    } else if (access == ACC_HEADPHONES) {
        draw_headphones(fb, cx, oy + by, w);
    } else if (access == ACC_SANTA) {
        draw_santa_hat(fb, cx, oy + by, w);
    } else if (access == ACC_CATEARS) {
        draw_cat_ears(fb, cx, oy + by, w);
    } else if (access == ACC_WIZHAT) {
        draw_wizhat(fb, cx, oy + by, w);
    } else if (access == ACC_RIBBON) {
        draw_ribbon(fb, cx, oy + by, w);
    } else if (access == ACC_SPACEHELM) {
        draw_spacehelmet(fb, cx, oy + by, w, h);
    } else if (access == ACC_CHEFHAT) {
        draw_chefhat(fb, cx, oy + by, w);
    } else if (access == ACC_HALO) {
        draw_halo(fb, cx, oy + by, w);
    }
}

/* --- egg --- */
static void draw_egg(uint16_t *fb, int cx, int bottom, int wob, int crack)
{
    static const int8_t spots[][3] = {
        { -7, -11, 2 }, { 6, -13, 1 }, { 10, -4, 2 }, { -11, 1, 2 },
        { 0, -3, 1 }, { 8, 7, 2 }, { -5, 10, 2 }, { 3, 4, 1 }, { -1, 15, 1 }
    };
    int i, ox, oy, scx, scy, rx = 17, ry = 21;
    int ecx = PET_MW / 2, ecy = PET_MH / 2;

    m_clear(pet_mask_buf, PET_MW, PET_MH);
    m_ellipse(pet_mask_buf, PET_MW, PET_MH, ecx, ecy, rx, ry, 1);
    ox = cx - ecx + wob;
    oy = bottom - (ecy + ry);
    m_blit(fb, pet_mask_buf, PET_MW, PET_MH, ox, oy, C_EGG_HI, C_EGG, C_EGG_LO, C_PET_LINE);

    scx = ox + ecx;
    scy = oy + ecy;
    for (i = 0; i < 9; i++) {
        int mx2 = ecx + spots[i][0], my2 = ecy + spots[i][1];
        if (mx2 < 0 || mx2 >= PET_MW || my2 < 0 || my2 >= PET_MH) continue;
        if (!pet_mask_buf[my2 * PET_MW + mx2]) continue;
        gfx_fill_circle(fb, scx + spots[i][0], scy + spots[i][1], spots[i][2],
                        (i & 1) ? C_EGG_SPECK2 : C_EGG_SPECK);
    }
    /* cracks grow as hatching gets close */
    if (crack >= 1) {
        gfx_line(fb, scx - 12, scy - 8, scx - 6, scy - 4, C_PET_LINE);
        gfx_line(fb, scx - 6, scy - 4, scx - 1, scy - 8, C_PET_LINE);
        gfx_line(fb, scx - 1, scy - 8, scx + 4, scy - 3, C_PET_LINE);
        gfx_line(fb, scx + 4, scy - 3, scx + 8, scy - 7, C_PET_LINE);
    }
    if (crack >= 2) {
        gfx_line(fb, scx + 2, scy - 16, scx + 7, scy - 12, C_PET_LINE);
        gfx_line(fb, scx + 7, scy - 12, scx + 12, scy - 16, C_PET_LINE);
        gfx_line(fb, scx - 10, scy + 4, scx - 4, scy + 8, C_PET_LINE);
        gfx_line(fb, scx - 4, scy + 8, scx + 1, scy + 4, C_PET_LINE);
    }
    if (crack >= 3) {
        gfx_line(fb, scx + 1, scy - 8, scx - 3, scy + 1, C_PET_LINE);
        gfx_line(fb, scx - 3, scy + 1, scx + 3, scy + 9, C_PET_LINE);
        gfx_line(fb, scx + 3, scy + 9, scx + 7, scy + 4, C_PET_LINE);
        gfx_line(fb, scx + 8, scy - 7, scx + 13, scy - 1, C_PET_LINE);
    }
}

/* --- snacks & broom for room animations --- */
static void draw_snack(uint16_t *fb, int x, int y, int kind)
{
    if (kind == 0) {
        draw_spr(fb, x - 8, y - 7, &SPR_ONIGIRI, 1);
    } else if (kind == 1) {
        gfx_fill_rect(fb, x - 7, y - 2, 14, 6, C_CAKE);
        gfx_fill_rect(fb, x - 7, y - 5, 14, 4, C_KEY_PINK);
        gfx_fill_rect(fb, x - 7, y + 3, 14, 1, C_CUSHION_DK);
        gfx_fill_circle(fb, x, y - 7, 2, C_JEWEL_R);
        gfx_pixel(fb, x - 1, y - 8, C_WHITE);
    } else {
        int i;
        for (i = 0; i < 11; i++) {
            int hw = 4 - (i * 4) / 11;
            gfx_hline(fb, x - hw, x + hw, y - 4 + i, C_CARROT);
        }
        gfx_vline(fb, x - 1, y - 3, y + 4, C_CARROT_HI);
        gfx_line(fb, x, y - 5, x - 3, y - 10, C_LEAF);
        gfx_line(fb, x, y - 5, x, y - 11, C_LEAF);
        gfx_line(fb, x, y - 5, x + 3, y - 10, C_LEAF);
    }
}

static void draw_broom(uint16_t *fb, int x, int y)
{
    int k, i;
    for (k = 0; k < 2; k++) gfx_line(fb, x + 16 + k, y - 14, x + 4 + k, y - 1, C_WOOD_LT);
    for (i = 0; i < 10; i++) {
        int hw = 4 + i / 2;
        gfx_hline(fb, x - hw - 2 + i / 3, x + hw - 2 + i / 3, y + i, C_GOLD);
    }
    gfx_hline(fb, x - 4, x + 3, y, C_WOOD_DK);
    gfx_hline(fb, x - 4, x + 3, y + 1, C_WOOD_DK);
    for (i = 0; i < 3; i++) gfx_line(fb, x - 4 + i * 3, y + 3, x - 3 + i * 3, y + 9, C_GOLD_DK);
    draw_sparkle(fb, x + 12, y + 5, 3, C_WHITE);
    draw_sparkle(fb, x - 8, y - 3, 2, C_MINT_HI);
}

/* ============================================================ bubble & pop */

static void draw_bubble(const Game *g, uint16_t *fb)
{
    int tw, w, h, bx, by, i, tx0, head_top;
    uint16_t bg = C_WHITE, edge = C_MINT_DK, tx = C_TXT_DARK;
    if (g->bubble_t <= 0 || g->bubble[0] == 0) return;
    tw = gfx_text_width(g->bubble, 1);
    w = tw + 12;
    h = 15;
    bx = 128 - w / 2;
    if (bx < 4) bx = 4;
    if (bx + w > 252) bx = 252 - w;

    if (g->state == ST_PLAY) {
        if (g->mg_phase == MG_PHASE_RESULT) return;   /* keep mini-game result screens clean */
        by = 28;
    } else {
        head_top = 104;
        {
            int acc = game_equipped_acc(g);
            if (g->stage == PET_BABY) head_top = 146 - 25 - 9;
            else if (g->stage == PET_KID) head_top = 146 - 36 - 4;
            else if (g->stage >= PET_PRO) head_top = 146 - 42 - 4;
            head_top -= acc_top_extra(acc);
            if (g->secret_form == SECRET_KING && acc == ACC_NONE) head_top -= 15;
            else if (g->secret_form == SECRET_SPACE && acc == ACC_NONE) head_top -= 16;
        }
        by = head_top - 21;
        if (by < 30) by = 30;
        /* keep the 420 note on the corkboard visible */
        if (by < 90 && bx < 116 && bx + w > 68) {
            bx = 116;
            if (bx + w > 252) bx = 252 - w;
        }
    }
    switch (g->bubble_kind) {
        case 1: bg = PIX15(31, 24, 28); edge = PIX15(24, 8, 15); tx = PIX15(4, 1, 3); break;
        case 2: bg = PIX15(31, 30, 18); edge = PIX15(26, 14, 3); tx = PIX15(4, 2, 1); break;
        case 3: bg = PIX15(24, 24, 31); edge = PIX15(8, 8, 20); tx = PIX15(2, 2, 6); break;
        case 4: bg = PIX15(31, 29, 23); edge = PIX15(24, 15, 6); tx = PIX15(4, 2, 1); break;
        case 5: bg = C_GOLD_HI; edge = C_GOLD_LINE; tx = PIX15(4, 2, 0); break;
        default: break;
    }
    tx0 = 128;
    if (tx0 < bx + 10 || tx0 > bx + w - 10) tx0 = bx + w / 2;
    for (i = 0; i < 5; i++) gfx_hline(fb, tx0 - (5 - i), tx0 + (5 - i), by + h + i, edge);
    for (i = 0; i < 4; i++) gfx_hline(fb, tx0 - (4 - i), tx0 + (4 - i), by + h + i - 1, bg);
    gfx_round_rect(fb, bx, by, w, h, 6, bg, edge);
    gfx_text(fb, bx + 6, by + 4, g->bubble, tx, 1);
}

static void draw_pop(const Game *g, uint16_t *fb)
{
    int y;
    uint16_t col;
    if (g->pop_t <= 0) return;
    y = g->pop_y - (34 - g->pop_t) / 3;
    col = g->pop_tint == 1 ? C_GOLD_HI : (g->pop_tint == 2 ? C_WARN : C_WHITE);
    gfx_text_center_shadow(fb, iclamp(g->pop_x, 20, 236), y, g->pop_txt, col, PIX15(2, 2, 5), 1);
}

/* v1.3.0 finished-product name symbols: each symbol is 6 bits, packed into
 * TRVP bytes (p[181] = length, p[186..189] = symbols, p[190..191] = product
 * count in v2; v3 reuses the same 5-symbol packing for app gallery names and
 * the owner name).  v1.4.0 extended the table from 48 to 57 symbols so the
 * Korean owner presets (권팝 / 권은우 / 대표님 / 주인님) can be stored too. */
static const char *const name_syms[NAME_SYM_COUNT] = {
    "", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M",
    "N", "O", "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z",
    "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", " ",
    "앱", "트", "래", "버", "민", "게", "임", "그", "킬", "러",
    "권", "팝", "은", "우", "대", "표", "님", "주", "인"
};
static const char *const name_presets[NAME_PRESET_COUNT] = { "420앱", "트래버OS", "민트게임", "버그킬러" };
static const char *const owner_presets[NAME_PRESET_COUNT] = { "권팝", "권은우", "대표님", "주인님" };

/* v1.4.0 shorts review lines: Trevor brags about the funny shorts he just
 * watched when the 쇼츠 activity ends (bubble + codex line).  Every line is
 * <= 116 px at 1x so "쇼츠 NNNN회 · 최근: <review>" fits the codex row. */
static const char *const shorts_reviews[SHORTS_REVIEW_COUNT] = {
    "방금 420 고양이 봄!",
    "코딩 1분 쇼츠 봤어!",
    "버그 잡는 강아지 꿀잼",
    "트래버 춤 쇼츠 대박!",
    "오목 9수 승리 봤어!",
    "우주선 발사 쇼츠 봄!",
    "레트로 게임 쇼츠 봄!",
    "눈사람 쇼츠 봤어!",
    "라면 끓이는 팁 봤어!",
    "DSi 팁 쇼츠 꿀잼!"
};

static int name_char_len(unsigned char c0)
{
    if (c0 == 0) return 0;
    if (c0 < 0x80) return 1;
    if ((c0 & 0xE0) == 0xC0) return 2;
    if ((c0 & 0xF0) == 0xE0) return 3;
    return 1;
}

/* returns symbol id 1..NAME_SYM_COUNT-1, 0 if unknown, -1 at end; *clen = bytes */
static int name_sym_of(const char *p, int *clen)
{
    int i, l, k;
    unsigned char c0 = (unsigned char)p[0];
    l = name_char_len(c0);
    if (clen) *clen = l;
    if (l == 0) return -1;
    for (i = 1; i < NAME_SYM_COUNT; i++) {
        int sl = 0;
        while (name_syms[i][sl]) sl++;
        if (sl != l) continue;
        for (k = 0; k < l; k++) if (p[k] != name_syms[i][k]) break;
        if (k == l) return i;
    }
    return 0;
}

static int name_count_syms(const char *s)
{
    int n = 0, cl;
    while (*s && n < NAME_MAX_LEN) {
        int sym = name_sym_of(s, &cl);
        if (sym <= 0 || cl <= 0) break;
        s += cl;
        n++;
    }
    return n;
}

/* pack up to NAME_MAX_LEN symbols (6 bits each) into a 32-bit word */
static unsigned int name_pack(const char *s, int *out_len)
{
    unsigned int packed = 0;
    int len = 0, cl = 0;
    const char *np = s;
    while (np && *np && len < NAME_MAX_LEN) {
        int sym = name_sym_of(np, &cl);
        if (sym <= 0 || cl <= 0) break;
        packed |= (unsigned int)sym << (len * 6);
        len++;
        np += cl;
    }
    if (out_len) *out_len = len;
    return packed;
}

/* unpack up to nlen symbols into dst (dst must hold 5*3+1 bytes) */
static void name_unpack(unsigned int packed, int nlen, char *dst)
{
    int k;
    char *d = dst;
    if (nlen > NAME_MAX_LEN) nlen = NAME_MAX_LEN;
    if (nlen < 0) nlen = 0;
    for (k = 0; k < nlen; k++) {
        int sym = (int)((packed >> (k * 6)) & 63u);
        const char *ss;
        if (sym <= 0 || sym >= NAME_SYM_COUNT) break;
        ss = name_syms[sym];
        while (*ss) *d++ = *ss++;
    }
    *d = 0;
}

/* bounded UTF-8 copy for the 32-byte name buffers (never splits a syllable) */
static void name_copy_bounded(char *dst, int cap, const char *src)
{
    int n = 0;
    while (src && *src) {
        int l = name_char_len((unsigned char)*src);
        int k;
        if (l <= 0) l = 1;
        if (n + l >= cap) break;
        for (k = 0; k < l; k++) dst[n++] = src[k];
        src += l;
    }
    dst[n] = 0;
}

/* v1.3.0 achievement definitions (shared by the banner, stats page and checks) */
static const char *const ach_names[ACH_COUNT] = {
    "첫 부화", "꼬마 진화", "프로 진화", "숨겨진 진화", "첫 미니게임", "미니게임 고득점",
    "코인 부자 420", "가구 수집가", "패션왕", "날씨 관찰", "연속 돌봄", "420 수집가"
};
static const char *const ach_descs[ACH_COUNT] = {
    "아기 탄생", "첫 진화", "3단계 진화", "전설 발견", "한 판 완료", "40점 돌파",
    "코인 420", "가구 6개", "코스튬 10개", "날씨 5종", "10연속 돌봄", "황금별 10개"
};
static const int ach_rewards[ACH_COUNT] = { 20, 25, 40, 60, 20, 30, 50, 40, 60, 30, 30, 40 };

/* v1.3.0 achievement unlock banner on the top screen */
static void draw_ach_popup(const Game *g, uint16_t *fb)
{
    char line[SBUF_CAP];
    int tw, w, x, y, on;
    if (g->ach_pop_t <= 0 || g->state == ST_PLAY) return;
    if (g->ach_pop_id < 0 || g->ach_pop_id >= ACH_COUNT) return;
    str_copy(line, "업적 달성! ");
    str_cat(line, ach_names[g->ach_pop_id]);
    str_cat(line, " +");
    str_cat_int(line, g->ach_pop_coins);
    str_cat(line, "코인");
    tw = gfx_text_width(line, 1);
    w = tw + 22;
    if (w > 248) w = 248;
    x = 128 - w / 2;
    y = 26;
    on = ((g->frame / 8) & 1) == 0;
    gfx_round_gradient(fb, x, y, w, 22, 8,
                       on ? C_GOLD_HI : C_MINT_HI, on ? C_GOLD : C_MINT,
                       on ? C_GOLD_LINE : C_MINT_DK);
    draw_sparkle(fb, x + 8, y + 6, 2, C_WHITE);
    draw_sparkle(fb, x + w - 8, y + 16, 2, C_WHITE);
    gfx_text_center_shadow(fb, 128, y + 7, line, PIX15(4, 2, 0), on ? C_GOLD_HI : C_MINT_HI, 1);
}

/* ============================================================ attic room (top) */

static void dim_fb(uint16_t *fb, int num, int den)
{
    int i;
    for (i = 0; i < SCREEN_W * SCREEN_H; i++) {
        uint16_t c = fb[i];
        int r = (c & 31) * num / den;
        int gg = ((c >> 5) & 31) * num / den;
        int b = ((c >> 10) & 31) * num / den + 1;
        if (b > 31) b = 31;
        fb[i] = (uint16_t)(0x8000u | (uint16_t)r | ((uint16_t)gg << 5) | ((uint16_t)b << 10));
    }
}

/* v1.3.0 weather helpers (all clipped to the window glass) */
static void draw_rainbow_glass(uint16_t *fb, int gx, int gy, int gw, int gh)
{
    static const uint16_t bands[7] = {
        C_RB_RED, C_RB_ORG, C_RB_YEL, C_RB_GRN, C_RB_BLU, C_RB_IND, C_RB_VIO
    };
    int rcx = gx + gw / 2 - 4, rcy = gy + gh + 14;
    int x, y, b;
    for (y = gy; y < gy + gh; y++) {
        for (x = gx; x < gx + gw; x++) {
            int dx = x - rcx, dy = y - rcy;
            int d2 = dx * dx + dy * dy;
            for (b = 0; b < 7; b++) {
                int r = 62 - b * 2;
                if (d2 <= r * r && d2 > (r - 2) * (r - 2)) { gfx_pixel(fb, x, y, bands[b]); break; }
            }
        }
    }
}

static void draw_weather_drops(uint16_t *fb, const Game *g, int gx, int gy, int gw, int gh, int kind, int night)
{
    int i;
    if (kind == WTH_RAIN) {
        for (i = 0; i < 26; i++) {
            int rx = 1 + (i * 37 + 13) % (gw - 3);
            int ry = (i * 53 + g->frame * (3 + (i & 1))) % (gh - 3);
            int sx = gx + rx, sy = gy + ry;
            uint16_t c = night ? PIX15(11, 16, 26) : C_RAIN_DROP;
            gfx_pixel(fb, sx, sy, c);
            gfx_pixel(fb, sx + 1, sy + 1, c);
            gfx_pixel(fb, sx + 2, sy + 2, c);
            if ((i & 3) == 0) gfx_pixel(fb, sx + 1, sy, night ? PIX15(21, 26, 31) : PIX15(26, 31, 31));
        }
    } else if (kind == WTH_SNOW) {
        for (i = 0; i < 30; i++) {
            int base = 1 + (i * 41 + 7) % (gw - 3);
            int drift = tri_wave(g->frame / 4 + i * 9, 40, 4) - 2;
            int rx = base + drift;
            int ry = 1 + (i * 47 + g->frame / 2) % (gh - 3);
            int sx, sy;
            uint16_t c = night ? PIX15(21, 24, 31) : C_WHITE;
            uint16_t sh = night ? PIX15(9, 12, 22) : PIX15(13, 19, 30);
            if (rx < 1) rx = 1;
            if (rx > gw - 3) rx = gw - 3;
            sx = gx + rx; sy = gy + ry;
            gfx_pixel(fb, sx + 1, sy + 1, sh);
            gfx_pixel(fb, sx, sy, c);
            if ((i % 3) == 0) {
                gfx_pixel(fb, sx - 1, sy, c);
                gfx_pixel(fb, sx + 1, sy, c);
                gfx_pixel(fb, sx, sy - 1, c);
                gfx_pixel(fb, sx, sy + 1, c);
            }
        }
    }
}

static void draw_window_glass(uint16_t *fb, const Game *g, int gx, int gy, int gw, int gh, int night)
{
    int x0 = gx, y0 = gy, x1 = gx + gw - 1, y1 = gy + gh - 1;
    int i;
    int cxh = gx + 52, tipy = gy + gh - 26;
    int wth = g->weather;
    int c1x, c2x;
    if (wth < 0 || wth >= WTH_COUNT) wth = WTH_CLEAR;

    if (night) {
        static const int8_t stars[][2] = {
            { 6, 10 }, { 18, 6 }, { 30, 14 }, { 44, 8 }, { 62, 6 }, { 72, 18 },
            { 10, 28 }, { 24, 36 }, { 40, 32 }, { 70, 34 }, { 14, 48 }, { 34, 52 },
            { 54, 48 }, { 74, 56 }
        };
        gfx_gradient_rect(fb, gx, gy, gw, gh, C_NIGHT_TOP, C_NIGHT_BOT);
        if (wth != WTH_RAIN && wth != WTH_SNOW) {
            for (i = 0; i < 14; i++) {
                int sx = gx + stars[i][0], sy = gy + stars[i][1];
                int tw = ((g->frame / 10) + i * 3) % 6;
                if (tw == 0) {
                    gfx_pixel(fb, sx, sy, C_STARW);
                } else if (tw == 1) {
                    draw_sparkle(fb, sx, sy, 2, C_STARW);
                } else {
                    gfx_pixel(fb, sx, sy, C_STARW);
                    gfx_pixel(fb, sx + 1, sy, PIX15(18, 22, 30));
                }
            }
        }
        /* clouds roll in for rainy / snowy nights, otherwise show the moon */
        if (wth == WTH_RAIN || wth == WTH_SNOW) {
            c1x = gx + 6 + tri_wave(g->frame / 8, 60, 14);
            clip_ellipse(fb, c1x, gy + 18, 16, 7, wth == WTH_RAIN ? C_RAIN_CLOUD : PIX15(19, 22, 30), x0, y0, x1, y1);
            clip_ellipse(fb, c1x + 14, gy + 20, 11, 6, wth == WTH_RAIN ? C_RAIN_CLOUD2 : PIX15(23, 26, 31), x0, y0, x1, y1);
            clip_ellipse(fb, gx + 50, gy + 30, 14, 6, wth == WTH_RAIN ? C_RAIN_CLOUD : PIX15(19, 22, 30), x0, y0, x1, y1);
        } else {
            /* crescent moon */
            int mx2 = gx + 56, my2 = gy + 16;
            uint16_t mbg = gfx_mix(C_NIGHT_TOP, C_NIGHT_BOT, ((my2 - gy) * 16) / gh);
            gfx_fill_circle(fb, mx2, my2, 8, C_MOON);
            gfx_fill_circle(fb, mx2 - 5, my2 - 3, 7, mbg);
        }
    } else if (wth == WTH_RAIN) {
        gfx_gradient_rect(fb, gx, gy, gw, gh, C_RAIN_TOP, C_RAIN_BOT);
        c1x = gx + 8 + tri_wave(g->frame / 8, 60, 14);
        c2x = gx + 16 + tri_wave(g->frame / 8 + 30, 70, 16);
        clip_ellipse(fb, c1x, gy + 16, 17, 8, C_RAIN_CLOUD2, x0, y0, x1, y1);
        clip_ellipse(fb, c1x - 9, gy + 19, 10, 6, C_RAIN_CLOUD, x0, y0, x1, y1);
        clip_ellipse(fb, c1x + 10, gy + 18, 11, 6, C_RAIN_CLOUD, x0, y0, x1, y1);
        clip_ellipse(fb, c2x, gy + 34, 15, 7, C_RAIN_CLOUD, x0, y0, x1, y1);
        clip_ellipse(fb, c2x + 8, gy + 36, 9, 5, C_RAIN_CLOUD2, x0, y0, x1, y1);
    } else if (wth == WTH_SNOW) {
        gfx_gradient_rect(fb, gx, gy, gw, gh, C_SNOW_TOP, C_SNOW_BOT);
        c1x = gx + 10 + tri_wave(g->frame / 9, 60, 14);
        c2x = gx + 20 + tri_wave(g->frame / 9 + 30, 70, 16);
        clip_ellipse(fb, c1x, gy + 20, 16, 7, C_SNOW_CLOUD, x0, y0, x1, y1);
        clip_ellipse(fb, c1x + 8, gy + 22, 10, 5, PIX15(24, 28, 31), x0, y0, x1, y1);
        clip_ellipse(fb, c2x, gy + 40, 13, 6, C_SNOW_CLOUD, x0, y0, x1, y1);
    } else if (wth == WTH_SUNSET) {
        gfx_gradient_rect(fb, gx, gy, gw, gh, C_SET_TOP, C_SET_BOT);
        gfx_fill_circle(fb, gx + 44, gy + gh - 22, 16, C_SET_GLOW);
        gfx_fill_circle(fb, gx + 44, gy + gh - 22, 10, C_SET_SUN);
        gfx_fill_circle(fb, gx + 40, gy + gh - 25, 4, PIX15(31, 30, 20));
        c1x = gx + 10 + tri_wave(g->frame / 6, 70, 20);
        c2x = gx + 24 + tri_wave(g->frame / 6 + 35, 90, 22);
        clip_ellipse(fb, c1x, gy + 30, 15, 5, C_SET_CLOUD, x0, y0, x1, y1);
        clip_ellipse(fb, c1x + 8, gy + 32, 9, 4, C_SET_CLOUD, x0, y0, x1, y1);
        clip_ellipse(fb, c2x, gy + 46, 12, 4, PIX15(23, 11, 22), x0, y0, x1, y1);
    } else if (wth == WTH_RAINBOW) {
        gfx_gradient_rect(fb, gx, gy, gw, gh, C_SKY_TOP, C_SKY_BOT);
        gfx_fill_circle(fb, gx + 58, gy + 16, 9, C_SUN_GLOW);
        gfx_fill_circle(fb, gx + 58, gy + 16, 5, C_SUN);
        draw_rainbow_glass(fb, gx, gy, gw, gh);
        c1x = gx + 8 + tri_wave(g->frame / 5, 70, 18);
        c2x = gx + 18 + tri_wave(g->frame / 5 + 35, 90, 20);
        clip_ellipse(fb, c1x, gy + 50, 11, 4, C_CLOUD_DAY, x0, y0, x1, y1);
        clip_ellipse(fb, c1x + 7, gy + 51, 7, 3, C_CLOUD_DAY, x0, y0, x1, y1);
        clip_ellipse(fb, c2x, gy + 58, 9, 4, C_CLOUD_DAY, x0, y0, x1, y1);
    } else {
        gfx_gradient_rect(fb, gx, gy, gw, gh, C_SKY_TOP, C_SKY_BOT);
        /* sun */
        gfx_fill_circle(fb, gx + 58, gy + 16, 10, C_SUN_GLOW);
        gfx_fill_circle(fb, gx + 58, gy + 16, 6, C_SUN);
        /* clouds drift back and forth inside the glass */
        c1x = gx + 10 + tri_wave(g->frame / 5, 70, 22);
        c2x = gx + 14 + tri_wave(g->frame / 5 + 35, 90, 24);
        clip_ellipse(fb, c1x, gy + 32, 11, 5, C_CLOUD_DAY, x0, y0, x1, y1);
        clip_ellipse(fb, c1x - 5, gy + 34, 6, 4, C_CLOUD_DAY, x0, y0, x1, y1);
        clip_ellipse(fb, c1x + 6, gy + 33, 7, 4, C_CLOUD_DAY, x0, y0, x1, y1);
        clip_ellipse(fb, c2x, gy + 50, 9, 4, C_CLOUD_DAY, x0, y0, x1, y1);
        clip_ellipse(fb, c2x - 4, gy + 52, 5, 3, C_CLOUD_DAY, x0, y0, x1, y1);
        clip_ellipse(fb, c2x + 5, gy + 51, 5, 3, C_CLOUD_DAY, x0, y0, x1, y1);
    }

    /* distant hill */
    {
        uint16_t hill = night ? C_HILL_DK : (wth == WTH_RAIN ? C_RAIN_HILL : (wth == WTH_SNOW ? C_SNOW_HILL : C_HILL));
        if (wth == WTH_SUNSET && !night) hill = PIX15(13, 6, 12);
        clip_ellipse(fb, gx + 30, gy + gh, 42, 17, hill, x0, y0, x1, y1);
    }

    /* tiny cozy house (same in day & night, window glows at night) */
    for (i = 0; i < 8; i++) {
        int half = 1 + i;
        clip_hline(fb, cxh - half, cxh + half, tipy + i, C_HOUSE_ROOF, x0, y0, x1, y1);
    }
    clip_rect(fb, cxh - 8, tipy + 8, 17, gh - 8 - 26 + 1, C_HOUSE_WALL, x0, y0, x1, y1);
    clip_rect(fb, cxh + 5, tipy - 4, 4, 9, C_HOUSE_ROOF, x0, y0, x1, y1);         /* chimney */
    clip_rect(fb, cxh - 6, tipy + 11, 4, 4, C_HOUSE_WIN, x0, y0, x1, y1);         /* lit window */
    clip_rect(fb, cxh + 2, tipy + 15, 5, 8, C_HOUSE_ROOF, x0, y0, x1, y1);        /* door */
    if (night) {
        /* soft glow around the lit window */
        clip_rect(fb, cxh - 7, tipy + 10, 6, 6, PIX15(31, 29, 20), x0, y0, x1, y1);
        clip_rect(fb, cxh - 6, tipy + 11, 4, 4, C_HOUSE_WIN, x0, y0, x1, y1);
    }
    /* snow blankets the roof and wall */
    if (wth == WTH_SNOW) {
        for (i = 0; i < 6; i++) {
            int half = 3 + i;
            clip_hline(fb, cxh - half - 2, cxh + half + 2, tipy + i, PIX15(29, 31, 31), x0, y0, x1, y1);
        }
        clip_rect(fb, cxh - 8, tipy + 8, 17, 2, PIX15(29, 31, 31), x0, y0, x1, y1);
    }
    /* falling rain / snow drifts across the whole pane */
    if (wth == WTH_RAIN || wth == WTH_SNOW) {
        draw_weather_drops(fb, g, gx, gy, gw, gh, wth, night);
    }
}

static void draw_window(uint16_t *fb, const Game *g, int night)
{
    int wx = 150, wy = 22, ww = 92, wh = 86;
    int gx = wx + 6, gy = wy + 6, gw = ww - 12, gh = wh - 12;
    uint16_t f_dk = night ? gfx_shade(C_WOOD_DK, 11, 16) : C_WOOD_DK;
    uint16_t f_lt = night ? gfx_shade(C_WOOD_LT, 11, 16) : C_WOOD_LT;

    gfx_fill_rect(fb, wx - 2, wy - 2, ww + 4, wh + 4, f_dk);
    gfx_fill_rect(fb, wx, wy, ww, wh, f_lt);
    draw_window_glass(fb, g, gx, gy, gw, gh, night);
    /* mullions */
    gfx_fill_rect(fb, gx + 38, gy, 3, gh, f_lt);
    gfx_fill_rect(fb, gx, gy + 34, gw, 3, f_lt);
    gfx_rect(fb, gx - 1, gy - 1, gw + 2, gh + 2, f_dk);
    /* sill */
    gfx_fill_rect(fb, wx - 8, wy + wh - 1, ww + 16, 5, f_lt);
    gfx_fill_rect(fb, wx - 8, wy + wh + 4, ww + 16, 2, f_dk);
}

static void draw_lights(uint16_t *fb, const Game *g, int night)
{
    int seg, i;
    uint16_t wire = night ? gfx_shade(C_WIRE, 11, 16) : C_WIRE;
    uint16_t glow = night ? gfx_mix(C_WOOD_DK, C_BULB, 10) : C_BULB_GLOW;
    for (seg = 0; seg < 2; seg++) {
        int x0 = seg == 0 ? 0 : 128, x1 = seg == 0 ? 128 : 256;
        int y0 = 10, sag = seg == 0 ? 24 : 11;
        for (i = 0; i <= 48; i++) {
            int xx = x0 + (x1 - x0) * i / 48;
            int yy = y0 + sag * 4 * i * (48 - i) / (48 * 48);
            gfx_pixel(fb, xx, yy, wire);
            gfx_pixel(fb, xx, yy + 1, wire);
        }
        for (i = 0; i < 7; i++) {
            int t = 6 + i * 6;
            int xx = x0 + (x1 - x0) * t / 48;
            int yy = y0 + sag * 4 * t * (48 - t) / (48 * 48) + 3;
            int tw = ((g->frame / 12) + i * 2) % 4;
            gfx_fill_circle(fb, xx, yy, (night ? 4 : 3) + (tw == 0 ? 1 : 0), glow);
            gfx_fill_circle(fb, xx, yy, 2, C_BULB);
            if (night && tw == 0) gfx_fill_circle(fb, xx - 1, yy - 1, 1, C_WHITE);
        }
    }
}

static void draw_shelf(uint16_t *fb)
{
    /* plank + brackets */
    gfx_fill_rect(fb, 10, 46, 90, 4, C_WOOD_LT);
    gfx_fill_rect(fb, 10, 50, 90, 2, C_WOOD_DK);
    gfx_fill_rect(fb, 16, 52, 3, 7, C_WOOD_DK);
    gfx_line(fb, 19, 58, 26, 52, C_WOOD_DK);
    gfx_fill_rect(fb, 42, 52, 3, 7, C_WOOD_DK);
    gfx_line(fb, 45, 58, 52, 52, C_WOOD_DK);

    /* --- golden OMOK trophy --- */
    gfx_circle(fb, 19, 28, 4, C_GOLD);
    gfx_circle(fb, 19, 28, 3, C_GOLD);
    gfx_circle(fb, 47, 28, 4, C_GOLD);
    gfx_circle(fb, 47, 28, 3, C_GOLD);
    gfx_fill_round_rect(fb, 21, 21, 24, 16, 5, C_GOLD);
    gfx_fill_round_rect(fb, 22, 22, 22, 4, 2, C_GOLD_HI);
    gfx_fill_round_rect(fb, 22, 32, 22, 4, 2, C_GOLD_DK);
    gfx_text_center(fb, 33, 26, "OMOK", C_GOLD_LINE, 1);
    gfx_fill_rect(fb, 28, 36, 10, 2, C_GOLD);
    gfx_fill_rect(fb, 31, 38, 5, 4, C_GOLD_DK);
    gfx_fill_rect(fb, 24, 42, 19, 4, C_WOOD_DK);
    gfx_fill_rect(fb, 26, 42, 15, 1, C_WOOD_LT);

    /* --- mini christmas tree --- */
    gfx_fill_rect(fb, 61, 42, 4, 4, C_WOOD_DK);
    tri_up_fill(fb, 63, 41, 10, 9, C_TREE);
    tri_up_fill(fb, 63, 35, 8, 8, C_TREE);
    tri_up_fill(fb, 63, 29, 6, 7, C_TREE);
    gfx_line(fb, 59, 40, 55, 41, C_TREE_HI);
    gfx_line(fb, 59, 35, 56, 36, C_TREE_HI);
    gfx_line(fb, 60, 29, 58, 30, C_TREE_HI);
    gfx_fill_circle(fb, 66, 38, 1, C_JEWEL_R);
    gfx_fill_circle(fb, 59, 34, 1, C_GOLD_HI);
    gfx_fill_circle(fb, 66, 31, 1, C_JEWEL_B);
    draw_sparkle(fb, 63, 21, 3, C_GOLD);
    gfx_fill_circle(fb, 63, 21, 1, C_GOLD_HI);

    /* --- red gift box --- */
    gfx_fill_round_rect(fb, 80, 36, 15, 10, 2, C_GIFT);
    gfx_fill_rect(fb, 86, 36, 3, 10, C_GOLD);
    gfx_fill_rect(fb, 80, 40, 15, 2, C_GOLD);
    gfx_fill_circle(fb, 85, 34, 2, C_GOLD);
    gfx_fill_circle(fb, 90, 34, 2, C_GOLD);
    gfx_fill_rect(fb, 81, 37, 3, 2, C_GIFT_HI);
}

static void draw_corkboard(uint16_t *fb)
{
    gfx_fill_round_rect(fb, 68, 54, 44, 34, 2, C_CORK_FRAME);
    gfx_fill_round_rect(fb, 70, 56, 40, 30, 1, C_CORK);

    gfx_fill_rect(fb, 73, 59, 10, 9, C_NOTE_Y);
    gfx_fill_rect(fb, 76, 60, 2, 2, C_PIN);
    gfx_hline(fb, 75, 80, 64, C_CORK_FRAME);
    gfx_hline(fb, 75, 79, 66, C_CORK_FRAME);

    gfx_fill_rect(fb, 85, 58, 9, 8, C_NOTE_B);
    gfx_fill_rect(fb, 88, 59, 2, 2, C_PIN);
    gfx_hline(fb, 87, 92, 63, C_CORK_FRAME);

    gfx_fill_rect(fb, 96, 60, 9, 8, C_NOTE_P);
    gfx_fill_rect(fb, 99, 61, 2, 2, C_PIN);

    /* the 420 note */
    gfx_fill_rect(fb, 78, 69, 22, 13, C_NOTE_W);
    gfx_round_rect_line(fb, 78, 69, 22, 13, 1, C_CORK_FRAME);
    gfx_fill_rect(fb, 88, 70, 2, 2, C_PIN);
    gfx_text_center(fb, 89, 74, "420", C_PIN, 1);

    /* tiny CD */
    gfx_fill_circle(fb, 105, 82, 4, PIX15(23, 25, 28));
    gfx_circle(fb, 105, 82, 3, PIX15(16, 18, 21));
    gfx_fill_circle(fb, 105, 82, 1, C_CORK_FRAME);
}

static void draw_desk(uint16_t *fb, const Game *g)
{
    const RoomPal *pal = room_pal(g);
    int lit = !g->sleeping;
    int i;

    /* warm lamp halo on the wall */
    if (lit) {
        gfx_fill_circle(fb, 100, 106, 13, gfx_mix(pal->wall_bot, C_BULB, 5));
        gfx_fill_circle(fb, 100, 106, 9, gfx_mix(pal->wall_bot, C_BULB, 9));
    }

    /* legs */
    gfx_fill_rect(fb, 9, 125, 6, 24, C_WOOD_DK);
    gfx_fill_rect(fb, 10, 126, 2, 22, C_WOOD_MID);
    gfx_fill_rect(fb, 97, 125, 6, 24, C_WOOD_DK);
    gfx_fill_rect(fb, 98, 126, 2, 22, C_WOOD_MID);
    /* desktop */
    gfx_fill_rect(fb, 5, 118, 102, 6, C_WOOD_LT);
    gfx_fill_rect(fb, 5, 123, 102, 2, C_WOOD_DK);
    gfx_hline(fb, 5, 106, 118, gfx_mix(C_WOOD_LT, C_WHITE, 4));

    /* retro CRT monitor with a tiny retro desktop */
    gfx_fill_round_rect(fb, 13, 82, 48, 37, 5, C_CRT);
    gfx_round_rect_line(fb, 13, 82, 48, 37, 5, C_CRT_SH);
    gfx_fill_round_rect(fb, 17, 86, 40, 28, 3, C_CRT_SH);
    gfx_gradient_rect(fb, 19, 88, 36, 22, C_SCR_TOP, C_SCR_BOT);
    /* four-colour window flag */
    gfx_fill_rect(fb, 30, 92, 4, 4, C_WIN_R);
    gfx_fill_rect(fb, 34, 92, 4, 4, C_WIN_G);
    gfx_fill_rect(fb, 30, 96, 4, 4, C_WIN_B);
    gfx_fill_rect(fb, 34, 96, 4, 4, C_WIN_Y);
    /* taskbar */
    gfx_fill_rect(fb, 19, 105, 36, 5, C_TASKBAR);
    gfx_fill_rect(fb, 20, 106, 5, 3, C_TREE_HI);
    gfx_pixel(fb, 27, 107, C_TXT);
    gfx_pixel(fb, 29, 107, C_TXT);
    gfx_pixel(fb, 31, 107, C_TXT_DIM);
    /* power led */
    gfx_fill_circle(fb, 57, 116, 1, C_WIN_G);

    /* keyboard with a pink spacebar */
    gfx_fill_round_rect(fb, 23, 112, 50, 11, 2, C_KEY);
    gfx_round_rect_line(fb, 23, 112, 50, 11, 2, C_KEY_SH);
    {
        int r, c;
        for (r = 0; r < 2; r++)
            for (c = 0; c < 14; c++)
                gfx_fill_rect(fb, 26 + c * 3, 114 + r * 3, 2, 2, C_KEY_SH);
    }
    gfx_fill_rect(fb, 26, 120, 5, 2, C_KEY_SH);
    gfx_fill_rect(fb, 33, 120, 5, 2, C_KEY_SH);
    gfx_fill_round_rect(fb, 40, 119, 20, 3, 1, C_KEY_PINK);
    gfx_fill_rect(fb, 42, 120, 16, 1, C_KEY_PINK_HI);
    gfx_fill_rect(fb, 63, 120, 5, 2, C_KEY_SH);
    gfx_fill_rect(fb, 69, 120, 3, 2, C_KEY_SH);

    /* mouse */
    gfx_fill_ellipse(fb, 82, 119, 4, 3, C_KEY);
    gfx_vline(fb, 82, 116, 117, C_KEY_SH);

    /* desk lamp */
    gfx_fill_ellipse(fb, 99, 118, 6, 2, C_WOOD_DK);
    gfx_fill_rect(fb, 98, 104, 2, 14, C_LAMP_BASE);
    for (i = 0; i < 9; i++) {
        int hw = 3 + i / 2;
        gfx_hline(fb, 99 - hw, 99 + hw, 96 + i, lit ? C_LAMP_LIT : C_LAMP_OFF);
    }
    gfx_hline(fb, 96, 102, 96, lit ? C_LAMP_LIT_HI : C_LAMP_OFF);
    if (lit) gfx_hline(fb, 93, 105, 104, C_LAMP_LIT_HI);
}

static const int8_t mess_pos[3][2] = { { 58, 149 }, { 110, 184 }, { 160, 185 } };

/* ============================================================ v1.3.0 furniture */

static void draw_furn_bed(uint16_t *fb)
{
    int x = 4, y = 158, w = 56, h = 28, i;
    gfx_fill_round_rect(fb, x + 2, y + 6, w - 2, h - 8, 5, C_FURN_WOOD);
    gfx_fill_round_rect(fb, x, y - 6, 8, h, 3, C_FURN_DK);
    gfx_fill_round_rect(fb, x + 1, y - 5, 6, h - 2, 2, C_FURN_WOODH);
    gfx_fill_round_rect(fb, x + 7, y + 2, w - 9, h - 12, 4, C_FURN_BLANK);
    gfx_fill_round_rect(fb, x + 10, y + 1, 13, 8, 3, C_WHITE);
    gfx_hline(fb, x + 12, x + 21, y + 7, PIX15(24, 24, 29));
    gfx_fill_round_rect(fb, x + 23, y + 4, w - 27, h - 12, 4, C_FURN_BLANK2);
    for (i = 0; i < 4; i++) gfx_vline(fb, x + 28 + i * 7, y + 6, y + h - 9, PIX15(20, 9, 16));
    gfx_fill_rect(fb, x + 26, y + 5, w - 34, 2, PIX15(31, 21, 27));
    gfx_fill_rect(fb, x + 6, y + h - 3, 5, 5, C_FURN_DK);
    gfx_fill_rect(fb, x + w - 9, y + h - 3, 5, 5, C_FURN_DK);
    draw_sparkle(fb, x + 13, y - 4, 2, C_GOLD_HI);
}

static void draw_furn_tv(uint16_t *fb)
{
    int x = 202, y = 116;
    /* cabinet + legs */
    gfx_fill_round_rect(fb, x, y + 16, 40, 6, 2, C_FURN_WOOD);
    gfx_hline(fb, x + 2, x + 37, y + 17, C_FURN_WOODH);
    gfx_fill_rect(fb, x + 3, y + 22, 4, 3, C_FURN_DK);
    gfx_fill_rect(fb, x + 33, y + 22, 4, 3, C_FURN_DK);
    /* retro TV body */
    gfx_fill_round_rect(fb, x + 5, y + 1, 30, 16, 4, C_FURN_DK);
    gfx_fill_round_rect(fb, x + 6, y + 2, 28, 14, 3, C_FURN_TV);
    gfx_fill_round_rect(fb, x + 9, y + 4, 19, 10, 2, C_FURN_SCR);
    gfx_hline(fb, x + 11, x + 25, y + 7, PIX15(20, 31, 28));
    gfx_hline(fb, x + 11, x + 20, y + 9, PIX15(15, 27, 26));
    gfx_fill_rect(fb, x + 11, y + 11, 15, 2, PIX15(13, 24, 24));
    gfx_fill_circle(fb, x + 31, y + 6, 1, C_GOLD);
    gfx_vline(fb, x + 31, y + 9, y + 13, C_FURN_TVHI);
    /* rabbit ears */
    gfx_line(fb, x + 15, y + 1, x + 9, y - 2, C_FURN_TVHI);
    gfx_line(fb, x + 25, y + 1, x + 31, y - 2, C_FURN_TVHI);
    gfx_pixel(fb, x + 9, y - 2, C_GOLD_HI);
    gfx_pixel(fb, x + 31, y - 2, C_GOLD_HI);
}

static void draw_furn_plant(uint16_t *fb)
{
    /* wall shelf right of the big shelf */
    gfx_fill_rect(fb, 112, 52, 34, 3, C_FURN_WOODH);
    gfx_fill_rect(fb, 112, 55, 34, 2, C_FURN_DK);
    gfx_fill_rect(fb, 118, 57, 3, 5, C_FURN_DK);
    gfx_fill_rect(fb, 136, 57, 3, 5, C_FURN_DK);
    /* pot */
    gfx_fill_round_rect(fb, 125, 42, 12, 10, 2, C_FURN_POT);
    gfx_fill_rect(fb, 123, 41, 16, 3, C_FURN_POTHI);
    gfx_vline(fb, 128, 44, 50, PIX15(20, 8, 4));
    /* leaves */
    gfx_fill_ellipse(fb, 128, 33, 4, 9, C_TREE);
    gfx_fill_ellipse(fb, 121, 36, 6, 4, C_TREE_HI);
    gfx_fill_ellipse(fb, 135, 35, 6, 4, C_LEAF);
    gfx_fill_ellipse(fb, 130, 27, 5, 4, C_TREE);
    gfx_line(fb, 128, 34, 128, 26, C_TREE_HI);
    gfx_pixel(fb, 130, 25, C_MINT_HI);
    draw_sparkle(fb, 140, 31, 2, C_GOLD_HI);
}

static void draw_furn_console(uint16_t *fb, const Game *g)
{
    int x = 68, y = 172;
    int led = ((g->frame / 16) & 1);
    gfx_fill_ellipse(fb, x + 17, y + 17, 19, 3, PIX15(15, 9, 6));
    /* console body with glowing power led */
    gfx_fill_round_rect(fb, x + 4, y + 4, 28, 10, 3, C_FURN_CON);
    gfx_fill_round_rect(fb, x + 6, y + 5, 24, 3, 1, PIX15(31, 31, 31));
    gfx_fill_rect(fb, x + 10, y + 10, 6, 2, C_CYBER_PINK);
    gfx_fill_rect(fb, x + 18, y + 10, 2, 2, C_FURN_CONDK);
    gfx_fill_rect(fb, x + 22, y + 10, 2, 2, C_FURN_CONDK);
    gfx_fill_circle(fb, x + 28, y + 11, 1, led ? C_MINT : C_MINT_DK);
    /* two little controllers + wires */
    gfx_fill_round_rect(fb, x - 2, y + 13, 13, 6, 2, C_FURN_CONDK);
    gfx_fill_circle(fb, x + 2, y + 16, 1, C_MINT_HI);
    gfx_fill_rect(fb, x + 6, y + 15, 2, 2, C_GOLD);
    gfx_fill_round_rect(fb, x + 25, y + 14, 13, 6, 2, C_FURN_CONDK);
    gfx_fill_circle(fb, x + 32, y + 16, 1, C_CYBER_PINK);
    gfx_fill_rect(fb, x + 27, y + 16, 2, 2, C_GOLD);
    gfx_line(fb, x + 4, y + 12, x + 6, y + 14, C_FURN_DK);
    gfx_line(fb, x + 32, y + 12, x + 31, y + 14, C_FURN_DK);
}

static void draw_furn_aquarium(uint16_t *fb, const Game *g)
{
    int x = 156, y = 116, w = 42, h = 16, i;
    int bob = tri_wave(g->frame, 40, 2);
    /* tank frame + water */
    gfx_fill_round_rect(fb, x, y, w, h + 4, 3, C_HELM_DK);
    gfx_fill_round_rect(fb, x + 2, y + 2, w - 4, h, 1, C_FURN_WATER);
    gfx_hline(fb, x + 3, x + w - 4, y + 3, C_FURN_WATER2);
    /* sand + seaweed */
    gfx_fill_rect(fb, x + 2, y + h - 2, w - 4, 2, C_GOLD_DK);
    gfx_vline(fb, x + 33, y + 8, y + h - 1, C_TREE_HI);
    gfx_vline(fb, x + 35, y + 11, y + h - 1, C_TREE);
    gfx_pixel(fb, x + 33, y + 7, C_TREE_HI);
    /* little orange fish swimming */
    {
        int fx = x + 10 + tri_wave(g->frame / 3, 24, 8);
        int fy = y + 8 + bob;
        gfx_fill_ellipse(fb, fx, fy, 5, 3, C_FURN_FISH);
        gfx_hline(fb, fx + 5, fx + 8, fy, PIX15(31, 22, 10));
        gfx_pixel(fb, fx - 2, fy - 1, C_PET_EYE);
        gfx_pixel(fb, fx + 1, fy - 1, PIX15(31, 25, 14));
    }
    /* bubbles */
    for (i = 0; i < 4; i++) {
        int bx = x + 12 + i * 7;
        int by = y + h - 2 - ((g->frame / 4 + i * 9) % (h - 3));
        gfx_pixel(fb, bx, by, C_WHITE);
    }
    /* wooden base */
    gfx_fill_rect(fb, x + 2, y + h + 2, w - 4, 2, C_FURN_WOOD);
    gfx_fill_rect(fb, x + 4, y + h + 4, 3, 2, C_FURN_DK);
    gfx_fill_rect(fb, x + w - 7, y + h + 4, 3, 2, C_FURN_DK);
    draw_sparkle(fb, x + 4, y + 1, 2, C_HELM_WHITE);
}

static void draw_furn_neon(uint16_t *fb)
{
    gfx_fill_round_rect(fb, 10, 60, 50, 18, 4, C_NEON_BOARD);
    gfx_round_rect_line(fb, 10, 60, 50, 18, 4, C_WIZ_BODY);
    gfx_text_center(fb, 35, 62, "420", C_NEON_CYAN, 2);
    gfx_hline(fb, 16, 54, 76, C_NEON_PINK);
    draw_sparkle(fb, 14, 63, 2, C_NEON_PINK);
    draw_sparkle(fb, 56, 74, 2, C_NEON_CYAN);
}

static void draw_furniture(uint16_t *fb, const Game *g)
{
    if (g->furn_placed & (1u << FURN_BED)) draw_furn_bed(fb);
    if (g->furn_placed & (1u << FURN_TV)) draw_furn_tv(fb);
    if (g->furn_placed & (1u << FURN_PLANT)) draw_furn_plant(fb);
    if (g->furn_placed & (1u << FURN_CONSOLE)) draw_furn_console(fb, g);
    if (g->furn_placed & (1u << FURN_AQUARIUM)) draw_furn_aquarium(fb, g);
    if (g->furn_placed & (1u << FURN_NEON)) draw_furn_neon(fb);
}

static void draw_dust_bunny(uint16_t *fb, const Game *g, int x, int y, int seed)
{
    int bob = tri_wave(g->frame + seed * 37, 70, 1);
    int w = tri_wave(g->frame + seed * 20, 40, 2);
    gfx_fill_ellipse(fb, x, y + 2, 10, 5, C_DUST);
    gfx_fill_circle(fb, x - 5, y - 2 + bob, 5, C_DUST);
    gfx_fill_circle(fb, x + 4, y - 1 + bob, 5, C_DUST_HI);
    gfx_fill_circle(fb, x + 1, y - 4 + bob, 3, C_DUST_HI);
    gfx_fill_rect(fb, x - 4, y + bob, 2, 2, C_PET_EYE);
    gfx_fill_rect(fb, x + 2, y + bob, 2, 2, C_PET_EYE);
    gfx_pixel(fb, x - 8 + w, y - 9, C_TXT_DIM);
    gfx_pixel(fb, x - 7 + w, y - 11, C_TXT_DIM);
    gfx_pixel(fb, x + 6 - w, y - 10, C_TXT_DIM);
    gfx_pixel(fb, x + 7 - w, y - 12, C_TXT_DIM);
}

/* wall, roof, floor, rug, cushion, beanbag, money */
static void room_base(uint16_t *fb, const Game *g)
{
    const RoomPal *pal = room_pal(g);
    int x, y, i;

    /* themed attic wall (MINT classic / BERRY / NIGHT / GOLD) */
    gfx_gradient_rect(fb, 0, 0, SCREEN_W, 142, pal->wall_top, pal->wall_bot);
    for (x = 8; x < 130; x += 24) gfx_vline(fb, x, 8, 137, pal->wall_stripe);

    /* right slanted wooden roof plane */
    for (y = 0; y < 142; y++) {
        int xl = 122 + (y * 30) / 142;
        gfx_hline(fb, xl, 255, y, C_WOOD_MID);
    }
    for (i = 0; i < 6; i++) {
        int xx = 140 + i * 22;
        gfx_line(fb, xx, 0, xx + 30, 142, C_WOOD_DK);
    }
    for (y = 0; y < 142; y++) {
        int xl = 122 + (y * 30) / 142;
        gfx_hline(fb, xl - 4, xl + 2, y, C_WOOD_DK);
        gfx_hline(fb, xl + 1, xl + 3, y, C_WOOD_LT);
    }
    /* top ceiling beam */
    gfx_fill_rect(fb, 0, 0, 256, 6, C_WOOD_DK);
    gfx_hline(fb, 0, 255, 5, C_WOOD_MID);

    /* floor */
    gfx_fill_rect(fb, 0, 138, SCREEN_W, 54, pal->floor_lt);
    gfx_fill_rect(fb, 0, 136, SCREEN_W, 3, C_WOOD_DK);
    gfx_hline(fb, 0, 255, 139, C_WOOD_DKST);
    gfx_hline(fb, 0, 255, 156, pal->floor_dk);
    gfx_hline(fb, 0, 255, 174, pal->floor_dk);
    gfx_hline(fb, 0, 255, 188, pal->floor_seam);
    for (x = 12; x < 256; x += 54) gfx_vline(fb, x, 140, 155, pal->floor_seam);
    for (x = 38; x < 256; x += 54) gfx_vline(fb, x, 157, 173, pal->floor_dk);
    for (x = 8; x < 256; x += 54) gfx_vline(fb, x, 175, 187, pal->floor_seam);

    /* round rug */
    gfx_fill_ellipse(fb, 128, 167, 64, 17, pal->rug_rim);
    gfx_fill_ellipse(fb, 128, 166, 60, 14, pal->rug);
    gfx_fill_ellipse(fb, 128, 166, 45, 9, pal->rug_rim);
    gfx_fill_ellipse(fb, 128, 165, 42, 7, pal->rug);
    for (i = 0; i < 10; i++) {
        /* dot positions around the rug rim (precomputed ellipse points) */
        static const int8_t rimx[10] = { 64, 84, 110, 136, 158, 182, 192, 172, 146, 120 };
        static const int8_t rimy[10] = { 166, 160, 154, 153, 154, 161, 170, 176, 179, 178 };
        gfx_fill_rect(fb, rimx[i], rimy[i], 2, 2, pal->rug_rim);
    }

    /* patterned cushion where Trevor sits */
    gfx_fill_ellipse(fb, 128, 153, 36, 12, pal->cushion_dk);
    gfx_fill_ellipse(fb, 128, 150, 34, 10, pal->cushion);
    for (i = 0; i < 5; i++) {
        int px = 99 + i * 14;
        gfx_fill_rect(fb, px, 151, 4, 2, (i & 1) ? pal->cushion_crl : pal->cushion_tl);
    }
    gfx_hline(fb, 100, 156, 146, pal->cushion_dk);

    /* beanbag */
    gfx_fill_ellipse(fb, 215, 166, 29, 21, pal->bag_dk);
    gfx_fill_ellipse(fb, 214, 158, 26, 24, pal->bag);
    gfx_fill_ellipse(fb, 205, 146, 10, 6, pal->bag_hi);
    gfx_line(fb, 214, 136, 199, 172, pal->bag_dk);
    gfx_line(fb, 214, 136, 229, 172, pal->bag_dk);
    gfx_fill_circle(fb, 214, 134, 3, pal->bag_dk);

    /* tiny play-money bills near the beanbag */
    gfx_fill_round_rect(fb, 168, 172, 18, 8, 2, C_MONEY_DK);
    gfx_fill_round_rect(fb, 169, 173, 16, 6, 1, C_MONEY);
    gfx_fill_circle(fb, 177, 176, 1, C_MONEY_DK);
    gfx_fill_round_rect(fb, 181, 178, 15, 7, 2, C_MONEY_DK);
    gfx_fill_round_rect(fb, 182, 179, 13, 5, 1, C_MONEY);

    /* wall furniture */
    draw_shelf(fb);
    draw_corkboard(fb);
    draw_desk(fb, g);

    /* v1.3.0 shop furniture placed around the attic */
    draw_furniture(fb, g);
}

/* pet / egg / room animation overlays for the top screen */
static void draw_room_pet(Game *g, uint16_t *fb)
{
    int cx = 128, base_y = 146;
    int bob = 0, hop = 0;

    if (g->stage == PET_EGG) {
        int wob = 0;
        if (g->hatch_wobble > 0) wob = tri_wave(g->frame, 12, 3) - 1;
        gfx_fill_ellipse(fb, cx, 147, 16, 4, gfx_mix(room_pal(g)->cushion, room_pal(g)->cushion_dk, 10));
        draw_egg(fb, cx, base_y, wob, g->hatch_crack);
        return;
    }

    {
        int w, h, eyes, mouth, arm_up = 0, blush = 1, access = ACC_NONE, small;
        if (g->stage == PET_BABY) { w = 34; h = 25; }
        else if (g->stage == PET_KID) { w = 48; h = 36; }
        else { w = 58; h = 42; }
        small = g->stage == PET_BABY;
        access = game_equipped_acc(g);

        eyes = EYE_OPEN;
        mouth = MOUTH_SMILE;

        if (g->pet_anim > 0) {
            switch (g->pet_anim_kind) {
                case ANIM_EAT:
                    eyes = EYE_HAPPY;
                    mouth = ((g->frame / 6) & 1) ? MOUTH_OPEN : MOUTH_FLAT;
                    break;
                case ANIM_PET:
                    eyes = EYE_HAPPY;
                    mouth = MOUTH_OPEN;
                    arm_up = 1;
                    hop = tri_wave(g->frame, 20, 9);
                    break;
                case ANIM_CLEAN:
                    eyes = EYE_HAPPY;
                    mouth = MOUTH_SMILE;
                    arm_up = 1;
                    break;
                case ANIM_EVOLVE:
                    eyes = EYE_SURPRISED;
                    mouth = MOUTH_O;
                    arm_up = 1;
                    hop = tri_wave(g->frame, 14, 5);
                    break;
                default: break;
            }
        } else if (g->sleeping) {
            eyes = EYE_SLEEPY;
            mouth = MOUTH_SMILE;
            blush = 0;
            bob = tri_wave(g->frame, 90, 2);
        } else if (g->mood == MOOD_HUNGRY) {
            eyes = EYE_SAD;
            mouth = MOUTH_FROWN;
            blush = 0;
        } else if (g->mood == MOOD_DIRTY) {
            eyes = EYE_SAD;
            mouth = MOUTH_FLAT;
            blush = 0;
        } else if (g->mood == MOOD_TIRED) {
            eyes = EYE_SLEEPY;
            mouth = MOUTH_FLAT;
        } else if (g->mood == MOOD_BORED) {
            eyes = EYE_OPEN;
            mouth = MOUTH_FLAT;
        } else if (g->mood == MOOD_HAPPY) {
            mouth = MOUTH_SMILE;
            if ((g->frame % 260) < 44) arm_up = 1;
            if ((g->frame % 260) >= 190 && (g->frame % 260) < 208) hop = tri_wave(g->frame, 18, 6);
        } else {
            if ((g->frame % 400) < 36) arm_up = 1;
        }
        /* v1.3.0 autonomous activities change Trevor's expression */
        if (g->pet_anim <= 0 && !g->sleeping && g->room_act != ACT_IDLE) {
            switch (g->room_act) {
                case ACT_CODING:
                    eyes = EYE_OPEN; mouth = MOUTH_FLAT; arm_up = ((g->frame / 8) & 1);
                    break;
                case ACT_TV:
                    eyes = EYE_OPEN; mouth = ((g->frame / 18) & 1) ? MOUTH_OPEN : MOUTH_SMILE;
                    arm_up = ((g->frame / 50) & 1);
                    break;
                case ACT_SHORTS:
                    eyes = EYE_HAPPY; mouth = ((g->frame / 14) & 1) ? MOUTH_OPEN : MOUTH_SMILE;
                    arm_up = ((g->frame / 24) & 1);
                    break;
                case ACT_GAME:
                    eyes = EYE_HAPPY; mouth = MOUTH_OPEN; arm_up = ((g->frame / 7) & 1);
                    hop = ((g->frame / 30) & 1) ? 2 : 0;
                    break;
                default: break;
            }
        }
        if (g->blink_anim > 0 && (eyes == EYE_OPEN || eyes == EYE_SURPRISED)) eyes = EYE_BLINK;
        if (g->pet_anim <= 0 && !g->sleeping) {
            bob = g->mood == MOOD_HAPPY ? tri_wave(g->frame, 72, 2) : tri_wave(g->frame, 96, 1);
        }

        gfx_fill_ellipse(fb, cx, 148, small ? 16 : 24, 5, gfx_mix(room_pal(g)->cushion, room_pal(g)->cushion_dk, 10));
        pet_draw(fb, cx, base_y - bob - hop, w, h, eyes, mouth, access, g->secret_form, arm_up, blush);

        /* feeding snack flying in */
        if (g->pet_anim > 0 && g->pet_anim_kind == ANIM_EAT) {
            int t = 90 - g->pet_anim;
            if (t < 40) {
                int sx, sy;
                if (t < 28) {
                    sx = 42 + t * 2;
                    sy = 82 + (t * t) / 12;
                } else {
                    sx = 100 + (t - 28) / 2;
                    sy = 112 + tri_wave(g->frame, 10, 2);
                }
                draw_snack(fb, sx, sy, g->snack_kind);
            }
        }
        /* sparkly broom sweeping across the room */
        if (g->pet_anim > 0 && g->pet_anim_kind == ANIM_CLEAN) {
            int t = 55 - g->pet_anim;
            int bx = 26 + t * 4;
            draw_broom(fb, bx, 128 + tri_wave(t * 2, 16, 3));
        }
    }
}

static void draw_gift_event(const Game *g, uint16_t *fb)
{
    int x, y, i;
    if (!g->gift_active) return;
    x = g->gift_x;
    y = g->gift_y + tri_wave(g->frame, 26, 4);
    if (x < -20 || x > SCREEN_W + 20) return;

    /* sparkly trail behind the drifting present */
    for (i = 1; i <= 3; i++) {
        int tx = x - g->gift_vx * i * 7;
        int ty = y + ((i & 1) ? 4 : -3) + (g->frame / 7 + i) % 3;
        draw_sparkle(fb, tx, ty, i == 1 ? 2 : 1, i == 1 ? C_GOLD_HI : C_WHITE);
    }

    if (g->gift_kind == 0) {
        /* cute red gift box with a golden ribbon and bow */
        gfx_fill_ellipse(fb, x + 1, y + 11, 12, 3, PIX15(5, 4, 8));
        gfx_fill_round_rect(fb, x - 12, y - 9, 24, 20, 4, PIX15(20, 3, 5));
        gfx_fill_round_rect(fb, x - 11, y - 8, 22, 18, 3, C_GIFT);
        gfx_fill_rect(fb, x - 1, y - 8, 3, 18, C_GOLD);
        gfx_fill_rect(fb, x - 11, y - 1, 22, 3, C_GOLD);
        gfx_fill_rect(fb, x - 8, y - 6, 4, 3, C_GIFT_HI);
        gfx_fill_circle(fb, x - 5, y - 10, 4, C_GOLD);
        gfx_fill_circle(fb, x + 5, y - 10, 4, C_GOLD);
        gfx_fill_circle(fb, x - 5, y - 10, 2, C_GOLD_HI);
        gfx_fill_circle(fb, x + 5, y - 10, 2, C_GOLD_HI);
        draw_sparkle(fb, x + 15, y - 8, 2, C_GOLD_HI);
    } else {
        /* golden 420 coin */
        gfx_fill_circle(fb, x, y, 13, gfx_mix(C_GOLD_HI, C_WHITE, 5));
        gfx_fill_circle(fb, x, y, 11, C_GOLD);
        gfx_circle(fb, x, y, 10, C_GOLD_LINE);
        gfx_circle(fb, x, y, 7, C_GOLD_HI);
        gfx_fill_circle(fb, x - 4, y - 5, 3, C_GOLD_HI);
        gfx_text_center(fb, x, y - 3, "420", PIX15(5, 2, 0), 1);
        draw_sparkle(fb, x - 16, y - 9, 3, C_WHITE);
        draw_sparkle(fb, x + 15, y + 9, 2, C_GOLD_HI);
    }
}

/* ============================================================ v1.3.0 attic activities */

static void draw_activity(const Game *g, uint16_t *fb)
{
    int i;
    if (g->sleeping || g->stage < PET_BABY) return;
    if (g->room_act == ACT_CODING && g->pet_anim <= 0) {
        int f = g->frame;
        int pct = g->coding_t * 100 / ACT_CODING_TOTAL;
        int fw;
        /* green terminal code on the desk CRT screen (19..54, 88..109) */
        gfx_fill_rect(fb, 19, 88, 36, 22, PIX15(1, 6, 4));
        gfx_fill_rect(fb, 19, 88, 36, 3, PIX15(3, 12, 8));
        gfx_fill_rect(fb, 21, 89, 10, 1, PIX15(10, 26, 16));
        for (i = 0; i < 5; i++) {
            int row = 93 + i * 3;
            int len = 6 + ((i * 7 + (f / 30)) % 13);
            int indent = (i % 3) * 3;
            uint16_t c = (i == 4 && ((f / 12) & 1)) ? PIX15(24, 31, 26) : PIX15(10, 28, 14);
            gfx_hline(fb, 21 + indent, 21 + indent + len, row, c);
            if (i == 2) gfx_hline(fb, 21 + indent + len + 2, 21 + indent + len + 4, row, PIX15(28, 24, 10));
        }
        if ((f / 10) & 1) {
            int cx = 21 + 6 + 6 + ((4 * 7 + (f / 30)) % 13) + 2;
            if (cx > 52) cx = 52;
            gfx_fill_rect(fb, cx, 105, 2, 2, PIX15(24, 31, 26));
        }
        /* a few keyboard keys light up under the fingers */
        for (i = 0; i < 3; i++) {
            int kx = 28 + ((f / 7 + i * 5) % 12) * 3;
            gfx_fill_rect(fb, kx, 114 + ((f / 9 + i) & 1) * 3, 2, 2, PIX15(16, 31, 24));
        }
        /* tiny progress bar above the monitor */
        fw = 44 * pct / 100;
        if (fw > 44) fw = 44;
        gfx_round_rect(fb, 13, 75, 48, 5, 2, PIX15(2, 5, 6), C_MINT_DK);
        if (fw > 0) gfx_fill_round_rect(fb, 15, 77, fw, 1, 0, PIX15(16, 31, 24));
        gfx_pixel(fb, 59, 77, C_MINT_HI);
    } else if (g->room_act == ACT_TV && g->pet_anim <= 0) {
        /* animated retro TV screen inside the furniture (211..229, 120..129) */
        int x = 211, y = 120, w = 19, h = 10;
        int t = g->frame / 6;
        int sy;
        gfx_fill_rect(fb, x - 1, y - 1, w + 2, h + 2, C_FURN_DK);
        gfx_fill_round_rect(fb, x, y, w, h, 1, PIX15(8, 12, 26));
        if ((t % 8) < 4) {
            gfx_fill_rect(fb, x + 2, y + 2, 5, 5, PIX15(31, 22, 10));
            gfx_fill_rect(fb, x + 9, y + 3, 8, 2, PIX15(20, 31, 30));
            gfx_fill_rect(fb, x + 9, y + 6, 5, 2, PIX15(31, 14, 22));
            draw_sparkle(fb, x + 4, y + 4, 2, C_WHITE);
        } else {
            static const uint16_t bars[4] = { PIX15(31, 10, 14), PIX15(31, 24, 8), PIX15(10, 30, 16), PIX15(10, 20, 31) };
            int k;
            for (k = 0; k < 4; k++) gfx_fill_rect(fb, x + 1 + k * 4, y + 1, 3, h - 2, bars[(k + t) & 3]);
            gfx_hline(fb, x + 1, x + w - 2, y + 4, C_WHITE);
        }
        sy = y + 1 + ((g->frame / 2) % (h - 2));
        gfx_hline(fb, x + 1, x + w - 2, sy, PIX15(29, 31, 31));
    } else if (g->room_act == ACT_SHORTS && g->pet_anim <= 0) {
        /* glowing vertical phone beside Trevor with a scrolling shorts feed */
        int x = 160, y = 102, w = 26, h = 44;
        int glow = (g->frame / 10) & 1;
        uint16_t edge = glow ? C_NEON_PINK : C_NEON_CYAN;
        int off = (g->frame * 2) % 45;
        gfx_fill_round_rect(fb, x - 2, y - 2, w + 4, h + 4, 7, gfx_mix(C_WOOD_LT, edge, 5));
        gfx_round_rect(fb, x, y, w, h, 5, C_NEON_BOARD, edge);
        gfx_fill_round_rect(fb, x + 3, y + 4, w - 6, h - 9, 2, PIX15(3, 5, 12));
        for (i = 0; i < 3; i++) {
            int cy = y + 5 + i * 15 - off;
            int top = cy, bot = cy + 13;
            uint16_t c = i == 0 ? PIX15(30, 12, 20) : (i == 1 ? PIX15(10, 24, 28) : PIX15(28, 22, 10));
            if (top < y + 4) top = y + 4;
            if (bot > y + h - 5) bot = y + h - 5;
            if (bot > top + 2) {
                gfx_fill_round_rect(fb, x + 5, top, w - 10, bot - top, 2, c);
                if (bot - top >= 6) {
                    gfx_fill_rect(fb, x + 8, top + 2, 4, 4, C_WHITE);
                    gfx_fill_rect(fb, x + 13, top + 2, 5, 1, PIX15(26, 26, 30));
                    gfx_fill_rect(fb, x + 13, top + 4, 3, 1, PIX15(20, 20, 26));
                }
            }
        }
        draw_heart(fb, x + 20, y + h - 8, 2, C_NEON_PINK, C_WHITE);
        gfx_fill_rect(fb, x + 5, y + h - 10, 3, 4, C_WHITE);
        gfx_fill_rect(fb, x + 8, y + h - 11, 1, 6, C_WHITE);
        draw_sparkle(fb, x - 4, y + 6 + tri_wave(g->frame, 30, 4), 2, glow ? C_GOLD_HI : C_NEON_CYAN);
        draw_sparkle(fb, x + w + 3, y + h - 8 + tri_wave(g->frame + 15, 30, 4), 2, glow ? C_NEON_CYAN : C_GOLD_HI);
    } else if (g->room_act == ACT_GAME && g->pet_anim <= 0) {
        /* little floating gamepad mashed in front of Trevor */
        int x = 108, y = 152;
        int press = (g->frame / 6) & 3;
        gfx_fill_round_rect(fb, x, y, 40, 14, 5, C_FURN_CONDK);
        gfx_fill_round_rect(fb, x + 2, y + 1, 36, 5, 2, PIX15(24, 22, 34));
        gfx_fill_rect(fb, x + 6, y + 6, 4, 2, C_TXT);
        gfx_fill_rect(fb, x + 7, y + 5, 2, 4, C_TXT);
        gfx_fill_circle(fb, x + 28, y + 7, 2, press == 0 ? C_GOLD_HI : C_NEON_PINK);
        gfx_fill_circle(fb, x + 34, y + 6, 2, press == 1 ? C_MINT_HI : C_NEON_CYAN);
        gfx_fill_circle(fb, x + 31, y + 10, 1, press == 2 ? C_WHITE : C_NEON_PINK);
        draw_sparkle(fb, x - 4, y + 1 + tri_wave(g->frame, 14, 3), 2, C_GOLD_HI);
        draw_sparkle(fb, x + 44, y + 8 + tri_wave(g->frame + 7, 14, 3), 2, C_NEON_CYAN);
    }
}

static void draw_product_icon(uint16_t *fb, int cx, int cy, int kind)
{
    if (kind == 0) {            /* mini app tile */
        gfx_round_rect(fb, cx - 16, cy - 18, 32, 36, 8, C_MINT_DK, C_MINT_HI);
        gfx_fill_round_rect(fb, cx - 12, cy - 13, 24, 20, 4, C_MINT);
        gfx_text_center(fb, cx, cy - 9, "420", C_TXT_DARK, 1);
        gfx_fill_circle(fb, cx, cy + 12, 2, C_GOLD_HI);
    } else if (kind == 1) {     /* mini game controller */
        gfx_fill_round_rect(fb, cx - 18, cy - 11, 36, 22, 8, C_WIZ_BODY);
        gfx_fill_round_rect(fb, cx - 15, cy - 9, 30, 8, 4, C_MINT_HI);
        gfx_fill_rect(fb, cx - 12, cy - 1, 5, 2, C_TXT_DARK);
        gfx_fill_rect(fb, cx - 10, cy - 3, 1, 6, C_TXT_DARK);
        gfx_fill_circle(fb, cx + 8, cy + 1, 2, C_NEON_PINK);
        gfx_fill_circle(fb, cx + 13, cy - 1, 2, C_GOLD_HI);
        fill_star(fb, cx + 2, cy - 4, 4, C_GOLD_HI);
    } else if (kind == 2) {     /* mini robot */
        gfx_fill_round_rect(fb, cx - 15, cy - 14, 30, 27, 8, C_HELM_DK);
        gfx_round_rect(fb, cx - 12, cy - 11, 24, 21, 6, PIX15(22, 24, 34), C_MINT_HI);
        gfx_fill_circle(fb, cx - 6, cy - 2, 4, C_NEON_CYAN);
        gfx_fill_circle(fb, cx + 6, cy - 2, 4, C_NEON_CYAN);
        gfx_fill_circle(fb, cx - 5, cy - 2, 2, C_TXT_DARK);
        gfx_fill_circle(fb, cx + 5, cy - 2, 2, C_TXT_DARK);
        gfx_hline(fb, cx - 5, cx + 5, cy + 5, C_MINT_HI);
        gfx_vline(fb, cx, cy - 14, cy - 20, C_MINT);
        gfx_fill_circle(fb, cx, cy - 21, 2, C_NEON_PINK);
    } else {                    /* mini tool: wrench + gear */
        gfx_fill_circle(fb, cx - 2, cy + 2, 10, C_GOLD_DK);
        gfx_fill_circle(fb, cx - 2, cy + 2, 7, C_TXT_DIM);
        gfx_fill_circle(fb, cx - 2, cy + 2, 3, C_PANEL);
        gfx_fill_round_rect(fb, cx + 4, cy - 15, 7, 18, 3, C_MINT);
        gfx_fill_circle(fb, cx + 7, cy - 15, 6, C_MINT_HI);
        gfx_fill_circle(fb, cx + 7, cy - 15, 3, C_PANEL);
    }
}

/* v1.4.0 compact 18 px gallery icons for the four app kinds (로봇/앱/게임기/공구) */
static void draw_app_icon(uint16_t *fb, int cx, int cy, int kind)
{
    if (kind == APP_KIND_ROBOT) {
        gfx_fill_round_rect(fb, cx - 8, cy - 7, 16, 13, 4, C_HELM_DK);
        gfx_round_rect(fb, cx - 7, cy - 6, 14, 11, 3, PIX15(22, 24, 34), C_MINT_HI);
        gfx_fill_rect(fb, cx - 4, cy - 2, 3, 3, C_NEON_CYAN);
        gfx_fill_rect(fb, cx + 1, cy - 2, 3, 3, C_NEON_CYAN);
        gfx_hline(fb, cx - 3, cx + 3, cy + 3, C_MINT_HI);
        gfx_vline(fb, cx, cy - 7, cy - 9, C_MINT);
        gfx_fill_rect(fb, cx - 1, cy - 11, 3, 3, C_NEON_PINK);
    } else if (kind == APP_KIND_APP) {
        gfx_round_rect(fb, cx - 9, cy - 9, 18, 18, 5, C_MINT_DK, C_MINT_HI);
        gfx_fill_round_rect(fb, cx - 6, cy - 6, 12, 8, 2, C_MINT);
        gfx_fill_rect(fb, cx - 4, cy - 4, 8, 1, C_TXT_DARK);
        gfx_fill_rect(fb, cx - 4, cy - 2, 5, 1, C_TXT_DARK);
        gfx_fill_rect(fb, cx - 4, cy + 5, 3, 2, C_GOLD_HI);
        gfx_fill_rect(fb, cx + 1, cy + 5, 3, 2, C_GOLD_HI);
    } else if (kind == APP_KIND_GAME) {
        gfx_fill_round_rect(fb, cx - 9, cy - 6, 18, 12, 5, C_WIZ_BODY);
        gfx_fill_round_rect(fb, cx - 7, cy - 5, 14, 5, 2, C_MINT_HI);
        gfx_fill_rect(fb, cx - 6, cy + 1, 5, 2, C_TXT_DARK);
        gfx_fill_rect(fb, cx - 4, cy, 1, 4, C_TXT_DARK);
        gfx_fill_rect(fb, cx + 3, cy + 1, 3, 3, C_NEON_PINK);
        gfx_fill_rect(fb, cx + 6, cy - 3, 3, 3, C_GOLD_HI);
    } else {
        gfx_fill_circle(fb, cx - 2, cy + 2, 6, C_GOLD_DK);
        gfx_fill_circle(fb, cx - 2, cy + 2, 4, C_TXT_DIM);
        gfx_fill_circle(fb, cx - 2, cy + 2, 2, C_PANEL);
        gfx_fill_round_rect(fb, cx + 2, cy - 9, 4, 10, 2, C_MINT);
        gfx_fill_circle(fb, cx + 4, cy - 9, 3, C_MINT_HI);
        gfx_fill_circle(fb, cx + 4, cy - 9, 1, C_PANEL);
    }
}

static void draw_product_showcase(const Game *g, uint16_t *fb)
{
    int cx = 128, cy = 58, i;
    int t;
    static const int ox[8] = { 1, 0, -1, -1, -1, 0, 1, 1 };
    static const int oy[8] = { 0, 1, 1, 0, -1, -1, -1, 0 };
    if (g->sleeping || g->stage < PET_BABY) return;
    if (!(g->prod_show_t > 0 || g->prod_pending || g->show_name_menu)) return;
    t = g->frame;
    gfx_fill_circle(fb, cx, cy, 25 + tri_wave(t, 30, 2), gfx_mix(room_pal(g)->wall_bot, C_GOLD_HI, 6));
    gfx_fill_circle(fb, cx, cy, 21, gfx_mix(room_pal(g)->wall_bot, C_WHITE, 9));
    draw_product_icon(fb, cx, cy, g->prod_kind);
    for (i = 0; i < 6; i++) {
        int k = ((t * 3 + i * 45) / 45) & 7;
        draw_sparkle(fb, cx + ox[k] * (29 + (i & 1) * 3), cy + oy[k] * (22 + (i % 3) * 2), 2,
                     (i & 1) ? C_GOLD_HI : C_WHITE);
    }
    draw_sparkle(fb, cx - 23, cy - 16, 3, C_GOLD_HI);
    draw_sparkle(fb, cx + 24, cy + 14, 3, C_MINT_HI);
}

static void render_room_top(Game *g, uint16_t *fb)
{
    int i;
    room_base(fb, g);
    if (g->sleeping) {
        dim_fb(fb, 10, 16);
        draw_window(fb, g, 1);
        draw_lights(fb, g, 1);
    } else {
        draw_window(fb, g, 0);
        draw_lights(fb, g, 0);
    }
    for (i = 0; i < g->mess; i++)
        draw_dust_bunny(fb, g, mess_pos[i][0], mess_pos[i][1], i + 1);

    draw_room_pet(g, fb);
    draw_activity(g, fb);
    draw_product_showcase(g, fb);
    draw_particles(g, fb);
    draw_gift_event(g, fb);
    draw_pop(g, fb);
    draw_bubble(g, fb);
    draw_ach_popup(g, fb);
}

/* ============================================================ mini-game top */

static void draw_mg_item(const Game *g, uint16_t *fb, const MgItem *it)
{
    switch (it->kind) {
        case ITEM_HEART:
            draw_heart(fb, it->x, it->y, 4, PIX15(31, 10, 17), PIX15(31, 26, 28));
            break;
        case ITEM_STAR:
            fill_star(fb, it->x, it->y, 8, C_GOLD);
            fill_star(fb, it->x, it->y, 4, C_GOLD_HI);
            break;
        case ITEM_420: {
            int wob = tri_wave(it->phase + (int)(g->frame & 15), 14, 1);
            int bx = it->x - 14, by = it->y - 9 + wob;
            gfx_round_rect(fb, bx, by, 28, 18, 5, C_GOLD, C_GOLD_LINE);
            gfx_fill_round_rect(fb, bx + 2, by + 1, 24, 4, 2, C_GOLD_HI);
            gfx_text_center(fb, it->x, by + 6, "420", PIX15(6, 3, 0), 1);
            draw_sparkle(fb, it->x - 15, by, 2, C_WHITE);
            draw_sparkle(fb, it->x + 15, by + 12, 2, C_WHITE);
            break; }
        case ITEM_CLOUD:
            draw_spr(fb, it->x - 9, it->y - 5, &SPR_CLOUD, 1);
            break;
        case ITEM_BUG:
            draw_spr(fb, it->x - 6, it->y - 5, &SPR_BUG, 1);
            break;
        default: break;
    }
}

static void render_catch_top(Game *g, uint16_t *fb)
{
    int i;
    int px = g->mg_pet_x + (g->mg_shake > 0 ? tri_wave(g->frame, 4, 2) - 1 : 0);
    char buf[SBUF_CAP];

    /* pastel sky */
    gfx_gradient_rect(fb, 0, 0, SCREEN_W, 176, C_MG_TOP, C_MG_BOT);

    /* drifting background clouds */
    {
        int c1x = 30 + tri_wave(g->frame / 6, 120, 60);
        int c2x = 136 + tri_wave(g->frame / 6 + 60, 140, 52);
        gfx_fill_ellipse(fb, c1x, 52, 22, 8, PIX15(30, 31, 31));
        gfx_fill_ellipse(fb, c1x - 12, 56, 12, 6, PIX15(30, 31, 31));
        gfx_fill_ellipse(fb, c2x, 84, 18, 7, PIX15(29, 31, 30));
        gfx_fill_ellipse(fb, c2x + 10, 87, 11, 5, PIX15(29, 31, 30));
    }

    /* bunting pennants */
    for (i = 0; i < 8; i++) {
        int fx = 14 + i * 30;
        uint16_t fc = (i % 3 == 0) ? PIX15(31, 14, 20) : (i % 3 == 1 ? C_GOLD : C_MINT);
        tri_down_fill(fb, fx, 26, 5, 7, fc);
    }

    /* floor strip */
    gfx_fill_rect(fb, 0, 172, SCREEN_W, 20, C_FLOOR_LT);
    gfx_fill_rect(fb, 0, 172, SCREEN_W, 2, C_WOOD_DK);
    gfx_hline(fb, 0, 255, 184, C_FLOOR_DK);
    for (i = 0; i < 9; i++) gfx_vline(fb, 12 + i * 30, 174, 191, C_FLOOR_SEAM);
    gfx_fill_ellipse(fb, 128, 176, 104, 6, C_CUSHION);

    /* Trevor at the bottom of the field */
    {
        int w, h, eyes, mouth, arm_up = 0;
        if (g->stage == PET_BABY) { w = 34; h = 25; }
        else if (g->stage == PET_KID) { w = 40; h = 29; }
        else { w = 48; h = 35; }
        if (g->mg_stun > 0) { eyes = EYE_SURPRISED; mouth = MOUTH_FROWN; }
        else if (g->mg_catch_t > 0) { eyes = EYE_HAPPY; mouth = MOUTH_OPEN; arm_up = 1; }
        else { eyes = (g->blink_anim > 0) ? EYE_BLINK : EYE_OPEN; mouth = MOUTH_SMILE; }
        gfx_fill_ellipse(fb, px, 177, 20, 4, C_CUSHION_DK);
        pet_draw(fb, px, MG_FLOOR_Y, w, h, eyes, mouth,
                 game_equipped_acc(g), g->secret_form, arm_up, 1);
        if (g->mg_stun > 0) {
            draw_sparkle(fb, px - 22, MG_FLOOR_Y - h - 14, 2, C_GOLD_HI);
            draw_sparkle(fb, px + 22, MG_FLOOR_Y - h - 10, 2, C_GOLD_HI);
        }
    }

    /* falling goodies & hazards */
    for (i = 0; i < MG_ITEMS; i++) {
        if (g->mg_items[i].alive) draw_mg_item(g, fb, &g->mg_items[i]);
    }

    draw_particles(g, fb);
    draw_pop(g, fb);

    /* HUD pills */
    gfx_round_rect(fb, 6, 5, 84, 19, 9, PIX15(2, 3, 7), C_MINT);
    str_copy(buf, "점수 ");
    str_cat_int(buf, g->mg_score);
    gfx_text_center(fb, 48, 11, buf, C_TXT, 1);

    gfx_round_rect(fb, 166, 5, 84, 19, 9, PIX15(2, 3, 7), C_MINT);
    str_copy(buf, "시간 ");
    str_cat_int(buf, (g->mg_t + 59) / 60);
    str_cat(buf, "초");
    gfx_text_center(fb, 208, 11, buf, C_TXT, 1);

    if (g->mg_phase == MG_PHASE_RUN && g->mg_combo >= 2) {
        str_copy(buf, "콤보 x");
        str_cat_int(buf, g->mg_combo);
        gfx_text_center_shadow(fb, 128, 10, buf, C_GOLD_HI, PIX15(3, 2, 0), 1);
    }

    /* 420 catch flash frame */
    if (g->mg_flash > 0) gfx_round_rect_line(fb, 1, 1, 254, 190, 6, C_WHITE);

    /* countdown */
    if (g->mg_phase == MG_PHASE_COUNT) {
        const char *s;
        int n = (g->mg_t + 59) / 60;
        if (g->mg_t <= 55) s = "시작!";
        else if (n >= 3) s = "3";
        else if (n == 2) s = "2";
        else s = "1";
        gfx_text_center_shadow(fb, 128, 40, "준비하자!", C_TXT, C_MINT_DK, 2);
        if (g->mg_t <= 55) gfx_text_center_shadow(fb, 128, 75, s, C_WHITE, C_MINT_DK, 6);
        else gfx_text_center_shadow(fb, 128, 68, s, C_WHITE, C_MINT_DK, 8);
    }

    draw_bubble(g, fb);
}

/* ============================================================ JUMP! top screen */

static void draw_jump_item(const Game *g, uint16_t *fb, const MgItem *it)
{
    switch (it->kind) {
        case ITEM_HEART:
            draw_heart(fb, it->x, it->y, 5, PIX15(31, 9, 16), PIX15(31, 25, 27));
            gfx_fill_circle(fb, it->x - 5, it->y - 5, 1, C_WHITE);
            break;
        case ITEM_STAR:
            fill_star(fb, it->x, it->y, 9, C_GOLD);
            fill_star(fb, it->x, it->y, 4, C_GOLD_HI);
            draw_sparkle(fb, it->x + 9, it->y - 7, 2, C_WHITE);
            break;
        case ITEM_420: {
            int wob = tri_wave(it->phase + (int)(g->frame & 15), 14, 1);
            int bx = it->x - 15, by = it->y - 9 + wob;
            gfx_round_rect(fb, bx, by, 30, 18, 5, C_GOLD, C_GOLD_LINE);
            gfx_fill_round_rect(fb, bx + 2, by + 1, 26, 4, 2, C_GOLD_HI);
            gfx_text_center(fb, it->x, by + 6, "420", PIX15(6, 3, 0), 1);
            draw_sparkle(fb, it->x - 16, by, 2, C_WHITE);
            draw_sparkle(fb, it->x + 16, by + 12, 2, C_WHITE);
            break; }
        case ITEM_CLOUD: {
            /* round attic dust bunny obstacle */
            int x = it->x, y = it->y;
            int hop = tri_wave(g->frame + it->phase, 22, 2);
            gfx_fill_ellipse(fb, x, y + 3, 13, 7, C_DUST);
            gfx_fill_circle(fb, x - 7, y - 2 - hop, 7, C_DUST_HI);
            gfx_fill_circle(fb, x + 6, y - 1 - hop, 7, C_DUST);
            gfx_fill_circle(fb, x, y - 6 - hop, 5, C_DUST_HI);
            gfx_fill_rect(fb, x - 6, y - 1 - hop, 3, 3, C_PET_EYE);
            gfx_fill_rect(fb, x + 3, y - 1 - hop, 3, 3, C_PET_EYE);
            gfx_hline(fb, x - 3, x + 2, y + 3 - hop, PIX15(25, 10, 12));
            gfx_pixel(fb, x - 11, y - 9, C_TXT_DIM);
            gfx_pixel(fb, x + 10, y - 10, C_TXT_DIM);
            break; }
        case ITEM_BUG:
            draw_spr(fb, it->x - 7, it->y - 6, &SPR_BUG, 1);
            gfx_pixel(fb, it->x - 5, it->y - 8 + (g->frame & 1), C_WHITE);
            break;
        default: break;
    }
}

static void render_jump_top(Game *g, uint16_t *fb)
{
    int i, px = JUMP_PET_X;
    int jump_h = g->jump_h8 / 8;
    int shake = g->mg_shake > 0 ? tri_wave(g->frame, 4, 2) - 1 : 0;
    int scroll;
    char buf[SBUF_CAP];

    /* bright rooftop sky */
    gfx_gradient_rect(fb, 0, 0, SCREEN_W, 172, PIX15(17, 25, 31), PIX15(31, 27, 20));

    /* sun + drifting clouds (slow parallax) */
    gfx_fill_circle(fb, 218, 36, 17, PIX15(31, 28, 17));
    gfx_fill_circle(fb, 218, 36, 11, PIX15(31, 29, 10));
    for (i = 0; i < 3; i++) {
        int cy2 = 47 + i * 15;
        int cx2 = 50 + i * 98 - ((g->frame / 5 + i * 37) % 330);
        if (cx2 < -45) cx2 += 330;
        gfx_fill_ellipse(fb, cx2, cy2, 25, 9, PIX15(30, 30, 31));
        gfx_fill_ellipse(fb, cx2 - 11, cy2 + 1, 14, 6, PIX15(30, 30, 31));
        gfx_fill_ellipse(fb, cx2 + 12, cy2, 15, 7, PIX15(29, 30, 31));
    }

    /* distant cosy rooftops scrolling past */
    scroll = (g->frame * (g->jump_speed + 1) / 7) % 112;
    for (i = -1; i < 4; i++) {
        int bx = i * 112 - scroll;
        int base = 156;
        gfx_fill_rect(fb, bx + 8, base - 19, 42, 19, PIX15(16, 18, 27));
        tri_up_fill(fb, bx + 29, base - 19, 26, 17, PIX15(26, 11, 13));
        gfx_fill_rect(fb, bx + 18, base - 12, 7, 7, PIX15(31, 25, 13));
        gfx_fill_rect(fb, bx + 31, base - 12, 7, 7, PIX15(31, 25, 13));
        gfx_fill_rect(fb, bx + 78, base - 24, 26, 24, PIX15(14, 19, 26));
        tri_up_fill(fb, bx + 91, base - 24, 18, 13, PIX15(21, 13, 16));
        gfx_fill_rect(fb, bx + 82, base - 17, 5, 5, PIX15(31, 25, 13));
        gfx_fill_rect(fb, bx + 83, base - 34, 4, 12, PIX15(12, 12, 18));
    }
    /* soft distant hill band */
    gfx_fill_rect(fb, 0, 156, SCREEN_W, 16, PIX15(12, 22, 20));

    /* attic rooftop floor */
    gfx_fill_rect(fb, 0, 171, SCREEN_W, 21, C_FLOOR_LT);
    gfx_fill_rect(fb, 0, 170, SCREEN_W, 3, PIX15(28, 13, 9));
    gfx_hline(fb, 0, 255, 173, C_WOOD_DK);
    gfx_hline(fb, 0, 255, 185, C_FLOOR_DK);
    {
        int off = (g->frame * g->jump_speed) % 28;
        for (i = -1; i < 11; i++) {
            int tx = i * 28 - off;
            gfx_vline(fb, tx, 174, 184, PIX15(20, 9, 6));
            gfx_line(fb, tx, 174, tx + 5, 170, PIX15(31, 20, 12));
        }
        for (i = -1; i < 11; i++) {
            int tx = i * 28 - off + 14;
            gfx_vline(fb, tx, 186, 191, C_FLOOR_SEAM);
        }
    }
    gfx_hline(fb, 0, 255, 170, PIX15(31, 20, 12));

    /* shadow under Trevor shrinks as he jumps */
    {
        int sw = 22 - jump_h / 5;
        if (sw < 8) sw = 8;
        gfx_fill_ellipse(fb, px, 175, sw, 4, PIX15(8, 5, 4));
    }

    /* Trevor hopping over dust bunnies */
    {
        int w, h, eyes, mouth, arm_up = 0;
        if (g->stage == PET_BABY) { w = 34; h = 25; }
        else if (g->stage == PET_KID) { w = 42; h = 31; }
        else { w = 48; h = 35; }
        if (g->mg_stun > 0) { eyes = EYE_SURPRISED; mouth = MOUTH_FROWN; }
        else if (g->mg_catch_t > 0) { eyes = EYE_HAPPY; mouth = MOUTH_OPEN; arm_up = 1; }
        else if (jump_h > 3) { eyes = EYE_HAPPY; mouth = MOUTH_OPEN; arm_up = 1; }
        else { eyes = (g->blink_anim > 0) ? EYE_BLINK : EYE_OPEN; mouth = MOUTH_SMILE; }
        pet_draw(fb, px + shake, MG_FLOOR_Y - jump_h, w, h, eyes, mouth,
                 game_equipped_acc(g), g->secret_form, arm_up, 1);
        if (g->mg_stun > 0) {
            draw_sparkle(fb, px - 22, MG_FLOOR_Y - jump_h - h - 10, 2, C_GOLD_HI);
            draw_sparkle(fb, px + 21, MG_FLOOR_Y - jump_h - h - 7, 2, C_GOLD_HI);
        }
    }

    for (i = 0; i < MG_ITEMS; i++) {
        if (g->mg_items[i].alive) draw_jump_item(g, fb, &g->mg_items[i]);
    }

    draw_particles(g, fb);
    draw_pop(g, fb);

    /* HUD pills */
    gfx_round_rect(fb, 6, 5, 84, 19, 9, PIX15(2, 3, 7), C_MINT);
    str_copy(buf, "점수 ");
    str_cat_int(buf, g->mg_score);
    gfx_text_center(fb, 48, 11, buf, C_TXT, 1);

    gfx_round_rect(fb, 166, 5, 84, 19, 9, PIX15(2, 3, 7), C_MINT);
    str_copy(buf, "시간 ");
    str_cat_int(buf, (g->mg_t + 59) / 60);
    str_cat(buf, "초");
    gfx_text_center(fb, 208, 11, buf, C_TXT, 1);

    if (g->mg_phase == MG_PHASE_RUN && g->mg_combo >= 2) {
        str_copy(buf, "콤보 x");
        str_cat_int(buf, g->mg_combo);
        gfx_text_center_shadow(fb, 128, 10, buf, C_GOLD_HI, PIX15(3, 2, 0), 1);
    }

    if (g->mg_flash > 0) gfx_round_rect_line(fb, 1, 1, 254, 190, 6, C_WHITE);

    if (g->mg_phase == MG_PHASE_COUNT) {
        const char *s;
        int n = (g->mg_t + 59) / 60;
        if (g->mg_t <= 55) s = "시작!";
        else if (n >= 3) s = "3";
        else if (n == 2) s = "2";
        else s = "1";
        gfx_text_center_shadow(fb, 128, 40, "점프 준비!", C_TXT, PIX15(7, 3, 4), 2);
        if (g->mg_t <= 55) gfx_text_center_shadow(fb, 128, 75, s, C_WHITE, PIX15(7, 3, 4), 6);
        else gfx_text_center_shadow(fb, 128, 68, s, C_WHITE, PIX15(7, 3, 4), 8);
    }

    draw_bubble(g, fb);
}

/* ============================================================ MEMORY! top screen */

static void draw_memory_face(uint16_t *fb, int pair, int cx, int cy)
{
    if (pair == 0) {
        draw_heart(fb, cx, cy, 8, PIX15(31, 10, 17), PIX15(31, 26, 28));
    } else if (pair == 1) {
        fill_star(fb, cx, cy, 12, C_GOLD);
        fill_star(fb, cx, cy, 6, C_GOLD_HI);
    } else if (pair == 2) {
        gfx_round_rect(fb, cx - 16, cy - 10, 32, 20, 5, C_GOLD, C_GOLD_LINE);
        gfx_fill_round_rect(fb, cx - 14, cy - 8, 28, 4, 2, C_GOLD_HI);
        gfx_text_center(fb, cx, cy - 3, "420", PIX15(6, 3, 0), 1);
        draw_sparkle(fb, cx - 17, cy - 8, 2, C_WHITE);
    } else {
        int k;
        for (k = 0; k < 4; k++) {
            int dx = (k & 1) ? 8 : -8;
            int dy = (k & 2) ? 8 : -8;
            gfx_fill_circle(fb, cx + dx, cy + dy, 7, (k & 1) ? C_TREE_HI : C_MINT);
            gfx_fill_circle(fb, cx + dx - 2, cy + dy - 2, 2, C_MINT_HI);
        }
        gfx_fill_circle(fb, cx, cy, 4, C_TREE_DK);
        gfx_pixel(fb, cx - 1, cy - 1, C_GOLD_HI);
    }
}

static void render_memory_top(Game *g, uint16_t *fb)
{
    int i;
    char buf[SBUF_CAP];

    gfx_gradient_rect(fb, 0, 0, SCREEN_W, SCREEN_H, PIX15(9, 11, 24), PIX15(19, 22, 42));
    for (i = 0; i < 18; i++) {
        int sx = (i * 47 + 23) % 250 + 3;
        int sy = (i * 71 + 17) % 178 + 8;
        gfx_pixel(fb, sx, sy, (i & 1) ? PIX15(16, 20, 36) : PIX15(26, 22, 38));
    }

    if (g->mg_phase == MG_PHASE_COUNT) {
        const char *s;
        int n = (g->mg_t + 59) / 60;
        if (g->mg_t <= 55) s = "시작!";
        else if (n >= 3) s = "3";
        else if (n == 2) s = "2";
        else s = "1";
        gfx_round_rect(fb, 38, 56, 180, 80, 12, PIX15(3, 5, 12), C_MINT);
        gfx_text_center_shadow(fb, 128, 66, "기억력!", C_GOLD_HI, PIX15(4, 4, 12), 2);
        if (g->mg_t <= 55) gfx_text_center_shadow(fb, 128, 92, s, C_WHITE, C_MINT_DK, 4);
        else gfx_text_center_shadow(fb, 128, 86, s, C_WHITE, C_MINT_DK, 6);
        return;
    }

    for (i = 0; i < MEM_CARDS; i++) {
        int col = i % MEM_COLS, row = i / MEM_COLS;
        int x = MEM_X0 + col * (MEM_CARD_W + MEM_GAP_X);
        int y = MEM_Y0 + row * (MEM_CARD_H + MEM_GAP_Y);
        int st = g->mem_state[i];
        gfx_fill_round_rect(fb, x, y, MEM_CARD_W, MEM_CARD_H, 6, PIX15(3, 5, 10));
        if (st == 0) {
            gfx_round_gradient(fb, x + 1, y + 1, MEM_CARD_W - 2, MEM_CARD_H - 2, 5,
                               PIX15(10, 26, 25), PIX15(4, 14, 17), C_MINT);
            gfx_round_rect_line(fb, x + 5, y + 5, MEM_CARD_W - 10, MEM_CARD_H - 10, 4, C_MINT_DK);
            gfx_text_center_shadow(fb, x + MEM_CARD_W / 2, y + MEM_CARD_H / 2 - 4,
                                   "?", C_MINT_HI, C_MINT_DK, 2);
        } else {
            int pair = g->mem_card[i];
            uint16_t bg = st == 2 ? PIX15(9, 22, 16) : PIX15(31, 29, 24);
            uint16_t brd = st == 2 ? C_TREE_HI : C_GOLD;
            gfx_round_rect(fb, x + 1, y + 1, MEM_CARD_W - 2, MEM_CARD_H - 2, 5, bg, brd);
            if (st == 2) gfx_round_rect_line(fb, x + 5, y + 5, MEM_CARD_W - 10, MEM_CARD_H - 10, 4, PIX15(4, 14, 10));
            draw_memory_face(fb, pair, x + MEM_CARD_W / 2, y + MEM_CARD_H / 2);
            if (st == 2) draw_sparkle(fb, x + MEM_CARD_W - 8, y + 8, 2, C_GOLD_HI);
        }
        if (g->mg_phase == MG_PHASE_RUN && i == g->mem_cursor) {
            gfx_round_rect_line(fb, x - 3, y - 3, MEM_CARD_W + 6, MEM_CARD_H + 6, 8, C_WHITE);
            gfx_round_rect_line(fb, x - 2, y - 2, MEM_CARD_W + 4, MEM_CARD_H + 4, 7, C_GOLD_HI);
        }
    }
    gfx_text_center(fb, 128, 178, "카드를 짝지어!", C_TXT_DIM, 1);

    gfx_round_rect(fb, 6, 5, 84, 19, 9, PIX15(2, 3, 7), C_MINT);
    str_copy(buf, "점수 ");
    str_cat_int(buf, g->mg_score);
    gfx_text_center(fb, 48, 11, buf, C_TXT, 1);

    gfx_round_rect(fb, 96, 5, 64, 19, 9, PIX15(2, 3, 7), C_GOLD_LINE);
    str_copy(buf, "짝 ");
    str_cat_int(buf, g->mem_matched);
    str_cat(buf, "/4");
    gfx_text_center(fb, 128, 11, buf, C_GOLD_HI, 1);

    gfx_round_rect(fb, 166, 5, 84, 19, 9, PIX15(2, 3, 7), C_MINT);
    str_copy(buf, "시간 ");
    str_cat_int(buf, (g->mg_t + 59) / 60);
    str_cat(buf, "초");
    gfx_text_center(fb, 208, 11, buf, C_TXT, 1);

    if (g->mg_phase == MG_PHASE_RUN && g->mg_combo >= 2) {
        str_copy(buf, "콤보 x");
        str_cat_int(buf, g->mg_combo);
        gfx_text_center_shadow(fb, 128, 28, buf, C_GOLD_HI, PIX15(3, 2, 0), 1);
    }
    if (g->mg_flash > 0) gfx_round_rect_line(fb, 1, 1, 254, 190, 6, C_WHITE);
    draw_particles(g, fb);
    draw_pop(g, fb);
    draw_bubble(g, fb);
}

/* ============================================================ RHYTHM TAP! top screen */

static void render_rhythm_top(Game *g, uint16_t *fb)
{
    int i;
    char buf[SBUF_CAP];

    gfx_gradient_rect(fb, 0, 0, SCREEN_W, 172, PIX15(12, 8, 26), PIX15(22, 12, 34));
    /* floor */
    gfx_fill_rect(fb, 0, 172, SCREEN_W, 20, PIX15(6, 5, 14));
    gfx_hline(fb, 0, 255, 172, C_NEON_PINK);
    gfx_hline(fb, 0, 255, 173, PIX15(20, 5, 14));
    /* side speakers */
    for (i = 0; i < 2; i++) {
        int sx = i == 0 ? 8 : 218;
        gfx_fill_round_rect(fb, sx, 70, 30, 78, 4, PIX15(5, 5, 12));
        gfx_round_rect_line(fb, sx, 70, 30, 78, 4, C_WIZ_BODY);
        gfx_fill_circle(fb, sx + 15, 92, 9, PIX15(16, 12, 30));
        gfx_fill_circle(fb, sx + 15, 126, 11, PIX15(16, 12, 30));
        gfx_fill_circle(fb, sx + 15, 126, 5, PIX15(8, 6, 18));
        gfx_fill_circle(fb, sx + 15, 92, 4, PIX15(8, 6, 18));
    }
    /* vertical lane */
    gfx_fill_rect(fb, RHY_LANE_X, 24, RHY_LANE_W, 152, PIX15(6, 6, 18));
    gfx_vline(fb, RHY_LANE_X - 3, 24, 176, C_NEON_CYAN);
    gfx_vline(fb, RHY_LANE_X - 4, 24, 176, PIX15(4, 16, 24));
    gfx_vline(fb, RHY_LANE_X + RHY_LANE_W + 2, 24, 176, C_NEON_PINK);
    gfx_vline(fb, RHY_LANE_X + RHY_LANE_W + 3, 24, 176, PIX15(20, 5, 14));
    for (i = 0; i < 8; i++) {
        int beat_y = 26 + (i * 20 + (g->frame * 3) / 8) % 148;
        gfx_hline(fb, RHY_LANE_X + 2, RHY_LANE_X + RHY_LANE_W - 3, beat_y, PIX15(14, 12, 30));
    }
    /* judgment bar + target ring */
    {
        uint16_t jc = g->rhy_hit_flash > 0 ? C_WHITE : C_MINT_HI;
        gfx_fill_round_rect(fb, 82, RHY_JUDGE_Y - 4, 92, 9, 4, PIX15(4, 14, 16));
        gfx_hline(fb, 84, 171, RHY_JUDGE_Y, jc);
        gfx_hline(fb, 84, 171, RHY_JUDGE_Y + 1, C_MINT_DK);
        gfx_circle(fb, 128, RHY_JUDGE_Y, 16, jc);
        if (g->rhy_hit_flash > 0) {
            gfx_fill_circle(fb, 128, RHY_JUDGE_Y, 10, PIX15(24, 31, 30));
            draw_sparkle(fb, 128, RHY_JUDGE_Y, 4, C_GOLD_HI);
        } else {
            draw_sparkle(fb, 128, RHY_JUDGE_Y, 3, C_MINT_HI);
        }
    }
    /* falling notes */
    for (i = 0; i < RHY_NOTES; i++) {
        const MgNote *n = &g->rhy_notes[i];
        int x, y;
        if (!n->alive || n->judged) continue;
        x = 128 - RHY_NOTE_W / 2;
        y = n->y - RHY_NOTE_H / 2;
        if (n->kind) {
            gfx_fill_round_rect(fb, x, y, RHY_NOTE_W, RHY_NOTE_H, 5, C_GOLD_LINE);
            gfx_fill_round_rect(fb, x + 1, y + 1, RHY_NOTE_W - 2, RHY_NOTE_H - 2, 4, C_GOLD);
            gfx_hline(fb, x + 4, x + RHY_NOTE_W - 5, y + 2, C_GOLD_HI);
            gfx_text_center(fb, 128, y + 3, "420", PIX15(6, 3, 0), 1);
        } else {
            gfx_fill_round_rect(fb, x, y, RHY_NOTE_W, RHY_NOTE_H, 5, C_MINT_DK);
            gfx_fill_round_rect(fb, x + 1, y + 1, RHY_NOTE_W - 2, RHY_NOTE_H - 2, 4, C_MINT_HI);
            gfx_hline(fb, x + 4, x + RHY_NOTE_W - 5, y + 2, C_WHITE);
            gfx_fill_circle(fb, 128, y + RHY_NOTE_H / 2, 3, C_MINT);
        }
    }
    /* Trevor cheering on the left */
    pet_draw(fb, 48, 176, 36, 27, EYE_HAPPY, MOUTH_OPEN, game_equipped_acc(g), g->secret_form, 1, 1);

    /* HUD pills */
    gfx_round_rect(fb, 6, 5, 84, 19, 9, PIX15(2, 3, 7), C_MINT);
    str_copy(buf, "점수 ");
    str_cat_int(buf, g->mg_score);
    gfx_text_center(fb, 48, 11, buf, C_TXT, 1);
    gfx_round_rect(fb, 166, 5, 84, 19, 9, PIX15(2, 3, 7), C_MINT);
    str_copy(buf, "시간 ");
    str_cat_int(buf, (g->mg_t + 59) / 60);
    str_cat(buf, "초");
    gfx_text_center(fb, 208, 11, buf, C_TXT, 1);
    if (g->mg_phase == MG_PHASE_RUN && g->mg_combo >= 2) {
        str_copy(buf, "콤보 x");
        str_cat_int(buf, g->mg_combo);
        gfx_text_center_shadow(fb, 128, 10, buf, C_GOLD_HI, PIX15(3, 2, 0), 1);
    }
    if (g->mg_phase == MG_PHASE_RUN && g->rhy_fever) {
        str_copy(buf, "420 피버 x2!");
        gfx_text_center_shadow(fb, 128, 26, buf,
                               ((g->frame / 5) & 1) ? C_NEON_PINK : C_GOLD_HI, PIX15(4, 2, 0), 1);
    }
    if (g->rhy_judge_t > 0 && g->mg_phase == MG_PHASE_RUN) {
        const char *s = g->rhy_judge_kind == 1 ? "완벽!" : (g->rhy_judge_kind == 2 ? "좋음!" : "놓침!");
        uint16_t c = g->rhy_judge_kind == 1 ? C_GOLD_HI : (g->rhy_judge_kind == 2 ? C_MINT_HI : C_WARN);
        gfx_text_center_shadow(fb, 128, 158, s, c, PIX15(3, 2, 0), 2);
    }
    if (g->mg_phase == MG_PHASE_COUNT) {
        const char *s;
        int n = (g->mg_t + 59) / 60;
        if (g->mg_t <= 55) s = "시작!";
        else if (n >= 3) s = "3";
        else if (n == 2) s = "2";
        else s = "1";
        gfx_round_rect(fb, 38, 56, 180, 80, 12, PIX15(3, 3, 10), C_NEON_CYAN);
        gfx_text_center_shadow(fb, 128, 66, "리듬 탭!", C_GOLD_HI, PIX15(4, 4, 12), 2);
        if (g->mg_t <= 55) gfx_text_center_shadow(fb, 128, 92, s, C_WHITE, C_MINT_DK, 4);
        else gfx_text_center_shadow(fb, 128, 86, s, C_WHITE, C_MINT_DK, 6);
    }
    if (g->mg_flash > 0) gfx_round_rect_line(fb, 1, 1, 254, 190, 6, C_WHITE);
    draw_particles(g, fb);
    draw_pop(g, fb);
    draw_bubble(g, fb);
}

/* ============================================================ ROCK-PAPER-SCISSORS! top screen */

static void draw_rps_hand(uint16_t *fb, int cx, int cy, int kind, uint16_t col, int s)
{
    uint16_t hi = gfx_mix(col, C_WHITE, 7);
    uint16_t lo = gfx_shade(col, 10, 16);
    if (kind == 0) {            /* 가위: V sign */
        int k;
        for (k = 0; k < 2; k++) {
            int sx = k == 0 ? -1 : 1;
            int i, thick = (s >= 2) ? 3 : 2;
            for (i = 0; i < thick; i++) {
                gfx_line(fb, cx + sx * (2 * s + i * 2), cy - 1 * s,
                         cx + sx * (8 * s + i), cy - 10 * s, lo);
                gfx_line(fb, cx + sx * (2 * s + i * 2) + (sx < 0 ? -1 : 1), cy - 1 * s,
                         cx + sx * (8 * s + i) + (sx < 0 ? -1 : 1), cy - 10 * s, col);
            }
            gfx_fill_circle(fb, cx + sx * 8 * s, cy - 10 * s, s >= 2 ? 2 : 1, hi);
        }
        gfx_fill_circle(fb, cx, cy + 6 * s, 6 * s, lo);
        gfx_fill_circle(fb, cx, cy + 5 * s, 5 * s, col);
        gfx_fill_circle(fb, cx - 2 * s, cy + 3 * s, 2 * s, hi);
    } else if (kind == 1) {     /* 바위: fist */
        gfx_fill_circle(fb, cx, cy + 2 * s, 10 * s, lo);
        gfx_fill_circle(fb, cx, cy + 2 * s, 9 * s, col);
        gfx_fill_circle(fb, cx - 5 * s, cy - 5 * s, 4 * s, lo);
        gfx_fill_circle(fb, cx + 5 * s, cy - 5 * s, 4 * s, lo);
        gfx_fill_circle(fb, cx, cy - 7 * s, 4 * s, lo);
        gfx_fill_circle(fb, cx - 5 * s, cy - 5 * s, 3 * s, col);
        gfx_fill_circle(fb, cx + 5 * s, cy - 5 * s, 3 * s, col);
        gfx_fill_circle(fb, cx, cy - 7 * s, 3 * s, col);
        gfx_fill_circle(fb, cx - 3 * s, cy + 1 * s, 2 * s, hi);
    } else {                    /* 보: open palm */
        int i;
        gfx_fill_round_rect(fb, cx - 10 * s, cy - 8 * s, 20 * s, 22 * s, 5 * s, lo);
        gfx_fill_round_rect(fb, cx - 9 * s, cy - 7 * s, 18 * s, 20 * s, 4 * s, col);
        for (i = -2; i <= 2; i++) {
            gfx_vline(fb, cx + i * 4 * s, cy - 6 * s, cy + 1 * s, lo);
            gfx_vline(fb, cx + i * 4 * s + 1, cy - 6 * s, cy + 1 * s, hi);
        }
        gfx_fill_round_rect(fb, cx - 14 * s, cy + 1 * s, 6 * s, 8 * s, 2 * s, col);
        gfx_round_rect_line(fb, cx - 10 * s, cy - 8 * s, 20 * s, 22 * s, 5 * s, lo);
    }
}

static void render_rps_top(Game *g, uint16_t *fb)
{
    char buf[SBUF_CAP];
    int i;
    int finished = (g->mg_phase == MG_PHASE_RESULT);
    int revealing = (g->rps_reveal_t > 0) || finished;
    uint16_t pcol = PIX15(31, 20, 12);
    uint16_t acol = PIX15(16, 31, 28);

    gfx_gradient_rect(fb, 0, 0, SCREEN_W, SCREEN_H, PIX15(10, 24, 26), PIX15(26, 30, 31));
    /* stage floor */
    gfx_fill_rect(fb, 0, 150, SCREEN_W, 42, PIX15(18, 15, 10));
    gfx_hline(fb, 0, 255, 150, C_WOOD_DK);
    /* two round podiums */
    gfx_fill_ellipse(fb, 60, 122, 34, 10, PIX15(8, 22, 24));
    gfx_fill_ellipse(fb, 60, 119, 32, 9, PIX15(14, 30, 31));
    gfx_fill_ellipse(fb, 196, 122, 34, 10, PIX15(8, 22, 24));
    gfx_fill_ellipse(fb, 196, 119, 32, 9, PIX15(14, 30, 31));

    if (g->mg_phase == MG_PHASE_COUNT) {
        const char *s;
        int n = (g->mg_t + 59) / 60;
        if (g->mg_t <= 55) s = "시작!";
        else if (n >= 3) s = "3";
        else if (n == 2) s = "2";
        else s = "1";
        gfx_round_rect(fb, 38, 56, 180, 80, 12, PIX15(3, 8, 10), C_MINT);
        gfx_text_center_shadow(fb, 128, 66, "가위바위보!", C_GOLD_HI, PIX15(4, 4, 12), 2);
        if (g->mg_t <= 55) gfx_text_center_shadow(fb, 128, 92, s, C_WHITE, C_MINT_DK, 4);
        else gfx_text_center_shadow(fb, 128, 86, s, C_WHITE, C_MINT_DK, 6);
        return;
    }

    /* player hand (left) */
    gfx_fill_circle(fb, 60, 88, 31, PIX15(7, 17, 20));
    gfx_circle(fb, 60, 88, 31, C_MINT);
    if (revealing || g->mg_phase == MG_PHASE_RUN) {
        draw_rps_hand(fb, 60, 90, revealing ? g->rps_my : g->rps_pick, pcol, 2);
    }
    gfx_text_center_shadow(fb, 60, 132, "나", C_TXT, PIX15(2, 4, 4), 2);

    /* Trevor's hand (right) */
    gfx_fill_circle(fb, 196, 88, 31, PIX15(7, 17, 20));
    gfx_circle(fb, 196, 88, 31, C_MINT);
    if (revealing) {
        draw_rps_hand(fb, 196, 90, g->rps_ai, acol, 2);
    } else {
        gfx_text_center_shadow(fb, 196, 78, "?", C_MINT_HI, C_MINT_DK, 3);
    }
    gfx_text_center_shadow(fb, 196, 132, "트래버", C_TXT, PIX15(2, 4, 4), 2);

    /* VS badge */
    gfx_fill_circle(fb, 128, 88, 15, PIX15(3, 8, 10));
    gfx_circle(fb, 128, 88, 15, C_GOLD);
    gfx_text_center_shadow(fb, 128, 82, "VS", C_GOLD_HI, PIX15(4, 2, 0), 2);

    /* result banner / prompt */
    if (finished) {
        gfx_text_center_shadow(fb, 128, 34, "승부 끝!", C_GOLD_HI, PIX15(3, 4, 5), 2);
    } else if (revealing) {
        const char *s = g->rps_result == 0 ? "승리!" : (g->rps_result == 1 ? "무승부!" : "패배...");
        uint16_t c = g->rps_result == 0 ? C_GOLD_HI : (g->rps_result == 1 ? C_WHITE : C_WARN);
        gfx_text_center_shadow(fb, 128, 34, s, c, PIX15(3, 4, 5), 2);
        if (g->rps_result == 0 && g->rps_streak >= 3) {
            gfx_text_center_shadow(fb, 128, 52, "3연승 420 잭팟!", C_NEON_PINK, PIX15(3, 2, 0), 1);
        }
    } else {
        gfx_text_center_shadow(fb, 128, 36, "무엇을 낼까?", C_TXT, PIX15(3, 4, 5), 1);
    }

    /* round tally dots (wins gold, draws white, losses red, rest dim) */
    for (i = 0; i < RPS_ROUNDS; i++) {
        uint16_t c = PIX15(8, 12, 14);
        if (i < g->rps_win) c = C_GOLD;
        else if (i < g->rps_win + g->rps_draw) c = C_WHITE;
        else if (i < g->rps_win + g->rps_draw + g->rps_lose) c = C_WARN;
        gfx_fill_circle(fb, 128 - 24 + i * 12, 64, 4, c);
    }

    /* Trevor's face at the bottom centre */
    {
        int eyes = EYE_OPEN, mouth = MOUTH_SMILE;
        if (revealing && g->rps_result == 0) { eyes = EYE_HAPPY; mouth = MOUTH_OPEN; }
        else if (revealing && g->rps_result == 2) { eyes = EYE_SAD; mouth = MOUTH_FROWN; }
        else if (revealing && g->rps_result == 1) { eyes = EYE_OPEN; mouth = MOUTH_FLAT; }
        pet_draw(fb, 128, 186, 42, 31, eyes, mouth, game_equipped_acc(g), g->secret_form, 0, 1);
    }

    /* HUD */
    gfx_round_rect(fb, 6, 5, 84, 19, 9, PIX15(2, 3, 7), C_MINT);
    str_copy(buf, "점수 ");
    str_cat_int(buf, g->mg_score);
    gfx_text_center(fb, 48, 11, buf, C_TXT, 1);
    gfx_round_rect(fb, 166, 5, 84, 19, 9, PIX15(2, 3, 7), C_MINT);
    str_copy(buf, "판 ");
    {
        int shown = revealing ? g->rps_round : g->rps_round + 1;
        if (shown > RPS_ROUNDS) shown = RPS_ROUNDS;
        if (shown < 1) shown = 1;
        str_cat_int(buf, shown);
    }
    str_cat(buf, "/5");
    gfx_text_center(fb, 208, 11, buf, C_TXT, 1);
    if (g->mg_flash > 0) gfx_round_rect_line(fb, 1, 1, 254, 190, 6, C_WHITE);
    draw_particles(g, fb);
    draw_pop(g, fb);
    draw_bubble(g, fb);
}

static void render_play_top(Game *g, uint16_t *fb)
{
    if (g->mg_mode == MG_MODE_JUMP) render_jump_top(g, fb);
    else if (g->mg_mode == MG_MODE_MEMORY) render_memory_top(g, fb);
    else if (g->mg_mode == MG_MODE_RHYTHM) render_rhythm_top(g, fb);
    else if (g->mg_mode == MG_MODE_RPS) render_rps_top(g, fb);
    else render_catch_top(g, fb);
}

/* ============================================================ bottom console drawing */

static void draw_console_bg(uint16_t *fb)
{
    int y;
    gfx_clear(fb, C_CONSOLE);
    for (y = 0; y < SCREEN_H; y += 4) gfx_hline(fb, 0, 255, y, C_CONSOLE_LN);
}

static uint16_t mood_color(int mood)
{
    switch (mood) {
        case MOOD_HAPPY: return PIX15(31, 16, 22);
        case MOOD_OKAY: return C_TXT_MINT;
        case MOOD_HUNGRY: return C_ST_FOOD;
        case MOOD_DIRTY: return PIX15(24, 18, 10);
        case MOOD_BORED: return PIX15(14, 20, 30);
        case MOOD_TIRED: return PIX15(22, 20, 30);
        case MOOD_SLEEPING: return PIX15(18, 18, 30);
        default: return C_TXT;
    }
}

static uint16_t stage_badge_fill(int stage)
{
    switch (stage) {
        case PET_EGG: return C_EGG;
        case PET_BABY: return PIX15(16, 30, 18);
        case PET_KID: return C_MINT_HI;
        default: return C_GOLD;
    }
}

static void draw_coin_icon(uint16_t *fb, int x, int y)
{
    gfx_fill_circle(fb, x + 3, y + 3, 4, C_GOLD_DK);
    gfx_fill_circle(fb, x + 3, y + 3, 3, C_GOLD);
    gfx_fill_rect(fb, x + 2, y + 2, 1, 1, C_GOLD_HI);
    gfx_vline(fb, x + 3, y + 2, y + 4, C_GOLD_DK);
}

static void draw_topbar(const Game *g, uint16_t *fb)
{
    char buf[SBUF_CAP];
    int bx = 76, by = 4, bw = 36, bh = 14;

    gfx_fill_rect(fb, 0, 0, 256, 22, PIX15(2, 2, 6));
    gfx_fill_rect(fb, 0, 21, 256, 1, C_MINT);
    gfx_fill_rect(fb, 0, 22, 256, 1, C_MINT_DK);

    gfx_text_shadow(fb, 4, 3, "TREVOR", C_TXT_MINT, PIX15(1, 8, 7), 2);

    gfx_round_rect(fb, bx, by, bw, bh, 5, stage_badge_fill(g->stage), C_MINT_DK);
    gfx_text_center(fb, bx + bw / 2, by + 4, game_stage_name(g->stage), C_TXT_DARK, 1);

    str_copy(buf, "렙 ");
    str_cat_int(buf, g->level > 99 ? 99 : g->level);
    gfx_text(fb, 114, 8, buf, C_TXT, 1);

    str_copy(buf, "나이 ");
    {
        char t2[24];
        fmt_mmss(t2, g->age_frames);
        str_cat(buf, t2);
    }
    gfx_text(fb, 146, 8, buf, C_TXT, 1);

    /* coin icon + count: the whole gold coin pill is the SHOP tap shortcut */
    gfx_round_rect(fb, 197, 2, 35, 18, 5, PIX15(8, 6, 3), PIX15(25, 19, 6));
    draw_coin_icon(fb, 197, 7);
    {
        int shown = g->coins < 0 ? 0 : g->coins;
        if (shown > 9999) {
            /* v1.4.0: passive income can push coins past 4 digits -> 12k */
            fmt_int(buf, shown / 1000);
            str_cat(buf, "k");
        } else {
            fmt_int(buf, shown);
        }
        gfx_text_right(fb, 230, 8, buf, C_GOLD_HI, 1);
    }

    /* speaker mute button */
    gfx_round_rect(fb, SPK_X, SPK_Y, SPK_W, SPK_H, 5, PIX15(3, 5, 12), C_MINT_DK);
    draw_spr(fb, SPK_X + (SPK_W - 11) / 2, SPK_Y + (SPK_H - 9) / 2,
             g->sound_on ? &SPR_SPK_ON : &SPR_SPK_OFF, 1);

    /* blinking GIFT! badge replaces AGE for a few seconds while a present drifts by */
    if (g->gift_active) {
        int on = ((g->frame / 10) & 1) == 0;
        uint16_t fill = on ? C_GOLD : C_GOLD_HI;
        uint16_t edge = on ? C_GOLD_LINE : C_GOLD_DK;
        gfx_round_rect(fb, GIFT_BADGE_X, GIFT_BADGE_Y, GIFT_BADGE_W, GIFT_BADGE_H, 7, fill, edge);
        gfx_text_center_shadow(fb, GIFT_BADGE_X + GIFT_BADGE_W / 2, GIFT_BADGE_Y + 5,
                               "선물!", PIX15(5, 2, 0), C_GOLD_HI, 1);
        draw_sparkle(fb, GIFT_BADGE_X + 4, GIFT_BADGE_Y + 4, 2, C_WHITE);
        draw_sparkle(fb, GIFT_BADGE_X + GIFT_BADGE_W - 4, GIFT_BADGE_Y + 12, 1, C_WHITE);
    }
}

/* ============================================================ button icons */

static void draw_button_icon(const Game *g, uint16_t *fb, int i, int cx, int cy)
{
    switch (i) {
        case BTN_FEED:
            draw_spr(fb, cx - 8, cy - 8, &SPR_ONIGIRI, 1);
            break;
        case BTN_PLAY: {
            fill_star(fb, cx, cy, 11, C_WHITE);
            fill_star(fb, cx, cy, 8, C_GOLD_HI);
            fill_star(fb, cx, cy, 4, C_WHITE);
            draw_sparkle(fb, cx - 13, cy - 8, 2, C_WHITE);
            draw_sparkle(fb, cx + 13, cy + 6, 2, C_MINT_HI);
            break; }
        case BTN_CLEAN: {
            int k, j;
            for (k = 0; k < 2; k++) gfx_line(fb, cx + 10 + k, cy - 12, cx + 1 + k, cy - 1, C_WHITE);
            for (j = 0; j < 9; j++) {
                int hw = 3 + j / 2;
                gfx_hline(fb, cx - hw - 2 + j / 3, cx + hw - 2 + j / 3, cy - 1 + j, C_GOLD_HI);
            }
            gfx_hline(fb, cx - 4, cx + 1, cy, C_WOOD_DK);
            gfx_hline(fb, cx - 4, cx + 1, cy + 1, C_WOOD_DK);
            draw_sparkle(fb, cx + 11, cy + 6, 3, C_WHITE);
            draw_sparkle(fb, cx - 11, cy - 7, 2, C_WHITE);
            break; }
        case BTN_SLEEP:
            if (g->sleeping) {
                int a;
                static const int8_t dirx[8] = { 1, 1, 0, -1, -1, -1, 0, 1 };
                static const int8_t diry[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
                gfx_fill_circle(fb, cx, cy, 5, C_GOLD_HI);
                for (a = 0; a < 8; a++)
                    gfx_line(fb, cx + dirx[a] * 7, cy + diry[a] * 7,
                             cx + dirx[a] * 10, cy + diry[a] * 10, C_GOLD_HI);
            } else {
                int dx, dy;
                for (dy = -10; dy <= 10; dy++) {
                    for (dx = -10; dx <= 10; dx++) {
                        int ox2, oy2;
                        if (dx * dx + dy * dy > 100) continue;
                        ox2 = dx - 5;
                        oy2 = dy + 3;
                        if (ox2 * ox2 + oy2 * oy2 > 56) gfx_pixel(fb, cx + dx, cy + dy, C_GOLD_HI);
                    }
                }
                draw_sparkle(fb, cx + 8, cy - 7, 2, C_WHITE);
            }
            break;
        case BTN_PET:
            draw_heart(fb, cx, cy + 1, 6, C_WHITE, PIX15(31, 24, 28));
            draw_heart(fb, cx - 13, cy - 7, 2, C_WHITE, 0);
            draw_heart(fb, cx + 14, cy - 4, 2, C_WHITE, 0);
            break;
        case BTN_STATS:
            gfx_fill_round_rect(fb, cx - 13, cy - 9, 26, 18, 3, PIX15(3, 5, 11));
            gfx_round_rect_line(fb, cx - 13, cy - 9, 26, 18, 3, C_MINT_HI);
            gfx_fill_rect(fb, cx - 9, cy + 1, 4, 6, C_MINT_HI);
            gfx_fill_rect(fb, cx - 2, cy - 3, 4, 10, C_GOLD_HI);
            gfx_fill_rect(fb, cx + 5, cy - 6, 4, 13, PIX15(31, 16, 22));
            gfx_hline(fb, cx - 10, cx + 10, cy + 7, C_TXT_DIM);
            break;
        default: break;
    }
}

/* ============================================================ room bottom */

static void draw_button(const Game *g, uint16_t *fb, int i)
{
    static const char *const labels[BTN_COUNT] = { "먹이", "놀기", "청소", "재우기", "쓰담", "상태" };
    int bx = BTN_X0 + (i % 3) * (BTN_W + BTN_GAP);
    int by = BTN_Y0 + (i / 3) * (BTN_H + BTN_GAP);
    uint16_t top, bot, border;
    const char *label = labels[i];

    switch (i) {
        case BTN_FEED:  top = PIX15(31, 21, 12); bot = PIX15(29, 15, 5);  border = PIX15(18, 8, 2); break;
        case BTN_PLAY:  top = PIX15(30, 16, 28); bot = PIX15(25, 8, 23); border = PIX15(14, 3, 13); break;
        case BTN_CLEAN: top = PIX15(11, 28, 26); bot = PIX15(3, 20, 20); border = PIX15(1, 11, 11); break;
        case BTN_SLEEP: top = PIX15(17, 18, 30); bot = PIX15(9, 10, 24); border = PIX15(4, 5, 13); break;
        case BTN_PET:   top = PIX15(31, 17, 21); bot = PIX15(28, 10, 15); border = PIX15(15, 4, 7); break;
        default:        top = PIX15(19, 20, 27); bot = PIX15(11, 13, 21); border = PIX15(5, 6, 11); break;
    }

    if (g->selected == i) {
        gfx_round_rect_line(fb, bx - 2, by - 2, BTN_W + 4, BTN_H + 4, 11, C_WHITE);
        gfx_round_rect_line(fb, bx - 1, by - 1, BTN_W + 2, BTN_H + 2, 10, C_MINT_HI);
    }
    gfx_round_gradient(fb, bx, by, BTN_W, BTN_H, 9, top, bot, border);
    gfx_fill_round_rect(fb, bx + 5, by + 3, BTN_W - 10, 5, 2, gfx_mix(top, C_WHITE, 6));

    draw_button_icon(g, fb, i, bx + BTN_W / 2, by + 21);

    if (i == BTN_SLEEP && g->sleeping) label = "깨우기";
    gfx_text_center_shadow(fb, bx + BTN_W / 2, by + 43, label, C_TXT, border, 2);
}

static void draw_stat_bars(const Game *g, uint16_t *fb)
{
    static const char *const names[4] = { "밥", "행복", "체력", "청결" };
    int vals[4];
    int i;
    uint16_t cols[4];
    vals[0] = g->food; vals[1] = g->happy; vals[2] = g->energy; vals[3] = g->clean;
    cols[0] = C_ST_FOOD; cols[1] = C_ST_HAPPY; cols[2] = C_ST_ENERGY; cols[3] = C_ST_CLEAN;

    for (i = 0; i < 4; i++) {
        int col_i = i & 1;
        int row_i = i >> 1;
        int x0 = col_i == 0 ? 4 : 128;
        int y0 = row_i == 0 ? 25 : 41;
        int bx = col_i == 0 ? 36 : 168, by = y0 + 1, bw = 50, bh = 9;
        int val = iclamp(vals[i], 0, 100);
        int fw;
        uint16_t c = cols[i];
        char buf[16];

        gfx_text(fb, x0, y0 + 2, names[i], c, 1);
        gfx_round_rect(fb, bx, by, bw, bh, 4, C_BARBG, PIX15(8, 10, 18));
        fw = (bw - 2) * val / 100;
        if (val > 0 && fw < 6) fw = 6;
        if (val < 25 && ((g->frame / 14) & 1)) c = C_WARN;
        if (fw > 0) {
            gfx_fill_round_rect(fb, bx + 1, by + 1, fw, bh - 2, 3, c);
            if (fw > 8) gfx_hline(fb, bx + 3, bx + fw - 2, by + 2, gfx_mix(c, C_WHITE, 6));
        }
        fmt_int(buf, val);
        gfx_text_right(fb, col_i == 0 ? 120 : 254, y0 + 2, buf,
                       (val < 25 && ((g->frame / 14) & 1)) ? C_WARN : C_TXT, 1);
    }
}

static const char *const shop_acc_names[ACC_COUNT] = {
    "기본", "왕관", "선글라스", "헤드폰", "산타 모자", "고양이 귀",
    "마법사 모자", "리본", "우주 헬멧", "요리사 모자", "천사 링"
};
static const int shop_acc_ids[ACC_COUNT] = {
    ACC_NONE, ACC_CROWN, ACC_SHADES, ACC_HEADPHONES, ACC_SANTA, ACC_CATEARS,
    ACC_WIZHAT, ACC_RIBBON, ACC_SPACEHELM, ACC_CHEFHAT, ACC_HALO
};
static const char *const shop_theme_names[4] = { "민트", "베리", "밤하늘", "황금 420" };
static const char *const shop_furn_names[FURN_COUNT] = {
    "포근 침대", "레트로 TV", "초록 화분", "게임기", "작은 어항", "네온 420"
};
static const char *const shop_treat_names[2] = { "딸기 케이크", "황금 420 당근" };

static uint16_t weather_color(int w)
{
    switch (w) {
        case WTH_RAIN: return PIX15(15, 22, 31);
        case WTH_SNOW: return PIX15(24, 31, 31);
        case WTH_SUNSET: return PIX15(31, 17, 7);
        case WTH_RAINBOW: return PIX15(31, 20, 24);
        default: return C_ST_ENERGY;
    }
}

static int popcount_u32(unsigned int v)
{
    int n = 0;
    while (v) { n += (int)(v & 1u); v >>= 1; }
    return n;
}

static void draw_stats_tabs(const Game *g, uint16_t *fb)
{
    static const char *const tabs[ST_PAGE_COUNT] = { "상태", "업적", "도감", "앱" };
    int i;
    for (i = 0; i < ST_PAGE_COUNT; i++) {
        int tx = ST_TAB_X + i * (ST_TAB_W + ST_TAB_GAP);
        int sel = (g->stats_page == i);
        uint16_t top = sel ? C_GOLD_HI : PIX15(17, 19, 27);
        uint16_t bot = sel ? C_GOLD : PIX15(10, 12, 20);
        uint16_t brd = sel ? C_GOLD_LINE : PIX15(5, 6, 11);
        gfx_round_gradient(fb, tx, ST_TAB_Y, ST_TAB_W, ST_TAB_H, 5, top, bot, brd);
        gfx_text_center(fb, tx + ST_TAB_W / 2, ST_TAB_Y + 4, tabs[i],
                        sel ? PIX15(4, 2, 0) : C_TXT, 1);
    }
    /* tiny SD LED in the corner */
    gfx_fill_circle(fb, 247, 34, 2, g->save_available ? C_MINT : C_WARN);
}

static void draw_stats_status_page(const Game *g, uint16_t *fb, char *buf)
{
    int y;
    int frac = 0;
    int wth = g->weather;

    if (wth < 0 || wth >= WTH_COUNT) wth = WTH_CLEAR;

    y = 49;
    gfx_text(fb, 10, y, "단계", C_TXT_DIM, 1);
    if (g->secret_form > SECRET_NONE) gfx_text(fb, 50, y, game_form_name(g->secret_form), C_GOLD_HI, 1);
    else gfx_text(fb, 50, y, game_stage_name(g->stage), C_TXT_MINT, 1);
    gfx_text(fb, 132, y, "기분", C_TXT_DIM, 1);
    gfx_text(fb, 172, y, game_mood_name(g->mood), mood_color(g->mood), 1);

    y = 61;
    gfx_text(fb, 10, y, "연속 돌봄", C_TXT_DIM, 1);
    fmt_int(buf, g->care_streak);
    gfx_text_right(fb, 122, y, buf, C_TXT, 1);
    gfx_text(fb, 132, y, "총 쓰담", C_TXT_DIM, 1);
    fmt_int(buf, g->total_pats);
    gfx_text_right(fb, 246, y, buf, C_TXT, 1);

    /* weather row (tap to preview / change) */
    gfx_round_rect_line(fb, ST_WTH_X, ST_WTH_Y, ST_WTH_W - 2, ST_WTH_H, 4, PIX15(10, 24, 24));
    gfx_text(fb, 132, 73, "날씨", C_TXT_DIM, 1);
    str_copy(buf, game_weather_name(wth));
    if (g->weather_mode) str_cat(buf, "(수동)");
    gfx_text_right(fb, 242, 73, buf, weather_color(wth), 1);

    y = 73;
    gfx_text(fb, 10, y, "최고 캐치", C_TXT_DIM, 1);
    fmt_int(buf, g->best_score);
    gfx_text_right(fb, 122, y, buf, C_GOLD_HI, 1);

    y = 85;
    gfx_text(fb, 10, y, "코인", C_TXT_DIM, 1);
    fmt_int(buf, g->coins);
    gfx_text_right(fb, 122, y, buf, C_GOLD, 1);
    gfx_text(fb, 132, y, "게임 횟수", C_TXT_DIM, 1);
    fmt_int(buf, g->play_count);
    gfx_text_right(fb, 246, y, buf, C_TXT, 1);

    /* next evolution */
    gfx_text(fb, 10, 97, "다음 진화", C_TXT_DIM, 1);
    if (g->stage == PET_BABY) {
        int tgt = 40;
        frac = g->xp * 100 / tgt;
        str_copy(buf, "레벨 ");
        str_cat_int(buf, g->level);
        str_cat(buf, " > 3  (XP ");
        str_cat_int(buf, g->xp > tgt ? tgt : g->xp);
        str_cat(buf, "/40)");
    } else if (g->stage == PET_KID) {
        int tgt = 100;
        frac = (g->xp - 40) * 100 / (tgt - 40);
        str_copy(buf, "레벨 ");
        str_cat_int(buf, g->level);
        str_cat(buf, " > 6  (XP ");
        str_cat_int(buf, g->xp > tgt ? tgt : (g->xp < 40 ? 40 : g->xp));
        str_cat(buf, "/100)");
    } else if (g->stage == PET_PRO) {
        frac = 100;
        if (g->secret_form > SECRET_NONE) {
            str_copy(buf, "전설 달성!  레벨 ");
            str_cat_int(buf, g->level);
        } else {
            str_copy(buf, "최고 단계!  레벨 ");
            str_cat_int(buf, g->level);
        }
    } else {
        frac = 0;
        str_copy(buf, "알을 깨워!");
    }
    if (frac < 0) frac = 0;
    if (frac > 100) frac = 100;
    gfx_text_right(fb, 246, 97, buf, C_TXT, 1);

    gfx_round_rect(fb, 10, 107, 236, 10, 5, C_BARBG, PIX15(8, 10, 18));
    {
        int fw = 232 * frac / 100;
        if (fw > 0) {
            if (fw < 6) fw = 6;
            gfx_fill_round_rect(fb, 12, 109, fw, 6, 3, C_MINT);
            if (fw > 10) gfx_hline(fb, 14, 12 + fw - 2, 110, C_MINT_HI);
        }
    }

    /* golden 420 badge */
    gfx_round_gradient(fb, 8, 121, 240, 34, 8, C_GOLD_HI, C_GOLD, C_GOLD_LINE);
    gfx_text(fb, 15, 126, "420", PIX15(5, 2, 0), 2);
    str_copy(buf, "클럽 x ");
    str_cat_int(buf, g->stars420);
    gfx_text(fb, 58, 125, buf, PIX15(4, 2, 0), 1);
    gfx_text(fb, 58, 137, "황금 420 별 = +42 코인!", PIX15(5, 3, 0), 1);
    draw_sparkle(fb, 234, 127, 3, C_WHITE);
    draw_sparkle(fb, 224, 144, 2, C_WHITE);
    draw_sparkle(fb, 49, 145, 2, C_WHITE);
}

static void draw_stats_ach_page(const Game *g, uint16_t *fb)
{
    int i, n = 0;
    char buf[32];
    for (i = 0; i < ACH_COUNT; i++) if (g->ach_mask & (1u << i)) n++;
    gfx_text(fb, 10, 49, "달성 목록", C_TXT_MINT, 1);
    str_copy(buf, "달성 ");
    str_cat_int(buf, n);
    str_cat(buf, "/12  (코인 보상!)");
    gfx_text_right(fb, 246, 49, buf, C_GOLD_HI, 1);
    /* 2 columns x 6 rows keeps every Korean glyph on a clean 18 px row */
    for (i = 0; i < ACH_COUNT; i++) {
        int col = i / 6, row = i % 6;
        int x0 = col == 0 ? 8 : 128;
        int y = 61 + row * 18;
        int on = (g->ach_mask & (1u << i)) != 0;
        char rbuf[16];
        gfx_fill_circle(fb, x0 + 6, y + 4, 4, on ? C_GOLD : PIX15(12, 14, 22));
        if (on) {
            gfx_fill_circle(fb, x0 + 6, y + 4, 2, C_GOLD_HI);
            gfx_pixel(fb, x0 + 5, y + 3, C_WHITE);
        }
        gfx_text(fb, x0 + 14, y, ach_names[i], on ? C_TXT : C_TXT_DIM, 1);
        str_copy(rbuf, "+");
        str_cat_int(rbuf, ach_rewards[i]);
        gfx_text_right(fb, x0 + 120, y, rbuf, on ? C_GOLD_HI : PIX15(13, 15, 23), 1);
    }
}

static void draw_stats_codex_page(const Game *g, uint16_t *fb)
{
    char buf[SBUF_CAP];
    int i;
    int stage_n;
    static const uint16_t s_col[4] = { C_EGG, PIX15(16, 30, 18), C_MINT_HI, C_GOLD };
    static const char *const stages[4] = { "알", "아기", "꼬마", "프로" };
    static const int sx_pos[4] = { 76, 106, 148, 190 };
    static const int wy_pos[5] = { 72, 104, 136, 170, 206 };

    /* v1.4.0: ten 11 px rows (glyph ink is 10 px tall) so the new 쇼츠 line
     * fits above the bottom buttons without touching them */
    /* line 1: evolution stages inline */
    gfx_text(fb, 10, 49, "진화 도감", C_TXT_MINT, 1);
    stage_n = g->stage + 1;
    for (i = 0; i < 4; i++) {
        int known = i < stage_n;
        gfx_text(fb, sx_pos[i], 49, stages[i], known ? s_col[i] : PIX15(13, 15, 23), 1);
    }
    /* line 2: hidden evolution names */
    for (i = 0; i < 3; i++) {
        int form = i + 1;
        int known = (g->evo_book & (1u << i)) != 0;
        int x = i == 0 ? 16 : (i == 1 ? 90 : 170);
        gfx_fill_circle(fb, x - 7, 60, 3, known ? C_GOLD : PIX15(12, 14, 22));
        gfx_text(fb, x, 60, known ? game_form_name(form) : "? ? ?",
                 known ? C_GOLD_HI : C_TXT_DIM, 1);
    }
    gfx_text(fb, 12, 71, "왕: 렙9 연속8  사이버: 렙11 420x5", C_TXT_DIM, 1);
    gfx_text(fb, 12, 82, "우주: 렙14 업적6  (비밀 진화!)", C_TXT_DIM, 1);

    /* line 5: weather codex inline */
    gfx_text(fb, 10, 93, "날씨 도감", C_TXT_MINT, 1);
    for (i = 0; i < WTH_COUNT; i++) {
        int seen = (g->weather_seen & (1u << i)) != 0;
        uint16_t c = (i == g->weather) ? C_GOLD_HI : (seen ? weather_color(i) : PIX15(12, 14, 22));
        gfx_text(fb, wy_pos[i], 93, game_weather_name(i), c, 1);
    }

    /* records */
    gfx_text(fb, 10, 104, "기록", C_TXT_MINT, 1);
    str_copy(buf, "캐치 "); str_cat_int(buf, g->best_score);
    str_cat(buf, " · 점프 "); str_cat_int(buf, g->best_jump);
    str_cat(buf, " · 기억 "); str_cat_int(buf, g->best_memory);
    gfx_text(fb, 46, 104, buf, C_TXT, 1);
    str_copy(buf, "리듬 "); str_cat_int(buf, g->best_rhythm);
    str_cat(buf, " · 가위 "); str_cat_int(buf, g->best_rps);
    str_cat(buf, " · 코인 "); str_cat_int(buf, g->coins);
    gfx_text(fb, 46, 115, buf, C_TXT, 1);
    str_copy(buf, "게임 "); str_cat_int(buf, g->play_count);
    str_cat(buf, "판 · 쓰담 "); str_cat_int(buf, g->total_pats);
    str_cat(buf, " · 420 x"); str_cat_int(buf, g->stars420);
    gfx_text(fb, 12, 126, buf, C_TXT_DIM, 1);
    if (g->product_count > 0) {
        str_copy(buf, "SD ");
        str_cat(buf, g->save_available ? "있음" : "없음");
        str_cat(buf, " · 작품 x");
        str_cat_int(buf, g->product_count);
        str_cat(buf, " · 최근: ");
        str_cat(buf, g->product_name[0] ? g->product_name : "?");
    } else {
        str_copy(buf, "SD 저장: ");
        str_cat(buf, g->save_available ? "있음" : "없음");
        str_cat(buf, " · v1.4.0");
    }
    gfx_text(fb, 12, 137, buf, g->save_available ? C_TXT_DIM : C_WARN, 1);
    /* v1.4.0 line: shorts watch count + the latest review Trevor brags about */
    if (g->shorts_count > 0 && g->last_shorts_id >= 0 && g->last_shorts_id < SHORTS_REVIEW_COUNT) {
        str_copy(buf, "쇼츠 ");
        str_cat_int(buf, g->shorts_count);
        str_cat(buf, "회 · 최근: ");
        str_cat(buf, shorts_reviews[g->last_shorts_id]);
        gfx_text(fb, 12, 148, buf, C_GOLD_HI, 1);
    } else {
        gfx_text(fb, 12, 148, "쇼츠: 0회 · 아직 본 적 없음", C_TXT_DIM, 1);
    }
}

/* v1.4.0 앱 tab: gallery summary + 3 rows per page + toast */
static void draw_stats_apps_page(const Game *g, uint16_t *fb)
{
    char buf[SBUF_CAP];
    int i, row, page;

    /* summary line: 보유 N/8 · 쪽 p/P · 주인 name · 미수령 +M */
    str_copy(buf, "보유 ");
    str_cat_int(buf, g->app_count);
    str_cat(buf, "/8");
    gfx_text(fb, 10, 49, buf, C_TXT_MINT, 1);
    if (g->app_count > 0) {
        int pages = (g->app_count + APP_ROWS_PAGE - 1) / APP_ROWS_PAGE;
        str_copy(buf, "쪽 ");
        str_cat_int(buf, g->app_sel / APP_ROWS_PAGE + 1);
        str_cat(buf, "/");
        str_cat_int(buf, pages);
        gfx_text(fb, 58, 49, buf, C_TXT_DIM, 1);
    }
    if (g->owner_name_set && g->owner_name[0]) {
        str_copy(buf, g->owner_name);
        str_cat(buf, "님");
        gfx_text_right(fb, 172, 49, buf, C_TXT_MINT, 1);
    } else {
        gfx_text_right(fb, 172, 49, "주인 이름?", C_TXT_DIM, 1);
    }
    str_copy(buf, "미수령 +");
    str_cat_int(buf, g->app_unclaimed);
    gfx_text_right(fb, 246, 49, buf, g->app_unclaimed > 0 ? C_GOLD_HI : C_TXT_DIM, 1);

    if (g->app_count == 0) {
        gfx_round_rect_line(fb, 8, 65, 240, 86, 9, PIX15(10, 24, 24));
        gfx_text_center(fb, 128, 86, "코딩을 기다리면 앱이 쌓여요!", C_TXT_MINT, 1);
        gfx_text_center(fb, 128, 104, "코딩 100% -> 이름 짓기 -> 출시!", C_TXT_DIM, 1);
        gfx_text_center(fb, 128, 120, "출시한 앱이 15초마다 코인을 벌어요!", C_GOLD_HI, 1);
        gfx_text_center(fb, 128, 136, "8개가 되면 오래된 앱부터 새 앱으로 교체!", C_TXT_DIM, 1);
        return;
    }

    page = g->app_sel / APP_ROWS_PAGE;
    for (row = 0; row < APP_ROWS_PAGE; row++) {
        int idx = page * APP_ROWS_PAGE + row;
        int y0, sel;
        const AppSlot *a;
        if (idx >= g->app_count) break;
        y0 = APP_ROW_Y0 + row * (APP_ROW_H + APP_ROW_GAP);
        a = &g->apps[idx];
        sel = (idx == g->app_sel);
        if (sel) gfx_round_rect(fb, APP_ROW_X, y0, APP_ROW_W, APP_ROW_H, 7, PIX15(7, 22, 22), C_MINT_HI);
        else gfx_round_rect(fb, APP_ROW_X, y0, APP_ROW_W, APP_ROW_H, 7, PIX15(4, 7, 11), PIX15(10, 18, 20));

        draw_app_icon(fb, 22, y0 + 14, a->kind);
        gfx_text(fb, 38, y0 + 4, a->name, sel ? C_GOLD_HI : C_TXT, 1);
        str_copy(buf, "v1.");
        str_cat_int(buf, a->ver - 1);
        gfx_text(fb, 96, y0 + 4, buf, C_MINT_HI, 1);
        for (i = 0; i < 5; i++) {
            int sx = 130 + i * 10;
            if (i < a->stars) {
                fill_star(fb, sx, y0 + 9, 4, C_GOLD);
                fill_star(fb, sx, y0 + 9, 2, C_GOLD_HI);
            } else {
                fill_star(fb, sx, y0 + 9, 3, PIX15(12, 14, 22));
            }
        }
        str_copy(buf, "수익 +");
        str_cat_int(buf, a->earned);
        gfx_text_right(fb, 246, y0 + 4, buf, C_GOLD_HI, 1);

        str_copy(buf, "다운로드 ");
        str_cat_int(buf, a->downloads);
        gfx_text(fb, 38, y0 + 16, buf, C_TXT_DIM, 1);
        str_copy(buf, "15초 +");
        str_cat_int(buf, app_cycle_coins(a));
        str_cat(buf, "c");
        gfx_text_right(fb, 246, y0 + 16, buf, C_TXT_DIM, 1);
    }

    /* transient toast (수령!/업데이트!/코인 부족!) over the lower list edge */
    if (g->app_msg_t > 0 && g->app_msg[0]) {
        int tw = gfx_text_width(g->app_msg, 1);
        int w = tw + 18;
        int x = 128 - w / 2, y = 139;
        if (w > 240) w = 240;
        gfx_round_rect(fb, x, y, w, 16, 7, C_GOLD_HI, C_GOLD_LINE);
        gfx_text_center(fb, 128, y + 5, g->app_msg, PIX15(4, 2, 0), 1);
    }
}

static void draw_stats_panel(const Game *g, uint16_t *fb)
{
    char buf[SBUF_CAP];

    gfx_round_rect(fb, 3, 23, 250, 166, 9, C_PANEL, C_MINT);
    gfx_round_rect_line(fb, 4, 24, 248, 164, 8, C_MINT_DK);
    gfx_fill_round_rect(fb, 5, 25, 246, 20, 6, PIX15(2, 5, 6));
    gfx_text(fb, 8, 31, "트래버 상태", C_TXT_MINT, 2);
    draw_stats_tabs(g, fb);

    if (g->stats_page == 1) draw_stats_ach_page(g, fb);
    else if (g->stats_page == 2) draw_stats_codex_page(g, fb);
    else if (g->stats_page == 3) draw_stats_apps_page(g, fb);
    else draw_stats_status_page(g, fb, buf);

    /* brief SAVED! / SAVE FAILED toast */
    if (g->save_toast_t > 0) {
        int tw = 82, tx = 128 - tw / 2, ty = 130;
        if (g->save_toast_ok) {
            gfx_round_rect(fb, tx, ty, tw, 20, 7, C_TXT_MINT, PIX15(1, 10, 9));
            gfx_text_center_shadow(fb, 128, ty + 6, "저장 완료!", PIX15(1, 11, 9), C_WHITE, 1);
        } else {
            gfx_round_rect(fb, tx, ty, tw, 20, 7, PIX15(31, 9, 9), PIX15(20, 2, 2));
            gfx_text_center_shadow(fb, 128, ty + 6, "저장 실패", C_WHITE, PIX15(20, 2, 2), 1);
        }
        draw_sparkle(fb, tx + 5, ty + 5, 2, C_WHITE);
    }

    if (g->stats_page == 3) {
        /* 앱 page bottom bar: 수령! / 닫기 / 업데이트 */
        int has = g->app_unclaimed > 0;
        int glow = has && ((g->frame / 14) & 1) == 0;
        if (has) {
            gfx_round_gradient(fb, APP_CLAIM_X, APP_CLAIM_Y, APP_CLAIM_W, APP_CLAIM_H, 8,
                               glow ? C_GOLD_HI : C_GOLD, glow ? C_GOLD : C_GOLD_DK, C_GOLD_LINE);
            gfx_text_center(fb, APP_CLAIM_X + APP_CLAIM_W / 2, APP_CLAIM_Y + 7, "수령!", PIX15(4, 2, 0), 2);
            draw_sparkle(fb, APP_CLAIM_X + 5, APP_CLAIM_Y + 5, 2, C_WHITE);
        } else {
            gfx_round_gradient(fb, APP_CLAIM_X, APP_CLAIM_Y, APP_CLAIM_W, APP_CLAIM_H, 8,
                               PIX15(15, 17, 24), PIX15(9, 10, 16), PIX15(5, 6, 10));
            gfx_text_center(fb, APP_CLAIM_X + APP_CLAIM_W / 2, APP_CLAIM_Y + 7, "수령!", C_TXT_DIM, 2);
        }

        gfx_round_gradient(fb, ST_CLOSE_X, ST_CLOSE_Y, ST_CLOSE_W, ST_CLOSE_H, 8,
                           PIX15(19, 20, 27), PIX15(12, 14, 22), PIX15(5, 6, 10));
        gfx_text_center(fb, ST_CLOSE_X + ST_CLOSE_W / 2, ST_CLOSE_Y + 7, "닫기", C_TXT, 2);

        if (g->app_count == 0) {
            gfx_round_gradient(fb, APP_UPDATE_X, APP_UPDATE_Y, APP_UPDATE_W, APP_UPDATE_H, 8,
                               PIX15(15, 17, 24), PIX15(9, 10, 16), PIX15(5, 6, 10));
            gfx_text_center(fb, APP_UPDATE_X + APP_UPDATE_W / 2, APP_UPDATE_Y + 7, "업데이트", C_TXT_DIM, 1);
        } else {
            int idx = g->app_sel;
            int cost = 0, can = 0;
            if (idx >= g->app_count) idx = g->app_count - 1;
            if (g->apps[idx].ver < APP_VER_MAX) cost = APP_UP_COST_BASE + (g->apps[idx].ver - 1) * APP_UP_COST_STEP;
            can = cost > 0 && g->coins >= cost;
            gfx_round_gradient(fb, APP_UPDATE_X, APP_UPDATE_Y, APP_UPDATE_W, APP_UPDATE_H, 8,
                               can ? PIX15(11, 28, 26) : PIX15(15, 17, 24),
                               can ? PIX15(3, 17, 20) : PIX15(9, 10, 16),
                               can ? C_MINT_HI : PIX15(5, 6, 10));
            gfx_text_center(fb, APP_UPDATE_X + APP_UPDATE_W / 2, APP_UPDATE_Y + 5, "업데이트", can ? C_TXT : C_TXT_DIM, 1);
            if (cost <= 0) {
                gfx_text_center(fb, APP_UPDATE_X + APP_UPDATE_W / 2, APP_UPDATE_Y + 15, "최고!", C_GOLD_HI, 1);
            } else {
                str_copy(buf, "");
                str_cat_int(buf, cost);
                str_cat(buf, "c");
                gfx_text_center(fb, APP_UPDATE_X + APP_UPDATE_W / 2, APP_UPDATE_Y + 15, buf,
                                g->coins >= cost ? C_GOLD_HI : C_WARN, 1);
            }
        }
        return;
    }

    /* SAVE / CLOSE / RESET buttons */
    gfx_round_gradient(fb, ST_SAVE_X, ST_SAVE_Y, ST_SAVE_W, ST_SAVE_H, 8,
                       PIX15(10, 26, 23), PIX15(3, 18, 17), PIX15(1, 10, 10));
    gfx_text_center(fb, ST_SAVE_X + ST_SAVE_W / 2, ST_SAVE_Y + 7, "저장", C_TXT, 2);

    gfx_round_gradient(fb, ST_CLOSE_X, ST_CLOSE_Y, ST_CLOSE_W, ST_CLOSE_H, 8,
                       PIX15(19, 20, 27), PIX15(12, 14, 22), PIX15(5, 6, 10));
    gfx_text_center(fb, ST_CLOSE_X + ST_CLOSE_W / 2, ST_CLOSE_Y + 7, "닫기", C_TXT, 2);

    if (g->stats_confirm > 0 && ((g->frame / 12) & 1)) {
        gfx_round_gradient(fb, ST_RESET_X, ST_RESET_Y, ST_RESET_W, ST_RESET_H, 8,
                           PIX15(31, 12, 12), PIX15(24, 5, 5), PIX15(31, 24, 24));
        gfx_text_center(fb, ST_RESET_X + ST_RESET_W / 2, ST_RESET_Y + 7, "정말?", C_WHITE, 2);
    } else if (g->stats_confirm > 0) {
        gfx_round_gradient(fb, ST_RESET_X, ST_RESET_Y, ST_RESET_W, ST_RESET_H, 8,
                           PIX15(18, 5, 7), PIX15(11, 2, 4), PIX15(28, 10, 12));
        gfx_text_center(fb, ST_RESET_X + ST_RESET_W / 2, ST_RESET_Y + 7, "정말?", PIX15(31, 22, 22), 2);
    } else {
        gfx_round_gradient(fb, ST_RESET_X, ST_RESET_Y, ST_RESET_W, ST_RESET_H, 8,
                           PIX15(16, 5, 7), PIX15(9, 2, 4), PIX15(24, 8, 10));
        gfx_text_center(fb, ST_RESET_X + ST_RESET_W / 2, ST_RESET_Y + 7, "알리셋", PIX15(31, 20, 20), 2);
    }
}

/* ------------------------------------------------------------ SHOP panel */

static void draw_furn_icon(uint16_t *fb, int idx, int cx, int cy)
{
    if (idx == FURN_BED) {
        gfx_fill_round_rect(fb, cx - 12, cy + 2, 24, 8, 2, C_FURN_WOOD);
        gfx_fill_round_rect(fb, cx - 12, cy - 5, 4, 15, 1, C_FURN_DK);
        gfx_fill_round_rect(fb, cx - 8, cy - 1, 20, 6, 2, C_FURN_BLANK);
        gfx_fill_round_rect(fb, cx - 5, cy - 2, 6, 4, 1, C_WHITE);
        gfx_fill_round_rect(fb, cx + 1, cy, 11, 4, 1, C_FURN_BLANK2);
    } else if (idx == FURN_TV) {
        gfx_fill_round_rect(fb, cx - 11, cy - 8, 22, 16, 3, C_FURN_DK);
        gfx_fill_round_rect(fb, cx - 8, cy - 5, 12, 9, 2, C_FURN_SCR);
        gfx_hline(fb, cx - 6, cx + 1, cy - 2, PIX15(20, 31, 28));
        gfx_fill_circle(fb, cx + 7, cy - 3, 1, C_GOLD);
        gfx_line(fb, cx - 4, cy - 8, cx - 8, cy - 12, C_FURN_TVHI);
        gfx_line(fb, cx + 2, cy - 8, cx + 6, cy - 12, C_FURN_TVHI);
    } else if (idx == FURN_PLANT) {
        gfx_fill_round_rect(fb, cx - 6, cy + 2, 12, 9, 2, C_FURN_POT);
        gfx_fill_rect(fb, cx - 8, cy + 1, 16, 3, C_FURN_POTHI);
        gfx_fill_ellipse(fb, cx, cy - 4, 4, 7, C_TREE);
        gfx_fill_ellipse(fb, cx - 6, cy - 1, 5, 3, C_TREE_HI);
        gfx_fill_ellipse(fb, cx + 6, cy - 2, 5, 3, C_LEAF);
        gfx_pixel(fb, cx, cy - 11, C_MINT_HI);
    } else if (idx == FURN_CONSOLE) {
        gfx_fill_round_rect(fb, cx - 12, cy - 5, 24, 9, 2, C_FURN_CON);
        gfx_fill_rect(fb, cx - 9, cy - 3, 6, 2, C_CYBER_PINK);
        gfx_fill_circle(fb, cx + 8, cy - 1, 1, C_MINT);
        gfx_fill_round_rect(fb, cx - 15, cy + 5, 11, 5, 2, C_FURN_CONDK);
        gfx_fill_round_rect(fb, cx + 4, cy + 5, 11, 5, 2, C_FURN_CONDK);
        gfx_fill_circle(fb, cx - 10, cy + 7, 1, C_MINT_HI);
        gfx_fill_circle(fb, cx + 10, cy + 7, 1, C_CYBER_PINK);
    } else if (idx == FURN_AQUARIUM) {
        gfx_fill_round_rect(fb, cx - 12, cy - 8, 24, 17, 2, C_HELM_DK);
        gfx_fill_round_rect(fb, cx - 10, cy - 6, 20, 13, 1, C_FURN_WATER);
        gfx_fill_ellipse(fb, cx - 2, cy - 1, 4, 2, C_FURN_FISH);
        gfx_pixel(fb, cx - 4, cy - 2, C_PET_EYE);
        gfx_fill_rect(fb, cx - 10, cy + 5, 20, 2, C_GOLD_DK);
        gfx_vline(fb, cx + 6, cy - 2, cy + 5, C_TREE_HI);
        gfx_pixel(fb, cx + 3, cy - 4, C_WHITE);
    } else {
        gfx_fill_round_rect(fb, cx - 13, cy - 7, 26, 14, 3, C_NEON_BOARD);
        gfx_round_rect_line(fb, cx - 13, cy - 7, 26, 14, 3, C_WIZ_BODY);
        gfx_text_center(fb, cx, cy - 3, "420", C_NEON_CYAN, 1);
        gfx_hline(fb, cx - 9, cx + 9, cy + 4, C_NEON_PINK);
    }
}

static void draw_shop_icon(uint16_t *fb, int tab, int idx, int cx, int cy)
{
    if (tab == SHOP_TAB_ACC) {
        int acc = shop_acc_ids[idx];
        if (acc == ACC_NONE) {
            fill_star(fb, cx, cy, 7, C_GOLD);
            fill_star(fb, cx, cy, 4, C_GOLD_HI);
            draw_sparkle(fb, cx + 8, cy - 8, 2, C_WHITE);
        } else if (acc == ACC_CROWN) {
            gfx_fill_round_rect(fb, cx - 9, cy + 1, 18, 5, 2, C_CROWN_BODY);
            tri_up_fill(fb, cx - 6, cy + 2, 3, 6, C_CROWN_BODY);
            tri_up_fill(fb, cx, cy + 2, 4, 8, C_GOLD);
            tri_up_fill(fb, cx + 6, cy + 2, 3, 6, C_CROWN_BODY);
            gfx_fill_circle(fb, cx, cy + 3, 1, C_JEWEL_R);
            gfx_pixel(fb, cx - 6, cy - 3, C_GOLD_HI);
            gfx_pixel(fb, cx, cy - 5, C_GOLD_HI);
            gfx_pixel(fb, cx + 6, cy - 3, C_GOLD_HI);
        } else if (acc == ACC_SHADES) {
            gfx_fill_round_rect(fb, cx - 10, cy - 4, 9, 8, 3, C_SHADE_FRAME);
            gfx_fill_round_rect(fb, cx + 1, cy - 4, 9, 8, 3, C_SHADE_FRAME);
            gfx_fill_rect(fb, cx - 7, cy - 2, 5, 4, C_SHADE_LENS);
            gfx_fill_rect(fb, cx + 2, cy - 2, 5, 4, C_SHADE_LENS);
            gfx_line(fb, cx - 6, cy + 1, cx - 3, cy - 2, C_SHADE_GLINT);
            gfx_line(fb, cx + 3, cy + 1, cx + 6, cy - 2, C_SHADE_GLINT);
            gfx_fill_rect(fb, cx - 2, cy - 3, 4, 2, C_SHADE_FRAME);
        } else if (acc == ACC_HEADPHONES) {
            gfx_circle(fb, cx, cy + 2, 8, C_PHONE_LINE);
            gfx_circle(fb, cx, cy + 2, 7, C_PHONE_BODY);
            gfx_fill_round_rect(fb, cx - 11, cy, 5, 10, 2, C_PHONE_LINE);
            gfx_fill_round_rect(fb, cx + 6, cy, 5, 10, 2, C_PHONE_LINE);
            gfx_fill_round_rect(fb, cx - 10, cy + 1, 3, 8, 1, C_PHONE_HI);
            gfx_fill_round_rect(fb, cx + 7, cy + 1, 3, 8, 1, C_PHONE_HI);
        } else if (acc == ACC_SANTA) {
            gfx_fill_round_rect(fb, cx - 10, cy - 1, 20, 5, 2, C_WHITE);
            tri_up_fill(fb, cx, cy, 8, 9, C_GIFT);
            gfx_hline(fb, cx - 8, cx + 8, cy, PIX15(20, 2, 4));
            gfx_fill_circle(fb, cx + 6, cy - 8, 3, C_WHITE);
            gfx_pixel(fb, cx + 5, cy - 9, PIX15(23, 24, 28));
        } else if (acc == ACC_CATEARS) {
            tri_up_fill(fb, cx - 7, cy + 4, 5, 10, C_PET_LINE);
            tri_up_fill(fb, cx + 7, cy + 4, 5, 10, C_PET_LINE);
            tri_up_fill(fb, cx - 7, cy + 3, 3, 7, C_CAT_FUR);
            tri_up_fill(fb, cx + 7, cy + 3, 3, 7, C_CAT_FUR);
            gfx_hline(fb, cx - 8, cx - 6, cy + 2, C_CAT_IN);
            gfx_hline(fb, cx + 6, cx + 8, cy + 2, C_CAT_IN);
        } else if (acc == ACC_WIZHAT) {
            tri_up_fill(fb, cx + 2, cy + 4, 7, 15, C_WIZ_LO);
            tri_up_fill(fb, cx + 1, cy + 3, 5, 12, C_WIZ_BODY);
            gfx_fill_ellipse(fb, cx + 1, cy + 4, 12, 3, C_WIZ_LO);
            gfx_fill_rect(fb, cx - 8, cy + 1, 17, 3, C_GOLD);
            gfx_fill_rect(fb, cx - 1, cy + 1, 3, 3, C_GOLD_HI);
            draw_sparkle(fb, cx + 5, cy - 7, 2, C_GOLD_HI);
        } else if (acc == ACC_RIBBON) {
            gfx_fill_ellipse(fb, cx - 6, cy, 6, 5, C_RIBBON_LO);
            gfx_fill_ellipse(fb, cx + 6, cy, 6, 5, C_RIBBON_LO);
            gfx_fill_ellipse(fb, cx - 6, cy, 4, 3, C_RIBBON_B);
            gfx_fill_ellipse(fb, cx + 6, cy, 4, 3, C_RIBBON_B);
            gfx_fill_circle(fb, cx, cy, 3, C_RIBBON_LO);
            gfx_fill_circle(fb, cx, cy, 2, C_RIBBON_HI);
            gfx_line(fb, cx, cy + 2, cx - 4, cy + 8, C_RIBBON_LO);
            gfx_line(fb, cx, cy + 2, cx + 4, cy + 8, C_RIBBON_LO);
        } else if (acc == ACC_SPACEHELM) {
            gfx_circle(fb, cx, cy, 10, C_HELM_TINT);
            gfx_circle(fb, cx, cy, 9, C_HELM_TINT);
            gfx_circle(fb, cx, cy, 7, C_HELM_DK);
            gfx_line(fb, cx - 5, cy - 5, cx - 2, cy - 8, C_HELM_WHITE);
            gfx_vline(fb, cx + 8, cy - 14, cy - 10, C_HELM_TINT);
            gfx_fill_circle(fb, cx + 8, cy - 15, 2, C_NEON_PINK);
        } else if (acc == ACC_CHEFHAT) {
            gfx_fill_round_rect(fb, cx - 7, cy + 1, 14, 7, 2, C_WHITE);
            gfx_fill_circle(fb, cx - 5, cy - 3, 5, PIX15(20, 21, 26));
            gfx_fill_circle(fb, cx + 5, cy - 3, 5, PIX15(20, 21, 26));
            gfx_fill_circle(fb, cx, cy - 6, 6, PIX15(20, 21, 26));
            gfx_fill_circle(fb, cx - 5, cy - 4, 4, C_WHITE);
            gfx_fill_circle(fb, cx + 5, cy - 4, 4, C_WHITE);
            gfx_fill_circle(fb, cx, cy - 7, 5, C_WHITE);
            gfx_hline(fb, cx - 5, cx + 4, cy + 5, PIX15(21, 22, 27));
        } else {
            int i;
            for (i = -10; i <= 10; i++) {
                int yy = cy - 2 - (100 - i * i) / 14;
                gfx_fill_rect(fb, cx + i, yy, 1, 2, C_HALO);
                gfx_pixel(fb, cx + i, yy, C_HALO_HI);
            }
            draw_sparkle(fb, cx - 12, cy, 2, C_HALO_HI);
            draw_sparkle(fb, cx + 12, cy, 2, C_HALO_HI);
        }
    } else if (tab == SHOP_TAB_THEME) {
        const RoomPal *p = &room_pals[idx];
        gfx_fill_round_rect(fb, cx - 11, cy - 10, 22, 20, 4, p->wall_top);
        gfx_fill_rect(fb, cx - 10, cy, 20, 8, p->floor_lt);
        gfx_fill_ellipse(fb, cx, cy + 5, 8, 3, p->rug);
        gfx_fill_ellipse(fb, cx, cy + 2, 6, 2, p->cushion);
        gfx_fill_circle(fb, cx + 8, cy - 6, 2, p->bag_hi);
        gfx_round_rect_line(fb, cx - 11, cy - 10, 22, 20, 4, PIX15(26, 26, 30));
    } else if (tab == SHOP_TAB_FURN) {
        draw_furn_icon(fb, idx, cx, cy);
    } else {
        draw_snack(fb, cx, cy + 3, idx == 0 ? 1 : 2);
        if (idx == 1) gfx_text_center(fb, cx, cy - 10, "420", C_GOLD_HI, 1);
    }
}

static void shop_action_text(const Game *g, char *buf)
{
    int tab = g->shop_tab, idx = g->shop_sel;
    int price = game_shop_price(tab, idx);
    if (tab == SHOP_TAB_ACC) {
        int acc = shop_acc_ids[idx];
        if (acc == ACC_NONE) str_copy(buf, g->wear_accessory == 0 ? "착용 중" : "기본 착용");
        else if (!(g->acc_unlocked & (1u << acc))) { str_copy(buf, "구매 "); str_cat_int(buf, price); }
        else str_copy(buf, g->wear_accessory == acc ? "착용 중" : "착용");
    } else if (tab == SHOP_TAB_THEME) {
        if (!(g->theme_unlocked & (1u << idx))) { str_copy(buf, "구매 "); str_cat_int(buf, price); }
        else str_copy(buf, g->theme == idx ? "사용 중" : "사용");
    } else if (tab == SHOP_TAB_FURN) {
        if (!(g->furn_unlocked & (1u << idx))) { str_copy(buf, "구매 "); str_cat_int(buf, price); }
        else str_copy(buf, (g->furn_placed & (1u << idx)) ? "치우기" : "배치");
    } else {
        str_copy(buf, "먹이기 ");
        str_cat_int(buf, price);
        str_cat(buf, "c");
    }
}

static void draw_shop_panel(const Game *g, uint16_t *fb)
{
    char buf[SBUF_CAP];
    int i, x, y, w, h;
    int page = 0, pages = 1;

    gfx_round_rect(fb, 3, 23, 250, 166, 9, C_PANEL, C_MINT);
    gfx_round_rect_line(fb, 4, 24, 248, 164, 8, C_MINT_DK);
    gfx_fill_round_rect(fb, 5, 25, 246, 20, 6, PIX15(2, 5, 6));
    gfx_text(fb, 8, 31, "트래버 상점", C_GOLD_HI, 2);
    draw_coin_icon(fb, 153, 28);
    fmt_int(buf, g->coins);
    gfx_text_right(fb, 191, 31, buf, C_GOLD_HI, 1);
    gfx_round_rect(fb, SHOP_CLOSE_X, SHOP_CLOSE_Y, SHOP_CLOSE_W, SHOP_CLOSE_H, 4,
                   PIX15(12, 14, 22), PIX15(7, 8, 14));
    gfx_text_center(fb, SHOP_CLOSE_X + SHOP_CLOSE_W / 2, SHOP_CLOSE_Y + 5, "닫기", C_TXT, 1);

    /* category tabs: 꾸미기 / 방 테마 / 가구 / 간식 */
    {
        static const char *const tab_names[SHOP_TAB_COUNT] = { "꾸미기", "방 테마", "가구", "간식" };
        for (i = 0; i < SHOP_TAB_COUNT; i++) {
            int tx = SHOP_TAB_X + i * (SHOP_TAB_W + SHOP_TAB_GAP);
            int sel = (g->shop_tab == i);
            uint16_t top = sel ? C_GOLD_HI : PIX15(17, 19, 27);
            uint16_t bot = sel ? C_GOLD : PIX15(10, 12, 20);
            uint16_t brd = sel ? C_GOLD_LINE : PIX15(5, 6, 11);
            gfx_round_gradient(fb, tx, SHOP_TAB_Y, SHOP_TAB_W, SHOP_TAB_H, 6, top, bot, brd);
            gfx_text_center(fb, tx + SHOP_TAB_W / 2, SHOP_TAB_Y + 5, tab_names[i],
                            sel ? PIX15(4, 2, 0) : C_TXT, 1);
        }
    }

    if (g->shop_tab == SHOP_TAB_ACC) {
        pages = (ACC_COUNT + SHOP_ACC_PAGE - 1) / SHOP_ACC_PAGE;
        page = g->shop_sel / SHOP_ACC_PAGE;
        if (page >= pages) page = pages - 1;
        for (i = 0; i < SHOP_ACC_PAGE; i++) {
            int idx = page * SHOP_ACC_PAGE + i;
            int col = i & 1, row = i >> 1;
            int acc, owned, wearing, sel;
            if (idx >= ACC_COUNT) break;
            acc = shop_acc_ids[idx];
            owned = (acc == ACC_NONE) || (g->acc_unlocked & (1u << acc)) != 0;
            wearing = (acc == ACC_NONE) ? (g->wear_accessory == 0) : (g->wear_accessory == acc);
            sel = (idx == g->shop_sel);
            x = SHOP_CARD_X0 + col * (SHOP_CARD_CW + SHOP_CARD_GAP);
            y = 68 + row * 29; w = SHOP_CARD_CW; h = 26;
            if (sel) gfx_round_rect_line(fb, x - 2, y - 2, w + 4, h + 4, 8, C_WHITE);
            gfx_round_gradient(fb, x, y, w, h, 7,
                               sel ? PIX15(13, 25, 24) : (owned ? PIX15(16, 18, 26) : PIX15(10, 11, 18)),
                               sel ? PIX15(5, 16, 18) : PIX15(7, 8, 14),
                               sel ? C_MINT : (wearing ? C_GOLD : PIX15(5, 6, 11)));
            draw_shop_icon(fb, SHOP_TAB_ACC, idx, x + 14, y + 13);
            gfx_text(fb, x + 28, y + 4, shop_acc_names[idx], C_TXT, 1);
            if (wearing) gfx_text(fb, x + 28, y + 16, "착용 중", C_TXT_MINT, 1);
            else if (owned) gfx_text(fb, x + 28, y + 16, "착용", C_TXT, 1);
            else {
                str_copy(buf, "구매 ");
                str_cat_int(buf, game_shop_price(SHOP_TAB_ACC, idx));
                gfx_text(fb, x + 28, y + 16, buf, C_GOLD_HI, 1);
            }
            if (wearing) gfx_fill_circle(fb, x + w - 10, y + 9, 5, C_GOLD);
        }
    } else if (g->shop_tab == SHOP_TAB_THEME) {
        for (i = 0; i < 4; i++) {
            int col = i & 1, row = i >> 1;
            int owned = (g->theme_unlocked & (1u << i)) != 0;
            int active = (g->theme == i);
            int sel = (i == g->shop_sel);
            x = SHOP_CARD_X0 + col * (SHOP_CARD_CW + SHOP_CARD_GAP);
            y = 68 + row * 43; w = SHOP_CARD_CW; h = 39;
            if (sel) gfx_round_rect_line(fb, x - 2, y - 2, w + 4, h + 4, 8, C_WHITE);
            gfx_round_gradient(fb, x, y, w, h, 7,
                               sel ? PIX15(13, 25, 24) : (owned ? PIX15(16, 18, 26) : PIX15(10, 11, 18)),
                               sel ? PIX15(5, 16, 18) : PIX15(7, 8, 14),
                               sel ? C_MINT : (active ? C_GOLD : PIX15(5, 6, 11)));
            draw_shop_icon(fb, SHOP_TAB_THEME, i, x + 20, y + 19);
            gfx_text(fb, x + 40, y + 7, shop_theme_names[i], C_TXT, 1);
            if (active) gfx_text(fb, x + 40, y + 21, "사용 중", C_TXT_MINT, 1);
            else if (owned) gfx_text(fb, x + 40, y + 21, "사용", C_TXT, 1);
            else {
                str_copy(buf, "구매 ");
                str_cat_int(buf, game_shop_price(SHOP_TAB_THEME, i));
                gfx_text(fb, x + 40, y + 21, buf, C_GOLD_HI, 1);
            }
            if (active) gfx_fill_circle(fb, x + w - 10, y + 9, 4, C_GOLD);
        }
    } else if (g->shop_tab == SHOP_TAB_FURN) {
        for (i = 0; i < FURN_COUNT; i++) {
            int col = i & 1, row = i >> 1;
            int owned = (g->furn_unlocked & (1u << i)) != 0;
            int placed = (g->furn_placed & (1u << i)) != 0;
            int sel = (i == g->shop_sel);
            x = SHOP_CARD_X0 + col * (SHOP_CARD_CW + SHOP_CARD_GAP);
            y = 68 + row * 29; w = SHOP_CARD_CW; h = 26;
            if (sel) gfx_round_rect_line(fb, x - 2, y - 2, w + 4, h + 4, 8, C_WHITE);
            gfx_round_gradient(fb, x, y, w, h, 7,
                               sel ? PIX15(15, 22, 25) : (owned ? PIX15(16, 18, 26) : PIX15(10, 11, 18)),
                               sel ? PIX15(7, 13, 18) : PIX15(7, 8, 14),
                               sel ? C_MINT : (placed ? C_GOLD : PIX15(5, 6, 11)));
            draw_shop_icon(fb, SHOP_TAB_FURN, i, x + 14, y + 13);
            gfx_text(fb, x + 28, y + 4, shop_furn_names[i], C_TXT, 1);
            if (placed) gfx_text(fb, x + 28, y + 16, "배치 중", C_TXT_MINT, 1);
            else if (owned) gfx_text(fb, x + 28, y + 16, "배치", C_TXT, 1);
            else {
                str_copy(buf, "구매 ");
                str_cat_int(buf, game_shop_price(SHOP_TAB_FURN, i));
                gfx_text(fb, x + 28, y + 16, buf, C_GOLD_HI, 1);
            }
            if (placed) gfx_fill_circle(fb, x + w - 10, y + 9, 4, C_GOLD);
        }
    } else {
        for (i = 0; i < 2; i++) {
            int sel = (i == g->shop_sel);
            x = 8; y = 68 + i * 43; w = 238; h = 39;
            if (sel) gfx_round_rect_line(fb, x - 2, y - 2, w + 4, h + 4, 8, C_WHITE);
            gfx_round_gradient(fb, x, y, w, h, 7,
                               sel ? PIX15(15, 22, 25) : PIX15(16, 18, 26),
                               sel ? PIX15(7, 13, 18) : PIX15(7, 8, 14),
                               sel ? C_MINT : PIX15(5, 6, 11));
            draw_shop_icon(fb, SHOP_TAB_TREAT, i, x + 22, y + 20);
            gfx_text(fb, x + 46, y + 6, shop_treat_names[i], C_TXT, 1);
            gfx_text(fb, x + 46, y + 17,
                     i == 0 ? "밥 +35  행복 +15" : "밥 +42 행복 +20 경험치 +15",
                     i == 0 ? C_TXT_MINT : C_GOLD_HI, 1);
            str_copy(buf, i == 0 ? "탭해서 먹이기 - " : "420 클럽 +1 - ");
            str_cat_int(buf, game_shop_price(SHOP_TAB_TREAT, i));
            str_cat(buf, "c");
            gfx_text(fb, x + 46, y + 28, buf, C_TXT_DIM, 1);
        }
    }

    /* footer: paging for the 2-page costume tab, contextual action + message */
    if (g->shop_tab == SHOP_TAB_ACC && pages > 1) {
        int can_prev = page > 0, can_next = page < pages - 1;
        gfx_round_rect(fb, SHOP_PREV_X, SHOP_PREV_Y, SHOP_PREV_W, SHOP_PREV_H, 4,
                       can_prev ? PIX15(16, 26, 26) : PIX15(8, 10, 16),
                       can_prev ? C_MINT : PIX15(4, 5, 10));
        gfx_text_center(fb, SHOP_PREV_X + SHOP_PREV_W / 2, SHOP_PREV_Y + 5, "이전",
                        can_prev ? C_TXT : C_TXT_DIM, 1);
        gfx_round_rect(fb, SHOP_NEXT_X, SHOP_NEXT_Y, SHOP_NEXT_W, SHOP_NEXT_H, 4,
                       can_next ? PIX15(16, 26, 26) : PIX15(8, 10, 16),
                       can_next ? C_MINT : PIX15(4, 5, 10));
        gfx_text_center(fb, SHOP_NEXT_X + SHOP_NEXT_W / 2, SHOP_NEXT_Y + 5, "다음",
                        can_next ? C_TXT : C_TXT_DIM, 1);
        str_copy(buf, "");
        str_cat_int(buf, page + 1);
        str_cat(buf, "/");
        str_cat_int(buf, pages);
        gfx_text_center(fb, (SHOP_PREV_X + SHOP_PREV_W + SHOP_NEXT_X) / 2, SHOP_PREV_Y + 5,
                        buf, C_GOLD_HI, 1);
        if (g->shop_msg_t > 0 && g->shop_msg[0]) gfx_text(fb, 8, 155, g->shop_msg, C_GOLD_HI, 1);
        else gfx_text(fb, 8, 155, "X/Y: 쪽 넘기기", C_TXT_DIM, 1);
    } else if (g->shop_msg_t > 0 && g->shop_msg[0]) {
        gfx_text(fb, 8, 158, g->shop_msg, C_GOLD_HI, 1);
        gfx_text(fb, 8, 172, "A: 사용  B: 뒤로", C_TXT_DIM, 1);
    } else {
        gfx_text(fb, 8, 158, "카드를 눌러", C_TXT_DIM, 1);
        gfx_text(fb, 8, 172, "L/R: 탭  B: 뒤로", C_TXT_DIM, 1);
    }
    shop_action_text(g, buf);
    gfx_round_gradient(fb, SHOP_ACT_X, SHOP_ACT_Y, SHOP_ACT_W, SHOP_ACT_H, 9,
                       C_MINT_HI, C_MINT, C_MINT_DK);
    gfx_text_center(fb, SHOP_ACT_X + SHOP_ACT_W / 2, SHOP_ACT_Y + 7, buf, C_TXT_DARK, 2);
}

/* ------------------------------------------------------------ PLAY picker */

static void draw_picker_icon(const Game *g, uint16_t *fb, int mode, int cx, int cy)
{
    if (mode == MG_MODE_CATCH) {
        draw_heart(fb, cx - 12, cy, 5, PIX15(31, 9, 16), PIX15(31, 25, 27));
        fill_star(fb, cx + 10, cy, 8, C_GOLD);
        fill_star(fb, cx + 10, cy, 4, C_GOLD_HI);
        draw_sparkle(fb, cx + 21, cy - 8, 2, C_WHITE);
    } else if (mode == MG_MODE_JUMP) {
        pet_draw(fb, cx, cy + 10, 26, 18, EYE_HAPPY, MOUTH_OPEN, ACC_NONE, SECRET_NONE, 1, 1);
        gfx_line(fb, cx + 20, cy + 4, cx + 25, cy - 3, C_GOLD_HI);
        gfx_line(fb, cx + 25, cy - 3, cx + 19, cy - 5, C_GOLD_HI);
        gfx_line(fb, cx + 25, cy - 3, cx + 27, cy + 2, C_GOLD_HI);
    } else if (mode == MG_MODE_MEMORY) {
        static const uint16_t cc[4] = { PIX15(31, 10, 18), C_GOLD, C_NEON_CYAN, C_MINT };
        int i;
        for (i = 0; i < 4; i++) {
            int x = cx - 19 + (i & 1) * 20;
            int y = cy - 14 + (i >> 1) * 15;
            gfx_fill_round_rect(fb, x, y, 17, 12, 3, PIX15(20, 22, 32));
            gfx_round_rect_line(fb, x, y, 17, 12, 3, i == 3 ? C_GOLD_HI : C_MINT);
            gfx_fill_circle(fb, x + 8, y + 6, 3, cc[i]);
        }
    } else if (mode == MG_MODE_RHYTHM) {
        gfx_fill_round_rect(fb, cx - 7, cy - 16, 14, 10, 4, C_MINT_HI);
        gfx_fill_round_rect(fb, cx - 7, cy - 3, 14, 10, 4, C_GOLD);
        gfx_round_rect_line(fb, cx - 12, cy + 10, 24, 4, 2, C_WHITE);
        gfx_hline(fb, cx - 9, cx + 8, cy + 12, C_MINT);
        draw_sparkle(fb, cx + 13, cy - 12, 2, C_GOLD_HI);
    } else {
        /* rock / paper / scissors icons */
        gfx_fill_circle(fb, cx - 15, cy, 7, C_FURN_CONDK);
        gfx_fill_circle(fb, cx - 15, cy, 5, PIX15(31, 20, 12));
        gfx_fill_round_rect(fb, cx - 5, cy - 7, 12, 14, 3, C_WHITE);
        gfx_hline(fb, cx - 2, cx + 4, cy - 2, PIX15(23, 24, 28));
        gfx_hline(fb, cx - 2, cx + 4, cy + 2, PIX15(23, 24, 28));
        gfx_line(fb, cx + 10, cy + 6, cx + 16, cy - 6, C_MINT_HI);
        gfx_line(fb, cx + 16, cy - 6, cx + 21, cy + 4, C_MINT_HI);
        gfx_fill_circle(fb, cx + 12, cy + 8, 2, C_FURN_CONDK);
        gfx_fill_circle(fb, cx + 20, cy + 6, 2, C_FURN_CONDK);
    }
    (void)g;
}

static void draw_play_picker(const Game *g, uint16_t *fb)
{
    int i;
    static const char *const mg_names[MG_MODE_COUNT] = { "캐치!", "점프!", "기억력!", "리듬 탭!", "가위바위보!" };
    static const uint16_t card_top[MG_MODE_COUNT] = {
        PIX15(30, 15, 27), PIX15(10, 27, 27), PIX15(14, 18, 31), PIX15(31, 22, 8), PIX15(9, 29, 22)
    };
    static const uint16_t card_bot[MG_MODE_COUNT] = {
        PIX15(21, 7, 18), PIX15(3, 16, 20), PIX15(6, 9, 22), PIX15(24, 11, 4), PIX15(3, 18, 14)
    };
    gfx_round_rect(fb, 4, 38, 248, 150, 12, C_PANEL, C_MINT);
    gfx_round_rect_line(fb, 5, 39, 246, 148, 11, C_MINT_DK);
    gfx_text_center(fb, 128, 47, "미니게임 고르기!", C_TXT_MINT, 2);

    for (i = 0; i < MG_MODE_COUNT; i++) {
        int col = i % 3, row = i / 3;
        int x = PP_X0 + col * (PP_CARD_W + PP_GAP_X);
        int y = PP_Y0 + row * (PP_CARD_H + PP_GAP_Y);
        int sel = (g->play_pick == i);
        if (sel) {
            gfx_round_rect_line(fb, x - 3, y - 3, PP_CARD_W + 6, PP_CARD_H + 6, 10, C_WHITE);
            gfx_round_rect_line(fb, x - 2, y - 2, PP_CARD_W + 4, PP_CARD_H + 4, 9, C_MINT_HI);
        }
        gfx_round_gradient(fb, x, y, PP_CARD_W, PP_CARD_H, 8, card_top[i], card_bot[i],
                           sel ? C_MINT : PIX15(5, 6, 11));
        draw_picker_icon(g, fb, i, x + PP_CARD_W / 2, y + 17);
        gfx_text_center_shadow(fb, x + PP_CARD_W / 2, y + 31, mg_names[i], C_TXT,
                               PIX15(3, 3, 7), 1);
    }

    gfx_round_gradient(fb, PP_CANCEL_X, PP_CANCEL_Y, PP_CANCEL_W, PP_CANCEL_H, 7,
                       PIX15(19, 20, 27), PIX15(11, 13, 21), PIX15(5, 6, 10));
    gfx_text_center(fb, PP_CANCEL_X + PP_CANCEL_W / 2, PP_CANCEL_Y + 5, "취소 (B)", C_TXT, 1);
}

/* ============================================================ v1.3.0 name-a-product menu */

static void draw_name_menu(const Game *g, uint16_t *fb)
{
    char buf[SBUF_CAP];
    int row, col, i;
    int owner = (g->name_mode == NAME_MODE_OWNER);
    const char *const *presets = owner ? owner_presets : name_presets;
    static const char *const krows[3] = { "ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123" };

    gfx_round_rect(fb, 3, 3, 250, 186, 10, C_PANEL, C_MINT);
    gfx_round_rect_line(fb, 4, 4, 248, 184, 9, C_MINT_DK);
    gfx_text_center(fb, 128, 10, owner ? "주인 이름을 지어 줘!" : "이름 지어 줘!", C_TXT_MINT, 2);

    /* current name box */
    gfx_round_rect(fb, NAME_BOX_X, NAME_BOX_Y, NAME_BOX_W, NAME_BOX_H, 6, PIX15(2, 4, 7), C_MINT);
    if (g->name_cur[0]) gfx_text_center_shadow(fb, 122, NAME_BOX_Y + 6, g->name_cur, C_GOLD_HI, C_GOLD_LINE, 2);
    else gfx_text_center(fb, 120, NAME_BOX_Y + 6, owner ? "앗... 당신은 이름이 뭐였죠?" : "이름을 지어 줘!", C_TXT_DIM, 1);
    str_copy(buf, "");
    str_cat_int(buf, g->name_len);
    str_cat(buf, "/5");
    gfx_text_right(fb, 243, NAME_BOX_Y + 7, buf, C_TXT_DIM, 1);

    /* preset buttons */
    for (i = 0; i < NAME_PRESET_COUNT; i++) {
        int x = NAME_PRESET_X0 + i * (NAME_PRESET_W + NAME_PRESET_GAP);
        int sel = (g->name_focus == i);
        if (sel) gfx_round_rect_line(fb, x - 2, NAME_PRESET_Y - 2, NAME_PRESET_W + 4, NAME_PRESET_H + 4, 7, C_WHITE);
        gfx_round_gradient(fb, x, NAME_PRESET_Y, NAME_PRESET_W, NAME_PRESET_H, 5,
                           sel ? PIX15(11, 28, 26) : PIX15(16, 18, 26),
                           sel ? PIX15(3, 17, 20) : PIX15(8, 9, 15),
                           sel ? C_MINT_HI : PIX15(5, 6, 11));
        gfx_text_center(fb, x + NAME_PRESET_W / 2, NAME_PRESET_Y + 6, presets[i],
                        sel ? C_TXT : C_TXT_MINT, 1);
    }

    /* mini keyboard: 3 rows x 10 letters/digits + row 4 (4-9, backspace, 완료) */
    for (row = 0; row < 4; row++) {
        for (col = 0; col < 10; col++) {
            int x, w, foc, sel, ky;
            int is_done = 0, is_del = 0;
            char lab[8];
            uint16_t top, bot, brd, tx;
            if (row < 3) {
                x = NAME_KEY_X0 + col * NAME_KEY_STEP;
                w = NAME_KEY_W;
                lab[0] = krows[row][col];
                lab[1] = 0;
            } else {
                if (col == 7 || col == 9) continue;   /* spanned by the wide keys */
                if (col == 6) {
                    x = NAME_KEY_X0 + 6 * NAME_KEY_STEP; w = 46;
                    str_copy(lab, "<");
                    is_del = 1;
                } else if (col == 8) {
                    x = NAME_KEY_X0 + 8 * NAME_KEY_STEP; w = 46;
                    str_copy(lab, "완료");
                    is_done = 1;
                } else {
                    x = NAME_KEY_X0 + col * NAME_KEY_STEP; w = NAME_KEY_W;
                    lab[0] = (char)('4' + col);
                    lab[1] = 0;
                }
            }
            foc = 4 + row * 10 + col;
            sel = (g->name_focus == foc) || (row == 3 && col == 7 && g->name_focus == 41) ||
                  (row == 3 && col == 9 && g->name_focus == 43);
            ky = NAME_KEY_Y0 + row * NAME_KEY_DY;
            if (is_done) {
                top = sel ? C_GOLD_HI : PIX15(11, 28, 26);
                bot = sel ? C_GOLD : PIX15(4, 17, 19);
                brd = sel ? C_WHITE : C_MINT;
                tx = sel ? PIX15(4, 2, 0) : C_GOLD_HI;
            } else if (is_del) {
                top = sel ? PIX15(31, 16, 20) : PIX15(20, 14, 20);
                bot = sel ? PIX15(23, 7, 12) : PIX15(12, 8, 14);
                brd = sel ? C_WHITE : PIX15(8, 6, 11);
                tx = C_TXT;
            } else {
                top = sel ? C_MINT_HI : PIX15(17, 19, 28);
                bot = sel ? C_MINT : PIX15(9, 11, 19);
                brd = sel ? C_WHITE : PIX15(5, 6, 11);
                tx = sel ? C_TXT_DARK : C_TXT;
            }
            if (sel) gfx_round_rect_line(fb, x - 2, ky - 2, w + 4, NAME_KEY_H + 4, 5, C_WHITE);
            gfx_round_gradient(fb, x, ky, w, NAME_KEY_H, 4, top, bot, brd);
            gfx_text_center(fb, x + w / 2, ky + 4, lab, tx, 1);
        }
    }
    gfx_text_center(fb, 128, 163, "터치 또는 방향키 + A", C_TXT_DIM, 1);
    gfx_text_center(fb, 128, 175, owner ? "X: 지우기  START: 완료  B: 나중에"
                                         : "X: 지우기  START: 완료  B: 닫기", C_TXT_DIM, 1);
}

/* v1.4.0: small blinking 수익! badge on the STATS button corner while
 * app_unclaimed > 0 (kept clear of the 선물! badge and the 6 main buttons) */
static void draw_income_badge(const Game *g, uint16_t *fb)
{
    int on = ((g->frame / 14) & 1) == 0;
    int bx = 206, by = 123, bw = 44, bh = 15;
    gfx_round_rect(fb, bx, by, bw, bh, 7, on ? C_GOLD_HI : C_GOLD, on ? C_GOLD_LINE : C_GOLD_DK);
    draw_coin_icon(fb, bx + 4, by + 4);
    gfx_text(fb, bx + 14, by + 5, "수익!", PIX15(4, 2, 0), 1);
    draw_sparkle(fb, bx + 2, by + 3, 2, C_WHITE);
}

static void render_room_bottom(Game *g, uint16_t *fb)
{
    int i;
    draw_console_bg(fb);
    if (g->show_name_menu) { draw_name_menu(g, fb); return; }
    draw_topbar(g, fb);
    draw_stat_bars(g, fb);
    for (i = 0; i < BTN_COUNT; i++) draw_button(g, fb, i);
    if (g->show_shop) draw_shop_panel(g, fb);
    else if (g->show_stats) draw_stats_panel(g, fb);
    else if (g->show_play_picker) draw_play_picker(g, fb);
    else if (g->app_unclaimed > 0) draw_income_badge(g, fb);
}

/* ============================================================ mini-game bottom */

static void render_catch_bottom(const Game *g, uint16_t *fb)
{
    char buf[SBUF_CAP];
    draw_console_bg(fb);
    gfx_round_rect_line(fb, 2, 2, 252, 188, 10, C_MINT_DK);

    if (g->mg_phase == MG_PHASE_COUNT) {
        const char *s;
        int n = (g->mg_t + 59) / 60;
        if (g->mg_t <= 55) s = "시작!";
        else if (n >= 3) s = "3";
        else if (n == 2) s = "2";
        else s = "1";
        gfx_text_center(fb, 128, 8, "하트를 잡아라!", C_TXT_MINT, 2);
        gfx_text_center(fb, 128, 28, "& 황금 420 별도 잡아!", C_GOLD_HI, 1);
        if (g->mg_t <= 55) gfx_text_center_shadow(fb, 128, 50, s, C_WHITE, C_MINT_DK, 5);
        else gfx_text_center_shadow(fb, 128, 48, s, C_WHITE, C_MINT_DK, 7);
        gfx_text_center(fb, 128, 106, "이동: 방향키 < > 또는 슬라이더 드래그!", C_TXT, 1);
        gfx_text_center(fb, 128, 120, "하트 +1   별 +3   420 +42 코인!", C_TXT_MINT, 1);
        gfx_text_center(fb, 128, 134, "비구름과 벌레를 피해!", PIX15(31, 16, 20), 1);
        gfx_text_center(fb, 128, 152, "잡으면 행복 + 코인 + XP!", C_TXT_DIM, 1);
        gfx_text_center(fb, 128, 170, "B: 방으로 돌아가기", C_TXT_DIM, 1);
        return;
    }

    if (g->mg_phase == MG_PHASE_RUN) {
        int secs = (g->mg_t + 59) / 60;
        int frac = g->mg_t * 100 / MG_RUN_FRAMES;
        int barw, fw, i, kx;

        fmt_int(buf, g->mg_score);
        gfx_text_center(fb, 128, 3, "점수", C_TXT_DIM, 1);
        gfx_text_center_shadow(fb, 128, 11, buf, C_WHITE, C_MINT_DK, 4);

        str_copy(buf, "최고 ");
        str_cat_int(buf, g->best_score);
        gfx_text(fb, 10, 4, buf, C_TXT_DIM, 1);
        if (g->mg_combo >= 2) {
            str_copy(buf, "콤보 x");
            str_cat_int(buf, g->mg_combo);
            gfx_text_right(fb, 246, 4, buf, C_GOLD_HI, 1);
        }

        str_copy(buf, "시간 ");
        str_cat_int(buf, secs);
        str_cat(buf, "초");
        gfx_text_center(fb, 128, 42, buf, C_TXT, 1);

        barw = 216;
        gfx_round_rect(fb, 20, 53, barw, 10, 5, C_BARBG, PIX15(8, 10, 18));
        fw = (barw - 4) * frac / 100;
        if (fw > 0) {
            uint16_t c = frac > 50 ? PIX15(10, 28, 14) : (frac > 25 ? C_GOLD : C_WARN);
            if (fw < 8) fw = 8;
            gfx_fill_round_rect(fb, 22, 55, fw, 6, 3, c);
        }

        /* catch counters */
        draw_heart(fb, 18, 73, 3, PIX15(31, 10, 17), PIX15(31, 26, 28));
        str_copy(buf, "x ");
        str_cat_int(buf, g->mg_hearts);
        gfx_text(fb, 28, 70, buf, C_TXT, 1);

        fill_star(fb, 74, 73, 6, C_GOLD);
        fill_star(fb, 74, 73, 3, C_GOLD_HI);
        str_copy(buf, "x ");
        str_cat_int(buf, g->mg_stars);
        gfx_text(fb, 84, 70, buf, C_TXT, 1);

        gfx_round_rect(fb, 130, 67, 24, 13, 3, C_GOLD, C_GOLD_LINE);
        gfx_text_center(fb, 142, 70, "420", PIX15(5, 2, 0), 1);
        str_copy(buf, "x ");
        str_cat_int(buf, g->mg_420);
        gfx_text(fb, 158, 70, buf, C_GOLD_HI, 1);

        str_copy(buf, "맞음 ");
        str_cat_int(buf, g->mg_hits);
        gfx_text(fb, 198, 70, buf, PIX15(31, 14, 18), 1);

        gfx_text_center(fb, 128, 86, "끌어서 트래버를 움직여!", C_TXT_MINT, 1);

        /* touch slider */
        gfx_round_rect(fb, 14, 100, 228, 52, 10, PIX15(2, 3, 6), C_MINT);
        gfx_fill_rect(fb, 26, 124, 204, 4, PIX15(5, 7, 14));
        for (i = 0; i <= 8; i++) gfx_vline(fb, 26 + i * 25, 121, 131, C_TXT_DIM);
        kx = 26 + (g->mg_pet_x - MG_PET_MINX) * 204 / (MG_PET_MAXX - MG_PET_MINX);
        gfx_round_gradient(fb, kx - 14, 106, 28, 40, 8, C_MINT_HI, C_MINT, C_MINT_DK);
        gfx_line(fb, kx - 8, 120, kx - 4, 126, C_TXT_DARK);
        gfx_line(fb, kx - 8, 132, kx - 4, 126, C_TXT_DARK);
        gfx_line(fb, kx + 8, 120, kx + 4, 126, C_TXT_DARK);
        gfx_line(fb, kx + 8, 132, kx + 4, 126, C_TXT_DARK);

        gfx_text(fb, 8, 162, "방향키 < > 로도 이동", C_TXT_DIM, 1);
        gfx_text_right(fb, 248, 162, "B: 그만두기", C_TXT_DIM, 1);
        gfx_text_center(fb, 128, 176, "20초 동안 신나게 놀자!", C_TXT_DIM, 1);
        return;
    }

    /* ---- result ---- */
    gfx_text_center(fb, 128, 6, "시간 종료!", C_TXT_MINT, 2);
    fmt_int(buf, g->mg_score);
    gfx_text_center_shadow(fb, 128, 24, buf, C_WHITE, C_MINT_DK, 4);
    if (g->mg_best_flag && ((g->frame / 12) & 1)) {
        gfx_text_right(fb, 248, 10, "신기록!", C_GOLD_HI, 1);
    } else if (g->mg_best_flag) {
        gfx_text_right(fb, 248, 10, "신기록!", C_GOLD, 1);
    }

    str_copy(buf, "하트 x");
    str_cat_int(buf, g->mg_hearts);
    str_cat(buf, "  별 x");
    str_cat_int(buf, g->mg_stars);
    str_cat(buf, "  420 x");
    str_cat_int(buf, g->mg_420);
    gfx_text_center(fb, 128, 57, buf, C_TXT, 1);

    str_copy(buf, "+");
    str_cat_int(buf, g->mg_coins);
    str_cat(buf, " 코인!");
    gfx_text_center_shadow(fb, 128, 73, buf, C_GOLD, C_GOLD_LINE, 2);

    str_copy(buf, "총 코인 ");
    str_cat_int(buf, g->coins);
    str_cat(buf, "   최고 ");
    str_cat_int(buf, g->best_score);
    gfx_text_center(fb, 128, 93, buf, C_TXT_DIM, 1);

    if (g->energy < 15) gfx_text_center(fb, 128, 107, "너무 피곤해! B로 돌아가기", C_WARN, 1);
    else gfx_text_center(fb, 128, 107, "한 판 더 할까?", C_TXT_MINT, 1);

    gfx_round_gradient(fb, MG_AGAIN_X, MG_AGAIN_Y, MG_AGAIN_W, MG_AGAIN_H, 10,
                       C_MINT_HI, C_MINT, C_MINT_DK);
    gfx_text_center(fb, MG_AGAIN_X + MG_AGAIN_W / 2, MG_AGAIN_Y + 14, "다시 (A)", C_TXT_DARK, 2);

    gfx_round_gradient(fb, MG_DONE_X, MG_DONE_Y, MG_DONE_W, MG_DONE_H, 10,
                       PIX15(19, 20, 27), PIX15(12, 14, 22), PIX15(5, 6, 10));
    gfx_text_center(fb, MG_DONE_X + MG_DONE_W / 2, MG_DONE_Y + 14, "완료 (B)", C_TXT, 2);

    gfx_text_center(fb, 128, 174, "B: 방으로 돌아가기", C_TXT_DIM, 1);
}

/* ============================================================ JUMP! bottom screen */

static void render_jump_bottom(const Game *g, uint16_t *fb)
{
    char buf[SBUF_CAP];
    draw_console_bg(fb);
    gfx_round_rect_line(fb, 2, 2, 252, 188, 10, C_MINT_DK);

    if (g->mg_phase == MG_PHASE_COUNT) {
        const char *s;
        int n = (g->mg_t + 59) / 60;
        if (g->mg_t <= 55) s = "시작!";
        else if (n >= 3) s = "3";
        else if (n == 2) s = "2";
        else s = "1";
        gfx_text_center(fb, 128, 8, "점프! 옥상 나들이", C_TXT_MINT, 2);
        gfx_text_center(fb, 128, 28, "먼지 토끼와 벌레를 뛰어넘어!", C_GOLD_HI, 1);
        if (g->mg_t <= 55) gfx_text_center_shadow(fb, 128, 52, s, C_WHITE, C_MINT_DK, 5);
        else gfx_text_center_shadow(fb, 128, 46, s, C_WHITE, C_MINT_DK, 7);
        gfx_text_center(fb, 128, 104, "점프: A / 위 / 아무 곳이나 탭!", C_TXT, 1);
        gfx_text_center(fb, 128, 121, "2단 점프 가능!", C_TXT_MINT, 1);
        gfx_text_center(fb, 128, 138, "하트, 별, 황금 420을 잡아!", C_GOLD_HI, 1);
        gfx_text_center(fb, 128, 158, "20초 동안 폴짝폴짝!", C_TXT_DIM, 1);
        gfx_text_center(fb, 128, 174, "B: 방으로 돌아가기", C_TXT_DIM, 1);
        return;
    }

    if (g->mg_phase == MG_PHASE_RUN) {
        int secs = (g->mg_t + 59) / 60;
        int frac = g->mg_t * 100 / MG_RUN_FRAMES;
        int barw, fw, i;

        fmt_int(buf, g->mg_score);
        gfx_text_center(fb, 128, 3, "점수", C_TXT_DIM, 1);
        gfx_text_center_shadow(fb, 128, 11, buf, C_WHITE, C_MINT_DK, 4);

        str_copy(buf, "최고 ");
        str_cat_int(buf, g->best_jump);
        gfx_text(fb, 10, 4, buf, C_TXT_DIM, 1);
        if (g->mg_combo >= 2) {
            str_copy(buf, "콤보 x");
            str_cat_int(buf, g->mg_combo);
            gfx_text_right(fb, 246, 4, buf, C_GOLD_HI, 1);
        }

        str_copy(buf, "시간 ");
        str_cat_int(buf, secs);
        str_cat(buf, "초");
        gfx_text_center(fb, 128, 42, buf, C_TXT, 1);
        barw = 216;
        gfx_round_rect(fb, 20, 53, barw, 10, 5, C_BARBG, PIX15(8, 10, 18));
        fw = (barw - 4) * frac / 100;
        if (fw > 0) {
            uint16_t c = frac > 50 ? PIX15(10, 28, 14) : (frac > 25 ? C_GOLD : C_WARN);
            if (fw < 8) fw = 8;
            gfx_fill_round_rect(fb, 22, 55, fw, 6, 3, c);
        }

        /* counters */
        draw_heart(fb, 18, 73, 3, PIX15(31, 10, 17), PIX15(31, 26, 28));
        str_copy(buf, "x "); str_cat_int(buf, g->mg_hearts);
        gfx_text(fb, 28, 70, buf, C_TXT, 1);
        fill_star(fb, 74, 73, 6, C_GOLD);
        fill_star(fb, 74, 73, 3, C_GOLD_HI);
        str_copy(buf, "x "); str_cat_int(buf, g->mg_stars);
        gfx_text(fb, 84, 70, buf, C_TXT, 1);
        gfx_round_rect(fb, 130, 67, 24, 13, 3, C_GOLD, C_GOLD_LINE);
        gfx_text_center(fb, 142, 70, "420", PIX15(5, 2, 0), 1);
        str_copy(buf, "x "); str_cat_int(buf, g->mg_420);
        gfx_text(fb, 158, 70, buf, C_GOLD_HI, 1);
        str_copy(buf, "맞음 "); str_cat_int(buf, g->mg_hits);
        gfx_text(fb, 198, 70, buf, PIX15(31, 14, 18), 1);

        /* big jump zone */
        gfx_round_gradient(fb, 14, 85, 228, 74, 14,
                           PIX15(11, 28, 26), PIX15(3, 17, 20), PIX15(1, 10, 12));
        gfx_text_center_shadow(fb, 128, 100, "점프!", C_WHITE, C_MINT_DK, 3);
        if (g->jump_jumps == 0 && g->jump_h8 <= 0) {
            gfx_text_center(fb, 128, 130, "탭 - A - 위", C_TXT_MINT, 2);
            gfx_text_center(fb, 128, 150, "2단 점프 준비!", C_GOLD_HI, 1);
        } else {
            gfx_text_center(fb, 128, 130, g->jump_jumps < 2 ? "탭 = 2단!" : "폴짝 폴짝!",
                            g->jump_jumps < 2 ? C_GOLD_HI : C_TXT_MINT, 2);
            gfx_text_center(fb, 128, 150, "먼지 토끼를 넘어!", C_TXT, 1);
        }
        for (i = 0; i < 2; i++) {
            uint16_t c = i < (2 - g->jump_jumps) ? C_GOLD : PIX15(12, 14, 22);
            gfx_fill_circle(fb, 112 + i * 16, 166, 4, c);
        }
        gfx_text(fb, 132, 163, "점프", C_TXT_DIM, 1);
        gfx_text(fb, 8, 178, "A / 위 / 탭 = 점프", C_TXT_DIM, 1);
        gfx_text_right(fb, 248, 178, "B: 그만두기", C_TXT_DIM, 1);
        return;
    }

    /* result */
    gfx_text_center(fb, 128, 6, "시간 종료!", C_TXT_MINT, 2);
    fmt_int(buf, g->mg_score);
    gfx_text_center_shadow(fb, 128, 24, buf, C_WHITE, C_MINT_DK, 4);
    if (g->mg_best_flag && ((g->frame / 12) & 1))
        gfx_text_right(fb, 248, 10, "신기록!", C_GOLD_HI, 1);
    else if (g->mg_best_flag)
        gfx_text_right(fb, 248, 10, "신기록!", C_GOLD, 1);

    str_copy(buf, "하트 x"); str_cat_int(buf, g->mg_hearts);
    str_cat(buf, "  별 x"); str_cat_int(buf, g->mg_stars);
    str_cat(buf, "  420 x"); str_cat_int(buf, g->mg_420);
    gfx_text_center(fb, 128, 57, buf, C_TXT, 1);

    str_copy(buf, "+"); str_cat_int(buf, g->mg_coins); str_cat(buf, " 코인!");
    gfx_text_center_shadow(fb, 128, 73, buf, C_GOLD, C_GOLD_LINE, 2);

    str_copy(buf, "총 코인 "); str_cat_int(buf, g->coins);
    str_cat(buf, "   최고 점프 "); str_cat_int(buf, g->best_jump);
    gfx_text_center(fb, 128, 93, buf, C_TXT_DIM, 1);

    if (g->energy < 15) gfx_text_center(fb, 128, 107, "너무 피곤해! B로 돌아가기", C_WARN, 1);
    else gfx_text_center(fb, 128, 107, "한 판 더 뛸까?", C_TXT_MINT, 1);

    gfx_round_gradient(fb, MG_AGAIN_X, MG_AGAIN_Y, MG_AGAIN_W, MG_AGAIN_H, 10,
                       C_MINT_HI, C_MINT, C_MINT_DK);
    gfx_text_center(fb, MG_AGAIN_X + MG_AGAIN_W / 2, MG_AGAIN_Y + 14, "다시 (A)", C_TXT_DARK, 2);

    gfx_round_gradient(fb, MG_DONE_X, MG_DONE_Y, MG_DONE_W, MG_DONE_H, 10,
                       PIX15(19, 20, 27), PIX15(12, 14, 22), PIX15(5, 6, 10));
    gfx_text_center(fb, MG_DONE_X + MG_DONE_W / 2, MG_DONE_Y + 14, "완료 (B)", C_TXT, 2);
    gfx_text_center(fb, 128, 174, "B: 방으로 돌아가기", C_TXT_DIM, 1);
}

/* ============================================================ v1.3.0 mini-game bottom helpers */

static void draw_mg_result_frame(const Game *g, uint16_t *fb, const char *title,
                                 const char *statline, const char *bestline)
{
    char buf[SBUF_CAP];
    draw_console_bg(fb);
    gfx_round_rect_line(fb, 2, 2, 252, 188, 10, C_MINT_DK);
    gfx_text_center(fb, 128, 6, title, C_TXT_MINT, 2);
    fmt_int(buf, g->mg_score);
    gfx_text_center_shadow(fb, 128, 24, buf, C_WHITE, C_MINT_DK, 4);
    if (g->mg_best_flag && ((g->frame / 12) & 1)) gfx_text_right(fb, 248, 10, "신기록!", C_GOLD_HI, 1);
    else if (g->mg_best_flag) gfx_text_right(fb, 248, 10, "신기록!", C_GOLD, 1);
    gfx_text_center(fb, 128, 57, statline, C_TXT, 1);
    str_copy(buf, "+");
    str_cat_int(buf, g->mg_coins);
    str_cat(buf, " 코인!");
    gfx_text_center_shadow(fb, 128, 73, buf, C_GOLD, C_GOLD_LINE, 2);
    gfx_text_center(fb, 128, 93, bestline, C_TXT_DIM, 1);
    if (g->energy < 15) gfx_text_center(fb, 128, 107, "너무 피곤해! B로 돌아가기", C_WARN, 1);
    else gfx_text_center(fb, 128, 107, "한 판 더 할까?", C_TXT_MINT, 1);
    gfx_round_gradient(fb, MG_AGAIN_X, MG_AGAIN_Y, MG_AGAIN_W, MG_AGAIN_H, 10, C_MINT_HI, C_MINT, C_MINT_DK);
    gfx_text_center(fb, MG_AGAIN_X + MG_AGAIN_W / 2, MG_AGAIN_Y + 14, "다시 (A)", C_TXT_DARK, 2);
    gfx_round_gradient(fb, MG_DONE_X, MG_DONE_Y, MG_DONE_W, MG_DONE_H, 10,
                       PIX15(19, 20, 27), PIX15(12, 14, 22), PIX15(5, 6, 10));
    gfx_text_center(fb, MG_DONE_X + MG_DONE_W / 2, MG_DONE_Y + 14, "완료 (B)", C_TXT, 2);
    gfx_text_center(fb, 128, 174, "B: 방으로 돌아가기", C_TXT_DIM, 1);
}

/* ============================================================ MEMORY! bottom screen */

static void render_memory_bottom(const Game *g, uint16_t *fb)
{
    char buf[SBUF_CAP];
    draw_console_bg(fb);
    gfx_round_rect_line(fb, 2, 2, 252, 188, 10, C_MINT_DK);

    if (g->mg_phase == MG_PHASE_COUNT) {
        const char *s;
        int n = (g->mg_t + 59) / 60;
        if (g->mg_t <= 55) s = "시작!";
        else if (n >= 3) s = "3";
        else if (n == 2) s = "2";
        else s = "1";
        gfx_text_center(fb, 128, 8, "기억력!", C_TXT_MINT, 2);
        gfx_text_center(fb, 128, 28, "같은 그림 카드 4쌍을 찾아!", C_GOLD_HI, 1);
        if (g->mg_t <= 55) gfx_text_center_shadow(fb, 128, 52, s, C_WHITE, C_MINT_DK, 5);
        else gfx_text_center_shadow(fb, 128, 46, s, C_WHITE, C_MINT_DK, 7);
        gfx_text_center(fb, 128, 102, "카드를 눌러 뒤집어!", C_TXT, 1);
        gfx_text_center(fb, 128, 119, "방향키 + A 또는 터치!", C_TXT_MINT, 1);
        gfx_text_center(fb, 128, 136, "45초 안에 다 찾으면 보너스!", C_GOLD_HI, 1);
        gfx_text_center(fb, 128, 158, "짝을 외워 두면 콤보 보너스!", C_TXT_DIM, 1);
        gfx_text_center(fb, 128, 174, "B: 방으로 돌아가기", C_TXT_DIM, 1);
        return;
    }

    if (g->mg_phase == MG_PHASE_RUN) {
        int secs = (g->mg_t + 59) / 60;
        int frac = g->mg_t * 100 / MEM_FRAMES;
        int barw = 216, fw;
        fmt_int(buf, g->mg_score);
        gfx_text_center(fb, 128, 3, "점수", C_TXT_DIM, 1);
        gfx_text_center_shadow(fb, 128, 11, buf, C_WHITE, C_MINT_DK, 4);
        str_copy(buf, "최고 ");
        str_cat_int(buf, g->best_memory);
        gfx_text(fb, 10, 4, buf, C_TXT_DIM, 1);
        if (g->mg_combo >= 2) {
            str_copy(buf, "콤보 x");
            str_cat_int(buf, g->mg_combo);
            gfx_text_right(fb, 246, 4, buf, C_GOLD_HI, 1);
        }
        str_copy(buf, "시간 ");
        str_cat_int(buf, secs);
        str_cat(buf, "초");
        gfx_text_center(fb, 128, 45, buf, C_TXT, 1);
        gfx_round_rect(fb, 20, 56, barw, 10, 5, C_BARBG, PIX15(8, 10, 18));
        fw = (barw - 4) * frac / 100;
        if (fw > 0) {
            uint16_t c = frac > 50 ? PIX15(10, 28, 14) : (frac > 25 ? C_GOLD : C_WARN);
            if (fw < 8) fw = 8;
            gfx_fill_round_rect(fb, 22, 58, fw, 6, 3, c);
        }
        draw_heart(fb, 20, 75, 3, PIX15(31, 10, 17), PIX15(31, 26, 28));
        str_copy(buf, "짝 x ");
        str_cat_int(buf, g->mem_matched);
        str_cat(buf, "/4");
        gfx_text(fb, 30, 72, buf, C_TXT, 1);
        str_copy(buf, "실수 x ");
        { int mistakes = g->mem_moves - g->mem_matched; str_cat_int(buf, mistakes < 0 ? 0 : mistakes); }
        gfx_text(fb, 118, 72, buf, C_TXT, 1);
        str_copy(buf, "남은 쌍 ");
        str_cat_int(buf, MEM_CARDS / 2 - g->mem_matched);
        gfx_text_right(fb, 246, 72, buf, C_GOLD_HI, 1);

        gfx_round_rect(fb, 14, 88, 228, 70, 10, PIX15(2, 3, 6), C_MINT);
        gfx_text_center(fb, 128, 97, "카드를 눌러 뒤집어!", C_TXT_MINT, 1);
        gfx_text_center(fb, 128, 113, "방향키로 고르고 A!", C_TXT, 1);
        gfx_text_center(fb, 128, 129, "두 장이 같으면 콤보 +1", C_GOLD_HI, 1);
        gfx_text_center(fb, 128, 145, "45초 다 쓰기 전에 끝내자!", C_TXT_DIM, 1);
        gfx_text(fb, 8, 164, "짝을 누르면 점수 +5", C_TXT_DIM, 1);
        gfx_text_right(fb, 248, 164, "B: 그만두기", C_TXT_DIM, 1);
        gfx_text_center(fb, 128, 178, "4쌍 모두 맞추면 즉시 완료!", C_TXT_DIM, 1);
        return;
    }

    /* result */
    {
        char stat[SBUF_CAP], best[SBUF_CAP];
        int mistakes = g->mem_moves - g->mem_matched;
        str_copy(stat, "짝 x "); str_cat_int(stat, g->mem_matched);
        str_cat(stat, "  실수 x "); str_cat_int(stat, mistakes < 0 ? 0 : mistakes);
        str_cat(stat, "  이동 x "); str_cat_int(stat, g->mem_moves);
        str_copy(best, "총 코인 "); str_cat_int(best, g->coins);
        str_cat(best, "  최고 "); str_cat_int(best, g->best_memory);
        draw_mg_result_frame(g, fb, g->mem_matched >= MEM_CARDS / 2 ? "기억력 완료!" : "시간 종료!", stat, best);
    }
}

/* ============================================================ RHYTHM TAP! bottom screen */

static void render_rhythm_bottom(const Game *g, uint16_t *fb)
{
    char buf[SBUF_CAP];
    draw_console_bg(fb);
    gfx_round_rect_line(fb, 2, 2, 252, 188, 10, C_MINT_DK);

    if (g->mg_phase == MG_PHASE_COUNT) {
        const char *s;
        int n = (g->mg_t + 59) / 60;
        if (g->mg_t <= 55) s = "시작!";
        else if (n >= 3) s = "3";
        else if (n == 2) s = "2";
        else s = "1";
        gfx_text_center(fb, 128, 8, "리듬 탭!", C_TXT_MINT, 2);
        gfx_text_center(fb, 128, 28, "노트가 판정선에 닿을 때 탭!", C_GOLD_HI, 1);
        if (g->mg_t <= 55) gfx_text_center_shadow(fb, 128, 52, s, C_WHITE, C_MINT_DK, 5);
        else gfx_text_center_shadow(fb, 128, 46, s, C_WHITE, C_MINT_DK, 7);
        gfx_text_center(fb, 128, 102, "A / 위 / X 또는 화면 탭!", C_TXT, 1);
        gfx_text_center(fb, 128, 119, "완벽 +3  좋음 +1  놓치면 콤보 0", C_TXT_MINT, 1);
        gfx_text_center(fb, 128, 136, "콤보 10 = 420 피버 x2!", C_NEON_PINK, 1);
        gfx_text_center(fb, 128, 158, "황금 420 노트는 큰 보너스!", C_GOLD_HI, 1);
        gfx_text_center(fb, 128, 174, "B: 방으로 돌아가기", C_TXT_DIM, 1);
        return;
    }

    if (g->mg_phase == MG_PHASE_RUN) {
        int secs = (g->mg_t + 59) / 60;
        int frac = g->mg_t * 100 / MG_RUN_FRAMES;
        int barw = 216, fw;
        fmt_int(buf, g->mg_score);
        gfx_text_center(fb, 128, 3, "점수", C_TXT_DIM, 1);
        gfx_text_center_shadow(fb, 128, 11, buf, C_WHITE, C_MINT_DK, 4);
        str_copy(buf, "최고 ");
        str_cat_int(buf, g->best_rhythm);
        gfx_text(fb, 10, 4, buf, C_TXT_DIM, 1);
        if (g->mg_combo >= 2) {
            str_copy(buf, "콤보 x");
            str_cat_int(buf, g->mg_combo);
            gfx_text_right(fb, 246, 4, buf, C_GOLD_HI, 1);
        }
        str_copy(buf, "시간 ");
        str_cat_int(buf, secs);
        str_cat(buf, "초");
        gfx_text_center(fb, 128, 45, buf, C_TXT, 1);
        gfx_round_rect(fb, 20, 56, barw, 10, 5, C_BARBG, PIX15(8, 10, 18));
        fw = (barw - 4) * frac / 100;
        if (fw > 0) {
            uint16_t c = frac > 50 ? PIX15(10, 28, 14) : (frac > 25 ? C_GOLD : C_WARN);
            if (fw < 8) fw = 8;
            gfx_fill_round_rect(fb, 22, 58, fw, 6, 3, c);
        }
        /* big TAP pad */
        if (g->rhy_hit_flash > 0)
            gfx_round_gradient(fb, RHY_TAP_X, RHY_TAP_Y, RHY_TAP_W, RHY_TAP_H, 14, C_WHITE, C_MINT_HI, C_MINT);
        else if (g->rhy_fever)
            gfx_round_gradient(fb, RHY_TAP_X, RHY_TAP_Y, RHY_TAP_W, RHY_TAP_H, 14,
                               ((g->frame / 5) & 1) ? PIX15(31, 18, 26) : PIX15(31, 26, 10),
                               ((g->frame / 5) & 1) ? PIX15(24, 8, 16) : PIX15(24, 14, 4), C_NEON_PINK);
        else
            gfx_round_gradient(fb, RHY_TAP_X, RHY_TAP_Y, RHY_TAP_W, RHY_TAP_H, 14,
                               PIX15(11, 28, 26), PIX15(3, 17, 20), PIX15(1, 10, 12));
        gfx_text_center_shadow(fb, 128, RHY_TAP_Y + 14, "탭!", C_WHITE, C_MINT_DK, 3);
        gfx_text_center(fb, 128, RHY_TAP_Y + 48, "A / 위 / X / 터치", C_TXT, 1);
        if (g->rhy_fever) gfx_text_center_shadow(fb, 128, RHY_TAP_Y + 60, "420 피버 x2! 발동 중!", C_GOLD_HI, PIX15(3, 2, 0), 1);
        else gfx_text_center(fb, 128, RHY_TAP_Y + 60, "콤보 10에서 420 피버!", C_TXT_DIM, 1);

        str_copy(buf, "완벽 "); str_cat_int(buf, g->rhy_perfect);
        str_cat(buf, "  좋음 "); str_cat_int(buf, g->rhy_good);
        str_cat(buf, "  놓침 "); str_cat_int(buf, g->rhy_miss);
        gfx_text_center(fb, 128, 164, buf, C_TXT_DIM, 1);
        gfx_text_right(fb, 248, 178, "B: 그만두기", C_TXT_DIM, 1);
        gfx_text(fb, 8, 178, "판정선에 맞춰 탭!", C_TXT_DIM, 1);
        return;
    }

    {
        char stat[SBUF_CAP], best[SBUF_CAP];
        str_copy(stat, "완벽 x"); str_cat_int(stat, g->rhy_perfect);
        str_cat(stat, "  좋음 x"); str_cat_int(stat, g->rhy_good);
        str_cat(stat, "  놓침 x"); str_cat_int(stat, g->rhy_miss);
        str_copy(best, "최대 콤보 "); str_cat_int(best, g->rhy_max_combo);
        str_cat(best, "  총 코인 "); str_cat_int(best, g->coins);
        str_cat(best, "  최고 "); str_cat_int(best, g->best_rhythm);
        draw_mg_result_frame(g, fb, "리듬 탭! 완료", stat, best);
    }
}

/* ============================================================ RPS bottom screen */

static void render_rps_bottom(const Game *g, uint16_t *fb)
{
    char buf[SBUF_CAP];
    int i;
    int revealing = g->rps_reveal_t > 0;
    draw_console_bg(fb);
    gfx_round_rect_line(fb, 2, 2, 252, 188, 10, C_MINT_DK);

    if (g->mg_phase == MG_PHASE_COUNT) {
        const char *s;
        int n = (g->mg_t + 59) / 60;
        if (g->mg_t <= 55) s = "시작!";
        else if (n >= 3) s = "3";
        else if (n == 2) s = "2";
        else s = "1";
        gfx_text_center(fb, 128, 8, "가위바위보!", C_TXT_MINT, 2);
        gfx_text_center(fb, 128, 28, "트래버와 5판 승부!", C_GOLD_HI, 1);
        if (g->mg_t <= 55) gfx_text_center_shadow(fb, 128, 52, s, C_WHITE, C_MINT_DK, 5);
        else gfx_text_center_shadow(fb, 128, 46, s, C_WHITE, C_MINT_DK, 7);
        gfx_text_center(fb, 128, 102, "가위 / 바위 / 보 중에 골라!", C_TXT, 1);
        gfx_text_center(fb, 128, 119, "터치하거나 방향키 + A!", C_TXT_MINT, 1);
        gfx_text_center(fb, 128, 136, "3연승이면 420 잭팟!", C_NEON_PINK, 1);
        gfx_text_center(fb, 128, 158, "이기면 +10 · 비기면 +2", C_GOLD_HI, 1);
        gfx_text_center(fb, 128, 174, "B: 방으로 돌아가기", C_TXT_DIM, 1);
        return;
    }

    if (g->mg_phase == MG_PHASE_RUN) {
        fmt_int(buf, g->mg_score);
        gfx_text_center(fb, 128, 3, "점수", C_TXT_DIM, 1);
        gfx_text_center_shadow(fb, 128, 11, buf, C_WHITE, C_MINT_DK, 4);
        str_copy(buf, "최고 ");
        str_cat_int(buf, g->best_rps);
        gfx_text(fb, 10, 4, buf, C_TXT_DIM, 1);
        str_copy(buf, "승 "); str_cat_int(buf, g->rps_win);
        str_cat(buf, "  무 "); str_cat_int(buf, g->rps_draw);
        str_cat(buf, "  패 "); str_cat_int(buf, g->rps_lose);
        gfx_text_right(fb, 246, 4, buf, C_TXT_DIM, 1);

        if (revealing) {
            if (g->rps_result == 0) gfx_text_center_shadow(fb, 128, 46, "승리! +10", C_GOLD_HI, C_GOLD_LINE, 2);
            else if (g->rps_result == 1) gfx_text_center_shadow(fb, 128, 46, "무승부! +2", C_TXT, C_MINT_DK, 2);
            else gfx_text_center_shadow(fb, 128, 46, "패배...", C_WARN, PIX15(10, 2, 2), 2);
            if (g->rps_streak >= 2) {
                str_copy(buf, "연승 x"); str_cat_int(buf, g->rps_streak);
                gfx_text_center(fb, 128, 72, buf, C_NEON_PINK, 1);
            }
        } else {
            gfx_text_center_shadow(fb, 128, 46, "무엇을 낼까?", C_TXT_MINT, C_MINT_DK, 2);
            gfx_text_center(fb, 128, 72, "고르고 A! (또는 터치)", C_TXT_DIM, 1);
        }

        for (i = 0; i < 3; i++) {
            int bx = RPS_BTN_X0 + i * (RPS_BTN_W + RPS_BTN_GAP);
            int by = RPS_BTN_Y;
            int sel = (i == g->rps_pick) && !revealing;
            int chosen = revealing && i == g->rps_my;
            uint16_t top = i == 0 ? PIX15(31, 16, 26) : (i == 1 ? PIX15(31, 24, 13) : PIX15(15, 29, 24));
            uint16_t bot = i == 0 ? PIX15(22, 8, 16) : (i == 1 ? PIX15(24, 12, 5) : PIX15(6, 18, 16));
            if (sel || chosen) {
                gfx_round_rect_line(fb, bx - 3, by - 3, RPS_BTN_W + 6, RPS_BTN_H + 6, 11, C_WHITE);
                gfx_round_rect_line(fb, bx - 2, by - 2, RPS_BTN_W + 4, RPS_BTN_H + 4, 10, C_MINT_HI);
            }
            gfx_round_gradient(fb, bx, by, RPS_BTN_W, RPS_BTN_H, 9, top, bot, sel ? C_MINT : PIX15(5, 6, 11));
            draw_rps_hand(fb, bx + RPS_BTN_W / 2, by + 17, i, PIX15(31, 29, 24), 1);
            gfx_text_center_shadow(fb, bx + RPS_BTN_W / 2, by + 34,
                                   i == 0 ? "가위" : (i == 1 ? "바위" : "보"), C_TXT, PIX15(3, 2, 2), 1);
        }
        gfx_text_center(fb, 128, 174, revealing ? "잠시 후 다음 판!" : "< > 로 고르고 A!  터치도 가능", C_TXT_DIM, 1);
        return;
    }

    {
        char stat[SBUF_CAP], best[SBUF_CAP];
        str_copy(stat, "승 x"); str_cat_int(stat, g->rps_win);
        str_cat(stat, "  무 x"); str_cat_int(stat, g->rps_draw);
        str_cat(stat, "  패 x"); str_cat_int(stat, g->rps_lose);
        str_copy(best, "총 코인 "); str_cat_int(best, g->coins);
        str_cat(best, "  최고 "); str_cat_int(best, g->best_rps);
        draw_mg_result_frame(g, fb, "가위바위보 끝!", stat, best);
    }
}

static void render_play_bottom(Game *g, uint16_t *fb)
{
    if (g->mg_mode == MG_MODE_JUMP) render_jump_bottom(g, fb);
    else if (g->mg_mode == MG_MODE_MEMORY) render_memory_bottom(g, fb);
    else if (g->mg_mode == MG_MODE_RHYTHM) render_rhythm_bottom(g, fb);
    else if (g->mg_mode == MG_MODE_RPS) render_rps_bottom(g, fb);
    else render_catch_bottom(g, fb);
}

/* ============================================================ title screens */

static void render_title_top(Game *g, uint16_t *fb)
{
    int hop, hx;
    room_base(fb, g);
    dim_fb(fb, 13, 16);
    draw_window(fb, g, 0);
    draw_lights(fb, g, 0);

    /* big cheerful Trevor waving on the cushion */
    gfx_fill_ellipse(fb, 128, 148, 24, 5, gfx_mix(room_pal(g)->cushion, room_pal(g)->cushion_dk, 10));
    hop = tri_wave(g->frame, 60, 4);
    pet_draw(fb, 128, 146 - hop, 48, 36, EYE_HAPPY, MOUTH_OPEN, ACC_NONE, SECRET_NONE, 1, 1);
    hx = tri_wave(g->frame, 90, 6);
    draw_heart(fb, 86, 90 - hx, 3, PIX15(31, 10, 17), PIX15(31, 26, 28));
    draw_heart(fb, 172, 84 + hx, 2, PIX15(31, 12, 19), PIX15(31, 26, 28));

    /* compact title ribbon above the window */
    gfx_round_rect(fb, 46, 5, 164, 19, 8, PIX15(2, 3, 7), C_MINT);
    gfx_text_center_shadow(fb, 128, 8, "TREVOR PET DS", C_TXT_MINT, PIX15(1, 8, 7), 2);
}

static void render_title_bottom(const Game *g, uint16_t *fb)
{
    draw_console_bg(fb);
    gfx_round_rect_line(fb, 3, 3, 250, 186, 10, C_MINT_DK);
    gfx_round_rect_line(fb, 5, 5, 246, 182, 8, PIX15(2, 7, 6));

    gfx_text_center_shadow(fb, 128, 10, "TREVOR PET DS", C_TXT_MINT, C_MINT_DK, 3);
    gfx_text_center(fb, 128, 36, "민트 ㅌ 다락방 다마고치", C_TXT_DIM, 1);

    /* the four evolution stages */
    draw_egg(fb, 36, 104, 0, 1);
    pet_draw(fb, 92, 106, 34, 25, EYE_OPEN, MOUTH_SMILE, ACC_NONE, SECRET_NONE, 0, 1);
    pet_draw(fb, 152, 108, 44, 33, EYE_HAPPY, MOUTH_OPEN, ACC_NONE, SECRET_NONE, 1, 1);
    pet_draw(fb, 214, 108, 50, 37, EYE_OPEN, MOUTH_SMILE, ACC_CROWN, SECRET_NONE, 1, 1);

    gfx_text_center(fb, 66, 78, ">", C_TXT_MINT, 2);
    gfx_text_center(fb, 122, 78, ">", C_TXT_MINT, 2);
    gfx_text_center(fb, 183, 78, ">", C_TXT_MINT, 2);

    gfx_text_center(fb, 36, 110, "알", C_TXT_DIM, 1);
    gfx_text_center(fb, 92, 111, "아기", C_TXT_DIM, 1);
    gfx_text_center(fb, 152, 113, "꼬마", C_TXT_DIM, 1);
    gfx_text_center(fb, 214, 113, "프로", C_TXT_DIM, 1);

    {
        const char *prompt = g->save_loaded ? "눌러서 이어하기!" : "눌러서 시작!";
        if ((g->frame / 26) % 2 == 0)
            gfx_text_center_shadow(fb, 128, 132, prompt, C_WHITE, C_MINT_DK, 2);
        else
            gfx_text_center(fb, 128, 132, prompt, C_TXT_MINT, 2);
    }
    gfx_text_center(fb, 128, 154, "먹이 * 놀기 * 청소 * 재우기 * 쓰담", C_TXT, 1);
    gfx_text_center(fb, 128, 166, "SELECT: 소리 켜기/끄기", C_TXT_DIM, 1);
    gfx_text_center(fb, 128, 178, "v1.3.0 by cheolgwongwon-crypto", C_TXT_DIM, 1);
}

/* ============================================================ public helpers */

const char *game_stage_name(int stage)
{
    switch (stage) {
        case PET_EGG: return "알";
        case PET_BABY: return "아기";
        case PET_KID: return "꼬마";
        default: return "프로";
    }
}

const char *game_mood_name(int mood)
{
    switch (mood) {
        case MOOD_HAPPY: return "행복";
        case MOOD_OKAY: return "보통";
        case MOOD_HUNGRY: return "배고파";
        case MOOD_DIRTY: return "더러워";
        case MOOD_BORED: return "심심해";
        case MOOD_TIRED: return "피곤해";
        case MOOD_SLEEPING: return "쿨쿨";
        default: return "알";
    }
}

const char *game_acc_name(int acc)
{
    switch (acc) {
        case ACC_HEADPHONES: return "헤드폰";
        case ACC_CROWN: return "황금 왕관";
        case ACC_SHADES: return "420 선글라스";
        case ACC_SANTA: return "산타 모자";
        case ACC_CATEARS: return "고양이 귀";
        case ACC_WIZHAT: return "마법사 모자";
        case ACC_RIBBON: return "리본";
        case ACC_SPACEHELM: return "우주 헬멧";
        case ACC_CHEFHAT: return "요리사 모자";
        case ACC_HALO: return "천사 링";
        default: return "없음";
    }
}

const char *game_furn_name(int idx)
{
    if (idx < 0 || idx >= FURN_COUNT) return "";
    return shop_furn_names[idx];
}

const char *game_weather_name(int w)
{
    switch (w) {
        case WTH_RAIN: return "비";
        case WTH_SNOW: return "눈";
        case WTH_SUNSET: return "노을";
        case WTH_RAINBOW: return "무지개";
        default: return "맑음";
    }
}

int game_weather_count(void)
{
    return WTH_COUNT;
}

const char *game_form_name(int form)
{
    switch (form) {
        case SECRET_KING: return "황금 왕";
        case SECRET_CYBER: return "사이버 420";
        case SECRET_SPACE: return "우주 트래버";
        default: return "없음";
    }
}

const char *game_ach_name(int id)
{
    if (id < 0 || id >= ACH_COUNT) return "";
    return ach_names[id];
}

const char *game_ach_desc(int id)
{
    if (id < 0 || id >= ACH_COUNT) return "";
    return ach_descs[id];
}

int game_ach_reward(int id)
{
    if (id < 0 || id >= ACH_COUNT) return 0;
    return ach_rewards[id];
}

const char *game_mg_name(int mode)
{
    switch (mode) {
        case MG_MODE_JUMP: return "점프!";
        case MG_MODE_MEMORY: return "기억력!";
        case MG_MODE_RHYTHM: return "리듬 탭!";
        case MG_MODE_RPS: return "가위바위보!";
        default: return "캐치!";
    }
}

/* v1.4.0 public helpers (used by the preview checks) */
const char *game_shorts_review(int id)
{
    if (id < 0 || id >= SHORTS_REVIEW_COUNT) return "";
    return shorts_reviews[id];
}

int game_app_upgrade_cost(int ver)
{
    return app_upgrade_cost(ver);
}

int game_shop_item_count(int tab)
{
    if (tab == SHOP_TAB_ACC) return ACC_COUNT;
    if (tab == SHOP_TAB_THEME) return THEME_COUNT;
    if (tab == SHOP_TAB_FURN) return FURN_COUNT;
    if (tab == SHOP_TAB_TREAT) return 2;
    return 0;
}

const char *game_theme_name(int theme)
{
    switch (theme) {
        case THEME_MINT: return "민트";
        case THEME_BERRY: return "베리";
        case THEME_NIGHT: return "밤하늘";
        case THEME_GOLD: return "황금 420";
        default: return "민트";
    }
}

int game_equipped_acc(const Game *g)
{
    if (g->stage < PET_BABY) return ACC_NONE;
    if (g->wear_accessory >= ACC_HEADPHONES && g->wear_accessory < ACC_COUNT)
        return g->wear_accessory;
    if (g->stage == PET_PRO) return g->accessory;
    return ACC_NONE;
}

int game_shop_price(int tab, int idx)
{
    if (tab == SHOP_TAB_ACC) {
        if (idx == 0) return 0;
        if (idx == 1) return PRICE_ACC_CROWN;
        if (idx == 2) return PRICE_ACC_SHADES;
        if (idx == 3) return PRICE_ACC_PHONES;
        if (idx == 4) return PRICE_ACC_SANTA;
        if (idx == 5) return PRICE_ACC_CATEARS;
        if (idx == 6) return PRICE_ACC_WIZHAT;
        if (idx == 7) return PRICE_ACC_RIBBON;
        if (idx == 8) return PRICE_ACC_SPACEHELM;
        if (idx == 9) return PRICE_ACC_CHEFHAT;
        if (idx == 10) return PRICE_ACC_HALO;
    } else if (tab == SHOP_TAB_THEME) {
        if (idx == 0) return 0;
        if (idx == 1) return PRICE_THEME_BERRY;
        if (idx == 2) return PRICE_THEME_NIGHT;
        if (idx == 3) return PRICE_THEME_GOLD;
    } else if (tab == SHOP_TAB_FURN) {
        if (idx == FURN_BED) return PRICE_FURN_BED;
        if (idx == FURN_TV) return PRICE_FURN_TV;
        if (idx == FURN_PLANT) return PRICE_FURN_PLANT;
        if (idx == FURN_CONSOLE) return PRICE_FURN_CONSOLE;
        if (idx == FURN_AQUARIUM) return PRICE_FURN_AQUARIUM;
        if (idx == FURN_NEON) return PRICE_FURN_NEON;
    } else if (tab == SHOP_TAB_TREAT) {
        if (idx == 0) return PRICE_TREAT_CAKE;
        if (idx == 1) return PRICE_TREAT_GOLD;
    }
    return 0;
}

int game_xp_target(int stage)
{
    if (stage == PET_BABY) return 40;
    if (stage == PET_KID) return 100;
    return 0;
}

int game_evolve_level(int stage)
{
    if (stage == PET_BABY) return 3;
    if (stage == PET_KID) return 6;
    return 0;
}

/* ============================================================ game logic */

static int calc_mood(const Game *g)
{
    if (g->stage == PET_EGG) return MOOD_EGG;
    if (g->sleeping) return MOOD_SLEEPING;
    if (g->food < 25) return MOOD_HUNGRY;
    if (g->clean < 25) return MOOD_DIRTY;
    if (g->happy < 25) return MOOD_BORED;
    if (g->energy < 20) return MOOD_TIRED;
    if (g->food >= 60 && g->happy >= 60 && g->energy >= 50 && g->clean >= 60) return MOOD_HAPPY;
    return MOOD_OKAY;
}

static void evolve_pet(Game *g, int new_stage)
{
    g->stage = new_stage;
    if (new_stage == PET_PRO) {
        int acc;
        if (g->stars420 >= 3) acc = ACC_SHADES;
        else if (g->care_streak >= 8 || (g->food + g->happy + g->energy + g->clean) >= 330) acc = ACC_CROWN;
        else acc = ACC_HEADPHONES;
        g->accessory = acc;
    }
    g->pet_anim = 150;
    g->pet_anim_kind = ANIM_EVOLVE;
    g->sparkle_t = 150;
    sfx_play(g, SFX_EVOLVE);
    spawn_sparkles_at(g, 128, 118, 20, 44);
    spawn_hearts(g, 128, 100, 5);
    if (new_stage == PET_KID) say(g, "자랐어!", 5, 150);
    else if (g->accessory == ACC_CROWN) say(g, "트래버 왕!", 5, 170);
    else if (g->accessory == ACC_SHADES) say(g, "420 멋짐!", 5, 170);
    else say(g, "DJ 트래버!", 5, 170);
    save_now(g);
}

static void add_xp(Game *g, int amount)
{
    int before;
    if (g->stage == PET_EGG) return;
    before = g->level;
    g->xp += amount;
    g->level = 1 + g->xp / 20;
    if (g->level > 99) g->level = 99;

    if (g->stage == PET_BABY && g->level >= 3) {
        evolve_pet(g, PET_KID);
    } else if (g->stage == PET_KID && g->level >= 6) {
        evolve_pet(g, PET_PRO);
    } else if (g->level > before) {
        sfx_play(g, SFX_LEVELUP);
        spawn_sparkles_at(g, 128, 108, 6, 26);
        if (!(g->pet_anim > 0 && g->pet_anim_kind == ANIM_EVOLVE))
            say(g, "레벨 업!", 5, 80);
    }
}

static void care_after(Game *g, int xp)
{
    if (g->food >= 20 && g->happy >= 20 && g->energy >= 20 && g->clean >= 20) g->care_streak++;
    else g->care_streak = 0;
    add_xp(g, xp);
}

static void hatch_egg(Game *g)
{
    int i;
    g->stage = PET_BABY;
    g->level = 1;
    g->xp = 0;
    g->age_frames = 0;
    g->food = 65;
    g->happy = 65;
    g->energy = 85;
    g->clean = 88;
    g->mood = MOOD_HAPPY;
    g->hatch_crack = 0;
    g->hatch_wobble = 0;
    g->blink_t = 120;
    g->accessory = ACC_NONE;
    sfx_play(g, SFX_HATCH);
    say(g, "안녕! 난 트래버!", 1, 170);
    g->pet_anim = 120;
    g->pet_anim_kind = ANIM_EVOLVE;
    g->sparkle_t = 120;
    for (i = 0; i < 10; i++) {
        spawn_pt(g, PT_SHELL,
                 128 + rng_range(g, -14, 14), 116 + rng_range(g, -10, 8),
                 rng_range(g, -34, 34), -rng_range(g, 20, 46),
                 rng_range(g, 50, 85), rng_range(g, 2, 3), 0);
    }
    spawn_sparkles_at(g, 128, 118, 14, 34);
    spawn_hearts(g, 128, 104, 4);
    save_now(g);
}

static void tap_egg(Game *g, int amount, const char *msg)
{
    g->hatch_t -= amount;
    if (g->hatch_t < 1) g->hatch_t = 1;
    g->hatch_wobble = 24;
    sfx_play(g, SFX_PET);
    say(g, msg, 0, 60);
    spawn_sparkles_at(g, 128, 118, 3, 18);
}

static void act_feed(Game *g)
{
    if (g->stage == PET_EGG) { tap_egg(g, 140, "톡톡!"); return; }
    if (g->sleeping) { sfx_play(g, SFX_DENY); say(g, "쿨쿨...", 3, 70); return; }
    if (g->food >= 96) { sfx_play(g, SFX_DENY); say(g, "배불러!", 2, 70); return; }
    g->snack_kind = rng_range(g, 0, 1);
    g->food = iclamp(g->food + 24, 0, 100);
    g->happy = iclamp(g->happy + 3, 0, 100);
    g->total_feeds++;
    save_mark(g);
    g->pet_anim = 90;
    g->pet_anim_kind = ANIM_EAT;
    sfx_play(g, SFX_FEED);
    spawn_hearts(g, 128, 98, 3);
    care_after(g, 6);
    if (!(g->pet_anim > 0 && g->pet_anim_kind == ANIM_EVOLVE)) say(g, "냠냠!", 4, 80);
}

static void act_pet(Game *g)
{
    int pat_before;
    if (g->stage == PET_EGG) { tap_egg(g, 160, "톡톡!"); return; }
    g->total_pats++;
    if (g->sleeping) {
        g->happy = iclamp(g->happy + 1, 0, 100);
        sfx_play(g, SFX_PET);
        say(g, "쿨쿨...", 3, 70);
        spawn_pt(g, PT_HEART, 128 + rng_range(g, -10, 10), 94, 0, -12, 40, 2, 0);
        return;
    }
    pat_before = g->happy;
    g->happy = iclamp(g->happy + 6, 0, 100);
    save_mark(g);
    g->pet_anim = 50;
    g->pet_anim_kind = ANIM_PET;
    sfx_play(g, SFX_PET);
    spawn_hearts(g, 128, 96, 4);
    care_after(g, pat_before < 100 ? 3 : 0);
    if (!(g->pet_anim > 0 && g->pet_anim_kind == ANIM_EVOLVE)) say(g, "행복해!", 1, 70);
}

static void act_clean(Game *g)
{
    int had, i;
    if (g->stage == PET_EGG) { tap_egg(g, 140, "톡톡!"); return; }
    if (g->sleeping) { sfx_play(g, SFX_DENY); say(g, "쿨쿨...", 3, 70); return; }
    if (g->clean >= 95 && g->mess == 0) {
        sfx_play(g, SFX_CLEAN);
        say(g, "반짝반짝!", 0, 70);
        spawn_sparkles_at(g, 128, 150, 4, 40);
        return;
    }
    had = g->clean;
    g->clean = iclamp(g->clean + 45, 0, 100);
    for (i = 0; i < g->mess && i < 3; i++) {
        int k;
        for (k = 0; k < 4; k++)
            spawn_pt(g, PT_CRUMB, mess_pos[i][0] + rng_range(g, -6, 6), mess_pos[i][1] + rng_range(g, -4, 4),
                     rng_range(g, -16, 16), -rng_range(g, 10, 26), rng_range(g, 26, 44),
                     rng_range(g, 2, 3), 2);
    }
    g->mess = 0;
    g->mess_t = 0;
    g->total_cleans++;
    save_mark(g);
    g->pet_anim = 55;
    g->pet_anim_kind = ANIM_CLEAN;
    sfx_play(g, SFX_CLEAN);
    spawn_sparkles_at(g, 128, 142, 8, 60);
    care_after(g, had < 95 ? 4 : 1);
    if (!(g->pet_anim > 0 && g->pet_anim_kind == ANIM_EVOLVE)) say(g, "반짝!", 0, 70);
}

static void act_sleep(Game *g)
{
    if (g->stage == PET_EGG) { tap_egg(g, 120, "톡톡!"); return; }
    if (g->sleeping) {
        g->sleeping = 0;
        sfx_play(g, SFX_WAKE);
        say(g, "좋은 아침!", 1, 110);
        spawn_hearts(g, 128, 96, 3);
    } else {
        g->sleeping = 1;
        g->pet_anim = 0;
        g->pet_anim_kind = ANIM_NONE;
        sfx_play(g, SFX_SLEEP);
        say(g, "잘 자!", 3, 110);
    }
    g->mood = calc_mood(g);
    save_now(g);
}

static void mg_begin(Game *g, int mode);

static void act_play(Game *g)
{
    if (g->stage == PET_EGG) { tap_egg(g, 140, "톡톡!"); return; }
    if (g->sleeping) { sfx_play(g, SFX_DENY); say(g, "쿨쿨...", 3, 70); return; }
    if (g->energy < 15) { sfx_play(g, SFX_DENY); say(g, "너무 피곤해!", 2, 90); return; }
    g->show_play_picker = 1;
    g->play_pick = 0;
    g->show_stats = 0;
    g->show_shop = 0;
    g->stats_confirm = 0;
    sfx_play(g, SFX_CLICK);
}

static void do_action(Game *g, int action)
{
    switch (action) {
        case BTN_FEED: act_feed(g); break;
        case BTN_PLAY: act_play(g); break;
        case BTN_CLEAN: act_clean(g); break;
        case BTN_SLEEP: act_sleep(g); break;
        case BTN_PET: act_pet(g); break;
        case BTN_STATS:
            g->show_stats = 1;
            /* v1.4.0: while unclaimed app income is waiting, the 수익! badge on
             * the 상태 button jumps straight to the 앱 page */
            g->stats_page = (g->app_unclaimed > 0 && g->app_count > 0) ? 3 : 0;
            g->show_shop = 0;
            g->show_play_picker = 0;
            g->stats_confirm = 0;
            sfx_play(g, SFX_CLICK);
            break;
        default: break;
    }
}

static int point_in_button(int i, int x, int y)
{
    int bx = BTN_X0 + (i % 3) * (BTN_W + BTN_GAP);
    int by = BTN_Y0 + (i / 3) * (BTN_H + BTN_GAP);
    return x >= bx && x < bx + BTN_W && y >= by && y < by + BTN_H;
}

static void move_sel(Game *g, int delta)
{
    int col = g->selected % 3;
    col = (col + delta + 3) % 3;
    g->selected = (g->selected / 3) * 3 + col;
    sfx_play(g, SFX_MOVE);
}

/* ============================================================ mini-game logic */

static void mg_begin(Game *g, int mode)
{
    int i;
    g->mg_phase = MG_PHASE_COUNT;
    g->mg_mode = mode;
    g->mg_t = MG_COUNT_FRAMES;
    g->mg_score = 0;
    g->mg_coins = 0;
    g->mg_hearts = 0;
    g->mg_stars = 0;
    g->mg_420 = 0;
    g->mg_combo = 0;
    g->mg_hits = 0;
    g->mg_best_flag = 0;
    g->mg_pet_x = 128;
    g->mg_stun = 0;
    g->mg_catch_t = 0;
    g->mg_spawn_t = 30;
    g->mg_flash = 0;
    g->mg_shake = 0;
    g->pop_t = 0;
    g->jump_h8 = 0;
    g->jump_v8 = 0;
    g->jump_jumps = 0;
    g->jump_spawn_t = 35;
    g->jump_speed = 2;
    for (i = 0; i < MG_ITEMS; i++) { g->mg_items[i].alive = 0; g->mg_items[i].kind = ITEM_NONE; }
    /* v1.3.0: initialise the new mini-game states */
    for (i = 0; i < MEM_CARDS; i++) { g->mem_card[i] = (uint8_t)(i / 2); g->mem_state[i] = 0; }
    for (i = MEM_CARDS - 1; i > 0; i--) {
        int j = rng_range(g, 0, i);
        uint8_t tmp = g->mem_card[i];
        g->mem_card[i] = g->mem_card[j];
        g->mem_card[j] = tmp;
    }
    g->mem_cursor = 0;
    g->mem_flip_a = -1;
    g->mem_flip_b = -1;
    g->mem_flip_t = 0;
    g->mem_moves = 0;
    g->mem_matched = 0;
    for (i = 0; i < RHY_NOTES; i++) { g->rhy_notes[i].alive = 0; g->rhy_notes[i].judged = 0; g->rhy_notes[i].kind = 0; g->rhy_notes[i].y = 0; }
    g->rhy_spawn_t = 0;
    g->rhy_beat = 0;
    g->rhy_perfect = 0; g->rhy_good = 0; g->rhy_miss = 0; g->rhy_max_combo = 0;
    g->rhy_judge_t = 0; g->rhy_judge_kind = 0; g->rhy_hit_flash = 0; g->rhy_fever = 0;
    g->rps_round = 0; g->rps_win = 0; g->rps_draw = 0; g->rps_lose = 0;
    g->rps_my = 0; g->rps_ai = 0; g->rps_pick = 0; g->rps_reveal_t = 0;
    g->rps_streak = 0; g->rps_result = 0;
    g->state = ST_PLAY;
    g->state_t = 0;
}

static void mg_spawn_item(Game *g)
{
    int i, slot = -1, has420 = 0;
    int prog = MG_RUN_FRAMES - g->mg_t;
    int r, kind, speed;
    MgItem *it;

    for (i = 0; i < MG_ITEMS; i++) {
        if (g->mg_items[i].alive) {
            if (g->mg_items[i].kind == ITEM_420) has420 = 1;
        } else if (slot < 0) {
            slot = i;
        }
    }
    if (slot < 0) return;

    r = rng_range(g, 0, 99);
    if (r < 46) kind = ITEM_HEART;
    else if (r < 72) kind = ITEM_STAR;
    else if (r < 80 && !has420 && prog > 120) kind = ITEM_420;
    else if (r < 92) kind = ITEM_CLOUD;
    else kind = ITEM_BUG;

    it = &g->mg_items[slot];
    it->alive = 1;
    it->kind = (uint8_t)kind;
    it->phase = 0;
    it->x = (int16_t)rng_range(g, 24, 232);
    it->y = (int16_t)(-12 - rng_range(g, 0, 10));
    speed = 10 + (prog * 9) / MG_RUN_FRAMES;     /* 1/8 px per frame: 1.25 .. 2.4 */
    speed += rng_range(g, 0, 4);
    if (kind == ITEM_420) speed = 9;
    it->vy8 = (int16_t)speed;
}

static void jump_spawn_item(Game *g)
{
    int i, slot = -1, has420 = 0;
    int prog = MG_RUN_FRAMES - g->mg_t;
    int r, kind;
    MgItem *it;

    for (i = 0; i < MG_ITEMS; i++) {
        if (g->mg_items[i].alive) {
            if (g->mg_items[i].kind == ITEM_420) has420 = 1;
        } else if (slot < 0) {
            slot = i;
        }
    }
    if (slot < 0) return;

    r = rng_range(g, 0, 99);
    if (r < 8 && !has420 && prog > 100) kind = ITEM_420;
    else if (r < 29) kind = ITEM_STAR;
    else if (r < 55) kind = ITEM_HEART;
    else if (r < 78) kind = ITEM_BUG;
    else kind = ITEM_CLOUD;

    it = &g->mg_items[slot];
    it->alive = 1;
    it->kind = (uint8_t)kind;
    it->phase = rng_range(g, 0, 19);
    it->x = (int16_t)(264 + rng_range(g, 0, 16));
    it->vy8 = 0;
    if (kind == ITEM_CLOUD) it->y = (int16_t)(MG_FLOOR_Y - 10 - rng_range(g, 0, 2));
    else if (kind == ITEM_BUG) it->y = (int16_t)(MG_FLOOR_Y - 6 - rng_range(g, 0, 2));
    else if (kind == ITEM_STAR) it->y = (int16_t)rng_range(g, 104, 126);
    else if (kind == ITEM_420) it->y = (int16_t)rng_range(g, 92, 108);
    else it->y = (int16_t)rng_range(g, 124, 142);
}

static void mg_resolve(Game *g, MgItem *it)
{
    if (it->kind == ITEM_HEART) {
        g->mg_hearts++;
        g->mg_score += 1;
        g->mg_coins += 1;
        g->mg_combo++;
        g->mg_catch_t = 12;
        g->mg_flash = 4;
        sfx_play(g, SFX_CATCH);
        spawn_pt(g, PT_HEART, it->x, it->y, rng_range(g, -10, 10), -rng_range(g, 14, 26), 34, 2, 0);
        set_pop(g, it->x, it->y - 10, "+1", 0);
    } else if (it->kind == ITEM_STAR) {
        g->mg_stars++;
        g->mg_score += 3;
        g->mg_coins += 3;
        g->mg_combo++;
        g->mg_catch_t = 12;
        g->mg_flash = 5;
        sfx_play(g, SFX_COIN);
        spawn_pt(g, PT_STAR, it->x, it->y, 0, -14, 30, 3, 1);
        spawn_sparkles_at(g, it->x, it->y, 4, 14);
        set_pop(g, it->x, it->y - 10, "+3", 1);
    } else if (it->kind == ITEM_420) {
        g->mg_420++;
        g->mg_score += 7;
        g->mg_coins += 42;
        g->mg_combo += 2;
        g->mg_catch_t = 24;
        g->mg_flash = 12;
        sfx_play(g, SFX_COIN);
        sfx_play(g, SFX_LEVELUP);
        spawn_sparkles_at(g, it->x, it->y, 12, 26);
        spawn_pt(g, PT_HEART, it->x, it->y, rng_range(g, -8, 8), -22, 54, 3, 0);
        set_pop(g, it->x, it->y - 12, "420!", 1);
        say(g, "420!", 5, 55);
    } else {
        g->mg_hits++;
        g->mg_combo = 0;
        g->mg_score -= 2;
        if (g->mg_score < 0) g->mg_score = 0;
        g->mg_stun = 26;
        g->mg_shake = 12;
        sfx_play(g, SFX_HIT);
        spawn_sparkles_at(g, it->x, it->y, 5, 10);
        set_pop(g, it->x, it->y - 10, "아야!", 2);
    }
}

static void leave_play(Game *g)
{
    g->state = ST_ROOM;
    g->state_t = 0;
    g->show_stats = 0;
    g->show_shop = 0;
    g->show_play_picker = 0;
    if (!(g->pet_anim > 0 && g->pet_anim_kind == ANIM_EVOLVE)) {
        if (g->mg_phase == MG_PHASE_RESULT) say(g, "신난다!", 1, 80);
    }
    g->mood = calc_mood(g);
}

static void mg_finish(Game *g)
{
    int gain_happy, gain_xp;
    g->mg_phase = MG_PHASE_RESULT;
    g->mg_t = 0;
    g->play_count++;
    if (g->mg_mode == MG_MODE_JUMP) {
        g->jump_count++;
        if (g->mg_score > g->best_jump) {
            g->best_jump = g->mg_score;
            g->mg_best_flag = 1;
        }
    } else if (g->mg_mode == MG_MODE_MEMORY) {
        g->memory_count++;
        if (g->mg_score > g->best_memory) { g->best_memory = g->mg_score; g->mg_best_flag = 1; }
    } else if (g->mg_mode == MG_MODE_RHYTHM) {
        g->rhythm_count++;
        if (g->mg_score > g->best_rhythm) { g->best_rhythm = g->mg_score; g->mg_best_flag = 1; }
    } else if (g->mg_mode == MG_MODE_RPS) {
        g->rps_count++;
        if (g->mg_score > g->best_rps) { g->best_rps = g->mg_score; g->mg_best_flag = 1; }
    } else if (g->mg_score > g->best_score) {
        g->best_score = g->mg_score;
        g->mg_best_flag = 1;
    }
    g->coins += g->mg_coins;
    g->stars420 += g->mg_420;
    gain_happy = 6 + g->mg_score / 2;
    if (gain_happy > 24) gain_happy = 24;
    g->happy = iclamp(g->happy + gain_happy, 0, 100);
    g->energy = iclamp(g->energy - 12, 0, 100);
    gain_xp = 8 + g->mg_score / 2;
    if (gain_xp > 26) gain_xp = 26;
    sfx_play(g, SFX_RESULT);
    add_xp(g, gain_xp);
    g->mood = calc_mood(g);
    save_now(g);
}

static void mg_try_again(Game *g)
{
    if (g->energy < 15) { sfx_play(g, SFX_DENY); return; }
    sfx_play(g, SFX_CLICK);
    mg_begin(g, g->mg_mode);
}

/* ------------------------------------------------------------ v1.3.0 MEMORY! */

static void memory_flip(Game *g, int idx)
{
    if (idx < 0 || idx >= MEM_CARDS) return;
    if (g->mem_state[idx] != 0) return;
    if (g->mem_flip_a >= 0 && g->mem_flip_b >= 0) return;
    if (g->mem_flip_a < 0) {
        g->mem_flip_a = idx;
        g->mem_state[idx] = 1;
        sfx_play(g, SFX_FLIP);
        return;
    }
    g->mem_flip_b = idx;
    g->mem_state[idx] = 1;
    g->mem_moves++;
    sfx_play(g, SFX_FLIP);
    if (g->mem_card[g->mem_flip_a] == g->mem_card[idx]) {
        int a = g->mem_flip_a, b = g->mem_flip_b;
        g->mem_state[a] = 2;
        g->mem_state[b] = 2;
        g->mem_matched++;
        g->mg_combo++;
        g->mg_score += 5;
        g->mg_coins += 4;
        g->mg_flash = 5;
        g->mem_flip_a = -1;
        g->mem_flip_b = -1;
        g->mem_flip_t = 0;
        sfx_play(g, SFX_MATCH);
        spawn_sparkles_at(g, 128, 100, 5, 50);
        set_pop(g, 128, 120, "+5", 1);
        if (g->mem_matched >= MEM_CARDS / 2) {
            int bonus = (g->mg_t / 60) / 2;
            if (bonus > 0) { g->mg_score += bonus; g->mg_coins += bonus; }
            if (g->mem_moves == MEM_CARDS / 2) { g->mg_score += 10; g->mg_coins += 10; }
            mg_finish(g);
        }
    } else {
        g->mem_flip_t = 36;
        sfx_play(g, SFX_DENY);
    }
}

static void mg_update_memory(Game *g, const GameInput *in)
{
    int col = g->mem_cursor % MEM_COLS;
    int row = g->mem_cursor / MEM_COLS;

    if (g->mem_flip_t > 0) {
        if (--g->mem_flip_t <= 0) {
            if (g->mem_flip_a >= 0) g->mem_state[g->mem_flip_a] = 0;
            if (g->mem_flip_b >= 0) g->mem_state[g->mem_flip_b] = 0;
            g->mem_flip_a = -1;
            g->mem_flip_b = -1;
            g->mg_combo = 0;
        }
    }
    if (g->mem_flip_t <= 0) {
        if (in->keys_down & GK_LEFT) {
            col = (col + MEM_COLS - 1) % MEM_COLS;
            g->mem_cursor = row * MEM_COLS + col;
            sfx_play(g, SFX_MOVE);
        }
        if (in->keys_down & GK_RIGHT) {
            col = (col + 1) % MEM_COLS;
            g->mem_cursor = row * MEM_COLS + col;
            sfx_play(g, SFX_MOVE);
        }
        if (in->keys_down & GK_UP) {
            if (row > 0) { row--; g->mem_cursor = row * MEM_COLS + col; sfx_play(g, SFX_MOVE); }
        }
        if (in->keys_down & GK_DOWN) {
            if (row < MEM_ROWS - 1) { row++; g->mem_cursor = row * MEM_COLS + col; sfx_play(g, SFX_MOVE); }
        }
        if (in->keys_down & (GK_A | GK_START | GK_X)) memory_flip(g, g->mem_cursor);
        if (in->touch_down && g->mg_phase == MG_PHASE_RUN) {
            int i;
            for (i = 0; i < MEM_CARDS; i++) {
                int c = i % MEM_COLS, rr = i / MEM_COLS;
                int x = MEM_X0 + c * (MEM_CARD_W + MEM_GAP_X);
                int y = MEM_Y0 + rr * (MEM_CARD_H + MEM_GAP_Y);
                if (in->tx >= x && in->tx < x + MEM_CARD_W && in->ty >= y && in->ty < y + MEM_CARD_H) {
                    g->mem_cursor = i;
                    memory_flip(g, i);
                    break;
                }
            }
        }
    }
    if (g->mg_phase == MG_PHASE_RESULT) return;
    if (--g->mg_t <= 0) mg_finish(g);
}

/* ------------------------------------------------------------ v1.3.0 RHYTHM TAP! */

static void rhythm_hit(Game *g)
{
    int i, best = -1, bestd = 1000;
    for (i = 0; i < RHY_NOTES; i++) {
        const MgNote *n = &g->rhy_notes[i];
        int d;
        if (!n->alive || n->judged) continue;
        d = iabs(n->y - RHY_JUDGE_Y);
        if (d < bestd) { bestd = d; best = i; }
    }
    if (best < 0 || bestd > 20) return;
    {
        MgNote *n = &g->rhy_notes[best];
        n->judged = 1;
        n->alive = 0;
        g->mg_combo++;
        if (g->mg_combo > g->rhy_max_combo) g->rhy_max_combo = g->mg_combo;
        g->rhy_fever = g->mg_combo >= RHY_FEVER_COMBO;
        g->rhy_hit_flash = 6;
        if (bestd <= 8) {
            int sc = 3, co = 3;
            if (n->kind) { sc = 7; co = 20; g->mg_420++; }
            if (g->rhy_fever) { sc *= 2; co *= 2; }
            g->rhy_perfect++;
            g->mg_score += sc;
            g->mg_coins += co;
            g->rhy_judge_kind = 1;
            g->rhy_judge_t = 26;
            sfx_play(g, SFX_PERFECT);
            spawn_sparkles_at(g, 128, RHY_JUDGE_Y, 4, 18);
        } else {
            int sc = 1, co = 1;
            if (n->kind) { sc = 3; co = 10; }
            if (g->rhy_fever) { sc *= 2; co *= 2; }
            g->rhy_good++;
            g->mg_score += sc;
            g->mg_coins += co;
            g->rhy_judge_kind = 2;
            g->rhy_judge_t = 26;
            sfx_play(g, SFX_GOOD);
        }
        if (g->rhy_fever) sfx_play(g, SFX_FEVER);
        g->mg_flash = g->rhy_fever ? 6 : 3;
    }
}

static void mg_update_rhythm(Game *g, const GameInput *in)
{
    int i, slot = -1;
    if (g->rhy_judge_t > 0) g->rhy_judge_t--;
    if (g->rhy_hit_flash > 0) g->rhy_hit_flash--;

    if (--g->rhy_spawn_t <= 0) {
        for (i = 0; i < RHY_NOTES; i++) {
            if (!g->rhy_notes[i].alive) { slot = i; break; }
        }
        if (slot >= 0) {
            MgNote *n = &g->rhy_notes[slot];
            int beat = g->rhy_beat++;
            n->alive = 1;
            n->judged = 0;
            n->y = -14;
            n->kind = (beat > 0 && (beat % 8) == 0) ? 1 : 0;
        }
        g->rhy_spawn_t = RHY_BEAT;
    }

    for (i = 0; i < RHY_NOTES; i++) {
        MgNote *n = &g->rhy_notes[i];
        if (!n->alive || n->judged) continue;
        n->y = (int16_t)(n->y + 3);
        if (n->y > RHY_JUDGE_Y + 22) {
            n->alive = 0;
            g->rhy_miss++;
            g->mg_combo = 0;
            g->rhy_fever = 0;
            g->rhy_judge_kind = 3;
            g->rhy_judge_t = 22;
            sfx_play(g, SFX_MISS);
        }
    }

    if (in->keys_down & (GK_A | GK_UP | GK_X)) rhythm_hit(g);
    if (in->touch_down && in->ty >= 60 && in->ty <= 180) rhythm_hit(g);

    if (--g->mg_t <= 0) { g->rhy_fever = 0; mg_finish(g); }
}

/* ------------------------------------------------------------ v1.3.0 ROCK-PAPER-SCISSORS! */

static void mg_update_rps(Game *g, const GameInput *in)
{
    int pick = -1, i;
    if (g->rps_reveal_t > 0) {
        if (--g->rps_reveal_t <= 0) {
            if (g->rps_round >= RPS_ROUNDS) {
                if (g->rps_win >= 4) {
                    g->mg_score += 10;
                    g->mg_coins += 20;
                    set_pop(g, 128, 110, "압승 보너스!", 1);
                }
                mg_finish(g);
            }
        }
        return;
    }
    if (in->keys_down & GK_LEFT) { g->rps_pick = (g->rps_pick + 2) % 3; sfx_play(g, SFX_MOVE); }
    if (in->keys_down & GK_RIGHT) { g->rps_pick = (g->rps_pick + 1) % 3; sfx_play(g, SFX_MOVE); }
    if (in->keys_down & (GK_A | GK_START)) pick = g->rps_pick;
    if (in->touch_down) {
        for (i = 0; i < 3; i++) {
            int bx = RPS_BTN_X0 + i * (RPS_BTN_W + RPS_BTN_GAP);
            if (in->tx >= bx && in->tx < bx + RPS_BTN_W &&
                in->ty >= RPS_BTN_Y && in->ty < RPS_BTN_Y + RPS_BTN_H) {
                g->rps_pick = i;
                pick = i;
                break;
            }
        }
    }
    if (pick < 0) return;
    g->rps_my = pick;
    g->rps_ai = rng_range(g, 0, 2);
    if (g->rps_my == g->rps_ai) {
        g->rps_draw++;
        g->rps_streak = 0;
        g->rps_result = 1;
        g->mg_score += 2;
        g->mg_coins += 1;
        sfx_play(g, SFX_CLICK);
    } else if ((g->rps_my == 0 && g->rps_ai == 2) ||
               (g->rps_my == 1 && g->rps_ai == 0) ||
               (g->rps_my == 2 && g->rps_ai == 1)) {
        g->rps_win++;
        g->rps_streak++;
        g->rps_result = 0;
        g->mg_score += 10;
        g->mg_coins += 8;
        sfx_play(g, SFX_WIN);
        if (g->rps_streak >= 3) {
            g->mg_score += 7;
            g->mg_coins += 42;
            g->mg_420++;
            set_pop(g, 128, 96, "3연승 420!", 1);
            sfx_play(g, SFX_COIN);
        }
    } else {
        g->rps_lose++;
        g->rps_streak = 0;
        g->rps_result = 2;
        sfx_play(g, SFX_LOSE);
    }
    g->mg_flash = g->rps_result == 0 ? 6 : 0;
    g->rps_round++;
    g->rps_reveal_t = RPS_REVEAL_FRAMES;
}

static void mg_update(Game *g, const GameInput *in)
{
    int i;
    update_particles(g);
    if (g->mg_flash > 0) g->mg_flash--;
    if (g->mg_shake > 0) g->mg_shake--;
    if (g->mg_catch_t > 0) g->mg_catch_t--;

    if (in->keys_down & GK_B) {
        if (g->mg_phase == MG_PHASE_RESULT) sfx_play(g, SFX_CLICK);
        leave_play(g);
        return;
    }

    if (g->mg_phase == MG_PHASE_COUNT) {
        if (--g->mg_t <= 0) {
            g->mg_phase = MG_PHASE_RUN;
            if (g->mg_mode == MG_MODE_MEMORY) g->mg_t = MEM_FRAMES;
            else if (g->mg_mode == MG_MODE_RPS) g->mg_t = 0;
            else g->mg_t = MG_RUN_FRAMES;
            g->mg_spawn_t = 20;
            g->jump_spawn_t = 34;
            g->jump_speed = 2;
            if (g->mg_mode == MG_MODE_RHYTHM) { g->rhy_spawn_t = 0; g->rhy_beat = 0; }
            if (g->mg_mode == MG_MODE_RPS) { g->rps_round = 0; g->rps_reveal_t = 0; }
            sfx_play(g, SFX_GAMEON);
        }
        return;
    }

    if (g->mg_phase == MG_PHASE_RUN) {
        if (g->mg_mode == MG_MODE_MEMORY) { mg_update_memory(g, in); return; }
        if (g->mg_mode == MG_MODE_RHYTHM) { mg_update_rhythm(g, in); return; }
        if (g->mg_mode == MG_MODE_RPS) { mg_update_rps(g, in); return; }
        if (g->mg_mode == MG_MODE_JUMP) {
            int prog = MG_RUN_FRAMES - g->mg_t;
            int ph, feet, pcy;

            g->jump_speed = 2 + (prog * 2) / MG_RUN_FRAMES;
            if (g->jump_speed < 2) g->jump_speed = 2;
            if (g->jump_speed > 3) g->jump_speed = 3;

            if (g->mg_stun > 0) {
                g->mg_stun--;
            } else if ((in->keys_down & (GK_A | GK_UP | GK_X)) || in->touch_down) {
                if (g->jump_jumps < 2) {
                    g->jump_v8 = (g->jump_jumps == 0) ? JUMP_VEL : JUMP_VEL2;
                    g->jump_jumps++;
                    sfx_play(g, SFX_JUMP);
                    spawn_sparkles_at(g, JUMP_PET_X, MG_FLOOR_Y - g->jump_h8 / 8, 3, 10);
                }
            }

            g->jump_v8 -= JUMP_GRAVITY;
            g->jump_h8 += g->jump_v8;
            if (g->jump_h8 <= 0) {
                g->jump_h8 = 0;
                g->jump_v8 = 0;
                g->jump_jumps = 0;
            }
            if (g->jump_h8 > 100 * 8) g->jump_h8 = 100 * 8;

            if (--g->jump_spawn_t <= 0) {
                int interval = 64 - (prog * 18) / MG_RUN_FRAMES;
                g->jump_spawn_t = interval + rng_range(g, -6, 6);
                if (g->jump_spawn_t < 34) g->jump_spawn_t = 34;
                jump_spawn_item(g);
            }

            ph = (g->stage == PET_BABY) ? 25 : (g->stage == PET_KID ? 31 : 35);
            feet = MG_FLOOR_Y - g->jump_h8 / 8;
            pcy = feet - ph / 2;
            for (i = 0; i < MG_ITEMS; i++) {
                MgItem *it = &g->mg_items[i];
                if (!it->alive) continue;
                it->x = (int16_t)(it->x - g->jump_speed);
                it->phase++;
                if (it->x < -24) { it->alive = 0; continue; }
                if (it->kind == ITEM_CLOUD || it->kind == ITEM_BUG) {
                    int clear = (it->kind == ITEM_CLOUD) ? 15 : 10;
                    if (g->mg_stun <= 0 && iabs(it->x - JUMP_PET_X) <= 16 && g->jump_h8 < clear * 8) {
                        mg_resolve(g, it);
                        it->alive = 0;
                        continue;
                    }
                } else if (iabs(it->x - JUMP_PET_X) <= 19 && iabs(it->y - pcy) <= 22) {
                    mg_resolve(g, it);
                    it->alive = 0;
                    continue;
                }
            }
            if (--g->mg_t <= 0) mg_finish(g);
            return;
        }

        /* CATCH! movement */
        if (g->mg_stun > 0) {
            g->mg_stun--;
        } else {
            if (in->touch) {
                int nx = MG_PET_MINX + (in->tx * (MG_PET_MAXX - MG_PET_MINX)) / 255;
                g->mg_pet_x += (nx - g->mg_pet_x) / 2;
            }
            if (in->keys_held & GK_LEFT) g->mg_pet_x -= 3;
            if (in->keys_held & GK_RIGHT) g->mg_pet_x += 3;
            if (g->mg_pet_x < MG_PET_MINX) g->mg_pet_x = MG_PET_MINX;
            if (g->mg_pet_x > MG_PET_MAXX) g->mg_pet_x = MG_PET_MAXX;
        }

        /* spawn */
        if (--g->mg_spawn_t <= 0) {
            int prog = MG_RUN_FRAMES - g->mg_t;
            int interval = 38 - (prog * 20) / MG_RUN_FRAMES;
            g->mg_spawn_t = interval + rng_range(g, -4, 4);
            if (g->mg_spawn_t < 8) g->mg_spawn_t = 8;
            mg_spawn_item(g);
        }

        /* items */
        for (i = 0; i < MG_ITEMS; i++) {
            MgItem *it = &g->mg_items[i];
            if (!it->alive) continue;
            it->y = (int16_t)(it->y + it->vy8 / 8);
            it->phase++;
            if (it->y >= MG_CATCH_Y && it->y <= MG_CATCH_Y + 24 && iabs(it->x - g->mg_pet_x) <= 20) {
                mg_resolve(g, it);
                it->alive = 0;
                continue;
            }
            if (it->y > 196) it->alive = 0;
        }

        if (--g->mg_t <= 0) mg_finish(g);
        return;
    }

    /* result phase */
    if (in->touch_down) {
        if (in->tx >= MG_AGAIN_X && in->tx < MG_AGAIN_X + MG_AGAIN_W &&
            in->ty >= MG_AGAIN_Y && in->ty < MG_AGAIN_Y + MG_AGAIN_H) {
            mg_try_again(g);
            return;
        }
        if (in->tx >= MG_DONE_X && in->tx < MG_DONE_X + MG_DONE_W &&
            in->ty >= MG_DONE_Y && in->ty < MG_DONE_Y + MG_DONE_H) {
            sfx_play(g, SFX_CLICK);
            leave_play(g);
            return;
        }
    }
    if (in->keys_down & (GK_A | GK_START)) {
        mg_try_again(g);
        return;
    }
}

/* ============================================================ room update */

/* ============================================================ SHOP logic */

static int shop_item_count(int tab)
{
    if (tab == SHOP_TAB_ACC) return ACC_COUNT;
    if (tab == SHOP_TAB_THEME) return THEME_COUNT;
    if (tab == SHOP_TAB_FURN) return FURN_COUNT;
    return 2;
}

static void open_shop(Game *g)
{
    g->show_shop = 1;
    g->show_stats = 0;
    g->show_play_picker = 0;
    g->stats_confirm = 0;
    g->shop_tab = SHOP_TAB_ACC;
    g->shop_sel = 0;
    g->shop_msg_t = 0;
    g->shop_msg[0] = 0;
    sfx_play(g, SFX_CLICK);
}

static void shop_set_tab(Game *g, int tab)
{
    if (tab < 0) tab = SHOP_TAB_COUNT - 1;
    if (tab >= SHOP_TAB_COUNT) tab = 0;
    if (g->shop_tab != tab) {
        g->shop_tab = tab;
        g->shop_sel = 0;
        g->shop_msg_t = 0;
        sfx_play(g, SFX_MOVE);
    }
}

static void shop_move(Game *g, int dx, int dy)
{
    int count = shop_item_count(g->shop_tab);
    int cols = (g->shop_tab == SHOP_TAB_TREAT) ? 1 : 2;
    int rows = (count + cols - 1) / cols;
    int sel = g->shop_sel;
    int row = sel / cols, col = sel % cols, ns;

    if (dx != 0) {
        col = (col + dx + cols) % cols;
        ns = row * cols + col;
        if (ns >= count) ns = row * cols;
    } else if (dy != 0) {
        row += dy;
        if (row < 0) row = rows - 1;
        if (row >= rows) row = 0;
        ns = row * cols + col;
        if (ns >= count) ns = count - 1;
    } else {
        return;
    }
    if (ns < 0) ns = 0;
    if (ns != g->shop_sel) {
        g->shop_sel = ns;
        sfx_play(g, SFX_MOVE);
    }
}

static void shop_activate(Game *g)
{
    int tab = g->shop_tab, idx = g->shop_sel;
    int price = game_shop_price(tab, idx);

    if (tab == SHOP_TAB_ACC) {
        int acc = shop_acc_ids[idx];
        if (acc == ACC_NONE) {
            if (g->wear_accessory != 0) {
                g->wear_accessory = 0;
                g->shop_msg_t = 90;
                shop_say(g, "기본 스타일!", 90);
                sfx_play(g, SFX_BUY);
                save_now(g);
            } else {
                shop_say(g, "이미 기본!", 90);
                sfx_play(g, SFX_CLICK);
            }
            return;
        }
        if (!(g->acc_unlocked & (1u << acc))) {
            if (g->coins < price) {
                shop_say(g, "코인 부족!", 90);
                sfx_play(g, SFX_DENY);
                return;
            }
            g->coins -= price;
            g->acc_unlocked |= (1u << acc);
            g->wear_accessory = acc;
            shop_say(g, "구매 & 착용!", 110);
            sfx_play(g, SFX_BUY);
            sfx_play(g, SFX_COIN);
            spawn_sparkles_at(g, 128, 96, 10, 32);
            spawn_hearts(g, 128, 100, 3);
            save_now(g);
            return;
        }
        if (g->wear_accessory == acc) {
            shop_say(g, "이미 착용 중", 90);
            sfx_play(g, SFX_CLICK);
            return;
        }
        g->wear_accessory = acc;
        shop_say(g, "잘 어울려!", 90);
        sfx_play(g, SFX_BUY);
        save_now(g);
        return;
    }

    if (tab == SHOP_TAB_THEME) {
        if (!(g->theme_unlocked & (1u << idx))) {
            if (g->coins < price) {
                shop_say(g, "코인 부족!", 90);
                sfx_play(g, SFX_DENY);
                return;
            }
            g->coins -= price;
            g->theme_unlocked |= (1u << idx);
            g->theme = idx;
            shop_say(g, "새 방 테마!", 110);
            sfx_play(g, SFX_BUY);
            sfx_play(g, SFX_COIN);
            spawn_sparkles_at(g, 128, 98, 12, 40);
            save_now(g);
            return;
        }
        if (g->theme == idx) {
            shop_say(g, "이미 사용 중", 90);
            sfx_play(g, SFX_CLICK);
            return;
        }
        g->theme = idx;
        shop_say(g, "방 테마 적용!", 90);
        sfx_play(g, SFX_BUY);
        save_now(g);
        return;
    }

    if (tab == SHOP_TAB_FURN) {
        if (!(g->furn_unlocked & (1u << idx))) {
            if (g->coins < price) {
                shop_say(g, "코인 부족!", 90);
                sfx_play(g, SFX_DENY);
                return;
            }
            g->coins -= price;
            g->furn_unlocked |= (1u << idx);
            g->furn_placed |= (1u << idx);
            shop_say(g, "새 가구! 배치!", 110);
            sfx_play(g, SFX_BUY);
            sfx_play(g, SFX_COIN);
            spawn_sparkles_at(g, 128, 110, 10, 40);
            save_now(g);
            return;
        }
        if (g->furn_placed & (1u << idx)) {
            g->furn_placed &= ~(1u << idx);
            shop_say(g, "가구 치움!", 90);
            sfx_play(g, SFX_BUY);
        } else {
            g->furn_placed |= (1u << idx);
            shop_say(g, "가구 배치!", 90);
            sfx_play(g, SFX_BUY);
        }
        save_now(g);
        return;
    }

    /* TREAT: buy & feed right away */
    if (g->stage < PET_BABY) { shop_say(g, "알 먼저 깨워!", 100); sfx_play(g, SFX_DENY); return; }
    if (g->sleeping) { shop_say(g, "쿨쿨... 먼저 깨워!", 100); sfx_play(g, SFX_DENY); return; }
    if (g->food >= 96) { shop_say(g, "배불러 못 먹어!", 100); sfx_play(g, SFX_DENY); return; }
    if (g->coins < price) { shop_say(g, "코인 부족!", 100); sfx_play(g, SFX_DENY); return; }

    g->coins -= price;
    g->total_feeds++;
    g->snack_kind = (idx == 0) ? 1 : 2;
    g->pet_anim = 90;
    g->pet_anim_kind = ANIM_EAT;
    if (idx == 0) {
        g->food = iclamp(g->food + 35, 0, 100);
        g->happy = iclamp(g->happy + 15, 0, 100);
        shop_say(g, "냠냠! 딸기 케이크!", 110);
        sfx_play(g, SFX_FEED);
        spawn_hearts(g, 128, 98, 4);
        care_after(g, 0);
    } else {
        g->food = iclamp(g->food + 42, 0, 100);
        g->happy = iclamp(g->happy + 20, 0, 100);
        g->stars420++;
        shop_say(g, "420 황금 부스트!", 110);
        sfx_play(g, SFX_FEED);
        sfx_play(g, SFX_COIN);
        sfx_play(g, SFX_LEVELUP);
        spawn_sparkles_at(g, 128, 104, 14, 34);
        spawn_hearts(g, 128, 96, 5);
        add_xp(g, 15);
        care_after(g, 0);
    }
    if (!(g->pet_anim > 0 && g->pet_anim_kind == ANIM_EVOLVE)) say(g, "냠냠!", 4, 80);
    save_now(g);
}

static int shop_tab_hit(const GameInput *in)
{
    int i;
    for (i = 0; i < SHOP_TAB_COUNT; i++) {
        int tx = SHOP_TAB_X + i * (SHOP_TAB_W + SHOP_TAB_GAP);
        if (in->tx >= tx && in->tx < tx + SHOP_TAB_W &&
            in->ty >= SHOP_TAB_Y && in->ty < SHOP_TAB_Y + SHOP_TAB_H) return i;
    }
    return -1;
}

static int shop_card_hit(const Game *g, const GameInput *in)
{
    int count = shop_item_count(g->shop_tab), i;
    if (g->shop_tab == SHOP_TAB_ACC || g->shop_tab == SHOP_TAB_FURN) {
        int page = (g->shop_tab == SHOP_TAB_ACC) ? g->shop_sel / SHOP_ACC_PAGE : 0;
        int base = page * SHOP_ACC_PAGE;
        for (i = 0; i < SHOP_ACC_PAGE; i++) {
            int idx = base + i;
            int col = i & 1, row = i >> 1;
            int x = SHOP_CARD_X0 + col * (SHOP_CARD_CW + SHOP_CARD_GAP);
            int y = 68 + row * 29;
            if (idx >= count) break;
            if (in->tx >= x && in->tx < x + SHOP_CARD_CW && in->ty >= y && in->ty < y + 26) return idx;
        }
        return -1;
    }
    for (i = 0; i < count; i++) {
        int x, y, w, h;
        if (g->shop_tab == SHOP_TAB_THEME) {
            int col = i & 1, row = i >> 1;
            x = SHOP_CARD_X0 + col * (SHOP_CARD_CW + SHOP_CARD_GAP);
            y = 68 + row * 43; w = SHOP_CARD_CW; h = 39;
        } else {
            x = 8; y = 68 + i * 43; w = 238; h = 39;
        }
        if (in->tx >= x && in->tx < x + w && in->ty >= y && in->ty < y + h) return i;
    }
    return -1;
}

static void update_shop(Game *g, const GameInput *in)
{
    if (in->keys_down & GK_B) {
        sfx_play(g, SFX_CLICK);
        g->show_shop = 0;
        return;
    }
    if (in->keys_down & GK_R) shop_set_tab(g, g->shop_tab + 1);
    if (in->keys_down & GK_L) shop_set_tab(g, g->shop_tab - 1);
    if (g->shop_tab == SHOP_TAB_ACC && (in->keys_down & (GK_X | GK_Y))) {
        int pages = (ACC_COUNT + SHOP_ACC_PAGE - 1) / SHOP_ACC_PAGE;
        int page = g->shop_sel / SHOP_ACC_PAGE;
        int np = page + ((in->keys_down & GK_Y) ? 1 : -1);
        if (np < 0) np = pages - 1;
        if (np >= pages) np = 0;
        if (np != page) {
            g->shop_sel = np * SHOP_ACC_PAGE;
            sfx_play(g, SFX_MOVE);
        }
        return;
    }
    if (in->keys_down & GK_LEFT) shop_move(g, -1, 0);
    if (in->keys_down & GK_RIGHT) shop_move(g, 1, 0);
    if (in->keys_down & GK_UP) shop_move(g, 0, -1);
    if (in->keys_down & GK_DOWN) shop_move(g, 0, 1);
    if (in->keys_down & GK_A) { shop_activate(g); return; }

    if (in->touch_down) {
        if (in->tx >= SHOP_CLOSE_X && in->tx < SHOP_CLOSE_X + SHOP_CLOSE_W &&
            in->ty >= SHOP_CLOSE_Y && in->ty < SHOP_CLOSE_Y + SHOP_CLOSE_H) {
            sfx_play(g, SFX_CLICK);
            g->show_shop = 0;
            return;
        }
        if (g->shop_tab == SHOP_TAB_ACC) {
            int pages = (ACC_COUNT + SHOP_ACC_PAGE - 1) / SHOP_ACC_PAGE;
            int page = g->shop_sel / SHOP_ACC_PAGE;
            if (pages > 1 && in->ty >= SHOP_PREV_Y && in->ty < SHOP_PREV_Y + SHOP_PREV_H) {
                if (in->tx >= SHOP_PREV_X && in->tx < SHOP_PREV_X + SHOP_PREV_W) {
                    int np = page > 0 ? page - 1 : pages - 1;
                    g->shop_sel = np * SHOP_ACC_PAGE;
                    sfx_play(g, SFX_MOVE);
                    return;
                }
                if (in->tx >= SHOP_NEXT_X && in->tx < SHOP_NEXT_X + SHOP_NEXT_W) {
                    int np = page < pages - 1 ? page + 1 : 0;
                    g->shop_sel = np * SHOP_ACC_PAGE;
                    sfx_play(g, SFX_MOVE);
                    return;
                }
            }
        }
        if (in->tx >= SHOP_ACT_X && in->tx < SHOP_ACT_X + SHOP_ACT_W &&
            in->ty >= SHOP_ACT_Y && in->ty < SHOP_ACT_Y + SHOP_ACT_H) {
            shop_activate(g);
            return;
        }
        {
            int tab = shop_tab_hit(in);
            if (tab >= 0) { shop_set_tab(g, tab); return; }
        }
        {
            int hit = shop_card_hit(g, in);
            if (hit >= 0) {
                if (g->shop_sel == hit) shop_activate(g);
                else { g->shop_sel = hit; sfx_play(g, SFX_MOVE); }
                return;
            }
        }
    }
}

/* ============================================================ PLAY picker logic */

static void picker_move(Game *g, int dx, int dy)
{
    int col = g->play_pick % 3, row = g->play_pick / 3;
    int n;
    col += dx;
    if (col < 0) col = 2;
    if (col > 2) col = 0;
    row += dy;
    if (row < 0) row = 1;
    if (row > 1) row = 0;
    n = row * 3 + col;
    if (n >= MG_MODE_COUNT) n = MG_MODE_COUNT - 1;
    if (n != g->play_pick) {
        g->play_pick = n;
        sfx_play(g, SFX_MOVE);
    }
}

static void update_play_picker(Game *g, const GameInput *in)
{
    if (in->keys_down & (GK_B | GK_X)) {
        sfx_play(g, SFX_CLICK);
        g->show_play_picker = 0;
        return;
    }
    if (in->keys_down & GK_LEFT) picker_move(g, -1, 0);
    if (in->keys_down & GK_RIGHT) picker_move(g, 1, 0);
    if (in->keys_down & GK_UP) picker_move(g, 0, -1);
    if (in->keys_down & GK_DOWN) picker_move(g, 0, 1);
    if (in->keys_down & (GK_A | GK_START)) {
        int mode = g->play_pick;
        if (mode < 0 || mode >= MG_MODE_COUNT) mode = MG_MODE_CATCH;
        if (g->energy < 15) { sfx_play(g, SFX_DENY); g->show_play_picker = 0; return; }
        g->show_play_picker = 0;
        sfx_play(g, SFX_CLICK);
        mg_begin(g, mode);
        return;
    }
    if (in->touch_down) {
        int i;
        for (i = 0; i < MG_MODE_COUNT; i++) {
            int col = i % 3, row = i / 3;
            int x = PP_X0 + col * (PP_CARD_W + PP_GAP_X);
            int y = PP_Y0 + row * (PP_CARD_H + PP_GAP_Y);
            if (in->tx >= x && in->tx < x + PP_CARD_W &&
                in->ty >= y && in->ty < y + PP_CARD_H &&
                in->ty < PP_CANCEL_Y) {
                g->show_play_picker = 0;
                sfx_play(g, SFX_CLICK);
                mg_begin(g, i);
                return;
            }
        }
        if (in->tx >= PP_CANCEL_X && in->tx < PP_CANCEL_X + PP_CANCEL_W &&
            in->ty >= PP_CANCEL_Y && in->ty < PP_CANCEL_Y + PP_CANCEL_H) {
            sfx_play(g, SFX_CLICK);
            g->show_play_picker = 0;
            return;
        }
    }
}

/* ============================================================ attic gift event */

static void gift_spawn(Game *g)
{
    int dir = rng_range(g, 0, 1) ? 1 : -1;
    g->gift_active = 1;
    g->gift_kind = (rng_range(g, 0, 3) == 0) ? 1 : 0;
    g->gift_x = dir > 0 ? -24 : 280;
    g->gift_y = rng_range(g, 82, 130);
    g->gift_vx = dir;
    g->gift_t = 360;
}

static void gift_pop(Game *g)
{
    int i, bonus;
    if (!g->gift_active) return;
    g->gift_active = 0;
    g->gift_t = 0;
    if (g->gift_kind == 1) {
        bonus = 42;
        g->coins += bonus;
        g->happy = iclamp(g->happy + 8, 0, 100);
        say(g, "420!", 5, 70);
        set_pop(g, 128, 100, "잭팟!", 1);
        sfx_play(g, SFX_COIN);
        sfx_play(g, SFX_LEVELUP);
    } else {
        bonus = rng_range(g, 15, 25);
        g->coins += bonus;
        g->happy = iclamp(g->happy + 5, 0, 100);
        say(g, "선물이다!", 1, 70);
        set_pop(g, 128, 100, "선물!", 1);
        sfx_play(g, SFX_GIFT);
    }
    spawn_hearts(g, 128, 110, 5);
    spawn_sparkles_at(g, 128, 112, 14, 46);
    /* fall-away confetti */
    for (i = 0; i < 18; i++) {
        spawn_pt(g, PT_CRUMB, 128 + rng_range(g, -34, 34), 112 + rng_range(g, -14, 14),
                 rng_range(g, -18, 18), -rng_range(g, 18, 38), rng_range(g, 36, 60),
                 rng_range(g, 1, 2), rng_range(g, 0, 1));
    }
    g->gift_timer = 1800 + rng_range(g, 0, 900);     /* 30..45 seconds */
    save_mark(g);
}

static void update_gift_idle(Game *g)
{
    if (g->gift_active) {
        g->gift_x += g->gift_vx;
        if (--g->gift_t <= 0 || g->gift_x < -36 || g->gift_x > 296) {
            g->gift_active = 0;
            g->gift_t = 0;
            g->gift_timer = 1800 + rng_range(g, 0, 900);
        }
    } else if (g->stage >= PET_BABY && !g->sleeping) {
        if (g->gift_timer > 0) g->gift_timer--;
        if (g->gift_timer <= 0) gift_spawn(g);
    }
}

/* ------------------------------------------------------------ v1.3.0 weather */

static void weather_set(Game *g, int w)
{
    if (w < 0 || w >= WTH_COUNT) w = WTH_CLEAR;
    g->weather = w;
    g->weather_seen |= (1u << w);
}

static void weather_cycle(Game *g)
{
    weather_set(g, (g->weather + 1) % WTH_COUNT);
    g->weather_mode = 1;
    g->weather_t = 1800;
    sfx_play(g, SFX_WEATHER);
    save_mark(g);
}

static void weather_update(Game *g)
{
    if (g->weather_mode) return;
    if (g->weather_t > 0) g->weather_t--;
    if (g->weather_t > 0) return;
    {
        int r = rng_range(g, 0, 99);
        int nw = (r < 35) ? WTH_CLEAR : 1 + (r - 35) % (WTH_COUNT - 1);
        if (nw == g->weather) nw = (nw + 1) % WTH_COUNT;
        weather_set(g, nw);
        g->weather_t = 1500 + rng_range(g, 0, 900);   /* 25..40 seconds */
        save_mark(g);
    }
}

/* ============================================================ v1.4.0 app gallery & passive income logic */

static void open_owner_menu(Game *g);   /* name menu logic below */
static void app_toast(Game *g, const char *s)
{
    str_copy(g->app_msg, s);
    g->app_msg_t = 150;
}

/* register a freshly named product in the gallery (empty slot first, then
 * FIFO overwrite of the oldest slot; product_count keeps growing) */
static void app_add_product(Game *g, const char *name, int kind)
{
    AppSlot *a;
    int i;
    if (g->app_count < 0) g->app_count = 0;
    if (g->app_count > APP_SLOTS) g->app_count = APP_SLOTS;
    if (g->app_count < APP_SLOTS) {
        a = &g->apps[g->app_count++];
    } else {
        for (i = 1; i < APP_SLOTS; i++) g->apps[i - 1] = g->apps[i];
        a = &g->apps[APP_SLOTS - 1];
    }
    *a = (AppSlot){ 0 };
    name_copy_bounded(a->name, (int)sizeof(a->name), name);
    a->kind = (uint8_t)((kind >= 0 && kind < APP_KIND_COUNT) ? kind : 0);
    a->ver = 1;
    a->stars = 2;
    a->downloads = 0;
    a->earned = 0;
    if (g->app_count > 0 && g->app_sel >= g->app_count) g->app_sel = g->app_count - 1;
}

/* one 15 s passive-income tick over every owned app */
static void app_income_tick(Game *g)
{
    int i, dl = 0, coins = 0;
    for (i = 0; i < g->app_count && i < APP_SLOTS; i++) {
        AppSlot *a = &g->apps[i];
        int d = app_cycle_downloads(a);
        int c = app_cycle_coins(a);
        a->downloads = iclamp(a->downloads + d, 0, APP_DOWNLOADS_MAX);
        a->earned = iclamp(a->earned + c, 0, APP_EARNED_MAX);
        dl += d;
        coins += c;
    }
    g->app_total_downloads = iclamp(g->app_total_downloads + dl, 0, APP_TOTAL_MAX);
    g->app_total_earned = iclamp(g->app_total_earned + coins, 0, APP_TOTAL_MAX);
    if (coins > 0) g->app_unclaimed = iclamp(g->app_unclaimed + coins, 0, APP_UNCLAIMED_MAX);
    save_mark(g);
}

/* called on every awake ST_ROOM frame (60 Hz): earns once per APP_INCOME_FRAMES */
static void app_income_update(Game *g)
{
    if (g->sleeping || g->stage < PET_BABY || g->app_count <= 0) {
        if (g->app_income_t <= 0 || g->app_income_t > APP_INCOME_FRAMES) g->app_income_t = APP_INCOME_FRAMES;
        return;
    }
    if (g->app_income_t > APP_INCOME_FRAMES) g->app_income_t = APP_INCOME_FRAMES;
    if (g->app_income_t > 0) g->app_income_t--;
    if (g->app_income_t > 0) return;
    g->app_income_t = APP_INCOME_FRAMES;
    app_income_tick(g);
}

static void app_claim(Game *g)
{
    char buf[SBUF_CAP];
    int m = g->app_unclaimed;
    if (m <= 0) {
        app_toast(g, "받을 수익 없음");
        sfx_play(g, SFX_DENY);
        return;
    }
    g->coins = iclamp(g->coins + m, 0, 9999999);
    g->app_unclaimed = 0;
    str_copy(buf, "수익 +");
    str_cat_int(buf, m);
    str_cat(buf, " 코인!");
    app_toast(g, buf);
    say(g, buf, 5, 180);
    set_pop(g, 128, 96, "수령!", 1);
    spawn_sparkles_at(g, 128, 100, 22, 44);
    spawn_hearts(g, 128, 108, 5);
    sfx_play(g, SFX_COIN);
    sfx_play(g, SFX_LEVELUP);
    save_now(g);
}

static int app_upgrade_selected(Game *g)
{
    AppSlot *a;
    char buf[SBUF_CAP];
    int cost, bonus;
    if (g->app_count <= 0 || g->app_sel < 0 || g->app_sel >= g->app_count) {
        sfx_play(g, SFX_DENY);
        return 0;
    }
    a = &g->apps[g->app_sel];
    if (a->ver >= APP_VER_MAX) {
        app_toast(g, "최고 버전!");
        sfx_play(g, SFX_DENY);
        return 0;
    }
    cost = app_upgrade_cost(a->ver);
    if (g->coins < cost) {
        app_toast(g, "코인 부족!");
        sfx_play(g, SFX_DENY);
        return 0;
    }
    g->coins -= cost;
    a->ver++;
    if (a->stars < 5) a->stars++;
    bonus = 20 + 15 * (int)a->ver;
    a->downloads = iclamp(a->downloads + bonus, 0, APP_DOWNLOADS_MAX);
    g->app_total_downloads = iclamp(g->app_total_downloads + bonus, 0, APP_TOTAL_MAX);
    str_copy(buf, a->name);
    str_cat(buf, " v1.");
    str_cat_int(buf, (int)a->ver - 1);
    str_cat(buf, " 업데이트!");
    app_toast(g, buf);
    say(g, buf, 5, 170);
    set_pop(g, 128, 96, "업데이트!", 1);
    spawn_sparkles_at(g, 128, 100, 14, 34);
    sfx_play(g, SFX_LEVELUP);
    sfx_play(g, SFX_COIN);
    save_now(g);
    return 1;
}

static void app_move_sel(Game *g, int delta)
{
    int n = g->app_count;
    if (n <= 0) { g->app_sel = 0; return; }
    if (n > APP_SLOTS) n = APP_SLOTS;
    g->app_sel = ((g->app_sel + delta) % n + n) % n;
    sfx_play(g, SFX_MOVE);
}

static void stats_set_page(Game *g, int p)
{
    p %= ST_PAGE_COUNT;
    if (p < 0) p += ST_PAGE_COUNT;
    if (p != g->stats_page) {
        g->stats_page = p;
        g->stats_confirm = 0;
        if (p == 3 && g->app_count > 0 && g->app_sel >= g->app_count) g->app_sel = g->app_count - 1;
        sfx_play(g, SFX_MOVE);
    }
}

/* tab hit test for the 4 stats tabs (상태 / 업적 / 도감 / 앱) */
static int stats_tab_hit(const GameInput *in)
{
    int i;
    for (i = 0; i < ST_PAGE_COUNT; i++) {
        int tx = ST_TAB_X + i * (ST_TAB_W + ST_TAB_GAP);
        if (in->tx >= tx && in->tx < tx + ST_TAB_W &&
            in->ty >= ST_TAB_Y && in->ty < ST_TAB_Y + ST_TAB_H) return i;
    }
    return -1;
}

static void update_stats_popup(Game *g, const GameInput *in)
{
    int i, tab;
#ifdef TREVOR_PSP_PORT
    /* PSP (no touchscreen): △ (GK_Y) = manual SAVE (pages 상태/업적/도감) or
     * owner-name menu (앱 page), □ (GK_X) = RESET EGG on pages 0..2 (press
     * twice), ↑/↓ on the 상태 page cycles the weather preview.  ←/→ still
     * switch the 4 tabs, L/R open the SHOP, START claims on the 앱 page.
     * Guarded so the DS build behaves exactly like TREVOR PET DS v1.4.0. */
    if (in->keys_down & GK_Y) {
        if (g->stats_page == 3) {
            g->show_stats = 0;
            g->stats_confirm = 0;
            open_owner_menu(g);
        } else {
            g->save_dirty = 1;
            g->save_request = 1;
            g->save_manual = 1;
            sfx_play(g, SFX_CLICK);
        }
        return;
    }
    if (g->stats_page != 3 && (in->keys_down & GK_X)) {
        if (g->stats_confirm > 0) {
            sfx_play(g, SFX_HATCH);
            game_start_pet(g);
        } else {
            g->stats_confirm = 200;
            sfx_play(g, SFX_CLICK);
        }
        return;
    }
    if (g->stats_page == 0 && (in->keys_down & (GK_UP | GK_DOWN))) {
        weather_cycle(g);
        return;
    }
#endif
    if (in->keys_down & (GK_L | GK_R)) { open_shop(g); return; }
    if (in->keys_down & (GK_Y | GK_RIGHT)) { stats_set_page(g, g->stats_page + 1); return; }
    if (in->keys_down & (GK_X | GK_LEFT)) { stats_set_page(g, g->stats_page + ST_PAGE_COUNT - 1); return; }

    if (g->stats_page == 3) {
        /* 앱 tab: UP/DOWN select, A update, START claim, B close */
        if (in->keys_down & GK_UP) app_move_sel(g, -1);
        if (in->keys_down & GK_DOWN) app_move_sel(g, 1);
        if (in->keys_down & GK_A) app_upgrade_selected(g);
        if (in->keys_down & GK_START) app_claim(g);
        if (in->keys_down & GK_B) {
            sfx_play(g, SFX_CLICK);
            g->show_stats = 0;
            g->stats_confirm = 0;
            return;
        }
        if (in->touch_down) {
            tab = stats_tab_hit(in);
            if (tab >= 0) { stats_set_page(g, tab); return; }
            /* coin pill on the top bar opens the shop */
            if (in->tx >= 197 && in->tx < 232 && in->ty < 22) {
                open_shop(g);
                return;
            }
            /* owner name on the summary line opens the owner name menu */
            if (in->tx >= APP_OWNER_X && in->tx < APP_OWNER_X + APP_OWNER_W &&
                in->ty >= APP_OWNER_Y && in->ty < APP_OWNER_Y + APP_OWNER_H) {
                g->show_stats = 0;
                g->stats_confirm = 0;
                open_owner_menu(g);
                return;
            }
            /* app rows: tap to select */
            for (i = 0; i < APP_ROWS_PAGE; i++) {
                int y0 = APP_ROW_Y0 + i * (APP_ROW_H + APP_ROW_GAP);
                if (in->tx >= APP_ROW_X && in->tx < APP_ROW_X + APP_ROW_W &&
                    in->ty >= y0 && in->ty < y0 + APP_ROW_H) {
                    int idx = (g->app_sel / APP_ROWS_PAGE) * APP_ROWS_PAGE + i;
                    if (idx < g->app_count) { g->app_sel = idx; sfx_play(g, SFX_MOVE); }
                    return;
                }
            }
            /* bottom bar: 수령! / 닫기 / 업데이트 */
            if (in->tx >= APP_CLAIM_X && in->tx < APP_CLAIM_X + APP_CLAIM_W &&
                in->ty >= APP_CLAIM_Y && in->ty < APP_CLAIM_Y + APP_CLAIM_H) {
                app_claim(g);
                return;
            }
            if (in->tx >= ST_CLOSE_X && in->tx < ST_CLOSE_X + ST_CLOSE_W &&
                in->ty >= ST_CLOSE_Y && in->ty < ST_CLOSE_Y + ST_CLOSE_H) {
                sfx_play(g, SFX_CLICK);
                g->show_stats = 0;
                g->stats_confirm = 0;
                return;
            }
            if (in->tx >= APP_UPDATE_X && in->tx < APP_UPDATE_X + APP_UPDATE_W &&
                in->ty >= APP_UPDATE_Y && in->ty < APP_UPDATE_Y + APP_UPDATE_H) {
                app_upgrade_selected(g);
                return;
            }
        }
        return;
    }

    if (in->keys_down & (GK_B | GK_START | GK_A)) {
        sfx_play(g, SFX_CLICK);
        g->show_stats = 0;
        g->stats_confirm = 0;
        return;
    }
    if (in->touch_down) {
        /* stats tabs: 상태 / 업적 / 도감 / 앱 */
        tab = stats_tab_hit(in);
        if (tab >= 0) { stats_set_page(g, tab); return; }
        /* weather box on the status page: tap to preview / change */
        if (g->stats_page == 0 && in->tx >= ST_WTH_X && in->tx < ST_WTH_X + ST_WTH_W &&
            in->ty >= ST_WTH_Y && in->ty < ST_WTH_Y + ST_WTH_H) {
            weather_cycle(g);
            return;
        }
        /* coin pill on the top bar opens the shop (stats covers the old header button) */
        if (in->tx >= 197 && in->tx < 232 && in->ty < 22) {
            open_shop(g);
            return;
        }
        /* legacy SHOP header zone */
        if (in->tx >= ST_SHOP_X && in->tx < ST_SHOP_X + ST_SHOP_W &&
            in->ty >= ST_SHOP_Y && in->ty < ST_SHOP_Y + ST_SHOP_H) {
            open_shop(g);
            return;
        }
        /* manual SAVE button */
        if (in->tx >= ST_SAVE_X && in->tx < ST_SAVE_X + ST_SAVE_W &&
            in->ty >= ST_SAVE_Y && in->ty < ST_SAVE_Y + ST_SAVE_H) {
            g->save_dirty = 1;
            g->save_request = 1;
            g->save_manual = 1;
            sfx_play(g, SFX_CLICK);
            return;
        }
        if (in->tx >= ST_CLOSE_X && in->tx < ST_CLOSE_X + ST_CLOSE_W &&
            in->ty >= ST_CLOSE_Y && in->ty < ST_CLOSE_Y + ST_CLOSE_H) {
            sfx_play(g, SFX_CLICK);
            g->show_stats = 0;
            g->stats_confirm = 0;
            return;
        }
        if (in->tx >= ST_RESET_X && in->tx < ST_RESET_X + ST_RESET_W &&
            in->ty >= ST_RESET_Y && in->ty < ST_RESET_Y + ST_RESET_H) {
            if (g->stats_confirm > 0) {
                sfx_play(g, SFX_HATCH);
                game_start_pet(g);
            } else {
                g->stats_confirm = 200;
                sfx_play(g, SFX_CLICK);
            }
            return;
        }
    }
}

static void update_decay(Game *g)
{
    if (g->sleeping) {
        if (++g->enc_sleep >= 70) {
            g->enc_sleep = 0;
            if (g->energy < 100) g->energy++;
            if (g->energy >= 100) {
                g->sleeping = 0;
                sfx_play(g, SFX_WAKE);
                say(g, "좋은 아침!", 1, 110);
                spawn_hearts(g, 128, 96, 3);
                save_now(g);
            }
        }
        if (++g->dec_food >= 1100) { g->dec_food = 0; if (g->food > 0) g->food--; }
        if (++g->dec_happy >= 1300) { g->dec_happy = 0; if (g->happy > 0) g->happy--; }
        if (++g->dec_clean >= 1800) { g->dec_clean = 0; if (g->clean > 0) g->clean--; }
    } else {
        if (++g->dec_food >= 300) { g->dec_food = 0; if (g->food > 0) g->food--; }
        if (++g->dec_happy >= 380) { g->dec_happy = 0; if (g->happy > 0) g->happy--; }
        if (++g->dec_energy >= 480) { g->dec_energy = 0; if (g->energy > 0) g->energy--; }
        if (++g->dec_clean >= 420) { g->dec_clean = 0; if (g->clean > 0) g->clean--; }
        /* dust bunnies appear when the room gets messy */
        if (g->mess < 3 && g->clean < 55) {
            if (++g->mess_t >= 520) {
                g->mess_t = 0;
                g->mess++;
            }
        } else {
            g->mess_t = 0;
        }
    }
    g->mood = calc_mood(g);
    if (g->food < 20 || g->happy < 20 || g->energy < 20 || g->clean < 20) g->care_streak = 0;
}

/* ============================================================ v1.3.0 hidden evolutions & achievements */

int game_secret_eligible(const Game *g, int form)
{
    if (g->stage != PET_PRO) return 0;
    if (form == SECRET_KING) return g->level >= 9 && g->care_streak >= 8;
    if (form == SECRET_CYBER) return g->level >= 11 && g->stars420 >= 5;
    if (form == SECRET_SPACE) return g->level >= 14 && popcount_u32(g->ach_mask) >= 6;
    return 0;
}

static void check_secret_evo(Game *g)
{
    int f, highest = 0, newly = 0;
    for (f = SECRET_SPACE; f >= SECRET_KING; f--) {
        if (!game_secret_eligible(g, f)) continue;
        if (!highest) highest = f;
        if (!(g->evo_book & (1u << (f - 1)))) {
            g->evo_book |= (1u << (f - 1));
            if (!newly) newly = f;
        }
    }
    if (newly) {
        g->secret_form = highest;
        g->pet_anim = 150;
        g->pet_anim_kind = ANIM_EVOLVE;
        g->sparkle_t = 150;
        sfx_play(g, SFX_EVOLVE);
        spawn_sparkles_at(g, 128, 118, 24, 50);
        spawn_hearts(g, 128, 100, 6);
        if (newly == SECRET_SPACE) say(g, "우주 트래버 등장!", 5, 170);
        else if (newly == SECRET_CYBER) say(g, "사이버 420 등장!", 5, 170);
        else say(g, "황금 왕 등장!", 5, 170);
        set_pop(g, 128, 92, game_form_name(newly), 1);
        save_now(g);
    } else if (highest && highest > g->secret_form) {
        g->secret_form = highest;
        save_mark(g);
    }
}

static int ach_condition(const Game *g, int id)
{
    int maxb;
    switch (id) {
        case ACH_HATCH: return g->stage >= PET_BABY;
        case ACH_KID: return g->stage >= PET_KID;
        case ACH_PRO: return g->stage >= PET_PRO;
        case ACH_SECRET: return g->evo_book != 0 || g->secret_form > SECRET_NONE;
        case ACH_FIRST_GAME: return g->play_count >= 1;
        case ACH_HIGH_SCORE:
            maxb = g->best_score;
            if (g->best_jump > maxb) maxb = g->best_jump;
            if (g->best_memory > maxb) maxb = g->best_memory;
            if (g->best_rhythm > maxb) maxb = g->best_rhythm;
            if (g->best_rps > maxb) maxb = g->best_rps;
            return maxb >= 40;
        case ACH_COIN_420: return g->coins >= 420;
        case ACH_FURN_COLLECTOR: return popcount_u32(g->furn_unlocked & ((1u << FURN_COUNT) - 1u)) >= FURN_COUNT;
        case ACH_FASHION: return popcount_u32(g->acc_unlocked & 0x7FEu) >= ACC_COUNT - 1;
        case ACH_WEATHER: return (g->weather_seen & ((1u << WTH_COUNT) - 1u)) == ((1u << WTH_COUNT) - 1u);
        case ACH_CARE_STREAK: return g->care_streak >= 10;
        case ACH_STAR_420: return g->stars420 >= 10;
        default: return 0;
    }
}

static void ach_check(Game *g)
{
    int i;
    if (g->state != ST_ROOM) return;
    for (i = 0; i < ACH_COUNT; i++) {
        if (g->ach_mask & (1u << i)) continue;
        if (!ach_condition(g, i)) continue;
        g->ach_mask |= (1u << i);
        g->coins += ach_rewards[i];
        g->ach_pop_t = 190;
        g->ach_pop_id = i;
        g->ach_pop_coins = ach_rewards[i];
        sfx_play(g, SFX_ACH);
        sfx_play(g, SFX_COIN);
        save_now(g);
        return;
    }
}

/* ============================================================ v1.3.0 name menu logic (v1.4.0: product + owner modes) */

static void open_name_menu(Game *g)
{
    g->show_name_menu = 1;
    g->name_mode = NAME_MODE_PRODUCT;
    g->prod_pending = 0;
    g->prod_show_t = 0;
    g->name_len = 0;
    g->name_cur[0] = 0;
    g->name_focus = 0;
    g->room_act = ACT_IDLE;
    g->act_t = 0;
    sfx_play(g, SFX_GIFT);
}

/* v1.4.0: one-time "앗... 당신은 이름이 뭐였죠?" prompt after a v1/v2 save
 * migration (reuses the name menu in OWNER mode) */
static void open_owner_menu(Game *g)
{
    g->show_name_menu = 1;
    g->name_mode = NAME_MODE_OWNER;
    g->prod_pending = 0;
    g->prod_show_t = 0;
    g->name_len = 0;
    g->name_cur[0] = 0;
    g->name_focus = 0;
    g->room_act = ACT_IDLE;
    g->act_t = 0;
    say(g, "앗... 당신은 이름이 뭐였죠?", 0, 260);
    sfx_play(g, SFX_GIFT);
}

static void owner_confirm(Game *g)
{
    char buf[SBUF_CAP];
    const char *nm = g->name_cur[0] ? g->name_cur : owner_presets[3];   /* 주인님 */
    name_copy_bounded(g->owner_name, (int)sizeof(g->owner_name), nm);
    g->owner_name_set = 1;
    g->owner_prompt_pending = 0;
    g->show_name_menu = 0;
    g->name_mode = NAME_MODE_PRODUCT;
    g->room_act = ACT_IDLE;
    g->act_idle_t = rng_range(g, 160, 280);
    str_copy(buf, "반가워요, ");
    str_cat(buf, nm);
    str_cat(buf, "!");
    say(g, buf, 1, 220);
    spawn_hearts(g, 128, 108, 6);
    spawn_sparkles_at(g, 128, 100, 16, 40);
    sfx_play(g, SFX_GIFT);
    sfx_play(g, SFX_COIN);
    save_now(g);
}

static void name_confirm(Game *g)
{
    char buf[SBUF_CAP];
    const char *nm;
    if (g->name_mode == NAME_MODE_OWNER) { owner_confirm(g); return; }
    nm = g->name_cur[0] ? g->name_cur : name_presets[0];
    if (!g->name_cur[0]) {
        str_copy(g->name_cur, nm);
        g->name_len = name_count_syms(nm);
    }
    str_copy(g->product_name, nm);
    if (g->product_count < 9999) g->product_count++;
    app_add_product(g, nm, g->prod_kind);
    g->coins += 42;
    g->show_name_menu = 0;
    g->prod_pending = 0;
    g->prod_show_t = 0;
    g->room_act = ACT_IDLE;
    g->act_idle_t = rng_range(g, 180, 320);
    if (g->owner_name_set && g->owner_name[0] && rng_range(g, 0, 1) == 0) {
        str_copy(buf, g->owner_name);
        str_cat(buf, "님, ");
        str_cat(buf, nm);
        str_cat(buf, " 출시!");
    } else {
        str_copy(buf, nm);
        str_cat(buf, " 출시!");
    }
    say(g, buf, 1, 190);
    spawn_hearts(g, 128, 108, 6);
    spawn_sparkles_at(g, 128, 100, 18, 40);
    sfx_play(g, SFX_LEVELUP);
    sfx_play(g, SFX_COIN);
    save_now(g);
}

static void name_close(Game *g)
{
    if (g->name_mode == NAME_MODE_OWNER) {
        /* B with no name falls back to the default 주인님 so the prompt
         * never repeats; a typed name is kept */
        char buf[SBUF_CAP];
        const char *nm = g->name_cur[0] ? g->name_cur : owner_presets[3];
        if (!g->owner_name_set) {
            name_copy_bounded(g->owner_name, (int)sizeof(g->owner_name), nm);
            g->owner_name_set = 1;
        }
        g->owner_prompt_pending = 0;
        g->show_name_menu = 0;
        g->name_mode = NAME_MODE_PRODUCT;
        g->room_act = ACT_IDLE;
        g->act_idle_t = rng_range(g, 160, 280);
        str_copy(buf, "반가워요, ");
        str_cat(buf, g->owner_name);
        str_cat(buf, "!");
        say(g, buf, 1, 200);
        sfx_play(g, SFX_CLICK);
        save_now(g);
        return;
    }
    g->show_name_menu = 0;
    g->prod_pending = 0;
    g->prod_show_t = 0;
    g->room_act = ACT_IDLE;
    g->act_idle_t = rng_range(g, 160, 280);
    say(g, "다음에 지어 줘!", 0, 130);
    sfx_play(g, SFX_CLICK);
}

static void name_apply_preset(Game *g, int i)
{
    if (i < 0 || i >= NAME_PRESET_COUNT) return;
    str_copy(g->name_cur, g->name_mode == NAME_MODE_OWNER ? owner_presets[i] : name_presets[i]);
    g->name_len = name_count_syms(g->name_cur);
    sfx_play(g, SFX_CLICK);
}

static void name_backspace(Game *g)
{
    int l = 0, cnt = 0, pos[NAME_MAX_LEN + 1];
    if (g->name_len <= 0 || !g->name_cur[0]) { sfx_play(g, SFX_DENY); return; }
    while (g->name_cur[l] && cnt < NAME_MAX_LEN) {
        int cl = 0, sym;
        pos[cnt] = l;
        sym = name_sym_of(g->name_cur + l, &cl);
        if (sym <= 0 || cl <= 0) {
            cl = name_char_len((unsigned char)g->name_cur[l]);
            if (cl <= 0) cl = 1;
        }
        l += cl;
        cnt++;
    }
    if (cnt > 0) {
        g->name_cur[pos[cnt - 1]] = 0;
        g->name_len = cnt - 1;
    }
    sfx_play(g, SFX_CLICK);
}

static void name_add_char(Game *g, char ch)
{
    int l = 0;
    if (g->name_len >= NAME_MAX_LEN) { sfx_play(g, SFX_DENY); return; }
    while (g->name_cur[l]) l++;
    g->name_cur[l] = ch;
    g->name_cur[l + 1] = 0;
    g->name_len++;
    sfx_play(g, SFX_FLIP);
}

static void name_press_key(Game *g, int focus)
{
    static const char *const krows[3] = { "ABCDEFGHIJ", "KLMNOPQRST", "UVWXYZ0123" };
    int idx, row, col;
    if (focus < 4) { name_apply_preset(g, focus); return; }
    idx = focus - 4;
    row = idx / 10;
    col = idx % 10;
    if (row < 3) name_add_char(g, krows[row][col]);
    else if (col < 6) name_add_char(g, (char)('4' + col));
    else if (col < 8) name_backspace(g);
    else name_confirm(g);
}

static void name_move_focus(Game *g, int dx, int dy)
{
    int f = g->name_focus, nf = f;
    if (f < 4) {
        if (dx != 0) nf = (f + dx + NAME_PRESET_COUNT) % NAME_PRESET_COUNT;
        else if (dy > 0) nf = 4 + f;
    } else {
        int idx = f - 4, row = idx / 10, col = idx % 10;
        if (dx != 0) {
            col = (col + dx + 10) % 10;
            nf = 4 + row * 10 + col;
        } else if (dy < 0) {
            if (row > 0) nf = 4 + (row - 1) * 10 + col;
            else nf = (col < NAME_PRESET_COUNT) ? col : NAME_PRESET_COUNT - 1;
        } else if (dy > 0) {
            if (row < 3) nf = 4 + (row + 1) * 10 + col;
        }
    }
    if (nf != g->name_focus) {
        g->name_focus = nf;
        sfx_play(g, SFX_MOVE);
    }
}

static void update_name_menu(Game *g, const GameInput *in)
{
    int i, row, col;
    if (g->name_mode == NAME_MODE_OWNER && g->bubble_t <= 0)
        say(g, "앗... 당신은 이름이 뭐였죠?", 0, 220);
    if (in->keys_down & GK_B) { name_close(g); return; }
    if (in->keys_down & GK_X) { name_backspace(g); return; }
    if (in->keys_down & GK_START) { name_confirm(g); return; }
    if (in->keys_down & GK_LEFT) name_move_focus(g, -1, 0);
    if (in->keys_down & GK_RIGHT) name_move_focus(g, 1, 0);
    if (in->keys_down & GK_UP) name_move_focus(g, 0, -1);
    if (in->keys_down & GK_DOWN) name_move_focus(g, 0, 1);
    if (in->keys_down & GK_A) name_press_key(g, g->name_focus);
    if (g->show_name_menu == 0) return;
    if (in->touch_down) {
        for (i = 0; i < NAME_PRESET_COUNT; i++) {
            int x = NAME_PRESET_X0 + i * (NAME_PRESET_W + NAME_PRESET_GAP);
            if (in->tx >= x && in->tx < x + NAME_PRESET_W &&
                in->ty >= NAME_PRESET_Y && in->ty < NAME_PRESET_Y + NAME_PRESET_H) {
                g->name_focus = i;
                name_apply_preset(g, i);
                return;
            }
        }
        for (row = 0; row < 4; row++) {
            int ky = NAME_KEY_Y0 + row * NAME_KEY_DY;
            if (in->ty < ky || in->ty >= ky + NAME_KEY_H) continue;
            for (col = 0; col < 10; col++) {
                int x, w, foc;
                if (row < 3) { x = NAME_KEY_X0 + col * NAME_KEY_STEP; w = NAME_KEY_W; }
                else if (col < 6) { x = NAME_KEY_X0 + col * NAME_KEY_STEP; w = NAME_KEY_W; }
                else if (col == 6) { x = NAME_KEY_X0 + 6 * NAME_KEY_STEP; w = 46; }
                else if (col == 8) { x = NAME_KEY_X0 + 8 * NAME_KEY_STEP; w = 46; }
                else continue;
                if (in->tx >= x && in->tx < x + w) {
                    foc = 4 + row * 10 + col;
                    g->name_focus = foc;
                    name_press_key(g, foc);
                    return;
                }
            }
        }
    }
}

/* ============================================================ v1.3.0 autonomous attic activities */

static void start_room_act(Game *g)
{
    static const char *const coding_say[3] = { "코딩 중!", "버그 잡는 중!", "앱 만드는 중!" };
    static const char *const tv_say[3] = { "TV 보는 중!", "오 재밌다!", "이거 꿀잼!" };
    static const char *const shorts_say[3] = { "쇼츠 보는 중!", "한 편만 더!", "하하 대박!" };
    static const char *const game_say[3] = { "게임 중!", "한 판 더!", "이겼다!" };
    int opts[4], n = 0, pick, tries = 0;

    opts[n++] = ACT_CODING;
    opts[n++] = ACT_SHORTS;
    if (g->furn_placed & (1u << FURN_TV)) opts[n++] = ACT_TV;
    if (g->furn_placed & (1u << FURN_CONSOLE)) opts[n++] = ACT_GAME;
    pick = opts[rng_range(g, 0, n - 1)];
    while (n > 1 && pick == g->room_act && tries++ < 4) pick = opts[rng_range(g, 0, n - 1)];
    g->room_act = pick;
    if (pick == ACT_CODING) {
        g->act_t = rng_range(g, 210, 330);
        say(g, coding_say[rng_range(g, 0, 2)], 0, 150);
    } else if (pick == ACT_TV) {
        g->act_t = rng_range(g, 230, 380);
        say(g, tv_say[rng_range(g, 0, 2)], 0, 150);
    } else if (pick == ACT_SHORTS) {
        g->act_t = rng_range(g, 240, 380);
        say(g, shorts_say[rng_range(g, 0, 2)], 0, 150);
    } else {
        g->act_t = rng_range(g, 230, 360);
        say(g, game_say[rng_range(g, 0, 2)], 0, 150);
    }
}

static void finish_coding(Game *g)
{
    g->coding_t = 0;
    g->room_act = ACT_IDLE;
    g->act_t = 0;
    g->act_idle_t = rng_range(g, 160, 300);
    g->prod_kind = rng_range(g, 0, 3);
    g->prod_show_t = 190;
    g->prod_pending = 1;
    say(g, "완성했어!", 1, 170);
    spawn_sparkles_at(g, 128, 100, 18, 34);
    spawn_hearts(g, 128, 104, 4);
    sfx_play(g, SFX_LEVELUP);
    sfx_play(g, SFX_COIN);
}

/* v1.4.0: when a 쇼츠 session ends Trevor brags about the funny short he just
 * watched (bubble + 2 hearts / 3 sparkles + happy +1) and remembers it in
 * the shorts review codex (persisted in TRVP v3) */
static void shorts_review_pop(Game *g)
{
    int id = rng_range(g, 0, SHORTS_REVIEW_COUNT - 1);
    int tries = 0;
    while (id == g->last_shorts_id && tries++ < 8) id = rng_range(g, 0, SHORTS_REVIEW_COUNT - 1);
    g->last_shorts_id = id;
    g->shorts_seen_mask |= 1u << id;
    if (g->shorts_count < SHORTS_COUNT_MAX) g->shorts_count++;
    g->happy = iclamp(g->happy + 1, 0, 100);
    say(g, shorts_reviews[id], 1, 200);
    spawn_hearts(g, 128, 106, 2);
    spawn_sparkles_at(g, 128, 100, 3, 26);
    save_mark(g);
}

static void room_activity_update(Game *g, const GameInput *in)
{
    int any_input;
    if (g->show_shop || g->show_stats || g->show_play_picker || g->show_name_menu) return;
    if (g->stage < PET_BABY || g->sleeping || g->pet_anim > 0) {
        g->room_act = ACT_IDLE;
        g->act_t = 0;
        if (g->act_idle_t <= 0) g->act_idle_t = 150;
        return;
    }
    if (g->prod_pending && g->prod_show_t <= 0 && !g->show_name_menu) {
        open_name_menu(g);
        return;
    }
    if (g->prod_show_t > 0) {
        g->prod_show_t--;
        if (g->prod_show_t == 105) say(g, "이름 지어 줘!", 1, 150);
        return;
    }
    any_input = (in->keys_down != 0) || in->touch_down;
    if (any_input) {
        if (g->room_act != ACT_IDLE) { g->room_act = ACT_IDLE; g->act_t = 0; }
        if (g->act_idle_t < ACT_IDLE_MIN) g->act_idle_t = rng_range(g, ACT_IDLE_MIN, ACT_IDLE_MAX);
        return;
    }
    if (g->room_act == ACT_IDLE) {
        if (g->act_idle_t > 0) g->act_idle_t--;
        if (g->act_idle_t <= 0) start_room_act(g);
        return;
    }
    g->act_t--;
    if (g->room_act == ACT_CODING) {
        g->coding_t++;
        if ((g->coding_t % 11) == 0)
            spawn_pt(g, PT_SPARK, 36 + rng_range(g, -12, 12), 86 + rng_range(g, -8, 6),
                     rng_range(g, -8, 8), -rng_range(g, 10, 24), 22, 1, 1);
        if (g->coding_t >= ACT_CODING_TOTAL) { finish_coding(g); return; }
    } else if (g->room_act == ACT_TV) {
        if ((g->act_t % 34) == 0)
            spawn_pt(g, PT_STAR, 218 + rng_range(g, -5, 5), 120,
                     rng_range(g, -6, 6), -rng_range(g, 12, 22), 26, 2, 1);
    } else if (g->room_act == ACT_SHORTS) {
        if ((g->act_t % 24) == 0)
            spawn_pt(g, PT_HEART, 173 + rng_range(g, -8, 8), 120 + rng_range(g, -6, 6),
                     rng_range(g, -10, 10), -rng_range(g, 12, 24), 30, 2, 0);
        if ((g->act_t % 40) == 0)
            spawn_pt(g, PT_STAR, 173, 116, rng_range(g, -8, 8), -rng_range(g, 12, 20), 26, 2, 1);
    } else if (g->room_act == ACT_GAME) {
        if ((g->act_t % 28) == 0)
            spawn_pt(g, PT_SPARK, 128 + rng_range(g, -14, 14), 150,
                     rng_range(g, -8, 8), -rng_range(g, 10, 22), 22, 1, 1);
    }
    if (g->act_t <= 0) {
        int was = g->room_act;
        g->room_act = ACT_IDLE;
        g->act_idle_t = rng_range(g, ACT_IDLE_MIN, ACT_IDLE_MAX);
        if (was == ACT_SHORTS) shorts_review_pop(g);
    }
}

static void update_room(Game *g, const GameInput *in)
{
    int i;

    update_particles(g);
    if (g->sparkle_t > 0 && (g->frame & 3) == 0)
        spawn_sparkles_at(g, 128 + rng_range(g, -34, 34), 112 + rng_range(g, -28, 18), 1, 18);

    /* v1.4.0 passive app income keeps ticking while awake in the attic
     * (also while a panel is open); sleeping pauses it */
    app_income_update(g);

    if (g->show_shop) {
        update_shop(g, in);
        return;
    }
    if (g->show_stats) {
        update_stats_popup(g, in);
        return;
    }
    if (g->show_play_picker) {
        update_play_picker(g, in);
        return;
    }
    if (g->show_name_menu) {
        update_name_menu(g, in);
        return;
    }

    /* v1.4.0: after a v1/v2 save migration Trevor asks the owner's name once */
    if (g->owner_prompt_pending && !g->owner_name_set && g->stage >= PET_BABY && g->pet_anim <= 0) {
        open_owner_menu(g);
        return;
    }

    /* any touch or button press immediately stops the current idle activity so
     * the player's action always runs without being blocked */
    if ((in->touch_down || in->keys_down != 0) && g->room_act != ACT_IDLE && g->pet_anim <= 0) {
        g->room_act = ACT_IDLE;
        g->act_t = 0;
        if (g->act_idle_t < ACT_IDLE_MIN) g->act_idle_t = rng_range(g, ACT_IDLE_MIN, ACT_IDLE_MAX);
    }

    update_gift_idle(g);

    /* blink timer */
    if (g->blink_anim == 0) {
        if (--g->blink_t <= 0) {
            g->blink_anim = 8;
            g->blink_t = 100 + rng_range(g, 0, 160);
        }
    }

    if (g->stage == PET_EGG) {
        int c = 0;
        if (g->hatch_wobble > 0) g->hatch_wobble--;
        else if ((g->frame % 130) == 0) g->hatch_wobble = 22;
        g->hatch_t--;
        if (g->hatch_t <= 780) c = 1;
        if (g->hatch_t <= 420) c = 2;
        if (g->hatch_t <= 150) c = 3;
        if (c > g->hatch_crack) {
            g->hatch_crack = c;
            g->hatch_wobble = 22;
            sfx_play(g, SFX_HATCH);
        }
        if (g->hatch_t <= 0) hatch_egg(g);
    } else {
        g->age_frames++;
        update_decay(g);
    }

    /* idle hint bubbles */
    if (g->bubble_t == 0 && g->pet_anim <= 0 && !g->sleeping && g->stage >= PET_BABY) {
        if (++g->hint_t > 320) {
            g->hint_t = 0;
            if (g->food < 25) say(g, "밥 줘!", 2, 120);
            else if (g->clean < 25) say(g, "청소해 줘!", 2, 120);
            else if (g->happy < 25) say(g, "놀자!", 2, 120);
            else if (g->energy < 20) say(g, "너무 졸려...", 2, 120);
            else if (g->food < 45) say(g, "간식?", 0, 90);
            else if (g->happy < 45) say(g, "같이 놀자!", 0, 90);
        }
    }

    /* floating z z z while sleeping */
    if (g->sleeping && g->stage >= PET_BABY && (g->frame % 46) == 0) {
        spawn_pt(g, PT_ZZZ,
                 128 + 24 + rng_range(g, -4, 6), 96 + rng_range(g, -4, 6),
                 rng_range(g, 2, 8), -rng_range(g, 8, 12), 90,
                 1 + ((g->frame / 46) & 1), 0);
    }

    /* touch input */
    if (in->touch_down) {
        if (g->gift_active &&
            in->tx >= GIFT_BADGE_X && in->tx < GIFT_BADGE_X + GIFT_BADGE_W &&
            in->ty >= GIFT_BADGE_Y && in->ty < GIFT_BADGE_Y + GIFT_BADGE_H) {
            gift_pop(g);
            return;
        }
        if (in->tx >= 197 && in->tx < 232 && in->ty < 22) {
            open_shop(g);
            return;
        }
        if (in->tx >= SPK_X && in->tx < SPK_X + SPK_W && in->ty >= SPK_Y && in->ty < SPK_Y + SPK_H) {
            g->sound_on = !g->sound_on;
            if (g->sound_on) sfx_play(g, SFX_MUTE_ON);
            save_mark(g);
        } else {
            for (i = 0; i < BTN_COUNT; i++) {
                if (point_in_button(i, in->tx, in->ty)) {
                    g->selected = i;
                    do_action(g, i);
                    break;
                }
            }
        }
    }

    /* shoulder buttons open the SHOP, X (or A while a gift is up) pops the gift */
    if (in->keys_down & (GK_L | GK_R)) { open_shop(g); return; }
    if (in->keys_down & GK_X) {
        if (g->gift_active) gift_pop(g);
        return;
    }

    /* D-pad navigation + A */
    if (in->keys_down & GK_LEFT) move_sel(g, (g->selected % 3 == 0) ? 2 : -1);
    if (in->keys_down & GK_RIGHT) move_sel(g, (g->selected % 3 == 2) ? -2 : 1);
    if (in->keys_down & GK_UP) {
        if (g->selected >= 3) { g->selected -= 3; sfx_play(g, SFX_MOVE); }
    }
    if (in->keys_down & GK_DOWN) {
        if (g->selected < 3) { g->selected += 3; sfx_play(g, SFX_MOVE); }
    }
    if (in->keys_down & GK_A) {
        if (g->gift_active) { gift_pop(g); return; }
        do_action(g, g->selected);
    }
    if (in->keys_down & GK_START) {
        g->show_stats = 1;
#ifdef TREVOR_PSP_PORT
        /* PSP: START mirrors pressing the 상태 button, which jumps straight
         * to the 앱 tab while unclaimed app income is waiting. */
        g->stats_page = (g->app_unclaimed > 0 && g->app_count > 0) ? 3 : 0;
#else
        g->stats_page = 0;
#endif
        g->show_shop = 0;
        g->show_play_picker = 0;
        g->stats_confirm = 0;
        sfx_play(g, SFX_CLICK);
    }

    room_activity_update(g, in);
}

static void update_title(Game *g, const GameInput *in)
{
    if ((in->keys_down & (GK_A | GK_START)) || in->touch_down) {
        sfx_play(g, SFX_CLICK);
        if (g->save_loaded) {
            g->save_loaded = 0;
            g->state = ST_ROOM;
            g->state_t = 0;
            if (g->owner_name_set && g->owner_name[0]) {
                char buf[SBUF_CAP];
                str_copy(buf, g->owner_name);
                str_cat(buf, "님, 어서 와!");
                say(g, buf, 1, 140);
            } else {
                say(g, "어서 와!", 1, 120);
            }
        } else {
            game_start_pet(g);
        }
    }
}

/* ============================================================ init & main update */

void game_init(Game *g)
{
    int i;
    *g = (Game){ 0 };
    g->rng = 0x1234567u;
    g->sound_on = 1;
    g->state = ST_TITLE;
    g->stage = PET_EGG;
    g->level = 1;
    g->food = 70;
    g->happy = 72;
    g->energy = 85;
    g->clean = 95;
    g->hatch_t = 1200;
    g->blink_t = 90;
    g->selected = 0;
    g->mood = MOOD_EGG;
    g->theme = THEME_MINT;
    g->theme_unlocked = (1u << THEME_MINT);
    g->acc_unlocked = 0;
    g->wear_accessory = 0;
    g->gift_timer = 1800;
    g->weather = WTH_CLEAR;
    g->weather_mode = 0;
    g->weather_t = 1800;
    g->weather_seen = (1u << WTH_CLEAR);
    g->secret_form = SECRET_NONE;
    g->evo_book = 0;
    g->mem_flip_a = -1;
    g->mem_flip_b = -1;
    g->room_act = ACT_IDLE;
    g->act_idle_t = 150;
    g->act_t = 0;
    g->coding_t = 0;
    g->prod_kind = 0;
    g->prod_show_t = 0;
    g->prod_pending = 0;
    g->show_name_menu = 0;
    g->name_len = 0;
    g->name_focus = 0;
    g->name_cur[0] = 0;
    g->product_count = 0;
    g->product_name[0] = 0;
    g->app_count = 0;
    g->app_unclaimed = 0;
    g->app_total_downloads = 0;
    g->app_total_earned = 0;
    g->app_income_t = APP_INCOME_FRAMES;
    g->app_sel = 0;
    g->app_msg_t = 0;
    g->app_msg[0] = 0;
    g->last_shorts_id = -1;
    g->shorts_seen_mask = 0;
    g->shorts_count = 0;
    g->name_mode = NAME_MODE_PRODUCT;
    g->owner_name[0] = 0;
    g->owner_name_set = 0;
    g->owner_prompt_pending = 0;
    for (i = 0; i < MAX_PARTICLES; i++) g->pt[i].kind = PT_NONE;
    for (i = 0; i < MG_ITEMS; i++) { g->mg_items[i].alive = 0; g->mg_items[i].kind = ITEM_NONE; }
}

void game_start_pet(Game *g)
{
    int i;
    g->stage = PET_EGG;
    g->accessory = ACC_NONE;
    g->wear_accessory = 0;
    g->acc_unlocked = 0;
    g->theme = THEME_MINT;
    g->theme_unlocked = (1u << THEME_MINT);
    g->level = 1;
    g->xp = 0;
    g->food = 70;
    g->happy = 72;
    g->energy = 85;
    g->clean = 95;
    g->sleeping = 0;
    g->hatch_t = 1200;
    g->hatch_crack = 0;
    g->hatch_wobble = 8;
    g->age_frames = 0;
    g->mood = MOOD_EGG;
    g->care_streak = 0;
    g->total_pats = 0;
    g->play_count = 0;
    g->best_score = 0;
    g->best_jump = 0;
    g->jump_count = 0;
    g->coins = 0;
    g->stars420 = 0;
    g->total_feeds = 0;
    g->total_cleans = 0;
    g->mess = 0;
    g->mess_t = 0;
    g->dec_food = g->dec_happy = g->dec_energy = g->dec_clean = g->enc_sleep = 0;
    g->hint_t = 0;
    g->pet_anim = 0;
    g->pet_anim_kind = ANIM_NONE;
    g->blink_t = 90;
    g->blink_anim = 0;
    g->bubble_t = 0;
    g->bubble[0] = 0;
    g->selected = 0;
    g->show_stats = 0;
    g->show_shop = 0;
    g->show_play_picker = 0;
    g->stats_confirm = 0;
    g->shop_msg_t = 0;
    g->shop_msg[0] = 0;
    g->gift_active = 0;
    g->gift_t = 0;
    g->gift_timer = 1800;
    g->save_loaded = 0;
    g->save_toast_t = 0;
    g->sparkle_t = 0;
    g->pop_t = 0;
    /* v1.3.0 reset: furniture, weather, achievements, hidden evolutions, records */
    g->furn_unlocked = 0;
    g->furn_placed = 0;
    g->ach_mask = 0;
    g->ach_pop_t = 0;
    g->ach_pop_id = 0;
    g->ach_pop_coins = 0;
    g->evo_book = 0;
    g->secret_form = SECRET_NONE;
    g->weather = WTH_CLEAR;
    g->weather_mode = 0;
    g->weather_t = 1800;
    g->weather_seen = (1u << WTH_CLEAR);
    g->stats_page = 0;
    g->best_memory = 0;
    g->best_rhythm = 0;
    g->best_rps = 0;
    g->memory_count = 0;
    g->rhythm_count = 0;
    g->rps_count = 0;
    g->room_act = ACT_IDLE;
    g->act_t = 0;
    g->act_idle_t = 150;
    g->coding_t = 0;
    g->prod_kind = 0;
    g->prod_show_t = 0;
    g->prod_pending = 0;
    g->show_name_menu = 0;
    g->name_len = 0;
    g->name_focus = 0;
    g->name_cur[0] = 0;
    g->product_count = 0;
    g->product_name[0] = 0;
    /* v1.4.0 reset: app gallery, passive income, shorts reviews, owner name */
    for (i = 0; i < APP_SLOTS; i++) g->apps[i] = (AppSlot){ 0 };
    g->app_count = 0;
    g->app_unclaimed = 0;
    g->app_total_downloads = 0;
    g->app_total_earned = 0;
    g->app_income_t = APP_INCOME_FRAMES;
    g->app_sel = 0;
    g->app_msg_t = 0;
    g->app_msg[0] = 0;
    g->last_shorts_id = -1;
    g->shorts_seen_mask = 0;
    g->shorts_count = 0;
    g->name_mode = NAME_MODE_PRODUCT;
    g->owner_name[0] = 0;
    g->owner_name_set = 0;
    g->owner_prompt_pending = 0;
    g->mem_cursor = 0;
    g->mem_flip_a = -1;
    g->mem_flip_b = -1;
    g->mem_flip_t = 0;
    g->mem_moves = 0;
    g->mem_matched = 0;
    g->mg_mode = MG_MODE_CATCH;
    g->mg_phase = MG_PHASE_COUNT;
    for (i = 0; i < RHY_NOTES; i++) { g->rhy_notes[i].alive = 0; g->rhy_notes[i].judged = 0; }
    for (i = 0; i < MAX_PARTICLES; i++) g->pt[i].kind = PT_NONE;
    for (i = 0; i < MG_ITEMS; i++) { g->mg_items[i].alive = 0; g->mg_items[i].kind = ITEM_NONE; }
    g->state = ST_ROOM;
    g->state_t = 0;
    say(g, "알을 톡톡!", 0, 220);
    save_now(g);
}

void game_update(Game *g, const GameInput *in)
{
    g->frame++;
    if (g->sfx_n > 12) g->sfx_n = 12;

    /* SELECT toggles sound everywhere */
    if (in->keys_down & GK_SELECT) {
        g->sound_on = !g->sound_on;
        if (g->sound_on) sfx_play(g, SFX_MUTE_ON);
        save_mark(g);
    }

    g->state_t++;
    if (g->bubble_t > 0) g->bubble_t--;
    if (g->pop_t > 0) g->pop_t--;
    if (g->blink_anim > 0) g->blink_anim--;
    if (g->sparkle_t > 0) g->sparkle_t--;
    if (g->stats_confirm > 0) g->stats_confirm--;
    if (g->shop_msg_t > 0) g->shop_msg_t--;
    if (g->save_toast_t > 0) g->save_toast_t--;
    if (g->app_msg_t > 0) g->app_msg_t--;
    if (g->ach_pop_t > 0) g->ach_pop_t--;
    if (g->pet_anim > 0 && g->state == ST_ROOM) g->pet_anim--;

    switch (g->state) {
        case ST_TITLE: update_title(g, in); break;
        case ST_ROOM:
            update_room(g, in);
            if (g->state == ST_ROOM) {
                weather_update(g);
                check_secret_evo(g);
                ach_check(g);
            }
            break;
        default:       mg_update(g, in); break;
    }
}

void game_render_top(Game *g, uint16_t *fb)
{
    if (g->state == ST_TITLE) render_title_top(g, fb);
    else if (g->state == ST_PLAY) render_play_top(g, fb);
    else render_room_top(g, fb);
}

void game_render_bottom(Game *g, uint16_t *fb)
{
    if (g->state == ST_TITLE) render_title_bottom(g, fb);
    else if (g->state == ST_PLAY) render_play_bottom(g, fb);
    else render_room_bottom(g, fb);
}

/* ============================================================ SD save format */

uint32_t game_crc32(const void *data, int len)
{
    const uint8_t *p = (const uint8_t *)data;
    uint32_t crc = 0xFFFFFFFFu;
    int i;
    for (i = 0; i < len; i++) {
        int b;
        crc ^= p[i];
        for (b = 0; b < 8; b++)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

static void wr16le(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void wr32le(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static uint32_t rd16le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8);
}

static uint32_t rd32le(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t save_u32(int v)
{
    return v < 0 ? 0u : (uint32_t)v;
}

int game_export_save(const Game *g, void *buf, int bufsize)
{
    uint8_t *p = (uint8_t *)buf;
    int pos = 16;

    if (!g || !buf || bufsize < SAVE_V3_SIZE) return 0;
    for (int i = 0; i < SAVE_V3_SIZE; i++) p[i] = 0;

    p[0] = 'T'; p[1] = 'R'; p[2] = 'V'; p[3] = 'P';
    wr16le(p + 4, SAVE_VERSION);
    wr16le(p + 6, SAVE_V3_SIZE);

    /* legacy v1 payload block at bytes 16..125 (identical field order) */
    p[pos++] = (uint8_t)g->stage;
    p[pos++] = (uint8_t)g->accessory;
    p[pos++] = (uint8_t)g->wear_accessory;
    p[pos++] = (uint8_t)g->theme;
    p[pos++] = (uint8_t)(g->sound_on ? 1 : 0);
    p[pos++] = (uint8_t)(g->sleeping ? 1 : 0);
    p[pos++] = (uint8_t)g->hatch_crack;
    p[pos++] = (uint8_t)(g->acc_unlocked & 0xFFu);
    p[pos++] = (uint8_t)(g->theme_unlocked & 0xFFu);
    p[pos++] = (uint8_t)g->snack_kind;

    wr32le(p + pos, save_u32(g->level)); pos += 4;
    wr32le(p + pos, save_u32(g->xp)); pos += 4;
    wr32le(p + pos, save_u32(g->food)); pos += 4;
    wr32le(p + pos, save_u32(g->happy)); pos += 4;
    wr32le(p + pos, save_u32(g->energy)); pos += 4;
    wr32le(p + pos, save_u32(g->clean)); pos += 4;
    wr32le(p + pos, save_u32(g->hatch_t)); pos += 4;
    wr32le(p + pos, save_u32(g->age_frames)); pos += 4;
    wr32le(p + pos, save_u32(g->care_streak)); pos += 4;
    wr32le(p + pos, save_u32(g->total_pats)); pos += 4;
    wr32le(p + pos, save_u32(g->play_count)); pos += 4;
    wr32le(p + pos, save_u32(g->best_score)); pos += 4;
    wr32le(p + pos, save_u32(g->best_jump)); pos += 4;
    wr32le(p + pos, save_u32(g->jump_count)); pos += 4;
    wr32le(p + pos, save_u32(g->coins)); pos += 4;
    wr32le(p + pos, save_u32(g->stars420)); pos += 4;
    wr32le(p + pos, save_u32(g->total_feeds)); pos += 4;
    wr32le(p + pos, save_u32(g->total_cleans)); pos += 4;
    wr32le(p + pos, save_u32(g->mess)); pos += 4;
    wr32le(p + pos, save_u32(g->dec_food)); pos += 4;
    wr32le(p + pos, save_u32(g->dec_happy)); pos += 4;
    wr32le(p + pos, save_u32(g->dec_energy)); pos += 4;
    wr32le(p + pos, save_u32(g->dec_clean)); pos += 4;
    wr32le(p + pos, save_u32(g->enc_sleep)); pos += 4;
    wr32le(p + pos, save_u32((int)(g->rng & 0x7FFFFFFFu))); pos += 4;
    if (pos != SAVE_V1_SIZE) return 0;

    /* v2 extended block at bytes 126..191 */
    wr32le(p + 126, g->acc_unlocked & ((1u << ACC_COUNT) - 1u));
    wr32le(p + 130, g->theme_unlocked & ((1u << THEME_COUNT) - 1u));
    wr32le(p + 134, g->furn_unlocked & ((1u << FURN_COUNT) - 1u));
    wr32le(p + 138, g->furn_placed & ((1u << FURN_COUNT) - 1u));
    wr32le(p + 142, g->ach_mask & ((1u << ACH_COUNT) - 1u));
    wr32le(p + 146, g->evo_book & ((1u << (SECRET_COUNT - 1)) - 1u));
    wr32le(p + 150, g->weather_seen & ((1u << WTH_COUNT) - 1u));
    wr32le(p + 154, save_u32(g->best_memory));
    wr32le(p + 158, save_u32(g->best_rhythm));
    wr32le(p + 162, save_u32(g->best_rps));
    wr32le(p + 166, save_u32(g->memory_count));
    wr32le(p + 170, save_u32(g->rhythm_count));
    wr32le(p + 174, save_u32(g->rps_count));
    p[178] = (uint8_t)g->weather;
    p[179] = (uint8_t)(g->weather_mode ? 1 : 0);
    p[180] = (uint8_t)g->secret_form;
    p[181] = 0;
    wr32le(p + 182, save_u32(g->weather_t));
    /* v1.3.0 reserved bytes: 6-bit packed last product name + product count */
    {
        unsigned int packed;
        int len = 0;
        packed = name_pack(g->product_name, &len);
        p[181] = (uint8_t)len;
        wr32le(p + 186, packed);
        wr16le(p + 190, (unsigned)(g->product_count < 0 ? 0 : (g->product_count > 9999 ? 9999 : g->product_count)));
    }

    /* ---- v3 block at bytes 192..335: app gallery, passive income, shorts
     *      reviews and the owner name (save version 1.4.0) ---- */
    {
        int n = g->app_count;
        if (n < 0) n = 0;
        if (n > APP_SLOTS) n = APP_SLOTS;
        for (int i = 0; i < APP_SLOTS; i++) {
            const AppSlot *a = i < n ? &g->apps[i] : 0;
            unsigned int packed = 0;
            unsigned int meta = 0;
            if (a) {
                int plen = 0, ver, stars, kind;
                packed = name_pack(a->name, &plen);
                kind = iclamp((int)a->kind, 0, APP_KIND_COUNT - 1);
                ver = iclamp((int)a->ver, 1, APP_VER_MAX);
                stars = iclamp((int)a->stars, 1, 5);
                meta = (unsigned)kind | ((unsigned)ver << 2) | ((unsigned)stars << 9);
            }
            wr32le(p + SAVE_V3_NAMES + i * 4, packed);
            wr32le(p + SAVE_V3_DOWNLOADS + i * 4, a ? save_u32(iclamp(a->downloads, 0, APP_DOWNLOADS_MAX)) : 0u);
            wr32le(p + SAVE_V3_EARNED + i * 4, a ? save_u32(iclamp(a->earned, 0, APP_EARNED_MAX)) : 0u);
            wr16le(p + SAVE_V3_META + i * 2, meta);
        }
        wr32le(p + SAVE_V3_UNCLAIMED, save_u32(iclamp(g->app_unclaimed, 0, APP_UNCLAIMED_MAX)));
        wr32le(p + SAVE_V3_TOTALDL, save_u32(iclamp(g->app_total_downloads, 0, APP_TOTAL_MAX)));
        wr32le(p + SAVE_V3_TOTALEARN, save_u32(iclamp(g->app_total_earned, 0, APP_TOTAL_MAX)));
        wr16le(p + SAVE_V3_SHORTS_COUNT, (unsigned)iclamp(g->shorts_count, 0, SHORTS_COUNT_MAX));
        p[SAVE_V3_SHORTS_LAST] = (g->last_shorts_id >= 0 && g->last_shorts_id < SHORTS_REVIEW_COUNT)
                                 ? (uint8_t)g->last_shorts_id : 0xFFu;
        wr16le(p + SAVE_V3_SHORTS_MASK, g->shorts_seen_mask & ((1u << SHORTS_REVIEW_COUNT) - 1u));
        {
            unsigned int opack = g->owner_name_set ? name_pack(g->owner_name, 0) : 0u;
            wr32le(p + SAVE_V3_OWNER, opack);
            p[SAVE_V3_OWNER_SET] = (uint8_t)(g->owner_name_set ? 1 : 0);
        }
    }

    wr32le(p + 8, game_crc32(p + 12, SAVE_V3_SIZE - 12));
    return SAVE_V3_SIZE;
}

/* shared payload parser: ver == 0 imports a 126-byte v1 save, ver == 1 a
 * 192-byte v2 save (both with safe defaults for every newer field and the
 * product name auto-registered as gallery slot 0), ver == 2 a 336-byte v3 save. */
static int import_save_payload(Game *g, const uint8_t *p, int ver)
{
    const uint8_t *q;
    uint32_t v[25];
    int i, pos;
    int version2 = (ver >= 1) ? 1 : 0;
    int version3 = (ver >= 2) ? 1 : 0;
    int stage, accessory, wear, theme, sound_on, sleeping, crack, snack;
    unsigned int acc_mask, theme_mask, keep_avail;
    unsigned int furn_u = 0, furn_p = 0, ach_mask = 0, evo_book = 0, weather_seen;
    int weather = WTH_CLEAR, weather_mode = 0, secret_form = SECRET_NONE, weather_t = 1800;
    int best_memory = 0, best_rhythm = 0, best_rps = 0;
    int memory_count = 0, rhythm_count = 0, rps_count = 0;
    int product_count = 0;
    char prod_name[32];
    /* v1.4.0 fields */
    AppSlot apps[APP_SLOTS];
    int app_count = 0, app_unclaimed = 0, app_total_dl = 0, app_total_earned = 0;
    int shorts_count = 0, last_shorts_id = -1;
    unsigned int shorts_mask = 0;
    char owner[32];
    int owner_set = 0;

    prod_name[0] = 0;
    owner[0] = 0;
    for (i = 0; i < APP_SLOTS; i++) apps[i] = (AppSlot){ 0 };

    q = p + 16;
    stage = q[0];
    accessory = q[1];
    wear = q[2];
    theme = q[3];
    sound_on = q[4];
    sleeping = q[5];
    crack = q[6];
    acc_mask = q[7];
    theme_mask = q[8];
    snack = q[9];
    q += 10;
    for (i = 0; i < 25; i++) { v[i] = rd32le(q); q += 4; }
    pos = (int)(q - p);
    if (pos != SAVE_V1_SIZE) return 0;

    if (stage < PET_EGG || stage > PET_PRO) return 0;
    if (accessory < ACC_NONE || accessory > ACC_SANTA) return 0;
    if (wear < ACC_NONE || wear >= (version2 ? ACC_COUNT : ACC_COUNT)) return 0;
    if (!version2 && wear > ACC_SANTA) return 0;
    if (theme < 0 || theme >= THEME_COUNT) return 0;
    if (sound_on > 1 || sleeping > 1 || crack > 3 || snack > 2) return 0;
    if (v[0] > 99) return 0;

    if (version2) {
        unsigned int acc32 = rd32le(p + 126);
        unsigned int theme32 = rd32le(p + 130);
        acc_mask = acc32 & (((1u << ACC_COUNT) - 1u) & ~1u);
        theme_mask = (theme32 & ((1u << THEME_COUNT) - 1u)) | (1u << THEME_MINT);
        furn_u = rd32le(p + 134) & ((1u << FURN_COUNT) - 1u);
        furn_p = rd32le(p + 138) & ((1u << FURN_COUNT) - 1u) & furn_u;
        ach_mask = rd32le(p + 142) & ((1u << ACH_COUNT) - 1u);
        evo_book = rd32le(p + 146) & ((1u << (SECRET_COUNT - 1)) - 1u);
        weather = p[178];
        weather_mode = p[179];
        secret_form = p[180];
        if (weather < 0 || weather >= WTH_COUNT) return 0;
        if (weather_mode < 0 || weather_mode > 1) return 0;
        if (secret_form < SECRET_NONE || secret_form >= SECRET_COUNT) return 0;
        weather_seen = rd32le(p + 150) & ((1u << WTH_COUNT) - 1u);
        weather_t = (int)rd32le(p + 182);
        if (weather_t < 0 || weather_t > 200000) weather_t = 1800;
        best_memory = iclamp((int)rd32le(p + 154), 0, 1000000);
        best_rhythm = iclamp((int)rd32le(p + 158), 0, 1000000);
        best_rps = iclamp((int)rd32le(p + 162), 0, 1000000);
        memory_count = iclamp((int)rd32le(p + 166), 0, 10000000);
        rhythm_count = iclamp((int)rd32le(p + 170), 0, 10000000);
        rps_count = iclamp((int)rd32le(p + 174), 0, 10000000);
        {
            int nlen = p[181];
            unsigned int packed = rd32le(p + 186);
            if (nlen > NAME_MAX_LEN) nlen = NAME_MAX_LEN;
            name_unpack(packed, nlen, prod_name);
            product_count = iclamp((int)rd16le(p + 190), 0, 9999);
        }
    } else {
        acc_mask &= 0x1Eu;                       /* legacy v1 accessories only */
        theme_mask &= (1u << THEME_COUNT) - 1u;
        theme_mask |= (1u << THEME_MINT);
        weather_seen = (1u << WTH_CLEAR);
    }

    if (version3) {
        /* ---- v3 block: app gallery, passive income, shorts reviews, owner ---- */
        for (i = 0; i < APP_SLOTS; i++) {
            unsigned int packed = rd32le(p + SAVE_V3_NAMES + i * 4);
            unsigned int meta;
            char nm[32];
            name_unpack(packed, NAME_MAX_LEN, nm);
            if (!nm[0]) break;                    /* slots are contiguous from 0 */
            apps[i].ver = 1; apps[i].stars = 2; apps[i].kind = 0;
            apps[i].downloads = 0; apps[i].earned = 0; apps[i].name[0] = 0;
            name_copy_bounded(apps[i].name, (int)sizeof(apps[i].name), nm);
            meta = rd16le(p + SAVE_V3_META + i * 2);
            apps[i].kind = (uint8_t)(meta & 3u);
            apps[i].ver = (uint8_t)iclamp((int)((meta >> 2) & 0x7Fu), 1, APP_VER_MAX);
            apps[i].stars = (uint8_t)iclamp((int)((meta >> 9) & 7u), 1, 5);
            if (apps[i].kind >= APP_KIND_COUNT) apps[i].kind = APP_KIND_ROBOT;
            apps[i].downloads = iclamp((int)rd32le(p + SAVE_V3_DOWNLOADS + i * 4), 0, APP_DOWNLOADS_MAX);
            apps[i].earned = iclamp((int)rd32le(p + SAVE_V3_EARNED + i * 4), 0, APP_EARNED_MAX);
            app_count++;
        }
        app_unclaimed = iclamp((int)rd32le(p + SAVE_V3_UNCLAIMED), 0, APP_UNCLAIMED_MAX);
        app_total_dl = iclamp((int)rd32le(p + SAVE_V3_TOTALDL), 0, APP_TOTAL_MAX);
        app_total_earned = iclamp((int)rd32le(p + SAVE_V3_TOTALEARN), 0, APP_TOTAL_MAX);
        shorts_count = iclamp((int)rd16le(p + SAVE_V3_SHORTS_COUNT), 0, SHORTS_COUNT_MAX);
        last_shorts_id = p[SAVE_V3_SHORTS_LAST];
        if (last_shorts_id < 0 || last_shorts_id >= SHORTS_REVIEW_COUNT) last_shorts_id = -1;
        shorts_mask = rd16le(p + SAVE_V3_SHORTS_MASK) & ((1u << SHORTS_REVIEW_COUNT) - 1u);
        if (last_shorts_id >= 0) shorts_mask |= 1u << last_shorts_id;
        if (p[SAVE_V3_OWNER_SET] == 1) {
            name_unpack(rd32le(p + SAVE_V3_OWNER), NAME_MAX_LEN, owner);
            if (owner[0]) owner_set = 1;
        }
    } else if (version2 && product_count > 0 && prod_name[0]) {
        /* v2 -> v3 migration: keep the last released product (e.g. 트래버os) as
         * gallery slot 0 so nothing the player made is lost */
        unsigned int h = 0;
        const char *cp = prod_name;
        apps[0] = (AppSlot){ 0 };
        name_copy_bounded(apps[0].name, (int)sizeof(apps[0].name), prod_name);
        while (*cp) { h = h * 31u + (unsigned char)*cp++; }
        apps[0].kind = (uint8_t)(h % APP_KIND_COUNT);
        apps[0].ver = 1;
        apps[0].stars = 2;
        apps[0].downloads = iclamp(product_count * 10, 0, APP_DOWNLOADS_MAX);
        apps[0].earned = 0;
        app_count = 1;
    }
    if (secret_form > SECRET_NONE) evo_book |= (1u << (secret_form - 1));
    if (stage < PET_PRO) secret_form = SECRET_NONE;
    weather_seen |= (1u << weather);

    if (wear > 0 && !(acc_mask & (1u << wear))) wear = 0;
    if (theme > 0 && !(theme_mask & (1u << theme))) theme = THEME_MINT;

    keep_avail = (unsigned int)g->save_available;
    *g = (Game){ 0 };
    g->save_available = (int)keep_avail;

    g->rng = v[24] ? v[24] : 0x1234567u;
    g->sound_on = sound_on;
    g->stage = stage;
    g->accessory = accessory;
    g->wear_accessory = wear;
    g->acc_unlocked = acc_mask;
    g->theme = theme;
    g->theme_unlocked = theme_mask;
    g->snack_kind = snack;
    g->level = iclamp((int)v[0], 1, 99);
    g->xp = iclamp((int)v[1], 0, 100000000);
    g->food = iclamp((int)v[2], 0, 100);
    g->happy = iclamp((int)v[3], 0, 100);
    g->energy = iclamp((int)v[4], 0, 100);
    g->clean = iclamp((int)v[5], 0, 100);
    g->hatch_t = iclamp((int)v[6], 1, 100000);
    g->hatch_crack = crack;
    g->age_frames = iclamp((int)v[7], 0, 2000000000);
    g->care_streak = iclamp((int)v[8], 0, 1000000);
    g->total_pats = iclamp((int)v[9], 0, 100000000);
    g->play_count = iclamp((int)v[10], 0, 10000000);
    g->best_score = iclamp((int)v[11], 0, 1000000);
    g->best_jump = iclamp((int)v[12], 0, 1000000);
    g->jump_count = iclamp((int)v[13], 0, 10000000);
    g->coins = iclamp((int)v[14], 0, 9999999);
    g->stars420 = iclamp((int)v[15], 0, 1000000);
    g->total_feeds = iclamp((int)v[16], 0, 100000000);
    g->total_cleans = iclamp((int)v[17], 0, 100000000);
    g->mess = iclamp((int)v[18], 0, 3);
    g->dec_food = iclamp((int)v[19], 0, 5000);
    g->dec_happy = iclamp((int)v[20], 0, 5000);
    g->dec_energy = iclamp((int)v[21], 0, 5000);
    g->dec_clean = iclamp((int)v[22], 0, 5000);
    g->enc_sleep = iclamp((int)v[23], 0, 1000);
    if (stage == PET_EGG) g->sleeping = 0;
    else g->sleeping = sleeping;

    /* v1.3.0 extended fields */
    g->furn_unlocked = furn_u;
    g->furn_placed = furn_p;
    g->ach_mask = ach_mask;
    g->evo_book = evo_book;
    g->secret_form = secret_form;
    g->weather = weather;
    g->weather_mode = weather_mode;
    g->weather_t = weather_t;
    g->weather_seen = weather_seen;
    g->best_memory = best_memory;
    g->best_rhythm = best_rhythm;
    g->best_rps = best_rps;
    g->memory_count = memory_count;
    g->rhythm_count = rhythm_count;
    g->rps_count = rps_count;
    g->mem_flip_a = -1;
    g->mem_flip_b = -1;
    g->stats_page = 0;
    g->shop_sel = 0;
    g->play_pick = 0;
    g->product_count = product_count;
    str_copy(g->product_name, prod_name);
    /* v1.4.0 fields */
    for (i = 0; i < APP_SLOTS; i++) g->apps[i] = i < app_count ? apps[i] : (AppSlot){ 0 };
    g->app_count = app_count;
    g->app_unclaimed = app_unclaimed;
    g->app_total_downloads = app_total_dl;
    g->app_total_earned = app_total_earned;
    g->app_income_t = APP_INCOME_FRAMES;
    g->app_sel = 0;
    g->app_msg_t = 0;
    g->app_msg[0] = 0;
    g->last_shorts_id = last_shorts_id;
    g->shorts_seen_mask = shorts_mask;
    g->shorts_count = shorts_count;
    g->name_mode = NAME_MODE_PRODUCT;
    g->owner_name[0] = 0;
    if (owner_set) name_copy_bounded(g->owner_name, (int)sizeof(g->owner_name), owner);
    g->owner_name_set = owner_set;
    /* v1/v2 saves (and any v3 save that has no owner name yet) ask once */
    g->owner_prompt_pending = owner_set ? 0 : 1;
    g->room_act = ACT_IDLE;
    g->act_t = 0;
    g->act_idle_t = 150;
    g->coding_t = 0;
    g->prod_kind = 0;
    g->prod_show_t = 0;
    g->prod_pending = 0;
    g->show_name_menu = 0;
    g->name_len = 0;
    g->name_focus = 0;
    g->name_cur[0] = 0;

    g->state = ST_TITLE;
    g->save_loaded = 1;
    g->mood = calc_mood(g);
    g->blink_t = 90;
    g->gift_timer = 1800;
    for (i = 0; i < MAX_PARTICLES; i++) g->pt[i].kind = PT_NONE;
    for (i = 0; i < MG_ITEMS; i++) { g->mg_items[i].alive = 0; g->mg_items[i].kind = ITEM_NONE; }
    for (i = 0; i < RHY_NOTES; i++) { g->rhy_notes[i].alive = 0; g->rhy_notes[i].judged = 0; }
    return 1;
}

int game_import_save(Game *g, const void *buf, int len)
{
    const uint8_t *p = (const uint8_t *)buf;
    unsigned int ver, size;

    if (!g || !buf || len < 12) return 0;
    if (p[0] != 'T' || p[1] != 'R' || p[2] != 'V' || p[3] != 'P') return 0;
    ver = rd16le(p + 4);
    size = rd16le(p + 6);
    if (ver == SAVE_V1_VERSION) {
        if (len != SAVE_V1_SIZE || size != SAVE_V1_SIZE) return 0;
        if (rd32le(p + 8) != game_crc32(p + 12, SAVE_V1_SIZE - 12)) return 0;
        return import_save_payload(g, p, 0);
    }
    if (ver == SAVE_V2_VERSION) {
        if (len != SAVE_V2_SIZE || size != SAVE_V2_SIZE) return 0;
        if (rd32le(p + 8) != game_crc32(p + 12, SAVE_V2_SIZE - 12)) return 0;
        return import_save_payload(g, p, 1);
    }
    if (ver == SAVE_VERSION) {
        if (len != SAVE_V3_SIZE || size != SAVE_V3_SIZE) return 0;
        if (rd32le(p + 8) != game_crc32(p + 12, SAVE_V3_SIZE - 12)) return 0;
        return import_save_payload(g, p, 2);
    }
    return 0;
}

void game_save_done(Game *g, int ok, int manual)
{
    g->save_request = 0;
    if (ok) g->save_dirty = 0;
    if (manual) {
        g->save_manual = 0;
        g->save_toast_t = 110;
        g->save_toast_ok = ok ? 1 : 0;
        sfx_play(g, ok ? SFX_SAVE : SFX_DENY);
    }
}

void game_set_save_available(Game *g, int avail)
{
    g->save_available = avail ? 1 : 0;
}
