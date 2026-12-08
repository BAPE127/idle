#pragma once
// Runtime for pre-rendered painterly character rigs (tools/artgen): one atlas PNG + one JSON skeleton per character.
// Nodes form a parent chain (offset + rotation about the node origin); drawing composes the chain and blits each part.
#include "../core/gfx.h"
#include "drawchar.h"
struct RigNode { std::string name; int parent = -1, role = 0, sg = 0; float ox = 0, oy = 0, z = 0, pvx = 0, pvy = 0, amp = 0, freq = 0, ph = 0; int rx = 0, ry = 0, rw = 0, rh = 0; };
struct Rig {
    bool ok = false; SDL_Texture* tex = nullptr; int aw = 0, ah = 0; float unit = 2, scale = 1, hip = 86; int tier = 0; std::string weapon;
    std::vector<RigNode> nodes; std::vector<int> order; int idx[24]; unsigned stamp = 0;
};
enum RigRole { RR_ROOT, RR_TORSO, RR_HEAD, RR_ARMB_UP, RR_ARMB_LO, RR_ARMF_UP, RR_ARMF_LO, RR_ARMX_UP, RR_ARMX_LO, RR_WEAPON, RR_OFFHAND, RR_LEGB, RR_LEGF, RR_SWAY, RR_FLAP, RR_ORBIT, RR_COUNT };
// id: character id; group: "heroes" or "enemies". Returns nullptr when no atlas exists (callers fall back to procedural drawing).
const Rig* rigFor(const char* group, const std::string& id);
// Draw at foot position (x, footY); scale = screen px per world unit * 1 (same convention as drawHero). weaponKind picks the attack animation.
void drawRig(const Rig& r, float x, float footY, float scale, const Pose& p, int seed, const std::string& weapon, bool melee, Col aura, bool showAura);
void rigShutdown();
