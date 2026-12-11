// Balance probe: win rate / duration of the active team at given levels vs campaign stages.
#include "game/encounter.h"
int econ(); int curve(); int ceiling(); int fitExt(); int guardTiers(); int calib(double K); int bosses(double K); int bossdbg(int stage, double ratio); int ledgerBal(); int powers();
int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "econ") return econ();
    if (argc > 1 && std::string(argv[1]) == "curve") return curve();
    if (argc > 1 && std::string(argv[1]) == "ceiling") return ceiling();
    if (argc > 1 && std::string(argv[1]) == "fitext") return fitExt();
    if (argc > 1 && std::string(argv[1]) == "guardtiers") return guardTiers();
    if (argc > 3 && std::string(argv[1]) == "bossdbg") return bossdbg(atoi(argv[2]), atof(argv[3]));
    if (argc > 1 && std::string(argv[1]) == "bosses") return bosses(argc > 2 ? atof(argv[2]) : 1.0);
    if (argc > 1 && std::string(argv[1]) == "ledger") return ledgerBal();
    if (argc > 1 && std::string(argv[1]) == "powers") return powers();
    if (argc > 1 && std::string(argv[1]) == "calib") return calib(argc > 2 ? atof(argv[2]) : 1.0);
    std::string err; if (!DB.load("data", err)) { puts(err.c_str()); return 1; }
    G.init();
    printf("%-6s", "lvl\\stg"); int stages[] = {0, 4, 9, 19, 29, 39, 59, 79, 99, 119, 139, 159}; for (int s : stages) printf("%9d", s + 1); puts("");
    for (int lv : {1, 10, 20, 30, 40, 50, 60, 80, 100, 130, 160, 200}) {
        for (int i = 0; i < 5; i++) { G.heroes[G.teams[0].slot[i]].level = lv; G.heroes[G.teams[0].slot[i]].asc = std::max(0, (lv - 50) / 10); }
        printf("L%-5d", lv);
        for (int s : stages) { int wins = 0, N = 6; double tm = 0; for (int k = 0; k < N; k++) { Encounter e = E::campaign(s, G.teams[0]); e.setup.seed += k * 99; Battle b; b.init(e.setup); b.runToEnd(); wins += b.heroWin; tm += b.time; } printf(" %2d%%/%3.0fr", wins * 100 / N, tm / N); }
        puts("");
    }
    G.init(); Encounter e = E::campaign(0, G.teams[0]); printf("stage1 enemy power %.0f team power %.0f\n", e.enemyPower, e.teamPower);
}
// econ bot (call with "econ"): hours vs stage reached, using only idle income + stage rewards.
struct EconInit { EconInit() {} };
int econ() {
    // Bot: collects idle income once per hour (cap 12h), spends everything on the active team (levels, ascension, awakening), and pushes the
    // campaign whenever it can win. No gear/artifacts and no summoning, so it is a conservative lower bound on a real player's pace.
    std::string err; DB.load("data", err); G.init(); Rng rng(7); double hours = 0; int lastReport = -1, maxH = getenv("ECON_HOURS") ? atoi(getenv("ECON_HOURS")) : 1500;
    while (hours < maxH && G.cleared < (int)DB.stages.size()) {
        R::idleAdvance(3600); R::Reward rw = R::idleCollect(rng, G.idleSec); G.idleSec = 0; R::grant(rw.res); hours += 1;
        for (bool any = true; any;) { any = false; for (int i = 0; i < 5; i++) { int h = G.teams[0].slot[i]; if (h < 0) continue; if (R::levelUp(h, 999) > 0) any = true; if (R::canAscend(h) && R::ascend(h)) any = true; if (R::canAwaken(h) && R::awaken(h)) any = true; } }
        int tries = 0; while (tries++ < 8 && G.cleared < (int)DB.stages.size()) { Encounter e = E::campaign(G.cleared, G.teams[0]); Battle b; b.init(e.setup); b.runToEnd(); if (!b.heroWin) break; E::finish(e, b); hours += 0.01; }
        if ((int)hours / 25 > lastReport) { lastReport = (int)hours / 25; int h0 = G.teams[0].slot[0]; printf("hour %5.0f: stage %3d  lv %3d asc %2d awk %d  shards(h0) %d soul %lld stones %lld ess0 %lld crys %lld\n", hours, G.cleared, G.heroes[h0].level, G.heroes[h0].asc, G.heroes[h0].awaken, G.heroes[h0].shards, (long long)G.cur[C_SOUL], (long long)G.cur[C_STONES], (long long)G.cur[C_ESS0 + DB.heroes[G.teams[0].slot[0]].fac], (long long)G.cur[C_CRYSTALS]); fflush(stdout); }
    }
    printf("END hour %.0f stage %d\n", hours, G.cleared); return 0;
}

// calib: win rate and battle length versus (team power / enemy power) at several stages; used to pick the global damage constant.
int calib(double K) {
    std::string err; if (!DB.load("data", err)) { puts(err.c_str()); return 1; } G.init(); g_dmgK = K;
    printf("damage constant K=%.2f   (cells: win%% / rounds, by team power ratio vs the enemy line-up)\n%-8s", K, "stage"); double ratios[] = {0.4, 0.6, 0.8, 1.0, 1.3, 1.8, 2.5}; for (double r : ratios) printf("%11.1fx", r); puts("");
    for (int s : {0, 5, 12, 30, 60, 100, 150}) { printf("%-8d", s + 1);
        for (double r : ratios) { double bestd = 1e9; int bestL = 1; Encounter e0 = E::campaign(s, G.teams[0]); double target = r * e0.enemyPower;
            for (int L = 1; L <= 400; L++) { for (int i = 0; i < 5; i++) { HeroState& h = G.heroes[G.teams[0].slot[i]]; h.level = L; h.asc = std::min(12, std::max(0, (L - 50) / 10)); } Encounter e = E::campaign(s, G.teams[0]); double d = fabs(e.teamPower - target); if (d < bestd) { bestd = d; bestL = L; } }
            for (int i = 0; i < 5; i++) { HeroState& h = G.heroes[G.teams[0].slot[i]]; h.level = bestL; h.asc = std::min(12, std::max(0, (bestL - 50) / 10)); }
            int wins = 0, N = 24; double rd = 0; for (int k = 0; k < N; k++) { Encounter e = E::campaign(s, G.teams[0]); e.setup.seed += k * 131; Battle b; b.init(e.setup); b.runToEnd(); wins += b.heroWin; rd += b.time; }
            printf("  %3d%%/%4.1fr", wins * 100 / N, rd / N); }
        puts(""); }
    return 0;
}

// bosses: guardian stages (stage 16 of each kingdom) and the 5 boss hunts at tiers 1-3: win rate / rounds / boss HP% left (on losses) by power ratio.
static void setTeamLevel(double target, const std::function<Encounter()>& mk) {
    double bestd = 1e9; int bestL = 1;
    for (int L = 1; L <= 400; L += 2) { for (int i = 0; i < 5; i++) { HeroState& h = G.heroes[G.teams[0].slot[i]]; h.level = L; h.asc = std::min(12, std::max(0, (L - 50) / 10)); } Encounter e = mk(); double d = fabs(e.teamPower - target); if (d < bestd) { bestd = d; bestL = L; } }
    for (int i = 0; i < 5; i++) { HeroState& h = G.heroes[G.teams[0].slot[i]]; h.level = bestL; h.asc = std::min(12, std::max(0, (bestL - 50) / 10)); } }
int bosses(double K) {
    std::string err; if (!DB.load("data", err)) { puts(err.c_str()); return 1; } G.init(); g_dmgK = K; if (getenv("BOSS_HP")) DB.bal.bossHp = atof(getenv("BOSS_HP")); if (getenv("BOSS_ATK")) DB.bal.bossAtk = atof(getenv("BOSS_ATK")); if (getenv("BOSS_DEF")) DB.bal.bossDef = atof(getenv("BOSS_DEF")); if (getenv("BOSS_CAP")) DB.bal.bossAtkCap = atof(getenv("BOSS_CAP")); double ratios[] = {0.8, 1.0, 1.3, 1.8};
    printf("K=%.2f  cells: win%% / rounds / boss HP%% left on losses, by team power vs recommended\n%-22s", K, ""); for (double r : ratios) printf("%16.1fx", r); puts("");
    bool sum = getenv("SUMMARY") != nullptr; double accW[2][4] = {{0}}; int accN[2] = {0, 0}; int grp = 0;
    auto run = [&](const char* name, const std::function<Encounter()>& mk) { if (!sum) printf("%-22s", name); int ri = 0; Encounter e0 = mk(); for (double r : ratios) { setTeamLevel(r * e0.recPower, mk); int wins = 0, N = 16; double rd = 0, left = 0; int losses = 0;
            for (int k = 0; k < N; k++) { Encounter e = mk(); e.setup.seed += k * 131; Battle b; b.init(e.setup); b.runToEnd(); wins += b.heroWin; rd += b.time; if (!b.heroWin) { double hp = 0, mx = 0; for (auto& u : b.units) if (u.side == 1 && u.boss) { mx += u.maxHp; hp += u.alive ? u.hp : 0; } left += mx > 0 ? hp / mx : 0; losses++; } }
            if (!sum) printf("  %3d%%/%4.1fr/%3d%%", wins * 100 / N, rd / N, losses ? (int)(100 * left / losses) : 0); accW[grp][ri++] += wins * 100.0 / N; } if (!sum) puts(""); accN[grp]++; };
    for (int k = 0; k < 10; k++) { int s = k * 16 + 15; run(strf("guardian %d (st %d)", k + 1, s + 1).c_str(), [&] { return E::campaign(s, G.teams[0]); }); }
    grp = 1; for (int t = 1; t <= (sum ? 1 : 3); t++) for (int h = 0; h < (int)DB.hunts.size(); h++) { std::fill(G.huntTier.begin(), G.huntTier.end(), 0); G.huntTier[h] = t - 1; std::string nm = strf("hunt %d tier %d", h + 1, t); run(nm.c_str(), [&] { return E::hunt(h, G.teams[0]); }); }
    if (sum) { const char* gn[] = {"guardians", "hunts T1"}; for (int g = 0; g < 2; g++) { printf("%-10s win%%:", gn[g]); for (int i = 0; i < 4; i++) printf(" %5.0f", accW[g][i] / std::max(1, accN[g])); puts(""); } }
    return 0;
}

int bossdbg(int stage, double ratio) {
    std::string err; if (!DB.load("data", err)) { puts(err.c_str()); return 1; } G.init(); auto mk = [&] { return stage >= 0 ? E::campaign(stage, G.teams[0]) : E::hunt(-1 - stage, G.teams[0]); }; Encounter e0 = mk(); setTeamLevel(ratio * e0.recPower, mk);
    Encounter e = mk(); Battle b; b.record = true; b.init(e.setup); b.autoHeroes = true; int lastR = -1; printf("team %.0f rec %.0f enemy %.0f\n", e.teamPower, e.recPower, e.enemyPower);
    for (auto& u : b.units) printf("%s side%d hp %.0f atk %.0f def %.0f spd %.0f res %.0f\n", u.name.c_str(), u.side, u.maxHp, u.atk, u.def, u.spd, u.res);
    int guard = 0; while (!b.over && guard++ < 4000) { b.step(); if (b.time >= b.S.timeLimit) break; int r = (int)b.time; if (r != lastR) { lastR = r; printf("r%2d:", r); for (auto& u : b.units) printf(" %s%.0f%%%s", u.alive ? "" : "x", 100 * u.hp / u.maxHp, u.shield > 0 ? "s" : ""); puts(""); } }
    for (auto& u : b.units) printf("%-26s turns %3d dealt %8.0f taken %8.0f healed %8.0f ults %d\n", u.name.c_str(), u.turns, u.dmgDealt, u.dmgTaken, u.healDone, u.ultsCast);
    for (size_t i = 0; i < b.log.size() && i < 0; i++) puts(b.log[i].c_str()); return 0; }

// curve: the hero level the starter team needs to beat each stage (>=90% of 12 seeds) -- the difficulty curve a player feels.
static void setLv(int L) { for (int i = 0; i < 5; i++) { HeroState& h = G.heroes[G.teams[0].slot[i]]; h.level = L; h.asc = std::min(12, std::max(0, (L - 50) / 10)); } }
static bool beats(int s, int N, int need) { int w = 0; for (int k = 0; k < N; k++) { Encounter e = E::campaign(s, G.teams[0]); e.setup.seed += k * 131; Battle b; b.init(e.setup); b.runToEnd(); w += b.heroWin; if (w >= need) return true; if (k + 1 - w > N - need) return false; } return w >= need; }
int curve() {
    std::string err; if (!DB.load("data", err)) { puts(err.c_str()); return 1; } G.init();
    const char* t = getenv("CURVE_POW"); double pw = t ? atof(t) : 1.6; const char* tm = getenv("CURVE_MAX"); double mx = tm ? atof(tm) : 260; const char* td = getenv("CURVE_DAMP"); double damp = td ? atof(td) : 0.9;
    std::vector<double> need(160), dS(160), lvl(160);
    for (int s = 0; s < 160; s++) { int lo = 1, hi = 600; setLv(hi); double dOld = DB.bal.diffAt(s);
        if (!beats(s, 10, 9)) { lvl[s] = 600; dS[s] = dOld * 0.8; continue; }
        while (lo < hi) { int mid = (lo + hi) / 2; setLv(mid); if (beats(s, 10, 9)) hi = mid; else lo = mid + 1; }
        double target = 1 + (mx - 1) * pow(s / 159.0, pw); setLv(lo); double pNeed = 0; { Encounter e = E::campaign(s, G.teams[0]); pNeed = e.teamPower; } setLv((int)std::max(1.0, target)); double pT = 0; { Encounter e = E::campaign(s, G.teams[0]); pT = e.teamPower; }
        lvl[s] = lo; dS[s] = dOld * pow(pT / std::max(1.0, pNeed), damp); }
    printf("stage: needed level (target)  every 8th, avg over window\n");
    std::vector<double> knots; for (int k = 0; k < 21; k++) { int c = k < 20 ? k * 8 : 159; int a = std::max(0, c - 4), b = std::min(159, c + 4); if (k == 20) a = 155; double ls = 0, ll = 0; int n = 0; for (int s = a; s <= b; s++) { ls += log(dS[s]); ll += lvl[s]; n++; }
        knots.push_back(exp(ls / n)); double target = 1 + (mx - 1) * pow(c / 159.0, pw); printf("%4d: level %6.1f (target %5.0f)  diff now %.2f -> %.2f\n", c + 1, ll / n, target, DB.bal.diffAt(c), knots.back()); }
    printf("STAGE_DIFF = ["); for (size_t i = 0; i < knots.size(); i++) printf("%s%.2f", i ? ", " : "", knots[i]); puts("]");
    return 0;
}

// ceiling: the furthest campaign stage a fixed Mythic team (GUA, CLR, MAG, RNG, WAR) beats at each prestige tier -- asc 12, awakened x3, level at cap, no gear/artifacts/perks (conservative).
// env CEIL_RAR picks the hero rarity (default 5), CEIL_ASC the ascension (default 12), CEIL_N seeds per stage (default 8, need N-1).
static void setMaxTeam(int tier, int rar, int asc) {
    int want[5] = {1, 5, 4, 3, 0}; int chosen[5]; for (int k = 0; k < 5; k++) { chosen[k] = -1; for (auto& h : DB.heroes) if (h.rarity == rar && h.c == want[k]) { bool used = false; for (int j = 0; j < k; j++) if (chosen[j] == h.idx) used = true; if (!used) { chosen[k] = h.idx; break; } } }
    for (int k = 0; k < 5; k++) { if (chosen[k] < 0) { for (auto& h : DB.heroes) if (h.rarity == rar) { bool used = false; for (int j = 0; j < k; j++) if (chosen[j] == h.idx) used = true; if (!used) { chosen[k] = h.idx; break; } } }
        HeroState& hs = G.heroes[chosen[k]]; hs.owned = true; hs.asc = asc; hs.awaken = asc >= 12 ? 3 : 0; hs.prestige = tier; hs.level = R::levelCap(hs, DB.heroes[chosen[k]]); G.teams[0].slot[k] = chosen[k]; }
}
int ceiling() {
    std::string err; if (!DB.load("data", err)) { puts(err.c_str()); return 1; } G.init(); const char* t = getenv("CEIL_RAR"); int rar = t ? atoi(t) : 5; const char* ta = getenv("CEIL_ASC"); int asc = ta ? atoi(ta) : 12; const char* tn = getenv("CEIL_N"); int N = tn ? atoi(tn) : 8;
    int total = (int)DB.stages.size(); printf("tier  hero lv  team power   furthest stage beaten (%d/%d seeds)   (stage %d = start of Act II, %d = Act III)\n", N - 1, N, 161, 321);
    for (int tier : {0, 1, 2, 3, 4, 5, 6, 8, 10}) { setMaxTeam(tier, rar, asc); int lo = 0, hi = total - 1, best = -1;
        while (lo <= hi) { int mid = (lo + hi) / 2; if (beats(mid, N, N - 1)) { best = mid; lo = mid + 1; } else hi = mid - 1; }
        printf("%4d  %6d  %10.0f   %d\n", tier, G.heroes[G.teams[0].slot[0]].level, R::teamPower(G.teams[0]), best + 1); fflush(stdout); }
    return 0;
}

// fitext: sets the Act II/III difficulty knots so the fixed Mythic team at each prestige tier tops out at a chosen stage.
// Prints EXT anchors and a ready-to-paste STAGE_KNOTS tail. env FIT_SAFETY (default 0.93) shrinks the found factor so the bare team wins comfortably.
int fitExt() {
    std::string err; if (!DB.load("data", err)) { puts(err.c_str()); return 1; } G.init(); const char* tsf = getenv("FIT_SAFETY"); double safety = tsf ? atof(tsf) : 0.93;
    struct A { int tier, target; } anchors[] = {{0, 200}, {1, 240}, {2, 275}, {3, 305}, {4, 335}, {5, 355}, {6, 370}, {8, 380}, {10, 398}};
    auto pickNormal = [&](int s0) { for (int d = 0; d < 16; d++) for (int sgn : {1, -1}) { int s = s0 + sgn * d; if (s > 0 && s < (int)DB.stages.size() && DB.stages[s].type == "normal" && DB.stages[s].mod.empty() && DB.stages[s].n > 8) return s; } return s0; };
    std::vector<std::pair<double, double>> orig = DB.bal.knots; std::vector<std::pair<int, double>> res;
    for (auto& a : anchors) { setMaxTeam(a.tier, 5, 12); int s = pickNormal(a.target - 1); double lo = 0.02, hi = 40; for (int it = 0; it < 14; it++) { double mid = sqrt(lo * hi); DB.bal.knots = orig; for (auto& k : DB.bal.knots) k.second *= mid; if (beats(s, 8, 7)) lo = mid; else hi = mid; }
        DB.bal.knots = orig; double d0 = DB.bal.diffAt(s), f = lo * safety, dn = d0 * f; res.push_back({s, dn}); printf("tier %2d  stage %3d  old diff %7.2f  factor %6.3f -> new diff %7.2f\n", a.tier, s + 1, d0, f, dn); fflush(stdout); }
    // log-linear interpolation between anchors (159 keeps its Act I value), then extrapolate past the last anchor
    std::vector<std::pair<int, double>> pts; pts.push_back({159, orig.back().second > 0 ? 2.04 : 2.04}); for (auto& r : res) pts.push_back(r);
    for (size_t i = 1; i < pts.size(); i++) if (pts[i].second < pts[i - 1].second * 1.02) pts[i].second = pts[i - 1].second * 1.02;   // keep it monotone
    printf("EXT_KNOTS = ["); bool first = true; for (int st = 167; st < 400; st += 8) { int sp = std::min(st, 399); size_t j = 1; while (j + 1 < pts.size() && pts[j].first < sp) j++; double x0 = pts[j - 1].first, x1 = pts[j].first, y0 = log(pts[j - 1].second), y1 = log(pts[j].second); double v = exp(y0 + (y1 - y0) * (sp - x0) / std::max(1.0, x1 - x0)); printf("%s[%d, %.3f]", first ? "" : ", ", sp, v); first = false; }
    puts("]"); return 0;
}

// guardtiers: for every chapter guardian after Act I (and the stage 3 before it), the lowest prestige tier of the fixed Mythic team that beats it (7/8 seeds); shows whether guardians are walls.
int guardTiers() {
    std::string err; if (!DB.load("data", err)) { puts(err.c_str()); return 1; } G.init(); const int tiers[] = {0, 1, 2, 3, 4, 5, 6, 8, 10, 12};
    auto minTier = [&](int s) { for (int t : tiers) { setMaxTeam(t, 5, 12); if (beats(s, 8, 7)) return t; } return 99; };
    printf("chapter  guardian-stage  mod        min tier (3 stages earlier)  ->  guardian\n");
    for (int c = 10; c < 25; c++) { int g = c * 16 + 15; printf("%5d    %4d            %-8s   %3d                          %3d\n", c + 1, g + 1, DB.stages[g].mod.c_str(), minTier(g - 3), minTier(g)); fflush(stdout); }
    return 0;
}

// ledger: win rate in each Ledger Realm level by team power vs recommended (starter team scaled to the target power).
int ledgerBal() {
    std::string err; if (!DB.load("data", err)) { puts(err.c_str()); return 1; } G.init(); double ratios[] = {0.6, 0.8, 1.0, 1.3};
    printf("%-30s", "level"); for (double r : ratios) printf("%12.1fx", r); puts("");
    for (int lv = 1; lv <= (int)DB.ledgerStages.size(); lv++) {
        auto mk = [&] { return E::ledger(lv, G.teams[0]); }; Encounter e0 = mk(); const StageDef& sd = DB.ledgerStages[lv - 1]; printf("%2d %-14s %-9s", lv, sd.name.substr(0, 14).c_str(), sd.type.c_str());
        for (double r : ratios) { setTeamLevel(r * e0.recPower, mk); int wins = 0, N = 12; double rd = 0; for (int k = 0; k < N; k++) { Encounter e = mk(); e.setup.seed += k * 131; Battle b; b.init(e.setup); b.runToEnd(); wins += b.heroWin; rd += b.time; } printf("  %3d%%/%4.1fr ", wins * 100 / N, rd / N); }
        puts("");
    }
    return 0;
}

// powers: every hero at the same level/ascension, ranked by power (checks the top-rarity ordering).
int powers() {
    std::string err; if (!DB.load("data", err)) { puts(err.c_str()); return 1; } G.init(); std::vector<std::pair<double, int>> v;
    for (size_t i = 0; i < DB.heroes.size(); i++) { G.heroes[i].owned = true; G.heroes[i].level = 100; G.heroes[i].asc = 6; v.push_back({R::heroCalc((int)i).power, (int)i}); }
    std::sort(v.rbegin(), v.rend()); for (int k = 0; k < 14; k++) printf("%2d %-34s r%d %-9s %9.0f\n", k + 1, DB.heroes[v[k].second].name.c_str(), DB.heroes[v[k].second].rarity, DB.heroes[v[k].second].faction.c_str(), v[k].first);
    for (auto& p : v) if (DB.heroes[p.second].faction == "ledger") { int rank = 1; for (auto& q : v) if (q.first > p.first) rank++; printf("  ledger %-30s rank %3d power %9.0f\n", DB.heroes[p.second].name.c_str(), rank, p.first); }
    return 0;
}
