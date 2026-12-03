# Changelog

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
