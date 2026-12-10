#pragma once
#include "rules.h"
namespace Sm {
struct Pull { int kind = 0, id = 0, rarity = 0; bool dupe = false, pity = false, featured = false; int shards = 0, ore = 0; };
int bannerCount();                                  // permanent featured banners (one per Legendary+ hero), unlocked by campaign progress
int bannerHero(int k); int bannerUnlockStage(int k); bool bannerUnlocked(int k); int bannersUnlocked();
int bannerSel(); void setBanner(int k); int stepBanner(int dir);   // selection is clamped to unlocked banners
int featuredHero();                                  // hero of the selected banner
std::string pityKey(const PoolDef& p);               // limited banners keep separate pity per featured hero
bool canAfford(int pool, int n); int cost(int pool, int n);
std::array<double, 7> effectiveOdds(int pool);
std::vector<Pull> pull(int pool, int n, int facIdx = -1);
int pityLeft(int pool, int k);
}
