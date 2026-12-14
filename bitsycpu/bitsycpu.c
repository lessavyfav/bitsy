/* bitsycpu: Bitsy with a CPU readout, for measuring on the OP-1 (0.9; Chop And Punch's barcpu). The header shows, in
 * thousands of cycles, the render's peak of the last 256 blocks, its peak since the settings last moved, and the
 * screen's peak a frame of the last 32: "31k 40k s25k". The same source as bitsy: packing copies ../bitsy/ in beside
 * this file (DEVELOPING.md "bitsycpu"). Its own id, so both can be installed; load one at a time to measure */
#define BS_CPU 1
#define BS_FX_SYM FX_bitsycpu
#define BS_SCREEN_SYM SCREEN_bitsycpu
#include "bitsy.c"
