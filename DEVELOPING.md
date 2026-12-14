# Developing Bitsy

An effect for hundekraft on the original OP-1 (R246). Plugin id `bitsy`, file `bitsy.knl`. The user manual is [MANUAL.md](MANUAL.md); its page and PDF are built in `manual/`. The latest build is committed at the repository's root as `bitsy.knl`, replaced with each release.

Status: **0.12**, 2026-12-13 (release, `build/bitsy.knl`, timing `build/cpu/bitsy.knl`): OUT's dots kept as pixels; on Tim's OP-1 the screen ~700k to ~470-500k a frame, dots "Same as before". **0.11** (`build/0.11/`): OUT held in steps under load (Tim). **0.10** (`build/0.10/`): the kept part put back two pixels a store, exact. **0.9** (`build/0.9/`), 2026-12-13 (test build, not on the OP-1 yet): the still part kept (screen) and the ring pre-touched (delay), both exact; a CPU guard and the `bitsycpu` timing build. **0.8**, 2026-12-02: dim text at 65 % of bright (the cross-plugin rule; the dots keep the old ~40 % dims as `K_*`). 0.7: 0.6 made faster, bit-exact (`test/speed_dsp.c`, `speed_fx.c`). The host tests pass. On the OP-1: 0.1 "so far, so good" (Tim); 0.2 read 20 % CPU on the master effect; 0.3's nibble text didn't follow an LFO (fixed in 0.4); 0.5 tried (Tim: MSK at rotation 5 sounded better than 7, the 0.6 default).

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
| `test/store_test.c` | Framebuffer stores a drawn frame (0.10): kept pixels put back as 16-bit and 32-bit stores, the stand-in raster's writes, lit pixels, calls, for main, Operators, Shift and off |
| `test/still_test.c` | Old against new for a drawing change: each frame's pixel hash on the stand-in raster (`harness.c`) over scripted runs (idle, lfo, turns, ops, latch, off, panel, record), and the drawing calls a frame |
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

Imports: `op1_fx_big`, `op1_fx_page`, `sq_num`, `sq_cat`, `op1_screen_hash`.

The timing build (`bitsycpu/`: two wrapper files that `#define BS_CPU 1` and their own symbols, then `#include` the real source) packs from a folder holding both:

```sh
mkdir <kennel>/synth_sdk/plugins/bitsycpu
cp bitsy/* bitsycpu/* <kennel>/synth_sdk/plugins/bitsycpu/
python3 tools/kennel/pack.py synth_sdk/plugins/bitsycpu -o build/bitsycpu.knl
```

0.12: `bitsy.knl` 20,868 B (.bss 57,196: 6 KB of OUT pictures), sha256 8d9b5daf; timing build 0.12 `cpu/bitsy.knl` 24,732 B, 8cb05b77 (the readout as 0.11d). 0.11 (`build/0.11/`): `bitsy.knl` 20,100 B; imports `op1_gfx_heavy` too. Timing build 0.11d (`build/0.11d/cpu/`, version "0.11d", 23,832 B, sha256 52e26fdc; 0.11c's in `build/0.11c/cpu/`, 0.11b's in `build/0.11b/cpu/`, 0.11's in `build/0.11/cpu/`): the screen readout in four laps shown apart (below). 0.10: `bitsy.knl` 19,788 B (.bss 50,912), `cpu/bitsy.knl` 20,724 B. 0.9: `bitsy.knl` 19,576 B (.bss 42,720), `bitsycpu.knl` and `cpu/bitsy.knl` 20,528 B (`build/0.9/`).

Tim (2026-12-13): the timing build also comes under Bitsy's own id, so hundekraft sees it as another version of bitsy (`build/cpu/bitsy.knl`). `bitsycpu/same-id/plugin.json` is Bitsy's with `"cflags": ["-DBS_CPU=1"]`; copy `bitsy/*` into `plugins/bitsy/`, put that plugin.json over it, pack to `build/cpu/bitsy.knl`, then copy the normal source back. Same name, symbols, defaults and words, so the two share saved settings (the first 96 header bytes are identical).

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
- 0.9: `bitsycpu` numbers at the defaults, at CLOCK down, and with an LFO on the pattern (the render's and the screen's peaks); the guard never showing "too slow" in normal use.

## Screen cost (0.9)

- 0.8 drew the whole page every frame: 160 dot bars, 8 box lines, 17 texts (185 calls), and OUT's dots move every frame the effect runs, so the core's frame skip never held it.
- 0.9 keeps the still part (everything but OUT's dots) as lit pixel runs once the same signature holds 3 frames (Heaven's Gates 0.47's `still_keep` / `still_put`, three rectangles around OUT's dots), puts it back and draws OUT (32 bars). Signature: the pattern, slots, Shift values, page, Shift, the panel. Only in a live frame; dropped under the FX OFF veil; redrawn every 90 frames. 32 KB of `.bss` (host peak 9.4k of 16,384 words).
- Host, 420-frame runs: idle 34.5 calls a frame on average, turns 45, Operators Page 43, latch 40, LFO on the pattern 182 (nothing stands still). Pixel-identical to 0.8 in every run, still part on and off (`still_test.c`; a deliberately broken keep shows as different), and the real-font scenes match 0.8's.
- Divisions (0.9, Woof 0.17's bar tables): `sq_vbar` / `sq_linemin` call `sq_unit`, a libgcc division by the panel's scale, so the 160 dot bars and the box cost ~490 a frame, plus 7 for words 5..7 and 4 for `op1_fx_param_q15`. Now `segs()` keeps each dot bar's and box side's raster line (`seg_vbar` / `seg_linemin`: the SDK's steps, ending in the line) and rebuilds them when `op1_dev_scale` / `op1_dev_xoff` change; `words_of` decodes 5..7 when they change; `pq` and `park_word` remember the knob values (keyed on the raw word and its range row, filled at boot). A steady frame divides nowhere (was ~499 under an LFO, ~107 with the still part kept); left: a turn's rotation modulo, an orange detent, `raw_of` on a turn, CLOCK's text on a full Shift-page draw. Calls unchanged (182 under an LFO: a dot is two bars, no neighbours to merge). .bss 42,220.
- The delay: `touch_ring` reads a word of each 32-byte line the block will write (the big lease is pool SDRAM; the cache doesn't allocate on a write miss). Estimate: up to 64 lone stores (~100 cycles each) a block become ~4 line fills. Not measured on the OP-1.

## CPU guard (0.9)

- Chop And Punch 0.30's lesson: kennel mutes an FX after 64 blocks over its budget (193k). `render` reads CYCLES at its start and end (2 reads a block); 16 blocks in a row over `BS_SLOW` (120k) set `too_slow` for that slot and save words 5..7. While set, the block is left as it came in (dry) and the page's veil says "too slow". A move of words 5..7 (TIME, CLOCK, FEEDBACK / MIX) clears it and the delay runs again. One block under resets the count. On the host `host_cycles` stands in (`fx_test.c`: 110k never trips, 15 over not yet, 16 trips, dry out, "too slow", a word 5 move runs again, 10 over / 1 under / 10 over doesn't trip).
- Exact: with the guard in, `still_test` (8 runs, still part on and off), `speed_fx` and `speed_dsp` checksums, `dsp_test` and the 12 real-font scenes all match 0.8.
- Spreading big clears over blocks (Chop And Punch's third lesson) doesn't apply: Bitsy never clears its ring; reads are gated by how much has been written, and `init` only sets pointers.
- Chop And Punch 0.30's five speed lessons (`docs/chopunch-speed-pass.md`), checked with `bfin-elf-objdump -dlr` and `loops.py`:
  1. Divisions in per-frame loops: done in the second pass (`segs()`).
  2. Fixed divisors folded back into signed libgcc calls: `bs_words_of` (14 a decode), FEEDBACK / MIX's scaling, `pct_step` and `clock_text` called `___divsi3` / `___modsi3` though their operands are unsigned, because GCC knew the range. `BS_U(x)` (an empty asm, Heaven's Gates' `div_range`) hides the range, and they became multiplies (`___umulsi3_highpart` in the screen). The number text itself is the core's `sq_num`.
  4. A block-rate division: no step or bar maths (TIME's beat length is a multiply and a shift; its reciprocal only when TIME moves). The one left was `op1_fx_param_q15`, a division by the knob's range, 4 a block (12 parked). `kq()` keeps two answers a knob for each slot, keyed on the raw word and the range row (the screen's `pq`, its own copy for the audio thread). A planted bug in the key is caught by `speed_fx` and `fx_test`.
  5. Calls inside sample loops: none. All six `run()` variants are `LSETUP` loops (41–67 instructions); `plan_of` and the TIME reciprocal sit outside them.
- Left in the audio: `pos %= 3` in `fx_init`, and `op1_fx_param_q15` when a knob moves. In the screen: the turn's rotation modulo, an orange detent, `pq` on a move, and the core's `sq_vbar` steps in `seg_*` when the panel scale changes.
- Orange's push flag (0.9; Woof 0.22's photo 9): `op1_fx_page[pos][3]` is the FX position's, flipped by the dispatcher on a push (`^= 1`, dispatcher.c), shared by every FX that sits there and never cleared; the dispatcher reads it only for knobs 0..2. Bitsy now keeps `bs_st.ops[pos]`: `render` takes a push (flag set: flag to 0, `ops` flips), `fx_init` clears both, leaving the page closes `ops`. So the flag is 0 except for up to one block after a push, and a swap leaves nothing behind. The screen sees a push a block later than before (1.45 ms). `still_test`'s push now comes before the frame's blocks; with it, every frame of all 8 runs matches 0.8. `fx_test` checks the flag back at 0, a stale flag at load, a reload with the page open.
- `BS_CPU` (the timing build only): each block's cost, a peak over 256 blocks shown as `cpu_now`, `cpu_max` since words 0..3 or 5..7 last moved, and `screen_timed` around `screen_update` keeps the screen's peak a frame of the last 32 (`scr_now`). Drawn as "Nk Nk sNk" at x 52 in the header, light grey.

## Screen stores, rest, block cost (0.10 audit, host)

- **Stores** (KNOWLEDGE: ~105-112 cycles each, write-through; R246 clears the raster before every drawn frame, so every drawn frame puts the kept part back; a frame whose hash holds is skipped whole). OUT's dots change every frame the effect runs, so every frame is drawn. Real-font pages at device scale (opfont_render at 1.25, 400 x 200): main 5,795 lit, 5,467 kept; Operators 6,126 kept; Shift 6,418 kept; OUT's dots ~330 live. Host stand-in (`store_test.c`): main 4,162 put / 514 raster, Operators 4,755 / 521, Shift 4,780 / 529, off 0 (veil, skipped).
- **0.10, exact: two pixels a store.** `still_keep` widens each run to whole 32-bit words, taking a black neighbour that is inside the same keep rectangle (black in the picture, written by nothing else), and lays the pixels 32-bit aligned (a 0xFFFF filler word); `still_put` copies pairs (`[P++] = R`). Stores = the words the picture touches: real font main 5,467 -> 3,628, Operators 6,126 -> 4,026, Shift 6,418 -> 4,262 (~190-225k cycles a drawn frame fewer); host 4,162 -> 3,080. `STILL_WORDS` 16,384 -> 20,480 (real-font pages need up to ~14.6k words now). Proof: still_test 8 runs on and off against 0.8, real-font scenes, a planted wrong pair caught in 6 of 6 runs. The lone odd first pixel never happens (every odd start finds its neighbour inside), so that branch is untested.
- **0.11 (Tim: "Build the OUT hold under heavy load too"):** while `op1_gfx_heavy()`, `out_counter()` keeps the counter OUT showed and takes a new one when `blocks >> 7` moves (128 blocks, ~186 ms: even steps, as Sketch+ 0.46 learned from 0.45's uneven ones; another change on the page redraws but keeps the step). Repeated frames are skipped by the core, nothing put back. Host (`store_test`, a frame every 23 blocks): 46-47 of 260 frames drawn under load against 232-260. Not heavy: every frame afresh, still_test identical to 0.8. `host_heavy` is the tests' governor.
- **Rest:** with the effect switched off kennel doesn't call render (nothing runs; the screen's veil holds, frame skipped). On silence the tail never reaches 0: the ring's 12-bit floor (`v & ~15`) rounds toward minus infinity, so a decayed tail sits at -16 and the output at -8 forever (50 % mix; `tail.c` probe, 20 s). So no exact rest. Not exact (for Tim): round the ring toward zero (the tail ends at 0, a -72 dB offset gone; the tail differs by under one 12-bit step), then skip blocks once the input is silent and the ring's reach is all zero.
- **Block cost (static; the timing build will measure):** the six `run()` loops are 41-67 instructions a sample (2.6-4.3k a block) plus ring reads that may miss the cache (up to 64 a block, ~200-350 cycles each, ~19k worst); the rest of render ~1-2k. Estimated worst ~25-30k of 193k. Per block but only changing with the slots: `plan_of` + two `addr_of` (~160 instructions, under 0.1 % of the budget, not worth a memo). No signed divisions by constants per block, no clears (init only sets pointers).

## Measured on the OP-1 (Tim, 2026-12-13, timing build 0.11)

- Render: 16-18k cycles a block (the last 256), peaks 18-23k since a change, on the Operators Page, the Shift page (TIME 1/16, FEEDBACK 50 %, CLOCK 24k, MIX 100 %) and the main page (pattern 0000): 9-12 % of 193k. "it's all good".
- The screen's "s" number read 3,536k-44,170k: wrong. 0.11 timed the whole screen call with CYCLES, so every audio block that came in meanwhile (all plugins') counted, and over 65,535k it wrapped. 0.11b times three laps (the words; the still part; OUT and the veil), leaves out a lap an audio block came into (`bs_st.audio`, counted by every render call, timing build only), keeps each lap's least of 32 frames and shows their sum, "s?" when a lap never ran clean, capped at 65,534k (`test/lap_test.c`, a host clock). The normal 0.11 is byte for byte the same.
- 0.11b on the OP-1 (Tim): render 17-19k, peaks 22k; screen s665k main, s675-687k Operators, "s?" on about half the photos. 0.11c shows the laps apart, smaller text in two pieces (a text holds 15 characters): "19 22" then "s<core>/<words>/<still part>/<OUT>", each its least of 32 frames in thousands (capped at 999), "?" for a lap never clean. The core's lap is `op1_screen_draw`; the words lap is input, `mem_sync`, `pq`, `words_of`; the still part is the signature and the put (or the full draw and a keep); OUT is its 32 bars and the veil.
- 0.11c on the OP-1 (Tim, 14 photos, main and Operators pages): every one "s8/10/?/?" or "s8/8/?/?": the core's draw call ~8k, the words 8-10k a frame; the still part and OUT never clean in 32 frames. The put (~3,600-4,000 stores, ~400k) is longer than the room between two audio blocks with the sound running, so a whole-put lap always has one in it. 0.11d times the put in 8 pieces (by its words) and OUT in 4 (4 dots each), each piece its least clean time of 32 frames, summed: "s<core>/<words>/<still>/<OUT>". A piece never clean counts its least time with sound in it and the number gets "*" (an upper bound); a still part never kept (an LFO on the bits) shows the full draw with "d". `test/lap_test.c`: 17k from 1/1/10/5 laps, starred when every lap is interrupted, "d" when never kept. The normal 0.11 is byte for byte the same; the timing build's pictures match 0.11c's in 7 of 8 still_test scenes (the LFO one differs only in its readout).
- 0.11d on the OP-1 (Tim, 15 photos): all clean. Operators s8/10/407-410/290-309 (~720k a frame), main s8/8/388-390/289-301 (~690k); render 17-19k, peaks 26k. Kept picture ~400k (~110 a store); OUT ~290-300k for ~500-700 pixels in 32 `sq_rline` calls, so ~7k a call is the line code, not the stores.
- 0.12 keeps OUT's dots too (`out_row`): each dot's lit and unlit pictures as runs (`keep_runs`, the still part's keep given its own buffer `outk`, 3,072 words), taken from the raster the first time each is drawn on a live frame (the dot's box, 5 units each side, inside the band the still part leaves out: dots are 4 units across, 13 apart), put back with `put_runs`; dropped when scale, offset or panel rows change; the put feeds `op1_screen_hash` with OUT's bits. Host: 33 calls a frame to 1, put 3,080 to 3,284 stores on the main page (~204 for OUT, the device scale ~1.3x that). still_test 16 of 16 against 0.8 (a plant that drops two words of one dot caught in 8 of 8), 12 real-font scenes as manual/img, fx_test and lap_test pass. Not yet on the OP-1.
- 0.12 on the OP-1 (Tim, 2 photos, timing build): OUT 25k (was ~290-300k); Operators s8/11/453/25, main s8/8/428/25. The kept picture ~40k above 0.11d's, unexplained. OUT's dots look and move as before (Tim: "Same as before").

