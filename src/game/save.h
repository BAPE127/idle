#pragma once
#include "../data/defs.h"
#include <set>
#include <deque>

enum Cur { C_GOLD, C_EXP, C_GEMS, C_SCROLL_STD, C_SCROLL_ADV, C_SIGIL, C_TOK_EQUIP, C_TOK_EQUIP_ADV, C_ORE, C_STONES, C_PRESTIGE,
           C_ESS0, C_ESS1, C_ESS2, C_ESS3, C_ESS4, C_ESS5, C_ESS6, C_ESS7, C_ESS8, C_ESS9, C_ESS10, C_ESS11, C_CRYSTALS, C_SOUL, C_COUNT };
constexpr int NUM_ESS = 12;   // one essence per faction (10 kingdoms, the Pantheon, the Ledger = Ledger Seals)
constexpr int NUM_ESS_RANDOM = 11;   // idle/dungeon essence drops never include Ledger Seals (earned only in the Ledger Realm)
extern const char* CUR_KEYS[C_COUNT]; extern const char* CUR_NAMES[C_COUNT];
int curByName(const std::string& s);

struct HeroState {
    int level = 1, asc = 0, awaken = 0, prestige = 0, shards = 0; double expSpent = 0, goldSpent = 0; bool owned = false, fav = false; std::string art;   // art: equipped artifact id
    int eq[SL_COUNT] = {0, 0, 0, 0, 0, 0, 0, 0};   // item uid, 0 = empty
};
struct ItemInst { int uid = 0, def = 0, lvl = 0, owner = -1; bool lock = false; };
struct TeamSave { int formation = 0; int slot[5] = {-1, -1, -1, -1, -1}; std::string name; };
struct HistEntry { int pool = 0, kind = 0, id = 0, rarity = 0; bool dupe = false; i64 ts = 0; };
struct Settings { int music = 6, sfx = 8, speed = 1, autoConvert = 0, showFps = 0, skipFx = 0, autoSkip = 0, swapAB = 0, autoNext = 0, manualBattle = 1, animSkip = 0; };

struct SaveData {
    int version = 2; i64 createdTs = 0, lastWall = 0, playSec = 0; double idleSec = 0;
    i64 cur[C_COUNT] = {};
    std::vector<HeroState> heroes; std::vector<ItemInst> inv; int nextUid = 1;
    TeamSave teams[5]; int activeTeam = 0;
    int cleared = 0;                       // campaign stages cleared (stage index = cleared is next)
    int ledgerDone = 0;   // Ledger Realm levels cleared (0-24)
    int bannerSel = 0;   // selected Limited-Time banner (index into Sm::bannerHero)
    std::map<std::string, std::vector<int>> pity; std::deque<HistEntry> history;
    int towerFloor = 1, towerBest = 0, arenaBest = 0; i64 arenaKills = 0; std::vector<std::string> arenaTeam;
    std::map<std::string, int> arts;   // owned artifacts: id -> level (1-5)
    std::vector<int> huntTier; std::set<std::string> trialsDone; int dungeonDone[8] = {0, 0, 0, 0, 0, 0, 0, 0};
    int dayKeyV = 0, loginStreak = 0, lastLoginDay = 0, loginClaimedDay = 0;
    std::map<std::string, int> daily; std::set<std::string> dailyClaimed;
    std::map<std::string, i64> stats; std::set<std::string> achClaimed; std::map<std::string, int> perks;
    Settings set; std::set<std::string> flags;   // flags: tutorial/seen etc.
    std::string facPick = "solhaven", facEquipPick = "solhaven";

    void init();                             // new game
    i64 stat(const std::string& k) const { auto it = stats.find(k); return it == stats.end() ? 0 : it->second; }
    void bump(const std::string& k, i64 n = 1);   // stats counters + daily counters
    int perk(const std::string& id) const { auto it = perks.find(id); return it == perks.end() ? 0 : it->second; }
};
std::string toJson(const SaveData& s);
bool fromJson(const std::string& text, SaveData& s, std::string& err);

struct SaveIO {
    std::string dir;
    bool save(const SaveData& s, bool rotate = true);        // atomic write + backup rotation
    bool load(SaveData& s, std::string& info);               // tries primary then backups
    static bool validate(const std::string& text, std::string& err);
};
extern SaveData G;   // the live game state
