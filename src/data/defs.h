#pragma once
#include "../core/util.h"

enum ModKey { M_HP_PCT, M_ATK_PCT, M_DEF_PCT, M_SPD_PCT, M_CRIT, M_CDMG, M_HEAL_POW, M_DMG_RED, M_LIFESTEAL, M_ENERGY_GAIN,
              M_START_ENERGY, M_SKILL_DMG, M_ULT_DMG, M_PEN, M_DODGE, M_MULTI, M_STUN_CH, M_BLEED_CH, M_ACC, M_RES, M_COUNT };
extern const char* MOD_NAMES[M_COUNT];
int modFromName(const std::string& s);
struct Mods {
    float v[M_COUNT];
    Mods() { memset(v, 0, sizeof v); }
    void add(const Mods& o) { for (int i = 0; i < M_COUNT; i++) v[i] += o.v[i]; }
    void addScaled(const Mods& o, float k) { for (int i = 0; i < M_COUNT; i++) v[i] += o.v[i] * k; }
    float& operator[](int i) { return v[i]; }
    float operator[](int i) const { return v[i]; }
};

// ---- turn-based combat data model (see docs/TURNBASED.md) ----
enum FxType { F_DMG, F_HEAL, F_SHIELD, F_EFF, F_CLEANSE, F_DISPEL, F_TM, F_EXTRA, F_ENERGY, F_CD, F_SUMMON, F_REVIVE, F_TYPES };
// target selectors: T = the chosen target (or the attacker/target hit, inside passives); Ea all enemies; Er random enemy; Eo the other enemies; S self;
// Aa all allies; Ao other allies; Al most wounded ally; Ar random ally
enum Tgt { T_T, T_EA, T_ER, T_EO, T_S, T_AA, T_AO, T_AL, T_AR, T_COUNT };
enum TargetMode { TM_ENEMY, TM_ALLY, TM_SELF, TM_AOE, TM_ALLIES, TM_DEAD };
enum EffKind { EF_ATK_UP, EF_DEF_UP, EF_SPD_UP, EF_CR_UP, EF_CD_UP, EF_ACC_UP, EF_REGEN, EF_HOT, EF_IMMUNE, EF_COUNTER, EF_REFLECT, EF_NODEBUFF, EF_TAUNT, EF_GUARD,   // buffs
               EF_POISON, EF_BURN, EF_BLEED, EF_FREEZE, EF_STUN, EF_SLEEP, EF_FEAR, EF_SILENCE, EF_ATK_DOWN, EF_DEF_DOWN, EF_SPD_DOWN, EF_ACC_DOWN, EF_HEAL_DOWN, EF_NOBUFF, EF_NOHEAL, EF_VULN,   // debuffs
               EF_CHARGE, EF_COUNT };
constexpr int EF_FIRST_DEBUFF = EF_POISON;
inline bool effIsBuff(int k) { return k < EF_FIRST_DEBUFF; }
inline bool effIsDebuff(int k) { return k >= EF_FIRST_DEBUFF && k < EF_CHARGE; }
inline bool effIsCC(int k) { return k == EF_FREEZE || k == EF_STUN || k == EF_SLEEP || k == EF_FEAR; }
inline bool effIsDot(int k) { return k == EF_POISON || k == EF_BURN || k == EF_BLEED; }
extern const char* EFF_KEYS[EF_COUNT]; extern const char* EFF_LABEL[EF_COUNT];
int effFromKey(const std::string& s);
struct Fx {
    FxType t = F_DMG; Tgt tg = T_T;
    float m = 0, mh = 0, v = 0, pen = 0, ex = 0, ls = 0, pr = 1, ifd = 0, per = 0, hp = 0, at = 0;   // m: ATK/stat multiplier (dmg, heal, dot tick), mh: fraction of max HP, v: effect strength, pr: land chance
    int n = 1, d = 0, e = 0, sc = 0;                                       // n hits/targets, d turns, e effect kind, sc scaling stat (0 ATK, 1 max HP, 2 DEF)
    bool cr = false, fixed = false; std::string sm;
};
struct Ability { std::string name, desc, anim; int cd = 0, cd0 = 0, cost = 0; TargetMode tm = TM_ENEMY; bool tele = false; std::vector<Fx> fx; };
enum Trig { TR_START, TR_TURN, TR_HIT, TR_ATTACK, TR_CRIT, TR_KILL, TR_ALLYDIE, TR_LOWHP, TR_DEATH, TR_ROUND, TR_NONE };
struct PassiveAb { std::string name, desc; Trig trig = TR_NONE; float pr = 1; std::vector<Fx> fx; int reqKind = 0, reqC = 0, reqN = 0; };   // reqKind 1: N other allies of its kingdom, 2: N allies of class reqC, 3: >=N team heroes of kingdom reqC (self counts), 4: >=N distinct kingdoms, 5: <=N distinct kingdoms, 6: no ally of class reqC
struct ArtifactDef { std::string id, name, flavor, desc, src; int rarity = 4, srcN = 0; Mods mods; PassiveAb pas; bool hasPas = false; };
struct Passive { std::string name, desc; int unlock = 0; Mods mods; };                // stat passives unlocked by ascension
struct Stats { double hp = 0, atk = 0, def = 0, spd = 0; };
struct Look { std::string body, head, ext, wpn; float size = 1; uint8_t skin[3], hair[3], c1[3], c2[3], c3[3]; int hs = 0, aura = 0, cape = 0; };

struct HeroDef {
    std::string id, name, title, faction, cls, element, weapon, lore, story, roleTag;
    int c = 0, fac = 0, elem = 0, rarity = 0, idx = 0;
    Stats base, growth; float crit = 0.06f; float shardScale = 1; float pullW = 1;   // pullW: relative weight when a summon picks among heroes of one rarity
    int acc = 50, res = 40;
    std::vector<Passive> passives; Ability abil[4]; PassiveAb sig;      // abil: basic, skill 1, skill 2, ultimate
    bool melee = true; Look look; std::vector<std::string> weapons;
};
struct Phase { float hp; std::vector<Fx> fx; std::string say; };
struct EnemyDef {
    std::string id, name, role, element, shape; int c = 0, elem = 0, region = 0, idx = 0; uint8_t color[3];
    Stats base; float crit = 0.05f; int acc = 50, res = 40; bool melee = true, boss = false, hunt = false, ledger = false; std::string blurb;
    std::vector<Ability> abil; PassiveAb sig; std::vector<int> rot; std::vector<Phase> phases; bool revive = false; int weak = -1;
};
enum Slot { SL_MAIN, SL_OFF, SL_HELM, SL_CHEST, SL_GLOVES, SL_BOOTS, SL_ACC, SL_ART, SL_COUNT };
extern const char* SLOT_NAMES[SL_COUNT];
struct ItemDef {
    std::string id, name, type, desc, fac, hero; int slot = 0, r = 0, idx = 0, facIdx = -1, heroIdx = -1;
    Mods stats, fx;
};
struct EntRef { int enemy; int slot; float mult; };
struct StageDef { std::string id, name, type, mod; int s = 0, region = 0, n = 0, tier = 0, chapter = 0, kind = 0; std::vector<EntRef> ent; float gold = 1, exp = 1; int firstGems = 0; };
constexpr int STAGES_PER_REGION = 16;
struct ChapterDef { std::string id, name, shortName, lore, boss; int act = 1, kind = 0, region = 0; bool gem = false; };   // kind 0 kingdom, 1 Nightmare Tide, 2 Outer Reaches; every chapter has STAGES_PER_REGION stages
struct RegionDef { std::string id, name, lore, faction, boss, kingdom, gem, gemLore; uint8_t sky[3], ground[3], accent[3]; int bossIdx = 0; Mods gemMods; };
struct FactionDef { std::string id, name, shortName, blurb, strength, weakness; uint8_t color[3], color2[3]; std::vector<Mods> bonus; };
struct Synergy { std::string id, name, desc; std::vector<int> need; Mods mods; };
struct FormationDef { std::string id, name, desc; int front = 2; Mods mods; };
struct PerkDef { std::string id, name, desc; int max = 1; std::vector<int> cost; };
struct PoolPity { int r = -1; int n = 0; bool feat = false; };
struct PoolDef { std::string id, kind, name, desc, cur, mode; int cost1 = 1, cost10 = 10, tenMin = 0; double odds[7]; std::vector<PoolPity> pity; };
struct TowerMod { std::string id, name, desc; };
struct TrialDef { std::string id, faction, name; int facIdx = 0, lv = 0, need = 3; std::map<std::string, int> rewards; };
struct DungeonDef { std::string id, name, desc, reward; int levels = 30; };
struct DailyTask { std::string id, desc, stat; int n = 0; std::map<std::string, int> reward; };
struct AchDef { std::string id, name, desc, stat; i64 n = 0; std::map<std::string, i64> reward; };

struct Balance {
    std::vector<std::string> rarNames; std::vector<std::array<int, 3>> rarColors; std::vector<double> rarStatMult, itemMult; std::vector<int> levelCap, dupeShards, dismantleOre;
    int ascMax = 12; std::vector<std::string> ascLabels; std::vector<int> ascShards, ascStones, ascEss; std::vector<double> ascGold; int capPerRank = 10; double statPerRank = 0.18;
    int awMax = 3; std::vector<int> awReqAsc, awCrystals, awShards; std::vector<double> awGold, awUlt, awMech; double awStat = 0.12;
    int prReqAsc = 6, prCapBonus = 20, prMax = 10, prBase = 10; double prStat = 0.35, prRefund = 0.8;
    double lvExpA = 30, lvExpB = 1.4, lvGoldA = 12, lvGoldB = 1.4, stepStat = 0.10;
    int enhMax = 15; double enhOreA = 6, enhOreB = 1.35, enhGoldA = 150, enhGoldB = 1.3, enhPer = 0.08;
    double idleCapH = 12, idleGold = 60, idleExp = 35, idleOre = 6, idleStone = 1.4, idleEss = 1.2, idleSoul = 4, idleScroll = 0.5, idleItem = 0.9, idleGrowth = 0.032;
    std::vector<std::pair<double, double>> knots;   // (stage, enemy strength multiplier); linear interpolation, flat outside
    int kingdoms = 10;                              // Genesis Gem kingdoms; DB.regions also holds the Outer Reaches realms after them
    double diffAt(double s) const { if (knots.empty()) return 1.0; if (s <= knots.front().first) return knots.front().second; for (size_t i = 1; i < knots.size(); i++) if (s <= knots[i].first) { double f = (s - knots[i - 1].first) / std::max(1e-9, knots[i].first - knots[i - 1].first); return knots[i - 1].second * (1 - f) + knots[i].second * f; } return knots.back().second; }
    double stageMul(double s) const { return exp(stageK * std::min(s, 159.0)) * diffAt(s); }   // enemy strength: exponential for Act I, knot curve beyond
    double statStage(double s) const { return s <= 159 ? s : 159 + (s - 159) * 0.35; }          // enemy speed/level/accuracy/resist growth is flattened after Act I too
    double rewardStage(double s) const { return s <= 159 ? s : 159 + (s - 159) * 0.25; }        // reward/idle growth is flattened after Act I so late income stays sane
    double stageK = 0.03, critDmg = 1.5, enPerHit = 12, enPerHurt = 6, battleTime = 40, bossHp = 1, bossAtk = 1, bossAtkCap = 0.2, bossDef = 1;   // battleTime: round cap; bossHp/bossAtk scale every boss (tuned for turn-based pacing)
    std::vector<std::string> elements; bool elemAdv[6][6]; double advMult = 1.25, disMult = 0.8;
};
struct Database {
    Balance bal;
    std::vector<HeroDef> heroes; std::vector<EnemyDef> enemies; std::vector<ItemDef> items; std::vector<StageDef> stages; std::vector<StageDef> ledgerStages; std::vector<int> ledgerSeals, ledgerArtLevels; /* the 24-level Ledger Realm */ std::vector<RegionDef> regions; std::vector<ChapterDef> chapters; std::vector<ArtifactDef> artifacts;
    std::vector<FactionDef> factions; std::vector<Synergy> synergies; std::vector<FormationDef> formations; std::vector<PerkDef> perks; std::vector<PoolDef> pools;
    std::vector<TowerMod> towerMods, stageMods; std::vector<std::string> huntMods; std::vector<TrialDef> trials; std::vector<DungeonDef> dungeons; std::vector<DailyTask> dailyTasks; std::vector<AchDef> achs;
    std::vector<std::map<std::string, int>> loginRewards; std::vector<int> hunts;  // enemy idx
    std::map<std::string, int> heroIdx, enemyIdx, itemIdx, facIdx, artIdx; std::map<std::string, std::string> legacyHero;   // v1 save hero id -> current id
    std::vector<int> bossRegion;  // enemy idx per region
    bool load(const std::string& dir, std::string& err);
};
extern Database DB;
const char* clsName(int c); extern const char* CLS_SHORT[8]; extern const char* CLS_NAMES[8]; extern const char* ELEM_NAMES[6];
