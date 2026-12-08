"""Authored roster tables: factions, heroes, enemies, bosses, regions.
Hero row: name|title|class|element|rarity|weapon
"""
FACTIONS = [
 dict(id="solara", name="Kingdom of Solara", short="Solara", color=[240,200,80], color2=[70,110,200],
  blurb="Gilded crowns, oath-bound knights and sunlit citadels. Solara holds the old line against the dark.",
  strength="Durable and disciplined; bonuses reward sturdy, balanced lines.",
  weakness="Slow to act; relies on armor rather than tempo.",
  places=["the Sunspire Barracks","Highmarch Keep","the Gilded Wall","Dawnport","the Cathedral of Embers","Lionsgate","the Harvest Coast","the Marble Vale"]),
 dict(id="umbral", name="Umbral Covenant", short="Umbral", color=[150,70,200], color2=[40,20,60],
  blurb="Necromancers, pact-demons and gravebound zealots who trade mortality for power.",
  strength="Brutal offense and life-draining sustain.",
  weakness="Fragile; low defense across the roster.",
  places=["the Hollow Crypts","Gravemoor","the Candlelit Catacombs","Blackspire","the Ossuary Deep","the Ashen Chantry","Pale Harbor","the Sunken Mausoleum"]),
 dict(id="sylvan", name="Sylvan Court", short="Sylvan", color=[90,200,100], color2=[110,70,40],
  blurb="Elves, nature spirits and beastfolk bound to the living pulse of the Whispering Forest.",
  strength="Fast, healing and poison-laced tactics.",
  weakness="Light armor; weak to burning.",
  places=["the Whispering Glade","Rootholm","the Moonlit Canopy","Thornwatch","the Mossy Barrows","Everbloom Hollow","the Antler Throne","the Mistwood"]),
 dict(id="iron", name="Iron Dominion", short="Iron", color=[210,140,60], color2=[90,110,130],
  blurb="Clockwork legions, war-golems and engineers who answer every problem with steam and steel.",
  strength="Raw defense and armor-piercing firepower.",
  weakness="Slow to heal; predictable patterns.",
  places=["Foundry Seven","the Rivet Wastes","Gearhaven","the Cog Cathedral","Smelter's Row","the Forge-Heart","Tesla Spire","the Scrapyard Sea"]),
 dict(id="celestial", name="Celestial Order", short="Celestial", color=[250,250,220], color2=[110,170,240],
  blurb="Seraphs, oracles and divine champions who descend to judge the world below.",
  strength="Healing, shields and overwhelming ultimates.",
  weakness="Low early offense; needs time to shine.",
  places=["the Choir of Dawn","Halo Spire","the Silver Stair","the Citadel of Echoes","the Wing Court","the Starlit Nave","the Radiant Gate","the Hymn Archives"]),
 dict(id="abyssal", name="Abyssal Legion", short="Abyssal", color=[40,190,190], color2=[50,20,90],
  blurb="Ancient monsters and horrors that crawled out of the space between worlds.",
  strength="Crowd control and debuffs that unravel enemy lines.",
  weakness="Erratic; hurts itself and allies.",
  places=["the Drowned Cathedral","the Maw Rift","Nhal's Trench","the Eye Archipelago","the Tidebound Gate","the Black Reef","the Deep Between","the Starless Shore"]),
]

# class code -> (id, name)
CLASSES = dict(WAR="warrior", GUA="guardian", ASN="assassin", RNG="ranger", MAG="mage", CLR="cleric", SUM="summoner", CTL="controller")

HEROES = {
"solara": """Tomas Wren|Gate Sentry|GUA|light|C|sword
Elsie Marrow|Village Medic|CLR|light|C|staff
Bram Ironhand|Militia Axeman|WAR|fire|C|axe
Pip Larkspur|Crown Page|RNG|storm|C|bow
Gwen Ashford|Border Scout|RNG|nature|U|crossbow
Corwin Hale|Banner Bearer|CTL|light|U|spear
Mara Thorne|Hedge Mage|MAG|fire|U|staff
Dunstan Pike|Pikeman of the Wall|GUA|water|U|spear
Lady Isolde Brandt|Shield Maiden|GUA|light|R|sword
Rowan Vale|Royal Falconer|SUM|storm|R|relic
Cassian Rhee|Court Duelist|ASN|water|R|dagger
Odalys Fenn|Court Alchemist|MAG|water|R|wand
Sir Garrick Dawnblade|Knight-Captain|WAR|fire|E|greatsword
Brother Anselm|Cathedral Healer|CLR|light|E|hammer
Lysandra Quill|Royal Strategist|CTL|water|E|wand
King Aurelian the Gilded|The Sun King|WAR|light|L|sword
Seraphine Hollow|Queen's Oracle|MAG|storm|L|staff
Valerian Ironcrest|Warden of the Last Gate|GUA|fire|M|hammer
Princess Elowen Sol|Dawn Caller|SUM|light|M|relic
Emperor Solarius Prime|The Undying Sun|WAR|light|A|greatsword""",
"umbral": """Grub Ratcatcher|Grave Digger|WAR|dark|C|hammer
Nyx Tallow|Candle Acolyte|CLR|dark|C|staff
Skritch Bonepicker|Bone Gatherer|SUM|dark|C|relic
Imp Vexley|Imp Skirmisher|ASN|fire|C|dagger
Morgrave Thel|Cultist Brute|GUA|dark|U|hammer
Hesper Crowe|Raven Witch|MAG|dark|U|wand
Vorn Ashmouth|Hellhound Handler|SUM|fire|U|relic
Sable Quint|Poison Dancer|RNG|nature|U|crossbow
Lord Malachar Dusk|Fallen Squire|WAR|dark|R|greatsword
Ysolde Nightbloom|Mourning Priestess|CLR|dark|R|wand
Kazik Hexweaver|Curse Binder|CTL|dark|R|relic
Drevan Skull|Skeleton Marksman|RNG|dark|R|bow
Vexara the Soulflayer|Soul Reaper|ASN|dark|E|dagger
Orlock Grimhallow|Crypt Warden|GUA|dark|E|hammer
Belphine Cinder|Pact Mage|MAG|fire|E|staff
Necrarch Morthul|Lich Sovereign|MAG|dark|L|staff
Duchess Azrael Vane|Blood Duchess|WAR|dark|L|sword
Zagreth the Pactbreaker|Arch-Demon|CTL|fire|M|spear
Lilithra Moonshroud|Queen of Ghosts|SUM|dark|M|relic
Thanatos Vael|The Final Harvest|ASN|dark|A|dagger""",
"sylvan": """Fern Dewdrop|Sapling Sprite|CLR|nature|C|wand
Rusk Thornback|Boar Brawler|WAR|nature|C|hammer
Pella Quickfoot|Hare Scout|RNG|nature|C|bow
Moss Gruntle|Bark Guard|GUA|nature|C|spear
Liriel Windwhisper|Wood Elf Archer|RNG|storm|U|bow
Tarn Fangbound|Wolf Rider|ASN|nature|U|dagger
Willow Brook|River Druid|MAG|water|U|staff
Barnaby Burrow|Mole Digger|SUM|nature|U|wand
Elenwe Starbough|Moonlit Priestess|CLR|light|R|staff
Grath Oakhide|Treant Sentinel|GUA|nature|R|hammer
Kaelith Briar|Vine Binder|CTL|nature|R|wand
Ravik Swiftclaw|Tiger Duelist|WAR|nature|R|axe
Sylvaine Dawnpetal|Blossom Hand|CLR|nature|E|staff
Fenrik Stormfang|Thunder Wolf|ASN|storm|E|dagger
Aeloria Thistle|Fae Illusionist|CTL|dark|E|wand
Thalassa Greenmantle|Spirit of the Deep Wood|SUM|nature|L|staff
Oberon Leafsong|Elf Prince|RNG|light|L|bow
Ysmera the Everbloom|Queen of the Court|MAG|nature|M|staff
Garr Mountainhorn|Elder Stag|GUA|nature|M|spear
Aranthil Worldroot|Heart of the World Tree|SUM|nature|A|relic""",
"iron": """Unit R-12|Scrap Walker|WAR|fire|C|hammer
Cog Tinkerling|Repair Drone|CLR|storm|C|wand
Bolt-9|Rivet Gunner|RNG|storm|C|firearm
Plate Warden|Gate Automaton|GUA|storm|C|hammer
Spark Dynamo|Arc Welder|MAG|storm|U|wand
Piston Jack|Boiler Brute|WAR|fire|U|axe
Gear Magistrate|Probability Engine|CTL|storm|U|relic
Skiff Mina|Drone Handler|SUM|storm|U|firearm
Captain Ferro Vance|Rail Marksman|RNG|storm|R|firearm
Titan Anvil|Siege Golem|GUA|fire|R|hammer
Zeta-Null|Hacker Construct|CTL|storm|R|wand
Ember Forge|Foundry Smith|WAR|fire|R|hammer
Marshal Obsidian Rho|Iron Commander|WAR|storm|E|greatsword
Aegis Prime|Barrier Core|GUA|water|E|sword
Nova Circuit|Tesla Mage|MAG|storm|E|staff
Chronos Gearmind|Clockwork Sage|CTL|storm|L|relic
Colossus Mk-VII|Walking Fortress|GUA|fire|L|hammer
Overseer Helix|Hive Mind|SUM|storm|M|relic
Lady Quicksilver|Liquid Metal Assassin|ASN|water|M|dagger
Dominus Prime-Zero|The Iron Sovereign|WAR|storm|A|greatsword""",
"celestial": """Cherub Lumi|Choir Cherub|CLR|light|C|wand
Brother Halcyon|Temple Guard|GUA|light|C|sword
Aria Dawnlight|Novice Archer|RNG|light|C|bow
Sister Cael|Battle Nun|WAR|light|C|hammer
Seraphel Lowe|Lantern Bearer|MAG|light|U|staff
Orin Gilded|Halo Knight|WAR|light|U|sword
Veya Skyhymn|Wind Singer|CTL|storm|U|wand
Tobias Lumen|Light Summoner|SUM|light|U|relic
Archangel Cassiel|Sword Angel|WAR|light|R|sword
Mirael Silverfeather|Dove Healer|CLR|light|R|staff
Zadkiel Rune|Sigil Scholar|CTL|light|R|relic
Auriel Skybow|Star Archer|RNG|light|R|bow
Lumina Brightvow|Paladin Oracle|GUA|light|E|sword
Ophaniel Wheel|Many-Eyed Watcher|MAG|light|E|relic
Raphiel Mendwing|Archangel of Mending|CLR|light|E|staff
Uriel Stormcaller|Wrathful Seraph|MAG|storm|L|staff
Imperatrix Sol|Throne Angel|GUA|light|L|hammer
Serapha Prime|Highest Seraph|CLR|light|M|staff
Judicus Verdict|Angel of Judgment|ASN|light|M|dagger
Elyon Dawnvoice|The First Light|SUM|light|A|relic""",
"abyssal": """Gnash Tidelurker|Deep Gnasher|WAR|water|C|axe
Slurp Mawling|Ooze Spawn|CLR|water|C|wand
Eye-Eye|Floating Watcher|MAG|dark|C|wand
Clack Shellback|Crab Guard|GUA|water|C|hammer
Ink Shroud|Squid Skulker|ASN|water|U|dagger
Thrall Nox|Void Thrall|WAR|dark|U|sword
Murk Hexfin|Cult Siren|CTL|water|U|wand
Spore Brood|Larva Keeper|SUM|dark|U|relic
Kraxus Tidehorn|Reef Behemoth|GUA|water|R|hammer
Syrene Gloomvoice|Drowned Songstress|MAG|water|R|staff
Voidtouched Pell|Rift Archer|RNG|dark|R|bow
Maw-of-Many|Devourer Pup|WAR|dark|R|axe
Nhalzhar|Tentacle Oracle|CTL|dark|E|staff
Brine Queen Qorra|Coral Matriarch|CLR|water|E|staff
Skrell Voidblade|Rift Stalker|ASN|dark|E|dagger
Ythgorath|Elder Spawn|SUM|dark|L|relic
Orm the Titan Hunter|Leviathan Seeker|RNG|water|L|crossbow
Cthalix Dreamrender|Dream Eater|MAG|dark|M|staff
Baroness Abyssia|Drowned Empress|WAR|water|M|spear
Azathar Hungerdark|Beyond the Stars|GUA|dark|A|hammer""",
}

REGIONS = [
 dict(id="kingdom", name="The Forgotten Kingdom", sky=[30,28,50], ground=[70,60,80], accent=[200,180,120], faction="solara",
  lore="Once the jewel of Solara, the capital fell in a single night. Its banners still hang over empty streets, and the dead keep the watch.",
  boss="boss_hollow_king"),
 dict(id="forest", name="The Whispering Forest", sky=[20,50,40], ground=[40,80,50], accent=[130,230,140], faction="sylvan",
  lore="The trees speak in your absence. The Sylvan Court has stopped answering the throne, and something old stirs beneath the roots.",
  boss="boss_wyrmwood"),
 dict(id="wastes", name="The Ashen Wastes", sky=[70,30,20], ground=[110,70,50], accent=[255,140,60], faction="umbral",
  lore="Where the Covenant's first ritual burned the land to glass. Ash falls like snow, and raiders war over the last wells.",
  boss="boss_ignaroth"),
 dict(id="iron", name="The Iron Dominion", sky=[40,45,55], ground=[80,85,95], accent=[255,170,70], faction="iron",
  lore="A continent of smokestacks and sleepless machines. The Dominion's engines have stopped taking orders from their makers.",
  boss="boss_overlord"),
 dict(id="sunken", name="The Sunken Empire", sky=[10,40,70], ground=[30,90,110], accent=[90,230,220], faction="abyssal",
  lore="Drowned in a night of tides, the old empire still holds court beneath the waves, ruled by a queen who refuses to die.",
  boss="boss_thalassara"),
 dict(id="citadel", name="The Celestial Citadel", sky=[70,90,140], ground=[190,200,220], accent=[255,250,200], faction="celestial",
  lore="The heavens' own fortress, its judges grown cold. Its choir sings a verdict no mortal can survive.",
  boss="boss_archon"),
 dict(id="abyss", name="The Abyss", sky=[15,5,30], ground=[40,20,70], accent=[190,90,255], faction="abyssal",
  lore="Below the world, the space between worlds. Geometry fails here, and something vast has noticed you.",
  boss="boss_yognul"),
 dict(id="eternity", name="The End of Eternity", sky=[25,10,45], ground=[100,60,120], accent=[255,220,255], faction="celestial",
  lore="Where every ending waits. Time folds in on itself, and the Chronarch keeps the last hour from ever arriving.",
  boss="boss_chronarch"),
]

# (id, name, role, element, region_index)
ENEMIES = """rotting_footman|Rotting Footman|WAR|dark|0
hollow_archer|Hollow Archer|RNG|dark|0
crypt_acolyte|Crypt Acolyte|CLR|dark|0
ruined_knight|Ruined Knight|GUA|dark|0
wailing_specter|Wailing Specter|MAG|dark|0
grave_rat|Grave Rat Swarm|ASN|nature|0
dire_wolf|Dire Wolf|ASN|nature|1
thornback_treant|Thornback Treant|GUA|nature|1
pixie_hexer|Pixie Hexer|CTL|nature|1
bandit_longbow|Bandit Longbow|RNG|nature|1
moss_shaman|Mossy Shaman|SUM|nature|1
fey_healer|Fey Healer|CLR|nature|1
ash_raider|Ash Raider|WAR|fire|2
cinder_slinger|Cinder Slinger|RNG|fire|2
magma_golem|Magma Golem|GUA|fire|2
sand_scorpion|Sand Scorpion|ASN|fire|2
flame_cultist|Flame Cultist|MAG|fire|2
dust_shaman|Dust Shaman|CTL|storm|2
scrap_soldier|Scrap Soldier|WAR|storm|3
turret_drone|Turret Drone|RNG|storm|3
plated_sentinel|Plated Sentinel|GUA|storm|3
arc_technician|Arc Technician|MAG|storm|3
nano_medic|Nano Medic|CLR|storm|3
hive_dispatcher|Hive Dispatcher|SUM|storm|3
drowned_marauder|Drowned Marauder|WAR|water|4
coral_guardian|Coral Guardian|GUA|water|4
siren_cantor|Siren Cantor|CTL|water|4
tidecaller|Tidecaller|MAG|water|4
anglerfish_lurker|Anglerfish Lurker|ASN|water|4
spear_fisher|Spear-Fisher|RNG|water|4
fallen_sentinel|Fallen Sentinel|GUA|light|5
halo_archer|Halo Archer|RNG|light|5
radiant_zealot|Radiant Zealot|WAR|light|5
seraph_chorister|Seraph Chorister|CLR|light|5
prism_mage|Prism Mage|MAG|light|5
judgement_eye|Judgement Eye|CTL|light|5
void_tendril|Void Tendril|ASN|dark|6
maw_brute|Maw Brute|WAR|dark|6
gaze_horror|Gaze Horror|CTL|dark|6
eldritch_seer|Eldritch Seer|MAG|dark|6
chitin_bulwark|Chitin Bulwark|GUA|dark|6
spawn_mother|Spawn Mother|SUM|dark|6
rift_sniper|Rift Sniper|RNG|dark|6
timeworn_soldier|Time-Worn Soldier|WAR|light|7
paradox_mage|Paradox Mage|MAG|storm|7
chrono_guardian|Chrono Guardian|GUA|light|7
entropy_weaver|Entropy Weaver|CTL|dark|7
final_hour_archer|Final Hour Archer|RNG|storm|7
eternal_healer|Eternal Healer|CLR|light|7
dusk_reaper|Dusk Reaper|ASN|dark|7"""

# id|name|element|role|region|blurb|phases key
BOSSES = """boss_hollow_king|Hollow King Mordrake|dark|WAR|0|Crowned in rust, he still believes the kingdom lives.|adds
boss_wyrmwood|Elder Wyrmwood|nature|GUA|1|A rotting heart of the forest that regrows what you cut.|regen
boss_ignaroth|Ignaroth the Cinder Tyrant|fire|MAG|2|A tyrant of living flame who burns the air to ash.|enrage
boss_overlord|Overlord Mk-Zero|storm|GUA|3|The Dominion's first engine, armored against everything.|armor
boss_thalassara|Queen Thalassara|water|CTL|4|The drowned queen who commands the tides.|tide
boss_archon|Archon Veridian|light|MAG|5|A fallen judge whose verdicts burn.|judge
boss_yognul|Yog-Nulthar|dark|SUM|6|The Devourer of Stars, vast beyond measure.|adds
boss_chronarch|Chronarch, Eternity Incarnate|light|CTL|7|He keeps the last hour from arriving.|time
boss_hydra|Hydra Vorathis|water|WAR|1|Cut one head and two return. Hunt boss.|regen
boss_titan|Stone Titan Gorund|nature|GUA|2|An ancient mountain that learned to walk. Hunt boss.|armor
boss_phoenix|Phoenix Emberwake|fire|MAG|3|Dies in fire, returns in fire. Hunt boss.|revive
boss_dragon|Clockwork Dragon Tickrex|storm|RNG|4|A brass wyrm that never tires. Hunt boss.|enrage
boss_lich|Lich Council Triad|dark|CTL|5|Three minds, one grave. Hunt boss.|adds
boss_mirror|The Mirror Knight|light|ASN|6|Strikes back with your own blows. Hunt boss.|reflect
boss_leviathan|Void Leviathan Nhorr|dark|GUA|7|A hunger the size of a sea. Hunt boss.|tide"""
