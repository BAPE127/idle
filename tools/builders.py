"""Ability + mechanic catalogue. Produces data-driven effect lists the C++ engine interprets."""
ELEM_ADJ = dict(fire="Ember", water="Tidal", nature="Verdant", storm="Thunder", light="Radiant", dark="Umbral")
ELEM_STATUS = dict(fire="burn", water="slow", nature="poison", storm="stun", light="cleanse", dark="bleed")

def fx(t, tg, **k):
    d = dict(t=t, tg=tg); d.update(k); return d

def elem_dot(el, tg, p, d=4):
    s = ELEM_STATUS[el]
    if s in ("burn", "poison", "bleed"):
        return fx("status", tg, st=s, d=d, m=round(0.28 * p, 3))
    if s == "slow":
        return fx("debuff", tg, stat="spd", v=0.25, d=d)
    if s == "stun":
        return fx("status", tg, st="stun", d=1.0, pr=0.35)
    return None

# ---------------- ACTIVES: class -> {kind: (name, cd, builder(p, el))}
def A(*effects): return [e for e in effects if e]

ACTIVES = {
"WAR": {
 "charge":    ("Charge",       6.0, lambda p,e: A(fx("dmg","E1",m=2.4*p,dash=1), fx("status","E1",st="stun",d=1.0,pr=0.4))),
 "cleave":    ("Cleaving Arc", 6.0, lambda p,e: A(fx("dmg","Ef",m=1.7*p))),
 "whirl":     ("Whirlwind",    7.0, lambda p,e: A(fx("dmg","Ea",m=1.2*p), elem_dot(e,"Ea",p,3))),
 "rend":      ("Rending Blow", 6.0, lambda p,e: A(fx("dmg","E1",m=1.6*p,dash=1), fx("status","E1",st="bleed",d=5,m=0.35*p))),
 "warcry":    ("War Cry",      8.0, lambda p,e: A(fx("buff","Aa",stat="atk",v=0.25,d=6), fx("dmg","E1",m=1.2*p))),
 "slam":      ("Earthsplitter",7.0, lambda p,e: A(fx("dmg","Ef",m=1.5*p,dash=1), fx("status","Ef",st="stun",d=1.2,pr=0.5))),
 "storm":     ("Blade Storm",  7.0, lambda p,e: A(fx("dmg","Er",m=0.8*p,n=4))),
 "execution": ("Executioner's Cut",8.0, lambda p,e: A(fx("dmg","El",m=2.2*p,ex=0.8,dash=1))),
},
"GUA": {
 "taunt":     ("Provoking Bash",6.0, lambda p,e: A(fx("status","S",st="taunt",d=4), fx("shield","S",m=2.0*p), fx("dmg","E1",m=1.0*p))),
 "wall":      ("Shield Wall",  8.0, lambda p,e: A(fx("shield","Aa",m=1.1*p))),
 "fortify":   ("Fortify",      8.0, lambda p,e: A(fx("buff","Aa",stat="def",v=0.35,d=6), fx("shield","S",m=1.0*p))),
 "bulwark":   ("Bulwark Pulse",8.0, lambda p,e: A(fx("heal","Aa",mh=0.10*p), fx("shield","S",m=1.0*p))),
 "quake":     ("Tremor",       7.0, lambda p,e: A(fx("dmg","Ea",m=0.9*p), fx("debuff","Ea",stat="spd",v=0.2,d=4))),
 "sentinel":  ("Sentinel's Guard",7.0, lambda p,e: A(fx("shield","Al",m=2.2*p), fx("buff","Al",stat="def",v=0.3,d=5))),
 "ram":       ("Battering Ram",6.0, lambda p,e: A(fx("dmg","E1",m=1.8*p,dash=1), fx("debuff","E1",stat="atk",v=0.25,d=5), fx("shield","S",m=0.8*p))),
 "oath":      ("Oath of Iron", 8.0, lambda p,e: A(fx("status","S",st="taunt",d=3), fx("buff","S",stat="def",v=0.5,d=5), fx("heal","S",mh=0.12*p))),
},
"ASN": {
 "shadow":    ("Shadowstep",   6.0, lambda p,e: A(fx("dmg","Eb",m=2.8*p,dash=1))),
 "poison":    ("Venom Edge",   6.0, lambda p,e: A(fx("dmg","E1",m=1.4*p,dash=1), fx("status","E1",st="poison",d=6,m=0.4*p))),
 "flurry":    ("Flurry",       7.0, lambda p,e: A(fx("dmg","Eb",m=0.75*p,n=4,dash=1), fx("status","Eb",st="bleed",d=4,m=0.25*p))),
 "vanish":    ("Vanish",       8.0, lambda p,e: A(fx("buff","S",stat="dodge",v=0.6,d=3), fx("buff","S",stat="atk",v=0.4,d=4), fx("energy","S",v=20))),
 "mark":      ("Death Mark",   8.0, lambda p,e: A(fx("dmg","El",m=2.4*p,ex=0.7,dash=1))),
 "assassinate":("Assassinate", 8.0, lambda p,e: A(fx("dmg","Eh",m=3.0*p,pen=0.3,dash=1))),
 "silence":   ("Silencing Stab",7.0, lambda p,e: A(fx("dmg","Eh",m=1.6*p,dash=1), fx("status","Eh",st="silence",d=3))),
 "ambush":    ("Ambush",       6.0, lambda p,e: A(fx("dmg","Eb",m=2.0*p,cr=1,dash=1), elem_dot(e,"Eb",p,4))),
},
"RNG": {
 "volley":    ("Volley",       6.0, lambda p,e: A(fx("dmg","Er",m=1.0*p,n=3))),
 "pierce":    ("Piercing Shot",6.0, lambda p,e: A(fx("dmg","Ef",m=1.8*p,pen=0.3))),
 "snare":     ("Snare Shot",   6.0, lambda p,e: A(fx("dmg","E1",m=1.5*p), fx("debuff","E1",stat="spd",v=0.4,d=4))),
 "explosive": ("Explosive Shot",7.0, lambda p,e: A(fx("dmg","Ea",m=1.0*p), elem_dot(e,"Ea",p,3))),
 "headshot":  ("Headshot",     7.0, lambda p,e: A(fx("dmg","El",m=2.6*p,cr=1))),
 "rain":      ("Rain of Arrows",8.0, lambda p,e: A(fx("dmg","Ea",m=1.15*p), fx("debuff","Ea",stat="def",v=0.15,d=4))),
 "triple":    ("Triple Tap",   6.0, lambda p,e: A(fx("dmg","E1",m=0.9*p,n=3))),
 "suppress":  ("Suppressing Fire",7.0, lambda p,e: A(fx("dmg","Eh",m=1.8*p), fx("debuff","Eh",stat="atk",v=0.3,d=5))),
},
"MAG": {
 "fireball":  ("Bolt Burst",   7.0, lambda p,e: A(fx("dmg","Ea",m=1.35*p), elem_dot(e,"Ea",p,4))),
 "chain":     ("Arc Chain",    6.0, lambda p,e: A(fx("dmg","Er",m=0.9*p,n=5))),
 "nova":      ("Frost Nova",   8.0, lambda p,e: A(fx("dmg","Ea",m=1.1*p), fx("status","Ea",st="freeze",d=1.2,pr=0.4))),
 "missiles":  ("Arcane Missiles",6.0, lambda p,e: A(fx("dmg","Er",m=0.6*p,n=6))),
 "meteor":    ("Falling Star", 8.0, lambda p,e: A(fx("dmg","Ef",m=2.4*p), elem_dot(e,"Ef",p,4))),
 "drain":     ("Siphon Bolt",  6.0, lambda p,e: A(fx("dmg","El",m=2.0*p,ls=0.5))),
 "surge":     ("Mana Surge",   9.0, lambda p,e: A(fx("energy","Aa",v=25), fx("dmg","Ea",m=0.8*p))),
 "hex":       ("Withering Hex",7.0, lambda p,e: A(fx("dmg","Ea",m=0.9*p), fx("debuff","Ea",stat="def",v=0.2,d=5))),
},
"CLR": {
 "heal":      ("Mending Light",5.0, lambda p,e: A(fx("heal","Al",m=2.6*p))),
 "healall":   ("Healing Wave", 7.0, lambda p,e: A(fx("heal","Aa",m=1.4*p))),
 "regen":     ("Verdant Blessing",8.0, lambda p,e: A(fx("status","Aa",st="regen",d=6,m=0.35*p))),
 "cleanse":   ("Purify",       7.0, lambda p,e: A(fx("cleanse","Aa"), fx("heal","Aa",m=0.9*p))),
 "ward":      ("Warding Prayer",8.0, lambda p,e: A(fx("shield","Aa",m=1.0*p))),
 "revive":    ("Second Breath",10.0, lambda p,e: A(fx("revive","Aa",mh=0.35), fx("heal","Al",m=2.0*p))),
 "smite":     ("Smite",        6.0, lambda p,e: A(fx("dmg","E1",m=1.8*p), fx("heal","Al",m=1.5*p))),
 "bless":     ("Benediction",  8.0, lambda p,e: A(fx("buff","Aa",stat="atk",v=0.2,d=6), fx("heal","Aa",m=0.8*p))),
},
"SUM": {
 "minions":   ("Raise Minions",8.0, lambda p,e: A(fx("summon","S",n=2,sm="skeleton",hp=0.45,at=0.5,d=14))),
 "guardian":  ("Conjure Guardian",9.0, lambda p,e: A(fx("summon","S",n=1,sm="golem",hp=1.3,at=0.4,d=14,mech="provoke"))),
 "totem":     ("Spirit Totem", 9.0, lambda p,e: A(fx("summon","S",n=1,sm="totem",hp=0.9,at=0.3,d=14,mech="aura_atk"))),
 "swarm":     ("Spirit Swarm", 7.0, lambda p,e: A(fx("summon","S",n=3,sm="spirit",hp=0.25,at=0.45,d=10))),
 "beast":     ("Call the Beast",8.0, lambda p,e: A(fx("summon","S",n=1,sm="beast",hp=0.8,at=1.1,d=14))),
 "drones":    ("Deploy Drones",8.0, lambda p,e: A(fx("summon","S",n=2,sm="drone",hp=0.4,at=0.55,d=14,ranged=1))),
 "blast":     ("Soul Blast",   7.0, lambda p,e: A(fx("dmg","Ea",m=0.9*p), fx("summon","S",n=1,sm="spirit",hp=0.4,at=0.6,d=12))),
 "mender":    ("Spirit Mender",9.0, lambda p,e: A(fx("summon","S",n=1,sm="totem",hp=0.9,at=0.3,d=14,mech="aura_heal"), fx("heal","Aa",m=0.6*p))),
},
"CTL": {
 "stunbolt":  ("Stunning Bolt",6.0, lambda p,e: A(fx("dmg","E1",m=1.2*p), fx("status","E1",st="stun",d=1.5))),
 "silence":   ("Hush",         8.0, lambda p,e: A(fx("status","Ea",st="silence",d=3), fx("dmg","Ea",m=0.6*p))),
 "slowfield": ("Slowing Field",8.0, lambda p,e: A(fx("debuff","Ea",stat="spd",v=0.35,d=5), fx("dmg","Ea",m=0.5*p))),
 "defbreak":  ("Armor Rend",   7.0, lambda p,e: A(fx("debuff","Ea",stat="def",v=0.3,d=6), fx("dmg","E1",m=1.0*p))),
 "curse":     ("Feeble Curse", 7.0, lambda p,e: A(fx("debuff","Ea",stat="atk",v=0.3,d=6), fx("dmg","Ea",m=0.5*p))),
 "freeze":    ("Deep Freeze",  8.0, lambda p,e: A(fx("status","Eh",st="freeze",d=2.5), fx("dmg","Eh",m=1.5*p))),
 "drain":     ("Energy Leech", 8.0, lambda p,e: A(fx("energy","Ea",v=-30), fx("dmg","Ea",m=0.7*p))),
 "taint":     ("Taint",        7.0, lambda p,e: A(fx("debuff","Ea",stat="def",v=0.15,d=8), fx("dmg","Er",m=0.8*p,n=2), elem_dot(e,"Ea",p,5))),
},
}

ULTS = {
"WAR": {
 "onslaught": ("Onslaught",     lambda p,e: A(fx("dmg","Ea",m=3.2*p,dash=1), fx("buff","S",stat="atk",v=0.3,d=6))),
 "titan":     ("Titan Strike",  lambda p,e: A(fx("dmg","E1",m=6.5*p,ex=0.5,dash=1))),
 "tempest":   ("Blade Tempest", lambda p,e: A(fx("dmg","Ea",m=1.2*p,n=3))),
 "warlord":   ("Warlord's Decree",lambda p,e: A(fx("buff","Aa",stat="atk",v=0.4,d=8), fx("dmg","Ea",m=2.2*p,ls=0.3))),
 "berserk":   ("Berserker Rage",lambda p,e: A(fx("buff","S",stat="atk",v=0.8,d=8), fx("buff","S",stat="spd",v=0.4,d=8), fx("dmg","Ef",m=3.0*p,dash=1))),
},
"GUA": {
 "bastion":   ("Bastion",       lambda p,e: A(fx("shield","Aa",m=3.0*p), fx("status","S",st="taunt",d=5), fx("buff","Aa",stat="def",v=0.4,d=6))),
 "avalanche": ("Avalanche",     lambda p,e: A(fx("dmg","Ea",m=2.0*p), fx("status","Ea",st="stun",d=1.5))),
 "retribution":("Retribution",  lambda p,e: A(fx("buff","S",stat="thorns",v=0.8,d=8), fx("shield","S",m=3.0*p), fx("dmg","Ef",m=2.0*p))),
 "sanctuary": ("Sanctuary",     lambda p,e: A(fx("heal","Aa",mh=0.25*p), fx("shield","Aa",m=1.5*p))),
 "colossus":  ("Colossus Stand",lambda p,e: A(fx("buff","S",stat="def",v=0.8,d=8), fx("status","S",st="taunt",d=6), fx("shield","S",m=4.0*p), fx("dmg","Ef",m=2.2*p))),
},
"ASN": {
 "deathmark": ("Execution Order",lambda p,e: A(fx("dmg","Eh",m=7.0*p,ex=1.0,dash=1))),
 "dance":     ("Shadow Dance",  lambda p,e: A(fx("dmg","Eb",m=1.1*p,n=6,dash=1))),
 "bladesend": ("Blade's End",   lambda p,e: A(fx("dmg","Ea",m=2.6*p,dash=1), fx("status","Ea",st="bleed",d=5,m=0.4*p))),
 "phantom":   ("Phantom Rush",  lambda p,e: A(fx("buff","S",stat="dodge",v=0.5,d=5), fx("dmg","El",m=5.0*p,dash=1), fx("energy","S",v=30))),
 "reaper":    ("Reaping Strike",lambda p,e: A(fx("dmg","El",m=5.5*p,ex=1.5,dash=1), fx("energy","S",v=40))),
},
"RNG": {
 "arrowstorm":("Arrow Storm",   lambda p,e: A(fx("dmg","Ea",m=1.1*p,n=3))),
 "snipe":     ("Perfect Snipe", lambda p,e: A(fx("dmg","Eh",m=7.0*p,cr=1))),
 "barrage":   ("Barrage",       lambda p,e: A(fx("dmg","Er",m=0.85*p,n=10))),
 "beam":      ("Piercing Beam", lambda p,e: A(fx("dmg","Ef",m=4.0*p,pen=0.5))),
 "huntmark":  ("Hunter's Mark", lambda p,e: A(fx("debuff","Ea",stat="def",v=0.3,d=8), fx("dmg","Ea",m=2.0*p))),
},
"MAG": {
 "cataclysm": ("Cataclysm",     lambda p,e: A(fx("dmg","Ea",m=3.4*p), elem_dot(e,"Ea",p*1.5,5))),
 "supernova": ("Supernova",     lambda p,e: A(fx("dmg","Ea",m=4.0*p), fx("status","Ea",st="silence",d=3))),
 "blizzard":  ("Blizzard",      lambda p,e: A(fx("dmg","Ea",m=2.6*p), fx("status","Ea",st="freeze",d=2.0), fx("debuff","Ea",stat="spd",v=0.3,d=5))),
 "barrage":   ("Arcane Barrage",lambda p,e: A(fx("dmg","Er",m=0.7*p,n=12))),
 "rift":      ("Void Rift",     lambda p,e: A(fx("dmg","Ea",m=2.8*p,ls=0.2), fx("debuff","Ea",stat="def",v=0.3,d=6))),
},
"CLR": {
 "grace":     ("Divine Grace",  lambda p,e: A(fx("heal","Aa",m=3.5*p), fx("cleanse","Aa"), fx("shield","Aa",m=1.0*p))),
 "resurrect": ("Resurrection",  lambda p,e: A(fx("revive","Aa",mh=0.6), fx("heal","Aa",m=2.0*p))),
 "wave":      ("Radiant Wave",  lambda p,e: A(fx("heal","Aa",m=2.5*p), fx("buff","Aa",stat="atk",v=0.3,d=6), fx("dmg","Ea",m=1.5*p))),
 "bloom":     ("Lifebloom",     lambda p,e: A(fx("status","Aa",st="regen",d=8,m=0.5*p), fx("shield","Aa",m=1.5*p))),
 "sacred":    ("Sacred Ward",   lambda p,e: A(fx("shield","Aa",m=3.0*p), fx("buff","Aa",stat="def",v=0.3,d=6))),
},
"SUM": {
 "horde":     ("Summon Horde",  lambda p,e: A(fx("summon","S",n=4,sm="skeleton",hp=0.5,at=0.6,d=16), fx("buff","Aa",stat="atk",v=0.15,d=8))),
 "titan":     ("Titan Summoning",lambda p,e: A(fx("summon","S",n=1,sm="golem",hp=3.0,at=1.5,d=18,mech="provoke"))),
 "legion":    ("Spirit Legion", lambda p,e: A(fx("summon","S",n=4,sm="spirit",hp=0.35,at=0.7,d=14), fx("dmg","Ea",m=1.5*p))),
 "wyrm":      ("Wyrm Calling",  lambda p,e: A(fx("summon","S",n=1,sm="beast",hp=2.0,at=2.0,d=18), fx("dmg","Ea",m=1.8*p))),
 "mecha":     ("Mecha Deployment",lambda p,e: A(fx("summon","S",n=3,sm="drone",hp=0.6,at=0.9,d=16,ranged=1), fx("shield","Aa",m=1.0*p))),
},
"CTL": {
 "timestop":  ("Time Stop",     lambda p,e: A(fx("status","Ea",st="stun",d=2.5), fx("dmg","Ea",m=1.8*p))),
 "masscurse": ("Mass Curse",    lambda p,e: A(fx("debuff","Ea",stat="atk",v=0.35,d=8), fx("debuff","Ea",stat="def",v=0.3,d=8), fx("status","Ea",st="silence",d=3))),
 "gravity":   ("Gravity Well",  lambda p,e: A(fx("dmg","Ea",m=2.0*p), fx("debuff","Ea",stat="spd",v=0.4,d=6), fx("status","Ea",st="stun",d=1.5))),
 "mindbreak": ("Mind Break",    lambda p,e: A(fx("status","Eh",st="stun",d=4), fx("dmg","Eh",m=4.0*p), fx("energy","Ea",v=-50))),
 "dominate":  ("Domination",    lambda p,e: A(fx("debuff","Ea",stat="atk",v=0.25,d=8), fx("buff","Aa",stat="atk",v=0.3,d=8), fx("dmg","Ea",m=1.8*p))),
},
}

# ---------------- MECHANICS (engine implements every key) -------------
# key: (display, description with {v}, base value)
MECH = {
 "crit_chain":("Chain Crit","Critical hits have a {v}% chance to trigger an immediate extra attack.",30),
 "lifesteal":("Bloodthirst","Heals for {v}% of damage dealt.",18),
 "burn_touch":("Searing Touch","Attacks ignite targets, burning for {v}% ATK per second.",20),
 "poison_touch":("Venomous Touch","Attacks poison targets for {v}% ATK per second.",20),
 "bleed_touch":("Serrated Edge","Attacks cause bleeding for {v}% ATK per second.",22),
 "stun_touch":("Concussive Strikes","Attacks have a {v}% chance to stun for 1s.",18),
 "slow_touch":("Chilling Strikes","Attacks slow targets' speed by {v}%.",25),
 "execute":("Finisher","Deals +{v}% damage to enemies below 35% HP.",60),
 "pierce":("Armor Piercer","Attacks ignore {v}% of target DEF.",35),
 "cleave":("Cleaving Strikes","Attacks also hit an adjacent enemy for {v}% damage.",55),
 "multishot":("Multishot","Attacks also strike two more enemies for {v}% damage.",40),
 "double_strike":("Double Strike","{v}% chance to attack twice.",25),
 "energy_siphon":("Energy Siphon","Attacks steal {v} energy from the target.",6),
 "mark_prey":("Prey Mark","Marks its first target; marked enemies take +{v}% damage from everyone.",20),
 "bloodlust":("Bloodlust","Each kill grants +{v}% ATK for the battle.",12),
 "berserk":("Berserker","Gains up to +{v}% ATK as HP drops.",80),
 "focus_fire":("Focus Fire","Consecutive hits on one target stack +{v}% damage (max 8).",6),
 "sniper":("Sniper's Eye","+{v}% damage against back-line enemies.",45),
 "shield_break":("Shield Breaker","+{v}% damage to shielded enemies and breaks 30% of the shield.",60),
 "siege":("Giant Slayer","+{v}% damage against elites and bosses.",40),
 "chain_arc":("Chain Arc","Attacks arc to another enemy for {v}% damage.",60),
 "splash":("Splash Damage","Attacks deal {v}% damage to all other enemies.",30),
 "silence_touch":("Hush Strikes","Attacks have a {v}% chance to silence for 2s.",18),
 "thunder_stun":("Thunderclap","Every 4th attack stuns the target for {v} tenths of a second.",12),
 "thorns":("Thorned Hide","Reflects {v}% of damage taken.",25),
 "counter":("Riposte","{v}% chance to counter-attack when hit.",30),
 "dodge":("Evasion","{v}% chance to dodge attacks.",20),
 "damage_reduction":("Stoneskin","Takes {v}% less damage.",15),
 "revive_once":("Undying","Revives once per battle with {v}% HP.",35),
 "start_shield":("Opening Ward","Starts battle with a shield of {v}% max HP.",25),
 "regen":("Regeneration","Recovers {v}% of max HP every second (x0.1).",15),
 "provoke":("Provoke","{v}% chance to taunt enemies for 2s when hit.",20),
 "frost_armor":("Frost Armor","Attackers are slowed by {v}%.",25),
 "overheal_shield":("Overflow Ward","Healing beyond max HP becomes a shield ({v}% efficiency).",60),
 "aura_atk":("Rallying Aura","Allies gain +{v}% ATK.",10),
 "aura_def":("Warding Aura","Allies gain +{v}% DEF.",12),
 "aura_spd":("Swift Aura","Allies gain +{v}% SPD.",8),
 "aura_heal":("Healing Aura","Every 3s heals the most wounded ally for {v}% of ATK.",90),
 "energy_aura":("Energy Aura","Allies gain {v} energy per 10 seconds.",8),
 "vengeance":("Vengeance","When an ally falls, gains +{v}% ATK.",20),
 "soul_harvest":("Soul Harvest","Killing an enemy restores {v}% max HP and 15 energy.",8),
 "crit_heal":("Radiant Crits","Critical hits heal the weakest ally for {v}% of ATK.",50),
 "time_warp":("Time Warp","{v}% chance to reset active ability cooldown after casting.",25),
 "echo_cast":("Echo Cast","Active abilities echo for {v}% power.",40),
 "ult_surge":("Ultimate Surge","Energy gain increased by {v}%.",35),
 "assassin_opening":("Opening Gambit","The first attack deals +{v}% damage.",150),
 "summon_death":("Spirit Release","On death, releases a spirit with {v}% of its stats.",45),
 "elem_mastery":("Elemental Mastery","+{v}% damage when attacking with elemental advantage.",35),
 "dot_amp":("Wasting Touch","Damage-over-time effects deal +{v}% damage.",50),
}
POOLS = {
 "WAR":"crit_chain lifesteal execute cleave double_strike bloodlust berserk stun_touch bleed_touch siege counter vengeance aura_atk soul_harvest pierce".split(),
 "GUA":"thorns counter damage_reduction revive_once start_shield regen provoke frost_armor aura_def overheal_shield dodge stun_touch vengeance slow_touch cleave".split(),
 "ASN":"assassin_opening crit_chain execute bleed_touch poison_touch dodge double_strike mark_prey silence_touch sniper soul_harvest lifesteal energy_siphon pierce berserk".split(),
 "RNG":"multishot sniper pierce crit_chain focus_fire slow_touch burn_touch poison_touch double_strike mark_prey dodge chain_arc siege energy_siphon execute".split(),
 "MAG":"splash chain_arc burn_touch elem_mastery ult_surge echo_cast time_warp slow_touch silence_touch energy_siphon dot_amp shield_break lifesteal thunder_stun focus_fire".split(),
 "CLR":"aura_heal overheal_shield regen crit_heal energy_aura aura_def aura_atk start_shield time_warp echo_cast damage_reduction revive_once thorns ult_surge soul_harvest".split(),
 "SUM":"summon_death aura_atk aura_spd energy_aura ult_surge echo_cast time_warp regen start_shield vengeance aura_def soul_harvest dot_amp provoke mark_prey".split(),
 "CTL":"silence_touch slow_touch stun_touch thunder_stun mark_prey energy_siphon dot_amp shield_break frost_armor poison_touch elem_mastery aura_spd time_warp focus_fire echo_cast".split(),
}
for k,v in POOLS.items():
    for m in v: assert m in MECH, m

# class stat templates (base at rarity 1.0): hp, atk, def, spd ; crit
CLS_STATS = dict(WAR=(1000,100,50,100),GUA=(1500,70,90,92),ASN=(800,130,35,125),RNG=(850,115,40,110),
                 MAG=(800,125,35,100),CLR=(1000,80,55,105),SUM=(900,90,45,100),CTL=(900,95,45,110))
RAR_MULT = [1.0,1.2,1.5,1.9,2.5,3.3,4.4]
RAR_NAMES = ["Common","Uncommon","Rare","Epic","Legendary","Mythic","Ascended"]
POWER_BY_RARITY = [1.0,1.05,1.12,1.22,1.35,1.5,1.7]   # ability potency: low rarity stays viable

TGT = dict(E1="the front enemy",Eb="a back-line enemy",Ea="all enemies",Ef="the front line",Er="random enemies",
           El="the weakest enemy",Eh="the strongest enemy",S="itself",Aa="all allies",Al="the most wounded ally",
           Ar="a random ally",Ah="the strongest ally")
def describe(effs):
    out = []
    for e in effs:
        t, tg = e["t"], TGT.get(e["tg"], e["tg"])
        if t == "dmg":
            s = f"Deals {round(e['m']*100)}% ATK damage" + (f" x{e['n']}" if e.get("n",1) > 1 else "") + f" to {tg}"
            if e.get("ex"): s += f" (+{round(e['ex']*100)}% vs low HP)"
            if e.get("pen"): s += f", ignoring {round(e['pen']*100)}% DEF"
            if e.get("ls"): s += f", healing {round(e['ls']*100)}% of damage"
            if e.get("cr"): s += ", always critical"
        elif t == "heal":
            s = f"Heals {tg} for " + (f"{round(e['mh']*100)}% max HP" if "mh" in e else f"{round(e['m']*100)}% ATK")
        elif t == "shield": s = f"Shields {tg} for {round(e['m']*100)}% ATK"
        elif t == "buff": s = f"Raises {e['stat'].upper()} of {tg} by {round(e['v']*100)}% for {e['d']}s"
        elif t == "debuff": s = f"Lowers {e['stat'].upper()} of {tg} by {round(e['v']*100)}% for {e['d']}s"
        elif t == "status":
            st = e["st"]
            if st in ("burn","poison","bleed"): s = f"Inflicts {st} on {tg} ({round(e['m']*100)}% ATK/s for {e['d']}s)"
            elif st == "regen": s = f"Regenerates {tg} ({round(e['m']*100)}% ATK/s for {e['d']}s)"
            else: s = f"{st.capitalize()}s {tg} for {e['d']}s" + (f" ({round(e['pr']*100)}% chance)" if e.get("pr") else "")
        elif t == "cleanse": s = f"Cleanses debuffs from {tg}"
        elif t == "energy": s = f"{'Grants' if e['v']>0 else 'Drains'} {abs(e['v'])} energy {'to' if e['v']>0 else 'from'} {tg}"
        elif t == "summon": s = f"Summons {e['n']} {e['sm']}(s) for {e['d']}s"
        elif t == "revive": s = f"Revives a fallen ally at {round(e['mh']*100)}% HP"
        else: s = t
        out.append(s)
    return ". ".join(out) + "."
