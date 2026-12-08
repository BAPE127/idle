"""Rig builder: draws a character as a set of articulated parts (PNG atlas + JSON skeleton)."""
import math, json
from engine import *

R_ = lambda a, b, s: a + (b - a) * s
WHITE = (255, 255, 255)

class Part:
    def __init__(s, name, parent, ox, oy, role, z, bounds, draw, amp=0, freq=0, phase=0, extra=None):
        s.name, s.parent, s.ox, s.oy, s.role, s.z, s.bounds, s.draw = name, parent, ox, oy, role, z, bounds, draw
        s.amp, s.freq, s.phase, s.extra = amp, freq, phase, extra or {}
        s.img = None; s.piv = (0, 0)
    def render(s):
        x0, y0, x1, y1 = s.bounds; cv = Canvas(x1 - x0, y1 - y0, x0, y0); s.draw(cv); img = cv.finish()
        bb = img.getbbox()
        if not bb: s.img = None; return
        s.img = img.crop(bb); s.piv = (-x0 * PPU - bb[0], -y0 * PPU - bb[1])

def pack(parts, maxw=1024):
    items = [p for p in parts if p.img is not None]; items.sort(key=lambda p: -p.img.size[1])
    x = y = rowh = 0; W = maxw; pos = {}
    for p in items:
        w, h = p.img.size
        if x + w + 2 > W: x = 0; y += rowh + 2; rowh = 0
        pos[p.name] = (x, y); x += w + 2; rowh = max(rowh, h)
    H = y + rowh + 2; H = 1 << (H - 1).bit_length() if H > 64 else 64
    atlas = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    for p in items: atlas.paste(p.img, pos[p.name])
    return atlas, pos

def export(parts, atlas_path, meta_path, header):
    for p in parts: p.render()
    atlas, pos = pack(parts)
    # bleed edge colour into transparent pixels so bilinear filtering never shows dark fringes
    import numpy as np
    from PIL import ImageFilter
    a = np.asarray(atlas, np.float32); al = a[..., 3:4] / 255; pre = Image.fromarray((a[..., :3] * al).astype(np.uint8)); aa = Image.fromarray(a[..., 3].astype(np.uint8))
    for _ in range(2):
        pb = np.asarray(pre.filter(ImageFilter.BoxBlur(2)), np.float32); ab = np.asarray(aa.filter(ImageFilter.BoxBlur(2)), np.float32)[..., None] / 255
        fill = np.clip(pb / np.maximum(ab, 1e-3), 0, 255); m = (a[..., 3:4] < 1)
        a[..., :3] = np.where(m, fill, a[..., :3]); pre = Image.fromarray((a[..., :3] * (np.maximum(a[..., 3:4], 255 * (ab > 0.02)) / 255)).astype(np.uint8)); aa = Image.fromarray(np.maximum(a[..., 3], 255 * (ab[..., 0] > 0.02)).astype(np.uint8))
    atlas = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGBA')
    atlas.save(atlas_path, optimize=True)
    names = [p.name for p in parts]; nodes = []
    for p in sorted(parts, key=lambda q: q.z):
        pass
    order = sorted(range(len(parts)), key=lambda i: parts[i].z)
    idx = {p.name: i for i, p in enumerate(parts)}
    for p in parts:
        r = pos.get(p.name); w, h = (p.img.size if p.img is not None else (0, 0))
        nodes.append(dict(n=p.name, p=idx[p.parent] if p.parent else -1, ox=p.ox, oy=p.oy, role=p.role, z=p.z, r=[r[0], r[1], w, h] if r else [0, 0, 0, 0],
                          pv=[round(p.piv[0], 1), round(p.piv[1], 1)], a=p.amp, f=p.freq, ph=p.phase, **p.extra))
    meta = dict(header); meta['unit'] = PPU; meta['aw'], meta['ah'] = atlas.size; meta['nodes'] = nodes; meta['order'] = order
    json.dump(meta, open(meta_path, 'w'), separators=(',', ':'))
    return atlas.size

# ================================================= materials
def metal(cv, P, col, **k):
    d = dict(spec=0.85, specpow=26, stripe=0.05, rim=mix(col, (200, 225, 255), 0.6), outline=1.3, texscale=3); d.update(k); paint(cv, P, col, **d)
def cloth(cv, P, col, **k):
    d = dict(tex=0.07, texscale=5, rim=mix(col, (220, 235, 255), 0.5), outline=1.3, spec=0.08); d.update(k); paint(cv, P, col, **d)
def skinp(cv, P, col, **k):
    d = dict(rim=(255, 205, 170), outline=1.1, spec=0.12, specpow=14, amb=0.55); d.update(k); paint(cv, P, col, **d)
def gold(cv, P, col=(236, 190, 84), **k):
    d = dict(spec=1.0, specpow=30, stripe=0.18, rim=(255, 240, 180), outline=1.1, gloss_tint=(255, 245, 200)); d.update(k); paint(cv, P, col, **d)
def emis(cv, P, col, r=3.0, s=1.0):
    glow(cv, P, col, r, s); paint(cv, P, mix(col, WHITE, 0.55), outline=0, flat=True)
def trim(cv, P, col=(255, 220, 130), w=0.9, gr=0): line(cv, P, w, col, glow_r=gr, glow_s=0.5)

# ================================================= parts
def feather_wing(cv, base, c_main, c_tip, span=100, rows=3, flip=1, sweep=1.0):
    """Layered feathers fanning from `base`; sx flips left/right."""
    bx, by = base
    for row in range(rows):
        n = 7 - row
        for i in range(n):
            t = i / max(1, n - 1); ang = math.radians(-70 + 125 * t) * sweep - 0.1; L = span * (1.0 - 0.18 * row) * (0.62 + 0.38 * math.sin(t * math.pi * 0.9 + 0.3))
            tipx, tipy = bx + flip * math.cos(ang) * L, by + math.sin(ang) * L * 0.9 - row * 6
            wdt = 7.5 - row * 0.8; a2 = ang + math.pi / 2
            P = catmull([(bx + flip * math.cos(ang) * 8 + flip * math.cos(a2) * wdt * 0.25, by + math.sin(ang) * 8 + math.sin(a2) * wdt * 0.25),
                         (bx + flip * math.cos(ang) * L * 0.5 + flip * math.cos(a2) * wdt, by + math.sin(ang) * L * 0.45 + math.sin(a2) * wdt),
                         (tipx, tipy),
                         (bx + flip * math.cos(ang) * L * 0.5 - flip * math.cos(a2) * wdt * 0.7, by + math.sin(ang) * L * 0.45 - math.sin(a2) * wdt * 0.7)], True, 6)
            col = mix(c_main, c_tip, t * 0.75 + row * 0.1)
            paint(cv, P, col, outline=1.0, rim=mix(col, WHITE, 0.65), spec=0.2, amb=0.55, grad=(1.05, 0.9))
def bat_wing(cv, base, col, mem, span=100, flip=1):
    bx, by = base
    fingers = [(flip * span * 0.95, -span * 0.55), (flip * span * 1.1, -span * 0.12), (flip * span * 0.95, span * 0.32), (flip * span * 0.55, span * 0.55)]
    tips = [(bx + x, by + y) for x, y in fingers]
    arm = (bx + flip * span * 0.5, by - span * 0.55)
    memb = [(bx, by + 6), arm] + tips + [(bx + flip * 8, by + span * 0.42)]
    paint(cv, catmull(memb, True, 5), mem, outline=1.2, rim=mix(mem, (255, 160, 140), 0.5), amb=0.5, tex=0.05)
    for t in tips: line(cv, [arm, t], 2.2, col)
    line(cv, [(bx, by), arm], 3.2, col)
    for t in tips: dot(cv, t, 1.8, shadec(col, 1.2))
def tail_curve(cv, pts, r0, r1, col, tip=None):
    P = []
    L = catmull(pts, False, 8); n = len(L)
    for i in range(n - 1):
        r = R_(r0, r1, i / (n - 1)); a = math.atan2(L[i + 1][1] - L[i][1], L[i + 1][0] - L[i][0])
        P.append((L[i][0] + math.cos(a + math.pi / 2) * r, L[i][1] + math.sin(a + math.pi / 2) * r))
    Q = []
    for i in range(n - 1):
        r = R_(r0, r1, i / (n - 1)); a = math.atan2(L[i + 1][1] - L[i][1], L[i + 1][0] - L[i][0])
        Q.append((L[i][0] + math.cos(a - math.pi / 2) * r, L[i][1] + math.sin(a - math.pi / 2) * r))
    poly = P + [L[-1]] + list(reversed(Q)); paint(cv, poly, col, outline=1.2, rim=mix(col, (255, 220, 200), 0.5), tex=0.08)

def weapon_part(kind, tier, c1, c2, c3, elem_col, steel_c=None, haft_c=None, wscale=1.0):
    """Weapon drawn pointing UP with grip at origin."""
    big = (1.0 + 0.12 * tier) * wscale
    def draw(cv):
        steel = steel_c or (205, 214, 232); dk = haft_c or (86, 62, 46); g = (236, 190, 84)
        if kind in ('sword', 'greatsword'):
            L = (70 if kind == 'sword' else 108) * big; W = (7 if kind == 'sword' else 12) * big
            blade = [(-W * 0.5, -10), (-W * 0.5, -L * 0.88), (0, -L), (W * 0.5, -L * 0.88), (W * 0.5, -10)]
            metal(cv, blade, steel, outline=1.4)
            line(cv, [(0, -16), (0, -L * 0.86)], W * 0.22, mix(elem_col, WHITE, 0.35), glow_r=3, glow_s=0.9)
            for i in range(3): dot(cv, (0, -L * (0.25 + i * 0.2)), W * 0.1, mix(elem_col, WHITE, 0.7), 3, 0.9)
            gold(cv, catmull([(-W * 1.4, -9), (-W * 0.6, -13), (W * 0.6, -13), (W * 1.4, -9), (W * 0.7, -5), (-W * 0.7, -5)], True, 5))
            cloth(cv, capsule((0, -5), (0, 16), 2.8, 2.8), dk); gold(cv, ellipse((0, 19), 4.2, 4.2))
            dot(cv, (0, 19), 1.8, elem_col, 3)
        elif kind == 'dagger':
            L = 34 * big; metal(cv, [(-3.4, -6), (-2.6, -L * 0.8), (0, -L), (2.6, -L * 0.8), (3.4, -6)], steel); gold(cv, ellipse((0, -6), 7, 2.2)); cloth(cv, capsule((0, -4), (0, 9), 2.4, 2.4), dk)
        elif kind == 'spear':
            L = 118 * big; cloth(cv, capsule((0, 30), (0, -L), 2.6, 2.6), dk, outline=1.2); metal(cv, [(-6.5, -L + 6), (0, -L - 36 * big), (6.5, -L + 6), (0, -L + 16)], steel)
            line(cv, [(0, -L + 12), (0, -L - 26 * big)], 1.6, mix(elem_col, WHITE, 0.5), glow_r=2.5)
            gold(cv, ellipse((0, -L + 12), 6, 3.2)); cloth(cv, [(-1, -L + 12), (-10, -L + 34), (-4, -L + 24), (0, -L + 40), (4, -L + 24), (10, -L + 34), (1, -L + 12)], c2)
        elif kind == 'staff':
            L = 112 * big; cloth(cv, capsule((0, 34), (0, -L), 2.8, 2.8), dk, outline=1.2); gold(cv, ellipse((0, -L), 7, 3)); gold(cv, ellipse((0, -L * 0.45), 4.6, 2.2))
            claw = catmull([(-9, -L - 2), (-12, -L - 16), (-7, -L - 26), (-3, -L - 14)], False, 5) + catmull([(3, -L - 14), (7, -L - 26), (12, -L - 16), (9, -L - 2)], False, 5)
            gold(cv, claw, outline=1.0)
            emis(cv, ellipse((0, -L - 16), 7.2 * big, 7.2 * big), elem_col, 7, 1.2); dot(cv, (-2, -L - 19), 2.4, WHITE, 2)
        elif kind == 'wand':
            L = 52 * big; cloth(cv, capsule((0, 14), (0, -L), 2.2, 1.6), dk); gold(cv, star((0, -L - 6), 11, 4.6, 4), outline=1.0); glow(cv, star((0, -L - 6), 8, 3, 4), elem_col, 5, 1.0); dot(cv, (0, -L - 6), 2.6, WHITE, 3)
        elif kind == 'bow':
            B = 62 * big; limb = catmull([(8, -B), (-8, -B * 0.6), (-12, 0), (-8, B * 0.6), (8, B)], False, 8)
            lp = limb + [(p[0] + 4.2, p[1]) for p in reversed(limb)]; cloth(cv, lp, (120, 78, 44), outline=1.2, tex=0.12); gold(cv, ellipse((-12, 0), 3.2, 8))
            for sgn in (-1, 1): gold(cv, ellipse((8, sgn * B), 3, 3))
            line(cv, [(8, -B), (8, B)], 0.9, (240, 236, 220))
            dot(cv, (-10, -B * 0.55), 1.8, elem_col, 3); dot(cv, (-10, B * 0.55), 1.8, elem_col, 3)
        elif kind == 'crossbow':
            metal(cv, capsule((-6, 0), (34, 0), 3, 3), (120, 90, 60)); limb = catmull([(24, -26), (30, -8), (30, 8), (24, 26)], False, 6); metal(cv, limb + [(p[0] + 4, p[1]) for p in reversed(limb)], steel); line(cv, [(24, -26), (-2, 0), (24, 26)], 1, (240, 236, 220)); gold(cv, ellipse((6, 0), 4, 4)); dot(cv, (34, 0), 2, elem_col, 3)
        elif kind == 'firearm':
            metal(cv, [(-4, -2), (60, -5), (60, 2), (-4, 5)], (80, 84, 98)); cloth(cv, [(-24, 6), (-4, -4), (-2, 8), (-16, 18)], (120, 84, 52)); gold(cv, ellipse((26, -3), 7, 2.6)); dot(cv, (60, -1.5), 2, elem_col, 4)
        elif kind == 'axe':
            L = 92 * big; cloth(cv, capsule((0, 26), (0, -L), 2.8, 2.8), dk, outline=1.2)
            for sg in (-1, 1): metal(cv, catmull([(0, -L + 14), (sg * 22 * big, -L + 2), (sg * 30 * big, -L - 14), (sg * 14, -L - 30 * big), (0, -L - 14)], True, 6), steel)
            line(cv, [(0, -L - 10), (0, -L + 8)], 1.6, elem_col, glow_r=3); gold(cv, ellipse((0, -L - 2), 5, 5))
        elif kind == 'hammer':
            L = 82 * big; cloth(cv, capsule((0, 26), (0, -L), 3.2, 3.2), dk, outline=1.2); metal(cv, [(-24 * big, -L - 24), (24 * big, -L - 24), (28 * big, -L + 8), (-28 * big, -L + 8)], (steel_c and mix(steel_c, WHITE, 0.15) or (150, 158, 176)))
            gold(cv, [(-28 * big, -L - 26), (28 * big, -L - 26), (28 * big, -L - 18), (-28 * big, -L - 18)]); gold(cv, [(-28 * big, -L + 2), (28 * big, -L + 2), (28 * big, -L + 10), (-28 * big, -L + 10)])
            emis(cv, ellipse((0, -L - 8), 8, 8), elem_col, 5)
        elif kind == 'shield':
            S = 34 * big; Pp = catmull([(-S, -S * 1.15), (S, -S * 1.15), (S * 1.05, 0), (0, S * 1.55), (-S * 1.05, 0)], True, 7)
            metal(cv, Pp, mix(c1, (200, 205, 220), 0.35), outline=1.6); trim(cv, [(x * 0.84, y * 0.84) for x, y in Pp] + [(Pp[0][0] * 0.84, Pp[0][1] * 0.84)], (255, 226, 140), 1.6)
            gold(cv, star((0, 0), S * 0.5, S * 0.22, 6)); emis(cv, ellipse((0, 0), S * 0.16, S * 0.16), elem_col, 5)
        elif kind == 'relic':
            Rr = 20 * big; glow(cv, ellipse((0, -26), Rr * 1.5, Rr * 1.5), elem_col, 9, 0.85)
            gold(cv, ellipse((0, -26), Rr + 3, Rr + 3), outline=1.2); paint(cv, ellipse((0, -26), Rr, Rr), mix(elem_col, (20, 20, 40), 0.35), outline=1.0, spec=0.9, specpow=20, rim=mix(elem_col, WHITE, 0.6))
            emis(cv, star((0, -26), Rr * 0.7, Rr * 0.28, 4), elem_col, 5, 1.3)
            for i in range(4): a = i * math.pi / 2 + 0.4; gold(cv, ellipse((math.cos(a) * (Rr + 7), -26 + math.sin(a) * (Rr + 7)), 2.6, 2.6), outline=0.8)
    pad = 45 * big
    b = {'sword': (-30, -100 * big, 30, 34), 'greatsword': (-34, -150, 34, 36), 'dagger': (-20, -50, 20, 24), 'spear': (-26, -190, 26, 48), 'staff': (-24, -175, 24, 52), 'wand': (-20, -90, 20, 28),
         'bow': (-34, -90 * big, 28, 90 * big), 'crossbow': (-14, -44, 52, 44), 'firearm': (-34, -22, 74, 30), 'axe': (-46 * wscale, -150 * wscale, 46 * wscale, 40), 'hammer': (-46 * wscale, -140 * wscale, 46 * wscale, 40), 'shield': (-60, -60, 60, 80), 'relic': (-50, -80, 50, 20)}[kind]
    return draw, b

def make_arm_parts(spec, side, z_up, z_lo, parent, ox, oy):
    """Returns (upper, lower) parts for an arm; side -1 = far/back, +1 = near/front."""
    S = spec; c1, c2, c3 = S['c1'], S['c2'], S['c3']; skin = S['skin']; ulen, llen = S['ulen'], S['llen']; heavy, robe = S['heavy'], S['robe']; claws = S['claws']; far = side < 0
    th = S['arm_r']; sleeve = c1 if (robe or S['sleeved']) else skin
    def up(cv):
        P = capsule((0, 0), (0, ulen), th * 1.05, th * 0.9)
        (cloth if S['sleeved'] or robe else skinp)(cv, P, shadec(sleeve, 0.9 if far else 1.0))
        if heavy or S['pauld']:
            pw = th * (2.6 if S['tier'] >= 5 else 2.1)
            metal(cv, catmull([(-pw, -pw * 0.3), (-pw * 0.7, -pw * 0.95), (pw * 0.7, -pw * 0.95), (pw, -pw * 0.2), (pw * 0.8, pw * 0.8), (0, pw * 1.0), (-pw * 0.8, pw * 0.8)], True, 6), mix(c1, (200, 205, 222), 0.4))
            gold(cv, catmull([(-pw * 0.8, -pw * 0.25), (0, -pw * 0.8), (pw * 0.8, -pw * 0.25)], False, 6) + [(pw * 0.8, -pw * 0.05), (0, -pw * 0.55), (-pw * 0.8, -pw * 0.05)], outline=0.6)
            if S['spikes']:
                for sg in (-0.45, 0.45): metal(cv, [(sg * pw * 0.9 - 3, -pw * 0.8), (sg * pw * 1.15, -pw * 2.1), (sg * pw * 0.9 + 3, -pw * 0.8)], (210, 215, 230), outline=0.9)
        elif robe:
            cloth(cv, catmull([(-th * 2, -th * 0.3), (-th * 0.5, -th * 1.7), (th * 1.7, -th * 1.2), (th * 2.3, th * 0.7), (0, th * 1.6)], True, 6), mix(c1, c2, 0.5)); gold(cv, ellipse((0, 0), th * 0.5, th * 0.5))
    def lo(cv):
        P = capsule((0, 0), (0, llen), th * 0.9, th * 0.65)
        if robe:   # bell sleeve
            cloth(cv, catmull([(-th * 0.95, 0), (-th * 2.4, llen * 0.85), (-th * 0.8, llen + 2), (th * 1.6, llen * 0.9), (th * 0.95, 0)], True, 6), c1)
            trim(cv, [(-th * 2.3, llen * 0.86), (-th * 0.8, llen + 1), (th * 1.55, llen * 0.9)], c3, 1.0)
        else:
            (cloth if S['sleeved'] else skinp)(cv, P, shadec(sleeve, 0.92 if far else 1.0))
            if heavy or S['bracer']:
                metal(cv, [(-th * 1.1, llen * 0.35), (th * 1.1, llen * 0.35), (th * 0.95, llen * 0.95), (-th * 0.95, llen * 0.95)], mix(c1, (205, 210, 225), 0.45))
                trim(cv, [(-th * 1.05, llen * 0.4), (th * 1.05, llen * 0.4)], c3, 1.0)
        hr = th * 1.05
        if claws:
            skinp(cv, ellipse((0, llen + hr * 0.55), hr * 1.0, hr * 1.2), skin)
            for k in (-1, 0, 1): metal(cv, [(k * hr * 0.6 - 1.2, llen + hr * 1.3), (k * hr * 0.75, llen + hr * 2.8), (k * hr * 0.6 + 1.2, llen + hr * 1.3)], (240, 236, 220), outline=0.7)
        elif heavy:
            metal(cv, ellipse((0, llen + hr * 0.5), hr * 1.15, hr * 1.25), mix(c1, (205, 210, 225), 0.4))
        else: skinp(cv, ellipse((0, llen + hr * 0.5), hr * 0.95, hr * 1.1), skin)
    R_up = 3 * th + 8; return (
        Part(f"arm{'B' if far else 'F'}_up", parent, ox, oy, 'armB_up' if far else 'armF_up', z_up, (-R_up - 4, -R_up - 8, R_up + 4, ulen + th * 2.4), up),
        Part(f"arm{'B' if far else 'F'}_lo", f"arm{'B' if far else 'F'}_up", 0, ulen, 'armB_lo' if far else 'armF_lo', z_lo, (-th * 3.4, -th * 2, th * 3.4, llen + th * 4.8), lo))
