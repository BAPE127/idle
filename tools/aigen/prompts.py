"""Prompt builder for AI character art (heroes / enemies / bosses). Deterministic per id.
Each character's look comes from the 'art' phrase authored in tools/lore.py (copied into data/*.json by tools/gen_content.py).
Keeps prompts under CLIP's 77-token limit."""
import sys, os, json, hashlib

WPN = {'sword': 'holding a sword', 'greatsword': 'holding a huge greatsword', 'dagger': 'holding twin daggers', 'spear': 'holding a long spear', 'staff': 'holding a magic staff', 'wand': 'holding a glowing wand',
       'bow': 'holding a bow', 'crossbow': 'holding a crossbow', 'firearm': 'holding a rifle', 'axe': 'holding a battle axe', 'hammer': 'holding a war hammer', 'relic': 'holding a glowing relic', 'shield': 'with a sword and shield'}
ELEM = {'fire': 'flames', 'water': 'water', 'nature': 'leaves', 'storm': 'lightning', 'light': 'holy light', 'dark': 'dark energy'}
STYLE = "anime game hero illustration, clean cel shading, bold lineart, vibrant colors, full body standing, plain white background, "
NEG = "photo, realistic, 3d render, blurry, lowres, bad anatomy, extra limbs, extra fingers, deformed face, cropped, text, watermark, scenery, multiple characters, nude, dark background"

def hero_prompt(h):
    rar = h['rarity']; bits = [h['art'], WPN.get(h['weapon'], 'holding a weapon')]
    if rar >= 6: bits.append(f"godlike majestic ornate armor, {ELEM[h['element']]} aura")
    elif rar >= 5: bits.append(f"epic ornate intricate design, {ELEM[h['element']]} glow")
    elif rar >= 3: bits.append('detailed ornate design')
    else: bits.append('simple modest gear')
    return STYLE + ', '.join(bits)

def enemy_prompt(e, boss):
    return STYLE + e['art'] + (', epic boss, massive, ornate, menacing' if boss else ', menacing')

def seed_of(i): return int(hashlib.md5((i + 'seed').encode()).hexdigest()[:8], 16) % 100000

if __name__ == '__main__':
    root = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..')); hs = json.load(open(os.path.join(root, 'data', 'heroes.json')))
    for h in hs[::12]: print(h['id'], '|', hero_prompt(h))
