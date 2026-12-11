#include "encounter.h"
#include "artifacts.h"
namespace E {
using R::rollItem;
static int facReg(int f) { return clampv(f, 0, 9); }   // each kingdom fights in its own region; the Pantheon in the last

UnitInit heroUnit(int hi, int slot, const Mods& tm) {
    const HeroDef& d = DB.heroes[hi]; const HeroState& hs = G.heroes[hi]; R::Calc c = R::heroCalc(hi, &tm); UnitInit u;
    u.side = 0; u.slot = slot; u.heroIdx = hi; u.hd = &d; u.name = d.name; u.cls = d.c; u.elem = d.elem; u.rarity = d.rarity; u.level = hs.level;
    u.st = c.st; u.crit = c.crit; u.cdmg = c.cdmg; u.acc = c.acc; u.res = c.res; u.mods = c.mods;
    for (int i = 0; i < 4; i++) u.abil.push_back(&d.abil[i]); u.sig = &d.sig;
    if (!hs.art.empty() && G.arts.count(hs.art)) { const ArtifactDef& a = DB.artifacts[DB.artIdx[hs.art]]; if (a.hasPas) { u.art = Art::scaled(a, G.arts[hs.art]); u.hasArt = true; u.artRar = a.rarity; } }
    u.ultMult = hs.awaken > 0 ? (float)DB.bal.awUlt[hs.awaken - 1] : 1.f; u.tier = 3; u.melee = d.melee; return u;
}
UnitInit enemyUnit(const EnemyDef& d, int slot, double s, float mult, int tier, bool elite, int side, bool curve) {
    UnitInit u; double S = curve ? DB.bal.stageMul(s) : exp(DB.bal.stageK * s), ss = DB.bal.statStage(s); /* curve: campaign difficulty ramp (balance.json stage_knots); hunts are tuned separately */ u.side = side; u.slot = slot; u.ed = &d; u.name = d.name; u.cls = d.c; u.elem = d.elem; u.rarity = d.boss ? 5 : (elite ? 3 : 1);
    u.st.hp = d.base.hp * S * mult; u.st.atk = d.base.atk * pow(S, 0.92) * sqrt(mult); u.st.def = d.base.def * pow(S, 0.9) * sqrt(mult); u.st.spd = d.base.spd * (1 + 0.003 * ss);
    if (d.boss) { u.st.hp *= DB.bal.bossHp; u.st.atk *= DB.bal.bossAtk; u.st.def *= DB.bal.bossDef; } u.crit = d.crit; u.cdmg = 1.5; for (auto& a : d.abil) u.abil.push_back(&a); if (d.boss) u.sig = &d.sig; u.tier = d.boss ? 3 : tier; u.elite = elite || mult > 1.5f; u.boss = d.boss; u.melee = d.melee; u.level = 1 + (int)(ss * 0.9);
    u.acc = d.acc + 2.0 * ss * 0.5; u.res = d.res + ss * 0.9; u.rot = d.rot; u.weak = d.weak; u.revive = d.revive; u.phases = &d.phases;
    return u;
}
void addHeroes(BattleSetup& s, const TeamSave& t, int facRestrict, const std::vector<double>* carry) {
    R::TeamBonus b = R::teamBonus(t); s.frontHero = DB.formations[clampv(t.formation, 0, (int)DB.formations.size() - 1)].front;
    for (int i = 0; i < 5; i++) if (t.slot[i] >= 0) { if (facRestrict >= 0 && DB.heroes[t.slot[i]].fac != facRestrict) continue; UnitInit u = heroUnit(t.slot[i], i, b.mods); s.units.push_back(u); }
    (void)carry;
}
static double powerOf(const BattleSetup& s, int side) { double p = 0; for (auto& u : s.units) if (u.side == side) p += R::power(u.st); return p; }
static void finalize(Encounter& e, const TeamSave& t, double recFactor = 0.8) {
    double hpSum = 0; int hn = 0; for (auto& u : e.setup.units) if (u.side == 0) { hpSum += u.st.hp; hn++; }   // a boss may not out-damage what a team can take (turn-based: one AoE must not wipe the squad)
    if (hn > 0) for (auto& u : e.setup.units) if (u.side == 1 && u.boss) u.st.atk = std::min(u.st.atk, DB.bal.bossAtkCap * hpSum / hn);
    e.enemyPower = powerOf(e.setup, 1); e.recPower = e.enemyPower * recFactor; e.teamPower = powerOf(e.setup, 0); (void)t;
    int ha = 0; for (auto& u : e.setup.units) if (u.side == 0) ha++; if (ha == 0) { e.valid = false; e.whyInvalid = "Your team has no heroes."; }
}
static bool g_pickLedger = false;   // Ledger faction trials draw only from the accounting enemies
static const EnemyDef& pick(Rng& r, int maxRegion, int roleSet) {   // roleSet 0 front, 1 back, 2 any
    std::vector<int> c; for (auto& e : DB.enemies) if (!e.boss && e.ledger == g_pickLedger && (g_pickLedger || e.region <= maxRegion)) { bool fr = e.c == 0 || e.c == 1 || e.c == 2; if (roleSet == 2 || (roleSet == 0) == fr) c.push_back(e.idx); }
    return DB.enemies[c[r.range((int)c.size())]];
}
static void randomFormation(BattleSetup& s, Rng& r, int count, int maxRegion, double sEq, int tier, float mult, bool elite) {
    for (int i = 0; i < count; i++) { int slot = i; const EnemyDef& d = pick(r, maxRegion, i < (count >= 4 ? 2 : 1) ? 0 : 1); s.units.push_back(enemyUnit(d, slot, sEq, mult, tier, elite)); }
}

static void applyMod(const std::string& id, Encounter& e);
Encounter campaign(int si, const TeamSave& t) {
    Encounter e; e.kind = EK_CAMPAIGN; e.id = si; const StageDef& st = DB.stages[si]; e.region = st.region; e.title = st.name; e.subtitle = DB.chapters[st.chapter].name; e.nightmare = st.kind == 1;
    BattleSetup& s = e.setup; s.seed = 1000 + si * 7 + G.stat("battles_won"); addHeroes(s, t);
    for (auto& r : st.ent) s.units.push_back(enemyUnit(DB.enemies[r.enemy], r.slot, st.s + (st.type == "elite" ? 1 : 0), r.mult, st.tier, st.type == "elite"));
    applyMod(st.mod, e); finalize(e, t, st.mod.empty() ? 0.8 : 1.04); return e;   // rule-carrying guardians: recommended power is where they win ~90%
}
static void applyMod(const std::string& id, Encounter& e) {   // stage / hunt modifier -> battle flags
    if (id.empty()) return; BattleSetup& s = e.setup; const TowerMod* m = nullptr; for (auto& x : DB.stageMods) if (x.id == id) m = &x; if (!m) return; e.modName = m->name; e.modDesc = m->desc;
    if (id == "noheal") s.noHeal = true; else if (id == "haste") s.enemyHaste = true; else if (id == "shielded") s.enemyShield = true; else if (id == "armored") s.enemyArmor = true;
    else if (id == "slow") s.heroSlow = true; else if (id == "poison") s.poison = true; else if (id == "nocast") s.noCast = true; else if (id == "glass") s.glass = true;
    else if (id == "mortal") s.healMul = 0.5f; else if (id == "purge") s.purgeEvery = 3; else if (id == "ward") s.wardTurns = 3; else if (id == "dread") s.energyMul = 0.7f;
    else if (id == "narrow") { for (size_t i = 0; i < s.units.size(); i++) if (s.units[i].side == 0 && s.units[i].slot == 4) { s.units.erase(s.units.begin() + i); break; } }
}
int towerMod(int floor) { if (floor % 5 != 0) return 0; int k = (floor / 5) % ((int)DB.towerMods.size() - 1); return 1 + k; }
Encounter tower(int f, const TeamSave& t) {
    Encounter e; e.kind = EK_TOWER; e.id = f; e.level = f; e.title = strf("Tower of Eternity - Floor %d", f); e.region = clampv(f / 20, 0, (int)DB.regions.size() - 1);
    double sEq = 8 + f * 0.55; BattleSetup& s = e.setup; s.seed = 5000 + f; Rng r(s.seed); int maxReg = clampv((int)(sEq / STAGES_PER_REGION), 0, (int)DB.regions.size() - 1);
    addHeroes(s, t); int tier = clampv(f / 12, 1, 3); bool boss = f % 10 == 0;
    if (boss) { s.units.push_back(enemyUnit(DB.enemies[DB.regions[maxReg].bossIdx], 1, sEq - 4, 1.0f, 3, false)); for (int i = 0; i < 2; i++) s.units.push_back(enemyUnit(pick(r, maxReg, i == 0 ? 0 : 1), i == 0 ? 0 : 2 + i, sEq, 1.0f, tier, false)); e.subtitle = "Guardian Floor"; }
    else randomFormation(s, r, f < 5 ? 3 : (f < 15 ? 4 : 5), maxReg, sEq, tier, 1.0f, false);
    int m = towerMod(f); const TowerMod& tm = DB.towerMods[m]; e.modName = tm.name; e.modDesc = tm.desc;
    if (tm.id == "noheal") s.noHeal = true; else if (tm.id == "haste") s.enemyHaste = true; else if (tm.id == "shielded") s.enemyShield = true; else if (tm.id == "armored") s.enemyArmor = true;
    else if (tm.id == "slow") s.heroSlow = true; else if (tm.id == "poison") s.poison = true; else if (tm.id == "nocast") s.noCast = true; else if (tm.id == "glass") s.glass = true;
    finalize(e, t); return e;
}
Encounter arena(int w, const TeamSave& t, const std::vector<double>* carry) {
    Encounter e; e.kind = EK_ARENA; e.id = w; e.level = w; e.title = strf("Endless Arena - Wave %d", w); e.region = clampv(w / 20, 0, (int)DB.regions.size() - 1);
    double sEq = 4 + w * 0.8; BattleSetup& s = e.setup; s.seed = 9000 + w * 31 + G.stat("arena_kills"); Rng r(s.seed); addHeroes(s, t);
    int maxReg = clampv((int)(sEq / STAGES_PER_REGION), 0, (int)DB.regions.size() - 1); randomFormation(s, r, w < 3 ? 3 : (w < 8 ? 4 : 5), maxReg, sEq, clampv(w / 6, 1, 3), 1.0f, w % 5 == 0);
    if (carry) for (auto& u : s.units) if (u.side == 0 && u.slot < (int)carry->size()) u.mods[M_START_ENERGY] += 20;
    finalize(e, t); e.carry = carry ? *carry : std::vector<double>(); return e;
}
Encounter hunt(int hi, const TeamSave& t) {
    Encounter e; e.kind = EK_HUNT; e.id = hi; const EnemyDef& b = DB.enemies[DB.hunts[hi]]; int tier = G.huntTier[hi]; e.level = tier; e.region = b.region;
    e.title = b.name; e.subtitle = strf("Hunt Tier %d - %s", tier, b.blurb.c_str()); double sEq = 14 + b.region * 10 + (tier - 1) * 6;
    BattleSetup& s = e.setup; s.seed = 777 + hi * 13 + tier; s.timeLimit = 40; addHeroes(s, t);
    s.units.push_back(enemyUnit(b, 1, sEq, (0.5f + 0.12f * (tier - 1)) * (8000.0f / std::max(1.0f, (float)b.base.hp)), 3, false, 1, false)); if (hi < (int)DB.huntMods.size()) applyMod(DB.huntMods[hi], e); finalize(e, t, 0.9); return e;
}
TeamSave bestFactionTeam(int fac) {
    std::vector<std::pair<double, int>> c; for (size_t i = 0; i < DB.heroes.size(); i++) if (G.heroes[i].owned && DB.heroes[i].fac == fac) c.push_back({R::heroCalc((int)i).power, (int)i});
    std::sort(c.rbegin(), c.rend()); TeamSave t; t.formation = 0;
    // front: guardians/warriors first, back: the rest
    std::vector<int> pick; for (auto& p : c) if (pick.size() < 5) pick.push_back(p.second);
    std::stable_sort(pick.begin(), pick.end(), [&](int a, int b) { int fa = DB.heroes[a].c <= 1 ? 0 : 1, fb = DB.heroes[b].c <= 1 ? 0 : 1; return fa < fb; });
    for (size_t i = 0; i < pick.size(); i++) t.slot[i] = pick[i]; return t;
}
Encounter trial(int ti) {
    const TrialDef& d = DB.trials[ti]; Encounter e; e.kind = EK_TRIAL; e.id = ti; e.level = d.lv; e.title = d.name; e.subtitle = DB.factions[d.facIdx].name + " heroes only"; e.region = facReg(d.facIdx);
    TeamSave t = bestFactionTeam(d.facIdx); int have = 0; for (int i = 0; i < 5; i++) if (t.slot[i] >= 0) have++;
    BattleSetup& s = e.setup; s.seed = 3000 + ti; Rng r(s.seed); addHeroes(s, t, d.facIdx); double sEq = DB.factions[d.facIdx].id == "ledger" ? 6 + d.lv * 4.5 : 6 + d.lv * 7 + d.facIdx * 2; int maxReg = facReg(d.facIdx);   // Ledger trials stay in the Ledger Realm's difficulty band
    g_pickLedger = DB.factions[d.facIdx].id == "ledger"; randomFormation(s, r, std::min(5, 3 + d.lv / 3), maxReg, sEq, clampv(d.lv / 3, 1, 3), 1.0f + 0.04f * d.lv, d.lv % 5 == 0); g_pickLedger = false;
    finalize(e, t); if (have < d.need) { e.valid = false; e.whyInvalid = strf("Requires %d %s heroes (you have %d).", d.need, DB.factions[d.facIdx].shortName.c_str(), have); } return e;
}
Encounter dungeon(int di, int lv, const TeamSave& t) {
    Encounter e; e.kind = EK_DUNGEON; e.id = di * 100 + lv; e.level = lv; e.title = strf("%s - Level %d", DB.dungeons[di].name.c_str(), lv); e.subtitle = DB.dungeons[di].desc; e.region = clampv(lv / 5, 0, (int)DB.regions.size() - 1);
    BattleSetup& s = e.setup; s.seed = 4000 + di * 100 + lv; Rng r(s.seed); addHeroes(s, t); double sEq = 6 + lv * 3.2 + di * 4; randomFormation(s, r, lv < 5 ? 3 : (lv < 12 ? 4 : 5), clampv((int)(sEq / STAGES_PER_REGION), 0, (int)DB.regions.size() - 1), sEq, clampv(lv / 8 + 1, 1, 3), 1.0f, lv % 10 == 0);
    finalize(e, t); return e;
}

Encounter ledger(int lv, const TeamSave& t) {
    Encounter e; e.kind = EK_LEDGER; e.id = lv; e.level = lv; const StageDef& st = DB.ledgerStages[clampv(lv - 1, 0, (int)DB.ledgerStages.size() - 1)];
    e.region = clampv(st.region, 0, (int)DB.regions.size() - 1); e.title = st.name; e.subtitle = strf("The Ledger Realm - Level %d", lv);
    BattleSetup& s = e.setup; s.seed = 6000 + lv * 11 + G.stat("battles_won"); addHeroes(s, t);
    for (auto& r : st.ent) s.units.push_back(enemyUnit(DB.enemies[r.enemy], r.slot, st.s + (st.type == "elite" ? 1 : 0), r.mult, st.tier, st.type == "elite"));
    applyMod(st.mod, e); finalize(e, t, st.mod.empty() && lv < 15 && st.type != "mini" ? 0.8 : 1.12); return e;   // hard fights read "Strong enough" only where they win about 90%
}
int ledgerTries() { return std::max(0, 5 - G.daily["try_ledger"]); }
int dungeonTries() { return std::max(0, 5 - G.daily["try_dungeon"]); }
int huntTries() { return std::max(0, 3 - G.daily["try_hunt"]); }
int arenaTries() { return std::max(0, 3 - G.daily["try_arena"]); }

static std::map<std::string, i64>& R_(Outcome& o) { return o.rw.res; }
static void dungeonRewards(Outcome& o, int di, int lv, Rng& rng) {
    double m = exp(DB.bal.idleGrowth * DB.bal.rewardStage(6 + lv * 3.2 + di * 4)); const std::string& t = DB.dungeons[di].reward;
    if (t == "ore") { R_(o)["ore"] += (i64)(25 * (1 + lv * 0.6)); R_(o)["gold"] += (i64)(DB.bal.idleGold * m * 6); }
    else if (t == "equip") { R_(o)["ore"] += (i64)(8 * (1 + lv * 0.3)); int n = 1 + lv / 8; for (int i = 0; i < n; i++) { int r = rng.chance(0.5) ? std::min(6, 2 + lv / 8) : std::min(6, 1 + lv / 10); o.rw.items.push_back(rollItem(rng, r)); } }
    else if (t == "crystals") { R_(o)["crystals"] += 1 + lv / 10; R_(o)["stones"] += 3 + lv / 3; R_(o)["gold"] += (i64)(DB.bal.idleGold * m * 4); }
    else if (t == "essence") { for (int k = 0; k < 2; k++) R_(o)[CUR_KEYS[C_ESS0 + rng.range(NUM_ESS_RANDOM)]] += 2 + lv / 5; R_(o)["exp"] += (i64)(DB.bal.idleExp * m * 4); }
    else { R_(o)["ore"] += (i64)(14 * (1 + lv * 0.4)); R_(o)["tok_equip"] += 1 + lv / 10; if (rng.chance(0.25 + lv * 0.01)) R_(o)["tok_equip_adv"] += 1; o.rw.items.push_back(rollItem(rng, std::min(6, 1 + lv / 6))); }
}
static void ledgerRewards(Outcome& o, int lv, bool first) {
    const StageDef& st = DB.ledgerStages[lv - 1]; double m = exp(DB.bal.idleGrowth * DB.bal.rewardStage(st.s));
    R_(o)["gold"] += (i64)(DB.bal.idleGold * m * 9 * st.gold); R_(o)["exp"] += (i64)(DB.bal.idleExp * m * 7 * st.exp); R_(o)["ess11"] += DB.ledgerSeals[lv - 1];
    if (first) R_(o)["gems"] += st.firstGems * 2;
}
Outcome sweepLedger(int lv) {
    Outcome o; o.win = true; ledgerRewards(o, clampv(lv, 1, (int)DB.ledgerStages.size()), false); for (auto& p : R_(o)) p.second = (i64)(p.second * 0.9);
    G.bump("ledger_sweeps"); return o;
}
Outcome sweepDungeon(int di, int lv) {
    Outcome o; Rng rng(nowSec() ^ (di * 977 + lv)); o.win = true; dungeonRewards(o, di, lv, rng); return o;
}
Outcome finish(const Encounter& e, const Battle& b) {
    Outcome o; o.win = b.heroWin; Rng rng((uint64_t)(nowSec() * 31 + e.id * 17 + G.stat("battles_won")));
    for (auto& u : b.units) if (u.side == 0) o.damage += u.dmgDealt;
    if (o.win) G.bump("battles_won");
    switch (e.kind) {
    case EK_CAMPAIGN: {
        const StageDef& st = DB.stages[e.id]; double m = exp(DB.bal.idleGrowth * DB.bal.rewardStage(st.s));
        if (!o.win) { o.lines.push_back("Defeat. Strengthen your heroes and try again."); break; }
        R_(o)["gold"] = (i64)(DB.bal.idleGold * m * 9 * st.gold); R_(o)["exp"] = (i64)(DB.bal.idleExp * m * 7 * st.exp);
        { double rsd = DB.bal.rewardStage(st.s); R_(o)["soul"] += (i64)((st.type == "boss" || st.type == "final") ? 10 + rsd * 0.15 : (st.type == "mini" ? 3 + rsd * 0.06 : (rng.chance(0.4) ? 1 : 0) + rsd * 0.015)); } if (st.type != "normal") R_(o)["ore"] += 10 + st.region * 6; if (rng.chance(0.12)) R_(o)["scroll_std"] += 1; if (st.type == "boss" || st.type == "final") R_(o)["crystals"] += 3 + (int)(DB.bal.rewardStage(st.s) / 30); else if (st.type == "mini") R_(o)["crystals"] += 1 + (int)(DB.bal.rewardStage(st.s) / 60);
        if (rng.chance(st.type == "normal" ? 0.08 : 0.35)) o.rw.items.push_back(rollItem(rng, std::min(4 + st.kind, st.region / 2 + (st.type != "normal") + (st.kind >= 1))));
        if (e.id == G.cleared) { G.cleared++; o.firstClear = true; R_(o)["gems"] += st.firstGems * 2; if (st.n == STAGES_PER_REGION && st.kind == 0) { o.gem = st.region; o.lines.push_back("Genesis Gem recovered: " + DB.regions[st.region].gem + "!"); if (st.region + 1 == DB.bal.kingdoms) o.lines.push_back("All ten Genesis Gems are yours. The Worldheart beats again, and the Pantheon sings. Yet the Hollow Tide is only receding, and something beyond the world has noticed you."); }
            else if (st.n == STAGES_PER_REGION && st.kind == 1) o.lines.push_back("The Nightmare Tide recedes from " + DB.chapters[st.chapter].shortName + ". The gem's light holds, for now.");
            else if (st.n == STAGES_PER_REGION) o.lines.push_back(st.s == 399 ? "Nihilos falls. The last god ends nothing, and for the first time the whole Pantheon is quiet and whole." : "The realm's guardian falls, and the way deeper opens.");
            R_(o)["gold"] += (i64)(DB.bal.idleGold * m * 20); o.lines.push_back("First clear bonus!"); G.bump("stages_cleared_runs", 0); }
        G.stats["stages_cleared"] = G.cleared; break; }
    case EK_LEDGER: {
        if (!o.win) { o.lines.push_back("The books refuse to balance. Rework your team and audit again."); break; }
        const StageDef& st = DB.ledgerStages[e.id - 1]; bool first = e.id == G.ledgerDone + 1; ledgerRewards(o, e.id, first);
        if (first) { G.ledgerDone = e.id; o.firstClear = true; o.lines.push_back("First clear bonus!"); if (st.type == "boss") o.lines.push_back(e.id == (int)DB.ledgerStages.size() ? "The Auditor-General signs off. The Ledger Realm is balanced." : "The books close on another debtor."); }
        G.bump("ledger_clears"); break; }
    case EK_TOWER: {
        if (!o.win) { o.lines.push_back(strf("Floor %d holds. Regroup and return.", e.level)); break; }
        double m = exp(DB.bal.idleGrowth * (8 + e.level * 0.55)); R_(o)["gold"] = (i64)(DB.bal.idleGold * m * 8); R_(o)["exp"] = (i64)(DB.bal.idleExp * m * 5); R_(o)["ore"] += 5 + e.level / 4;
        R_(o)["soul"] += 1 + e.level / 8; if (e.level % 5 == 0) { R_(o)["gems"] += 25 + e.level / 2; R_(o)["stones"] += 1 + e.level / 25; }
        if (e.level % 10 == 0) { R_(o)["crystals"] += 2; R_(o)["sigil"] += 1; }
        if (e.level == G.towerFloor) { G.towerFloor++; G.towerBest = std::max(G.towerBest, e.level); o.firstClear = true; G.bump("tower_wins"); } else G.bump("tower_wins", 0);
        break; }
    case EK_ARENA: {
        if (o.win) { int kills = 0; for (auto& u : b.units) if (u.side == 1 && !u.summoned) kills++; G.arenaKills += kills; G.bump("arena_kills", kills); G.arenaBest = std::max(G.arenaBest, e.level);
            double m = exp(DB.bal.idleGrowth * (4 + e.level * 0.8)); R_(o)["gold"] = (i64)(DB.bal.idleGold * m * 4); R_(o)["exp"] = (i64)(DB.bal.idleExp * m * 3);
            if (e.level % 5 == 0) R_(o)["gems"] += 10 + e.level / 2; if (e.level % 10 == 0) R_(o)["ess"] += 6; o.lines.push_back(strf("Wave %d cleared!", e.level)); }
        else o.lines.push_back(strf("Your run ends at wave %d.", e.level)); break; }
    case EK_HUNT: {
        const EnemyDef& bd = DB.enemies[DB.hunts[e.id]]; double bossHp = 0, bossTaken = 0; for (auto& u : b.units) if (u.side == 1 && u.boss) { bossHp += u.maxHp; bossTaken += u.alive ? u.maxHp - u.hp : u.maxHp; } double frac = bossHp > 0 ? clampv(bossTaken / bossHp, 0.0, 1.0) : 0;
        if (o.win) frac = 1.0; double m = exp(DB.bal.idleGrowth * (14 + bd.region * 10 + (e.level - 1) * 6)); G.bump("boss_fights");
        R_(o)["gold"] = (i64)(DB.bal.idleGold * m * 12 * (0.3 + frac)); R_(o)["exp"] = (i64)(DB.bal.idleExp * m * 8 * (0.3 + frac)); R_(o)["ore"] += (i64)(20 * frac) + 5;
        R_(o)["soul"] += (i64)((4 + 1.5 * e.level + bd.region) * frac); if (frac >= 0.5) R_(o)["stones"] += 2 + bd.region / 2; if (frac >= 0.75) R_(o)["crystals"] += 1 + e.level / 3;
        if (o.win) { R_(o)["sigil"] += 1; R_(o)["gems"] += 40 + e.level * 10; G.huntTier[e.id]++; G.bump("boss_kills"); o.firstClear = true; o.lines.push_back(strf("%s slain! Tier %d unlocked.", bd.name.c_str(), G.huntTier[e.id])); o.rw.items.push_back(rollItem(rng, std::min(6, 2 + e.level / 3))); }
        else o.lines.push_back(strf("Dealt %.0f%% of the boss's health.", frac * 100)); o.stars = (int)(frac * 100); break; }
    case EK_TRIAL: {
        const TrialDef& d = DB.trials[e.id]; if (!o.win) { o.lines.push_back("The trial remains unbeaten."); break; }
        for (auto& p : d.rewards) { if (p.first == "ess") R_(o)[CUR_KEYS[C_ESS0 + d.facIdx]] += p.second; else if (p.first == "gold" || p.first == "stones") R_(o)[p.first] += p.second; }
        if (!G.trialsDone.count(d.id)) { G.trialsDone.insert(d.id); o.firstClear = true; R_(o)["gems"] += 30; R_(o)["crystals"] += d.lv >= 5 ? 1 : 0; } else { for (auto& p : R_(o)) p.second = p.second / 2; }
        G.bump("trial_wins"); break; }
    case EK_DUNGEON: {
        int di = e.id / 100, lv = e.id % 100; if (!o.win) { o.lines.push_back("The dungeon repels you."); break; }
        dungeonRewards(o, di, lv, rng); G.bump("dungeon_wins"); if (lv > G.dungeonDone[di]) { G.dungeonDone[di] = lv; o.firstClear = true; R_(o)["gems"] += 15; } break; }
    }
    if (o.win) {   // artifact drops (fixed set, one source each; never repeated once owned)
        std::string ln; auto got = [&](const char* src, int n) { if (Art::grantSource(src, n, &ln)) o.lines.push_back(ln); };
        switch (e.kind) {
        case EK_CAMPAIGN: if (o.gem >= 0) { got("guardian", o.gem); Art::checkGems(o.lines); } break;
        case EK_HUNT: if (e.level == 1) got("hunt", e.id); if (e.level == 3) got("hunt", e.id + 5); break;
        case EK_TOWER: if (e.level % 10 == 0 && o.firstClear) got("tower", e.level); break;
        case EK_TRIAL: if (o.firstClear && DB.trials[e.id].lv >= 10) got("trial", DB.trials[e.id].facIdx); break;
        case EK_DUNGEON: if (o.firstClear && e.id % 100 >= 6) got("dungeon", e.id / 100); break;
        case EK_LEDGER: if (o.firstClear) got("ledger", e.id); break;
        default: break; }
    }
    if (o.win && !o.firstClear && (e.kind == EK_TOWER || e.kind == EK_CAMPAIGN)) { double k = e.kind == EK_TOWER ? 0.25 : 0.4; for (auto& p : R_(o)) p.second = (i64)(p.second * k); if (e.kind == EK_TOWER) o.rw.items.clear(); else if (o.rw.items.size() && rng.chance(0.5)) o.rw.items.clear(); }
    for (auto it = R_(o).begin(); it != R_(o).end();) { if (it->second <= 0) it = R_(o).erase(it); else ++it; }
    R::grant(o.rw.res); for (int def : o.rw.items) R::addItem(def); G.stats["equip_owned"] = (i64)G.inv.size();
    return o;
}
}
