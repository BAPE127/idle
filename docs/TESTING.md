# Testing
## Automated (host)
`make test` runs `tests/selftest.cpp`: data integrity (counts, references), save round-trip/backup/corruption recovery, summon odds and pity,
equipment ops, offline-reward cap, mode encounter validity, and a *watched-vs-skipped* determinism check on stages 0/19/59/119
(battle outcomes are identical whether or not hit-stop / cinematics run, because presentation only decides when the fixed 1/30 s sim steps).
## Developer flags
`--open <screen>`, `--cleared N`, `--ultdemo`, `--script "A,DOWN,W30,Sname"` + `--shots dir` (BMP screenshots), `--software`, `--no-audio`, `-v`.
Settings -> show FPS displays frame/sim/draw time counters in battle.
## Fuzz
Random button-sequence scripts (`--script`) were run against the host build to look for crashes (see limitations for coverage).
## aarch64
`make arm64` produces an ELF whose highest GLIBC symbol version is 2.29 (target firmware: 2.31). The qemu-user runs used SDL dummy drivers and *stubbed*
X11/Wayland/Pulse libraries with an LD_PRELOAD stub, so they can only show that the binary loads and runs, not that real video/audio works.
Status of those runs: a full `selftest` under qemu did not finish within 25 minutes (emulation is far too slow for the balance simulation), so
**the arm64 selftest result is unknown**; the exception-handling shim (`_dl_find_object`) is therefore *not* verified by it. See the result of the
arm64 game smoke run in the notes you were given with the package, if any; otherwise treat the arm64 build as unverified.
**No test on real TrimUI hardware has been done**: display, GLES renderer, audio device, button mapping, thermals and real frame rate are unverified.
Checklist for the first device run: boots -> hub visible -> every button works -> battle at 1x/3x frame rate -> ultimate cinematic -> summon reveal ->
save/quit/relaunch -> offline reward after suspend. Env switches: `ED_PERF=1` (frame-cost stats on exit), `ED_LOWFX=1` (flat characters), `ED_SOFTWARE=1` (launcher).

## Text-overlap and layout checks

- `--textcheck` (with `S<name>` script screenshots) prints `OVERLAP`, `OFFSCREEN` and a per-shot issue
  count. It cannot see text hidden under panel backdrops, and battle shots show transient false
  positives (floating numbers vs status badges).
- `ED_DESCCHECK=1 ./build/eternaldominion` prints every ability/artifact description that needs more
  lines than the battle command panel (770 px, size 14, 4 lines) or inspect panel (3 lines) allows.
- Dev env vars: `ED_OWNALL` (all heroes/artifacts), `ED_DEVLV` (team level 300), `ED_DEVART` (equip
  artifacts). Script tokens are comma separated: `W30,A,Sshot`.

## Balance tool modes for the 400-stage campaign

`./build/balance ceiling` prints the furthest stage a fixed Mythic team (no gear, no artifacts) beats at each prestige tier;
`fitext` re-fits the Act II/III difficulty knots to the target ceilings; `guardtiers` lists the prestige tier needed to beat
each guardian versus the stages just before it. All are simulation only; none replaces play-testing.

## Running the arm64 build under qemu

`qemu-user` can run the cross-built selftest without a device: build a stub `libSDL2-2.0.so.0` that defines every `SDL_*` symbol the binary needs (as no-op functions), then

```bash
qemu-aarch64 -L /usr/aarch64-linux-gnu -E LD_LIBRARY_PATH=/tmp/stub2 build-arm64/selftest data
```

This takes about 30 seconds and caught a hang that never shows on x86: the glibc compatibility shim `__isoc23_strtoull` called `strtoull`, which the newer headers redirect straight back to the shim, so the first number the JSON parser read looped forever on the device.

Run it twice: once with `-L /usr/aarch64-linux-gnu` (the host's newer glibc) and once with `-L $PWD/sysroot-arm64` (the device's glibc 2.31). Only the second run catches the second device bug: the binary was linked with the host's newer `crt1.o`, whose `_start` hands no init function to `__libc_start_main`. glibc 2.31 then never runs the program's static constructors, so every global `std::map` stayed zero-filled and the first insert segfaulted. The Makefile now passes `-B$(SYSROOT)/usr/lib/aarch64-linux-gnu/` so the sysroot's own `crt1.o` is used.
