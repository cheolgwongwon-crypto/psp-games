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
    int i = 0;
    while (s[i] && i < 7) { g->pop_txt[i] = s[i]; i++; }
    g->pop_txt[i] = 0;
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
    int i = 0;
    while (s[i] && i < 23) { g->shop_msg[i] = s[i]; i++; }
    g->shop_msg[i] = 0;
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
 *   arm_up : 1 = left arm raised / waving
 *   blush  : 1 = draw pink cheeks
 */
static void pet_draw(uint16_t *fb, int cx, int bottom, int w, int h, int eyes, int mouth,
                     int access, int arm_up, int blush)
{
    int bx = PET_PAD, by = PET_PADT;
    int rad, gap, t, y1, y2, stem, mid_end, sr;
    int fr, fry, ar, step, i;
    int ox, oy;
    int exL, exR, ey, erx, ery, mx, my, small;
    int gx, gy, grx, gry, dx, dy;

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
    m_blit(fb, pet_mask_buf, PET_MW, PET_MH, ox, oy, C_PET_HI, C_PET_BODY, C_PET_LO, C_PET_LINE);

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
            if (pet_mask_buf[vx * PET_MW + vy]) gfx_pixel(fb, ox + vy, oy + vx, C_PET_GLOSS);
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

    if (access != ACC_SHADES) {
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
    if (h <= 26 && access == ACC_NONE) draw_sprout(fb, cx, oy + by);

    /* --- worn accessories (classic PRO or shop dress-up on any stage) --- */
    if (access == ACC_SHADES) {
        draw_shades(fb, cx, oy + by, w, h);
    } else if (access == ACC_CROWN) {
        draw_crown(fb, cx, oy + by);
    } else if (access == ACC_HEADPHONES) {
        draw_headphones(fb, cx, oy + by, w);
    } else if (access == ACC_SANTA) {
        draw_santa_hat(fb, cx, oy + by, w);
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
        by = 28;
    } else {
        head_top = 104;
        {
            int acc = game_equipped_acc(g);
            if (g->stage == PET_BABY) head_top = 146 - 25 - 9;
            else if (g->stage == PET_KID) head_top = 146 - 36 - 4;
            else if (g->stage >= PET_PRO) head_top = 146 - 42 - 4;
            if (acc == ACC_CROWN) head_top -= 15;
            else if (acc == ACC_SANTA) head_top -= 10;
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

static void draw_window_glass(uint16_t *fb, const Game *g, int gx, int gy, int gw, int gh, int night)
{
    int x0 = gx, y0 = gy, x1 = gx + gw - 1, y1 = gy + gh - 1;
    int i;
    int cxh = gx + 52, tipy = gy + gh - 26;

    if (night) {
        static const int8_t stars[][2] = {
            { 6, 10 }, { 18, 6 }, { 30, 14 }, { 44, 8 }, { 62, 6 }, { 72, 18 },
            { 10, 28 }, { 24, 36 }, { 40, 32 }, { 70, 34 }, { 14, 48 }, { 34, 52 },
            { 54, 48 }, { 74, 56 }
        };
        gfx_gradient_rect(fb, gx, gy, gw, gh, C_NIGHT_TOP, C_NIGHT_BOT);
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
        /* crescent moon */
        {
            int mx2 = gx + 56, my2 = gy + 16;
            uint16_t mbg = gfx_mix(C_NIGHT_TOP, C_NIGHT_BOT, ((my2 - gy) * 16) / gh);
            gfx_fill_circle(fb, mx2, my2, 8, C_MOON);
            gfx_fill_circle(fb, mx2 - 5, my2 - 3, 7, mbg);
        }
    } else {
        int c1x, c2x;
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
    clip_ellipse(fb, gx + 30, gy + gh, 42, 17, night ? C_HILL_DK : C_HILL, x0, y0, x1, y1);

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

static const int8_t mess_pos[3][2] = { { 48, 156 }, { 74, 179 }, { 160, 185 } };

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
        if (g->blink_anim > 0 && (eyes == EYE_OPEN || eyes == EYE_SURPRISED)) eyes = EYE_BLINK;
        if (g->pet_anim <= 0 && !g->sleeping) {
            bob = g->mood == MOOD_HAPPY ? tri_wave(g->frame, 72, 2) : tri_wave(g->frame, 96, 1);
        }

        gfx_fill_ellipse(fb, cx, 148, small ? 16 : 24, 5, gfx_mix(room_pal(g)->cushion, room_pal(g)->cushion_dk, 10));
        pet_draw(fb, cx, base_y - bob - hop, w, h, eyes, mouth, access, arm_up, blush);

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
    draw_particles(g, fb);
    draw_gift_event(g, fb);
    draw_pop(g, fb);
    draw_bubble(g, fb);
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
    char buf[48];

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
                 g->stage == PET_PRO ? g->accessory : ACC_NONE, arm_up, 1);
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
    str_copy(buf, "SCORE ");
    str_cat_int(buf, g->mg_score);
    gfx_text_center(fb, 48, 11, buf, C_TXT, 1);

    gfx_round_rect(fb, 166, 5, 84, 19, 9, PIX15(2, 3, 7), C_MINT);
    str_copy(buf, "TIME ");
    str_cat_int(buf, (g->mg_t + 59) / 60);
    str_cat(buf, "s");
    gfx_text_center(fb, 208, 11, buf, C_TXT, 1);

    if (g->mg_phase == MG_PHASE_RUN && g->mg_combo >= 2) {
        str_copy(buf, "COMBO x");
        str_cat_int(buf, g->mg_combo);
        gfx_text_center_shadow(fb, 128, 10, buf, C_GOLD_HI, PIX15(3, 2, 0), 1);
    }

    /* 420 catch flash frame */
    if (g->mg_flash > 0) gfx_round_rect_line(fb, 1, 1, 254, 190, 6, C_WHITE);

    /* countdown */
    if (g->mg_phase == MG_PHASE_COUNT) {
        const char *s;
        int n = (g->mg_t + 59) / 60;
        if (g->mg_t <= 55) s = "GO!";
        else if (n >= 3) s = "3";
        else if (n == 2) s = "2";
        else s = "1";
        gfx_text_center_shadow(fb, 128, 38, "GET READY!", C_TXT, C_MINT_DK, 2);
        gfx_text_center_shadow(fb, 128, 68, s, C_WHITE, C_MINT_DK, (g->mg_t <= 55) ? 6 : 8);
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
    char buf[48];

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
                 game_equipped_acc(g), arm_up, 1);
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
    str_copy(buf, "SCORE ");
    str_cat_int(buf, g->mg_score);
    gfx_text_center(fb, 48, 11, buf, C_TXT, 1);

    gfx_round_rect(fb, 166, 5, 84, 19, 9, PIX15(2, 3, 7), C_MINT);
    str_copy(buf, "TIME ");
    str_cat_int(buf, (g->mg_t + 59) / 60);
    str_cat(buf, "s");
    gfx_text_center(fb, 208, 11, buf, C_TXT, 1);

    if (g->mg_phase == MG_PHASE_RUN && g->mg_combo >= 2) {
        str_copy(buf, "COMBO x");
        str_cat_int(buf, g->mg_combo);
        gfx_text_center_shadow(fb, 128, 10, buf, C_GOLD_HI, PIX15(3, 2, 0), 1);
    }

    if (g->mg_flash > 0) gfx_round_rect_line(fb, 1, 1, 254, 190, 6, C_WHITE);

    if (g->mg_phase == MG_PHASE_COUNT) {
        const char *s;
        int n = (g->mg_t + 59) / 60;
        if (g->mg_t <= 55) s = "GO!";
        else if (n >= 3) s = "3";
        else if (n == 2) s = "2";
        else s = "1";
        gfx_text_center_shadow(fb, 128, 38, "READY TO JUMP!", C_TXT, PIX15(7, 3, 4), 2);
        gfx_text_center_shadow(fb, 128, 68, s, C_WHITE, PIX15(7, 3, 4), (g->mg_t <= 55) ? 6 : 8);
    }

    draw_bubble(g, fb);
}

static void render_play_top(Game *g, uint16_t *fb)
{
    if (g->mg_mode == MG_MODE_JUMP) render_jump_top(g, fb);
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
    char buf[48];
    int bx = 76, by = 4, bw = 36, bh = 14;

    gfx_fill_rect(fb, 0, 0, 256, 22, PIX15(2, 2, 6));
    gfx_fill_rect(fb, 0, 21, 256, 1, C_MINT);
    gfx_fill_rect(fb, 0, 22, 256, 1, C_MINT_DK);

    gfx_text_shadow(fb, 4, 3, "TREVOR", C_TXT_MINT, PIX15(1, 8, 7), 2);

    gfx_round_rect(fb, bx, by, bw, bh, 5, stage_badge_fill(g->stage), C_MINT_DK);
    gfx_text_center(fb, bx + bw / 2, by + 4, game_stage_name(g->stage), C_TXT_DARK, 1);

    str_copy(buf, "LV ");
    str_cat_int(buf, g->level > 99 ? 99 : g->level);
    gfx_text(fb, 114, 8, buf, C_TXT, 1);

    str_copy(buf, "AGE ");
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
        int shown = g->coins > 999 ? 999 : g->coins;
        fmt_int(buf, shown);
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
                               "GIFT!", PIX15(5, 2, 0), C_GOLD_HI, 1);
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
    static const char *const labels[BTN_COUNT] = { "FEED", "PLAY", "CLEAN", "SLEEP", "PET", "STATS" };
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

    if (i == BTN_SLEEP && g->sleeping) label = "WAKE";
    gfx_text_center_shadow(fb, bx + BTN_W / 2, by + 43, label, C_TXT, border, 2);
}

static void draw_stat_bars(const Game *g, uint16_t *fb)
{
    static const char *const names[4] = { "FOOD", "HAPPY", "ENERGY", "CLEAN" };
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

static const char *const shop_acc_names[5] = { "AUTO", "CROWN", "SHADES", "PHONES", "SANTA" };
static const int shop_acc_ids[5] = { ACC_NONE, ACC_CROWN, ACC_SHADES, ACC_HEADPHONES, ACC_SANTA };
static const char *const shop_theme_names[4] = { "MINT", "BERRY", "NIGHT", "GOLD" };
static const char *const shop_treat_names[2] = { "STRAWBERRY CAKE", "GOLDEN 420 CARROT" };

static void draw_stats_panel(const Game *g, uint16_t *fb)
{
    char buf[48];
    int y;
    int frac = 0;

    gfx_round_rect(fb, 3, 23, 250, 166, 9, C_PANEL, C_MINT);
    gfx_round_rect_line(fb, 4, 24, 248, 164, 8, C_MINT_DK);
    gfx_fill_round_rect(fb, 5, 25, 246, 17, 6, PIX15(2, 5, 6));
    gfx_text_center(fb, 88, 28, "TREVOR STATS", C_TXT_MINT, 2);

    /* subtle SD status + crisp SHOP button in the header */
    if (g->save_available) gfx_text(fb, 163, 31, "SD OK", C_TXT_DIM, 1);
    else gfx_text(fb, 163, 31, "NO SD", C_WARN, 1);
    gfx_round_rect(fb, ST_SHOP_X, ST_SHOP_Y, ST_SHOP_W, ST_SHOP_H, 4,
                   PIX15(10, 8, 4), PIX15(25, 19, 6));
    gfx_text_center(fb, ST_SHOP_X + ST_SHOP_W / 2, ST_SHOP_Y + 5, "SHOP", C_GOLD_HI, 1);

    y = 47;
    gfx_text(fb, 10, y, "STAGE", C_TXT_DIM, 1);
    gfx_text(fb, 50, y, game_stage_name(g->stage), C_TXT_MINT, 1);
    gfx_text(fb, 132, y, "MOOD", C_TXT_DIM, 1);
    gfx_text(fb, 172, y, game_mood_name(g->mood), mood_color(g->mood), 1);

    y = 59;
    gfx_text(fb, 10, y, "CARE STREAK", C_TXT_DIM, 1);
    fmt_int(buf, g->care_streak);
    gfx_text_right(fb, 122, y, buf, C_TXT, 1);
    gfx_text(fb, 132, y, "TOTAL PETS", C_TXT_DIM, 1);
    fmt_int(buf, g->total_pats);
    gfx_text_right(fb, 246, y, buf, C_TXT, 1);

    y = 71;
    gfx_text(fb, 10, y, "BEST CATCH", C_TXT_DIM, 1);
    fmt_int(buf, g->best_score);
    gfx_text_right(fb, 122, y, buf, C_GOLD_HI, 1);
    gfx_text(fb, 132, y, "420 CLUB", C_TXT_DIM, 1);
    str_copy(buf, "x ");
    str_cat_int(buf, g->stars420);
    gfx_text_right(fb, 246, y, buf, C_GOLD, 1);

    y = 83;
    gfx_text(fb, 10, y, "COINS", C_TXT_DIM, 1);
    fmt_int(buf, g->coins);
    gfx_text_right(fb, 122, y, buf, C_GOLD, 1);
    gfx_text(fb, 132, y, "PLAYS", C_TXT_DIM, 1);
    fmt_int(buf, g->play_count);
    gfx_text_right(fb, 246, y, buf, C_TXT, 1);

    /* next evolution */
    gfx_text(fb, 10, 95, "NEXT EVOLUTION", C_TXT_DIM, 1);
    if (g->stage == PET_BABY) {
        int tgt = 40;
        frac = g->xp * 100 / tgt;
        str_copy(buf, "LV ");
        str_cat_int(buf, g->level);
        str_cat(buf, " > 3  (XP ");
        str_cat_int(buf, g->xp > tgt ? tgt : g->xp);
        str_cat(buf, "/40)");
    } else if (g->stage == PET_KID) {
        int tgt = 100;
        frac = (g->xp - 40) * 100 / (tgt - 40);
        str_copy(buf, "LV ");
        str_cat_int(buf, g->level);
        str_cat(buf, " > 6  (XP ");
        str_cat_int(buf, g->xp > tgt ? tgt : (g->xp < 40 ? 40 : g->xp));
        str_cat(buf, "/100)");
    } else if (g->stage == PET_PRO) {
        frac = 100;
        str_copy(buf, "MAX STAGE!  LV ");
        str_cat_int(buf, g->level);
    } else {
        frac = 0;
        str_copy(buf, "HATCH THE EGG!");
    }
    if (frac < 0) frac = 0;
    if (frac > 100) frac = 100;
    gfx_text_right(fb, 246, 95, buf, C_TXT, 1);

    gfx_round_rect(fb, 10, 105, 236, 11, 5, C_BARBG, PIX15(8, 10, 18));
    {
        int fw = 232 * frac / 100;
        if (fw > 0) {
            if (fw < 6) fw = 6;
            gfx_fill_round_rect(fb, 12, 107, fw, 7, 3, C_MINT);
            if (fw > 10) gfx_hline(fb, 14, 12 + fw - 2, 108, C_MINT_HI);
        }
    }

    /* golden 420 badge */
    gfx_round_gradient(fb, 8, 120, 240, 34, 8, C_GOLD_HI, C_GOLD, C_GOLD_LINE);
    gfx_text(fb, 15, 126, "420", PIX15(5, 2, 0), 2);
    str_copy(buf, "CLUB x ");
    str_cat_int(buf, g->stars420);
    gfx_text(fb, 58, 125, buf, PIX15(4, 2, 0), 1);
    gfx_text(fb, 58, 137, "GOLD 420 STAR = +42 COINS!", PIX15(5, 3, 0), 1);
    draw_sparkle(fb, 234, 127, 3, C_WHITE);
    draw_sparkle(fb, 224, 144, 2, C_WHITE);
    draw_sparkle(fb, 49, 145, 2, C_WHITE);

    /* brief SAVED! / SAVE FAILED toast */
    if (g->save_toast_t > 0) {
        int tw = 82, tx = 128 - tw / 2, ty = 130;
        if (g->save_toast_ok) {
            gfx_round_rect(fb, tx, ty, tw, 20, 7, C_TXT_MINT, PIX15(1, 10, 9));
            gfx_text_center_shadow(fb, 128, ty + 6, "SAVED!", PIX15(1, 11, 9), C_WHITE, 1);
        } else {
            gfx_round_rect(fb, tx, ty, tw, 20, 7, PIX15(31, 9, 9), PIX15(20, 2, 2));
            gfx_text_center_shadow(fb, 128, ty + 6, "SAVE FAILED", C_WHITE, PIX15(20, 2, 2), 1);
        }
        draw_sparkle(fb, tx + 5, ty + 5, 2, C_WHITE);
    }

    /* SAVE / CLOSE / RESET buttons */
    gfx_round_gradient(fb, ST_SAVE_X, ST_SAVE_Y, ST_SAVE_W, ST_SAVE_H, 8,
                       PIX15(10, 26, 23), PIX15(3, 18, 17), PIX15(1, 10, 10));
    gfx_text_center(fb, ST_SAVE_X + ST_SAVE_W / 2, ST_SAVE_Y + 7, "SAVE", C_TXT, 2);

    gfx_round_gradient(fb, ST_CLOSE_X, ST_CLOSE_Y, ST_CLOSE_W, ST_CLOSE_H, 8,
                       PIX15(19, 20, 27), PIX15(12, 14, 22), PIX15(5, 6, 10));
    gfx_text_center(fb, ST_CLOSE_X + ST_CLOSE_W / 2, ST_CLOSE_Y + 7, "CLOSE", C_TXT, 2);

    if (g->stats_confirm > 0 && ((g->frame / 12) & 1)) {
        gfx_round_gradient(fb, ST_RESET_X, ST_RESET_Y, ST_RESET_W, ST_RESET_H, 8,
                           PIX15(31, 12, 12), PIX15(24, 5, 5), PIX15(31, 24, 24));
        gfx_text_center(fb, ST_RESET_X + ST_RESET_W / 2, ST_RESET_Y + 7, "AGAIN!", C_WHITE, 2);
    } else if (g->stats_confirm > 0) {
        gfx_round_gradient(fb, ST_RESET_X, ST_RESET_Y, ST_RESET_W, ST_RESET_H, 8,
                           PIX15(18, 5, 7), PIX15(11, 2, 4), PIX15(28, 10, 12));
        gfx_text_center(fb, ST_RESET_X + ST_RESET_W / 2, ST_RESET_Y + 7, "AGAIN!", PIX15(31, 22, 22), 2);
    } else {
        gfx_round_gradient(fb, ST_RESET_X, ST_RESET_Y, ST_RESET_W, ST_RESET_H, 8,
                           PIX15(16, 5, 7), PIX15(9, 2, 4), PIX15(24, 8, 10));
        gfx_text_center(fb, ST_RESET_X + ST_RESET_W / 2, ST_RESET_Y + 7, "RESET", PIX15(31, 20, 20), 2);
    }
}

/* ------------------------------------------------------------ SHOP panel */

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
        } else {
            gfx_fill_round_rect(fb, cx - 10, cy - 1, 20, 5, 2, C_WHITE);
            tri_up_fill(fb, cx, cy, 8, 9, C_GIFT);
            gfx_hline(fb, cx - 8, cx + 8, cy, PIX15(20, 2, 4));
            gfx_fill_circle(fb, cx + 6, cy - 8, 3, C_WHITE);
            gfx_pixel(fb, cx + 5, cy - 9, PIX15(23, 24, 28));
        }
    } else if (tab == SHOP_TAB_THEME) {
        const RoomPal *p = &room_pals[idx];
        gfx_fill_round_rect(fb, cx - 11, cy - 10, 22, 20, 4, p->wall_top);
        gfx_fill_rect(fb, cx - 10, cy, 20, 8, p->floor_lt);
        gfx_fill_ellipse(fb, cx, cy + 5, 8, 3, p->rug);
        gfx_fill_ellipse(fb, cx, cy + 2, 6, 2, p->cushion);
        gfx_fill_circle(fb, cx + 8, cy - 6, 2, p->bag_hi);
        gfx_round_rect_line(fb, cx - 11, cy - 10, 22, 20, 4, PIX15(26, 26, 30));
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
        if (acc == ACC_NONE) str_copy(buf, g->wear_accessory == 0 ? "WEARING" : "USE AUTO");
        else if (!(g->acc_unlocked & (1u << acc))) { str_copy(buf, "BUY "); str_cat_int(buf, price); }
        else str_copy(buf, g->wear_accessory == acc ? "WEARING" : "WEAR");
    } else if (tab == SHOP_TAB_THEME) {
        if (!(g->theme_unlocked & (1u << idx))) { str_copy(buf, "BUY "); str_cat_int(buf, price); }
        else str_copy(buf, g->theme == idx ? "ACTIVE" : "USE");
    } else {
        str_copy(buf, "USE ");
        str_cat_int(buf, price);
        str_cat(buf, "c");
    }
}

static void draw_shop_panel(const Game *g, uint16_t *fb)
{
    char buf[48];
    int i, x, y, w, h;

    gfx_round_rect(fb, 3, 23, 250, 166, 9, C_PANEL, C_MINT);
    gfx_round_rect_line(fb, 4, 24, 248, 164, 8, C_MINT_DK);
    gfx_fill_round_rect(fb, 5, 25, 246, 17, 6, PIX15(2, 5, 6));
    gfx_text(fb, 10, 28, "TREVOR SHOP", C_GOLD_HI, 2);
    draw_coin_icon(fb, 155, 28);
    fmt_int(buf, g->coins);
    gfx_text_right(fb, 191, 31, buf, C_GOLD_HI, 1);
    gfx_round_rect(fb, SHOP_CLOSE_X, SHOP_CLOSE_Y, SHOP_CLOSE_W, SHOP_CLOSE_H, 4,
                   PIX15(12, 14, 22), PIX15(7, 8, 14));
    gfx_text_center(fb, SHOP_CLOSE_X + SHOP_CLOSE_W / 2, SHOP_CLOSE_Y + 5, "CLOSE", C_TXT, 1);

    /* category tabs */
    {
        static const char *const tab_names[3] = { "ACC", "THEME", "TREAT" };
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
        for (i = 0; i < 5; i++) {
            int col = i & 1, row = i >> 1;
            int acc = shop_acc_ids[i];
            int owned = (acc == ACC_NONE) || (g->acc_unlocked & (1u << acc)) != 0;
            int wearing = (acc == ACC_NONE) ? (g->wear_accessory == 0) : (g->wear_accessory == acc);
            int sel = (i == g->shop_sel);
            x = SHOP_CARD_X0 + col * (SHOP_CARD_CW + SHOP_CARD_GAP);
            y = 68 + row * 29; w = SHOP_CARD_CW; h = 26;
            if (sel) gfx_round_rect_line(fb, x - 2, y - 2, w + 4, h + 4, 8, C_WHITE);
            gfx_round_gradient(fb, x, y, w, h, 7,
                               sel ? PIX15(13, 25, 24) : (owned ? PIX15(16, 18, 26) : PIX15(10, 11, 18)),
                               sel ? PIX15(5, 16, 18) : PIX15(7, 8, 14),
                               sel ? C_MINT : (wearing ? C_GOLD : PIX15(5, 6, 11)));
            draw_shop_icon(fb, SHOP_TAB_ACC, i, x + 14, y + 13);
            gfx_text(fb, x + 28, y + 5, shop_acc_names[i], C_TXT, 1);
            if (wearing) gfx_text(fb, x + 28, y + 15, "WEARING", C_TXT_MINT, 1);
            else if (owned) gfx_text(fb, x + 28, y + 15, "EQUIP", C_TXT, 1);
            else {
                str_copy(buf, "BUY ");
                str_cat_int(buf, game_shop_price(SHOP_TAB_ACC, i));
                gfx_text(fb, x + 28, y + 15, buf, C_GOLD_HI, 1);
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
            gfx_text(fb, x + 40, y + 8, shop_theme_names[i], C_TXT, 1);
            if (active) gfx_text(fb, x + 40, y + 21, "ACTIVE", C_TXT_MINT, 1);
            else if (owned) gfx_text(fb, x + 40, y + 21, "USE", C_TXT, 1);
            else {
                str_copy(buf, "BUY ");
                str_cat_int(buf, game_shop_price(SHOP_TAB_THEME, i));
                gfx_text(fb, x + 40, y + 21, buf, C_GOLD_HI, 1);
            }
            if (active) gfx_fill_circle(fb, x + w - 10, y + 9, 4, C_GOLD);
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
                     i == 0 ? "FOOD +35  HAPPY +15" : "FOOD +42 HAPPY +20 XP +15",
                     i == 0 ? C_TXT_MINT : C_GOLD_HI, 1);
            str_copy(buf, i == 0 ? "TAP BUY & FEED - " : "420 CLUB +1 - ");
            str_cat_int(buf, game_shop_price(SHOP_TAB_TREAT, i));
            str_cat(buf, "c");
            gfx_text(fb, x + 46, y + 28, buf, C_TXT_DIM, 1);
        }
    }

    /* footer: contextual action button + message/hints */
    if (g->shop_msg_t > 0 && g->shop_msg[0]) {
        gfx_text(fb, 8, 160, g->shop_msg, C_GOLD_HI, 1);
        gfx_text(fb, 8, 172, "A: USE  B: BACK", C_TXT_DIM, 1);
    } else {
        gfx_text(fb, 8, 160, "TAP A CARD", C_TXT_DIM, 1);
        gfx_text(fb, 8, 172, "L/R: TAB  B: BACK", C_TXT_DIM, 1);
    }
    shop_action_text(g, buf);
    gfx_round_gradient(fb, SHOP_ACT_X, SHOP_ACT_Y, SHOP_ACT_W, SHOP_ACT_H, 9,
                       C_MINT_HI, C_MINT, C_MINT_DK);
    gfx_text_center(fb, SHOP_ACT_X + SHOP_ACT_W / 2, SHOP_ACT_Y + 7, buf, C_TXT_DARK, 2);
}

/* ------------------------------------------------------------ PLAY picker */

static void draw_play_picker(const Game *g, uint16_t *fb)
{
    int i;
    gfx_round_rect(fb, 8, 48, 240, 138, 12, C_PANEL, C_MINT);
    gfx_round_rect_line(fb, 9, 49, 238, 136, 11, C_MINT_DK);
    gfx_text_center(fb, 128, 56, "PICK A MINI-GAME!", C_TXT_MINT, 2);
    gfx_text_center(fb, 128, 72, "20 SECONDS OF FUN", C_TXT_DIM, 1);

    for (i = 0; i < 2; i++) {
        int x = i == 0 ? PP_CATCH_X : PP_JUMP_X;
        int y = PP_CATCH_Y;
        int sel = (g->play_pick == i);
        uint16_t top = i == 0 ? PIX15(30, 15, 27) : PIX15(10, 27, 27);
        uint16_t bot = i == 0 ? PIX15(21, 7, 18) : PIX15(3, 16, 20);
        if (sel) {
            gfx_round_rect_line(fb, x - 3, y - 3, PP_CATCH_W + 6, PP_CATCH_H + 6, 12, C_WHITE);
            gfx_round_rect_line(fb, x - 2, y - 2, PP_CATCH_W + 4, PP_CATCH_H + 4, 11, C_MINT_HI);
        }
        gfx_round_gradient(fb, x, y, PP_CATCH_W, PP_CATCH_H, 9, top, bot, sel ? C_MINT : PIX15(5, 6, 11));
        if (i == 0) {
            draw_heart(fb, x + 34, y + 23, 7, PIX15(31, 9, 16), PIX15(31, 25, 27));
            fill_star(fb, x + 76, y + 22, 12, C_GOLD);
            fill_star(fb, x + 76, y + 22, 6, C_GOLD_HI);
            draw_sparkle(fb, x + 94, y + 10, 2, C_WHITE);
            gfx_text_center(fb, x + PP_CATCH_W / 2, y + 42, "CATCH!", C_TXT, 2);
            gfx_text_center(fb, x + PP_CATCH_W / 2, y + 57, "CATCH & DODGE", C_TXT_DIM, 1);
        } else {
            gfx_round_gradient(fb, x + 27, y + 11, 58, 28, 8, PIX15(31, 20, 8), PIX15(25, 10, 4), PIX15(13, 5, 2));
            gfx_text_center(fb, x + 56, y + 20, "JUMP!", C_GOLD_HI, 2);
            gfx_text_center(fb, x + PP_CATCH_W / 2, y + 42, "JUMP!", C_TXT, 2);
            gfx_text_center(fb, x + PP_CATCH_W / 2, y + 57, "TAP TO HOP!", C_TXT_MINT, 1);
        }
    }

    gfx_round_gradient(fb, PP_CANCEL_X, PP_CANCEL_Y, PP_CANCEL_W, PP_CANCEL_H, 7,
                       PIX15(19, 20, 27), PIX15(11, 13, 21), PIX15(5, 6, 10));
    gfx_text_center(fb, PP_CANCEL_X + PP_CANCEL_W / 2, PP_CANCEL_Y + 8, "CANCEL (B)", C_TXT, 1);
}

static void render_room_bottom(Game *g, uint16_t *fb)
{
    int i;
    draw_console_bg(fb);
    draw_topbar(g, fb);
    draw_stat_bars(g, fb);
    for (i = 0; i < BTN_COUNT; i++) draw_button(g, fb, i);
    if (g->show_shop) draw_shop_panel(g, fb);
    else if (g->show_stats) draw_stats_panel(g, fb);
    else if (g->show_play_picker) draw_play_picker(g, fb);
}

/* ============================================================ mini-game bottom */

static void render_catch_bottom(const Game *g, uint16_t *fb)
{
    char buf[48];
    draw_console_bg(fb);
    gfx_round_rect_line(fb, 2, 2, 252, 188, 10, C_MINT_DK);

    if (g->mg_phase == MG_PHASE_COUNT) {
        const char *s;
        int n = (g->mg_t + 59) / 60;
        if (g->mg_t <= 55) s = "GO!";
        else if (n >= 3) s = "3";
        else if (n == 2) s = "2";
        else s = "1";
        gfx_text_center(fb, 128, 8, "CATCH THE HEARTS!", C_TXT_MINT, 2);
        gfx_text_center(fb, 128, 28, "& CATCH THE GOLD 420 STAR!", C_GOLD_HI, 1);
        gfx_text_center_shadow(fb, 128, 48, s, C_WHITE, C_MINT_DK, 7);
        gfx_text_center(fb, 128, 106, "MOVE: D-PAD < >  OR  DRAG THE SLIDER", C_TXT, 1);
        gfx_text_center(fb, 128, 120, "HEART +1   STAR +3   420 +42 COINS!", C_TXT_MINT, 1);
        gfx_text_center(fb, 128, 134, "DODGE RAINCLOUDS & BUGS!", PIX15(31, 16, 20), 1);
        gfx_text_center(fb, 128, 152, "CATCHING GIVES HAPPY + COINS + XP", C_TXT_DIM, 1);
        gfx_text_center(fb, 128, 170, "B: BACK TO ROOM", C_TXT_DIM, 1);
        return;
    }

    if (g->mg_phase == MG_PHASE_RUN) {
        int secs = (g->mg_t + 59) / 60;
        int frac = g->mg_t * 100 / MG_RUN_FRAMES;
        int barw, fw, i, kx;

        fmt_int(buf, g->mg_score);
        gfx_text_center(fb, 128, 3, "SCORE", C_TXT_DIM, 1);
        gfx_text_center_shadow(fb, 128, 11, buf, C_WHITE, C_MINT_DK, 4);

        str_copy(buf, "BEST ");
        str_cat_int(buf, g->best_score);
        gfx_text(fb, 10, 4, buf, C_TXT_DIM, 1);
        if (g->mg_combo >= 2) {
            str_copy(buf, "COMBO x");
            str_cat_int(buf, g->mg_combo);
            gfx_text_right(fb, 246, 4, buf, C_GOLD_HI, 1);
        }

        str_copy(buf, "TIME ");
        str_cat_int(buf, secs);
        str_cat(buf, "s");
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

        str_copy(buf, "HITS ");
        str_cat_int(buf, g->mg_hits);
        gfx_text(fb, 198, 70, buf, PIX15(31, 14, 18), 1);

        gfx_text_center(fb, 128, 86, "DRAG TO MOVE TREVOR!", C_TXT_MINT, 1);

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

        gfx_text(fb, 8, 162, "D-PAD < > ALSO MOVES", C_TXT_DIM, 1);
        gfx_text_right(fb, 248, 162, "B: QUIT", C_TXT_DIM, 1);
        gfx_text_center(fb, 128, 176, "20 SECONDS - HAVE FUN!", C_TXT_DIM, 1);
        return;
    }

    /* ---- result ---- */
    gfx_text_center(fb, 128, 6, "TIME UP!", C_TXT_MINT, 2);
    fmt_int(buf, g->mg_score);
    gfx_text_center_shadow(fb, 128, 24, buf, C_WHITE, C_MINT_DK, 4);
    if (g->mg_best_flag && ((g->frame / 12) & 1)) {
        gfx_text_right(fb, 248, 10, "NEW BEST!", C_GOLD_HI, 1);
    } else if (g->mg_best_flag) {
        gfx_text_right(fb, 248, 10, "NEW BEST!", C_GOLD, 1);
    }

    str_copy(buf, "HEART x");
    str_cat_int(buf, g->mg_hearts);
    str_cat(buf, "  STAR x");
    str_cat_int(buf, g->mg_stars);
    str_cat(buf, "  420 x");
    str_cat_int(buf, g->mg_420);
    gfx_text_center(fb, 128, 58, buf, C_TXT, 1);

    str_copy(buf, "+");
    str_cat_int(buf, g->mg_coins);
    str_cat(buf, " COINS!");
    gfx_text_center_shadow(fb, 128, 70, buf, C_GOLD, C_GOLD_LINE, 2);

    str_copy(buf, "TOTAL COINS ");
    str_cat_int(buf, g->coins);
    str_cat(buf, "   BEST ");
    str_cat_int(buf, g->best_score);
    gfx_text_center(fb, 128, 92, buf, C_TXT_DIM, 1);

    if (g->energy < 15) gfx_text_center(fb, 128, 106, "TOO TIRED TO PLAY AGAIN - PRESS B", C_WARN, 1);
    else gfx_text_center(fb, 128, 106, "READY FOR ANOTHER ROUND?", C_TXT_MINT, 1);

    gfx_round_gradient(fb, MG_AGAIN_X, MG_AGAIN_Y, MG_AGAIN_W, MG_AGAIN_H, 10,
                       C_MINT_HI, C_MINT, C_MINT_DK);
    gfx_text_center(fb, MG_AGAIN_X + MG_AGAIN_W / 2, MG_AGAIN_Y + 14, "AGAIN (A)", C_TXT_DARK, 2);

    gfx_round_gradient(fb, MG_DONE_X, MG_DONE_Y, MG_DONE_W, MG_DONE_H, 10,
                       PIX15(19, 20, 27), PIX15(12, 14, 22), PIX15(5, 6, 10));
    gfx_text_center(fb, MG_DONE_X + MG_DONE_W / 2, MG_DONE_Y + 14, "DONE (B)", C_TXT, 2);

    gfx_text_center(fb, 128, 174, "B: BACK TO ROOM", C_TXT_DIM, 1);
}

/* ============================================================ JUMP! bottom screen */

static void render_jump_bottom(const Game *g, uint16_t *fb)
{
    char buf[48];
    draw_console_bg(fb);
    gfx_round_rect_line(fb, 2, 2, 252, 188, 10, C_MINT_DK);

    if (g->mg_phase == MG_PHASE_COUNT) {
        const char *s;
        int n = (g->mg_t + 59) / 60;
        if (g->mg_t <= 55) s = "GO!";
        else if (n >= 3) s = "3";
        else if (n == 2) s = "2";
        else s = "1";
        gfx_text_center(fb, 128, 8, "JUMP! ROOFTOP HOP", C_TXT_MINT, 2);
        gfx_text_center(fb, 128, 28, "HOP OVER DUST BUNNIES & BUGS!", C_GOLD_HI, 1);
        gfx_text_center_shadow(fb, 128, 46, s, C_WHITE, C_MINT_DK, 7);
        gfx_text_center(fb, 128, 104, "JUMP: A / UP / TAP ANYWHERE", C_TXT, 1);
        gfx_text_center(fb, 128, 121, "DOUBLE JUMP IS ALLOWED!", C_TXT_MINT, 1);
        gfx_text_center(fb, 128, 138, "GRAB HEARTS, STARS & GOLD 420!", C_GOLD_HI, 1);
        gfx_text_center(fb, 128, 158, "20 SECONDS - HOP TO IT!", C_TXT_DIM, 1);
        gfx_text_center(fb, 128, 174, "B: BACK TO ROOM", C_TXT_DIM, 1);
        return;
    }

    if (g->mg_phase == MG_PHASE_RUN) {
        int secs = (g->mg_t + 59) / 60;
        int frac = g->mg_t * 100 / MG_RUN_FRAMES;
        int barw, fw, i;

        fmt_int(buf, g->mg_score);
        gfx_text_center(fb, 128, 3, "SCORE", C_TXT_DIM, 1);
        gfx_text_center_shadow(fb, 128, 11, buf, C_WHITE, C_MINT_DK, 4);

        str_copy(buf, "BEST ");
        str_cat_int(buf, g->best_jump);
        gfx_text(fb, 10, 4, buf, C_TXT_DIM, 1);
        if (g->mg_combo >= 2) {
            str_copy(buf, "COMBO x");
            str_cat_int(buf, g->mg_combo);
            gfx_text_right(fb, 246, 4, buf, C_GOLD_HI, 1);
        }

        str_copy(buf, "TIME ");
        str_cat_int(buf, secs);
        str_cat(buf, "s");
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
        str_copy(buf, "HITS "); str_cat_int(buf, g->mg_hits);
        gfx_text(fb, 198, 70, buf, PIX15(31, 14, 18), 1);

        /* big jump zone */
        gfx_round_gradient(fb, 14, 85, 228, 74, 14,
                           PIX15(11, 28, 26), PIX15(3, 17, 20), PIX15(1, 10, 12));
        gfx_text_center_shadow(fb, 128, 92, "JUMP!", C_WHITE, C_MINT_DK, 4);
        if (g->jump_jumps == 0 && g->jump_h8 <= 0) {
            gfx_text_center(fb, 128, 127, "TAP - A - UP", C_TXT_MINT, 2);
            gfx_text_center(fb, 128, 144, "DOUBLE JUMP READY!", C_GOLD_HI, 1);
        } else {
            gfx_text_center(fb, 128, 127, g->jump_jumps < 2 ? "TAP = DOUBLE!" : "HOP HOP HOP!",
                            g->jump_jumps < 2 ? C_GOLD_HI : C_TXT_MINT, 2);
            gfx_text_center(fb, 128, 147, "CLEAR THE DUST BUNNIES!", C_TXT, 1);
        }
        for (i = 0; i < 2; i++) {
            uint16_t c = i < (2 - g->jump_jumps) ? C_GOLD : PIX15(12, 14, 22);
            gfx_fill_circle(fb, 112 + i * 16, 166, 4, c);
        }
        gfx_text(fb, 132, 163, "JUMPS", C_TXT_DIM, 1);
        gfx_text(fb, 8, 178, "A / UP / TAP = JUMP", C_TXT_DIM, 1);
        gfx_text_right(fb, 248, 178, "B: QUIT", C_TXT_DIM, 1);
        return;
    }

    /* result */
    gfx_text_center(fb, 128, 6, "TIME UP!", C_TXT_MINT, 2);
    fmt_int(buf, g->mg_score);
    gfx_text_center_shadow(fb, 128, 24, buf, C_WHITE, C_MINT_DK, 4);
    if (g->mg_best_flag && ((g->frame / 12) & 1))
        gfx_text_right(fb, 248, 10, "NEW BEST!", C_GOLD_HI, 1);
    else if (g->mg_best_flag)
        gfx_text_right(fb, 248, 10, "NEW BEST!", C_GOLD, 1);

    str_copy(buf, "HEART x"); str_cat_int(buf, g->mg_hearts);
    str_cat(buf, "  STAR x"); str_cat_int(buf, g->mg_stars);
    str_cat(buf, "  420 x"); str_cat_int(buf, g->mg_420);
    gfx_text_center(fb, 128, 58, buf, C_TXT, 1);

    str_copy(buf, "+"); str_cat_int(buf, g->mg_coins); str_cat(buf, " COINS!");
    gfx_text_center_shadow(fb, 128, 70, buf, C_GOLD, C_GOLD_LINE, 2);

    str_copy(buf, "TOTAL COINS "); str_cat_int(buf, g->coins);
    str_cat(buf, "   BEST JUMP "); str_cat_int(buf, g->best_jump);
    gfx_text_center(fb, 128, 92, buf, C_TXT_DIM, 1);

    if (g->energy < 15) gfx_text_center(fb, 128, 106, "TOO TIRED TO PLAY AGAIN - PRESS B", C_WARN, 1);
    else gfx_text_center(fb, 128, 106, "READY FOR ANOTHER HOP?", C_TXT_MINT, 1);

    gfx_round_gradient(fb, MG_AGAIN_X, MG_AGAIN_Y, MG_AGAIN_W, MG_AGAIN_H, 10,
                       C_MINT_HI, C_MINT, C_MINT_DK);
    gfx_text_center(fb, MG_AGAIN_X + MG_AGAIN_W / 2, MG_AGAIN_Y + 14, "AGAIN (A)", C_TXT_DARK, 2);

    gfx_round_gradient(fb, MG_DONE_X, MG_DONE_Y, MG_DONE_W, MG_DONE_H, 10,
                       PIX15(19, 20, 27), PIX15(12, 14, 22), PIX15(5, 6, 10));
    gfx_text_center(fb, MG_DONE_X + MG_DONE_W / 2, MG_DONE_Y + 14, "DONE (B)", C_TXT, 2);
    gfx_text_center(fb, 128, 174, "B: BACK TO ROOM", C_TXT_DIM, 1);
}

static void render_play_bottom(Game *g, uint16_t *fb)
{
    if (g->mg_mode == MG_MODE_JUMP) render_jump_bottom(g, fb);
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
    pet_draw(fb, 128, 146 - hop, 48, 36, EYE_HAPPY, MOUTH_OPEN, ACC_NONE, 1, 1);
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
    gfx_text_center(fb, 128, 36, "MINT TIEUT TAMAGOTCHI IN THE ATTIC", C_TXT_DIM, 1);

    /* the four evolution stages */
    draw_egg(fb, 36, 104, 0, 1);
    pet_draw(fb, 92, 106, 34, 25, EYE_OPEN, MOUTH_SMILE, ACC_NONE, 0, 1);
    pet_draw(fb, 152, 108, 44, 33, EYE_HAPPY, MOUTH_OPEN, ACC_NONE, 1, 1);
    pet_draw(fb, 214, 108, 50, 37, EYE_OPEN, MOUTH_SMILE, ACC_CROWN, 1, 1);

    gfx_text_center(fb, 66, 78, ">", C_TXT_MINT, 2);
    gfx_text_center(fb, 122, 78, ">", C_TXT_MINT, 2);
    gfx_text_center(fb, 183, 78, ">", C_TXT_MINT, 2);

    gfx_text_center(fb, 36, 110, "EGG", C_TXT_DIM, 1);
    gfx_text_center(fb, 92, 111, "BABY", C_TXT_DIM, 1);
    gfx_text_center(fb, 152, 113, "KID", C_TXT_DIM, 1);
    gfx_text_center(fb, 214, 113, "PRO", C_TXT_DIM, 1);

    {
        const char *prompt = g->save_loaded ? "TAP TO CONTINUE!" : "TAP OR PRESS A!";
        if ((g->frame / 26) % 2 == 0)
            gfx_text_center_shadow(fb, 128, 132, prompt, C_WHITE, C_MINT_DK, 2);
        else
            gfx_text_center(fb, 128, 132, prompt, C_TXT_MINT, 2);
    }
    gfx_text_center(fb, 128, 154, "FEED * PLAY * CLEAN * SLEEP * PET", C_TXT, 1);
    gfx_text_center(fb, 128, 166, "SELECT: SOUND ON/OFF", C_TXT_DIM, 1);
    gfx_text_center(fb, 128, 178, "v1.1.0 by cheolgwongwon-crypto", C_TXT_DIM, 1);
}

/* ============================================================ public helpers */

const char *game_stage_name(int stage)
{
    switch (stage) {
        case PET_EGG: return "EGG";
        case PET_BABY: return "BABY";
        case PET_KID: return "KID";
        default: return "PRO";
    }
}

const char *game_mood_name(int mood)
{
    switch (mood) {
        case MOOD_HAPPY: return "HAPPY";
        case MOOD_OKAY: return "OKAY";
        case MOOD_HUNGRY: return "HUNGRY";
        case MOOD_DIRTY: return "DIRTY";
        case MOOD_BORED: return "BORED";
        case MOOD_TIRED: return "TIRED";
        case MOOD_SLEEPING: return "SLEEPING";
        default: return "EGG";
    }
}

const char *game_acc_name(int acc)
{
    switch (acc) {
        case ACC_HEADPHONES: return "HEADPHONES";
        case ACC_CROWN: return "GOLDEN CROWN";
        case ACC_SHADES: return "420 SHADES";
        case ACC_SANTA: return "SANTA HAT";
        default: return "NONE";
    }
}

const char *game_theme_name(int theme)
{
    switch (theme) {
        case THEME_MINT: return "MINT";
        case THEME_BERRY: return "BERRY";
        case THEME_NIGHT: return "NIGHT";
        case THEME_GOLD: return "GOLD 420";
        default: return "MINT";
    }
}

int game_equipped_acc(const Game *g)
{
    if (g->stage < PET_BABY) return ACC_NONE;
    if (g->wear_accessory >= ACC_HEADPHONES && g->wear_accessory <= ACC_SANTA)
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
    } else if (tab == SHOP_TAB_THEME) {
        if (idx == 0) return 0;
        if (idx == 1) return PRICE_THEME_BERRY;
        if (idx == 2) return PRICE_THEME_NIGHT;
        if (idx == 3) return PRICE_THEME_GOLD;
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
    if (new_stage == PET_KID) say(g, "I GREW UP!", 5, 150);
    else if (g->accessory == ACC_CROWN) say(g, "KING TREVOR!", 5, 170);
    else if (g->accessory == ACC_SHADES) say(g, "420 COOL!", 5, 170);
    else say(g, "DJ TREVOR!", 5, 170);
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
            say(g, "LEVEL UP!", 5, 80);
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
    say(g, "HI! I'M TREVOR!", 1, 170);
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
    if (g->stage == PET_EGG) { tap_egg(g, 140, "TAP TAP!"); return; }
    if (g->sleeping) { sfx_play(g, SFX_DENY); say(g, "Zzz...", 3, 70); return; }
    if (g->food >= 96) { sfx_play(g, SFX_DENY); say(g, "FULL!", 2, 70); return; }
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
    if (!(g->pet_anim > 0 && g->pet_anim_kind == ANIM_EVOLVE)) say(g, "YUM!", 4, 80);
}

static void act_pet(Game *g)
{
    int pat_before;
    if (g->stage == PET_EGG) { tap_egg(g, 160, "TAP TAP!"); return; }
    g->total_pats++;
    if (g->sleeping) {
        g->happy = iclamp(g->happy + 1, 0, 100);
        sfx_play(g, SFX_PET);
        say(g, "Zzz...", 3, 70);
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
    if (!(g->pet_anim > 0 && g->pet_anim_kind == ANIM_EVOLVE)) say(g, "HAPPY!", 1, 70);
}

static void act_clean(Game *g)
{
    int had, i;
    if (g->stage == PET_EGG) { tap_egg(g, 140, "TAP TAP!"); return; }
    if (g->sleeping) { sfx_play(g, SFX_DENY); say(g, "Zzz...", 3, 70); return; }
    if (g->clean >= 95 && g->mess == 0) {
        sfx_play(g, SFX_CLEAN);
        say(g, "SPARKLY!", 0, 70);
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
    if (!(g->pet_anim > 0 && g->pet_anim_kind == ANIM_EVOLVE)) say(g, "SPARKLE!", 0, 70);
}

static void act_sleep(Game *g)
{
    if (g->stage == PET_EGG) { tap_egg(g, 120, "TAP TAP!"); return; }
    if (g->sleeping) {
        g->sleeping = 0;
        sfx_play(g, SFX_WAKE);
        say(g, "GOOD MORNING!", 1, 110);
        spawn_hearts(g, 128, 96, 3);
    } else {
        g->sleeping = 1;
        g->pet_anim = 0;
        g->pet_anim_kind = ANIM_NONE;
        sfx_play(g, SFX_SLEEP);
        say(g, "GOOD NIGHT!", 3, 110);
    }
    g->mood = calc_mood(g);
    save_now(g);
}

static void mg_begin(Game *g, int mode);

static void act_play(Game *g)
{
    if (g->stage == PET_EGG) { tap_egg(g, 140, "TAP TAP!"); return; }
    if (g->sleeping) { sfx_play(g, SFX_DENY); say(g, "Zzz...", 3, 70); return; }
    if (g->energy < 15) { sfx_play(g, SFX_DENY); say(g, "TOO TIRED!", 2, 90); return; }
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
        set_pop(g, it->x, it->y - 10, "OOF!", 2);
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
        if (g->mg_phase == MG_PHASE_RESULT) say(g, "FUN!", 1, 80);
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
            g->mg_t = MG_RUN_FRAMES;
            g->mg_spawn_t = 20;
            g->jump_spawn_t = 34;
            g->jump_speed = 2;
            sfx_play(g, SFX_GAMEON);
        }
        return;
    }

    if (g->mg_phase == MG_PHASE_RUN) {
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
    if (tab == SHOP_TAB_ACC) return 5;
    if (tab == SHOP_TAB_THEME) return 4;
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
                shop_say(g, "CLASSIC STYLE!", 90);
                sfx_play(g, SFX_BUY);
                save_now(g);
            } else {
                shop_say(g, "ALREADY CLASSIC", 90);
                sfx_play(g, SFX_CLICK);
            }
            return;
        }
        if (!(g->acc_unlocked & (1u << acc))) {
            if (g->coins < price) {
                shop_say(g, "NEED MORE COINS", 90);
                sfx_play(g, SFX_DENY);
                return;
            }
            g->coins -= price;
            g->acc_unlocked |= (1u << acc);
            g->wear_accessory = acc;
            shop_say(g, "UNLOCKED & WORN!", 110);
            sfx_play(g, SFX_BUY);
            sfx_play(g, SFX_COIN);
            spawn_sparkles_at(g, 128, 96, 10, 32);
            spawn_hearts(g, 128, 100, 3);
            save_now(g);
            return;
        }
        if (g->wear_accessory == acc) {
            shop_say(g, "ALREADY WEARING", 90);
            sfx_play(g, SFX_CLICK);
            return;
        }
        g->wear_accessory = acc;
        shop_say(g, "LOOKING GOOD!", 90);
        sfx_play(g, SFX_BUY);
        save_now(g);
        return;
    }

    if (tab == SHOP_TAB_THEME) {
        if (!(g->theme_unlocked & (1u << idx))) {
            if (g->coins < price) {
                shop_say(g, "NEED MORE COINS", 90);
                sfx_play(g, SFX_DENY);
                return;
            }
            g->coins -= price;
            g->theme_unlocked |= (1u << idx);
            g->theme = idx;
            shop_say(g, "NEW ROOM THEME!", 110);
            sfx_play(g, SFX_BUY);
            sfx_play(g, SFX_COIN);
            spawn_sparkles_at(g, 128, 98, 12, 40);
            save_now(g);
            return;
        }
        if (g->theme == idx) {
            shop_say(g, "ALREADY ACTIVE", 90);
            sfx_play(g, SFX_CLICK);
            return;
        }
        g->theme = idx;
        shop_say(g, "ROOM THEME SET!", 90);
        sfx_play(g, SFX_BUY);
        save_now(g);
        return;
    }

    /* TREAT: buy & feed right away */
    if (g->stage < PET_BABY) { shop_say(g, "HATCH THE EGG FIRST!", 100); sfx_play(g, SFX_DENY); return; }
    if (g->sleeping) { shop_say(g, "ZZZ... WAKE FIRST!", 100); sfx_play(g, SFX_DENY); return; }
    if (g->food >= 96) { shop_say(g, "TOO FULL FOR TREATS!", 100); sfx_play(g, SFX_DENY); return; }
    if (g->coins < price) { shop_say(g, "NEED MORE COINS", 100); sfx_play(g, SFX_DENY); return; }

    g->coins -= price;
    g->total_feeds++;
    g->snack_kind = (idx == 0) ? 1 : 2;
    g->pet_anim = 90;
    g->pet_anim_kind = ANIM_EAT;
    if (idx == 0) {
        g->food = iclamp(g->food + 35, 0, 100);
        g->happy = iclamp(g->happy + 15, 0, 100);
        shop_say(g, "YUM! STRAWBERRY CAKE!", 110);
        sfx_play(g, SFX_FEED);
        spawn_hearts(g, 128, 98, 4);
        care_after(g, 0);
    } else {
        g->food = iclamp(g->food + 42, 0, 100);
        g->happy = iclamp(g->happy + 20, 0, 100);
        g->stars420++;
        shop_say(g, "420 GOLDEN BOOST!", 110);
        sfx_play(g, SFX_FEED);
        sfx_play(g, SFX_COIN);
        sfx_play(g, SFX_LEVELUP);
        spawn_sparkles_at(g, 128, 104, 14, 34);
        spawn_hearts(g, 128, 96, 5);
        add_xp(g, 15);
        care_after(g, 0);
    }
    if (!(g->pet_anim > 0 && g->pet_anim_kind == ANIM_EVOLVE)) say(g, "YUM!", 4, 80);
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
    for (i = 0; i < count; i++) {
        int x, y, w, h;
        if (g->shop_tab == SHOP_TAB_ACC) {
            int col = i & 1, row = i >> 1;
            x = SHOP_CARD_X0 + col * (SHOP_CARD_CW + SHOP_CARD_GAP);
            y = 68 + row * 29; w = SHOP_CARD_CW; h = 26;
        } else if (g->shop_tab == SHOP_TAB_THEME) {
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

static void update_play_picker(Game *g, const GameInput *in)
{
    if (in->keys_down & (GK_B | GK_X)) {
        sfx_play(g, SFX_CLICK);
        g->show_play_picker = 0;
        return;
    }
    if (in->keys_down & (GK_LEFT | GK_L)) { g->play_pick = 0; sfx_play(g, SFX_MOVE); }
    if (in->keys_down & (GK_RIGHT | GK_R)) { g->play_pick = 1; sfx_play(g, SFX_MOVE); }
    if (in->keys_down & (GK_A | GK_START)) {
        int mode = g->play_pick ? MG_MODE_JUMP : MG_MODE_CATCH;
        if (g->energy < 15) { sfx_play(g, SFX_DENY); g->show_play_picker = 0; return; }
        g->show_play_picker = 0;
        sfx_play(g, SFX_CLICK);
        mg_begin(g, mode);
        return;
    }
    if (in->touch_down) {
        if (in->tx >= PP_CATCH_X && in->tx < PP_CATCH_X + PP_CATCH_W &&
            in->ty >= PP_CATCH_Y && in->ty < PP_CATCH_Y + PP_CATCH_H) {
            g->show_play_picker = 0;
            sfx_play(g, SFX_CLICK);
            mg_begin(g, MG_MODE_CATCH);
            return;
        }
        if (in->tx >= PP_JUMP_X && in->tx < PP_JUMP_X + PP_JUMP_W &&
            in->ty >= PP_JUMP_Y && in->ty < PP_JUMP_Y + PP_JUMP_H) {
            g->show_play_picker = 0;
            sfx_play(g, SFX_CLICK);
            mg_begin(g, MG_MODE_JUMP);
            return;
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
        set_pop(g, 128, 100, "JACKPOT", 1);
        sfx_play(g, SFX_COIN);
        sfx_play(g, SFX_LEVELUP);
    } else {
        bonus = rng_range(g, 15, 25);
        g->coins += bonus;
        g->happy = iclamp(g->happy + 5, 0, 100);
        say(g, "A GIFT!", 1, 70);
        set_pop(g, 128, 100, "GIFT!", 1);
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

static void update_stats_popup(Game *g, const GameInput *in)
{
    if (in->keys_down & (GK_L | GK_R)) { open_shop(g); return; }
    if (in->keys_down & (GK_B | GK_START | GK_A)) {
        sfx_play(g, SFX_CLICK);
        g->show_stats = 0;
        g->stats_confirm = 0;
        return;
    }
    /* PSP (no touchscreen): TRIANGLE (GK_Y) = SAVE, SQUARE (GK_X) = RESET EGG.
     * Same actions as the on-screen SAVE / RESET buttons below. */
    if (in->keys_down & GK_Y) {
        g->save_dirty = 1;
        g->save_request = 1;
        g->save_manual = 1;
        sfx_play(g, SFX_CLICK);
        return;
    }
    if (in->keys_down & GK_X) {
        if (g->stats_confirm > 0) {
            sfx_play(g, SFX_HATCH);
            game_start_pet(g);
        } else {
            g->stats_confirm = 200;
            sfx_play(g, SFX_CLICK);
        }
        return;
    }
    if (in->touch_down) {
        /* SHOP header button */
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
                say(g, "GOOD MORNING!", 1, 110);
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

static void update_room(Game *g, const GameInput *in)
{
    int i;

    update_particles(g);
    if (g->sparkle_t > 0 && (g->frame & 3) == 0)
        spawn_sparkles_at(g, 128 + rng_range(g, -34, 34), 112 + rng_range(g, -28, 18), 1, 18);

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
            if (g->food < 25) say(g, "FEED ME!", 2, 120);
            else if (g->clean < 25) say(g, "CLEAN ME!", 2, 120);
            else if (g->happy < 25) say(g, "PLAY!", 2, 120);
            else if (g->energy < 20) say(g, "SO TIRED...", 2, 120);
            else if (g->food < 45) say(g, "SNACK?", 0, 90);
            else if (g->happy < 45) say(g, "PLAY WITH ME!", 0, 90);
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
        g->show_shop = 0;
        g->show_play_picker = 0;
        g->stats_confirm = 0;
        sfx_play(g, SFX_CLICK);
    }
}

static void update_title(Game *g, const GameInput *in)
{
    if ((in->keys_down & (GK_A | GK_START)) || in->touch_down) {
        sfx_play(g, SFX_CLICK);
        if (g->save_loaded) {
            g->save_loaded = 0;
            g->state = ST_ROOM;
            g->state_t = 0;
            say(g, "WELCOME BACK!", 1, 120);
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
    for (i = 0; i < MAX_PARTICLES; i++) g->pt[i].kind = PT_NONE;
    for (i = 0; i < MG_ITEMS; i++) { g->mg_items[i].alive = 0; g->mg_items[i].kind = ITEM_NONE; }
    g->state = ST_ROOM;
    g->state_t = 0;
    say(g, "TAP THE EGG!", 0, 220);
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
    if (g->pet_anim > 0 && g->state == ST_ROOM) g->pet_anim--;

    switch (g->state) {
        case ST_TITLE: update_title(g, in); break;
        case ST_ROOM:  update_room(g, in); break;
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

    if (!g || !buf || bufsize < SAVE_FILE_SIZE) return 0;
    for (int i = 0; i < SAVE_FILE_SIZE; i++) p[i] = 0;

    p[0] = 'T'; p[1] = 'R'; p[2] = 'V'; p[3] = 'P';
    wr16le(p + 4, SAVE_VERSION);
    wr16le(p + 6, SAVE_FILE_SIZE);

    /* 10 small fields */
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

    /* 25 little-endian 32-bit fields */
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

    if (pos != SAVE_FILE_SIZE) return 0;
    wr32le(p + 8, game_crc32(p + 12, SAVE_FILE_SIZE - 12));
    return SAVE_FILE_SIZE;
}

int game_import_save(Game *g, const void *buf, int len)
{
    const uint8_t *p = (const uint8_t *)buf;
    const uint8_t *q;
    uint32_t v[25];
    int i, pos;
    int stage, accessory, wear, theme, sound_on, sleeping, crack, snack;
    unsigned int acc_mask, theme_mask, keep_avail;

    if (!g || !buf || len != SAVE_FILE_SIZE) return 0;
    if (p[0] != 'T' || p[1] != 'R' || p[2] != 'V' || p[3] != 'P') return 0;
    if (rd16le(p + 4) != SAVE_VERSION) return 0;
    if (rd16le(p + 6) != SAVE_FILE_SIZE) return 0;
    if (rd32le(p + 8) != game_crc32(p + 12, SAVE_FILE_SIZE - 12)) return 0;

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
    if (pos != SAVE_FILE_SIZE) return 0;

    if (stage < PET_EGG || stage > PET_PRO) return 0;
    if (accessory < ACC_NONE || accessory > ACC_SANTA) return 0;
    if (wear < ACC_NONE || wear > ACC_SANTA) return 0;
    if (theme < 0 || theme >= THEME_COUNT) return 0;
    if (sound_on > 1 || sleeping > 1 || crack > 3 || snack > 2) return 0;
    if (v[0] > 99) return 0;

    acc_mask &= 0x1Eu;                           /* bits ACC_HEADPHONES..ACC_SANTA */
    theme_mask &= (1u << THEME_COUNT) - 1u;
    theme_mask |= (1u << THEME_MINT);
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

    g->state = ST_TITLE;
    g->save_loaded = 1;
    g->mood = calc_mood(g);
    g->blink_t = 90;
    g->gift_timer = 1800;
    for (i = 0; i < MAX_PARTICLES; i++) g->pt[i].kind = PT_NONE;
    for (i = 0; i < MG_ITEMS; i++) { g->mg_items[i].alive = 0; g->mg_items[i].kind = ITEM_NONE; }
    return 1;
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
