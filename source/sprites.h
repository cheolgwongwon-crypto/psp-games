/*
 * sprites.h - DERBY DS pixel-art horse sprite + tiny UI icons
 *
 * The horse is authored as a 34x16 char grid (body + jockey) with 4 procedural
 * leg poses per gallop frame; total drawing canvas is 34x24. Nothing here
 * touches hardware.
 */
#ifndef DERBY_SPRITES_H
#define DERBY_SPRITES_H

#include "gfx.h"

typedef struct {
    uint16_t coat, coat_lt, coat_dk, mane;
    uint16_t cloth, trim, silk, silk_dk;
    uint16_t cap, cap_dk, ink;
} HorseColors;

#define HORSE_SPR_W 34
#define HORSE_SPR_H 24

/* body + jockey grid, 34 columns x 16 rows.
 * . transparent  c coat  C coat light  d coat dark  m mane/tail
 * s saddle cloth t trim  j silk  J silk dark  w white breeches
 * b boot  f skin  h cap  H cap dark  e eye  o hoof */
static const char *const horse_body_rows[16] = {
    "..................................",
    "...................hhhh...........",
    "..................hhhhh..mcc......",
    "..................hhhhHH.mcc......",
    "...................hHhffHm.ccwc...",
    ".................jjJJ..mmcccccecc.",
    "...............JjjjJJJJJfcccccccc.",
    "..............JJjjjj.JJJCcccccccd.",
    "...........CCwJJjj.CCmmCcdddddddd.",
    ".....mmCCsssswjjwCCccmccc.........",
    "...mmmmccsssssswbcccccccc.........",
    "..mmm.cccsssssssbcccccccc.........",
    ".mmm..dccsssssssbbccccccd.........",
    ".m.m..dddssssssstbbccccdd.........",
    "mmm....ddssssssstbdddddd..........",
    "m........ttttttttdddddd..........."
};

/* gallop frames: 4 legs each {pivot x, pivot y, hock dx, hock dy, hoof dx, hoof dy}
 * legs 0,1 are the far side (drawn dark), legs 2,3 the near side. */
static const int8_t horse_legs[4][4][6] = {
    { { 9, 13, -1, 5, -3, 9 }, { 19, 13, -1, 5, -2, 9 }, { 11, 13, 2, 5, 1, 10 }, { 21, 13, 2, 5, 3, 10 } },
    { { 9, 13, -4, 4, -10, 7 }, { 19, 13, 3, 4, 6, 9 }, { 11, 13, -3, 4, -8, 8 }, { 21, 13, 4, 3, 8, 6 } },
    { { 9, 13, -5, 3, -11, 5 }, { 19, 13, 4, 3, 10, 7 }, { 11, 13, -4, 3, -9, 6 }, { 21, 13, 5, 2, 11, 4 } },
    { { 9, 13, -2, 4, -5, 9 }, { 19, 13, 1, 5, 2, 10 }, { 11, 13, 3, 4, 4, 9 }, { 21, 13, 4, 4, 6, 10 } }
};

static const int8_t horse_bob[4] = { 0, -1, -2, 0 };

static inline uint16_t sprite_pal(char ch, const HorseColors *hc)
{
    switch (ch) {
        case 'c': return hc->coat;
        case 'C': return hc->coat_lt;
        case 'd': return hc->coat_dk;
        case 'm': return hc->mane;
        case 's': return hc->cloth;
        case 't': return hc->trim;
        case 'j': return hc->silk;
        case 'J': return hc->silk_dk;
        case 'w': return PIX15(30, 30, 30);
        case 'b': return PIX15(3, 3, 5);
        case 'f': return PIX15(30, 23, 18);
        case 'h': return hc->cap;
        case 'H': return hc->cap_dk;
        case 'e': return PIX15(2, 2, 2);
        case 'o': return PIX15(3, 2, 1);
        default:  return 0;
    }
}

static void sprite_leg_line(uint16_t *fb, int x0, int y0, int x1, int y1, uint16_t col, int thick)
{
    int dx = x1 - x0; if (dx < 0) dx = -dx;
    int dy = y1 - y0; if (dy < 0) dy = -dy;
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx - dy;
    int guard = 0;
    for (;;) {
        int t;
        for (t = 0; t < thick; t++) gfx_pixel(fb, x0, y0 + t, col);
        if ((x0 == x1 && y0 == y1) || guard++ > 96) break;
        int e2 = err * 2;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 < dx)  { err += dx; y0 += sy; }
    }
}

/* Draw the galloping horse. (ox, oy) is the top-left of the 34x24 canvas.
 * number = 1..5 painted on the saddle cloth. */
static inline void sprite_horse(uint16_t *fb, int ox, int oy, int frame, const HorseColors *hc, int number)
{
    int r, c, i;
    int bob;
    frame &= 3;
    bob = horse_bob[frame];

    /* body + jockey */
    for (r = 0; r < 16; r++) {
        const char *row = horse_body_rows[r];
        for (c = 0; c < HORSE_SPR_W; c++) {
            char ch = row[c];
            if (ch == '.') continue;
            gfx_pixel(fb, ox + c, oy + r + bob, sprite_pal(ch, hc));
        }
    }
    /* legs */
    for (i = 0; i < 4; i++) {
        const int8_t *L = horse_legs[frame][i];
        int px = ox + L[0], py = oy + L[1] + bob;
        int hx = px + L[2], hy = py + L[3];
        int fx = px + L[4], fy = py + L[5];
        uint16_t col = (i < 2) ? hc->coat_dk : hc->coat;
        uint16_t hoof = PIX15(3, 2, 1);
        sprite_leg_line(fb, px, py, hx, hy, col, 2);
        sprite_leg_line(fb, hx, hy, fx, fy, col, 1);
        gfx_pixel(fb, fx, fy, hoof);     gfx_pixel(fb, fx + 1, fy, hoof);
        gfx_pixel(fb, fx, fy + 1, hoof); gfx_pixel(fb, fx + 1, fy + 1, hoof);
    }
    /* saddle number (5x7 font on the cloth) */
    if (number >= 0 && number <= 9) {
        char nb[2];
        nb[0] = (char)('0' + number); nb[1] = 0;
        gfx_text(fb, ox + 10, oy + 9 + bob, nb, hc->ink, 1);
    }
}

/* fluffy cloud made of overlapping ellipses */
static inline void sprite_cloud(uint16_t *fb, int x, int y, int size, uint16_t col, uint16_t shade)
{
    int s = size;
    gfx_fill_ellipse(fb, x, y, 14 * s / 2, 4 * s / 2, shade);
    gfx_fill_ellipse(fb, x - 4 * s / 2, y - 2 * s / 2, 8 * s / 2, 4 * s / 2, col);
    gfx_fill_ellipse(fb, x + 4 * s / 2, y - 3 * s / 2, 9 * s / 2, 5 * s / 2, col);
    gfx_fill_ellipse(fb, x + 1 * s / 2, y - 4 * s / 2, 6 * s / 2, 4 * s / 2, col);
}

/* little speaker icon: 14x12 at (x,y) */
static inline void sprite_speaker(uint16_t *fb, int x, int y, int on, uint16_t col, uint16_t offcol)
{
    uint16_t c = on ? col : offcol;
    gfx_fill_rect(fb, x + 1, y + 4, 3, 4, c);
    /* horn triangle */
    int i;
    for (i = 0; i < 4; i++) gfx_vline(fb, x + 4 + i, y + 4 - i, y + 7 + i, c);
    if (on) {
        gfx_vline(fb, x + 10, y + 3, y + 8, c);
        gfx_pixel(fb, x + 11, y + 2, c); gfx_pixel(fb, x + 12, y + 4, c);
        gfx_pixel(fb, x + 12, y + 7, c); gfx_pixel(fb, x + 11, y + 9, c);
        gfx_pixel(fb, x + 11, y + 5, c); gfx_pixel(fb, x + 11, y + 6, c);
    } else {
        gfx_line(fb, x + 10, y + 3, x + 13, y + 8, offcol);
        gfx_line(fb, x + 13, y + 3, x + 10, y + 8, offcol);
    }
}

/* 4-point sparkle star */
static inline void sprite_sparkle(uint16_t *fb, int cx, int cy, int r, uint16_t col)
{
    int i;
    for (i = 1; i <= r; i++) {
        gfx_pixel(fb, cx + i, cy, col); gfx_pixel(fb, cx - i, cy, col);
        gfx_pixel(fb, cx, cy + i, col); gfx_pixel(fb, cx, cy - i, col);
    }
    gfx_pixel(fb, cx, cy, PIX15(31, 31, 31));
    if (r > 2) {
        gfx_pixel(fb, cx + 1, cy + 1, col); gfx_pixel(fb, cx - 1, cy + 1, col);
        gfx_pixel(fb, cx + 1, cy - 1, col); gfx_pixel(fb, cx - 1, cy - 1, col);
    }
}

/* bouncing pick arrow, pointing down at (cx, y) */
static inline void sprite_arrow_down(uint16_t *fb, int cx, int y, uint16_t col, uint16_t shadow)
{
    int i;
    for (i = 0; i < 5; i++) {
        gfx_hline(fb, cx - (4 - i) + 1, cx + (4 - i) - 1, y + i, shadow);
    }
    for (i = 0; i < 5; i++) {
        gfx_hline(fb, cx - (4 - i), cx + (4 - i), y + i - 1, col);
    }
}

#endif /* DERBY_SPRITES_H */
