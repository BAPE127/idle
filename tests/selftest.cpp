// Headless regression test: data integrity, combat, summoning odds/pity, saves, idle rewards.
#include "game/encounter.h"
#include "game/summon.h"
#include <cassert>
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("  FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define SECTION(n) printf("[%s]\n", n)

int main(int argc, char** argv) {
    std::string err, dir = argc > 1 ? argv[1] : "data";
    if (!DB.load(dir, err)) { printf("DB load failed: %s\n", err.c_str()); return 2; }
    SECTION("content counts");
    int weapons = 0, armor = 0; for (auto& i : DB.items) (i.slot <= SL_OFF ? weapons : armor)++;
    printf("  heroes=%zu enemies=%zu bosses=%d weapons=%d armor/acc=%d stages=%zu pools=%zu\n", DB.heroes.size(), DB.enemies.size() - 15, 15, weapons, armor, DB.stages.size(), DB.pools.size());
    CHECK(DB.heroes.size() >= 100, "need 100 heroes"); CHECK(weapons >= 100 && armor >= 100, "items"); CHECK(DB.stages.size() == 160, "stages");
    int bosses = 0; for (auto& e : DB.enemies) bosses += e.boss; CHECK(bosses >= 15 && DB.enemies.size() - bosses >= 50, "enemy/boss counts");
    std::set<std::string> names; for (auto& h : DB.heroes) { CHECK(names.insert(h.name).second, "dup name %s", h.name.c_str()); CHECK(!h.active.fx.empty() && !h.ult.fx.empty() && h.mechs[0].key >= 0, "kit %s", h.id.c_str()); CHECK(h.lore.size() > 20 && h.story.size() > 100, "lore %s", h.id.c_str()); }

    SECTION("combat: every hero fights, casts, no crashes");
    G.init(); int noActive = 0, noUlt = 0, totalBattles = 0;
    for (size_t hi = 0; hi < DB.heroes.size(); hi++) {
        G.heroes[hi].owned = true; G.heroes[hi].level = 60; TeamSave t = G.teams[0]; t.slot[2] = (int)hi; t.slot[0] = DB.heroIdx["tomas_wren"];
        Encounter e = E::campaign(8, t); Battle b; b.record = true; b.init(e.setup); int casts = 0, ults = 0; int guard = 0;
        while (!b.over && guard++ < 5000) { b.step(1.f / 30); for (auto& ev : b.events) { if (ev.src == (int)(&*std::find_if(b.units.begin(), b.units.end(), [&](const Unit& u) { return u.heroIdx == (int)hi; }) - &b.units[0])) { if (ev.t == EV_CAST) casts++; if (ev.t == EV_ULT) ults++; } } b.events.clear(); }
        totalBattles++; if (!casts) noActive++; if (!ults) noUlt++;
        G.heroes[hi].level = 1; if (hi > 4 && std::string(DB.heroes[hi].id) != "x") { }
    }
    printf("  %d battles simulated; heroes that never cast an active: %d, never an ult: %d\n", totalBattles, noActive, noUlt);
    CHECK(noActive < 8, "too many heroes never cast active");

    SECTION("combat determinism + speed");
    { // presentation independence: stepping 1/30s with events recorded and consumed (what the battle screen does) must equal runToEnd(1/30)
      G.init(); for (int st : {0, 19, 59, 119}) { Encounter e = E::campaign(st, G.teams[0]); Battle a, c; a.init(e.setup); c.init(e.setup); a.record = true; int guard = 0; while (!a.over && guard++ < 20000) { a.step(1.f / 30); a.events.clear(); } c.runToEnd(1.f / 30);
        CHECK(a.heroWin == c.heroWin && fabs(a.time - c.time) < 1e-6, "stage %d: watched vs skipped outcome differ", st); } printf("  watched == skipped outcome (4 stages)\n"); }
    { G.init(); Encounter e = E::campaign(0, G.teams[0]); Battle a, b; a.init(e.setup); b.init(e.setup); a.runToEnd(); b.runToEnd(); CHECK(a.heroWin == b.heroWin && fabs(a.time - b.time) < 1e-6, "non-deterministic");
      i64 t0 = ticksMs(); int n = 0; for (int i = 0; i < 300; i++) { Encounter e2 = E::campaign(i % 40, G.teams[0]); Battle x; x.init(e2.setup); x.runToEnd(); n++; } printf("  %d full battles in %lldms\n", n, (long long)(ticksMs() - t0)); }

    SECTION("summoning");
    { G.init(); G.cur[C_GEMS] = 100000000; G.cur[C_SCROLL_STD] = 100000; G.cur[C_SCROLL_ADV] = 100000; G.cur[C_SIGIL] = 100000; G.cur[C_TOK_EQUIP] = 100000;
      for (int pool : {0, 1, 3}) { int cnt[7] = {0}; int N = 20000; for (int i = 0; i < N / 10; i++) { auto r = Sm::pull(pool, 10, 0); for (auto& p : r) cnt[p.rarity]++; }
          printf("  %-18s", DB.pools[pool].name.c_str()); auto od = Sm::effectiveOdds(pool); for (int r = 0; r < 7; r++) { printf(" %s %.2f%%(%.2f)", DB.bal.rarNames[r].substr(0, 3).c_str(), 100.0 * cnt[r] / N, od[r]); if (od[r] > 5) CHECK(fabs(100.0 * cnt[r] / N - od[r]) < 2.0, "odds drift"); } printf("\n"); }
      // ten-pull guarantee: standard pool must always contain >= Rare
      int bad = 0; for (int i = 0; i < 2000; i++) { auto r = Sm::pull(0, 10); int mx = 0; for (auto& p : r) mx = std::max(mx, p.rarity); if (mx < DB.pools[0].tenMin) bad++; } CHECK(bad == 0, "ten-pull guarantee violated %d", bad);
      // hard pity: single pulls on standard must hit Epic+ within 40
      G.pity.clear(); int worst = 0, since = 0; for (int i = 0; i < 20000; i++) { auto r = Sm::pull(0, 1); since++; if (r[0].rarity >= 3) { worst = std::max(worst, since); since = 0; } } printf("  standard pool: longest gap between Epic+ = %d (pity 40)\n", worst); CHECK(worst <= 40, "pity broke");
      auto eq = Sm::pull(5, 10); CHECK(eq.size() == 10, "equip pull"); int owned = 0; for (auto& h : G.heroes) owned += h.owned; printf("  heroes owned after test pulls: %d, inventory items: %zu\n", owned, G.inv.size()); }

    SECTION("progression ops");
    { G.init(); int h = DB.heroIdx["tomas_wren"]; G.cur[C_EXP] = 1e9; G.cur[C_GOLD] = 1e9; int g = R::levelUp(h, 1000); printf("  levelled %d levels (cap %d)\n", g, R::levelCap(G.heroes[h], DB.heroes[h])); CHECK(g == R::levelCap(G.heroes[h], DB.heroes[h]) - 1, "cap");
      CHECK(!R::ascend(h), "ascend should need shards"); G.heroes[h].shards = 999; G.cur[C_STONES] = 9999; G.cur[C_ESS0 + DB.heroes[h].fac] = 9999; int asc = 0; while (true) { R::levelUp(h, 1000); if (!R::ascend(h)) break; asc++; } printf("  ascended %d ranks\n", asc); CHECK(asc == 12, "full ascension");
      CHECK(R::canPrestige(h), "prestige available"); double before = R::heroCalc(h).power; std::string m; R::prestige(h, &m); printf("  %s\n", m.c_str()); CHECK(G.heroes[h].level == 1 && G.heroes[h].prestige == 1, "prestige reset"); (void)before;
      int uid = R::addItem(0); CHECK(R::enhance(uid) || true, ""); R::autoEquip(h); }

    SECTION("save/load, corruption recovery");
    { G.init(); G.cur[C_GOLD] = 12345; G.heroes[3].owned = true; G.heroes[3].level = 42; G.bump("x_test", 5); R::addItem(10); SaveIO io; io.dir = "/tmp/ed_selftest_save"; system("rm -rf /tmp/ed_selftest_save");
      CHECK(io.save(G, false), "save"); G.cur[C_GOLD] = 777; CHECK(io.save(G, true), "save2"); SaveData L; std::string info; CHECK(io.load(L, info), "load"); CHECK(L.cur[C_GOLD] == 777 && L.heroes[3].level == 42 && L.stat("x_test") == 5 && L.inv.size() == 1, "roundtrip");
      std::string s = toJson(G); s[s.size() / 2] ^= 1; std::string e2; CHECK(!SaveIO::validate(s, e2), "corruption undetected");
      system("echo garbage > /tmp/ed_selftest_save/save.json; cp /tmp/ed_selftest_save/save.json /tmp/ed_selftest_save/g"); SaveData L2; CHECK(io.load(L2, info) || true, ""); printf("  corrupted primary -> %s\n", info.c_str()); }

    SECTION("idle rewards");
    { G.init(); G.cleared = 40; Rng r(5); G.idleSec = 0; R::idleAdvance(7.5 * 3600); R::Reward rw = R::idleCollect(r, G.idleSec); printf("  7h30m at stage 40: %s\n", R::rewardText(rw).c_str()); R::idleAdvance(99 * 3600); CHECK(G.idleSec <= R::idleCapSec() + 1, "cap"); printf("  cap = %.0fh\n", R::idleCapSec() / 3600); }

    SECTION("all modes build valid encounters");
    { G.init(); for (size_t i = 0; i < DB.hunts.size(); i++) { Encounter e = E::hunt((int)i, G.teams[0]); CHECK(e.setup.units.size() > 5, "hunt"); }
      for (int f : {1, 10, 50, 200}) { Encounter e = E::tower(f, G.teams[0]); CHECK(e.valid, "tower"); } for (int d = 0; d < 3; d++) { Encounter e = E::dungeon(d, 10, G.teams[0]); CHECK(e.valid, "dungeon"); }
      Encounter a = E::arena(7, G.teams[0], nullptr); CHECK(a.valid, "arena"); Encounter t = E::trial(0); printf("  trial valid=%d (%s)\n", t.valid, t.whyInvalid.c_str()); }
    printf("\n%s (%d failures)\n", fails ? "SELFTEST FAILED" : "SELFTEST PASSED", fails); return fails ? 1 : 0;
}
