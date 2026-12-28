/*
 * gfx.h - TREVOR PET DS portable software renderer (256x192, 16-bit BGR555)
 *
 * All drawing goes into a plain RAM framebuffer (uint16_t[256*192]).
 * Nothing here touches hardware, so the exact same code is compiled into the
 * NDS ROM and into the host-side preview/test tool.
 * Pixel format: bit15 set = opaque, bits 0-4 R, 5-9 G, 10-14 B.
 */
#ifndef TREVOR_GFX_H
#define TREVOR_GFX_H

#include <stdint.h>

#define SCREEN_W 256
#define SCREEN_H 192

#define PIX15(r, g, b) ((uint16_t)(0x8000u | ((r) & 31u) | (((g) & 31u) << 5) | (((b) & 31u) << 10)))
#define RGB_OPAQUE 0x8000u

/* Clamp int to [lo, hi] */
static inline int gfx_clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

uint16_t gfx_mix(uint16_t a, uint16_t b, int t);      /* t = 0..16 : 0 -> a, 16 -> b */
uint16_t gfx_shade(uint16_t c, int num, int den);     /* multiply colour by num/den */
uint16_t gfx_lerp_rgb(int r0, int g0, int b0, int r1, int g1, int b1, int t, int max);

void gfx_clear(uint16_t *fb, uint16_t col);
void gfx_pixel(uint16_t *fb, int x, int y, uint16_t col);
void gfx_hline(uint16_t *fb, int x0, int x1, int y, uint16_t col);
void gfx_vline(uint16_t *fb, int x, int y0, int y1, uint16_t col);
void gfx_fill_rect(uint16_t *fb, int x, int y, int w, int h, uint16_t col);
void gfx_rect(uint16_t *fb, int x, int y, int w, int h, uint16_t col);
void gfx_line(uint16_t *fb, int x0, int y0, int x1, int y1, uint16_t col);
void gfx_fill_circle(uint16_t *fb, int cx, int cy, int r, uint16_t col);
void gfx_circle(uint16_t *fb, int cx, int cy, int r, uint16_t col);
void gfx_fill_ellipse(uint16_t *fb, int cx, int cy, int rx, int ry, uint16_t col);
void gfx_fill_round_rect(uint16_t *fb, int x, int y, int w, int h, int r, uint16_t col);
void gfx_round_rect(uint16_t *fb, int x, int y, int w, int h, int r, uint16_t fill, uint16_t border);
void gfx_round_rect_line(uint16_t *fb, int x, int y, int w, int h, int r, uint16_t border);
void gfx_gradient_rect(uint16_t *fb, int x, int y, int w, int h, uint16_t top, uint16_t bottom);
void gfx_round_gradient(uint16_t *fb, int x, int y, int w, int h, int r, uint16_t top, uint16_t bot, uint16_t border);

int gfx_text_width(const char *s, int scale);
void gfx_text(uint16_t *fb, int x, int y, const char *s, uint16_t col, int scale);
void gfx_text_shadow(uint16_t *fb, int x, int y, const char *s, uint16_t col, uint16_t shadow, int scale);
void gfx_text_center(uint16_t *fb, int cx, int y, const char *s, uint16_t col, int scale);
void gfx_text_center_shadow(uint16_t *fb, int cx, int y, const char *s, uint16_t col, uint16_t shadow, int scale);
void gfx_text_right(uint16_t *fb, int xr, int y, const char *s, uint16_t col, int scale);

/* Korean Johab (조합형) engine helpers (see font_kr.h).  gfx_text() accepts
 * UTF-8: ASCII 0x20..0x7E uses the classic 5x7 font, every modern Hangul
 * syllable U+AC00..U+D7A3 is decomposed into cho x jung x jong and drawn by
 * OR-compositing the 10x10 masks, plus standalone ㅌ (U+314C) and · (U+00B7). */
int  gfx_kr_compose(uint32_t cp, uint16_t rows[10]);   /* 1 = Hangul syllable composed */
int  gfx_glyph_exists(uint32_t cp);                     /* 1 = drawable by gfx_text */
int  gfx_utf8_count(const char *s);                     /* number of code points */

/* tiny string/number helpers (no stdio needed). All target buffers are
 * sized SBUF_CAP (128 bytes) local char arrays; helpers always keep them
 * terminated and never split a UTF-8 sequence. */
#define SBUF_CAP 128
int  str_len(const char *s);
void str_copy(char *dst, const char *src);
void str_cat(char *dst, const char *src);
void str_cat_int(char *dst, int v);          /* decimal integer */
void str_cat_comma(char *dst, int v);        /* 12345 -> "12,345" */
void str_cat_time(char *dst, int cs);        /* centiseconds -> "41.23" */

#endif /* TREVOR_GFX_H */
