"""Lore bible for ETERNAL DOMINION: ten kingdoms, the Pantheon, their heroes, enemies, bosses and gems.
Single source of truth: tools/names.py re-exports it for tools/gen_content.py and tools/aigen/prompts.py reads the 'art' phrases.

Setting: In the First Age the Pantheon sang the world into being from the Worldheart, a single living jewel.
The Sundering war between the gods shattered it into ten Genesis Gems. Each landed in a mortal kingdom, which grew
strange and powerful around it. The Worldheart's absence is slowly unmaking the world; the player, a Gem-Seeker,
must win each gem from the guardian it has corrupted and carry them all back to the Pantheon.

Hero row:  Name|Title|CLS|element|Rarity(C,U,R,E,L,M,A)|weapon|art phrase (what the portrait shows)
"""

# (id, name, short, gem, gem_desc, color, color2, blurb, strength, weakness, places[8])
KINGDOMS = [
 dict(id="solhaven", name="Kingdom of Solhaven", short="Solhaven", color=[240, 200, 80], color2=[70, 110, 200], adj="Solhaven",
  gem="Sunheart Topaz", gem_bonus=dict(hp_pct=0.02),
  gem_lore="A drop of the First Dawn. Solhaven's kings bound the sun to it so night would never fall, and the kingdom has been hollowing ever since.",
  blurb="Gilded crowns, oath-bound knights and sunlit citadels. Solhaven is the oldest human realm, where the sun never quite sets.",
  strength="Durable and disciplined; bonuses reward sturdy, balanced lines.", weakness="Slow to act; relies on armor rather than tempo.",
  places=["the Sunspire Barracks", "Highmarch Keep", "the Gilded Wall", "Dawnport", "the Cathedral of Embers", "Lionsgate", "the Harvest Coast", "the Marble Vale"],
  sky=[30, 28, 50], ground=[70, 60, 80], accent=[200, 180, 120],
  region="Solhaven, the Gilded Realm", region_lore="The sun has not set over Solhaven in four hundred years. Its king sits a golden throne, smiling, and the shadows beneath his court have started to walk.",
  heroes="""Tomas Wren|Gate Sentry|GUA|light|C|sword|young human guard in plain gold-trimmed chainmail and white tabard
Elsie Marrow|Village Medic|CLR|light|C|staff|young woman healer in white and gold robes with a satchel
Bram Ironhand|Militia Axeman|WAR|fire|C|axe|burly bearded man in leather and gold shoulder plate
Pip Larkspur|Crown Page|RNG|storm|U|bow|teenage boy archer in blue and gold livery
Gwen Ashford|Border Scout|RNG|nature|U|crossbow|female scout in a green hooded travel cloak and gold buckles
Corwin Hale|Banner Bearer|CTL|light|U|spear|young knight carrying a gold sun banner
Lady Isolde Brandt|Shield Maiden|GUA|light|R|sword|female paladin in gleaming gold plate armor with a kite shield
Rowan Vale|Royal Falconer|SUM|storm|R|relic|man in a royal blue coat with a golden hawk on his arm
Cassian Rhee|Court Duelist|ASN|water|R|dagger|elegant swordsman in a white and gold dueling coat
Sir Garrick Dawnblade|Knight-Captain|WAR|fire|E|greatsword|towering human knight in ornate gold plate with a lion crest
Brother Anselm|Cathedral Healer|CLR|light|E|staff|bearded priest in radiant white and gold vestments with a sunburst halo
Queen Seraphine Sol|The Dawn Regent|MAG|light|L|staff|regal queen in a flowing white and gold gown with a sun crown and radiant aura"""),
 dict(id="elderwild", name="Elderwild Court", short="Elderwild", color=[90, 190, 100], color2=[200, 220, 120], adj="Elderwild",
  gem="Heartwood Emerald", gem_bonus=dict(heal_pow=0.03),
  gem_lore="The seed of every forest, fallen into the roots of the oldest tree. The Court's druids have grown around it for ten thousand springs.",
  blurb="Elves, fae, treefolk and beast-clans who answer to a living forest. The Court is slow to anger, and terrible when roused.",
  strength="Fast and regenerative; bonuses reward speed and healing.", weakness="Fragile front lines.",
  places=["the Heartroot Hollow", "Moonlit Glade", "Thornwatch Gate", "the Singing Spring", "Briarhome", "the Mossy Throne", "Ember Fen", "the Stag Road"],
  sky=[20, 50, 40], ground=[40, 80, 50], accent=[130, 230, 140],
  region="The Elderwild", region_lore="The trees speak in your absence. The Elderwild Court has stopped answering anyone, and something very old is rotting at the center of the forest.",
  heroes="""Fern Dewdrop|Sapling Sprite|CLR|nature|C|staff|tiny fairy girl with green leaf wings and a flower dress
Rusk Thornback|Boar Brawler|WAR|nature|C|axe|boar-headed beastfolk brawler in hide armor with tusks
Moss Gruntle|Bark Guard|GUA|nature|C|hammer|walking bark-skinned treefolk guard covered in moss, with a wooden shield
Liriel Windwhisper|Wood Elf Archer|RNG|storm|U|bow|female wood elf archer in a green leaf cloak with a braid
Tarn Fangbound|Wolf Rider|ASN|nature|U|dagger|wolf-headed beastfolk hunter in fur and leather straps
Willow Brook|River Druid|MAG|water|U|staff|young female druid with an antler crown and flowing water ribbons
Elenwe Starbough|Moonlit Priestess|CLR|light|R|staff|elegant elf priestess in a silver and green gown with moon circlet
Kaelith Briar|Vine Binder|CTL|nature|R|wand|dryad woman with vine hair and thorned vines wrapped around her arms
Ravik Swiftclaw|Tiger Duelist|WAR|nature|R|sword|tiger-headed beastfolk duelist in light armor with a sash
Fenrik Stormfang|Thunder Wolf|ASN|storm|E|dagger|huge armored white wolf-man with crackling lightning fur
Aeloria Thistle|Fae Illusionist|CTL|dark|E|wand|fae queen with butterfly wings in a flowered violet dress
Oberon Leafsong|Elf Prince of the Court|RNG|light|L|bow|regal male elf prince with a golden antler crown and a leaf mantle"""),
 dict(id="zaharkesh", name="Sultanate of Zahar-Kesh", short="Zahar-Kesh", color=[230, 160, 70], color2=[90, 200, 190], adj="Zaharan",
  gem="Mirage Amber", gem_bonus=dict(crit=0.01),
  gem_lore="Amber that holds a trapped sunrise. Whoever holds it sees the desert as it was before the sands - and everyone else sees a mirage.",
  blurb="A desert sultanate of jackal-priests, djinn, scarab swarms and sleepless mummies. Fortunes rise and fall with the dunes.",
  strength="Sharp and swift; bonuses reward critical strikes and skill damage.", weakness="Thin defenses.",
  places=["the Dune Bazaar", "Oasis of Seven Wells", "the Sunken Tomb", "Khepri Gate", "the Glass Sea", "the Vizier's Spire", "Scarab Row", "the Salt Road"],
  sky=[110, 70, 40], ground=[200, 150, 90], accent=[255, 210, 110],
  region="The Burning Sands of Zahar-Kesh", region_lore="The Sultan swore never to die, and his tomb-city has never stopped marching. Caravans vanish where the dunes shift.",
  heroes="""Haziq Roan|Caravan Guard|GUA|fire|C|spear|desert nomad in a turban and sand-colored leather armor
Nefa Sandwhisper|Oasis Healer|CLR|water|C|staff|young desert woman in linen robes with a water jar and blue sash
Jarek Dustborn|Sand Brawler|WAR|fire|C|axe|shirtless muscular desert warrior with a curved scimitar and scarf
Sethi Quickwind|Dune Archer|RNG|fire|U|bow|jackal-headed archer in linen wraps and gold jewelry
Kalima Veil|Scarab Charmer|SUM|dark|U|relic|veiled woman with glowing golden scarab beetles around her
Orun Salt|Tomb Guard|GUA|dark|U|spear|mummy guard wrapped in bandages with a gold collar and shield
Rashid Zahir|Blade Dancer|ASN|fire|R|dagger|agile dancer in red silk with twin curved daggers
Anuket Dawnreed|Sun Oracle|MAG|light|R|wand|falcon-headed priestess in white linen and gold collar
Mehret Coil|Serpent Charmer|CTL|nature|R|staff|woman with a cobra hood headdress and green snakes coiled on her arms
Khepri-Zul the Gilded|Vizier of Sands|MAG|dark|E|staff|tall vizier in black and gold robes with a scarab amulet and golden mask
Jabari Stormsand|Djinn Lancer|WAR|storm|E|spear|blue-skinned djinn warrior with a smoke tail and gold armlets
Neferka Sunthrone|Sultana of Dunes|CTL|fire|L|wand|beautiful sultana in gold and crimson silks with a sun crown and wings of light"""),
 dict(id="cinderdeep", name="Cinderdeep Clans", short="Cinderdeep", color=[240, 110, 50], color2=[255, 200, 80], adj="Cinderforged",
  gem="Cinderheart Ruby", gem_bonus=dict(atk_pct=0.02),
  gem_lore="The first coal of creation, still burning. The clans forge everything in its light, and none have ever let it cool.",
  blurb="Dwarves, ash-orcs and forge-demons who live inside a volcano. They trade in weapons, grudges and molten iron.",
  strength="Hard-hitting; bonuses reward raw attack.", weakness="Slow and thirsty for risk.",
  places=["the Anvil Throne", "Slagmouth Pass", "the Coal Gallery", "Magma Forge Nine", "Ashgate", "Hammerfall", "the Brazier Vault", "Obsidian Row"],
  sky=[70, 30, 20], ground=[110, 70, 50], accent=[255, 140, 60],
  region="Cinderdeep, the Volcano Forge", region_lore="The great forges burn day and night. The clans' overking has begun to melt the mountain itself, and nothing in the deep can stop him.",
  heroes="""Borin Slagfist|Furnace Stoker|WAR|fire|C|hammer|stout dwarf with a soot-stained beard, leather apron and big hammer
Hilda Coalmantle|Forge Medic|CLR|fire|C|hammer|dwarf woman with braided red hair, goggles and a medic satchel
Grakk Ashmaw|Ash Orc Grunt|GUA|fire|C|axe|gray-skinned tusked orc in black iron plate with a spiked shield
Tilda Emberwick|Fuse Gunner|RNG|fire|U|firearm|small dwarf woman in goggles holding an oversized rifle
Magnus Quench|Smith Mage|MAG|water|U|staff|old bearded dwarf wizard in a blue-black robe with a smith's hammer staff
Zorra Cinder|Imp Handler|SUM|dark|U|relic|red-skinned horned demoness with small imps on her shoulders
Durnek Stonebrow|Mountain Warden|GUA|fire|R|hammer|dwarf in heavy mountain-gray plate with a huge stone shield
Vexa Magmaheart|Lava Duelist|ASN|fire|R|dagger|woman with black skin and glowing orange magma cracks and twin blades
Thorgrim Anvilsong|Runesmith|CTL|storm|R|relic|dwarf runesmith with glowing blue runes on his armor
Ignis Ashbringer|Hellforge Captain|WAR|fire|E|greatsword|horned fire demon in black armor with a molten blade
Pyra Moltenveil|Flame Seer|MAG|fire|E|staff|woman made of fire with ember hair and a black and orange robe
Karnak the Forgefather|Dwarf Overking|GUA|fire|L|hammer|colossal dwarf king in golden magma-lit armor with a crown and massive hammer"""),
 dict(id="frostmarch", name="Frostmarch Jarldom", short="Frostmarch", color=[130, 200, 245], color2=[230, 240, 255], adj="Frostmarch",
  gem="Winterveil Sapphire", gem_bonus=dict(def_pct=0.02),
  gem_lore="A shard of the first winter. The jarls drink from its melt-water to stay alive through nights that last a year.",
  blurb="Fur-clad shield-thanes, frost giants, valkyries and yeti clans of the northern wastes. Winter is both their home and their weapon.",
  strength="Tough and controlling; bonuses reward defense.", weakness="Low speed.",
  places=["Rimehold", "the Longhall of Skarn", "the Glacier Stair", "Wolfmoot", "the Frozen Fjord", "Icewatch Tower", "Bearclaw Pass", "the Hearthfire Camp"],
  sky=[40, 70, 110], ground=[170, 200, 230], accent=[200, 240, 255],
  region="Frostmarch, the Winter Throne", region_lore="The Long Night has outlasted the longest winter on record. The Jarl-King sits on a throne of ice and refuses to let the spring return.",
  heroes="""Hrolf Snowmane|Shield Thane|GUA|water|C|sword|bearded viking warrior in fur and a round painted shield
Sigrun Hearthkeeper|Hearth Healer|CLR|water|C|staff|norse woman in white fur and braids with a blue lantern
Leif Icefang|Rimebow Hunter|RNG|water|U|bow|hooded fur-clad hunter with a frost-covered bow
Bjorna Frostmane|Yeti Brawler|WAR|water|U|axe|massive white-furred yeti with icicle fur and chest scars
Valka Winterspear|Winged Shieldmaiden|WAR|light|R|spear|valkyrie woman with a winged helm, silver armor and spear
Skald Rimeweaver|Frost Mage|MAG|water|R|staff|ice mage in a blue robe with a crystal circlet and floating snow
Isvarra the Glacial|Ice Queen's Hand|CTL|water|E|wand|tall pale frost woman in an icy gown with a crown of icicles
Gorm Giantbane|Frost Giant|GUA|water|E|hammer|huge frost giant with an icy beard, bone armor and giant hammer
Jarl Skarn Ymirson|The Winter King|WAR|water|L|greatsword|crowned frost king in icicle plate armor with a huge frozen greatsword"""),
 dict(id="tidehollow", name="Tidehollow Dominion", short="Tidehollow", color=[60, 190, 200], color2=[200, 230, 210], adj="Tidal",
  gem="Moonpearl", gem_bonus=dict(spd_pct=0.015),
  gem_lore="A pearl grown in the dark of the deepest trench, which pulls every tide in the world. The Dominion's queen wears it as a heart.",
  blurb="Merfolk, sirens, sharkfolk and ghost pirates of a drowned empire. They rule the seas below the waves and trade in song and salt.",
  strength="Fluid and evasive; bonuses reward speed and energy.", weakness="Brittle if caught out of position.",
  places=["the Pearl Palace", "Coral Gardens", "the Drowned Market", "Kelp Maze", "the Wreck Graveyard", "Siren Reef", "Tidegate", "the Salt Court"],
  sky=[10, 40, 70], ground=[30, 90, 110], accent=[90, 230, 220],
  region="The Drowned Empire of Tidehollow", region_lore="Drowned in a night of tides, the empire still holds court beneath the waves, ruled by a queen who refuses to die.",
  heroes="""Finn Brinescar|Dock Swab|WAR|water|C|axe|scarred merman sailor with fins and a ragged vest
Marlo Netcaster|Net Medic|CLR|water|C|staff|friendly fish-folk healer with green skin, gills and a seashell satchel
Coralie Reefsong|Siren Archer|RNG|water|U|bow|siren woman with a fish tail, fins and a coral bow
Gulp Tidebelly|Pufferfolk Guard|GUA|water|U|hammer|round blue pufferfish-man guard with spines and a barnacle shield
Nerissa Pearlcall|Pearl Priestess|CLR|water|R|staff|mermaid-like priestess in a pearl gown with a white shell crown
Kraag Deepcleaver|Shark Warrior|WAR|water|R|axe|muscular shark-headed warrior with a huge cleaver and harpoon belt
Syrene Duskmelody|Drowned Songstress|MAG|dark|E|wand|ghostly pale siren with teal hair, torn gown and glowing eyes
Admiral Brackwater|Ghost Admiral|RNG|dark|E|firearm|skeletal pirate admiral in a tricorn hat and coat holding a pistol
Prince Marinus Tidecrown|Heir of the Pearl Throne|CTL|water|L|spear|handsome merman prince with a golden trident, pearl armor and a coral crown"""),
 dict(id="cogspire", name="Cogspire Republic", short="Cogspire", color=[215, 150, 70], color2=[120, 200, 240], adj="Cogspire",
  gem="Aetherlode Citrine", gem_bonus=dict(energy_gain=0.03),
  gem_lore="A crystal that hums with perfect rhythm. The Republic's artificers built their entire civilization around its beat and fear the day it skips.",
  blurb="Gnomes, dwarf engineers and clockwork automata of a steam-and-lightning republic. They believe everything, including life, is a machine.",
  strength="Precise and technical; bonuses reward energy and ultimates.", weakness="Needs a steady line.",
  places=["the Great Gearworks", "Rivet Gate", "the Tesla Yard", "Brass Harbor", "Pistons Row", "the Arc Reactor", "Scrapyard Nine", "the Assembly Hall"],
  sky=[40, 45, 55], ground=[80, 85, 95], accent=[255, 170, 70],
  region="The Cogspire Republic", region_lore="A land of smokestacks and sleepless machines. The Republic's engines have stopped taking orders from the people who built them.",
  heroes="""Cog Tinkerling|Repair Drone|CLR|storm|C|wand|small round brass drone robot with a glowing blue eye and tool arms
Unit R-12|Scrap Walker|WAR|fire|C|hammer|rusty humanoid scrap robot with patched armor and a big wrench
Bolt-9|Rivet Gunner|RNG|storm|U|firearm|slim brass automaton with a visor and a long rivet rifle
Fizz Sprocket|Gnome Alchemist|MAG|storm|U|relic|small gnome with goggles, a huge hat and a bubbling flask
Plate Warden|Gate Automaton|GUA|storm|R|sword|heavy steel automaton knight with a tower shield and glowing chest
Ada Voltaire|Arc Duelist|ASN|storm|R|dagger|young engineer woman with goggles, copper hair and crackling arc blades
Captain Ferro Vance|Sky Marshal|CTL|storm|E|crossbow|stern airship captain in a long brass-buttoned coat and goggles
Colossus Mk-VII|Walking Fortress|GUA|fire|E|hammer|giant steam-powered mech with smoke stacks and shoulder cannons
Magistra Helix|Gearwright Prime|SUM|storm|L|relic|elegant mechanical queen with gear wings, brass halo and floating drone minions"""),
 dict(id="stormcrest", name="Stormcrest Aeries", short="Stormcrest", color=[170, 130, 240], color2=[255, 240, 140], adj="Tempest",
  gem="Tempest Opal", gem_bonus=dict(spd_pct=0.015, crit=0.005),
  gem_lore="An opal born inside the first thunderhead. Its flashes tell the harpies which way the wind will turn.",
  blurb="Harpies, thunderbirds and cloud giants who nest on peaks above the storm line. The sky obeys them, and they obey no one.",
  strength="Fast and explosive; bonuses reward speed and crits.", weakness="Low sustain.",
  places=["the Thunder Roost", "Gale Cliff", "the Cloudstep Market", "Ravenspire", "the Lightning Fields", "Skybridge", "Nest Nine", "the Wind Court"],
  sky=[60, 40, 110], ground=[120, 100, 170], accent=[255, 230, 120],
  region="The Stormcrest Peaks", region_lore="Above the clouds the storm never ends. The Skyfather has called every thunderbird to one eyrie, and the lightning is looking for someone.",
  heroes="""Pik Windtail|Cliff Scout|RNG|storm|C|bow|small harpy girl with feathered arms and talons and a leather aviator cap
Tavi Gustwing|Wind Healer|CLR|storm|C|staff|young bird-folk woman with light blue wings and a white robe
Rukh Skybreaker|Eagle Knight|WAR|storm|U|spear|eagle-headed warrior in feathered plate armor with a lance
Zephyra Lull|Cloud Weaver|CTL|storm|U|wand|slim woman in a cloud-white gown with floating cloud ribbons
Brontes Thunderfist|Cloud Giant|GUA|storm|R|hammer|towering cloud giant with a gray beard and a thunder hammer
Kirin Lightstep|Thunder Dancer|ASN|storm|R|dagger|agile lightning-blue haired woman with lightning blades
Hurakan the Maelstrom|Tempest Shaman|MAG|storm|E|staff|old shaman with a feathered headdress and storm cloud cloak
Talon Zhar|Thunderbird Rider|SUM|storm|E|relic|man with a huge golden thunderbird behind him and a crackling relic
Empress Aeolia Stormcrown|Queen of Thunderbirds|RNG|storm|L|bow|majestic harpy empress with great golden wings and a lightning crown"""),
 dict(id="nightveil", name="Nightveil Court", short="Nightveil", color=[170, 80, 200], color2=[230, 90, 120], adj="Nightveil",
  gem="Moonblood Amethyst", gem_bonus=dict(lifesteal=0.01),
  gem_lore="A gem that bleeds when the moon is full. The Court's founders drank from it and never aged - or never stopped hungering.",
  blurb="Vampire lords, witches, masked duelists and moonlit nobles of an endless masquerade. Beauty and blood are the only currency.",
  strength="Draining and deadly; bonuses reward lifesteal and burst.", weakness="Dependent on landing hits.",
  places=["the Masquerade Hall", "Rosethorn Manor", "the Blood Moon Balcony", "Ravenmoor", "the Veiled Opera", "Crypt Row", "the Candlelit Cellar", "Dusk Gate"],
  sky=[30, 15, 55], ground=[80, 40, 100], accent=[230, 120, 200],
  region="The Nightveil Court", region_lore="The masquerade has lasted three hundred years and no guest has ever left. The Regent keeps the gem on her throne and the doors locked.",
  heroes="""Edric Gravebloom|Crypt Footman|WAR|dark|C|sword|pale footman in black and plum livery with a rose pinned to his chest
Mina Candlewick|Blood Nurse|CLR|dark|C|staff|pale nurse woman in dark red robes holding a candle lantern
Hesper Crowe|Raven Witch|MAG|dark|U|staff|young witch with black ravens, a pointed hat and a tattered purple cloak
Sable Quint|Poison Dancer|ASN|dark|U|dagger|slim masked dancer in black lace with poison vials
Lord Malachar Dusk|Vampire Knight|WAR|dark|R|greatsword|pale vampire knight in black and crimson plate with a high collar cape
Ysolde Nightbloom|Moon Sorceress|CTL|dark|R|wand|female vampire sorceress in a violet ball gown with a crescent moon tiara
Countess Vesperia Sang|Blood Countess|SUM|dark|E|relic|pale elegant vampire countess in a red and black gown with bats and a goblet
Prince Lucien Noctis|Lord of the Veil|ASN|dark|L|sword|handsome vampire prince in a black coat with a crimson lining, mask and rapier"""),
 dict(id="hollowdeep", name="The Hollowdeep", short="Hollowdeep", color=[120, 220, 190], color2=[190, 90, 255], adj="Hollow",
  gem="Voidheart Onyx", gem_bonus=dict(atk_pct=0.01, hp_pct=0.01, def_pct=0.01),
  gem_lore="The gem that fell into the underworld. It does not shine; it eats the light around it, and the dead gather in its shadow.",
  blurb="Skeletons, ghosts, grave-wraiths and eyes in the dark. The Hollowdeep is where the world's endings pool, and where the last gem waits.",
  strength="Relentless and terrifying; bonuses reward crit damage and persistence.", weakness="Little healing.",
  places=["the Bone Gate", "the Weeping Catacombs", "Ossuary Nine", "the Last Lantern", "Gravel Hollow", "the Black Chapel", "the Silent Choir", "the Void Stair"],
  sky=[15, 5, 30], ground=[40, 20, 70], accent=[190, 90, 255],
  region="The Hollowdeep", region_lore="Below the world, where the dead wait for a judgment that never arrives. Geometry fails here, and something vast has noticed you.",
  heroes="""Grub Ratcatcher|Grave Digger|WAR|dark|C|axe|ragged skeleton-faced gravedigger with a shovel and tattered coat
Skritch Bonepicker|Bone Gatherer|SUM|dark|C|relic|small hunched bone-collector with a skull mask and a bag of bones
Drevan Skull|Skeleton Marksman|RNG|dark|U|bow|armored skeleton archer with glowing green eye sockets and a cracked longbow
Eye-Eye|Floating Watcher|MAG|dark|U|wand|floating purple eyeball creature with small tentacles and a glowing iris
Orlock Grimhallow|Crypt Warden|GUA|dark|R|sword|giant armored undead knight with a rusted helm and a tower shield
Nhalzhar|Tentacle Oracle|CTL|dark|R|staff|robed oracle with tentacles for a face and glowing violet eyes
Necrarch Morthul|Lich Sovereign|MAG|dark|E|staff|skeletal lich king in a tattered black robe with a glowing green crown and staff
Lilithra Moonshroud|Queen of Ghosts|SUM|dark|L|staff|ghostly queen in a flowing translucent shroud with a pale crown and spectral wisps"""),
]

PANTHEON = dict(id="pantheon", name="The Pantheon", short="Pantheon", color=[255, 235, 160], color2=[190, 150, 255], adj="Godforged",
  blurb="The gods who sang the world into being from the Worldheart. Their war shattered it; their wills still shape every kingdom.",
  strength="Godlike; bonuses reward energy, ultimates and raw power.", weakness="Few in number and hard to summon.",
  places=["the Spire of the First Song", "the Hall of Hours", "the Throne of Dawn", "the Starless Court", "the Loom of Fate", "the Sundered Altar", "Heaven's Rim", "the Dreaming Gate"],
  heroes="""Orrun Worldsmith|God of the Forge|GUA|fire|M|hammer|colossal bearded smith-god in glowing bronze armor, anvil and a cosmic fire halo
Solarius Sunfather|God of the Sun|WAR|light|M|sword|radiant blond sun god in golden armor with a blazing sun crown and fiery wings
Verdanya Greenmother|Goddess of Forests|SUM|nature|M|staff|tall green goddess with antlers, flowing vine robes and a halo of blossoms
Anhur-Ra Sandlord|God of the Desert|MAG|fire|M|staff|falcon-headed god in gold and white with a sun disc and sand swirling around him
Vindra Rimequeen|Goddess of Winter|MAG|water|M|staff|beautiful pale goddess in a crystal ice gown with a long white cape and icicle crown
Thalassos Deepking|God of the Seas|GUA|water|M|spear|muscular sea god with a flowing beard, a coral crown and a giant trident
Cogitar the Artificer|God of Invention|CTL|storm|M|relic|many-armed brass god with a clockwork halo, gears and lightning
Zhariel Thunderwing|God of Storms|RNG|storm|M|bow|winged storm god with lightning hair, gray feathered wings and a glowing bow
Selenara Moonveil|Goddess of the Moon|ASN|dark|M|dagger|silver-skinned moon goddess in a flowing midnight gown with a crescent crown and twin blades
Morwen Gravewarden|Goddess of Graves|GUA|dark|M|sword|veiled goddess in black and green armor with a lantern and skull crown
Eirene Heartsong|Goddess of Love|CLR|light|M|wand|beautiful pink-haired goddess in a white and rose gown with doves and a heart-shaped halo
Fortuna Dicecaster|Goddess of Fate|CTL|light|M|wand|blindfolded goddess in a golden gown holding glowing threads and floating dice
Mirthra the Trickster|God of Mischief|ASN|storm|L|dagger|grinning masked trickster god in a harlequin coat of rainbow colors with floating cards
Harmonia Songweaver|Goddess of Music|CLR|light|L|staff|flowing-haired goddess with a golden harp-staff, white gown and musical notes aura
Aurelia the Dawnweaver|Goddess of Creation|CLR|light|A|staff|huge radiant goddess with six golden wings, a star-woven white gown and a glowing crown
Nyxoris the Voidmother|Goddess of Night and Endings|ASN|dark|A|dagger|towering dark goddess with a starfield cloak, antlered crown and twin black blades
Kronarch|Lord of Hours|CTL|light|A|staff|ancient bearded god with a clockwork halo, an hourglass staff and flowing blue robes
Ymrael the Worldserpent|God of Chaos|SUM|storm|A|relic|serpentine chaos god with a many-eyed coiled body, humanoid torso and an electric crown
Valdur Warfather|God of War and Oaths|WAR|fire|A|greatsword|giant bearded war god in ornate golden armor with an eagle crest and a flaming greatsword
Anarel the Judge of the Dead|God of Death|MAG|dark|A|staff|hooded skeletal god in ornate black and gold robes with scales of judgment and ghostly flames""")

# Boss (guardian of each kingdom's gem) and 5 hunt bosses. id|name|elem|ROLE|region|blurb|phase|art
BOSSES = """boss_aurelian|Aurelian the Hollow King|light|WAR|0|The king who bound the sun to his own heart. Still smiling, still burning.|adds|hollow undead king in cracked golden armor and a burning crown with a radiant cape
boss_verdelith|Verdelith the Rootmother|nature|GUA|1|Mother of the forest, rotted from within and furious about it.|regen|giant bark-skinned tree-goddess monster with antlers, glowing green eyes and root limbs
boss_khepri|Khepri-Zul, Sandless Pharaoh|fire|MAG|2|He swore never to die. He has not kept the rest of the oath.|enrage|golden-masked mummy pharaoh in tattered royal robes with swirling sand and glowing eyes
boss_ignaroth|Ignaroth the Cinder Tyrant|fire|WAR|3|The overking's forge-god, grown tired of being forged.|armor|huge horned lava demon tyrant in black obsidian armor with a molten greatsword and fire wings
boss_skarn|Skarn the Winter King|water|GUA|4|He stopped spring with his bare hands.|armor|giant frost king in icicle armor and a crown of ice with a huge frozen axe
boss_thalassara|Queen Thalassara|water|CTL|5|The drowned queen who commands every tide.|tide|ghostly sea queen with a pearl crown, a flowing coral gown, glowing tentacle hair and a trident
boss_overlord|Overlord Mk-Zero|storm|GUA|6|The Republic's first engine, armored against everything it was built to serve.|armor|colossal brass steam golem overlord with smokestacks, gears and a glowing core
boss_zharael|Zhar'ael the Skyfather|storm|RNG|7|He calls every thunderbird to one eyrie. The storm is looking for you.|enrage|giant golden thunderbird with lightning wings, a crown of storm clouds and glowing eyes
boss_vaelith|Regent Vaelith the Sanguine|dark|ASN|8|The masquerade will end when the last guest is dry.|reflect|pale vampire regent in a blood-red ball gown with bat wings and a crown of thorns
boss_nhalzorath|Nhal-Zorath, the Hollow Sovereign|dark|SUM|9|What the last gem is hiding. What the Pantheon fears.|adds|towering eldritch void horror with many tentacles, glowing purple eyes and a cracked crown
boss_hydra|Hydra Vorathis|water|WAR|1|Cut one head and two return. Hunt boss.|regen|many-headed swamp hydra with green and teal scales
boss_phoenix|Phoenix Emberwake|fire|MAG|3|Dies in fire, returns in fire. Hunt boss.|revive|huge phoenix with wings of flame and glowing golden feathers
boss_titan|Frost Titan Gorund|water|GUA|4|An ancient glacier that learned to walk. Hunt boss.|armor|giant ice-and-stone titan with a blue frozen body and glowing eyes
boss_dragon|Clockwork Dragon Tickrex|storm|RNG|6|A brass wyrm that never tires. Hunt boss.|enrage|huge brass clockwork dragon with gears, steam vents and blue glowing eyes
boss_lich|Lich Council Triad|dark|CTL|9|Three minds, one grave. Hunt boss.|adds|three skeletal liches in black and green robes standing together with glowing staffs"""

# id|Name|ROLE|element|region|art
ENEMIES = """gilded_revenant|Gilded Revenant|WAR|light|0|undead soldier in cracked golden armor with a tattered cape
sunhollow_priest|Sunhollow Priest|CLR|light|0|hollow-eyed priest in burnt white and gold robes
dawnless_archer|Dawnless Archer|RNG|fire|0|ghostly golden archer with a glowing bow
hollow_guardsman|Hollow Guardsman|GUA|dark|0|empty armor suit with a tower shield and glowing gold eyes
wailing_specter|Wailing Specter|MAG|dark|0|pale ghost in a regal gown with screaming mouth
mossback_boar|Mossback Boar|WAR|nature|1|huge tusked boar covered in moss and thorns
thornweaver|Thornweaver|CTL|nature|1|twisted dryad woman with thorn vines and glowing red eyes
rotbark_guard|Rotbark Guard|GUA|nature|1|rotting walking tree guard with fungus and glowing green eyes
blightsprite|Blightsprite|SUM|dark|1|small sickly green fairy with black wings and spores
fungal_hunter|Fungal Hunter|RNG|nature|1|mushroom-headed elf hunter with a spore bow
dune_jackal|Dune Jackal|ASN|fire|2|jackal-headed warrior in sand wraps with twin curved daggers
sand_mummy|Sand Mummy|WAR|dark|2|bandaged mummy with a gold mask swinging a heavy khopesh
scarab_swarmer|Scarab Swarmer|SUM|dark|2|sand-colored robed figure surrounded by a swarm of glowing scarabs
tomb_sentinel|Tomb Sentinel|GUA|fire|2|tall stone statue guard with a falcon head and a shield
djinn_flame|Djinn of Flame|MAG|fire|2|red-skinned fire djinn with a smoke tail and burning hands
slag_brute|Slag Brute|WAR|fire|3|huge ash-orc in black iron armor with a burning hammer
magma_hound|Magma Hound|ASN|fire|3|big black hound with glowing lava cracks
cinder_cultist|Cinder Cultist|MAG|fire|3|hooded cultist in black and orange robes with a flaming staff
forge_golem|Forge Golem|GUA|fire|3|hulking iron golem with a furnace chest and glowing eyes
ember_imp|Ember Imp|CTL|fire|3|small horned red imp with a fiery trident
frost_wolf|Frost Wolf|ASN|water|4|huge white wolf with icicle fur and blue eyes
ice_raider|Ice Raider|WAR|water|4|viking raider in frozen fur armor with an axe and shield
rime_witch|Rime Witch|MAG|water|4|pale witch with blue hair and frost on her robes
glacier_guard|Glacier Guard|GUA|water|4|giant ice golem warrior with a frozen shield
snow_huntress|Snow Huntress|RNG|water|4|hooded female hunter in white fur with an icy bow
drowned_sailor|Drowned Sailor|WAR|water|5|waterlogged ghost pirate with seaweed and a rusty cutlass
coral_guard|Coral Guard|GUA|water|5|crab-armored merfolk guard with a coral spear and shell shield
siren_cantor|Siren Cantor|MAG|water|5|green-haired siren woman with glowing eyes and open mouth singing
abyss_eel|Abyss Eel|ASN|dark|5|giant black electric eel with glowing blue stripes and fangs
tide_witch|Tide Witch|CLR|water|5|seaweed-haired sea witch with shells and a glowing blue staff
brass_soldier|Brass Soldier|WAR|storm|6|brass clockwork soldier with a rifle bayonet and glowing blue eyes
steam_golem|Steam Golem|GUA|fire|6|boxy steam golem with a boiler chest and a heavy fist
tesla_mage|Tesla Mage|MAG|storm|6|goggled engineer holding a crackling lightning rod
sprocket_drone|Sprocket Drone|CTL|storm|6|small floating gear-shaped drone with a blue light
rail_gunner|Rail Gunner|RNG|storm|6|armored robotic gunner with a long rail rifle
gale_harpy|Gale Harpy|ASN|storm|7|screaming harpy with gray feathered wings and talons
thunder_hawk|Thunder Hawk|RNG|storm|7|huge hawk-headed warrior with a bow and crackling feathers
cloud_giant_thrall|Cloud Thrall|GUA|storm|7|gray cloud-skinned giant with a stone club
wind_priest|Wind Priest|CLR|storm|7|bird-masked priest in blue and white robes with a feather staff
storm_caller|Storm Caller|MAG|storm|7|wild-haired shaman with lightning in his hands and a storm cloak
bloodbound_footman|Bloodbound Footman|WAR|dark|8|pale footman in dark red livery with fangs and a rapier
masked_duelist|Masked Duelist|ASN|dark|8|elegant masked duelist in black and purple with a thin blade
crimson_witch|Crimson Witch|MAG|dark|8|red-robed witch with floating blood droplets and a crooked staff
bat_swarmer|Bat Swarmer|SUM|dark|8|hooded vampire figure surrounded by a flock of bats
gargoyle_sentry|Gargoyle Sentry|GUA|dark|8|winged stone gargoyle with glowing red eyes and a mace
bone_legionary|Bone Legionary|WAR|dark|9|skeleton soldier in rusted plate with a sword and a shield
grave_wraith|Grave Wraith|ASN|dark|9|hooded ghostly wraith with long claws and glowing teal eyes
void_acolyte|Void Acolyte|CLR|dark|9|hooded cultist with a tentacle face and a violet orb
skull_catapulter|Skull Hurler|RNG|dark|9|hunched skeleton with a sling and glowing skulls
eyeless_horror|Eyeless Horror|MAG|dark|9|pale many-armed monster with no eyes and a gaping mouth"""

# 16 stage names per kingdom: 8 base names, the second eight get "II" in tools/gen_content.py. The last stage is the guardian's lair.
FLAV = [
 ["Ruined Gates", "Hollow Market", "Broken Bridge", "Silent Barracks", "Toppled Statue", "Cracked Throne Room", "Black Chapel", "The Sunless Court"],
 ["Mossy Path", "Bramble Hollow", "Moonlit Clearing", "Fungal Grove", "Thornwatch Gate", "Rotting Canopy", "Hollow Oak", "The Heartroot"],
 ["Glass Dunes", "Dust Bazaar", "Scorched Chapel", "Buried Temple", "Salt Flats", "Scarab Road", "Obelisk Pass", "The Sandless Tomb"],
 ["Slagmouth Pass", "Foundry Floor", "Coal Gallery", "Magma Fissure", "Obsidian Stair", "Brazier Vault", "Ashfall Camp", "The Cinder Throne"],
 ["Rimehold Gate", "Frozen Fjord", "Wolf Moot", "Glacier Stair", "Icewatch Tower", "Bearclaw Pass", "Hall of Skarn", "The Winter Throne"],
 ["Drowned Docks", "Coral Gardens", "Pearl Market", "Kelp Maze", "Wreck Graveyard", "Siren Reef", "Tidal Temple", "The Pearl Palace"],
 ["Rivet Gate", "Steam Tunnels", "Cog Cathedral", "Scrapyard Nine", "Tesla Yard", "Arc Reactor", "Assembly Line", "The Overlord's Vault"],
 ["Gale Cliff", "Cloudstep Market", "Lightning Field", "Skybridge", "Ravenspire", "Nest Nine", "Thunder Roost", "The Eye of the Storm"],
 ["Rosethorn Manor", "Candlelit Cellar", "Veiled Opera", "Crypt Row", "Blood Moon Balcony", "Masquerade Hall", "Dusk Gate", "The Regent's Throne"],
 ["Bone Gate", "Weeping Catacombs", "Ossuary Nine", "The Last Lantern", "Black Chapel", "Silent Choir", "The Void Stair", "The Hollow Throne"],
]

# Visual set per faction for the legacy procedural fallback (tools/gen_content.py make_look).
LEGACY_PAL = dict(skin=[[240, 205, 170], [190, 140, 105], [170, 170, 180], [140, 190, 120]], hair=[[230, 200, 90], [60, 40, 30], [200, 200, 210], [120, 40, 60]])
