#pragma once
#include "save.h"
namespace R {
struct Calc { Stats st; double crit = 0, cdmg = 1.5; Mods mods; float mech[MK_COUNT]; double power = 0; };
struct TeamBonus { Mods mods; std::vector<std::string> labels; };
struct Cost { int64_t gold = 0, exp = 0, shards = 0, stones = 0, ess = 0, crystals = 0, ore = 0; };

int gemsCollected();                                         // Genesis Gems won (one per kingdom guardian cleared)
double stageScale(int s);                                   // global enemy scale for stage index
double power(const Stats& s);
int levelCap(const HeroState& h, const HeroDef& d);
double expCost(int lvl); double goldCost(int lvl);
Mods itemMods(const ItemInst& it, bool includeFx = true);
bool itemFits(const ItemDef& it, int heroIdx);
int enhanceMax(const ItemDef& d); Cost enhanceCost(const ItemInst& it);
double itemScore(const ItemInst& it, int heroIdx);
TeamBonus teamBonus(const TeamSave& t);
Calc heroCalc(int heroIdx, const Mods* extra = nullptr);
double teamPower(const TeamSave& t);
int unlockedMechs(const HeroState& h);

// hero progression actions (return true on success, message in msg)
int levelUp(int h, int maxLevels, std::string* msg = nullptr);  // returns levels gained
Cost ascendCost(int h); bool canAscend(int h); bool ascend(int h, std::string* msg = nullptr);
Cost awakenCost(int h); bool canAwaken(int h); bool awaken(int h, std::string* msg = nullptr);
bool canPrestige(int h); int prestigeGain(int h); bool prestige(int h, std::string* msg = nullptr);
bool pay(const Cost& c, int heroForShards = -1, int ess = -1);
bool canPay(const Cost& c, int heroForShards, int essCur);

// equipment
int addItem(int def); ItemInst* findItem(int uid);
bool equip(int hero, int uid); void unequip(int hero, int slot); void autoEquip(int hero);
bool enhance(int uid, std::string* msg = nullptr); int dismantleValue(const ItemInst& it);
bool dismantle(int uid); int convertDuplicates();   // returns ore gained

// idle
struct IdleRate { double goldMin, expMin, oreHr, stoneHr, essHr, scrollHr, itemHr; };
IdleRate idleRate(); double idleCapSec(); void idleAdvance(double sec);
struct Reward { std::map<std::string, i64> res; std::vector<int> items; };
Reward idleCollect(Rng& rng, double sec);
void grant(const std::map<std::string, i64>& r);
void grantOne(const std::string& key, i64 n);
std::string rewardText(const Reward& r);
int rollItem(Rng& rng, int rarity, int facFilter = -1);
void dailyRollover(); std::vector<int> dailyTasks();     // today's task indices
void checkAchievements(std::vector<std::string>* newlyDone = nullptr);
int resolveCharges(); // reserved
}
