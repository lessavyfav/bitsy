/* Bitsy's delay, old against new (a speed change must not change a sample): one checksum per configuration over a
 * sweep of every setting the plugin can send (and some it can't), rendered in blocks with the settings changing between
 * blocks. Build it against both sources and diff the outputs (OLD: a copy of bitsy/ before the change):
 *   cc -std=gnu99 -O2 -I$OLD speed_dsp.c $OLD/bs_dsp.c -o sum_old && ./sum_old > old.txt
 *   cc -std=gnu99 -O2 -I../bitsy speed_dsp.c ../bitsy/bs_dsp.c -o sum_new && ./sum_new > new.txt && cmp old.txt new.txt */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "bs_dsp.h"
#include "bs_tables.h"
static uint64_t h = 1469598103934665603ull;
static void mix8(uint64_t v) { for (int i = 0; i < 8; i++) { h ^= (v >> (8 * i)) & 255; h *= 1099511628211ull; } }
static uint32_t rs = 12345;
static uint32_t rnd(void) { rs = rs * 1664525u + 1013904223u; return rs; }
static int16_t ring[1 << 18];
static int16_t sig(int kind, uint32_t t)
{
    switch (kind) {
    case 0: return (int16_t)(rnd() >> 16);                            /* full-scale noise */
    case 1: return (int16_t)((t * 1237u) & 0x8000 ? 32767 : -32768);   /* square at the rails: saturation */
    case 2: return 0;
    case 3: return (int16_t)(((t * 977u) & 0xFFFF) - 32768);         /* saw */
    default: return (int16_t)((rnd() >> 20) - 2048);                  /* quiet noise */
    }
}
static void rand_params(bs_params *p, uint32_t size)
{
    const uint32_t mx = size / 2 - 1;
    switch (rnd() % 6) {
    case 0: p->len = (uint32_t)((22050 * (int32_t)bs_time_val[rnd() % BS_NSYNC]) >> 12); break;
    case 1: p->len = bs_time_val[BS_NSYNC + rnd() % (BS_NTIME - BS_NSYNC)]; break;
    case 2: p->len = rnd() % 4 ? 2 + rnd() % 64 : 0; break;
    case 3: p->len = mx - 2 + rnd() % 5; break;
    case 4: p->len = 32760 + rnd() % 16; break;   /* around big's edge */
    default: p->len = rnd() % (1u << 20); break;
    }
    if (rnd() % 3 == 0) p->len = (uint32_t)(((int32_t)(rnd() % 40000 + 5000) * (int32_t)bs_time_val[rnd() % BS_NSYNC]) >> 12);
    const int kf = rnd() % 4;
    p->fb = kf == 0 ? (int32_t)(rnd() % 21) * 31130 / 20 : kf == 1 ? 32767 : kf == 2 ? 0 : (int32_t)(rnd() % 32768);
    const int km = rnd() % 5;
    p->mix = km == 0 ? (int32_t)(rnd() % 21) * 32767 / 20 : km == 1 ? 32767 : km == 2 ? 0 : km == 3 ? 32766 : (int32_t)(rnd() % 32768);
    p->clk = rnd() % 3 ? bs_clk_tab[rnd() % BS_NCLK] : 65536;
    const uint16_t pats[] = { 0x0000, 0xFFFF, 0xB269, 0x9A3C, 0x0F0F, 0x8001, 0x1234 };
    p->ops.pat = rnd() % 2 ? pats[rnd() % 7] : (uint16_t)rnd();
    for (int k = 0; k < 4; k++) {
        const int r = rnd() % 8;
        p->ops.op[k] = (uint8_t)(r < 5 ? r : (rnd() % 5));
        p->ops.rot[k] = (uint8_t)(p->ops.op[k] == BS_MSK ? rnd() % 8 : rnd() % 16);
    }
    if (rnd() % 6 == 0) { p->ops.op[0] = BS_AND; p->ops.op[1] = BS_OR; p->ops.rot[1] = p->ops.rot[0]; }   /* a freeze */
}
int main(int argc, char **argv)
{
    const int N = argc > 1 ? atoi(argv[1]) : 3000;
    uint64_t total = 1469598103934665603ull;
    int16_t x[64];
    for (int cfg = 0; cfg < N; cfg++) {
        const uint32_t size = cfg % 4 == 3 ? 1u << 16 : 1u << 18;
        bs_state s;
        for (uint32_t i = 0; i < (1u << 18); i++) ring[i] = (int16_t)(rnd() >> 16);   /* op1_fx_big is not cleared */
        bs_init(&s, ring, size);
        bs_params p;
        rand_params(&p, size);
        const int kind = rnd() % 5;
        const int blocks = cfg % 50 == 0 ? 6000 : 40 + rnd() % 200;   /* some long enough to fill the ring */
        uint32_t t = 0;
        h = 1469598103934665603ull;
        for (int b = 0; b < blocks; b++) {
            if (rnd() % 23 == 0) rand_params(&p, size);                    /* settings move between blocks */
            else if (rnd() % 11 == 0) { p.ops.pat = (uint16_t)rnd(); }       /* an LFO on the pattern */
            const int n = cfg % 7 == 6 ? 1 + rnd() % 64 : 64;
            for (int i = 0; i < n; i++) x[i] = sig(kind, t++);
            bs_render(&s, &p, x, n);
            for (int i = 0; i < n; i++) mix8((uint16_t)x[i]);
            mix8(s.c | (uint64_t)s.a << 16 | (uint64_t)s.frozen << 32 | (uint64_t)(uint16_t)s.wet << 40);
        }
        mix8(s.w); mix8(s.fill); mix8(s.ph); mix8(s.tick); mix8(s.fw); mix8(s.fpos);
        if (cfg % 10 == 0) for (uint32_t i = 0; i < size; i++) mix8((uint16_t)ring[i]);
        printf("%d %016llx\n", cfg, (unsigned long long)h);
        total ^= h; total *= 1099511628211ull;
    }
    printf("total %016llx\n", (unsigned long long)total);
    return 0;
}
