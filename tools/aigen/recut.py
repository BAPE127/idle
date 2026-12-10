"""Re-run background removal on saved raw renders with a hard-ish alpha + defringe. Usage: recut.py group [ids...]"""
import sys, os, numpy as np
from PIL import Image, ImageFilter
from rembg import remove, new_session
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..')); group = sys.argv[1]; d = os.path.join(ROOT, 'data', 'art', 'ai', group)
ids = sys.argv[2:] or [f[4:-4] for f in os.listdir(d) if f.startswith('raw_')]
S = new_session('isnet-anime')
for i in ids:
    raw = Image.open(os.path.join(d, 'raw_' + i + '.png')).convert('RGB'); cut = remove(raw, session=S, only_mask=True)
    a = np.asarray(cut, np.float32) / 255
    if (a > 0.5).mean() < 0.05: a = np.asarray(remove(raw, session=new_session('u2net'), only_mask=True), np.float32) / 255   # dark/low-contrast renders: isnet-anime finds nothing
    a = np.clip((a - 0.35) / 0.3, 0, 1)   # hard-ish edge
    m = Image.fromarray((a * 255).astype('uint8')).filter(ImageFilter.MinFilter(3)).filter(ImageFilter.GaussianBlur(0.9)); a = np.asarray(m, np.float32) / 255
    rgb = np.asarray(raw, np.float32); rgba = np.dstack([rgb, a * 255]).astype('uint8'); im = Image.fromarray(rgba, 'RGBA'); bb = im.getchannel('A').point(lambda v: 255 if v > 40 else 0).getbbox()
    if bb: im = im.crop(bb)
    im.save(os.path.join(d, i + '.png'), optimize=True); print(i, im.size)
