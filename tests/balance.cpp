// Balance probe: win rate / duration of the active team at given levels vs campaign stages.
#include "game/encounter.h"
int econ(); int calib(double K);
int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "econ") return econ();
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
