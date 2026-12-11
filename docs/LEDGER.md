# The Ledger Pantheon and the Ledger Realm

An accounting-themed side section that does not belong to the main lore. It has eleven heroes, a 24-level realm of accounting enemies, its own currency and its own summon banner.

## Heroes (11, hero indices 120-130)

Names are epic re-spellings of the people they honour. Looks are invented fantasy designs, not likenesses.

| Hero | Title | Class / element | Rarity |
|---|---|---|---|
| Jaevus Vegaron | Thunder Lord of the Final Audit | Mage / storm | Ascended |
| Kaelia Noevra | Queen of the Open Books | Cleric / nature | Ascended |
| Karolus Benjamarr Oberweisar | The Tax Eternal | Mage / dark | Ascended (pull weight 0.25, stats x1.25) |
| Stephaneth Rosskarn | Professor of Failing Marks | Controller / dark | Mythic |
| Janeth Jonaris | The Dry Auditor | Assassin / light | Mythic |
| Drevan Thornleigh | Counsel of the Sterile Oath | Cleric / water | Mythic |
| Nykara Shoemarque | The Forensic Detective of Dusk | Ranger / light | Legendary |
| Maren Kellowyn | The Cost-Sage | Controller / water | Legendary |
| Marcus Allenar | Prodigy of Sums | Cleric / light | Epic |
| Brandor Aterran | Warden of the Balanced Books | Guardian / water | Epic |
| Hunterion Throckmorrow | Keeper of the Red Tape | Guardian / nature | Rare |

The top rarity in the game is Ascended, so the three strongest sit there. Oberweisar is the rarest: his pull weight is a quarter of the other Ascended gods.

Each hero has a hand-written kit (basic, two skills, ultimate, passive) built from the normal effect system, a signature weapon with an accounting name, and an accounting artifact. Heroes are appended after the original 120, so existing saves keep their rosters.

## Ledger Realm

* Game Modes > Ledger Realm. Always open, 24 levels, 5 runs per day, Y sweeps a cleared level.
* Progress is its own counter (`ledgerDone`), separate from the campaign.
* Enemies: 11 accounting enemies plus three guardians at levels 8, 16 and 24 (Shell Baron, Madame Ponzi, the Auditor-General). Mini-bosses at 6, 14 and 22, elites at every multiple of 4. Guardians carry stage rules (Ward, Mortal, Dread).
* Ledger enemies never appear in the tower, arena or dungeons.
* Rewards: Ledger Seals, gold, EXP, and first-clear gems. Eleven accounting artifacts drop at levels 2, 4, ... 24.

## Summoning

Ledger heroes appear only on the **Ledger** tab of the summon screen, which costs Ledger Seals (5 per pull, 45 per ten). They never appear in the normal pools, the faction summon or the featured banners. Pity: Legendary guaranteed within 12 pulls and Ascended within 100. New players start with 25 Seals.

Seals are also the Ledger faction's ascension essence. They are never dropped by idle income or kingdom dungeons, and kingdom essence cannot be converted into them.

## Faction

"The Ledger Pantheon" is the eleventh faction slot after the ten kingdoms and the Pantheon, with its own team bonus (energy, crit, skill damage and crit damage at 3, 4 and 5 members) and ten faction trials. The trials fight only Ledger enemies and scale within the realm's difficulty band. The Ledger faction is skipped in the hero faction summon and the faction forge.

## Testing

`./build/selftest` covers the roster, the pool isolation, the Seals rules, save round trips and the realm's rewards. `./build/balance ledger` prints win rate by level against recommended power.

## Art

Heroes and most enemies are AI-generated. The image model could not draw a spreadsheet or a paper tornado as a creature (it kept returning people), so Rogue Spreadsheet and Paper Jam Poltergeist are drawn in code (`tools/aigen/draw_ledger_objects.py`) and look flatter than the rest. Rogue Spreadsheet, Ponzi Serpent, Red Ink Elemental, Embezzler Imp and Liquidity Sprite are also closer to stock monsters than to the original briefs.
