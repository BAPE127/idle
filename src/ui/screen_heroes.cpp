// Hero collection grid and the hero detail screen (overview / skills / upgrade / equipment / lore + inspect view).
#include "ui.h"
#include "../game/artifacts.h"
#include "../game/rules.h"
#include "vfx.h"
namespace {
const char* SORTS[] = {"Power", "Rarity", "Level", "Faction", "Name"};
struct Heroes : Screen {
    int tipTopic() const override { return 3; }
    int pick = -1; std::function<void(int)> onPick; Pager pg; int fFac = -1, fCls = -1, sortMode = 0; bool ownedOnly = false; std::vector<int> list;
    void rebuild() {
        int keep = pg.sel < (int)list.size() ? list[pg.sel] : -1; list.clear();
        for (auto& h : DB.heroes) { if (fFac >= 0 && h.fac != fFac) continue; if (fCls >= 0 && h.c != fCls) continue; if (ownedOnly && !G.heroes[h.idx].owned) continue; list.push_back(h.idx); }
        std::vector<double> pw(DB.heroes.size(), 0); for (int i : list) pw[i] = G.heroes[i].owned ? R::heroCalc(i).power : 0;
        std::stable_sort(list.begin(), list.end(), [&](int a, int b) { bool oa = G.heroes[a].owned, ob = G.heroes[b].owned; if (oa != ob) return oa > ob; const HeroDef &x = DB.heroes[a], &y = DB.heroes[b];
            switch (sortMode) { case 0: return pw[a] > pw[b] || (pw[a] == pw[b] && x.rarity > y.rarity); case 1: return x.rarity > y.rarity; case 2: return G.heroes[a].level > G.heroes[b].level; case 3: return x.fac < y.fac; default: return x.name < y.name; } });
        pg.sel = 0; for (size_t i = 0; i < list.size(); i++) if (list[i] == keep) pg.sel = (int)i; }
    void enter() override { Audio::music(MUS_MENU); rebuild(); }
    void resume() override { rebuild(); }
    void update(float) override {
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; }
        const int cols = 8, rows = 3; pg.sel = ui::nav(pg.sel, (int)list.size(), cols); pg.fix((int)list.size(), cols, rows);
        if (input.pressed(B_R)) { fFac = fFac + 1 >= (int)DB.factions.size() ? -1 : fFac + 1; rebuild(); Audio::play(SFX_MOVE); }
        if (input.pressed(B_L)) { fFac = fFac < 0 ? (int)DB.factions.size() - 1 : fFac - 1; rebuild(); Audio::play(SFX_MOVE); }
        if (input.pressed(B_SELECT)) { fCls = fCls + 1 >= 8 ? -1 : fCls + 1; rebuild(); Audio::play(SFX_MOVE); }
        if (input.pressed(B_X)) { sortMode = (sortMode + 1) % 5; rebuild(); Audio::play(SFX_MOVE); }
        if (input.pressed(B_Y)) { ownedOnly = !ownedOnly; rebuild(); Audio::play(SFX_MOVE); }
        if (input.pressed(B_A) && !list.empty()) { int h = list[pg.sel]; Audio::play(SFX_OK);
            if (pick >= 0) { if (!G.heroes[h].owned) { ui::toast("You do not own this hero", ui::cBad); return; } if (onPick) onPick(h); done = true; } else app.push(makeHeroDetail(list, pg.sel, 0)); }
    }
    void draw() override {
        ui::background(app.time, -1, 0.35f); int owned = 0; for (auto& h : G.heroes) owned += h.owned; ui::header(pick >= 0 ? "Choose a Hero" : "Heroes", list.empty() ? strf("%d / %d collected", owned, (int)DB.heroes.size()) : strf("%d / %d collected   -   %s, %s", owned, (int)DB.heroes.size(), DB.heroes[list[pg.sel]].name.c_str(), DB.heroes[list[pg.sel]].title.c_str())); ui::resBar();
        std::string f1 = fFac < 0 ? "All factions" : DB.factions[fFac].shortName, f2 = fCls < 0 ? "All classes" : CLS_NAMES[fCls]; gfx.text(strf("%s  |  %s  |  Sort: %s%s", f1.c_str(), f2.c_str(), SORTS[sortMode], ownedOnly ? "  |  Owned only" : ""), 28, 70, 20, ui::cGold);
        const int cols = 8, rows = 3; float cw = 146, ch = 178, gx = 7, x0 = (SCR_W - (cols * (cw + gx) - gx)) / 2, y0 = 98;
        for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) { int i = (pg.top + r) * cols + c; if (i >= (int)list.size()) break; const HeroDef& d = DB.heroes[list[i]]; bool own = G.heroes[d.idx].owned; ui::card(d, own, G.heroes[d.idx].level, x0 + c * (cw + gx), y0 + r * (ch + 6), cw, ch, i == pg.sel, app.time, !own); }
        int total = ((int)list.size() + cols - 1) / cols; if (total > rows) { float bh = 3 * (ch + 6) - 6, th = std::max(30.f, bh * rows / total); gfx.rrect(SCR_W - 14, y0 + (bh - th) * pg.top / std::max(1, total - rows), 6, th, 3, C(255, 255, 255, 110)); }
        if (list.empty()) gfx.text("No heroes match these filters.", SCR_W / 2.f, 300, 26, ui::cDim, AL_CENTER);
        ui::hints({{B_A, pick >= 0 ? "Select" : "Details"}, {B_L, "Faction"}, {B_R, "Faction"}, {B_X, "Sort"}, {B_Y, "Owned"}, {B_SELECT, "Class"}, {B_B, "Back"}});
    }
};

// ---------------------------------------------------------------- inspect
static void goldRing(float x, float y, float r, Col glow) {   // ornate medallion frame
    gfx.circle(x, y, r + 9, C(0, 0, 0, 90)); for (int i = 3; i >= 1; i--) gfx.circle(x, y, r + 5 + i * 3, alpha(glow, 16));
    gfx.circle(x, y, r + 5, C(120, 80, 30)); gfx.circle(x, y, r + 3, C(236, 190, 90)); gfx.circle(x, y, r + 0.5f, C(150, 100, 40)); gfx.circle(x, y, r - 2, C(14, 24, 44));
    gfx.ring(x, y, r + 4, 1.6f, C(255, 235, 170)); for (int i = 0; i < 8; i++) { float a = i * 0.7854f + 0.39f; gfx.circle(x + cosf(a) * (r + 5), y + sinf(a) * (r + 5), 2.2f, C(255, 226, 140)); } }
static void laurel(float x, float y, float dir, Col c) { for (int i = 0; i < 6; i++) { float a = -0.9f + i * 0.34f; float px = x + dir * (14 + i * 3.5f), py = y - 6 + sinf(a) * 14 - i * 1.2f; SDL_FPoint q[4] = {{px, py - 5}, {px + dir * 9, py - 1}, {px, py + 5}, {px - dir * 2, py - 1}}; gfx.shape(q, 4, c); } }
struct Inspect : Screen {
    const HeroDef* d; int pose = 0, sel = 0; bool flip = false; float turn = 1, poseT = 0; bool autoPlay = true; bool overlay() const override { return true; }
    static const char* nm(int i) { static const char* n[] = {"Idle", "Attack", "Skill", "Ultimate", "Hurt", "Victory"}; return n[i]; }
    void update(float dt) override {
        if (input.pressed(B_B) || input.pressed(B_Y)) { Audio::play(SFX_BACK); done = true; return; }
        if (input.pressed(B_L2) || input.pressed(B_R2) || input.pressed(B_X)) { flip = !flip; Audio::play(SFX_MOVE, 0.6f); }
        if (input.pressed(B_UP) || input.pressed(B_DOWN)) { sel = (sel + (input.pressed(B_DOWN) ? 1 : 3)) % 4; Audio::play(SFX_MOVE, 0.6f); }
        if (input.pressed(B_RIGHT)) { pose = (pose + 1) % 6; poseT = 0; autoPlay = false; Audio::play(SFX_MOVE, 0.6f); } if (input.pressed(B_LEFT)) { pose = (pose + 5) % 6; poseT = 0; autoPlay = false; Audio::play(SFX_MOVE, 0.6f); }
        if (input.pressed(B_A)) { autoPlay = !autoPlay; poseT = 0; }
        float dur = pose == 3 ? 2.4f : 1.0f; poseT += dt; if (poseT > dur) poseT = 0; float target = flip ? -1.f : 1.f; turn += (target - turn) * clampv(10 * dt, 0.f, 1.f); }
    void draw() override {
        float T = app.time, cxp = SCR_W / 2.f; Col ec = elemColor(d->elem), rc = ui::rar(d->rarity); UltStyle us = makeUltStyle(d->c, d->elem, d->fac, d->idx + 1);
        // study backdrop: warm, deep, with arched shelves and a pool of light behind the hero
        gfx.grad(0, 0, SCR_W, SCR_H, C(34, 22, 30), C(14, 10, 20));
        for (int i = 0; i < 5; i++) { float x = 110 + i * 265; gfx.rrect(x, 110, 150, 330, 70, C(48, 32, 38)); gfx.rrect(x + 10, 120, 130, 310, 62, C(26, 17, 26)); for (int j = 0; j < 4; j++) gfx.rect(x + 14, 190 + j * 62, 122, 5, C(70, 48, 44)); }
        for (int i = 14; i >= 1; i--) gfx.ellipse(cxp, 400, 60 + i * 38, 40 + i * 30, alpha(lerpC(ec, C(255, 170, 70), 0.55f), 9));
        gfx.rect(0, 0, SCR_W, SCR_H, C(0, 0, 0, 40)); gfx.grad(0, 0, SCR_W, 100, C(0, 0, 0, 170), C(0, 0, 0, 0));
        gfx.camera(SCR_W / 2.f, SCR_H / 2.f, 1.f); gfx.ellipse(cxp, 626, 340, 62, C(0, 0, 0, 120)); gfx.ellipse(cxp, 620, 320, 56, C(70, 44, 36)); gfx.ellipse(cxp, 616, 304, 52, C(112, 72, 46));
        drawSigil(cxp, 618, 250, T * 0.8f, 3 + d->fac % 6, 8, lerpC(ec, C(255, 160, 60), 0.5f), 230); gfx.ellipse(cxp, 618, 150, 28, alpha(C(255, 170, 70), 50)); gfx.cameraOff();
        for (int i = 0; i < 26; i++) elemParticle(d->elem, cxp + sinf(T * 0.7f + i) * 280 + (i - 13) * 16, 650 - fmodf(T * 40 + i * 53, 540), T, 3 + (i % 3), 150);
        Pose p; p.t = T; p.aura = true; float k = clampv(poseT / (pose == 3 ? 2.4f : 1.0f), 0.f, 1.f); int kind[] = {0, 1, 2, 2, 3, 4}; p.kind = kind[pose]; p.k = pose == 0 ? 0 : (pose == 3 ? 0.5f : k); p.flip = turn < 0;
        if (pose == 3) drawUltStage(us, (UltStage)clampv((int)(k * 3), 0, 2), fmodf(k * 3, 1.f), {cxp, 610}, {cxp + 280, 610}, {90, 40}, T);
        drawHero(*d, cxp, 590, 2.55f, p, G.heroes[d->idx].awaken);
        // header: rarity gem, title, name
        float gy = 40; for (int i = 4; i >= 1; i--) gfx.circle(cxp, gy, 30 + i * 6, alpha(rc, 14)); SDL_FPoint gm[6] = {{cxp, gy - 26}, {cxp + 22, gy - 8}, {cxp + 14, gy + 20}, {cxp - 14, gy + 20}, {cxp - 22, gy - 8}, {cxp, gy - 26}}; gfx.shape(gm, 5, C(70, 52, 40)); gfx.rrect(cxp - 18, gy - 20, 36, 36, 18, shade(rc, 0.5f)); gfx.circle(cxp, gy - 2, 13, lerpC(rc, C(255, 255, 255), 0.4f)); gfx.circle(cxp - 4, gy - 6, 4.5f, C(255, 255, 255, 220));
        gfx.textShadow(DB.bal.rarNames[clampv(d->rarity, 0, 6)], cxp, 68, 20, lerpC(rc, C(255, 255, 255), 0.35f), AL_CENTER); gfx.textShadow(d->title, cxp, 90, 20, C(255, 236, 190), AL_CENTER); gfx.textShadow(d->name, cxp, 112, 30, lerpC(rc, C(255, 255, 255), 0.55f), AL_CENTER);
        // skill medallions: ultimate / active (left), passives (right)
        const HeroState& hs0 = G.heroes[d->idx];
        struct Sk { float x, y; const char* tag; std::string name, desc; int lv; } sk[4] = {{104, 300, "ULTIMATE SKILL", d->abil[3].name, d->abil[3].desc, 1 + hs0.asc}, {104, 446, "", d->abil[1].name, d->abil[1].desc, 1 + hs0.asc},
            {SCR_W - 104.f, 300, "", d->abil[2].name, d->abil[2].desc, 1 + hs0.asc}, {SCR_W - 104.f, 446, "", d->sig.name, d->sig.desc, 1}};
        for (int i = 0; i < 4; i++) { float x = sk[i].x, y = sk[i].y, r = 40; bool on = i == sel; goldRing(x, y, r, on ? C(255, 220, 120) : ec); gfx.circle(x, y, r - 4, shade(ec, 0.28f)); gfx.circle(x, y - 6, r - 12, alpha(ec, 90)); if (i < 2) drawElemIcon(d->elem, x, y - 2, r * 0.62f); else drawClassIcon(d->c, x, y - 2, r * 0.62f, lerpC(ec, C(255, 255, 255), 0.4f));
            if (i == 0) { gfx.rrect(x - 50, y - r - 30, 132, 20, 4, C(150, 90, 30)); gfx.rrect(x - 48, y - r - 28, 128, 16, 3, C(236, 190, 90)); gfx.text("ULTIMATE SKILL", x + 16, y - r - 29, 13, C(60, 30, 10), AL_CENTER); }
            gfx.circle(x - r * 0.72f, y + r * 0.72f, 12, C(30, 20, 18)); gfx.ring(x - r * 0.72f, y + r * 0.72f, 11, 2, C(236, 190, 90)); gfx.text(std::to_string(sk[i].lv), x - r * 0.72f, y + r * 0.72f - 9, 16, C(255, 245, 220), AL_CENTER);
            if (on) { gfx.ring(x, y, r + 10, 2, alpha(C(255, 235, 170), 120 + (int)(80 * sinf(T * 5)))); } }
        for (int sd = -1; sd <= 1; sd += 2) { float ax = cxp + sd * 270, ay = 520; gfx.tri(ax - sd * 18, ay - 22, ax - sd * 18, ay + 22, ax + sd * 12, ay, C(236, 190, 90)); gfx.tri(ax - sd * 14, ay - 14, ax - sd * 14, ay + 14, ax + sd * 6, ay, C(120, 70, 30)); }
        // skill tooltip
        { auto& K = sk[sel]; float w = 300, x = sel < 2 ? 160 : SCR_W - 160 - w, y = sel % 2 ? 330 : 190; gfx.rrect(x, y, w, 130, 10, C(10, 8, 18, 225)); gfx.rrectLine(x, y, w, 130, 10, C(236, 190, 90, 200), 2); gfx.text(K.name, x + w / 2, y + 8, 21, C(255, 226, 150), AL_CENTER); gfx.wrap(K.desc, x + 14, y + 38, w - 28, 16, ui::cText, 19, 4); }
        // power plaque + stats
        R::Calc cc = R::heroCalc(d->idx); const HeroState& hs = G.heroes[d->idx];
        float py = 596; gfx.rrect(cxp - 150, py - 6, 300, 44, 22, C(30, 20, 28, 240)); gfx.rrectLine(cxp - 150, py - 6, 300, 44, 22, C(236, 190, 90), 3); laurel(cxp - 150, py + 16, -1, C(236, 190, 90)); laurel(cxp + 150, py + 16, 1, C(236, 190, 90));
        gfx.rrect(cxp - 132, py + 4, 22, 24, 6, C(236, 190, 90)); gfx.rect(cxp - 126, py + 8, 10, 16, C(120, 70, 30)); gfx.textShadow(fmtNum(cc.power), cxp + 6, py + 2, 30, C(255, 226, 140), AL_CENTER);
        float sy = 646; const char* lb[4] = {"LV", "HP", "ATK", "DEF"}; std::string vv[4] = {std::to_string(hs.level), fmtNum(cc.st.hp), fmtNum(cc.st.atk), fmtNum(cc.st.def)}; float xs[4] = {cxp - 330, cxp - 150, cxp + 30, cxp + 210};
        for (int i = 0; i < 4; i++) { gfx.text(lb[i], xs[i], sy, 20, i == 0 ? C(255, 220, 120) : (i == 1 ? C(255, 120, 130) : (i == 2 ? C(255, 190, 90) : C(190, 200, 230))), AL_LEFT); gfx.textShadow(vv[i], xs[i] + 58, sy, 22, ui::cText, AL_LEFT); }
        gfx.text(strf("Pose: %s%s", nm(pose), autoPlay ? "" : " (manual)"), cxp, 150, 16, alpha(ui::cDim, 190), AL_CENTER);
        ui::hints({{B_LEFT, "Pose"}, {B_RIGHT, "Pose"}, {B_UP, "Skill"}, {B_X, "Turn around"}, {B_A, "Auto"}, {B_B, "Close"}});
    }
};

// ---------------------------------------------------------------- detail
struct Detail : Screen {
    std::vector<int> list; int idx = 0, tab = 0, row = 0, scroll = 0; float msgT = 0; std::string msg; Col msgC = ui::cGood;
    int hero() const { return list[idx]; }
    void say(const std::string& s, bool ok) { msg = s; msgC = ok ? ui::cGood : ui::cBad; msgT = 2.5f; }
    void enter() override { Audio::music(MUS_MENU); }
    void update(float dt) override {
        msgT = std::max(0.f, msgT - dt); int h = hero(); HeroState& hs = G.heroes[h]; const HeroDef& d = DB.heroes[h];
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; }
        if (input.pressed(B_L)) { tab = (tab + 4) % 5; row = scroll = 0; Audio::play(SFX_MOVE); } if (input.pressed(B_R)) { tab = (tab + 1) % 5; row = scroll = 0; Audio::play(SFX_MOVE); }
        if (input.pressed(B_Y)) { app.push(new Inspect{}); auto* in = static_cast<Inspect*>(app.st.back().get()); in->d = &d; return; }
        if (input.pressed(B_L2)) { idx = (idx + (int)list.size() - 1) % (int)list.size(); row = scroll = 0; Audio::play(SFX_MOVE); } if (input.pressed(B_R2)) { idx = (idx + 1) % (int)list.size(); row = scroll = 0; Audio::play(SFX_MOVE); }
        if (!hs.owned) return;
        if (tab == 2) { row = ui::nav(row, 5, 1); std::string m;
            if (input.pressed(B_A) || input.pressed(B_X)) { Audio::play(SFX_OK); int n = input.pressed(B_X) ? 10 : 1; bool ok = false;
                switch (row) { case 0: { int g = R::levelUp(h, n, &m); ok = g > 0; if (ok) { Audio::play(SFX_LEVEL, 0.6f); G.bump("levels_gained", g); m = strf("Level +%d", g); } else if (m.empty()) m = "Cannot level up (cap, EXP or gold)"; break; }
                    case 1: ok = R::ascend(h, &m); if (ok) Audio::play(SFX_LEVEL); break; case 2: ok = R::awaken(h, &m); if (ok) Audio::play(SFX_LEVEL); break;
                    case 3: if (!R::canPrestige(h)) { m = "Needs high ascension and max level"; } else { int gain = R::prestigeGain(h); app.push(makeConfirm("Prestige " + d.name + "?", strf("Reset level and equipment bonuses for permanent stats. You gain %d Eternity Shards and +%d%% stats.", gain, (int)(DB.bal.prStat * 100)), [this, h]() { std::string mm; if (R::prestige(h, &mm)) { Audio::play(SFX_LEVEL); say(mm, true); } else say(mm, false); }, "Prestige")); return; } break;
                    case 4: { R::autoEquip(h); m = "Best available equipment equipped"; ok = true; break; } }
                say(m, ok); if (!ok) Audio::play(SFX_ERROR, 0.5f); } }
        else if (tab == 3) { row = ui::nav(row, SL_COUNT + 1, 1); if (input.pressed(B_A)) { Audio::play(SFX_OK); int slot = row, hh = h; if (row == SL_COUNT) app.push(makeArtifacts(hh)); else app.push(makeEquipPicker(hh, slot)); }
            if (input.pressed(B_X)) { R::autoEquip(h); say("Auto-equipped best items", true); Audio::play(SFX_OK); } if (input.pressed(B_START)) { if (row == SL_COUNT) hs.art.clear(); else R::unequip(h, row); say("Unequipped", true); } }
        else if (tab == 4 || tab == 1) { if (input.rep(B_DOWN)) scroll += 1; if (input.rep(B_UP)) scroll = std::max(0, scroll - 1); }
        if (input.pressed(B_SELECT)) { hs.fav = !hs.fav; say(hs.fav ? "Marked favourite" : "Favourite removed", true); }
    }
    void panelTitle(const char* t, float x, float y) { gfx.text(t, x, y, 22, ui::cGold); gfx.rect(x, y + 26, 200, 2, alpha(ui::cGold, 120)); }
    void draw() override {
        int h = hero(); const HeroDef& d = DB.heroes[h]; HeroState& hs = G.heroes[h]; ui::background(app.time, -1, 0.4f); ui::header(d.name, d.title); ui::resBar();
        Col fc = fromArr(DB.factions[d.fac].color), rc = ui::rar(d.rarity);
        // left: character stage
        ui::panel(18, 72, 372, 600, rc, 200); gfx.grad(24, 78, 360, 330, alpha(shade(rc, 0.45f), 160), alpha(C(10, 10, 20), 0)); drawSigil(204, 470, 130, app.time * 0.6f, 3 + d.fac % 6, 6, elemColor(d.elem), hs.owned ? 150 : 50);
        Pose p; p.t = app.time; if (!hs.owned) p.tint = 0; drawHero(d, 204, 478, 1.9f, p, hs.awaken); if (!hs.owned) gfx.rect(24, 78, 360, 440, C(0, 0, 0, 150)); ui::particles(app.time, elemColor(d.elem), 204, 330, 120, 10);
        ui::rarityBadge(34, 84, d.rarity, 120); drawElemIcon(d.elem, 190, 96, 12); drawClassIcon(d.c, 220, 96, 12, rc); gfx.text(strf("%s%s%s - %s", d.roleTag.empty() ? "" : d.roleTag.c_str(), d.roleTag.empty() ? "" : " ", CLS_NAMES[d.c], ELEM_NAMES[d.elem]), 240, 86, 16, d.roleTag.empty() ? ui::cDim : ui::cGood);
        ui::stars(36, 514, d.rarity + 1, 8, rc); gfx.text(DB.factions[d.fac].name, 36, 534, 19, fc);
        if (hs.owned) { R::Calc c = R::heroCalc(h); gfx.text(strf("Lv %d / %d", hs.level, R::levelCap(hs, d)), 36, 562, 22, ui::cText); gfx.text(strf("Power %s", fmtNum(c.power).c_str()), 36, 590, 22, ui::cGold); gfx.text(strf("%s%s", DB.bal.ascLabels[hs.asc].c_str(), hs.awaken ? strf("  Awakened %d", hs.awaken).c_str() : ""), 36, 618, 18, ui::cDim); if (hs.prestige) gfx.text(strf("Prestige %d", hs.prestige), 36, 640, 18, C(255, 240, 160)); if (hs.fav) gfx.star(360, 560, 12, ui::cGold); }
        else { gfx.text("Not yet summoned", 36, 570, 22, ui::cDim); gfx.text("Find this hero in summoning.", 36, 600, 17, ui::cDim); }
        // right: tabs
        ui::tabs({"Overview", "Skills", "Upgrade", "Equipment", "Lore"}, tab, 400, 72, 860, 36); float X = 410, Y = 120; ui::panel(400, 114, 860, 556, ui::cLine, 190);
        switch (tab) { case 0: drawOverview(h, X, Y + 6); break; case 1: drawSkills(d, hs, X, Y + 6); break; case 2: drawUpgrade(h, X, Y + 6); break; case 3: drawEquip(h, X, Y + 6); break; default: drawLore(d, X, Y + 6); }
        if (msgT > 0) { float w = gfx.textW(msg, 22) + 40; gfx.rrect(830 - w / 2, 630, w, 34, 8, C(10, 10, 24, 240)); gfx.text(msg, 830, 635, 22, msgC, AL_CENTER); }
        ui::hints({{B_L, "Tab"}, {B_R, "Tab"}, {B_L2, "Prev"}, {B_R2, "Next"}, {B_Y, "Inspect"}, {B_SELECT, "Favourite"}, {B_B, "Back"}});
    }
    void drawOverview(int h, float X, float Y) {
        const HeroDef& d = DB.heroes[h]; HeroState& hs = G.heroes[h]; R::Calc c = hs.owned ? R::heroCalc(h) : R::Calc(); Stats st = hs.owned ? c.st : d.base; panelTitle("Attributes", X, Y);
        const char* nm[] = {"HP", "Attack", "Defense", "Speed"}; double v[] = {st.hp, st.atk, st.def, st.spd}; for (int i = 0; i < 4; i++) ui::statRow(nm[i], fmtNum(v[i]), X, Y + 40 + i * 28, 380);
        ui::statRow("Crit chance", strf("%.1f%%", (hs.owned ? c.crit : d.crit) * 100), X, Y + 152, 380); ui::statRow("Crit damage", strf("%.0f%%", (hs.owned ? c.cdmg : 1.5) * 100), X, Y + 180, 380);
        ui::statRow("Accuracy / Resistance", strf("%.0f / %.0f", hs.owned ? c.acc : (double)d.acc, hs.owned ? c.res : (double)d.res), X, Y + 208, 380);
        panelTitle("Passives", X + 420, Y); for (size_t i = 0; i < d.passives.size() && i < 3; i++) { bool on = hs.owned && (int)i <= (hs.asc >= 4 ? 2 : (hs.asc >= 2 ? 1 : 0)); Col col = on || !hs.owned ? ui::cText : ui::cDim; gfx.text(d.passives[i].name, X + 420, Y + 38 + i * 70, 20, on ? ui::cGood : col); gfx.wrap(ui::prettyDesc(d.passives[i].desc), X + 420, Y + 60 + i * 70, 400, 16, ui::cDim, 19, 2); }
        panelTitle("Passive Ability", X, Y + 232); gfx.text(d.sig.name, X, Y + 270, 20, ui::cGold); gfx.wrap(d.sig.desc, X, Y + 296, 400, 16, ui::cDim, 19, 4);
        panelTitle("Faction Bonus", X + 420, Y + 232); gfx.text(DB.factions[d.fac].name, X + 420, Y + 270, 20, fromArr(DB.factions[d.fac].color)); gfx.wrap(DB.factions[d.fac].blurb, X + 420, Y + 296, 400, 16, ui::cDim, 19, 3);
        gfx.wrap("Strength: " + DB.factions[d.fac].strength, X + 420, Y + 366, 400, 15, ui::cGood, 18, 2); gfx.wrap("Weakness: " + DB.factions[d.fac].weakness, X + 420, Y + 408, 400, 15, ui::cBad, 18, 2);
        if (hs.owned) { auto ml = ui::modLines(c.mods, 6); float yy = Y + 446; gfx.text("Bonuses", X, yy, 18, ui::cGold); for (size_t i = 0; i < ml.size(); i++) gfx.text(ml[i], X + (i % 2) * 200, yy + 26 + (i / 2) * 22, 16, ui::cText); }
    }
    void drawSkills(const HeroDef& d, HeroState& hs, float X, float Y) {
        float yy = Y; auto block = [&](const char* tag, const Ability& a, Col c, const std::string& extra) { gfx.text(tag, X, yy, 15, ui::cDim); gfx.text(a.name, X + 96, yy - 4, 22, c); if (!extra.empty()) gfx.text(extra, X + 830, yy, 16, ui::cDim, AL_RIGHT); gfx.wrap(a.desc, X + 96, yy + 24, 740, 16, ui::cText, 20, 3); yy += 100; };
        static const char* tmn[] = {"single enemy", "single ally", "self", "all enemies", "all allies", "fallen ally"};
        auto ex = [&](const Ability& a) { return strf("%s%s", tmn[a.tm], a.cd > 0 ? strf(" - cooldown %d", a.cd).c_str() : ""); };
        float um = DB.bal.awUlt.empty() ? 1.f : (hs.awaken > 0 ? (float)DB.bal.awUlt[hs.awaken - 1] : 1.f);
        block("BASIC", d.abil[0], ui::cText, ex(d.abil[0])); block("SKILL 1", d.abil[1], ui::cGood, ex(d.abil[1])); block("SKILL 2", d.abil[2], ui::cGood, ex(d.abil[2])); block("ULTIMATE", d.abil[3], ui::cGold, strf("%s - power x%.2f", ex(d.abil[3]).c_str(), um));
        gfx.text("PASSIVE", X, yy, 15, ui::cDim); gfx.text(d.sig.name, X + 96, yy - 4, 22, C(190, 160, 255)); gfx.wrap(d.sig.desc, X + 96, yy + 24, 740, 16, ui::cText, 20, 3); (void)scroll; }
    void costRow(float X, float y, int i, const char* label, const std::string& val, const std::string& cost, bool ok) {
        bool s = row == i; gfx.rrect(X - 6, y - 4, 830, 50, 8, s ? C(60, 50, 20, 230) : C(22, 22, 40, 200)); if (s) gfx.rrectLine(X - 6, y - 4, 830, 50, 8, ui::cGold, 2); gfx.text(label, X + 6, y, 22, ok ? ui::cText : ui::cDim); gfx.text(val, X + 6, y + 24, 15, ui::cDim); gfx.text(cost, X + 815, y + 12, 17, ok ? ui::cGood : ui::cBad, AL_RIGHT); }
    void drawUpgrade(int h, float X, float Y) {
        const HeroDef& d = DB.heroes[h]; HeroState& hs = G.heroes[h]; if (!hs.owned) { gfx.text("Summon this hero to upgrade them.", X + 20, Y + 40, 24, ui::cDim); return; }
        int cap = R::levelCap(hs, d); bool canL = hs.level < cap && G.cur[C_EXP] >= (i64)R::expCost(hs.level) && G.cur[C_GOLD] >= (i64)R::goldCost(hs.level);
        costRow(X, Y, 0, "Level Up  (A: +1   X: +10)", strf("Level %d / %d", hs.level, cap), hs.level >= cap ? "At cap - ascend" : strf("EXP %s  Gold %s", fmtNum(R::expCost(hs.level)).c_str(), fmtNum(R::goldCost(hs.level)).c_str()), canL);
        R::Cost a = R::ascendCost(h); costRow(X, Y + 62, 1, "Ascend", hs.asc >= DB.bal.ascMax ? "Maximum ascension" : DB.bal.ascLabels[hs.asc] + " -> " + DB.bal.ascLabels[std::min(hs.asc + 1, DB.bal.ascMax)], hs.asc >= DB.bal.ascMax ? "MAX" : ui::costLine(a, d.fac), R::canAscend(h));
        R::Cost w = R::awakenCost(h); costRow(X, Y + 124, 2, "Awaken", hs.awaken >= DB.bal.awMax ? "Fully awakened" : strf("Awakening %d -> %d  (needs Ascension %d)", hs.awaken, hs.awaken + 1, DB.bal.awReqAsc[std::min(hs.awaken, DB.bal.awMax - 1)]), hs.awaken >= DB.bal.awMax ? "MAX" : ui::costLine(w, d.fac), R::canAwaken(h));
        costRow(X, Y + 186, 3, "Prestige (Rebirth)", strf("Tier %d / %d  - resets level for permanent +%d%% stats", hs.prestige, DB.bal.prMax, (int)(DB.bal.prStat * 100)), R::canPrestige(h) ? strf("+%d Eternity Shards", R::prestigeGain(h)) : "Locked", R::canPrestige(h));
        costRow(X, Y + 248, 4, "Auto-Equip Best Gear", "Chooses the strongest compatible items", "Free", true);
        gfx.text("Stones, essence, crystals and Soul Dust (covers missing shards) come from play and idle.", X, Y + 330, 17, ui::cDim); gfx.text(strf("Shards: %d (+%s Soul Dust)     Stones: %s     %s essence: %s     Crystals: %s", hs.shards, fmtNum((double)G.cur[C_SOUL]).c_str(), fmtNum((double)G.cur[C_STONES]).c_str(), DB.factions[d.fac].shortName.c_str(), fmtNum((double)G.cur[C_ESS0 + d.fac]).c_str(), fmtNum((double)G.cur[C_CRYSTALS]).c_str()), X, Y + 360, 19, ui::cText);
        gfx.text(strf("Gold %s    EXP %s    Eternity Shards %s", fmtNum((double)G.cur[C_GOLD]).c_str(), fmtNum((double)G.cur[C_EXP]).c_str(), fmtNum((double)G.cur[C_PRESTIGE]).c_str()), X, Y + 392, 19, ui::cText); }
    void drawEquip(int h, float X, float Y) {
        HeroState& hs = G.heroes[h]; if (!hs.owned) { gfx.text("Summon this hero to equip items.", X + 20, Y + 40, 24, ui::cDim); return; }
        for (int s = 0; s < SL_COUNT; s++) { float y = Y + s * 56; bool sel = row == s; gfx.rrect(X - 6, y - 2, 830, 50, 8, sel ? C(60, 50, 20, 230) : C(22, 22, 40, 200)); if (sel) gfx.rrectLine(X - 6, y - 2, 830, 50, 8, ui::cGold, 2);
            gfx.text(SLOT_NAMES[s], X + 6, y + 12, 19, ui::cDim); ItemInst* it = hs.eq[s] ? R::findItem(hs.eq[s]) : nullptr;
            if (it) { const ItemDef& def = DB.items[it->def]; drawItemIcon(s, def.type, X + 168, y + 23, 36, ui::rar(def.r)); gfx.text(def.name + (it->lvl ? strf(" +%d", it->lvl) : ""), X + 200, y + 4, 21, ui::rar(def.r)); auto ml = ui::modLines(R::itemMods(*it), 3); std::string t; for (auto& m : ml) t += m + "   "; gfx.text(t, X + 200, y + 26, 15, ui::cDim); }
            else gfx.text("- empty -", X + 200, y + 12, 19, ui::cDim); }
        { float y = Y + SL_COUNT * 56; bool sel = row == SL_COUNT; gfx.rrect(X - 6, y - 2, 830, 50, 8, sel ? C(60, 50, 20, 230) : C(22, 22, 40, 200)); if (sel) gfx.rrectLine(X - 6, y - 2, 830, 50, 8, ui::cGold, 2);
          gfx.text("Artifact", X + 6, y + 12, 19, ui::cDim); auto it = DB.artIdx.find(hs.art);
          if (it != DB.artIdx.end()) { const ArtifactDef& a = DB.artifacts[it->second]; gfx.text(strf("%s  Lv%d", a.name.c_str(), Art::level(a.id)), X + 168, y + 4, 21, ui::rar(clampv(a.rarity, 0, 6))); std::string t = a.hasPas ? a.pas.desc : a.desc; if (gfx.textW(t, 15) > 640) t = t.substr(0, 78) + "..."; gfx.text(t, X + 168, y + 28, 15, ui::cDim); }
          else gfx.text("- none -  (special effects that reward certain teams)", X + 168, y + 12, 18, ui::cDim); }
        gfx.text("A: change   X: auto-equip gear   START: unequip slot", X, Y + 520, 17, ui::cDim); }
    void drawLore(const HeroDef& d, float X, float Y) {
        gfx.clip(X - 4, Y - 4, 842, 530); int total = gfx.wrap(d.lore, X, Y - scroll * 24, 820, 20, ui::cText, 25, 99, true); float y2 = Y + (total + 1) * 25 - scroll * 24; gfx.text("Story", X, y2, 22, ui::cGold); int t2 = gfx.wrap(d.story, X, y2 + 32, 820, 19, ui::cDim, 24, 99, true); gfx.unclip();
        int mx = std::max(0, total + t2 + 3 - 20); scroll = std::min(scroll, mx); }
};
}
Screen* makeHeroes(int pickSlot, std::function<void(int)> onPick) { auto* s = new Heroes; s->pick = pickSlot; s->onPick = onPick; return s; }
Screen* makeHeroDetail(std::vector<int> list, int idx, int tab) { auto* s = new Detail; s->list = list; s->idx = clampv(idx, 0, std::max(0, (int)list.size() - 1)); s->tab = tab; return s; }
