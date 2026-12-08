// Hero collection grid and the hero detail screen (overview / skills / upgrade / equipment / lore + inspect view).
#include "ui.h"
#include "vfx.h"
namespace {
const char* SORTS[] = {"Power", "Rarity", "Level", "Faction", "Name"};
struct Heroes : Screen {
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
struct Inspect : Screen {
    const HeroDef* d; int pose = 0; bool flip = false; float turn = 1, poseT = 0; bool autoPlay = true; bool overlay() const override { return true; }
    static const char* nm(int i) { static const char* n[] = {"Idle", "Attack", "Skill", "Ultimate", "Hurt", "Victory"}; return n[i]; }
    void update(float dt) override {
        if (input.pressed(B_B) || input.pressed(B_Y)) { Audio::play(SFX_BACK); done = true; return; }
        if (input.pressed(B_L2) || input.pressed(B_R2) || input.pressed(B_X)) { flip = !flip; Audio::play(SFX_MOVE, 0.6f); }
        if (input.pressed(B_RIGHT)) { pose = (pose + 1) % 6; poseT = 0; autoPlay = false; Audio::play(SFX_MOVE, 0.6f); } if (input.pressed(B_LEFT)) { pose = (pose + 5) % 6; poseT = 0; autoPlay = false; Audio::play(SFX_MOVE, 0.6f); }
        if (input.pressed(B_A)) { autoPlay = !autoPlay; poseT = 0; }
        float dur = pose == 3 ? 2.4f : 1.0f; poseT += dt; if (poseT > dur) { poseT = 0; if (autoPlay && pose != 0) {} } float target = flip ? -1.f : 1.f; turn += (target - turn) * clampv(10 * dt, 0.f, 1.f); }
    void draw() override {
        gfx.rect(0, 0, SCR_W, SCR_H, C(4, 3, 12, 240)); Col ec = elemColor(d->elem); UltStyle us = makeUltStyle(d->c, d->elem, d->fac, d->idx + 1);
        gfx.camera(SCR_W / 2.f, SCR_H / 2.f, 1.f); drawSigil(SCR_W / 2.f, 620, 250, app.time * 0.8f, 3 + d->fac % 6, 8, ec, 200); gfx.ellipse(SCR_W / 2.f, 620, 200, 40, alpha(ec, 40)); gfx.cameraOff();
        for (int i = 0; i < 24; i++) elemParticle(d->elem, SCR_W / 2.f + sinf(app.time * 0.7f + i) * 300 + (i - 12) * 18, 650 - fmodf(app.time * 40 + i * 53, 520), app.time, 3 + (i % 3), 160);
        Pose p; p.t = app.time; p.aura = true; float k = clampv(poseT / (pose == 3 ? 2.4f : 1.0f), 0.f, 1.f); int kind[] = {0, 1, 2, 2, 3, 4}; p.kind = kind[pose]; p.k = pose == 0 ? 0 : (pose == 3 ? 0.5f : k);
        float sx = fabsf(turn); p.flip = turn < 0; float s = 3.1f; float cxp = SCR_W / 2.f; (void)sx;
        if (pose == 3) { drawUltStage(us, (UltStage)clampv((int)(k * 3), 0, 2), fmodf(k * 3, 1.f), {cxp, 610}, {cxp + 280, 610}, {90, 40}, app.time); }
        drawHero(*d, cxp, 620, s, p, G.heroes[d->idx].awaken);
        gfx.textShadow(d->name, SCR_W / 2.f, 76, 44, ui::rar(d->rarity), AL_CENTER); gfx.text(d->title, SCR_W / 2.f, 126, 24, ui::cDim, AL_CENTER);
        gfx.text(strf("Pose: %s%s", nm(pose), autoPlay ? "" : "  (manual)"), SCR_W / 2.f, 662 - 14, 22, ui::cGold, AL_CENTER);
        ui::hints({{B_LEFT, "Pose"}, {B_RIGHT, "Pose"}, {B_X, "Turn around"}, {B_A, "Auto"}, {B_B, "Close"}});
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
        else if (tab == 3) { row = ui::nav(row, SL_COUNT, 1); if (input.pressed(B_A)) { Audio::play(SFX_OK); int slot = row, hh = h; app.push(makeEquipPicker(hh, slot)); }
            if (input.pressed(B_X)) { R::autoEquip(h); say("Auto-equipped best items", true); Audio::play(SFX_OK); } if (input.pressed(B_START)) { R::unequip(h, row); say("Unequipped", true); } }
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
        ui::rarityBadge(34, 84, d.rarity, 120); drawElemIcon(d.elem, 190, 96, 12); drawClassIcon(d.c, 220, 96, 12, rc); gfx.text(strf("%s - %s", CLS_NAMES[d.c], ELEM_NAMES[d.elem]), 240, 86, 16, ui::cDim);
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
        panelTitle("Passives", X + 420, Y); for (size_t i = 0; i < d.passives.size() && i < 3; i++) { bool on = hs.owned && R::unlockedMechs(hs) >= 0 && (int)i <= (hs.asc >= 4 ? 2 : (hs.asc >= 2 ? 1 : 0)); Col col = on || !hs.owned ? ui::cText : ui::cDim; gfx.text(d.passives[i].name, X + 420, Y + 38 + i * 70, 20, on ? ui::cGood : col); gfx.wrap(ui::prettyDesc(d.passives[i].desc), X + 420, Y + 60 + i * 70, 400, 16, ui::cDim, 19, 2); }
        panelTitle("Signature Mechanics", X, Y + 232); for (int i = 0; i < 2; i++) { gfx.text(d.mechs[i].name, X, Y + 270 + i * 66, 20, ui::cGold); gfx.wrap(ui::prettyDesc(d.mechs[i].desc), X, Y + 294 + i * 66, 400, 16, ui::cDim, 19, 2); }
        panelTitle("Faction Bonus", X + 420, Y + 232); gfx.text(DB.factions[d.fac].name, X + 420, Y + 270, 20, fromArr(DB.factions[d.fac].color)); gfx.wrap(DB.factions[d.fac].blurb, X + 420, Y + 296, 400, 16, ui::cDim, 19, 3);
        gfx.text("Strength: " + DB.factions[d.fac].strength, X + 420, Y + 372, 15, ui::cGood); gfx.text("Weakness: " + DB.factions[d.fac].weakness, X + 420, Y + 394, 15, ui::cBad);
        if (hs.owned) { auto ml = ui::modLines(c.mods, 6); float yy = Y + 446; gfx.text("Bonuses", X, yy, 18, ui::cGold); for (size_t i = 0; i < ml.size(); i++) gfx.text(ml[i], X + (i % 2) * 200, yy + 26 + (i / 2) * 22, 16, ui::cText); }
    }
    void drawSkills(const HeroDef& d, HeroState& hs, float X, float Y) {
        float yy = Y; auto block = [&](const char* tag, const Ability& a, Col c, const std::string& extra) { gfx.text(tag, X, yy, 16, ui::cDim); gfx.text(a.name, X + 110, yy - 4, 24, c); if (!extra.empty()) gfx.text(extra, X + 830, yy, 17, ui::cDim, AL_RIGHT); gfx.wrap(a.desc, X + 110, yy + 26, 720, 18, ui::cText, 22, 4); yy += 130; };
        block("ACTIVE", d.active, ui::cGood, strf("Cooldown %.0fs", d.active.cd)); float um = DB.bal.awUlt.empty() ? 1.f : (hs.awaken > 0 ? (float)DB.bal.awUlt[hs.awaken - 1] : 1.f); block("ULTIMATE", d.ult, ui::cGold, strf("Power x%.2f - needs full energy", um));
        gfx.text("BASIC", X, yy, 16, ui::cDim); gfx.text(d.melee ? "Melee strike" : "Ranged attack", X + 110, yy - 4, 22, ui::cText); gfx.wrap(strf("Weapon: %s. Every hit builds energy; being hit builds it too. Full energy unleashes the ultimate: a cinematic, class-and-element themed finisher.", d.weapon.c_str()), X + 110, yy + 24, 720, 17, ui::cDim, 21, 3);
        gfx.text("Awakening raises ultimate power and mechanic strength.", X + 110, yy + 100, 17, ui::cDim); (void)scroll; }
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
        gfx.text("Stones, essence and crystals are earned from the campaign, tower, trials and boss hunts.", X, Y + 330, 17, ui::cDim); gfx.text(strf("Shards owned: %d     Stones: %s     %s essence: %s     Crystals: %s", hs.shards, fmtNum((double)G.cur[C_STONES]).c_str(), DB.factions[d.fac].shortName.c_str(), fmtNum((double)G.cur[C_ESS0 + d.fac]).c_str(), fmtNum((double)G.cur[C_CRYSTALS]).c_str()), X, Y + 360, 19, ui::cText);
        gfx.text(strf("Gold %s    EXP %s    Eternity Shards %s", fmtNum((double)G.cur[C_GOLD]).c_str(), fmtNum((double)G.cur[C_EXP]).c_str(), fmtNum((double)G.cur[C_PRESTIGE]).c_str()), X, Y + 392, 19, ui::cText); }
    void drawEquip(int h, float X, float Y) {
        HeroState& hs = G.heroes[h]; if (!hs.owned) { gfx.text("Summon this hero to equip items.", X + 20, Y + 40, 24, ui::cDim); return; }
        for (int s = 0; s < SL_COUNT; s++) { float y = Y + s * 56; bool sel = row == s; gfx.rrect(X - 6, y - 2, 830, 50, 8, sel ? C(60, 50, 20, 230) : C(22, 22, 40, 200)); if (sel) gfx.rrectLine(X - 6, y - 2, 830, 50, 8, ui::cGold, 2);
            gfx.text(SLOT_NAMES[s], X + 6, y + 12, 19, ui::cDim); ItemInst* it = hs.eq[s] ? R::findItem(hs.eq[s]) : nullptr;
            if (it) { const ItemDef& def = DB.items[it->def]; drawItemIcon(s, def.type, X + 168, y + 23, 36, ui::rar(def.r)); gfx.text(def.name + (it->lvl ? strf(" +%d", it->lvl) : ""), X + 200, y + 4, 21, ui::rar(def.r)); auto ml = ui::modLines(R::itemMods(*it), 3); std::string t; for (auto& m : ml) t += m + "   "; gfx.text(t, X + 200, y + 26, 15, ui::cDim); }
            else gfx.text("- empty -", X + 200, y + 12, 19, ui::cDim); }
        gfx.text("A: change   X: auto-equip all   START: unequip slot", X, Y + 456, 17, ui::cDim); }
    void drawLore(const HeroDef& d, float X, float Y) {
        gfx.clip(X - 4, Y - 4, 842, 530); int total = gfx.wrap(d.lore, X, Y - scroll * 24, 820, 20, ui::cText, 25, 99, true); float y2 = Y + (total + 1) * 25 - scroll * 24; gfx.text("Story", X, y2, 22, ui::cGold); int t2 = gfx.wrap(d.story, X, y2 + 32, 820, 19, ui::cDim, 24, 99, true); gfx.unclip();
        int mx = std::max(0, total + t2 + 3 - 20); scroll = std::min(scroll, mx); }
};
}
Screen* makeHeroes(int pickSlot, std::function<void(int)> onPick) { auto* s = new Heroes; s->pick = pickSlot; s->onPick = onPick; return s; }
Screen* makeHeroDetail(std::vector<int> list, int idx, int tab) { auto* s = new Detail; s->list = list; s->idx = clampv(idx, 0, std::max(0, (int)list.size() - 1)); s->tab = tab; return s; }
