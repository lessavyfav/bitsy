# Bitsy's screens as the OP-1 draws them: the plugin's own lines and texts (./preview <scene>) with the text in the
# OP-1's own stroke font (opfont_render.py; the firmware's opfont.svg read at render time, never copied here).
#   python3 bitsy_render.py --font <opfont.svg> --out <dir> [--sheet sheet.png] [scene ...]   (run from test/, after building ./preview)
import argparse, os, sys
from PIL import Image, ImageDraw, ImageFont
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import opfont_render as R
SCENES = [('default', 'The defaults: pattern 0000, a clean delay'), ('main', 'Main Page: the pattern on the knobs'), ('shift', 'Shift held: the delay'), ('lfo', 'An LFO on blue and white: the text follows (0.4)'),
          ('ops', 'Orange push: the Operators Page, rotations dim'), ('ops-shift', 'Operators Page, Shift held: rotations lit'),
          ('twice', 'White on OR: OR twice'), ('offs', 'Green and orange OFF'),
          ('latched', 'A quick tap of Shift: latched'), ('freeze', 'AND + OR at one rotation: the freeze'),
          ('clean', 'All OFF: a clean delay'), ('free', 'Shift: TIME past 1/2, the free range in Hz'), ('lofi', 'Shift: CLOCK turned down'),
          ('off', 'The effect switched off')]
ap = argparse.ArgumentParser()
ap.add_argument('--font', required=True); ap.add_argument('--out', required=True); ap.add_argument('--sheet'); ap.add_argument('scenes', nargs='*')
a = ap.parse_args()
font = R.load_font(a.font); os.makedirs(a.out, exist_ok=True)
W, SS = 752, 4; S = W / 320 * SS
made = []
for sc in a.scenes or [s for s, _ in SCENES]:
    im = R.frame(font, sc, S).resize((W, W // 2), Image.LANCZOS)
    p = os.path.join(a.out, 'bitsy-%s.png' % sc); im.save(p); made.append((p, dict(SCENES).get(sc, sc))); print('saved', p)
if a.sheet:
    Ht, pad, cap = W // 2, 28, 40
    rows = (len(made) + 1) // 2
    sheet = Image.new('RGB', (2 * W + 3 * pad, rows * (Ht + cap) + (rows + 1) * pad), (28, 28, 30))
    d = ImageDraw.Draw(sheet); hf = ImageFont.truetype('/System/Library/Fonts/HelveticaNeue.ttc', 21, index=0)
    for k, (p, t) in enumerate(made):
        cx = pad + (k % 2) * (W + pad); cy = pad + (k // 2) * (Ht + cap + pad)
        d.text((cx, cy), t, font=hf, fill=(200, 200, 205)); sheet.paste(Image.open(p).convert('RGB'), (cx, cy + cap))
    sheet.save(a.sheet); print('saved', a.sheet, sheet.size)
