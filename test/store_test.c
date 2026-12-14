/* Framebuffer stores a frame (0.10's audit; KNOWLEDGE "Screen drawing": ~105-112 cycles a store on the OP-1).
 * For each scene: the frames the core would draw (the frame hash moved), and on those, on average, the kept pixels put
 * back (16-bit stores, and as 32-bit stores where two share a word), the stand-in raster's pixel writes (OUT's dots and,
 * on full frames, the rest), the lit pixels on the page, and the drawing calls.
 *   cc -std=gnu99 -O1 -DOP1_HOST -I mock -I ../bitsy -I $SDK store_test.c harness.c ../bitsy/bitsy.c ../bitsy/bs_dsp.c ../bitsy/bs_screen.c -lm -o store_test
 * Scenes: main ops shift off */
#include <stdio.h>
#include <string.h>
#include "op1_plugin.h"
#include "bs_fx.h"
extern const op1_screen_t SCREEN_bitsy;
extern uint8_t host_shift_held;
extern int16_t host_words[3][8];
extern int host_fx_pos;
extern long host_nlines, host_ntexts, host_px_stores, host_put_px, host_put_pairs;
extern uint16_t *host_rast_pix;
extern void host_pixels(int on), host_pixels_clear(void);
extern int host_raster_record;
int host_heavy;                                          /* the frame governor on: scenes ending in -heavy */
extern uint32_t host_frame_hash(void);

static void scene(const char *sc)
{
    int16_t *w = host_words[0];
    const int16_t d[8] = { 23552, 5120, 13312, 19456, 0, 11944, 28443, 25998 };
    for (int i = 0; i < 8; i++) w[i] = d[i];
    host_fx_pos = 0; host_shift_held = 0; host_raster_record = 0; host_heavy = strstr(sc, "heavy") != 0;
    memset((void *)op1_fx_page, 0, sizeof op1_fx_page);
    FX_bitsy.init(0); SCREEN_bitsy.init(0);
    long put = 0, pairs = 0, rast = 0, calls = 0, lit = 0, full = 0; int drawn = 0, nf = 300;
    uint32_t last = 0;
    for (int f = 0; f < nf; f++) {
        const int stopped = !strncmp(sc, "off", 3) && f >= 20;
        for (int b = 0; b < 23 && !stopped; b++) {
            int16_t buf[64]; for (int i = 0; i < 64; i++) buf[i] = (int16_t)((i * 997 + f * 31) % 8000 - 4000);
            FX_bitsy.render(0, buf, w);
        }
        if (!strncmp(sc, "ops", 3) && f == 2) op1_fx_page[0][3] ^= 1;
        if (!strncmp(sc, "shift", 5)) host_shift_held = 1;
        host_pixels(1); host_pixels_clear();
        const long p0 = host_put_px, q0 = host_put_pairs, r0 = host_px_stores, c0 = host_nlines + host_ntexts;
        SCREEN_bitsy.update(0, 33);
        uint32_t h = 0x811C9DC5u; int n = 0;
        for (int i = 0; i < 400 * 256; i++) { h = (h ^ host_rast_pix[i]) * 0x01000193u; n += host_rast_pix[i] != 0; }
        if (f < 40 || h == last) { last = h; continue; }    /* settle first; an unchanged frame: the core skips it */
        last = h; drawn++;
        put += host_put_px - p0; pairs += host_put_pairs - q0; rast += host_px_stores - r0; calls += host_nlines + host_ntexts - c0; lit += n;
        if (host_put_px == p0) full++;
    }
    const int D = drawn ? drawn : 1;
    printf("%-11s drawn %3d of %d frames (%d full): put %5ld px = %5ld 32-bit stores, raster %5ld px, lit %5ld, calls %3ld\n",
           sc, drawn, nf - 40, full, put / D, pairs / D, rast / D, lit / D, calls / D);
}
int main(void) { scene("main"); scene("ops"); scene("shift"); scene("off"); scene("main-heavy"); scene("ops-heavy"); scene("shift-heavy"); host_heavy = 0; return 0; }
