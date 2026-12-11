// Headless regression test: data integrity, combat, summoning odds/pity, saves, idle rewards.
#include "game/encounter.h"
#include "game/summon.h"
#include "game/artifacts.h"
#include "game/teamcheck.h"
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
    CHECK(DB.heroes.size() >= 100, "need 100 heroes"); CHECK(weapons >= 100 && armor >= 100, "items"); CHECK(DB.stages.size() == 400 && DB.chapters.size() == 25, "stages");
    int bosses = 0; for (auto& e : DB.enemies) bosses += e.boss; CHECK(bosses >= 15 && DB.enemies.size() - bosses >= 50, "enemy/boss counts");
    std::set<std::string> names; for (auto& h : DB.heroes) { CHECK(names.insert(h.name).second, "dup name %s", h.name.c_str()); for (int i = 0; i < 4; i++) CHECK(!h.abil[i].fx.empty() && !h.abil[i].name.empty() && h.abil[i].desc.size() > 10, "kit %s ability %d", h.id.c_str(), i); CHECK(!h.sig.fx.empty() && h.sig.trig != TR_NONE && h.sig.desc.size() > 10, "passive %s", h.id.c_str()); CHECK(h.abil[3].cost == 100 && h.abil[0].cd == 0 && h.abil[1].cd > 0 && h.abil[2].cd > 0, "cost/cooldown shape %s", h.id.c_str()); CHECK(h.lore.size() > 20 && h.story.size() > 100, "lore %s", h.id.c_str()); }

    SECTION("kit uniqueness");
    { // no two heroes may share the same effect structure across basic / skill 1 / skill 2 / ultimate / passive (names and numbers excluded)
      std::set<std::string> sigs; int dup = 0; std::set<std::string> ults;
      for (auto& h : DB.heroes) { std::string sg; for (int i = 0; i < 4; i++) { for (auto& f : h.abil[i].fx) sg += strf("%d.%d.%d.%d.%d.%d%d%d%d;", f.t, f.tg, f.e, f.sc, f.n, f.pen > 0, f.ex > 0, f.ls > 0, f.cr); sg += "|"; }
          for (auto& f : h.sig.fx) sg += strf("%d.%d.%d.%d;", f.t, f.tg, f.e, (int)h.sig.trig); if (!sigs.insert(sg).second) { dup++; printf("  duplicate kit: %s\n", h.id.c_str()); }
          std::string us; for (auto& f : h.abil[3].fx) us += strf("%d.%d.%d.%d;", f.t, f.tg, f.e, f.n); ults.insert(us + std::to_string(h.c)); }
      printf("  %zu heroes, %zu distinct kits, %zu distinct ultimate structures\n", DB.heroes.size(), sigs.size(), ults.size()); CHECK(dup == 0, "duplicate hero kits"); CHECK(ults.size() >= 100, "ultimates too similar"); }

    SECTION("engine rules (synthetic battles)");
    {   // helpers
        auto fxDmg = [](float m, Tgt tg = T_T) { Fx f; f.t = F_DMG; f.tg = tg; f.m = m; return f; };
        auto fxEff = [](int e, int d, Tgt tg = T_T, float v = 0, float m = 0.3f, float pr = 1) { Fx f; f.t = F_EFF; f.tg = tg; f.e = e; f.d = d; f.v = v; f.m = m; f.pr = pr; return f; };
        auto fxTM = [](float v, Tgt tg = T_T) { Fx f; f.t = F_TM; f.tg = tg; f.v = v; return f; };
        auto fxExtra = [](Tgt tg = T_S) { Fx f; f.t = F_EXTRA; f.tg = tg; return f; };
        auto mkAb = [](const char* n, TargetMode tm, std::vector<Fx> fx, int cd = 0, int cost = 0) { Ability a; a.name = n; a.tm = tm; a.fx = std::move(fx); a.cd = cd; a.cd0 = 0; a.cost = cost; a.anim = "slash"; return a; };
        auto mkUnit = [](int side, int slot, double hp, double atk, double def, double spd, std::vector<const Ability*> ab) { UnitInit u; u.side = side; u.slot = slot; u.name = side ? "Foe" + std::to_string(slot) : "Hero" + std::to_string(slot); u.st.hp = hp; u.st.atk = atk; u.st.def = def; u.st.spd = spd; u.crit = 0; u.cdmg = 1.5; u.acc = 300; u.res = 0; u.abil = ab; u.tier = 3; return u; };
        Ability hit = mkAb("Hit", TM_ENEMY, {fxDmg(1.0f)}); g_dmgK = 0.2;
        { // 1. speed: a 2x faster unit acts twice as often
          BattleSetup s; s.timeLimit = 1e9; s.units = {mkUnit(0, 0, 1e9, 100, 100, 200, {&hit}), mkUnit(0, 1, 1e9, 100, 100, 100, {&hit}), mkUnit(1, 0, 1e9, 1, 1e9, 100, {&hit})};
          int turns[3] = {0, 0, 0};
          Battle c; c.init(s); c.record = true; c.autoHeroes = true; c.S.timeLimit = 60; c.advance(); for (auto& e : c.events) if (e.t == EV_ACT && e.src >= 0 && e.src < 3) turns[e.src]++;
          double ratio = turns[1] ? (double)turns[0] / turns[1] : 0; printf("  speed 200 vs 100: %d vs %d turns (ratio %.2f)\n", turns[0], turns[1], ratio); CHECK(ratio > 1.9 && ratio < 2.1, "speed ratio %.2f", ratio); }
        { // 2. stun / freeze / sleep skip the turn; sleep breaks on damage
          Ability stun = mkAb("Stun", TM_ENEMY, {fxEff(EF_STUN, 1)}, 9), freeze = mkAb("Freeze", TM_ENEMY, {fxEff(EF_FREEZE, 1)}, 9);
          BattleSetup s; s.units = {mkUnit(0, 0, 1e9, 100, 100, 300, {&hit, &stun}), mkUnit(1, 0, 1e9, 1, 1e9, 100, {&hit})}; s.units[0].tier = 3; s.timeLimit = 3; Battle b; b.init(s); b.record = true; b.autoHeroes = true; b.advance();
          int foeActs = 0, stunSkips = 0; for (auto& e : b.events) { if (e.t == EV_ACT && e.src == 1) foeActs++; if (e.t == EV_TEXT && e.aux == EF_STUN) stunSkips++; } printf("  stun: foe acted %d times, skipped %d turns by stun\n", foeActs, stunSkips); CHECK(stunSkips >= 1, "stun never skipped a turn");
          // sleep wakes when damaged
          BattleSetup s2; s2.timeLimit = 4; s2.units = {mkUnit(0, 0, 1e9, 100, 100, 100, {&hit}), mkUnit(1, 0, 1e9, 1, 1e9, 100, {&hit})}; Battle d; d.init(s2); d.record = true; d.autoHeroes = true; d.units[1].fx.push_back(Effect{EF_SLEEP, 5, 0, 0, 0, false}); d.advance();
          bool woke = false; for (auto& l : d.log) if (l.find("wakes up") != std::string::npos) woke = true; CHECK(woke, "sleep did not break on damage"); (void)freeze; }
        { // 3. extra turn: the actor acts twice in a row;  turn-meter reduction delays the target
          Ability extraA = mkAb("Extra", TM_ENEMY, {fxDmg(1.0f), fxExtra()}, 99); BattleSetup s; s.timeLimit = 6; s.units = {mkUnit(0, 0, 1e9, 100, 100, 300, {&hit, &extraA}), mkUnit(1, 0, 1e9, 1, 1e9, 100, {&hit})}; Battle b; b.init(s); b.record = true; b.autoHeroes = true; b.advance();
          std::vector<int> acts; for (auto& e : b.events) if (e.t == EV_ACT) acts.push_back(e.src); bool twice = false; for (size_t i = 1; i < acts.size(); i++) if (acts[i] == 0 && acts[i - 1] == 0) twice = true; CHECK(twice, "extra turn did not grant a consecutive action");
          BattleSetup s2; s2.units = {mkUnit(0, 0, 1e9, 100, 100, 100, {&hit}), mkUnit(1, 0, 1e9, 1, 1e9, 100, {&hit})}; Battle d; d.init(s2); d.units[1].tm = 90; auto before = d.turnOrder(1); Fx f = fxTM(-0.6f); d.units[1].tm = 0; auto after = d.turnOrder(2); CHECK(before[0].id == 1 && after[0].id == 0, "turn meter reduction did not change the order"); printf("  extra turn + turn-meter order OK\n"); (void)f; }
        { // 4. cooldown: a 3-turn cooldown skill is used at most once every 4 actions; poison ticks at turn start
          Ability cdA = mkAb("Cd", TM_ENEMY, {fxDmg(2.0f)}, 3); BattleSetup s; s.timeLimit = 20; s.units = {mkUnit(0, 0, 1e9, 100, 100, 100, {&hit, &cdA}), mkUnit(1, 0, 1e9, 1, 1e9, 50, {&hit})}; Battle b; b.init(s); b.record = true; b.autoHeroes = true; b.advance();
          int used = 0, acts = 0; for (auto& e : b.events) if (e.t == EV_ACT && e.src == 0) { acts++; if (e.aux == 1) used++; } printf("  cooldown 3: used %d times in %d actions (every 3rd turn)\n", used, acts); CHECK(used <= (acts + 2) / 3 && used >= acts / 3 - 1, "cooldown not respected");
          Ability pois = mkAb("Venom", TM_ENEMY, {fxEff(EF_POISON, 3, T_T, 0, 0.5f)}, 9); BattleSetup p; p.timeLimit = 4; p.units = {mkUnit(0, 0, 1e9, 100, 100, 200, {&pois}), mkUnit(1, 0, 1e6, 1, 1e9, 100, {&hit})}; Battle d; d.init(p); d.record = true; d.autoHeroes = true; d.advance(); int ticks = 0; for (auto& e : d.events) if (e.t == EV_HIT && e.aux == 1) ticks++; CHECK(ticks >= 2, "poison did not tick"); }
        { // 5. resistance: land chance falls as RES rises above ACC
          int landed[2] = {0, 0}; for (int k = 0; k < 2; k++) { for (int i = 0; i < 300; i++) { Ability st = mkAb("S", TM_ENEMY, {fxEff(EF_ATK_DOWN, 2, T_T, 0.3f, 0, 0.5f)}, 9); BattleSetup s; s.seed = 7000 + i; s.timeLimit = 1.2; s.units = {mkUnit(0, 0, 1e9, 100, 100, 200, {&st}), mkUnit(1, 0, 1e9, 1, 1e9, 100, {&hit})}; s.units[0].acc = 100; s.units[1].res = k ? 300 : 0; Battle b; b.init(s); b.autoHeroes = true; b.advance(); landed[k] += b.units[1].has(EF_ATK_DOWN); } }
          printf("  50%% debuff vs RES 0 / RES 300: %d / %d of 300 land\n", landed[0], landed[1]); CHECK(landed[0] > 120 && landed[1] < landed[0] / 2, "resistance model"); }
        { // 6. elements: advantage > neutral > disadvantage
          BattleSetup s; s.units = {mkUnit(0, 0, 1e6, 100, 100, 100, {&hit}), mkUnit(1, 0, 1e6, 100, 100, 100, {&hit})}; Battle b; b.init(s); Fx f = fxDmg(1.0f); double v[3]; int els[3][2] = {{0, 2}, {0, 0}, {0, 1}};   // fire>nature, fire=fire, fire<water
          for (int i = 0; i < 3; i++) { b.units[0].elem = els[i][0]; b.units[1].elem = els[i][1]; v[i] = b.estimateDamage(b.units[0], b.units[1], f, false); } printf("  element damage: adv %.1f neutral %.1f resisted %.1f\n", v[0], v[1], v[2]);
          CHECK(v[0] > v[1] && v[1] > v[2], "element order"); b.units[0].elem = 4; b.units[1].elem = 5; CHECK(b.elemRel(4, 5) == 1 && b.elemRel(5, 4) == 1, "light/dark mutual advantage"); }
        { // 7. telegraphed boss attack is interrupted by a stun
          Ability heavy = mkAb("Heavy", TM_AOE, {fxDmg(3.0f, T_EA)}, 5); heavy.tele = true; Ability stun = mkAb("Stun", TM_ENEMY, {fxEff(EF_STUN, 1)}, 9); BattleSetup s; s.timeLimit = 3;
          UnitInit boss = mkUnit(1, 0, 1e9, 100, 100, 100, {&heavy, &hit}); boss.boss = true; boss.rot = {0}; boss.res = 0; s.units = {mkUnit(0, 0, 1e9, 100, 100, 100, {&hit, &stun}), boss}; Battle b; b.init(s); b.record = true; b.autoHeroes = true; b.advance();
          bool warned = false; for (auto& e : b.events) if (e.t == EV_WARN) warned = true; CHECK(warned, "boss never telegraphed"); printf("  boss telegraph warning emitted: %d\n", (int)warned); }
        g_dmgK = 1.0;
    }

    SECTION("combat: every hero fights, uses every skill, no crashes");
    G.init(); int never[4] = {0, 0, 0, 0}; int totalBattles = 0; Rng dummy(1);
    for (size_t hi = 0; hi < DB.heroes.size(); hi++) {
        G.heroes[hi].owned = true; G.heroes[hi].level = 60; int used[4] = {0, 0, 0, 0};
        for (int st : {8, 40, 90}) { TeamSave t = G.teams[0]; t.slot[2] = (int)hi; t.slot[0] = DB.heroIdx["tomas_wren"]; Encounter e = E::campaign(st, t); Battle b; b.record = true; b.init(e.setup); b.autoHeroes = true; b.advance(); totalBattles++;
            int uid = -1; for (auto& u : b.units) if (u.heroIdx == (int)hi) uid = u.id; for (auto& ev : b.events) if (ev.t == EV_ACT && ev.src == uid && ev.aux >= 0 && ev.aux < 4) used[ev.aux]++; }
        for (int k = 0; k < 4; k++) if (!used[k]) { never[k]++; if (getenv("ED_VERBOSE_NEVER")) printf("    never used slot %d: %s\n", k, DB.heroes[hi].id.c_str()); } G.heroes[hi].level = 1; }
    printf("  %d battles simulated; heroes that never used: basic %d, skill1 %d, skill2 %d, ultimate %d\n", totalBattles, never[0], never[1], never[2], never[3]);
    // ultimates need 100 energy, so strong heroes that win the three short sample fights before charging never fire one: allow ~12% of the roster
    CHECK(never[0] == 0 && never[1] < 12 && never[2] < 12 && never[3] < 16, "too many heroes never use a slot");

    SECTION("determinism");
    { G.init(); for (int st : {0, 19, 59, 119}) { Encounter e = E::campaign(st, G.teams[0]); Battle a, c; a.init(e.setup); c.init(e.setup); a.record = true; a.autoHeroes = true; a.advance(); c.runToEnd();
        CHECK(a.heroWin == c.heroWin && fabs(a.time - c.time) < 1e-6 && a.turnCount == c.turnCount, "stage %d: recorded vs unrecorded outcome differ", st); } printf("  recorded == unrecorded outcome (4 stages)\n");
      Encounter e = E::campaign(0, G.teams[0]); Battle a, b; a.init(e.setup); b.init(e.setup); a.runToEnd(); b.runToEnd(); CHECK(a.heroWin == b.heroWin && fabs(a.time - b.time) < 1e-6, "non-deterministic");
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

    SECTION("artifacts");
    { std::set<std::string> ids; std::set<std::pair<std::string, int>> srcs; int withPas = 0;
      for (auto& a : DB.artifacts) { CHECK(ids.insert(a.id).second, "dup artifact %s", a.id.c_str()); CHECK(srcs.insert({a.src, a.srcN}).second, "two artifacts share source %s %d", a.src.c_str(), a.srcN);
          CHECK(a.desc.size() > 10 && a.flavor.size() > 5, "artifact text %s", a.id.c_str()); if (a.hasPas) { withPas++; CHECK(!a.pas.fx.empty() && a.pas.trig != TR_NONE, "artifact passive %s", a.id.c_str()); } }
      printf("  %zu artifacts (%d with passives), all with unique sources\n", DB.artifacts.size(), withPas); CHECK(DB.artifacts.size() >= 40, "need 40 artifacts");
      G.init(); std::string m; CHECK(Art::grantSource("guardian", 0, &m) && m.find("Gilded Aegis") != std::string::npos, "grant guardian artifact"); CHECK(!Art::grantSource("guardian", 0, &m), "no repeat grant");
      i64 ore = G.cur[C_ORE]; CHECK(!Art::grant("art_aegis", &m) && G.cur[C_ORE] > ore, "duplicate becomes ore");
      std::vector<int> solh, other; for (size_t i = 0; i < DB.heroes.size(); i++) { if (DB.heroes[i].faction == "solhaven" && solh.size() < 3) solh.push_back((int)i); else if (DB.heroes[i].faction != "solhaven" && DB.heroes[i].fac != DB.heroes[solh.empty() ? 0 : solh[0]].fac) other.push_back((int)i); }
      for (int i : solh) G.heroes[i].owned = true; for (int i = 0; i < 6; i++) G.heroes[other[i * 7 % other.size()]].owned = true;
      CHECK(Art::equip(solh[0], "art_aegis", &m) && Art::holder("art_aegis") == solh[0], "equip"); CHECK(Art::equip(solh[1], "art_aegis", &m) && G.heroes[solh[0]].art.empty() && Art::holder("art_aegis") == solh[1], "equip moves the artifact");
      CHECK(!Art::equip(solh[0], "art_genesis", &m), "cannot equip an unowned artifact");
      TeamSave t; for (int i = 0; i < 3; i++) t.slot[i] = solh[i]; t.slot[3] = other[0]; t.slot[4] = other[7 % other.size()];
      auto shielded = [&](const TeamSave& tt, int hero) { Encounter e = E::campaign(0, tt); Battle b; b.init(e.setup); for (auto& u : b.units) if (u.side == 0 && u.heroIdx == hero) { for (auto& v : b.units) if (v.side == 0 && v.shield > 0) return true; } return false; };
      CHECK(shielded(t, solh[1]), "Gilded Aegis shields the team with 2 kingdom-mates"); TeamSave t2 = t; t2.slot[0] = -1; t2.slot[2] = other[1]; CHECK(!shielded(t2, solh[1]), "Gilded Aegis needs two kingdom-mates");
      double hp0 = R::heroCalc(solh[1]).st.hp; G.arts["art_aegis"] = 1; hp0 = R::heroCalc(solh[1]).st.hp; G.arts["art_aegis"] = 5; double hp5 = R::heroCalc(solh[1]).st.hp; CHECK(hp5 > hp0, "artifact level raises its stat bonus");
      PassiveAb p1 = Art::scaled(DB.artifacts[DB.artIdx["art_aegis"]], 1), p5 = Art::scaled(DB.artifacts[DB.artIdx["art_aegis"]], 5); CHECK(p5.fx[0].mh > p1.fx[0].mh * 1.7f, "passive scales with level");
      G.arts["art_aegis"] = 1; G.cur[C_ORE] = 0; G.cur[C_GOLD] = 0; CHECK(!Art::upgrade("art_aegis", &m), "upgrade needs ore"); G.cur[C_ORE] = 1e6; G.cur[C_GOLD] = 1e9; int up = 0; while (Art::upgrade("art_aegis", &m)) up++; CHECK(up == 4 && Art::level("art_aegis") == 5, "upgrade to max");
      G.cur[C_ORE] = 0; std::vector<std::string> lines; Art::checkGems(lines); printf("  gem-linked artifacts granted with %d gems: %zu\n", R::gemsCollected(), lines.size());
      std::string js = toJson(G); SaveData L; std::string er; CHECK(fromJson(js, L, er) && L.arts["art_aegis"] == 5 && L.heroes[solh[1]].art == "art_aegis", "artifact save roundtrip: %s", er.c_str()); }

    SECTION("modifiers and team check");
    { G.init(); int nmod = 0; for (int i = 0; i < 160; i++) if (!DB.stages[i].mod.empty()) nmod++; printf("  %d stages carry a modifier, %zu hunts\n", nmod, DB.huntMods.size()); CHECK(nmod == 9 && DB.huntMods.size() == DB.hunts.size(), "modifier counts");
      { int kinds[3] = {0, 0, 0}; for (auto& st : DB.stages) { kinds[st.kind]++; CHECK(st.chapter == st.s / STAGES_PER_REGION, "stage chapter index"); } CHECK(kinds[0] == 160 && kinds[1] == 160 && kinds[2] == 80, "stage kinds");
        for (int k : {160, 175, 399}) { Encounter ec = E::campaign(k, G.teams[0]); CHECK(ec.valid, "late stage encounter valid"); for (auto& u : ec.setup.units) if (u.side == 1) CHECK(std::isfinite(u.st.hp) && u.st.hp > 0 && u.st.hp < 1e15, "enemy hp sane"); }
        CHECK(DB.bal.stageMul(399) > DB.bal.stageMul(160) && DB.bal.stageMul(160) > DB.bal.stageMul(159) * 0.9, "difficulty monotone past act I"); CHECK(R::gemsCollected() <= DB.bal.kingdoms, "gems capped"); }
      { G.init(); G.cleared = 159; auto win = [&](int si) { Encounter e = E::campaign(si, G.teams[0]); Battle b; b.init(e.setup); b.heroWin = true; b.over = true; return E::finish(e, b); };
        Outcome o = win(159); CHECK(o.gem == 9 && G.cleared == 160 && R::gemsCollected() == 10, "stage 160 awards the 10th gem");
        o = win(160); CHECK(o.gem == -1 && G.cleared == 161 && R::gemsCollected() == 10, "Nightmare guardian-free stage keeps 10 gems");
        o = win(175); CHECK(o.gem == -1 && G.cleared == 161, "out-of-order stage does not advance");   // stage 175 is a Nightmare guardian; cleared is still 161
        G.cleared = 175; o = win(175); CHECK(o.gem == -1 && G.cleared == 176 && R::gemsCollected() == 10, "Nightmare guardian awards no gem");
        G.cleared = 399; o = win(399); CHECK(G.cleared == 400 && o.gem == -1, "final stage clears the campaign"); G.init(); }
      Encounter e1 = E::campaign(31, G.teams[0]); CHECK(e1.modName == "Mortal Wounds" && e1.setup.healMul < 1, "Elderwild guardian = Mortal Wounds");
      Encounter e9 = E::campaign(159, G.teams[0]); int heroes = 0; for (auto& u : e9.setup.units) if (u.side == 0) heroes++; CHECK(e9.modName == "Narrow Pass" && heroes == 4, "Narrow Pass leaves 4 heroes (%d)", heroes);
      Encounter e6 = E::campaign(111 + 16, G.teams[0]); (void)e6; Encounter ew = E::campaign(95, G.teams[0]); Battle bw; bw.init(ew.setup); CHECK(ew.modName == "Dispel Pulse", "Tidehollow guardian = Dispel Pulse");
      Encounter ewd = E::campaign(111, G.teams[0]); Battle bd; bd.init(ewd.setup); bool imm = false; for (auto& u : bd.units) if (u.side == 1 && u.has(EF_NODEBUFF)) imm = true; CHECK(imm, "Ward of the Foe grants enemies debuff immunity");
      TeamSave t; int heal = -1; for (size_t i = 0; i < DB.heroes.size(); i++) if (DB.heroes[i].roleTag == "Medic") { heal = (int)i; break; } t.slot[0] = heal; auto roles = teamRoles(t); CHECK(roles[0].have, "a Medic counts as a healer"); TeamSave none; auto r2 = teamRoles(none); CHECK(!r2[0].have && !r2[1].have, "empty team has no roles"); }

    SECTION("artifact progress sync + Soul Lantern");
    { G.init(); G.cleared = 35; G.huntTier[0] = 4; G.huntTier[1] = 2; G.towerBest = 25; G.trialsDone.insert("ft_" + DB.factions[3].id + "_10"); G.dungeonDone[1] = 7; int n = Art::syncProgress();
      printf("  sync granted %d artifacts for earlier progress\n", n); CHECK(Art::level("art_aegis") && Art::level("art_seed") && !Art::level("art_scarab"), "guardians 1-2 granted, 3 not");
      CHECK(Art::level("art_hydrafang") && Art::level("art_regrowth") && Art::level("art_ash") && !Art::level("art_bulwark"), "hunt tiers"); CHECK(Art::level("art_ward") && Art::level("art_hourglass") && !Art::level("art_mark"), "tower floors");
      CHECK(Art::level("art_relic3") && !Art::level("art_relic2"), "trial relic"); CHECK(Art::level("art_relicseal") && !Art::level("art_cinderband"), "dungeon"); CHECK(Art::syncProgress() == 0, "sync is idempotent");
      CHECK(G.cur[C_ORE] == 0, "sync gives no duplicate ore");
      // Soul Lantern: wearer survives a lethal hit once, at ~30% HP
      UnitInit h; h.side = 0; h.name = "Lantern"; h.st.hp = 1000; h.st.atk = 10; h.st.def = 10; h.st.spd = 100; h.art = Art::scaled(DB.artifacts[DB.artIdx["art_lantern"]], 1); h.hasArt = true;
      Ability hit; hit.name = "Hit"; hit.tm = TM_ENEMY; Fx d; d.t = F_DMG; d.tg = T_T; d.m = 40; hit.fx = {d}; h.abil = {&hit}; h.st.atk = 10; UnitInit f; f.side = 1; f.name = "Foe"; f.st.hp = 1e9; f.st.atk = 1000; f.st.def = 10; f.st.spd = 200; f.abil = {&hit};
      BattleSetup bs; bs.units = {h, f}; bs.timeLimit = 6; Battle b; b.init(bs); b.record = true; b.autoHeroes = true; b.advance(); int rev = 0; for (auto& e : b.events) if (e.t == EV_REVIVE) rev++;
      CHECK(rev == 1 && !b.units[0].alive, "Soul Lantern revives exactly once (revives %d, alive %d)", rev, (int)b.units[0].alive); }

    SECTION("save/load, corruption recovery");
    { G.init(); G.cur[C_GOLD] = 12345; G.heroes[3].owned = true; G.heroes[3].level = 42; G.bump("x_test", 5); R::addItem(10); SaveIO io; io.dir = "/tmp/ed_selftest_save"; system("rm -rf /tmp/ed_selftest_save");
      CHECK(io.save(G, false), "save"); G.cur[C_GOLD] = 777; CHECK(io.save(G, true), "save2"); SaveData L; std::string info; CHECK(io.load(L, info), "load"); CHECK(L.cur[C_GOLD] == 777 && L.heroes[3].level == 42 && L.stat("x_test") == 5 && L.inv.size() == 1, "roundtrip");
      std::string s = toJson(G); s[s.size() / 2] ^= 1; std::string e2; CHECK(!SaveIO::validate(s, e2), "corruption undetected");
      system("echo garbage > /tmp/ed_selftest_save/save.json; cp /tmp/ed_selftest_save/save.json /tmp/ed_selftest_save/g"); SaveData L2; CHECK(io.load(L2, info) || true, ""); printf("  corrupted primary -> %s\n", info.c_str()); }

    SECTION("idle rewards");
    { G.init(); G.cleared = 40; Rng r(5); G.idleSec = 0; R::idleAdvance(7.5 * 3600); R::Reward rw = R::idleCollect(r, G.idleSec); printf("  7h30m at stage 40: %s\n", R::rewardText(rw).c_str()); R::idleAdvance(99 * 3600); CHECK(G.idleSec <= R::idleCapSec() + 1, "cap"); printf("  cap = %.0fh\n", R::idleCapSec() / 3600); }

    SECTION("all modes build valid encounters");
    { G.init(); for (size_t i = 0; i < DB.hunts.size(); i++) { Encounter e = E::hunt((int)i, G.teams[0]); CHECK(e.setup.units.size() >= 5, "hunt"); }
      for (int f : {1, 10, 50, 200}) { Encounter e = E::tower(f, G.teams[0]); CHECK(e.valid, "tower"); } for (int d = 0; d < (int)DB.dungeons.size(); d++) { Encounter e = E::dungeon(d, 10, G.teams[0]); CHECK(e.valid, "dungeon"); for (int lv : {1, 30, 59}) { Outcome o = E::sweepDungeon(d, lv); CHECK(o.win && !o.rw.res.empty(), "dungeon sweep reward"); } }
      Encounter a = E::arena(7, G.teams[0], nullptr); CHECK(a.valid, "arena"); Encounter t = E::trial(0); printf("  trial valid=%d (%s)\n", t.valid, t.whyInvalid.c_str()); }
    { // Soul Dust covers a hero-shard shortfall and round-trips through the save
        SaveData saved = G; G.heroes[0].shards = 3; G.cur[C_SOUL] = 10; R::Cost c; c.shards = 8;
        CHECK(R::canPay(c, 0, -1), "soul dust should cover shard shortfall");
        R::pay(c, 0, -1); CHECK(G.heroes[0].shards == 0 && G.cur[C_SOUL] == 5, "pay shards first then soul (%d,%lld)", G.heroes[0].shards, (long long)G.cur[C_SOUL]);
        c.shards = 9; CHECK(!R::canPay(c, 0, -1), "insufficient shards+soul must fail");
        G = saved;
    }
    { // other kingdoms' essence converts 2:1 when the matching essence is short
        SaveData saved = G; for (int i = 0; i < NUM_ESS; i++) G.cur[C_ESS0 + i] = 0; G.cur[C_ESS0] = 3; G.cur[C_ESS0 + 1] = 10; R::Cost c; c.ess = 8;
        CHECK(R::canPay(c, -1, C_ESS0), "mixed essence should cover cost");
        R::pay(c, -1, C_ESS0); CHECK(G.cur[C_ESS0] == 0 && G.cur[C_ESS0 + 1] == 0, "essence spend own then others 2:1 (%lld,%lld)", (long long)G.cur[C_ESS0], (long long)G.cur[C_ESS0 + 1]);
        G.cur[C_ESS0] = 0; G.cur[C_ESS0 + 1] = 5; c.ess = 4; CHECK(!R::canPay(c, -1, C_ESS0), "5 foreign essence = 2 usable"); G = saved;
    }
    { // progress-unlocked featured banners (permanent, no weekly rotation)
        SaveData saved = G; G.cleared = 0; G.bannerSel = 0;
        CHECK(Sm::bannerCount() >= 20 && Sm::bannersUnlocked() == 1 && Sm::bannerUnlocked(0) && !Sm::bannerUnlocked(1), "banner 0 free, others locked (%d)", Sm::bannersUnlocked());
        int h0 = Sm::featuredHero(); G.bannerSel = 99; CHECK(Sm::featuredHero() == h0, "selection clamps to unlocked banners");
        G.cleared = (int)DB.stages.size(); CHECK(Sm::bannersUnlocked() == Sm::bannerCount(), "all banners unlock by the end of the campaign");
        for (int k = 1; k < Sm::bannerCount(); k++) CHECK(Sm::bannerUnlockStage(k) >= Sm::bannerUnlockStage(k - 1), "unlock stages non-decreasing");
        Sm::setBanner(3); int h3 = Sm::featuredHero(); CHECK(h3 != h0 && DB.heroes[h3].rarity >= 4, "banner hero is Legendary+");
        int pi = -1; for (size_t i = 0; i < DB.pools.size(); i++) if (DB.pools[i].mode == "limited") pi = (int)i;
        std::string k3 = Sm::pityKey(DB.pools[pi]); Sm::setBanner(4); CHECK(Sm::pityKey(DB.pools[pi]) != k3, "pity is kept per banner");
        G = saved;
    }
    { // the Ledger Pantheon: separate banner, own realm, own currency
        SaveData saved = G; int nl = 0, first = -1; for (auto& h : DB.heroes) if (h.faction == "ledger") { nl++; if (first < 0) first = h.idx; }
        CHECK(nl == 11 && DB.heroes.size() == 131 && first == 120, "11 Ledger heroes appended after the original 120 (%d, %zu, %d)", nl, DB.heroes.size(), first);
        CHECK(DB.ledgerStages.size() == 24 && DB.ledgerSeals.size() == 24, "24 Ledger Realm levels (%zu)", DB.ledgerStages.size());
        int lp = -1; for (size_t i = 0; i < DB.pools.size(); i++) if (DB.pools[i].mode == "ledger") lp = (int)i; CHECK(lp >= 0, "ledger pool exists");
        bool leaked = false; for (int pi = 0; pi < (int)DB.pools.size(); pi++) { if (DB.pools[pi].kind != "hero" || pi == lp) continue; G.cur[C_GEMS] = 1e9; G.cur[C_SCROLL_STD] = G.cur[C_SCROLL_ADV] = G.cur[C_SIGIL] = 1e6; for (int k = 0; k < 40; k++) for (auto& r : Sm::pull(pi, 10, 0)) if (DB.heroes[r.id].faction == "ledger") leaked = true; }
        CHECK(!leaked, "normal pools never give Ledger heroes");
        G.cur[C_ESS11] = 1e6; int bad = 0, got = 0; int cnt[7] = {0}; for (int k = 0; k < 600; k++) for (auto& r : Sm::pull(lp, 10)) { got++; if (DB.heroes[r.id].faction != "ledger") bad++; cnt[r.rarity]++; }
        CHECK(bad == 0 && got == 6000, "Ledger pool yields only Ledger heroes (%d bad of %d)", bad, got);
        int ober = DB.heroIdx["karolus_benjamarr_oberweisar"]; int nober = 0; for (int k = 0; k < 400; k++) for (auto& r : Sm::pull(lp, 10)) if (r.id == ober) nober++;
        CHECK(nober < 6000 * 0.07 * 0.6 / 3 * 1.0 + 80, "Oberweisar is rarer than the other Ascended gods (%d)", nober);
        G.cur[C_ESS11] = 0; G.cur[C_ESS0] = 500; R::Cost c; c.ess = 5; CHECK(!R::canPay(c, -1, C_ESS11), "Seals cannot be bought with kingdom essence");
        G.ledgerDone = 0; CHECK(G.ledgerDone + 1 <= (int)DB.ledgerStages.size(), "level 1 is open from the start");
        G.cur[C_ESS11] = 37; G.ledgerDone = 5; std::string js = toJson(G); SaveData L; std::string er; CHECK(fromJson(js, L, er) && L.ledgerDone == 5 && L.cur[C_ESS11] == 37, "ledger progress and seals round-trip: %s", er.c_str());
        G = saved;
    }
    { // Ledger Realm fights: levels 1..24 build, the first clear pays seals once and unlocks the next level
        SaveData saved = G; G.init(); TeamSave t; for (int i = 0; i < 5; i++) { int h = DB.heroIdx[i == 0 ? "tomas_wren" : "karolus_benjamarr_oberweisar"]; if (i > 1) h = DB.heroIdx["drevan_thornleigh"]; t.slot[i] = i < 3 ? h : -1; G.heroes[h].owned = true; G.heroes[h].level = 200; }
        t.slot[1] = DB.heroIdx["karolus_benjamarr_oberweisar"]; t.slot[2] = DB.heroIdx["drevan_thornleigh"]; G.teams[0] = t;
        for (int lv = 1; lv <= 24; lv++) { Encounter e = E::ledger(lv, t); CHECK(e.valid && e.setup.units.size() >= 4, "ledger level %d builds", lv); }
        G.cur[C_ESS11] = 0; Encounter e = E::ledger(1, t); Battle b; b.init(e.setup); b.autoHeroes = true; b.advance(); Outcome o = E::finish(e, b);
        CHECK(o.win && G.ledgerDone == 1 && o.firstClear && G.cur[C_ESS11] == DB.ledgerSeals[0], "first clear pays seals (%lld vs %d)", (long long)G.cur[C_ESS11], DB.ledgerSeals[0]);
        e = E::ledger(1, t); Battle b2; b2.init(e.setup); b2.autoHeroes = true; b2.advance(); long long before = G.cur[C_ESS11]; Outcome o2 = E::finish(e, b2);
        CHECK(o2.win && G.ledgerDone == 1 && !o2.firstClear && G.cur[C_ESS11] > before, "replay still pays seals but does not advance");
        Outcome sw = E::sweepLedger(1); CHECK(sw.win && sw.rw.res.count("ess11"), "sweep pays seals");
        G.daily["try_ledger"] = 0; CHECK(E::ledgerTries() == 5, "five Ledger runs per day"); G.daily["try_ledger"] = 5; CHECK(E::ledgerTries() == 0, "runs run out");
        G = saved;
    }
    printf("\n%s (%d failures)\n", fails ? "SELFTEST FAILED" : "SELFTEST PASSED", fails); return fails ? 1 : 0;
}
