"""Three showcase characters in the archetypes of the reference pictures (original designs) + a framed showcase composite."""
import sys, os
from library import *
SHOW = {
 'lilithra': dict(name='lilithra', title='Ivory Fiend', tier=6, cls='warrior', build='slim', head='human', hs=1, weapon='axe', gown='tiered', hair_flow=True, hair_len=118, ram_horns=True, female=True,
   c1=(40, 36, 52), c2=(250, 248, 252), c3=(226, 190, 110), skin=(246, 226, 214), hair=(36, 30, 56), eye=(236, 200, 60), elem_col=(190, 120, 255), ext=['wings_feather'], idle_name='shoulder', wing_col=(26, 24, 34), wing_tip=(90, 74, 130),
   horn_col=(244, 240, 228), steel=(52, 52, 66), haft=(36, 34, 44), wscale=1.35, legs='human', heavy=False, sleeved=False, scale=1.0, race='demonlord'),
 'aldren': dict(name='aldren', title='Crowned Warden', tier=6, cls='warrior', build='bulky', head='human', hs=0, weapon='sword', heavy=True, pauld=True, bracer=True, spikes=False, crown=True, beard=True, female=False,
   hair=(96, 62, 40), beard_col=(104, 66, 42), eye=(120, 150, 170), c1=(56, 64, 84), c2=(34, 92, 118), c3=(214, 168, 84), skin=(224, 178, 140), elem_col=(255, 214, 120), idle_name='planted', ext=['cape_big', 'fur_collar'], cape_col=(32, 78, 112),
   wscale=1.3, steel=(214, 222, 236), race='king', bald=False),
 'vessara': dict(name='vessara', title='Crimson Scorpion', tier=6, cls='assassin', build='slim', head='human', hs=1, weapon='wand', gown='swoop', hair_flow=True, hair_len=100, female=True, flowers=True,
   c1=(150, 30, 28), c2=(246, 240, 232), c3=(224, 176, 84), skin=(240, 206, 184), hair=(36, 24, 28), eye=(150, 60, 40), elem_col=(255, 110, 70), idle_name='regal', ext=['tail_scorpion', 'fur_collar'], tail_col=(150, 30, 28), tail_band=(246, 240, 232),
   fur_col=(246, 244, 240), legs='human', heavy=False, sleeved=False, race='scorpion'),
}
def spec(k):
    S = default_spec(**SHOW[k]); S.update({kk: v for kk, v in SHOW[k].items()}); return S
from PIL import ImageFilter, ImageFont
import random
def backdrop(size, kind):
    W, H = size; im = Image.new('RGB', size); px = im.load()
    top, bot = {'forest': ((70, 88, 130), (170, 200, 215)), 'warm': ((120, 82, 60), (214, 176, 130))}[kind]
    for y in range(H):
        t = y / H
        for x in range(W): px[x, y] = tuple(int(top[i] + (bot[i] - top[i]) * t) for i in range(3))
    d = ImageDraw.Draw(im, 'RGBA'); random.seed(3)
    if kind == 'forest':
        d.ellipse([W * 0.5 - 70, 70, W * 0.5 + 70, 210], fill=(235, 235, 245, 120))
        for i in range(60): x, y = random.randint(0, W), random.randint(0, H // 2); d.ellipse([x, y, x + 2, y + 2], fill=(255, 255, 255, 150))
        for sgn in (-1, 1):
            for k in range(5): x = W / 2 + sgn * (W * 0.46 - k * 6); d.line([(x, H * 0.7), (x + sgn * 20, H * 0.1), (x - sgn * 30, -20)], fill=(30, 40, 52, 200), width=26 - k * 3)
    else:
        for k in range(6): x = k * W / 5; d.polygon([(x - 40, H), (x, H * 0.2), (x + 40, H)], fill=(80, 50, 40, 90))
    d.ellipse([W * 0.12, H * 0.8, W * 0.88, H * 0.95], fill=(255, 255, 255, 60))
    return im.filter(ImageFilter.GaussianBlur(1.2))
def magic_circle(im, cy):
    d = ImageDraw.Draw(im, 'RGBA'); W = im.width; cx = W // 2; r = int(W * 0.34)
    import math
    for ang0 in (0, 60):
        pts = [(cx + math.cos(math.radians(ang0 + a * 120 - 90)) * r, cy + math.sin(math.radians(ang0 + a * 120 - 90)) * r) for a in range(3)]; d.line(pts + [pts[0]], fill=(255, 214, 130, 170), width=3)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=(255, 214, 130, 140), width=2)
def frame(c, title, epithet, name, bgk):
    W, H = c.size; bg = backdrop((W, H), bgk); magic_circle(bg, int(H * 0.5))
    m = c.convert('RGB'); import numpy as np
    arr = np.asarray(c).astype(int); key = np.abs(arr - np.array((38, 42, 66))).sum(2) > 18; mask = Image.fromarray((key * 255).astype('uint8')).filter(ImageFilter.GaussianBlur(0.8))
    sh = Image.new('RGBA', (W, 40), (0, 0, 0, 0)); ImageDraw.Draw(sh).ellipse([W * 0.2, 6, W * 0.8, 34], fill=(0, 0, 0, 110)); bg.paste(sh.filter(ImageFilter.GaussianBlur(5)), (0, int(H * 0.86)), sh.filter(ImageFilter.GaussianBlur(5)))
    bg.paste(m, (0, 0), mask); d = ImageDraw.Draw(bg, 'RGBA')
    try: f1 = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 22); f2 = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', 30)
    except Exception: f1 = f2 = ImageFont.load_default()
    for i, (t, f, col) in enumerate(((title, f1, (190, 150, 255)), (epithet, f1, (255, 232, 170)), (name, f2, (200, 170, 255)))):
        w = d.textlength(t, font=f); y = 14 + i * 34; d.text(((W - w) / 2 + 1, y + 1), t, font=f, fill=(20, 10, 40, 255)); d.text(((W - w) / 2, y), t, font=f, fill=col)
    d.rectangle([0, H - 54, W, H], fill=(40, 30, 40, 235)); d.rectangle([0, H - 56, W, H - 52], fill=(190, 150, 80, 255))
    return bg
if __name__ == '__main__':
    cells = []
    names = {'lilithra': ('Ascended', 'Ivory Fiend', 'Lilithra', 'forest'), 'aldren': ('Ascended', 'Crowned Warden', 'Aldren', 'forest'), 'vessara': ('Ascended', 'Crimson Scorpion', 'Vessara', 'warm')}
    for k in SHOW:
        S = spec(k); c = render(S, (520, 760), bg=(38, 42, 66)); cells.append(frame(c, *names[k]))
    W = Image.new('RGB', (520 * len(cells), 760))
    for i, c in enumerate(cells): W.paste(c, (520 * i, 0))
    W.save('/tmp/shots/show.png'); print(W.size)
