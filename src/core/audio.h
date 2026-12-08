#pragma once
#include "util.h"
enum Sfx { SFX_MOVE, SFX_OK, SFX_BACK, SFX_HIT, SFX_CRIT, SFX_HEAL, SFX_CAST, SFX_ULT, SFX_COIN, SFX_LEVEL, SFX_WIN, SFX_LOSE, SFX_ORB, SFX_ERROR, SFX_SUMMON, SFX_COUNT = SFX_SUMMON + 7 };
enum Track { MUS_NONE = -1, MUS_MENU, MUS_BATTLE, MUS_SUMMON, MUS_BOSS, MUS_COUNT };
// All audio is synthesised at startup (no asset files, no licensing concerns, tiny package).
namespace Audio {
bool init(); void shutdown(); void play(Sfx s, float vol = 1.f); void music(Track t); void setVolumes(int music0to10, int sfx0to10);
}
