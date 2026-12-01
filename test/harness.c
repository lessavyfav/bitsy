/* what the host mock (mock/harness/op1_host.h) leaves to Bitsy's test programs (from WOOF's): the core's globals, and the screen's
 * lines and texts logged to host_out (one line each, as Heaven's Gates' harness: opfont_render draws them) */
#include <stdio.h>
#include <string.h>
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
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c)
{
    (void)r; const op1_pt *p = a, *q = b;
    if (host_out) fprintf(host_out, "%d %d %d %d %d %d %d %d %d\n", p->x, p->y, q->x, q->y, w, c[0], c[1], c[2], c[3]);
}
void host_text(int x, int y, int size, int align, const char *s, const uint8_t *c)
{
    if (host_out) fprintf(host_out, "TEXT %d %d %d %d %d %d %d %s\n", x, y, size, align, c[0], c[1], c[2], s);
}
