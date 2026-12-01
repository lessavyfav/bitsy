# Bitsy's screen, mocked up for Tim's OK before anything is built: the layout and colours of Sketch+ / Heaven's Gates /
# WOOF (title, header with the push name in its knob's colour, one boxed row that Shift swaps), the text in the OP-1's
# own font (opfont_render.py, the firmware's opfont.svg read at render time, never copied here).
# The canvas: a row of 16 dots per operator (AND blue, OR green, XOR white, MSK orange, its dots lit in pairs) and the OUT
# row, each nibble's four dots standing over the knob that sets it on the Pattern (Shift) row.
#   python3 mockup.py <opfont.svg> <out.png>
import os, sys
from PIL import Image, ImageDraw, ImageFont
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R

WHITE, BLUE, GREEN, LGREY, ORANGE = (255, 255, 255), (0x69, 0x8E, 0xFF), (0x00, 0xED, 0x95), (0xB0, 0xB0, 0xBC), (0xFF, 0x5B, 0x37)
GREY = (0x73, 0x74, 0x7F)
D_BLUE, D_GREEN, D_LGREY, D_ORANGE = (0x2A, 0x37, 0x60), (0x0B, 0x5A, 0x3D), (0x48, 0x48, 0x4F), (0x6A, 0x2A, 0x1E)
BRIGHT, DIM = (BLUE, GREEN, LGREY, ORANGE), (D_BLUE, D_GREEN, D_LGREY, D_ORANGE)
def faint(c, k=0.16): return tuple(round(v * k) for v in c)    # an operator that's off: its row dims further
COL_X = (14, 99, 183, 268)
ROW_Y = (113, 128)
BOX = (7.5, 107, 312.5, 143)
DOT_D, DOT_DX = 4.0, 12.0                    # dot diameter, spacing inside a nibble
ROWS_Y = (31, 45, 59, 73, 91)                # AND, OR, XOR, MSK, OUT (a wider gap before OUT)
LAYOUT = ['B']                               # A: each nibble over its knob's column; B: one compact row, a small gap a nibble
B_DX, B_GAP = 16.0, 8.0
B_X0 = 160 - (15 * B_DX + 3 * B_GAP) / 2
def dot_x(bit):                              # bit 15 (left) .. 0
    i = 15 - bit
    if LAYOUT[0] == 'A': return COL_X[i // 4] + 2 + (i % 4) * DOT_DX
    return B_X0 + i * B_DX + (i // 4) * B_GAP

def rot(p, r): r %= 16; return ((p >> r) | (p << (16 - r))) & 0xFFFF      # rotate right
def fold(p): return sum((1 << j) for j in range(8) if (p >> (2 * j)) & 3)  # pairs OR-ed: 8 bits
def rot8(m, r): r %= 8; return ((m >> r) | (m << (8 - r))) & 0xFF
def expand(m): return sum((3 << (2 * j)) for j in range(8) if (m >> j) & 1)

def read_addr(counter, P, ops):
    """ops: {name: (on, rotation)} -> final address and, per bit, who changed it last (-1 = clean)"""
    addr, who = counter, [-1] * 16
    def apply(new, k):
        nonlocal addr
        for b in range(16):
            if (new ^ addr) >> b & 1: who[b] = k
        addr = new
    if ops['and'][0]: apply(addr & rot(P, ops['and'][1]), 0)
    if ops['or'][0]: apply(addr | rot(P, ops['or'][1]), 1)
    if ops['xor'][0]: apply(addr ^ rot(P, ops['xor'][1]), 2)
    if ops['msk'][0]:
        m16 = expand(rot8(fold(P), ops['msk'][1]))
        addr = (addr & m16) | (counter & ~m16 & 0xFFFF)
        for b in range(16):
            if not (m16 >> b) & 1: who[b] = -1
    for b in range(16):                                      # a bit that ended where the counter had it is clean
        if (addr ^ counter) >> b & 1 == 0: who[b] = -1
    return addr, who

class Frame:
    def __init__(self, font, S):
        self.font, self.S = font, S
        self.im = Image.new('RGB', (round(320 * S), round(160 * S)), (0, 0, 0)); self.d = ImageDraw.Draw(self.im)
    def text(self, x, y, size, s, col, align=0): R.draw_text(self.d, self.font, x, y, size, align, s, col, self.S)
    def line(self, pts, col, w=0.8): self.d.line([(x * self.S, y * self.S) for x, y in pts], fill=col, width=max(1, round(w * self.S)))
    def dot(self, x, y, col, w=0.0):                         # w > 0: a pill over two dots
        r = DOT_D / 2 * self.S
        self.d.rounded_rectangle(((x - DOT_D / 2) * self.S, y * self.S - r, (x + w + DOT_D / 2) * self.S, y * self.S + r), radius=r, fill=col)
    def box(self, x0, y0, x1, y1, col):
        k = 2.5
        self.line([(x0 + k, y0), (x1 - k, y0), (x1, y0 + k), (x1, y1 - k), (x1 - k, y1), (x0 + k, y1), (x0, y1 - k), (x0, y0 + k), (x0 + k, y0)], col)

def canvas(f, P, ops, counter):
    names = ('and', 'or', 'xor')
    for k, n in enumerate(names):
        on, r = ops[n]; v = rot(P, r)
        hi, lo = (BRIGHT[k], DIM[k]) if on else (DIM[k], faint(BRIGHT[k]))
        for b in range(16): f.dot(dot_x(b), ROWS_Y[k], hi if v >> b & 1 else lo)
    on, r = ops['msk']; m = rot8(fold(P), r)
    hi, lo = (ORANGE, D_ORANGE) if on else (D_ORANGE, faint(ORANGE))
    for b in range(16): f.dot(dot_x(b), ROWS_Y[3], hi if m >> (b // 2) & 1 else lo)   # a mask bit lights its pair of dots
    addr, who = read_addr(counter, P, ops)
    for b in range(16):
        k = who[b]; one = addr >> b & 1
        col = (BRIGHT[k] if one else DIM[k]) if k >= 0 else (GREY if one else faint(GREY, 0.35))
        f.dot(dot_x(b), ROWS_Y[4], col)

def page(f, P, ops, counter, which, shift=False):
    f.text(8, 5, 12, 'bitsy', WHITE)
    f.text(191, 6, 11, 'operators', ORANGE if which == 'ops' else D_ORANGE)
    f.text(275, 7, 11, '<', D_LGREY); f.text(281, 6, 11, 'push', D_LGREY)
    canvas(f, P, ops, counter)
    if which == 'main' and not shift:
        names, vals, lit = ('time', 'feedback', 'clock', 'mix'), ('1/8', '40%', '16k', '50%'), (1, 1, 1, 1)
    elif which == 'main':
        names = ('11', '10', '01', '00'); vals = tuple(format(P >> (12 - 4 * i) & 15, '04b') for i in range(4)); lit = (1, 1, 1, 1)
    else:
        names = ('and', 'or', 'xor', 'msk'); vals = tuple('rot %d' % ops[n][1] for n in names); lit = tuple(ops[n][0] for n in names)
    for i in range(4):
        col = BRIGHT[i] if lit[i] else DIM[i]
        f.text(COL_X[i], ROW_Y[0], 11, names[i], col); f.text(COL_X[i], ROW_Y[1], 11, vals[i], col)
    f.box(*BOX, LGREY)

def main():
    font = R.load_font(sys.argv[1]); out = sys.argv[2]
    W, SS = 752, 4; S = W / 320 * SS
    P = 0b1011_0010_0110_1001
    ops = {'and': (True, 0), 'or': (False, 4), 'xor': (True, 3), 'msk': (True, 2)}
    scenes = []
    for lay, which, sh, o, c, cap in [
            ('B', 'main', False, ops, 0x5A3C, '1  Main Page: TIME FEEDBACK CLOCK MIX'),
            ('B', 'main', True, ops, 0x5A3C, '2  Shift: the pattern, a nibble a knob'),
            ('B', 'ops', False, ops, 0x5A3C, '3  Push orange: Operators Page (OR off, so dim)'),
            ('B', 'ops', False, {'and': (False, 0), 'or': (False, 4), 'xor': (False, 3), 'msk': (False, 2)}, 0x5A3C,
             '4  All operators off: a clean delay, OUT all grey'),
            ('B', 'ops', False, {'and': (True, 5), 'or': (True, 5), 'xor': (False, 3), 'msk': (False, 2)}, 0x5A3C,
             '5  AND + OR at the same rotation: OUT frozen'),
            ('B', 'main', False, ops, 0x5A51, '6  OUT a moment later: high bits step, low bits flicker'),
            ('A', 'main', True, ops, 0x5A3C, 'Option A: each nibble over the knob that sets it'),
            ('A', 'ops', False, ops, 0x5A3C, 'Option A: Operators Page')]:
        LAYOUT[0] = lay; f = Frame(font, S); page(f, P, o, c, which, sh); scenes.append((f, cap))
    Wd, Ht, pad, cap = W, W // 2, 28, 40
    rows = (len(scenes) + 1) // 2
    sheet = Image.new('RGB', (2 * Wd + 3 * pad, rows * (Ht + cap) + (rows + 1) * pad), (28, 28, 30))
    d = ImageDraw.Draw(sheet); hf = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 21, index=0)
    for k, (f, t) in enumerate(scenes):
        cx = pad + (k % 2) * (Wd + pad); cy = pad + (k // 2) * (Ht + cap + pad)
        d.text((cx, cy), t, font=hf, fill=(200, 200, 205))
        sheet.paste(f.im.resize((Wd, Ht), Image.LANCZOS), (cx, cy + cap))
    sheet.save(out); print('saved', out, sheet.size)
    print('operators ends at x', 191 + R.text_width(font, 'operators', 11))

if __name__ == '__main__': main()
