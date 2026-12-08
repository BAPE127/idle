// Temporary weak placeholders so partially-built screen sets still link; replaced by real screens.
#include "ui.h"
#define STUB(sig, name) __attribute__((weak)) Screen* name sig { struct S : Screen { void update(float) override { if (input.pressed(B_B) || input.pressed(B_A)) done = true; } void draw() override { ui::background(app.time); ui::header(#name " (coming)"); } }; return new S; }
STUB((int, std::function<void(int)>), makeHeroes) STUB((std::vector<int>, int, int), makeHeroDetail) STUB((), makeEquipment) STUB((bool), makeSummon) STUB((bool), makeIdle) STUB((), makeModes) STUB((), makeTower) STUB((), makeArena)
STUB((), makeBossHunt) STUB((), makeTrials) STUB((), makeDungeon) STUB((int), makeDaily) STUB((), makeProfile) STUB((), makeStats) STUB((), makeSettings) STUB((), makeTeam) STUB((), makePerks) STUB((), makeAchievements) STUB((int), makeOdds) STUB((), makeHistory)
