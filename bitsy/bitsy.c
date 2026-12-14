/* BITSY: a lo-fi digital delay whose read head is bent by bitwise operators (an FX for synth, drum and master; the
 * master gets the mono sum). The delay is bs_dsp.c; this is the FX around it.
 * 0.3 (Tim): the pattern on page 1, where an LFO can play it; the delay's settings on Shift.
 *   blue   nibble 11 (bits 15..12)   Shift: TIME      1/64 .. 1/2 synced (with triplets), then free 0.5 Hz .. 1 kHz
 *   green  nibble 10                 Shift: FEEDBACK  0..100 % in 5 % steps
 *   white  nibble 01                 Shift: CLOCK     the delay's sample rate, 500 Hz .. 44.1 kHz, 32 steps
 *   orange nibble 00 (bits 3..0)     Shift: MIX       0..100 % in 5 % steps
 *   orange push: the Operators Page (bs_screen.c): four slots, one a knob; a turn picks the slot's operator (OFF,
 *   AND, OR, XOR, MSK, the same order on every knob), Shift + turn its rotation. A stepped knob can't take a push, so
 *   orange is fine, read in 16 zones. Shift + turn is Bitsy's own (no op1_fx_shift): the screen parks the words.
 * Words: bs_fx.h. The ring: 2^18 samples (5.9 s) of the position's big buffer (op1_fx_big), half of which TIME may
 * use (the bent read reaches two TIMEs back); without it 2^16 of the FX scratch.
 * Copyright (C) 2026 the Bitsy authors. GPL-3.0-or-later with the OP-1 firmware permission. */
#include "op1_plugin.h"
#include "bs_dsp.h"
#include "bs_fx.h"

bs_fx bs_st;
static bs_state dl[3];
#ifdef OP1_HOST
uint32_t host_cycles;                                   /* the tests' stand-in for a block's cost (no CYCLES on the host) */
static uint32_t bs_cycles(void) { return 0; }
#define HOST_COST(c) ((c) = host_cycles)
#else
static inline uint32_t bs_cycles(void) { uint32_t c; __asm__ volatile ("%0 = CYCLES;" : "=d"(c)); return c; }
#define HOST_COST(c) ((void)0)
#endif
/* op1_fx_param_q15 divides by its knob's range (a libgcc call, ~190 cycles): 4 a block, 12 while the words are parked.
 * Remember two answers a knob, keyed on the raw word and its range row (the screen's pq, for the audio thread) */
static int16_t kq_w[3][4][2];
static uint32_t kq_g[3][4][2];
static int32_t kq_v[3][4][2];
static uint8_t kq_ok[3][4][2], kq_n[3][4];
static uint32_t kq_key(int i)
{
#ifdef OP1_HOST
    (void)i; return 0;
#else
    const int16_t *rg = (const int16_t *)(0x01DE5C50 + 5 * 0x30 + i * 6);
    return (uint16_t)rg[0] | (uint32_t)(uint16_t)rg[1] << 16;
#endif
}
static int32_t kq(int pos, const int16_t *w, int i)
{
    const int16_t v = w[i];
    const uint32_t g = kq_key(i);
    for (int j = 0; j < 2; j++) if (kq_ok[pos][i][j] && kq_w[pos][i][j] == v && kq_g[pos][i][j] == g) return kq_v[pos][i][j];
    const int j = kq_n[pos][i];
    kq_n[pos][i] = (uint8_t)(j ^ 1);
    kq_w[pos][i][j] = v; kq_g[pos][i][j] = g; kq_ok[pos][i][j] = 1;
    return kq_v[pos][i][j] = op1_fx_param_q15(w, i);
}
static uint8_t slow_n[3];
static int16_t slow_w[3][3];                            /* words 5..7 when the guard stepped aside */
#ifdef BS_CPU
static uint32_t cpu_pk[3], cpu_mx[3];
static uint16_t cpu_cnt[3];
static int16_t cpu_key[3][7];                           /* words 0..3 and 5..7 the peak since is for */
#endif
/* the slots and Shift values of words 5..7, decoded only when they change: the decode is 14 libgcc divisions (about
 * 190 cycles each on the Blackfin, a 32-step loop), most of render's own time (exact: the same function, kept) */
typedef struct { int16_t w5, w6, w7; uint8_t ok, time; uint8_t op[4], rot[4]; int32_t fb, mix; uint32_t clk; } bs_dec;
static bs_dec dec[3];

static void fx_init(int pos)
{
    pos %= 3;
    uint32_t size = 0;
    int16_t *buf = (int16_t *)op1_fx_big(pos, &size);
    uint32_t n = 1u << 18;
    if (buf && size >= 2 * n) bs_init(&dl[pos], buf, n);
    else bs_init(&dl[pos], (int16_t *)op1_fx_scratch(pos), 1u << 16);   /* 128 KB of 172 KB */
    dec[pos].ok = 0;
    op1_fx_page[pos][BS_OPS_KNOB] = 0;                  /* the position's push flag: whatever the last FX left (Woof 0.22) */
    bs_st.ops[pos] = 0;
}


static void decode(bs_params *pp, const int32_t *q, const int16_t *w, int32_t beat, bs_dec *d)
{
    if (!d->ok || w[5] != d->w5 || w[6] != d->w6 || w[7] != d->w7) {
        bs_shift v;
        bs_ops o;
        bs_words_of(&o, &v, w);
        for (int k = 0; k < 4; k++) { d->op[k] = o.op[k]; d->rot[k] = o.rot[k]; }
        d->time = v.time;
        uint32_t f = v.fb * 31130u, mx = v.mix * 32767u;
        BS_U(f); BS_U(mx);
        d->fb = (int32_t)(f / (BS_NPCT - 1));  /* up to 95 % (100 % on the screen): it rings, never runs away */
        d->clk = bs_clk_tab[v.clk];
        d->mix = (int32_t)(mx / (BS_NPCT - 1));
        d->w5 = w[5]; d->w6 = w[6]; d->w7 = w[7]; d->ok = 1;
    }
    for (int k = 0; k < 4; k++) { pp->ops.op[k] = d->op[k]; pp->ops.rot[k] = d->rot[k]; }
    pp->ops.pat = bs_pattern_q(q);
    const int t = d->time;
    pp->len = t < BS_NSYNC ? (uint32_t)((beat * (int32_t)bs_time_val[t]) >> 12) : bs_time_val[t];
    pp->fb = d->fb; pp->clk = d->clk; pp->mix = d->mix;
}

static void render(int pos, int16_t *buf, const int16_t *p)
{
    const uint32_t c0 = bs_cycles();                    /* the whole call, as kennel times it */
    if (pos >= 3) pos -= 3;                              /* pos %= 3 without a libgcc call (kennel passes 0..2) */
    const uint32_t b = bs_st.blocks[pos];
    const int16_t *k = p;
    int16_t fw[8];
    int32_t q[4];
    for (int i = 0; i < 4; i++) q[i] = kq(pos, p, i);
    if (op1_fx_page[pos][BS_OPS_KNOB]) {                /* orange pushed (kennel flips the flag): take it and put the flag */
        op1_fx_page[pos][BS_OPS_KNOB] = 0;               /* back, so the next FX on this position never finds it set */
        bs_st.ops[pos] ^= 1;
    }
    const int away = b - bs_st.drawn[pos] > BS_AWAY;
    if (bs_st.hold[pos]) {
        int16_t *live = (int16_t *)op1_fx_knobs(pos);
        if (away) {                                      /* the page was left while the words were parked: */
            for (int i = 0; i < 8; i++) if (i != 4) live[i] = bs_st.fw[pos][i];   /* put the real ones back */
            bs_st.hold[pos] = 0;
        } else {                                         /* held: the real words, plus what an LFO adds to page 1 */
            for (int i = 0; i < 8; i++) fw[i] = bs_st.fw[pos][i];
            for (int i = 0; i < 4; i++) q[i] = kq(pos, fw, i) + q[i] - kq(pos, live, i);
            k = fw;
        }
    }
    if (away) {
        bs_st.ops[pos] = 0;                              /* leaving the page closes the Operators Page */
        if (bs_st.latch_pos == pos) bs_st.latch = 0;     /* and lets go of the latch */
    }
    op1_beat_t bt;
    op1_beat_clock(&bt);
    const int32_t beat = bt.len > 0 ? bt.len >> 14 : 22050;   /* 44.1 kHz samples a beat (120 BPM without a clock) */
    bs_params pp;
    decode(&pp, q, k, beat, &dec[pos]);
    if (bs_st.too_slow[pos] && (k[5] != slow_w[pos][0] || k[6] != slow_w[pos][1] || k[7] != slow_w[pos][2])) {
        bs_st.too_slow[pos] = 0; slow_n[pos] = 0;       /* the settings moved: try again */
    }
    if (!bs_st.too_slow[pos]) bs_render(&dl[pos], &pp, buf, OP1_FX_BLOCK);   /* (too slow: the sound as it came) */
    bs_st.c[pos] = dl[pos].c; bs_st.a[pos] = dl[pos].a; bs_st.frozen[pos] = dl[pos].frozen;
    bs_st.pat[pos] = pp.ops.pat;
    int32_t pk = 0;
    for (int i = 0; i < OP1_FX_BLOCK; i++) { const int32_t a = buf[i] < 0 ? -buf[i] : buf[i]; if (a > pk) pk = a; }
    volatile int16_t *m = op1_fx_meter(pos);           /* the level meter, as STUTTER feeds it */
    const int32_t mv = (*m * 0xfe00) >> 16;
    *m = (int16_t)(pk > mv ? pk : mv);
    bs_st.blocks[pos] = b + 1;
#ifdef BS_CPU
    bs_st.audio++;
#endif
    uint32_t c = bs_cycles() - c0;
    HOST_COST(c);
    if (c > BS_SLOW) {
        if (slow_n[pos] < BS_SLOW_N && ++slow_n[pos] == BS_SLOW_N) {
            bs_st.too_slow[pos] = 1; slow_w[pos][0] = k[5]; slow_w[pos][1] = k[6]; slow_w[pos][2] = k[7];
        }
    } else if (!bs_st.too_slow[pos]) slow_n[pos] = 0;
#ifdef BS_CPU
    {   /* the timing build: every block counts; a peak a 256 blocks (~0.4 s), and the peak since the settings moved */
        int moved = 0;
        for (int i = 0; i < 7; i++) { const int16_t x = k[i < 4 ? i : i + 1]; if (x != cpu_key[pos][i]) { cpu_key[pos][i] = x; moved = 1; } }
        if (moved) cpu_mx[pos] = 0;
        if (c > cpu_pk[pos]) cpu_pk[pos] = c;
        if (c > cpu_mx[pos]) cpu_mx[pos] = c;
        if (++cpu_cnt[pos] >= 256) { bs_st.cpu_now[pos] = (uint16_t)((cpu_pk[pos] + 999) / 1000); cpu_pk[pos] = 0; cpu_cnt[pos] = 0; }
        bs_st.cpu_max[pos] = (uint16_t)((cpu_mx[pos] + 999) / 1000);
    }
#endif
}

const op1_fx_t BS_FX_SYM = { fx_init, render, { OP1_FX_STEPS(16), OP1_FX_STEPS(16), OP1_FX_STEPS(16), OP1_PRESS_LATCH } };
