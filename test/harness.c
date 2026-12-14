/* what the host mock (mock/harness/op1_host.h) leaves to Bitsy's test programs (from WOOF's): the core's globals, and the screen's
 * lines and texts logged to host_out (one line each, as Heaven's Gates' harness: opfont_render draws them) */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "op1_plugin.h"
int16_t host_sine[8192], host_vel[8], host_meter[3];
int host_fx_pos;
volatile int32_t host_tape_mode;
int16_t host_words[3][8];
volatile uint8_t op1_fx_page[3][4], op1_fx_wrap[3][4];
uint8_t host_shift_held;
FILE *host_out;
uint8_t host_r246_mem[0x100] __attribute__((aligned(4)));
int16_t host_big[3][1 << 19], host_scratch[3][88230];
uint32_t host_big_size = 1u << 20;
/* the host raster (0.9's still part reads its rows and pixels, from Heaven's Gates' harness): R246's { pixels, columns,
 * bytes per row, rows }; the pixels at host_rast_pix, 0 unless a test draws pixels (host_pixels) */
static uint32_t host_rast[4] = { 0, 200, 512, 400 };
uint16_t *host_rast_pix;
void *host_raster(void) { return host_rast; }
static uint16_t host_pix_mem[400 * 256];
void host_pixels(int on) { host_rast_pix = on ? host_pix_mem : 0; }
void host_pixels_clear(void) { memset(host_pix_mem, 0, sizeof host_pix_mem); }
/* a stand-in rasterizer (not R246's: only the same drawing in the same order must give the same pixels): lines as
 * rectangles of the width in device px, 4 x 4 samples a pixel, blended over what is there (so the order shows) */
long host_px_stores;                                    /* pixels the stand-in raster wrote */
static void host_blend(int x, int y, const uint8_t *c, double a)
{
    const int rows = op1_panel_rows(host_rast);
    if (x < 0 || x >= rows || y < 0 || y >= rows / 2 || a <= 0) return;
    if (a > 1) a = 1;
    host_px_stores++;
    uint16_t *d = &host_pix_mem[(rows - 1 - x) * 256 + y];
    const double al = a * c[3] / 255.0;
    int r = (*d >> 11) & 31, g = (*d >> 5) & 63, b = *d & 31;
    r = (int)(r + ((c[0] >> 3) - r) * al + 0.5); g = (int)(g + ((c[1] >> 2) - g) * al + 0.5); b = (int)(b + ((c[2] >> 3) - b) * al + 0.5);
    *d = (uint16_t)(r << 11 | g << 5 | b);
}
long host_nlines, host_ntexts;                          /* drawing calls, counted (0.9's speed pass) */
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c)
{
    (void)r; const op1_pt *p = a, *q = b;
    host_nlines++;
    if (host_out) fprintf(host_out, "%d %d %d %d %d %d %d %d %d\n", p->x, p->y, q->x, q->y, w, c[0], c[1], c[2], c[3]);
    if (!host_rast_pix) return;
    const double s = op1_dev_scale() / 1024.0, xo = op1_dev_xoff() / 1024.0;
    const double x0 = (p->x * s + xo * 1024) / 1024, y0 = p->y * s / 1024, x1 = (q->x * s + xo * 1024) / 1024, y1 = q->y * s / 1024;
    const double hw = w / 2048.0, dx = x1 - x0, dy = y1 - y0, l = sqrt(dx * dx + dy * dy);
    if (l <= 0) return;
    const double ux = dx / l, uy = dy / l;
    const int xa = (int)floor((x0 < x1 ? x0 : x1) - hw - 1), xb = (int)ceil((x0 > x1 ? x0 : x1) + hw + 1);
    const int ya = (int)floor((y0 < y1 ? y0 : y1) - hw - 1), yb = (int)ceil((y0 > y1 ? y0 : y1) + hw + 1);
    for (int x = xa; x <= xb; x++)
        for (int y = ya; y <= yb; y++) {
            int in = 0;
            for (int i = 0; i < 4; i++)
                for (int j = 0; j < 4; j++) {
                    const double ex = x + 0.125 + i * 0.25 - x0, ey = y + 0.125 + j * 0.25 - y0;
                    const double along = ex * ux + ey * uy, across = -ex * uy + ey * ux;
                    in += along >= 0 && along < l && across >= -hw && across < hw;
                }
            host_blend(x, y, c, in / 16.0);
        }
}
void host_text(int x, int y, int size, int align, const char *s, const uint8_t *c)
{
    host_ntexts++;
    if (host_out) fprintf(host_out, "TEXT %d %d %d %d %d %d %d %s\n", x, y, size, align, c[0], c[1], c[2], s);
    if (!host_rast_pix) return;
    const double sc = op1_dev_scale() / 1024.0;         /* each character a 5 x 7 block (the size's height), shaded by it */
    for (int k = 0; s[k]; k++) {
        const int X = (int)((x + k * 6 - (align ? 3 * (int)strlen(s) : 0)) * sc), Y = (int)(y * sc);
        const uint8_t cc[4] = { (uint8_t)(c[0] ^ (uint8_t)s[k]), (uint8_t)(c[1] | 8), (uint8_t)(c[2] ^ (uint8_t)(s[k] * 7)), 255 };
        for (int i = 0; i < 5; i++) for (int j = 0; j < (int)(size * sc); j++) if ((s[k] >> ((i + j) % 7)) & 1 || !j) host_blend(X + i, Y + j, cc, 1);
    }
}
