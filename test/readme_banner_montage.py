# README banner, animated (2026-12-02; from design/templates/readme/readme_banner_montage.py, Heaven's Gates' / Sketch+'s):
# the card from readme_banner.py, its screen cutting straight through four features (no crossfade), drawn by ./preview
# frame by frame, with the encoder dot behind each clip lit and its caption:
# set the bits (blue: two LFOs play the nibbles), pick the operators (orange push: white's slot turned through them),
# crush the clock (white with Shift: CLOCK down to 1.8K), play it backwards (green turned up to 1111, XOR alone).
# Run from test/ (after building ./preview): python3 readme_banner_montage.py <opfont.svg> <out.gif>
import sys, os
sys.path.insert(0, os.getcwd())
from PIL import Image, ImageDraw, ImageFont
import opfont_render as OR
import readme_banner as RB

fnt = OR.load_font(sys.argv[1]); out = sys.argv[2]
W, H = RB.W, RB.H
STEP = 70                                                       # ms a frame
BLUE, GREEN, WHITE, ORANGE = (0x69, 0x8E, 0xFF), (0x00, 0xED, 0x95), (0xE8, 0xE8, 0xEE), (0xFF, 0x5B, 0x37)
DOTS = [BLUE, GREEN, WHITE, ORANGE]

# the card without its dots: the montage draws them per frame
base, (sx, sy, sw, sh) = RB.card('Bitsy', 'A lo-fi delay with its read head|wired through logic gates', dots=False)
x0, dy = 88, RB.card.dots_y
corner = base.split()[3].point(lambda a: 255 if a < 128 else 0)
card = Image.alpha_composite(Image.new('RGBA', (W, H), (14, 14, 18, 255)), base).convert('RGB')
smask = Image.new('L', (sw, sh), 0); ImageDraw.Draw(smask).rounded_rectangle([0, 0, sw - 1, sh - 1], 10, fill=255)
cap = RB.font(0, 21)
S = sw / 320 * 3

def mix(c, a): return tuple(int(v * a + 40 * (1 - a)) for v in c)
def compose(screen, dot, text):
    f = card.copy(); f.paste(screen.resize((sw, sh), Image.LANCZOS), (sx, sy), smask)
    d = ImageDraw.Draw(f)
    for i, c in enumerate(DOTS):
        cx = x0 + 14 + i * 46; d.ellipse([cx - 14, dy - 14, cx + 14, dy + 14], fill=mix(c, 1.0 if i == dot else 0.35))
    d.text((x0 + 14 + 4 * 46 - 4, dy - 12), ' '.join(text), font=cap, fill=DOTS[dot])
    return f
def shot(scene): return OR.frame(fnt, scene, S)

frames = []
def clip(scenes, dot, text):
    for sc in scenes: frames.append(compose(shot(sc), dot, text))

clip(['anim:%d' % i for i in range(60)], 0, 'SET THE BITS')
clip(['slots:%d' % i for i in range(36)], 3, 'PICK THE OPERATORS')
clip(['crush:%d' % i for i in range(60)], 2, 'CRUSH THE CLOCK')
clip(['back:%d' % i for i in range(60)], 1, 'PLAY IT BACKWARDS')

# one palette for every frame (no flicker), its last entry kept for the rounded corners: transparent
pick = frames[::10]
sample = Image.new('RGB', (W, H * len(pick)))
for i, f in enumerate(pick): sample.paste(f, (0, H * i))
pal = sample.quantize(colors=127, method=Image.Quantize.MEDIANCUT)
colours = pal.getpalette()[:127 * 3] + [255, 0, 255]
ref = Image.new('P', (1, 1)); ref.putpalette(colours + [0] * (768 - len(colours)))
q = []
for f in frames:
    im = f.quantize(palette=ref, dither=Image.Dither.NONE); im.paste(127, mask=corner); q.append(im)
q[0].save(out, save_all=True, append_images=q[1:], duration=STEP, loop=0, optimize=True, disposal=1, transparency=127)
print(out, len(q), 'frames', len(q) * STEP / 1000, 's', os.path.getsize(out) // 1024, 'KB')
