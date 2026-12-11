"""Special artifacts: 40 hand-designed, fixed items (one slot per hero).  Each = optional stat mods + one conditional passive.
Effects scale with artifact level (1-5, see rules.cpp artScale).  Many only work with the right team (kingdom stacks, no healer, mixed kingdoms ...)
so equipping them is a team-building decision.  Imported by gen_content.py -> data/artifacts.json."""
import kits
from kits import dmg, eff, heal, shield, cleanse, dispel, tm, extra, energy, summon, revive, tdmg

CLS = ["Warrior", "Guardian", "Assassin", "Ranger", "Mage", "Cleric", "Summoner", "Controller"]
KING = ["Solhaven", "Elderwild", "Zahar-Kesh", "Cinderdeep", "Frostmarch", "Tidehollow", "Cogspire", "Stormcrest", "Nightveil", "Hollowdeep", "the Pantheon", "the Ledger Pantheon"]
MODTXT = dict(hp_pct="max HP", atk_pct="ATK", def_pct="DEF", spd_pct="SPD", crit="Crit Rate", cdmg="Crit Damage", heal_pow="Healing", dmg_red="damage reduction", lifesteal="lifesteal",
              energy_gain="energy gain", skill_dmg="skill damage", ult_dmg="ultimate damage", pen="DEF penetration", acc="Accuracy", res="Resistance", dodge="dodge")
def modtxt(m):
    out = []
    for k, v in m.items():
        out.append(f"+{round(v * 100)}% {MODTXT[k]}" if k not in ("acc", "res") else f"+{round(v)} {MODTXT[k]}")
    return ", ".join(out)
def reqtxt(r):
    if not r: return ""
    k = r["kind"]
    if k == "fac": return f"Needs {r['n']} other heroes of the wearer's kingdom."
    if k == "cls": return f"Needs a {CLS[r['c']]} ally." if r["n"] == 1 else f"Needs {r['n']} {CLS[r['c']]} allies."
    if k == "kingdom": return f"Needs {r['n']} heroes of {KING[r['f']]} in the team."
    if k == "diverse": return f"Needs heroes from {r['n']} different kingdoms."
    if k == "mono": return f"Only if the team has at most {r['n']} different kingdoms."
    if k == "nocls": return f"Only if the team has no {CLS[r['c']]}."
    raise ValueError(k)

A = []
def art(id, name, rar, src, flavor, mods=None, trig=None, pr=1.0, fx=None, req=None):
    mods = mods or {}
    d = dict(id=id, name=name, rarity=rar, src=src[0], src_n=src[1], flavor=flavor, mods=mods)
    parts = []
    if mods: parts.append("Grants " + modtxt(mods) + ".")
    if trig:
        d["passive"] = dict(name=name, trig=trig, pr=pr, fx=fx, desc=kits.passive_desc(trig, pr, fx, None) + (" " + reqtxt(req) if req else ""))
        if req: d["passive"]["req"] = req
        parts.append(d["passive"]["desc"])
    d["desc"] = " ".join(parts); A.append(d)

CL = lambda n: CLS.index(n)
# ---- Genesis guardians (first clear of each kingdom's guardian)
art("art_aegis", "Gilded Aegis", 5, ("guardian", 0), "A shield that remembers every oath sworn behind it.", dict(hp_pct=0.06), "start", 1.0, [shield("Aa", 0.12, 3)], dict(kind="fac", n=2))
art("art_seed", "Rootmother's Seed", 5, ("guardian", 1), "It beats like a small green heart.", dict(heal_pow=0.10), "turn", 0.4, [heal("Al", mh=0.08)])
art("art_scarab", "Sun-Scorched Scarab", 5, ("guardian", 2), "Warm to the touch, even at night.", dict(acc=15), "attack", 0.35, [eff("burn", 2, "T", 0.9, m=0.45)])
art("art_ember", "Forgeheart Ember", 5, ("guardian", 3), "The last coal of the first forge.", dict(atk_pct=0.08), "crit", 1.0, [eff("atk_up", 2, "S", 1.0, v=0.15)])
art("art_crown", "Rimebound Crown", 5, ("guardian", 4), "Winter wears it well.", dict(def_pct=0.08), "hit", 0.35, [eff("freeze", 1, "T", 0.8)])
art("art_pearl", "Tidecaller's Pearl", 5, ("guardian", 5), "Every wave that ever fell is inside.", dict(heal_pow=0.08), "round", 1.0, [heal("Aa", mh=0.03)])
art("art_governor", "Brass Governor", 5, ("guardian", 6), "A tiny engine that dislikes waiting.", dict(spd_pct=0.06), "start", 1.0, [eff("spd_up", 3, "Aa", 1.0, v=0.12), tm(0.15, "Aa")])
art("art_thunderstone", "Thunderstone", 5, ("guardian", 7), "It hums before a storm.", dict(crit=0.06), "crit", 0.3, [eff("stun", 1, "T", 0.9)])
art("art_fang", "Umbral Fang", 5, ("guardian", 8), "It never lets go of a kill.", dict(lifesteal=0.05), "kill", 1.0, [heal("S", mh=0.15), energy(20, "S")])
art("art_lantern", "Soul Lantern", 5, ("guardian", 9), "Lit for those who are not finished yet.", dict(res=15), "death", 1.0, [revive(0.3, "S")])
# ---- boss hunts (tier 1 and tier 3 first kills)
art("art_hydrafang", "Hydra Fang", 4, ("hunt", 0), "Still dripping.", dict(acc=10), "attack", 0.3, [eff("poison", 3, "T", 0.9, m=0.4)])
art("art_regrowth", "Hydra's Regrowth", 5, ("hunt", 5), "Cut one, two return.", dict(hp_pct=0.05), "turn", 1.0, [heal("S", mh=0.04)], dict(kind="cls", c=CL("Cleric"), n=1))
art("art_ash", "Phoenix Ash", 4, ("hunt", 1), "A pinch of yesterday's fire.", dict(res=10), "lowhp", 1.0, [heal("S", mh=0.35), cleanse("S", 99)])
art("art_flame", "Rebirth Flame", 5, ("hunt", 6), "It forgives, once.", dict(heal_pow=0.10), "round", 1.0, [cleanse("Al", 1), heal("Al", mh=0.04)])
art("art_bulwark", "Titan's Bulwark", 4, ("hunt", 2), "Carved from a frozen shoulder.", dict(def_pct=0.06), "start", 1.0, [shield("S", 0.25, 4), eff("def_up", 3, "S", 1.0, v=0.2)])
art("art_heart", "Glacial Heart", 5, ("hunt", 7), "Slow, cold, and certain.", dict(dmg_red=0.06), "hit", 0.3, [eff("reflect", 2, "S", 1.0, v=0.4)])
art("art_cogwing", "Cog Wing", 4, ("hunt", 3), "Winds up with a click.", dict(spd_pct=0.06), "start", 1.0, [tm(0.25, "S")])
art("art_overclock", "Overclock Core", 5, ("hunt", 8), "Do not ask what it overclocks.", dict(spd_pct=0.08), "round", 1.0, [tm(0.06, "Aa")])
art("art_shard", "Phylactery Shard", 4, ("hunt", 4), "A cold splinter of a long argument.", dict(ult_dmg=0.10), "kill", 1.0, [tm(0.5, "S"), energy(25, "S")])
art("art_sigil", "Council Sigil", 5, ("hunt", 9), "Three signatures, one purpose.", dict(skill_dmg=0.10), "attack", 0.25, [summon("skeleton", 1, 0.25, 0.5, 6)])
# ---- Tower of Eternity (boss floors 10..50)
art("art_ward", "Ward of Dawn", 4, ("tower", 10), "The first hour is the safest.", dict(res=12), "start", 1.0, [eff("nodebuff", 2, "Aa", 1.0)])
art("art_hourglass", "Quickening Hourglass", 4, ("tower", 20), "Sand falls upward here.", dict(spd_pct=0.05), "round", 1.0, [tm(0.04, "Aa")])
art("art_mark", "Executioner's Mark", 4, ("tower", 30), "It chooses for you.", dict(pen=0.10), "attack", 0.4, [eff("vuln", 2, "T", 1.0, v=0.15)])
art("art_locket", "Mender's Locket", 4, ("tower", 40), "A portrait of someone you will not lose.", dict(heal_pow=0.20), "turn", 0.5, [heal("Al", mh=0.05)], dict(kind="cls", c=CL("Cleric"), n=1))
art("art_titanring", "Titan's Ring", 5, ("tower", 50), "Heavy enough to anchor a ship.", dict(hp_pct=0.10, def_pct=0.10), "start", 1.0, [shield("S", 0.15, 3)])
# ---- Equipment dungeons (clear level 6)
art("art_cinderband", "Cinderband", 3, ("dungeon", 0), "Blackened, not broken.", dict(atk_pct=0.10), "attack", 0.25, [eff("burn", 2, "T", 0.8, m=0.3)])
art("art_relicseal", "Relic Seal", 3, ("dungeon", 1), "Stamped by a clerk long dead.", dict(acc=20, res=20))
art("art_gauntlet", "Veteran's Gauntlet", 3, ("dungeon", 2), "The glove has seen worse.", dict(skill_dmg=0.08, crit=0.05))
# ---- Faction relics (clear the 10th trial of a faction): reward kingdom stacking
RELIC = [("Solhaven", "Gilded Standard", dict(kind="kingdom", f=0, n=3)), ("Elderwild", "Heartwood Charm", dict(kind="kingdom", f=1, n=3)), ("Zahar-Kesh", "Dune-Glass Idol", dict(kind="kingdom", f=2, n=3)),
         ("Cinderdeep", "Anvil Sigil", dict(kind="kingdom", f=3, n=3)), ("Frostmarch", "Rime Totem", dict(kind="kingdom", f=4, n=3)), ("Tidehollow", "Drowned Compass", dict(kind="kingdom", f=5, n=3)),
         ("Cogspire", "Escapement Crest", dict(kind="kingdom", f=6, n=3)), ("Stormcrest", "Stormglass Pendant", dict(kind="kingdom", f=7, n=3)), ("Nightveil", "Veilglass Pin", dict(kind="kingdom", f=8, n=3)),
         ("Hollowdeep", "Hollow Reliquary", dict(kind="kingdom", f=9, n=3)), ("the Pantheon", "Pantheon Seal", dict(kind="kingdom", f=10, n=2))]
FL = ["The banner outlived the army.", "Roots hold even stone.", "Sand keeps every secret.", "Struck once, rings forever.", "Cold keeps well.", "Points to what you have lost.", "Counts the hours between breaths.", "Static in a bottle.", "Remembers who you were.", "Heavy with names.", "Worn by someone who did not need it."]
for i, (kn, nm, rq) in enumerate(RELIC):
    art(f"art_relic{i}", nm, 4, ("trial", i), FL[i], dict(hp_pct=0.04), "start", 1.0, [eff("atk_up", 99, "Aa", 1.0, v=0.12), eff("def_up", 99, "Aa", 1.0, v=0.12)], rq)
# ---- team-planning specials: trade-offs rather than raw power (sources: guardians' second drop / tower / trials)
art("art_prism", "Prism of Many Roads", 5, ("gems", 5), "A gem that shows a different land from each face.", dict(res=10), "start", 1.0, [eff("crit_up" if False else "cr_up", 99, "Aa", 1.0, v=0.12), eff("cd_up", 99, "Aa", 1.0, v=0.15)], dict(kind="diverse", n=4))
art("art_oath", "Oath of One Banner", 5, ("gems", 3), "Strength in a single colour.", dict(atk_pct=0.10, hp_pct=0.10), "start", 1.0, [shield("Aa", 0.10, 3)], dict(kind="mono", n=2))
art("art_lonewolf", "Lone Wolf's Tooth", 5, ("gems", 8), "Heals nobody. Needs nobody.", dict(atk_pct=0.14, lifesteal=0.08), "attack", 0.3, [eff("atk_up", 2, "S", 1.0, v=0.2)], dict(kind="nocls", c=CL("Cleric"), n=1))
# ---- the capstone
art("art_genesis", "Genesis Crown", 6, ("gems", 10), "Ten stones, one throne - and nobody left to sit on it.", dict(hp_pct=0.05, atk_pct=0.05, def_pct=0.05), "round", 1.0, [energy(8, "Aa")])
assert len({a["id"] for a in A}) == len(A)
