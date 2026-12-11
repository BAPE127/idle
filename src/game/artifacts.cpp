#include "artifacts.h"
namespace Art {
float scale(int lv) { return 1.f + 0.2f * (clampv(lv, 1, MAX_LV) - 1); }
int level(const std::string& id) { auto it = G.arts.find(id); return it == G.arts.end() ? 0 : it->second; }
PassiveAb scaled(const ArtifactDef& a, int lv) {
    PassiveAb p = a.pas; float k = scale(lv);
    for (auto& f : p.fx) { f.m *= k; f.mh *= k; f.hp *= k; if (f.t == F_EFF || f.t == F_TM || f.t == F_ENERGY) f.v *= k; }
    if (p.pr < 1) p.pr = std::min(1.f, p.pr * (1 + 0.1f * (lv - 1)));   // chance-based artifacts also trigger more often
    return p;
}
int holder(const std::string& id) { for (size_t i = 0; i < G.heroes.size(); i++) if (G.heroes[i].art == id) return (int)i; return -1; }
bool grant(const std::string& id, std::string* line) {
    auto it = DB.artIdx.find(id); if (it == DB.artIdx.end()) return false; const ArtifactDef& a = DB.artifacts[it->second];
    if (G.arts.count(id)) { int ore = 40 * a.rarity; G.cur[C_ORE] += ore; if (line) *line = strf("%s already owned: +%d Enhancement Ore", a.name.c_str(), ore); return false; }
    G.arts[id] = 1; G.bump("artifacts_found"); if (line) *line = "Artifact found: " + a.name + "!"; return true;
}
bool grantSource(const char* src, int n, std::string* line) {
    for (auto& a : DB.artifacts) if (a.src == src && a.srcN == n) { if (G.arts.count(a.id)) return false; return grant(a.id, line); }
    return false;
}
void checkGems(std::vector<std::string>& lines) {
    int g = R::gemsCollected();
    for (auto& a : DB.artifacts) if (a.src == "gems" && g >= a.srcN && !G.arts.count(a.id)) { std::string l; if (grant(a.id, &l)) lines.push_back(l); }
}
int syncProgress() {
    int n = 0; auto got = [&](const char* src, int k) { if (grantSource(src, k, nullptr)) n++; };
    for (int k = 0; k < DB.bal.kingdoms; k++) if (G.cleared >= (k + 1) * STAGES_PER_REGION) got("guardian", k);
    for (int i = 0; i < (int)G.huntTier.size() && i < 5; i++) { if (G.huntTier[i] > 1) got("hunt", i); if (G.huntTier[i] > 3) got("hunt", i + 5); }
    for (int f = 10; f <= 50; f += 10) if (G.towerBest >= f) got("tower", f);
    for (size_t f = 0; f < DB.factions.size(); f++) if (G.trialsDone.count("ft_" + DB.factions[f].id + "_10")) got("trial", (int)f);
    for (int d = 0; d < 3; d++) if (G.dungeonDone[d] >= 6) got("dungeon", d);
    for (int l : DB.ledgerArtLevels) if (G.ledgerDone >= l) got("ledger", l);
    std::vector<std::string> l; checkGems(l); n += (int)l.size(); return n;
}
R::Cost upgradeCost(int lv) { R::Cost c; c.ore = 30 * lv * lv; c.gold = (int64_t)(4000.0 * lv * lv); return c; }
bool upgrade(const std::string& id, std::string* msg) {
    int lv = level(id); if (lv <= 0 || lv >= MAX_LV) { if (msg) *msg = lv <= 0 ? "Not owned." : "Already at maximum level."; return false; }
    R::Cost c = upgradeCost(lv); if (!R::canPay(c, -1, -1)) { if (msg) *msg = "Not enough ore or gold."; return false; }
    R::pay(c, -1, -1); G.arts[id] = lv + 1; if (msg) *msg = "Upgraded to level " + std::to_string(lv + 1) + "."; return true;
}
bool equip(int hero, const std::string& id, std::string* msg) {
    if (hero < 0 || hero >= (int)G.heroes.size() || !G.heroes[hero].owned) { if (msg) *msg = "No such hero."; return false; }
    if (!level(id)) { if (msg) *msg = "You do not own this artifact."; return false; }
    int h = holder(id); if (h >= 0) G.heroes[h].art.clear(); G.heroes[hero].art = id; if (msg) *msg = "Equipped."; return true;
}
void unequip(int hero) { if (hero >= 0 && hero < (int)G.heroes.size()) G.heroes[hero].art.clear(); }
std::string sourceText(const ArtifactDef& a) {
    if (a.src == "guardian") return "First defeat of " + DB.regions[clampv(a.srcN, 0, DB.bal.kingdoms - 1)].kingdom + " guardian";
    if (a.src == "hunt") return strf("Boss Hunt %d: first tier-%d kill", a.srcN % 5 + 1, a.srcN >= 5 ? 3 : 1);
    if (a.src == "tower") return strf("Tower of Eternity: clear floor %d", a.srcN);
    if (a.src == "dungeon") return strf("%s: clear level 6", a.srcN < (int)DB.dungeons.size() ? DB.dungeons[a.srcN].name.c_str() : "Dungeon");
    if (a.src == "trial") return strf("Faction Trials: clear trial 10 of %s", a.srcN < (int)DB.factions.size() ? DB.factions[a.srcN].shortName.c_str() : "a faction");
    if (a.src == "ledger") return strf("The Ledger Realm: clear level %d", a.srcN);
    if (a.src == "gems") return strf("Recover %d Genesis Gems", a.srcN);
    return "Unknown";
}
}
