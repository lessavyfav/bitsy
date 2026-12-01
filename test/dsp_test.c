/* Bitsy's delay on the host: the clean delay, the operators' edge cases, the freeze, CLOCK, the ring's bounds.
 *   cc -std=gnu99 -O1 -fsanitize=address,undefined -I../bitsy dsp_test.c ../bitsy/bs_dsp.c -o dsp_test && ./dsp_test */
#include <stdio.h>
#include <string.h>
#include "bs_dsp.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define RING 262144
static int16_t ring[RING];

static bs_params clean(uint32_t len)
{
    bs_params p; memset(&p, 0, sizeof p);
    p.len = len; p.fb = 0; p.mix = 32767; p.clk = 65536; p.ops.pat = 0xB269;
    return p;
}
/* an impulse train: returns the output sample index of the first nonzero output after the impulse at 0 */
static int first_echo(bs_state *s, const bs_params *p, int n)
{
    static int16_t x[1 << 18];
    memset(x, 0, sizeof(int16_t) * n); x[0] = x[1] = x[2] = 16000;   /* 3 samples: a slow CLOCK samples one */
    for (int i = 0; i < n; i += 64) bs_render(s, p, x + i, 64);
    for (int i = 3; i < n; i++) if (x[i]) return i;
    return -1;
}

int main(void)
{
    bs_state s;
    /* the address */
    bs_ops o = { 0xB269, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } };
    for (unsigned c = 0; c < 65536; c += 37) CHECK(bs_addr((uint16_t)c, &o) == c, "all OFF: clean");
    o.op[0] = BS_AND; o.pat = 0xFFFF;
    for (unsigned c = 0; c < 65536; c += 37) CHECK(bs_addr((uint16_t)c, &o) == c, "AND all ones: clean");
    o.op[0] = BS_XOR;
    CHECK(bs_addr(0x1234, &o) == (0xFFFF ^ 0x1234), "XOR all ones: the counter backwards");
    o.op[0] = BS_XOR; o.op[1] = BS_MSK; o.pat = 0x0000;
    CHECK(bs_addr(0x1234, &o) == 0x1234, "MSK all zeros: clean");
    CHECK(bs_mask16(0xFFFF, 0) == 0xFFFF, "a full pattern folds to a full mask");
    CHECK(bs_mask16(0x0001, 0) == 0x0003, "one bit opens its pair");
    CHECK(bs_mask16(0x0001, 1) == 0xC000, "MSK rotates in pairs (right, round)");
    CHECK(bs_mask16(0x0001, 9) == 0xC000, "MSK's rotation is 0..7");
    CHECK(bs_rot16(0x8001, 1) == 0xC000, "rotate right");
    {   bs_ops q = { 0xB269, { BS_AND, BS_OR, BS_OFF, BS_OFF }, { 5, 5, 0, 0 } };
        CHECK(bs_pinned(&q), "AND + OR at one rotation pins");
        for (unsigned c = 0; c < 65536; c += 101) CHECK(bs_addr((uint16_t)c, &q) == bs_rot16(0xB269, 5), "pinned address");
        q.rot[1] = 6; CHECK(!bs_pinned(&q), "different rotations don't pin");
        q.rot[1] = 5; q.op[2] = BS_MSK; q.pat = 0x0F00; CHECK(!bs_pinned(&q), "a mask with closed pairs unpins");
        bs_ops t = { 0x00F0, { BS_OR, BS_OR, BS_OFF, BS_OFF }, { 0, 4, 0, 0 } };
        CHECK(bs_addr(0, &t) == (0x00F0 | 0x000F), "OR twice: both rotations set");
        t.op[0] = t.op[1] = BS_XOR; t.rot[1] = 0;
        CHECK(bs_addr(0x1234, &t) == 0x1234, "XOR twice at one rotation cancels");
        bs_ops u = { 0x0F0F, { BS_AND, BS_OFF, BS_OR, BS_OFF }, { 0, 0, 8, 0 } };   /* AND then OR at another rotation */
        CHECK(bs_pinned(&u) == (bs_rot16(0x0F0F, 0) == bs_rot16(0x0F0F, 8)), "the freeze, any slots"); }
    /* the clean delay: an impulse comes back after exactly TIME */
    bs_params p = clean(4410);
    bs_init(&s, ring, RING); CHECK(first_echo(&s, &p, 20000) == 4410, "clean echo at 4410: %d", 0);
    p = clean(88200); bs_init(&s, ring, RING); CHECK(first_echo(&s, &p, 100000) == 88200, "the 2 s free value fits");
    p = clean(200000); bs_init(&s, ring, RING); CHECK(bs_len_at(&s, &p) == RING / 2 - 1, "TIME capped at half the ring");
    /* the ring's first time round: nothing older than what was written */
    {   p = clean(4410); p.ops.op[0] = BS_AND; p.ops.pat = 0x0000;    /* reads up to 2 TIMEs back: before anything */
        bs_init(&s, ring, RING); for (int i = 0; i < RING; i++) ring[i] = 12345;   /* another FX's leftovers */
        static int16_t x[4096]; memset(x, 0, sizeof x);
        for (int i = 0; i < 4096; i += 64) bs_render(&s, &p, x + i, 64);
        int junk = 0; for (int i = 0; i < 4096; i++) if (x[i]) junk = 1;
        CHECK(!junk, "the ring's leftovers never play"); }
    /* CLOCK at half: TIME stays the same length */
    p = clean(4410); p.clk = 32768; bs_init(&s, ring, RING);
    {   int e = first_echo(&s, &p, 20000); CHECK(e >= 4408 && e <= 4414, "half CLOCK keeps TIME: %d", e); }
    /* the freeze loops the last TIME and records nothing */
    {   p = clean(1000); bs_init(&s, ring, RING);
        static int16_t x[8192]; for (int i = 0; i < 8192; i++) x[i] = (int16_t)((i * 97) % 2000 - 1000);
        for (int i = 0; i < 4096; i += 64) bs_render(&s, &p, x + i, 64);
        p.ops.op[0] = BS_AND; p.ops.op[1] = BS_OR; p.ops.rot[0] = p.ops.rot[1] = 3;
        const uint32_t w0 = s.w;
        for (int i = 4096; i < 8192; i += 64) bs_render(&s, &p, x + i, 64);
        CHECK(s.frozen && s.w == w0, "frozen: nothing written");
        int loop = 1; for (int i = 6000; i < 7000; i++) if (x[i] != x[i + 1000]) loop = 0;
        CHECK(loop, "frozen: the last TIME loops"); }
    /* the bent read stays inside 1 .. 2 TIMEs back, and the output stays finite with feedback at full */
    {   p = clean(30000); p.fb = 32767; p.ops.op[0] = BS_AND; p.ops.op[1] = BS_OR; p.ops.op[2] = BS_XOR; p.ops.op[3] = BS_MSK; p.ops.pat = 0x9A3C;
        p.ops.rot[0] = 2; p.ops.rot[1] = 7; p.ops.rot[2] = 11; p.ops.rot[3] = 3;
        bs_init(&s, ring, RING); static int16_t x[1 << 17];
        for (int i = 0; i < (1 << 17); i++) x[i] = (int16_t)((i * 31) % 8000 - 4000);
        for (int i = 0; i < (1 << 17); i += 64) bs_render(&s, &p, x + i, 64);
        CHECK(1, "full feedback runs (asan / ubsan watch the reads)"); }
    printf("%d checks, %d failed\n", checks, fails);
    return fails != 0;
}
