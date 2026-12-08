"""Map every hero in data/heroes.json to a rig spec (race / body plan from faction + id hash) and export atlases."""
import json, hashlib, os, sys
from build import *

def H(s, salt=''): return int(hashlib.md5((s + salt).encode()).hexdigest()[:8], 16)
def pick(lst, h): return lst[h % len(lst)]

FUR = [(150, 110, 70), (200, 160, 100), (110, 100, 96), (220, 210, 190), (90, 70, 56)]
# Race plans per faction: (name, spec overrides). 'bare' = revealing outfit; fits lore (desert / jungle / infernal / aquatic).
PLANS = {
 'solara': [
  ('knight',   dict(head='human', heavy=True, pauld=True, bracer=True)),
  ('knight',   dict(head='helm', heavy=True, pauld=True, spikes=True)),
  ('paladin',  dict(head='human', heavy=True, pauld=True, ext=['cape'])),
  ('lionfolk', dict(head='lion', legs='digi', bare=True, bracer=True, claws=True)),
  ('dwarf',    dict(head='human', heavy=True, pauld=True, bracer=True, build='small')),
  ('sunpriest',dict(head='human', robe=True, crown=True)),
  ('gladiator',dict(head='human', bare=True, pauld=True, bracer=True)),
 ],
 'umbral': [
  ('vampire',  dict(head='vampire', ext=['cape'], bare=False)),
  ('demon',    dict(head='demon', horns=True, legs='digi', ext=['tail_demon'], claws=True)),
  ('succubus', dict(head='demon', horns=True, ext=['tail_demon', 'wings_bat'], bare=True)),
  ('lich',     dict(head='skull', robe=True, ext=['cape'])),
  ('necromancer', dict(head='hood', robe=True)),
  ('revenant', dict(head='skull', heavy=True, pauld=True, spikes=True, ext=['cape'])),
  ('wraith',   dict(head='mask', bare=True, ext=['cape'])),
 ],
 'sylvan': [
  ('elf',      dict(head='elf', sleeved=True)),
  ('dryad',    dict(head='dryad', flowers=True, bare=True)),
  ('wolfkin',  dict(head='wolf', legs='digi', bare=True, claws=True, bracer=True)),
  ('satyr',    dict(head='human', horns=True, legs='digi', bare=True)),
  ('druid',    dict(head='elf', antlers=True, robe=True)),
  ('huntress', dict(head='elf', bare=True, bracer=True)),
  ('stagspirit', dict(head='dryad', antlers=True, bare=True, flowers=True)),
 ],
 'iron': [
  ('golem',    dict(head='golem', heavy=True, pauld=True, bracer=True, build='bulky')),
  ('cyborg',   dict(head='visor', heavy=True, pauld=True, ext=['mech_back'])),
  ('minotaur', dict(head='bull', legs='digi', bare=True, bracer=True, build='bulky', claws=True)),
  ('engineer', dict(head='helm', heavy=False, bracer=True, ext=['mech_back'])),
  ('automaton',dict(head='visor', heavy=True, pauld=True, spikes=True)),
  ('forgeborn',dict(head='golem', bare=True, bracer=True, pauld=True, build='bulky')),
 ],
 'celestial': [
  ('angel',    dict(head='angel', robe=True, ext=['wings_feather'])),
  ('seraph',   dict(head='angel', bare=True, ext=['wings_feather'], crown=True)),
  ('oracle',   dict(head='mask', robe=True, ext=['orbs'])),
  ('archon',   dict(head='helm', heavy=True, pauld=True, ext=['wings_feather'])),
  ('starsinger', dict(head='elf', bare=True, ext=['orbs'])),
  ('judge',    dict(head='human', heavy=True, pauld=True, crown=True, ext=['cape'])),
 ],
 'abyssal': [
  ('kraken',   dict(head='tentacle', robe=True, ext=['tentacles'])),
  ('naga',     dict(head='human', legs='serpent', bare=True, ext=[])),
  ('horror',   dict(head='tentacle', heavy=True, pauld=True, ext=['tentacles'], build='bulky')),
  ('deepcaller', dict(head='skull', robe=True, ext=['tentacles'])),
  ('siren',    dict(head='elf', legs='serpent', bare=True)),
  ('voidspawn',dict(head='demon', horns=True, legs='digi', ext=['tail_demon', 'wings_bat'], claws=True)),
 ],
}
SKINS = {'human': (236, 196, 160), 'elf': (240, 214, 186), 'demon': (150, 60, 90), 'vampire': (226, 214, 224), 'skull': (232, 226, 210), 'tentacle': (120, 150, 170)}

HINT = {'tentacle': ['kraken', 'horror', 'deepcaller'], 'horns': ['demon', 'succubus', 'voidspawn', 'satyr', 'minotaur'], 'antlers': ['druid', 'stagspirit'], 'ears': ['elf', 'huntress', 'starsinger', 'dryad'],
        'visor': ['cyborg', 'automaton', 'engineer'], 'mask': ['wraith', 'oracle'], 'halo': ['angel', 'seraph', 'archon', 'sunpriest'], 'helm': ['knight', 'archon', 'engineer', 'revenant', 'automaton'],
        'hood': ['necromancer', 'druid', 'deepcaller'], 'flower': ['dryad', 'druid', 'stagspirit'], 'antenna': ['engineer', 'automaton', 'cyborg'], 'eye': ['kraken', 'deepcaller', 'horror'], 'crown': ['paladin', 'judge', 'seraph', 'sunpriest', 'knight']}
FORCE = {'emperor_solarius_prime': 'paladin', 'zagreth_the_pactbreaker': 'demon', 'ysmera_the_everbloom': 'stagspirit', 'dominus_prime_zero': 'automaton', 'serapha_prime': 'seraph', 'azathar_hungerdark': 'horror'}
def spec_for(h):
    L = h['look']; hid = h['id']; hv = H(hid); fac = h['faction']; rar = h['rarity']; cls = h['cls']
    cands = PLANS[fac]; hint = HINT.get(L['head'])
    if hint:
        sub = [p for p in cands if p[0] in hint]
        if sub: cands = sub
    if hid in FORCE: cands = [p for p in PLANS[fac] if p[0] == FORCE[hid]]
    plan_name, over = pick(cands, hv >> 3)
    over = dict(over)
    if rar >= 5 and plan_name in ('knight', 'dwarf', 'gladiator'): over.setdefault('crown', True)
    ext = list(over.pop('ext', [])); head = over.get('head', 'human')
    robe = over.pop('robe', cls in ('mage', 'cleric', 'summoner') and not over.get('bare') and not over.get('heavy'))
    heavy = over.pop('heavy', cls in ('warrior', 'guardian') and not over.get('bare'))
    if over.get('bare'): robe = heavy = False
    # keep the hero's own signature extras from the data
    mp = {'wings': 'wings_feather', 'bat_wings': 'wings_bat', 'fae_wings': 'wings_feather', 'tail': 'tail_lion' if head in ('lion', 'wolf', 'bull') else 'tail_demon', 'tentacles': 'tentacles', 'orbs': 'orbs', 'cape': 'cape',
          'jets': 'mech_back', 'mech_arm': 'mech_back', 'extra_arms': 'extra_arms', 'leaves': None, 'shoulders': None, 'aura': None, 'none': None}
    e = mp.get(L['ext'])
    if e and e not in ext: ext.append(e)
    if L['cape'] and 'cape' not in ext and 'cape_big' not in ext: ext.append('cape')
    if 'tail_demon' in ext and head in ('lion', 'wolf', 'bull'): ext[ext.index('tail_demon')] = 'tail_lion'
    if rar >= 6:
        if 'cape' in ext: ext[ext.index('cape')] = 'cape_big'
        if not any(x.startswith('wings') for x in ext) and plan_name in ('knight', 'paladin', 'sunpriest', 'seraph', 'angel', 'archon', 'judge', 'oracle', 'gladiator'): ext.append('wings_big')
        if not any(x.startswith('wings') for x in ext) and plan_name in ('demon', 'succubus', 'voidspawn', 'vampire', 'lich'): ext.append('wings_dragon')
        if 'halo' not in ext and fac in ('solara', 'celestial'): ext.append('halo')
        if fac in ('umbral', 'abyssal', 'iron') and 'flames' not in ext and plan_name not in ('kraken', 'horror'): ext.append('flames')
        if 'extra_arms' not in ext and fac in ('iron', 'umbral', 'abyssal') and hv % 3 == 0: ext.append('extra_arms')
    elif rar == 5 and fac in ('celestial', 'solara') and 'halo' not in ext: ext.append('halo')
    body = over.pop('build', L['body'])
    skin = tuple(L['skin']); 
    if head in SKINS and plan_name in ('demon', 'succubus', 'vampire', 'lich', 'revenant', 'kraken', 'horror', 'deepcaller', 'naga', 'siren', 'voidspawn'):
        if head in ('demon', 'vampire', 'skull', 'tentacle'): skin = SKINS[head] if head != 'tentacle' else mix(skin, SKINS[head], 0.5)
    if head in ('visor', 'golem'): skin = (46, 52, 70)
    c1, c2, c3 = tuple(L['c1']), tuple(L['c2']), tuple(L['c3'])
    ec = tuple(c3) if sum(c3) > 300 else mix(c3, (255, 255, 255), 0.4)
    fur = pick(FUR, hv >> 6)
    if plan_name in ('demon', 'succubus', 'voidspawn', 'vampire', 'horror', 'kraken', 'wraith'): fur = mix(skin, c1, 0.35)
    S = default_spec(name=hid, tier=rar, cls=cls, build=body, head=head, hs=L['hs'], weapon=L['wpn'] if L['wpn'] not in ('shield', 'relic') else 'sword',
        heavy=heavy, robe=robe, pauld=heavy or over.get('pauld', False), spikes=over.get('spikes', rar >= 4 and heavy), bracer=over.get('bracer', heavy), claws=over.get('claws', False),
        c1=c1, c2=c2, c3=c3, skin=skin, hair=tuple(L['hair']), elem_col=ec, ext=ext, off='shield' if L['wpn'] == 'shield' else ('relic' if L['wpn'] == 'relic' else 'none'),
        crown=over.get('crown', False), horns=over.get('horns', False), antlers=over.get('antlers', False), flowers=over.get('flowers', False), legs=over.get('legs', 'human'), bare=over.get('bare', False),
        sleeved=not over.get('bare', False), fur=fur, mane=mix(fur, (230, 170, 70), 0.5), halo_r=30 + rar * 1.2, scale=L['size'] if rar < 6 else L['size'],
        cape_col=mix(c1, (20, 10, 30), 0.15), wing_col=mix(c2, (255, 255, 255), 0.5) if fac in ('celestial', 'solara') else mix(c1, (30, 10, 40), 0.3), wing_bone=mix(c1, (20, 10, 30), 0.4), wing_mem=mix(c1, c3, 0.25), scale_col=mix(c1, c3, 0.3), tent_col=mix(c1, (30, 20, 70), 0.3), horn_col=(70, 50, 56), eye=mix(c3, (90, 170, 230), 0.4))
    S['race'] = plan_name
    return S

def export_hero(h, outdir):
    S = spec_for(h); parts = build_character(S)
    ap = os.path.join(outdir, h['id'] + '.png'); mp = os.path.join(outdir, h['id'] + '.json')
    size = export(parts, ap, mp, dict(id=h['id'], race=S['race'], scale=S['scale'], hip=86, tier=S['tier'], weapon=S['weapon']))
    return S, size

if __name__ == '__main__':
    root = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..')); out = os.path.join(root, 'data', 'art', 'heroes'); os.makedirs(out, exist_ok=True)
    heroes = json.load(open(os.path.join(root, 'data', 'heroes.json')))
    only = sys.argv[1:]
    for h in heroes:
        if only and h['id'] not in only: continue
        S, sz = export_hero(h, out); print(h['id'], S['race'], sz, flush=True)
