"""Offline painterly shading engine: draws shapes with volume lighting, rim light, outlines and bloom.
Every shape is lit from a height field (blurred mask) so any silhouette gets a rounded, painted look."""
import math, random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

SS = 3          # supersampling
PPU = 2         # output pixels per world unit

def clamp01(a): return np.clip(a, 0, 1)
def hexc(h): h = h.lstrip('#'); return tuple(int(h[i:i+2], 16) for i in (0, 2, 4))
def mix(a, b, t): return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))
def shadec(c, k): return tuple(max(0, min(255, v * k)) for v in c)

class Canvas:
    """RGBA float canvas, coordinates in world units with origin at top-left of the part."""
    def __init__(self, w, h, ox=0.0, oy=0.0):
        self.w, self.h = int(math.ceil(w)), int(math.ceil(h)); self.ox, self.oy = ox, oy   # (ox,oy): world coords of canvas top-left
        self.W, self.H = self.w * PPU * SS, self.h * PPU * SS
        self.rgb = np.zeros((self.H, self.W, 3), np.float32); self.a = np.zeros((self.H, self.W), np.float32)
    def px(self, x, y): return ((x - self.ox) * PPU * SS, (y - self.oy) * PPU * SS)
    def pts(self, P): return [self.px(x, y) for x, y in P]
    def over(self, rgb, a, box):   # composite premult-free rgb (H,W,3) over canvas inside box
        x0, y0, x1, y1 = box; ca = self.a[y0:y1, x0:x1]; na = a + ca * (1 - a)
        with np.errstate(divide='ignore', invalid='ignore'):
            out = (rgb * a[..., None] + self.rgb[y0:y1, x0:x1] * (ca * (1 - a))[..., None]) / np.maximum(na, 1e-6)[..., None]
        self.rgb[y0:y1, x0:x1] = out; self.a[y0:y1, x0:x1] = na
    def add(self, rgb, a, box):   # additive light (bloom)
        x0, y0, x1, y1 = box; self.rgb[y0:y1, x0:x1] = np.minimum(255, self.rgb[y0:y1, x0:x1] + rgb * a[..., None]); self.a[y0:y1, x0:x1] = np.maximum(self.a[y0:y1, x0:x1], np.minimum(1, a * 0.9))
    def finish(self):
        img = Image.fromarray(np.dstack([np.clip(self.rgb, 0, 255), np.clip(self.a, 0, 1) * 255]).astype(np.uint8), 'RGBA')
        img = img.resize((self.w * PPU, self.h * PPU), Image.LANCZOS)
        # premultiplied-safe edge colour bleed: fill transparent pixels with nearby colour to avoid dark fringes when filtered
        return img

# ---------- geometry ----------
def catmull(P, closed=True, n=8):
    P = list(P); m = len(P); out = []
    rng = range(m) if closed else range(m - 1)
    for i in rng:
        p0 = P[(i - 1) % m] if closed or i > 0 else P[i]; p1 = P[i]; p2 = P[(i + 1) % m]; p3 = P[(i + 2) % m] if closed or i + 2 < m else P[(i + 1) % m]
        for s in range(n):
            u = s / n; u2 = u * u; u3 = u2 * u
            out.append(tuple(0.5 * ((2 * p1[k]) + (-p0[k] + p2[k]) * u + (2 * p0[k] - 5 * p1[k] + 4 * p2[k] - p3[k]) * u2 + (-p0[k] + 3 * p1[k] - 3 * p2[k] + p3[k]) * u3) for k in (0, 1)))
    return out
def bezier(p0, p1, p2, p3, n=16):
    return [tuple((1 - t) ** 3 * p0[k] + 3 * (1 - t) ** 2 * t * p1[k] + 3 * (1 - t) * t * t * p2[k] + t ** 3 * p3[k] for k in (0, 1)) for t in [i / n for i in range(n + 1)]]
def ribbon(L, R): return list(L) + list(reversed(list(R)))
def capsule(p0, p1, r0, r1, n=10):
    dx, dy = p1[0] - p0[0], p1[1] - p0[1]; a0 = math.atan2(dy, dx); out = []
    for i in range(n + 1): a = a0 - math.pi / 2 + math.pi * i / n; out.append((p1[0] + math.cos(a) * r1, p1[1] + math.sin(a) * r1))
    for i in range(n + 1): a = a0 + math.pi / 2 + math.pi * i / n; out.append((p0[0] + math.cos(a) * r0, p0[1] + math.sin(a) * r0))
    return out
def ellipse(c, rx, ry, rot=0, n=40):
    out = []
    for i in range(n):
        a = 2 * math.pi * i / n; x, y = math.cos(a) * rx, math.sin(a) * ry
        out.append((c[0] + x * math.cos(rot) - y * math.sin(rot), c[1] + x * math.sin(rot) + y * math.cos(rot)))
    return out
def rot_pts(P, c, ang):
    ca, sa = math.cos(ang), math.sin(ang); return [(c[0] + (x - c[0]) * ca - (y - c[1]) * sa, c[1] + (x - c[0]) * sa + (y - c[1]) * ca) for x, y in P]
def star(c, r0, r1, n, rot=-math.pi / 2):
    return [(c[0] + math.cos(rot + i * math.pi / n) * (r0 if i % 2 == 0 else r1), c[1] + math.sin(rot + i * math.pi / n) * (r0 if i % 2 == 0 else r1)) for i in range(2 * n)]

_rng = np.random.RandomState(7)
_noise_cache = {}
def noise(h, w, scale, seed=1):
    key = (h, w, scale, seed)
    if key not in _noise_cache:
        r = np.random.RandomState(seed); small = r.rand(max(2, h // scale + 2), max(2, w // scale + 2)).astype(np.float32)
        img = Image.fromarray((small * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC); _noise_cache[key] = np.asarray(img, np.float32) / 255
        if len(_noise_cache) > 40: _noise_cache.pop(next(iter(_noise_cache)))
    return _noise_cache[key]

def mask_of(cv, P, box_pad=0):
    pp = cv.pts(P); xs = [p[0] for p in pp]; ys = [p[1] for p in pp]
    pad = 6 * SS * PPU + box_pad
    x0, y0 = max(0, int(min(xs)) - pad), max(0, int(min(ys)) - pad); x1, y1 = min(cv.W, int(max(xs)) + pad), min(cv.H, int(max(ys)) + pad)
    if x1 <= x0 or y1 <= y0: return None, None
    im = Image.new('L', (x1 - x0, y1 - y0), 0); ImageDraw.Draw(im).polygon([(x - x0, y - y0) for x, y in pp], fill=255)
    return im, (x0, y0, x1, y1)

def paint(cv, P, base, light=(-0.6, -0.75), rim=None, rimdir=(0.8, -0.35), outline=1.2, ink=None, spec=0.0, specpow=22, tex=0.0, texscale=5, stripe=0.0,
          grad=None, round_=None, amb=0.46, gloss_tint=None, shadow_tint=(0.55, 0.52, 0.95), seed=3, emissive=0.0, alpha=1.0, flat=False):
    """Fill polygon P (world units) with volume-lit colour. outline in world units (0 = none)."""
    im, box = mask_of(cv, P, int(outline * PPU * SS * 1.5) + 4)
    if im is None: return
    x0, y0, x1, y1 = box; m = np.asarray(im, np.float32) / 255
    area = m.sum()
    if area < 4: return
    ink = ink or tuple(int(v) for v in (base[0] * 0.2 + 12, base[1] * 0.17 + 8, base[2] * 0.26 + 20))
    if outline > 0:
        o = max(1, int(outline * PPU * SS * 0.5)); big = im.filter(ImageFilter.MaxFilter(2 * o + 1)); mb = np.asarray(big, np.float32) / 255
        cv.over(np.broadcast_to(np.array(ink, np.float32), mb.shape + (3,)), mb * alpha, box)
    if flat:
        cv.over(np.broadcast_to(np.array(base, np.float32), m.shape + (3,)), m * alpha, box); return
    r = round_ if round_ else max(3.0, 0.5 * math.sqrt(area) * 0.34)
    h = np.asarray(im.filter(ImageFilter.GaussianBlur(r)), np.float32) / 255
    gy, gx = np.gradient(h); k = r * 2.2
    nx, ny = -gx * k, -gy * k; nz = np.ones_like(nx); ln = np.sqrt(nx * nx + ny * ny + nz * nz); nx /= ln; ny /= ln; nz /= ln
    lx, ly, lz = light[0], light[1], 0.62; ll = math.sqrt(lx * lx + ly * ly + lz * lz); lx /= ll; ly /= ll; lz /= ll
    lam = np.clip(nx * lx + ny * ly + nz * lz, 0, 1)
    b = np.array(base, np.float32)
    shade = amb + (1.05 - amb) * lam
    col = b[None, None, :] * shade[..., None]
    sh = (1 - lam)[..., None]; st = np.array(shadow_tint, np.float32)[None, None, :]
    col = col * (1 - 0.35 * sh) + (b[None, None, :] * st) * 0.35 * sh                       # cool shadows
    col = col + (np.array([255, 235, 200], np.float32)[None, None, :] - col) * (np.clip(lam - 0.72, 0, 1) * 0.55)[..., None] * 0.5   # warm highlights
    if grad:   # vertical gradient multiplier (top, bottom)
        yy = np.linspace(grad[0], grad[1], m.shape[0], dtype=np.float32)[:, None, None]; col = col * yy
    if tex > 0:
        n = noise(m.shape[0], m.shape[1], max(2, texscale * SS), seed); col = col * (1 + (n[..., None] - 0.5) * tex)
    if stripe > 0:   # brushed metal / fur strokes
        n = noise(m.shape[0], m.shape[1], max(2, texscale * SS), seed + 9); n2 = np.asarray(Image.fromarray((n * 255).astype(np.uint8)).filter(ImageFilter.BoxBlur(1)), np.float32) / 255
        col = col * (1 + (n2[..., None] - 0.5) * stripe)
    if spec > 0:
        hx, hy, hz = lx + 0, ly + 0, lz + 1.0; hl = math.sqrt(hx * hx + hy * hy + hz * hz); sp = np.clip((nx * hx + ny * hy + nz * hz) / hl, 0, 1) ** specpow * spec
        sc = np.array(gloss_tint or (255, 248, 230), np.float32); col = col + sc[None, None, :] * sp[..., None]
    if rim is not None:
        rx, ry = rimdir; rl = math.hypot(rx, ry); rx /= rl; ry /= rl; edge = np.clip(1 - nz, 0, 1); rv = np.clip(nx * rx + ny * ry, 0, 1) * edge ** 0.9
        col = col + (np.array(rim, np.float32)[None, None, :]) * (rv * 1.25)[..., None]
    if emissive > 0: col = col + b[None, None, :] * emissive
    cv.over(np.clip(col, 0, 255), m * alpha, box)

def glow(cv, P, color, radius, strength=1.0, fill=True):
    im, box = mask_of(cv, P, int(radius * PPU * SS * 3))
    if im is None: return
    m = np.asarray(im.filter(ImageFilter.GaussianBlur(radius * PPU * SS)), np.float32) / 255
    cv.add(np.broadcast_to(np.array(color, np.float32), m.shape + (3,)), np.clip(m * strength, 0, 1), box)

def line(cv, P, width, color, glow_r=0, glow_s=0.8, shade_=True):
    """Stroked polyline (flat colour) with optional bloom."""
    pp = cv.pts(P); xs = [p[0] for p in pp]; ys = [p[1] for p in pp]; pad = int((width + glow_r * 3) * PPU * SS) + 6
    x0, y0, x1, y1 = max(0, int(min(xs)) - pad), max(0, int(min(ys)) - pad), min(cv.W, int(max(xs)) + pad), min(cv.H, int(max(ys)) + pad)
    if x1 <= x0 or y1 <= y0: return
    im = Image.new('L', (x1 - x0, y1 - y0), 0); d = ImageDraw.Draw(im); w = max(1, int(width * PPU * SS))
    d.line([(x - x0, y - y0) for x, y in pp], fill=255, width=w, joint='curve')
    for (x, y) in (pp[0], pp[-1]): d.ellipse([x - x0 - w / 2, y - y0 - w / 2, x - x0 + w / 2, y - y0 + w / 2], fill=255)
    m = np.asarray(im, np.float32) / 255
    if glow_r > 0:
        g = np.asarray(im.filter(ImageFilter.GaussianBlur(glow_r * PPU * SS)), np.float32) / 255; cv.add(np.broadcast_to(np.array(color, np.float32), g.shape + (3,)), np.clip(g * glow_s * 1.6, 0, 1), (x0, y0, x1, y1))
    cv.over(np.broadcast_to(np.array(color, np.float32), m.shape + (3,)), m, (x0, y0, x1, y1))

def dot(cv, c, r, color, glow_r=0, glow_s=1.0):
    P = ellipse(c, r, r, 0, 24)
    if glow_r: glow(cv, P, color, glow_r, glow_s)
    paint(cv, P, color, outline=0, flat=True)

def soft_shadow(cv, P, strength=0.5, blur=3):
    glow_c = (10, 6, 20)
    im, box = mask_of(cv, P, int(blur * PPU * SS * 3))
    if im is None: return
    m = np.asarray(im.filter(ImageFilter.GaussianBlur(blur * PPU * SS)), np.float32) / 255
    cv.over(np.broadcast_to(np.array(glow_c, np.float32), m.shape + (3,)), m * strength, box)
