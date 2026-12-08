# Eternal Dominion

An original idle fantasy RPG for the TrimUI Smart Pro S (PortMaster), written in C++17 / SDL2.
1280x720, controller-only, fully offline, no external art or audio (everything is generated procedurally).

**Status — please read:** the game builds, passes its self-tests and was exercised on a Linux host (software renderer, screenshots
reviewed) and the aarch64 binary was linked against an old-glibc sysroot. **It has not been run on a real TrimUI device.**
See `docs/LIMITATIONS.md` and `docs/TESTING.md`.

## Content
120 heroes (8 classes, 6 factions, 7 rarities, 6 elements), 50 enemies, 15 bosses, 208 equipment pieces (100+ weapons, 100+ armor/accessories),
8 regions, 160 campaign stages; Tower, Endless Arena, Boss Hunts, Faction Trials, Equipment Dungeons, Daily Challenges.
5 hero summon pools, 4 equipment pools (pity, 10-pull guarantees, odds screen, history, duplicate conversion).
Idle battles (1x/2x/3x, skip), offline rewards (12 h cap, welcome-back screen), level / ascension / awakening / prestige ("Eternity Perks").

## Controls
D-pad/left stick move · A confirm · B back · X/Y context actions (shown in the footer of every screen) · L/R switch tabs / pages ·
SELECT team editor (hub) / cinematic mode (battle) · START menu (profile, stats, achievements, perks, settings, save, quit).
In battle: manual-ultimate mode (Settings) lets L/R choose a hero and X fire the ultimate; A skips a cinematic.
A/B and X/Y can be swapped in Settings.

## Build
```
make            # host build (needs SDL2 dev, g++ >= 9)       make test  # run self-tests
make arm64      # cross build (needs aarch64-linux-gnu-g++ and tools/mk_sysroot.sh sysroot)
tools/package.sh   # -> dist/eternaldominion.zip (PortMaster layout)
```
Content is generated: `python3 tools/gen_content.py` rewrites `data/*.json` (already committed).
More: `docs/DEVELOPMENT.md`, `docs/INSTALL.md`, `docs/TESTING.md`, `docs/BALANCE.md`, `docs/LIMITATIONS.md`.
