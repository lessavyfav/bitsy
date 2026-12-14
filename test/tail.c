/* the delay's tail on silence (0.10 audit): does it reach 0? (cc -O2 -I../bitsy tail.c ../bitsy/bs_dsp.c) */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "bs_dsp.h"
static int16_t ring[1 << 18];
int main(void)
{
    bs_state s; bs_init(&s, ring, 1u << 18);
    bs_params p; memset(&p, 0, sizeof p);
    p.len = 11025; p.fb = 31130 * 6 / 20; p.clk = 65536; p.mix = 16384;
    for (int k = 0; k < 4; k++) { p.ops.op[k] = BS_OFF; }
    p.ops.pat = 0xB269; for (int k = 0; k < 4; k++) p.ops.op[k] = (uint8_t)(1 + k % 4);
    int16_t x[64]; long blk = 0;
    for (int b = 0; b < 200; b++, blk++) { for (int i = 0; i < 64; i++) x[i] = (int16_t)(rand() % 16000 - 8000); bs_render(&s, &p, x, 64); }
    for (int sec = 1; sec <= 20; sec++) {
        long nz = 0; int mn = 0, mx = 0;
        for (int b = 0; b < 689; b++) { memset(x, 0, sizeof x); bs_render(&s, &p, x, 64);
            for (int i = 0; i < 64; i++) { nz += x[i] != 0; if (x[i] < mn) mn = x[i]; if (x[i] > mx) mx = x[i]; } }
        if (sec == 1 || sec == 5 || sec == 20) printf("silence %2d s: %ld non-zero samples in the last second, out %d..%d\n", sec, nz, mn, mx);
    }
    return 0;
}
