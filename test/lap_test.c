/* the timing build's screen readout (0.11b): laps, interrupted ones left out, least of 32, capped. Build with -DBS_CPU=1 */
#include <stdio.h>
#include <string.h>
#include "op1_plugin.h"
#include "bs_fx.h"
extern const op1_screen_t SCREEN_bitsy;
extern int16_t host_words[3][8];
void host_pixels(int on);
uint32_t host_lap_step, host_lap_irq;   /* (overrides the weak ones) */
int main(void)
{
    const int16_t d[8] = { 23552, 5120, 13312, 19456, 0, 11944, 28443, 25998 };
    for (int i = 0; i < 8; i++) host_words[0][i] = d[i];
    FX_bitsy.init(0); SCREEN_bitsy.init(0);
    host_pixels(1);                                     /* (0.11d) pixels, so the still part is kept and put */
    int16_t b[64]; memset(b, 0, sizeof b);
    host_lap_step = 1000;                               /* each lap reads 1000 (0.11d): draw 1, words 1, still 10, OUT 5 */
    for (int f = 0; f < 64; f++) { FX_bitsy.render(0, b, host_words[0]); SCREEN_bitsy.update(0, 33); }
    printf("clean laps: s%uk %u/%u/%u/%u (want 17k 1/1/10/5)\n", bs_st.scr_now, bs_st.scr_lap[0], bs_st.scr_lap[1], bs_st.scr_lap[2], bs_st.scr_lap[3]);
    for (int f = 0; f < 64; f++) { FX_bitsy.render(0, b, host_words[0]); bs_st.audio += f & 1; SCREEN_bitsy.update(0, 33); }
    printf("audio between frames only: s%uk (want 17k)\n", bs_st.scr_now);
    host_lap_irq = 1;
    for (int f = 0; f < 64; f++) { FX_bitsy.render(0, b, host_words[0]); SCREEN_bitsy.update(0, 33); }
    printf("every lap interrupted: %04x %04x %04x %04x (want 8001 8001 800a 8005: starred)\n", bs_st.scr_lap[0], bs_st.scr_lap[1], bs_st.scr_lap[2], bs_st.scr_lap[3]);
    host_lap_irq = 0; host_lap_step = 90000000;
    for (int f = 0; f < 64; f++) { FX_bitsy.render(0, b, host_words[0]); SCREEN_bitsy.update(0, 33); }
    printf("huge laps: s%uk (capped, no wrap)\n", bs_st.scr_now);
    host_lap_step = 1000;                               /* (0.11d) the bits move every frame: never kept, the full draw "d" */
    for (int f = 0; f < 64; f++) { host_words[0][0] = (int16_t)(f & 1 ? 30000 : 0); FX_bitsy.render(0, b, host_words[0]); SCREEN_bitsy.update(0, 33); }
    printf("never kept: still %04x (want 4001: 1k, drawn)\n", bs_st.scr_lap[2]);
    return 0;
}
