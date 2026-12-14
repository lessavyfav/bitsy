<p align="center">
  <img src="media/banner.gif" alt="Bitsy, a lo-fi delay for the OP-1 with its read head wired through logic gates, in four clips: set the bits (two LFOs playing the pattern), pick the operators (XOR, OR, AND, OFF, MSK), crush the clock (44K down to 1.8K) and play it backwards (green at 1111 with XOR alone)" width="100%">
</p>

<p align="center">
  <a href="https://github.com/lessavyfav/bitsy/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/lessavyfav/bitsy?style=flat-square&label=release&color=698EFF"></a>
  <img alt="Original OP-1 with hundekraft 3.3.1 or newer" src="https://img.shields.io/badge/OP--1-hundekraft_3.3.1+-00ED95?style=flat-square">
  <a href="LICENSE"><img alt="License: GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-E8E8EE?style=flat-square"></a>
</p>

<h3 align="center">A lo-fi delay for the original OP-1, its read head wired through logic gates</h3>

<p align="center">
  Pick <b>BITSY</b> as the effect and it plays your sound back out of order:<br>
  a 16-bit counter runs through AND, OR, XOR and MSK before every read,<br>
  so the echoes stutter, skip, flip and buzz in time with the bits you set.
</p>

<p align="center">
  An effect plugin by <a href="https://github.com/lessavyfav">lessavyfav</a>, an original design.<br>
  For the original OP-1 with <a href="https://hundekraft.github.io/op1-workshop/">hundekraft</a> 3.3.1 or newer.
</p>

<p align="center">
  <a href="https://github.com/lessavyfav/bitsy/releases/latest/download/bitsy.knl"><img alt="Download bitsy.knl" src="https://img.shields.io/badge/download-bitsy.knl-FF5B37?style=for-the-badge"></a>
  &nbsp;
  <a href="https://github.com/lessavyfav/bitsy/releases/latest/download/bitsy-manual.pdf"><img alt="Download the manual (PDF)" src="https://img.shields.io/badge/manual-PDF-698EFF?style=for-the-badge"></a>
</p>

<br>

<table>
  <tr>
    <td width="50%" valign="top">
      <img src="media/lfo.gif" alt="The Main Page with two LFOs on blue and white: the nibbles change, every row follows">
      <p><b>Set the bits.</b> The four knobs set a 16-bit pattern, 4 bits each. Left bits make rhythmic jumps, right bits grit. Point an LFO at a knob and it plays them.</p>
    </td>
    <td width="50%" valign="top">
      <img src="media/slots.gif" alt="The Operators Page: white's slot turned through XOR, OR, AND, OFF and MSK">
      <p><b>Pick the operators.</b> Push orange for four slots, one a knob: OFF, AND, OR, XOR or MSK, any of them twice. Shift + turn rotates each one's copy of the pattern.</p>
    </td>
  </tr>
  <tr>
    <td width="50%" valign="top">
      <img src="manual/img/bitsy-shift.png" alt="Shift held: TIME 1/16, FEEDBACK 50 %, CLOCK 44K, MIX 100 %">
      <p><b>Set the delay.</b> Hold Shift for TIME (1/64 to 1/2 synced, or 0.5 Hz to 1 kHz free), FEEDBACK, CLOCK down to 500 Hz for aliasing, and MIX.</p>
    </td>
    <td width="50%" valign="top">
      <img src="manual/img/bitsy-freeze.png" alt="AND and OR at the same rotation: OUT stands still, the freeze">
      <p><b>Freeze.</b> When the slots pin every bit, Bitsy stops recording and loops the last delay time.</p>
    </td>
  </tr>
</table>

## Install

1. Download [`bitsy.knl`](https://github.com/lessavyfav/bitsy/releases/latest/download/bitsy.knl) (the latest build is also in this repo: [`bitsy.knl`](bitsy.knl)).
2. In the [hundekraft workshop](https://hundekraft.github.io/op1-workshop/), add it under **Your plugins**, press **Review changes** and send it to the OP-1. Then press **T1** on the OP-1.
3. On a synth or drum sound, press Shift + **T3** and pick **BITSY**, or pick it as the master effect. It starts as a clean 1/16 delay, MIX at 100 % so you hear only the echoes: turn a knob to bend it.

It needs an original OP-1 running hundekraft 3.3.1 or newer.

## The knobs

**The Main Page**

| | 🔵 blue | 🟢 green | ⚪ white | 🟠 orange |
|---|---|---|---|---|
| **Turn** | Bits 11 | Bits 10 | Bits 01 | Bits 00 |
| **Shift + turn** | Time | Feedback | Clock | Mix |
| **Push** | | | | Operators Page |

**The Operators Page**

| | 🔵 blue | 🟢 green | ⚪ white | 🟠 orange |
|---|---|---|---|---|
| **Turn** | Slot 1 | Slot 2 | Slot 3 | Slot 4 |
| **Shift + turn** | ROT 1 | ROT 2 | ROT 3 | ROT 4 |
| **Push** | | | | Main Page |

Shift works held, or tap it to keep the Shift row on until you tap it again.

## Good to know

- **The operators:** AND clears bits, so pieces repeat. OR sets them, so pieces get skipped. XOR flips them, so pieces swap places, and with every bit flipped the delay plays backwards. MSK chooses which pairs of bits the slots before it may bend.
- **The dots:** a row per slot in its knob's colour, each the pattern at its own rotation; OUT, in white, is where the delay reads right now.
- **CLOCK** is the delay's own sample rate. Turned down it aliases and grains, and TIME stays the same length.
- **On the master** Bitsy works on the mono sum, as the OP-1's own mono effects do.
- **TOO SLOW:** if the OP-1 ever runs short of time for the sound, Bitsy passes it through dry until TIME, CLOCK, FEEDBACK or MIX moves. At normal settings this doesn't happen.

## More

- **The manual:** download [the PDF](https://github.com/lessavyfav/bitsy/releases/latest/download/bitsy-manual.pdf), and the same text is in [MANUAL.md](MANUAL.md), with what bit mangling is and where it comes from.
- **Building it, the tests and how it works:** [DEVELOPING.md](DEVELOPING.md).

## License

GPL-3.0-or-later with the OP-1 firmware permission (see [LICENSE](LICENSE) and [NOTICE](NOTICE)). By lessavyfav. Built on hundekraft's kennel SDK. Not affiliated with Teenage Engineering, hundekraft or Sonic Charge.
