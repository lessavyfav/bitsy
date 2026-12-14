# Bitsy

*A lo-fi delay with its read head wired through logic gates.*

## What is this?

Bitsy is a delay. It records what you play into memory and plays it back a moment later. A plain delay reads the memory in order, a fixed time behind what's being recorded. Bitsy reads it out of order, and the order comes from bits.

**How it works.** Inside, a counter runs through each delay time as a 16-bit binary number, from 0000 0000 0000 0000 up to 1111 1111 1111 1111. Played straight, the counter is the read position: a clean echo. Bitsy runs the counter through up to four operators before it reads. Each operator compares the counter with a 16-bit pattern you set, bit by bit:

- **AND** keeps a bit only where the pattern has a 1. Clearing bits sends the read back to an earlier place, so parts repeat.
- **OR** sets a bit wherever the pattern has a 1. The read jumps ahead, so parts get skipped.
- **XOR** flips a bit wherever the pattern has a 1. Parts play in a scrambled order; with every bit flipped, the delay plays backwards.
- **MSK** (mask) decides where the operators before it are allowed to act. Where its bits are 0, the clean counter comes through.

The left bits count slowly and the right bits fast. Bending a left bit moves the read by half a delay time, a quarter, an eighth: you hear rhythmic jumps and stutters. Bending a right bit moves it by a few samples: you hear grit and buzz.

## Quick start

1. **Load it.** Shift + T3, pick **BITSY** as the effect on a synth or the drums, or on the master, and play. It starts as a clean 1/16 delay: the pattern is 0000 0000 0000 0000, so nothing gets bent. MIX starts at 100 %, so you hear only the echoes.
2. **Set the bits.** Turn the four knobs. Each sets 4 bits of the pattern, shown as 1s and 0s and as rows of dots. Turn blue for big rhythmic jumps, orange for grit.
3. **Set the delay.** Hold Shift, or tap it to keep it on, for TIME, FEEDBACK, CLOCK and MIX (see *The delay*).
4. **Change the operators.** Push orange for the Operators Page. Each knob picks what its row does: OFF, AND, OR, XOR or MSK. Hold Shift there to rotate them (see *The Operators Page*).
5. **Let an LFO play the bits.** Point an LFO at one of the four knobs. The bits change in time and so does the order of the echoes.

**The Main Page**

| | blue | green | white | orange |
|---|---|---|---|---|
| Turn | Bits 11 | Bits 10 | Bits 01 | Bits 00 |
| Shift + turn | Time | Feedback | Clock | Mix |
| Push | – | – | – | Operators Page |

**The Operators Page**

| | blue | green | white | orange |
|---|---|---|---|---|
| Turn | Slot 1 | Slot 2 | Slot 3 | Slot 4 |
| Shift + turn | ROT 1 | ROT 2 | ROT 3 | ROT 4 |
| Push | – | – | – | Main Page |

## The Main Page

The four knobs set the **pattern**, 16 bits in four groups of 4. Blue sets the left 4 (labelled 11, the high bits), orange the right 4 (00, the low bits). One click is one step: 0000, 0001, 0010 and on up to 1111.

The knobs are on the Main Page so an LFO can reach them. An LFO pointed at a knob changes those 4 bits as it moves, and the screen shows the bits as they play.

**Shift:** hold it, or tap it to keep the Shift row on until you tap it again. Leaving the page turns it off. The push still opens the Operators Page.

| Encoder | Turn | Shift + turn | Push |
|---|---|---|---|
| blue | Bits 11: the pattern's left 4 bits | TIME | – |
| green | Bits 10 | FEEDBACK | – |
| white | Bits 01 | CLOCK | – |
| orange | Bits 00: the right 4 bits | MIX | Operators Page |

Next to the title, OPERATORS lights up while the Operators Page is open.

## The dots

The dots show the bits. Each row has 16, left bit first, with a small gap every 4. A bright dot is a 1, a dim one a 0.

- The first four rows are the four slots, in their knob's colour: blue, green, white, orange. Each row is the pattern as that slot uses it, rotated by its own ROT. The label at the end names the slot's operator. A row that's OFF goes darker.
- An **MSK** row shows its mask, which lights in pairs.
- **OUT**, in white, is where the delay is reading right now. High bits step slowly and low bits flicker.

All the rows come from the one pattern. Turn one knob and every row changes: the same bits, rotated to a different place in each.

**An example.** Load Bitsy and turn green one click, to 0001. That's one bit in the pattern, and each row shows it somewhere else: AND (ROT 0) has it in the middle, OR (ROT 3) three places to the right, XOR (ROT 11) near the left, and MSK (ROT 5) opens its leftmost pair. Now follow the counter through the slots. AND keeps only its one bit and clears the rest. OR and XOR touch bits far from the left. MSK lets through only its open pair, the two leftmost bits, which AND cleared. Those two bits count the quarters of the delay time, so the first quarter plays four times. One click, a four-step roll.

## The delay

Hold or tap Shift on the Main Page.

- **TIME** is the delay time. All the way left is 1/64, the shortest synced value; turning right goes through 1/32T, 1/32, 1/16T, 1/16, 1/8T, 1/8, 1/4T, 1/4, 1/2T and 1/2. They follow the OP-1's tempo. Past 1/2 come free times, shown in Hz, from 0.5 Hz (a 2-second delay) up to 1 kHz (1 ms). Up there the delay turns into a pitched buzz.
- **FEEDBACK** sends the echoes back in, 0 to 100 % in 5 % steps. At 100 % they ring a long time without running away. The bent read goes round the loop too, so the jumps pile up on each pass.
- **CLOCK** is the delay's sample rate, from 44K down to 500 Hz in 32 steps. Lower rates alias and get grainy, like a sampler run slow. TIME stays the same length at any clock.
- **MIX** is the echoes against the dry sound, 0 to 100 % in 5 % steps. It starts at 100 %: only the echoes, so you hear exactly what the bits do. Turn it down to bring the dry sound back.

Everything Bitsy records is cut to 12 bits on the way in.

## The Operators Page

Push orange for the Operators Page. OPERATORS lights up. Push orange again for the Main Page.

Bitsy has four operator slots, one per knob, applied in order: blue first, orange last. Turn a knob to pick its slot's operator. Turned all the way left it's OFF, then AND, OR, XOR and MSK, in the same order on every knob. They start as AND, OR, XOR, MSK.

The same operator can sit in more than one slot. Two ORs at different rotations set more bits than one. Two XORs at the same rotation cancel out.

**Shift + turn** rotates a slot's copy of the pattern. The bits slide right, and the ones that fall off come back on the left. ROT goes from 0 to 15, and MSK from 0 to 7, because it rotates in pairs. The rotations stay dim until Shift is held or tapped on.

| Encoder | Turn | Shift + turn | Push |
|---|---|---|---|
| blue | Slot 1: OFF, AND, OR, XOR or MSK | ROT 1 | – |
| green | Slot 2 | ROT 2 | – |
| white | Slot 3 | ROT 3 | – |
| orange | Slot 4 | ROT 4 | Main Page |

## The operators

- **AND** turns bits off where the pattern has a 0. The read falls back, and short pieces repeat: stutters on the left bits, a rough buzz on the right ones.
- **OR** turns bits on where the pattern has a 1. The read jumps forward and pieces are skipped.
- **XOR** flips bits where the pattern has a 1. Pieces swap places. The left bits flip whole halves and quarters of the delay; with all 16 bits flipped it plays backwards.
- **MSK** builds a mask from the pattern. Each pair of bits with a 1 in it opens; the rest stay closed. In an open pair the earlier slots' work comes through, and in a closed pair the clean counter does. Put MSK last to choose which part of the address gets bent. With the pattern at 0000 every pair is closed, which is why Bitsy starts clean.

ROT gives each slot its own view of the same pattern. A pattern with bits only on the left becomes a pattern with bits on the right after a rotation of 8.

## The freeze

When the slots fix every bit, the read would stand on one spot, for example AND and OR at the same rotation with MSK off. Bitsy turns that into a freeze instead: it stops recording and loops the last delay time until a slot or the pattern changes.

## Recipes

Each starts from Bitsy as it loads: AND, OR, XOR and MSK at ROT 0, 3, 11 and 5. Set the slots on the Operators Page, then the bits on the Main Page. FEEDBACK at 0 makes each one easier to hear; turn it up after.

**Backwards.** Turn blue, green and orange to OFF, so only white's XOR is left. Set all four nibbles to 1111. XOR flips every bit of the counter, so the delay reads each delay time from its end to its start. With every bit set, ROT makes no difference.

**Backwards in slices.** From *Backwards*, Shift + turn white's ROT to 0. Now turn blue down. At 0111 each half plays backwards, at 0011 each quarter, at 0001 each eighth, at 0000 each sixteenth, all in their usual order. Turn green to 0000 too and the slices are a 256th of the delay time: a grainy, backwards buzz.

**Beats in reverse order.** White's XOR alone at ROT 0, as in *Backwards in slices*, with the pattern 1111 0000 0000 0000. The sixteenths come in reverse order, but each one plays forwards. Blue at 1000 swaps the two halves, 0100 swaps neighbouring quarters and 1100 plays the quarters last to first. Next to *Backwards in slices* this is the whole idea of the nibbles: the left bits set the order, the right bits the direction. Flip them all and you get *Backwards*.

**Rolls.** Turn green, white and orange to OFF, leaving blue's AND at ROT 0. Set green, white and orange to 1111 and use blue as the roll. At 0111 the first half plays twice, at 0011 the first quarter four times, at 0001 the first eighth eight times, at 0000 the first sixteenth sixteen times. The values in between nest: 0101 plays sixteenths 1 2 1 2 5 6 5 6, twice. Point an LFO at blue and the rolls speed up and slow down in time.

**Skip ahead.** The mirror of *Rolls*: only green's OR on, Shift + turned to ROT 0, the pattern 1000 0000 0000 0000. The second half plays twice. At 1100 the last quarter plays four times.

**Tempo crush.** As in *Rolls*, only blue's AND, at ROT 0. Set blue and green to 1111, white and orange to 0000. The right bits are cleared, so the read holds each sample for a 256th of the delay time: at 1/16 and 120 BPM, about 2 kHz. Unlike CLOCK this follows TIME: a longer TIME crushes coarser. Orange alone at 0000 is subtler; try it with TIME at 1/2.

**One nibble, two rows.** Set blue and orange to OFF, green to XOR at ROT 4 and white to XOR at ROT 0. Set the pattern to 1100 0000 0000 0000. White plays the quarters last to first. Green gets the same two bits four places lower, so inside each sixteenth its four short pieces play last to first too: a stuttering shuffle, and both follow blue. Shift + turn green's ROT to 8 for smaller pieces or 12 for grit. Back at 0 the two XORs cancel and the delay is clean: an easy bypass.

## Where this comes from

**AND, OR and XOR** are the logic gates every digital circuit is built from. In the 1960s and 70s they came a few to a chip, wired into counters, address decoders and whole computers.

A **shift register** is a row of these switches that passes its bits along one place on each clock tick. Fed back into itself, it made the hiss of the noise channels in the Atari, NES and Commodore 64.

Programmers of 8- and 16-bit computers used the same operators on every byte: AND with a **mask** to clear bits, OR to set them, XOR to flip them. Draw a cursor with XOR and drawing it again erases it. Processors like the 6502 and Z80 could also rotate a byte's bits, which is what Bitsy's ROT does to the pattern.

None of this was made for sound, until musicians started pointing it at audio. Bitsy is an homage to the circuit benders who shorted the chips in toys and keyboards, to the demo-scene coders who wrote one-line programs that play their own arithmetic as 8-bit audio (bytebeat), and to plug-in developers like Sonic Charge, whose Permut8 is a big inspiration. Bitsy brings the confusion of binary computing to befuddle artists on the OP-1.

## Good to know

- Bitsy needs hundekraft 3.3.1 or newer.
- On the master it works on the mono sum, as the OP-1's own mono effects do.
- A bent read can reach back two delay times, so the longest TIME is about 3 seconds. At very slow tempos the longest synced values stop there.
- If the OP-1 ever runs short of time for the sound, Bitsy steps aside: the sound passes through dry and the page says TOO SLOW. It tries again as soon as TIME, CLOCK, FEEDBACK or MIX moves. At normal settings this doesn't happen.
- In a heavy set, when the OP-1 slows its screen down to keep the sound going, OUT's dots move a few times a second instead of every frame. Turns and page changes still show at once.
