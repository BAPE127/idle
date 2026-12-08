#pragma once
#include "../core/gfx.h"
#include "../data/defs.h"
struct Pose { float t = 0; int kind = 0; float k = 0; bool flip = false; float alpha = 1; float tint = 0; float lunge = 0; bool aura = true; };  // kind: 0 idle 1 attack 2 cast 3 hurt 4 victory 5 dead
void drawHero(const HeroDef& h, float x, float footY, float scale, const Pose& p, int awaken = 0);
void drawPortrait(const HeroDef& h, float x, float y, float w, float h2, bool dark = false, float t = 0);
void drawEnemy(const EnemyDef& e, float x, float footY, float scale, const Pose& p);
void drawSummon(const std::string& kind, float x, float footY, float scale, const Pose& p, Col tint);
void drawWeaponIcon(const std::string& type, float x, float y, float size, Col c);
void drawItemIcon(int slot, const std::string& type, float x, float y, float size, Col c);
void drawElemIcon(int elem, float x, float y, float r);
void drawClassIcon(int cls, float x, float y, float r, Col c);
