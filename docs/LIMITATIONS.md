# Honest limitations
* **Not tested on a TrimUI device.** Everything device-related (rendering speed, audio, controls, PortMaster integration) is unverified.
* **Art direction:** the look is inspired by polished mobile idle-RPG art (ink outlines, cel shading, bright arched-hall battlefields, ornate showcase screen) but every shape is original and procedural; it is far simpler than hand-painted art. Characters are built from smooth polygons with an outline, shadow tone, lit core and glint; faces are stylised and small.
* **Not true 3D.** Visuals are procedural 2.5D vector characters (polygons via SDL_RenderGeometry or a scanline fallback), layered parallax
  backgrounds, camera zoom/pan/shake. There are no sprite sheets, models or hand-authored art.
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
