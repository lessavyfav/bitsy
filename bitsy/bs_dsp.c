/* Bitsy: the delay (see bs_dsp.h). A ring is written at CLOCK's rate, 12 bits a sample. A counter runs through each
 * TIME as 16 bits (bit 15 flips every half TIME, bit 0 every 65536th): the operators bend it, and the read head sits
 * that far from the clean delay, scaled to TIME. A bent address below the counter reads further back (repeats), one
 * above it nearer (skips ahead); the read is always between one and two TIMEs back, so the ring holds 2 x TIME.
 *   read = write - L + (addr - counter) x L / 65536
 * No interpolation and no filter on the way in or out: CLOCK aliases, as a sampler run slow does.
 * Copyright (C) 2026 the Bitsy authors. GPL-3.0-or-later with the OP-1 firmware permission. */
#include "bs_dsp.h"

/* the slots as constants for a block: what each ANDs, ORs or XORs with, or MSK's mask */
typedef struct { uint8_t op[4]; uint16_t m[4]; } bs_plan;
static void plan_of(bs_plan *pl, const bs_ops *o)
{
    for (int k = 0; k < 4; k++) {
        pl->op[k] = o->op[k];
        pl->m[k] = o->op[k] == BS_MSK ? bs_mask16(o->pat, o->rot[k]) : bs_rot16(o->pat, o->rot[k]);
    }
}
static inline uint16_t addr_of(uint16_t c, const bs_plan *pl)
{
    uint16_t a = c;
    for (int k = 0; k < 4; k++) {
        const uint16_t m = pl->m[k];
        switch (pl->op[k]) {
        case BS_AND: a &= m; break;
        case BS_OR: a |= m; break;
        case BS_XOR: a ^= m; break;
        case BS_MSK: a = (uint16_t)((a & m) | (c & ~m)); break;
        default: break;
        }
    }
    return a;
}
uint16_t bs_addr(uint16_t c, const bs_ops *o) { bs_plan pl; plan_of(&pl, o); return addr_of(c, &pl); }

void bs_init(bs_state *s, int16_t *buf, uint32_t size)
{
    s->buf = buf; s->mask = size - 1; s->fill = 0; s->w = 0; s->ph = 0; s->tick = 0;
    s->fw = 0; s->fpos = 0; s->wet = 0; s->frozen = 0; s->c = 0; s->a = 0;
}

uint32_t bs_len_at(const bs_state *s, const bs_params *p)
{
    uint32_t L = p->clk >= 65536 ? p->len : (p->len * (p->clk >> 8)) >> 8;   /* len x clk / 65536 (len < 2^20) */
    const uint32_t mx = (s->mask + 1) / 2 - 1;
    return L < 2 ? 2 : L > mx ? mx : L;
}

static inline int16_t sat(int32_t v) { return (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v); }

void bs_render(bs_state *s, const bs_params *p, int16_t *x, int n)
{
    const uint32_t L = bs_len_at(s, p), inc = 0xFFFFFFFFu / L, size = s->mask + 1;
    const int big = L >= 32768;                          /* (addr - counter) x L in 32 bits: L / 8 when it's long */
    const int32_t Lm = big ? (int32_t)(L >> 3) : (int32_t)L;
    bs_plan pl;
    plan_of(&pl, &p->ops);                               /* once a block: the slots' constants (0.3: was per sample) */
    const int pin = addr_of(0, &pl) == addr_of(0xFFFF, &pl);
    const int32_t mix = p->mix >= 32767 ? 32768 : p->mix;   /* full: the wet alone */
    int16_t *const buf = s->buf;
    for (int i = 0; i < n; i++) {
        const int16_t in = x[i];
        s->tick += p->clk;
        if (s->tick >= 65536) {
            s->tick -= 65536;
            const uint16_t c = (uint16_t)(s->ph >> 16);
            if (pin) {                                   /* the freeze: loop the last TIME, record nothing */
                if (!s->frozen) { s->frozen = 1; s->fw = s->w; s->fpos = 0; }
                if (s->fpos >= L) s->fpos = 0;
                const uint32_t rd = s->fw - L + s->fpos++;
                s->wet = L <= s->fill ? buf[rd & s->mask] : 0;
                s->a = c;
            } else {
                s->frozen = 0;
                const uint16_t a = addr_of(c, &pl);
                const int32_t d = (int32_t)a - (int32_t)c;
                const int32_t off = big ? (d * Lm) >> 13 : (d * Lm) >> 16;
                const uint32_t rd = s->w - L + (uint32_t)off, back = s->w - rd;
                s->wet = back <= s->fill ? buf[rd & s->mask] : 0;
                const int16_t v = sat(in + ((s->wet * p->fb) >> 15));
                buf[s->w & s->mask] = (int16_t)(v & ~15);   /* 12 bits */
                s->w++;
                if (s->fill < size) s->fill++;
                s->a = a;
            }
            s->c = c;
            s->ph += inc;
        }
        x[i] = sat(in + (((s->wet - in) * mix) >> 15));
    }
}
