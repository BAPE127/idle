# Development
Layout: `src/core` (gfx, audio, input, util, glibc_compat), `src/data` (JSON database), `src/game` (combat sim, rules, summon, encounters, save),
`src/ui` (screens, character drawing, VFX, battlefield), `tools` (content generator, font, sysroot, packaging), `tests`.
Rules: sim code never touches presentation; presentation only reads sim state and schedules when to step it. UI is data-driven from `data/*.json`.
Cross-compile: `tools/mk_sysroot.sh` builds a Debian bullseye (glibc 2.31) arm64 sysroot (SDL2 2.0.14). `src/core/gfx.cpp` resolves
`SDL_RenderGeometry` at runtime; `src/core/glibc_compat.cpp` supplies a few newer-glibc symbols that GCC 13's static runtime references.
Adding content: edit `tools/gen_content.py` / `tools/builders.py`, run it, run `make test`.
