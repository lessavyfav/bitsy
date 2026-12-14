/* Bitsy's effect and screen on the host mock (0.3): the pattern on page 1, the delay's settings and the four slots in
 * words 5..7, Shift + turn read by Bitsy, orange a value a detent, the Operators Page, the latch, leaving the page,
 * an LFO's moves heard while held.
 *   SDK=<hundekraft-source>/ext/kennel/synth_sdk
 *   cc -std=gnu99 -DOP1_HOST -fsanitize=address,undefined -I mock -I ../bitsy -I $SDK fx_test.c harness.c ../bitsy/bitsy.c ../bitsy/bs_dsp.c ../bitsy/bs_screen.c -o fx_test && ./fx_test */
#include <stdio.h>
#include <string.h>
#include "op1_plugin.h"
#include "bs_fx.h"
extern const op1_screen_t SCREEN_bitsy;
extern uint8_t host_shift_held;
extern int16_t host_words[3][8];
extern int host_fx_pos;
extern uint32_t host_big_size;

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int16_t *W = host_words[0];
static const int16_t REAL[8] = { 1024, 1024, 1024, 1024, 0, 11944, 28443, 25998 };   /* plugin.json (0.7: MIX 100 %) */
/* the tests below start from 0.4's defaults (a pattern with bits in it): 1011 0010 0110 1001, AND OR XOR MSK at
 * 0 4 3 2, 1/8, 40 %, full CLOCK, 50 % */
static const int16_t DEF[8] = { 23552, 5120, 13312, 19456, 0, 30448, 7927, 13605 };
static void defaults(void) { for (int i = 0; i < 8; i++) W[i] = DEF[i]; }
static void blocks(int n) { int16_t b[64]; for (int i = 0; i < n; i++) { memset(b, 0, sizeof b); FX_bitsy.render(0, b, W); } }
static void frame(void) { blocks(16); SCREEN_bitsy.update(0, 16); }
static const int16_t *truth(void) { static int16_t t[8]; for (int i = 0; i < 8; i++) t[i] = bs_st.hold[0] ? bs_st.fw[0][i] : W[i]; return t; }
static bs_ops ops_now(void) { bs_ops o; bs_shift v; bs_words_of(&o, &v, truth()); return o; }
static bs_shift sv_now(void) { bs_ops o; bs_shift v; bs_words_of(&o, &v, truth()); return v; }
static uint16_t pat_now(void) { const int16_t *t = truth(); int32_t q[4]; for (int i = 0; i < 4; i++) q[i] = t[i]; return bs_pattern_q(q); }
static void turn(int k, int detents)                    /* a page-1 knob, as R246 moves the word */
{
    if (k < 3) { int s = bs_step(W[k], 16) + detents; s = s < 0 ? 0 : s > 15 ? 15 : s; W[k] = bs_step_word(s, 16); return; }
    int v = W[3] + 656 * detents; W[3] = (int16_t)(v < 0 ? 0 : v > 32767 ? 32767 : v);
}

int main(void)
{
    /* the words round trip */
    {   bs_ops o = { 0, { BS_MSK, BS_XOR, BS_OFF, BS_AND }, { 7, 14, 9, 15 } }, r;
        bs_shift v = { BS_NTIME - 1, BS_NPCT - 1, BS_NCLK - 1, BS_NPCT - 1 }, u;
        int16_t w[8] = { 0 };
        bs_put(w, &o, &v); bs_words_of(&r, &u, w);
        CHECK(!memcmp(o.op, r.op, 4) && !memcmp(o.rot, r.rot, 4), "slots round trip (an OFF slot keeps its rotation)");
        CHECK(!memcmp(&v, &u, sizeof v), "Shift values round trip at their tops");
        CHECK(w[5] >= 0 && w[6] >= 0 && w[7] >= 0, "no negative word (R246 asserts on word 7)"); }
    host_fx_pos = 0;
    for (int i = 0; i < 8; i++) W[i] = REAL[i];
    FX_bitsy.init(0); SCREEN_bitsy.init(0);
    frame();
    bs_ops o = ops_now(); bs_shift v = sv_now();
    CHECK(pat_now() == 0, "0.5 default pattern 0000 0000 0000 0000 (%04x)", pat_now());
    CHECK(o.op[0] == BS_AND && o.op[1] == BS_OR && o.op[2] == BS_XOR && o.op[3] == BS_MSK, "0.5: each knob its own operator");
    CHECK(o.rot[0] == 0 && o.rot[1] == 3 && o.rot[2] == 11 && o.rot[3] == 5, "0.6 rotations 0 3 11 5 (Tim)");
    CHECK(v.time == 4 && !strcmp(bs_time_name[v.time], "1/16") && v.fb == 10 && v.clk == BS_NCLK - 1 && v.mix == BS_NPCT - 1, "0.7: 1/16, 50 %%, 44k, MIX 100 %% (Tim)");
    {   o.pat = 0; for (unsigned c = 0; c < 65536; c += 97) if (bs_addr((uint16_t)c, &o) != c) { CHECK(0, "the default is a clean delay"); break; } }
    defaults(); frame();
    o = ops_now(); v = sv_now();
    CHECK(pat_now() == 0xB269, "default pattern 1011 0010 0110 1001 (%04x)", pat_now());
    CHECK(o.op[0] == BS_AND && o.op[1] == BS_OR && o.op[2] == BS_XOR && o.op[3] == BS_MSK, "each knob its own operator");
    CHECK(o.rot[0] == 0 && o.rot[1] == 4 && o.rot[2] == 3 && o.rot[3] == 2, "default rotations 0 4 3 2");
    CHECK(v.time == 6 && v.fb == 8 && v.clk == BS_NCLK - 1 && v.mix == 10, "defaults 1/8, 40 %%, full CLOCK, 50 %%");
    CHECK(bs_st.pat[0] == 0xB269, "render plays the page-1 pattern");

    /* page 1: orange a value a detent; the others step */
    turn(3, 1); frame();
    CHECK((pat_now() & 15) == 10, "orange one detent right: nibble 00 9 -> 10 (%d)", pat_now() & 15);
    turn(3, -1); frame(); turn(3, -1); frame();
    CHECK((pat_now() & 15) == 8, "two left: 8 (%d)", pat_now() & 15);
    turn(0, 1); frame();
    CHECK(pat_now() >> 12 == 12, "blue one right: nibble 11 -> 12");
    defaults(); frame(); frame();

    /* an echo through the FX: a clean delay at TIME (all slots OFF, MIX full, a free TIME) */
    {   bs_ops c = ops_now(); bs_shift s = sv_now();
        for (int k = 0; k < 4; k++) c.op[k] = BS_OFF;
        s.mix = BS_NPCT - 1; s.time = BS_NSYNC + 19; bs_put(W, &c, &s);
        FX_bitsy.init(0);
        static int16_t x[64 * 400]; memset(x, 0, sizeof x); x[0] = x[1] = 16000;
        for (int b = 0; b < 400; b++) FX_bitsy.render(0, x + b * 64, W);
        int e = -1; for (int i = 2; i < 64 * 400; i++) if (x[i]) { e = i; break; }
        CHECK(e == (int)bs_time_val[BS_NSYNC + 19], "a free TIME echoes at its length: %d", e);
        defaults(); frame(); }

    /* Shift held: turns step TIME FEEDBACK CLOCK MIX, the pattern stays */
    host_shift_held = 1; frame();
    CHECK(bs_st.hold[0], "Shift held: held");
    turn(0, 2); frame();                                 /* TIME 1/8 -> 1/4 (two steps: 1/4t, 1/4) */
    turn(1, 2); frame();                                 /* FEEDBACK 40 -> 50 % */
    turn(2, -1); frame();                                /* CLOCK one down */
    turn(3, 1); frame();                                 /* MIX 50 -> 55 % (orange at the park) */
    host_shift_held = 0; frame();
    v = sv_now();
    CHECK(!bs_st.hold[0] && !bs_st.latch, "Shift let go after turns: no latch, no hold");
    CHECK(v.time == 8 && v.fb == 10 && v.clk == BS_NCLK - 2 && v.mix == 11, "Shift + turn steps the delay (%d %d %d %d)", v.time, v.fb, v.clk, v.mix);
    CHECK(W[0] == DEF[0] && W[1] == DEF[1] && W[2] == DEF[2] && W[3] == DEF[3], "the pattern's knobs back as they were");
    CHECK(!strcmp(bs_time_name[v.time], "1/4"), "TIME reads 1/4");

    /* the Operators Page */
    defaults(); frame();
    op1_fx_page[0][3] ^= 1; frame();
    CHECK(bs_st.hold[0], "the Operators Page holds");
    turn(2, -1); frame();                                /* white left: XOR -> OR (OR twice) */
    CHECK(ops_now().op[2] == BS_OR, "white left: OR (%d)", ops_now().op[2]);
    turn(1, -5); frame();
    CHECK(ops_now().op[1] == BS_OFF, "green to the left end: OFF");
    turn(3, 3); frame();
    CHECK(ops_now().op[3] == BS_MSK, "orange stops at MSK");
    host_shift_held = 1; frame();
    turn(2, 1); frame();                                 /* Shift + white: rotation 3 -> 4 */
    turn(0, -2); frame();                                /* Shift + blue two left: 0 -> 14 */
    turn(3, -3); frame();                                /* Shift + orange: MSK 2 -> 7 (round in 0..7) */
    host_shift_held = 0; frame();
    o = ops_now();
    CHECK(o.rot[2] == 4 && o.rot[0] == 14 && o.rot[3] == 7, "Shift + turn rotates, round (%d %d %d)", o.rot[2], o.rot[0], o.rot[3]);
    CHECK(pat_now() == 0xB269 && sv_now().time == 6, "pattern and TIME untouched on the Operators Page");
    CHECK(!bs_st.latch && bs_st.hold[0], "a Shift that turned isn't a tap; still on the page");
    op1_fx_page[0][3] ^= 1; frame();
    CHECK(!bs_st.hold[0] && W[0] == DEF[0] && W[3] == DEF[3], "closing the page: the knobs back");
    o = ops_now();
    CHECK(o.op[1] == BS_OFF && o.op[2] == BS_OR && o.rot[0] == 14, "the slots saved in words 5..7");

    /* the Shift latch: a tap, then turns step the delay */
    defaults(); frame(); frame();
    host_shift_held = 1; frame(); host_shift_held = 0; frame();
    CHECK(bs_st.latch && bs_st.hold[0], "a tap latches, held");
    turn(1, 4); frame();
    CHECK(sv_now().fb == 12, "latched: FEEDBACK 40 -> 60 %% (%d)", sv_now().fb);
    host_shift_held = 1; frame(); host_shift_held = 0; frame();
    CHECK(!bs_st.latch && !bs_st.hold[0] && sv_now().fb == 12 && W[1] == DEF[1], "another tap lets go, kept");

    /* an LFO on a page-1 knob is heard while held: the params render gets differ from the live words */
    defaults(); frame();
    op1_fx_page[0][3] ^= 1; frame();
    {   int16_t p[8]; for (int i = 0; i < 8; i++) p[i] = W[i];
        p[0] = (int16_t)(p[0] + 2048);                   /* +1 step on blue from an LFO */
        int16_t b[64]; memset(b, 0, sizeof b); FX_bitsy.render(0, b, p);
        CHECK(bs_st.pat[0] >> 12 == 12, "held: the LFO's step heard (%x)", bs_st.pat[0] >> 12); }
    op1_fx_page[0][3] ^= 1; frame();

    /* leaving the page while held: render puts the words back */
    defaults(); frame();
    op1_fx_page[0][3] ^= 1; frame();
    CHECK(bs_st.hold[0] && W[0] != DEF[0], "parked");
    blocks(BS_AWAY + 20);
    CHECK(!bs_st.hold[0] && W[0] == DEF[0] && W[3] == DEF[3] && !bs_st.ops[0] && !op1_fx_page[0][3], "away: the words back, the page closed");

    /* the guard (0.9): 16 blocks running over 120k cycles and the delay steps aside, the sound as it came, until words
     * 5..7 move (host_cycles stands in for CYCLES) */
    {   extern uint32_t host_cycles; extern FILE *host_out;
        defaults(); FX_bitsy.init(0); blocks(50);
        host_cycles = 110000; blocks(40);
        CHECK(!bs_st.too_slow[0], "110k a block: under the guard");
        host_cycles = 130000; blocks(15);
        CHECK(!bs_st.too_slow[0], "15 blocks over: not yet");
        blocks(1);
        CHECK(bs_st.too_slow[0], "16 blocks running over: steps aside");
        int16_t b[64], in[64];
        for (int i = 0; i < 64; i++) b[i] = in[i] = (int16_t)((i * 997) % 20000 - 10000);
        FX_bitsy.render(0, b, W);
        CHECK(!memcmp(b, in, sizeof b), "too slow: the sound as it came");
        host_cycles = 0; blocks(10);
        CHECK(bs_st.too_slow[0], "aside while the settings stand");
        FILE *f = tmpfile(); host_out = f; SCREEN_bitsy.update(0, 16); host_out = 0;
        char l[256]; int seen = 0; rewind(f);
        while (fgets(l, sizeof l, f)) if (strstr(l, "TEXT") && strstr(l, "too slow")) seen = 1;
        fclose(f);
        CHECK(seen, "the screen says TOO SLOW");
        W[5] = (int16_t)(W[5] ^ 1); blocks(1);
        CHECK(!bs_st.too_slow[0], "words 5..7 moved: tried again");
        b[0] = in[0] = 5000; for (int i = 1; i < 64; i++) b[i] = in[i] = 0;
        blocks(30); FX_bitsy.render(0, b, W);
        CHECK(memcmp(b, in, sizeof b), "and the delay runs");
        host_cycles = 130000; blocks(10); host_cycles = 0; blocks(1); host_cycles = 130000; blocks(10);
        CHECK(!bs_st.too_slow[0], "over 10, under 1, over 10: not 16 running");
        host_cycles = 0; }

    host_big_size = 0; FX_bitsy.init(1); blocks(4);
    CHECK(1, "scratch fallback runs");

    /* the orange push flag belongs to the FX position, shared by every FX that goes there (Woof 0.22's photo 9):
     * Bitsy takes each push and leaves the flag at 0, and a flag another FX left set doesn't open the page at load */
    {   defaults(); FX_bitsy.init(0); frame();
        op1_fx_page[0][3] ^= 1; frame();
        CHECK(bs_st.ops[0] && bs_st.hold[0] && !op1_fx_page[0][3], "a push opens the page, the shared flag back at 0");
        op1_fx_page[0][3] ^= 1; frame();
        CHECK(!bs_st.ops[0] && !op1_fx_page[0][3], "another push closes it");
        op1_fx_page[0][3] = 1; FX_bitsy.init(0); frame();
        CHECK(!bs_st.ops[0] && !op1_fx_page[0][3], "loaded after an FX that left the flag set: closed, flag cleared");
        op1_fx_page[0][3] ^= 1; frame(); FX_bitsy.init(0);
        CHECK(!bs_st.ops[0] && !op1_fx_page[0][3], "loaded again with the page open: closed");
        frame(); }
    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
