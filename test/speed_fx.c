/* Bitsy's render (bitsy.c: the words, hold, the decode) old against new on the host mock: random word sequences on
 * all three positions, words 5..7 moving now and then (one value at a time too), page 1 every block (an LFO), hold on
 * and off, the page left. Build against both sources (OLD: a copy of bitsy/ before the change) and diff:
 *   cc -std=gnu99 -O1 -DOP1_HOST -I mock -I $OLD -I $SDK speed_fx.c harness.c $OLD/bitsy.c $OLD/bs_dsp.c $OLD/bs_screen.c -o fx_old
 *   (the same with ../bitsy for fx_new), then ./fx_old > old.txt; ./fx_new > new.txt; cmp old.txt new.txt */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "op1_plugin.h"
#include "bs_fx.h"
extern int16_t host_words[3][8], host_meter[3];
extern int host_fx_pos;
extern uint32_t host_big_size;
static uint64_t h = 1469598103934665603ull;
static void mix8(uint64_t v) { for (int i = 0; i < 8; i++) { h ^= (v >> (8 * i)) & 255; h *= 1099511628211ull; } }
static uint32_t rs = 777;
static uint32_t rnd(void) { rs = rs * 1664525u + 1013904223u; return rs; }
static void rand_shift(int16_t *w)
{
    bs_ops o; bs_shift v;
    for (int k = 0; k < 4; k++) { o.op[k] = (uint8_t)(rnd() % 5); o.rot[k] = (uint8_t)(rnd() % 16); }
    if (rnd() % 5 == 0) { o.op[0] = BS_AND; o.op[1] = BS_OR; o.rot[1] = o.rot[0]; }
    v.time = (uint8_t)(rnd() % BS_NTIME); v.fb = (uint8_t)(rnd() % BS_NPCT); v.clk = (uint8_t)(rnd() % BS_NCLK); v.mix = (uint8_t)(rnd() % BS_NPCT);
    if (rnd() % 3 == 0) v.clk = BS_NCLK - 1;
    o.pat = 0;
    bs_put(w, &o, &v);
    if (rnd() % 17 == 0) w[5 + rnd() % 3] = (int16_t)rnd();            /* a word the screen would never write */
}
int main(int argc, char **argv)
{
    const int N = argc > 1 ? atoi(argv[1]) : 300;
    uint64_t total = 0;
    for (int run = 0; run < N; run++) {
        host_big_size = run % 5 == 4 ? 0 : 1u << 20;
        for (int p = 0; p < 3; p++) { for (int i = 0; i < 8; i++) host_words[p][i] = (int16_t)(rnd() & 0x7FFF); rand_shift(host_words[p]); FX_bitsy.init(p); }
        memset(&bs_st, 0, sizeof bs_st);
        h = 1469598103934665603ull;
        const int blocks = 200 + rnd() % 2000;
        for (int b = 0; b < blocks; b++) {
            const int pos = rnd() % 4 == 0 ? (int)(rnd() % 3) : 0;
            int16_t *w = host_words[pos];
            if (rnd() % 2) for (int i = 0; i < 4; i++) w[i] = (int16_t)((w[i] + (int)(rnd() % 2001) - 1000) & 0x7FFF);   /* page 1 moves */
            if (rnd() % 97 == 0) rand_shift(w);
            if (rnd() % 41 == 0) {                                      /* one Shift value or slot turned */
                bs_ops o; bs_shift v; bs_words_of(&o, &v, w);
                switch (rnd() % 4) {
                case 0: v.mix = (uint8_t)(rnd() % BS_NPCT); break;       /* word 7 alone */
                case 1: v.time = (uint8_t)(rnd() % BS_NTIME); break;
                case 2: v.clk = (uint8_t)(rnd() % BS_NCLK); break;
                default: { const int k = rnd() % 4; o.op[k] = (uint8_t)(rnd() % 5); o.rot[k] = (uint8_t)(rnd() % (o.op[k] == BS_MSK ? 8 : 16)); }
                }
                bs_put(w, &o, &v);
            }
            if (rnd() % 211 == 0) {                                     /* hold: the screen parks the words */
                bs_st.hold[pos] = !bs_st.hold[pos];
                for (int i = 0; i < 8; i++) bs_st.fw[pos][i] = w[i];
                if (rnd() % 2) rand_shift((int16_t *)bs_st.fw[pos]);
                bs_st.drawn[pos] = bs_st.blocks[pos];
            }
            if (rnd() % 5 == 0) bs_st.drawn[pos] = bs_st.blocks[pos];   /* a frame */
            int16_t buf[64];
            for (int i = 0; i < 64; i++) buf[i] = (int16_t)(rnd() >> 16);
            FX_bitsy.render(pos, buf, w);
            for (int i = 0; i < 64; i++) mix8((uint16_t)buf[i]);
            mix8(host_meter[pos] | (uint64_t)bs_st.c[pos] << 16 | (uint64_t)bs_st.a[pos] << 32 | (uint64_t)bs_st.pat[pos] << 48);
            mix8(bs_st.frozen[pos] | bs_st.hold[pos] << 8 | op1_fx_page[pos][3] << 16 | bs_st.latch << 24);
            for (int i = 0; i < 8; i++) mix8((uint16_t)w[i]);
        }
        printf("%d %016llx\n", run, (unsigned long long)h);
        total ^= h; total *= 1099511628211ull;
    }
    printf("total %016llx\n", (unsigned long long)total);
    return 0;
}
