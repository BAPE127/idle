#pragma once
#include "combat.h"
#include "rules.h"
enum EncKind { EK_CAMPAIGN, EK_TOWER, EK_ARENA, EK_HUNT, EK_TRIAL, EK_DUNGEON, EK_LEDGER };
struct Encounter {
    EncKind kind = EK_CAMPAIGN; int id = 0, level = 0; std::string title, subtitle, modName, modDesc; bool nightmare = false; BattleSetup setup;
    double enemyPower = 0, recPower = 0, teamPower = 0; bool valid = true; std::string whyInvalid; int region = 0; std::vector<double> carry;
};
struct Outcome { bool win = false; R::Reward rw; std::vector<std::string> lines; double damage = 0; int stars = 0; bool firstClear = false; int gem = -1; };
namespace E {
UnitInit heroUnit(int heroIdx, int slot, const Mods& teamMods);
UnitInit enemyUnit(const EnemyDef& d, int slot, double s, float mult, int tier, bool elite, int side = 1, bool curve = true);
void addHeroes(BattleSetup& s, const TeamSave& t, int facRestrict = -1, const std::vector<double>* carry = nullptr);
Encounter campaign(int stage, const TeamSave& t);
Encounter tower(int floor, const TeamSave& t);
Encounter arena(int wave, const TeamSave& t, const std::vector<double>* carry);
Encounter hunt(int huntIdx, const TeamSave& t);
Encounter trial(int trialIdx);                      // auto-builds the strongest faction squad
Encounter dungeon(int dungeon, int level, const TeamSave& t);
Encounter ledger(int level, const TeamSave& t);     // Ledger Realm: level 1..24, always open, own progress (G.ledgerDone)
TeamSave bestFactionTeam(int fac);
Outcome finish(const Encounter& e, const Battle& b);
int towerMod(int floor);                            // index into DB.towerMods
int dungeonTries(); int huntTries(); int arenaTries();
Outcome sweepDungeon(int dungeon, int level);
int ledgerTries(); Outcome sweepLedger(int level);
}
