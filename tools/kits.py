"""Turn-based ability kits.  Pure data generation: every hero gets basic / skill 1 / skill 2 / ultimate / passive.

Kits are composed from curated per-class archetype tables (skill pool, ultimate pattern x signature rider x element rider,
passive pool).  A uniqueness check on the effect-structure signature guarantees no two heroes share an identical kit.
Durations and cooldowns are in turns.  Fx schema is documented in docs/TURNBASED.md and parsed in src/data/database.cpp."""
import json

ELEM_ADJ = dict(fire="Ember", water="Tidal", nature="Verdant", storm="Thunder", light="Radiant", dark="Umbral")
EFF_NAMES = dict(atk_up="ATK Up", def_up="DEF Up", spd_up="SPD Up", cr_up="Crit Rate Up", cd_up="Crit Dmg Up", acc_up="ACC Up", regen="Regeneration",
    hot="Continuous Heal", immune="Damage Immunity", counter="Counterattack", reflect="Reflect Damage", nodebuff="Debuff Immunity", taunt="Taunt", guard="Guard",
    poison="Poison", burn="Burn", bleed="Bleed", freeze="Freeze", stun="Stun", sleep="Sleep", fear="Fear", silence="Silence", atk_down="ATK Down", def_down="DEF Down",
    spd_down="SPD Down", acc_down="ACC Down", heal_down="Heal Reduction", nobuff="Block Buffs", noheal="Block Healing", vuln="Vulnerable", charge="Charging")
TGT = dict(T="the target", Ea="all enemies", Er="random enemies", Eo="the other enemies", S="itself", Aa="all allies", Ao="the other allies", Al="the most wounded ally", Ar="a random ally")
SCN = dict(atk="ATK", hp="max HP", **{"def": "DEF"})

# ---------------------------------------------------------------- fx constructors
def tdmg(tg, mh): return dict(t="dmg", tg=tg, mh=round(mh, 3))
def dmg(m, tg="T", **k): return dict(t="dmg", tg=tg, m=round(m, 2), **k)
def eff(e, d, tg="T", pr=1.0, **k): return dict(t="eff", tg=tg, e=e, d=d, pr=pr, **k)
def heal(tg="S", m=None, mh=None, **k):
    f = dict(t="heal", tg=tg, **k)
    if m is not None: f["m"] = round(m, 2)
    if mh is not None: f["mh"] = round(mh, 3)
    return f
def shield(tg="S", mh=0.2, d=3): return dict(t="shield", tg=tg, mh=round(mh, 3), d=d)
def cleanse(tg="S", n=99): return dict(t="cleanse", tg=tg, n=n)
def dispel(tg="T", n=99): return dict(t="dispel", tg=tg, n=n)
def tm(v, tg="S"): return dict(t="tm", tg=tg, v=v)
def extra(tg="S"): return dict(t="extra", tg=tg)
def energy(v, tg="S"): return dict(t="energy", tg=tg, v=v)
def cdr(v, tg="S"): return dict(t="cd", tg=tg, v=v)
def summon(sm, n=1, hp=0.25, at=0.5, d=6): return dict(t="summon", tg="S", sm=sm, n=n, hp=hp, at=at, d=d)
def revive(mh=0.4, tg="T"): return dict(t="revive", tg=tg, mh=mh)

def add_rider(fx, r):
    """append the element rider unless the skill already applies the same effect to the same target"""
    for f in fx:
        if f["t"] == r["t"] and f["tg"] == r["tg"] and f.get("e") == r.get("e"): return fx
    return fx + [r]

def scaled(fx, p):
    out = []
    for f in fx:
        f = dict(f)
        if f["t"] in ("dmg", "heal") and "m" in f: f["m"] = round(f["m"] * p, 2)
        out.append(f)
    return out

# ---------------------------------------------------------------- element riders
def rider(el, p, strong=False, tg="T"):
    """The element's signature on-hit effect (applied by damaging skills)."""
    s = 1.3 if strong else 1.0
    return {
        "fire":   eff("burn", 2 + strong, tg, min(1.0, 0.7 * s), m=round(0.35 * p, 2)),
        "water":  eff("spd_down", 2, tg, 0.8, v=0.2 + 0.1 * strong) if not strong else eff("freeze", 1, tg, 0.45),
        "nature": eff("poison", 3, tg, 0.75, m=round(0.28 * p, 2)),
        "storm":  eff("stun", 1, tg, 0.28 + 0.2 * strong) if strong else tm(-0.2, tg),
        "light":  heal("Al", m=round(0.7 * p, 2)),
        "dark":   eff("bleed", 3, tg, 0.7, m=round(0.3 * p, 2)),
    }[el]

# ---------------------------------------------------------------- basic attacks (cooldown 0): (name, anim, fn(p, el))
BASICS = {
 "WAR": [("Slash", "slash", lambda p, el: [dmg(1.0 * p)]),
         ("Twin Cut", "slash", lambda p, el: [dmg(0.58 * p, n=2)]),
         ("Hardened Blow", "heavy", lambda p, el: [dmg(1.05 * p, pen=0.2)]),
         ("Battle Rhythm", "slash", lambda p, el: [dmg(0.9 * p), tm(0.1)]),
         ("Reaving Edge", "slash", lambda p, el: [dmg(0.95 * p, ls=0.2)])],
 "GUA": [("Shield Bash", "heavy", lambda p, el: [dmg(0.75 * p, sc="def")]),
         ("Hammer Fall", "heavy", lambda p, el: [dmg(0.7 * p, sc="def"), eff("def_down", 2, "T", 0.35, v=0.2)]),
         ("Steadfast Strike", "slash", lambda p, el: [dmg(0.8 * p, sc="def"), shield("S", 0.04, 2)]),
         ("Phalanx Thrust", "stab", lambda p, el: [dmg(0.9 * p, sc="def", pen=0.15)]),
         ("Counterbalance", "slash", lambda p, el: [dmg(0.7 * p, sc="def"), energy(6)])],
 "ASN": [("Quick Stab", "stab", lambda p, el: [dmg(1.0 * p)]),
         ("Dual Fang", "stab", lambda p, el: [dmg(0.55 * p, n=2)]),
         ("Venom Nick", "stab", lambda p, el: [dmg(0.85 * p), eff("poison", 2, "T", 0.5, m=round(0.2 * p, 2))]),
         ("Shadow Slip", "stab", lambda p, el: [dmg(0.9 * p), tm(0.12)]),
         ("Opportunist", "stab", lambda p, el: [dmg(0.95 * p, ex=0.35)])],
 "RNG": [("Aimed Shot", "shoot", lambda p, el: [dmg(1.0 * p)]),
         ("Double Nock", "shoot", lambda p, el: [dmg(0.55 * p, n=2)]),
         ("Piercing Arrow", "shoot", lambda p, el: [dmg(0.95 * p, pen=0.25)]),
         ("Hunter's Mark", "shoot", lambda p, el: [dmg(0.85 * p), eff("vuln", 2, "T", 0.4, v=0.15)]),
         ("Steady Aim", "shoot", lambda p, el: [dmg(0.9 * p), eff("cr_up", 2, "S", 0.5, v=0.1)])],
 "MAG": [("Arcane Bolt", "bolt", lambda p, el: [dmg(1.0 * p)]),
         ("Spark Pair", "bolt", lambda p, el: [dmg(0.52 * p, n=2)]),
         ("Mana Lash", "bolt", lambda p, el: [dmg(0.85 * p), energy(8)]),
         ("Searing Touch", "bolt", lambda p, el: [dmg(0.9 * p), rider(el, p * 0.7)]),
         ("Weaken Ray", "bolt", lambda p, el: [dmg(0.85 * p), eff("atk_down", 2, "T", 0.4, v=0.15)])],
 "CLR": [("Smite", "holy", lambda p, el: [dmg(0.8 * p)]),
         ("Mending Strike", "holy", lambda p, el: [dmg(0.7 * p), heal("Al", m=0.5 * p)]),
         ("Radiant Pulse", "holy", lambda p, el: [dmg(0.75 * p), energy(7)]),
         ("Warding Tap", "holy", lambda p, el: [dmg(0.7 * p), shield("Al", 0.05, 2)]),
         ("Quiet Prayer", "holy", lambda p, el: [dmg(0.65 * p), eff("hot", 2, "Al", 0.7, m=round(0.2 * p, 2))])],
 "SUM": [("Bone Dart", "bolt", lambda p, el: [dmg(0.9 * p)]),
         ("Soul Needle", "bolt", lambda p, el: [dmg(0.8 * p), energy(6)]),
         ("Leeching Touch", "dark", lambda p, el: [dmg(0.85 * p, ls=0.3)]),
         ("Hex Bolt", "bolt", lambda p, el: [dmg(0.8 * p), eff("acc_down", 2, "T", 0.4, v=0.15)]),
         ("Pack Command", "bolt", lambda p, el: [dmg(0.8 * p), tm(0.08, "Ao")])],
 "CTL": [("Tempo Strike", "bolt", lambda p, el: [dmg(0.85 * p), tm(0.08)]),
         ("Disrupt", "bolt", lambda p, el: [dmg(0.8 * p), tm(-0.12, "T")]),
         ("Snaring Lash", "bolt", lambda p, el: [dmg(0.85 * p), eff("spd_down", 2, "T", 0.5, v=0.15)]),
         ("Rune Jab", "bolt", lambda p, el: [dmg(0.8 * p), eff("silence", 1, "T", 0.25)]),
         ("Calculated Hit", "bolt", lambda p, el: [dmg(0.9 * p), eff("acc_up", 2, "S", 0.6, v=0.15)])],
}

# ---------------------------------------------------------------- skill pools: (name, cd, tm, anim, fn(p, el))
# tm = target mode: enemy | ally | self | aoe (all enemies / no pick) | allies | dead
W = lambda *a: a
SKILLS = {
 "WAR": [
  ("Cleave", 4, "aoe", "slash", lambda p, el: [dmg(0.95 * p, "Ea")]),
  ("Rending Strike", 3, "enemy", "slash", lambda p, el: [dmg(1.8 * p), eff("bleed", 3, "T", 0.85, m=round(0.3 * p, 2))]),
  ("Warcry", 5, "allies", "buff", lambda p, el: [eff("atk_up", 2, "Aa", 1.0, v=0.3), tm(0.15)]),
  ("Execute", 4, "enemy", "heavy", lambda p, el: [dmg(2.1 * p, ex=0.9)]),
  ("Blade Flurry", 4, "aoe", "slash", lambda p, el: [dmg(0.72 * p, "Er", n=4)]),
  ("Shield Breaker", 4, "enemy", "heavy", lambda p, el: [dmg(1.6 * p), eff("def_down", 2, "T", 0.9, v=0.4)]),
  ("Second Wind", 5, "self", "buff", lambda p, el: [heal("S", mh=0.25), cleanse("S")]),
  ("Sunder", 3, "enemy", "heavy", lambda p, el: [dmg(1.8 * p, pen=0.45)]),
  ("Bloodthirst", 4, "enemy", "slash", lambda p, el: [dmg(1.5 * p, ls=0.6)]),
  ("Rally the Line", 6, "allies", "buff", lambda p, el: [tm(0.25, "Ao"), eff("spd_up", 2, "Ao", 1.0, v=0.15)]),
  ("Hamstring", 3, "enemy", "slash", lambda p, el: [dmg(1.4 * p), eff("spd_down", 3, "T", 1.0, v=0.3)]),
  ("Whirling Slash", 5, "aoe", "slash", lambda p, el: [dmg(1.1 * p, "Ea"), eff("vuln", 2, "Ea", 0.6, v=0.2)])],
 "GUA": [
  ("Guard Stance", 4, "self", "buff", lambda p, el: [eff("taunt", 2, "S"), shield("S", 0.25, 3), eff("def_up", 2, "S", 1.0, v=0.3)]),
  ("Bulwark", 5, "allies", "buff", lambda p, el: [eff("def_up", 3, "Aa", 1.0, v=0.35)]),
  ("Shield Slam", 3, "enemy", "heavy", lambda p, el: [dmg(1.5 * p, sc="def"), eff("stun", 1, "T", 0.4)]),
  ("Retaliation", 5, "self", "buff", lambda p, el: [eff("counter", 2, "S", 1.0), eff("def_up", 2, "S", 1.0, v=0.2)]),
  ("Thorned Aura", 5, "allies", "buff", lambda p, el: [eff("reflect", 2, "Aa", 1.0, v=0.25)]),
  ("Fortify", 5, "allies", "buff", lambda p, el: [shield("Aa", 0.14, 3)]),
  ("Intimidate", 4, "aoe", "buff", lambda p, el: [eff("atk_down", 2, "Ea", 0.85, v=0.25), eff("taunt", 1, "S")]),
  ("Earthshaker", 5, "aoe", "heavy", lambda p, el: [dmg(1.1 * p, "Ea", sc="def"), eff("spd_down", 2, "Ea", 0.7, v=0.2)]),
  ("Last Stand", 7, "self", "buff", lambda p, el: [eff("immune", 1, "S"), heal("S", mh=0.2)]),
  ("Warden's Oath", 6, "ally", "buff", lambda p, el: [eff("immune", 1, "T"), eff("def_up", 2, "T", 1.0, v=0.25)]),
  ("Brace", 4, "self", "buff", lambda p, el: [eff("regen", 3, "S", 1.0, v=0.08), eff("guard", 2, "S", 1.0, v=0.3)]),
  ("Challenge", 4, "enemy", "heavy", lambda p, el: [dmg(1.2 * p, sc="def"), eff("taunt", 2, "S"), tm(-0.2, "T")])],
 "ASN": [
  ("Shadow Step", 3, "enemy", "stab", lambda p, el: [dmg(2.0 * p), tm(0.3)]),
  ("Backstab", 3, "enemy", "stab", lambda p, el: [dmg(1.6 * p, ifd=1.0)]),
  ("Poison Blades", 4, "enemy", "stab", lambda p, el: [dmg(1.3 * p), eff("poison", 3, "T", 1.0, m=round(0.4 * p, 2))]),
  ("Blade Dance", 4, "aoe", "slash", lambda p, el: [dmg(0.62 * p, "Er", n=5)]),
  ("Smoke Bomb", 5, "aoe", "buff", lambda p, el: [eff("acc_down", 2, "Ea", 0.9, v=0.3), eff("spd_up", 2, "S", 1.0, v=0.25)]),
  ("Garrote", 4, "enemy", "stab", lambda p, el: [dmg(1.2 * p), eff("bleed", 3, "T", 1.0, m=round(0.35 * p, 2)), eff("silence", 1, "T", 0.5)]),
  ("Assassinate", 5, "enemy", "heavy", lambda p, el: [dmg(2.0 * p, ex=1.4)]),
  ("Vanish", 6, "self", "buff", lambda p, el: [eff("immune", 1, "S"), tm(0.35)]),
  ("Fan of Knives", 4, "aoe", "stab", lambda p, el: [dmg(0.95 * p, "Ea"), eff("bleed", 2, "Ea", 0.45, m=round(0.25 * p, 2))]),
  ("Cripple", 3, "enemy", "stab", lambda p, el: [dmg(1.3 * p), eff("spd_down", 2, "T", 1.0, v=0.25), eff("atk_down", 2, "T", 0.6, v=0.2)]),
  ("Predator's Leap", 5, "enemy", "stab", lambda p, el: [dmg(1.7 * p, cr=1)]),
  ("Siphoning Cut", 4, "enemy", "stab", lambda p, el: [dmg(1.5 * p, ls=0.5), energy(10)])],
 "RNG": [
  ("Piercing Shot", 3, "enemy", "shoot", lambda p, el: [dmg(1.9 * p, pen=0.5)]),
  ("Multishot", 4, "aoe", "shoot", lambda p, el: [dmg(0.75 * p, "Er", n=3)]),
  ("Mark Prey", 4, "enemy", "shoot", lambda p, el: [dmg(1.0 * p), eff("vuln", 3, "T", 1.0, v=0.3)]),
  ("Volley", 5, "aoe", "shoot", lambda p, el: [dmg(0.9 * p, "Ea")]),
  ("Snare Trap", 4, "enemy", "shoot", lambda p, el: [dmg(1.0 * p), eff("spd_down", 2, "T", 1.0, v=0.3), eff("stun", 1, "T", 0.35)]),
  ("Headshot", 5, "enemy", "shoot", lambda p, el: [dmg(2.0 * p, cr=1)]),
  ("Poison Arrow", 3, "enemy", "shoot", lambda p, el: [dmg(1.2 * p), eff("poison", 3, "T", 1.0, m=round(0.38 * p, 2))]),
  ("Hawk Eye", 5, "allies", "buff", lambda p, el: [eff("cr_up", 3, "Aa", 1.0, v=0.2), eff("acc_up", 3, "Aa", 1.0, v=0.2)]),
  ("Disarming Shot", 4, "enemy", "shoot", lambda p, el: [dmg(1.2 * p), eff("atk_down", 2, "T", 0.9, v=0.3)]),
  ("Barrage", 5, "aoe", "shoot", lambda p, el: [dmg(0.55 * p, "Er", n=6)]),
  ("Pinning Shot", 4, "enemy", "shoot", lambda p, el: [dmg(1.3 * p), tm(-0.3, "T")]),
  ("Sniper's Patience", 5, "self", "buff", lambda p, el: [eff("cd_up", 3, "S", 1.0, v=0.35), eff("cr_up", 3, "S", 1.0, v=0.25), tm(0.2)])],
 "MAG": [
  ("Fireball", 4, "aoe", "burst", lambda p, el: [dmg(1.15 * p, "Ea"), eff("burn", 2, "Ea", 0.5, m=round(0.3 * p, 2))]),
  ("Arcane Missiles", 4, "aoe", "bolt", lambda p, el: [dmg(0.65 * p, "Er", n=4)]),
  ("Frost Nova", 5, "aoe", "burst", lambda p, el: [dmg(0.9 * p, "Ea"), eff("freeze", 1, "Ea", 0.35)]),
  ("Chain Lightning", 4, "aoe", "bolt", lambda p, el: [dmg(0.8 * p, "Er", n=3), eff("stun", 1, "Er", 0.3)]),
  ("Mana Surge", 5, "self", "buff", lambda p, el: [energy(40), tm(0.25), eff("atk_up", 2, "S", 1.0, v=0.2)]),
  ("Meteor", 6, "aoe", "burst", lambda p, el: [dmg(1.9 * p, "Ea")]),
  ("Hex", 4, "enemy", "bolt", lambda p, el: [dmg(1.0 * p), eff("atk_down", 3, "T", 0.9, v=0.25), eff("def_down", 3, "T", 0.9, v=0.25)]),
  ("Silencing Word", 4, "enemy", "bolt", lambda p, el: [dmg(1.2 * p), eff("silence", 2, "T", 0.8)]),
  ("Arcane Ward", 5, "allies", "buff", lambda p, el: [shield("S", 0.25, 3), shield("Al", 0.2, 3)]),
  ("Mana Burn", 4, "enemy", "bolt", lambda p, el: [dmg(1.4 * p), energy(-60, "T"), tm(-0.15, "T")]),
  ("Soul Scorch", 4, "enemy", "burst", lambda p, el: [dmg(1.2 * p, per=0.25)]),
  ("Prismatic Beam", 5, "enemy", "beam", lambda p, el: [dmg(1.9 * p, pen=0.3), rider(el, p)])],
 "CLR": [
  ("Mending Light", 3, "ally", "heal", lambda p, el: [heal("T", m=2.2 * p)]),
  ("Mass Healing", 5, "allies", "heal", lambda p, el: [heal("Aa", m=1.2 * p)]),
  ("Purify", 4, "ally", "heal", lambda p, el: [cleanse("T"), heal("T", m=1.0 * p)]),
  ("Renewal", 5, "allies", "heal", lambda p, el: [eff("regen", 3, "Aa", 1.0, v=0.08)]),
  ("Blessing", 5, "allies", "buff", lambda p, el: [eff("atk_up", 3, "Aa", 1.0, v=0.25), eff("def_up", 3, "Aa", 1.0, v=0.2)]),
  ("Barrier of Dawn", 5, "allies", "buff", lambda p, el: [shield("Aa", 0.16, 3)]),
  ("Rite of Return", 8, "dead", "heal", lambda p, el: [revive(0.4, "T"), tm(0.3, "T")]),
  ("Holy Smite", 3, "enemy", "holy", lambda p, el: [dmg(1.5 * p), heal("Al", m=1.0 * p)]),
  ("Soothing Hymn", 4, "allies", "heal", lambda p, el: [eff("hot", 3, "Aa", 1.0, m=round(0.45 * p, 2))]),
  ("Sanctuary", 7, "ally", "buff", lambda p, el: [eff("immune", 1, "T"), heal("T", mh=0.15)]),
  ("Divine Rebuke", 4, "enemy", "holy", lambda p, el: [dmg(1.3 * p), dispel("T", 1)]),
  ("Quickening Prayer", 5, "ally", "buff", lambda p, el: [tm(0.4, "T"), eff("spd_up", 2, "T", 1.0, v=0.2)])],
 "SUM": [
  ("Raise Skeleton", 4, "self", "dark", lambda p, el: [summon("skeleton", 1, 0.3, 0.55, 6)]),
  ("Spirit Pact", 5, "self", "dark", lambda p, el: [summon("spirit", 1, 0.2, 0.4, 6), eff("regen", 3, "S", 1.0, v=0.05)]),
  ("Bone Spear", 3, "enemy", "bolt", lambda p, el: [dmg(1.8 * p, pen=0.2)]),
  ("Life Drain", 3, "enemy", "dark", lambda p, el: [dmg(1.4 * p, ls=0.8)]),
  ("Raise Dead", 8, "dead", "dark", lambda p, el: [revive(0.35, "T"), eff("atk_up", 2, "T", 1.0, v=0.2)]),
  ("Lullaby of Ash", 5, "enemy", "dark", lambda p, el: [dmg(0.8 * p), eff("sleep", 2, "T", 0.7)]),
  ("Withering Curse", 4, "enemy", "dark", lambda p, el: [dmg(1.0 * p), eff("heal_down", 3, "T", 1.0, v=0.5), eff("def_down", 2, "T", 0.7, v=0.25)]),
  ("Swarm", 5, "aoe", "dark", lambda p, el: [dmg(0.85 * p, "Ea"), eff("poison", 3, "Ea", 0.6, m=round(0.25 * p, 2))]),
  ("Blood Offering", 5, "allies", "dark", lambda p, el: [heal("Aa", m=1.0 * p), eff("atk_up", 2, "Aa", 1.0, v=0.15)]),
  ("Call the Pack", 6, "self", "dark", lambda p, el: [summon("wolf", 2, 0.18, 0.45, 5)]),
  ("Soul Tether", 4, "enemy", "dark", lambda p, el: [dmg(1.1 * p), eff("vuln", 3, "T", 1.0, v=0.2), energy(12)]),
  ("Grave Chill", 4, "aoe", "dark", lambda p, el: [dmg(0.7 * p, "Ea"), eff("spd_down", 3, "Ea", 0.8, v=0.2)])],
 "CTL": [
  ("Rally Beat", 5, "ally", "buff", lambda p, el: [tm(0.5, "T")]),
  ("Time Slip", 5, "aoe", "buff", lambda p, el: [tm(-0.3, "Ea")]),
  ("Lullaby", 5, "enemy", "bolt", lambda p, el: [dmg(0.8 * p), eff("sleep", 2, "T", 0.8)]),
  ("Static Snare", 4, "enemy", "bolt", lambda p, el: [dmg(1.1 * p), eff("stun", 1, "T", 0.55)]),
  ("Slow Field", 4, "aoe", "buff", lambda p, el: [eff("spd_down", 3, "Ea", 0.9, v=0.25), eff("acc_down", 2, "Ea", 0.6, v=0.2)]),
  ("Word of Silence", 4, "aoe", "buff", lambda p, el: [eff("silence", 2, "Ea", 0.6)]),
  ("Dread Whisper", 5, "enemy", "bolt", lambda p, el: [dmg(0.9 * p), eff("fear", 1, "T", 0.7)]),
  ("Haste", 5, "allies", "buff", lambda p, el: [eff("spd_up", 3, "Aa", 1.0, v=0.25)]),
  ("Dispelling Chord", 4, "aoe", "buff", lambda p, el: [dispel("Ea", 2), eff("nobuff", 2, "Ea", 0.5)]),
  ("Borrowed Moment", 7, "ally", "buff", lambda p, el: [extra("T"), eff("atk_up", 1, "T", 1.0, v=0.2)]),
  ("Weakpoint Reading", 4, "enemy", "bolt", lambda p, el: [dmg(1.0 * p), eff("def_down", 3, "T", 1.0, v=0.3), eff("vuln", 2, "T", 0.7, v=0.15)]),
  ("Echoing Order", 6, "allies", "buff", lambda p, el: [cdr(-1, "Aa"), eff("cr_up", 2, "Aa", 1.0, v=0.15)])],
}

# ---------------------------------------------------------------- ultimate patterns: (name, tm, anim, fn(p, el))
ULTS = {
 "WAR": [("Whirlwind of Ruin", "aoe", "slash", lambda p, el: [dmg(2.0 * p, "Ea"), eff("def_down", 2, "Ea", 0.8, v=0.3)]),
         ("Rain of Blades", "aoe", "slash", lambda p, el: [dmg(0.95 * p, "Er", n=6)]),
         ("Final Verdict", "enemy", "heavy", lambda p, el: [dmg(5.2 * p, ex=1.0)]),
         ("Warlord's Charge", "aoe", "heavy", lambda p, el: [dmg(1.6 * p, "Ea"), eff("atk_up", 2, "Aa", 1.0, v=0.3), tm(0.2, "Ao")]),
         ("Berserker's Fury", "enemy", "slash", lambda p, el: [dmg(1.6 * p, n=3, ls=0.35)])],
 "GUA": [("Bastion Eternal", "allies", "buff", lambda p, el: [shield("Aa", 0.28, 3), eff("def_up", 3, "Aa", 1.0, v=0.35), eff("taunt", 2, "S")]),
         ("Aegis of Ages", "allies", "buff", lambda p, el: [eff("immune", 1, "S"), eff("counter", 3, "Aa", 1.0), eff("def_up", 2, "S", 1.0, v=0.3)]),
         ("Shatterguard", "aoe", "heavy", lambda p, el: [dmg(1.9 * p, "Ea", sc="def"), eff("stun", 1, "Ea", 0.5)]),
         ("Avatar of Stone", "self", "buff", lambda p, el: [eff("reflect", 3, "S", 1.0, v=0.5), eff("regen", 3, "S", 1.0, v=0.1), eff("taunt", 3, "S"), shield("S", 0.3, 3)]),
         ("Fortress Heart", "allies", "buff", lambda p, el: [eff("immune", 1, "Aa"), cleanse("Aa"), heal("Aa", mh=0.1)])],
 "ASN": [("Shadow Barrage", "aoe", "stab", lambda p, el: [dmg(0.8 * p, "Er", n=7), eff("vuln", 2, "Ea", 0.6, v=0.2)]),
         ("Death Mark", "enemy", "heavy", lambda p, el: [dmg(4.4 * p), eff("bleed", 3, "T", 1.0, m=round(0.5 * p, 2)), extra("S")]),
         ("Smoke and Knives", "aoe", "stab", lambda p, el: [dmg(1.7 * p, "Ea"), eff("acc_down", 2, "Ea", 0.8, v=0.3), tm(0.4)]),
         ("Blade Storm", "aoe", "slash", lambda p, el: [dmg(2.3 * p, "Ea", pen=0.4)]),
         ("Executioner", "enemy", "heavy", lambda p, el: [dmg(3.6 * p, ex=1.6, cr=1), tm(0.3)])],
 "RNG": [("Arrow Rain", "aoe", "shoot", lambda p, el: [dmg(2.1 * p, "Ea")]),
         ("Dead Eye", "enemy", "shoot", lambda p, el: [dmg(5.0 * p, pen=0.5, cr=1)]),
         ("Hunter's Volley", "aoe", "shoot", lambda p, el: [dmg(0.9 * p, "Er", n=6), eff("poison", 3, "Ea", 0.6, m=round(0.3 * p, 2))]),
         ("Killing Mark", "enemy", "shoot", lambda p, el: [dmg(3.4 * p), eff("vuln", 3, "T", 1.0, v=0.4), eff("cr_up", 3, "Aa", 1.0, v=0.25)]),
         ("Rapid Fire", "enemy", "shoot", lambda p, el: [dmg(1.35 * p, n=5)])],
 "MAG": [("Meteor Storm", "aoe", "burst", lambda p, el: [dmg(3.0 * p, "Ea")]),
         ("Arcane Annihilation", "enemy", "beam", lambda p, el: [dmg(6.0 * p), dispel("T")]),
         ("Absolute Zero", "aoe", "burst", lambda p, el: [dmg(2.0 * p, "Ea"), eff("freeze", 1, "Ea", 0.6)]),
         ("Time Fracture", "aoe", "burst", lambda p, el: [dmg(1.5 * p, "Ea"), tm(-0.4, "Ea"), extra("S")]),
         ("Overload", "aoe", "burst", lambda p, el: [dmg(2.4 * p, "Ea"), eff("silence", 2, "Ea", 0.7)])],
 "CLR": [("Divine Intervention", "allies", "heal", lambda p, el: [heal("Aa", mh=0.55), cleanse("Aa"), shield("Aa", 0.12, 3)]),
         ("Resurrection", "allies", "heal", lambda p, el: [revive(0.5, "T"), heal("Aa", mh=0.35)]),
         ("Holy Wrath", "aoe", "holy", lambda p, el: [dmg(2.0 * p, "Ea"), heal("Aa", mh=0.25)]),
         ("Blessed Aura", "allies", "buff", lambda p, el: [eff("atk_up", 3, "Aa", 1.0, v=0.3), eff("def_up", 3, "Aa", 1.0, v=0.3), eff("spd_up", 3, "Aa", 1.0, v=0.2), eff("regen", 3, "Aa", 1.0, v=0.07)]),
         ("Sanctuary Descends", "allies", "buff", lambda p, el: [eff("immune", 1, "Aa"), tm(0.25, "Aa")])],
 "SUM": [("Legion of Shades", "aoe", "dark", lambda p, el: [summon("skeleton", 3, 0.25, 0.5, 6), dmg(1.8 * p, "Ea")]),
         ("Soul Harvest", "aoe", "dark", lambda p, el: [dmg(2.2 * p, "Ea", ls=0.4), heal("Aa", mh=0.1)]),
         ("Plague Bloom", "aoe", "dark", lambda p, el: [eff("poison", 4, "Ea", 1.0, m=round(0.5 * p, 2)), eff("heal_down", 3, "Ea", 1.0, v=0.5), dmg(1.0 * p, "Ea")]),
         ("Dread Army", "allies", "dark", lambda p, el: [summon("spirit", 2, 0.22, 0.5, 6), eff("atk_up", 3, "Aa", 1.0, v=0.3)]),
         ("Embrace of Death", "enemy", "dark", lambda p, el: [dmg(4.8 * p, ls=0.5), eff("sleep", 2, "Eo", 0.6)])],
 "CTL": [("Time Stop", "aoe", "buff", lambda p, el: [eff("stun", 1, "Ea", 0.75), tm(0.5, "Aa")]),
         ("Mass Hex", "aoe", "buff", lambda p, el: [eff("def_down", 3, "Ea", 1.0, v=0.3), eff("atk_down", 3, "Ea", 1.0, v=0.3), eff("spd_down", 3, "Ea", 1.0, v=0.2), dispel("Ea", 2)]),
         ("Chrono Rift", "aoe", "buff", lambda p, el: [tm(-0.6, "Ea"), tm(0.3, "Ao")]),
         ("Nightmare Choir", "aoe", "buff", lambda p, el: [dmg(1.2 * p, "Ea"), eff("fear", 1, "Ea", 0.5), eff("sleep", 2, "Ea", 0.35)]),
         ("Grand Design", "allies", "buff", lambda p, el: [extra("Ao"), eff("spd_up", 3, "Aa", 1.0, v=0.25), eff("cr_up", 3, "Aa", 1.0, v=0.2)])],
}
# signature riders appended to an ultimate (6 variants, each mechanically different)
SIGS = [
 ("Mending", lambda p: [heal("Aa", mh=0.12)]),
 ("Aegis", lambda p: [shield("Aa", 0.12, 2)]),
 ("Quickening", lambda p: [tm(0.2, "Ao")]),
 ("Purging", lambda p: [cleanse("Aa", 1), dispel("Ea", 1)]),
 ("Empowering", lambda p: [eff("atk_up", 2, "Aa", 1.0, v=0.2)]),
 ("Focus", lambda p: [energy(30)]),
 ("Haste", lambda p: [eff("spd_up", 2, "Aa", 1.0, v=0.15)]),
 ("Resolve", lambda p: [eff("cr_up", 2, "Aa", 1.0, v=0.2), eff("acc_up", 2, "Aa", 1.0, v=0.2)]),
]

# ---------------------------------------------------------------- passives: (name, trig, pr, fx(p), desc-tag, req)  req: None|("fac",n)|("cls",c,n)
# trig: start | turn | hit (when this unit is attacked; T = attacker) | attack (after this unit attacks; T = target) | crit | kill | allydie | lowhp | death | round
PASSIVES = [
 ("Riposte", "hit", 0.3, lambda p: [dmg(0.8 * p, "T", fixed=1)], None),
 ("Steady Heartbeat", "turn", 1.0, lambda p: [heal("S", mh=0.05)], None),
 ("Opening Ward", "start", 1.0, lambda p: [shield("S", 0.22, 3)], None),
 ("Killer's Rhythm", "crit", 1.0, lambda p: [tm(0.15)], None),
 ("Spoils of War", "kill", 1.0, lambda p: [heal("S", mh=0.15), energy(30)], None),
 ("Vengeful Grief", "allydie", 1.0, lambda p: [eff("atk_up", 2, "S", 1.0, v=0.3)], None),
 ("Lingering Venom", "attack", 0.3, lambda p: [eff("poison", 3, "T", 1.0, m=round(0.3 * p, 2))], None),
 ("Stubborn Will", "lowhp", 1.0, lambda p: [eff("immune", 1, "S"), heal("S", mh=0.2)], None),
 ("Battle Trance", "start", 1.0, lambda p: [tm(0.25), eff("acc_up", 2, "S", 1.0, v=0.2)], None),
 ("Focused Mind", "turn", 1.0, lambda p: [energy(10)], None),
 ("Staggering Guard", "hit", 0.25, lambda p: [tm(-0.15, "T")], None),
 ("Pack Bond", "start", 1.0, lambda p: [eff("atk_up", 3, "Aa", 1.0, v=0.12)], ("fac", 2)),
 ("Shield Brothers", "start", 1.0, lambda p: [eff("def_up", 3, "Aa", 1.0, v=0.15)], ("cls", 1, 1)),
 ("Kindled Spirit", "attack", 0.25, lambda p: [eff("burn", 2, "T", 1.0, m=round(0.3 * p, 2))], None),
 ("Cold Resolve", "hit", 0.3, lambda p: [eff("spd_down", 2, "T", 1.0, v=0.2)], None),
 ("Second Chance", "death", 1.0, lambda p: [revive(0.3, "S")], None),
 ("Healer's Grace", "round", 1.0, lambda p: [heal("Al", mh=0.04)], ("cls", 5, 1)),
 ("Hunter's Instinct", "attack", 0.3, lambda p: [eff("vuln", 2, "T", 1.0, v=0.15)], None),
 ("Arcane Echo", "crit", 1.0, lambda p: [energy(20)], None),
 ("Soul Tithe", "kill", 1.0, lambda p: [tm(0.3), heal("Al", mh=0.08)], None),
 ("Phoenix Heart", "lowhp", 1.0, lambda p: [cleanse("S"), eff("regen", 3, "S", 1.0, v=0.1)], None),
 ("Zealous Charge", "start", 1.0, lambda p: [eff("cr_up", 3, "S", 1.0, v=0.2), eff("cd_up", 3, "S", 1.0, v=0.2)], None),
 ("Thorn Mantle", "start", 1.0, lambda p: [eff("reflect", 3, "S", 1.0, v=0.2)], None),
 ("Clarity", "turn", 0.35, lambda p: [cleanse("S", 1)], None),
 ("Bleeding Edge", "attack", 0.25, lambda p: [eff("bleed", 2, "T", 1.0, m=round(0.3 * p, 2))], None),
 ("Leech Aura", "attack", 0.35, lambda p: [heal("S", mh=0.04)], None),
 ("Tactical Opening", "start", 1.0, lambda p: [tm(0.3, "Ao")], None),
 ("Unyielding", "hit", 0.2, lambda p: [shield("S", 0.1, 2)], None),
]
PASSIVE_PREF = dict(WAR=[0,4,5,7,8,10,13,15,19,24,26,21], GUA=[0,2,7,10,12,14,15,22,23,24,26,27],
    ASN=[3,6,8,17,24,25,18,0,13,19,4,21], RNG=[3,6,17,18,8,24,0,13,9,25,19,21], MAG=[9,18,13,3,8,14,20,27,6,24,0,21],
    CLR=[1,16,11,7,20,15,23,22,9,2,26,5], SUM=[4,19,6,5,11,14,16,9,24,25,2,12], CTL=[8,26,10,9,14,16,18,27,1,23,2,0])

def passive_desc(trig, pr, fx, req):
    when = dict(start="At the start of battle", turn="At the start of its turn", hit="When attacked", attack="After attacking", crit="After a critical hit",
        kill="After a kill", allydie="When an ally falls", lowhp="When below 30% HP (once)", death="When it would fall (once)", round="Every round")[trig]
    ch = f" ({round(pr * 100)}% chance)" if pr < 1 else ""
    s = f"{when}{ch}: " + describe(fx, passive=True)
    if req: s += f" Requires {'2 allies of its kingdom' if req[0] == 'fac' else 'a ' + ['Warrior','Guardian','Assassin','Ranger','Mage','Cleric','Summoner','Controller'][req[1]] + ' ally'}."
    return s

# ---------------------------------------------------------------- text
def pct(v): return f"{round(v * 100)}%"
def describe(fx, passive=False):
    out = []
    for e in fx:
        t, tg = e["t"], TGT.get(e["tg"], e["tg"])
        if t == "dmg" and "mh" in e:
            s = f"Deals {pct(e['mh'])} max HP damage to {tg}, ignoring DEF"
        elif t == "dmg":
            s = f"Deals {pct(e['m'])} {SCN[e.get('sc', 'atk')]} damage" + (f" x{e['n']}" if e.get("n", 1) > 1 else "") + (" to " + tg if not (e["tg"] == "T" and passive) else "")
            if e.get("fixed"): s = f"Strikes back for {pct(e['m'])} ATK"
            if e.get("ex"): s += f", +{pct(e['ex'])} vs targets under 35% HP"
            if e.get("pen"): s += f", ignoring {pct(e['pen'])} DEF"
            if e.get("ls"): s += f", healing for {pct(e['ls'])} of damage"
            if e.get("cr"): s += ", always critical"
            if e.get("ifd"): s += f", +{pct(e['ifd'])} against debuffed targets"
            if e.get("per"): s += f", +{pct(e['per'])} per debuff on the target"
        elif t == "heal": s = f"Heals {tg} for " + (f"{pct(e['mh'])} max HP" if "mh" in e else f"{pct(e['m'])} ATK")
        elif t == "shield": s = f"Shields {tg} for {pct(e['mh'])} max HP ({e.get('d', 3)} turns)"
        elif t == "eff":
            n = EFF_NAMES[e["e"]]; ch = f"{pct(e['pr'])} chance to apply " if e["pr"] < 1 else "Applies "
            if e["e"] in ("poison", "burn", "bleed"): n += f" ({pct(e['m'])} ATK per turn)"
            elif e["e"] in ("hot",): n += f" ({pct(e['m'])} ATK per turn)"
            elif e.get("v"): n += f" ({pct(e['v'])})"
            s = f"{ch}{n} on {tg} for {e['d']} turn{'s' if e['d'] != 1 else ''}"
        elif t == "cleanse": s = f"Removes {'all debuffs' if e['n'] >= 99 else str(e['n']) + ' debuff'} from {tg}"
        elif t == "dispel": s = f"Removes {'all buffs' if e['n'] >= 99 else str(e['n']) + ' buff' + ('s' if e['n'] > 1 else '')} from {tg}"
        elif t == "tm": s = f"{'Fills' if e['v'] > 0 else 'Reduces'} the turn meter of {tg} by {pct(abs(e['v']))}"
        elif t == "extra": s = f"Grants {tg} an extra turn"
        elif t == "energy": s = f"{'Grants' if e['v'] > 0 else 'Drains'} {abs(e['v'])} energy {'to' if e['v'] > 0 else 'from'} {tg}"
        elif t == "cd": s = f"{'Reduces' if e['v'] < 0 else 'Increases'} skill cooldowns of {tg} by {abs(e['v'])}"
        elif t == "summon": s = f"Summons {e['n']} {e['sm']}{'s' if e['n'] > 1 else ''} for {e['d']} turns"
        elif t == "revive": s = f"Revives {'itself' if e['tg'] == 'S' else 'a fallen ally'} with {pct(e['mh'])} HP"
        else: s = t
        out.append(s)
    return ". ".join(out) + "."

def signature(fxs):
    """effect structure (types, targets, effect kinds, scaling flags) - used to prove kit uniqueness"""
    sig = []
    for a in fxs:
        for f in a:
            sig.append((f["t"], f["tg"], f.get("e", ""), f.get("sc", ""), f.get("n", 1), tuple(sorted(k for k in ("pen", "ex", "ls", "cr", "ifd", "per") if k in f))))
        sig.append("|")
    return tuple(sig)

# ---------------------------------------------------------------- hero kit assembly
HEALER_ARCH = [   # (role name, skill-1 choices, skill-2 choices, ultimate choices) - indices into SKILLS["CLR"] / ULTS["CLR"]
    ("Medic", [0, 1], [9, 1, 0], [0]),            # big single-target / team heals
    ("Mender", [3, 8], [1, 4, 0], [3]),           # regeneration and heal-over-time
    ("Warden", [5, 9], [4, 1, 0], [4]),           # shields and damage immunity
    ("Cleanser", [2, 10], [11, 4, 0], [0, 2]),    # removes debuffs, dispels enemy buffs
    ("Redeemer", [6], [0, 2, 11], [1])]           # resurrection
def healer_role(k): return HEALER_ARCH[k % 5][0]
def build_hero_kit(cls, k, el, p, rarity):
    """k = index of this hero among heroes of the same class.  Returns dict(abilities, passive, sig)."""
    for attempt in range(80):
        bi = (k + attempt) % len(BASICS[cls])
        pool = SKILLS[cls]; n = len(pool)
        s1 = (k * 5 + attempt) % n; s2 = (k * 5 + attempt * 3 + 1 + k // n) % n
        up = (k * 3 + attempt) % len(ULTS[cls])
        if cls == "CLR":
            a = HEALER_ARCH[k % 5]; j = k // 5; s1 = a[1][(j + attempt) % len(a[1])]; s2 = a[2][(j + attempt // 2) % len(a[2])]; up = a[3][(j + attempt) % len(a[3])]
        if s1 == s2: continue
        sg = (k + k // 5 + attempt) % len(SIGS)
        pf = PASSIVE_PREF[cls][(k + attempt // 2) % len(PASSIVE_PREF[cls])]
        yield bi, s1, s2, up, sg, pf, attempt

def make_abilities(cls, bi, s1, s2, up, sg, pf, el, p, first, rarity, pretty=True):
    adj = ELEM_ADJ[el]
    bn, ban, bf = BASICS[cls][bi]; bfx = bf(p, el)
    basic = dict(name=bn, cd=0, cd0=0, tm="enemy", anim=ban, fx=bfx)
    skills = []
    for idx, slot in ((s1, 0), (s2, 1)):
        nm, cd, tmode, an, fn = SKILLS[cls][idx]; sfx = fn(p, el)
        # strong skills carry the element's signature on-hit effect, so two same-skill heroes of different elements still differ
        if any(f["t"] == "dmg" for f in sfx) and slot == 0 and tmode in ("enemy", "aoe"):
            tgt = "Ea" if any(f["tg"] == "Ea" for f in sfx) else "T"
            sfx = add_rider(sfx, rider(el, p, False, "T" if tgt == "T" else "Ea"))
        skills.append(dict(name=f"{adj} {nm}" if slot == 0 else nm, cd=cd, cd0=max(0, cd - 2), tm=tmode, anim=an, fx=sfx))
    un, utm, uan, ufn = ULTS[cls][up]; sgn, sgf = SIGS[sg]
    ufx = ufn(p * 1.1, el) + sgf(p)
    if any(f["t"] == "dmg" for f in ufx): ufx = add_rider(ufx, rider(el, p * 1.1, True, "Ea" if any(f["tg"] == "Ea" for f in ufx if f["t"] == "dmg") else "T"))
    uname = f"{adj} {un}" if rarity < 4 else f"{first}'s {un}"
    ult = dict(name=uname, cd=0, cd0=0, cost=100, tm=utm, anim=uan, fx=ufx)
    pn, trig, pr, pfn, req = PASSIVES[pf]; pfx = pfn(p)
    passive = dict(name=pn, trig=trig, pr=pr, fx=pfx)
    if req: passive["req"] = dict(kind=req[0], n=req[1]) if req[0] == "fac" else dict(kind="cls", c=req[1], n=req[2])
    for a in [basic] + skills + [ult]:
        a["desc"] = describe(a["fx"]) + (f" Cooldown {a['cd']} turns." if a["cd"] else "")
    ult["desc"] = describe(ult["fx"]) + " Costs 100 energy."
    passive["desc"] = passive_desc(trig, pr, pfx, req)
    return [basic, skills[0], skills[1], ult], passive

# ---------------------------------------------------------------- enemy / boss kits
def make_enemy_kit(role, i, el, p, boss=False):
    bi = i % len(BASICS[role]); bn, ban, bf = BASICS[role][bi]
    pool = SKILLS[role]; nm, cd, tmode, an, fn = pool[(i * 3) % len(pool)]
    un, utm, uan, ufn = ULTS[role][i % len(ULTS[role])]
    basic = dict(name=bn, cd=0, cd0=0, tm="enemy", anim=ban, fx=bf(p, el))
    s1 = dict(name=nm, cd=cd + 1, cd0=max(1, cd - 1), tm=tmode, anim=an, fx=fn(p, el))
    ult = dict(name=un, cd=0, cd0=0, cost=100, tm=utm, anim=uan, fx=ufn(p * 0.9, el))
    for a in (basic, s1, ult): a["desc"] = describe(a["fx"])
    return [basic, s1, ult]

# ---------------------------------------------------------------- bosses: phase scripts, signature skills, weaknesses
PHASES = dict(
 adds=[dict(hp=0.66, fx=[summon("skeleton", 2, 0.25, 0.5, 10)], say="Rise, my subjects!"),
       dict(hp=0.33, fx=[summon("spirit", 3, 0.2, 0.5, 10), eff("atk_up", 99, "S", 1.0, v=0.25)], say="Come to me!")],
 regen=[dict(hp=0.6, fx=[eff("regen", 8, "S", 1.0, v=0.06)], say="It grows back..."),
        dict(hp=0.3, fx=[heal("S", mh=0.15), eff("def_up", 6, "S", 1.0, v=0.3)], say="You cannot kill what regrows.")],
 enrage=[dict(hp=0.5, fx=[eff("atk_up", 99, "S", 1.0, v=0.4), eff("spd_up", 99, "S", 1.0, v=0.2)], say="BURN!"),
         dict(hp=0.2, fx=[eff("atk_up", 99, "S", 1.0, v=0.6), dmg(2.2, "Ea")], say="ALL ABLAZE!")],
 armor=[dict(hp=0.7, fx=[shield("S", 0.3, 5), eff("def_up", 5, "S", 1.0, v=0.5)], say="Armor engaged."),
        dict(hp=0.35, fx=[shield("S", 0.35, 5), dmg(2.0, "Ea")], say="Systems at maximum.")],
 tide=[dict(hp=0.66, fx=[eff("spd_down", 4, "Ea", 1.0, v=0.3), dmg(1.4, "Ea")], say="Drown."),
       dict(hp=0.33, fx=[dmg(2.2, "Ea"), eff("silence", 2, "Ea", 0.8)], say="The tide returns.")],
 judge=[dict(hp=0.6, fx=[eff("silence", 2, "Ea", 0.8), dmg(1.6, "Ea")], say="Guilty."),
        dict(hp=0.3, fx=[dmg(2.6, "Ea", pen=0.4), eff("atk_up", 8, "S", 1.0, v=0.3)], say="The verdict is final.")],
 time=[dict(hp=0.75, fx=[eff("stun", 1, "Ea", 0.7)], say="Time bends."),
       dict(hp=0.5, fx=[heal("S", mh=0.2), tm(-0.5, "Ea")], say="Rewind."),
       dict(hp=0.25, fx=[dmg(3.0, "Ea"), eff("spd_up", 99, "S", 1.0, v=0.5)], say="You are already too late.")],
 revive=[dict(hp=0.5, fx=[eff("atk_up", 8, "S", 1.0, v=0.3), dmg(1.6, "Ea")], say="Feel the flame!")],
 reflect=[dict(hp=0.7, fx=[eff("reflect", 4, "S", 1.0, v=0.6)], say="Your own blows."),
          dict(hp=0.35, fx=[eff("reflect", 5, "S", 1.0, v=1.0), dmg(1.8, "Ea")], say="Reflect.")])
BOSS_WEAK = dict(adds="burn", regen="heal_down", enrage="freeze", armor="def_down", tide="burn", judge="silence", time="spd_down", revive="freeze", reflect="def_down")
BOSS_SIG = dict(   # (name, cd, tm, anim, fn) - the key-specific skill that sits in slot 1
 adds=("Call of the Grave", 4, "self", "dark", lambda p, el: [summon("skeleton", 2, 0.22, 0.45, 8), heal("S", mh=0.06)]),
 regen=("Writhing Renewal", 4, "self", "buff", lambda p, el: [heal("S", mh=0.12), eff("regen", 3, "S", 1.0, v=0.05)]),
 enrage=("Scorching Fury", 4, "enemy", "heavy", lambda p, el: [dmg(1.9 * p), eff("atk_up", 3, "S", 1.0, v=0.2)]),
 armor=("Plating Cycle", 5, "self", "buff", lambda p, el: [shield("S", 0.22, 4), eff("def_up", 3, "S", 1.0, v=0.35)]),
 tide=("Undertow", 4, "aoe", "burst", lambda p, el: [eff("spd_down", 3, "Ea", 0.9, v=0.3), tm(-0.2, "Ea"), dmg(0.8 * p, "Ea")]),
 judge=("Sundering Gaze", 3, "aoe", "holy", lambda p, el: [dispel("Ea", 2), heal("S", mh=0.1), dmg(0.7 * p, "Ea")]),
 time=("Temporal Snare", 4, "aoe", "buff", lambda p, el: [tm(-0.35, "Ea"), eff("spd_down", 2, "Ea", 0.8, v=0.2)]),
 revive=("Ashfall", 4, "aoe", "burst", lambda p, el: [dmg(0.9 * p, "Ea"), eff("burn", 3, "Ea", 0.8, m=round(0.3 * p, 2))]),
 reflect=("Mirror Guard", 5, "self", "buff", lambda p, el: [eff("reflect", 3, "S", 1.0, v=0.5), eff("counter", 3, "S", 1.0)]))
BOSS_PASSIVE = dict(adds=("Undying Court", "turn", 0.25, lambda p: [heal("S", mh=0.03)]), regen=("Troll Blood", "turn", 1.0, lambda p: [heal("S", mh=0.02)]),
 enrage=("Smoldering Core", "hit", 0.25, lambda p: [eff("atk_up", 2, "S", 1.0, v=0.1)]), armor=("Hardened Hull", "start", 1.0, lambda p: [shield("S", 0.2, 4)]),
 tide=("Deep Pressure", "hit", 0.3, lambda p: [eff("spd_down", 2, "T", 1.0, v=0.15)]), judge=("Unblinking Eye", "attack", 0.3, lambda p: [eff("vuln", 2, "T", 1.0, v=0.15)]),
 time=("Stutter Step", "hit", 0.2, lambda p: [tm(0.2)]), revive=("Ember Heart", "death", 1.0, lambda p: [revive(0.5, "S")]),
 reflect=("Mirror Skin", "start", 1.0, lambda p: [eff("reflect", 4, "S", 1.0, v=0.3)]))

def soften(fxs, k=0.22):
    # turn-based pacing: boss shields / self-heals are scaled down so damage races stay winnable (see docs/TURNBASED.md)
    out = []
    for f in fxs:
        f = dict(f)
        if f["t"] in ("shield", "heal") and "mh" in f: f["mh"] = round(f["mh"] * k, 3)
        if f["t"] == "eff" and f.get("e") in ("regen", "hot") and "v" in f: f["v"] = round(f["v"] * 0.3, 3)
        out.append(f)
    return out
def make_boss_kit(role, i, el, p, key):
    pool = SKILLS[role]; nm, cd, tmode, an, fn = pool[(i * 2) % len(pool)]
    un, utm, uan, ufn = ULTS[role][i % len(ULTS[role])]
    bn, ban, bf = BASICS[role][i % len(BASICS[role])]
    basic = dict(name=bn, cd=0, cd0=0, tm="enemy", anim=ban, fx=bf(p, el))
    sn, scd, stm, san, sfn = BOSS_SIG[key]
    sig = dict(name=sn, cd=scd, cd0=1, tm=stm, anim=san, fx=sfn(p, el))
    heavy = dict(name=f"Cataclysm of {ELEM_ADJ[el]}" if i % 2 else f"{ELEM_ADJ[el]} Apocalypse", cd=5, cd0=3, tm="aoe", anim="burst", tele=1,
        fx=[dmg(2.3 * p, "Ea"), tdmg("Ea", 0.09), rider(el, p, True, "Ea")])
    wither = dict(name="Withering Aura" if i % 2 else "Mortal Wound", cd=4, cd0=2, tm="aoe", anim="buff",
        fx=[tdmg("Ea", 0.05), eff("heal_down", 3, "Ea", 0.9, v=0.5), eff("bleed", 2, "Ea", 0.7, m=round(0.25 * p, 2))])   # forces sustain: true damage + reduced healing
    skill = dict(name=nm, cd=cd + 1, cd0=1, tm=tmode, anim=an, fx=fn(p, el))
    ult = dict(name=un, cd=0, cd0=0, cost=100, tm=utm, anim=uan, fx=ufn(p, el))
    abil = [basic, sig, heavy, ult, skill, wither]
    for a in abil: a["fx"] = soften(a["fx"])
    for a in (heavy, ult): a["fx"] = [dict(f, m=round(f["m"] * 0.6, 2)) if f["t"] == "dmg" and "m" in f else f for f in a["fx"]]   # boss AoEs: survivable by a squad at its recommended power
    for a in abil: a["desc"] = describe(a["fx"]) + (" Telegraphed: it charges for a turn first; stun or slow it to interrupt." if a.get("tele") else "")
    pn, ptrig, ppr, pfn = BOSS_PASSIVE[key]
    passive = dict(name=pn, trig=ptrig, pr=ppr, fx=soften(pfn(p))); passive["desc"] = passive_desc(ptrig, ppr, passive["fx"], None)
    rot = [1, 0, 5, 4, 2, 0] if i % 2 else [4, 1, 5, 0, 2, 0]
    phases = [dict(ph, fx=soften(ph["fx"])) for ph in PHASES[key]]
    return abil, passive, rot, phases, BOSS_WEAK[key]
