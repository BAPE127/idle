# Turn-based combat (permanent combat direction)

Replaces the earlier real-time auto-battler. Collection, summoning, factions, equipment, ascension, prestige and idle rewards are unchanged.

## Milestones (tick off as they land)
1. [x] Data format + kit generator (`tools/kits.py`, `gen_content.py`) - every hero: basic, skill 1, skill 2, ultimate, passive
2. [x] Engine (`src/game/*`): turn meter, abilities, damage, effects, passives, AI, log
3. [x] Rules / encounters / idle untouched but adapted (ACC, RES, round cap), selftest + balance tool
4. [x] Battle screen: turn bar, ability menu, target select, ultimates cinematic, speed/skip/auto
5. [ ] Docs, arm64 package

## Rules summary
- Turn meter 0..100, fills by Speed; at 100 the unit acts. Ties: higher meter, then lower unit id. Deterministic given the seed.
- Commands: Basic, Skill 1, Skill 2 (cooldowns in turns), Ultimate (needs 100 energy), Defend (special).
- Effect durations count the affected unit's own turns. Effects applied to yourself during your own turn do not tick down at the end of it.
- Debuff land chance = chance * clamp(1 + (ACC - RES) / 100, 0.1, 1.5), limited to 3..97 %. "Resistance" and "Effect Resistance" are the same stat (RES).
- Elements: Fire > Nature(Earth) > Water > Fire. Storm is the special affinity (strong vs Water, weak vs Nature). Light and Dark each have advantage over the other.
  Advantage: +25 % damage, +15 % crit chance, +15 ACC. Disadvantage: -20 % damage, -10 % crit chance, debuffs land at 75 %.
- 2.5D painted sprites are used instead of real 3D models (decision recorded in `docs/DEVELOPMENT.md`).

## Engine layout (`src/game`)
`combat_core` turn manager / meter / targeting lists / `choose` / `autoAct`, `combat_dmg` damage, healing, shields, `combat_fx` ability resolution and the status-effect manager (apply, resist, tick, cleanse, dispel), `combat_passive` triggered passives, `combat_ai` enemy AI (levels 0-3, also used by Auto-battle).
Abilities are `Ability{fx[]}` records loaded from `data/heroes.json|enemies.json|bosses.json`; one engine runs every hero, enemy and boss. `tests/selftest.cpp` covers speed order, stun/sleep skips, extra turns, cooldowns, poison, resistance, elements, boss telegraphs and determinism.
Presentation (`src/ui/screen_battle.cpp`) plays back the events of one resolved turn at a time, so outcomes are identical with animations on, skipped, or in auto-battle.
Settings stored in the save: battle speed, cinematic mode, manual/auto, animation skip.
