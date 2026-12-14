/* minimal host mock for Bitsy's tests and screen preview (from WOOF's, from Heaven's Gates') (the SDK's own harness/op1_host.h is not in the
 * source bundle); op1_plugin.h includes it with -DOP1_HOST. The test programs define what is extern here (harness.c). */
#ifndef BS_OP1_HOST_H
#define BS_OP1_HOST_H
#include <stdint.h>
#include <stdlib.h>
void host_line(void *r, const void *a, const void *b, int32_t w, const uint8_t *c);
extern int16_t host_sine[8192];
#define OP1_SINE_TABLE host_sine
#define OP1_VOICE_BASE 0
#define OP1_VOICE_VEL host_vel
extern int16_t host_vel[8];
#define op1_node_set_transform(node, m9) ((void)(node), (void)(m9))
void *host_raster(void);                                /* { pixels (host: host_rast_pix), columns, 512, rows } */
#define op1_raster() host_raster()
#define op1_raster_line(r, p0, p1, w, c) host_line((r), (p0), (p1), (w), (c))
#define op1_screen_draw(scr, dt) ((void)(scr), (void)(dt))
/* the FX words of positions 0..2 (page-1 knobs as 0..32767, as op1_fx_param_q15 / op1_fx_knobs_live give them) */
extern int host_fx_pos;
extern int16_t host_words[3][8];
extern int16_t host_meter[3];
#define OP1_FX_MASTER 2
#define op1_fx_screen_pos() (host_fx_pos)
static inline const int16_t *op1_fx_knobs(int pos) { return host_words[pos % 3]; }
static inline void op1_fx_knobs_live(int16_t out[4]) { for (int i = 0; i < 4; i++) out[i] = host_words[host_fx_pos % 3][i]; }
static inline int32_t op1_fx_param_q15(const int16_t *p, int i) { return p[i] < 0 ? 0 : p[i]; }
static inline volatile int16_t *op1_fx_meter(int pos) { return (volatile int16_t *)&host_meter[pos % 3]; }
/* the FX buffers: the big lease (host_big_size 0: none) and the scratch */
extern int16_t host_big[3][1 << 19], host_scratch[3][88230];
extern uint32_t host_big_size;
static inline void *op1_fx_big(int pos, uint32_t *size) { *size = host_big_size; return host_big_size ? host_big[pos % 3] : 0; }
static inline void *op1_fx_scratch(int pos) { return host_scratch[pos % 3]; }
#endif
