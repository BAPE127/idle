# Eternal Dominion

An original idle fantasy RPG for the TrimUI Smart Pro S (PortMaster), written in C++17 / SDL2.
1280x720, controller-only, fully offline, no third-party art or audio (character art is AI-generated offline with tools/aigen, audio is synthesised at runtime).

**Status — please read:** the game builds, passes its self-tests and was exercised on a Linux host (software renderer, screenshots
reviewed) and the aarch64 binary was linked against an old-glibc sysroot. **It has not been run on a real TrimUI device.**
See `docs/LIMITATIONS.md` and `docs/TESTING.md`.

## The story
In the First Age the gods of the **Pantheon** sang the world into being from a single living jewel, the Worldheart. Their war, the Sundering, shattered it into
ten **Genesis Gems**, and each fell into a mortal kingdom that grew strange around it: golden Solhaven, the Elderwild Court, the Sultanate of Zahar-Kesh,
the Cinderdeep Clans, the Frostmarch Jarldom, drowned Tidehollow, the Cogspire Republic, the Stormcrest Aeries, the Nightveil Court and the Hollowdeep.
The world is slowly unmaking itself without its heart. As a Gem-Seeker you gather heroes from every kingdom (and the gods themselves), defeat each
kingdom's corrupted guardian and carry the ten gems home. Each recovered gem grants a permanent account-wide bonus. The lore bible lives in `tools/lore.py`.

## Content
120 heroes (8 classes, 11 factions - ten kingdoms and the Pantheon, 7 rarities, 6 elements), 50 enemies, 15 bosses, 208 equipment pieces (100+ weapons, 100+ armor/accessories),
A 400-stage campaign in three acts (25 chapters of 16 stages): Act I the ten kingdoms (160 stages), Act II the Nightmare Tide (the ten kingdoms again, corrupted, 160 stages) and Act III the Outer Reaches (five new realms, 80 stages); plus Tower, Endless Arena, Boss Hunts, Faction Trials, five Dungeons (60 levels each) and Daily Challenges. See docs/CONTENT.md.
5 hero summon pools, 4 equipment pools (pity, 10-pull guarantees, odds screen, history, duplicate conversion).
Turn-based battles (speed turn meter, 4 abilities + passive per hero, 31 status effects, elements, boss phases; manual or auto, 1x/2x/3x, animation skip), offline rewards (12 h cap, welcome-back screen), level / ascension / awakening / prestige ("Eternity Perks").

## Controls
D-pad/left stick move · A confirm · B back · X/Y context actions (shown in the footer of every screen) · L/R switch tabs / pages ·
SELECT team editor (hub) / cinematic mode (battle) · START menu (profile, stats, achievements, perks, settings, save, quit).
In battle (manual): D-pad picks Basic / Skill 1 / Skill 2 / Ultimate / Defend, A selects and then confirms the target (AoE and heal-all show every affected unit with a damage/heal estimate first),
B goes back (or offers Retreat), X inspects any unit's stats and effects, Y cycles speed 1x/2x/3x, R toggles animation skip, START toggles Auto-battle, in Auto L skips the whole battle, SELECT cycles cinematic ultimates (full/short/off), A skips a cinematic or the current turn's animation.
The strip at the top is the turn order (next 8 actors); the combat rules are summarised in `docs/TURNBASED.md`.
A/B and X/Y can be swapped in Settings.

## Build
```
make            # host build (needs SDL2 dev, g++ >= 9)       make test  # run self-tests
make arm64      # cross build (needs aarch64-linux-gnu-g++ and tools/mk_sysroot.sh sysroot)
tools/package.sh   # -> dist/eternaldominion.zip (PortMaster layout)
```
Content is generated: `python3 tools/gen_content.py` rewrites `data/*.json` (already committed).
Artifacts, healer roles and battle modifiers: `docs/ARTIFACTS.md`.

More: `docs/DEVELOPMENT.md`, `docs/INSTALL.md`, `docs/TESTING.md`, `docs/BALANCE.md`, `docs/LIMITATIONS.md`.
