#include "summon.h"
namespace Sm {
static const std::vector<int>& bannerList() {   // Legendary+ heroes, rarities interleaved so the early banners are not all the same tier
    static std::vector<int> v; if (!v.empty() && v.size() <= DB.heroes.size()) return v; std::vector<int> a, b;
    for (auto& h : DB.heroes) { if (h.faction == "ledger") continue; if (h.rarity == 4) a.push_back(h.idx); else if (h.rarity == 5) b.push_back(h.idx); }
    v.clear(); for (size_t i = 0; i < std::max(a.size(), b.size()); i++) { if (i < a.size()) v.push_back(a[i]); if (i < b.size()) v.push_back(b[i]); } return v;
}
int bannerCount() { return (int)bannerList().size(); }
int bannerHero(int k) { auto& v = bannerList(); return v.empty() ? -1 : v[clampv(k, 0, (int)v.size() - 1)]; }
int bannerUnlockStage(int k) { int n = std::max(1, bannerCount()); return k <= 0 ? 0 : (int)((long long)k * (int)DB.stages.size() * 95 / 100 / n); }   // first banner free, last one at ~95% of the campaign
bool bannerUnlocked(int k) { return k >= 0 && k < bannerCount() && G.cleared >= bannerUnlockStage(k); }
int bannersUnlocked() { int n = 0; for (int k = 0; k < bannerCount(); k++) n += bannerUnlocked(k); return std::max(1, n); }
int bannerSel() { return clampv(G.bannerSel, 0, bannersUnlocked() - 1); }
void setBanner(int k) { G.bannerSel = clampv(k, 0, bannersUnlocked() - 1); }
int stepBanner(int dir) { int n = bannersUnlocked(); setBanner(((bannerSel() + dir) % n + n) % n); return G.bannerSel; }
int featuredHero() { return bannerHero(bannerSel()); }
std::string pityKey(const PoolDef& p) { return p.mode == "limited" ? p.id + "#" + std::to_string(featuredHero()) : p.id; }
int cost(int pool, int n) { const PoolDef& p = DB.pools[pool]; return n >= 10 ? p.cost10 : p.cost1 * n; }
bool canAfford(int pool, int n) { int c = curByName(DB.pools[pool].cur); return c >= 0 && G.cur[c] >= cost(pool, n); }
std::array<double, 7> effectiveOdds(int pool) {
    const PoolDef& p = DB.pools[pool]; std::array<double, 7> w{}; double tot = 0, luck = 0.04 * G.perk("luck");
    for (int r = 0; r < 7; r++) { w[r] = p.odds[r] * (r >= 2 ? 1 + luck : 1.0); tot += w[r]; } for (int r = 0; r < 7; r++) w[r] = w[r] / tot * 100.0; return w;
}
int pityLeft(int pool, int k) { const PoolDef& p = DB.pools[pool]; auto& v = G.pity[pityKey(p)]; if ((int)v.size() < (int)p.pity.size()) v.resize(p.pity.size(), 0); return p.pity[k].n - v[k]; }
static int rollRarity(Rng& rng, const std::array<double, 7>& o) { double p = rng.uni() * 100; for (int r = 0; r < 7; r++) { p -= o[r]; if (p <= 0) return r; } return 0; }

std::vector<Pull> pull(int pool, int n, int facIdx) {
    std::vector<Pull> out; const PoolDef& P = DB.pools[pool]; if (!canAfford(pool, n)) return out;
    G.cur[curByName(P.cur)] -= cost(pool, n);
    Rng rng((uint64_t)nowSec() * 1000003ULL + (uint64_t)ticksMs() * 7919ULL + G.stat("hero_pulls") * 31 + G.stat("equip_pulls") + (uint64_t)pool); auto odds = effectiveOdds(pool);
    auto& pc = G.pity[pityKey(P)]; pc.resize(P.pity.size(), 0); int feat = P.mode == "limited" ? featuredHero() : -1; bool isHero = P.kind == "hero"; int best = 0;
    for (int i = 0; i < n; i++) {
        Pull pl; pl.kind = isHero ? 0 : 1; int r = rollRarity(rng, odds); bool forceFeat = false;
        for (size_t k = 0; k < P.pity.size(); k++) { pc[k]++; if (P.pity[k].feat) { if (pc[k] >= P.pity[k].n) { forceFeat = true; } } else if (pc[k] >= P.pity[k].n && r < P.pity[k].r) { r = P.pity[k].r; pl.pity = true; } }
        if (n >= 10 && i == n - 1 && best < P.tenMin && r < P.tenMin) r = P.tenMin;
        if (forceFeat) { r = DB.heroes[feat].rarity; pl.pity = true; }
        for (size_t k = 0; k < P.pity.size(); k++) { if (P.pity[k].feat) { if (forceFeat) pc[k] = 0; } else if (r >= P.pity[k].r) pc[k] = 0; }
        pl.rarity = r; best = std::max(best, r);
        if (isHero) {
            std::vector<int> c; std::vector<double> w;
            bool ledgerPool = P.mode == "ledger";   // Ledger heroes are summoned only on their own banner, and that banner holds nothing else
            for (auto& h : DB.heroes) if (h.rarity == r && (h.faction == "ledger") == ledgerPool && (P.mode != "faction" || h.fac == facIdx)) { c.push_back(h.idx); w.push_back((G.heroes[h.idx].fav ? 2.0 : 1.0) * h.pullW); }
            if (c.empty() && ledgerPool) for (auto& h : DB.heroes) if (h.faction == "ledger" && h.rarity >= r) { c.push_back(h.idx); w.push_back(h.pullW); }
            if (c.empty()) for (auto& h : DB.heroes) if (h.rarity == r && (h.faction == "ledger") == ledgerPool) { c.push_back(h.idx); w.push_back(1.0); }
            int pick;
            if (P.mode == "limited" && (forceFeat || (r == DB.heroes[feat].rarity && rng.chance(0.5)))) { pick = feat; pl.featured = true; }
            else { double tot = 0; for (double x : w) tot += x; double p = rng.uni() * tot; pick = c.back(); for (size_t k = 0; k < c.size(); k++) { p -= w[k]; if (p <= 0) { pick = c[k]; break; } } }
            pl.id = pick; HeroState& hs = G.heroes[pick];
            if (!hs.owned) { hs.owned = true; if (hs.level < 1) hs.level = 1; }
            else { pl.dupe = true; int sh = (int)ceil(DB.bal.dupeShards[r] * (1 + 0.10 * G.perk("shard_up"))); hs.shards += sh; pl.shards = sh; G.cur[C_SOUL] += sh / 2;
                   G.cur[C_ESS0 + DB.heroes[pick].fac] += r + 1; if (r >= 3) G.cur[C_STONES] += r - 2; else if (r >= 1) G.cur[C_STONES] += 1; }
            G.bump("hero_pulls");
        } else {
            int def = R::rollItem(rng, r, P.mode == "faction" ? facIdx : -1); const ItemDef& d = DB.items[def]; pl.id = def; pl.rarity = d.r;
            for (auto& it : G.inv) if (it.def == def) { pl.dupe = true; break; }
            if (pl.dupe && G.set.autoConvert) { int ore = DB.bal.dismantleOre[d.r] * 3 / 2; G.cur[C_ORE] += ore; pl.ore = ore; if (d.r >= 4) G.cur[C_STONES] += d.r - 3; }
            else R::addItem(def);
            G.bump("equip_pulls");
        }
        HistEntry h; h.pool = pool; h.kind = pl.kind; h.id = pl.id; h.rarity = pl.rarity; h.dupe = pl.dupe; h.ts = nowSec(); G.history.push_front(h); if (G.history.size() > 200) G.history.pop_back();
        out.push_back(pl);
    }
    G.bump("summons", n); R::checkAchievements(); return out;
}
}
