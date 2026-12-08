"""Assemble complete characters from specs and preview them."""
import math, sys, json, os, hashlib
from engine import *
from rig import *
from rig2 import *

def default_spec(**kw):
    S = dict(c1=(70, 100, 190), c2=(236, 226, 200), c3=(236, 190, 84), skin=(236, 196, 160), hair=(210, 170, 90), eye=(90, 170, 230), elem_col=(255, 200, 90), fur=(150, 110, 70), mane=(200, 140, 60), horn_col=(60, 40, 50),
             tier=2, cls='warrior', build='avg', head='human', hs=0, weapon='sword', ext=[], legs='human', heavy=False, robe=False, sleeved=True, pauld=False, spikes=False, bracer=False, claws=False,
             crown=False, antlers=False, flowers=False, horns=False, scale=1.0, floaty=0, off='none', name='x')
    S.update(kw)
    b = S['build']
    dims = {'avg': (24, 11, 13, 18.5, 5.8, 5.4), 'slim': (16.5, 10.5, 13.5, 16.5, 4.6, 4.6), 'bulky': (28, 20, 22, 17.5, 8, 7.2), 'small': (17, 11.5, 14.5, 13.5, 5, 4.8)}[b]
    S['sw'], S['ww'], S['hw'], S['hr'], S['arm_r'], S['leg_r'] = dims; S['ulen'], S['llen'] = 34, 32
    if b == 'small': S['scale'] *= 0.86
    if S['tier'] >= 6: S['scale'] *= 1.32
    elif S['tier'] >= 5: S['scale'] *= 1.14
    elif S['tier'] >= 4: S['scale'] *= 1.05
    return S

def build_character(S):
    parts = []; add = parts.append
    HIP = 86
    # ----- back fx -----
    ec, c1, c2, c3 = S['elem_col'], S['c1'], S['c2'], S['c3']
    ext = S['ext']; tier = S['tier']
    if 'aura_glow' in ext: pass
    for e in ext:
        if e in ('wings_feather', 'wings_big', 'wings_bat', 'wings_dragon'):
            span = {'wings_feather': 96, 'wings_big': 140, 'wings_bat': 98, 'wings_dragon': 120}[e]; wc = S.get('wing_col', (250, 248, 255)); wt = S.get('wing_tip', mix(c3, WHITE, 0.4))
            for sg, nm, zz in ((-1, 'wingB', 0.2), (1, 'wingF', 0.3)):
                def wd(cv, sg=sg, e=e, span=span, wc=wc, wt=wt):
                    if e == 'wings_bat' or e == 'wings_dragon': bat_wing(cv, (0, 0), shadec(S['wing_bone'] if 'wing_bone' in S else c1, 0.8), S.get('wing_mem', (90, 30, 70)), span, sg)
                    else: feather_wing(cv, (0, 0), wc, wt, span, 3 if e == 'wings_feather' else 4, sg, 1.0)
                add(Part(nm, 'torso', sg * 6, -44, 'flap', zz, (-span - 24 if sg < 0 else -24, -span * 0.95, span + 24 if sg > 0 else 24, span * 0.7), wd, amp=7 if e != 'wings_big' else 5, freq=1.3, phase=0.0 if sg > 0 else 0.4, extra=dict(sg=sg)))
        if e == 'tail_demon':
            def td(cv): tail_curve(cv, [(0, 0), (-14, 14), (-34, 8), (-52, 26), (-64, 52)], 5.5, 1.6, S['skin'] if S['skin'][0] < 200 else shadec(S['skin'], 0.8)); paint(cv, [(-64, 44), (-76, 62), (-62, 58), (-50, 66), (-58, 50)], S['c3'], outline=1.0, spec=0.6, rim=(255, 220, 180))
            add(Part('tail', 'torso', -4, -2, 'sway', 0.15, (-96, -12, 20, 90), td, amp=9, freq=1.7, phase=0.5))
        if e == 'tail_lion':
            def tl(cv): tail_curve(cv, [(0, 0), (-18, 16), (-36, 10), (-50, 30)], 4, 2.4, S['fur']); paint(cv, ellipse((-52, 36), 7, 11, 0.6), S['mane'], outline=1.1, tex=0.2, stripe=0.4)
            add(Part('tail', 'torso', -4, 0, 'sway', 0.15, (-70, -12, 16, 66), tl, amp=8, freq=1.9, phase=0.2))
        if e == 'cape' or e == 'cape_big':
            big = 1.35 if (e == 'cape_big' or tier >= 5) else 1.0; wcl = S.get('cape_col', c2)
            def cp(cv, big=big, wcl=wcl):
                L = 120 * big; sp = 38 * big
                body = catmull([(-sp * 0.35, -4), (sp * 0.35, -4), (sp * 0.95, L * 0.45), (sp * 1.15, L), (sp * 0.3, L - 8), (-sp * 0.3, L + 6), (-sp * 1.1, L - 4), (-sp * 0.95, L * 0.42)], True, 7)
                cloth(cv, body, shadec(wcl, 0.82), grad=(1.15, 0.7), outline=1.4); inner = catmull([(-sp * 0.2, 0), (sp * 0.2, 0), (sp * 0.65, L * 0.5), (sp * 0.75, L - 10), (-sp * 0.7, L - 8), (-sp * 0.62, L * 0.5)], True, 6)
                cloth(cv, inner, mix(c3, wcl, 0.4), grad=(1.1, 0.75), outline=0.0); trim(cv, [(-sp * 1.05, L - 6), (-sp * 0.3, L + 5), (sp * 0.3, L - 7), (sp * 1.1, L - 1)], c3, 1.6, 1.5)
            add(Part('cape', 'torso', 0, -50, 'sway', 0.1, (-60 * big, -8, 60 * big, 150 * big), cp, amp=4.5, freq=1.5, phase=1.0))
        if e == 'tentacles' or e == 'tentacles_big':
            n = 7 if e == 'tentacles_big' else 5; col = S.get('tent_col', mix(c1, (40, 20, 70), 0.3))
            for i in range(n):
                def tn(cv, i=i, n=n):
                    a0 = -2.6 + i * (2.2 / max(1, n - 1)); L = 70 + (i % 3) * 22; pts = [(0, 0), (math.cos(a0) * L * 0.3, math.sin(a0) * L * 0.3 - 6), (math.cos(a0 + 0.5) * L * 0.65, math.sin(a0 + 0.4) * L * 0.65 + 8), (math.cos(a0 + 0.2) * L, math.sin(a0 + 0.1) * L + 24)]
                    tail_curve(cv, pts, 6, 1.2, col)
                    for k in range(5): p = pts[min(3, 1 + k // 2)]; dot(cv, (p[0] * (0.3 + k * 0.15), p[1] * (0.3 + k * 0.15)), 1.1, mix(ec, WHITE, 0.4), 2, 0.8)
                    dot(cv, pts[-1], 2.0, mix(ec, WHITE, 0.5), 4, 1.0)
                add(Part(f'tent{i}', 'torso', -4 + i * 2, -40 + i * 4, 'sway', 0.12, (-110, -90, 60, 130), tn, amp=10, freq=1.4 + i * 0.13, phase=i * 0.9))
        if e == 'tail_scorpion':
            col = S.get('tail_col', c1); band = S.get('tail_band', c2); cp = [(0, 8), (-26, 16), (-50, 8), (-62, -14), (-56, -42), (-36, -58)]
            def ts(cv):
                tail_curve(cv, cp, 7, 3.2, col)
                L = catmull(cp, False, 8)
                for i in range(5, len(L) - 6, 5):
                    a = math.atan2(L[i + 1][1] - L[i - 1][1], L[i + 1][0] - L[i - 1][0]); r = 9 - 5 * i / len(L)
                    line(cv, [(L[i][0] + math.cos(a + 1.57) * r, L[i][1] + math.sin(a + 1.57) * r), (L[i][0] - math.cos(a + 1.57) * r, L[i][1] - math.sin(a + 1.57) * r)], 1.4, band)
                end = L[-1]; st = catmull([(end[0] + 2, end[1] - 9), (end[0] + 18, end[1] - 6), (end[0] + 28, end[1] + 12), (end[0] + 20, end[1] + 6), (end[0] + 8, end[1] + 4), (end[0] - 4, end[1] + 6)], True, 6)
                paint(cv, st, mix(col, c3, 0.3), outline=1.3, spec=0.8, rim=(255, 230, 200)); gold(cv, ellipse((end[0] + 3, end[1] - 1), 6.5, 6.5), outline=0.8)
                pass
            add(Part('tail', 'torso', -6, -2, 'sway', 0.15, (-130, -130, 60, 60), ts, amp=5, freq=1.5, phase=0.4))
        if e == 'fur_collar':
            def fc(cv):
                fur = S.get('fur_col', (244, 242, 238)); n = 14
                pts = []
                for i in range(n + 1):
                    t = i / n; x = -S['sw'] * 1.25 + t * S['sw'] * 2.5; pts.append((x, -52 + 6 * math.sin(t * math.pi) - 10 * math.sin(t * math.pi) ** 0.5 - (6 if i % 2 else 0)))
                low = [(S['sw'] * 1.05 - t * S['sw'] * 2.1, -36 + (7 if int(t * 10) % 2 else 0) + 10 * math.sin(t * math.pi)) for t in [i / n for i in range(n + 1)]]
                paint(cv, pts + low, fur, outline=1.3, tex=0.0, stripe=0.4, texscale=2, rim=(255, 255, 255), spec=0.15, amb=0.6, grad=(1.08, 0.8))
                for i in range(7): x = -S['sw'] + i * S['sw'] / 3.2; line(cv, [(x, -50), (x + 3, -40)], 0.6, shadec(fur, 0.82))
            add(Part('furcol', 'torso', 0, 0, 'sway', 7.2, (-S['sw'] * 1.6, -80, S['sw'] * 1.6, -10), fc, amp=1, freq=1.2, phase=0))
        if e == 'flames':
            def fl(cv):
                for k in range(7):
                    a = -math.pi / 2 + (k - 3) * 0.36; L = 70 + 22 * (k % 2); P = catmull([(math.cos(a) * 6, math.sin(a) * 6 - 90), (math.cos(a - 0.3) * L * 0.5, math.sin(a - 0.3) * L * 0.5 - 90), (math.cos(a) * L, math.sin(a) * L - 90), (math.cos(a + 0.3) * L * 0.5, math.sin(a + 0.3) * L * 0.5 - 90)], True, 5); glow(cv, P, ec, 8, 0.8); paint(cv, P, mix(ec, (255, 255, 230), 0.4 + 0.1 * (k % 2)), outline=0, flat=True, alpha=0.85)
            add(Part('flames', 'torso', 0, -10, 'sway', 0.05, (-100, -200, 100, 20), fl, amp=3, freq=2.2, phase=0))
        if e == 'mech_back':
            def mb(cv):
                for sg in (-1, 1):
                    metal(cv, [(sg * 6, -4), (sg * 22, -24), (sg * 34, -14), (sg * 18, 14)], mix(c1, (170, 178, 196), 0.5)); trim(cv, [(sg * 10, -6), (sg * 26, -20)], ec, 2.0, 3)
                    metal(cv, [(sg * 20, -28), (sg * 28, -70), (sg * 36, -26)], (200, 208, 224)); glow(cv, ellipse((sg * 28, 6), 5, 10), ec, 6, 1.0)
            add(Part('mech', 'torso', 0, -34, 'sway', 0.1, (-50, -90, 50, 40), mb, amp=2, freq=2.0, phase=0))
        if e == 'orbs':
            for i in range(3):
                def ob(cv, i=i):
                    emis(cv, ellipse((0, 0), 6, 6), ec, 6, 1.1); gold(cv, ellipse((0, 0), 8.4, 8.4), outline=0.7); paint(cv, ellipse((0, 0), 5.6, 5.6), mix(ec, WHITE, 0.55), outline=0, flat=True)
                add(Part(f'orb{i}', 'torso', (-46 + i * 46), -72 - (i % 2) * 22, 'orbit', 7.5, (-22, -22, 22, 22), ob, amp=7, freq=1.1, phase=i * 2.1))
    # ----- body: hip root is the torso node -----
    td, tb = torso_draw(S)
    add(Part('torso', None, 0, -HIP, 'torso', 4, tb, td))
    # legs
    if S['legs'] in ('human', 'digi'):
        for sg, nm, z in ((-1, 'legB', 2), (1, 'legF', 3)):
            d, b = leg_draw(S, sg); add(Part(nm, 'torso', sg * S['hw'] * 0.5, 0, 'legB' if sg < 0 else 'legF', z, b, d))
    elif S['legs'] == 'serpent':
        def sp(cv):
            col = S.get('scale_col', (60, 150, 140)); pts = [(0, -8), (10, 26), (-14, 56), (22, 78), (-6, 92), (44, 100)]
            tail_curve(cv, pts, 15, 3.4, col)
            for i in range(14): t = i / 13; p = catmull(pts, False, 8)[int(t * (len(catmull(pts, False, 8)) - 2))]; paint(cv, ellipse(p, 3.2, 2.2), mix(col, S['c3'], 0.35), outline=0.3, flat=True, alpha=0.5)
        add(Part('serpent', 'torso', 0, 4, 'sway', 2.5, (-50, -20, 80, 118), sp, amp=3.5, freq=1.5, phase=0))
    # robe skirt hides legs: small boots peeking
    # head
    for p in head_parts(S, 'torso'): add(p)
    if 'halo' in ext: add(halo_part(S, 'head'))
    # arms
    nB = make_arm_parts(S, -1, 1.5, 1.6, 'torso', -S['sw'] * 0.86, -46)
    nF = make_arm_parts(S, 1, 6.5, 6.6, 'torso', S['sw'] * 0.86, -46)
    for p in nB + nF: add(p)
    # extra arms (gods / demons)
    if 'extra_arms' in ext:
        for k, (sgx, yo, z) in enumerate(((-1, -34, 1.4), (1, -34, 6.4))):
            S2 = dict(S); ex = make_arm_parts(S2, -1 if sgx < 0 else 1, z, z + .1, 'torso', sgx * S['sw'] * 0.7, yo)
            ex[0].name = f'armX{k}_up'; ex[1].name = f'armX{k}_lo'; ex[1].parent = ex[0].name; ex[0].role = 'armX_up'; ex[1].role = 'armX_lo'
            for p in ex: add(p)
    # weapon + off-hand
    wk = S['weapon']; d, b = weapon_part(wk, tier, c1, c2, c3, ec, S.get('steel'), S.get('haft'), S.get('wscale', 1.0))
    add(Part('weapon', 'armF_lo', 0, S['llen'] + S['arm_r'] * 1.1, 'weapon', 7, b, d, extra=dict(wk=wk)))
    if S.get('off') in ('shield', 'relic'):
        d2, b2 = weapon_part(S['off'], tier, c1, c2, c3, ec); add(Part('offhand', 'armB_lo', 0, S['llen'] + S['arm_r'] * 1.1, 'offhand', 6.9 if S['off'] == 'shield' else 7, b2, d2, extra=dict(wk=S['off'])))
    return parts

IDLE_POSE = {'torso': -4, 'head': 5, 'armF_up': -38, 'armF_lo': -52, 'weapon': 112, 'armB_up': 20, 'armB_lo': -35,
             'legF': -13, 'legB': 15, 'sway': 5, 'cape': 6, 'halo': 0}

def compose_preview(parts, S, size=(460, 520), bg=(70, 80, 100), pose=None):
    """Posed preview using the exact transform chain the runtime uses: node = parent * T(ox,oy) * R(angle about node origin)."""
    import math
    pose = IDLE_POSE if pose is None else pose
    byname = {p.name: p for p in parts}; M = {}
    k = S['scale'] * 0.9; W, H = size; cx, cy = W // 2, H - 40
    def ang(p): return math.radians(pose.get(p.name, pose.get(p.role, 0)))
    def resolve(p):
        if p.name in M: return M[p.name]
        a = ang(p)
        if p.parent is None: m = (cx + p.ox * PPU * k, cy + (p.oy + pose.get('dy', 0)) * PPU * k, a)
        else:
            px, py, pa = resolve(byname[p.parent]); c, sn = math.cos(pa), math.sin(pa)
            ox, oy = p.ox * PPU * k, p.oy * PPU * k
            m = (px + c * ox - sn * oy, py + sn * ox + c * oy, pa + a)
        M[p.name] = m; return m
    for p in parts: resolve(p); p.render()
    canvas = Image.new('RGBA', size, bg + (255,))
    for p in sorted(parts, key=lambda q: q.z):
        if p.img is None: continue
        x, y, a = M[p.name]; c, sn = math.cos(a), math.sin(a)
        # dest d = t + k*R*(src - piv)  ->  src = piv + R^-1 (d - t)/k
        coef = (c / k, sn / k, p.piv[0] - (c * x + sn * y) / k, -sn / k, c / k, p.piv[1] - (-sn * x + c * y) / k)
        layer = p.img.transform(size, Image.AFFINE, coef, Image.BICUBIC)
        canvas.alpha_composite(layer)
    return canvas
