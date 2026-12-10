# Balance notes
All numbers live in `data/balance.json` and the generated JSON (`tools/gen_content.py`). The turn-based sim is deterministic (seeded; `docs/TURNBASED.md`); a battle is capped at 40 rounds (hunts 30).
Energy builds from acting and being hit; an ultimate needs 100 energy and is chosen by the player (manual) or by the AI (auto). Offline rewards cap at 12 h of idle income at the
current stage rate. Pity and odds are shown in-game on the Odds screen. Balance was tuned only by headless simulation (`tests/balance.cpp`,
`make build/balance`), not by human playtesting; expect rough edges in mid/late progression pacing.

## Difficulty curve (campaign, tower, arena, trials, dungeons)

Enemy strength is `exp(stageK * s) * stage_diff(s)`, where `stage_diff` is a 21-knot list in
`data/balance.json` (stages 0, 8, ..., 152, 159; linear interpolation, `Balance::diffAt`). Boss hunts
are tuned separately (`boss_hp`, `boss_atk`, ...) and do NOT use the curve.

Design target: the uniform starter-team level needed to win a stage is about
`1 + 219 * (s / 159)^2` -- stages 1-17 are won at level 1 (easy), stage 41 needs about level 16,
stage 89 about 67, stage 137 about 158 and stage 160 about 228.

Re-tune with `CURVE_POW=2 CURVE_MAX=220 ./build/balance curve`: it finds the minimum starter-team
level that wins each stage (>= 90% of 10 seeds) and suggests knot values; paste them into
`STAGE_DIFF` in `tools/gen_content.py` and regenerate.

Results (simulation only, starter team, no artifacts, never played by a human): guardians win
about 76 / 99 / 100 / 100% at 0.8 / 1.0 / 1.3 / 1.8x recommended power; hunts 1-4 at tier 1 are
winnable, hunt 5 needs far more power. The economy bot (no ascension) reaches stage 47 at hour 10
and stage 61 at hour 21, then walls without ascension.

## Soul Dust
Universal currency that covers missing hero shards 1:1 when paying ascension/awakening costs (hero shards are spent first). Sources: idle (`soul_per_hr`), summon duplicates, campaign, tower, hunts.
