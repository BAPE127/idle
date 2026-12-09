# Balance notes
All numbers live in `data/balance.json` and the generated JSON (`tools/gen_content.py`). The turn-based sim is deterministic (seeded; `docs/TURNBASED.md`); a battle is capped at 40 rounds (hunts 30).
Energy builds from acting and being hit; an ultimate needs 100 energy and is chosen by the player (manual) or by the AI (auto). Offline rewards cap at 12 h of idle income at the
current stage rate. Pity and odds are shown in-game on the Odds screen. Balance was tuned only by headless simulation (`tests/balance.cpp`,
`make build/balance`), not by human playtesting; expect rough edges in mid/late progression pacing.
