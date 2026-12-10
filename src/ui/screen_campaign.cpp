#include "ui.h"
namespace {
struct Campaign : Screen {
    int startChapter = -1;
    int region = 0, sel = 0;   // region = chapter index (0-9 kingdoms, 10-19 Nightmare Tide, 20-24 Outer Reaches)
    static int nChap() { return (int)DB.chapters.size(); }
    const ChapterDef& chap() const { return DB.chapters[region]; }
    void enter() override { region = clampv(std::max(0, G.cleared) / STAGES_PER_REGION, 0, nChap() - 1); if (G.cleared >= (int)DB.stages.size()) region = nChap() - 1; if (startChapter >= 0) region = clampv(startChapter, 0, nChap() - 1); sel = clampv(G.cleared - region * STAGES_PER_REGION, 0, STAGES_PER_REGION - 1); Audio::music(MUS_MENU); introCheck(); }
    void introCheck() { std::string f = strf("seen_region_%d", region); if (!G.flags.count(f)) { G.flags.insert(f); showLore(); } }
    void showLore() { struct Lore : Screen { int r; bool overlay() const override { return true; } void update(float) override { if (age > 0.2f && (input.pressed(B_A) || input.pressed(B_B))) { Audio::play(SFX_OK); done = true; } }
        void draw() override { gfx.rect(0, 0, SCR_W, SCR_H, C(0, 0, 0, 190)); float w = 900, h = 420, x = (SCR_W - w) / 2, y = (SCR_H - h) / 2; const ChapterDef& ch = DB.chapters[r]; const RegionDef& d = DB.regions[ch.region]; Col ac = fromArr(d.accent); if (ch.kind == 1) ac = lerpC(ac, C(210, 40, 90), 0.5f); ui::panel(x, y, w, h, ac); ui::bigText(gfx.fit(ch.name, 44, w - 80), SCR_W / 2.f, y + 20, gfx.fitSize(ch.name, 44, w - 80), ac); gfx.wrap(ch.lore, x + 50, y + 90, w - 100, 24, ui::cText, 32, 5); if (ch.kind == 0) gfx.wrap(strf("%s - %s", d.gem.c_str(), d.gemLore.c_str()), x + 50, y + 232, w - 100, 20, ui::cGold, 28, 3); gfx.text(strf("Guardian: %s", DB.enemies[d.bossIdx].name.c_str()), SCR_W / 2.f, y + h - 80, 24, ui::cBad, AL_CENTER); gfx.text("Press A", SCR_W / 2.f, y + h - 40, 20, ui::cDim, AL_CENTER); } };
        auto* l = new Lore; l->r = region; app.push(l); }
    bool unlocked(int r) { return G.cleared >= r * STAGES_PER_REGION; }
    int idx() { return region * STAGES_PER_REGION + sel; }
    void launch() {
        int si = idx(); if (si > G.cleared) { ui::toast("Clear the previous stage first", ui::cBad); Audio::play(SFX_ERROR); return; }
        Encounter e = E::campaign(si, G.teams[G.activeTeam]); if (g_verbose) fprintf(stderr,"launch si=%d valid=%d why=%s\n",si,(int)e.valid,e.whyInvalid.c_str()); startBattle(e, [this](const Outcome& o) {
            if (o.win && G.set.autoNext && idx() < G.cleared && idx() < (int)DB.stages.size() - 1 && sel < STAGES_PER_REGION - 1) { sel++; launch(); return; }
            if (o.win && sel < STAGES_PER_REGION - 1 && idx() < G.cleared) sel++; if (o.win && !o.rw.res.empty() && o.firstClear && DB.stages[idx() - (sel > 0 ? 0 : 0)].type != "x") {} });
    }
    void update(float) override {
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; }
        if (input.rep(B_RIGHT)) { if (sel < STAGES_PER_REGION - 1) { sel++; Audio::play(SFX_MOVE, 0.7f); } } if (input.rep(B_LEFT)) { if (sel > 0) { sel--; Audio::play(SFX_MOVE, 0.7f); } }
        if (input.pressed(B_R) && region < nChap() - 1 && unlocked(region + 1)) { region++; sel = 0; Audio::play(SFX_MOVE); introCheck(); } if (input.pressed(B_L) && region > 0) { region--; sel = 0; Audio::play(SFX_MOVE); }
        if (input.pressed(B_A)) { Audio::play(SFX_OK); launch(); } if (input.pressed(B_X)) app.push(makeTeam()); if (input.pressed(B_Y)) { G.set.autoNext ^= 1; ui::toast(G.set.autoNext ? "Auto-advance ON" : "Auto-advance OFF", ui::cGold); }
        if (input.pressed(B_SELECT)) showLore();
    }
    void nodePos(int i, float& x, float& y) { x = 90 + i * 72.f; y = 270 + sinf(i * 0.62f) * 70 + (i % 2) * 10; }
    void draw() override {
        const ChapterDef& ch = chap(); g_enemyTint = ch.kind == 1 ? 1.f : 0.f; ui::background(app.time, ch.region); const RegionDef& rd = DB.regions[ch.region]; if (ch.kind == 1) gfx.rect(0, 0, SCR_W, SCR_H, C(70, 0, 36, 80));
        { int lk = ch.region; float fx = lk >= 10 ? 0.f : 0.f; (void)fx; drawLandmark(lk, 640, lk >= 10 ? 330.f : 392.f, lk >= 10 ? 1.9f : 1.75f, app.time); gfx.rect(0, 64, SCR_W, 336, C(8, 8, 24, 100)); if (ch.kind == 1) gfx.rect(0, 64, SCR_W, 336, C(110, 0, 60, 50)); }
        std::string sub = ch.kind == 0 ? strf("Act I  -  %d / %d  -  %s %s", region + 1, DB.bal.kingdoms, rd.gem.c_str(), G.cleared >= (region + 1) * STAGES_PER_REGION ? "(recovered)" : "(guarded)") : (ch.kind == 1 ? strf("Act II  -  %d / %d", region - DB.bal.kingdoms + 1, DB.bal.kingdoms) : strf("Act III  -  Realm %d / %d", region - 2 * DB.bal.kingdoms + 1, nChap() - 2 * DB.bal.kingdoms));
        ui::header(ch.name, sub); ui::resBar();
        Col acc = fromArr(rd.accent); if (ch.kind == 1) acc = lerpC(acc, C(210, 40, 90), 0.5f); for (int i = 0; i < STAGES_PER_REGION - 1; i++) { float x0, y0, x1, y1; nodePos(i, x0, y0); nodePos(i + 1, x1, y1); bool done = region * STAGES_PER_REGION + i < G.cleared; gfx.line(x0, y0, x1, y1, done ? alpha(acc, 220) : C(60, 60, 80, 200), 6); }
        for (int i = 0; i < STAGES_PER_REGION; i++) { float x, y; nodePos(i, x, y); int si = region * STAGES_PER_REGION + i; const StageDef& st = DB.stages[si]; bool clear = si < G.cleared, cur = si == G.cleared, lock = si > G.cleared; float r = (st.type == "boss" || st.type == "final") ? 26.f : (st.type == "mini" || st.type == "elite" ? 20.f : 16.f);
            Col c = clear ? ui::cGold : (cur ? C(255, 255, 255) : C(70, 70, 95)); if (cur) gfx.circle(x, y, r + 8 + sinf(app.time * 5) * 3, alpha(acc, 90)); gfx.circle(x, y, r + 3, C(0, 0, 0, 160)); gfx.circle(x, y, r, lock ? C(50, 50, 70) : shade(c, 0.5f)); gfx.ring(x, y, r, 3, c);
            if (st.type == "boss" || st.type == "final") { gfx.text("B", x, y - 14, 26, lock ? ui::cDim : ui::cBad, AL_CENTER); } else gfx.text(strf("%d", i + 1), x, y - 11, 20, lock ? ui::cDim : C(255, 255, 255), AL_CENTER);
            if (st.type == "elite") gfx.star(x + r * 0.8f, y - r * 0.8f, 7, C(255, 120, 120), 4); if (st.type == "mini") gfx.star(x + r * 0.8f, y - r * 0.8f, 8, C(255, 170, 60), 5);
            if (i == sel) { gfx.rrectLine(x - r - 8, y - r - 8, r * 2 + 16, r * 2 + 16, 10, C(255, 255, 255), 3); } }
        // info panel
        int si = idx(); const StageDef& st = DB.stages[si]; Encounter e = E::campaign(si, G.teams[G.activeTeam]); float px = 60, py = 400, pw = 1160, ph = 270; ui::panel(px, py, pw, ph, acc);
        gfx.textShadow(st.name, px + 24, py + 14, 32, ui::cGold); const char* tn = st.type == "boss" ? (st.kind == 0 ? "GEM GUARDIAN" : (st.kind == 1 ? "NIGHTMARE BOSS" : "REALM GUARDIAN")) : (st.type == "final" ? "FINAL BOSS" : (st.type == "mini" ? "MINI-BOSS" : (st.type == "elite" ? "ELITE" : "Normal"))); gfx.text(tn, px + 24, py + 56, 21, st.type == "normal" ? ui::cDim : ui::cBad);
        bool cleared = si < G.cleared; gfx.text(cleared ? "Cleared" : (si == G.cleared ? "Next stage" : "Locked"), px + pw - 24, py + 18, 22, cleared ? ui::cGood : (si == G.cleared ? ui::cGold : ui::cDim), AL_RIGHT);
        float tp = e.teamPower, rp = e.recPower; gfx.text("Team Power", px + 24, py + 100, 20, ui::cDim); gfx.text(fmtNum(tp), px + 215, py + 100, 22, tp >= rp ? ui::cGood : ui::cBad); gfx.text("Recommended", px + 24, py + 132, 20, ui::cDim); gfx.text(fmtNum(rp), px + 215, py + 132, 22, ui::cText);
        ui::bar(px + 24, py + 168, 280, 14, rp > 0 ? (float)(tp / (rp * 1.5)) : 1, tp >= rp ? C(90, 220, 110) : C(230, 90, 90)); gfx.text(tp >= rp ? "Strong enough" : (tp >= rp * 0.75f ? "Risky" : "Too weak"), px + 24, py + 190, 19, tp >= rp ? ui::cGood : (tp >= rp * 0.75f ? ui::cGold : ui::cBad));
        gfx.text("Enemies", px + 360, py + 100, 20, ui::cDim); for (auto& u : e.setup.units) if (u.side == 1) { Pose p; p.t = app.time; p.flip = true; float xx = px + 440 + (u.slot) * 110.f; if (u.boss) drawEnemy(*u.ed, px + 600, py + 235, 0.8f, p); else drawEnemy(*u.ed, xx, py + 235, 0.75f, p); }
        if (!e.modName.empty()) { float bw = pw - 300; gfx.rrect(px + 250, py + 50, bw, 32, 8, C(90, 26, 26, 235)); gfx.text(e.modName + ": " + e.modDesc, px + 262, py + 56, 16, C(255, 200, 160)); }
        double m = exp(DB.bal.idleGrowth * DB.bal.rewardStage(st.s)); gfx.text("Rewards", px + pw - 220, py + 100, 20, ui::cDim); ui::curIcon(C_GOLD, px + pw - 214, py + 144, 22); gfx.text(fmtNum(DB.bal.idleGold * m * 9 * st.gold * (cleared ? 0.4 : 1)), px + pw - 196, py + 132, 20, ui::cText); ui::curIcon(C_EXP, px + pw - 214, py + 176, 22); gfx.text(fmtNum(DB.bal.idleExp * m * 7 * st.exp * (cleared ? 0.4 : 1)), px + pw - 196, py + 164, 20, ui::cText);
        if (!cleared && si == G.cleared) { ui::curIcon(C_GEMS, px + pw - 214, py + 208, 22); gfx.text(strf("%d (first clear)", st.firstGems * 2), px + pw - 196, py + 196, 20, ui::cGood); }
        gfx.text(G.set.autoNext ? "Auto-advance: ON" : "Auto-advance: off", 60, 370, 18, G.set.autoNext ? ui::cGood : ui::cDim);
        ui::hints({{B_A, "Battle"}, {B_X, "Team"}, {B_Y, "Auto-advance"}, {B_L, "Prev"}, {B_R, "Next chapter"}, {B_SELECT, "Story"}, {B_B, "Back"}}); g_enemyTint = 0;
    }
};
}
Screen* makeCampaign(int chapter) { auto* c = new Campaign; c->startChapter = chapter; return c; }
