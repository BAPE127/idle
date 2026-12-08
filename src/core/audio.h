#pragma once
#include "util.h"
enum Sfx { SFX_MOVE, SFX_OK, SFX_BACK, SFX_HIT, SFX_CRIT, SFX_HEAL, SFX_CAST, SFX_ULT, SFX_COIN, SFX_LEVEL, SFX_WIN, SFX_LOSE, SFX_ORB, SFX_ERROR, SFX_SUMMON, SFX_SWING = SFX_SUMMON + 7, SFX_SLASH, SFX_BLUNT, SFX_ARROW, SFX_BOLT, SFX_BOOM, SFX_CHARGE, SFX_ULTHIT, SFX_WARN, SFX_DEATH, SFX_ROAR, SFX_SHIELD, SFX_BUFF, SFX_STAB, SFX_COUNT };   // combat set is synthesised separately for each weapon / effect family
enum Track { MUS_NONE = -1, MUS_MENU, MUS_BATTLE, MUS_SUMMON, MUS_BOSS, MUS_COUNT };
// All audio is synthesised at startup (no asset files, no licensing concerns, tiny package).
namespace Audio {
bool init(); void shutdown(); void play(Sfx s, float vol = 1.f); void music(Track t); void setVolumes(int music0to10, int sfx0to10);
}
