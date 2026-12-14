# Bitsy's manual page in the hundekraft manual's format (its manual.css, encoder cards, figures and key images,
# GPL-3.0 from hundekraft.github.io/op1-workshop), laid out as Heaven's Gates' page (landscape A4, a section a page,
# text left, knobs and screens right). The screens come from the plugin's own screen code (test/bitsy_render.py).
# The text follows ../MANUAL.md; change both together.
# Run from manual/: python3 make_page.py [--font <opfont.svg>] [--pdf] [--rev r1]
#   --font renders the screens into img/ first (needs the firmware's opfont.svg; the font itself is never copied)
#   --pdf  prints index.html to "Bitsy <version> manual[ <rev>].pdf" with Chrome
import argparse, html, json, os, subprocess
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(HERE)
VERSION = json.load(open(os.path.join(ROOT, 'bitsy', 'plugin.json')))['version']

def key(name, alt=None): return '<img class="okey" src="keys/%s.png" alt="%s" title="%s">' % (name, alt or name, alt or name)
def chipkey(name): return '<span class="okey okey-text" title="%s">%s</span>' % (name, name)
SHIFT, T3 = chipkey('Shift'), chipkey('T3')
def enc(c, name): return '<span class="enc enc-%s">%s</span>' % (c, name)
B, G, W, O = enc('b', 'blue'), enc('g', 'green'), enc('w', 'white'), enc('o', 'orange')
S = '<b>Shift</b>'
DASH = '<span class="none">–</span>'

FIG = [0]
def fig(img, alt, cap):
    FIG[0] += 1
    return ('<figure class="screen"><img src="img/%s" width="752" height="376" alt="%s"><figcaption><b>Fig. %d</b> %s'
            '</figcaption></figure>' % (img, html.escape(alt), FIG[0], cap))

def card(c, name, does, shift=None, push=None):
    s = '<div class="enccard"><img class="knobcap" src="keys/knob-%s.png" alt=""><div><b>%s</b><p>%s</p>' % (c, name, does)
    if shift: s += '<p class="shift"><b>%s + turn:</b> %s</p>' % (SHIFT, shift)
    if push: s += '<p class="push"><b>Push:</b> %s</p>' % push
    return s + '</div></div>'

def sheet(title, left, right, anchor='', cls=''):
    return ('<section class="sheet %s"><h4%s>%s</h4><div class="cols"><div class="l">%s</div><div class="r">%s</div></div></section>'
            % (cls, ' id="%s"' % anchor if anchor else '', title, left, right))

def glance(title, rows):
    h = '<div class="glance"><h5>%s</h5><table><colgroup><col class="g0"><col><col><col><col></colgroup><thead><tr><th></th>' % title
    h += ''.join('<th>%s</th>' % e for e in (B, G, W, O)) + '</tr></thead><tbody>'
    for name, cells in rows:
        h += '<tr><th>%s</th>%s</tr>' % (name, ''.join('<td>%s</td>' % (c or DASH) for c in cells))
    return h + '</tbody></table></div>'

def table(head, rows, cls=''):
    h = '<div class="table"><table class="%s"><thead><tr>%s</tr></thead><tbody>' % (cls, ''.join('<th>%s</th>' % x for x in head))
    for r in rows: h += '<tr>%s</tr>' % ''.join('<td>%s</td>' % (c or DASH) for c in r)
    return h + '</tbody></table></div>'

def bits(v, cls=''):                                    # 16 bits as dots, a gap every 4 (the screen's rows)
    cells = ''.join('<i class="%s"></i>%s' % ('on' if (v >> (15 - i)) & 1 else '', '<b></b>' if i % 4 == 3 and i < 15 else '')
                    for i in range(16))
    return '<span class="bits %s">%s</span>' % (cls, cells)

def demo():                                             # one counter value through AND, OR and XOR with one pattern
    c, p = 0b1011_0110_1100_0011, 0b1111_0000_0011_1100
    rows = [('Counter', c, '', 'where a plain delay reads'), ('Pattern', p, 'pat', 'what you set on the knobs'),
            ('AND', c & p, 'b', 'bits kept only under a 1: reads further back'),
            ('OR', c | p, 'g', 'bits set under every 1: reads further ahead'),
            ('XOR', c ^ p, 'w', 'bits flipped under every 1: reads somewhere else')]
    h = '<table class="bitdemo"><tbody>'
    for name, v, cls, why in rows:
        h += '<tr><th>%s</th><td>%s</td><td>%s</td></tr>' % (name, bits(v, cls), why)
    return h + '</tbody></table>'

def circuit():                                          # one bit of Bitsy in logic gates (r3: replaces r2's shift register,
    FIG[0] += 1                                         # which Bitsy doesn't contain)
    ink, soft = '#1d1d1b', '#8a8c84'
    L = lambda pts, c=ink, w=1.4: '<polyline points="%s" fill="none" stroke="%s" stroke-width="%s" stroke-linejoin="round"/>' % (' '.join('%g,%g' % p for p in pts), c, w)
    T = lambda x, y, t, a='start', cls='lbl': '<text x="%g" y="%g" class="%s" text-anchor="%s">%s</text>' % (x, y, cls, a, t)
    dot = lambda x, y: '<circle cx="%g" cy="%g" r="2.4" fill="%s"/>' % (x, y, ink)
    g = []
    CB, PB = 92, 112                                     # the counter's and the pattern's wires, run down past the gates
    g += [T(10, 24, 'COUNTER BIT'), L([(10, 34), (CB, 34), (CB, 226)]), T(10, 206, 'PATTERN BIT'), L([(10, 212), (PB, 212), (PB, 62)])]
    gates = (('AND', 70, '1 if both are 1'), ('OR', 120, '1 if either is 1'), ('XOR', 170, '1 if they differ'))
    for name, y, says in gates:                          # each gate: the counter's bit on top, the pattern's below
        x = 150
        g += [L([(CB, y - 8), (x + (2 if name != 'AND' else 0), y - 8)]), dot(CB, y - 8),
              L([(PB, y + 8), (x + (2 if name != 'AND' else 0), y + 8)]), dot(PB, y + 8)]
        if name == 'AND':
            g.append('<path d="M%g,%g h18 a15,15 0 0 1 0,30 h-18 z" fill="#fff" stroke="%s" stroke-width="1.4"/>' % (x, y - 15, ink))
        else:
            g.append('<path d="M%g,%g q12,15 0,30 q26,0 38,-15 q-12,-15 -38,-15 z" fill="#fff" stroke="%s" stroke-width="1.4"/>' % (x - 4, y - 15, ink))
            if name == 'XOR': g.append('<path d="M%g,%g q12,15 0,30" fill="none" stroke="%s" stroke-width="1.4"/>' % (x - 10, y - 15, ink))
        g += [T(x + 8, y + 4, name, 'start', 'gate'), T(x + 44, y + 13, says, 'start', 'say'), L([(x + 34, y), (268, y)])]
    # the slot: picks one of the gates, or OFF (the counter's own bit)
    g += [L([(CB, 34), (268, 34)]), '<rect x="268" y="20" width="34" height="168" rx="3" fill="#fff" stroke="%s" stroke-width="1.4"/>' % ink]
    for t, y in (('OFF', 34), ('AND', 70), ('OR', 120), ('XOR', 170)): g.append(T(272, y + 3, t, 'start', 'pin'))
    g.append(T(285, 14, 'SLOT', 'middle'))
    # MSK: a switch between the bent bit and the clean counter bit, set by the mask's bit
    g += [L([(302, 104), (346, 104)]), L([(CB, 226), (330, 226), (330, 132), (346, 132)]),
          '<path d="M346,90 L374,102 L374,134 L346,146 Z" fill="#fff" stroke="%s" stroke-width="1.4"/>' % ink,
          T(350, 107, '1', 'start', 'pin'), T(350, 135, '0', 'start', 'pin'), T(360, 84, 'MSK', 'middle'),
          L([(360, 140), (360, 204)], soft, 1.2), T(366, 204, 'MASK BIT'), T(306, 99, 'BENT', 'start', 'say'),
          T(250, 221, 'CLEAN', 'end', 'say'), L([(374, 118), (452, 118)]), T(452, 110, 'READ BIT', 'end')]
    svg = ('<svg class="circuit" viewBox="0 0 460 238" role="img" aria-label="One bit of Bitsy: the counter bit and the pattern bit '
           'into AND, OR and XOR gates; the slot picks one or OFF; MSK switches between that and the clean counter bit">'
           '<style>.pin{font:600 9px ui-monospace,Menlo,monospace;fill:%s}.gate{font:700 9px ui-monospace,Menlo,monospace;fill:%s}'
           '.lbl{font:600 9px ui-monospace,Menlo,monospace;letter-spacing:.08em;fill:%s}.say{font:italic 9px -apple-system,Helvetica,sans-serif;fill:%s}'
           '</style>%s</svg>' % (ink, ink, soft, soft, ''.join(g)))
    return ('<figure class="screen diagram">%s<figcaption><b>Fig. %d</b> One bit of Bitsy in logic gates. The slot picks AND, OR, XOR '
            'or OFF; an MSK slot then lets the bent bit or the clean one through. Bitsy does this for all 16 bits, four slots '
            'in a row, on every sample it reads.</figcaption></figure>' % (svg, FIG[0]))

def quick():
    main = glance('The Main Page', [
        ('Turn', ('Bits 11', 'Bits 10', 'Bits 01', 'Bits 00')),
        (SHIFT + ' + turn', ('Time', 'Feedback', 'Clock', 'Mix')),
        ('Push', ('', '', '', 'Operators Page'))])
    ops = glance('The Operators Page', [
        ('Turn', ('Slot 1', 'Slot 2', 'Slot 3', 'Slot 4')),
        (SHIFT + ' + turn', ('ROT 1', 'ROT 2', 'ROT 3', 'ROT 4')),
        ('Push', ('', '', '', 'Main Page'))])
    cards = [
        ('Load it', f'{SHIFT} + {T3}, pick <b class="in">bitsy</b> as the effect on a synth or the drums, or on the master, and play. It starts as a clean 1/16 delay: the pattern is 0000 0000 0000 0000, so nothing gets bent. MIX starts at 100 %, so you hear only the echoes.'),
        ('Set the bits', f'Turn the four knobs. Each sets 4 bits of the pattern, shown as 1s and 0s and as rows of dots. Turn {B} for big rhythmic jumps, {O} for grit.'),
        ('Set the delay', f'Hold {SHIFT}, or tap it to keep it on, for TIME, FEEDBACK, CLOCK and MIX (see <em>The delay</em>).'),
        ('Change the operators', f'Push {O} for the Operators Page. Each knob picks what its row does: OFF, AND, OR, XOR or MSK. Hold {SHIFT} there to rotate them (see <em>The Operators Page</em>).'),
        ('Let an LFO play the bits', 'Point an LFO at one of the four knobs. The bits change in time and so does the order of the echoes.')]
    lis = ''.join('<li><b>%s</b><p>%s</p></li>' % c for c in cards)
    return f"""<section class="hg-quick">
<h4 id="quick">Quick start</h4>
<ol class="qs-steps">{lis}</ol>
<div class="maps">{main}{ops}</div>
</section>"""

def page():
    FIG[0] = 0
    what1 = sheet('What is this?', f"""
<p class="lede">Bitsy is a delay. It records what you play into memory and plays it back a moment later. A plain delay reads the memory in order, a fixed time behind what's being recorded. Bitsy reads it out of order, and the order comes from bits.</p>
<p><b>How it works.</b> Inside, a counter runs through each delay time as a 16-bit binary number, from 0000 0000 0000 0000 up to 1111 1111 1111 1111. Played straight, the counter is the read position: a clean echo. Bitsy runs the counter through up to four operators before it reads. Each operator compares the counter with a 16-bit pattern you set, bit by bit:</p>
<ul class="tight"><li><b>AND</b> keeps a bit only where the pattern has a 1. Clearing bits sends the read back to an earlier place, so parts repeat.</li>
<li><b>OR</b> sets a bit wherever the pattern has a 1. The read jumps ahead, so parts get skipped.</li>
<li><b>XOR</b> flips a bit wherever the pattern has a 1. Parts play in a scrambled order; with every bit flipped, the delay plays backwards.</li>
<li><b>MSK</b> (mask) decides where the operators before it are allowed to act. Where its bits are 0, the clean counter comes through.</li></ul>
<p>The left bits count slowly and the right bits fast. Bending a left bit moves the read by half a delay time, a quarter, an eighth: you hear rhythmic jumps and stutters. Bending a right bit moves it by a few samples: you hear grit and buzz.</p>""",
        '<div class="demo"><h5>One moment, three operators</h5>' + demo() + '</div>'
        + fig('bitsy-main.png', 'The Main Page: rows of dots for AND, OR, XOR and MSK, the white OUT row, and the four nibbles 1011 0010 0110 1001.', 'The bits on the screen: one row a slot, OUT in white.'), 'what', 'first')
    main_page = sheet('The Main Page', f"""
<p class="lede">The four knobs set the <b>pattern</b>, 16 bits in four groups of 4. {B} sets the left 4 (labelled 11, the high bits), {O} the right 4 (00, the low bits). One click is one step: 0000, 0001, 0010 and on up to 1111.</p>
<p class="loadline"><em>Load</em>{SHIFT} <span>+</span> {T3} <span>pick</span> <b>bitsy</b> <span>on a synth, the drums or the master</span></p>
<p>The knobs are on the Main Page so an LFO can reach them. An LFO pointed at a knob changes those 4 bits as it moves, and the screen shows the bits as they play.</p>
<p><b>{S}:</b> hold it, or tap it to keep the {S} row on until you tap it again. Leaving the page turns it off. The push still opens the Operators Page.</p>
<p>Next to the title, OPERATORS lights up while the Operators Page is open. Bitsy needs hundekraft 3.3.1 or newer.</p>
{fig('bitsy-default.png', 'The Main Page as it loads: all four nibbles 0000, the rows dim, OUT counting.', 'As it loads: 0000 everywhere, a clean delay.')}""",
        '<div class="enccards">'
        + card('b', 'Bits 11', "The pattern's left 4 bits: big rhythmic jumps.", 'TIME')
        + card('g', 'Bits 10', 'The next 4.', 'FEEDBACK')
        + card('w', 'Bits 01', 'The next 4.', 'CLOCK')
        + card('o', 'Bits 00', "The right 4 bits: grit.", 'MIX', 'Operators Page')
        + '</div>', 'main')
    dots = sheet('The dots', f"""
<p>The dots show the bits. Each row has 16, left bit first, with a small gap every 4. A bright dot is a 1, a dim one a 0.</p>
<ul class="tight"><li>The first four rows are the four slots, in their knob's colour: blue, green, white, orange. Each row is the pattern as that slot uses it, rotated by its own ROT. The label at the end names the slot's operator. A row that's OFF goes darker.</li>
<li>An <b>MSK</b> row shows its mask, which lights in pairs.</li>
<li><b>OUT</b>, in white, is where the delay is reading right now. High bits step slowly and low bits flicker.</li></ul>
<p>All the rows come from the one pattern. Turn one knob and every row changes: the same bits, rotated to a different place in each.</p>
<p><b>An example.</b> Load Bitsy and turn {G} one click, to 0001. That's one bit in the pattern, and each row shows it somewhere else: AND (ROT 0) has it in the middle, OR (ROT 3) three places to the right, XOR (ROT 11) near the left, and MSK (ROT 5) opens its leftmost pair. Now follow the counter through the slots. AND keeps only its one bit and clears the rest. OR and XOR touch bits far from the left. MSK lets through only its open pair, the two leftmost bits, which AND cleared. Those two bits count the quarters of the delay time, so the first quarter plays four times. One click, a four-step roll.</p>""",
        fig('bitsy-main.png', 'A pattern of 1011 0010 0110 1001 seen through AND, OR, XOR and MSK at their own rotations.', 'One pattern, four rotations.')
        + fig('bitsy-r-example.png', 'Green at 0001 from the defaults: the one bit sits in a different place on each row; MSK opens its leftmost pair.', 'Green at 0001: one bit, four places.')
        + fig('bitsy-lfo.png', 'An LFO on blue and white: the nibbles read 1000 and 1011 and the rows follow.', 'An LFO on blue and white: the bits move with it.'), 'dots', 'figs3')
    delay = sheet('The delay', f"""
<p>Hold or tap {S} on the Main Page.</p>
<ul class="tight"><li><b>TIME</b> is the delay time. All the way left is 1/64, the shortest synced value; turning right goes through 1/32T, 1/32, 1/16T, 1/16, 1/8T, 1/8, 1/4T, 1/4, 1/2T and 1/2. They follow the OP-1's tempo. Past 1/2 come free times, shown in Hz, from 0.5 Hz (a 2-second delay) up to 1 kHz (1 ms). Up there the delay turns into a pitched buzz.</li>
<li><b>FEEDBACK</b> sends the echoes back in, 0 to 100 % in 5 % steps. At 100 % they ring a long time without running away. The bent read goes round the loop too, so the jumps pile up on each pass.</li>
<li><b>CLOCK</b> is the delay's sample rate, from 44K down to 500 Hz in 32 steps. Lower rates alias and get grainy, like a sampler run slow. TIME stays the same length at any clock.</li>
<li><b>MIX</b> is the echoes against the dry sound, 0 to 100 % in 5 % steps. It starts at 100 %: only the echoes, so you hear exactly what the bits do. Turn it down to bring the dry sound back.</li></ul>
<p>Everything Bitsy records is cut to 12 bits on the way in.</p>""",
        fig('bitsy-shift.png', 'Shift held: TIME 1/16, FEEDBACK 50 %, CLOCK 44K, MIX 100 %.', 'Shift held: the delay as it loads.')
        + fig('bitsy-free.png', 'Shift held with TIME past 1/2: 34 HZ.', 'A free TIME: 34 Hz.')
        + fig('bitsy-lofi.png', 'Shift held with CLOCK at 1.8K.', 'CLOCK turned down to 1.8K.'), 'delay', 'figs3')
    opsp = sheet('The Operators Page', f"""
<p>Push {O} for the Operators Page. OPERATORS lights up. Push {O} again for the Main Page.</p>
<p>Bitsy has four operator slots, one per knob, applied in order: {B} first, {O} last. Turn a knob to pick its slot's operator. Turned all the way left it's OFF, then AND, OR, XOR and MSK, in the same order on every knob. They start as AND, OR, XOR, MSK.</p>
<p>The same operator can sit in more than one slot. Two ORs at different rotations set more bits than one. Two XORs at the same rotation cancel out.</p>
<p><b>{S} + turn</b> rotates a slot's copy of the pattern. The bits slide right, and the ones that fall off come back on the left. ROT goes from 0 to 15, and MSK from 0 to 7, because it rotates in pairs. The rotations stay dim until {S} is held or tapped on.</p>
""" + table(['Encoder', 'Turn', 'Shift + turn', 'Push'], [
    [B, 'Slot 1: OFF, AND, OR, XOR or MSK', 'ROT 1', ''],
    [G, 'Slot 2', 'ROT 2', ''],
    [W, 'Slot 3', 'ROT 3', ''],
    [O, 'Slot 4', 'ROT 4', 'Main Page']], 'encs'),
        fig('bitsy-ops.png', 'The Operators Page: AND, OR, XOR, MSK with their rotations dim.', 'The Operators Page: the rotations dim until Shift.')
        + fig('bitsy-ops-shift.png', 'The Operators Page with Shift held: the rotations lit.', 'Shift held: the rotations lit for turning.'), 'ops', 'figs2')
    opers = sheet('The operators', """
<ul class="tight"><li><b>AND</b> turns bits off where the pattern has a 0. The read falls back, and short pieces repeat: stutters on the left bits, a rough buzz on the right ones.</li>
<li><b>OR</b> turns bits on where the pattern has a 1. The read jumps forward and pieces are skipped.</li>
<li><b>XOR</b> flips bits where the pattern has a 1. Pieces swap places. The left bits flip whole halves and quarters of the delay; with all 16 bits flipped it plays backwards.</li>
<li><b>MSK</b> builds a mask from the pattern. Each pair of bits with a 1 in it opens; the rest stay closed. In an open pair the earlier slots' work comes through, and in a closed pair the clean counter does. Put MSK last to choose which part of the address gets bent. With the pattern at 0000 every pair is closed, which is why Bitsy starts clean.</li></ul>
<p>ROT gives each slot its own view of the same pattern. A pattern with bits only on the left becomes a pattern with bits on the right after a rotation of 8.</p>""",
        fig('bitsy-twice.png', 'White set to OR: OR twice, at rotations 3 and 9.', 'OR twice: white turned from XOR to OR.')
        + fig('bitsy-offs.png', 'Green and orange set to OFF: their rows go dark.', 'Green and orange OFF.'), 'operators', 'figs2')
    freeze = sheet('The freeze', """
<p>When the slots fix every bit, the read would stand on one spot, for example AND and OR at the same rotation with MSK off. Bitsy turns that into a freeze instead: it stops recording and loops the last delay time until a slot or the pattern changes.</p>""",
        fig('bitsy-freeze.png', 'AND and OR at rotation 5, XOR and MSK OFF: OUT stands still.', 'AND and OR at one rotation: the freeze.')
        + fig('bitsy-clean.png', 'All four slots OFF: a clean delay.', 'All OFF: a clean delay.'), 'freeze', 'figs2')
    recipes1 = sheet('Recipes', f"""
<p>Each starts from Bitsy as it loads: AND, OR, XOR and MSK at ROT 0, 3, 11 and 5. Set the slots on the Operators Page, then the bits on the Main Page. FEEDBACK at 0 makes each one easier to hear; turn it up after.</p>
<p><b>Backwards.</b> Turn {B}, {G} and {O} to OFF, so only {W}'s XOR is left. Set all four nibbles to 1111. XOR flips every bit of the counter, so the delay reads each delay time from its end to its start. With every bit set, ROT makes no difference.</p>
<p><b>Backwards in slices.</b> From <em>Backwards</em>, {S} + turn {W}'s ROT to 0. Now turn {B} down. At 0111 each half plays backwards, at 0011 each quarter, at 0001 each eighth, at 0000 each sixteenth, all in their usual order. Turn {G} to 0000 too and the slices are a 256th of the delay time: a grainy, backwards buzz.</p>
<p><b>Beats in reverse order.</b> {W}'s XOR alone at ROT 0, as in <em>Backwards in slices</em>, with the pattern 1111 0000 0000 0000. The sixteenths come in reverse order, but each one plays forwards. {B} at 1000 swaps the two halves, 0100 swaps neighbouring quarters and 1100 plays the quarters last to first. Next to <em>Backwards in slices</em> this is the whole idea of the nibbles: the left bits set the order, the right bits the direction. Flip them all and you get <em>Backwards</em>.</p>
<p><b>Rolls.</b> Turn {G}, {W} and {O} to OFF, leaving {B}'s AND at ROT 0. Set {G}, {W} and {O} to 1111 and use {B} as the roll. At 0111 the first half plays twice, at 0011 the first quarter four times, at 0001 the first eighth eight times, at 0000 the first sixteenth sixteen times. The values in between nest: 0101 plays sixteenths 1 2 1 2 5 6 5 6, twice. Point an LFO at {B} and the rolls speed up and slow down in time.</p>""",
        fig('bitsy-r-back.png', 'The Operators Page for Backwards: blue, green and orange OFF, white XOR.', '<em>Backwards</em>: white&#x27;s XOR alone, the pattern all 1s.')
        + fig('bitsy-r-roll.png', 'Rolls: only AND on, blue at 0011, the other nibbles 1111.', '<em>Rolls</em>: blue at 0011, the first quarter four times.'), 'recipes', 'figs2')
    recipes2 = sheet('More recipes', f"""
<p><b>Skip ahead.</b> The mirror of <em>Rolls</em>: only {G}'s OR on, {S} + turned to ROT 0, the pattern 1000 0000 0000 0000. The second half plays twice. At 1100 the last quarter plays four times.</p>
<p><b>Tempo crush.</b> As in <em>Rolls</em>, only {B}'s AND, at ROT 0. Set {B} and {G} to 1111, {W} and {O} to 0000. The right bits are cleared, so the read holds each sample for a 256th of the delay time: at 1/16 and 120 BPM, about 2 kHz. Unlike CLOCK this follows TIME: a longer TIME crushes coarser. Orange alone at 0000 is subtler; try it with TIME at 1/2.</p>
<p><b>One nibble, two rows.</b> Set {B} and {O} to OFF, {G} to XOR at ROT 4 and {W} to XOR at ROT 0. Set the pattern to 1100 0000 0000 0000. White plays the quarters last to first. Green gets the same two bits four places lower, so inside each sixteenth its four short pieces play last to first too: a stuttering shuffle, and both follow {B}. {S} + turn {G}'s ROT to 8 for smaller pieces or 12 for grit. Back at 0 the two XORs cancel and the delay is clean: an easy bypass.</p>""",
        fig('bitsy-r-two.png', 'One nibble, two rows: green XOR at ROT 4, white XOR at ROT 0, Shift held.', '<em>One nibble, two rows</em>: two XORs, four places apart.'), 'recipes2', 'figs2')
    what2 = sheet('Where this comes from', """
<p><b>AND, OR and XOR</b> are the logic gates every digital circuit is built from. In the 1960s and 70s they came a few to a chip, wired into counters, address decoders and whole computers.</p>
<p>A <b>shift register</b> is a row of these switches that passes its bits along one place on each clock tick. Fed back into itself, it made the hiss of the noise channels in the Atari, NES and Commodore 64.</p>
<p>Programmers of 8- and 16-bit computers used the same operators on every byte: AND with a <b>mask</b> to clear bits, OR to set them, XOR to flip them. Draw a cursor with XOR and drawing it again erases it. Processors like the 6502 and Z80 could also rotate a byte's bits, which is what Bitsy's ROT does to the pattern.</p>""", """
<p>None of this was made for sound, until musicians started pointing it at audio. Bitsy is an homage to the circuit benders who shorted the chips in toys and keyboards, to the demo-scene coders who wrote one-line programs that play their own arithmetic as 8-bit audio (bytebeat), and to plug-in developers like Sonic Charge, whose Permut8 is a big inspiration. Bitsy brings the confusion of binary computing to befuddle artists on the OP-1.</p>""" + circuit(), 'history', 'text')
    good = """<section class="sheet"><h4 id="good">Good to know</h4><ul class="tight good">
<li>Bitsy needs hundekraft 3.3.1 or newer.</li>
<li>On the master it works on the mono sum, as the OP-1's own mono effects do.</li>
<li>A bent read can reach back two delay times, so the longest TIME is about 3 seconds. At very slow tempos the longest synced values stop there.</li>
<li>If the OP-1 ever runs short of time for the sound, Bitsy steps aside: the sound passes through dry and the page says TOO SLOW. It tries again as soon as TIME, CLOCK, FEEDBACK or MIX moves. At normal settings this doesn't happen.</li>
<li>In a heavy set, when the OP-1 slows its screen down to keep the sound going, OUT&#x27;s dots move a few times a second instead of every frame. Turns and page changes still show at once.</li></ul></section>"""
    body = f"""
<h3 id="bitsy" class="engine">Bitsy</h3>
<p class="tagline">A lo-fi delay with its read head wired through logic gates.</p>
{what1}
{quick()}
{main_page}{dots}{delay}{opsp}{opers}{freeze}{recipes1}{recipes2}{what2}{good}
"""
    return f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Bitsy {VERSION} / Manual</title>
<link rel="stylesheet" href="css/style.css"><link rel="stylesheet" href="css/manual.css"><link rel="stylesheet" href="css/page.css">
</head><body class="manual-page">
<header><span class="wordmark">bitsy <span>a plugin for hundekraft</span></span><span class="edition">ORIGINAL OP–1 · R246 · BITSY {VERSION}</span></header>
<main class="manual">
<div class="manual-grid single"><article class="manual-body"><div class="eyebrow">BITSY {VERSION} / MANUAL</div>{body}
<aside class="about"><p><b>Bitsy {VERSION}</b> for hundekraft 3.3.1 or newer on the original OP-1 (R246). Add <code>bitsy.knl</code> under Your plugins in the hundekraft workshop, send it, and press {key('T1')} on the OP-1.</p><p>A community plugin, not part of hundekraft. This page follows the hundekraft manual&#x27;s layout. The screens are drawn from the plugin&#x27;s own screen code, with the OP-1&#x27;s font.</p></aside></article></div>
</main>
</body></html>
"""

SCENES = ['default', 'main', 'lfo', 'shift', 'free', 'lofi', 'ops', 'ops-shift', 'twice', 'offs', 'freeze', 'clean', 'r-example', 'r-back', 'r-roll', 'r-two']

if __name__ == '__main__':
    ap = argparse.ArgumentParser(); ap.add_argument('--font'); ap.add_argument('--pdf', action='store_true'); ap.add_argument('--rev')
    a = ap.parse_args()
    if a.font:
        subprocess.run(['python3', 'bitsy_render.py', '--font', a.font, '--out', os.path.join(HERE, 'img')] + SCENES,
                       cwd=os.path.join(ROOT, 'test'), check=True)
    open(os.path.join(HERE, 'index.html'), 'w').write(page()); print('wrote index.html')
    if a.pdf:
        out = os.path.join(HERE, 'Bitsy %s manual%s.pdf' % (VERSION, ' ' + a.rev if a.rev else ''))
        chrome = '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'
        subprocess.run([chrome, '--headless', '--disable-gpu', '--no-pdf-header-footer', '--print-to-pdf=' + out,
                        'file://' + os.path.join(HERE, 'index.html')], check=True, capture_output=True)
        print('wrote', out)
