# Developing Bitsy

An effect for hundekraft on the original OP-1 (R246). Plugin id `bitsy`, file `bitsy.knl`. The user manual is [MANUAL.md](MANUAL.md); its page and PDF are built in `manual/`. The latest build is committed at the repository's root as `bitsy.knl`, replaced with each release.

Status: **0.8**, 2026-12-02: dim text at 65 % of bright (the cross-plugin rule; the dots keep the old ~40 % dims as `K_*`). 0.7: 0.6 made faster, bit-exact (`test/speed_dsp.c`, `speed_fx.c`). The host tests pass. On the OP-1: 0.1 "so far, so good" (Tim); 0.2 read 20 % CPU on the master effect; 0.3's nibble text didn't follow an LFO (fixed in 0.4); 0.5 tried (Tim: MSK at rotation 5 sounded better than 7, the 0.6 default).

## Layout

| Encoder | Turn | Shift + turn | Push |
|---|---|---|---|
| Blue | Bits 11 (pattern bits 15..12) | TIME: 1/64 .. 1/2 synced with triplets, then free 0.5 Hz .. 1 kHz | – |
| Green | Bits 10 | FEEDBACK 0..100 % (5 % steps) | – |
| White | Bits 01 | CLOCK 500 Hz .. 44.1 kHz (32 steps) | – |
| Orange | Bits 00 (bits 3..0) | MIX 0..100 % (5 % steps) | Operators Page |

The Operators Page: four slots, one a knob, applied blue first. A turn picks OFF, AND, OR, XOR or MSK (the same order on every knob, no wrap); Shift + turn rotates the slot's copy of the pattern (0..15, MSK 0..7 in pairs, round). The pattern is on page 1 so an LFO can play it (Tim, 0.3: an LFO modulates only page-1 knobs).

Defaults: pattern 0000 0000 0000 0000; slots AND, OR, XOR, MSK at rotations 0, 3, 11, 5; TIME 1/16, FEEDBACK 50 %, CLOCK 44.1 kHz, MIX 100 % (0.7, Tim: easier to hear what the bits do). With the pattern at 0000 MSK's mask is closed, so it starts as a clean delay.

## Files

| Path | What |
|---|---|
| `bitsy/bitsy.c` | The effect: buffers, the beat clock, decoding the words, hold's restore when the page is left |
| `bitsy/bs_dsp.c`, `.h` | The delay and the operators, plain C (host-compilable) |
| `bitsy/bs_fx.h` | State shared with the screen; the word layout and its helpers |
| `bitsy/bs_screen.c` | Header, dots, row, the Shift latch, hold and the Operators Page, `mem_sync` for the master's M1 / M2 |
| `bitsy/bs_tables.h` | From `test/gen_tables.py`: TIME's values and names, CLOCK's rates |
| `test/dsp_test.c`, `test/fx_test.c` | Host tests: the delay and operators (4,214 checks); the words, pages, latch and hold (37 checks) |
| `test/speed_dsp.c`, `test/speed_fx.c` | Old against new for a speed change: checksums of the delay's output and of the whole render over a sweep of settings (build lines at their tops) |
| `test/preview.c`, `test/bitsy_render.py` | The plugin's own screen code on the host, drawn in the OP-1 font |
| `test/readme_banner.py`, `test/readme_gifs.py` | The README's banner and GIFs (`media/`) |
| `test/mockup.py`, `test/mockup_slots.py` | The mockups the design was approved from |
| `manual/make_page.py` | The manual page in hundekraft's manual format; its text follows MANUAL.md (change both) |

## Words

- Words 0..3: the nibbles 11 10 01 00. Blue, green and white are `OP1_FX_STEPS(16)`. Orange takes the push (`OP1_PRESS_LATCH`, `op1_fx_page[pos][3]`, not saved) and a stepped knob can't, so it is fine, read in 16 zones; the screen moves it a zone a detent (`orange_zone`).
- Words 5..7: 45 bits, all Bitsy's (no `op1_fx_shift`; layout in `bs_fx.h`). S, 25 bits: the four slots, 72 states each (OFF / AND / OR / XOR x rotation 0..15, MSK x 0..7). T, 20 bits: TIME 0..58, FEEDBACK 0..20, CLOCK 0..31, MIX 0..20. Word 7 stays positive: R246 asserts on a negative word 7.
- Shift + turn is read by the screen. **Hold** (Shift held or latched, or the Operators Page open): the real words are kept in `bs_st.fw`, the live page-1 words are parked mid-range so a turn at a range's end still counts, and turns are read as steps from the park. Render plays `fw` plus whatever an LFO adds to page 1 (the params minus the live words), and puts `fw` back itself if no frame comes for 300 blocks (the page was left).
- The dots and the nibbles' text show the pattern render played (`bs_st.pat`), so an LFO's moves show in both.

## The delay

- Ring: 2^18 samples of `op1_fx_big` (else 2^16 of the FX scratch), written at CLOCK's rate, 12 bits a sample. TIME may use half of it, because the bent read reaches two TIMEs back: 2.97 s at full CLOCK.
- The counter runs through each TIME as 16 bits; read = write - L + (addr - counter) x L / 65536. The high bits jump by halves, quarters, eighths of TIME (rhythm), the low bits by samples (grit).
- The slots' constants (rotated patterns, masks) are worked out once a block. Each address bit is its counter bit kept, flipped or pinned, so the four slots fold into `a = (c & K) ^ X` (`K = addr(0) ^ addr(0xFFFF)`, `X = addr(0)`).
- CPU (squeezed 2026-12-02, bit-exact): every product 16 x 16, the state in registers, a loop copy per case (freeze, full CLOCK, the ring filled), words 5..7 decoded only when they change. The sample loop at the defaults went from about 155 instructions and 17 taken branches to 48 and none; render's libgcc divisions from 15 a block to 4 (the SDK's `op1_fx_param_q15`).
- Freeze: when every bit is pinned (`addr(0) == addr(0xFFFF)`, e.g. AND and OR at one rotation), recording stops and the last TIME loops.
- No interpolation and no filters: CLOCK aliases on purpose.

## Build

Needs the hundekraft 3.3.1 source / SDK and a Blackfin cross compiler (bfin-elf GCC 13.3.0, binutils 2.40 used here).

```sh
cp -r bitsy <hundekraft-source>/ext/kennel/synth_sdk/plugins/bitsy
cd <hundekraft-source>/ext/kennel
python3 tools/kennel/pack.py synth_sdk/plugins/bitsy -o build/bitsy.knl
```

Imports: `op1_fx_big`, `op1_fx_page`, `sq_num`, `sq_cat`.

## Tests and screens

```sh
cd test
SDK=<hundekraft-source>/ext/kennel/synth_sdk
cc -std=gnu99 -O1 -fsanitize=address,undefined -I../bitsy dsp_test.c ../bitsy/bs_dsp.c -o dsp_test && ./dsp_test
cc -std=gnu99 -DOP1_HOST -fsanitize=address,undefined -I mock -I ../bitsy -I $SDK fx_test.c harness.c ../bitsy/bitsy.c ../bitsy/bs_dsp.c ../bitsy/bs_screen.c -o fx_test && ./fx_test
cc -std=gnu99 -DOP1_HOST -I mock -I ../bitsy -I $SDK preview.c harness.c ../bitsy/bitsy.c ../bitsy/bs_dsp.c ../bitsy/bs_screen.c -lm -o preview
python3 bitsy_render.py --font <opfont.svg> --out <dir> --sheet sheet.png
```

The renderers read the OP-1's own font from your firmware (`content/display/opfont.svg` in the R246 image); it is never copied into this repository. `manual/make_page.py --font <opfont.svg> --pdf` renders the manual's screens and prints its PDF with Chrome.

## To check on the OP-1

- A Shift + turn reaching Bitsy without `op1_fx_shift` (it reads the page-1 word moving while Shift is held). If not, the latch still works: tap Shift, then turn.
- The slots surviving a sound change and a power cycle; the page-1 values coming back after Shift, the Operators Page, and leaving the page.
- One step a detent on FEEDBACK / CLOCK / MIX while held (estimated at 656 of 32768 a detent), and on orange's nibble.
- CPU on the master after 0.3's change (0.2 read 20 %).
- `op1_fx_big` giving the 512 KB ring.
