/* writes one Bitsy frame as a list of lines and texts (bitsy_render.py draws it in the OP-1's font): the plugin's own
 * effect and screen code on the host mock, fed a plucked tone. argv[1] = the scene.
 *   cc -std=gnu99 -DOP1_HOST -I mock -I ../bitsy -I $SDK preview.c harness.c ../bitsy/bitsy.c ../bitsy/bs_dsp.c ../bitsy/bs_screen.c -o preview */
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
extern FILE *host_out;
int main(int argc, char **argv)
{
    const char *sc = argc > 1 ? argv[1] : "main";
    const int fr = argc > 2 ? atoi(argv[2]) : 0;          /* anim / slots: the frame (the README GIFs) */
    int16_t *w = host_words[0];
    const int16_t d[8] = { 1024, 1024, 1024, 1024, 0, 11944, 28443, 25998 };   /* plugin.json (0.7): pattern 0000, MIX 100 % */
    for (int i = 0; i < 8; i++) w[i] = d[i];
    if (strcmp(sc, "default")) { w[0] = 23552; w[1] = 5120; w[2] = 13312; w[3] = 19456; }   /* 1011 0010 0110 1001 */
    /* the manual's recipes (r-...): the pattern as nibbles 0..15, then the slots */
    static const struct { const char *n; uint8_t nib[4], op[4], rot[4]; } R[] = {
        { "r-example", { 0, 1, 0, 0 }, { BS_AND, BS_OR, BS_XOR, BS_MSK }, { 0, 3, 11, 5 } },
        { "r-back", { 15, 15, 15, 15 }, { BS_OFF, BS_OFF, BS_XOR, BS_OFF }, { 0, 3, 11, 5 } },
        { "r-roll", { 3, 15, 15, 15 }, { BS_AND, BS_OFF, BS_OFF, BS_OFF }, { 0, 3, 11, 5 } },
        { "r-two", { 12, 0, 0, 0 }, { BS_OFF, BS_XOR, BS_XOR, BS_OFF }, { 0, 4, 0, 5 } } };
    int rec = -1;
    for (int i = 0; i < 4; i++) if (!strcmp(sc, R[i].n)) rec = i;
    if (rec >= 0) for (int k = 0; k < 4; k++) w[k] = (int16_t)(R[rec].nib[k] * 2048 + 1024);
    bs_ops o; bs_shift v; bs_words_of(&o, &v, w);       /* the default: AND OR XOR MSK at 0 4 3 2 */
    if (rec >= 0) for (int k = 0; k < 4; k++) { o.op[k] = R[rec].op[k]; o.rot[k] = R[rec].rot[k]; }
    if (!strcmp(sc, "clean")) for (int k = 0; k < 4; k++) o.op[k] = BS_OFF;
    if (!strcmp(sc, "freeze")) { o.op[2] = o.op[3] = BS_OFF; o.rot[0] = o.rot[1] = 5; }
    if (!strcmp(sc, "twice")) { o.op[2] = BS_OR; o.rot[2] = 9; }
    if (!strcmp(sc, "offs")) { o.op[1] = o.op[3] = BS_OFF; }
    if (!strcmp(sc, "free")) v.time = BS_NSYNC + 26;
    if (!strcmp(sc, "lofi")) v.clk = 9;
    /* the README montage: CLOCK turned down a step every 2 frames (Shift held); Backwards, green turning up to 1111 */
    if (!strcmp(sc, "crush")) { const int c = BS_NCLK - 1 - fr / 2; v.clk = (uint8_t)(c < 6 ? 6 : c); }
    if (!strcmp(sc, "back")) {
        const int g = fr / 3 > 15 ? 15 : fr / 3;
        w[0] = w[2] = w[3] = 15 * 2048 + 1024; w[1] = (int16_t)(g * 2048 + 1024);
        o.op[0] = o.op[1] = o.op[3] = BS_OFF; o.op[2] = BS_XOR;
    }
    if (!strcmp(sc, "slots")) { static const uint8_t seq[6] = { BS_XOR, BS_OR, BS_AND, BS_OFF, BS_MSK, BS_XOR }; o.op[2] = seq[(fr / 6) % 6]; o.rot[2] = (uint8_t)(3 + 2 * ((fr / 6) % 6)); }
    bs_put(w, &o, &v);
    host_fx_pos = 0;
    FX_bitsy.init(0);
    SCREEN_bitsy.init(0);
    int at = 300;
    if (!strcmp(sc, "anim") || !strcmp(sc, "slots") || !strcmp(sc, "crush") || !strcmp(sc, "back")) at = 200 + fr * 5;   /* OUT moves on */
    for (int b = 0; b < at; b++) {
        int16_t buf[64];
        for (int i = 0; i < 64; i++) { int n = b * 64 + i; buf[i] = (int16_t)(((n * 37) % 400 - 200) * 40 * (1 + (n % 11025 < 3000))); }
        int16_t pm[8]; for (int i = 0; i < 8; i++) pm[i] = host_words[0][i];
        if (!strcmp(sc, "lfo")) { pm[0] = (int16_t)(pm[0] - 3 * 2048); pm[2] = (int16_t)(pm[2] + 5 * 2048); }   /* an LFO on blue, white */
        if (!strcmp(sc, "anim")) {                       /* two LFOs, on blue and white, as the frames go by */
            const double t = (b - 200 + fr * 0.0) / 5.0 + fr;
            pm[0] = (int16_t)(pm[0] + 2048 * (int)lround(4 * sin(t * 0.21)));
            pm[2] = (int16_t)(pm[2] + 2048 * (int)lround(5 * sin(t * 0.13 + 1)));
            for (int k = 0; k < 3; k += 2) pm[k] = pm[k] < 0 ? 0 : pm[k] > 32767 ? 32767 : pm[k];
        }
        FX_bitsy.render(0, buf, pm);
        if (b % 16 == 0) {
            if (!strcmp(sc, "latched") && b == 64) host_shift_held = 1;
            if (!strcmp(sc, "latched") && b == 112) host_shift_held = 0;
            if ((!strcmp(sc, "shift") || !strcmp(sc, "ops-shift") || !strcmp(sc, "r-two") || !strcmp(sc, "free") || !strcmp(sc, "lofi") || !strcmp(sc, "crush")) && b > at - 100) host_shift_held = 1;
            if ((!strcmp(sc, "ops") || !strcmp(sc, "slots") || !strcmp(sc, "ops-shift") || !strcmp(sc, "twice") || !strcmp(sc, "offs") || !strcmp(sc, "freeze") || !strcmp(sc, "clean") || !strcmp(sc, "r-back") || !strcmp(sc, "r-two")) && b == 32) op1_fx_page[0][3] = 1;
            SCREEN_bitsy.update(0, 16);
        }
    }
    if (!strcmp(sc, "off")) for (int f = 0; f < 5; f++) SCREEN_bitsy.update(0, 16);
    host_out = stdout;
    printf("FRAME\n");
    SCREEN_bitsy.update(0, 16);
    return 0;
}
