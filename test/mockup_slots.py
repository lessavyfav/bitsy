# Bitsy 0.2 idea, mocked up for Tim: the Operators Page as four slots. Each knob picks OFF / AND / OR / XOR / MSK
# (left end OFF, then its own operator first, then the others in turn, stopping at the right end), so an operator can
# run twice. A row's colour follows its knob; a smaller label at the row's end names its operator. The grid moves left
# and tightens to make room. OUT in pure white.
#   python3 mockup_slots.py <opfont.svg> <out.png>
import os, sys
from PIL import Image, ImageDraw, ImageFont
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R
from mockup import (Frame, WHITE, BLUE, GREEN, LGREY, ORANGE, D_LGREY, D_ORANGE, BRIGHT, DIM, faint, COL_X, ROW_Y, BOX,
                    rot, fold, rot8, expand)

ROWS_Y = (31, 45, 59, 73, 91)
DX, GAP, X0 = 13.0, 6.0, 16.0
LABEL_X, LABEL_SIZE = 254, 9
D_WHITE = (0x48, 0x48, 0x4F)
def dot_x(bit): i = 15 - bit; return X0 + i * DX + (i // 4) * GAP

def bent(c, P, slots):
    a = c
    for op, r in slots:
        if op == 'and': a &= rot(P, r)
        elif op == 'or': a |= rot(P, r)
        elif op == 'xor': a ^= rot(P, r)
        elif op == 'msk': m = expand(rot8(fold(P), r)); a = (a & m) | (c & ~m & 0xFFFF)
    return a

def row_bits(P, op, r):
    return expand(rot8(fold(P), r)) if op == 'msk' else rot(P, r)

def page(f, P, slots, counter, which, shift=False):
    f.text(8, 5, 12, 'bitsy', WHITE)
    f.text(191, 6, 11, 'operators', ORANGE if which == 'ops' else D_ORANGE)
    f.text(275, 7, 11, '<', D_LGREY); f.text(281, 6, 11, 'push', D_LGREY)
    for k, (op, r) in enumerate(slots):
        on = op != 'off'
        v = row_bits(P, op if on else 'and', r)
        hi, lo = (BRIGHT[k], DIM[k]) if on else (DIM[k], faint(BRIGHT[k]))
        for b in range(16): f.dot(dot_x(b), ROWS_Y[k], hi if v >> b & 1 else lo)
        f.text(LABEL_X, ROWS_Y[k] - 3.2, LABEL_SIZE, op, BRIGHT[k] if on else DIM[k])
    a = bent(counter, P, slots)
    for b in range(16): f.dot(dot_x(b), ROWS_Y[4], WHITE if a >> b & 1 else D_WHITE)
    f.text(LABEL_X, ROWS_Y[4] - 3.2, LABEL_SIZE, 'out', WHITE)
    if which == 'main':
        names, vals, nl, vl = ('time', 'feedback', 'clock', 'mix'), ('1/8', '40%', '16k', '50%'), (1,) * 4, (1,) * 4
    else:
        names = tuple(op for op, _ in slots); vals = tuple('rot %d' % r for _, r in slots)
        nl = tuple(op != 'off' for op, _ in slots); vl = (shift,) * 4
    for i in range(4):
        f.text(COL_X[i], ROW_Y[0], 11, names[i], BRIGHT[i] if nl[i] else DIM[i])
        f.text(COL_X[i], ROW_Y[1], 11, vals[i], BRIGHT[i] if vl[i] else DIM[i])
    f.box(*BOX, LGREY)

def main():
    font = R.load_font(sys.argv[1]); out = sys.argv[2]
    W, SS = 752, 4; S = W / 320 * SS
    P = 0b1011_0010_0110_1001
    std = [('and', 0), ('or', 4), ('xor', 3), ('msk', 2)]
    twice = [('and', 0), ('or', 4), ('or', 9), ('msk', 2)]
    scenes = [(std, 'main', False, 'Main Page: each knob its own operator (the default)'),
              (std, 'ops', False, 'Operators Page: rotations dim'),
              (twice, 'ops', False, 'White turned to OR: OR twice (rotations 4 and 9)'),
              (twice, 'ops', True, 'Shift: the rotations lit for editing'),
              ([('and', 0), ('off', 4), ('xor', 3), ('off', 2)], 'ops', False, 'Green and orange at the left end: OFF'),
              (twice, 'main', False, 'Main Page with OR twice')]
    frames = []
    for sl, which, sh, cap in scenes:
        f = Frame(font, S); page(f, P, sl, 0x5A3C, which, sh); frames.append((f, cap))
    Wd, Ht, pad, cap = W, W // 2, 28, 40
    rows = (len(frames) + 1) // 2
    sheet = Image.new('RGB', (2 * Wd + 3 * pad, rows * (Ht + cap) + (rows + 1) * pad), (28, 28, 30))
    d = ImageDraw.Draw(sheet); hf = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 21, index=0)
    for k, (f, t) in enumerate(frames):
        cx = pad + (k % 2) * (Wd + pad); cy = pad + (k // 2) * (Ht + cap + pad)
        d.text((cx, cy), t, font=hf, fill=(200, 200, 205))
        sheet.paste(f.im.resize((Wd, Ht), Image.LANCZOS), (cx, cy + cap))
    sheet.save(out); print('saved', out, sheet.size)

if __name__ == '__main__': main()
