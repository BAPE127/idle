#pragma once
// Full-body painted character sprites (data/art/ai/<group>/<id>.png, RGBA, cropped to the figure) with procedural animation.
#include "../core/gfx.h"
#include "drawchar.h"
struct Sprite { SDL_Texture* tex = nullptr; int w = 0, h = 0; unsigned stamp = 0; };
const Sprite* spriteFor(const char* group, const std::string& id);   // nullptr if there is no art file
// Draw standing on (x, footY). heightPx = on-screen height of the figure at pose rest; pose animation derives from Pose.
extern float g_enemyTint;   // 0..1: crimson corruption tint for enemy sprites (Nightmare Tide stages)
bool drawSprite(const char* group, const std::string& id, float x, float footY, float heightPx, const Pose& p, int seed, bool melee, Col aura, bool showAura);
// Face/bust crop that fills the box (used by portraits and cards).
bool drawSpriteBust(const char* group, const std::string& id, float x, float y, float w, float h, bool dark, float t);
void spriteShutdown();
