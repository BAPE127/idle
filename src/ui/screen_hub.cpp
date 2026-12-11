#include "ui.h"
#include "battlefield.h"
namespace {
const char* TILE_NAMES[6] = {"World Map", "Heroes", "Equipment", "Summoning", "Game Modes", "Rewards"};
const char* TILE_SUB[6] = {"Fight the war", "Your roster", "Gear up", "Call new allies", "Tower & more", "Idle & daily"};
void tileIcon(int i, float cx, float cy, float t) {
    switch (i) {
    case 0: gfx.line(cx - 34, cy + 30, cx + 30, cy - 34, C(220, 230, 245), 7); gfx.line(cx + 34, cy + 30, cx - 30, cy - 34, C(220, 230, 245), 7); gfx.line(cx - 40, cy + 22, cx - 26, cy + 36, C(160, 110, 60), 6); gfx.line(cx + 40, cy + 22, cx + 26, cy + 36, C(160, 110, 60), 6); gfx.star(cx, cy - 4, 14, C(255, 215, 80), 5); break;
    case 1: if (G.teams[G.activeTeam].slot[0] >= 0) drawPortrait(DB.heroes[G.teams[G.activeTeam].slot[0]], cx - 36, cy - 44, 72, 88, false, t); break;
    case 2: drawItemIcon(SL_OFF, "shield", cx - 20, cy + 4, 60, C(190, 160, 80)); drawItemIcon(SL_MAIN, "sword", cx + 18, cy - 6, 64, C(200, 215, 235)); break;
    case 3: { float pr = 0.5f + 0.5f * sinf(t * 2.2f); gfx.circle(cx, cy, 36 + pr * 4, C(150, 90, 255, 70)); gfx.circle(cx, cy, 26, C(120, 80, 240)); gfx.circle(cx - 8, cy - 8, 8, C(255, 255, 255, 190)); gfx.star(cx, cy, 18, C(255, 235, 140), 4); ui::particles(t, C(200, 170, 255), cx, cy, 42, 7); break; }
    case 4: for (int k = 0; k < 4; k++) gfx.rrect(cx - 26 + k * 3, cy + 28 - k * 18, 52 - k * 6, 15, 3, shade(C(150, 160, 190), 0.7f + 0.1f * k)); gfx.tri(cx - 6, cy - 40, cx + 6, cy - 40, cx, cy - 56, C(255, 215, 80)); break;
    default: gfx.rrect(cx - 34, cy - 4, 68, 38, 6, C(140, 90, 50)); gfx.rrect(cx - 36, cy - 22, 72, 22, 8, C(170, 110, 60)); gfx.rect(cx - 4, cy - 8, 8, 14, C(255, 215, 80)); gfx.rect(cx - 34, cy + 6, 68, 4, C(90, 55, 30)); gfx.star(cx + 30, cy - 32 + sinf(t * 3) * 3, 8, C(255, 235, 140), 4); break;
    }
}
struct Hub : Screen {
    int sel = 0;
    void enter() override { Audio::music(MUS_MENU); }
    void resume() override { Audio::music(MUS_MENU); }
    void open(int i) {
        Audio::play(SFX_OK);
        switch (i) { case 0: app.push(makeWorld()); break; case 1: app.push(makeHeroes()); break; case 2: app.push(makeEquipment()); break; case 3: app.push(makeSummon(false)); break; case 4: app.push(makeModes()); break; default: app.push(makeIdle()); }
    }
    void update(float dt) override {
        sel = ui::nav(sel, 6, 3); if (input.pressed(B_A)) open(sel);
        if (input.pressed(B_Y)) app.push(makeIdle()); if (input.pressed(B_X)) app.push(makeDaily()); if (input.pressed(B_START)) app.push(makeQuickMenu()); if (input.pressed(B_SELECT)) app.push(makeTeam());
    }
    void draw() override {
        drawBattlefield(app.time, 5, 0); gfx.cameraOff(); gfx.gradH(0, 0, 640, SCR_H, C(8, 10, 24, 175), C(8, 10, 24, 105)); gfx.gradH(640, 0, 640, SCR_H, C(8, 10, 24, 105), C(8, 10, 24, 140)); ui::resBar(true); float t = app.time;
        // logo
        gfx.textShadow("ETERNAL", 52, 46, 70, C(255, 225, 120)); gfx.textShadow("DOMINION", 56, 112, 56, C(190, 150, 255)); gfx.text("An Idle Fantasy RPG", 58, 176, 20, ui::cDim);
        // team showcase
        const TeamSave& tm = G.teams[G.activeTeam]; float gy = 470; gfx.ellipse(330, gy + 6, 300, 36, C(0, 0, 0, 80)); gfx.ellipse(330, gy + 2, 285, 30, C(60, 40, 100, 120));
        int front = DB.formations[tm.formation].front; int nf = 0, nb = 0; for (int i = 0; i < 5; i++) if (tm.slot[i] >= 0) (i < front ? nf : nb)++;
        int fi = 0, bi = 0; for (int i = 0; i < 5; i++) { int h = tm.slot[i]; if (h < 0) continue; bool fr = i < front; float x = fr ? 450 - fi * 8 : 190 + bi * 100; float y = fr ? gy - 30 + fi * 36 : gy - 40 + (bi % 2) * 30; if (fr) { x = 420; fi++; y = gy - 40 + (fi - 1) * 60; } else { bi++; x = 130 + (bi - 1) * 95; y = gy - 50 + ((bi - 1) % 2) * 36; }
            Pose p; p.t = t + i; drawHero(DB.heroes[h], x + 40, y + 20, 1.05f, p, G.heroes[h].awaken); }
        // active team label
        gfx.rrect(60, 500, 520, 36, 8, C(10, 10, 24, 190)); gfx.text(strf("%s   Power %s", tm.name.c_str(), fmtNum(R::teamPower(tm)).c_str()), 76, 506, 21, ui::cText); auto tb = R::teamBonus(tm); std::string lab; for (auto& l : tb.labels) lab += l + "  "; gfx.text(lab, 72, 540, gfx.fitSize(lab, 17, 500), ui::cGood);
        // idle panel
        R::IdleRate r = R::idleRate(); double sec = G.idleSec, cap = R::idleCapSec(); ui::panel(60, 570, 520, 100, ui::cGold, 200);
        gfx.text("Idle Rewards", 78, 578, 22, ui::cGold); gfx.text(strf("%s / %s", fmtTime((i64)sec).c_str(), fmtTime((i64)cap).c_str()), 560, 580, 19, ui::cDim, AL_RIGHT); ui::bar(78, 610, 484, 12, (float)(sec / cap), sec >= cap ? C(255, 120, 80) : C(240, 200, 80));
        ui::curIcon(C_GOLD, 92, 640, 22); gfx.text(fmtNum(r.goldMin * sec / 60), 108, 628, 20, ui::cText); ui::curIcon(C_EXP, 252, 640, 22); gfx.text(fmtNum(r.expMin * sec / 60), 268, 628, 20, ui::cText); gfx.text("Y: Collect", 560, 628, 19, ui::cGold, AL_RIGHT);
        // tiles
        for (int i = 0; i < 6; i++) { float x = 640 + (i % 3) * 200, y = 150 + (i / 3) * 250; bool s = i == sel; float w = 184, h = 232, lift = s ? -6 + sinf(t * 4) * 2 : 0;
            gfx.rrect(x + 4, y + 6 + lift, w, h, 14, C(0, 0, 0, 100)); gfx.rrect(x, y + lift, w, h, 14, s ? C(50, 38, 80, 245) : C(22, 20, 44, 235)); gfx.grad(x + 3, y + 3 + lift, w - 6, h * 0.55f, s ? C(120, 90, 200, 120) : C(70, 60, 120, 60), C(0, 0, 0, 0)); gfx.rrectLine(x, y + lift, w, h, 14, s ? ui::cGold : ui::cLine, s ? 4 : 2);
            tileIcon(i, x + w / 2, y + 100 + lift, t); gfx.textShadow(TILE_NAMES[i], x + w / 2, y + 168 + lift, 26, s ? ui::cGold : ui::cText, AL_CENTER); gfx.text(TILE_SUB[i], x + w / 2, y + 200 + lift, 16, ui::cDim, AL_CENTER);
            bool dot = (i == 5 && (G.idleSec > 600 || G.loginClaimedDay != G.dayKeyV)) || (i == 3 && (G.cur[C_SCROLL_STD] > 0 || G.cur[C_SCROLL_ADV] > 0)) || (i == 2 && G.cur[C_TOK_EQUIP] > 0); if (dot) { gfx.circle(x + w - 16, y + 18 + lift, 9, C(255, 70, 70)); gfx.circle(x + w - 16, y + 18 + lift, 5, C(255, 150, 150)); } }
        { std::string hs_ = strf("Stage %d / %d   Gems %d / %d   Heroes %d / %d   Tower %d", std::min(G.cleared + 1, (int)DB.stages.size()), (int)DB.stages.size(), R::gemsCollected(), DB.bal.kingdoms, (int)std::count_if(G.heroes.begin(), G.heroes.end(), [](const HeroState& h) { return h.owned; }), (int)DB.heroes.size(), G.towerBest); gfx.text(hs_, 640, 112, gfx.fitSize(hs_, 20, 590), ui::cDim); }
        { std::string gt; int gtile = -1; if (tutorialGoal(gt, gtile)) { float pr = 0.5f + 0.5f * sinf(t * 4); gfx.rrect(640, 640, 600, 36, 10, C(40, 28, 8, 220)); gfx.rrectLine(640, 640, 600, 36, 10, alpha(ui::cGold, 160 + (int)(80 * pr)), 2); gfx.text(gt, 940, 647, gfx.fitSize(gt, 21, 570), ui::cGold, AL_CENTER);
            float x = 640 + (gtile % 3) * 200, y = 150 + (gtile / 3) * 250; gfx.rrectLine(x - 3, y - 3, 190, 238, 16, alpha(ui::cGold, 120 + (int)(120 * pr)), 4); float ay = y + 14 + 6 * pr; gfx.tri(x + 92 - 12, ay - 12, x + 92 + 12, ay - 12, x + 92, ay + 6, alpha(ui::cGold, 240)); }
        }
        ui::hints({{B_A, "Open"}, {B_Y, "Collect"}, {B_X, "Daily"}, {B_SELECT, "Team"}, {B_START, "Menu"}});
    }
};
struct QuickMenu : Screen {
    int sel = 0; bool overlay() const override { return true; }
    const char* items[12] = {"How to Play", "Genesis Gems", "Artifacts", "Player Profile", "Statistics", "Achievements", "Eternity Perks", "Team Formations", "Summon History", "Settings", "Save Game", "Quit to Desktop"};
    void update(float) override {
        if (input.pressed(B_B) || input.pressed(B_START)) { Audio::play(SFX_BACK); done = true; return; } sel = ui::nav(sel, 12, 1, true);
        if (input.pressed(B_A)) { Audio::play(SFX_OK); switch (sel) { case 0: app.push(makeTutorial(-1, false)); break; case 1: app.push(makeGems()); break; case 2: app.push(makeArtifacts()); break; case 3: app.push(makeProfile()); break; case 4: app.push(makeStats()); break; case 5: app.push(makeAchievements()); break; case 6: app.push(makePerks()); break; case 7: app.push(makeTeam()); break; case 8: app.push(makeHistory()); break; case 9: app.push(makeSettings()); break;
            case 10: app.save(true); break; default: app.push(makeConfirm("Quit", "Save and quit the game?", []() { app.save(); app.running = false; }, "Quit")); } }
    }
    void draw() override {
        gfx.rect(0, 0, SCR_W, SCR_H, C(0, 0, 0, 150)); float w = 420, h = 100 + 12 * 46, x = (SCR_W - w) / 2, y = (SCR_H - h) / 2; ui::panel(x, y, w, h); ui::bigText("Menu", SCR_W / 2.f, y + 12, 34, ui::cGold);
        for (int i = 0; i < 12; i++) { bool s = i == sel; if (s) gfx.rrect(x + 16, y + 66 + i * 46, w - 32, 40, 8, C(80, 60, 20, 230)); gfx.text(items[i], x + w / 2, y + 71 + i * 46, 24, s ? ui::cGold : ui::cText, AL_CENTER); }
    }
};
}
Screen* makeHub() { return new Hub; }
Screen* makeQuickMenu() { return new QuickMenu; }
