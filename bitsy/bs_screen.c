/* BITSY: the screen (GUI thread), in Sketch+'s layout (one row of the four encoders in its box, Shift swaps it):
 *   BITSY at the top left, size 12 at (8, 5); OPERATORS in orange where Heaven's Gates has SETTINGS (dim, bright while
 *     the Operators Page is open), <PUSH in dark grey
 *   the canvas (0.2): a row of 16 dots for each slot, in its knob's colour (blue, green, white, orange), bit 15 at the
 *     left, a small gap every 4 bits, bright 1, dim 0; MSK's row is its mask, lit in pairs; a slot that's OFF dimmer
 *     still. A size-9 label at each row's end names its operator. Under them the OUT row: the read address now, in
 *     pure white (Tim: it pops), its 0 bits dim, labelled OUT
 *   the row (0.3, Tim): the pattern's nibbles 11 10 01 00, each as 4 bits; Shift (held or latched): TIME FEEDBACK
 *     CLOCK MIX; the
 *     Operators Page: each slot's operator (bright, dim when OFF) and rotation (dim; bright with Shift, which edits it)
 *   "fx off" over a veil while the effect doesn't run (as PLATE's)
 * The Shift latch (every plugin; an FX gets no keys, so it's watched from here, as WOOF): Shift pressed and let go
 * within 250 ms, nothing turned meanwhile, latches the Shift layer; another tap lets go, and so does leaving the page.
 * Hold (bs_fx.h): while Shift is held or latched, or the Operators Page is open, the live words are parked mid-range
 * and each turn is read as steps from there. Shift: a turn steps that knob's delay setting. The Operators Page: a turn picks
 * that slot's operator (OFF AND OR XOR MSK, no wrap); with Shift it rotates it.
 * On the master it keeps R246's M1 / M2 memory records in step with the words (mem_sync, as WOOF and the trance gate FX).
 * Copyright (C) 2026 the Bitsy authors. GPL-3.0-or-later with the OP-1 firmware permission. */
#include "op1_plugin.h"
#include "op1_synth.h"
#include "seq/seq_text.h"
#include "bs_dsp.h"
#include "bs_fx.h"
#pragma GCC push_options
#pragma GCC optimize("Os", "no-tree-loop-distribute-patterns")   /* GUI code: size, not speed; no memset / memcpy calls */

static const uint8_t C_WHITE[4] = { 0xFF, 0xFF, 0xFF, 0xFF }, C_BLUE[4] = { 0x69, 0x8E, 0xFF, 0xFF },
    C_GREEN[4] = { 0x00, 0xED, 0x95, 0xFF }, C_LGREY[4] = { 0xB0, 0xB0, 0xBC, 0xFF }, C_ORANGE[4] = { 0xFF, 0x5B, 0x37, 0xFF },
    C_VEIL[4] = { 0x00, 0x00, 0x00, 0x5A },
    /* dim text and labels: 65 % of bright (style guide, Tim 2026-12-02) */
    D_BLUE[4] = { 0x44, 0x5C, 0xA6, 0xFF }, D_GREEN[4] = { 0x00, 0x9A, 0x61, 0xFF }, D_LGREY[4] = { 0x72, 0x72, 0x7A, 0xFF },
    D_ORANGE[4] = { 0xA6, 0x3B, 0x24, 0xFF },
    /* the dots keep the old ~40 % dim: a clear bit must still read as off next to a set one */
    K_BLUE[4] = { 0x2A, 0x37, 0x60, 0xFF }, K_GREEN[4] = { 0x0B, 0x5A, 0x3D, 0xFF }, K_LGREY[4] = { 0x48, 0x48, 0x4F, 0xFF },
    K_ORANGE[4] = { 0x6A, 0x2A, 0x1E, 0xFF }, K_WHITE[4] = { 0x48, 0x48, 0x4F, 0xFF },
    F_BLUE[4] = { 0x11, 0x17, 0x29, 0xFF }, F_GREEN[4] = { 0x00, 0x26, 0x18, 0xFF }, F_LGREY[4] = { 0x1C, 0x1C, 0x1E, 0xFF },
    F_ORANGE[4] = { 0x29, 0x0F, 0x09, 0xFF };
static const uint8_t *const BRIGHT[4] = { C_BLUE, C_GREEN, C_LGREY, C_ORANGE };
static const uint8_t *const DIM[4] = { D_BLUE, D_GREEN, D_LGREY, D_ORANGE };
static const uint8_t *const KDIM[4] = { K_BLUE, K_GREEN, K_LGREY, K_ORANGE };   /* a dot: clear bit, or set bit of a row that's off */
static const uint8_t *const FAINT[4] = { F_BLUE, F_GREEN, F_LGREY, F_ORANGE };   /* a clear dot of a row that's off */

/* geometry (screen units) */
static const int16_t COL_X[4] = { 14, 99, 183, 268 };   /* the encoder columns, as Sketch+ and Heaven's Gates */
#define ROW_Y0 113                                      /* names */
#define ROW_Y1 128                                      /* values */
#define BOX_Y0 OP1_Q10(107)
#define BOX_Y1 OP1_Q10(143)
#define DOT_X0 16                                       /* bit 15's dot; 13 units apart, 6 more between nibbles (0.2: */
#define DOT_DX 13                                       /* moved left and tightened for the labels) */
#define DOT_GAP 6
static const int16_t DOT_Y[5] = { 31, 45, 59, 73, 91 }; /* the slots blue .. orange, OUT */
#define LABEL_X 254                                     /* the rows' labels, size 9, their caps centred on the dots */
#define LABEL_SIZE 9
#define LABEL_DY 4
#define DOT_R OP1_Q10(2)                                /* a dot: 4 units across, its corners rounded off */
#define DOT_C OP1_Q10(1.2)
#define T_TITLE 16                                      /* FX OFF */
#define PARK_STEP 8                                     /* where the nibbles are parked while held */

/* text in the OP-1's own font (firmware text objects, as Sketch+): each slot keeps its place, size and colour from its
 * first use, its string is set only when it changes; the font draws lowercase codes as capitals, so strings are folded
 * to lowercase. Host builds (the preview) log them instead. */
enum { S_TITLE, S_OPS, S_OPS_D, S_LT, S_PUSH, S_NAME0, S_VAL0 = S_NAME0 + 4, S_NAMED0 = S_VAL0 + 4, S_VALD0 = S_NAMED0 + 4,
       S_LAB0 = S_VALD0 + 4, S_LABD0 = S_LAB0 + 4, S_OUTL = S_LABD0 + 4, S_OFF, S_CPU,
#ifdef BS_CPU
       S_CPU2,                                          /* (the timing build's second readout text) */
#endif
       NSLOTS };
#ifdef OP1_HOST
void host_text(int x, int y, int size, int align, const char *s, const uint8_t *c);
#else
static uint32_t tobj[NSLOTS][OP1_TEXT_SIZE / 4];
static uint8_t tmade[NSLOTS];
static char tcache[NSLOTS][16];
static const int32_t ident[9] = { 1024, 0, 0, 0, 1024, 0, 0, 0, 1024 };
#endif
static void ntext(void *r, int slot, int x, int y, int size, int align, const char *s, const uint8_t *c)
{
    char b[16]; int n = 0;
    for (; s[n] && n < 15; n++) b[n] = (char)(s[n] >= 'A' && s[n] <= 'Z' ? s[n] + 32 : s[n]);
    b[n] = 0;
    if (!n || slot >= NSLOTS) return;
#ifdef OP1_HOST
    (void)r; (void)slot; host_text(x, y, size, align, b, c);
#else
    if (!tmade[slot]) { op1_text_ctor_a(tobj[slot], OP1_Q10(x), y, size, c, align); tmade[slot] = 1; }
    int same = 1;                                       /* compare and keep in one loop (a plain copy loop becomes a */
    for (int i = 0; i <= n; i++) if (tcache[slot][i] != b[i]) { tcache[slot][i] = b[i]; same = 0; }   /* memcpy call) */
    if (!same) op1_text_set(tobj[slot], tcache[slot]);
    op1_text_draw(tobj[slot], r, ident);
#endif
}

/* the dots' bars and the box's sides as the raster lines sq_vbar / sq_linemin would hand it, worked out once a panel
 * scale (0.9, Woof 0.17's bar tables): sq_unit divides by the scale, a libgcc division (~190 cycles), three a bar and
 * the 160 dot bars made 480 a frame. The places never move, so the lines are kept and drawn as they are (seg_vbar /
 * seg_linemin are sq_vbar's and sq_linemin's own steps, ending in the line instead of drawing it: the same pixels) */
typedef struct { int32_t x0, y0, x1, y1, w; } bs_seg;
static bs_seg dot_seg[5][16][2], box_seg[4];
static int32_t seg_scale = -1, seg_xoff;
static void seg_vbar(bs_seg *g, int32_t x0, int32_t y0, int32_t x1, int32_t y1)
{
    int32_t l = sq_snap(x0, 0, 1), rr = sq_snap(x1, 0, 1), t = sq_snap(y0, 0, 0), b = sq_snap(y1, 0, 0), k;
    if (l > rr) { k = l; l = rr; rr = k; }
    if (t > b) { k = t; t = b; b = k; }
    if (rr == l) rr += 1024;
    if (b == t) b += 1024;
    if (rr - l > b - t) {
        k = sq_unit((t + b) >> 1, 0);
        g->x0 = sq_unit(l, 1); g->y0 = k; g->x1 = sq_unit(rr, 1); g->y1 = k; g->w = b - t;
    } else {
        k = sq_unit((l + rr) >> 1, 1);
        g->x0 = k; g->y0 = sq_unit(t, 0); g->x1 = k; g->y1 = sq_unit(b, 0); g->w = rr - l;
    }
}
static void seg_linemin(bs_seg *g, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, int32_t min)
{
    int32_t n = (w + 512) >> 10, odd;
    if (n < min) n = min;
    odd = n & 1;
    if (y0 == y1) {
        int32_t a = sq_snap(x0, 0, 1), b = sq_snap(x1, 0, 1);
        if (a == b && x0 != x1) b += x1 > x0 ? 1024 : -1024;
        x0 = sq_unit(a, 1); x1 = sq_unit(b, 1); y0 = y1 = sq_unit(sq_snap(y0, odd, 0), 0);
    } else if (x0 == x1) {
        int32_t a = sq_snap(y0, 0, 0), b = sq_snap(y1, 0, 0);
        if (a == b) b += y1 > y0 ? 1024 : -1024;
        y0 = sq_unit(a, 0); y1 = sq_unit(b, 0); x0 = x1 = sq_unit(sq_snap(x0, odd, 1), 1);
    }
    g->x0 = x0; g->y0 = y0; g->x1 = x1; g->y1 = y1; g->w = n << 10;
}
#define BOX_X0 OP1_Q10(7.5)
#define BOX_X1 OP1_Q10(312.5)
#define BOX_K OP1_Q10(2.5)
static void segs(void)                                  /* (again when the panel's scale or offset changes) */
{
    const int32_t sc = op1_dev_scale(), xo = op1_dev_xoff();
    if (sc == seg_scale && xo == seg_xoff) return;
    for (int row = 0; row < 5; row++)
        for (int bit = 0; bit < 16; bit++) {
            const int i = 15 - bit;
            const int32_t x = OP1_Q10(DOT_X0 + i * DOT_DX + (i >> 2) * DOT_GAP), y = OP1_Q10(DOT_Y[row]);
            seg_vbar(&dot_seg[row][bit][0], x - DOT_R, y - DOT_C, x + DOT_R, y + DOT_C);
            seg_vbar(&dot_seg[row][bit][1], x - DOT_C, y - DOT_R, x + DOT_C, y + DOT_R);
        }
    seg_linemin(&box_seg[0], BOX_X0 + BOX_K, BOX_Y0, BOX_X1 - BOX_K, BOX_Y0, 1024, 1);
    seg_linemin(&box_seg[1], BOX_X0 + BOX_K, BOX_Y1, BOX_X1 - BOX_K, BOX_Y1, 1024, 1);
    seg_linemin(&box_seg[2], BOX_X0, BOX_Y0 + BOX_K, BOX_X0, BOX_Y1 - BOX_K, 1024, 1);
    seg_linemin(&box_seg[3], BOX_X1, BOX_Y0 + BOX_K, BOX_X1, BOX_Y1 - BOX_K, 1024, 1);
    seg_scale = sc; seg_xoff = xo;
}
static void seg_draw(void *r, const bs_seg *g, const uint8_t *c) { sq_rline(r, g->x0, g->y0, g->x1, g->y1, g->w, c); }

/* the label box with cut corners (1 px lines), as Sketch+'s */
static void box(void *r, const uint8_t *c)
{
    for (int i = 0; i < 4; i++) seg_draw(r, &box_seg[i], c);
    const int32_t x0 = BOX_X0, y0 = BOX_Y0, x1 = BOX_X1, y1 = BOX_Y1, k = BOX_K;
    sq_rline(r, x0, y0 + k, x0 + k, y0, 1024, c); sq_rline(r, x1 - k, y0, x1, y0 + k, 1024, c);
    sq_rline(r, x1, y1 - k, x1 - k, y1, 1024, c); sq_rline(r, x0 + k, y1, x0, y1 - k, 1024, c);
}

static void dot(void *r, int bit, int row, const uint8_t *c)
{
    seg_draw(r, &dot_seg[row][bit][0], c);
    seg_draw(r, &dot_seg[row][bit][1], c);
}

static void canvas(void *r, const bs_ops *o)            /* the slots' rows and the labels (the still part) */
{
    for (int k = 0; k < 4; k++) {
        const int on = o->op[k] != BS_OFF;
        const uint16_t v = bs_row(o, k);
        for (int b = 0; b < 16; b++) dot(r, b, k, (v >> b) & 1 ? (on ? BRIGHT[k] : KDIM[k]) : (on ? KDIM[k] : FAINT[k]));
        const char *n = bs_op_name[o->op[k]];
        ntext(r, S_LAB0 + k, LABEL_X, DOT_Y[k] - LABEL_DY, LABEL_SIZE, 0, on ? n : "", BRIGHT[k]);
        ntext(r, S_LABD0 + k, LABEL_X, DOT_Y[k] - LABEL_DY, LABEL_SIZE, 0, on ? "" : n, DIM[k]);
    }
    ntext(r, S_OUTL, LABEL_X, DOT_Y[4] - LABEL_DY, LABEL_SIZE, 0, "out", C_WHITE);
}
#ifdef BS_CPU
/* (0.11b) the screen's own cost, in laps: the whole call timed by CYCLES counted every audio block that came in meanwhile
 * (ours and every other plugin's: 0.11 read 3,536k-44,170k a frame in Tim's heavy scene). A lap an audio block came into
 * is left out, and each lap's least of 32 frames is kept (Sketch+ 0.44 cpu2).
 * (0.11d) 0.11c's still part and OUT were never clean on the OP-1 (14 photos): the put (~400k) is longer than the room
 * between two audio blocks. Now the put is timed in 8 pieces and OUT in 4, each piece its least clean time of 32 frames
 * (or, never clean, its least time with sound in it: the readout's "*", an upper bound), the pieces summed */
enum { L_DRAW, L_WORDS, L_SIG, L_PUT0, L_HASH = L_PUT0 + 8, L_OUT0, L_REST = L_OUT0 + 4, L_REDRAW, LAPS };
static uint32_t lap_c, lap_a, lap_t[LAPS];
static uint8_t lap_ok[LAPS], lap_ran[LAPS];
#ifdef OP1_HOST
__attribute__((weak)) uint32_t host_lap_step, host_lap_irq;
#endif
static inline uint32_t lap_cyc(void)
{
#ifdef OP1_HOST
    static uint32_t t;                                  /* the tests' clock: host_lap_step a read; */
    if (host_lap_irq) bs_st.audio++;                    /* host_lap_irq: an audio block in every lap */
    return t += host_lap_step;
#else
    uint32_t c; __asm__ volatile ("%0 = CYCLES;" : "=d"(c)); return c;
#endif
}
#define LAP_BEGIN() do { for (int i_ = 0; i_ < LAPS; i_++) lap_ok[i_] = lap_ran[i_] = 0; lap_a = bs_st.audio; lap_c = lap_cyc(); } while (0)
#define LAP(i) do { const uint32_t c_ = lap_cyc(), a_ = bs_st.audio; lap_t[i] = c_ - lap_c; lap_ok[i] = a_ == lap_a; \
                    lap_ran[i] = 1; lap_a = a_; lap_c = lap_cyc(); } while (0)
#else
#define LAP_BEGIN() ((void)0)
#define LAP(i) ((void)0)
#endif


/* ---- the still part (0.9, from Heaven's Gates 0.47: its page lagged under a heavy synth and FX) ----
 * Everything but OUT's dots stands still unless a knob, an LFO or a page moves it: the header, the slots' rows, the
 * labels, the text row and the box (144 bars, 8 lines and 17 texts a frame). OUT moves every frame the effect runs, so
 * the core's frame skip never held the page. Now, once the still part has drawn the same three frames running, its
 * lit pixels are kept as runs (kennel's opus_art.c: memory row, y and length, the pixels) and later frames put them
 * back and draw only OUT (32 bars). Kept only in a live frame (op1_raster_live), dropped when anything shown moves
 * (its signature: the decoded words, the page, Shift, the panel) and redrawn every STILL_AGE frames. The put feeds the
 * frame hash (op1_screen_hash). Too many pixels to keep: drawn every frame, as 0.8. */
#define STILL_WORDS 20480u                              /* 40 KB of runs (0.10: the real font's pages ~12.6-14.6k words, word-aligned) */
#define STILL_AGE 90                                    /* ~3 s at 30 fps */
static uint16_t still[STILL_WORDS] __attribute__((aligned(4)));   /* (0.10) runs of whole 32-bit words */
static int32_t still_n = -1;                            /* words kept; -1: none */
static uint32_t still_sig, still_prev, still_fail, sig_h;
static int still_age, still_run;
static void sig(uint32_t v) { sig_h = (sig_h ^ v) * 0x01000193u; }
#ifdef OP1_HOST
extern uint16_t *host_rast_pix;
__attribute__((weak)) int host_still_off;               /* tests: 1 = never kept (the page as 0.8 drew it) */
int host_still_puts, host_still_keeps, host_still_max;
long host_put_px, host_put_pairs;                                       /* pixels put back (each a 16-bit store) */
#define RAST_PIX(r) host_rast_pix
#define STILL_OFF() host_still_off
#else
#define RAST_PIX(r) ((uint16_t *)(uintptr_t)((const uint32_t *)(r))[0])
#define STILL_OFF() 0
#endif
static int px_of(int32_t xq10) { return (int)((xq10 * op1_dev_scale() / 1024 + op1_dev_xoff()) >> 10); }
static int row_of(int32_t yq10) { return (int)((yq10 * op1_dev_scale() / 1024 + 512) >> 10); }
/* the lit pixels of device columns x0..x1, rows y0..y1, as runs added to buf (cap words) from word n (-> words, or -1:
 * too many). The still part's (0.9) and, since 0.12, each OUT dot's */
static int32_t keep_runs(void *r, uint16_t *buf, uint32_t cap, int32_t n, int x0, int x1, int y0, int y1)
{
    const uint16_t *pix = RAST_PIX(r);
    if (!pix || n < 0) return -1;
    const int rows = op1_panel_rows(r), mrows = (int)((const uint32_t *)r)[3];
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > rows - 1) x1 = rows - 1;
    if (y1 > rows / 2 - 1) y1 = rows / 2 - 1;
    if (y1 > 255) y1 = 255;
    for (int x = x0; x <= x1; x++) {
        const int row = rows - 1 - x;                   /* (op1_plugin.h: pixel (x, y) is pixels[(rows - 1 - x) * 256 + y]) */
        if (row < 0 || row >= mrows) continue;
        const uint16_t *col = pix + ((uint32_t)row << 8);
        for (int y = y0; y <= y1; ) {
            if (!col[y]) { y++; continue; }
            int e = y;
            while (e + 1 <= y1 && col[e + 1]) e++;
            const int next = e + 1;
            /* (0.10) a store is ~105 cycles on the OP-1 whatever its width: put two pixels a store. A run that starts on an
             * odd pixel or ends on an even one takes its black neighbour along, when that neighbour is in this place (so
             * black in the picture, and nothing else writes it); else that end stays a 16-bit store */
            int a = y, b = e;
            if ((a & 1) && a - 1 >= y0) a--;
            if (!(b & 1) && b + 1 <= y1) b++;
            const uint32_t len = (uint32_t)(b - a + 1);
            if ((uint32_t)n + 2 + len + 1 > cap) return -1;
            if ((n + (a & 1)) & 1) buf[n++] = 0xFFFFu;   /* (a filler word: the pixel pairs land 32-bit aligned) */
            buf[n++] = (uint16_t)row;
            buf[n++] = (uint16_t)(a | (len - 1) << 8);
            for (int k = a; k <= b; k++) buf[n++] = col[k];
            y = next;
        }
    }
    return n;
}
static void put_runs(void *r, const uint16_t *buf, uint32_t i0, uint32_t used, int laps)   /* (0.12) the still part's or a dot's */
{
    uint16_t *pix = RAST_PIX(r);
    if (!pix) return;
    const uint32_t mrows = ((const uint32_t *)r)[3];
    typedef uint32_t __attribute__((may_alias)) pair;
    const int wide = !((uintptr_t)pix & 3u);
#ifdef BS_CPU
    uint32_t next = used >> 3; int piece = 0;           /* (0.11d) the still put in eight pieces of the words */
#endif
    (void)laps;
    for (uint32_t i = i0; i + 2 <= used; ) {
#ifdef BS_CPU
        if (laps && i >= next && piece < 7) { LAP(L_PUT0 + piece); piece++; next += used >> 3; }
#endif
        if (buf[i] == 0xFFFFu) { i++; continue; }     /* a filler */
        const uint32_t row = buf[i], y = buf[i + 1] & 0xFFu, len = (uint32_t)(buf[i + 1] >> 8) + 1u;
        i += 2;
        if (row >= mrows || y + len > 256u || i + len > used) break;
        uint16_t *d = pix + (row << 8) + y;
        const uint16_t *sp = buf + i;
        uint32_t k = 0;
        if (wide) {                                     /* an odd first pixel alone, then pairs (the keep aligned them) */
            if (y & 1u) { d[0] = sp[0]; k = 1; }
            if (!((i + k) & 1u)) for (; k + 2 <= len; k += 2) *(pair *)(d + k) = *(const pair *)(sp + k);
        }
#ifdef OP1_HOST
        {   uint32_t one = (y & 1u) && wide ? 1u : 0u, two = (k - one) / 2u;
            host_put_pairs += (long)(one + two + (len - k)); }
#endif
        for (; k < len; k++) d[k] = sp[k];
#ifdef OP1_HOST
        host_put_px += (long)len;
#endif
        i += len;
    }
#ifdef BS_CPU
    if (laps) {
        LAP(L_PUT0 + piece);
        while (++piece < 8) LAP(L_PUT0 + piece);
    }            /* (a short picture: the pieces left read ~0) */
#endif
}

/* ---- OUT's dots, kept (0.12) ----
 * 0.11d on the OP-1: OUT cost ~290-300k a frame, ~7k for each of its 32 sq_rline calls, for ~500-700 pixels. Each dot's
 * two pictures (lit, unlit) are now kept as runs the first time it is drawn so on a live frame (its box holds nothing
 * else: 4 units across, 13 apart, inside the band the still part leaves out) and put back after that, a few hundred
 * stores. Dropped when the panel's scale, offset or rows change. The put feeds the frame hash with OUT's bits */
#define OUT_WORDS 3072u                                 /* 6 KB: the 32 pictures ~1-1.5k words at the device's scale */
static uint16_t outk[OUT_WORDS] __attribute__((aligned(4)));
static uint16_t out_at[16][2], out_end[16][2];          /* a picture's words; out_end 0: not kept */
static int32_t out_n;                                   /* words used; -1: full, the rest drawn */
static uint32_t out_key = 0xFFFFFFFFu;
static void out_row(void *r, void *scr, const bs_ops *o, uint16_t counter)   /* OUT's dots: what moves */
{
    const uint16_t a = bs_addr(counter, o);             /* OUT in pure white, as the title (Tim, 0.1): it pops */
    const uint32_t key = (uint32_t)op1_dev_scale() ^ (uint32_t)op1_dev_xoff() << 12 ^ (uint32_t)op1_panel_rows(r) << 22;
    if (key != out_key) {
        for (int b = 0; b < 16; b++) out_end[b][0] = out_end[b][1] = 0;
        out_n = 0; out_key = key;
    }
    const int live = !STILL_OFF() && RAST_PIX(r) && op1_raster_live(r);
    const int y0 = row_of(OP1_Q10(86)), y1 = row_of(OP1_Q10(97)) - 1;
    int put = 0;
    for (int b = 0; b < 16; b++) {
        const int s = (a >> b) & 1;
        if (live && out_end[b][s]) { put_runs(r, outk, out_at[b][s], out_end[b][s], 0); put = 1; }
        else {
            dot(r, b, 4, s ? C_WHITE : K_WHITE);
            if (live && out_n >= 0) {                   /* keep it: the dot's own box, 5 units each side */
                const int i = 15 - b, x = DOT_X0 + i * DOT_DX + (i >> 2) * DOT_GAP;
                const int32_t n = keep_runs(r, outk, OUT_WORDS, out_n, px_of(OP1_Q10(x - 5)), px_of(OP1_Q10(x + 5)), y0, y1);
                if (n > out_n && n <= 0xFFFF) { out_at[b][s] = (uint16_t)out_n; out_end[b][s] = (uint16_t)n; out_n = n; }
                else if (n < 0) out_n = -1;
            }
        }
#ifdef BS_CPU
        if ((b & 3) == 3) LAP(L_OUT0 + (b >> 2));       /* (0.11d) OUT in four pieces */
#endif
    }
    if (put) op1_screen_hash(scr, 0x0D070000u | a);     /* (the frame skip: these pixels aren't drawn through the raster) */
}

static char *pct_step(char *p, int i) { uint32_t u = (uint32_t)i * 100u; BS_U(u); p = sq_num(p, u / (BS_NPCT - 1), 1); return sq_cat(p, "%"); }
static void clock_text(char *v, int i)
{
    const uint32_t c = bs_clk_tab[i];
    uint32_t hz = (c * 11025) >> 14;
    BS_U(hz);
    if (hz >= 10000) { sq_cat(sq_num(v, (hz + 500) / 1000, 1), "k"); return; }
    if (hz >= 1000) { char *p = sq_num(v, hz / 1000, 1); uint32_t r = hz % 1000; BS_U(r); p = sq_cat(p, "."); sq_cat(sq_num(p, r / 100, 1), "k"); return; }
    sq_cat(sq_num(v, hz, 1), " hz");
}
static void bin4(char *v, int n) { for (int i = 0; i < 4; i++) v[i] = (char)('0' + ((n >> (3 - i)) & 1)); v[4] = 0; }

static void screen_init(void *scr)
{
    (void)scr;                                          /* no op1_fx_shift (0.2): Shift + turn is read in input() */
}

/* Memorize (master): R246's M1 / M2 records kept in step with the live words, as WOOF (copied from its wf_screen.c,
 * which has it from the trance gate FX's hg_screen.c: kennel's turns, and ours here, write the live words directly,
 * so they never reach a record, and R246's next own turn would put them back). Word 7's bit 7 is kept the same in
 * every record of this effect, so an M press never reads as a push. Interrupts are off meanwhile. */
#ifdef OP1_HOST
extern uint8_t host_r246_mem[0x100];
#define R246_MEM ((volatile uint8_t *)host_r246_mem)
static uint32_t irq_off(void) { return 0; }
static void irq_on(uint32_t m) { (void)m; }
#else
#define R246_MEM ((volatile uint8_t *)0x01AAD5D8)
static uint32_t irq_off(void) { uint32_t m; __asm__ volatile ("cli %0;" : "=d"(m)); return m; }
static void irq_on(uint32_t m) { __asm__ volatile ("sti %0;" : : "d"(m)); }
#endif
#define MEM_SLOT 0x00
#define MEM_LIT  0x04
#define MEM_REC  0x6C
#define MEM_NOW  0x9C
#define MEM_BASE 0xB4
#define MEM_MFX  2
static volatile int16_t *rec_w(volatile uint8_t *r) { return (volatile int16_t *)(r + 6); }
static int rec_ours(volatile uint8_t *r, const int16_t *w)
{
    return *(volatile int32_t *)r == MEM_MFX && r[4] && rec_w(r)[4] == w[4];
}
static int16_t m_live[8], m_rec[8];
static uint8_t m_ok, m_slot;
static void mem_sync(int16_t *w)
{
    volatile uint8_t *m = R246_MEM;
    const uint32_t irq = irq_off();
    const int s = *(volatile int32_t *)(m + MEM_SLOT) & 1;
    if ((!m[MEM_LIT] && !m[MEM_LIT + 1]) || (uint16_t)(w[4] - OP1_ENGINE_MAGIC) > 255) {
        m_ok = 0; irq_on(irq); return;
    }
    volatile uint8_t *now = m + MEM_NOW, *rec = m + MEM_REC + 24 * s;
    volatile int16_t *nw = rec_w(now);
    const int mine = rec_ours(now, w);
    int same = mine, live_moved = 0, rec_moved = !m_ok || s != m_slot;
    for (int i = 0; i < 8; i++) {
        if (i == 4) continue;
        if (mine && nw[i] != w[i]) same = 0;
        if (w[i] != m_live[i]) live_moved = 1;
        if (mine && nw[i] != m_rec[i]) rec_moved = 1;
    }
    if (!m_ok) live_moved = mine;
    if (!same) {
        if (mine && rec_moved && m_ok) {
            for (int i = 0; i < 8; i++) if (i != 4) w[i] = i == 7 ? (int16_t)(nw[i] & 0x7FFF) : nw[i];
        } else if (live_moved) {
            if (!mine) { *(volatile int32_t *)now = MEM_MFX; now[4] = 1; nw[4] = w[4]; }
            for (int i = 0; i < 8; i++) if (i != 4) nw[i] = w[i];
            now[5] = 1;
            for (int b = 0; b < 22; b++) rec[b] = now[b];
        }
    }
    volatile uint8_t *const all[5] = { now, m + MEM_REC, m + MEM_REC + 24, m + MEM_BASE, m + MEM_BASE + 24 };
    for (int k = 0; k < 5; k++)
        if (rec_ours(all[k], w)) rec_w(all[k])[7] = (int16_t)((rec_w(all[k])[7] & 0x7F7F) | (w[7] & 0x0080));
    for (int i = 0; i < 8; i++) { m_live[i] = w[i]; m_rec[i] = nw[i]; }
    m_ok = 1; m_slot = (uint8_t)s;
    irq_on(irq);
}

/* a page-1 knob's raw word for a 0..32767 value: the inverse of op1_fx_param_q15 (the filter type's range row) */
static int16_t raw_of(int k, int32_t q)
{
#ifdef OP1_HOST
    (void)k; return (int16_t)q;
#else
    const int16_t *rg = (const int16_t *)(0x01DE5C50 + 5 * 0x30 + k * 6);
    const int32_t lo = rg[0], hi = rg[1];
    if (hi <= lo) return (int16_t)q;
    return (int16_t)(lo + (hi - lo) * q / 32767);
#endif
}
/* op1_fx_param_q15 and the park words remembered (0.9: a libgcc division each, ~16 a held frame; the range rows are
 * filled at boot, so a knob's raw word and its range row give the same answer): two values a knob */
static uint32_t range_key(int i)
{
#ifdef OP1_HOST
    (void)i; return 0;
#else
    const int16_t *rg = (const int16_t *)(0x01DE5C50 + 5 * 0x30 + i * 6);
    return (uint16_t)rg[0] | (uint32_t)(uint16_t)rg[1] << 16;
#endif
}
static int16_t pq_w[4][2];
static uint32_t pq_rg[4][2];
static int32_t pq_v[4][2];
static uint8_t pq_ok[4][2], pq_next[4];
static int32_t pq(const int16_t *w, int i)
{
    const int16_t v = w[i];
    const uint32_t g = range_key(i);
    for (int j = 0; j < 2; j++) if (pq_ok[i][j] && pq_w[i][j] == v && pq_rg[i][j] == g) return pq_v[i][j];
    const int j = pq_next[i];
    pq_next[i] = (uint8_t)(j ^ 1);
    pq_w[i][j] = v; pq_rg[i][j] = g; pq_ok[i][j] = 1;
    return pq_v[i][j] = op1_fx_param_q15(w, i);
}
static int16_t pk_w[4];
static uint32_t pk_rg[4];
static uint8_t pk_ok[4];
static int16_t park_word(int k)                         /* a nibble's middle: step 8 */
{
    const uint32_t g = range_key(k);
    if (!pk_ok[k] || pk_rg[k] != g) { pk_w[k] = raw_of(k, bs_step_word(PARK_STEP, 16)); pk_rg[k] = g; pk_ok[k] = 1; }
    return pk_w[k];
}
static void park(int16_t *w)                            /* the live page-1 words mid-range */
{
    for (int k = 0; k < 4; k++) w[k] = park_word(k);
}
/* steps a parked page-1 knob was turned: blue, green, white their own steps; orange (fine) one a detent (R246 moves a
 * fine FX knob about 2 % a detent: 656 of 32768), at least one */
static int page1_steps(const int16_t *w, int k)
{
    int16_t pw[4] = { 0, 0, 0, 0 };
    pw[k] = park_word(k);
    if (k < 3) return bs_step(pq(w, k), 16) - bs_step(pq(pw, k), 16);
    const int32_t d = pq(w, k) - pq(pw, k);
    if (!d) return 0;
    const int32_t n = ((d < 0 ? -d : d) + 328) / 656;
    return d < 0 ? -(n ? n : 1) : (n ? n : 1);
}

static uint8_t sh_prev, tap_used, s_pos = 0xFF, o_ok;
static uint32_t tap_t0, last_frame;
static int16_t o_prev;

/* orange is fine (it takes the push), its nibble a zone of 1/16: a turn moves it to the next zone's middle, so one
 * detent is one value, as on the stepped knobs. A jump of more than a few detents (a memory recalled) only centres */
static int orange_zone(int16_t *w)
{
    int moved = 0;
    if (o_ok && w[3] != o_prev) {
        int16_t a[4] = { 0, 0, 0, 0 }, b[4] = { 0, 0, 0, 0 };
        a[3] = o_prev; b[3] = w[3];
        const int32_t qa = op1_fx_param_q15(a, 3), qb = op1_fx_param_q15(b, 3);
        int z = bs_step(qb, 16);
        const int32_t d = qb - qa;
        if (z == bs_step(qa, 16) && d && (d < 0 ? -d : d) < 4 * 656) z += d > 0 ? 1 : -1;
        z = z < 0 ? 0 : z > 15 ? 15 : z;
        const int16_t c = raw_of(3, bs_step_word(z, 16));
        if (c != w[3]) { w[3] = c; moved = 1; }
    }
    o_prev = w[3]; o_ok = 1;
    return moved;
}

/* one frame's input: the latch, hold, and the turns while held. -> 1 when it moved a live word */
static int input(int pos, int16_t *w)
{
    const uint32_t now = bs_st.blocks[pos];
    if (now - last_frame > BS_AWAY || pos != s_pos) o_ok = 0;
    if (now - last_frame > BS_AWAY || pos != s_pos || bs_st.latch_pos != pos) bs_st.latch = 0;   /* the page was left */
    last_frame = now; s_pos = (uint8_t)pos; bs_st.drawn[pos] = now;
    const int sh = op1_shift_held(), was = sh_prev;
    sh_prev = (uint8_t)sh;
    if (sh && !was) { tap_t0 = now; tap_used = 0; }
    int moved = 0;
    if (bs_st.hold[pos]) {                              /* the turns since the last frame, as steps */
        int d[4], any = 0;
        for (int k = 0; k < 4; k++) { d[k] = page1_steps(w, k); if (d[k]) any = 1; }
        if (any) {
            if (sh) tap_used = 1;
            int16_t t[8];
            for (int i = 0; i < 8; i++) t[i] = bs_st.fw[pos][i];
            bs_ops o;
            bs_shift v;
            bs_words_of(&o, &v, t);
            const int ops = bs_st.ops[pos], shifted = sh || (bs_st.latch && bs_st.latch_pos == pos);
            for (int k = 0; k < 4; k++) {
                if (!d[k]) continue;
                if (ops && shifted) {                   /* rotate the slot, round */
                    const int m = bs_rot_max(o.op[k]) + 1;
                    o.rot[k] = (uint8_t)((((o.rot[k] + d[k]) % m) + m) % m);
                } else if (ops) {                       /* pick the slot's operator: OFF AND OR XOR MSK, no wrap */
                    int n = o.op[k] + d[k];
                    o.op[k] = (uint8_t)(n < 0 ? 0 : n > BS_NOPS - 1 ? BS_NOPS - 1 : n);
                    if (o.op[k] == BS_MSK) o.rot[k] &= 7;
                } else if (shifted) {                   /* step the Shift value: TIME FEEDBACK CLOCK MIX */
                    uint8_t *x = k == 0 ? &v.time : k == 1 ? &v.fb : k == 2 ? &v.clk : &v.mix;
                    const int top = k == 0 ? BS_NTIME - 1 : k == 2 ? BS_NCLK - 1 : BS_NPCT - 1;
                    int n = *x + d[k];
                    *x = (uint8_t)(n < 0 ? 0 : n > top ? top : n);
                }
            }
            bs_put(t, &o, &v);
            for (int i = 5; i < 8; i++) { bs_st.fw[pos][i] = t[i]; w[i] = t[i]; }   /* saved as they go */
            park(w);
            moved = 1;
        }
    }
    else if (orange_zone(w)) moved = 1;                 /* page 1 as it is: orange a value a detent */
    if (!sh && was && !tap_used && now - tap_t0 < BS_TAP) {   /* a tap: the latch on or off */
        if (bs_st.latch) bs_st.latch = 0;
        else { bs_st.latch_pos = (uint8_t)pos; bs_st.latch = 1; }
    }
    const int want = sh || bs_st.ops[pos] || (bs_st.latch && bs_st.latch_pos == pos);
    if (want && !bs_st.hold[pos]) {                     /* into hold: keep the real words, park the live ones */
        for (int i = 0; i < 8; i++) bs_st.fw[pos][i] = w[i];
        park(w); bs_st.hold[pos] = 1;
        return 1;
    }
    if (!want && bs_st.hold[pos]) {                     /* out of hold: the real words back */
        for (int i = 0; i < 4; i++) w[i] = bs_st.fw[pos][i];
        bs_st.hold[pos] = 0;
        return 1;
    }
    return moved;
}

/* words 5..7 decoded only when they change (0.9: 7 libgcc divisions and modulos a frame; the pattern is set after) */
static int16_t dc_w[3];
static uint8_t dc_ok, dc_op[4], dc_rot[4];
static bs_shift dc_sv;
static void words_of(bs_ops *o, bs_shift *v, const int16_t *w)
{
    if (!dc_ok || w[5] != dc_w[0] || w[6] != dc_w[1] || w[7] != dc_w[2]) {
        bs_ops a;
        bs_words_of(&a, &dc_sv, w);
        for (int k = 0; k < 4; k++) { dc_op[k] = a.op[k]; dc_rot[k] = a.rot[k]; }
        dc_w[0] = w[5]; dc_w[1] = w[6]; dc_w[2] = w[7]; dc_ok = 1;
    }
    for (int k = 0; k < 4; k++) { o->op[k] = dc_op[k]; o->rot[k] = dc_rot[k]; }
    v->time = dc_sv.time; v->fb = dc_sv.fb; v->clk = dc_sv.clk; v->mix = dc_sv.mix;
}

static uint32_t last_blocks;
static unsigned idle;
/* (0.11, Tim) OUT under load: while the core's frame governor is on (op1_gfx_heavy: audio near the block length) the
 * dots stand on the counter they showed, stepping every OUT_STEP blocks (~186 ms, even steps from the block count, not
 * cut short by other changes). The frames between are the same picture, so the core skips them and the kept part isn't
 * put back (~3.6-4.3k stores, ~105 cycles each). Not heavy: every frame afresh, as 0.10 */
#define OUT_STEP_SH 7                                   /* 128 blocks */
#ifdef OP1_HOST
__attribute__((weak)) int host_heavy;                   /* the tests' frame governor */
#define GFX_HEAVY() (host_heavy)
#else
#define GFX_HEAVY() (op1_gfx_heavy())
#endif
static uint32_t out_q;
static uint16_t out_c;
static uint8_t out_have, out_pos;
static uint16_t out_counter(int pos)
{
    const uint32_t q = bs_st.blocks[pos] >> OUT_STEP_SH;
    if (!GFX_HEAVY()) { out_have = 0; return bs_st.c[pos]; }
    if (!out_have || out_pos != pos || q != out_q) { out_c = bs_st.c[pos]; out_q = q; out_pos = (uint8_t)pos; out_have = 1; }
    return out_c;
}


static void screen_update(void *scr, int dt)
{
    LAP_BEGIN();
    op1_screen_draw(scr, dt);
    LAP(L_DRAW);
    void *r = op1_raster();
    segs();
    const int pos = op1_fx_screen_pos() % 3;
    int16_t *w = (int16_t *)op1_fx_knobs(pos);
    if (pos == OP1_FX_MASTER) mem_sync(w);
    else m_ok = 0;
    if (input(pos, w) && pos == OP1_FX_MASTER) mem_sync(w);

    const int hold = bs_st.hold[pos], ops = bs_st.ops[pos];
    const int sh = op1_shift_held() || (bs_st.latch && bs_st.latch_pos == pos);
    int16_t t[8];
    for (int i = 0; i < 8; i++) t[i] = hold ? bs_st.fw[pos][i] : w[i];
    int32_t q[4];
    for (int i = 0; i < 4; i++) q[i] = pq(t, i);
    bs_ops o;
    bs_shift sv;
    words_of(&o, &sv, t);
    o.pat = bs_st.blocks[pos] ? bs_st.pat[pos] : bs_pattern_q(q);   /* the dots: the pattern playing (an LFO's in it) */

    /* the effect isn't running (switched off): a veil and "fx off", as PLATE's (then nothing moves: the frame skip) */
    if (bs_st.blocks[pos] == last_blocks) idle++; else idle = 0;
    last_blocks = bs_st.blocks[pos];
    const int slow = bs_st.too_slow[pos];               /* (0.9) the guard stepped aside: the same veil, "too slow" */
    const int veil = idle > 3 || slow;
    const int page = ops ? 2 : sh ? 1 : 0;              /* 0.3 (Tim): the bits on page 1, the delay on Shift */

    /* the still part: kept, or drawn (0.9). Its signature: everything it shows comes from these */
    LAP(L_WORDS);
    sig_h = 0x811C9DC5u;
    sig((uint32_t)o.pat | (uint32_t)page << 16 | (uint32_t)sh << 18 | (uint32_t)ops << 19);
    for (int k = 0; k < 4; k++) sig((uint32_t)o.op[k] | (uint32_t)o.rot[k] << 8);
    sig((uint32_t)sv.time | (uint32_t)sv.fb << 8 | (uint32_t)sv.clk << 16 | (uint32_t)sv.mix << 24);
    sig((uint32_t)op1_dev_scale()); sig((uint32_t)op1_dev_xoff()); sig((uint32_t)op1_panel_rows(r));
#ifdef BS_CPU
    sig((uint32_t)bs_st.cpu_now[pos] | (uint32_t)bs_st.cpu_max[pos] << 16); sig(bs_st.scr_now);
    for (int i = 0; i < 4; i++) sig(bs_st.scr_lap[i]);
#endif
    const uint32_t S = sig_h;
#ifdef BS_CPU
    int put_now = 0;
#endif
    const int can = !STILL_OFF() && !veil;
    if (can && still_n >= 0 && S == still_sig && still_age < STILL_AGE) {
        if (op1_raster_live(r)) {                       /* (a record frame's pixels are thrown away) */
            LAP(L_SIG);
            put_runs(r, still, 0, (uint32_t)still_n, 1);
#ifdef BS_CPU
            put_now = 1;
#endif
        }
        still_age++;
        op1_screen_hash(scr, S);                        /* (the frame skip: these pixels aren't drawn through the raster) */
#ifdef OP1_HOST
        host_still_puts++;
#endif
    } else {
        still_n = -1;
        ntext(r, S_TITLE, 8, 5, 12, 0, "bitsy", C_WHITE);
#ifdef BS_CPU
        {   /* the timing build: thousands of cycles a block (peak of 256, peak since the settings moved), then the screen's
             * a frame: "31k 40k s25k" */
            /* (0.11c) "19 22 s5/80/450/30": render now and since, then the screen's laps (the core's draw call, the
             * words, the still part, OUT), each its least of 32 frames in thousands, "?" if never clean; smaller text */
            char cb[16], cs[24];                        /* (a text holds 15 characters: two texts) */
            sq_num(sq_cat(sq_num(cb, bs_st.cpu_now[pos], 1), " "), bs_st.cpu_max[pos], 1);
            char *e = sq_cat(cs, "s");
            for (int i = 0; i < 4; i++) {
                if (i) e = sq_cat(e, "/");
                const uint16_t v = bs_st.scr_lap[i];  /* (0.11d) "*": never clean, the least with sound in it */
                if (v == 0xFFFFu) e = sq_cat(e, "?");
                else {                          /* "d": the still part drawn in full every frame (never kept) */
                    e = sq_num(e, v & 0x3FFFu, 1);
                    if (v & 0x4000u) e = sq_cat(e, "d");
                    if (v & 0x8000u) e = sq_cat(e, "*");
                }
            }
            ntext(r, S_CPU, 52, 7, 9, 0, cb, C_LGREY);
            ntext(r, S_CPU2, 98, 7, 9, 0, cs, C_LGREY);
        }
#endif
        ntext(r, S_OPS, 191, 6, 11, 0, ops ? "operators" : "", C_ORANGE);
        ntext(r, S_OPS_D, 191, 6, 11, 0, ops ? "" : "operators", D_ORANGE);
        ntext(r, S_LT, 275, 7, 11, 0, "<", D_LGREY);    /* a unit low: the font's sits a hair high */
        ntext(r, S_PUSH, 281, 6, 11, 0, "push", D_LGREY);

        canvas(r, &o);

        char v[4][12];
        static const char *const names[2][4] = { { "11", "10", "01", "00" }, { "time", "feedback", "clock", "mix" } };
        if (page == 0) {
            for (int i = 0; i < 4; i++) bin4(v[i], (o.pat >> (12 - 4 * i)) & 15);   /* what plays, as the dots (0.4, */
                                                        /* Tim: an LFO's moves show in the text too) */
        } else if (page == 1) {
            sq_cat(v[0], bs_time_name[sv.time]); pct_step(v[1], sv.fb); clock_text(v[2], sv.clk); pct_step(v[3], sv.mix);
        } else {
            for (int i = 0; i < 4; i++) sq_num(sq_cat(v[i], "rot "), (uint32_t)(o.rot[i] & bs_rot_max(o.op[i])), 1);
        }
        for (int i = 0; i < 4; i++) {                   /* the Operators Page: a slot's operator bright unless OFF; */
            const int lit = page < 2 || o.op[i] != BS_OFF;   /* the rotations dim until Shift makes them the turn's (Tim) */
            const int vlit = page < 2 || sh;
            const char *n = page < 2 ? names[page][i] : bs_op_name[o.op[i]];
            ntext(r, S_NAME0 + i, COL_X[i], ROW_Y0, 11, 0, lit ? n : "", BRIGHT[i]);
            ntext(r, S_VAL0 + i, COL_X[i], ROW_Y1, 11, 0, vlit ? v[i] : "", BRIGHT[i]);
            ntext(r, S_NAMED0 + i, COL_X[i], ROW_Y0, 11, 0, lit ? "" : n, DIM[i]);
            ntext(r, S_VALD0 + i, COL_X[i], ROW_Y1, 11, 0, vlit ? "" : v[i], DIM[i]);
        }
        box(r, C_LGREY);
        if (can && S == still_prev && still_run >= 1 && S != still_fail && op1_raster_live(r)) {   /* the same three frames running: keep it */
            /* all of the page but OUT's dots (y 89..93, x 14..231): above them, the OUT label beside them, below them */
            int32_t n = keep_runs(r, still, STILL_WORDS, 0, px_of(OP1_Q10(2)), px_of(OP1_Q10(318)), row_of(OP1_Q10(1)), row_of(OP1_Q10(86)) - 1);
            n = keep_runs(r, still, STILL_WORDS, n, px_of(OP1_Q10(240)), px_of(OP1_Q10(318)), row_of(OP1_Q10(86)), row_of(OP1_Q10(97)) - 1);
            n = keep_runs(r, still, STILL_WORDS, n, px_of(OP1_Q10(2)), px_of(OP1_Q10(318)), row_of(OP1_Q10(97)), row_of(OP1_Q10(159)));
            if (n >= 0) { still_n = n; still_sig = S; still_age = 0; }
            else still_fail = S;                        /* (too many: not tried again for this picture) */
#ifdef OP1_HOST
            if (n >= 0) host_still_keeps++;
            if (n > host_still_max) host_still_max = n;
#endif
        }
    }
    still_run = S == still_prev ? (still_run < 255 ? still_run + 1 : 255) : 0; still_prev = S;

#ifdef BS_CPU
    if (put_now) LAP(L_HASH); else LAP(L_REDRAW);       /* (a drawn frame's lap isn't shown) */
#endif
    out_row(r, scr, &o, out_counter(pos));                   /* what moves (held in steps under load: 0.11) */
    if (veil) {
        sq_veil(r, 0, OP1_Q10(320), 0, OP1_Q10(160), C_VEIL);
        ntext(r, S_OFF, 160, 52, T_TITLE, 1, slow ? "too slow" : "fx off", C_WHITE);
    }
    LAP(L_REST);
}
#ifdef BS_CPU
static void screen_timed(void *scr, int dt)             /* the timing build: the screen's own cost a frame */
{
    static uint8_t n, have[LAPS], seen[LAPS];
    static uint32_t best[LAPS], raw[LAPS];
    screen_update(scr, dt);
    for (int i = 0; i < LAPS; i++) if (lap_ran[i]) {
        if (!seen[i] || lap_t[i] < raw[i]) { raw[i] = lap_t[i]; seen[i] = 1; }
        if (lap_ok[i] && (!have[i] || lap_t[i] < best[i])) { best[i] = lap_t[i]; have[i] = 1; }
    }
    if (++n >= 32) {                                    /* (0.11d) four readouts: the draw call, the words, the still */
        static const uint8_t g0[5] = { L_DRAW, L_WORDS, L_SIG, L_OUT0, L_REDRAW };   /* part's pieces, OUT's pieces */
        uint32_t sum = 0; int all = 1;
        for (int g = 0; g < 4; g++) {
            uint32_t s = 0; int ok = 1, any = 1;
            for (int i = g0[g]; i < g0[g + 1]; i++) { any &= seen[i]; ok &= have[i]; s += have[i] ? best[i] : raw[i]; }
            uint32_t drawn = 0;
            if (g == 2 && !any && seen[L_REDRAW]) {     /* never kept (an LFO on the bits): the full draw, "d" */
                any = 1; ok = have[L_REDRAW]; s = ok ? best[L_REDRAW] : raw[L_REDRAW]; drawn = 0x4000u;
            }
            all &= any; sum += s;
            uint32_t k = (s + 999) / 1000;
            if (k > 999) k = 999;
            bs_st.scr_lap[g] = (uint16_t)(!any ? 0xFFFFu : k | drawn | (ok ? 0u : 0x8000u));   /* 0x8000: sound in it ("*") */
        }
        for (int i = 0; i < LAPS; i++) have[i] = seen[i] = 0;
        sum = (sum + 999) / 1000;
        bs_st.scr_now = (uint16_t)(!all ? 0xFFFFu : sum > 0xFFFEu ? 0xFFFEu : sum);
        n = 0;
    }
}
#define SCREEN_FN screen_timed
#else
#define SCREEN_FN screen_update
#endif
#pragma GCC pop_options

const op1_screen_t BS_SCREEN_SYM = { screen_init, SCREEN_FN };
