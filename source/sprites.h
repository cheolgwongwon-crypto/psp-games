/*
 * sprites.h - TREVOR PET DS small ASCII pixel sprites
 *
 * Each sprite is a rectangular char grid. '.' (or ' ') is transparent; every
 * other letter is mapped to a BGR555 colour by spr_col() in game.c:
 *   W white   K dark navy  R heart red  P pink  p light pink
 *   Y gold    y light gold O orange     o light orange
 *   G green   g dark green C mint       c light mint
 *   B blue    b dark blue  D slate      d light slate
 *   S cream   M brown      m dark brown U purple  u light purple  T teal line
 *
 * The taller, shaded hero (mint ㅌ Trevor) is drawn procedurally in game.c.
 */
#ifndef TREVOR_SPRITES_H
#define TREVOR_SPRITES_H

typedef struct {
    int w, h;
    const char *const *rows;
} Spr;

/* 11 x 9 speaker, sound ON */
static const char *const spr_spk_on_rows[] = {
    ".....W..W..",
    "..WW.W...W.",
    "..WW.W.W..W",
    ".WWW.W.W..W",
    ".WWW.W.W..W",
    ".WWW.W.W..W",
    "..WW.W.W..W",
    "..WW.W...W.",
    ".....W..W.."
};
static const Spr SPR_SPK_ON = { 11, 9, spr_spk_on_rows };

/* 11 x 9 speaker, sound OFF (red x) */
static const char *const spr_spk_off_rows[] = {
    ".....W.....",
    "..WW.W.....",
    "..WW.W..R.R",
    ".WWW.W...R.",
    ".WWW.W..R.R",
    ".WWW.W.....",
    "..WW.W.....",
    "..WW.W.....",
    ".....W....."
};
static const Spr SPR_SPK_OFF = { 11, 9, spr_spk_off_rows };

/* 17 x 15 cute onigiri (rice ball) */
static const char *const spr_onigiri_rows[] = {
    "........W........",
    ".......WWW.......",
    "......WWWWW......",
    ".....WWWWWWW.....",
    "....WWWWWWWWW....",
    "...WWWWWWWWWWW...",
    "..WWWWWWWWWWWWW..",
    ".WWWWKWWWWWKWWWW.",
    "WWWWWKWWWWWKWWWWW",
    "WWWWWWWKKKWWWWWWW",
    "SSWWWWWWWWWWWWSSS",
    "SSSS.KKKKKKK.SSSS",
    ".....KKKKKKK.....",
    ".....KKKKKKK.....",
    ".....KKKKKKK....."
};
static const Spr SPR_ONIGIRI = { 17, 15, spr_onigiri_rows };

/* 19 x 11 grumpy raincloud hazard */
static const char *const spr_cloud_rows[] = {
    ".....DDDD..........",
    "...DDDDDDDD........",
    "..DDDDDDDDDDD......",
    ".DDDDDDDDDDDDDD....",
    "DDDDDDDDDDDDDDDDD..",
    "DDDDDDDDDDDDDDDDDD.",
    "DDDDDKDDDDDDDKDDDD.",
    "DDDDDDDDDDDDDDDDDD.",
    ".DDDDDDDDDDDDDDDDD.",
    "..DDDDDDDDDDDDDDD..",
    "...BB..BB..BB..B..."
};
static const Spr SPR_CLOUD = { 19, 11, spr_cloud_rows };

/* 13 x 10 purple bug hazard */
static const char *const spr_bug_rows[] = {
    "..K.......K..",
    "...K.....K...",
    "..uUUUUUUUu..",
    ".uUUUUUUUUUu.",
    "UUUUKUUUKUUUU",
    "UUUUKUUUKUUUU",
    "uUUUUUUUUUUUu",
    ".uUUUUUUUUUu.",
    "..uUUUUUUUu..",
    ".K.K.K.K.K.K.",
    "K.K.K...K.K.K"
};
static const Spr SPR_BUG = { 13, 11, spr_bug_rows };

#endif /* TREVOR_SPRITES_H */
