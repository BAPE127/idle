#pragma once
// Special artifacts: a fixed set of hand-designed items (data/artifacts.json), one equipped per hero.  Owned artifacts are account-wide
// (one copy each) and level 1-5; the equipped artifact adds stats and a team-conditional passive (see docs/ARTIFACTS.md).
#include "rules.h"
namespace Art {
constexpr int MAX_LV = 5;
float scale(int lv);                                      // effect strength multiplier at a level
int level(const std::string& id);                         // 0 = not owned
PassiveAb scaled(const ArtifactDef& a, int lv);           // passive with its numbers scaled to the level
int holder(const std::string& id);                        // hero index wearing it, -1 = nobody
bool grant(const std::string& id, std::string* line);     // true if new (line: message to show); duplicates become Enhancement Ore
bool grantSource(const char* src, int n, std::string* line);   // grant the artifact whose source is (src, n)
void checkGems(std::vector<std::string>& lines);
int syncProgress();                                      // grants artifacts for progress made before they existed (old saves); idempotent, returns the number granted          // artifacts tied to the number of Genesis Gems
R::Cost upgradeCost(int lv); bool upgrade(const std::string& id, std::string* msg);
bool equip(int hero, const std::string& id, std::string* msg);   // moves it from another hero if needed
void unequip(int hero);
std::string sourceText(const ArtifactDef& a);
}
