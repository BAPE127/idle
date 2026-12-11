// Team editor, daily/login/achievement screens, profile, statistics, settings and the eternity perk tree.
#include "ui.h"
#include "vfx.h"
#include "../game/teamcheck.h"
namespace {
void grantMap(const std::map<std::string, int>& m) { std::map<std::string, i64> g; for (auto& p : m) g[p.first] = p.second; R::grant(g); }
std::string rewardStr(const std::map<std::string, int>& m) { std::string s; for (auto& p : m) { int c = curByName(p.first); if (!s.empty()) s += ", "; s += strf("%s %s", fmtNum((double)p.second).c_str(), c >= 0 ? CUR_NAMES[c] : p.first.c_str()); } return s; }
std::string rewardStr(const std::map<std::string, i64>& m) { std::map<std::string, int> t; for (auto& p : m) t[p.first] = (int)p.second; return rewardStr(t); }

// ------------------------------------------------------------ team editor
struct TeamEd : Screen {
    int tipTopic() const override { return 6; }
    int sel = 0; std::string msg; float msgT = 0;
    TeamSave& T() { return G.teams[G.activeTeam]; }
    void say(const std::string& s) { msg = s; msgT = 2.2f; }
    void enter() override { Audio::music(MUS_MENU); }
    void autoFill() {
        std::vector<std::pair<double, int>> c; for (size_t i = 0; i < DB.heroes.size(); i++) if (G.heroes[i].owned) c.push_back({R::heroCalc((int)i).power, (int)i}); std::sort(c.rbegin(), c.rend()); std::vector<int> pick; std::set<int> used;
        // ensure a durable front line: best guardian/warrior first, then the strongest remaining
        for (auto& p : c) if (pick.size() < 2 && DB.heroes[p.second].c <= 1) { pick.push_back(p.second); used.insert(p.second); } for (auto& p : c) if (pick.size() < 5 && !used.count(p.second)) { pick.push_back(p.second); used.insert(p.second); }
        TeamSave& t = T(); for (int i = 0; i < 5; i++) t.slot[i] = i < (int)pick.size() ? pick[i] : -1; say("Strongest team assembled"); }
    void update(float dt) override {
        msgT = std::max(0.f, msgT - dt); TeamSave& t = T(); if (input.pressed(B_B)) { Audio::play(SFX_BACK); app.save(); done = true; return; }
        if (input.pressed(B_R)) { G.activeTeam = (G.activeTeam + 1) % 5; Audio::play(SFX_MOVE); } if (input.pressed(B_L)) { G.activeTeam = (G.activeTeam + 4) % 5; Audio::play(SFX_MOVE); }
        sel = ui::nav(sel, 5, 5); if (input.pressed(B_Y)) { t.formation = (t.formation + 1) % (int)DB.formations.size(); Audio::play(SFX_OK, 0.6f); }
        if (input.pressed(B_X)) { t.slot[sel] = -1; Audio::play(SFX_BACK, 0.6f); } if (input.pressed(B_START)) { autoFill(); Audio::play(SFX_OK); }
        if (input.pressed(B_A)) { int s = sel; Audio::play(SFX_OK); app.push(makeHeroes(s, [this, s](int h) { TeamSave& tt = T(); for (int i = 0; i < 5; i++) if (tt.slot[i] == h && i != s) tt.slot[i] = tt.slot[s]; tt.slot[s] = h; })); } }
    void draw() override {
        TeamSave& t = T(); ui::background(app.time, -1, 0.35f); ui::header("Team Formation", strf("Team %d", G.activeTeam + 1)); ui::resBar(); ui::tabs({"Team 1", "Team 2", "Team 3", "Team 4", "Team 5"}, G.activeTeam, 300, 70, 680, 34);
        const FormationDef& f = DB.formations[t.formation]; gfx.camera(SCR_W / 2.f, SCR_H / 2.f, 1); gfx.ellipse(640, 470, 560, 70, alpha(C(70, 50, 120), 90)); gfx.ellipse(640, 466, 540, 62, alpha(C(40, 30, 80), 120)); gfx.cameraOff();
        for (int i = 0; i < 5; i++) { bool front = i < f.front; float x = 190 + i * 225, y = front ? 560 : 520; int h = t.slot[i]; bool s = i == sel; gfx.rrect(x - 90, 130, 180, 20, 6, front ? C(120, 60, 40, 220) : C(40, 70, 120, 220)); gfx.text(front ? "FRONT" : "BACK", x, 130, 16, ui::cText, AL_CENTER);
            gfx.rrect(x - 96, 156, 192, 320, 12, s ? C(60, 50, 22, 235) : C(16, 16, 34, 225)); gfx.rrectLine(x - 96, 156, 192, 320, 12, s ? ui::cGold : (h >= 0 ? ui::rar(DB.heroes[h].rarity) : ui::cLine), s ? 4 : 2);
            if (h >= 0) { const HeroDef& d = DB.heroes[h]; Pose po; po.t = app.time; gfx.clip(x - 94, 158, 188, 316); drawHero(d, x, 400, 1.35f, po, G.heroes[h].awaken); gfx.unclip(); gfx.textShadow(d.name, x, 414, gfx.fitSize(d.name, 19, 184), ui::rar(d.rarity), AL_CENTER); gfx.text(strf("Lv %d  %s", G.heroes[h].level, CLS_NAMES[d.c]), x, 440, 16, ui::cDim, AL_CENTER); drawElemIcon(d.elem, x - 74, 176, 12); }
            else { gfx.text("Empty", x, 300, 22, ui::cDim, AL_CENTER); gfx.text("A: choose hero", x, 330, 15, ui::cDim, AL_CENTER); } (void)y; }
        gfx.rrect(50, 496, 1180, 172, 12, C(14, 14, 30, 225)); gfx.text(strf("Formation: %s", f.name.c_str()), 70, 506, 22, ui::cGold); gfx.text(f.desc, 70, 534, 17, ui::cDim); auto fm = ui::modLines(f.mods, 4); std::string fs; for (auto& m : fm) fs += m + "   "; gfx.text(fs.empty() ? "No formation bonus" : fs, 70, 558, 17, ui::cGood);
        R::TeamBonus tb = R::teamBonus(t); gfx.text(strf("Team power %s", fmtNum(R::teamPower(t)).c_str()), 70, 596, 24, ui::cText); std::string bl; for (auto& l : tb.labels) bl += l + "   "; gfx.text(bl.empty() ? "No faction, class or element synergies active" : "Active: " + bl, 70, 626, 17, bl.empty() ? ui::cDim : ui::cGood);
        gfx.wrap("Faction 3/4/5 matching heroes, class pairs (Guardian+Cleric...) and 3 shared elements grant team bonuses.", 560, 506, 640, 15, ui::cDim, 18, 2); auto ml = ui::modLines(tb.mods, 8); for (size_t i = 0; i < ml.size(); i++) gfx.text(ml[i], 560 + (i % 3) * 220, 548 + (i / 3) * 24, 16, ui::cGood);
        { auto roles = teamRoles(t); float cx = 560; bool anyHero = false; for (int i = 0; i < 5; i++) if (t.slot[i] >= 0) anyHero = true;
          if (anyHero) { for (auto& r : roles) { float w = gfx.textW(r.name, 15) + 22; gfx.rrect(cx, 598, w, 22, 6, r.have ? C(30, 90, 50, 230) : C(110, 30, 30, 230)); gfx.text(r.name, cx + 11, 600, 15, r.have ? C(180, 255, 200) : C(255, 190, 180)); cx += w + 8; }
            for (auto& r : roles) if (!r.have) { gfx.text(std::string("Missing ") + r.name + ": " + r.hint, 560, 624, 15, C(255, 190, 150)); break; }
            auto notes = teamArtifactNotes(t); const ArtNote* pick = nullptr; for (auto& n : notes) if (!n.active) { pick = &n; break; } if (!pick && !notes.empty()) pick = &notes[0];
            if (pick) { std::string tx = pick->text; while (tx.size() > 8 && gfx.textW(tx, 14) > 650) tx.resize(tx.size() - 4), tx += "..."; gfx.text(tx, 560, 648, 14, pick->active ? C(170, 230, 170) : C(255, 170, 130)); } } }
        if (msgT > 0) gfx.text(msg, SCR_W / 2.f, 106, 20, ui::cGood, AL_CENTER); ui::hints({{B_A, "Choose"}, {B_X, "Remove"}, {B_Y, "Formation"}, {B_START, "Auto-fill"}, {B_L, "Team"}, {B_R, "Team"}, {B_B, "Save & back"}});
    }
};
// ------------------------------------------------------------ daily / login / achievements
struct Daily : Screen {
    int tab = 0; Pager pg; std::vector<int> tasks; std::vector<int> ach; std::string msg; float msgT = 0;
    void enter() override { Audio::music(MUS_MENU); tasks = R::dailyTasks(); for (size_t i = 0; i < DB.achs.size(); i++) ach.push_back((int)i); }
    bool achDone(const AchDef& a) { return G.stat(a.stat) >= a.n; }
    void sortAch() { std::stable_sort(ach.begin(), ach.end(), [&](int a, int b) { auto rank = [&](int i) { const AchDef& d = DB.achs[i]; bool dn = achDone(d), cl = G.achClaimed.count(d.id); return cl ? 2 : (dn ? 0 : 1); }; return rank(a) < rank(b); }); }
    void claimTask(int i) { const DailyTask& t = DB.dailyTasks[tasks[i]]; if (G.dailyClaimed.count(t.id)) return; if (G.daily[t.stat] < t.n) { Audio::play(SFX_ERROR, 0.5f); return; } G.dailyClaimed.insert(t.id); grantMap(t.reward); G.bump("tasks_claimed"); Audio::play(SFX_COIN); say("Claimed: " + rewardStr(t.reward)); app.save(); }
    void say(const std::string& s) { msg = s; msgT = 2.5f; }
    void update(float dt) override {
        msgT = std::max(0.f, msgT - dt); if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } if (input.pressed(B_R)) { tab = (tab + 1) % 3; pg = Pager(); Audio::play(SFX_MOVE); } if (input.pressed(B_L)) { tab = (tab + 2) % 3; pg = Pager(); Audio::play(SFX_MOVE); }
        if (tab == 0) { pg.sel = ui::nav(pg.sel, (int)tasks.size(), 1); if (input.pressed(B_A) && !tasks.empty()) claimTask(pg.sel); if (input.pressed(B_X)) for (int i = 0; i < (int)tasks.size(); i++) claimTask(i); }
        else if (tab == 1) { if (input.pressed(B_A)) { if (G.loginClaimedDay == G.dayKeyV) { Audio::play(SFX_ERROR, 0.5f); say("Already claimed today. Come back tomorrow!"); } else { int d = (std::max(1, G.loginStreak) - 1) % (int)DB.loginRewards.size(); G.loginClaimedDay = G.dayKeyV; grantMap(DB.loginRewards[d]); Audio::play(SFX_COIN); say("Day " + std::to_string(d + 1) + ": " + rewardStr(DB.loginRewards[d])); app.save(); } } }
        else { sortAch(); pg.sel = ui::nav(pg.sel, (int)ach.size(), 1); pg.fix((int)ach.size(), 1, 9); if (input.pressed(B_A) && !ach.empty()) claimAch(ach[pg.sel]); if (input.pressed(B_X)) for (int i : ach) claimAch(i); } }
    void claimAch(int i) { const AchDef& a = DB.achs[i]; if (G.achClaimed.count(a.id) || !achDone(a)) return; G.achClaimed.insert(a.id); R::grant(a.reward); Audio::play(SFX_COIN); say("Achievement: " + a.name); app.save(); }
    void draw() override {
        ui::background(app.time, -1, 0.35f); ui::header("Rewards", tab == 0 ? "Daily tasks" : (tab == 1 ? "Login calendar" : "Achievements")); ui::resBar(true); ui::tabs({"Daily Tasks", "Login Rewards", "Achievements"}, tab, 300, 70, 680, 38); ui::panel(60, 116, 1160, 530, ui::cLine, 210);
        if (tab == 0) { for (size_t i = 0; i < tasks.size(); i++) { const DailyTask& t = DB.dailyTasks[tasks[i]]; int have = std::min(G.daily[t.stat], t.n); bool cl = G.dailyClaimed.count(t.id), rdy = have >= t.n && !cl; float y = 132 + i * 66; bool s = (int)i == pg.sel; gfx.rrect(74, y, 1132, 58, 10, s ? C(60, 50, 22, 235) : C(22, 22, 40, 215)); if (s) gfx.rrectLine(74, y, 1132, 58, 10, ui::cGold, 2);
                gfx.text(t.desc, 94, y + 6, 22, cl ? ui::cDim : ui::cText); ui::bar(94, y + 36, 420, 12, (float)have / t.n, cl ? C(90, 90, 90) : C(90, 200, 120)); gfx.text(strf("%d/%d", have, t.n), 530, y + 30, 16, ui::cDim); gfx.text(rewardStr(t.reward), 1030, y + 6, 18, ui::cGold, AL_RIGHT); gfx.text(cl ? "Claimed" : (rdy ? "A: Claim" : "In progress"), 1186, y + 32, 18, cl ? ui::cDim : (rdy ? ui::cGood : ui::cDim), AL_RIGHT); }
            if (tasks.empty()) gfx.text("No tasks today.", 100, 150, 22, ui::cDim); gfx.text("Tasks reset every day.", 90, 590, 17, ui::cDim); }
        else if (tab == 1) { int cur = (std::max(1, G.loginStreak) - 1) % (int)DB.loginRewards.size(); bool claimed = G.loginClaimedDay == G.dayKeyV; gfx.text(strf("Login streak: %d day%s", G.loginStreak, G.loginStreak == 1 ? "" : "s"), 90, 132, 26, ui::cGold);
            for (size_t i = 0; i < DB.loginRewards.size(); i++) { float x = 90 + i * 158, y = 200; bool today = (int)i == cur, past = (int)i < cur || (today && claimed); gfx.rrect(x, y, 146, 250, 12, today ? C(70, 58, 24, 240) : C(22, 22, 40, 220)); gfx.rrectLine(x, y, 146, 250, 12, today ? ui::cGold : ui::cLine, today ? 4 : 2); gfx.text(strf("Day %d", (int)i + 1), x + 73, y + 10, 22, today ? ui::cGold : ui::cText, AL_CENTER);
                float yy = y + 56; for (auto& r : DB.loginRewards[i]) { int c = curByName(r.first); if (c >= 0) ui::curIcon(c, x + 73, yy + 16, 34); gfx.text(strf("%s", fmtNum((double)r.second).c_str()), x + 73, yy + 40, 19, ui::cText, AL_CENTER); yy += 74; } if (past) { gfx.rect(x, y, 146, 250, C(0, 0, 0, 120)); gfx.text("Claimed", x + 73, y + 200, 22, ui::cGood, AL_CENTER); } }
            gfx.text(claimed ? "Today's reward has been claimed." : "Press A to claim today's reward!", 640, 480, 26, claimed ? ui::cDim : ui::cGood, AL_CENTER); gfx.text("The calendar loops every 7 days; missing a day resets your streak.", 640, 520, 17, ui::cDim, AL_CENTER); }
        else { for (int r = 0; r < 9; r++) { int i = pg.top + r; if (i >= (int)ach.size()) break; const AchDef& a = DB.achs[ach[i]]; bool dn = achDone(a), cl = G.achClaimed.count(a.id); float y = 128 + r * 56; bool s = i == pg.sel; gfx.rrect(74, y, 1132, 50, 8, s ? C(60, 50, 22, 235) : C(22, 22, 40, 215)); if (s) gfx.rrectLine(74, y, 1132, 50, 8, ui::cGold, 2);
                gfx.text(a.name, 92, y + 3, 21, cl ? ui::cDim : ui::cText); gfx.text(a.desc, 92, y + 28, 15, ui::cDim); i64 have = std::min(G.stat(a.stat), a.n); ui::bar(560, y + 18, 220, 12, (float)have / (float)a.n, cl ? C(90, 90, 90) : C(240, 190, 60)); gfx.text(strf("%s/%s", fmtNum((double)have).c_str(), fmtNum((double)a.n).c_str()), 794, y + 12, 15, ui::cDim); gfx.text(rewardStr(a.reward), 1190, y + 4, 16, ui::cGold, AL_RIGHT); gfx.text(cl ? "Claimed" : (dn ? "A: Claim" : ""), 1190, y + 26, 17, cl ? ui::cDim : ui::cGood, AL_RIGHT); }
            int c = 0; for (auto& a : DB.achs) c += G.achClaimed.count(a.id); gfx.text(strf("%d / %d claimed", c, (int)DB.achs.size()), 90, 624, 17, ui::cDim); }
        if (msgT > 0) { float w = gfx.textW(msg, 21) + 40; gfx.rrect(SCR_W / 2.f - w / 2, 604, w, 34, 8, C(10, 10, 24, 245)); gfx.text(msg, SCR_W / 2.f, 609, 21, ui::cGood, AL_CENTER); }
        ui::hints({{B_A, "Claim"}, {B_X, "Claim all"}, {B_L, "Tab"}, {B_R, "Tab"}, {B_B, "Back"}});
    }
};
// ------------------------------------------------------------ profile
struct Profile : Screen {
    void update(float) override { if (input.pressed(B_B) || input.pressed(B_A)) { Audio::play(SFX_BACK); done = true; } }
    void draw() override {
        ui::background(app.time, -1, 0.35f); ui::header("Player Profile"); ui::resBar(); int owned = 0; double best = 0; int bi = -1; for (auto& h : DB.heroes) if (G.heroes[h.idx].owned) { owned++; double p = R::heroCalc(h.idx).power; if (p > best) { best = p; bi = h.idx; } }
        ui::panel(40, 80, 440, 560, ui::cGold, 215); gfx.text("Champion", 70, 96, 26, ui::cGold); if (bi >= 0) { Pose po; po.t = app.time; gfx.camera(SCR_W / 2.f, SCR_H / 2.f, 1); drawSigil(260, 470, 150, app.time * 0.5f, 6, 6, elemColor(DB.heroes[bi].elem), 150); gfx.cameraOff(); drawHero(DB.heroes[bi], 260, 480, 1.9f, po, G.heroes[bi].awaken); gfx.textShadow(DB.heroes[bi].name, 260, 530, 26, ui::rar(DB.heroes[bi].rarity), AL_CENTER); gfx.text(strf("Power %s", fmtNum(best).c_str()), 260, 566, 20, ui::cGold, AL_CENTER); }
        ui::panel(500, 80, 740, 560, ui::cLine, 215); float y = 98; auto row = [&](const char* l, const std::string& v) { ui::statRow(l, v, 530, y, 680, ui::cText, 22); y += 36; };
        row("Play time", fmtTime(G.playSec)); row("Heroes collected", strf("%d / %d", owned, (int)DB.heroes.size())); row("Campaign progress", strf("Stage %d / %d", G.cleared, (int)DB.stages.size())); row("Tower best floor", strf("%d", G.towerBest)); row("Arena best wave", strf("%d", G.arenaBest)); row("Equipment owned", strf("%d", (int)G.inv.size()));
        row("Battles won", fmtNum((double)G.stat("battles_won"))); row("Summons performed", fmtNum((double)G.stat("summons"))); row("Achievements", strf("%d / %d", (int)G.achClaimed.size(), (int)DB.achs.size())); row("Login streak", strf("%d days", G.loginStreak));
        gfx.text("Faction collection", 530, y + 8, 20, ui::cGold); y += 40; for (size_t f = 0; f < DB.factions.size(); f++) { int tot = 0, have = 0; for (auto& h : DB.heroes) if (h.fac == (int)f) { tot++; have += G.heroes[h.idx].owned; } float x = 530 + (f % 3) * 230, yy = y + (f / 3) * 44; gfx.text(DB.factions[f].shortName, x, yy, 18, fromArr(DB.factions[f].color)); ui::bar(x, yy + 22, 200, 10, (float)have / std::max(1, tot), fromArr(DB.factions[f].color)); gfx.text(strf("%d/%d", have, tot), x + 200, yy, 16, ui::cDim, AL_RIGHT); }
        ui::hints({{B_B, "Back"}});
    }
};
// ------------------------------------------------------------ statistics
struct StatsScr : Screen {
    Pager pg; std::vector<std::pair<std::string, std::string>> rows;
    static std::string nice(const std::string& k) { static const std::map<std::string, std::string> m = {{"battles_won", "Battles won"}, {"summons", "Summons"}, {"hero_pulls", "Hero summons"}, {"equip_pulls", "Equipment summons"}, {"enhances", "Enhancements"}, {"dismantled", "Items dismantled"}, {"levels_gained", "Hero levels gained"}, {"tower_wins", "Tower floors cleared"}, {"arena_kills", "Arena foes defeated"}, {"arena_runs", "Arena runs"}, {"boss_fights", "Boss fights"}, {"boss_kills", "Bosses slain"}, {"trial_wins", "Trials won"}, {"dungeon_wins", "Dungeon runs won"}, {"idle_collects", "Idle collections"}, {"tasks_claimed", "Daily tasks claimed"}, {"stages_cleared", "Campaign stages cleared"}};
        auto it = m.find(k); if (it != m.end()) return it->second; std::string s = k; for (auto& c : s) if (c == '_') c = ' '; if (!s.empty()) s[0] = (char)toupper(s[0]); return s; }
    void enter() override { rows.push_back({"Play time", fmtTime(G.playSec)}); rows.push_back({"Idle time banked", fmtTime((i64)G.idleSec)}); rows.push_back({"Campaign stage", strf("%d / %d", G.cleared, (int)DB.stages.size())}); rows.push_back({"Tower best", strf("%d", G.towerBest)}); rows.push_back({"Arena best wave", strf("%d", G.arenaBest)}); for (auto& p : G.stats) if (p.first.find("test") == std::string::npos && p.second > 0) rows.push_back({nice(p.first), fmtNum((double)p.second)}); for (int c = 0; c < C_COUNT; c++) rows.push_back({std::string("Held: ") + CUR_NAMES[c], fmtNum((double)G.cur[c])}); }
    void update(float) override { if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } pg.sel = ui::nav(pg.sel, (int)rows.size(), 1); pg.fix((int)rows.size(), 1, 12); }
    void draw() override { ui::background(app.time, -1, 0.4f); ui::header("Statistics"); ui::resBar(); ui::panel(180, 80, 920, 580, ui::cLine, 215); for (int r = 0; r < 12; r++) { int i = pg.top + r; if (i >= (int)rows.size()) break; float y = 92 + r * 46; gfx.rrect(196, y, 888, 40, 8, i == pg.sel ? C(60, 50, 22, 230) : C(22, 22, 40, 200)); gfx.text(rows[i].first, 216, y + 7, 22, ui::cText); gfx.text(rows[i].second, 1068, y + 7, 22, ui::cGold, AL_RIGHT); } ui::hints({{B_UP, "Scroll"}, {B_B, "Back"}}); }
};
// ------------------------------------------------------------ settings
struct SettingsScr : Screen {
    int sel = 0; float msgT = 0; std::string msg; static constexpr int N = 12;
    void apply() { input.swapAB = G.set.swapAB; Audio::setVolumes(G.set.music, G.set.sfx); }
    void enter() override { Audio::music(MUS_MENU); }
    void update(float dt) override {
        msgT = std::max(0.f, msgT - dt); if (input.pressed(B_B)) { app.save(); Audio::play(SFX_BACK); done = true; return; } sel = ui::nav(sel, N, 1); int d = (input.rep(B_RIGHT) ? 1 : 0) - (input.rep(B_LEFT) ? 1 : 0); bool a = input.pressed(B_A); if (!d && !a) return; int dd = d ? d : 1; ::Settings& s = G.set;
        switch (sel) { case 0: s.music = clampv(s.music + dd, 0, 10); apply(); Audio::play(SFX_OK, 0.5f); break; case 1: s.sfx = clampv(s.sfx + dd, 0, 10); apply(); Audio::play(SFX_HIT, 0.6f); break; case 2: s.speed = (s.speed - 1 + dd + 3) % 3 + 1; break;
            case 3: s.skipFx = (s.skipFx + dd + 3) % 3; break; case 4: s.manualBattle = s.manualBattle ? 0 : 1; break; case 5: s.autoNext ^= 1; break; case 6: s.autoConvert ^= 1; break; case 7: s.swapAB ^= 1; apply(); break; case 8: s.showFps ^= 1; break;
            case 9: if (a) { app.save(true); } break; case 10: if (a) app.push(makeConfirm("Reset all progress?", "This permanently deletes your save, heroes and equipment. A backup copy of the current save is kept for a short time but this cannot be undone from the game.", [this]() { app.push(makeConfirm("Are you absolutely sure?", "All progress will be erased.", [this]() { app.io.save(G, true); std::string keep = app.saveDir; G.init(); G.flags.insert("new"); app.save(); app.popTo(1); ui::toast("Progress reset", ui::cBad); }, "Erase")); }, "Continue")); break;
            case 11: if (a) { app.save(); app.running = false; } break; } }
    void draw() override {
        ui::background(app.time, -1, 0.4f); ui::header("Settings"); ui::panel(240, 80, 800, 580, ui::cLine, 220); const char* spd[] = {"", "1x", "2x", "3x"}; const char* cin[] = {"Full cinematic", "Short", "Off (fast)"};
        struct Row { const char* l; std::string v; const char* hint; }; Row rows[N] = {{"Music volume", strf("%d / 10", G.set.music), ""}, {"Effects volume", strf("%d / 10", G.set.sfx), ""}, {"Default battle speed", spd[clampv(G.set.speed, 1, 3)], "Y toggles speed during battles"}, {"Cinematic ultimates", cin[clampv(G.set.skipFx, 0, 2)], "Skippable at any time with A"},
            {"Battle control", G.set.manualBattle ? "Manual" : "Auto-battle", "Manual: you choose every action. Auto: the AI plays your team (toggle with X in battle)"}, {"Campaign auto-advance", G.set.autoNext ? "On" : "Off", ""}, {"Auto-convert duplicate gear", G.set.autoConvert ? "On" : "Off", ""}, {"Swap A / B buttons", G.set.swapAB ? "Swapped" : "Default", "For Nintendo-style layouts"},
            {"Show performance stats", G.set.showFps ? "On" : "Off", ""}, {"Save game now", "Press A", ""}, {"Reset all progress", "Press A", "Permanently erases your save"}, {"Save and quit", "Press A", ""}};
        for (int i = 0; i < N; i++) { float y = 94 + i * 46; bool s = i == sel; gfx.rrect(256, y, 768, 42, 8, s ? C(60, 50, 22, 235) : C(22, 22, 40, 200)); if (s) gfx.rrectLine(256, y, 768, 42, 8, ui::cGold, 2); gfx.text(rows[i].l, 276, y + 8, 22, i == 10 ? ui::cBad : ui::cText); gfx.text(rows[i].v, 1004, y + 8, 22, ui::cGold, AL_RIGHT); if (i < 2) ui::bar(700, y + 14, 160, 12, (float)(i == 0 ? G.set.music : G.set.sfx) / 10, ui::cGood); }
        if (rows[sel].hint[0]) gfx.text(rows[sel].hint, SCR_W / 2.f, 650, 17, ui::cDim, AL_CENTER); ui::hints({{B_LEFT, "Change"}, {B_RIGHT, "Change"}, {B_A, "Select"}, {B_B, "Save & back"}});
    }
};
// ------------------------------------------------------------ perk tree
struct Perks : Screen {
    int sel = 0; std::string msg; float msgT = 0;
    void enter() override { Audio::music(MUS_MENU); }
    void update(float dt) override {
        msgT = std::max(0.f, msgT - dt); if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } sel = ui::nav(sel, (int)DB.perks.size(), 2);
        if (input.pressed(B_A)) { const PerkDef& p = DB.perks[sel]; int lv = G.perk(p.id); if (lv >= p.max) { msg = "Already at maximum level"; msgT = 2; Audio::play(SFX_ERROR, 0.5f); } else if (G.cur[C_PRESTIGE] < p.cost[lv]) { msg = "Not enough Eternity Shards (earn them by prestiging heroes)"; msgT = 2.5f; Audio::play(SFX_ERROR, 0.5f); } else { G.cur[C_PRESTIGE] -= p.cost[lv]; G.perks[p.id] = lv + 1; Audio::play(SFX_LEVEL); msg = p.name + " upgraded!"; msgT = 2; app.save(); } } }
    void draw() override {
        ui::background(app.time, 7, 0.3f); ui::header("Eternity Perks", "Permanent account-wide upgrades"); ui::resBar(); ui::curIcon(C_PRESTIGE, 60, 100, 34); gfx.text(strf("%s Eternity Shards", fmtNum((double)G.cur[C_PRESTIGE]).c_str()), 86, 86, 26, ui::cGold);
        for (size_t i = 0; i < DB.perks.size(); i++) { const PerkDef& p = DB.perks[i]; int lv = G.perk(p.id); float x = 40 + (i % 2) * 610, y = 130 + (i / 2) * 126; bool s = (int)i == sel; gfx.rrect(x, y, 590, 114, 12, s ? C(60, 50, 22, 240) : C(18, 18, 38, 225)); gfx.rrectLine(x, y, 590, 114, 12, s ? ui::cGold : ui::cLine, s ? 4 : 2); gfx.text(p.name, x + 20, y + 8, 26, lv >= p.max ? ui::cGood : ui::cText); gfx.text(p.desc, x + 20, y + 42, 17, ui::cDim);
            for (int k = 0; k < p.max; k++) gfx.rrect(x + 20 + k * 22, y + 70, 18, 18, 4, k < lv ? ui::cGold : C(40, 40, 60)); gfx.text(lv >= p.max ? "MAX" : strf("Next: %d shards", p.cost[lv]), x + 570, y + 70, 20, lv >= p.max ? ui::cGood : (G.cur[C_PRESTIGE] >= p.cost[lv] ? ui::cGold : ui::cBad), AL_RIGHT); }
        if (msgT > 0) gfx.text(msg, SCR_W / 2.f, 650 - 20, 22, ui::cGood, AL_CENTER); ui::hints({{B_A, "Upgrade"}, {B_B, "Back"}});
    }
};
}
Screen* makeTeam() { return new TeamEd; } Screen* makeDaily(int tab) { auto* s = new Daily; s->tab = clampv(tab, 0, 2); return s; } Screen* makeAchievements() { return makeDaily(2); } Screen* makeProfile() { return new Profile; } Screen* makeStats() { return new StatsScr; } Screen* makeSettings() { return new SettingsScr; } Screen* makePerks() { return new Perks; }
