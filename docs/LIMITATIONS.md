# Honest limitations
* **Not tested on a TrimUI device.** Everything device-related (rendering speed, audio, controls, PortMaster integration) is unverified.
* **Art direction:** the look is inspired by polished mobile idle-RPG art (ink outlines, cel shading, bright arched-hall battlefields, ornate showcase screen) but every shape is original and procedural; it is far simpler than hand-painted art. Characters are built from smooth polygons with an outline, shadow tone, lit core and glint; faces are stylised and small.
* **Character art is generated, not hand-painted.** All 120 heroes, 50 enemies and 15 bosses are drawn by an offline Python generator (`tools/artgen/`, PIL + numpy; supersampled, lit with normals, rim light and outlines)
  into per-character part atlases (`data/art/heroes|enemies/*.png` + `.json` skeleton). The game poses the parts at runtime (`src/ui/rig.cpp`). Races/body plans (humans, lion/wolf-folk, demons, vampires, elves, dryads, golems, cyborgs, minotaurs,
  angels, nagas, tentacle horrors...) are assigned from faction + class + a hash of the hero id; rarity 5-6 add wings, halos, flame crowns and extra arms. Quality is well below hand-painted AFK-Arena art, faces are simple, and some
  combinations are less convincing than others. Old procedural drawing remains as a fallback if an atlas is missing. Regenerate with `python3 tools/artgen/heroes_gen.py && python3 tools/artgen/enemies_gen.py` (about 5 min).
* **Not true 3D.** Visuals are 2.5D (rigged 2D parts), layered parallax backgrounds, camera zoom/pan/shake.
* **Animation is template-driven.** Attack animations are per weapon class (stab/shoot/swing) and ultimates are composed from
  class motif x element x faction sigil x per-hero variant (six stages, skippable). Only the vertical-slice heroes were hand-reviewed.
* **Lore and names are template-composed**, not hand-written.
* **Performance (host-measured only, never on the device):** whole-frame cost (draw + `SDL_RenderPresent`, no frame limiter) of a boss battle
  at stage 119 with `--ultdemo` (10 units, ultimates firing, particles), 1280x720, 300 frames, 4-core x86 dev host, SDL 2.30 *software* renderer
  (`ED_PERF=1` prints the numbers): avg ~15 ms, worst frames 60-80 ms (first frames bake the background cache). `ED_LOWFX=1` (flat characters without
  shading layers) avg ~14.6 ms. In software the scanline polygon path is used because `SDL_RenderGeometry` measured ~3x slower there. On the device the
  GLES renderer should use the geometry path; its speed is unmeasured. A Cortex-A53 is much slower than the dev host, so software rendering there is likely too slow.
  If frame rate is poor, set cinematic mode "short/off" in Settings or launch with `ED_LOWFX=1`.
* Audio is synthesized; it is functional but simple. Music/SFX volumes are separate.
* Balance is simulation-tuned only.
