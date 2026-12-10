"""Authored roster tables, built from the lore bible in tools/lore.py.
Hero row: name|title|class|element|rarity|weapon|art phrase
"""
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
import lore

FACTIONS = []
for k in lore.KINGDOMS + [lore.PANTHEON]:
    FACTIONS.append(dict(id=k["id"], name=k["name"], short=k["short"], color=k["color"], color2=k["color2"], blurb=k["blurb"],
                         strength=k["strength"], weakness=k["weakness"], places=k["places"], adj=k["adj"]))

# class code -> (id, name)
CLASSES = dict(WAR="warrior", GUA="guardian", ASN="assassin", RNG="ranger", MAG="mage", CLR="cleric", SUM="summoner", CTL="controller")

HEROES = {k["id"]: k["heroes"] for k in lore.KINGDOMS + [lore.PANTHEON]}

REGIONS = []
for i, k in enumerate(lore.KINGDOMS):
    boss = [r.split("|")[0] for r in lore.BOSSES.split("\n") if r.split("|")[4] == str(i)][0]
    REGIONS.append(dict(id=k["id"], name=k["region"], sky=k["sky"], ground=k["ground"], accent=k["accent"], faction=k["id"], lore=k["region_lore"], boss=boss,
                        gem=k["gem"], gem_lore=k["gem_lore"], gem_bonus=k["gem_bonus"], kingdom=k["name"]))

import outer
ENEMIES = lore.ENEMIES + "\n" + outer.ENEMIES
BOSSES = lore.BOSSES + "\n" + outer.BOSSES
KINGDOMS_N = len(lore.KINGDOMS)
for _r in outer.REALMS:
    REGIONS.append(dict(id=_r["id"], name=_r["name"], sky=_r["sky"], ground=_r["ground"], accent=_r["accent"], faction=_r["faction"], lore=_r["lore"], boss=_r["boss"], gem="", gem_lore="", gem_bonus={}, kingdom=_r["name"]))
