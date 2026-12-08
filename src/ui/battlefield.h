#pragma once
#include "../core/gfx.h"
// Layered, animated 2.5D battlefield per region. Layers are drawn through the world camera with depth-scaled parallax.
void drawBattlefield(float t, int region, float boost = 0.f);      // boost 0..1: ultimate/phase intensity (brightens ambience)
