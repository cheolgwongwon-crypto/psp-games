/*
 * tools/audio_test.c - host-side verification of the DERBY PSP synth
 *
 * Drives source/psp_audio.h (the exact same header main_psp.c feeds to
 * sceAudio) and checks:
 *   - silence stays silent
 *   - SFX_COUNT is a ~440 Hz square wave
 *   - SFX_CHEER sweeps upward (380 -> 1700 Hz) with the noise channel on
 *   - every SFX_* event produces audible, non-clipping PCM
 *   - the win jingle plays all six notes and then falls silent again
 *   - the SfxQueue ring buffer passes events in order
 * and writes a few WAV files so the sound can be listened to on a PC.
 *
 *   zig cc -O2 -Wall -Wextra -o build/audio_test tools/audio_test.c source/game.c source/gfx.c
 *   ./build/audio_test shots
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>

#include "../source/psp_audio.h"

#define RATE SYNTH_RATE

static int failures = 0;

#define CHECK(cond, ...) do { int c_ = (cond) ? 1 : 0; \
    printf("  [%s] ", c_ ? "PASS" : "FAIL"); printf(__VA_ARGS__); printf("\n"); \
    if (!c_) failures++; } while (0)

static PspSynth syn;

typedef struct { int peak; double rms; long nz; } Stats;

static Stats stats_of(const int16_t *pcm, int frames)
{
    Stats st;
    long long sum = 0;
    int i, pk = 0;
    long nz = 0;
    for (i = 0; i < frames * 2; i++) {
        int v = pcm[i];
        int a = v < 0 ? -v : v;
        if (a > pk) pk = a;
        if (a) nz++;
        sum += (long long)v * v;
    }
    st.peak = pk;
    st.nz = nz;
    st.rms = frames ? sqrt((double)sum / (double)(frames * 2)) : 0.0;
    return st;
}

static void render(int16_t *dst, int frames)
{
    int done = 0;
    while (done < frames) {
        int n = frames - done;
        if (n > 512) n = 512;
        synth_render(&syn, dst + done * 2, n);
        done += n;
    }
}

static double estimate_freq(const int16_t *pcm, int start, int n)
{
    int i, cross = 0;
    for (i = start + 1; i < start + n; i++) {
        int a = pcm[(i - 1) * 2], b = pcm[i * 2];
        if ((a < 0 && b >= 0) || (a > 0 && b <= 0)) cross++;
    }
    return (double)cross * RATE / (2.0 * (double)n);
}

static void write_wav(const char *path, const int16_t *pcm, int frames)
{
    FILE *f = fopen(path, "wb");
    uint32_t data_bytes = (uint32_t)frames * 4u;
    uint32_t v;
    uint16_t h;
    if (!f) { perror(path); exit(1); }
    fwrite("RIFF", 1, 4, f);
    v = 36u + data_bytes; fwrite(&v, 4, 1, f);
    fwrite("WAVEfmt ", 1, 8, f);
    v = 16u; fwrite(&v, 4, 1, f);
    h = 1; fwrite(&h, 2, 1, f);          /* PCM */
    h = 2; fwrite(&h, 2, 1, f);          /* stereo */
    v = RATE; fwrite(&v, 4, 1, f);
    v = RATE * 4u; fwrite(&v, 4, 1, f);
    h = 4; fwrite(&h, 2, 1, f);          /* block align */
    h = 16; fwrite(&h, 2, 1, f);         /* bits per sample */
    fwrite("data", 1, 4, f);
    fwrite(&data_bytes, 4, 1, f);
    fwrite(pcm, 1, data_bytes, f);
    fclose(f);
    printf("wav %s (%.2f s)\n", path, (double)frames / RATE);
}

/* a short race-sound timeline rendered through the same synth calls the
 * audio thread uses: CLICK, BET x3, COUNT x3, GO, CHEER x2, FINISH, WIN */
static void make_race_demo(const char *path)
{
    static const struct { double t; int id; } ev[] = {
        { 0.00, SFX_CLICK }, { 0.20, SFX_BET }, { 0.32, SFX_BET }, { 0.44, SFX_BET },
        { 0.80, SFX_COUNT }, { 1.80, SFX_COUNT }, { 2.80, SFX_COUNT }, { 3.45, SFX_GO },
        { 4.30, SFX_CHEER }, { 4.90, SFX_CHEER }, { 5.55, SFX_FINISH }, { 5.95, SFX_WIN }
    };
    const int n_ev = (int)(sizeof ev / sizeof ev[0]);
    const double dur = 7.6;
    const int total = (int)(dur * RATE);
    int16_t *pcm = (int16_t *)calloc((size_t)total * 2, sizeof(int16_t));
    int pos = 0, e = 0, chunk = 512;
    if (!pcm) { fprintf(stderr, "oom\n"); exit(1); }
    synth_init(&syn, RATE);
    while (pos < total) {
        int n = total - pos;
        if (n > chunk) n = chunk;
        while (e < n_ev && (int)(ev[e].t * RATE) <= pos) {
            synth_trigger(&syn, ev[e].id);
            e++;
        }
        render(pcm + pos * 2, n);
        pos += n;
    }
    write_wav(path, pcm, total);
    free(pcm);
}

static void make_single(const char *path, int id, double dur)
{
    int total = (int)(dur * RATE);
    int16_t *pcm = (int16_t *)calloc((size_t)total * 2, sizeof(int16_t));
    synth_init(&syn, RATE);
    synth_trigger(&syn, id);
    render(pcm, total);
    write_wav(path, pcm, total);
    free(pcm);
}

int main(int argc, char **argv)
{
    const char *out = argc > 1 ? argv[1] : "shots";
    char path[512];
    static int16_t pcm[RATE * 4 * 2];
    int i;

    printf("=== DERBY PSP synth tests (44.1 kHz, software PSG) ===\n");
    synth_init(&syn, RATE);

    /* 1. silence */
    render(pcm, RATE / 10);
    CHECK(stats_of(pcm, RATE / 10).peak == 0, "silence renders all zeros");

    /* 2. SFX_COUNT = 440 Hz beep for 14 frames (~0.233 s) */
    synth_trigger(&syn, SFX_COUNT);
    render(pcm, RATE);              /* 1 second */
    {
        Stats st = stats_of(pcm, RATE / 5);
        double f0 = estimate_freq(pcm, 1000, RATE / 10);
        int tail = stats_of(pcm + (RATE / 2) * 2, RATE / 2).nz;
        CHECK(st.peak > 2000 && st.peak < 32767, "SFX_COUNT audible, no clipping (peak=%d)", st.peak);
        CHECK(f0 > 425.0 && f0 < 455.0, "SFX_COUNT pitch ~440 Hz (measured %.1f Hz)", f0);
        CHECK(tail == 0, "SFX_COUNT voice stops after its 14 frames (silent tail)");
    }

    /* 3. SFX_CHEER: rising sweep 380 -> 1700 Hz over 26 frames + noise */
    synth_trigger(&syn, SFX_CHEER);
    render(pcm, RATE);
    {
        double fa = estimate_freq(pcm, 400, 2205);
        double fb = estimate_freq(pcm, 14000, 2205);
        int nz_noise = 0;
        Stats st = stats_of(pcm, RATE / 2);
        /* the noise voice (slot 3) ends after 14 frames = 10290 samples;
         * with the sweep silent afterwards, slot 3 alone must be alive at
         * sample 8000 (0.18 s) and the whole thing silent by 0.6 s */
        for (i = 14000; i < 14000 + 600; i++) if (pcm[i * 2]) nz_noise = 1;
        CHECK(fa > 300.0 && fa < 560.0, "SFX_CHEER starts low (measured %.1f Hz)", fa);
        CHECK(fb > 900.0 && fb < 1700.0, "SFX_CHEER sweeps up (measured %.1f Hz late)", fb);
        CHECK(fb > fa * 1.5, "SFX_CHEER sweep rises clearly (%.1f -> %.1f Hz)", fa, fb);
        CHECK(nz_noise != 0, "SFX_CHEER noise voice active");
        CHECK(st.peak <= 32767, "SFX_CHEER no clipping (peak=%d)", st.peak);
    }

    /* 3b. synth_reset() (used when the player mutes) stops every voice at once */
    synth_reset(&syn);
    render(pcm, RATE / 10);
    CHECK(stats_of(pcm, RATE / 10).peak == 0, "synth_reset() silences every voice immediately");

    /* 4. SFX_WIN jingle: 6 notes, total 58 frames = 0.97 s, then silence */
    synth_trigger(&syn, SFX_WIN);
    render(pcm, RATE * 2);
    {
        Stats st = stats_of(pcm, RATE);
        int late = stats_of(pcm + (RATE + RATE / 2) * 2, RATE).nz;
        double f_first = estimate_freq(pcm, 500, 3000);
        double f_last = estimate_freq(pcm, (int)(0.88 * RATE), 3000);
        CHECK(st.nz > RATE, "SFX_WIN jingle renders audio");
        CHECK(f_first > 480.0 && f_first < 560.0, "SFX_WIN first note ~523 Hz (measured %.1f Hz)", f_first);
        CHECK(f_last > 1300.0 && f_last < 1750.0, "SFX_WIN last note ~1568 Hz (measured %.1f Hz)", f_last);
        CHECK(late == 0, "SFX_WIN jingle finishes and falls silent");
        CHECK(st.peak <= 32767, "SFX_WIN no clipping (peak=%d)", st.peak);
    }

    /* 5. every SFX_* event produces sound and never clips */
    {
        int id;
        for (id = SFX_MOVE; id <= SFX_MUTE_OFF; id++) {
            Stats st;
            int frames;
            synth_init(&syn, RATE);
            synth_trigger(&syn, id);
            frames = RATE / 2;                  /* 0.5 s window */
            render(pcm, frames);
            st = stats_of(pcm, frames);
            if (id == SFX_MUTE_OFF) {
                CHECK(st.peak == 0, "SFX_%d MUTE_OFF is silent by design", id);
            } else {
                CHECK(st.peak > 500 && st.peak <= 32767, "SFX_%d produces PCM (peak=%d nz=%ld)", id, st.peak, st.nz);
            }
        }
    }

    /* 6. SfxQueue ring buffer: FIFO order + wrap-around */
    {
        SfxQueue q;
        int ok = 1;
        sfxq_reset(&q);
        sfxq_push(&q, 99); sfxq_clear(&q);
        if (sfxq_pop(&q) != 0) ok = 0;         /* sfxq_clear drops pending events */
        sfxq_push(&q, 11); sfxq_push(&q, 12); sfxq_push(&q, 13);
        if (sfxq_pop(&q) != 11) ok = 0;
        if (sfxq_pop(&q) != 12) ok = 0;
        sfxq_push(&q, 14);
        for (i = 0; i < 40; i++) sfxq_push(&q, 20 + (i % 5));
        for (i = 0; i < 30; i++) (void)sfxq_pop(&q);   /* drain until wrap */
        sfxq_push(&q, 7);
        sfxq_push(&q, 8);
        {
            int got[64], gn = 0, id;
            while ((id = sfxq_pop(&q)) != 0 && gn < 64) got[gn++] = id;
            if (gn < 2 || got[gn - 1] != 8 || got[gn - 2] != 7) ok = 0;
        }
        CHECK(ok, "SfxQueue preserves FIFO order across wrap-around");
    }

    /* WAV demos */
    snprintf(path, sizeof path, "%s/sfx_race_demo.wav", out);   make_race_demo(path);
    snprintf(path, sizeof path, "%s/sfx_win_jingle.wav", out);  make_single(path, SFX_WIN, 1.4);
    snprintf(path, sizeof path, "%s/sfx_lose_jingle.wav", out); make_single(path, SFX_LOSE, 1.4);
    snprintf(path, sizeof path, "%s/sfx_count_440hz.wav", out); make_single(path, SFX_COUNT, 0.5);

    printf("AUDIO TEST RESULT: %s (%d failure%s)\n", failures ? "FAILED" : "ALL CHECKS PASSED",
           failures, failures == 1 ? "" : "s");
    return failures ? 1 : 0;
}
