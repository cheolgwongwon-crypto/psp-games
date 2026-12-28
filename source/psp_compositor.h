/*
 * psp_compositor.h - TREVOR PET PSP v1.4.0 480x272 widescreen compositor (portable)
 *
 * Takes the two 256x192 RGB555 framebuffers produced by game.c (the NDS
 * portable renderer shared byte-for-byte with TREVOR PET DS v1.4.0 Korean
 * Edition, Johab Hangul 11,172 syllables) and composes one complete PSP
 * frame as 32-bit RGBA8888 pixels:
 *
 *     PSP 8888 framebuffer layout = 0xAABBGGRR (little-endian word)
 *     i.e. in memory: byte 0 = R, byte 1 = G, byte 2 = B, byte 3 = A.
 *
 * Screen layout (480x272, same geometry as the verified DERBY PSP):
 *
 *     y   0.. 45   header : "TREVOR PET PSP" mint/gold title + COINS / LV /
 *                           STAGE / SOUND pills
 *     y  47..225   panels : top_fb (mint attic)  236x177 at (  2, 48)
 *                           bot_fb (console)     236x177 at (242, 48)
 *                           1px gold frames + mint checkered centre ribbon
 *     y 226..271   footer : context button legend + sound state
 *
 * 236x177 is a uniform 59/64 (92.1875%) downscale of 256x192, and the
 * blit uses an exact 2x2 area (box) filter in 5-bit fixed point, so every
 * row/column of the pixel font survives (no dropped scanlines) while the
 * art stays crisp.
 *
 * The very same header is compiled into the PSP binary (main_psp.c) and
 * into the host preview tool (tools/psp_preview.c), so the preview PNGs
 * show the exact pixels the PSP will display.
 */
#ifndef TREVOR_PSP_COMPOSITOR_H
#define TREVOR_PSP_COMPOSITOR_H

#include <stdint.h>
#include "gfx.h"
#include "font.h"
#include "game.h"

#define PSP_SCREEN_W 480
#define PSP_SCREEN_H 272
#define PSP_BUF_W    512          /* VRAM stride in pixels (PSP 480x272 buffer) */

#define PSP_PANEL_W  236          /* 256 * 59 / 64 */
#define PSP_PANEL_H  177          /* 192 * 59 / 64 */
#define PSP_PANEL_Y  48
#define PSP_PANEL_X0 2
#define PSP_PANEL_X1 242

/* Pack RGB888 into a PSP 32-bit framebuffer word (0xAABBGGRR). */
#define PSP_RGB(r, g, b) (0xFF000000u | ((uint32_t)(b) << 16) | ((uint32_t)(g) << 8) | (uint32_t)(r))

/* Overlay selector for the footer legend (matches the room popups in game.c) */
#define PSP_OVL_NONE   0
#define PSP_OVL_SHOP   1
#define PSP_OVL_STATS  2
#define PSP_OVL_PICKER 3
#define PSP_OVL_NAME   4

typedef struct {
    int state;       /* GameState: ST_TITLE / ST_ROOM / ST_PLAY */
    int stage;       /* PetStage : PET_EGG .. PET_PRO */
    int level;       /* 1..99 */
    int coins;       /* wallet */
    int sound_on;    /* 1 = sound on, 0 = muted */
    int overlay;     /* PSP_OVL_* room popup currently open */
    int gift_active; /* 1 while the floating GIFT! is drifting in the attic */
    int play_pick;   /* picker: 0..MG_MODE_COUNT-1 */
    int mg_mode;     /* mini-game: MG_MODE_CATCH .. MG_MODE_RPS */
    int mg_phase;    /* mini-game: MG_PHASE_COUNT / RUN / RESULT */
    int save_loaded; /* 1 = a valid save is waiting behind the title screen */
    int save_toast_t;/* >0 while the SAVED! toast is on screen */
    /* v1.4.0 additions */
    int stats_page;  /* 0 상태 / 1 업적 / 2 도감 / 3 앱 */
    int name_mode;   /* 0 = finished product name, 1 = owner name */
    int app_unclaimed; /* coins waiting in the app gallery */
    int secret_form; /* SecretForm shown on Trevor (0 none) */
    int sleeping;    /* 1 while the attic is in night/sleep mode */
} PspHud;

/* ------------------------------------------------------------------ palette */
#define C_BG_TOP    PSP_RGB(14, 40, 38)
#define C_BG_BOT    PSP_RGB(4, 12, 14)
#define C_HDR_TOP   PSP_RGB(22, 74, 62)
#define C_HDR_BOT   PSP_RGB(8, 30, 30)
#define C_FTR_TOP   PSP_RGB(14, 40, 38)
#define C_FTR_BOT   PSP_RGB(5, 14, 16)
#define C_GOLD      PSP_RGB(255, 206, 64)
#define C_GOLD_DK   PSP_RGB(176, 128, 28)
#define C_GOLD_SH   PSP_RGB(74, 50, 8)
#define C_WHITE     PSP_RGB(244, 248, 255)
#define C_CYAN      PSP_RGB(112, 214, 255)
#define C_MINT      PSP_RGB(96, 236, 170)
#define C_MINT_LT   PSP_RGB(176, 255, 216)
#define C_PINK      PSP_RGB(255, 150, 190)
#define C_RED       PSP_RGB(255, 96, 96)
#define C_DIM       PSP_RGB(122, 160, 150)
#define C_TEXT      PSP_RGB(214, 238, 228)
#define C_PILL_BG   PSP_RGB(8, 24, 24)
#define C_BTN_BLUE  PSP_RGB(38, 106, 210)
#define C_BTN_RED   PSP_RGB(196, 56, 56)
#define C_BTN_GREEN PSP_RGB(34, 142, 98)
#define C_BTN_GRAY  PSP_RGB(70, 100, 96)
#define C_INK       PSP_RGB(0, 0, 0)

/* ---------------------------------------------------------------- helpers */

static inline uint32_t pc_ch(uint32_t c, int shift) { return (c >> shift) & 0xFFu; }

static inline uint32_t pc_lighten(uint32_t c, int amt)
{
    int r = (int)pc_ch(c, 0), g = (int)pc_ch(c, 8), b = (int)pc_ch(c, 16);
    r += (255 - r) * amt / 16;
    g += (255 - g) * amt / 16;
    b += (255 - b) * amt / 16;
    return PSP_RGB(r, g, b);
}

static inline void pc_pixel(uint32_t *dst, int x, int y, uint32_t col)
{
    if (x < 0 || x >= PSP_SCREEN_W || y < 0 || y >= PSP_SCREEN_H) return;
    dst[y * PSP_BUF_W + x] = col;
}

static inline void pc_fill(uint32_t *dst, int x, int y, int w, int h, uint32_t col)
{
    int i, j;
    for (j = 0; j < h; j++) {
        int yy = y + j;
        if (yy < 0 || yy >= PSP_SCREEN_H) continue;
        for (i = 0; i < w; i++) {
            int xx = x + i;
            if (xx < 0 || xx >= PSP_SCREEN_W) continue;
            dst[yy * PSP_BUF_W + xx] = col;
        }
    }
}

static inline void pc_hline(uint32_t *dst, int x0, int x1, int y, uint32_t col)
{
    pc_fill(dst, x0, y, x1 - x0 + 1, 1, col);
}

static inline void pc_vline(uint32_t *dst, int x, int y0, int y1, uint32_t col)
{
    pc_fill(dst, x, y0, 1, y1 - y0 + 1, col);
}

static inline void pc_frame(uint32_t *dst, int x, int y, int w, int h, uint32_t col)
{
    pc_hline(dst, x, x + w - 1, y, col);
    pc_hline(dst, x, x + w - 1, y + h - 1, col);
    pc_vline(dst, x, y, y + h - 1, col);
    pc_vline(dst, x + w - 1, y, y + h - 1, col);
}

/* vertical gradient (top colour -> bottom colour) */
static inline void pc_vgrad(uint32_t *dst, int x, int y, int w, int h, uint32_t top, uint32_t bot)
{
    int j, i;
    int tr = (int)pc_ch(top, 0), tg = (int)pc_ch(top, 8), tb = (int)pc_ch(top, 16);
    int br = (int)pc_ch(bot, 0), bg = (int)pc_ch(bot, 8), bb = (int)pc_ch(bot, 16);
    for (j = 0; j < h; j++) {
        int yy = y + j;
        int t = (h > 1) ? (j * 256) / (h - 1) : 0;
        uint32_t col;
        if (yy < 0 || yy >= PSP_SCREEN_H) continue;
        col = PSP_RGB(tr + ((br - tr) * t) / 256,
                      tg + ((bg - tg) * t) / 256,
                      tb + ((bb - tb) * t) / 256);
        for (i = 0; i < w; i++) {
            int xx = x + i;
            if (xx < 0 || xx >= PSP_SCREEN_W) continue;
            dst[yy * PSP_BUF_W + xx] = col;
        }
    }
}

/* inside test for a rounded rectangle of size w x h with corner radius rad */
static inline int pc_round_in(int c, int r, int w, int h, int rad)
{
    int dx = 0, dy = 0;
    if (c < 0 || r < 0 || c >= w || r >= h) return 0;
    if (rad < 1) rad = 1;
    if (c < rad) dx = rad - c;
    else if (c >= w - rad) dx = c - (w - rad) + 1;
    if (r < rad) dy = rad - r;
    else if (r >= h - rad) dy = r - (h - rad) + 1;
    if (dx == 0 || dy == 0) return 1;
    return (dx * dx + dy * dy) <= rad * rad;
}

static inline void pc_round_rect(uint32_t *dst, int x, int y, int w, int h, int rad,
                                 uint32_t fill, uint32_t border)
{
    int r, c;
    for (r = 0; r < h; r++) {
        for (c = 0; c < w; c++) {
            int edge;
            if (!pc_round_in(c, r, w, h, rad)) continue;
            edge = !pc_round_in(c - 1, r, w, h, rad) || !pc_round_in(c + 1, r, w, h, rad) ||
                   !pc_round_in(c, r - 1, w, h, rad) || !pc_round_in(c, r + 1, w, h, rad);
            pc_pixel(dst, x + c, y + r, edge ? border : fill);
        }
    }
}

/* tiny pixel heart (for the header / ribbon ornament) */
static inline void pc_heart(uint32_t *dst, int x, int y, uint32_t col)
{
    /* 7x6 mini heart */
    static const uint8_t rows[6] = { 0x66, 0xFF, 0xFF, 0xFF, 0x7E, 0x3C };
    int r, c;
    for (r = 0; r < 6; r++)
        for (c = 0; c < 7; c++)
            if (rows[r] & (1u << (6 - c))) pc_pixel(dst, x + c, y + r, col);
}

/* ------------------------------------------------------------------- text */

static inline int pc_str_len(const char *s)
{
    int n = 0;
    while (s[n]) n++;
    return n;
}

static inline int pc_text_w(const char *s, int scale)
{
    int n = pc_str_len(s);
    if (scale < 1) scale = 1;
    return n > 0 ? n * 6 * scale - scale : 0;
}

static inline void pc_text(uint32_t *dst, int x, int y, const char *s, uint32_t col, int scale)
{
    if (scale < 1) scale = 1;
    while (*s) {
        int code = (unsigned char)*s;
        if (code >= FONT_FIRST_CHAR && code <= FONT_LAST_CHAR) {
            const uint8_t *g = font5x7[code - FONT_FIRST_CHAR];
            int cx, cy;
            for (cx = 0; cx < FONT_W; cx++) {
                uint8_t bits = g[cx];
                for (cy = 0; cy < FONT_H; cy++) {
                    if (bits & (1u << cy)) {
                        if (scale == 1) pc_pixel(dst, x + cx, y + cy, col);
                        else pc_fill(dst, x + cx * scale, y + cy * scale, scale, scale, col);
                    }
                }
            }
        }
        x += 6 * scale;
        s++;
    }
}

static inline void pc_text_shadow(uint32_t *dst, int x, int y, const char *s, uint32_t col,
                                  uint32_t shadow, int scale)
{
    int off = (scale >= 2) ? 2 : 1;
    pc_text(dst, x + off, y + off, s, shadow, scale);
    pc_text(dst, x, y, s, col, scale);
}

/* tiny string builders (no stdio on the PSP target) - all append at the
 * current end of dst */
static inline char *pc_end(char *dst)
{
    while (*dst) dst++;
    return dst;
}

static inline void pc_cat(char *dst, const char *src)
{
    dst = pc_end(dst);
    while (*src) *dst++ = *src++;
    *dst = 0;
}

static inline void pc_cat_int(char *dst, int v)
{
    char tmp[12];
    int n = 0;
    unsigned int u;
    dst = pc_end(dst);
    if (v < 0) { *dst++ = '-'; u = (unsigned int)(-(v + 1)) + 1u; }
    else u = (unsigned int)v;
    do { tmp[n++] = (char)('0' + (int)(u % 10u)); u /= 10u; } while (u);
    while (n > 0) *dst++ = tmp[--n];
    *dst = 0;
}

static inline void pc_cat_comma(char *dst, int v)
{
    char tmp[12];
    int n = 0, i;
    unsigned int u;
    dst = pc_end(dst);
    if (v < 0) { *dst++ = '-'; u = (unsigned int)(-(v + 1)) + 1u; }
    else u = (unsigned int)v;
    do { tmp[n++] = (char)('0' + (int)(u % 10u)); u /= 10u; } while (u);
    for (i = n - 1; i >= 0; i--) {
        *dst++ = tmp[i];
        if (i > 0 && (i % 3) == 0) *dst++ = ',';
    }
    *dst = 0;
}

/* ------------------------------------------------------- widgets / badges */

/* right-aligned pill, returns its left x */
static inline int pc_pill(uint32_t *dst, int xr, int y, const char *label,
                          uint32_t bg, uint32_t border, uint32_t fg)
{
    int w = pc_text_w(label, 1) + 12;
    int h = 15;
    int x = xr - w;
    pc_round_rect(dst, x, y, w, h, 4, bg, border);
    pc_text(dst, x + 6, y + 4, label, fg, 1);
    return x;
}

/* small controller-button badge, returns its width */
static inline int pc_badge(uint32_t *dst, int x, int y, const char *label, uint32_t col)
{
    int w = pc_text_w(label, 1) + 10;
    pc_round_rect(dst, x, y, w, 13, 3, col, pc_lighten(col, 6));
    pc_text(dst, x + 5, y + 3, label, C_WHITE, 1);
    return w;
}

typedef struct {
    const char *badge;
    uint32_t col;
    const char *text;
} PcLegend;

static inline void pc_legend_row(uint32_t *dst, int y, const PcLegend *items, int n)
{
    int i, total = 0, x;
    for (i = 0; i < n; i++) {
        total += pc_text_w(items[i].badge, 1) + 10 + 4 + pc_text_w(items[i].text, 1);
        if (i > 0) total += 12;
    }
    x = (PSP_SCREEN_W - total) / 2;
    for (i = 0; i < n; i++) {
        x += pc_badge(dst, x, y, items[i].badge, items[i].col) + 4;
        pc_text(dst, x, y + 3, items[i].text, C_TEXT, 1);
        x += pc_text_w(items[i].text, 1) + 12;
    }
}

/* ------------------------------------------------------- panel downscaler */

static inline int pc_555r(uint16_t c) { int v = c & 31; return (v << 3) | (v >> 2); }
static inline int pc_555g(uint16_t c) { int v = (c >> 5) & 31; return (v << 3) | (v >> 2); }
static inline int pc_555b(uint16_t c) { int v = (c >> 10) & 31; return (v << 3) | (v >> 2); }

/*
 * Exact 2x2 area (box) resampler: 256x192 -> 236x177.
 * The scale is exactly 59/64 on both axes (236*64 == 256*59,
 * 177*64 == 192*59).  For output pixel d the source interval is
 * [d*64/59, (d+1)*64/59) in source pixels, which spans at most two
 * source pixels p and p+1 with weights (59-f, 5+f)/64 where f = (d*64)%59.
 */
static inline void pc_blit_panel(uint32_t *dst, int ox, int oy, const uint16_t *fb)
{
    int dx, dy;
    for (dy = 0; dy < PSP_PANEL_H; dy++) {
        int sy = dy * 64;
        int py = sy / 59;
        int fy = sy % 59;
        int wy0 = 59 - fy, wy1 = 5 + fy;      /* wy0 + wy1 = 64 */
        const uint16_t *row0 = fb + py * SCREEN_W;
        const uint16_t *row1 = fb + (py + 1) * SCREEN_W;
        uint32_t *out = dst + (oy + dy) * PSP_BUF_W + ox;
        for (dx = 0; dx < PSP_PANEL_W; dx++) {
            int sx = dx * 64;
            int px = sx / 59;
            int fx = sx % 59;
            int wx0 = 59 - fx, wx1 = 5 + fx;  /* wx0 + wx1 = 64 */
            uint16_t a = row0[px], b = row0[px + 1], c = row1[px], d = row1[px + 1];
            int r = ((pc_555r(a) * wx0 + pc_555r(b) * wx1) * wy0 +
                     (pc_555r(c) * wx0 + pc_555r(d) * wx1) * wy1) >> 12;
            int g = ((pc_555g(a) * wx0 + pc_555g(b) * wx1) * wy0 +
                     (pc_555g(c) * wx0 + pc_555g(d) * wx1) * wy1) >> 12;
            int bl = ((pc_555b(a) * wx0 + pc_555b(b) * wx1) * wy0 +
                      (pc_555b(c) * wx0 + pc_555b(d) * wx1) * wy1) >> 12;
            out[dx] = PSP_RGB(r, g, bl);
        }
    }
}

/* ----------------------------------------------------------- full frame */

static inline const char *pc_stage_label(int stage)
{
    switch (stage) {
        case PET_BABY: return "BABY";
        case PET_KID:  return "KID";
        case PET_PRO:  return "PRO";
        default:       return "EGG";
    }
}

static inline void psp_compose(uint32_t *dst, const uint16_t *top_fb, const uint16_t *bot_fb,
                               const PspHud *hud)
{
    static const PcLegend l_title[] = {
        { "X / START", C_BTN_BLUE, "START GAME" }
    };
    static const PcLegend l_title_cont[] = {
        { "X / START", C_BTN_BLUE, "CONTINUE" }
    };
    static const PcLegend l_room[] = {
        { "D-PAD",  C_BTN_GRAY,  "MOVE" },
        { "X",      C_BTN_BLUE,  "ACTION" },
        { "L / R",  C_BTN_GREEN, "SHOP" },
        { "START",  C_BTN_GRAY,  "STATS" },
        { "SQUARE", C_BTN_RED,   "GIFT" }
    };
    static const PcLegend l_shop[] = {
        { "D-PAD", C_BTN_GRAY,  "CARD" },
        { "X",     C_BTN_BLUE,  "BUY / USE" },
        { "L / R", C_BTN_GREEN, "TAB" },
        { "SQR/TRI", C_BTN_GREEN, "ACC PAGE" },
        { "O",     C_BTN_RED,   "CLOSE" }
    };
    static const PcLegend l_stats[] = {
        { "LEFT / RIGHT", C_BTN_GRAY,  "PAGE" },
        { "TRIANGLE",     C_BTN_BLUE,  "SAVE" },
        { "SQUARE",       C_BTN_RED,   "RESET x2" },
        { "L / R",        C_BTN_GREEN, "SHOP" },
        { "O",            C_BTN_GRAY,  "CLOSE" }
    };
    static const PcLegend l_stats_apps[] = {
        { "UP / DOWN", C_BTN_GRAY,  "SELECT" },
        { "X",         C_BTN_BLUE,  "UPDATE" },
        { "START",     C_BTN_GREEN, "CLAIM" },
        { "TRIANGLE",  C_BTN_GREEN, "OWNER" },
        { "O",         C_BTN_RED,   "CLOSE" }
    };
    static const PcLegend l_picker[] = {
        { "D-PAD", C_BTN_GRAY, "PICK" },
        { "X",     C_BTN_BLUE, "PLAY!" },
        { "O",     C_BTN_RED,  "CANCEL" }
    };
    static const PcLegend l_catch[] = {
        { "LEFT / RIGHT", C_BTN_GRAY, "MOVE" },
        { "O",            C_BTN_RED,  "QUIT" }
    };
    static const PcLegend l_jump[] = {
        { "X / UP", C_BTN_BLUE, "JUMP x2" },
        { "O",      C_BTN_RED,  "QUIT" }
    };
    static const PcLegend l_memory[] = {
        { "D-PAD", C_BTN_GRAY, "CARD" },
        { "X",     C_BTN_BLUE, "FLIP" },
        { "O",     C_BTN_RED,  "QUIT" }
    };
    static const PcLegend l_rhythm[] = {
        { "X / UP", C_BTN_BLUE, "TAP" },
        { "O",      C_BTN_RED,  "QUIT" }
    };
    static const PcLegend l_rps[] = {
        { "LEFT / RIGHT", C_BTN_GRAY, "PICK" },
        { "X",            C_BTN_BLUE, "OK" },
        { "O",            C_BTN_RED,  "QUIT" }
    };
    static const PcLegend l_result[] = {
        { "X", C_BTN_BLUE, "AGAIN" },
        { "O", C_BTN_RED,  "DONE" }
    };
    static const PcLegend l_name[] = {
        { "D-PAD", C_BTN_GRAY,  "MOVE" },
        { "X",     C_BTN_BLUE,  "TYPE" },
        { "SQUARE", C_BTN_RED,  "DEL" },
        { "START", C_BTN_GREEN, "OK" },
        { "O",     C_BTN_GRAY,  "CLOSE" }
    };
    const PcLegend *legend = l_title;
    int legend_n = 1;
    int y, i;

    /* ---- background ---- */
    pc_vgrad(dst, 0, 0, PSP_SCREEN_W, PSP_SCREEN_H, C_BG_TOP, C_BG_BOT);

    /* ---- header ---- */
    pc_vgrad(dst, 0, 0, PSP_SCREEN_W, 44, C_HDR_TOP, C_HDR_BOT);
    /* mint attic ornament: tiny hearts + light bars on the left edge */
    pc_heart(dst, 7, 9, C_PINK);
    pc_heart(dst, 9, 23, C_MINT_LT);
    for (i = 0; i < 4; i++) pc_vline(dst, 20 + i * 2, 8 + (3 - i) * 3, 38, PSP_RGB(40, 110, 96));
    pc_fill(dst, 0, 44, PSP_SCREEN_W, 1, C_GOLD);
    pc_fill(dst, 0, 45, PSP_SCREEN_W, 2, C_GOLD_SH);

    pc_text_shadow(dst, 32, 6, "TREVOR PET PSP", C_GOLD, C_INK, 3);
    pc_text(dst, 33, 32, "MINT TIEUT ATTIC  *  v1.4.0 KR", C_MINT_LT, 1);

    {
        char buf[40];
        int x;

        /* row 1: COINS pill (right) + LV / STAGE pill (left of it) */
        buf[0] = 0;
        pc_cat(buf, "COINS ");
        pc_cat_comma(buf, hud->coins);
        x = pc_pill(dst, 472, 5, buf, C_PILL_BG, C_GOLD_DK, C_GOLD);

        buf[0] = 0;
        pc_cat(buf, "LV ");
        pc_cat_int(buf, hud->level);
        pc_cat(buf, " ");
        pc_cat(buf, pc_stage_label(hud->stage));
        pc_pill(dst, x - 4, 5, buf, C_PILL_BG, PSP_RGB(40, 110, 96), C_WHITE);

        /* row 2: SOUND pill (right) + context pill (left of it) */
        if (hud->sound_on) x = pc_pill(dst, 472, 22, "SOUND ON", C_PILL_BG, PSP_RGB(40, 110, 80), C_MINT);
        else x = pc_pill(dst, 472, 22, "MUTED", C_PILL_BG, PSP_RGB(120, 40, 40), C_RED);

        if (hud->state == ST_PLAY) {
            const char *mg = "CATCH!";
            if (hud->mg_mode == MG_MODE_JUMP) mg = "JUMP!";
            else if (hud->mg_mode == MG_MODE_MEMORY) mg = "MEMORY!";
            else if (hud->mg_mode == MG_MODE_RHYTHM) mg = "RHYTHM!";
            else if (hud->mg_mode == MG_MODE_RPS) mg = "RPS!";
            x = pc_pill(dst, x - 4, 22, mg, C_PILL_BG, C_CYAN, C_CYAN);
            if (hud->mg_phase == MG_PHASE_RESULT) pc_pill(dst, x - 4, 22, "RESULT", C_PILL_BG, C_GOLD_DK, C_GOLD);
        } else if (hud->state == ST_ROOM) {
            if (hud->overlay == PSP_OVL_SHOP) x = pc_pill(dst, x - 4, 22, "SHOP", C_PILL_BG, C_GOLD_DK, C_GOLD);
            else if (hud->overlay == PSP_OVL_STATS) {
                char sbuf[24];
                sbuf[0] = 0;
                pc_cat(sbuf, "STATS ");
                pc_cat_int(sbuf, hud->stats_page + 1);
                pc_cat(sbuf, "/");
                pc_cat_int(sbuf, 4);
                x = pc_pill(dst, x - 4, 22, sbuf, C_PILL_BG, C_GOLD_DK, C_GOLD);
            } else if (hud->overlay == PSP_OVL_PICKER) x = pc_pill(dst, x - 4, 22, "PLAY!", C_PILL_BG, C_GOLD_DK, C_GOLD);
            else if (hud->overlay == PSP_OVL_NAME) {
                if (hud->name_mode == 1) x = pc_pill(dst, x - 4, 22, "OWNER NAME", C_PILL_BG, C_PINK, C_PINK);
                else x = pc_pill(dst, x - 4, 22, "NAME!", C_PILL_BG, C_PINK, C_PINK);
            } else if (hud->gift_active) x = pc_pill(dst, x - 4, 22, "GIFT!", C_PILL_BG, PSP_RGB(160, 60, 90), C_PINK);
            if (hud->overlay == PSP_OVL_NONE && !hud->gift_active && hud->app_unclaimed > 0) {
                char ibuf[32];
                ibuf[0] = 0;
                pc_cat(ibuf, "CLAIM +");
                pc_cat_comma(ibuf, hud->app_unclaimed);
                pc_pill(dst, x - 4, 22, ibuf, C_PILL_BG, C_MINT, C_MINT);
            }
        }
    }

    /* ---- the two 256x192 screens side by side ---- */
    pc_blit_panel(dst, PSP_PANEL_X0, PSP_PANEL_Y, top_fb);
    pc_blit_panel(dst, PSP_PANEL_X1, PSP_PANEL_Y, bot_fb);

    pc_frame(dst, PSP_PANEL_X0 - 1, PSP_PANEL_Y - 1, PSP_PANEL_W + 2, PSP_PANEL_H + 2, C_GOLD);
    pc_frame(dst, PSP_PANEL_X1 - 1, PSP_PANEL_Y - 1, PSP_PANEL_W + 2, PSP_PANEL_H + 2, C_GOLD);

    /* mint checkered ribbon between the panels (2px wide) */
    for (y = PSP_PANEL_Y; y < PSP_PANEL_Y + PSP_PANEL_H; y++) {
        int chk = ((y - PSP_PANEL_Y) >> 2) & 1;
        uint32_t dark = PSP_RGB(10, 30, 30);
        pc_pixel(dst, PSP_PANEL_X0 + PSP_PANEL_W, y, chk ? C_MINT : dark);
        pc_pixel(dst, PSP_PANEL_X0 + PSP_PANEL_W + 1, y, chk ? dark : C_MINT);
    }

    /* ---- footer ---- */
    pc_fill(dst, 0, 226, PSP_SCREEN_W, 1, C_GOLD_DK);
    pc_vgrad(dst, 0, 227, PSP_SCREEN_W, PSP_SCREEN_H - 227, C_FTR_TOP, C_FTR_BOT);

    if (hud->state == ST_TITLE) {
        if (hud->save_loaded) { legend = l_title_cont; legend_n = 1; }
        else { legend = l_title; legend_n = 1; }
    } else if (hud->state == ST_PLAY) {
        if (hud->mg_phase == MG_PHASE_RESULT) { legend = l_result; legend_n = 2; }
        else if (hud->mg_mode == MG_MODE_JUMP) { legend = l_jump; legend_n = (int)(sizeof l_jump / sizeof l_jump[0]); }
        else if (hud->mg_mode == MG_MODE_MEMORY) { legend = l_memory; legend_n = (int)(sizeof l_memory / sizeof l_memory[0]); }
        else if (hud->mg_mode == MG_MODE_RHYTHM) { legend = l_rhythm; legend_n = (int)(sizeof l_rhythm / sizeof l_rhythm[0]); }
        else if (hud->mg_mode == MG_MODE_RPS) { legend = l_rps; legend_n = (int)(sizeof l_rps / sizeof l_rps[0]); }
        else { legend = l_catch; legend_n = 2; }
    } else {
        switch (hud->overlay) {
            case PSP_OVL_SHOP:   legend = l_shop;   legend_n = (int)(sizeof l_shop / sizeof l_shop[0]); break;
            case PSP_OVL_STATS:  legend = (hud->stats_page == 3) ? l_stats_apps : l_stats;
                                 legend_n = (int)(sizeof l_stats / sizeof l_stats[0]); break;
            case PSP_OVL_PICKER: legend = l_picker; legend_n = (int)(sizeof l_picker / sizeof l_picker[0]); break;
            case PSP_OVL_NAME:   legend = l_name;   legend_n = (int)(sizeof l_name / sizeof l_name[0]); break;
            default:             legend = l_room;   legend_n = (int)(sizeof l_room / sizeof l_room[0]); break;
        }
    }
    pc_legend_row(dst, 232, legend, legend_n);

    /* second footer line: version, sound status, save path / toast */
    pc_text(dst, 10, 255, "TREVOR PET PSP v1.4.0", C_DIM, 1);
    {
        const char *snd = hud->sound_on ? "SOUND ON" : "MUTED";
        uint32_t scol = hud->sound_on ? C_MINT : C_RED;
        int bw = pc_text_w("SELECT", 1) + 10;
        int tw = pc_text_w(snd, 1);
        int total = bw + 4 + tw;
        int x = (PSP_SCREEN_W - total) / 2;
        pc_badge(dst, x, 251, "SELECT", C_BTN_GRAY);
        pc_text(dst, x + bw + 4, 254, snd, scol, 1);
    }
    {
        const char *info = hud->save_toast_t > 0 ? "SAVED! trevor_pet.sav" : "ms0:trevor_pet.sav";
        uint32_t icol = hud->save_toast_t > 0 ? C_MINT : C_DIM;
        pc_text(dst, 470 - pc_text_w(info, 1), 255, info, icol, 1);
    }
}

#endif /* TREVOR_PSP_COMPOSITOR_H */
