# Balance notes
All numbers live in `data/balance.json` and the generated JSON (`tools/gen_content.py`). The sim is deterministic (seeded), 30 steps/s.
Energy: +11 per hit dealt, +6 per hit taken, ultimates fire at full energy (auto or manual). Offline rewards cap at 12 h of idle income at the
current stage rate. Pity and odds are shown in-game on the Odds screen. Balance was tuned only by headless simulation (`tests/balance.cpp`,
`make build/balance`), not by human playtesting; expect rough edges in mid/late progression pacing.
