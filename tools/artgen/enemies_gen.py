"""Enemy and boss rigs. Shapes from data/enemies.json + data/bosses.json map to body plans; bosses get hand-set god/demon/titan kits."""
import json, os, sys
from heroes_gen import *

ELEM_ACC = {'fire': (255, 120, 40), 'water': (70, 200, 255), 'nature': (130, 230, 90), 'storm': (255, 230, 90), 'light': (255, 240, 170), 'dark': (200, 90, 255)}
WPN = {'warrior': ['sword', 'axe'], 'guardian': ['hammer', 'sword'], 'mage': ['staff', 'wand'], 'ranger': ['bow', 'crossbow', 'firearm'], 'assassin': ['dagger', 'dagger'], 'controller': ['staff', 'spear'], 'cleric': ['wand', 'staff'], 'summoner': ['relic', 'staff']}
BOSS = {
 'boss_hollow_king': dict(head='skull', crown=True, heavy=True, pauld=True, spikes=True, ext=['cape_big', 'flames'], weapon='greatsword'),
 'boss_wyrmwood': dict(head='bull', antlers=True, legs='digi', bare=True, claws=True, build='bulky', ext=['tail_lion', 'cape'], weapon='axe'),
 'boss_ignaroth': dict(head='golem', heavy=True, pauld=True, spikes=True, build='bulky', ext=['flames', 'extra_arms'], weapon='hammer'),
 'boss_overlord': dict(head='visor', heavy=True, pauld=True, build='bulky', ext=['mech_back', 'extra_arms'], weapon='greatsword'),
 'boss_thalassara': dict(head='elf', legs='serpent', bare=True, crown=True, ext=['tentacles', 'halo'], weapon='spear'),
 'boss_archon': dict(head='angel', robe=True, crown=True, ext=['wings_big', 'halo'], weapon='staff'),
 'boss_yognul': dict(head='tentacle', robe=True, ext=['tentacles_big', 'flames'], weapon='staff'),
 'boss_chronarch': dict(head='mask', robe=True, crown=True, ext=['orbs', 'halo', 'wings_feather'], weapon='staff'),
 'boss_hydra': dict(head='demon', horns=True, legs='serpent', bare=True, build='bulky', ext=['tentacles_big'], weapon='axe'),
 'boss_titan': dict(head='golem', heavy=True, pauld=True, spikes=True, build='bulky', ext=['extra_arms'], weapon='hammer'),
 'boss_phoenix': dict(head='angel', bare=True, crown=True, ext=['wings_big', 'flames'], weapon='staff'),
 'boss_dragon': dict(head='golem', heavy=True, pauld=True, build='bulky', ext=['wings_dragon', 'mech_back'], weapon='greatsword'),
 'boss_lich': dict(head='skull', robe=True, crown=True, ext=['orbs', 'cape_big', 'flames'], weapon='staff'),
 'boss_mirror': dict(head='helm', heavy=True, pauld=True, spikes=True, ext=['cape_big', 'halo'], weapon='sword', off='shield'),
 'boss_leviathan': dict(head='tentacle', heavy=True, pauld=True, build='bulky', ext=['tentacles_big', 'flames'], weapon='hammer'),
}
SHAPE = {
 'humanoid': [dict(head='skull', heavy=False), dict(head='helm', heavy=True, pauld=True), dict(head='hood', robe=True), dict(head='demon', horns=True, claws=True, bare=True), dict(head='mask'), dict(head='human', bare=True, bracer=True)],
 'golem': [dict(head='golem', heavy=True, pauld=True, build='bulky', bracer=True), dict(head='golem', heavy=True, pauld=True, spikes=True, build='bulky')],
 'beast': [dict(head='wolf', legs='digi', bare=True, claws=True), dict(head='lion', legs='digi', bare=True, claws=True, build='bulky')],
 'tentacle': [dict(head='tentacle', robe=True, ext=['tentacles'])],
 'winged': [dict(head='demon', horns=True, legs='digi', ext=['wings_bat', 'tail_demon'], claws=True), dict(head='angel', robe=True, ext=['wings_feather'])],
 'floating': [dict(head='skull', robe=True, ext=['orbs']), dict(head='mask', robe=True, ext=['orbs']), dict(head='hood', robe=True, ext=['flames'])],
 'serpent': [dict(head='human', legs='serpent', bare=True), dict(head='demon', horns=True, legs='serpent', bare=True)],
}

def blob_parts(col, acc):
    def bd(cv):
        paint(cv, catmull([(-30, 0), (-34, -22), (-18, -50), (0, -56), (20, -48), (34, -22), (30, 0), (10, 6), (-12, 6)], True, 7), col, outline=1.5, spec=0.9, specpow=18, rim=mix(col, (255, 255, 255), 0.6), amb=0.55)
        for ex in (-9, 9): dot(cv, (ex, -30), 5.2, (250, 250, 255), 1); dot(cv, (ex + 1.2, -29), 2.6, (20, 16, 40))
        glow(cv, ellipse((0, -24), 20, 14), acc, 8, 0.25)
    return [Part('torso', None, 0, -6, 'torso', 4, (-50, -80, 50, 20), bd)]

def spec_enemy(e, boss):
    eid = e['id']; hv = H(eid); sh = e['shape']; col = tuple(e['color']); acc = ELEM_ACC[e['element']]
    ov = dict(BOSS[eid]) if boss and eid in BOSS else dict(pick(SHAPE[sh], hv >> 3))
    ext = list(ov.pop('ext', [])); weapon = ov.pop('weapon', pick(WPN[e['role']], hv >> 5)); head = ov.get('head', 'human'); build = ov.pop('build', 'avg')
    robe = ov.pop('robe', False); heavy = ov.pop('heavy', False)
    if ov.get('bare'): robe = heavy = False
    c1 = mix(col, (24, 20, 36), 0.1); c2 = mix(col, (40, 30, 50), 0.45); c3 = mix(acc, (255, 255, 255), 0.1)
    skin = mix(col, (200, 190, 180), 0.35)
    if head in ('skull',): skin = (226, 220, 204)
    if head in ('golem', 'visor'): skin = (46, 52, 70)
    if head == 'demon': skin = mix(col, (160, 50, 70), 0.45)
    tier = 6 if boss else (3 if e.get('region', 0) >= 4 else 2)
    if tier >= 5 and not boss: tier = 3
    S = default_spec(name=eid, tier=tier, cls=e['role'], build=build, head=head, hs=hv % 6, weapon=weapon, heavy=heavy, robe=robe, pauld=heavy or ov.get('pauld', False), spikes=ov.get('spikes', False), bracer=ov.get('bracer', heavy),
        claws=ov.get('claws', False), c1=c1, c2=c2, c3=c3, skin=skin, hair=mix(col, (230, 230, 230), 0.4), elem_col=acc, ext=ext, off=ov.get('off', 'none'), crown=ov.get('crown', False), horns=ov.get('horns', False), antlers=ov.get('antlers', False),
        legs=ov.get('legs', 'human'), bare=ov.get('bare', False), sleeved=not ov.get('bare', False), fur=mix(col, (120, 100, 80), 0.4), mane=mix(col, (230, 190, 90), 0.4), halo_r=40 if boss else 30,
        cape_col=mix(col, (20, 10, 30), 0.3), wing_col=mix(col, (255, 255, 255), 0.35), wing_bone=mix(col, (20, 10, 30), 0.4), wing_mem=mix(col, acc, 0.3), scale_col=mix(col, acc, 0.3), tent_col=mix(col, (30, 20, 60), 0.2), horn_col=(70, 50, 56),
        eye=acc)
    S['race'] = sh
    return S

def export_enemy(e, outdir, boss):
    if e['shape'] == 'blob' and not boss:
        S = default_spec(name=e['id'], tier=2); parts = blob_parts(tuple(e['color']), ELEM_ACC[e['element']]); S['race'] = 'blob'; S['weapon'] = 'none'
    else:
        S = spec_enemy(e, boss); parts = build_character(S)
    ap = os.path.join(outdir, e['id'] + '.png'); mp = os.path.join(outdir, e['id'] + '.json')
    export(parts, ap, mp, dict(id=e['id'], race=S['race'], scale=S['scale'], hip=86 if S['race'] != 'blob' else 6, tier=S['tier'], weapon=S['weapon']))
    return S

if __name__ == '__main__':
    root = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..')); out = os.path.join(root, 'data', 'art', 'enemies'); os.makedirs(out, exist_ok=True)
    only = sys.argv[1:]
    for fn, boss in (('enemies.json', False), ('bosses.json', True)):
        for e in json.load(open(os.path.join(root, 'data', fn))):
            if only and e['id'] not in only: continue
            S = export_enemy(e, out, boss); print(e['id'], S['race'], flush=True)
