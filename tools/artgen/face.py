"""Cleaner stylised faces (3/4 view facing right), long flowing hair, ram horns, beards."""
import math
from engine import *
from rig import *

def face_outline(hr, cy, fem=True):
    if fem: P = [(-0.9, -0.2), (-0.84, -0.8), (-0.1, -1.12), (0.7, -0.98), (0.98, -0.3), (0.92, 0.3), (0.66, 0.84), (0.3, 1.26), (-0.08, 1.12), (-0.56, 0.86)]
    else: P = [(-0.95, -0.2), (-0.86, -0.85), (-0.1, -1.14), (0.75, -1.0), (1.02, -0.3), (1.0, 0.4), (0.8, 0.95), (0.3, 1.14), (-0.3, 1.04), (-0.7, 0.8)]
    return catmull([(x * hr, cy + y * hr) for x, y in P], True, 7)

def eye(cv, hr, cy, ex, ey, w, h, irisc, lashc, skin, fem, glow_eye=False):
    X = lambda dx, dy: (ex + dx * w, ey + dy * h)
    outline = catmull([X(-0.5, 0.1), X(-0.28, -0.42), X(0.12, -0.58), X(0.5, -0.3), X(0.58, 0.08), X(0.2, 0.46), X(-0.22, 0.4)], True, 6)
    if glow_eye:
        glow(cv, outline, irisc, 2.2, 0.8); paint(cv, outline, mix(irisc, WHITE, 0.45), outline=0.4, flat=True, ink=shadec(lashc, 0.8)); paint(cv, ellipse(X(0.14, 0.0), w * 0.07, h * 0.4, 0, 14), (20, 8, 24), outline=0, flat=True); line(cv, [X(-0.55, 0.14), X(-0.3, -0.42), X(0.12, -0.6), X(0.5, -0.3), X(0.7, -0.14)], 1.5, lashc); return
    paint(cv, outline, (240, 238, 246), outline=0, flat=True)
    iris = ellipse(X(0.12, 0.02), w * 0.3, h * 0.56, 0, 24); paint(cv, iris, irisc, outline=0, flat=True)
    paint(cv, [(p[0], p[1]) for p in ellipse(X(0.12, -0.12), w * 0.3, h * 0.34, 0, 24)], shadec(irisc, 0.55), outline=0, flat=True, alpha=0.8)
    dot(cv, X(0.14, 0.0), h * 0.2, (14, 10, 24)); dot(cv, X(0.0, -0.18), h * 0.12, WHITE); dot(cv, X(0.24, 0.2), h * 0.07, (255, 255, 255))
    paint(cv, catmull([X(-0.5, 0.1), X(-0.28, -0.42), X(0.12, -0.58), X(0.5, -0.3), X(0.58, 0.08), X(0.45, -0.02), X(0.1, -0.3), X(-0.25, -0.12)], True, 6), shadec(skin, 0.5), outline=0, flat=True, alpha=0.35)
    lw = 0.8 if fem else 0.8
    line(cv, [X(-0.55, 0.14), X(-0.3, -0.42), X(0.12, -0.6), X(0.5, -0.3), X(0.66, -0.16)], lw, lashc)
    if fem: line(cv, [X(0.5, -0.3), X(0.72, -0.4)], 0.5, lashc)
    if fem: line(cv, [X(-0.4, -0.7), X(0.1, -0.9), X(0.5, -0.62)], 0.5, shadec(skin, 0.6))

def human_face(cv, S, hr, cy, kind):
    fem = S.get('female', True); skin = S['skin']; hair = S['hair']; ec = S['elem_col']
    fo = face_outline(hr, cy, fem); skinp(cv, fo, skin)
    # soft shading: jaw shadow, cheek blush, nose
    jaw = catmull([(-0.6 * hr, cy + 0.7 * hr), (0.0, cy + 1.08 * hr), (0.7 * hr, cy + 0.72 * hr), (0.4 * hr, cy + 0.5 * hr), (-0.2 * hr, cy + 0.62 * hr)], True, 5)
    paint(cv, jaw, shadec(skin, 0.7), outline=0, flat=True, alpha=0.38)
    glow(cv, ellipse((0.55 * hr, cy + 0.42 * hr), hr * 0.2, hr * 0.11), (255, 120, 130) if fem else (230, 120, 100), 1.6, 0.4)
    glow_eye = kind in ('demon', 'vampire') or S['tier'] >= 6
    lash = shadec(mix(hair, (20, 10, 30), 0.65), 0.6)
    ic = S['eye'] if not glow_eye else ec
    eye(cv, hr, cy, -0.22 * hr, cy + 0.12 * hr, hr * 0.42, hr * 0.3, ic, lash, skin, fem, glow_eye)
    eye(cv, hr, cy, 0.42 * hr, cy + 0.12 * hr, hr * 0.52, hr * 0.37, ic, lash, skin, fem, glow_eye)
    bw = 0.55 if fem else 1.25; bc = shadec(mix(hair, skin, 0.25), 0.7)
    line(cv, [(-0.5 * hr, cy - 0.12 * hr), (-0.24 * hr, cy - 0.3 * hr), (0.0, cy - 0.2 * hr)], bw, bc)
    line(cv, [(0.12 * hr, cy - 0.2 * hr), (0.44 * hr, cy - 0.4 * hr), (0.78 * hr, cy - 0.22 * hr)], bw * 1.1, bc)
    # nose (soft shadow only)
    paint(cv, [(0.6 * hr, cy + 0.5 * hr), (0.86 * hr, cy + 0.5 * hr), (0.72 * hr, cy + 0.3 * hr)], shadec(skin, 0.6), outline=0, flat=True, alpha=0.28)
    # mouth
    my = cy + 0.78 * hr
    if fem:
        lipc = mix(skin, (205, 70, 95), 0.55)
        paint(cv, catmull([(0.28 * hr, my), (0.4 * hr, my - 0.06 * hr), (0.52 * hr, my - 0.03 * hr), (0.6 * hr, my + 0.02 * hr), (0.42 * hr, my + 0.03 * hr)], True, 4), shadec(lipc, 0.85), outline=0.2, flat=True)
        paint(cv, catmull([(0.3 * hr, my + 0.02 * hr), (0.58 * hr, my + 0.03 * hr), (0.48 * hr, my + 0.13 * hr), (0.38 * hr, my + 0.1 * hr)], True, 4), lipc, outline=0.2, flat=True)
    else:
        line(cv, [(0.26 * hr, my + 0.02 * hr), (0.44 * hr, my + 0.05 * hr), (0.62 * hr, my)], 0.8, shadec(skin, 0.35))
    if kind in ('demon', 'vampire'):
        for fx in (0.34 * hr, 0.5 * hr): paint(cv, [(fx - 0.9, my + 0.02 * hr), (fx, my + 0.22 * hr), (fx + 0.9, my + 0.02 * hr)], (252, 248, 240), outline=0.2, flat=True)
    if S.get('beard'):
        bc2 = S.get('beard_col', hair); b = catmull([(-0.6 * hr, cy + 0.0), (-0.55 * hr, cy + 0.7 * hr), (-0.2 * hr, cy + 1.45 * hr), (0.35 * hr, cy + 1.75 * hr), (0.9 * hr, cy + 1.2 * hr), (1.0 * hr, cy + 0.4 * hr), (0.85 * hr, cy + 0.62 * hr), (0.6 * hr, cy + 0.82 * hr), (0.35 * hr, cy + 0.66 * hr), (0.0, cy + 0.7 * hr), (-0.3 * hr, cy + 0.3 * hr)], True, 6)
        paint(cv, b, bc2, outline=1.1, tex=0.1, stripe=0.35, rim=mix(bc2, WHITE, 0.5), spec=0.25, specpow=10)
        paint(cv, catmull([(0.35 * hr, cy + 0.6 * hr), (0.95 * hr, cy + 0.55 * hr), (0.85 * hr, cy + 0.74 * hr), (0.45 * hr, cy + 0.72 * hr)], True, 4), bc2, outline=0.8, rim=mix(bc2, WHITE, 0.5), stripe=0.3)

def hair_flow(cv, hr, cy, col, L=110, rng=0.0):
    """Long wavy back hair, falling behind the shoulders. Origin = neck base."""
    hl = mix(col, WHITE, 0.45); dk = shadec(col, 0.55)
    top = cy - hr * 1.2
    body = catmull([(-hr * 1.05, cy - hr * 0.2), (-hr * 1.2, cy - hr * 0.9), (-hr * 0.4, top), (hr * 0.6, top + 2), (hr * 1.15, cy - hr * 0.6), (hr * 1.25, cy + hr * 0.4), (hr * 1.0, cy + L * 0.45), (hr * 1.35, cy + L * 0.8), (hr * 0.6, cy + L), (hr * 0.1, cy + L * 0.82), (-hr * 0.4, cy + L * 1.0), (-hr * 0.9, cy + L * 0.7), (-hr * 1.35, cy + L * 0.5), (-hr * 1.15, cy + hr * 0.5)], True, 8)
    paint(cv, body, shadec(col, 0.78), outline=1.3, rim=mix(col, WHITE, 0.55), grad=(1.12, 0.62), tex=0.05)
    for k in range(9):
        x0 = -hr * 0.9 + k * hr * 0.22; wob = math.sin(k * 1.7) * hr * 0.2
        pts = [(x0, cy - hr * 0.8), (x0 * 1.15 + wob, cy + L * 0.2), (x0 * 1.1 - wob, cy + L * 0.55), (x0 * 1.25 + wob * 0.6, cy + L * (0.8 + 0.1 * math.sin(k)))]
        line(cv, catmull(pts, False, 8), 0.7 if k % 2 else 1.1, hl if k % 3 == 0 else dk)

def bangs(cv, hr, cy, col):
    hl = mix(col, WHITE, 0.5)
    cap = catmull([(-hr * 1.08, cy + hr * 0.35), (-hr * 1.1, cy - hr * 0.7), (-hr * 0.35, cy - hr * 1.3), (hr * 0.6, cy - hr * 1.26), (hr * 1.1, cy - hr * 0.55), (hr * 1.0, cy - hr * 0.05), (hr * 0.62, cy - hr * 0.5), (hr * 0.15, cy - hr * 0.62), (-hr * 0.3, cy - hr * 0.35), (-hr * 0.7, cy + hr * 0.2)], True, 8)
    paint(cv, cap, col, outline=1.2, rim=mix(col, WHITE, 0.6), spec=0.5, specpow=10, gloss_tint=mix(col, WHITE, 0.5), stripe=0.12)
    for sgn, ln in ((1, 0.9), (0.35, 1.0), (-0.3, 0.8)):
        line(cv, catmull([(sgn * hr * 0.5 - hr * 0.1, cy - hr * 1.2), (sgn * hr * 0.6, cy - hr * 0.8), (sgn * hr * 0.55 + hr * 0.2, cy - hr * 0.35 * ln)], False, 6), 0.8, hl)
    # side lock + ahoge
    lock = catmull([(hr * 0.92, cy - hr * 0.45), (hr * 1.2, cy + hr * 0.2), (hr * 1.05, cy + hr * 1.5), (hr * 0.75, cy + hr * 0.7)], True, 6); paint(cv, lock, shadec(col, 0.92), outline=1.0, rim=mix(col, WHITE, 0.5))
    line(cv, catmull([(-hr * 0.1, cy - hr * 1.25), (-hr * 0.35, cy - hr * 1.7), (hr * 0.15, cy - hr * 1.95), (hr * 0.3, cy - hr * 1.75)], False, 6), 1.1, col)

def ram_horn(cv, sg, hr, cy, col):
    """Thick horn sweeping up and back then curling forward/down around the ear."""
    cx0, cy0 = sg * hr * 0.75, cy - hr * 0.7
    pts = []; N = 26
    for i in range(N + 1):
        t = i / N; a = 0.6 + t * 4.4; r = hr * (1.55 - 1.1 * t)
        pts.append((cx0 + sg * (math.cos(a + math.pi) * r * 0.9 + hr * 0.2) * -1 * -1 if False else cx0 + sg * (-math.cos(a) * r) + sg * hr * 0.3, cy0 + (-math.sin(a)) * r * 0.95 + hr * 0.2))
    L, Rr = [], []
    for i, p in enumerate(pts):
        q = pts[min(i + 1, N)]; o = pts[max(i - 1, 0)]; ang = math.atan2(q[1] - o[1], q[0] - o[0]); w = hr * (0.34 * (1 - i / N) + 0.04)
        L.append((p[0] + math.cos(ang + math.pi / 2) * w, p[1] + math.sin(ang + math.pi / 2) * w)); Rr.append((p[0] + math.cos(ang - math.pi / 2) * w, p[1] + math.sin(ang - math.pi / 2) * w))
    poly = L + list(reversed(Rr)); metal(cv, poly, col, outline=1.3, stripe=0.0, spec=0.6, rim=mix(col, WHITE, 0.6), grad=(1.1, 0.8))
    for k in range(1, 9):
        i = int(k * N / 9); line(cv, [L[i], Rr[i]], 0.5, shadec(col, 0.62))
