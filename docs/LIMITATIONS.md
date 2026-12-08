# Honest limitations
* **Not tested on a TrimUI device.** Everything device-related (rendering speed, audio, controls, PortMaster integration) is unverified.
* **Not true 3D.** Visuals are procedural 2.5D vector characters (polygons via SDL_RenderGeometry or a scanline fallback), layered parallax
  backgrounds, camera zoom/pan/shake. There are no sprite sheets, models or hand-authored art.
* **Animation is template-driven.** Attack animations are per weapon class (stab/shoot/swing) and ultimates are composed from
  class motif x element x faction sigil x per-hero variant (six stages, skippable). Only the vertical-slice heroes were hand-reviewed.
* **Lore and names are template-composed**, not hand-written.
* **Performance:** on the 4-core dev host with SDL's *software* renderer a worst-case battle (10 units, ultimate, particles, 720p) costs roughly
  35 ms/frame (measured as wall time of scripted runs, includes startup). Hardware-accelerated rendering on the device should be much faster but is unmeasured;
  if it is too slow, use Settings -> cinematic mode "short/off".
* Audio is synthesized; it is functional but simple. Music/SFX volumes are separate.
* Balance is simulation-tuned only.
