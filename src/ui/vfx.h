#pragma once
#include "../core/gfx.h"
// Ultimate-ability visual language. Every ultimate is composed from: class motif x element palette/particles x faction sigil x per-hero variant.
// A cinematic runs six stages: BUILDUP, PREP, ACTIVATION, MAIN, IMPACT, RECOVERY.
enum UltStage { US_BUILD, US_PREP, US_ACT, US_MAIN, US_IMPACT, US_RECOVER, US_COUNT };
struct UltStyle { int cls = 0, elem = 0, fac = 0, variant = 0, n = 4; Col c1, c2; uint32_t h = 1; };
UltStyle makeUltStyle(int cls, int elem, int fac, uint32_t seed);
struct V2 { float x, y; };
// k = 0..1 progress inside the stage. caster/focus in world coordinates; spread = half-extent of the target group.
void drawUltStage(const UltStyle& s, UltStage st, float k, V2 caster, V2 focus, V2 spread, float t);
void drawSigil(float x, float y, float r, float rot, int sides, int runes, Col c, int a);       // rotating rune circle on the ground (flattened by ry)
void elemParticle(int elem, float x, float y, float t, float size, int alphaV);               // single ambient particle in element style
Col elemColor(int e); Col elemColor2(int e);
