# Honest limitations
* **Not tested on a TrimUI device.** Everything device-related (rendering speed, audio, controls, PortMaster integration) is unverified.
* **Not true 3D.** Visuals are procedural 2.5D vector characters (polygons via SDL_RenderGeometry or a scanline fallback), layered parallax
  backgrounds, camera zoom/pan/shake. There are no sprite sheets, models or hand-authored art.
* **Animation is template-driven.** Attack animations are per weapon class (stab/shoot/swing) and ultimates are composed from
  class motif x element x faction sigil x per-hero variant (six stages, skippable). Only the vertical-slice heroes were hand-reviewed.
* **Lore and names are template-composed**, not hand-written.
* **Performance (host-measured only, never on the device):** whole-frame cost (draw + `SDL_RenderPresent`, no frame limiter) of a boss battle
  at stage 119 with `--ultdemo` (10 units, ultimates firing, particles), 1280x720, 300 frames, 4-core x86 dev host, SDL 2.30 *software* renderer
  (`ED_PERF=1` prints the numbers): scanline polygon path avg 13.3 ms / max 23.4 ms; `SDL_RenderGeometry` path avg 42.9 ms / max 85.0 ms.
  The software renderer therefore always uses the scanline path. On the device the GLES renderer should use the geometry path, but its speed is
  unmeasured. A Cortex-A53 is much slower than the dev host, so software rendering there is likely too slow; if the frame rate is poor use
  Settings -> cinematic mode "short/off". The in-battle `sim+fx`/`draw` counters only cover command recording (SDL batches work until present).
* Audio is synthesized; it is functional but simple. Music/SFX volumes are separate.
* Balance is simulation-tuned only.
