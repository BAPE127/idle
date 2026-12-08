"""Torso / legs / head / wings builders and character assembly."""
import math
from engine import *
from rig import *
from face import *

def torso_draw(S):
    sw, ww, hw = S['sw'], S['ww'], S['hw']; c1, c2, c3 = S['c1'], S['c2'], S['c3']; heavy, robe = S['heavy'], S['robe']; tier = S['tier']; ec = S['elem_col']; skin = S['skin']
    def draw(cv):
        top = -52
        if S.get('gown'):
            hem = 88; fl = hw * 2.9; st = S['gown']
            # bodice with deep neckline
            bod = catmull([(-sw * 0.8, top + 4), (-sw * 0.86, top + 16), (-ww * 1.2, -20), (-ww * 1.1, -2), (ww * 1.1, -2), (ww * 1.2, -20), (sw * 0.86, top + 16), (sw * 0.8, top + 4), (0, top - 1)], True, 6)
            skinp(cv, bod, skin, grad=(1.06, 0.88))
            bc = catmull([(-sw * 0.82, top + 10), (0, top + 20), (sw * 0.82, top + 10), (sw * 0.84, -26), (0, -20), (-sw * 0.84, -26)], True, 5); cloth(cv, bc, c2, grad=(1.1, 0.82), outline=1.2)
            trim(cv, [(-sw * 0.82, top + 10), (0, top + 20), (sw * 0.82, top + 10)], c3, 1.3, 1.5); gold(cv, ellipse((0, top + 20), 3.2, 3.2), outline=0.6); emis(cv, ellipse((0, top + 20), 1.5, 1.5), ec, 2.5)
            if st == 'tiered':
                for k in range(4):
                    y0 = -14 + k * 22; wt = fl * (0.42 + 0.2 * k); wb = fl * (0.62 + 0.24 * k); n = 8 + k
                    edge = [(wb * (-1 + 2 * i / (n - 1)), y0 + 22 + (5 if i % 2 else 0) + math.sin(i * 2.1) * 1.5) for i in range(n)]
                    P = catmull([(-wt, y0)] + [(-wb * 1.02, y0 + 14)] + edge + [(wb * 1.02, y0 + 14), (wt, y0)], True, 5) if False else [(-wt, y0), (wt, y0), (wb * 1.04, y0 + 12)] + list(reversed(edge)) + [(-wb * 1.04, y0 + 12)]
                    cloth(cv, P, mix(c2, c1, 0.08 * (k % 2)), grad=(1.12, 0.8), outline=1.2); trim(cv, [(-wb * 0.98, y0 + 24), (0, y0 + 27), (wb * 0.98, y0 + 24)], c3, 0.8)
            else:   # swooping layered gown: long panels ending in sharp points
                for side in (-1, 1):
                    for k in range(3):
                        sx = side * fl * (0.55 + 0.26 * k); tip = (sx * 1.18, hem + 6 - k * 6)
                        P = catmull([(side * ww * (0.9 - 0.2 * k), -4 + k * 4), (side * fl * (0.4 + 0.2 * k), 30), (side * fl * (0.8 + 0.2 * k), 62), tip, (side * fl * (0.55 + 0.18 * k), hem - 4), (side * fl * 0.2, hem - 8)], True, 5)
                        cloth(cv, P, mix(c1, (30, 6, 8), 0.12 * k), grad=(1.1, 0.7), outline=1.2); trim(cv, [(side * fl * (0.45 + 0.22 * k), 36), (side * fl * (0.7 + 0.22 * k), 64), (sx * 1.1, hem)], c3, 1.0, 1)
                mid = catmull([(-ww * 1.0, -4), (ww * 1.0, -4), (fl * 0.55, 54), (fl * 0.3, hem), (0, hem + 4), (-fl * 0.3, hem), (-fl * 0.55, 54)], True, 5); cloth(cv, mid, c2, grad=(1.1, 0.82), outline=1.2)
                for i in range(4): y = 8 + i * 18; trim(cv, catmull([(-fl * 0.18, y), (0, y + 6), (fl * 0.18, y - 2)], False, 5), c3, 1.0, 1)
            gold(cv, catmull([(-ww * 1.15, -9), (ww * 1.15, -9), (ww * 1.1, -2), (-ww * 1.1, -2)], True, 4)); emis(cv, ellipse((0, -5.5), 2.4, 2.4), ec, 3)
        elif S.get('bare'):
            body = catmull([(-sw * 0.9, top + 3), (-sw * 0.98, top + 14), (-ww * 1.25, -22), (-ww * 1.05, -4), (-hw * 1.1, 6), (0, 12), (hw * 1.1, 6), (ww * 1.05, -4), (ww * 1.25, -22), (sw * 0.98, top + 14), (sw * 0.9, top + 3), (0, top - 2)], True, 6)
            skinp(cv, body, skin, grad=(1.08, 0.86))
            for k in (-1, 1):   # pectoral/ab definition
                line(cv, [(k * 2.2, -30), (k * 2.4, -12)], 0.7, shadec(skin, 0.62)); line(cv, [(0, -22 + k * 5), (k * 4, -22 + k * 5)], 0.6, shadec(skin, 0.7))
            line(cv, [(0, top + 14), (0, -2)], 0.8, shadec(skin, 0.6))
            bra = catmull([(-sw * 0.62, top + 8), (sw * 0.62, top + 8), (sw * 0.66, -40), (0, -34), (-sw * 0.66, -40)], True, 5)
            (cloth if not heavy else metal)(cv, bra, mix(c1, c2, 0.15), grad=(1.1, 0.8)); trim(cv, [(-sw * 0.62, -40), (0, -34), (sw * 0.66, -40)], c3, 1.5, 1.5)
            gold(cv, ellipse((0, -36), 3.8, 3.8), outline=0.7); emis(cv, ellipse((0, -36), 2, 2), ec, 3, 1.2)
            trim(cv, [(-sw * 0.4, top + 4), (-ww * 0.5, -36)], c3, 1.2); trim(cv, [(sw * 0.4, top + 4), (ww * 0.5, -36)], c3, 1.2)
            emis(cv, ellipse((0, -6), 2.4, 2.4), ec, 3, 1.1)
            for sx in (-1, 1):   # side-hip loincloth tassets + belt chains
                cloth(cv, catmull([(sx * hw * 0.7, -4), (sx * hw * 1.5, 2), (sx * hw * 1.7, 34), (sx * hw * 0.9, 38)], True, 4), c1, grad=(1.1, 0.8)); trim(cv, [(sx * hw * 0.9, 36), (sx * hw * 1.7, 32)], c3, 1.2)
            cloth(cv, catmull([(-hw * 0.7, -2), (hw * 0.7, -2), (hw * 0.52, 44), (0, 52), (-hw * 0.52, 44)], True, 5), c2, grad=(1.05, 0.78)); trim(cv, [(-hw * 0.52, 44), (0, 52), (hw * 0.52, 44)], c3, 1.4)
            gold(cv, catmull([(-ww * 1.2, -8), (ww * 1.2, -8), (ww * 1.15, -1), (-ww * 1.15, -1)], True, 4)); gold(cv, ellipse((0, -4.5), 4.4, 3.8)); emis(cv, ellipse((0, -4.5), 2, 2), ec, 3, 1.2)
            col = catmull([(-sw * 0.5, top + 2), (-sw * 0.42, top - 6), (0, top - 9), (sw * 0.42, top - 6), (sw * 0.5, top + 2), (0, top + 10)], True, 4); gold(cv, col, outline=0.8)
        elif robe:
            hem = 84 + (6 if tier >= 5 else 0); fl = hw * (2.5 if tier >= 5 else 2.0)
            body = catmull([(-sw * 0.92, top + 2), (-sw, top + 12), (-ww * 1.1, -14), (-hw * 1.1, 8), (-fl * 0.8, hem * 0.6), (-fl, hem), (0, hem + 5), (fl, hem), (fl * 0.8, hem * 0.6), (hw * 1.1, 8), (ww * 1.1, -14), (sw, top + 12), (sw * 0.92, top + 2), (0, top - 3)], True, 6)
            cloth(cv, body, c1, grad=(1.1, 0.78), tex=0.09)
            # front panel + hem ornament
            panel = catmull([(-ww * 0.55, top + 6), (ww * 0.55, top + 6), (hw * 0.6, 10), (fl * 0.38, hem), (-fl * 0.38, hem), (-hw * 0.6, 10)], True, 5)
            cloth(cv, panel, c2, grad=(1.05, 0.85), outline=0.9)
            for i in range(5):
                y = 4 + i * (hem - 8) / 5; dd = 3.2 + i * 0.3; P = [(0, y - dd * 1.4), (dd, y), (0, y + dd * 1.4), (-dd, y)]; gold(cv, P, outline=0.5); glow(cv, [(0, y - 1), (1, y), (0, y + 1)], ec, 2.5, 0.7)
            trim(cv, [(-fl * 0.96, hem - 2), (-fl * 0.5, hem + 3), (0, hem - 1), (fl * 0.5, hem + 3), (fl * 0.96, hem - 2)], c3, 1.8, 2)
            trim(cv, [(-ww * 0.55, top + 6), (-hw * 0.6, 10), (-fl * 0.38, hem)], c3, 1.1); trim(cv, [(ww * 0.55, top + 6), (hw * 0.6, 10), (fl * 0.38, hem)], c3, 1.1)
            cloth(cv, catmull([(-ww * 1.2, -14), (ww * 1.2, -14), (ww * 1.15, -6), (-ww * 1.15, -6)], True, 4), mix(c3, c1, 0.2)); gold(cv, ellipse((0, -10), 4.4, 4.4)); emis(cv, ellipse((0, -10), 2, 2), ec, 3)
            col = catmull([(-sw * 0.5, top + 3), (-sw * 0.42, top - 6), (0, top - 9), (sw * 0.42, top - 6), (sw * 0.5, top + 3), (0, top + 10)], True, 4); cloth(cv, col, mix(c1, c2, 0.5)); trim(cv, [(-sw * 0.46, top - 3), (0, top + 6), (sw * 0.46, top - 3)], c3, 1.2)
        elif heavy:
            # tassets / fauld plates + tabard
            for i, (wmul, yy) in enumerate([(2.3, 20), (2.0, 10), (1.65, 0)]):
                plate = catmull([(-hw * wmul * 0.5, yy - 4), (hw * wmul * 0.5, yy - 4), (hw * wmul * 0.58, yy + 14), (0, yy + 20), (-hw * wmul * 0.58, yy + 14)], True, 5); metal(cv, plate, mix(c1, (190, 196, 214), 0.28))
                trim(cv, [(-hw * wmul * 0.55, yy + 12), (0, yy + 18), (hw * wmul * 0.55, yy + 12)], c3, 1.1)
            tab = catmull([(-hw * 0.5, -10), (hw * 0.5, -10), (hw * 0.62, 40 + (10 if tier >= 5 else 0)), (0, 50 + (10 if tier >= 5 else 0)), (-hw * 0.62, 40 + (10 if tier >= 5 else 0))], True, 5); cloth(cv, tab, c2, grad=(1.1, 0.8))
            trim(cv, [(-hw * 0.62, 38), (0, 48), (hw * 0.62, 38)], c3, 1.4); emis(cv, star((0, 22), 6, 2.6, 4), ec, 3, 1.1)
            cu = catmull([(-sw * 0.95, top + 3), (-sw * 1.02, top + 16), (-ww * 1.28, -22), (-ww * 1.05, -6), (0, -1), (ww * 1.05, -6), (ww * 1.28, -22), (sw * 1.02, top + 16), (sw * 0.95, top + 3), (0, top - 4)], True, 6)
            metal(cv, cu, mix(c1, (200, 205, 225), 0.34), grad=(1.12, 0.8)); trim(cv, [(-sw * 0.9, top + 6), (-sw * 0.96, top + 16), (-ww * 1.2, -20), (0, -4), (ww * 1.2, -20), (sw * 0.96, top + 16), (sw * 0.9, top + 6)], c3, 1.3, 1.5)
            line(cv, [(0, top + 2), (0, -6)], 1.0, shadec(c1, 0.35)); 
            pec = catmull([(-ww * 0.2, top + 8), (-sw * 0.72, top + 12), (-sw * 0.68, -34), (-ww * 0.3, -30)], True, 4); paint(cv, pec, mix(c1, (220, 225, 240), 0.5), outline=0.6, spec=0.6, rim=(255, 255, 255), flat=False)
            emis(cv, ellipse((0, -30), 4.2, 4.2), ec, 5, 1.4); gold(cv, ellipse((0, -30), 6.4, 6.4), outline=0.9); emis(cv, ellipse((0, -30), 3.2, 3.2), ec, 4, 1.3)
            gold(cv, catmull([(-ww * 1.15, -9), (ww * 1.15, -9), (ww * 1.1, -2), (-ww * 1.1, -2)], True, 4)); gold(cv, ellipse((0, -5.5), 5, 4.2))
            col = catmull([(-sw * 0.5, top + 2), (-sw * 0.48, top - 8), (0, top - 11), (sw * 0.48, top - 8), (sw * 0.5, top + 2), (0, top + 7)], True, 4); metal(cv, col, mix(c1, (205, 210, 225), 0.4)); trim(cv, [(-sw * 0.46, top - 5), (sw * 0.46, top - 5)], c3, 1.0)
        else:
            tun = catmull([(-sw * 0.92, top + 3), (-sw, top + 14), (-ww * 1.2, -18), (-hw * 1.2, 14), (0, 22), (hw * 1.2, 14), (ww * 1.2, -18), (sw, top + 14), (sw * 0.92, top + 3), (0, top - 2)], True, 6)
            cloth(cv, tun, c1, grad=(1.1, 0.8))
            cloth(cv, catmull([(-ww * 0.95, 4), (ww * 0.95, 4), (hw * 0.8, 32), (0, 42), (-hw * 0.8, 32)], True, 5), c2, grad=(1.0, 0.75)); trim(cv, [(-hw * 0.8, 32), (0, 42), (hw * 0.8, 32)], c3, 1.1)
            v = [(-ww * 0.5, top + 2), (0, top + 20), (ww * 0.5, top + 2)]; skinp(cv, v, skin, outline=0.5)
            ban = [(-sw * 0.88, top + 5), (-sw * 0.6, top + 5), (ww * 1.1, -12), (ww * 0.8, -12)]; cloth(cv, ban, c3, outline=0.8); gold(cv, ellipse((-sw * 0.2, top + 18), 2.6, 2.6), outline=0.5)
            cloth(cv, catmull([(-ww * 1.15, -12), (ww * 1.15, -12), (ww * 1.1, -4), (-ww * 1.1, -4)], True, 4), shadec(c3, 0.6)); gold(cv, ellipse((0, -8), 4, 3.4))
            for sx in (-1, 1): cloth(cv, catmull([(sx * hw * 1.0 - 4, -8), (sx * hw * 1.0 + 4, -8), (sx * hw * 1.0 + 4, 4), (sx * hw * 1.0 - 4, 4)], True, 3), shadec(c3, 0.7))
            scarf = catmull([(-sw * 0.5, top + 2), (sw * 0.5, top + 2), (sw * 0.46, top - 7), (0, top - 10), (-sw * 0.46, top - 7)], True, 4); cloth(cv, scarf, c3)
        if S.get('chest_glow'): glow(cv, ellipse((0, -28), 9, 9), ec, 7, 0.5)
    gw = S.get('gown'); h = 116 if (robe or gw) else 80; wd = (hw * 3.4 if gw else (hw * 2.8 if robe else max(sw, hw * 1.4) + 16)) + (10 if tier >= 5 else 0)
    return draw, (-wd, top_ := -72, wd, h + 14)

def leg_draw(S, side):
    c1, c2, c3 = S['c1'], S['c2'], S['c3']; heavy = S['heavy']; kind = S['legs']; skin = S['skin']; tr = S['leg_r']; far = side < 0; col = shadec(c1, 0.62 if not far else 0.5)
    def draw(cv):
        if kind == 'digi':   # beast / demon legs: hock bend, long foot, claws
            hip, knee, hock, ankle, toe = (0, 0), (8, 24), (-5, 50), (-1, 76), (14, 84)
            fur = S['fur']
            skinp(cv, capsule(hip, knee, tr * 1.35, tr * 1.05), fur, tex=0.14, outline=1.1); skinp(cv, capsule(knee, hock, tr * 1.05, tr * 0.8), fur, tex=0.14); skinp(cv, capsule(hock, ankle, tr * 0.8, tr * 0.7), fur, tex=0.14)
            skinp(cv, catmull([(ankle[0] - 5, ankle[1] - 2), (toe[0] + 10, toe[1] + 1), (toe[0] + 8, toe[1] + 6), (ankle[0] - 7, ankle[1] + 8)], True, 4), shadec(fur, 0.8))
            for k in range(3): metal(cv, [(toe[0] + 6 + k * 2.6, toe[1] + 2), (toe[0] + 17 + k * 2.6, toe[1] + 6), (toe[0] + 6 + k * 2.6, toe[1] + 7)], (236, 230, 214), outline=0.6)
        elif S.get('bare'):
            hip, knee, ankle = (0, 0), (1, 42), (0, 80)
            skinp(cv, capsule(hip, knee, tr * 1.3, tr * 1.0), skin, grad=(1.1, 0.85)); skinp(cv, capsule(knee, ankle, tr * 1.0, tr * 0.75), skin, grad=(1.1, 0.85))
            gold(cv, [(-tr * 1.1, 36), (tr * 1.1, 36), (tr * 1.0, 41), (-tr * 1.0, 41)], outline=0.5); gold(cv, [(-tr * 0.9, 62), (tr * 0.9, 62), (tr * 0.85, 66), (-tr * 0.85, 66)], outline=0.5)
            boot = catmull([(-tr * 0.95, 66), (tr * 0.95, 66), (tr * 1.1, 82), (tr * 3.0, 84), (tr * 3.2, 90), (-tr * 1.1, 90)], True, 4); metal(cv, boot, mix(c1, (170, 176, 196), 0.3)); trim(cv, [(-tr, 70), (tr, 70)], c3, 1.2)
        else:
            hip, knee, ankle = (0, 0), (1, 42), (0, 80)
            (metal if heavy else cloth)(cv, capsule(hip, knee, tr * 1.25, tr * 1.0), mix(col, (160, 168, 186), 0.5) if heavy else col)
            (metal if heavy else cloth)(cv, capsule(knee, ankle, tr * 1.0, tr * 0.8), mix(col, (160, 168, 186), 0.5) if heavy else col)
            if heavy:
                metal(cv, ellipse((knee[0] + 2, knee[1]), tr * 1.5, tr * 1.4), mix(c1, (210, 216, 232), 0.45)); gold(cv, ellipse((knee[0] + 2, knee[1]), tr * 0.6, tr * 0.6), outline=0.5)
                metal(cv, [(-tr * 1.0, 50), (tr * 1.0, 50), (tr * 0.85, 76), (-tr * 0.85, 76)], mix(c1, (190, 196, 214), 0.3)); trim(cv, [(-tr, 52), (tr, 52)], c3, 1.0)
            boot = catmull([(-tr * 1.0, 70), (tr * 1.0, 70), (tr * 1.1, 82), (tr * 3.2, 84), (tr * 3.4, 90), (-tr * 1.2, 90)], True, 4); (metal if heavy else cloth)(cv, boot, shadec(c2, 0.55) if not heavy else mix(c1, (170, 176, 196), 0.3))
            trim(cv, [(-tr * 1.0, 74), (tr * 1.0, 74)], c3, 1.2)
    w = 28 if kind == 'digi' else 22
    return draw, (-w, -tr * 2.5, w + 12, 96)

def head_parts(S, parent):
    """Returns list of Parts for the head (origin = neck base, head centre at (0,-14))."""
    hr = S['hr']; skin, hair, c1, c2, c3, ec = S['skin'], S['hair'], S['c1'], S['c2'], S['c3'], S['elem_col']; kind = S['head']; tier = S['tier']; eye = S['eye']; hs = S['hs']
    cy = -hr - 4
    def face_pts(w=1.0): return catmull([(-hr * 0.92 * w, cy - hr * 0.15), (-hr * 0.8 * w, cy - hr * 0.88), (0, cy - hr * 1.12), (hr * 0.82 * w, cy - hr * 0.88), (hr * 0.98 * w, cy - hr * 0.1), (hr * 0.64 * w, cy + hr * 0.78), (hr * 0.14, cy + hr * 1.12), (-hr * 0.5 * w, cy + hr * 0.88)], True, 7)
    def eyes(cv, glow_eye=False, fierce=1.0, col=None):
        col = col or eye; ey = cy + hr * 0.06
        for (ex, sc) in ((-hr * 0.16, 0.8), (hr * 0.5, 1.0)):
            e = [(ex - hr * 0.3 * sc, ey + hr * 0.04), (ex - hr * 0.05 * sc, ey - hr * 0.13 * sc * fierce), (ex + hr * 0.3 * sc, ey - hr * 0.02), (ex + hr * 0.05 * sc, ey + hr * 0.16 * sc)]
            if glow_eye: glow(cv, e, col, 3.5, 1.1); paint(cv, catmull(e, True, 5), mix(col, WHITE, 0.55), outline=0.4, flat=True)
            else:
                paint(cv, catmull(e, True, 5), (246, 244, 250), outline=0.6, flat=True)
                paint(cv, ellipse((ex + hr * 0.04, ey + hr * 0.01), hr * 0.12 * sc, hr * 0.15 * sc), col, outline=0, flat=True); dot(cv, (ex + hr * 0.05, ey + hr * 0.02), hr * 0.06 * sc, (14, 10, 24)); dot(cv, (ex - hr * 0.01, ey - hr * 0.05), hr * 0.04 * sc, WHITE)
            line(cv, [(ex - hr * 0.33 * sc, ey + hr * 0.06), (ex - hr * 0.05, ey - hr * 0.16 * sc * fierce), (ex + hr * 0.33 * sc, ey - hr * 0.04)], 1.1, shadec(skin, 0.18))
            line(cv, [(ex - hr * 0.32 * sc, ey - hr * 0.26 * sc * fierce + 1), (ex + hr * 0.34 * sc, ey - hr * 0.36 * sc * fierce - 1)], 1.3, shadec(hair, 0.7) if kind not in ('skull',) else (60, 50, 50))
    def mouth(cv, fang=False):
        my = cy + hr * 0.58; line(cv, [(hr * 0.12, my), (hr * 0.42, my + 0.4), (hr * 0.62, my - 0.4)], 0.9, shadec(skin, 0.4))
        if fang:
            for fx in (hr * 0.22, hr * 0.5): paint(cv, [(fx - 1, my), (fx, my + 4), (fx + 1.1, my)], (250, 246, 236), outline=0, flat=True)
        line(cv, [(hr * 0.44, cy + hr * 0.3), (hr * 0.52, cy + hr * 0.44)], 0.8, shadec(skin, 0.55))
    def hair_front(cv, col=None):
        col = col or hair; hl = mix(col, WHITE, 0.45)
        cap = catmull([(-hr * 1.05, cy + hr * 0.2), (-hr * 1.08, cy - hr * 0.7), (-hr * 0.4, cy - hr * 1.35), (hr * 0.5, cy - hr * 1.3), (hr * 1.08, cy - hr * 0.62), (hr * 0.98, cy - hr * 0.1), (hr * 0.5, cy - hr * 0.62), (0, cy - hr * 0.5), (-hr * 0.55, cy - hr * 0.35)], True, 7)
        paint(cv, cap, col, outline=1.1, rim=mix(col, WHITE, 0.6), tex=0.1, spec=0.35, specpow=12, gloss_tint=mix(col, WHITE, 0.5))
        sty = hs % 5
        if sty in (1, 3):   # long side locks
            lock = catmull([(hr * 0.78, cy - hr * 0.4), (hr * 1.1, cy + hr * 0.1), (hr * 1.0, cy + hr * 1.8), (hr * 0.6, cy + hr * 1.0)], True, 6); paint(cv, lock, shadec(col, 0.95), outline=1.0, rim=mix(col, WHITE, 0.5), tex=0.1)
        if sty == 2:
            for i in range(6): bx = (i - 2.5) * hr * 0.4; paint(cv, [(bx - hr * 0.2, cy - hr * 1.0), (bx - hr * 0.5 - i * 0.6, cy - hr * (1.8 + 0.25 * (i % 2))), (bx + hr * 0.3, cy - hr * 1.0)], col, outline=0.9, rim=mix(col, WHITE, 0.5))
        for k in range(3): line(cv, catmull([(-hr * (0.7 - k * 0.3), cy - hr * 1.18 + k * 1.2), (-hr * (0.1 - k * 0.2), cy - hr * 1.3 + k * 1.0), (hr * (0.5 + k * 0.1), cy - hr * 1.05 + k * 1.5)], False, 6), 0.9, alpha_mix(hl, 0.7))
    out = []
    # ---- back hair (long) ----
    if S.get('hair_flow') and kind not in ('helm', 'golem', 'skull', 'visor'):
        Lh = S.get('hair_len', 110)
        out.append(Part('hairB', parent, 0, 0, 'sway', 0.5, (-hr * 2.2, cy - hr * 2.2, hr * 2.2, cy + Lh + 20), lambda cv: hair_flow(cv, hr, cy, hair, Lh), amp=3, freq=1.5, phase=0.8))
    elif kind in ('human', 'elf', 'angel', 'vampire', 'dryad', 'helm', 'mask') and hs % 5 in (1, 3) and kind != 'helm':
        def hb(cv):
            L = 62 if hs % 5 == 1 else 44; locks = catmull([(-hr * 1.05, cy - hr * 0.5), (-hr * 1.25, cy + L * 0.4), (-hr * 0.9, cy + L), (0, cy + L * 0.82), (hr * 0.7, cy + L * 0.9), (hr * 1.0, cy + L * 0.3), (hr * 0.95, cy - hr * 0.5), (0, cy - hr * 1.2)], True, 7)
            paint(cv, locks, shadec(hair, 0.82), outline=1.2, rim=mix(hair, WHITE, 0.5), tex=0.12, grad=(1.05, 0.75))
        out.append(Part('hairB', parent, 0, 0, 'sway', 0.5, (-hr * 2, cy - hr * 2, hr * 2, cy + 74), hb, amp=4, freq=1.6, phase=0.8, extra=dict(pv_hint=1)))
    def hd(cv):
        # ---- accessories behind head ----
        if kind in ('demon', 'bull', 'vampire') or S.get('horns'):
            hc = (230, 220, 196) if kind != 'demon' else shadec(S['horn_col'], 1.0)
            for sg, sc in ((-1, 0.86), (1, 1.0)):
                if kind == 'bull': hp = catmull([(sg * hr * 0.7, cy - hr * 0.7), (sg * hr * 1.5, cy - hr * 0.9), (sg * hr * 2.2, cy - hr * 1.5), (sg * hr * 2.0, cy - hr * 2.4), (sg * hr * 1.72, cy - hr * 1.6), (sg * hr * 1.2, cy - hr * 1.2)], True, 6)
                else: hp = catmull([(sg * hr * 0.55, cy - hr * 0.95), (sg * hr * 1.15, cy - hr * 1.6), (sg * hr * 1.35, cy - hr * 2.8 * sc), (sg * hr * 0.95, cy - hr * 3.4 * sc), (sg * hr * 0.98, cy - hr * 2.3), (sg * hr * 0.4, cy - hr * 1.1)], True, 6)
                metal(cv, hp, hc, outline=1.2, spec=0.5, rim=mix(hc, WHITE, 0.4), stripe=0.3)
        if S.get('ram_horns'):
            for sg in (-1, 1): ram_horn(cv, sg, hr, cy, S.get('horn_col', (240, 236, 226)))
        if kind == 'elf' or kind == 'dryad':
            for sg in (-1, 1): skinp(cv, [(sg * hr * 0.85, cy - hr * 0.15), (sg * hr * 2.1, cy - hr * 0.75), (sg * hr * 1.0, cy + hr * 0.25)], skin)
        if kind == 'wolf' or kind == 'lion':
            for sg in (-1, 1): skinp(cv, catmull([(sg * hr * 0.4, cy - hr * 0.8), (sg * hr * 0.9, cy - hr * 1.7), (sg * hr * 1.2, cy - hr * 0.7)], True, 5), S['fur'], tex=0.12)
        if kind == 'lion':   # mane
            mane = catmull([(-hr * 1.9, cy), (-hr * 1.5, cy - hr * 1.6), (0, cy - hr * 2.0), (hr * 1.5, cy - hr * 1.6), (hr * 1.9, cy), (hr * 1.5, cy + hr * 1.8), (0, cy + hr * 2.0), (-hr * 1.5, cy + hr * 1.8)], True, 8)
            paint(cv, mane, S['mane'], outline=1.3, tex=0.25, texscale=3, stripe=0.4, rim=mix(S['mane'], WHITE, 0.5))
        # ---- head base ----
        if kind in ('human', 'elf', 'dryad', 'angel', 'vampire', 'demon', 'helm', 'mask', 'hood', 'visor'):
            skinp(cv, capsule((0, cy + hr * 0.7), (0, 0), hr * 0.3, hr * 0.38), shadec(skin, 0.85))
            if kind in ('human', 'elf', 'dryad', 'angel', 'vampire', 'demon'): human_face(cv, S, hr, cy, kind)
            elif kind in ('mask', 'hood'):
                skinp(cv, face_pts(), skin)
                if kind == 'mask': eyes(cv, glow_eye=True, fierce=1.0)
            else: skinp(cv, face_pts(), skin)
        elif kind == 'skull':
            skinp(cv, catmull([(-hr * 0.9, cy), (-hr * 0.75, cy - hr * 1.0), (0, cy - hr * 1.15), (hr * 0.85, cy - hr * 0.95), (hr * 0.95, cy - hr * 0.1), (hr * 0.6, cy + hr * 0.6), (hr * 0.1, cy + hr * 1.0), (-hr * 0.5, cy + hr * 0.7)], True, 7), (232, 226, 206), tex=0.1)
            for ex, sc in ((-hr * 0.15, 0.85), (hr * 0.5, 1.0)): paint(cv, ellipse((ex, cy + hr * 0.02), hr * 0.27 * sc, hr * 0.31 * sc), (16, 10, 24), outline=0.6, flat=True); glow(cv, ellipse((ex, cy + hr * 0.04), hr * 0.12, hr * 0.14), ec, 3, 1.3); dot(cv, (ex, cy + hr * 0.04), hr * 0.08, mix(ec, WHITE, 0.6), 2)
            paint(cv, [(hr * 0.26, cy + hr * 0.3), (hr * 0.36, cy + hr * 0.5), (hr * 0.16, cy + hr * 0.5)], (30, 20, 34), outline=0, flat=True)
            for i in range(5): line(cv, [(hr * (0.0 + i * 0.14), cy + hr * 0.78), (hr * (0.0 + i * 0.14), cy + hr * 0.98)], 0.8, (60, 50, 50))
        elif kind in ('bull', 'lion', 'wolf'):
            fur = S['fur']; skinp(cv, capsule((0, cy + hr * 0.7), (0, 0), hr * 0.55, hr * 0.62), shadec(fur, 0.85), tex=0.15)
            skinp(cv, catmull([(-hr * 0.9, cy - hr * 0.1), (-hr * 0.8, cy - hr * 0.95), (hr * 0.1, cy - hr * 1.1), (hr * 0.85, cy - hr * 0.75), (hr * 1.0, cy - hr * 0.05), (hr * 0.5, cy + hr * 0.8), (-hr * 0.5, cy + hr * 0.85)], True, 7), fur, tex=0.16, texscale=3, stripe=0.3)
            sn = catmull([(hr * 0.35, cy + hr * 0.05), (hr * 1.55, cy + hr * 0.1), (hr * 1.65, cy + hr * 0.55), (hr * 1.2, cy + hr * 0.9), (hr * 0.45, cy + hr * 0.85)], True, 6); skinp(cv, sn, mix(fur, (230, 200, 170), 0.35), tex=0.1)
            dot(cv, (hr * 1.55, cy + hr * 0.18), hr * 0.15, (30, 20, 24)); line(cv, [(hr * 0.5, cy + hr * 0.62), (hr * 1.25, cy + hr * 0.62)], 0.9, (50, 30, 30))
            eyes(cv, glow_eye=True, fierce=1.3, col=S['eye'])
            if kind == 'bull': dot(cv, (hr * 1.4, cy + hr * 0.62), hr * 0.12, (236, 190, 84), 1); 
        elif kind == 'golem':
            metal(cv, [(-hr * 0.95, cy - hr * 1.0), (hr * 0.95, cy - hr * 1.0), (hr * 1.0, cy + hr * 0.7), (-hr * 1.0, cy + hr * 0.7)], mix(c1, (150, 156, 170), 0.5)); trim(cv, [(-hr * 0.7, cy - hr * 0.1), (hr * 0.8, cy - hr * 0.1)], ec, 3.0, 4)
        elif kind == 'tentacle':
            skinp(cv, capsule((0, cy + hr * 0.7), (0, 0), hr * 0.45, hr * 0.5), shadec(skin, 0.85))
            skinp(cv, face_pts(1.05), skin, tex=0.1); dot(cv, (hr * 0.2, cy - hr * 0.1), hr * 0.52, (246, 246, 250), 1)
            glow(cv, ellipse((hr * 0.28, cy - hr * 0.1), hr * 0.3, hr * 0.3), ec, 4, 1.0); dot(cv, (hr * 0.3, cy - hr * 0.08), hr * 0.28, mix(ec, (10, 10, 30), 0.35)); dot(cv, (hr * 0.34, cy - hr * 0.08), hr * 0.13, (8, 4, 20)); dot(cv, (hr * 0.2, cy - hr * 0.2), hr * 0.07, WHITE)
            for i in range(5):
                a = -0.9 + i * 0.42; pts = [(hr * 0.1 + i * hr * 0.15 - hr * 0.35, cy + hr * 0.7), (hr * 0.15 + (i - 2) * hr * 0.5, cy + hr * 1.5 + abs(i - 2) * -2), (hr * 0.5 + (i - 2) * hr * 0.7, cy + hr * 2.5)]
                tail_curve(cv, pts, 3.2, 1.0, shadec(skin, 0.85 + 0.05 * i))
        # ---- headgear ----
        if kind == 'helm':
            hm = catmull([(-hr * 1.1, cy + hr * 0.45), (-hr * 1.15, cy - hr * 0.7), (-hr * 0.2, cy - hr * 1.4), (hr * 0.9, cy - hr * 1.1), (hr * 1.15, cy - hr * 0.1), (hr * 1.0, cy + hr * 0.5), (hr * 0.45, cy + hr * 0.1), (hr * 0.25, cy - hr * 0.5), (-hr * 0.2, cy - hr * 0.2), (-hr * 0.5, cy + hr * 0.5)], True, 6)
            metal(cv, hm, mix(c1, (205, 210, 226), 0.45), outline=1.4); gold(cv, catmull([(-hr * 0.2, cy - hr * 1.38), (hr * 0.85, cy - hr * 1.08), (hr * 0.85, cy - hr * 0.9), (-hr * 0.2, cy - hr * 1.2)], True, 4), outline=0.7)
            pl = catmull([(-hr * 0.4, cy - hr * 1.3), (-hr * 1.6, cy - hr * 1.9), (-hr * 2.6, cy - hr * 1.1), (-hr * 2.2, cy + hr * 0.2), (-hr * 1.4, cy - hr * 0.6)], True, 7); cloth(cv, pl, c2, outline=1.1, grad=(1.2, 0.8)); trim(cv, [(-hr * 0.5, cy - hr * 1.3), (-hr * 1.8, cy - hr * 1.5), (-hr * 2.3, cy - hr * 0.5)], c3, 0.8)
            wing = [(hr * 0.6, cy - hr * 1.0), (hr * 1.0, cy - hr * 1.9), (hr * 1.3, cy - hr * 1.1)]; gold(cv, wing, outline=0.6); eyes(cv, True, 1.1, mix(ec, WHITE, 0.3))
            if tier >= 6: glow(cv, hm, (255, 240, 180), 5, 0.35)
        if kind == 'hood':
            hd_ = catmull([(-hr * 1.45, cy + hr * 1.35), (-hr * 1.35, cy - hr * 0.6), (-hr * 0.5, cy - hr * 1.6), (hr * 0.6, cy - hr * 1.5), (hr * 1.3, cy - hr * 0.6), (hr * 1.3, cy + hr * 1.3), (hr * 0.5, cy + hr * 0.75), (hr * 0.8, cy - hr * 0.1), (hr * 0.4, cy - hr * 0.75), (-hr * 0.4, cy - hr * 0.8), (-hr * 0.85, cy + hr * 0.05), (-hr * 0.4, cy + hr * 0.75)], True, 5)
            skinp(cv, face_pts(0.9), shadec(skin, 0.4), outline=0); eyes(cv, True, 1.0, mix(ec, WHITE, 0.2)); cloth(cv, hd_, shadec(c1, 0.85), outline=1.4, grad=(1.1, 0.75)); trim(cv, [(-hr * 1.3, cy - hr * 0.5), (-hr * 0.5, cy - hr * 1.5), (hr * 0.6, cy - hr * 1.4), (hr * 1.2, cy - hr * 0.5)], c3, 1.2)
        if kind == 'visor':
            hm = catmull([(-hr * 1.1, cy + hr * 0.6), (-hr * 1.15, cy - hr * 0.6), (0, cy - hr * 1.3), (hr * 1.05, cy - hr * 0.7), (hr * 1.1, cy + hr * 0.2), (hr * 0.6, cy + hr * 0.95), (-hr * 0.4, cy + hr * 0.95)], True, 7)
            metal(cv, hm, mix(c1, (200, 208, 224), 0.4), outline=1.4); vis = catmull([(hr * 0.0, cy - hr * 0.15), (hr * 1.0, cy - hr * 0.3), (hr * 1.0, cy + hr * 0.15), (hr * 0.0, cy + hr * 0.2)], True, 4)
            glow(cv, vis, ec, 4.5, 1.2); paint(cv, vis, mix(ec, WHITE, 0.5), outline=0.8, flat=True, ink=(10, 8, 20))
            for i in range(3): line(cv, [(-hr * 0.9, cy + hr * 0.1 + i * 2.6), (-hr * 0.3, cy + hr * 0.1 + i * 2.6)], 0.8, shadec(c1, 0.35))
            for sg in (-1, 1): pass
            line(cv, [(-hr * 0.2, cy - hr * 1.28), (-hr * 0.6, cy - hr * 2.0)], 1.8, c3, glow_r=2)
        if kind == 'mask':
            mk = catmull([(-hr * 0.6, cy - hr * 0.55), (hr * 0.9, cy - hr * 0.6), (hr * 1.0, cy + hr * 0.2), (hr * 0.55, cy + hr * 0.95), (-hr * 0.1, cy + hr * 0.5)], True, 6); gold(cv, mk, (240, 236, 226), outline=1.1)
            for ex in (-hr * 0.12, hr * 0.5): e = [(ex - hr * 0.26, cy - hr * 0.02), (ex, cy - hr * 0.2), (ex + hr * 0.28, cy - hr * 0.04), (ex, cy + hr * 0.1)]; glow(cv, e, ec, 3, 1.1); paint(cv, e, mix(ec, WHITE, 0.55), outline=0.4, flat=True)
        if kind in ('human', 'elf', 'dryad', 'angel', 'vampire', 'mask', 'demon'):
            if S.get('hair_flow'): bangs(cv, hr, cy, hair)
            elif not S.get('bald'): hair_front(cv, hair)
        if S.get('crown'):
            cs = 1.0 + 0.25 * (tier >= 5)
            cr = [(-hr * 0.9, cy - hr * 0.95)] + [(-hr * 0.9 + i * hr * 0.36, cy - hr * (1.3 + 0.7 * (i % 2 == 0) * cs)) if False else (-hr * 0.9 + i * hr * 0.36, cy - hr * (1.55 if i % 2 == 0 else 1.2)) for i in range(6)] + [(hr * 0.9, cy - hr * 0.95)]
            gold(cv, catmull(cr[:1], True, 2) if False else cr + [(hr * 0.9, cy - hr * 1.0), (-hr * 0.9, cy - hr * 1.0)], outline=1.0)
            for i in range(0, 6, 2): emis(cv, ellipse((-hr * 0.9 + i * hr * 0.36, cy - hr * 1.6), 1.6, 1.6), ec, 2.5, 1.0)
            if tier >= 5: glow(cv, cr, (255, 230, 150), 6, 0.55)
        if S.get('antlers'):
            for sg in (-1, 1):
                for pts in ([(sg * hr * 0.5, cy - hr * 0.9), (sg * hr * 1.0, cy - hr * 2.1), (sg * hr * 0.7, cy - hr * 3.2)], [(sg * hr * 0.8, cy - hr * 1.6), (sg * hr * 1.7, cy - hr * 2.0), (sg * hr * 2.0, cy - hr * 2.9)], [(sg * hr * 0.9, cy - hr * 2.1), (sg * hr * 1.5, cy - hr * 3.3)]):
                    tail_curve(cv, pts, 2.6, 0.8, (170, 130, 84))
        if S.get('flowers'): 
            for i, (fx, fy) in enumerate([(-hr * 0.8, cy - hr * 0.9), (hr * 0.2, cy - hr * 1.3), (hr * 0.9, cy - hr * 0.8)]):
                for k in range(5): a = k * 1.2566; paint(cv, ellipse((fx + math.cos(a) * 3.4, fy + math.sin(a) * 3.4), 2.8, 2.0, a), (255, 160, 200), outline=0.4, rim=(255, 230, 240))
                dot(cv, (fx, fy), 1.8, (255, 230, 120))
    out.append(Part('head', parent, 0, -53, 'head', 8, (-hr * 3.2, cy - hr * 3.8, hr * 3.2, 10), hd))
    return out

def halo_part(S, parent):
    r = S['halo_r'] * 0.9
    def hl(cv):
        glow(cv, ellipse((0, 0), r, r), (255, 236, 160), 9, 0.7)
        for i in range(24):
            a = i * math.pi / 12; l0, l1 = r * 1.02, r * (1.38 if i % 2 == 0 else 1.2)
            line(cv, [(math.cos(a) * l0, math.sin(a) * l0), (math.cos(a) * l1, math.sin(a) * l1)], 1.6 if i % 2 == 0 else 1.0, (255, 226, 140), glow_r=2)
        c = ellipse((0, 0), r, r, 0, 64); c = c + [c[0]]
        line(cv, c, 3.2, (255, 222, 130), glow_r=3); line(cv, c, 1.3, (255, 252, 232))
        line(cv, ellipse((0, 0), r * 0.82, r * 0.82, 0, 64) + [ellipse((0, 0), r * 0.82, r * 0.82, 0, 64)[0]], 0.9, (255, 210, 120))
    R = r * 1.5 + 12
    return Part('halo', parent, 0, -34, 'sway', 3.9, (-R, -R, R, R), hl, amp=1.2, freq=1.4, phase=0)

def alpha_mix(c, t): return mix(c, (255, 255, 255), 0.0) if t >= 1 else tuple(int(v) for v in c)
