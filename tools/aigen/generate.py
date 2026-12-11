"""Generate AI character art. Usage: venv/bin/python generate.py <group heroes|enemies> <id> [<id>...]   (resumable; skips existing)
Output: data/art/ai/<group>/<id>.png  (RGBA, background removed, cropped to the figure)"""
import sys, os, json, time
sys.path.insert(0, os.path.dirname(__file__))
import torch
from diffusers import StableDiffusionPipeline, LCMScheduler
from PIL import Image
from prompts import *
torch.set_num_threads(4)
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
def cutout(im):
    try:
        from rembg import remove, new_session
        global _S
        if '_S' not in globals(): _S = new_session('isnet-anime')
        return remove(im, session=_S)
    except Exception as e:
        print('rembg unavailable, using flood fill:', e, flush=True)
        import numpy as np
        from PIL import ImageFilter
        a = np.asarray(im.convert('RGB')).astype(int); h, w, _ = a.shape; bg = np.median(np.concatenate([a[:6].reshape(-1, 3), a[:, :6].reshape(-1, 3), a[:, -6:].reshape(-1, 3)]), 0)
        d = np.abs(a - bg).sum(2) < 60; from scipy import ndimage as nd; lab, n = nd.label(d); edge = set(lab[0]) | set(lab[-1]) | set(lab[:, 0]) | set(lab[:, -1]); edge.discard(0)
        m = ~np.isin(lab, list(edge)); mm = Image.fromarray((m * 255).astype('uint8')).filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.GaussianBlur(1.0)); out = im.convert('RGBA'); out.putalpha(mm); return out
def main():
    group = sys.argv[1]; ids = sys.argv[2:]
    heroes = {h['id']: h for h in json.load(open(os.path.join(ROOT, 'data', 'heroes.json')))}
    en = {}; 
    for fn, boss in (('enemies.json', False), ('bosses.json', True)):
        for e in json.load(open(os.path.join(ROOT, 'data', fn))): en[e['id']] = (e, boss)
    L = json.load(open(os.path.join(ROOT, 'data', 'ledger.json')))   # accounting enemies and bosses
    for e in L['enemies']: en[e['id']] = (e, False)
    for e in L['bosses']: en[e['id']] = (e, True)
    out = os.path.join(ROOT, 'data', 'art', 'ai', group); os.makedirs(out, exist_ok=True)
    pipe = StableDiffusionPipeline.from_pretrained("Lykon/dreamshaper-8-lcm", torch_dtype=torch.float32, safety_checker=None); pipe.scheduler = LCMScheduler.from_config(pipe.scheduler.config)
    for i in ids:
        path = os.path.join(out, i + '.png')
        if os.path.exists(path): continue
        p = hero_prompt(heroes[i]) if group == 'heroes' else enemy_prompt(*en[i]); t = time.time()
        best = None
        for tries in range(2):
            g = torch.Generator().manual_seed(seed_of(i) + tries * 7919 + int(os.environ.get('SEEDADD', 0)))
            im = pipe(p, negative_prompt=NEG + os.environ.get('EXTRA_NEG', ''), num_inference_steps=6, guidance_scale=1.6, width=512, height=768, generator=g).images[0]
            best = im; break
        raw = os.path.join(out, 'raw_' + i + '.png'); best.save(raw)
        cut = cutout(best); bb = cut.getbbox()
        if bb: cut = cut.crop(bb)
        cut.save(path, optimize=True); print(i, round(time.time() - t), cut.size, '|', p[len(STYLE):][:80], flush=True)
main()
