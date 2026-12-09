#pragma once
#include "../core/util.h"

enum ModKey { M_HP_PCT, M_ATK_PCT, M_DEF_PCT, M_SPD_PCT, M_CRIT, M_CDMG, M_HEAL_POW, M_DMG_RED, M_LIFESTEAL, M_ENERGY_GAIN,
              M_START_ENERGY, M_SKILL_DMG, M_ULT_DMG, M_PEN, M_DODGE, M_MULTI, M_STUN_CH, M_BLEED_CH, M_COUNT };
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

#define MECH_LIST(X) X(crit_chain) X(lifesteal) X(burn_touch) X(poison_touch) X(bleed_touch) X(stun_touch) X(slow_touch) X(execute) X(pierce) X(cleave) \
 X(multishot) X(double_strike) X(energy_siphon) X(mark_prey) X(bloodlust) X(berserk) X(focus_fire) X(sniper) X(shield_break) X(siege) X(chain_arc) X(splash) \
 X(silence_touch) X(thunder_stun) X(thorns) X(counter) X(dodge) X(damage_reduction) X(revive_once) X(start_shield) X(regen) X(provoke) X(frost_armor) \
 X(overheal_shield) X(aura_atk) X(aura_def) X(aura_spd) X(aura_heal) X(energy_aura) X(vengeance) X(soul_harvest) X(crit_heal) X(time_warp) X(echo_cast) \
 X(ult_surge) X(assassin_opening) X(summon_death) X(elem_mastery) X(dot_amp)
enum MechKey {
#define X(n) MK_##n,
    MECH_LIST(X)
#undef X
    MK_COUNT, MK_NONE = -1 };
extern const char* MECH_NAMES[MK_COUNT];
int mechFromName(const std::string& s);

enum FxType { F_DMG, F_HEAL, F_SHIELD, F_BUFF, F_DEBUFF, F_STATUS, F_CLEANSE, F_ENERGY, F_SUMMON, F_REVIVE };
enum Tgt { T_E1, T_EB, T_EA, T_EF, T_ER, T_EL, T_EH, T_S, T_AA, T_AL, T_AR, T_AH };
enum StatusKind { ST_BURN, ST_POISON, ST_BLEED, ST_STUN, ST_FREEZE, ST_SILENCE, ST_TAUNT, ST_REGEN, ST_COUNT };
enum BStat { BS_ATK, BS_DEF, BS_SPD, BS_DODGE, BS_THORNS, BS_CRIT, BS_COUNT };
struct Fx {
    FxType t = F_DMG; Tgt tg = T_E1;
    float m = 0, mh = 0, v = 0, d = 0, pen = 0, ex = 0, ls = 0, pr = 1, hp = 0, at = 0;
    int n = 1, stat = 0, st = 0, mech = -1; bool dash = false, cr = false, ranged = false; std::string sm;
};
struct Ability { std::string name, desc, kind; float cd = 7; std::vector<Fx> fx; };
struct MechDef { int key = -1; float v = 0; std::string name, desc; };
struct Passive { std::string name, desc; int unlock = 0; Mods mods; };
struct Stats { double hp = 0, atk = 0, def = 0, spd = 0; };
struct Look { std::string body, head, ext, wpn; float size = 1; uint8_t skin[3], hair[3], c1[3], c2[3], c3[3]; int hs = 0, aura = 0, cape = 0; };

struct HeroDef {
    std::string id, name, title, faction, cls, element, weapon, lore, story;
    int c = 0, fac = 0, elem = 0, rarity = 0, idx = 0;
    Stats base, growth; float crit = 0.06f; float shardScale = 1;
    std::vector<Passive> passives; MechDef mechs[2]; Ability active, ult;
    bool melee = true; Look look; std::vector<std::string> weapons;
};
struct Phase { float hp; std::vector<Fx> fx; std::string say; };
struct EnemyDef {
    std::string id, name, role, element, shape; int c = 0, elem = 0, region = 0, idx = 0; uint8_t color[3];
    Stats base; float crit = 0.05f; bool melee = true, boss = false, hunt = false; std::string blurb;
    Ability active, ult; MechDef mech; std::vector<Phase> phases; bool revive = false;
};
enum Slot { SL_MAIN, SL_OFF, SL_HELM, SL_CHEST, SL_GLOVES, SL_BOOTS, SL_ACC, SL_ART, SL_COUNT };
extern const char* SLOT_NAMES[SL_COUNT];
struct ItemDef {
    std::string id, name, type, desc, fac, hero; int slot = 0, r = 0, idx = 0, facIdx = -1, heroIdx = -1;
    Mods stats, fx;
};
struct EntRef { int enemy; int slot; float mult; };
struct StageDef { std::string id, name, type; int s = 0, region = 0, n = 0, tier = 0; std::vector<EntRef> ent; float gold = 1, exp = 1; int firstGems = 0; };
constexpr int STAGES_PER_REGION = 16;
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
    double idleCapH = 12, idleGold = 60, idleExp = 35, idleOre = 6, idleStone = 1.4, idleEss = 1.2, idleScroll = 0.5, idleItem = 0.9, idleGrowth = 0.032;
    double stageK = 0.03, critDmg = 1.5, enPerHit = 12, enPerHurt = 6, battleTime = 90;
    std::vector<std::string> elements; int elemAdv[6]; double advMult = 1.25, disMult = 0.85;
};
struct Database {
    Balance bal;
    std::vector<HeroDef> heroes; std::vector<EnemyDef> enemies; std::vector<ItemDef> items; std::vector<StageDef> stages; std::vector<RegionDef> regions;
    std::vector<FactionDef> factions; std::vector<Synergy> synergies; std::vector<FormationDef> formations; std::vector<PerkDef> perks; std::vector<PoolDef> pools;
    std::vector<TowerMod> towerMods; std::vector<TrialDef> trials; std::vector<DungeonDef> dungeons; std::vector<DailyTask> dailyTasks; std::vector<AchDef> achs;
    std::vector<std::map<std::string, int>> loginRewards; std::vector<int> hunts;  // enemy idx
    std::map<std::string, int> heroIdx, enemyIdx, itemIdx, facIdx; std::map<std::string, std::string> legacyHero;   // v1 save hero id -> current id
    std::vector<int> bossRegion;  // enemy idx per region
    bool load(const std::string& dir, std::string& err);
};
extern Database DB;
const char* clsName(int c); extern const char* CLS_SHORT[8]; extern const char* CLS_NAMES[8]; extern const char* ELEM_NAMES[6];
