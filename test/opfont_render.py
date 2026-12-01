# HEAVEN'S GATES (the LFO): its page as the OP-1 draws it (Heaven's Gates' renderer, its scenes and file names changed): the plugin's own lines, positions and colours (from ./preview) with the text in
# the OP-1's own stroke font, read from the firmware's opfont.svg at render time. The font is firmware data: it is
# never copied into this repository or the source zip, so give its path (op1_246/content/display/opfont.svg, from
# your own op1_246.op1) with HG_OPFONT or --font.
# Run from test/: python3 opfont_render.py --font <opfont.svg> [--out DIR] [scene ...]
#
# Text model (firmware Text, op1_text_ctor_a / op1_text_set / op1_text_draw):
#   - the glyphs are opfont.svg's lowercase strokes (the capitals there are icons), scaled by size / 61.11 font units
#     (the sheet's em box; the capitals' cell is 56.69 tall, so caps are 0.93 x the size);
#   - y is the top of the capitals; the first stroke sits TXT_DX(size) right of x;
#   - each glyph advances by its stroke extent plus TXT_GAP units (the same at every size); a space adds 0.255 x size;
#   - strokes are TXT_W units wide whatever the size (about a device pixel on the panel; 1.4 reads like the OLED does)
# Calibrated 2026-11-26 on Tim's photos of 0.11 (73 words at sizes 11 and 16 in five straight-on photos, the box
# lines as the scale): the dim row and the bright row each fit a scale of 0.92 and a gap of 3.1 / 3.3 units (the
# bright one widened by the OLED's glow); the title's word space and left offset from the same photos.
import argparse, os, re, subprocess, sys
from PIL import Image, ImageDraw
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

TXT_GAP, TXT_W, TXT_DY = 3.2, 1.4, 0.2
EM = 61.111                                   # opfont.svg's em box: size = this many font units
def TXT_DX(size): return 0.25 - 0.23 * (size - 11)   # the first stroke's centre, right of x
ROWS = (-142.4, -57.4, 27.6, 112.7, 197.7, 282.8)    # opfont.svg: the glyph rows' tops
PANEL = 1.25                                  # the log's line widths: device px on the default panel (1.25 px a unit)

def load_font(path):
    """opfont.svg -> {char: (polylines relative to the glyph's left / cap top, width)} in font units"""
    import xml.etree.ElementTree as ET
    import opfont_svg
    out = {}
    for ch, polys in opfont_svg.load(path).items():
        pts = [p for poly in polys for p in poly]
        if not pts or not ('a' <= ch <= 'z' or ch in '0123456789%/?.,:-+!#*=<>_'): continue
        gx0 = min(p[0] for p in pts); top = max(r for r in ROWS if r <= min(p[1] for p in pts) + 1.0)
        out[ch] = ([[(x - gx0, y - top) for x, y in poly] for poly in polys], max(p[0] for p in pts) - gx0)
    return out

def advance(font, ch, size):
    k = size / EM
    if ch == ' ' or ch not in font: return 0.255 * size + TXT_GAP
    return font[ch][1] * k + TXT_GAP

KERN = {('w', 'a'): -1.4, ('a', 'w'): -1.05, ('s', 'a'): -0.18}   # units, from Tim's close-ups of WAS and SAW (0.25)
def kern(a, b): return KERN.get((a, b), 0.0)

def text_width(font, s, size):
    return sum(advance(font, c, size) for c in s) + sum(kern(a, b) for a, b in zip(s, s[1:])) - TXT_GAP if s else 0.0

def draw_text(d, font, x, y, size, align, s, col, S):
    s = s.lower()
    k = size / EM
    w = text_width(font, s, size)
    pen = x + TXT_DX(size) - (w if align == 2 else w / 2 if align == 1 else 0)
    y = y + TXT_DY
    lw = max(1, round(TXT_W * S)); r = lw / 2
    for j, ch in enumerate(s):
        if j: pen += kern(s[j - 1], ch)
        if ch in font:
            for poly in font[ch][0]:
                pts = [((pen + px * k) * S, (y + py * k) * S) for px, py in poly]
                if len(pts) > 1: d.line(pts, fill=col, width=lw, joint='curve')
                for X, Y in (pts[0], pts[-1]):          # round ends, as the rasteriser's caps
                    d.ellipse((X - r, Y - r, X + r, Y + r), fill=col)
        pen += advance(font, ch, size)

def frame(font, scene, S):
    out = subprocess.run(['./preview'] + scene.split(':'), capture_output=True, text=True, check=True).stdout.split('FRAME\n', 1)[1]
    im = Image.new('RGBA', (round(320 * S), round(160 * S)), (0, 0, 0, 255))
    over = Image.new('RGBA', im.size, (0, 0, 0, 0))
    d, do = ImageDraw.Draw(im), ImageDraw.Draw(over)
    texts = []
    for ln in out.splitlines():
        if ln.startswith('TEXT'): texts.append(ln); continue
        x0, y0, x1, y1, w, r, g, b, a = map(int, ln.split())
        dr = d if a == 255 else do
        hw = w / 1024 / PANEL * S / 2
        X0, Y0, X1, Y1 = x0 / 1024 * S, y0 / 1024 * S, x1 / 1024 * S, y1 / 1024 * S
        if X0 == X1 or Y0 == Y1:                              # straight: an exact rectangle, so bars side by side meet
            box = (X0 - hw, min(Y0, Y1), X0 + hw, max(Y0, Y1)) if X0 == X1 else (min(X0, X1), Y0 - hw, max(X0, X1), Y0 + hw)
            l, t, rr, bb = round(box[0] - 0.01), round(box[1] - 0.01), round(box[2] + 0.01), round(box[3] + 0.01)   # a hair wider:
            # neighbouring 1 px columns (Q10 steps of 819 / 820) then always meet, at any scale (no slits between them)
            dr.rectangle((l, t, max(l + 1, rr) - 1, max(t + 1, bb) - 1), fill=(r, g, b, a))
        else:
            lw = max(1, round(2 * hw)); dr.line([(X0, Y0), (X1, Y1)], fill=(r, g, b, a), width=lw)
            for X, Y in ((X0, Y0), (X1, Y1)) if w > 1536 else ():   # round joints for hl_screen.c's backward S (short
                dr.ellipse((X - lw / 2, Y - lw / 2, X + lw / 2, Y + lw / 2), fill=(r, g, b, a))   # segments, 1.75 px)
    im = Image.alpha_composite(im, over)
    d = ImageDraw.Draw(im)
    for ln in texts:                                          # text after the lines (FX OFF sits over its veil)
        p = ln.split(' ', 8)
        x, y, size, align = map(int, p[1:5]); col = tuple(map(int, p[5:8])) + (255,)
        draw_text(d, font, x, y, size, align, p[8], col, S)
    return im.convert('RGB')

SCENES = ['main', 'main-shift', 'random', 'neg50', 'pos50', 'bi70', 'bi70-ofs', 'free', 'settings', 'settings-knob', 'settings-pitch', 'settings-free']

if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--font', default=os.environ.get('HG_OPFONT'))
    ap.add_argument('--out', default='screens')
    ap.add_argument('--width', type=int, default=752)       # hundekraft's manual figures: 752 x 376
    ap.add_argument('scenes', nargs='*')
    a = ap.parse_args()
    if not a.font or not os.path.exists(a.font): sys.exit('opfont_render: give opfont.svg with --font or HG_OPFONT')
    font = load_font(a.font)
    os.makedirs(a.out, exist_ok=True)
    SS = 4                                                    # supersampling
    S = a.width / 320 * SS
    for sc in a.scenes or SCENES:
        im = frame(font, sc, S).resize((a.width, a.width // 2), Image.LANCZOS)
        p = os.path.join(a.out, 'hvnsg8s-%s.png' % (sc.split(':')[-1] if sc.startswith('ex:') else sc.replace(':', '-v'))); im.save(p); print('saved', p)
