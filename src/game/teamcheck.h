#pragma once
// Team planning aids: which roles a team covers (healer, cleanse, tank, control, debuffs, turn-meter) and whether equipped artifacts will be active.
#include "rules.h"
struct RoleChip { const char* name; bool have; const char* hint; };
struct ArtNote { std::string text; bool active; };
std::vector<RoleChip> teamRoles(const TeamSave& t);
std::vector<ArtNote> teamArtifactNotes(const TeamSave& t);
