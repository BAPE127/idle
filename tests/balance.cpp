// Balance probe: win rate / duration of the active team at given levels vs campaign stages.
#include "game/encounter.h"
int econ(); int curve(); int calib(double K); int bosses(double K); int bossdbg(int stage, double ratio);
int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "econ") return econ();
    if (argc > 1 && std::string(argv[1]) == "curve") return curve();
    if (argc > 3 && std::string(argv[1]) == "bossdbg") return bossdbg(atoi(argv[2]), atof(argv[3]));
    if (argc > 1 && std::string(argv[1]) == "bosses") return bosses(argc > 2 ? atof(argv[2]) : 1.0);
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
    std::string err; DB.load("data", err); G.init(); Rng rng(7); double hours = 0; int lastReport = 0;
    for (int step = 0; step < 6000 && G.cleared < 160; step++) {
        // 1 hour of idle (player collects roughly each session; cap 12h so one collect per hour is generous-but-realistic)
        R::idleAdvance(3600); R::Reward rw = R::idleCollect(rng, G.idleSec); G.idleSec = 0; R::grant(rw.res); hours += 1;
        // level team toward a rarity-agnostic cap that grows as the player ascends (assume 1 asc rank per ~8h of play)
        int capBoost = (int)(hours / 8.0) * 10;
        bool any = true; while (any) { any = false; int lowest = -1; for (int i = 0; i < 5; i++) { int h = G.teams[0].slot[i]; if (G.heroes[h].level < 50 + capBoost && (lowest < 0 || G.heroes[h].level < G.heroes[G.teams[0].slot[lowest]].level)) lowest = i; }
            if (lowest >= 0 && R::levelUp(G.teams[0].slot[lowest], 1)) any = true; }
        int tries = 0; while (tries++ < 6 && G.cleared < 160) { Encounter e = E::campaign(G.cleared, G.teams[0]); Battle b; b.init(e.setup); b.runToEnd(); if (!b.heroWin) break; Outcome o = E::finish(e, b); (void)o; hours += 0.01; }
        if ((int)hours / 10 > lastReport / 10 || G.cleared >= 160) { lastReport = (int)hours; int lv = G.heroes[G.teams[0].slot[0]].level; printf("hour %5.0f: stage %3d  hero lv %3d  gold %s exp %s\n", hours, G.cleared, lv, fmtNum((double)G.cur[C_GOLD]).c_str(), fmtNum((double)G.cur[C_EXP]).c_str()); }
        if (hours > 600) break;
    }
    return 0;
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
