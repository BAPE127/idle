#include "save.h"
#include <fstream>
#include <sstream>
#include <nlohmann/json.hpp>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
using nlohmann::json;
SaveData G;
const char* CUR_KEYS[C_COUNT] = {"gold","exp","gems","scroll_std","scroll_adv","sigil","tok_equip","tok_equip_adv","ore","stones","prestige","ess0","ess1","ess2","ess3","ess4","ess5","ess6","ess7","ess8","ess9","ess10","ess11","crystals","soul"};
const char* CUR_NAMES[C_COUNT] = {"Gold","Hero EXP","Aether Orbs","Hero Scrolls","Advanced Scrolls","Faction Sigils","Forge Tokens","Adv. Forge Tokens","Enhancement Ore","Ascension Stones","Eternity Shards",
  "Solhaven Essence","Elderwild Essence","Zaharan Essence","Cinderdeep Essence","Frostmarch Essence","Tidehollow Essence","Cogspire Essence","Stormcrest Essence","Nightveil Essence","Hollowdeep Essence","Pantheon Essence","Ledger Seals","Awakening Crystals","Soul Dust"};
int curByName(const std::string& s) { for (int i = 0; i < C_COUNT; i++) if (s == CUR_KEYS[i]) return i; return -1; }

void SaveData::init() {
    *this = SaveData(); createdTs = nowSec(); lastWall = createdTs; heroes.assign(DB.heroes.size(), HeroState()); huntTier.assign(DB.hunts.size(), 1);
    cur[C_GOLD] = 50000; cur[C_EXP] = 20000; cur[C_GEMS] = 1500; cur[C_SCROLL_STD] = 10; cur[C_SCROLL_ADV] = 2; cur[C_TOK_EQUIP] = 10; cur[C_SIGIL] = 2; cur[C_ESS11] = 25;
    // starter squad: a balanced common/uncommon band so the first team can fight immediately
    const char* starters[] = {"tomas_wren", "bram_ironhand", "elsie_marrow", "pip_larkspur", "willow_brook"};
    for (int i = 0; i < 5; i++) { int h = DB.heroIdx.at(starters[i]); heroes[h].owned = true; teams[0].slot[i] = h; }
    teams[0].name = "Team 1"; for (int t = 1; t < 5; t++) teams[t].name = strf("Team %d", t + 1);
    idleSec = 0; flags.insert("new");
}
void SaveData::bump(const std::string& k, i64 n) { stats[k] += n; daily[k] += (int)n; }

static json modsJ(const std::map<std::string,int>& m) { json j = json::object(); for (auto& p : m) j[p.first] = p.second; return j; }
std::string toJson(const SaveData& s) {
    json d;
    d["created"] = s.createdTs; d["lastWall"] = s.lastWall; d["play"] = s.playSec; d["idle"] = s.idleSec;
    json cur = json::object(); for (int i = 0; i < C_COUNT; i++) cur[CUR_KEYS[i]] = s.cur[i]; d["cur"] = cur;
    json hs = json::object();
    for (size_t i = 0; i < s.heroes.size() && i < DB.heroes.size(); i++) { const HeroState& h = s.heroes[i]; if (!h.owned && h.shards == 0) continue;
        json o; o["o"] = h.owned; o["l"] = h.level; o["a"] = h.asc; o["w"] = h.awaken; o["p"] = h.prestige; o["s"] = h.shards; o["xs"] = h.expSpent; o["gs"] = h.goldSpent; o["f"] = h.fav; if (!h.art.empty()) o["ar"] = h.art;
        o["e"] = std::vector<int>(h.eq, h.eq + SL_COUNT); hs[DB.heroes[i].id] = o; }
    d["heroes"] = hs;
    json inv = json::array(); for (auto& it : s.inv) inv.push_back({it.uid, DB.items[it.def].id, it.lvl, it.owner >= 0 ? DB.heroes[it.owner].id : std::string(""), it.lock ? 1 : 0});
    d["inv"] = inv; d["nextUid"] = s.nextUid;
    json teams = json::array(); for (int t = 0; t < 5; t++) { json o; o["f"] = s.teams[t].formation; o["n"] = s.teams[t].name; json sl = json::array();
        for (int k = 0; k < 5; k++) sl.push_back(s.teams[t].slot[k] >= 0 ? DB.heroes[s.teams[t].slot[k]].id : std::string("")); o["s"] = sl; teams.push_back(o); }
    d["teams"] = teams; d["activeTeam"] = s.activeTeam; d["cleared"] = s.cleared;
    d["bn"] = s.bannerSel; d["ld"] = s.ledgerDone; json pity = json::object(); for (auto& p : s.pity) pity[p.first] = p.second; d["pity"] = pity;
    json hist = json::array(); for (auto& h : s.history) hist.push_back({h.pool, h.kind, h.id, h.rarity, h.dupe ? 1 : 0, h.ts}); d["hist"] = hist;
    d["tower"] = {s.towerFloor, s.towerBest}; d["arena"] = {s.arenaBest, s.arenaKills}; d["arenaTeam"] = s.arenaTeam; d["huntTier"] = s.huntTier; d["arts"] = s.arts;
    d["trials"] = s.trialsDone; d["dungeon"] = std::vector<int>(s.dungeonDone, s.dungeonDone + 8);
    d["day"] = {s.dayKeyV, s.loginStreak, s.lastLoginDay, s.loginClaimedDay}; d["daily"] = modsJ(s.daily); d["dailyClaimed"] = s.dailyClaimed;
    json st = json::object(); for (auto& p : s.stats) st[p.first] = p.second; d["stats"] = st; d["ach"] = s.achClaimed; d["perks"] = modsJ(s.perks); d["flags"] = s.flags;
    d["set"] = {s.set.music, s.set.sfx, s.set.speed, s.set.autoConvert, s.set.showFps, s.set.skipFx, s.set.autoSkip, s.set.swapAB, s.set.autoNext, s.set.manualBattle, s.set.animSkip};
    d["fac"] = {s.facPick, s.facEquipPick};
    json root; root["v"] = s.version; std::string body = d.dump(); root["crc"] = strf("%08x", crc32(body.data(), body.size())); root["data"] = d;
    return root.dump();
}
bool SaveIO::validate(const std::string& text, std::string& err) {
    try { json r = json::parse(text); if (!r.contains("v") || !r.contains("crc") || !r.contains("data")) { err = "missing fields"; return false; }
        std::string body = r["data"].dump(); if (strf("%08x", crc32(body.data(), body.size())) != r["crc"].get<std::string>()) { err = "checksum mismatch"; return false; }
        return true; } catch (std::exception& e) { err = e.what(); return false; }
}
bool fromJson(const std::string& text, SaveData& s, std::string& err) {
    if (!SaveIO::validate(text, err)) return false;
    try {
        json r = json::parse(text); int v = r["v"]; json& d = r["data"];   // non-const: a missing key reads as null and throws (caught below) instead of asserting
        if (v > 2) { err = "save is from a newer version"; return false; }
        // v1 -> v2: the six-faction roster became ten kingdoms plus the Pantheon; hero ids are remapped by rarity order.
        auto mapId = [&](const std::string& id) -> std::string { if (v >= 2) return id; auto m = DB.legacyHero.find(id); return m == DB.legacyHero.end() ? id : m->second; };
        s = SaveData(); s.version = 2; s.heroes.assign(DB.heroes.size(), HeroState());
        s.createdTs = d["created"]; s.lastWall = d["lastWall"]; s.playSec = d["play"]; s.idleSec = d["idle"];
        for (int i = 0; i < C_COUNT; i++) if (d["cur"].contains(CUR_KEYS[i])) s.cur[i] = d["cur"][CUR_KEYS[i]];
        for (auto it = d["heroes"].begin(); it != d["heroes"].end(); ++it) { auto f = DB.heroIdx.find(mapId(it.key())); if (f == DB.heroIdx.end()) continue; HeroState& h = s.heroes[f->second]; json& o = it.value();
            h.owned = o["o"]; h.level = o["l"]; h.asc = o["a"]; h.awaken = o["w"]; h.prestige = o["p"]; h.shards = o["s"]; h.expSpent = o["xs"]; h.goldSpent = o["gs"]; h.fav = o["f"]; h.art = o.value("ar", std::string()); if (!h.art.empty() && !DB.artIdx.count(h.art)) h.art.clear();
            for (int k = 0; k < SL_COUNT; k++) h.eq[k] = o["e"][k]; }
        for (auto& a : d["inv"]) { auto f = DB.itemIdx.find(a[1].get<std::string>()); if (f == DB.itemIdx.end()) continue; ItemInst it; it.uid = a[0]; it.def = f->second; it.lvl = a[2];
            std::string ow = a[3]; ow = mapId(ow); it.owner = ow.empty() || !DB.heroIdx.count(ow) ? -1 : DB.heroIdx[ow]; it.lock = a[4].get<int>() != 0; s.inv.push_back(it); }
        s.nextUid = d["nextUid"];
        for (int t = 0; t < 5; t++) { json& o = d["teams"][t]; s.teams[t].formation = o["f"]; s.teams[t].name = o["n"]; for (int k = 0; k < 5; k++) { std::string id = mapId(o["s"][k].get<std::string>()); s.teams[t].slot[k] = id.empty() || !DB.heroIdx.count(id) ? -1 : DB.heroIdx[id]; } }
        s.activeTeam = d["activeTeam"]; s.cleared = d["cleared"];
        if (d.contains("ld") && d["ld"].is_number_integer()) s.ledgerDone = clampv(d["ld"].get<int>(), 0, 99);
        if (d.contains("bn") && d["bn"].is_number_integer()) s.bannerSel = std::max(0, d["bn"].get<int>());
        for (auto it = d["pity"].begin(); it != d["pity"].end(); ++it) s.pity[it.key()] = it.value().get<std::vector<int>>();
        for (auto& h : d["hist"]) { HistEntry e; e.pool = h[0]; e.kind = h[1]; e.id = h[2]; e.rarity = h[3]; e.dupe = h[4].get<int>() != 0; e.ts = h[5]; s.history.push_back(e); }
        s.towerFloor = d["tower"][0]; s.towerBest = d["tower"][1]; s.arenaBest = d["arena"][0]; s.arenaKills = d["arena"][1]; s.arenaTeam = d["arenaTeam"].get<std::vector<std::string>>(); for (auto& id : s.arenaTeam) id = mapId(id);
        if (d.contains("arts")) for (auto it = d["arts"].begin(); it != d["arts"].end(); ++it) if (DB.artIdx.count(it.key())) s.arts[it.key()] = clampv(it.value().get<int>(), 1, 5);
        s.huntTier = d["huntTier"].get<std::vector<int>>(); s.huntTier.resize(DB.hunts.size(), 1); s.trialsDone = d["trials"].get<std::set<std::string>>();
        for (int i = 0; i < 8 && i < (int)d["dungeon"].size(); i++) s.dungeonDone[i] = d["dungeon"][i];
        s.dayKeyV = d["day"][0]; s.loginStreak = d["day"][1]; s.lastLoginDay = d["day"][2]; s.loginClaimedDay = d["day"][3];
        for (auto it = d["daily"].begin(); it != d["daily"].end(); ++it) s.daily[it.key()] = it.value(); s.dailyClaimed = d["dailyClaimed"].get<std::set<std::string>>();
        for (auto it = d["stats"].begin(); it != d["stats"].end(); ++it) s.stats[it.key()] = it.value(); s.achClaimed = d["ach"].get<std::set<std::string>>();
        for (auto it = d["perks"].begin(); it != d["perks"].end(); ++it) s.perks[it.key()] = it.value(); s.flags = d["flags"].get<std::set<std::string>>();
        auto& st = d["set"]; s.set.music = st[0]; s.set.sfx = st[1]; s.set.speed = st[2]; s.set.autoConvert = st[3]; s.set.showFps = st[4]; s.set.skipFx = st[5]; s.set.autoSkip = st[6]; if (st.size() > 8) { s.set.swapAB = st[7]; s.set.autoNext = st[8]; } if (st.size() > 10) { s.set.manualBattle = st[9]; s.set.animSkip = st[10]; }
        s.facPick = d["fac"][0]; s.facEquipPick = d["fac"][1];
        if (!DB.facIdx.count(s.facPick)) s.facPick = DB.factions[0].id; if (!DB.facIdx.count(s.facEquipPick)) s.facEquipPick = DB.factions[0].id;
        // sanity repair
        for (auto& h : s.heroes) { h.level = clampv(h.level, 1, 999); h.asc = clampv(h.asc, 0, 12); h.awaken = clampv(h.awaken, 0, 3); }
        for (int i = 0; i < C_COUNT; i++) if (s.cur[i] < 0) s.cur[i] = 0;
        s.cleared = clampv(s.cleared, 0, (int)DB.stages.size()); s.activeTeam = clampv(s.activeTeam, 0, 4); s.towerFloor = std::max(0, s.towerFloor); s.towerBest = std::max(0, s.towerBest); s.arenaBest = std::max(0, s.arenaBest);
        for (auto& t : s.teams) { t.formation = clampv(t.formation, 0, std::max(0, (int)DB.formations.size() - 1)); std::set<int> seen; for (int& k : t.slot) { if (k >= 0 && !seen.insert(k).second) k = -1; } }
        for (int& x : s.dungeonDone) x = clampv(x, 0, 60); for (int& x : s.huntTier) x = clampv(x, 1, 99);
        s.set.music = clampv(s.set.music, 0, 10); s.set.sfx = clampv(s.set.sfx, 0, 10); s.set.speed = clampv(s.set.speed, 1, 3);
        for (auto& it : s.inv) it.lvl = clampv(it.lvl, 0, 99);
        return true;
    } catch (std::exception& e) { err = e.what(); return false; }
}

static bool readFile(const std::string& p, std::string& out) { std::ifstream f(p, std::ios::binary); if (!f) return false; std::stringstream ss; ss << f.rdbuf(); out = ss.str(); return true; }
static bool writeAtomic(const std::string& path, const std::string& data) {
    std::string tmp = path + ".tmp"; int fd = open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644); if (fd < 0) return false;
    size_t off = 0; while (off < data.size()) { ssize_t w = write(fd, data.data() + off, data.size() - off); if (w <= 0) { close(fd); return false; } off += (size_t)w; }
    fsync(fd); close(fd); return rename(tmp.c_str(), path.c_str()) == 0;
}
static i64 mtimeOf(const std::string& p) { struct stat st; return stat(p.c_str(), &st) == 0 ? (i64)st.st_mtime : 0; }
bool SaveIO::save(const SaveData& s, bool rotate) {
    mkdir(dir.c_str(), 0755);
    std::string text = toJson(s), err, main = dir + "/save.json", b1 = dir + "/save.bak1", b2 = dir + "/save.bak2";
    if (!validate(text, err)) { LOGF("refusing to write invalid save: %s", err.c_str()); return false; }
    if (rotate) {   // keep a fresh-ish and an older known-good copy
        std::string cur; i64 now = nowSec();
        if (readFile(main, cur) && validate(cur, err)) {
            if (now - mtimeOf(b1) > 300 || mtimeOf(b1) == 0) { std::string old; if (readFile(b1, old) && validate(old, err) && now - mtimeOf(b2) > 1800) writeAtomic(b2, old); writeAtomic(b1, cur); }
        }
    }
    return writeAtomic(main, text);
}
bool SaveIO::load(SaveData& s, std::string& info) {
    const char* names[] = {"save.json", "save.bak1", "save.bak2"};
    for (int i = 0; i < 3; i++) { std::string text, err; if (!readFile(dir + "/" + names[i], text)) continue;
        if (fromJson(text, s, err)) { info = i == 0 ? "loaded" : strf("recovered from %s", names[i]); return true; }
        LOGF("save %s unusable: %s", names[i], err.c_str()); }
    info = "no save found"; return false;
}
