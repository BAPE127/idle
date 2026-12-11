// Idle/welcome-back rewards, the Game Modes menu, Tower, Endless Arena, Boss Hunts, Faction Trials and the Equipment Dungeons.
#include "ui.h"
#include "vfx.h"
namespace {
TeamSave& team() { return G.teams[G.activeTeam]; }
bool teamReady() { for (int i = 0; i < 5; i++) if (team().slot[i] >= 0) return true; return false; }
void rewardPopup(const std::string& title, const Outcome& o) { app.push(makeRewardPopup(title, o.rw, o.lines)); }
void powerBar(float x, float y, float w, double have, double rec) { ui::bar(x, y, w, 14, (float)clampv(have / std::max(1.0, rec * 1.3), 0.0, 1.0), have >= rec ? ui::cGood : ui::cBad); gfx.text(strf("Your power %s / recommended %s", fmtNum(have).c_str(), fmtNum(rec).c_str()), x, y + 18, 17, have >= rec ? ui::cGood : ui::cBad); }
void teamStrip(float x, float y) { for (int i = 0; i < 5; i++) { int h = team().slot[i]; gfx.rrect(x + i * 70, y, 64, 64, 8, C(14, 14, 30, 220)); if (h >= 0) { gfx.rrectLine(x + i * 70, y, 64, 64, 8, ui::rar(DB.heroes[h].rarity), 2); drawPortrait(DB.heroes[h], x + i * 70 + 2, y + 2, 60, 60, false, app.time); } else gfx.rrectLine(x + i * 70, y, 64, 64, 8, ui::cLine, 2); } }

// ------------------------------------------------------------ idle / welcome back
struct Idle : Screen {
    bool welcome; float flashT = 0;
    void enter() override { if (welcome) Audio::play(SFX_WIN, 0.6f); }
    void collect() {
        if (G.idleSec < 30) { ui::toast("Nothing to collect yet", ui::cDim); Audio::play(SFX_ERROR, 0.5f); return; }
        Rng rng(nowSec() ^ (i64)(G.idleSec * 7)); R::Reward rw = R::idleCollect(rng, G.idleSec); double secs = G.idleSec; G.idleSec = 0; R::grant(rw.res); for (int d : rw.items) R::addItem(d); G.bump("idle_collects"); G.stats["equip_owned"] = (i64)G.inv.size(); R::checkAchievements(); app.save();
        std::vector<std::string> ex; ex.push_back("Collected " + fmtTime((i64)secs) + " of idle progress"); app.push(makeRewardPopup("Idle Rewards", rw, ex)); }
    void update(float dt) override { flashT += dt; if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } if (input.pressed(B_A) || input.pressed(B_Y)) collect(); }
    void draw() override {
        ui::background(app.time, -1, 0.3f); ui::header(welcome ? "Welcome Back!" : "Idle Rewards", welcome ? "Your heroes kept fighting while you were away" : ""); ui::resBar(); R::IdleRate r = R::idleRate(); double sec = G.idleSec, cap = R::idleCapSec(); bool full = sec >= cap - 1;
        ui::panel(160, 90, 960, 540, ui::cGold, 225); gfx.textShadow(fmtTime((i64)sec), SCR_W / 2.f, 112, 64, full ? ui::cGold : C(255, 255, 255), AL_CENTER); gfx.text(full ? "Idle storage is full - collect to keep earning!" : strf("of %s maximum (%dh cap, extend with Eternity perks)", fmtTime((i64)cap).c_str(), (int)(cap / 3600)), SCR_W / 2.f, 184, 20, full ? ui::cBad : ui::cDim, AL_CENTER);
        ui::bar(260, 222, 760, 22, (float)(sec / cap), full ? ui::cBad : C(90, 200, 120));
        struct Row { int cur; double v; const char* l; }; Row rows[] = {{C_GOLD, r.goldMin * sec / 60, "Gold"}, {C_EXP, r.expMin * sec / 60, "Hero EXP"}, {C_ORE, r.oreHr * sec / 3600, "Enhancement Ore"}, {C_STONES, r.stoneHr * sec / 3600, "Ascension Stones"}, {C_SCROLL_STD, r.scrollHr * sec / 3600, "Hero Scrolls"}, {C_CRYSTALS, floor(sec / 3600 / 2), "Awakening Crystals"}, {C_SOUL, r.soulHr * sec / 3600, "Soul Dust"}};
        for (int i = 0; i < 7; i++) { float x = 220 + (i % 2) * 430, y = 268 + (i / 2) * 50; gfx.rrect(x, y, 400, 48, 8, C(20, 20, 40, 220)); ui::curIcon(rows[i].cur, x + 28, y + 24, 30); gfx.text(rows[i].l, x + 56, y + 12, 21, ui::cText); gfx.text("~" + fmtNum(rows[i].v), x + 384, y + 12, 22, ui::cGold, AL_RIGHT); }
        gfx.text(strf("Also earns about %.1f equipment drops and %.1f essence per hour. Rate scales with your campaign progress (stage %d).", r.itemHr, r.essHr, G.cleared), SCR_W / 2.f, 482, 17, ui::cDim, AL_CENTER);
        gfx.text(strf("Per hour: %s gold, %s EXP", fmtNum(r.goldMin * 60).c_str(), fmtNum(r.expMin * 60).c_str()), SCR_W / 2.f, 508, 19, ui::cText, AL_CENTER);
        float pr = 0.5f + 0.5f * sinf(flashT * 5); gfx.rrect(SCR_W / 2.f - 140, 546, 280, 54, 12, sec >= 30 ? alpha(C(120, 90, 20), (int)(200 + 50 * pr)) : C(40, 40, 50, 230)); gfx.rrectLine(SCR_W / 2.f - 140, 546, 280, 54, 12, sec >= 30 ? ui::cGold : ui::cDim, 3); gfx.text("Collect", SCR_W / 2.f + 10, 556, 28, ui::cText, AL_CENTER); ui::glyph(B_A, SCR_W / 2.f - 70, 573, 13);
        ui::hints({{B_A, "Collect"}, {B_B, "Close"}});
    }
};
// ------------------------------------------------------------ modes menu
struct Modes : Screen {
    int tipTopic() const override { return 7; }
    int sel = 0; const char* nm[7] = {"Tower of Eternity", "Endless Arena", "Boss Hunts", "Faction Trials", "Dungeons", "Ledger Realm", "Daily Challenges"};
    void enter() override { Audio::music(MUS_MENU); }
    void update(float) override {
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } sel = ui::nav(sel, 7, 4);
        if (input.pressed(B_A)) { Audio::play(SFX_OK); switch (sel) { case 0: app.push(makeTower()); break; case 1: app.push(makeArena()); break; case 2: app.push(makeBossHunt()); break; case 3: app.push(makeTrials()); break; case 4: app.push(makeDungeon()); break; case 5: app.push(makeLedger()); break; default: app.push(makeDaily(0)); } } }
    void draw() override {
        ui::background(app.time, -1, 0.3f); ui::header("Game Modes"); ui::resBar(); Col cs[7] = {C(120, 170, 255), C(255, 120, 90), C(200, 80, 90), C(250, 210, 90), C(255, 170, 70), C(110, 215, 150), C(110, 220, 130)};
        std::string info[7] = {strf("Floor %d  (best %d)", G.towerFloor, G.towerBest), strf("Best wave %d  -  %d runs left today", G.arenaBest, E::arenaTries()), strf("%d hunts  -  %d attempts left", (int)DB.hunts.size(), E::huntTries()), strf("%d / %d trials cleared", (int)G.trialsDone.size(), (int)DB.trials.size()), strf("%d runs left today", E::dungeonTries()), strf("Level %d / %d  -  %d runs left", G.ledgerDone, (int)DB.ledgerStages.size(), E::ledgerTries()), "Tasks, logins, achievements"};
        std::string desc[7] = {"Climb endless floors with rotating rules.", "Fight wave after wave until your team falls.", "Heavy bosses with phases and enrage.", "Only heroes of one faction may enter.", "Farm ore, gold and rare equipment.", "Accounting gods' domain. Seals for Ledger heroes.", "Daily rewards and long-term goals."};
        for (int i = 0; i < 7; i++) { float x = 30 + (i % 4) * 305, y = 100 + (i / 4) * 280, w = 290, h = 262; bool s = i == sel; float lift = s ? -6.f : 0.f; gfx.rrect(x, y + lift, w, h, 14, C(16, 16, 34, 235)); gfx.grad(x + 4, y + 4 + lift, w - 8, 120, alpha(shade(cs[i], 0.5f), 200), alpha(shade(cs[i], 0.1f), 0)); gfx.rrectLine(x, y + lift, w, h, 14, s ? C(255, 255, 255) : cs[i], s ? 4 : 2);
            Pose po; po.t = app.time; float cx = x + w / 2, cy = y + lift + 80; Col c = cs[i]; gfx.camera(SCR_W / 2.f, SCR_H / 2.f, 1); drawSigil(cx, cy + 20, 58, app.time * 0.6f + i, 3 + i, 6, alpha(c, 200), 190); gfx.cameraOff();
            switch (i) { case 0: for (int k = 0; k < 4; k++) gfx.rrect(cx - 40 + k * 4, cy - 30 + (3 - k) * 20 - 14, 80 - k * 8, 18, 3, shade(c, 0.5f + 0.15f * k)); break; case 1: gfx.ring(cx, cy, 34, 5, c); gfx.ring(cx, cy, 20, 3, C(255, 255, 255)); gfx.star(cx, cy, 12, c, 5); break;
                case 2: { Pose pp; pp.t = app.time; drawEnemy(DB.enemies[DB.hunts[0]], cx, cy + 56, 0.5f, pp); } break; case 3: for (int k = 0; k < 6; k++) { float a = k * 1.047f + app.time * 0.5f; gfx.circle(cx + cosf(a) * 36, cy + sinf(a) * 18, 8, fromArr(DB.factions[k].color)); } break;
                case 4: drawItemIcon(SL_CHEST, "plate", cx, cy, 70, c); break;
                case 5: ui::curIcon(C_ESS11, cx, cy, 64); gfx.ring(cx, cy, 44 + 3 * sinf(app.time * 2), 3, alpha(c, 200)); break; default: gfx.star(cx, cy, 32, c, 5); gfx.ring(cx, cy, 40, 3, C(255, 255, 255)); }
            gfx.textShadow(nm[i], x + w / 2, y + 150 + lift, gfx.fitSize(nm[i], 25, w - 20), s ? ui::cGold : ui::cText, AL_CENTER); gfx.wrap(desc[i], x + 14, y + 182 + lift, w - 28, 15, ui::cDim, 19, 2); gfx.text(info[i], x + w / 2, y + 226 + lift, gfx.fitSize(info[i], 17, w - 16), cs[i], AL_CENTER); }
        ui::hints({{B_A, "Enter"}, {B_B, "Back"}});
    }
};
// ------------------------------------------------------------ tower
struct Tower : Screen {
    int sel = 1; Encounter e; void refresh() { sel = clampv(sel, 1, G.towerFloor); e = E::tower(sel, team()); }
    void enter() override { Audio::music(MUS_MENU); sel = G.towerFloor; refresh(); } void resume() override { sel = G.towerFloor; refresh(); }
    void fight() { if (!teamReady()) { ui::toast("Set up a team first", ui::cBad); return; } int f = sel; startBattle(e, [this, f](const Outcome& o) { refresh(); (void)o; (void)f; }); }
    void update(float) override {
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } int old = sel; if (input.rep(B_RIGHT) || input.rep(B_UP)) sel++; if (input.rep(B_LEFT) || input.rep(B_DOWN)) sel--; if (input.pressed(B_R)) sel += 10; if (input.pressed(B_L)) sel -= 10; sel = clampv(sel, 1, G.towerFloor); if (sel != old) { Audio::play(SFX_MOVE, 0.6f); refresh(); }
        if (input.pressed(B_X)) app.push(makeTeam()); if (input.pressed(B_A)) { Audio::play(SFX_OK); fight(); } }
    void draw() override {
        ui::background(app.time, clampv(sel / 20, 0, 9), 0.25f); ui::header("Tower of Eternity", strf("Floor %d  -  best %d", G.towerFloor, G.towerBest)); ui::resBar();
        // tower silhouette
        for (int i = 0; i < 9; i++) { int f = sel + 4 - i; if (f < 1) continue; float y = 90 + i * 62, w = 220 - i * 2; bool cur = f == sel; bool boss = f % 10 == 0; Col c = cur ? ui::cGold : (f < G.towerFloor ? C(90, 160, 100) : (f == G.towerFloor ? C(220, 220, 255) : C(70, 70, 90))); gfx.rrect(140, y, w, 54, 8, alpha(shade(c, 0.35f), 230)); gfx.rrectLine(140, y, w, 54, 8, c, cur ? 4 : 2); gfx.text(strf("Floor %d", f), 160, y + 12, 24, c); if (boss) gfx.text("GUARDIAN", 340, y + 18, 15, C(255, 120, 100), AL_RIGHT); else if (f % 5 == 0) gfx.text("Special", 340, y + 18, 15, ui::cGold, AL_RIGHT); }
        ui::panel(420, 90, 820, 540, ui::cLine, 210); gfx.textShadow(strf("Floor %d", sel), 450, 106, 42, ui::cGold); gfx.text(e.subtitle.empty() ? (sel < G.towerFloor ? "Cleared - replay for reduced rewards" : "Next challenge") : e.subtitle, 450, 160, 20, ui::cDim);
        gfx.rrect(450, 196, 760, 60, 10, e.modName == "No Restriction" ? C(20, 30, 50, 220) : C(80, 24, 24, 230)); gfx.text("Floor rule: " + e.modName, 466, 202, 22, e.modName == "No Restriction" ? ui::cText : C(255, 190, 150)); gfx.text(e.modDesc, 466, 228, 17, ui::cDim);
        powerBar(450, 290, 400, e.teamPower, e.recPower); gfx.text("Enemy line-up", 450, 340, 20, ui::cGold); int n = 0; for (auto& u : e.setup.units) if (u.side == 1 && n < 6) { Pose po; po.t = app.time; po.flip = true; float x = 520 + n * 110; if (u.ed) drawEnemy(*u.ed, x, 470, u.boss ? 0.45f : 0.62f, po); n++; }
        gfx.text("Your team", 450, 500, 20, ui::cGold); teamStrip(450, 530); gfx.text("Rewards: gold, EXP, ore; gems every 5 floors; Eternity sigils on guardians.", 450, 604, 16, ui::cDim);
        ui::hints({{B_A, "Challenge"}, {B_X, "Team"}, {B_LEFT, "Floor"}, {B_L, "-10"}, {B_R, "+10"}, {B_B, "Back"}});
    }
};
// ------------------------------------------------------------ arena
struct Arena : Screen {
    int wave = 1; Encounter e; int runBest = 0;
    void refresh() { e = E::arena(wave, team(), nullptr); }
    void enter() override { Audio::music(MUS_MENU); refresh(); }
    void next(int w) { wave = w; refresh(); if (!e.valid) return; startBattle(e, [this](const Outcome& o) { if (o.win) { runBest = std::max(runBest, wave); next(wave + 1); } else { runBest = std::max(runBest, wave - 1); app.push(makeMessage("Run Complete", {strf("Your team fell on wave %d.", wave), strf("Waves cleared this run: %d", wave - 1), strf("Best ever: wave %d", G.arenaBest)}, ui::cGold)); wave = 1; refresh(); } }); }
    void update(float) override {
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } if (input.pressed(B_X)) app.push(makeTeam());
        if (input.pressed(B_A)) { if (!teamReady()) { ui::toast("Set up a team first", ui::cBad); return; } if (E::arenaTries() <= 0) { ui::toast("No arena runs left today", ui::cBad); Audio::play(SFX_ERROR, 0.5f); return; } Audio::play(SFX_OK); G.daily["try_arena"]++; G.bump("arena_runs"); next(1); } }
    void draw() override {
        ui::background(app.time, 2, 0.25f); ui::header("Endless Arena", strf("Best wave %d", G.arenaBest)); ui::resBar(); ui::panel(240, 90, 800, 540, ui::cLine, 215); gfx.textShadow("Survive the waves", SCR_W / 2.f, 106, 40, ui::cGold, AL_CENTER);
        gfx.wrap("Each victory sends the next, stronger wave. Your team is restored between waves, but the enemy line grows every time and boss waves appear every 5th wave. The run ends when your team falls. Rewards grow every wave, with gem and essence bonuses on every 5th and 10th.", 280, 170, 720, 20, ui::cText, 27, 6);
        gfx.text(strf("Runs left today: %d", E::arenaTries()), SCR_W / 2.f, 360, 26, E::arenaTries() > 0 ? ui::cGood : ui::cBad, AL_CENTER); gfx.text(strf("Total foes defeated: %lld", (long long)G.arenaKills), SCR_W / 2.f, 400, 20, ui::cDim, AL_CENTER);
        gfx.text("Your team", SCR_W / 2.f, 450, 20, ui::cGold, AL_CENTER); teamStrip(SCR_W / 2.f - 175, 480); gfx.text(strf("Team power %s", fmtNum(e.teamPower).c_str()), SCR_W / 2.f, 560, 19, ui::cText, AL_CENTER);
        ui::hints({{B_A, "Start run"}, {B_X, "Team"}, {B_B, "Back"}});
    }
};
// ------------------------------------------------------------ boss hunts
struct Hunts : Screen {
    int sel = 0; Encounter e; void refresh() { e = E::hunt(sel, team()); }
    void enter() override { Audio::music(MUS_BOSS); refresh(); } void resume() override { refresh(); }
    void update(float) override {
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } int old = sel; sel = ui::nav(sel, (int)DB.hunts.size(), 1); if (sel != old) refresh(); if (input.pressed(B_X)) app.push(makeTeam());
        if (input.pressed(B_A)) { if (!teamReady()) { ui::toast("Set up a team first", ui::cBad); return; } if (E::huntTries() <= 0) { ui::toast("No hunt attempts left today", ui::cBad); Audio::play(SFX_ERROR, 0.5f); return; } Audio::play(SFX_OK); G.daily["try_hunt"]++; startBattle(e, [this](const Outcome&) { refresh(); }); } }
    void draw() override {
        ui::background(app.time, DB.enemies[DB.hunts[sel]].region, 0.2f); ui::header("Boss Hunts", strf("%d attempts left today", E::huntTries())); ui::resBar(); const EnemyDef& b = DB.enemies[DB.hunts[sel]];
        for (size_t i = 0; i < DB.hunts.size(); i++) { float y = 90 + i * 70; const EnemyDef& h = DB.enemies[DB.hunts[i]]; bool s = (int)i == sel; gfx.rrect(24, y, 330, 62, 10, s ? C(80, 40, 40, 240) : C(20, 20, 38, 220)); if (s) gfx.rrectLine(24, y, 330, 62, 10, ui::cGold, 3); gfx.text(h.name, 40, y + 6, 21, s ? ui::cGold : ui::cText); gfx.text(strf("Tier %d  -  %s", G.huntTier[i], h.element.c_str()), 40, y + 34, 16, ui::cDim); }
        ui::panel(370, 90, 880, 540, C(220, 80, 80), 200); Pose po; po.t = app.time; po.flip = true; gfx.camera(SCR_W / 2.f, SCR_H / 2.f, 1); drawSigil(560, 470, 160, app.time * 0.4f, 6, 8, C(200, 60, 60), 160); gfx.cameraOff(); drawEnemy(b, 560, 470, 1.25f, po);
        gfx.textShadow(b.name, 800, 106, gfx.fitSize(b.name, 36, 430), C(255, 190, 170)); gfx.wrap(b.blurb, 800, 156, 420, 18, ui::cDim, 23, 4); gfx.text(strf("Hunt Tier %d", G.huntTier[sel]), 800, 262, 26, ui::cGold); gfx.text(strf("Phases: %d  -  Element: %s", (int)b.phases.size(), b.element.c_str()), 800, 300, 18, ui::cText);
        if (b.abil.size() > 1) gfx.text("Skill: " + b.abil[1].name, 800, 330, 18, ui::cGood); for (auto& a : b.abil) if (a.cost > 0) gfx.text("Ultimate: " + a.name, 800, 356, 18, C(255, 170, 120)); gfx.text("Trait: " + b.sig.name + (b.weak >= 0 ? strf("   -   weak to %s", EFF_LABEL[b.weak]) : std::string()), 800, 382, 18, ui::cText);
        if (!e.modName.empty()) { gfx.rrect(796, 408, 430, 40, 8, C(90, 26, 26, 235)); gfx.wrap(e.modName + ": " + e.modDesc, 806, 411, 410, 14, C(255, 200, 160), 16, 2); }
        powerBar(800, 458, 420, e.teamPower, e.recPower); gfx.text("Damage dealt even in defeat earns partial rewards.", 800, 494, 16, ui::cDim); gfx.text("Win to unlock the next tier, gems and sigils.", 800, 516, 16, ui::cDim); teamStrip(800, 548);
        ui::hints({{B_A, "Hunt"}, {B_X, "Team"}, {B_UP, "Boss"}, {B_B, "Back"}});
    }
};
// ------------------------------------------------------------ faction trials
struct Trials : Screen {
    int fac = 0, lv = 0; std::vector<int> idx; Encounter e;
    void rebuild() { idx.clear(); for (size_t i = 0; i < DB.trials.size(); i++) if (DB.trials[i].facIdx == fac) idx.push_back((int)i); std::sort(idx.begin(), idx.end(), [](int a, int b) { return DB.trials[a].lv < DB.trials[b].lv; }); lv = clampv(lv, 0, std::max(0, (int)idx.size() - 1)); if (!idx.empty()) e = E::trial(idx[lv]); }
    void enter() override { Audio::music(MUS_MENU); rebuild(); } void resume() override { rebuild(); }
    void update(float) override {
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } int of = fac, ol = lv; if (input.pressed(B_R) || input.pressed(B_RIGHT)) fac = (fac + 1) % (int)DB.factions.size(); if (input.pressed(B_L) || input.pressed(B_LEFT)) fac = (fac + (int)DB.factions.size() - 1) % (int)DB.factions.size(); if (fac != of) lv = 0;
        lv = ui::nav(lv, (int)idx.size(), 1); if (fac != of || lv != ol) rebuild(); if (idx.empty()) return;
        if (input.pressed(B_A)) { Audio::play(SFX_OK); if (!e.valid) { ui::toast(e.whyInvalid, ui::cBad); Audio::play(SFX_ERROR, 0.5f); return; } startBattle(e, [this](const Outcome&) { rebuild(); }); } }
    void draw() override {
        Col fc = fromArr(DB.factions[fac].color); ui::background(app.time, -1, 0.35f); ui::header("Faction Trials", DB.factions[fac].name); ui::resBar(); { std::vector<std::string> tn; for (auto& f : DB.factions) tn.push_back(f.shortName); ui::tabs(tn, fac, 24, 70, 1232, 36); }
        ui::panel(24, 116, 380, 520, fc, 210); for (size_t i = 0; i < idx.size() && i < 10; i++) { const TrialDef& t = DB.trials[idx[i]]; bool done0 = G.trialsDone.count(t.id), s = (int)i == lv; float y = 128 + i * 49; gfx.rrect(34, y, 360, 44, 8, s ? C(70, 58, 24, 240) : C(22, 22, 40, 210)); if (s) gfx.rrectLine(34, y, 360, 44, 8, ui::cGold, 2); gfx.text(strf("Trial %d", t.lv), 50, y + 10, 21, done0 ? ui::cGood : ui::cText); gfx.text(done0 ? "Cleared" : "Open", 380, y + 12, 17, done0 ? ui::cGood : ui::cDim, AL_RIGHT); }
        ui::panel(420, 116, 836, 520, fc, 210); if (!idx.empty()) { const TrialDef& t = DB.trials[idx[lv]]; gfx.textShadow(t.name, 450, 130, 36, fc); gfx.text(strf("Only %s heroes may fight - your best squad is picked.", DB.factions[fac].shortName.c_str()), 450, 182, 18, ui::cDim);
            gfx.text(strf("Requires %d %s heroes", t.need, DB.factions[fac].shortName.c_str()), 450, 214, 20, e.valid ? ui::cGood : ui::cBad); if (!e.valid) gfx.text(e.whyInvalid, 450, 242, 18, ui::cBad); powerBar(450, 292, 420, e.teamPower, e.recPower);
            gfx.text("Rewards", 450, 350, 22, ui::cGold); float y = 384; for (auto& r : t.rewards) { if (r.second <= 0) continue; int c = r.first == "ess" ? C_ESS0 + fac : curByName(r.first); if (c >= 0) { ui::curIcon(c, 470, y + 12, 26); gfx.text(strf("%s x %d", CUR_NAMES[c], r.second), 496, y, 21, ui::cText); y += 34; } }
            gfx.text(G.trialsDone.count(t.id) ? "Already cleared - repeats give half rewards." : "First clear also grants gems.", 450, y + 14, 17, ui::cDim); gfx.text("Squad", 880, 350, 22, ui::cGold); TeamSave ts = E::bestFactionTeam(fac); teamStrip(880, 384); (void)ts; }
        ui::hints({{B_A, "Begin"}, {B_L, "Faction"}, {B_R, "Faction"}, {B_UP, "Trial"}, {B_B, "Back"}});
    }
};
// ------------------------------------------------------------ equipment dungeons
struct Dungeon : Screen {
    int di = 0, lv = 1; Encounter e; float msgT = 0;
    void refresh() { lv = clampv(lv, 1, std::min(DB.dungeons[di].levels, G.dungeonDone[di] + 1)); e = E::dungeon(di, lv, team()); }
    void enter() override { Audio::music(MUS_MENU); lv = std::min(DB.dungeons[di].levels, G.dungeonDone[di] + 1); refresh(); } void resume() override { refresh(); }
    void update(float) override {
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } int od = di, ol = lv; if (input.pressed(B_R)) di = (di + 1) % (int)DB.dungeons.size(); if (input.pressed(B_L)) di = (di + (int)DB.dungeons.size() - 1) % (int)DB.dungeons.size(); if (di != od) lv = std::min(DB.dungeons[di].levels, G.dungeonDone[di] + 1);
        if (input.rep(B_UP) || input.rep(B_RIGHT)) lv++; if (input.rep(B_DOWN) || input.rep(B_LEFT)) lv--; if (input.pressed(B_X)) app.push(makeTeam()); lv = clampv(lv, 1, std::min(DB.dungeons[di].levels, G.dungeonDone[di] + 1)); if (lv != ol || di != od) refresh();
        bool can = E::dungeonTries() > 0;
        if (input.pressed(B_A)) { if (!teamReady()) { ui::toast("Set up a team first", ui::cBad); return; } if (!can) { ui::toast("No dungeon runs left today", ui::cBad); Audio::play(SFX_ERROR, 0.5f); return; } Audio::play(SFX_OK); G.daily["try_dungeon"]++; startBattle(e, [this](const Outcome&) { refresh(); }); }
        if (input.pressed(B_Y)) { if (lv > G.dungeonDone[di]) { ui::toast("Clear this level first to sweep it", ui::cBad); Audio::play(SFX_ERROR, 0.5f); } else if (!can) { ui::toast("No dungeon runs left today", ui::cBad); } else { G.daily["try_dungeon"]++; Outcome o = E::sweepDungeon(di, lv); R::grant(o.rw.res); for (int d : o.rw.items) R::addItem(d); G.bump("dungeon_wins"); G.stats["equip_owned"] = (i64)G.inv.size(); R::checkAchievements(); app.save(); app.push(makeRewardPopup("Sweep Complete", o.rw, {strf("%s - Level %d", DB.dungeons[di].name.c_str(), lv)})); } } }
    void draw() override {
        const DungeonDef& d = DB.dungeons[di]; Col cs[5] = {C(255, 150, 70), C(120, 190, 255), C(220, 170, 255), C(130, 240, 220), C(255, 220, 110)}; Col c = cs[di % 5]; ui::background(app.time, di % 8, 0.3f); ui::header("Dungeons", strf("%d runs left today", E::dungeonTries())); ui::resBar(true); std::vector<std::string> tn; for (auto& dd : DB.dungeons) tn.push_back(dd.name); ui::tabs(tn, di, 24, 70, 1232, 36);
        ui::panel(24, 116, 1232, 520, c, 210); gfx.textShadow(d.name, 60, 132, 38, c); gfx.text(d.desc, 60, 184, 20, ui::cDim); gfx.text(strf("Progress: level %d / %d cleared", G.dungeonDone[di], d.levels), 60, 214, 20, ui::cText); ui::bar(60, 246, 400, 14, (float)G.dungeonDone[di] / d.levels, c);
        gfx.text(strf("Level %d", lv), 60, 290, 44, ui::cGold); powerBar(60, 350, 420, e.teamPower, e.recPower); gfx.text(lv <= G.dungeonDone[di] ? "Cleared: Y sweeps instantly with full rewards (uses a run)." : "First clear unlocks the next level and gives bonus gems.", 60, 410, 17, lv <= G.dungeonDone[di] ? ui::cGood : ui::cDim);
        gfx.text("Rewards", 60, 450, 22, ui::cGold); gfx.text(d.reward == "ore" ? "Enhancement ore and gold" : (d.reward == "equip" ? "Rare equipment drops and ore" : (d.reward == "crystals" ? "Awakening crystals, ascension stones and gold" : (d.reward == "essence" ? "Two kinds of faction essence and experience" : "Forge tokens, high-tier equipment and ore"))), 60, 482, 19, ui::cText); gfx.text("Higher levels add rarer drops.", 60, 510, 17, ui::cDim); teamStrip(60, 548);
        for (int i = 0; i < 6; i++) { int l = clampv(lv - 2, 1, d.levels - 5) + i; if (l > d.levels) break; float y = 296 + i * 52; bool s = l == lv; bool open = l <= G.dungeonDone[di] + 1; gfx.rrect(620, y, 560, 46, 8, s ? C(70, 58, 24, 240) : C(22, 22, 40, 210)); if (s) gfx.rrectLine(620, y, 560, 46, 8, ui::cGold, 2); gfx.text(strf("Level %d", l), 640, y + 10, 22, open ? (l <= G.dungeonDone[di] ? ui::cGood : ui::cText) : ui::cDim); gfx.text(l <= G.dungeonDone[di] ? "Cleared" : (open ? "Available" : "Locked"), 1160, y + 12, 18, open ? ui::cDim : C(120, 90, 90), AL_RIGHT); }
        ui::hints({{B_A, "Enter"}, {B_Y, "Sweep"}, {B_X, "Team"}, {B_L, "Dungeon"}, {B_R, "Dungeon"}, {B_UP, "Level"}, {B_B, "Back"}});
    }
};
// ------------------------------------------------------------ the Ledger Realm (accounting enemies, 24 levels, always open)
struct Ledger : Screen {
    int lv = 1; Encounter e;
    int maxLv() const { return std::min((int)DB.ledgerStages.size(), G.ledgerDone + 1); }
    void refresh() { lv = clampv(lv, 1, maxLv()); e = E::ledger(lv, team()); }
    void enter() override { Audio::music(MUS_MENU); lv = maxLv(); refresh(); } void resume() override { refresh(); }
    void update(float) override {
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } int ol = lv;
        if (input.rep(B_UP) || input.rep(B_RIGHT)) lv++; if (input.rep(B_DOWN) || input.rep(B_LEFT)) lv--; if (input.pressed(B_R)) lv += 4; if (input.pressed(B_L)) lv -= 4; if (input.pressed(B_X)) app.push(makeTeam());
        lv = clampv(lv, 1, maxLv()); if (lv != ol) { Audio::play(SFX_MOVE, 0.6f); refresh(); }
        bool can = E::ledgerTries() > 0;
        if (input.pressed(B_A)) { if (!teamReady()) { ui::toast("Set up a team first", ui::cBad); return; } if (!can) { ui::toast("No Ledger runs left today", ui::cBad); Audio::play(SFX_ERROR, 0.5f); return; } Audio::play(SFX_OK); G.daily["try_ledger"]++; startBattle(e, [this](const Outcome&) { refresh(); }); }
        if (input.pressed(B_Y)) { if (lv > G.ledgerDone) { ui::toast("Clear this level first to sweep it", ui::cBad); Audio::play(SFX_ERROR, 0.5f); } else if (!can) { ui::toast("No Ledger runs left today", ui::cBad); } else { G.daily["try_ledger"]++; Outcome o = E::sweepLedger(lv); R::grant(o.rw.res); R::checkAchievements(); app.save(); app.push(makeRewardPopup("Sweep Complete", o.rw, {strf("The Ledger Realm - Level %d", lv)})); } }
    }
    void draw() override {
        Col c = C(110, 215, 150), c2 = C(245, 215, 110); ui::background(app.time, 2, 0.3f); ui::header("The Ledger Realm", strf("%d runs left today", E::ledgerTries())); ui::resBar(true);
        ui::panel(24, 76, 1232, 560, c, 210); gfx.textShadow("The Ledger Realm", 60, 92, 38, c); gfx.wrap("Where bad debts, shell companies and rogue spreadsheets rule. Always open. Win Ledger Seals to summon the Ledger Pantheon.", 60, 142, 520, 17, ui::cDim, 22, 3);
        gfx.text(strf("Progress: level %d / %d cleared", G.ledgerDone, (int)DB.ledgerStages.size()), 60, 224, 20, ui::cText); ui::bar(60, 256, 400, 14, (float)G.ledgerDone / std::max<size_t>(1, DB.ledgerStages.size()), c);
        const StageDef& st = DB.ledgerStages[lv - 1]; gfx.text(strf("Level %d", lv), 60, 292, 44, ui::cGold); gfx.text(st.name, 60, 346, gfx.fitSize(st.name, 24, 520), c2);
        if (!e.modName.empty()) { gfx.rrect(56, 380, 524, 40, 8, C(90, 26, 26, 235)); gfx.wrap(e.modName + ": " + e.modDesc, 66, 383, 504, 14, C(255, 200, 160), 16, 2); }
        powerBar(60, 440, 420, e.teamPower, e.recPower);
        gfx.text("Rewards", 60, 490, 22, ui::cGold); ui::curIcon(C_ESS11, 76, 534, 26); gfx.text(strf("%d Ledger Seals", DB.ledgerSeals[lv - 1]), 100, 522, 21, ui::cText); gfx.text("plus gold, EXP" + std::string(lv > G.ledgerDone ? " and first-clear gems" : ""), 100, 550, 17, ui::cDim);
        gfx.text(lv <= G.ledgerDone ? "Cleared: Y sweeps instantly (uses a run)." : "First clear unlocks the next level.", 60, 584, 17, lv <= G.ledgerDone ? ui::cGood : ui::cDim);
        teamStrip(60 + 230, 584 - 8);
        for (int i = 0; i < 7; i++) { int l = clampv(lv - 3, 1, std::max(1, (int)DB.ledgerStages.size() - 6)) + i; if (l > (int)DB.ledgerStages.size()) break; float y = 96 + i * 66; bool s = l == lv, open = l <= G.ledgerDone + 1; const StageDef& sd = DB.ledgerStages[l - 1];
            gfx.rrect(660, y, 560, 58, 8, s ? C(70, 58, 24, 240) : C(22, 22, 40, 210)); if (s) gfx.rrectLine(660, y, 560, 58, 8, ui::cGold, 2);
            gfx.text(strf("%d", l), 680, y + 14, 26, open ? ui::cText : ui::cDim); gfx.text(sd.name, 730, y + 8, gfx.fitSize(sd.name, 21, 380), open ? ui::cText : ui::cDim);
            gfx.text(sd.type == "boss" ? "Guardian" : (sd.type == "mini" ? "Mini-boss" : (sd.type == "elite" ? "Elite" : "Audit")), 730, y + 34, 15, sd.type == "boss" ? ui::cBad : ui::cDim);
            if (l <= G.ledgerDone) gfx.text("CLEARED", 1200, y + 18, 17, ui::cGood, AL_RIGHT); else if (!open) gfx.text("LOCKED", 1200, y + 18, 17, ui::cDim, AL_RIGHT); }
        ui::hints({{B_A, "Audit"}, {B_Y, "Sweep"}, {B_X, "Team"}, {B_UP, "Level"}, {B_L, "-4"}, {B_R, "+4"}, {B_B, "Back"}});
    }
};
}
Screen* makeIdle(bool welcome) { auto* s = new Idle; s->welcome = welcome; return s; }
Screen* makeModes() { return new Modes; } Screen* makeTower() { return new Tower; } Screen* makeArena() { return new Arena; } Screen* makeBossHunt() { return new Hunts; } Screen* makeTrials() { return new Trials; } Screen* makeDungeon() { return new Dungeon; } Screen* makeLedger() { return new Ledger; }
