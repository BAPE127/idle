#include "rules.h"
namespace R {

double stageScale(int s) { return DB.bal.stageMul(s); }
double power(const Stats& s) { return s.atk * 3.5 + s.def * 2.5 + s.hp * 0.25 + s.spd * 5.0; }
int levelCap(const HeroState& h, const HeroDef& d) { return DB.bal.levelCap[d.rarity] + h.asc * DB.bal.capPerRank + h.prestige * DB.bal.prCapBonus; }
double expCost(int l) { return DB.bal.lvExpA * pow((double)l, DB.bal.lvExpB); }
double goldCost(int l) { return DB.bal.lvGoldA * pow((double)l, DB.bal.lvGoldB); }

Mods itemMods(const ItemInst& it, bool fx) {
    const ItemDef& d = DB.items[it.def]; Mods m; float k = 1.0f + (float)DB.bal.enhPer * it.lvl;
    m.addScaled(d.stats, k); if (fx) m.addScaled(d.fx, k); return m;
}
bool itemFits(const ItemDef& it, int hi) {
    const HeroDef& h = DB.heroes[hi];
    if (it.heroIdx >= 0 && it.heroIdx != hi) return false;
    if (it.facIdx >= 0 && it.facIdx != h.fac) return false;
    if (it.slot == SL_MAIN) return std::find(h.weapons.begin(), h.weapons.end(), it.type) != h.weapons.end();
    if (it.slot == SL_OFF) {
        if (it.type == "relic") return true;
        return h.melee || h.c == 1 || h.c == 5;   // shields: melee users, guardians, clerics
    }
    return true;
}
int enhanceMax(const ItemDef& d) { return std::min(DB.bal.enhMax, 9 + d.r); }
Cost enhanceCost(const ItemInst& it) {
    const ItemDef& d = DB.items[it.def]; Cost c;
    c.ore = (int64_t)(DB.bal.enhOreA * pow(DB.bal.enhOreB, it.lvl) * (1 + d.r * 0.3));
    c.gold = (int64_t)(DB.bal.enhGoldA * pow(DB.bal.enhGoldB, it.lvl) * (1 + d.r * 0.5)); return c;
}
double itemScore(const ItemInst& it, int hi) {
    Mods m = itemMods(it); int c = DB.heroes[hi].c;
    double atk = 3, def = 0.8, hp = 1, spd = 2, crit = 3, heal = 0, misc = 1.5;
    if (c == 1) { atk = 1.2; def = 3; hp = 3; spd = 0.8; crit = 0.5; misc = 2; }
    if (c == 5) { atk = 1.5; def = 1; hp = 2; spd = 2; crit = 0.5; heal = 3; }
    if (c == 6 || c == 7) { atk = 2; def = 1; hp = 1.5; spd = 2.5; crit = 1; misc = 2; }
    double s = m[M_ATK_PCT] * atk + m[M_DEF_PCT] * def + m[M_HP_PCT] * hp + m[M_SPD_PCT] * spd + m[M_CRIT] * crit + m[M_CDMG] * 1.2 + m[M_HEAL_POW] * heal;
    s += (m[M_SKILL_DMG] + m[M_ULT_DMG] + m[M_PEN] + m[M_DMG_RED] * 2 + m[M_LIFESTEAL] + m[M_ENERGY_GAIN] + m[M_MULTI] + m[M_STUN_CH] + m[M_BLEED_CH] + m[M_DODGE]) * misc + m[M_START_ENERGY] * 0.01;
    if (DB.items[it.def].heroIdx == hi) s *= 1.2;
    return s * 100;
}

TeamBonus teamBonus(const TeamSave& t) {
    TeamBonus out; int fc[16] = {0}, ec[8] = {0}; bool cls[8] = {false}; int n = 0;
    for (int i = 0; i < 5; i++) if (t.slot[i] >= 0) { const HeroDef& h = DB.heroes[t.slot[i]]; fc[h.fac]++; ec[h.elem]++; cls[h.c] = true; n++; }
    for (size_t f = 0; f < DB.factions.size(); f++) {
        int tier = fc[f] >= 5 ? 2 : (fc[f] == 4 ? 1 : (fc[f] == 3 ? 0 : -1));
        if (tier >= 0) { out.mods.add(DB.factions[f].bonus[tier]); out.labels.push_back(strf("%s x%d", DB.factions[f].shortName.c_str(), fc[f])); }
    }
    for (auto& s : DB.synergies) { bool ok = true; for (int c : s.need) if (!cls[c]) ok = false; if (ok) { out.mods.add(s.mods); out.labels.push_back(s.name); } }
    int distinct = 0, mx = 0, second = 0; for (size_t f = 0; f < DB.factions.size(); f++) { if (fc[f]) distinct++; if (fc[f] > mx) { second = mx; mx = fc[f]; } else if (fc[f] > second) second = fc[f]; }
    if (n == 5 && distinct == 5) { out.mods.add(Mods()); Mods m; m[M_HP_PCT] = .10f; m[M_ATK_PCT] = .10f; m[M_DEF_PCT] = .10f; out.mods.add(m); out.labels.push_back("Grand Alliance"); }
    else if (mx == 3 && second == 2) { Mods m; m[M_ATK_PCT] = .06f; m[M_HP_PCT] = .06f; out.mods.add(m); out.labels.push_back("Dual Banner"); }
    int me = 0; for (int e = 0; e < 6; e++) me = std::max(me, ec[e]);
    if (me >= 3) { Mods m; m[M_SKILL_DMG] = .10f; m[M_ULT_DMG] = .10f; out.mods.add(m); out.labels.push_back("Elemental Harmony"); }
    const FormationDef& f = DB.formations[clampv(t.formation, 0, (int)DB.formations.size() - 1)];
    out.mods.add(f.mods); if (t.formation > 0) out.labels.push_back(f.name);
    return out;
}

int gemsCollected() { return clampv(std::min(G.cleared, DB.bal.kingdoms * STAGES_PER_REGION) / STAGES_PER_REGION, 0, DB.bal.kingdoms); }

Calc heroCalc(int hi, const Mods* extra) {
    const HeroDef& d = DB.heroes[hi]; const HeroState& h = G.heroes[hi]; Calc c;
    double lv = h.level - 1, mul = (1 + h.asc * DB.bal.statPerRank + h.awaken * DB.bal.awStat) * (1 + h.prestige * DB.bal.prStat);
    Mods m;
    for (auto& p : d.passives) if (h.asc >= p.unlock) m.add(p.mods);
    for (int s = 0; s < SL_COUNT; s++) if (h.eq[s]) if (ItemInst* it = findItem(h.eq[s])) m.add(itemMods(*it));
    if (!h.art.empty()) { auto it = DB.artIdx.find(h.art); int al = it == DB.artIdx.end() ? 0 : std::max(1, G.arts.count(h.art) ? G.arts[h.art] : 0); if (al > 0) m.addScaled(DB.artifacts[it->second].mods, 1.f + 0.2f * (al - 1)); }
    for (int g = 0; g < gemsCollected(); g++) m.add(DB.regions[g].gemMods);   // Genesis Gem bonuses are account-wide
    m[M_ATK_PCT] += 0.03f * G.perk("atk_up"); m[M_HP_PCT] += 0.03f * G.perk("hp_up"); m[M_START_ENERGY] += 5.0f * G.perk("start_en");
    if (extra) m.add(*extra);
    c.st.hp = (d.base.hp + d.growth.hp * lv) * mul * (1 + m[M_HP_PCT]);
    c.st.atk = (d.base.atk + d.growth.atk * lv) * mul * (1 + m[M_ATK_PCT]);
    c.st.def = (d.base.def + d.growth.def * lv) * mul * (1 + m[M_DEF_PCT]);
    c.st.spd = (d.base.spd + d.growth.spd * lv) * (1 + m[M_SPD_PCT]);
    c.crit = d.crit + m[M_CRIT]; c.cdmg = DB.bal.critDmg + m[M_CDMG]; c.mods = m;
    c.acc = d.acc + m[M_ACC]; c.res = d.res + m[M_RES];
    c.power = power(c.st); return c;
}
double teamPower(const TeamSave& t) {
    TeamBonus b = teamBonus(t); double p = 0;
    for (int i = 0; i < 5; i++) if (t.slot[i] >= 0) p += heroCalc(t.slot[i], &b.mods).power;
    return p;
}

bool canPay(const Cost& c, int hero, int essCur) {
    if (G.cur[C_GOLD] < c.gold || G.cur[C_EXP] < c.exp || G.cur[C_STONES] < c.stones || G.cur[C_CRYSTALS] < c.crystals || G.cur[C_ORE] < c.ore) return false;
    if (c.ess > 0) { if (essCur < 0) return false; i64 have = G.cur[essCur]; if (essCur != C_ESS11) for (int i = 0; i < NUM_ESS_RANDOM; i++) if (C_ESS0 + i != essCur) have += G.cur[C_ESS0 + i] / 2; if (have < c.ess) return false; }   // other kingdoms' essence converts 2:1
    if (c.shards > 0 && (hero < 0 || G.heroes[hero].shards + G.cur[C_SOUL] < c.shards)) return false; return true;   // Soul Dust stands in for missing hero shards 1:1
}
bool pay(const Cost& c, int hero, int essCur) {
    if (!canPay(c, hero, essCur)) return false;
    G.cur[C_GOLD] -= c.gold; G.cur[C_EXP] -= c.exp; G.cur[C_STONES] -= c.stones; G.cur[C_CRYSTALS] -= c.crystals; G.cur[C_ORE] -= c.ore;
    if (c.ess > 0) { i64 own = std::min<i64>(c.ess, G.cur[essCur]); G.cur[essCur] -= own; i64 need = c.ess - own; while (need > 0 && essCur != C_ESS11) { int best = -1; for (int i = 0; i < NUM_ESS_RANDOM; i++) if (C_ESS0 + i != essCur && G.cur[C_ESS0 + i] >= 2 && (best < 0 || G.cur[C_ESS0 + i] > G.cur[C_ESS0 + best])) best = i; if (best < 0) break; i64 take = std::min<i64>(need, G.cur[C_ESS0 + best] / 2); G.cur[C_ESS0 + best] -= take * 2; need -= take; } }
    if (c.shards > 0) { int own = std::min((int)c.shards, G.heroes[hero].shards); G.heroes[hero].shards -= own; G.cur[C_SOUL] -= c.shards - own; } return true;
}

int levelUp(int hi, int maxLevels, std::string* msg) {
    HeroState& h = G.heroes[hi]; const HeroDef& d = DB.heroes[hi]; int gained = 0;
    while (gained < maxLevels) {
        if (h.level >= levelCap(h, d)) { if (msg && !gained) *msg = "Level cap reached - ascend to raise it."; break; }
        double e = expCost(h.level), g = goldCost(h.level);
        if (G.cur[C_EXP] < e || G.cur[C_GOLD] < g) { if (msg && !gained) *msg = "Not enough EXP or Gold."; break; }
        G.cur[C_EXP] -= (i64)e; G.cur[C_GOLD] -= (i64)g; h.expSpent += e; h.goldSpent += g; h.level++; gained++;
    }
    if (gained) G.bump("level_ups", gained); return gained;
}
Cost ascendCost(int hi) {
    const HeroState& h = G.heroes[hi]; const HeroDef& d = DB.heroes[hi]; Cost c; int r = clampv(h.asc, 0, DB.bal.ascMax - 1);
    c.shards = std::max(1, (int)ceil(DB.bal.ascShards[r] * d.shardScale)); c.stones = DB.bal.ascStones[r]; c.ess = DB.bal.ascEss[r]; c.gold = (int64_t)DB.bal.ascGold[r]; return c;
}
bool canAscend(int hi) { const HeroState& h = G.heroes[hi]; if (!h.owned || h.asc >= DB.bal.ascMax) return false; if (h.level < levelCap(h, DB.heroes[hi])) return false; return canPay(ascendCost(hi), hi, C_ESS0 + DB.heroes[hi].fac); }
bool ascend(int hi, std::string* msg) {
    HeroState& h = G.heroes[hi]; if (h.asc >= DB.bal.ascMax) { if (msg) *msg = "Already at maximum ascension."; return false; }
    if (h.level < levelCap(h, DB.heroes[hi])) { if (msg) *msg = "Reach the level cap first."; return false; }
    if (!pay(ascendCost(hi), hi, C_ESS0 + DB.heroes[hi].fac)) { if (msg) *msg = "Missing shards, stones, essence or gold."; return false; }
    h.asc++; G.bump("ascensions"); return true;
}
Cost awakenCost(int hi) { const HeroState& h = G.heroes[hi]; Cost c; int r = clampv(h.awaken, 0, DB.bal.awMax - 1); c.crystals = DB.bal.awCrystals[r]; c.shards = DB.bal.awShards[r]; c.gold = (int64_t)DB.bal.awGold[r]; return c; }
bool canAwaken(int hi) { const HeroState& h = G.heroes[hi]; if (!h.owned || h.awaken >= DB.bal.awMax) return false; if (h.asc < DB.bal.awReqAsc[h.awaken]) return false; return canPay(awakenCost(hi), hi, -1); }
bool awaken(int hi, std::string* msg) {
    HeroState& h = G.heroes[hi]; if (h.awaken >= DB.bal.awMax) { if (msg) *msg = "Fully awakened."; return false; }
    if (h.asc < DB.bal.awReqAsc[h.awaken]) { if (msg) *msg = strf("Requires ascension rank %d.", DB.bal.awReqAsc[h.awaken]); return false; }
    if (!pay(awakenCost(hi), hi, -1)) { if (msg) *msg = "Missing crystals, shards or gold."; return false; }
    h.awaken++; G.bump("awakenings"); return true;
}
bool canPrestige(int hi) { const HeroState& h = G.heroes[hi]; return h.owned && h.prestige < DB.bal.prMax && h.asc >= DB.bal.prReqAsc && h.level >= levelCap(h, DB.heroes[hi]); }
int prestigeGain(int hi) { const HeroState& h = G.heroes[hi]; return (int)(DB.bal.prBase * (h.prestige + 1) * (1 + DB.heroes[hi].rarity * 0.5)); }
bool prestige(int hi, std::string* msg) {
    if (!canPrestige(hi)) { if (msg) *msg = strf("Needs max level and ascension rank %d.", DB.bal.prReqAsc); return false; }
    HeroState& h = G.heroes[hi]; int pts = prestigeGain(hi);
    G.cur[C_EXP] += (i64)(h.expSpent * DB.bal.prRefund); G.cur[C_GOLD] += (i64)(h.goldSpent * DB.bal.prRefund); G.cur[C_PRESTIGE] += pts;
    h.prestige++; h.level = 1; h.asc = 0; h.expSpent = h.goldSpent = 0; G.bump("prestiges");
    if (msg) *msg = strf("Reborn! +%d Eternity Shards, permanent +%d%% stats.", pts, (int)(DB.bal.prStat * 100)); return true;
}

// ----------------------------------------------------------- equipment
ItemInst* findItem(int uid) { if (!uid) return nullptr; for (auto& i : G.inv) if (i.uid == uid) return &i; return nullptr; }
int addItem(int def) { ItemInst it; it.uid = G.nextUid++; it.def = def; G.inv.push_back(it); return it.uid; }
void unequip(int hero, int slot) { HeroState& h = G.heroes[hero]; if (h.eq[slot]) { if (ItemInst* it = findItem(h.eq[slot])) it->owner = -1; h.eq[slot] = 0; } }
bool equip(int hero, int uid) {
    ItemInst* it = findItem(uid); if (!it || !itemFits(DB.items[it->def], hero)) return false; int slot = DB.items[it->def].slot;
    if (it->owner >= 0) unequip(it->owner, slot);
    unequip(hero, slot); G.heroes[hero].eq[slot] = uid; it->owner = hero; return true;
}
void autoEquip(int hero) {
    for (int s = 0; s < SL_COUNT; s++) {
        ItemInst* best = nullptr; double bs = -1; const HeroState& h = G.heroes[hero];
        if (h.eq[s]) if (ItemInst* c = findItem(h.eq[s])) { best = c; bs = itemScore(*c, hero); }
        for (auto& it : G.inv) { const ItemDef& d = DB.items[it.def]; if (d.slot != s || it.owner >= 0 || !itemFits(d, hero)) continue; double sc = itemScore(it, hero); if (sc > bs) { bs = sc; best = &it; } }
        if (best && best->owner != hero) equip(hero, best->uid);
    }
}
bool enhance(int uid, std::string* msg) {
    ItemInst* it = findItem(uid); if (!it) return false; const ItemDef& d = DB.items[it->def];
    if (it->lvl >= enhanceMax(d)) { if (msg) *msg = "Maximum enhancement."; return false; }
    Cost c = enhanceCost(*it); if (!pay(c)) { if (msg) *msg = "Not enough Ore or Gold."; return false; }
    it->lvl++; G.bump("enhances"); return true;
}
int dismantleValue(const ItemInst& it) { const ItemDef& d = DB.items[it.def]; int ore = DB.bal.dismantleOre[d.r]; for (int i = 0; i < it.lvl; i++) ore += (int)(DB.bal.enhOreA * pow(DB.bal.enhOreB, i) * (1 + d.r * 0.3) * 0.6); return ore; }
bool dismantle(int uid) {
    ItemInst* it = findItem(uid); if (!it || it->owner >= 0 || it->lock) return false; const ItemDef& d = DB.items[it->def];
    G.cur[C_ORE] += dismantleValue(*it); if (d.r >= 4) G.cur[C_STONES] += d.r - 3;
    G.inv.erase(G.inv.begin() + (it - &G.inv[0])); return true;
}
int convertDuplicates() {   // keep the best copy of each def (plus any equipped/locked); convert the rest at a 1.5x rate
    std::map<int, int> keep; int ore = 0;
    for (auto& it : G.inv) { auto f = keep.find(it.def); if (f == keep.end()) keep[it.def] = it.uid; else { ItemInst* k = findItem(f->second); if (it.owner >= 0 || it.lvl > k->lvl) f->second = it.uid; } }
    for (size_t i = 0; i < G.inv.size();) { ItemInst& it = G.inv[i]; if (keep[it.def] != it.uid && it.owner < 0 && !it.lock) { ore += dismantleValue(it) * 3 / 2; if (DB.items[it.def].r >= 4) G.cur[C_STONES] += DB.items[it.def].r - 3; G.inv.erase(G.inv.begin() + i); } else i++; }
    G.cur[C_ORE] += ore; return ore;
}

// ----------------------------------------------------------- idle
double idleCapSec() { return (DB.bal.idleCapH + 2.0 * G.perk("idle_cap")) * 3600.0; }
IdleRate idleRate() {
    int s = std::max(0, G.cleared - 1); double rs = DB.bal.rewardStage(s); double m = exp(DB.bal.idleGrowth * rs), sm = sqrt(m); IdleRate r;
    r.goldMin = DB.bal.idleGold * m * (1 + 0.10 * G.perk("gold_up")); r.expMin = DB.bal.idleExp * m * (1 + 0.10 * G.perk("exp_up"));
    r.oreHr = DB.bal.idleOre * sm; r.stoneHr = DB.bal.idleStone * (1 + rs * 0.02); r.essHr = DB.bal.idleEss * (1 + rs * 0.02); r.soulHr = DB.bal.idleSoul + rs * 0.08; r.scrollHr = DB.bal.idleScroll; r.itemHr = DB.bal.idleItem + rs * 0.004; return r;
}
void idleAdvance(double sec) { G.idleSec = std::min(idleCapSec(), G.idleSec + std::max(0.0, sec)); }
int rollItem(Rng& rng, int rarity, int facFilter) {
    for (int r = rarity; r >= 0; r--) {
        std::vector<int> c; std::vector<double> w;
        for (auto& d : DB.items) if (d.r == r && (facFilter < 0 || d.facIdx == facFilter)) { c.push_back(d.idx); w.push_back(d.heroIdx >= 0 ? 0.5 : 1.0); }
        if (c.empty()) continue; double tot = 0; for (double x : w) tot += x; double p = rng.uni() * tot; for (size_t i = 0; i < c.size(); i++) { p -= w[i]; if (p <= 0) return c[i]; } return c.back();
    }
    return 0;
}
Reward idleCollect(Rng& rng, double sec) {
    Reward rw; IdleRate r = idleRate(); double mins = sec / 60.0, hrs = sec / 3600.0; int reg = clampv(std::max(0, G.cleared - 1) / STAGES_PER_REGION, 0, DB.bal.kingdoms - 1);
    rw.res["gold"] = (i64)(r.goldMin * mins); rw.res["exp"] = (i64)(r.expMin * mins); rw.res["ore"] = (i64)(r.oreHr * hrs); rw.res["stones"] = (i64)(r.stoneHr * hrs);
    int ess = (int)(r.essHr * hrs + rng.uni()); for (int i = 0; i < ess; i++) rw.res[CUR_KEYS[C_ESS0 + rng.range(NUM_ESS_RANDOM)]] += 1 + reg / 2;
    rw.res["scroll_std"] = (i64)(r.scrollHr * hrs + rng.uni()); rw.res["soul"] = (i64)(r.soulHr * hrs);
    int n = (int)(r.itemHr * hrs + rng.uni());
    for (int i = 0; i < n; i++) { double w[7], tot = 0; for (int k = 0; k < 7; k++) { w[k] = (40 - k * 5.0 > 1 ? std::max(0.2, 40 * pow(0.45, k)) : 1) * (1 + reg * 0.25 * k); tot += w[k]; }
        double p = rng.uni() * tot; int rr = 0; for (; rr < 6; rr++) { p -= w[rr]; if (p <= 0) break; } rw.items.push_back(rollItem(rng, std::min(rr, 4))); }
    if (hrs >= 2) rw.res["crystals"] += (i64)(hrs / 2);
    for (auto it = rw.res.begin(); it != rw.res.end();) { if (it->second <= 0) it = rw.res.erase(it); else ++it; }
    return rw;
}
void grantOne(const std::string& key, i64 n) {
    if (key == "ess") { for (int i = 0; i < NUM_ESS_RANDOM; i++) G.cur[C_ESS0 + i] += std::max<i64>(1, n / 3); return; }
    int c = curByName(key); if (c >= 0) G.cur[c] += n;
}
void grant(const std::map<std::string, i64>& r) { for (auto& p : r) grantOne(p.first, p.second); }
std::string rewardText(const Reward& r) {
    std::string s; for (auto& p : r.res) { int c = curByName(p.first); s += strf("%s %s, ", fmtNum((double)p.second).c_str(), c >= 0 ? CUR_NAMES[c] : p.first.c_str()); }
    if (!r.items.empty()) s += strf("%d equipment drops", (int)r.items.size()); else if (s.size() >= 2) s.resize(s.size() - 2); return s;
}

// ----------------------------------------------------------- daily + achievements
void dailyRollover() {
    int today = dayKey(nowSec());
    if (today > G.dayKeyV) {   // only moves forward: a clock that jumps back cannot re-trigger rewards
        G.dayKeyV = today; G.daily.clear(); G.dailyClaimed.clear();
        int prev = G.lastLoginDay; G.lastLoginDay = today;
        // streak continues only if last login was yesterday (approximate by day number difference)
        struct tm a = {}; a.tm_year = prev / 10000 - 1900; a.tm_mon = (prev / 100) % 100 - 1; a.tm_mday = prev % 100; a.tm_hour = 12;
        struct tm b = {}; b.tm_year = today / 10000 - 1900; b.tm_mon = (today / 100) % 100 - 1; b.tm_mday = today % 100; b.tm_hour = 12;
        double diff = prev ? difftime(mktime(&b), mktime(&a)) / 86400.0 : 99; G.loginStreak = (diff > 0.5 && diff < 1.5) ? G.loginStreak + 1 : 1;
    }
}
std::vector<int> dailyTasks() {
    Rng r(G.dayKeyV ? G.dayKeyV : 1); std::vector<int> all; for (size_t i = 0; i < DB.dailyTasks.size(); i++) all.push_back((int)i);
    for (size_t i = all.size(); i > 1; i--) std::swap(all[i - 1], all[r.range((int)i)]); all.resize(5); return all;
}
void checkAchievements(std::vector<std::string>*) {
    int owned = 0; for (auto& h : G.heroes) if (h.owned) owned++; G.stats["heroes_owned"] = owned; G.stats["equip_owned"] = (i64)G.inv.size();
    G.stats["tower_best"] = G.towerBest; G.stats["arena_best"] = G.arenaBest; G.stats["stages_cleared"] = G.cleared;
}
}
