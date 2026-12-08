#!/usr/bin/env python3
"""Generates data/*.json for Eternal Dominion. Deterministic. Run: python3 tools/gen_content.py"""
import json, os, re, random, sys, hashlib
sys.path.insert(0, os.path.dirname(__file__))
from names import *
from builders import *

OUT = os.path.join(os.path.dirname(__file__), "..", "data")
os.makedirs(OUT, exist_ok=True)
def dump(name, obj):
    with open(os.path.join(OUT, name), "w") as f:
        json.dump(obj, f, separators=(",", ":"), ensure_ascii=False)
def slug(s): return re.sub(r"[^a-z0-9]+", "_", s.lower()).strip("_")
RC = "CUREL MA".replace(" ", "")  # C U R E L M A
RIDX = {c: i for i, c in enumerate("CUR" + "ELMA")}
MELEE = {"sword","greatsword","dagger","spear","hammer","axe","shield"}
CLS_WEAPONS = dict(WAR=["sword","greatsword","axe","hammer","spear"],GUA=["sword","hammer","spear","axe"],
  ASN=["dagger","sword","firearm"],RNG=["bow","crossbow","firearm"],MAG=["staff","wand","relic"],
  CLR=["staff","wand","hammer","relic"],SUM=["staff","relic","wand","firearm"],CTL=["wand","spear","crossbow","relic","staff"])

# ------------------------------------------------------------ lore fragments
CLASS_ORIGIN = dict(
 WAR=["took up arms before they could grow a beard","was raised in a barracks and never learned another trade","earned a name in a hundred small skirmishes","lost a brother in the last war and swore to carry his blade","fights because someone must stand where the line breaks"],
 GUA=["has never once stepped back from a doorway they were told to hold","learned that a shield is a promise made of iron","stood watch through a siege that outlasted three commanders","took a vow to be the last thing between the weak and the wolves","wears scars like medals and wears armor like a second conscience"],
 ASN=["learned that the quietest knife is the one nobody sees coming","was sold to a guild at nine and bought their own freedom at fifteen","trades in secrets, favors and the occasional corpse","prefers a single clean cut to a hundred loud swings","vanished from the records of three nations on purpose"],
 RNG=["can read the wind like a ledger","learned to shoot to feed a hungry family","has never missed a shot that mattered","hunts from the high ground and leaves no tracks","counts arrows the way misers count coin"],
 MAG=["spent a lifetime in libraries chasing a single forbidden line","burned a classroom by accident and found a calling","bargains with forces that do not bargain back","hears the world's elements as a restless chorus","trusts spellbooks more than people and has the burns to show it"],
 CLR=["has bound more wounds than anyone can count","carries a lantern for those who cannot see the road home","believes no one is beyond mending","learned healing the hard way, one funeral at a time","answers every sword with a prayer and every prayer with a plan"],
 SUM=["never walks alone, and never walks with anyone ordinary","speaks to things that should not answer","built an army out of what others discarded","keeps a small crowd of impossible friends","was chosen by something that wanted a voice in the waking world"],
 CTL=["wins battles before they begin","prefers a clever trap to a clean fight","bends time, nerves and gravity into obedient shapes","knows exactly which thread to pull to make a line collapse","plays war as a game of inches and consequences"])
EVENT = ["Then came the night the sky split, and everything changed.","A single letter, delivered too late, rewrote the rest of their life.","A betrayal at a winter feast taught them who to trust.","A rumor of the Eternal Dominion drew them from home.","An old debt came due in the worst possible week.","A ruined shrine whispered a name that turned out to be their own.","Their village is a memory now, kept alive only by their stubbornness.","A mentor's last words became the only map they trust.","A shattered relic chose them over a hundred worthier hands.","One lost battle taught more than a decade of victories.","A stranger paid for their silence with a gift they never asked for.","A bargain struck in desperation still echoes in their dreams."]
DESIRE = ["Now they seek the end of the long night.","They hope to see their home standing once more.","They carry a promise they refuse to break.","They want only to protect whoever is closest.","They chase a reckoning that is long overdue.","They are collecting the pieces of a broken oath.","They fight to prove the old stories true.","They seek the truth behind the Eternal Dominion.","They want to be remembered, just once, kindly.","They dream of a quiet morning with no war in it."]
ELEM_FLAVOR = dict(fire="Their power burns hot and quick.",water="Their power flows, patient and deep.",nature="Their power grows from living soil.",
  storm="Their power crackles with restless lightning.",light="Their power gleams with a steady, holy radiance.",dark="Their power gathers in shadow and silence.")
ENDING = {0:"Common as the roads they walk, yet the Dominion has room for every sword.",1:"Few notice them yet, but the ones who do rarely forget.",2:"Songs about them are beginning to spread.",
  3:"Their name is spoken with respect in every war camp.",4:"A legend in their own lifetime, and the stories are not exaggerated.",5:"A being the ages will not forget.",6:"A force of the world itself, wearing a face."}

# ------------------------------------------------------------ look generator
FPAL = dict(solara=dict(skin=[[240,205,170],[225,180,140],[190,140,105]],hair=[[230,200,90],[120,70,40],[60,40,30],[200,200,210]],
            c1=[[210,170,60],[70,110,200],[220,220,230]],c2=[[255,240,200],[40,70,150]]),
 umbral=dict(skin=[[200,190,200],[150,120,170],[120,150,130],[220,210,210]],hair=[[40,30,50],[210,210,230],[120,40,60]],c1=[[90,40,130],[40,25,55],[120,30,60]],c2=[[160,110,200],[40,160,100]]),
 sylvan=dict(skin=[[225,195,160],[170,140,100],[140,190,120],[200,170,130]],hair=[[60,120,60],[200,170,90],[110,60,40],[220,220,200]],c1=[[70,150,80],[110,80,50],[90,170,140]],c2=[[200,220,120],[150,110,60]]),
 iron=dict(skin=[[170,170,180],[190,150,110],[130,140,150],[210,180,150]],hair=[[40,40,45],[160,80,40],[200,200,210]],c1=[[120,130,145],[210,130,50],[90,110,130]],c2=[[255,170,60],[80,220,240]]),
 celestial=dict(skin=[[250,225,200],[240,210,180],[210,180,150],[235,235,250]],hair=[[250,240,200],[255,255,255],[190,210,255],[240,200,120]],c1=[[250,250,235],[130,180,240],[240,210,120]],c2=[[255,230,140],[170,200,255]]),
 abyssal=dict(skin=[[70,150,150],[90,100,150],[60,60,110],[110,160,130]],hair=[[40,200,190],[120,60,180],[30,30,70]],c1=[[40,120,130],[60,40,110],[30,80,100]],c2=[[90,230,220],[190,90,255]]))
HEADS = dict(solara=["none","helm","crown","hood"],umbral=["hood","horns","mask","crown"],sylvan=["antlers","ears","flower","none"],
             iron=["visor","helm","antenna","none"],celestial=["halo","crown","none","halo"],abyssal=["horns","eye","tentacle","none"])
EXTS = dict(solara=["cape","none","cape"],umbral=["bat_wings","tail","aura"],sylvan=["tail","leaves","fae_wings"],
            iron=["mech_arm","jets","shoulders"],celestial=["wings","orbs","wings"],abyssal=["tentacles","extra_arms","tail"])
BODY = dict(WAR="avg",GUA="bulky",ASN="slim",RNG="slim",MAG="slim",CLR="avg",SUM="small",CTL="avg")
BIG = ["Golem","Colossus","Fortress","Behemoth","Treant","Titan","Stag","Spawn","Hive","Elder","Beyond","Sovereign","Prime-Zero"]
SMALL = ["Sprite","Cherub","Imp","Hare","Mole","Drone","Tinkerling","Mawling","Ooze","Pup","Squid","Floating"]

def make_look(fid, idx, cls, rar, name, title, weapon):
    rnd = random.Random(hashlib.md5((name+fid).encode()).hexdigest())
    P = FPAL[fid]
    head = HEADS[fid][idx % 4] if rar < 3 else rnd.choice(HEADS[fid])
    ext = "none" if rar < 2 and idx % 2 == 0 else rnd.choice(EXTS[fid])
    if rar >= 4 and ext == "none": ext = EXTS[fid][0]
    if cls in ("MAG","CLR","CTL") and head == "helm": head = "hood"
    size = 1.0
    if any(w in title or w in name for w in BIG): size = 1.25
    if any(w in title or w in name for w in SMALL): size = 0.82
    return dict(body=BODY[cls], size=size, skin=rnd.choice(P["skin"]), hair=rnd.choice(P["hair"]), hs=rnd.randrange(5), head=head,
                c1=rnd.choice(P["c1"]), c2=rnd.choice(P["c2"]), c3=list(FACTIONS_BY_ID[fid]["color"]), ext=ext, wpn=weapon,
                aura=1 if rar >= 5 else 0, cape=1 if (ext == "cape" or rar >= 4) else 0)
FACTIONS_BY_ID = {f["id"]: f for f in FACTIONS}

# ------------------------------------------------------------ heroes
heroes = []
used_kits = set()
cls_counter = {k: 0 for k in CLASSES}
hero_index = 0
PASSIVE_BY_CLS = dict(WAR=("atk_pct","Battle Hardened",0.08),GUA=("def_pct","Iron Skin",0.10),ASN=("crit","Killer Instinct",0.08),RNG=("crit","Eagle Eye",0.08),
    MAG=("skill_dmg","Arcane Focus",0.10),CLR=("heal_pow","Gentle Hands",0.10),SUM=("hp_pct","Bonded Souls",0.10),CTL=("spd_pct","Tactician",0.08))
PASSIVE2_BY_CLS = dict(WAR=("hp_pct",0.10),GUA=("hp_pct",0.15),ASN=("cdmg",0.20),RNG=("atk_pct",0.10),MAG=("ult_dmg",0.12),CLR=("hp_pct",0.10),SUM=("atk_pct",0.10),CTL=("energy_gain",0.12))
ELEM_PASSIVE = dict(fire=("atk_pct",0.04),water=("hp_pct",0.05),nature=("heal_pow",0.05),storm=("spd_pct",0.04),light=("def_pct",0.04),dark=("lifesteal",0.04))
for fac in FACTIONS:
    fid = fac["id"]
    for i, row in enumerate(HEROES[fid].split("\n")):
        name, title, cls, el, rc, wpn = row.split("|")
        r = RIDX[rc]; hid = slug(name)
        k = cls_counter[cls]; cls_counter[cls] += 1
        pool = POOLS[cls]
        # unique kit selection
        for attempt in range(60):
            m1 = pool[(k * 2 + attempt) % len(pool)]
            m2 = pool[(k * 2 + attempt * 3 + 7) % len(pool)]
            if m1 == m2: continue
            ak = list(ACTIVES[cls].keys())[(k + attempt) % 8]
            uk = list(ULTS[cls].keys())[(k * 3 + attempt + hero_index) % 5]
            key = (cls, ak, uk, m1, m2, el)
            if key not in used_kits: used_kits.add(key); break
        else: raise SystemExit("no unique kit for " + name)
        pw = POWER_BY_RARITY[r]
        an, acd, ab = ACTIVES[cls][ak]; un, ub = ULTS[cls][uk]
        short = name.split()[-1] if len(name.split()) > 1 else name
        first = name.split()[0] if name.split()[0] not in ("Lady","Lord","Sir","Brother","Sister","King","Duchess","Baroness","Princess","Captain","Marshal","Emperor","Archangel","Brine","Overseer","Titan","Zeta-Null") else (name.split()[1] if len(name.split()) > 1 else name)
        aeff = ab(pw, el); ueff = ub(pw * 1.1, el)
        aname = f"{first}'s {ELEM_ADJ[el]} {an}"; uname = f"{ELEM_ADJ[el]} {un}: {first}'s Verdict" if r >= 4 else f"{ELEM_ADJ[el]} {un}"
        cs = CLS_STATS[cls]; vr = random.Random(hid)
        vary = lambda v: v * (0.94 + vr.random() * 0.12)
        base = dict(hp=round(vary(cs[0]) * RAR_MULT[r]), atk=round(vary(cs[1]) * RAR_MULT[r]), **{"def": round(vary(cs[2]) * RAR_MULT[r])}, spd=round(cs[3] * (0.96 + vr.random() * 0.08)))
        growth = dict(hp=round(base["hp"] * 0.10, 1), atk=round(base["atk"] * 0.10, 1), **{"def": round(base["def"] * 0.10, 1)}, spd=round(base["spd"] * 0.004, 2))
        def mech(key, scale):
            nm, ds, bv = MECH[key]; v = round(bv * (1 + 0.04 * r) * scale)
            return dict(key=key, v=v, name=f"{nm}", desc=ds.format(v=v))
        mechs = [mech(m1, 1.0), mech(m2, 0.9)]
        p1 = PASSIVE_BY_CLS[cls]; p2 = PASSIVE2_BY_CLS[cls]; pe = ELEM_PASSIVE[el]
        passives = [dict(name=p1[1], unlock=0, mods={p1[0]: p1[2]}, desc=f"+{round(p1[2]*100)}% {p1[0]}"),
                    dict(name=f"{ELEM_ADJ[el]} Attunement", unlock=4, mods={pe[0]: pe[1], p2[0]: p2[1]}, desc=f"+{round(pe[1]*100)}% {pe[0]}, +{round(p2[1]*100)}% {p2[0]}"),
                    dict(name=f"{first}'s Legacy", unlock=8, mods={"atk_pct": 0.10, "hp_pct": 0.10, "def_pct": 0.10}, desc="+10% ATK / HP / DEF")]
        place = fac["places"][(i * 3 + hero_index) % 8]
        origin = CLASS_ORIGIN[cls][(i + hero_index) % 5]
        ev = EVENT[(i * 5 + hero_index) % 12]; de = DESIRE[(i * 7 + hero_index * 3) % 10]
        lore = f"{title} of the {fac['short']}. {name.split()[0]} {origin}."
        story = (f"{name} hails from {place}, where they {origin}. {ev} {de} {ELEM_FLAVOR[el]} "
                 f"As {title.lower()}, they favor the {wpn} and the signature technique '{aname}'. {ENDING[r]}")
        heroes.append(dict(id=hid, name=name, title=title, faction=fid, cls=CLASSES[cls], c=cls, element=el, rarity=r,
            weapon=wpn, weapons=sorted(set(CLS_WEAPONS[cls] + [wpn])), lore=lore, story=story, base=base, growth=growth,
            crit=0.06 if cls not in ("ASN","RNG") else 0.14, passives=passives, mechs=mechs,
            active=dict(name=aname, desc=describe(aeff), cd=acd, fx=aeff, kind=ak),
            ult=dict(name=uname, desc=describe(ueff), fx=ueff, kind=uk),
            melee=wpn in MELEE, look=make_look(fid, i, cls, r, name, title, wpn),
            shard_scale=[0.5,0.6,0.75,0.9,1.0,1.1,1.2][r], cat=RAR_NAMES[r].lower()))
        hero_index += 1
assert len(heroes) == 120 and len({h["id"] for h in heroes}) == 120
dump("heroes.json", heroes)

# ------------------------------------------------------------ enemies / bosses
ROLE_STATS = dict(WAR=(900,95,45,100),GUA=(1400,65,85,90),ASN=(700,120,30,125),RNG=(750,105,35,108),MAG=(700,115,30,98),CLR=(850,70,45,100),SUM=(800,80,40,98),CTL=(800,85,40,106))
ENEMY_LOOKS = ["humanoid","beast","blob","floating","golem","winged","serpent","tentacle"]
REG_PAL = [[110,100,130],[70,140,70],[200,110,60],[150,160,175],[60,150,170],[230,230,200],[130,70,180],[200,160,220]]
enemies = []
for i, row in enumerate(ENEMIES.split("\n")):
    eid, nm, role, el, reg = row.split("|"); reg = int(reg)
    rk = list(ACTIVES[role].keys())[(i * 3) % 8]; uk = list(ULTS[role].keys())[i % 5]
    ae = ACTIVES[role][rk][2](0.9, el); ue = ULTS[role][uk][1](0.8, el)
    st = ROLE_STATS[role]; mk = POOLS[role][(i * 5) % len(POOLS[role])]
    shape = {"WAR":"humanoid","GUA":"golem","ASN":"beast","RNG":"humanoid","MAG":"floating","CLR":"floating","SUM":"blob","CTL":"floating"}[role]
    if reg in (4,6) and role in ("ASN","SUM"): shape = "tentacle"
    if reg == 1 and role in ("ASN",): shape = "beast"
    if reg == 3 and role in ("RNG","SUM"): shape = "golem"
    if reg == 5: shape = "winged" if role in ("RNG","CLR","MAG") else shape
    enemies.append(dict(id=eid, name=nm, role=CLASSES[role], c=role, element=el, region=reg, shape=shape, color=REG_PAL[reg],
        base=dict(hp=st[0], atk=st[1], **{"def": st[2]}, spd=st[3]), crit=0.05, melee=role in ("WAR","GUA","ASN"),
        active=dict(name=ACTIVES[role][rk][0], cd=ACTIVES[role][rk][1] + 1.5, fx=ae), ult=dict(name=ULTS[role][uk][0], fx=ue),
        mech=dict(key=mk, v=round(MECH[mk][2] * 0.8))))
assert len(enemies) == 50
dump("enemies.json", enemies)

PHASES = dict(
 adds=[dict(hp=0.66,fx=[fx("summon","S",n=2,sm="skeleton",hp=0.25,at=0.5,d=30)],say="Rise, my subjects!"),dict(hp=0.33,fx=[fx("summon","S",n=3,sm="spirit",hp=0.2,at=0.5,d=30),fx("buff","S",stat="atk",v=0.25,d=60)],say="Come to me!")],
 regen=[dict(hp=0.6,fx=[fx("status","S",st="regen",d=10,m=0.6)],say="It grows back..."),dict(hp=0.3,fx=[fx("heal","S",mh=0.15),fx("buff","S",stat="def",v=0.3,d=20)],say="You cannot kill what regrows.")],
 enrage=[dict(hp=0.5,fx=[fx("buff","S",stat="atk",v=0.4,d=99),fx("buff","S",stat="spd",v=0.25,d=99)],say="BURN!"),dict(hp=0.2,fx=[fx("buff","S",stat="atk",v=0.6,d=99),fx("dmg","Ea",m=2.5)],say="ALL ABLAZE!")],
 armor=[dict(hp=0.7,fx=[fx("shield","S",m=15),fx("buff","S",stat="def",v=0.5,d=15)],say="Armor engaged."),dict(hp=0.35,fx=[fx("shield","S",m=20),fx("dmg","Ea",m=2.0)],say="Systems at maximum.")],
 tide=[dict(hp=0.66,fx=[fx("debuff","Ea",stat="spd",v=0.3,d=15),fx("dmg","Ea",m=1.5)],say="Drown."),dict(hp=0.33,fx=[fx("dmg","Ea",m=2.5),fx("status","Ea",st="silence",d=4)],say="The tide returns.")],
 judge=[dict(hp=0.6,fx=[fx("status","Ea",st="silence",d=4),fx("dmg","Ea",m=1.8)],say="Guilty."),dict(hp=0.3,fx=[fx("dmg","Ea",m=3.0,pen=0.4),fx("buff","S",stat="atk",v=0.3,d=30)],say="The verdict is final.")],
 time=[dict(hp=0.75,fx=[fx("status","Ea",st="stun",d=2.0)],say="Time bends."),dict(hp=0.5,fx=[fx("heal","S",mh=0.2),fx("energy","Ea",v=-60)],say="Rewind."),dict(hp=0.25,fx=[fx("dmg","Ea",m=3.5),fx("buff","S",stat="spd",v=0.5,d=99)],say="Your hour has come.")],
 revive=[dict(hp=0.5,fx=[fx("buff","S",stat="atk",v=0.3,d=30),fx("dmg","Ea",m=1.8)],say="Feel the flame!")],
 reflect=[dict(hp=0.7,fx=[fx("buff","S",stat="thorns",v=0.6,d=15)],say="Your own blows."),dict(hp=0.35,fx=[fx("buff","S",stat="thorns",v=1.0,d=20),fx("dmg","Ea",m=2.0)],say="Reflect.")])
bosses = []
BOSS_STATS = dict(WAR=(9000,110,60,100),GUA=(14000,80,100,90),ASN=(7000,140,45,125),RNG=(7500,125,45,110),MAG=(7000,135,45,100),CLR=(9000,85,60,100),SUM=(8000,100,55,100),CTL=(8000,105,55,108))
for i, row in enumerate(BOSSES.split("\n")):
    bid, nm, el, role, reg, blurb, ph = row.split("|"); reg = int(reg)
    keys = list(ACTIVES[role].keys()); ae = ACTIVES[role][keys[(i * 2) % 8]][2](1.3, el); ue = ULTS[role][list(ULTS[role].keys())[i % 5]][1](1.3, el)
    st = BOSS_STATS[role]
    bosses.append(dict(id=bid, name=nm, role=CLASSES[role], c=role, element=el, region=reg, hunt=(i >= 8), blurb=blurb,
        shape=["humanoid","beast","golem","golem","serpent","winged","tentacle","floating","serpent","golem","winged","golem","floating","humanoid","tentacle"][i],
        color=REG_PAL[reg], base=dict(hp=st[0], atk=st[1], **{"def": st[2]}, spd=st[3]), crit=0.08, melee=role in ("WAR","GUA","ASN"),
        active=dict(name=ACTIVES[role][keys[(i * 2) % 8]][0], cd=6.0, fx=ae), ult=dict(name=ULTS[role][list(ULTS[role].keys())[i % 5]][0], fx=ue),
        mech=dict(key=POOLS[role][(i * 4) % len(POOLS[role])], v=40), phases=PHASES[ph], revive=1 if ph == "revive" else 0))
assert len(bosses) == 15
dump("bosses.json", bosses)

# ------------------------------------------------------------ items
WTYPES = ["sword","greatsword","dagger","spear","bow","crossbow","staff","wand","hammer","axe","shield","relic","firearm"]
WSTATS = dict(sword=(dict(atk_pct=.06),dict(cdmg=.08)),greatsword=(dict(atk_pct=.10),dict(spd_pct=-.04,pen=.05)),dagger=(dict(atk_pct=.05),dict(spd_pct=.06)),
  spear=(dict(atk_pct=.06),dict(pen=.10)),bow=(dict(atk_pct=.06),dict(multi=.20)),crossbow=(dict(atk_pct=.07),dict(crit=.04,pen=.05)),
  staff=(dict(atk_pct=.07),dict(skill_dmg=.10)),wand=(dict(atk_pct=.05),dict(energy_gain=.10)),hammer=(dict(atk_pct=.07),dict(stun_ch=.08)),
  axe=(dict(atk_pct=.07),dict(bleed_ch=.12)),shield=(dict(def_pct=.06,hp_pct=.04),dict(dmg_red=.03)),relic=(dict(atk_pct=.03),dict(ult_dmg=.10)),
  firearm=(dict(atk_pct=.08),dict(crit=.05,pen=.08)))
WFX_DESC = dict(cdmg="crit damage",spd_pct="speed",pen="armor pierce",multi="multi-shot",crit="crit chance",skill_dmg="skill damage",energy_gain="energy gain",stun_ch="stun chance",bleed_ch="bleed chance",dmg_red="damage reduction",ult_dmg="ultimate damage")
WNOUN = dict(sword=["Shortsword","Longsword","Saber","Falchion","Broadsword","Rapier"],greatsword=["Greatsword","Claymore","Zweihander","Bladewall"],
  dagger=["Dagger","Stiletto","Kris","Shiv","Fang"],spear=["Spear","Pike","Halberd","Lance","Glaive"],bow=["Shortbow","Longbow","Warbow","Recurve"],
  crossbow=["Crossbow","Arbalest","Repeater","Bolt-thrower"],staff=["Staff","Quarterstaff","Rod","Scepter"],wand=["Wand","Baton","Focus","Stylus"],
  hammer=["Mace","Warhammer","Maul","Flail"],axe=["Hatchet","Battleaxe","Cleaver","Tomahawk"],shield=["Buckler","Kite Shield","Tower Shield","Aegis","Pavise"],
  relic=["Tome","Orb","Idol","Grimoire","Censer"],firearm=["Flintlock","Rifle","Arc Pistol","Rail Gun","Blunderbuss"])
TPFX = [["Rusty","Worn","Crude","Apprentice's","Patched","Dull","Cracked","Chipped","Old","Plain","Simple","Spare","Faded","Scuffed","Humble","Bent"],
 ["Soldier's","Sturdy","Hunter's","Steel","Bronze","Militia","Traveler's","Ranger's","Iron","Reinforced","Veteran's","Scout's","Tempered","Sharpened"],
 ["Knight's","Silvered","Runed","Honed","Warden's","Moonlit","Crimson","Verdant","Gilded","Mercenary's","Captain's","Sunlit","Stormbound","Blessed"],
 ["Frostforged","Emberforged","Stormcaller's","Venomed","Duelist's","Wyrmscale","Spellwoven","Champion's","Obsidian","Hallowed"],
 ["Dragonbone","Starfall","Kingslayer","Dawnbreaker","Soulforged","Aurelian","Tempest","Eclipsed"],
 ["Oathkeeper's","Voidtouched","Phoenix-Wrought","Sunless","Worldbreaker","Celestine"],["Eternal","Primordial","Godforged","Boundless","Endless","Final"]]
SIGN_NOUN = dict(sword=["Sunbrand","Oathedge","Dawnfang"],greatsword=["Worldsplitter","Kingfall","Sunderlord"],dagger=["Whisper","Nightfang","Last Kiss"],spear=["Horizon","Skylance","Wyrmpiercer"],
  bow=["Moonstring","Songbow","Starpiercer"],crossbow=["Tidebreaker","Doomlatch","Deepthorn"],staff=["Worldspire","Stormtongue","Dreamroot"],wand=["Lullaby","Spark of Dawn","Gentle Hex"],
  hammer=["Bastion","Judgement","Gatewarden"],axe=["Ironfury","Bloodtithe","Reaver"],shield=["Bulwark","Last Wall","Oathplate"],relic=["Dawnheart","Seed of Worlds","Choir Eternal"],firearm=["Ruin","Quicksilver","Hellfire"])
SLOTS = ["main","off","helm","chest","gloves","boots","acc","art"]
IR = [1,1.5,2.2,3.2,4.6,6.5,9.0]
items = []
FACADJ = dict(solara="Solaran",umbral="Umbral",sylvan="Sylvan",iron="Dominion",celestial="Celestial",abyssal="Abyssal")
fids = [f["id"] for f in FACTIONS]
def mk_item(name, slot, typ, r, stats, fxd, fac=None, hero=None, desc=""):
    items.append(dict(id=f"it_{len(items):03d}_{slug(name)[:24]}", name=name, slot=slot, type=typ, r=r, stats=stats, fx=fxd, fac=fac, hero=hero, desc=desc))
# generic weapons (74): counts per rarity
WCNT = [16,14,14,10,8,6,6]; wi = 0; used = set()
for r, cnt in enumerate(WCNT):
    for j in range(cnt):
        typ = WTYPES[wi % 13]; wi += 1
        noun = WNOUN[typ][(j + r) % len(WNOUN[typ])]; pre = TPFX[r][(j * 3 + wi) % len(TPFX[r])]
        suf = ""
        if r >= 4: suf = " of " + ["Dawn","Ruin","Whispers","the Deep","Ages","Embers","Storms","Mercy","Echoes","Thorns"][(wi * 7) % 10]
        nm = f"{pre} {noun}{suf}"
        while nm in used: nm += " II"
        used.add(nm)
        slot = "off" if typ in ("shield","relic") else "main"
        fac = fids[wi % 6] if wi % 3 == 0 else None
        if fac: nm = f"{FACADJ[fac]} {nm}"; used.add(nm)
        st, fx_ = WSTATS[typ]
        mk_item(nm, slot, typ, r, {k: round(v * IR[r], 4) for k, v in st.items()}, {k: round(v * (1 + 0.4 * r), 4) for k, v in fx_.items()}, fac=fac)
# signature weapons for legendary+ heroes (30)
for h in heroes:
    if h["rarity"] >= 4:
        typ = h["weapon"]; st, fx_ = WSTATS[typ]; r = h["rarity"]
        noun = SIGN_NOUN[typ][hash(h["id"]) % 3 if False else sum(map(ord, h["id"])) % 3]
        first = h["name"].split()[0] if h["name"].split()[0] not in ("Lady","Lord","Sir","Duchess","King","Emperor","Princess","Baroness","Archangel","Brine","Captain","Marshal","Overseer") else h["name"].split()[1]
        nm = f"{first}'s {noun}"; 
        while nm in used: nm += " II"
        used.add(nm)
        slot = "off" if typ in ("shield","relic") else "main"
        sfx = {k: round(v * (1 + 0.4 * r) * 1.5, 4) for k, v in fx_.items()}; sfx["skill_dmg"] = sfx.get("skill_dmg", 0) + 0.15
        mk_item(nm, slot, typ, r, {k: round(v * IR[r] * 1.25, 4) for k, v in st.items()}, sfx, hero=h["id"], desc=f"Signature weapon of {h['name']}.")
nweap = len(items)
# armor: helm/chest/gloves/boots x16 ; accessory 20 ; artifact 20
MAT = [["Leather","Cloth","Patchwork","Rawhide"],["Hide","Chain","Bronze","Quilted"],["Steel","Silvered","Moonweave","Runed"],["Dragonscale","Spellwoven","Stormhide","Obsidian"],["Aurum","Starforged","Wyrmplate"],["Voidglass","Phoenix-feather","Eclipse"],["Eternal","Primal","Godplate"]]
ANOUN = dict(helm=["Cap","Helm","Coif","Crown","Cowl","Visor"],chest=["Vest","Cuirass","Mail","Robe","Plate","Brigandine"],gloves=["Gloves","Gauntlets","Wraps","Bracers"],boots=["Boots","Greaves","Sandals","Treads"])
ASTAT = dict(helm=dict(hp_pct=.05,def_pct=.03),chest=dict(hp_pct=.07,def_pct=.04),gloves=dict(atk_pct=.04,crit=.015),boots=dict(spd_pct=.03,hp_pct=.03))
ACNT = [3,3,3,2,2,2,1]; ai = 0
for slot in ("helm","chest","gloves","boots"):
    for r, cnt in enumerate(ACNT):
        for j in range(cnt):
            nm = f"{MAT[r][(j + ai) % len(MAT[r])]} {ANOUN[slot][(j * 2 + r + ai) % len(ANOUN[slot])]}"
            if r >= 3: nm += " of " + ["the Vanguard","Lost Kings","the Tempest","Quiet Nights","Burning Skies","the Deep","Bright Oaths"][(ai + j + r) % 7]
            ai += 1; fac = fids[ai % 6] if ai % 3 == 0 else None
            if fac: nm = f"{FACADJ[fac]} {nm}"
            while nm in used: nm += " II"
            used.add(nm)
            fxd = {}
            if r >= 3: fxd = {["dmg_red","dodge","heal_pow","lifesteal","skill_dmg"][ai % 5]: round(0.02 * (1 + 0.4 * (r - 3)), 4)}
            mk_item(nm, slot, slot, r, {k: round(v * IR[r], 4) for k, v in ASTAT[slot].items()}, fxd, fac=fac)
ACC = ["Ring","Amulet","Pendant","Charm","Locket","Brooch","Band","Talisman"]; ART = ["Hourglass","Mirror","Lantern","Compass","Idol","Chalice","Banner","Crown Shard","Music Box","Star Chart"]
ACNT2 = [4,4,3,3,2,2,2]
for slot, nouns, stat in (("acc",ACC,dict(crit=.02,cdmg=.06,atk_pct=.02)),("art",ART,dict(hp_pct=.04,atk_pct=.03,def_pct=.03))):
    n = 0
    for r, cnt in enumerate(ACNT2):
        for j in range(cnt):
            n += 1; nm = f"{TPFX[r][(j*2+n) % len(TPFX[r])]} {nouns[(n*3+r) % len(nouns)]}"
            if r >= 3: nm += " of " + ["Echoes","the Ember Court","Silent Gods","the Last Dawn","Shattered Time","Hollow Stars"][(n + r) % 6]
            fac = fids[n % 6] if n % 3 == 0 else None
            if fac: nm = f"{FACADJ[fac]} {nm}"
            while nm in used: nm += " II"
            used.add(nm)
            fxk = ["energy_gain","start_energy","heal_pow","skill_dmg","lifesteal","ult_dmg","dodge"][(n + (3 if slot=='art' else 0)) % 7]
            fxd = {fxk: round((0.04 if fxk != "start_energy" else 8) * (1 + 0.4 * r), 4)}
            mk_item(nm, slot, slot, r, {k: round(v * IR[r], 4) for k, v in stat.items()}, fxd, fac=fac)
nweap_ct = sum(1 for i in items if i["slot"] in ("main","off")); narm_ct = len(items) - nweap_ct
assert nweap_ct >= 100 and narm_ct >= 100, (nweap_ct, narm_ct)
for it in items:
    parts = [f"+{round(v*100,1)}% {k.replace('_pct','').replace('_',' ')}" for k, v in it["stats"].items()]
    parts += [f"+{round(v*100,1)}% {WFX_DESC.get(k,k.replace('_',' '))}" if k != "start_energy" else f"+{round(v)} starting energy" for k, v in it["fx"].items()]
    it["desc"] = (it["desc"] + " " if it["desc"] else "") + "; ".join(parts)
dump("items.json", items)

# ------------------------------------------------------------ stages
FLAV = [["Ruined Gates","Hollow Market","Broken Bridge","Silent Barracks","Toppled Statue","Cracked Throne Room","Black Chapel","Weeping Library","Collapsed Armory","The Rot Court"],
 ["Mossy Path","Bramble Hollow","Moonlit Clearing","Fungal Grove","Thornwatch Gate","Rotting Canopy","Hollow Oak","Glowing Marsh","Spiderwood","Heartroot Cavern"],
 ["Glass Dunes","Cinder Road","Smoldering Fort","Magma Fissure","Dust Bazaar","Obsidian Pass","Scorched Chapel","Salt Flats","Ashfall Camp","The First Pyre"],
 ["Rivet Gate","Foundry Floor","Steam Tunnels","Cog Cathedral","Scrapyard","Pistons Row","Arc Reactor","Tesla Yard","Assembly Line","The Overlord's Vault"],
 ["Drowned Docks","Coral Gardens","Pearl Market","Sunken Colosseum","Kelp Forest","Tidal Temple","Wreck Graveyard","Siren Reef","Sea Throne Stairs","The Pearl Palace"],
 ["Silver Stair","Hymn Gardens","Verdict Hall","Halo Bridge","Gilded Choir","Star Archive","Wingless Court","Radiant Furnace","The Last Judgement","Citadel Apex"],
 ["Void Shore","Eye Cavern","Maw Tunnels","Dream Pits","Chitin Hive","Whispering Dark","Rift Nexus","Bleeding Stars","Edge of Sanity","Heart of Hunger"],
 ["Hourglass Plain","Echo Vale","Broken Clock","Paradox Bridge","Fading Memory","Unwritten Hall","Final Hour","Frozen Moment","Collapse of Time","The Last Door"]]
by_role = {}
for e in enemies: by_role.setdefault((e["region"]), []).append(e)
stages = []
for r in range(8):
    pool = by_role[r]; front = [e for e in pool if e["c"] in ("WAR","GUA","ASN")]; back = [e for e in pool if e["c"] not in ("WAR","GUA","ASN")]
    rnd = random.Random(1000 + r)
    for n in range(1, 21):
        s = r * 20 + n - 1
        typ = "normal"
        if n % 4 == 0: typ = "elite"
        if n in (10, 15): typ = "mini"
        if n == 20: typ = "final" if r == 7 else "boss"
        cnt = 3 if n <= 3 else (4 if n <= 7 else 5)
        ent = []
        if typ in ("boss", "final"):
            ent.append([REGIONS[r]["boss"], 1, 1.0])
            ent.append([rnd.choice(front)["id"], 0, 1.0]); ent.append([rnd.choice(back)["id"], 2, 1.0]); ent.append([rnd.choice(back)["id"], 3, 1.0])
        else:
            nf = 2 if cnt >= 4 else 1
            fr = rnd.sample(front, min(nf, len(front))) if len(front) >= nf else front[:nf]
            ent += [[fr[k]["id"], k, 1.0] for k in range(len(fr))]
            for k in range(cnt - len(fr)):
                ent.append([rnd.choice(back)["id"], 2 + k, 1.0])
            if typ == "elite":
                for e in ent: e[2] = 1.25
            if typ == "mini":
                ent[0][2] = 2.2; ent[0][0] = rnd.choice(front)["id"]
        stages.append(dict(id=f"s{s+1:03d}", s=s, region=r, n=n, name=f"{r+1}-{n} {FLAV[r][(n-1) % 10]}" if n <= 10 else f"{r+1}-{n} {FLAV[r][(n-1) % 10]} II",
            type=typ, tier=min(3, s // 40 + (1 if n >= 10 else 0)), ent=ent, reward=dict(gold=1.0 + 0.1 * n, exp=1.0, first_gems=20 if typ in ("boss","mini","final") else 5)))
assert len(stages) == 160
dump("stages.json", stages)
dump("regions.json", REGIONS)

# ------------------------------------------------------------ balance / systems
elements = dict(names=["fire","water","nature","storm","light","dark"], adv={"fire":"nature","nature":"storm","storm":"water","water":"fire","light":"dark","dark":"light"},
                adv_mult=1.25, dis_mult=0.85)
fac_bonus = {
 "solara":[dict(hp_pct=.10),dict(hp_pct=.15,def_pct=.10),dict(hp_pct=.25,def_pct=.20,atk_pct=.10)],
 "umbral":[dict(atk_pct=.10,lifesteal=.04),dict(atk_pct=.18,lifesteal=.07),dict(atk_pct=.30,lifesteal=.10,crit=.10)],
 "sylvan":[dict(spd_pct=.08,heal_pow=.10),dict(spd_pct=.12,heal_pow=.18,hp_pct=.08),dict(spd_pct=.18,heal_pow=.30,hp_pct=.15)],
 "iron":[dict(def_pct=.12,pen=.05),dict(def_pct=.20,pen=.10),dict(def_pct=.30,pen=.18,atk_pct=.10)],
 "celestial":[dict(start_energy=15,heal_pow=.10),dict(start_energy=25,heal_pow=.18,def_pct=.08),dict(start_energy=40,heal_pow=.25,ult_dmg=.25)],
 "abyssal":[dict(crit=.06,skill_dmg=.10),dict(crit=.10,skill_dmg=.18,spd_pct=.06),dict(crit=.15,skill_dmg=.30,cdmg=.30)]}
synergies = [
 dict(id="holy_wall",name="Holy Wall",need=["GUA","CLR"],mods=dict(hp_pct=.08,heal_pow=.10),desc="Guardian + Cleric"),
 dict(id="burst_duo",name="Burst Duo",need=["ASN","MAG"],mods=dict(atk_pct=.10,crit=.05),desc="Assassin + Mage"),
 dict(id="vanguard",name="Vanguard Line",need=["WAR","GUA"],mods=dict(def_pct=.08,atk_pct=.05),desc="Warrior + Guardian"),
 dict(id="marksmen",name="Covering Fire",need=["RNG","GUA"],mods=dict(atk_pct=.08,spd_pct=.03),desc="Ranger + Guardian"),
 dict(id="legion",name="Legion",need=["SUM","CLR"],mods=dict(hp_pct=.10,atk_pct=.05),desc="Summoner + Cleric"),
 dict(id="lockdown",name="Lockdown",need=["CTL","RNG"],mods=dict(spd_pct=.06,skill_dmg=.08),desc="Controller + Ranger"),
 dict(id="arcane_order",name="Arcane Order",need=["MAG","CTL"],mods=dict(skill_dmg=.12,energy_gain=.08),desc="Mage + Controller"),
 dict(id="all_roles",name="Balanced Party",need=["GUA","CLR","WAR"],any_dps=True,mods=dict(hp_pct=.08,atk_pct=.08,def_pct=.05),desc="Guardian + Cleric + Warrior")]
mixed = [dict(id="alliance",name="Grand Alliance",kind="distinct_factions",n=5,mods=dict(hp_pct=.10,atk_pct=.10,def_pct=.10),desc="5 different factions"),
 dict(id="pair",name="Dual Banner",kind="split",n=[3,2],mods=dict(atk_pct=.06,hp_pct=.06),desc="3 of one faction + 2 of another"),
 dict(id="elemental",name="Elemental Harmony",kind="element3",n=3,mods=dict(skill_dmg=.10,ult_dmg=.10),desc="3+ heroes sharing an element")]
formations = [dict(id="standard",name="Standard Line",front=2,mods=dict(),desc="2 front, 3 back. No bonus."),
 dict(id="phalanx",name="Phalanx",front=3,mods=dict(def_pct=.12,hp_pct=.06),desc="3 front, 2 back: sturdier."),
 dict(id="vanguard",name="Vanguard Strike",front=2,mods=dict(atk_pct=.10),desc="2 front, 3 back: more attack."),
 dict(id="skirmish",name="Skirmish",front=1,mods=dict(spd_pct=.10,crit=.04),desc="1 front, 4 back: fast and fragile."),
 dict(id="citadel",name="Fortress Wedge",front=3,mods=dict(dmg_red=.08,heal_pow=.10),desc="3 front, 2 back: damage reduction.")]
perks = [dict(id="idle_cap",name="Endless Vigil",desc="+2h max idle time per level",max=6,cost=[5,10,20,35,55,80]),
 dict(id="gold_up",name="Golden Touch",desc="+10% gold per level",max=10,cost=[3,5,8,12,18,26,36,50,70,100]),
 dict(id="exp_up",name="Scholar's Spark",desc="+10% hero EXP per level",max=10,cost=[3,5,8,12,18,26,36,50,70,100]),
 dict(id="atk_up",name="Eternal Might",desc="+3% ATK for all heroes per level",max=10,cost=[4,7,11,16,24,34,48,66,90,120]),
 dict(id="hp_up",name="Eternal Vigor",desc="+3% HP for all heroes per level",max=10,cost=[4,7,11,16,24,34,48,66,90,120]),
 dict(id="luck",name="Fortune's Favor",desc="+4% chance of better summons per level",max=5,cost=[10,20,40,70,110]),
 dict(id="shard_up",name="Soul Echo",desc="+10% shards from duplicates per level",max=5,cost=[6,12,24,40,60]),
 dict(id="start_en",name="Fervent Start",desc="+5 starting energy per level",max=6,cost=[4,8,14,22,34,50])]
SH = [3,5,8,12,18,25,35,48,65,85,110,140]
balance = dict(
 rarity=dict(names=RAR_NAMES, colors=[[170,170,170],[100,210,100],[80,150,255],[190,90,255],[255,170,40],[255,70,90],[255,240,150]],
   stat_mult=RAR_MULT, level_cap=[50,55,60,70,80,90,100], dupe_shards=[1,2,3,5,8,12,20], dismantle_ore=[2,5,12,30,70,150,400], item_mult=IR),
 asc=dict(max=12, labels=["Base","Elite","Elite+","Legend","Legend+","Mythic","Mythic+","Ascended","Ascended 1★","Ascended 2★","Ascended 3★","Ascended 4★","Ascended 5★"],
   shards=SH, gold=[int(2000*1.9**i) for i in range(12)], stones=[2,3,5,8,12,18,26,36,50,70,95,125], essence=[2,3,5,8,12,18,26,36,50,70,95,125], cap_per_rank=10, stat_per_rank=0.18),
 awaken=dict(max=3, req_asc=[6,9,12], crystals=[10,30,80], shards=[30,60,120], gold=[250000,1000000,4000000], ult_mult=[1.25,1.5,1.8], stat=0.12, mech_mult=[1.0,1.25,1.5,1.8]),
 prestige=dict(req_asc=6, cap_bonus=20, stat_per_tier=0.35, refund=0.8, points=lambda r, t: 0, max_tier=10),
 level=dict(exp=[30,1.4], gold=[12,1.4], step_stat=0.10),
 enhance=dict(max=15, ore=[6,1.35], gold=[150,1.3], per_level=0.08),
 idle=dict(base_cap_h=12, gold_per_min=50, exp_per_min=95, ore_per_hr=6, stone_per_hr=1.4, ess_per_hr=1.2, scroll_per_hr=0.5, item_per_hr=0.9, growth=0.032),
 stage_k=0.03, crit_dmg=1.5, energy=dict(max=100, per_hit=11, per_hurt=6), battle_time=90)
balance["prestige"].pop("points"); balance["prestige"]["points_base"] = 10
dump("balance.json", dict(balance=balance, elements=elements, faction_bonus=fac_bonus, synergies=synergies, mixed=mixed, formations=formations, perks=perks,
     factions=[{k: v for k, v in f.items()} for f in FACTIONS]))

# ------------------------------------------------------------ summon pools
def pool(id, kind, name, desc, cur, c1, c10, odds, ten_min, pity, mode="normal"):
    return dict(id=id, kind=kind, name=name, desc=desc, cur=cur, cost1=c1, cost10=c10, odds=odds, ten_min=ten_min, pity=pity, mode=mode)
pools = [
 pool("h_std","hero","Standard Summon","Everyday heroes. 10-pull guarantees Rare or better.","scroll_std",1,10,[38,32,20,7.5,2.0,0.45,0.05],2,[dict(r=3,n=40)]),
 pool("h_adv","hero","Advanced Summon","Better odds. 10-pull guarantees Epic or better.","scroll_adv",1,10,[0,25,45,22,6.5,1.3,0.2],3,[dict(r=4,n=40)]),
 pool("h_fac","hero","Faction Summon","Choose a faction. Only that faction's heroes appear.","sigil",1,10,[20,30,27,15,6,1.7,0.3],2,[dict(r=4,n=50)],"faction"),
 pool("h_prem","hero","Premium Summon","The finest odds. Uses Aether Gems.","gems",300,2700,[0,5,35,38,17,4.2,0.8],3,[dict(r=4,n=20),dict(r=5,n=80)]),
 pool("h_lim","hero","Limited-Time Summon","Weekly featured hero. 50% of Legendary+ results are the featured hero.","gems",300,2700,[0,25.5,35,28,8,3,0.5],3,[dict(r=4,n=15),dict(feat=1,n=60)],"limited"),
 pool("e_std","equip","Standard Forge","Common gear from the forge.","tok_equip",1,10,[40,33,18,7,1.6,0.35,0.05],2,[dict(r=3,n=30)]),
 pool("e_adv","equip","Advanced Forge","Better gear. 10-pull guarantees Epic.","tok_equip_adv",1,10,[0,25,45,22,6.5,1.3,0.2],3,[dict(r=4,n=40)]),
 pool("e_leg","equip","Legendary Forge","Costs Aether Gems. 10-pull guarantees Legendary.","gems",200,1800,[0,0,20,45,26,7,2],4,[dict(r=5,n=30)]),
 pool("e_fac","equip","Faction Forge","Choose a faction. Gear tied to that faction.","sigil",1,10,[0,25,45,22,6.5,1.3,0.2],3,[dict(r=4,n=40)],"faction")]
dump("pools.json", pools)

# ------------------------------------------------------------ modes
tower_mods = [dict(id="none",name="No Restriction",desc="Standard rules."),
 dict(id="noheal",name="Withered Ground",desc="All healing is disabled."),dict(id="haste",name="Frenzy",desc="Enemies act 30% faster."),
 dict(id="shielded",name="Warded Foes",desc="Enemies begin with strong shields."),dict(id="armored",name="Iron Hide",desc="Enemies have +40% DEF."),
 dict(id="slow",name="Heavy Air",desc="Your heroes have -20% SPD."),dict(id="poison",name="Toxic Mist",desc="Your heroes lose 1.5% HP per second."),
 dict(id="nocast",name="Silence Field",desc="Your active abilities are disabled; ultimates still work."),
 dict(id="glass",name="Glass Cannons",desc="All damage dealt by both sides +50%.")]
trials = []
for f in FACTIONS:
    for lv in range(1, 11):
        trials.append(dict(id=f"ft_{f['id']}_{lv}", faction=f["id"], lv=lv, name=f"{f['short']} Trial {lv}",
            need=3 if lv < 6 else 4, rewards=dict(ess=3 + lv * 2, gold=1500 * lv, stones=lv // 2)))
dungeons = [dict(id="forge_embers",name="Forge of Embers",desc="Enhancement ore and gold.",levels=30,reward="ore"),
 dict(id="vault_relics",name="Vault of Relics",desc="Rare equipment drops.",levels=30,reward="equip"),
 dict(id="armory_ages",name="Armory of Ages",desc="High-tier gear and equipment tokens.",levels=30,reward="mixed")]
daily_tasks = [dict(id="d_win",desc="Win 5 campaign battles",stat="battles_won",n=5,reward=dict(gold=20000,exp=8000)),
 dict(id="d_win2",desc="Win 10 battles of any kind",stat="battles_won",n=10,reward=dict(gems=60)),
 dict(id="d_lvl",desc="Level up heroes 5 times",stat="level_ups",n=5,reward=dict(exp=15000,gold=15000)),
 dict(id="d_sum",desc="Perform 3 hero summons",stat="hero_pulls",n=3,reward=dict(scroll_std=2)),
 dict(id="d_eq",desc="Perform 3 equipment pulls",stat="equip_pulls",n=3,reward=dict(tok_equip=3)),
 dict(id="d_tower",desc="Win 3 Tower floors",stat="tower_wins",n=3,reward=dict(gems=50,stones=3)),
 dict(id="d_boss",desc="Fight 2 Boss Hunts",stat="boss_fights",n=2,reward=dict(sigil=1,ore=40)),
 dict(id="d_dung",desc="Clear 2 Equipment Dungeon levels",stat="dungeon_wins",n=2,reward=dict(ore=80,tok_equip_adv=1)),
 dict(id="d_idle",desc="Collect idle rewards 2 times",stat="idle_collects",n=2,reward=dict(gold=30000,gems=30)),
 dict(id="d_enh",desc="Enhance equipment 3 times",stat="enhances",n=3,reward=dict(ore=60,gold=20000)),
 dict(id="d_arena",desc="Defeat 20 Arena enemies",stat="arena_kills",n=20,reward=dict(gems=50,exp=10000)),
 dict(id="d_trial",desc="Win 2 Faction Trials",stat="trial_wins",n=2,reward=dict(ess=15,gold=20000))]
login_rewards = [dict(gold=20000),dict(scroll_std=2),dict(exp=30000),dict(gems=100),dict(tok_equip=5),dict(stones=10),dict(scroll_adv=1,gems=150)]
ach = []
def A_(id, name, stat, tiers, reward):
    for i, t in enumerate(tiers):
        ach.append(dict(id=f"{id}_{i+1}", name=f"{name} {['I','II','III','IV','V'][i]}", desc=f"{name}: reach {t:,}", stat=stat, n=t, reward={k: v * (2 ** i) for k, v in reward.items()}))
A_("win","Veteran of Battles","battles_won",[10,100,500,2000],dict(gems=40,gold=10000))
A_("stg","Campaign Pioneer","stages_cleared",[10,40,80,160],dict(gems=60,stones=3))
A_("sum","Summoner","hero_pulls",[10,50,200,600],dict(gems=50,scroll_std=3))
A_("heroes","Collector","heroes_owned",[10,30,60,100],dict(gems=80,sigil=2))
A_("eq","Armory","equip_owned",[20,60,120,200],dict(gems=50,ore=100))
A_("lvl","Mentor","level_ups",[50,300,1000,3000],dict(exp=20000,gems=30))
A_("asc","Ascension","ascensions",[1,5,20,60],dict(stones=5,gems=60))
A_("tow","Tower Climber","tower_best",[10,40,100,200],dict(gems=80,tok_equip_adv=1))
A_("aren","Arena Champion","arena_best",[10,25,50,100],dict(gems=60,ess=10))
A_("boss","Boss Hunter","boss_kills",[3,15,50,150],dict(gems=60,sigil=1))
A_("pres","Reborn","prestiges",[1,3,8,20],dict(gems=100,prestige=5))
A_("idle","Patient Hero","idle_collects",[5,30,100,300],dict(gold=30000,gems=30))
dump("modes.json", dict(tower_mods=tower_mods, trials=trials, dungeons=dungeons, daily_tasks=daily_tasks, login_rewards=login_rewards, achievements=ach,
    arena=dict(enemy_k=0.045), hunts=[b["id"] for b in bosses if b["hunt"]]))
print("heroes", len(heroes), "enemies", len(enemies), "bosses", len(bosses), "weapons", nweap_ct, "armor/acc", narm_ct, "stages", len(stages), "ach", len(ach), "trials", len(trials))
