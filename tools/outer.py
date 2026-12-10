"""Act III - The Outer Reaches: five realms beyond the ten kingdoms (campaign chapters 21-25, stages 321-400).
Rows use the same pipe format as lore.ENEMIES / lore.BOSSES; region numbers 10-14 are the Outer realms."""

REALMS = [
    dict(id="archive", name="The Unwritten Archive", short="Archive", sky=[22, 16, 44], ground=[48, 40, 78], accent=[190, 150, 255], faction="pantheon", boss="boss_archivist",
         lore="Before the world, the gods wrote drafts. Every idea they abandoned was shelved here, and the shelves have learned to walk. The Archivist has been erasing the margins for an age, and your name is on the last page he has not yet inked out."),
    dict(id="drowned", name="The Drowned Stars", short="Drowned Stars", sky=[8, 14, 52], ground=[20, 50, 100], accent=[90, 170, 255], faction="pantheon", boss="boss_starleviathan",
         lore="When the gods hung the stars, the ones that fell short were thrown into a sea with no shore. They still burn down there, slowly, and the things that feed on them have grown vast and patient."),
    dict(id="firstfire", name="The First Fire", short="First Fire", sky=[50, 14, 8], ground=[110, 40, 20], accent=[255, 140, 50], faction="pantheon", boss="boss_primeflame",
         lore="Every forge, hearth and funeral pyre in the world was lit from a single spark. The spark is still here, and it is furious that anyone ever thought it could be borrowed."),
    dict(id="mirrorcourt", name="The Mirror Court", short="Mirror Court", sky=[34, 38, 56], ground=[90, 100, 130], accent=[200, 225, 255], faction="pantheon", boss="boss_reflectedqueen",
         lore="Somewhere behind every mirror there is a court that has been waiting for you to look away. Its queen has rehearsed your face for years and would like to know which of the two of you is the copy."),
    dict(id="unmaker", name="The Unmaker's Throne", short="Unmaker's Throne", sky=[12, 4, 16], ground=[56, 20, 40], accent=[230, 70, 110], faction="pantheon", boss="boss_unmaker",
         lore="The last of the gods was never meant to make anything. Nihilos was made to finish things gently, once the others were done. The others never were done, and he has been waiting at the end of everything ever since, patiently, with the ten gems' light already on his throne."),
]

# id|name|role|element|region|art
ENEMIES = """ink_wraith|Ink Wraith|ASN|dark|10|hooded wraith made of black dripping ink with glowing white eyes and clawed hands
folio_golem|Folio Golem|GUA|light|10|hulking golem built from stacked ancient books and parchment with a glowing rune on its chest
redacted_scribe|Redacted Scribe|MAG|dark|10|faceless scribe in black robes with a blacked-out face holding a glowing quill
marginalia_imp|Marginalia Imp|SUM|dark|10|small imp drawn from scribbled ink lines carrying a pile of scrolls
lectern_oracle|Lectern Oracle|CLR|light|10|floating open book with glowing pages, a single eye and angelic wings
comet_hound|Comet Hound|WAR|storm|11|fierce wolf-like beast with a tail of blazing comet fire and starlight fur
star_eel|Star Eel|ASN|storm|11|long serpentine eel made of glowing constellation lights floating in the air
tidal_colossus|Tidal Colossus|GUA|water|11|huge barnacled stone giant half drowned in glowing blue water
nebula_mage|Nebula Mage|MAG|storm|11|robed mage with a swirling galaxy for a face and orbiting stars
moonjelly_drifter|Moonjelly Drifter|CTL|water|11|giant translucent glowing jellyfish with long trailing tendrils floating in the air
magma_brute|Magma Brute|WAR|fire|12|huge muscular brute made of cooling lava and black rock with a molten club
slag_sentinel|Slag Sentinel|GUA|fire|12|towering sentinel of fused slag and iron with a glowing furnace chest and a tower shield
flare_archer|Flare Archer|RNG|fire|12|lean archer of living flame with a burning bow and trailing sparks
cinder_acolyte|Cinder Acolyte|CLR|fire|12|robed acolyte with an ash-grey hood and a glowing coal in an open palm
pyre_sprite|Pyre Sprite|MAG|fire|12|dancing fire elemental spirit shaped like a small flaming girl with ember hair
shard_knight|Shard Knight|WAR|light|13|knight whose armor is made of jagged mirror shards reflecting rainbow light
glass_duelist|Glass Duelist|ASN|light|13|slender duelist of transparent glass with a crystal rapier and a cracked mask
looking_glass_witch|Looking-Glass Witch|MAG|dark|13|witch in a silver gown holding an ornate hand mirror that shows a dark reflection
echo_chorister|Echo Chorister|CLR|light|13|pale twin singer in white robes with a ghostly translucent double behind her
mirage_mime|Mirage Mime|CTL|dark|13|slim mime in a harlequin outfit half dissolving into mirror fragments
void_legionary|Void Legionary|WAR|dark|14|armored soldier of black crystal with crimson eyes and a jagged void blade
null_bulwark|Null Bulwark|GUA|dark|14|enormous shield-bearing construct of black stone with a hole of stars in its chest
entropy_weaver|Entropy Weaver|MAG|dark|14|robed figure unraveling into threads of dark light, hands weaving nothing
oblivion_priest|Oblivion Priest|CLR|dark|14|gaunt priest in torn black and crimson vestments with a halo of fading light
eclipse_sniper|Eclipse Sniper|RNG|light|14|hooded marksman with a long rifle made of eclipse light and a dark sun symbol"""

# id|name|element|role|region|blurb|phase|art
BOSSES = """boss_archivist|Archivist Null, the Unwritten|light|CTL|10|The librarian who erased the first draft of the world and kept the eraser.|reflect|tall faceless librarian in white and black robes with a halo of floating pages and a huge quill
boss_starleviathan|Thalassa-Void, Leviathan of Lost Stars|water|SUM|11|A whale the size of a night sky, carrying every star that ever fell.|tide|a huge whale swimming in space, head and tail visible, whole body in frame, deep blue skin covered in glowing white stars, glowing eyes, no ground
boss_primeflame|Pyrathon, the First Flame|fire|WAR|12|The spark every fire was borrowed from. It would like its fire back.|enrage|towering humanoid of pure white-gold flame wearing a crown of black iron with a blazing greatsword
boss_reflectedqueen|The Reflected Queen|dark|MAG|13|She has your face, your voice and a better throne. She wants the last one too.|revive|regal queen standing in a gown of silver mirror shards with a cracked crown, full body, plain background, no floor
boss_unmaker|Nihilos, the Unmaker|dark|WAR|14|The last god, who was only ever meant to end things gently.|adds|colossal faceless god in black and crimson armor with a halo of ending stars and a huge dark greatsword"""

FLAV = [
    ["Margin of Error", "The Shelved Hall", "Inkwell Falls", "Stacks of the Forgotten", "Redaction Gate", "The Reading Room of Ash", "Binding Chapel", "The Final Page"],
    ["Surface of Glass", "Drift of Comets", "The Quiet Reef", "Starfall Trench", "Whale Road", "Lantern Depths", "The Sunken Zenith", "Heart of the Tide"],
    ["Cinder Steps", "The Spark Gallery", "Slag River", "Hearth of Ages", "Pyre Bridge", "The Bellows", "Embercrown Stair", "The Unlit Altar"],
    ["The First Glance", "Hall of Faces", "Cracked Ballroom", "Silvered Garden", "The Wrong Staircase", "Court of Twins", "The Empty Frame", "Throne of Glass"],
    ["Edge of Everything", "Ash of Stars", "The Quiet March", "Gate of Endings", "Hollow Nave", "The Last Library", "Crown of Nothing", "The Unmaker's Throne"],
]
