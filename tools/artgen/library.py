"""Character library contact sheets: python3 library.py out.png id1 id2 ... (heroes) or --faction solara --n 12"""
import sys, json, os
from heroes_gen import *
from poses import idle_for
from PIL import Image, ImageDraw
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
def render(S, cell=(300, 400), bg=(38, 42, 66)):
    parts = build_character(S); a = idle_for(S); S['idle'] = a
    pose = dict(torso=a['torso'], head=a['head'], armF_up=a['upF'], armF_lo=a['loF'], weapon=a['wp'], armB_up=a['upB'], armB_lo=a['loB'], legF=a['legF'], legB=a['legB'], sway=4, cape=5, dy=a['dy'])
    big = compose_preview(parts, S, (900, 1000), bg, pose=pose)
    bb = big.convert('RGB').point(lambda v: 255 if v else 0)   # bbox of non-bg: diff with bg
    import numpy as np
    arr = np.asarray(big.convert('RGB')).astype(int); d = np.abs(arr - np.array(bg)).sum(2) > 24; ys, xs = np.where(d)
    box = (max(0, xs.min() - 10), max(0, ys.min() - 10), min(900, xs.max() + 10), min(1000, ys.max() + 10)); im = big.crop(box).convert('RGB')
    sc = min((cell[0] - 8) / im.width, (cell[1] - 34) / im.height); im = im.resize((max(1, int(im.width * sc)), max(1, int(im.height * sc))), Image.LANCZOS)
    c = Image.new('RGB', cell, bg); c.paste(im, ((cell[0] - im.width) // 2, 30 + (cell[1] - 34 - im.height))); return c
if __name__ == '__main__':
    out = sys.argv[1]; hs = json.load(open(os.path.join(ROOT, 'data', 'heroes.json'))); byid = {h['id']: h for h in hs}; args = sys.argv[2:]
    if args and args[0] == '--faction': fac = args[1]; n = int(args[2]); off = int(args[3]) if len(args) > 3 else 0; sel = [h for h in hs if h['faction'] == fac][off:off + n]
    else: sel = [byid[i] for i in args]
    cells = []
    for h in sel:
        S = spec_for(h); c = render(S); d = ImageDraw.Draw(c); d.text((6, 4), f"{h['name'][:26]}", fill=(255, 255, 255)); d.text((6, 16), f"{S['race']} | {h['look']['wpn']} | {S['idle']['name']} | r{h['rarity']}", fill=(180, 190, 220)); cells.append(c)
    cols = min(4, len(cells)); rows = (len(cells) + cols - 1) // cols; W = Image.new('RGB', (300 * cols, 400 * rows))
    for i, c in enumerate(cells): W.paste(c, (300 * (i % cols), 400 * (i // cols)))
    W.save(out); print(out, W.size)
