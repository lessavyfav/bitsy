# Changelog

## 0.12 (2026-12-13)

- Lighter on the OP-1's screen: OUT's dots go back as kept pixels instead of being drawn. Measured on the OP-1 (0.11d), the 16 dots cost about 300k cycles a frame, nearly all in the OP-1's line drawing; kept, they are a few hundred stores (expected ~35-45k). Each dot's lit and unlit look is copied from the OP-1's own drawing the first time it shows, so the picture is pixel for pixel the same. Otherwise, as 0.11.

## 0.11 (2026-12-13, test build)

- Under a heavy load (when the OP-1 slows its screen down for the sound), OUT's dots step about 5 times a second instead of moving every frame. The frames in between are the same picture, so the OP-1 skips them: about four in five frames cost nothing. Knob turns and page changes still show at once. Otherwise, as 0.10.

## 0.10 (2026-12-13, test build)

- Lighter on the OP-1's screen: the kept part of the page goes back two pixels a store instead of one (a store to the screen costs about the same either way, ~105 cycles). About a third fewer stores a frame: ~3,600 instead of ~5,500 on the main page, ~4,000 instead of ~6,100 on the Operators Page. The picture pixel for pixel the same.

## 0.9 (2026-12-13, test build)

- Lighter on the OP-1's screen: the page keeps everything that stands still and redraws only OUT's dots, about 35 drawing calls a frame instead of 185 (the picture pixel for pixel the same). Under an LFO on the pattern it draws in full, as before.
- No divisions left in a frame: the dots' and the box's lines are worked out once for the panel, and the knob values and words 5..7 only when they change (about 500 library divisions a frame under an LFO before, none now; the picture the same).
- The delay reads one word of each memory line it is about to write, so its writes hit the cache instead of going out one at a time. The sound is bit for bit the same.
- A CPU guard (Chop And Punch 0.30): if the effect runs over 120k cycles a block for 16 blocks in a row, it steps aside (the sound passes through dry) and the page says "too slow", instead of the OP-1 muting it. It tries again as soon as TIME, CLOCK or FEEDBACK / MIX move. At normal settings it never trips, and the sound is bit for bit the same.
- A timing build, `bitsycpu.knl` (its own id, so both can be installed): the header shows the render's peak cost of the last 256 blocks, its peak since the settings last moved, and the screen's peak a frame, in thousands of cycles ("41k 41k s25k"). For measuring only.
- Fewer divisions in the audio: the four knob values are remembered while they hold still (4 library divisions a block before, 12 while Shift's values are parked; none now unless a knob moves), and decoding the Shift values and the slots on a turn uses multiplies instead of 14 library divisions. The sound is bit for bit the same.
- Orange's push no longer leaks to the next effect (found by Woof 0.22, Tim's photo 9): kennel keeps the push in one flag per track, shared by every effect there and never cleared, so a Bitsy with the Operators Page open left the next effect's push on (Woof's BYPASS lit). Bitsy now keeps the page's state itself and puts the flag back at once, and clears it when it loads. To the user it works as before.

## 0.8 (2026-12-02)

- Brighter dim text (Tim, every plugin): dim names, values, rotations and the header at 65 % of their bright colour, easy to read outside a dark room. The dots keep their darker off shade so on and off still stand apart.

## 0.7 (2026-12-02)

- MIX starts at 100 % (Tim): only the echoes, so it's easier to hear what the bits do.
- Faster: the delay's sample loop at the defaults went from about 155 instructions a sample to 48, and render's divisions from 15 a block to 4. The sound is bit-for-bit the same as 0.6.
- The manual has a worked example of how one pattern reaches every row, and seven recipes: Backwards, Backwards in slices, Beats in reverse order, Rolls, Skip ahead, Tempo crush and One nibble, two rows.

## 0.6 (2026-12-01)

- MSK's default rotation 5 (Tim: sounded better than 7).

## 0.5 (2026-12-01)

- New defaults (Tim): pattern 0000 (a clean delay), rotations 0, 3, 11 and 7, TIME 1/16, FEEDBACK 50 %, CLOCK 44k, MIX 50 %.
- MANUAL.md drafted.

## 0.4 (2026-12-01)

- TIME's synced values without the dotted ones: 1/64, 1/32T, 1/32, 1/16T, 1/16, 1/8T, 1/8, 1/4T, 1/4, 1/2T, 1/2.
- The nibbles' text follows an LFO, as the dots do.

## 0.3 (2026-12-01)

- The pages swapped (Tim): the pattern's nibbles on the knobs, so an LFO can play them; TIME, FEEDBACK, CLOCK and MIX on Shift (FEEDBACK and MIX in 5 % steps, CLOCK in 32).
- Orange moves one value a detent, as the stepped knobs.
- The dots show the pattern playing, an LFO's moves included.
- Less CPU: the slots worked out once a block, not every sample.

## 0.2 (2026-12-01)

- The Operators Page as four slots: each knob picks OFF, AND, OR, XOR or MSK (an operator can run twice), Shift + turn its rotation. Rotations dim until Shift.
- Rows in their knob's colour with a label naming the operator; the grid moved left. OUT in pure white.
- Shift + turn read by Bitsy itself; words 5..7 hold the pattern and slots (sounds saved with 0.1 read differently).
- The freeze now catches any slot mix that pins every bit.

## 0.1 (2026-12-01)

- First build: the delay, the four operators, the pattern on Shift, the Operators Page on orange's push, the Shift latch, the dots and the OUT row.

## 0.0 (2026-12-01)

- Started: concept and screen mockup (layout B) approved; nothing built yet.
