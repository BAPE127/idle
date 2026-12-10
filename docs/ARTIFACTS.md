# Artifacts, healer roles and battle modifiers

Team-building systems layered on the turn-based engine. All of it is data-driven (`tools/artifacts.py`, `tools/kits.py`, `tools/gen_content.py` -> `data/*.json`).

## Artifacts (43 fixed items)
- One artifact per hero (Hero > Equipment tab, last row, or Menu > Artifacts). Each artifact exists once per account; equipping it on another hero moves it.
- Every artifact gives a small stat bonus and (41 of 43) one **conditional passive** that rides the same trigger machinery as hero passives (start of battle, every round, on hit, on crit, on kill, on low HP, on death...). A hero therefore has two passives in battle: the signature one and the artifact's.
- Conditions make them a team-building decision, e.g. *Gilded Aegis* needs two other heroes of the wearer's kingdom, *Oath of One Banner* needs at most two kingdoms in the team, *Prism of Many Roads* needs four different kingdoms, *Lone Wolf's Tooth* only works with no Cleric on the team, kingdom relics need 3 heroes of that kingdom. The team screen and the battle inspect panel show whether each artifact is active and why not.
- Levels 1-5 (Enhancement Ore + gold, `Art::upgradeCost`): stat bonus and effect numbers x(1 + 0.2 per level); chance-based passives also trigger more often.
- Sources (each artifact has exactly one; once owned it never drops again): 10 first defeats of the kingdom guardians, 10 boss-hunt kills (tier 1 and tier 3 of each of the 5 hunts), 5 Tower boss floors (10-50), 3 dungeon level-6 clears, 11 faction trials (trial 10), and 4 tied to the number of Genesis Gems (3, 5, 8, 10).
- Requirement kinds (`PassiveAb::reqKind`): 1 same-kingdom allies, 2 allies of a class, 3 team heroes of a given kingdom, 4 at least N different kingdoms, 5 at most N kingdoms, 6 no ally of a class.
- Code: `src/game/artifacts.*` (rules), `combat_passive.cpp` (second passive slot), `ui/screen_artifacts.cpp`.

## Healer archetypes
The 15 Clerics are split into five roles (shown on the hero detail header): **Medic** (burst heal), **Mender** (heal over time), **Warden** (shields), **Cleanser** (debuff removal), **Redeemer** (revive). Bosses have unavoidable pressure that rewards sustain: a heavy attack that also deals % max-HP true damage, and *Withering Aura* (team-wide % max-HP damage, Heal Reduction and Bleed). Boss attack stays capped relative to the team's HP (`boss_atk_cap`).

## Battle modifiers
Each kingdom guardian stage and each boss hunt carries one rule, shown on the stage / hunt screen and on the battle screen:
Mortal Wounds (healing halved), Glass Cannons (both sides +50% damage), Iron Hide, Heavy Air, Dispel Pulse (buffs stripped every 3 rounds), Ward of the Foe (enemies start debuff-immune for 3 turns), Frenzy, Dread Aura (start energy x0.49, energy gain x0.7), Narrow Pass (only 4 heroes fight). The Tower keeps its own rotating floor rules.

## Team check
The Team Formation screen lists role coverage chips (Healer, Cleanse, Tank, Control, Debuffs, Turn meter; red when missing, with a hint) and the status of an equipped artifact's condition.

## Verification status
Selftest covers artifact data, grants, equip/upgrade, team-conditional activation, save round-trip, modifiers and role detection (ASAN-clean). Guardian win rates with the modifiers (simulation only, never human-played, auto-played default team): about 56 / 96 / 100 / 100 % at 0.8 / 1.0 / 1.3 / 1.8 x the stage's "recommended power". Rule-carrying guardians use a higher recommended-power factor (1.04 instead of 0.8) so "Strong enough" on the stage screen lands where they win ~90%; the weakest at exactly 1.0x are Zahar-Kesh (Glass Cannons, 81%) and Stormcrest (Frenzy, 87%). Boss hunts keep their old factor (0.9) and win ~80% at tier 1 at any power except hunt 5, which needs far more. Artifact effects have not been balance-simulated individually, so the simulation above is for teams without artifacts. Nothing has been run on a TrimUI.

## Old saves
`Art::syncProgress()` runs after every load and grants the artifacts earned by progress made before they existed (guardians beaten, hunt tiers, tower floors, trial 10s, dungeon level 6, Genesis Gems). It is idempotent and gives no duplicate ore.

## Trigger animation

When an artifact passive fires in battle, the hero shows a rising gem with a star glow and rings
plus the artifact's name (about 1 s, one shared animation for all artifacts, tinted by rarity).
Start-of-battle triggers now play too.
