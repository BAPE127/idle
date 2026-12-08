#include "ui.h"
namespace {
struct Part { float x, y, vx, vy, life, max, size; Col c; int kind; };
struct Num { float x, y, vy, life; std::string s; Col c; float size; };
struct Proj { float x0, y0, x1, y1, t, dur; Col c; int kind; int dst; };
struct BattleScreen : Screen {
    Encounter enc; std::function<void(const Outcome&)> doneCb; Battle b; float acc = 0, endT = 0, shake = 0, flash = 0; Col flashC = C(255, 255, 255);
    bool finished = false, showResult = false; Outcome out; std::vector<Part> parts; std::vector<Num> nums; std::vector<Proj> projs; std::vector<float> vx, vy, vs; int speed = 1;
    std::string banner, bannerSub; float bannerT = 0; Col bannerC = C(255, 255, 255); int bannerHero = -1; std::string phaseSay; float phaseT = 0; bool skipping = false; bool chain = false;
    void enter() override {
        b.record = true; b.init(enc.setup); speed = clampv(G.set.speed, 1, 3); Audio::music(enc.kind == EK_HUNT || (!enc.setup.units.empty() && std::any_of(enc.setup.units.begin(), enc.setup.units.end(), [](const UnitInit& u) { return u.boss; })) ? MUS_BOSS : MUS_BATTLE); layout();
    }
    void layout() {
        size_t n = b.units.size(); vx.assign(n, 0); vy.assign(n, 0); vs.assign(n, 1);
        for (int side = 0; side < 2; side++) {
            std::vector<int> fr, bk, sm; int fc = side == 0 ? b.S.frontHero : b.S.frontEnemy;
            for (auto& u : b.units) if (u.side == side) { if (u.summoned) sm.push_back(u.id); else if (u.slot < fc) fr.push_back(u.id); else bk.push_back(u.id); }
            auto place = [&](std::vector<int>& v, float x, float y0, float y1) { std::sort(v.begin(), v.end(), [&](int a, int c) { return b.units[a].slot < b.units[c].slot; }); for (size_t i = 0; i < v.size(); i++) { float y = v.size() == 1 ? (y0 + y1) / 2 : y0 + (y1 - y0) * i / (v.size() - 1); vx[v[i]] = side == 0 ? x : SCR_W - x; vy[v[i]] = y; vs[v[i]] = 0.95f + (y - 440) / 600.f; } };
            place(fr, 470, 450, 600); place(bk, 300, 440, 620); place(sm, 590, 470, 590);
            for (int i : fr) if (b.units[i].boss) { vx[i] = SCR_W - 560; }
        }
    }
    void spawnBurst(float x, float y, Col c, int n, float spd, float size = 4) { for (int i = 0; i < n && parts.size() < 220; i++) { float a = (float)(rand() % 628) / 100.f, v = spd * (0.4f + (rand() % 100) / 100.f); parts.push_back({x, y, cosf(a) * v, sinf(a) * v - 30, 0.5f, 0.5f, size, c, 0}); } }
    void num(float x, float y, const std::string& s, Col c, float size = 26) { if (nums.size() < 50) nums.push_back({x + (float)(rand() % 30 - 15), y, -60, 0.9f, s, c, size}); }
    void handle(const Ev& e) {
        auto pos = [&](int id, float& x, float& y) { x = vx[id]; y = vy[id] - 60 * vs[id]; };
        float x = 0, y = 0;
        switch (e.t) {
        case EV_HIT: { pos(e.dst, x, y); Unit& d = b.units[e.dst]; if (e.aux == 1) { num(x, y, fmtNum(e.val), C(255, 150, 80), 20); break; }
            num(x, y, fmtNum(e.val) + (e.crit ? "!" : ""), e.crit ? C(255, 220, 60) : (d.side == 0 ? C(255, 110, 110) : C(255, 255, 255)), e.crit ? 34 : 26); spawnBurst(x, y + 10, e.crit ? C(255, 220, 90) : C(255, 255, 255), e.crit ? 10 : 5, 140);
            Audio::play(e.crit ? SFX_CRIT : SFX_HIT, e.crit ? 0.6f : 0.35f); if (e.crit) shake = std::max(shake, 0.12f); break; }
        case EV_HEAL: pos(e.dst, x, y); num(x, y, "+" + fmtNum(e.val * 0.5f), C(110, 240, 130), 24); for (int i = 0; i < 4 && parts.size() < 220; i++) parts.push_back({x + (float)(rand() % 40 - 20), y + 30, 0, -50, 0.8f, 0.8f, 4, C(120, 255, 150), 1}); Audio::play(SFX_HEAL, 0.3f); break;
        case EV_SHIELD: pos(e.dst, x, y); num(x, y, "Shield", C(120, 190, 255), 20); break;
        case EV_MISS: pos(e.dst, x, y); num(x, y, "Miss", C(200, 200, 220), 20); break;
        case EV_TEXT: pos(e.dst, x, y); num(x, y - 20, e.text, C(255, 240, 150), 24); break;
        case EV_BUFF: break;
        case EV_STATUS: { pos(e.dst, x, y); const char* nm[] = {"Burn", "Poison", "Bleed", "Stun", "Freeze", "Silence", "Taunt", "Regen"}; Col cs[] = {C(255, 130, 60), C(130, 220, 90), C(220, 60, 80), C(255, 240, 100), C(150, 220, 255), C(190, 150, 255), C(255, 180, 80), C(120, 255, 160)}; if (e.aux >= 3 && e.aux != 7) num(x, y - 30, nm[e.aux], cs[e.aux], 20); break; }
        case EV_ATTACK: { Unit& s = b.units[e.src]; if (!s.melee && e.dst >= 0) { float x1, y1, x0, y0; pos(e.src, x0, y0); pos(e.dst, x1, y1); Col c = s.hd ? ui::elem(s.elem) : C(255, 200, 120); projs.push_back({x0 + (s.side == 0 ? 30 : -30), y0, x1, y1, 0, 0.2f, c, s.cls == 3 ? 1 : 0, e.dst}); } break; }
        case EV_CAST: { pos(e.src, x, y); Unit& s = b.units[e.src]; Col c = s.hd ? ui::elem(s.elem) : C(255, 190, 120); spawnBurst(x, y, c, 14, 160, 5); if (s.side == 0) num(x, y - 40, e.text, c, 20); Audio::play(SFX_CAST, 0.5f); break; }
        case EV_ULT: { pos(e.src, x, y); Unit& s = b.units[e.src]; Col c = s.hd ? ui::elem(s.elem) : C(255, 120, 90); spawnBurst(x, y, c, 30, 260, 6); flash = 0.35f; flashC = c; shake = std::max(shake, 0.3f); banner = e.text; bannerSub = s.name; bannerT = 1.2f; bannerC = c; bannerHero = s.hd ? s.hd->idx : -1; Audio::play(SFX_ULT, 0.8f); break; }
        case EV_DEATH: if (e.dst >= 0) { pos(e.dst, x, y); spawnBurst(x, y + 30, C(220, 220, 240), 18, 200, 5); } break;
        case EV_SUMMON: pos(e.dst, x, y); spawnBurst(x, y + 30, C(190, 140, 255), 14, 120, 4); break;
        case EV_PHASE: phaseSay = e.text; phaseT = 2.0f; shake = 0.3f; flash = 0.25f; flashC = C(255, 90, 60); break;
        }
    }
    void finish() {
        if (finished) return; finished = true; for (auto& u : b.units) if (u.side == 0 && u.heroIdx >= 0) {} out = E::finish(enc, b);
        if (b.heroWin) { Audio::play(SFX_WIN); } else Audio::play(SFX_LOSE); showResult = true; R::checkAchievements(); app.save();
    }
    void update(float dt) override {
        if (showResult) { if (input.pressed(B_A) || input.pressed(B_B)) { Audio::play(SFX_OK); done = true; if (doneCb) doneCb(out); } return; }
        if (input.pressed(B_Y)) { speed = speed % 3 + 1; G.set.speed = speed; Audio::play(SFX_OK, 0.6f); }
        if (input.pressed(B_A) && !b.over) { b.record = false; b.runToEnd(); b.record = true; b.events.clear(); finish(); return; }
        if (input.pressed(B_B) && !b.over) { app.push(makeConfirm("Retreat?", "Leave the battle? You will forfeit this attempt.", [this]() { b.over = true; b.heroWin = false; finished = true; out = Outcome(); out.lines.push_back("You retreated."); showResult = true; })); return; }
        float sdt = dt * speed; acc += sdt; int guard = 0;
        while (acc >= 1.f / 30 && guard++ < 12 && !b.over) { acc -= 1.f / 30; b.step(1.f / 30); for (auto& e : b.events) handle(e); b.events.clear(); }
        if (b.over) { endT += dt; if (endT > 1.4f) finish(); }
        for (auto& p : parts) { p.life -= dt; p.x += p.vx * dt; p.y += p.vy * dt; if (p.kind == 0) p.vy += 300 * dt; } parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part& p) { return p.life <= 0; }), parts.end());
        for (auto& n : nums) { n.life -= dt; n.y += n.vy * dt; n.vy *= 0.96f; } nums.erase(std::remove_if(nums.begin(), nums.end(), [](const Num& n) { return n.life <= 0; }), nums.end());
        for (auto& p : projs) p.t += dt * speed; projs.erase(std::remove_if(projs.begin(), projs.end(), [](const Proj& p) { return p.t >= p.dur; }), projs.end());
        shake = std::max(0.f, shake - dt); flash = std::max(0.f, flash - dt); bannerT = std::max(0.f, bannerT - dt); phaseT = std::max(0.f, phaseT - dt);
    }
    Pose poseOf(const Unit& u) {
        Pose p; p.t = app.time; p.flip = u.side == 1; if (!u.alive) { p.kind = 5; p.k = 1 - clampv(u.deathT / 0.6f, 0.f, 1.f); p.alpha = clampv(u.deathT / 0.6f, 0.f, 1.f); return p; }
        if (b.over && b.heroWin && u.side == 0) { p.kind = 4; return p; }
        if (u.castT > 0) { p.kind = 2; p.k = 1 - u.castT / (u.ultAnim ? 0.9f : 0.5f); } else if (u.lunge > 0) { p.kind = 1; p.k = 1 - u.lunge / (u.melee ? 0.28f : 0.12f); } else if (u.hitT > 0) { p.kind = 3; p.k = 1 - u.hitT / 0.25f; }
        if (u.flash > 0) p.tint = 0.6f; if (u.stun > 0 || u.freeze > 0) p.tint = std::max(p.tint, 0.0f); return p;
    }
    void drawUnit(Unit& u) {
        float x = vx[u.id], y = vy[u.id], s = vs[u.id] * 1.12f; Pose p = poseOf(u);
        if (u.alive && u.melee && u.lunge > 0 && u.lungeTarget >= 0) { float prog = 1 - u.lunge / 0.28f; float tx = vx[u.lungeTarget] + (u.side == 0 ? -80 : 80) * vs[u.lungeTarget], ty = vy[u.lungeTarget]; float k = sinf(prog * 3.14159f); x += (tx - x) * k * 0.85f; y += (ty - y) * k * 0.6f; }
        if (u.alive && u.castT > 0 && u.dashAnim) { float prog = 1 - u.castT / 0.5f; float k = sinf(prog * 3.14159f); x += (u.side == 0 ? 1 : -1) * 160 * k; }
        if (!u.alive && u.deathT <= 0) return;
        if (u.summoned) { drawSummon(u.sm, x, y, s * 1.1f, p, ui::elem(u.elem)); }
        else if (u.hd) { drawHero(*u.hd, x, y, s, p, G.heroes[u.heroIdx].awaken); }
        else if (u.ed) drawEnemy(*u.ed, x, y, s, p);
        if (!u.alive) return;
        float bw = u.boss ? 150 : 74, bx = x - bw / 2, by = y - (u.boss ? 270.f : 150.f) * s * (u.summoned ? 0.45f : 1.f) - 14; if (u.summoned) by = y - 62;
        ui::bar(bx, by, bw, 9, (float)(u.hp / u.maxHp), u.side == 0 ? C(90, 220, 110) : C(230, 80, 80)); if (u.shield > 0) ui::bar(bx, by - 4, bw * clampv((float)(u.shield / u.maxHp), 0.f, 1.f), 4, 1, C(120, 190, 255), C(0, 0, 0, 0));
        if (!u.summoned) { ui::bar(bx, by + 11, bw, 5, (float)(u.energy / 100.0), u.energy >= 100 ? C(255, 220, 70) : C(90, 150, 255)); }
        float ix = bx; auto ic = [&](Col c, const char* t) { gfx.rrect(ix, by - 22, 16, 15, 3, c); gfx.text(t, ix + 8, by - 22, 13, C(10, 10, 20), AL_CENTER); ix += 18; };
        if (u.stun > 0) ic(C(255, 240, 100), "Z"); if (u.freeze > 0) ic(C(150, 220, 255), "F"); if (u.silence > 0) ic(C(190, 150, 255), "S"); if (u.taunt > 0) ic(C(255, 170, 70), "T");
        for (auto& d : u.dots) { if (d.kind == ST_BURN) { ic(C(255, 130, 60), "B"); break; } } for (auto& d : u.dots) { if (d.kind == ST_POISON) { ic(C(130, 220, 90), "P"); break; } }
        if (u.markT > 0) ic(C(255, 100, 100), "M");
        if (!u.summoned && u.side == 0) { drawElemIcon(u.elem, bx - 10, by + 4, 8); }
    }
    void draw() override {
        int reg = clampv(enc.region, 0, 7); ui::background(app.time, reg); float ox = shake > 0 ? (float)(rand() % 9 - 4) * shake * 3 : 0, oy = shake > 0 ? (float)(rand() % 9 - 4) * shake * 3 : 0;
        Col acc = fromArr(DB.regions[reg].accent); gfx.ellipse(SCR_W / 2.f + ox, 560, 600, 120, C(0, 0, 0, 70)); gfx.ellipse(SCR_W / 2.f + ox, 556, 580, 108, alpha(shade(acc, 0.25f), 110));
        std::vector<int> order; for (auto& u : b.units) order.push_back(u.id); std::sort(order.begin(), order.end(), [&](int a, int c) { return vy[a] < vy[c]; });
        if (ox != 0 || oy != 0) { for (int i : order) { vx[i] += ox; vy[i] += oy; } }
        for (int i : order) drawUnit(b.units[i]);
        if (ox != 0 || oy != 0) { for (int i : order) { vx[i] -= ox; vy[i] -= oy; } }
        for (auto& p : projs) { float k = p.t / p.dur; float x = p.x0 + (p.x1 - p.x0) * k, y = p.y0 + (p.y1 - p.y0) * k - sinf(k * 3.14159f) * 20; gfx.circle(x, y, 7, alpha(p.c, 140)); gfx.circle(x, y, 4, C(255, 255, 255, 230)); if (p.kind == 1) gfx.line(x - (p.x1 - p.x0) * 0.08f, y, x, y, C(255, 255, 255, 200), 2); }
        for (auto& p : parts) { float a = clampv(p.life / p.max, 0.f, 1.f); gfx.circle(p.x, p.y, p.size * (0.5f + a * 0.5f), alpha(p.c, (int)(220 * a))); }
        for (auto& n : nums) { float a = clampv(n.life * 2, 0.f, 1.f); gfx.text(n.s, n.x + 2, n.y + 2, n.size, C(0, 0, 0, (int)(180 * a)), AL_CENTER); gfx.text(n.s, n.x, n.y, n.size, alpha(n.c, (int)(255 * a)), AL_CENTER); }
        if (flash > 0) gfx.rect(0, 0, SCR_W, SCR_H, alpha(flashC, (int)(flash * 260)));
        // HUD
        gfx.grad(0, 0, SCR_W, 54, C(6, 6, 16, 230), C(6, 6, 16, 120)); gfx.textShadow(enc.title, SCR_W / 2.f, 6, 26, ui::cGold, AL_CENTER); if (!enc.subtitle.empty()) gfx.text(enc.subtitle, SCR_W / 2.f, 33, 15, ui::cDim, AL_CENTER);
        gfx.text(strf("Power %s", fmtNum(enc.teamPower).c_str()), 24, 8, 21, enc.teamPower >= enc.recPower ? ui::cGood : ui::cBad); gfx.text(strf("Enemy %s", fmtNum(enc.enemyPower).c_str()), SCR_W - 24, 8, 21, ui::cText, AL_RIGHT);
        gfx.text(strf("%d:%02d  x%d", (int)b.time / 60, (int)b.time % 60, speed), SCR_W - 24, 30, 17, ui::cDim, AL_RIGHT);
        if (!enc.modName.empty() && enc.modName != "No Restriction") { gfx.rrect(24, 34, 300, 24, 6, C(80, 20, 20, 220)); gfx.text(enc.modName + ": " + enc.modDesc, 32, 36, 15, C(255, 190, 150)); }
        if (bannerT > 0) { float k = clampv(bannerT * 4, 0.f, 1.f) * clampv((1.2f - bannerT) * 6, 0.f, 1.f); float h = 110 * k; gfx.rect(0, 150, SCR_W, h, alpha(shade(bannerC, 0.35f), 200)); gfx.rect(0, 150, SCR_W, 3, alpha(bannerC, 255)); gfx.rect(0, 150 + h, SCR_W, 3, alpha(bannerC, 255));
            if (k > 0.8f) { if (bannerHero >= 0) drawPortrait(DB.heroes[bannerHero], 120, 120, 150, 170, false, app.time); gfx.textShadow(banner, 330, 170, 44, C(255, 255, 255)); gfx.text(bannerSub, 332, 222, 22, bannerC); } }
        if (phaseT > 0) { gfx.rrect(SCR_W / 2.f - 260, 110, 520, 44, 10, C(60, 10, 10, 220)); gfx.text("\"" + phaseSay + "\"", SCR_W / 2.f, 118, 26, C(255, 160, 140), AL_CENTER); }
        if (!showResult) ui::hints({{B_A, "Skip"}, {B_Y, "Speed"}, {B_B, "Retreat"}});
        if (showResult) drawResult();
    }
    void drawResult() {
        gfx.rect(0, 0, SCR_W, SCR_H, C(0, 0, 0, 150)); bool win = b.heroWin; float w = 700, h = 400, x = (SCR_W - w) / 2, y = 130; ui::panel(x, y, w, h, win ? ui::cGold : ui::cBad);
        ui::bigText(win ? "VICTORY" : (b.timedOut ? "TIME UP" : "DEFEAT"), SCR_W / 2.f, y + 14, 60, win ? ui::cGold : ui::cBad); float yy = y + 90;
        for (auto& l : out.lines) { gfx.text(l, SCR_W / 2.f, yy, 22, ui::cGood, AL_CENTER); yy += 30; }
        for (auto& p : out.rw.res) { int c = curByName(p.first); if (c < 0) continue; ui::curIcon(c, x + 190, yy + 13, 26); gfx.text(CUR_NAMES[c], x + 220, yy, 21, ui::cText); gfx.text("+" + fmtNum((double)p.second), x + w - 190, yy, 21, ui::cGold, AL_RIGHT); yy += 29; if (yy > y + h - 90) break; }
        if (!out.rw.items.empty()) { int best = 0; for (int i : out.rw.items) best = std::max(best, DB.items[i].r); gfx.text(strf("%d equipment drop(s) - best: %s", (int)out.rw.items.size(), DB.bal.rarNames[best].c_str()), SCR_W / 2.f, yy, 21, ui::rar(best), AL_CENTER); }
        if (!win && enc.kind == EK_CAMPAIGN) gfx.text(strf("Recommended power %s, yours %s", fmtNum(enc.recPower).c_str(), fmtNum(enc.teamPower).c_str()), SCR_W / 2.f, y + h - 80, 19, ui::cDim, AL_CENTER);
        ui::glyph(B_A, SCR_W / 2.f - 60, y + h - 28, 13); gfx.text("Continue", SCR_W / 2.f - 38, y + h - 40, 22, ui::cText);
    }
};
}
Screen* makeBattle(const Encounter& e, std::function<void(const Outcome&)> done, bool chain) { auto* s = new BattleScreen; s->enc = e; s->doneCb = done; s->chain = chain; return s; }
void startBattle(const Encounter& e, std::function<void(const Outcome&)> done) {
    if (!e.valid) { ui::toast(e.whyInvalid.empty() ? "Cannot start battle" : e.whyInvalid, ui::cBad); Audio::play(SFX_ERROR); return; }
    app.push(makeBattle(e, done));
}
