/*
 * psp_audio.h - TREVOR PET PSP portable PSG-style sound synth (hardware-free)
 *
 * The NDS build used the console's PSG hardware (square waves + noise).
 * The PSP has no such register block, so this header recreates the same
 * four-voice "PSG" in software: duty-cycle square waves with linear pitch
 * sweeps, an LFSR noise channel and a note-by-note jingle sequencer.  It
 * renders 16-bit signed stereo PCM at 44.1 kHz which main_psp.c feeds to
 * sceAudio from a low-priority audio thread.
 *
 * The SFX_* table below mirrors handle_sfx() in TREVOR PET DS v1.4.0
 * (source/main.c) voice for voice and note for note (31 effects, 7 jingles).
 *
 * Everything here is plain C (no SDK calls) so the host tools can also
 * compile and test it directly.
 */
#ifndef TREVOR_PSP_AUDIO_H
#define TREVOR_PSP_AUDIO_H

#include <stdint.h>
#include "game.h"      /* SfxId enum (SFX_*) */

#define SYNTH_RATE   44100
#define SYNTH_SLOTS  4
#define SFXQ_SIZE    64               /* power of two ring buffer (a frame can queue up to 12) */

/* --------------------------------------------------- main -> audio queue */
typedef struct {
    volatile int ev[SFXQ_SIZE];
    volatile int w;                   /* write index (main thread) */
    volatile int r;                   /* read index  (audio thread) */
} SfxQueue;

static void sfxq_reset(SfxQueue *q)
{
    int i;
    for (i = 0; i < SFXQ_SIZE; i++) q->ev[i] = 0;
    q->w = 0;
    q->r = 0;
}

static void sfxq_push(SfxQueue *q, int id)
{
    int w = q->w;
    int next = (w + 1) & (SFXQ_SIZE - 1);
    if (next == q->r) return;         /* queue full: drop the new event */
    q->ev[w] = id;
    q->w = next;
}

static int sfxq_pop(SfxQueue *q)
{
    int r = q->r;
    int id;
    if (r == q->w) return 0;
    id = q->ev[r];
    q->r = (r + 1) & (SFXQ_SIZE - 1);
    return id;
}

static void sfxq_clear(SfxQueue *q)
{
    q->r = q->w;
}

/* ------------------------------------------------------------- the synth */
typedef struct {
    int active;
    int wave;          /* 0 = square, 1 = noise */
    int duty;          /* 1..7 eighths of a period high (4 = 50%) */
    uint32_t phase;    /* 0..2^32-1 = one full cycle */
    uint32_t step;     /* phase increment per sample */
    int32_t step_delta;/* per-sample step change (linear pitch sweep) */
    int left, total;   /* samples remaining / total */
    int vol;           /* 0..127, amplitude = vol << 6 */
    uint32_t lfsr;     /* 15-bit noise LFSR */
    uint32_t noise_step;
    uint32_t noise_acc;
} SynthVoice;

typedef struct {
    SynthVoice v[SYNTH_SLOTS];
    const int16_t *jf; /* jingle note frequencies (Hz) */
    const int16_t *jd; /* jingle note lengths (60 Hz frames) */
    int jn, ji;
    int rate;
    uint32_t steps_per_hz; /* 2^32 / rate */
} PspSynth;

/* little jingles (slot 2) - same notes as main.c on the NDS */
static const int16_t j_hatch_f[]  = { 784, 1047, 1319, 1568 };
static const int16_t j_hatch_d[]  = { 5, 5, 5, 22 };
static const int16_t j_evolve_f[] = { 523, 659, 784, 1047, 1319, 1568, 2093 };
static const int16_t j_evolve_d[] = { 5, 5, 5, 5, 5, 6, 28 };
static const int16_t j_level_f[]  = { 880, 1175, 1568 };
static const int16_t j_level_d[]  = { 5, 5, 18 };
static const int16_t j_result_f[] = { 659, 784, 1047, 1319 };
static const int16_t j_result_d[] = { 6, 6, 6, 24 };
static const int16_t j_wake_f[]   = { 523, 784, 1047 };
static const int16_t j_wake_d[]   = { 6, 6, 20 };
static const int16_t j_sleep_f[]  = { 784, 659, 523, 392 };
static const int16_t j_sleep_d[]  = { 10, 10, 10, 30 };
static const int16_t j_ach_f[]    = { 659, 880, 1175, 1568 };
static const int16_t j_ach_d[]    = { 6, 6, 6, 20 };

static void synth_init(PspSynth *s, int rate)
{
    int i;
    for (i = 0; i < SYNTH_SLOTS; i++) {
        s->v[i].active = 0;
        s->v[i].left = 0;
        s->v[i].total = 0;
    }
    s->jf = 0; s->jd = 0; s->jn = 0; s->ji = 0;
    s->rate = rate;
    s->steps_per_hz = (uint32_t)(0x100000000ull / (uint64_t)rate);
}

static void synth_reset(PspSynth *s)
{
    int i;
    for (i = 0; i < SYNTH_SLOTS; i++) s->v[i].active = 0;
    s->jf = 0; s->jn = 0; s->ji = 0;
}

/* start a voice for exactly `samples` output samples */
static void synth_voice_start(PspSynth *s, int slot, int duty, int f0, int f1,
                              int vol, int samples)
{
    SynthVoice *v = &s->v[slot];
    int32_t st0, st1;
    if (samples < 1) samples = 1;
    st0 = (int32_t)((uint32_t)f0 * s->steps_per_hz);
    st1 = (int32_t)((uint32_t)f1 * s->steps_per_hz);
    v->active = 1;
    v->wave = 0;
    v->duty = duty;
    v->phase = 0;
    v->step = (uint32_t)st0;
    v->step_delta = (f1 != f0) ? (st1 - st0) / samples : 0;
    v->left = samples;
    v->total = samples;
    v->vol = vol;
}

/* `frames` are 60 Hz game frames (same unit as the NDS PSG code) */
static void synth_voice_play(PspSynth *s, int slot, int duty, int f0, int f1,
                             int vol, int frames)
{
    int n = frames * s->rate / 60;
    synth_voice_start(s, slot, duty, f0, f1, vol, n);
}

static void synth_voice_noise(PspSynth *s, int slot, int freq, int vol, int frames)
{
    SynthVoice *v = &s->v[slot];
    int n = frames * s->rate / 60;
    if (n < 1) n = 1;
    v->active = 1;
    v->wave = 1;
    v->vol = vol;
    v->left = n;
    v->total = n;
    v->lfsr = 0x7FFFu;
    v->noise_step = (uint32_t)freq * s->steps_per_hz;
    v->noise_acc = 0;
}

static void synth_jingle(PspSynth *s, const int16_t *f, const int16_t *d, int n)
{
    s->v[2].active = 0;
    s->jf = f; s->jd = d; s->jn = n; s->ji = 0;
}

/* map a game SFX event to voices - mirrors handle_sfx() in NDS main.c */
static void synth_trigger(PspSynth *s, int id)
{
    switch (id) {
        case SFX_MOVE:    synth_voice_play(s, 0, 2, 740, 740, 56, 4); break;
        case SFX_CLICK:   synth_voice_play(s, 0, 4, 880, 1320, 84, 8); break;
        case SFX_DENY:    synth_voice_play(s, 0, 1, 220, 150, 72, 10); break;
        case SFX_FEED:    synth_voice_play(s, 0, 2, 620, 900, 84, 14); break;
        case SFX_PET:     synth_voice_play(s, 0, 2, 880, 1320, 84, 12); break;
        case SFX_CLEAN:
            synth_voice_noise(s, 3, 3000, 64, 14);
            synth_voice_play(s, 1, 2, 784, 1175, 72, 14);
            break;
        case SFX_SLEEP:   synth_jingle(s, j_sleep_f, j_sleep_d, 4); break;
        case SFX_WAKE:    synth_jingle(s, j_wake_f, j_wake_d, 3); break;
        case SFX_HATCH:
            synth_voice_noise(s, 3, 2200, 56, 6);
            synth_jingle(s, j_hatch_f, j_hatch_d, 4);
            break;
        case SFX_EVOLVE:  synth_jingle(s, j_evolve_f, j_evolve_d, 7); break;
        case SFX_LEVELUP: synth_jingle(s, j_level_f, j_level_d, 3); break;
        case SFX_CATCH:   synth_voice_play(s, 0, 4, 1175, 1175, 88, 6); break;
        case SFX_COIN:
            synth_voice_play(s, 1, 4, 1568, 1568, 96, 10);
            synth_voice_play(s, 0, 2, 2093, 2093, 80, 8);
            break;
        case SFX_HIT:
            synth_voice_noise(s, 3, 1400, 84, 14);
            synth_voice_play(s, 0, 1, 320, 140, 84, 16);
            break;
        case SFX_RESULT:  synth_jingle(s, j_result_f, j_result_d, 4); break;
        case SFX_GAMEON:
            synth_voice_play(s, 1, 4, 1046, 1046, 108, 20);
            synth_voice_play(s, 0, 4, 1568, 1568, 96, 20);
            break;
        case SFX_JUMP:    synth_voice_play(s, 0, 2, 440, 910, 82, 10); break;
        case SFX_BUY:
            synth_voice_play(s, 1, 4, 1047, 1568, 92, 12);
            synth_voice_play(s, 0, 2, 1319, 1319, 76, 10);
            break;
        case SFX_SAVE:    synth_voice_play(s, 0, 4, 1319, 1760, 88, 12); break;
        case SFX_GIFT:
            synth_voice_play(s, 1, 4, 1175, 1568, 94, 12);
            synth_voice_play(s, 0, 2, 1568, 2093, 82, 10);
            break;
        case SFX_MUTE_ON: synth_voice_play(s, 0, 4, 990, 1480, 80, 10); break;
        /* v1.3.0 sound effects (same notes as TREVOR PET DS v1.4.0 main.c) */
        case SFX_FLIP:    synth_voice_play(s, 0, 2, 520, 880, 68, 6); break;
        case SFX_MATCH:
            synth_voice_play(s, 1, 4, 1047, 1568, 90, 10);
            synth_voice_play(s, 0, 2, 1319, 1319, 76, 8);
            break;
        case SFX_PERFECT:
            synth_voice_play(s, 1, 4, 1568, 1760, 96, 8);
            synth_voice_play(s, 0, 2, 2093, 2093, 78, 6);
            break;
        case SFX_GOOD:    synth_voice_play(s, 0, 2, 1047, 1047, 78, 6); break;
        case SFX_MISS:    synth_voice_play(s, 0, 1, 260, 160, 76, 10); break;
        case SFX_WIN:
            synth_voice_play(s, 1, 4, 784, 1568, 92, 12);
            synth_voice_play(s, 0, 2, 1047, 1319, 82, 10);
            break;
        case SFX_LOSE:    synth_voice_play(s, 0, 2, 330, 196, 78, 14); break;
        case SFX_WEATHER: synth_voice_play(s, 1, 2, 988, 1319, 70, 10); break;
        case SFX_ACH:     synth_jingle(s, j_ach_f, j_ach_d, 4); break;
        case SFX_FEVER:   synth_voice_play(s, 1, 4, 1319, 2093, 92, 10); break;
        default: break;
    }
}

/* render `frames` stereo sample pairs (L,R,L,R,...) as signed 16-bit PCM */
static void synth_render(PspSynth *s, int16_t *out, int frames)
{
    int i, k;
    for (i = 0; i < frames; i++) {
        int32_t acc = 0;

        /* jingle sequencer: start the next note whenever slot 2 is free */
        if (!s->v[2].active && s->jf && s->ji < s->jn) {
            int f = s->jf[s->ji];
            int d = s->jd[s->ji];
            int n = d * s->rate / 60;
            s->ji++;
            if (s->ji >= s->jn) { s->jf = 0; s->ji = 0; s->jn = 0; }
            synth_voice_start(s, 2, 2, f, f, 104, n);
        }

        for (k = 0; k < SYNTH_SLOTS; k++) {
            SynthVoice *v = &s->v[k];
            int32_t amp, smp;
            if (!v->active) continue;
            amp = (int32_t)v->vol << 6;              /* 127 -> 8128 */
            if (v->left < 32) amp = amp * v->left / 32;   /* tiny release tail */
            if (v->wave == 0) {
                uint32_t top = v->phase >> 29;      /* 0..7 */
                smp = ((int)top < v->duty) ? amp : -amp;
            } else {
                v->noise_acc += v->noise_step;
                if (v->noise_acc < v->noise_step) {
                    uint32_t bit = (v->lfsr ^ (v->lfsr >> 1)) & 1u;
                    v->lfsr = (v->lfsr >> 1) | (bit << 14);
                }
                smp = (v->lfsr & 1u) ? amp : -amp;
            }
            acc += smp;
            v->phase += v->step;
            v->step = (uint32_t)((int32_t)v->step + v->step_delta);
            if (--v->left <= 0) v->active = 0;
        }

        if (acc > 32767) acc = 32767;
        if (acc < -32768) acc = -32768;
        out[i * 2] = (int16_t)acc;
        out[i * 2 + 1] = (int16_t)acc;
    }
}

#endif /* TREVOR_PSP_AUDIO_H */
