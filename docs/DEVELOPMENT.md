# Development
Layout: `src/core` (gfx, audio, input, util, glibc_compat), `src/data` (JSON database), `src/game` (turn-based combat engine - see `docs/TURNBASED.md` -, rules, summon, encounters, save),
`src/ui` (screens, character drawing, VFX, battlefield), `tools` (content generator, font, sysroot, packaging), `tests`.
Rules: sim code never touches presentation; presentation only reads sim state and schedules when to step it. UI is data-driven from `data/*.json`.
Cross-compile: `tools/mk_sysroot.sh` builds a Debian bullseye (glibc 2.31) arm64 sysroot (SDL2 2.0.14). `src/core/gfx.cpp` resolves
`SDL_RenderGeometry` at runtime; `src/core/glibc_compat.cpp` supplies a few newer-glibc symbols that GCC 13's static runtime references.
Adding content: edit `tools/gen_content.py` / `tools/builders.py`, run it, run `make test`.

## Character art pipeline
AI sprites: `tools/aigen/` (`prompts.py`, `generate.py`, `recut.py`; needs torch+diffusers+rembg) produces `data/art/ai/*`; runtime in `src/ui/sprite.cpp`. Legacy procedural rigs: `tools/artgen/` (Python 3, Pillow, numpy): `engine.py` (lit-polygon painter), `rig.py`/`rig2.py` (materials, weapons, torso/leg/head builders), `build.py` (character assembly, `compose_preview`),
`heroes_gen.py` / `enemies_gen.py` (map data/*.json to specs and export `data/art/<group>/<id>.png|json`). Preview any hero: `python3 tools/artgen/heroes_gen.py <hero_id>` then view the atlas.
Runtime: `src/ui/rig.cpp` loads atlas + skeleton (stb_image, LRU of 28 textures), composes the parent chain, animates by role (idle/attack/cast/hurt/victory/death) and draws with `SDL_RenderCopyExF`.
