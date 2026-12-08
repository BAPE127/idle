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
`make arm64` produces an ELF with max GLIBC 2.29 symbol versions. A qemu-user smoke run of the selftest with SDL dummy drivers is the only
non-host execution done. **No test on real TrimUI hardware has been done**: display, GLES renderer, audio device, button mapping, thermals,
and real frame rate are unverified. Please follow the checklist: boots -> hub visible -> every button works -> battle 1x/3x frame rate ->
ultimate cinematic -> summon reveal -> save/quit/relaunch -> offline reward after suspend.
