"""Prompt builder for AI character art (heroes / enemies / bosses). Deterministic per id. Keeps prompts under CLIP's 77-token limit."""
import sys, os, json, hashlib, colorsys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'artgen'))
from heroes_gen import spec_for, H, PLANS

RACE = {
 'knight': 'armored knight', 'paladin': 'holy paladin in gleaming plate', 'lionfolk': 'lion-headed beastfolk warrior', 'dwarf': 'stout bearded dwarf', 'sunpriest': 'sun priest in golden robes', 'gladiator': 'muscular gladiator in light armor',
 'vampire': 'pale vampire noble', 'demon': 'horned demon with a tail', 'succubus': 'horned demoness with bat wings', 'lich': 'skeletal lich in tattered robes', 'necromancer': 'hooded necromancer', 'revenant': 'undead knight in spiked black armor', 'wraith': 'masked ghostly assassin',
 'elf': 'elf with pointed ears', 'dryad': 'dryad with flowers in hair', 'wolfkin': 'wolf-headed beastfolk hunter', 'satyr': 'satyr with goat horns and legs', 'druid': 'antlered druid in leaf robes', 'huntress': 'elven huntress', 'stagspirit': 'stag spirit with antlers and flowers',
 'golem': 'iron and stone golem', 'cyborg': 'cyborg soldier with glowing visor', 'minotaur': 'bull-headed minotaur warrior', 'engineer': 'steampunk engineer with goggles', 'automaton': 'clockwork automaton knight', 'forgeborn': 'forge-born brute with molten veins',
 'angel': 'radiant angel with white wings', 'seraph': 'winged seraph with a halo', 'oracle': 'masked oracle with floating orbs', 'archon': 'armored archon with wings', 'starsinger': 'celestial starsinger', 'judge': 'crowned celestial judge',
 'kraken': 'tentacle-faced sea mystic', 'naga': 'naga with a serpent tail', 'horror': 'armored eldritch horror with tentacles', 'deepcaller': 'skull-faced deep sea necromancer', 'siren': 'siren with a serpent tail', 'voidspawn': 'winged void demon',
}
FEMALE_OK = {'sunpriest', 'gladiator', 'vampire', 'succubus', 'wraith', 'elf', 'dryad', 'huntress', 'stagspirit', 'starsinger', 'angel', 'seraph', 'siren', 'naga', 'oracle', 'druid', 'paladin', 'knight', 'necromancer', 'demon', 'judge', 'engineer', 'archon', 'cyborg', 'kraken'}
ALWAYS_F = {'succubus', 'dryad', 'huntress', 'stagspirit', 'starsinger', 'siren'}
NEUTRAL = {'golem', 'automaton', 'forgeborn', 'lich', 'horror', 'minotaur', 'lionfolk', 'wolfkin', 'dwarf', 'satyr', 'revenant', 'voidspawn', 'deepcaller'}
WPN = {'sword': 'holding a sword', 'greatsword': 'holding a huge greatsword', 'dagger': 'holding twin daggers', 'spear': 'holding a long spear', 'staff': 'holding a magic staff', 'wand': 'holding a glowing wand', 'bow': 'holding a longbow',
       'crossbow': 'holding a crossbow', 'firearm': 'holding a flintlock rifle', 'axe': 'holding a battle axe', 'hammer': 'holding a war hammer', 'relic': 'holding a glowing relic', 'shield': 'with a sword and shield'}
ELEM = {'fire': 'flames', 'water': 'water', 'nature': 'leaves', 'storm': 'lightning', 'light': 'holy light', 'dark': 'dark energy'}
FAC = {'solara': 'gold and white', 'umbral': 'black and purple', 'sylvan': 'green and brown', 'iron': 'steel and copper', 'celestial': 'white and sky blue', 'abyssal': 'deep teal and violet'}
NAMED = [('black', (20, 20, 25)), ('white', (240, 240, 240)), ('grey', (130, 130, 140)), ('red', (190, 40, 40)), ('crimson', (140, 20, 40)), ('orange', (230, 120, 40)), ('gold', (225, 180, 60)), ('yellow', (240, 220, 80)), ('green', (60, 150, 70)), ('teal', (40, 150, 150)),
         ('blue', (50, 90, 200)), ('navy', (30, 40, 100)), ('purple', (120, 60, 170)), ('pink', (230, 120, 170)), ('brown', (110, 70, 40)), ('silver', (190, 195, 210))]
def cname(c): return min(NAMED, key=lambda n: sum((a - b) ** 2 for a, b in zip(n[1], c)))[0]
STYLE = "anime game hero illustration, clean cel shading, bold lineart, vibrant colors, full body standing, plain white background, "
NEG = "photo, realistic, 3d render, blurry, lowres, bad anatomy, extra limbs, extra fingers, deformed face, cropped, text, watermark, scenery, multiple characters, nude, dark background"

FN = ('imperatrix', 'duchess', 'queen', 'lady', 'princess', 'baroness', 'empress', 'priestess', 'matron', 'mistress', 'dame', 'countess', 'seraphina', 'oracle')
MN = ('sir ', 'king', 'lord', 'emperor', 'duke', 'prince', 'baron', 'count ', 'captain', 'marshal', 'overseer', 'warden')
def gender(hid, race, name=''):
    n = name.lower()
    if n.startswith(FN): return 'female'
    if n.startswith(MN) and race not in ALWAYS_F: return 'male'
    if race in ALWAYS_F: return 'female'
    if race in NEUTRAL: return ''
    return 'female' if H(hid, 'g') % 2 == 0 else 'male'

def hero_prompt(h):
    S = spec_for(h); race = S['race']; L = h['look']; g = gender(h['id'], race, h['name']); rar = h['rarity']
    a, b = cname(L['c1']), cname(L['c3']); cols = a if a == b else f"{a} and {b}"
    bits = [f"{g} {RACE[race]}".strip(), f"{cols} outfit" if not S.get('bare') else f"{cols} light revealing outfit"]
    if 'cape' in S['ext'] or 'cape_big' in S['ext']: bits.append('flowing cape')
    if any(e.startswith('wings') for e in S['ext']) and 'wing' not in RACE[race]: bits.append('large wings')
    if 'halo' in S['ext']: bits.append('glowing halo')
    if 'flames' in S['ext']: bits.append('burning flames')
    if 'extra_arms' in S['ext']: bits.append('four arms')
    bits.append(WPN.get(L['wpn'], 'holding a weapon'))
    if rar >= 6: bits.append(f"godlike majestic ornate armor, {ELEM[h['element']]} aura")
    elif rar >= 5: bits.append(f"epic ornate intricate design, {ELEM[h['element']]} glow")
    elif rar >= 3: bits.append('detailed ornate design')
    else: bits.append('simple modest gear')
    return STYLE + ', '.join(bits)

def enemy_prompt(e, boss):
    shape = {'humanoid': 'monster soldier', 'golem': 'giant golem', 'beast': 'fierce beast monster', 'tentacle': 'tentacled horror', 'winged': 'winged demon monster', 'floating': 'floating ghostly spirit', 'serpent': 'serpent monster', 'blob': 'cute slime monster'}[e['shape']]
    c = cname(e['color']); el = ELEM[e['element']]
    s = f"{c} {shape}, {e['name']}, {el}, {'epic boss, massive, ornate, menacing' if boss else 'menacing'}"
    return STYLE + s

def seed_of(i): return H(i, 'seed') % 100000

if __name__ == '__main__':
    root = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..')); hs = json.load(open(os.path.join(root, 'data', 'heroes.json')))
    for h in hs[::12]: print(h['id'], '|', hero_prompt(h))
