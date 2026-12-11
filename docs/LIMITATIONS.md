# Honest limitations
* **Not tested on a TrimUI device.** Everything device-related (rendering speed, audio, controls, PortMaster integration) is unverified.
* **Art:** every hero, enemy and boss is a single AI-generated illustration (`Lykon/dreamshaper-8-lcm`, Stable Diffusion 1.5 + LCM, OpenRAIL-M licence), generated offline on CPU from deterministic per-character prompts (`tools/aigen/`), background-removed with rembg and stored as `data/art/ai/<group>/<id>.png`. Quality is uneven: hands and weapons often drift from the prompt, source resolution is 512x768, and some figures have glowing edges. Each character is one picture, so animation is procedural (breath, sway, lunge, hurt shake, fade), not frame-by-frame.
  Regenerate with `cd tools/aigen && python generate.py heroes <id>...` (about 1 min per image on 4 CPU cores; resumable) and `python recut.py <group>`. The older procedural-rig art (`data/art/heroes|enemies`, `tools/artgen`) is an unused fallback, enabled only with env `ED_RIGS`.
* **Turn-based combat is data-driven, not hand-crafted per hero.** Every hero has a unique, machine-checked ability kit (basic, 2 skills, ultimate, passive; the selftest enforces 120 distinct kits and ultimate structures), but the kits are composed from class/element/faction tables in `tools/kits.py` rather than individually authored, and ability animations/sound effects are shared by animation type (slash, shoot, bolt, ...), element colour and class flourishes. Cinematic ultimates are per class x element x kingdom x hero variant, not bespoke sequences.
* **Boss attack is capped at 8% of the team's average HP** (data/balance.json `boss_atk_cap`), so boss damage scales with the player's own team; only ATK/DEF progress makes bosses relatively easier.
* **"Resistance" and "Effect Resistance" are one stat** (RES). Debuff land chance = chance x clamp(1 + (ACC - RES)/100, 0.1, 1.5).
* **Battle layout:** the two teams face each other left/right on the battlefield; the top of the screen carries the turn-order strip, the enemy roster (name, HP, effect codes) and the boss bar. Balance was tuned only by headless simulation (`tests/balance.cpp calib` / `bosses`), never by a human: campaign stages and the ten Genesis guardians are roughly 60% winnable at the recommended power on auto and ~100% at 1.3x, boss hunts scale steeply by tier (hunt 5 needs about 1.8x power at tier 1), and a few guardian fights are slow (30-40 rounds near the cap).
* **Not true 3D.** Visuals are 2.5D (rigged 2D parts), layered parallax backgrounds, camera zoom/pan/shake.
* **Animation is template-driven.** Attack animations are per weapon class (stab/shoot/swing) and ultimates are composed from
  class motif x element x faction sigil x per-hero variant (six stages, skippable). Only the vertical-slice heroes were hand-reviewed.
* **Lore and names are template-composed**, not hand-written.
* **Performance (host-measured only, never on the device):** whole-frame cost (draw + `SDL_RenderPresent`, no frame limiter) of a boss battle
  at stage 119 with `--ultdemo` (10 units, ultimates firing, particles), 1280x720, 300 frames, 4-core x86 dev host, SDL 2.30 *software* renderer
  (`ED_PERF=1` prints the numbers): avg ~12-15 ms, worst frames 60-80 ms (turn-based battle screen, boss hunt on auto, measured while a background job was also using the CPU) (first frames bake the background cache). `ED_LOWFX=1` (flat characters without
  shading layers) avg ~14.6 ms. In software the scanline polygon path is used because `SDL_RenderGeometry` measured ~3x slower there. On the device the
  GLES renderer should use the geometry path; its speed is unmeasured. A Cortex-A53 is much slower than the dev host, so software rendering there is likely too slow.
  If frame rate is poor, set cinematic mode "short/off" in Settings or launch with `ED_LOWFX=1`.
* Audio is synthesized; it is functional but simple. Music/SFX volumes are separate.
* Balance is simulation-tuned only.
* **Artifacts, healer roles and battle modifiers** (`docs/ARTIFACTS.md`): the 43 artifacts are hand-designed but their numbers were never balance-simulated individually; the modifier-carrying guardians are simulation-tuned only (Zahar-Kesh and Nightveil are the hardest); artifact passives use the generic passive animation (a text popup), not individual effects.
* Old saves keep working: owned artifacts and equipped artifacts are new save fields that default to empty. The previous gear slot named "Artifact" is now called "Trinket".

## Summon presentation

The summon sequence (charge-up orb that shows the rarity colours of a 10-pull, unfolding card with
rarity banner, particles, hit-stop on Epic and above, and a flying-in results grid) is all
procedural 2D drawing and sound reuse -- no new art or audio files. Frame rate on the TrimUI has not been
measured; the particle count is capped at 240.

## Soul Dust (shard bottleneck fix)
Hero shards used to come only from duplicate summons of that specific hero, which made ascension effectively unreachable (an econ-bot with starter heroes stalled at stage 74, ascension 0, for 400 hours). Soul Dust is a universal currency that is spent automatically to cover any hero-shard shortfall. Sources: idle income (4/h plus a stage bonus), summon duplicates, campaign stages, the tower and boss hunts. Simulated result (bot, no gear/artifacts/prestige): stage ~127 and ascension 9 after 400 hours. Pacing is from simulation only; earlier "prestige ceiling" fits assumed ascension 12 and have not been re-run.
After Soul Dust the econ bot's wall moved from stage 74 to about stage 125 (hour 250-400 gains only ~4 stages). Soul Dust piles up unspent (14k at hour 400) while the team's faction essence (single digits) and awakening crystals (2-3) run out, so **faction essence and crystals are now the ascension/awakening bottleneck**. Not yet retuned. All earlier "prestige ceiling" / "stage N needs level L" figures assumed ascension 12 and awakening x3, which are withdrawn until re-fitted.

Update: other kingdoms' essence now converts 2:1 into a short faction essence (spent own first, then largest stock). Idle crystals are 1 per 2h (was 4h) and campaign bosses/minis give more. Econ bot (no gear/artifacts/prestige): stage 140, ascension 11 at hour 400 (was 127 / 9); stones, essence and crystals are now actually consumed rather than one resource stalling. Awakening 2 (30 crystals per hero) is still slow.

Soul Dust retune: income cut roughly 5x (idle 1.2/h + 0.08 per reward-stage, stages/tower/hunts/duplicates reduced). Econ bot reaches the same stage 140 / ascension 11 at hour 400 but ends with ~3k Soul Dust unspent instead of ~15k; the remainder is mostly awakening shards waiting on crystals. A player ascending many heroes will drain it faster than the 5-hero bot.

## Ledger Pantheon

* The eleven Ledger heroes are fantasy stylisations built from role and personality notes. Their kits are hand-written but only simulated, never played by a human, and balance comes from `./build/balance ledger`.
* The rarity ladder tops out at Ascended, so there is no separate "Pantheon" rarity for Oberweisar; he is an Ascended with a much lower pull weight.
* Weapons are item names and icons, not unique models. All Ledger art is AI-generated and subject to the same quality caveats as the rest (hands, weapons and props drift from the prompt).
* The Ledger Realm is 24 levels and 5 runs a day. It has no story screens.
