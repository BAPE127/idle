# Campaign structure and late-game content

The campaign is one linear list of 400 stages (`data/stages.json`), grouped into 25 chapters of exactly
16 stages (`data/chapters.json`). Progress is one counter (`G.cleared`), so old saves keep working: a save with
160 stages cleared simply continues into Act II.

| Act | Chapters | Stages | What it is |
|---|---|---|---|
| I - The Ten Kingdoms | 1-10 | 1-160 | The original campaign. Each guardian drops a Genesis Gem (permanent account bonus). |
| II - The Nightmare Tide | 11-20 | 161-320 | The ten kingdoms again, corrupted: same enemies with a crimson tint, much stronger, with a rule-changing modifier on elites, mini-bosses and every guardian. No new gems; bigger rewards. |
| III - The Outer Reaches | 21-25 | 321-400 | Five new realms (Unwritten Archive, Drowned Stars, First Fire, Mirror Court, Unmaker's Throne), 25 new enemies and 5 new guardians. Stage 400 is the final boss, Nihilos the Unmaker. |

Other fighting areas: Tower (open-ended, deep floors now draw on Outer Reaches enemies), Endless Arena, Boss Hunts,
Faction Trials, and five 60-level Dungeons (Forge of Embers, Vault of Relics, Armory of Ages and the new Crystal Sanctum
for awakening crystals/ascension stones and Essence Wells for faction essence).

## Difficulty and economy past stage 160

* Enemy strength is `exp(stage_k * min(s,159)) * diffAt(s)`; the knots in `balance.json` (`stage_knots`) carry the
  growth past stage 159 (`Balance::stageMul`). Enemy speed/level/accuracy/resist use the flattened `statStage`,
  and gold/exp/idle growth uses `rewardStage` (25% slope after stage 159), otherwise late stages would pay out
  exponentially.
* The Act II/III knots are fitted with `./build/balance fitext`: it builds a fixed Mythic team (no gear, no
  artifacts) at each prestige tier and sets the knots so that tier N tops out at a chosen stage. Check with
  `./build/balance ceiling`. In the current data a prestige-0 Mythic team (ascension 12, awakened) reaches about
  stage 230, tier 2 about 300, tier 4 about 345 and tier 8 about 390; only a prestige-10 team clears the final boss
  with these (gear, artifacts and gems come on top). So the long loop is: push, prestige, rebuild, push further.
* These figures come from simulation only. Real play time has not been measured.

## World map

`Campaign` on the hub now opens the World Map (`src/ui/screen_world.cpp`): ten kingdoms on one continent and the five Outer
Reaches realms as floating islands. The sea and land are painted once into a texture; clouds, ships, birds, caravans on the roads
and each landmark's own animation (smoke, lava, lightning, gears, aurora, bats, whirlpool...) are drawn live. Kingdoms show a
Nightmare Tide haze while their Act II chapter is uncleansed. D-pad moves between locations, A travels to the chapter's stage map,
Y switches a kingdom between Act I and Act II. The chapter stage maps reuse the same landmark as their backdrop.
All of it is procedural drawing (no new art files); it has not been timed on a TrimUI.

## Featured banners (replaces the weekly rotation)
The Limited-Time pool no longer rotates with the device clock (unreliable on an offline handheld). Each Legendary+ hero (rarity 4/5, interleaved) gets a permanent banner. Banner 1 is free; the rest unlock as the campaign is cleared (one every ~12 stages, the last at ~95% of the stages). The player picks any unlocked banner with LEFT/RIGHT on the Featured tab. Pity is kept per banner (`h_lim#<hero>`); old saves keep their other pools' pity, and Limited pity restarts per banner. Selection is saved (`bn`) and clamped to unlocked banners at use.

## Tutorial (How to Play)
`src/ui/screen_tutorial.cpp`. Three parts:
- **First-run intro** on a new game (Welcome: story/goal, controls, first steps).
- **One-time contextual tips**: a screen overrides `Screen::tipTopic()` and the topic opens the first time that screen is shown (battle, summon, forge, heroes, equipment, team, game modes, world map). Seen topics are stored in `G.flags` as `tut_<n>`; `tips_off` disables all tips (Y inside a tip, or X in Menu > How to Play). Saves with 20+ stages cleared never see tips. Scripted/`--open` runs disable tips (set `ED_TIPS=1` to force them for testing).
- **Menu > How to Play** lists every topic for re-reading, and the hub shows a glowing "Next:" goal with a highlighted tile until stage 12 (`tutorialGoal`).
Add a topic by extending `topics()` and, for a one-time tip, overriding `tipTopic()` on the screen.
