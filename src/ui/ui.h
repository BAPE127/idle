#pragma once
#include "../core/gfx.h"
#include "../core/input.h"
#include "../core/audio.h"
#include "../game/encounter.h"
#include "../game/summon.h"
#include "drawchar.h"
extern float g_enemyTint;   // crimson Nightmare tint for enemy sprites (defined in sprite.cpp)
#include <functional>

struct Screen {
    virtual ~Screen() {}
    virtual void enter() {}
    virtual void resume() {}                         // called when a screen above is popped
    virtual void update(float dt) {}
    virtual void draw() = 0;
    virtual bool overlay() const { return false; }   // draw the screen below as well
    virtual int tipTopic() const { return -1; }      // How-to-Play topic shown once the first time this screen opens
    bool done = false; float age = 0;
};
class App {
public:
    std::vector<std::unique_ptr<Screen>> st; std::string dataDir, saveDir; SaveIO io; bool running = true; float saveT = 0, clockT = 0; float time = 0; bool devShots = false;
    void push(Screen* s); void pop(); void replaceTop(Screen* s); void popTo(int depth);
    void frame(float dt); void save(bool manual = false);
};
extern App app;

namespace ui {
extern Col cText, cDim, cGold, cGood, cBad, cPanel, cLine;
Col rar(int r); Col elem(int e); Col fac(int f);
void background(float t, int region = -1, float dark = 0.f);
void panel(float x, float y, float w, float h, Col accent = cGold, int alpha = 215);
void header(const std::string& title, const std::string& sub = "");
void hints(std::initializer_list<std::pair<Btn, const char*>> h);
void glyph(Btn b, float x, float y, float r = 13);
void resBar(bool all = false);
void bar(float x, float y, float w, float h, float frac, Col c, Col bg = Col{20, 20, 30, 230});
void toast(const std::string& s, Col c = Col{255, 255, 255, 255}); void drawToasts(float dt);
void curIcon(int cur, float x, float y, float s); void cost(int cur, i64 need, float x, float y, float size = 22, bool left = true);
void stars(float x, float y, int n, float r, Col c);
void rarityBadge(float x, float y, int r, float w = 100);
void tabs(const std::vector<std::string>& names, int sel, float x, float y, float w, float h = 34);
void card(const HeroDef& d, int owned, int level, float x, float y, float w, float h, bool sel, float t, bool dim = false);
void bigText(const std::string& s, float x, float y, float size, Col c, Align a = AL_CENTER);
void statRow(const std::string& label, const std::string& val, float x, float y, float w, Col c = cText, float size = 20);
int  nav(int sel, int count, int cols, bool wrap = false);   // d-pad grid navigation
void particles(float t, Col c, float cx, float cy, float r, int n);
std::string heroTitle(const HeroDef& d);
std::string statStr(const std::string& k, float v);
}
// ---- shared helpers for the content screens
namespace ui { std::string prettyDesc(std::string s); std::vector<std::string> modLines(const Mods& m, int maxLines = 12); }          // "+12.0% Attack" style lines for non-zero modifiers
namespace ui { std::string costLine(const R::Cost& c, int fac); }                                // "Gold 1.2K, Shards 3" style summary
struct Pager { int sel = 0, top = 0; void fix(int count, int cols, int rows) { if (count <= 0) { sel = top = 0; return; } sel = clampv(sel, 0, count - 1); int r = sel / cols; if (r < top) top = r; if (r >= top + rows) top = r - rows + 1; top = std::max(0, top); } };
// ---- tutorial
Screen* makeTutorial(int topic = -1, bool contextual = false); bool tutorialGoal(std::string& text, int& tile); int tutorialWorldTopic(); extern bool g_noTips;
// ---- modal screens
Screen* makeConfirm(const std::string& title, const std::string& body, std::function<void()> yes, const char* yesLabel = "Confirm");
Screen* makeMessage(const std::string& title, const std::vector<std::string>& lines, Col accent = Col{240, 200, 80, 255});
Screen* makeRewardPopup(const std::string& title, const R::Reward& rw, const std::vector<std::string>& extra = {}, std::function<void()> done = nullptr);
// ---- game screens (factories)
Screen* makeHub(); Screen* makeCampaign(int chapter = -1); Screen* makeWorld(); void drawLandmark(int k, float x, float y, float s, float t); Screen* makeHeroes(int pickSlot = -1, std::function<void(int)> onPick = nullptr); Screen* makeHeroDetail(std::vector<int> list, int idx, int tab = 0);
Screen* makeEquipment(); Screen* makeSummon(bool equip); Screen* makeIdle(bool welcome = false); Screen* makeModes(); Screen* makeTower(); Screen* makeArena(); Screen* makeBossHunt(); Screen* makeTrials();
Screen* makeDungeon(); Screen* makeLedger(); Screen* makeDaily(int tab = 0); Screen* makeProfile(); Screen* makeStats(); Screen* makeSettings(); Screen* makeTeam(); Screen* makePerks(); Screen* makeAchievements();
Screen* makeBattle(const Encounter& e, std::function<void(const Outcome&)> done, bool arenaChain = false);
Screen* makeEquipPicker(int hero, int slot); Screen* makeOdds(int pool); Screen* makeHistory(); Screen* makeQuickMenu(); Screen* makeGems(); Screen* makeArtifacts(int forHero = -1);
void startBattle(const Encounter& e, std::function<void(const Outcome&)> done);
