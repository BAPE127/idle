#pragma once
#include "rules.h"
namespace Sm {
struct Pull { int kind = 0, id = 0, rarity = 0; bool dupe = false, pity = false, featured = false; int shards = 0, ore = 0; };
int featuredHero();                                  // weekly limited hero
bool canAfford(int pool, int n); int cost(int pool, int n);
std::array<double, 7> effectiveOdds(int pool);
std::vector<Pull> pull(int pool, int n, int facIdx = -1);
int pityLeft(int pool, int k);
}
