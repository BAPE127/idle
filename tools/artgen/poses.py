"""Idle-stance library. Each archetype is a full-body pose (degrees, clockwise-positive, arms hang down at 0, negative = forward/up).
Weapon tip direction = torso + upF + loF + wp. A per-character hash picks an archetype that suits the weapon / race / rarity and jitters it."""
import hashlib

def H(s, salt=''): return int(hashlib.md5((s + salt).encode()).hexdigest()[:8], 16)

def P(torso, head, upF, loF, tip, upB, loB, legF, legB, dy=0.0):
    """tip = desired weapon direction (deg from up); wp is derived so the weapon points where we want."""
    return dict(torso=torso, head=head, upF=upF, loF=loF, wp=tip - (torso + upF + loF), upB=upB, loB=loB, legF=legF, legB=legB, dy=dy)

ARCH = {
 'ready':       P(-3, 5, -45, -70, 30, 18, -30, -12, 14),
 'shoulder':    P(-2, 3, -25, -125, -35, 12, -25, -10, 12),
 'planted':     P(4, 6, -20, -35, 180, -22, -50, -16, 14, 1),
 'planted_wide':P(2, 4, -14, -30, 176, 30, -95, -24, 22, 3),
 'staff_beside':P(-3, 4, -28, -48, 6, 28, -100, -8, 10),
 'staff_raised':P(-5, -4, -80, -40, 8, -62, -48, -10, 12),
 'staff_cast':  P(2, 2, -62, -30, -8, -88, -36, -14, 8),
 'spear_ready': P(4, 2, -46, -52, 62, -30, -90, -20, 22, 4),
 'spear_plant': P(-2, 3, -22, -40, 4, 20, -60, -6, 8),
 'bow_ready':   P(2, 2, -86, -4, 4, -78, -105, -14, 12),
 'dagger_low':  P(12, 8, -30, -95, 125, -40, -80, -26, 20, 9),
 'dagger_back': P(8, 6, 10, -100, 150, -45, -70, -22, 16, 6),
 'overhead':    P(-8, -6, -150, -25, 16, 26, -30, -14, 18),
 'point':       P(0, 2, -92, -10, 82, 24, -55, -10, 12),
 'hip':         P(-2, 6, -34, -66, 24, 38, -112, -6, 8),
 'wide_two_hand': P(6, 5, -34, -48, 150, -30, -60, -26, 20, 5),
 'regal':       P(-1, 1, -18, -30, -2, 10, -40, -4, 5),
}
BY_WEAPON = {
 'sword': ['ready', 'planted', 'point', 'hip', 'overhead', 'regal'], 'greatsword': ['shoulder', 'planted', 'planted_wide', 'wide_two_hand', 'overhead'],
 'hammer': ['shoulder', 'planted_wide', 'wide_two_hand', 'planted'], 'axe': ['shoulder', 'ready', 'wide_two_hand', 'overhead'],
 'dagger': ['dagger_low', 'dagger_back', 'hip', 'ready'], 'spear': ['spear_ready', 'spear_plant', 'point', 'regal'],
 'staff': ['staff_beside', 'staff_raised', 'staff_cast', 'regal', 'hip'], 'wand': ['staff_cast', 'staff_beside', 'hip', 'point', 'staff_raised'],
 'bow': ['bow_ready', 'hip', 'regal'], 'crossbow': ['bow_ready', 'point', 'hip'], 'firearm': ['point', 'hip', 'bow_ready', 'ready'], 'relic': ['staff_cast', 'regal', 'staff_raised', 'hip'],
}
LEGS = [(-12, 14), (-4, 6), (-22, 10), (-8, 24), (-16, 4), (-6, 16)]

def idle_for(S):
    hid = S['name']; hv = H(hid, 'idle'); wk = S['weapon']; race = S.get('race', '')
    names = BY_WEAPON.get(wk, ['ready', 'regal'])
    if S.get('tier', 0) >= 6: names = [n for n in names if n not in ('hip', 'dagger_low')] or names
    name = S.get('idle_name') or names[hv % len(names)]; a = dict(ARCH[name])
    j = lambda k, r: ((H(hid, k) % 1000) / 1000.0 * 2 - 1) * r
    for k, r in (('torso', 3), ('head', 4), ('upF', 5), ('loF', 5), ('upB', 7), ('loB', 7)): a[k] += j(k, r)
    a['wp'] += j('wp', 4)
    if race in ('demon', 'succubus', 'voidspawn', 'wolfkin', 'minotaur', 'lionfolk', 'satyr', 'horror', 'beast', 'golem') or S.get('legs') == 'digi':
        a['torso'] += 3; a['dy'] += 1; a['legF'] = max(-8, a['legF'] * 0.4); a['legB'] = min(9, a['legB'] * 0.5); a['head'] -= 3
    if race in ('angel', 'seraph', 'oracle', 'starsinger', 'wraith', 'lich', 'floating'): a['legF'] *= 0.4; a['legB'] *= 0.4; a['torso'] -= 2
    if S.get('tier', 0) >= 5 and name not in ('planted', 'planted_wide'): a['legF'] -= 4; a['legB'] += 4; a['torso'] -= 1
    if hv % 5 == 0 and name not in ('planted', 'planted_wide'): a['legF'], a['legB'] = LEGS[(hv >> 4) % len(LEGS)]
    a['name'] = name; a['breath'] = 0.7 + (hv % 7) * 0.12; a['speed'] = 0.8 + ((hv >> 8) % 9) * 0.07
    return a
