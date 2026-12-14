/* Bitsy's screen frame by frame on the stand-in raster (harness.c), for a drawing change that must not change a pixel
 * (0.9: the still part kept): each frame's pixel hash, lines and texts, over a scripted run of the effect. Build it
 * against both sources and diff (OLD: a copy of bitsy/ before the change), and run the new one with the still part
 * off too (argv[2] = 1):
 *   cc -std=gnu99 -O1 -DOP1_HOST -I mock -I $OLD -I $SDK still_test.c harness.c $OLD/bitsy.c $OLD/bs_dsp.c $OLD/bs_screen.c -lm -o st_old
 *   ./st_old <run> > old.txt; ./st_new <run> > new.txt; ./st_new <run> 1 > off.txt; cmp old.txt new.txt; cmp old.txt off.txt
 * Runs: idle lfo turns ops latch off panel record all. Frames marked R are record frames (thrown away; not compared).
 * The last line: the drawing calls a frame, most and on average (not compared). */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "op1_plugin.h"
#include "bs_fx.h"
extern const op1_screen_t SCREEN_bitsy;
extern uint8_t host_shift_held;
extern int16_t host_words[3][8];
extern int host_fx_pos;
extern long host_nlines, host_ntexts;
extern uint16_t *host_rast_pix;
extern void host_pixels(int on), host_pixels_clear(void);
__attribute__((weak)) int host_still_off;               /* (defined here for the old build, which has none) */
__attribute__((weak)) int host_still_puts, host_still_keeps, host_still_max;
extern int32_t host_screen_scale;
extern int host_raster_record;

static void run(const char *sc)
{
    int16_t *w = host_words[0];
    const int16_t d[8] = { 23552, 5120, 13312, 19456, 0, 11944, 28443, 25998 };   /* 1011 0010 0110 1001, the defaults */
    for (int i = 0; i < 8; i++) w[i] = d[i];
    if (!strcmp(sc, "panel")) host_screen_scale = 0x4B3;
    host_fx_pos = 0; host_shift_held = 0; host_raster_record = 0;
    memset((void *)op1_fx_page, 0, sizeof op1_fx_page);
    FX_bitsy.init(0);
    SCREEN_bitsy.init(0);
    long most = 0, sum = 0; int nf = 0;
    const int frames = 420;
    uint32_t n = 0;
    for (int f = 0; f < frames; f++) {
        const int stopped = !strcmp(sc, "off") && f >= 150 && f < 200;   /* no blocks: the effect switched off */
        if (!strcmp(sc, "ops") && (f == 40 || f == 300)) op1_fx_page[0][3] ^= 1;   /* a push (kennel flips the flag), before the blocks: Bitsy takes it in render (0.9) */
        for (int b = 0; b < 23 && !stopped; b++) {        /* ~689 blocks a second, ~30 frames */
            int16_t buf[64];
            for (int i = 0; i < 64; i++, n++) buf[i] = (int16_t)(((n * 37) % 400 - 200) * 40 * (1 + (n % 11025 < 3000)));
            int16_t pm[8]; for (int i = 0; i < 8; i++) pm[i] = host_words[0][i];
            if (!strcmp(sc, "lfo")) {                     /* two LFOs, on blue and white */
                pm[0] = (int16_t)(pm[0] + 2048 * (int)lround(4 * sin(f * 0.21)));
                pm[2] = (int16_t)(pm[2] + 2048 * (int)lround(5 * sin(f * 0.13 + 1)));
                for (int k = 0; k < 3; k += 2) pm[k] = pm[k] < 0 ? 0 : pm[k] > 32767 ? 32767 : pm[k];
            }
            FX_bitsy.render(0, buf, pm);
        }
        /* the script: knob turns (a step of a stepped knob), the Operators Page, Shift taps and holds */
        if (!strcmp(sc, "turns") && f % 37 == 20) { const int k = (f / 37) % 4; w[k] = (int16_t)((w[k] + 2048) % 32768); }
        if (!strcmp(sc, "ops")) {
            if (f > 40 && f < 300 && f % 29 == 10) { const int k = (f / 29) % 4; w[k] = (int16_t)(w[k] + ((f / 29) & 1 ? 2048 : -2048)); }
            if (f >= 150 && f < 200) host_shift_held = 1;
            if (f == 200) host_shift_held = 0;
        }
        if (!strcmp(sc, "latch")) {
            host_shift_held = (f >= 30 && f < 32) || (f >= 260 && f < 262);   /* two taps: latched, then not */
            if (f > 40 && f < 250 && f % 31 == 5) { const int k = (f / 31) % 4; w[k] = (int16_t)(w[k] + 2048); }
            if (f >= 300 && f < 340) host_shift_held = 1;                   /* held */
        }
        host_raster_record = !strcmp(sc, "record") && f % 7 == 3;
        host_pixels(1); host_pixels_clear();
        const long l0 = host_nlines, t0 = host_ntexts;
        SCREEN_bitsy.update(0, 33);
        const long calls = host_nlines - l0 + host_ntexts - t0;
        uint32_t h = 0x811C9DC5u;
        for (int i = 0; i < 400 * 256; i++) h = (h ^ host_rast_pix[i]) * 0x01000193u;
        if (host_raster_record) printf("%3d R\n", f);
        else printf("%3d %08x\n", f, h);
        fprintf(stderr, "%s %3d calls %ld\n", sc, f, calls);
        if (calls > most) most = calls;
        sum += calls; nf++;
    }
    fprintf(stderr, "%s: most %ld calls a frame, average %.1f; kept %d times, put %d frames, %d words at most\n", sc, most,
            (double)sum / nf, host_still_keeps, host_still_puts, host_still_max);
}
int main(int argc, char **argv)
{
    host_still_off = argc > 2 && atoi(argv[2]);
    run(argc > 1 ? argv[1] : "idle");
    return 0;
}
