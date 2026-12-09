// Battle presentation: event-driven 2.5D animation, cinematic ultimates, camera, hit-stop, telegraphs, layered battlefield.
// The simulation (game/combat.cpp) is untouched by anything in this file except the explicit manual-ultimate trigger;
// all pauses (hit-stop, cinematics) only delay when the sim is *stepped*, so outcomes are identical with presentation on or off.
#include "ui.h"
#include "vfx.h"
#include "battlefield.h"
namespace {
struct Part { float x, y, vx, vy, life, max, size; Col c; int kind; };
struct Num { float x, y, vy, life; std::string s; Col c; float size; };
struct Proj { float x0, y0, x1, y1, t, dur; Col c; int kind; };
struct RingFx { float x, y, r0, r1, life, max, th; Col c; bool ground; };
struct Dly { float t; Ev e; };
struct Cine { bool on = false; int stage = 0; float k = 0, t = 0; int src = -1; UltStyle st; std::vector<Ev> held; bool released = false; V2 cs{0, 0}, fo{0, 0}, sp{80, 40}; std::string name; bool melee = false, support = false; float dur[US_COUNT]; };
const float ATK_DUR = 0.34f, CAST_DUR = 0.55f;

struct BattleScreen : Screen {
    Encounter enc; std::function<void(const Outcome&)> doneCb; Battle b; float acc = 0, endT = 0, shake = 0, flash = 0, stopT = 0; Col flashC = C(255, 255, 255);
    bool finished = false, showResult = false, skipping = false, chain = false, bossFight = false; Outcome out; int speed = 1;
    std::vector<Part> parts; std::vector<Num> nums; std::vector<Proj> projs; std::vector<RingFx> rings; std::vector<Dly> dly;
    std::vector<float> vx, vy, vs, uFlash, uHit, uKb, uAtk, uCast, uWarn, uWarnCool, uDeathBurst; std::vector<int> uAtkTgt; std::vector<char> uAtkMelee;
    std::string banner, bannerSub, phaseSay; float bannerT = 0, phaseT = 0; Col bannerC = C(255, 255, 255); int bannerHero = -1;
    // camera
    float cx = SCR_W / 2.f, cy = SCR_H / 2.f, cz = 1, punch = 0; float tcx = SCR_W / 2.f, tcy = SCR_H / 2.f, tcz = 1, camRate = 6;
    Cine cine; float dimA = 0, letter = 0; int sel = 0; float perfUpd = 0, perfDraw = 0; float bossHitFlash = 0;

    int cineMode() const { return clampv(G.set.skipFx, 0, 2); }            // 0 full, 1 short, 2 off
    bool manual() const { return G.set.autoSkip == 1; }
    void enter() override {
        b.record = true; b.manualUlt = manual(); b.init(enc.setup); if (g_devUlt) for (auto& u : b.units) if (u.side == 0) u.energy = 92; speed = clampv(G.set.speed, 1, 3);
        bossFight = enc.kind == EK_HUNT; for (auto& u : enc.setup.units) if (u.boss) bossFight = true;
        Audio::music(bossFight ? MUS_BOSS : MUS_BATTLE); layout(); size_t n = b.units.size();
        for (auto* v : {&uFlash, &uHit, &uKb, &uAtk, &uCast, &uWarn, &uWarnCool, &uDeathBurst}) v->assign(n, 0.f); uAtkTgt.assign(n, -1); uAtkMelee.assign(n, 1);
    }
    // ---------------------------------------------------------------- layout
    void layout() {
        size_t n = b.units.size(); vx.assign(n, 0); vy.assign(n, 0); vs.assign(n, 1);
        for (int side = 0; side < 2; side++) {
            std::vector<int> fr, bk, sm; int fc = side == 0 ? b.S.frontHero : b.S.frontEnemy;
            for (auto& u : b.units) if (u.side == side) { if (u.summoned) sm.push_back(u.id); else if (u.slot < fc) fr.push_back(u.id); else bk.push_back(u.id); }
            auto place = [&](std::vector<int>& v, float x, float y0, float y1, float sc) {
                std::sort(v.begin(), v.end(), [&](int a, int c) { return b.units[a].slot < b.units[c].slot; });
                for (size_t i = 0; i < v.size(); i++) { float y = v.size() == 1 ? (y0 + y1) / 2 : y0 + (y1 - y0) * i / (v.size() - 1); float stag = (i % 2) * 22.f * (side == 0 ? -1 : 1);
                    vx[v[i]] = side == 0 ? x + stag : SCR_W - x - stag; vy[v[i]] = y; vs[v[i]] = (0.95f + (y - 440) / 600.f) * sc; } };
            place(fr, 500, 455, 610, 1.0f); place(bk, 290, 450, 620, 0.9f); place(sm, 610, 480, 590, 0.9f);
            for (int i : fr) if (b.units[i].boss) vx[i] = SCR_W - 540;
        }
    }
    V2 centroid(int side, V2& spread) {
        float sx = 0, sy = 0, mnx = 1e9f, mxx = -1e9f, mny = 1e9f, mxy = -1e9f; int n = 0;
        for (auto& u : b.units) if (u.side == side && u.alive && !u.summoned) { sx += vx[u.id]; sy += vy[u.id]; n++; mnx = std::min(mnx, vx[u.id]); mxx = std::max(mxx, vx[u.id]); mny = std::min(mny, vy[u.id]); mxy = std::max(mxy, vy[u.id]); }
        if (!n) { spread = {80, 40}; return {side == 0 ? 400.f : 880.f, 540.f}; } spread = {std::max(70.f, (mxx - mnx) / 2 + 40), std::max(40.f, (mxy - mny) / 2 + 20)}; return {sx / n, sy / n}; }
    // ---------------------------------------------------------------- fx primitives
    void burst(float x, float y, Col c, int n, float spd, float size = 4, int kind = 0) { for (int i = 0; i < n && parts.size() < 260; i++) { float a = (float)(rand() % 628) / 100.f, v = spd * (0.4f + (rand() % 100) / 100.f); parts.push_back({x, y, cosf(a) * v, sinf(a) * v - spd * 0.3f, 0.45f + (rand() % 40) / 100.f, 0.8f, size * (0.6f + (rand() % 80) / 100.f), c, kind}); } }
    void ring(float x, float y, float r0, float r1, float life, Col c, float th = 4, bool ground = false) { if (rings.size() < 40) rings.push_back({x, y, r0, r1, life, life, th, c, ground}); }
    void num(float x, float y, const std::string& s, Col c, float size = 26) { int cnt = 0; for (auto& n : nums) if (fabsf(n.x - x) < 60 && n.life > 0.55f) cnt++; if (nums.size() < 60) nums.push_back({x + (float)(rand() % 30 - 15), y - cnt * 26.f, -70, 0.95f, s, c, size}); }
    void pos(int id, float& x, float& y) { x = vx[id] + uKb[id]; y = vy[id] - 60 * vs[id]; }
    void camKick(float z) { punch = std::max(punch, z); }
    void hitStop(float s) { if (!skipping) stopT = std::max(stopT, s / (1 + 0.5f * (speed - 1))); }
    Col ecol(const Unit& u) { return u.hd ? elemColor(u.elem) : (u.boss ? C(255, 110, 80) : C(255, 190, 120)); }
    void weaponSfx(const Unit& u) {
        std::string w = u.hd ? u.hd->weapon : std::string(u.melee ? "claw" : "bolt");
        if (w == "bow" || w == "crossbow" || w == "firearm") Audio::play(SFX_ARROW, 0.5f); else if (w == "staff" || w == "wand" || w == "relic" || w == "bolt") Audio::play(SFX_BOLT, 0.35f);
        else if (w == "dagger" || w == "spear") Audio::play(SFX_STAB, 0.45f); else if (w == "hammer" || w == "shield") Audio::play(SFX_BLUNT, 0.5f); else if (w == "claw") Audio::play(SFX_SWING, 0.5f); else Audio::play(SFX_SLASH, 0.45f); }
    void skillImpact(const Unit& s, float x, float y, bool big) {      // class-specific impact flourish at a target
        Col c = ecol(s), c2 = s.hd ? elemColor2(s.elem) : C(255, 255, 255); float sc = big ? 1.6f : 1.f;
        switch (s.cls) { case 0: case 1: ring(x, y, 10, 70 * sc, 0.28f, c2, 5); burst(x, y, c, 8, 190 * sc, 4); break;
            case 2: for (int i = 0; i < 3; i++) { float a = (float)(rand() % 100) / 100.f * 3.14f; parts.push_back({x, y, cosf(a) * 400, sinf(a) * 400 - 80, 0.18f, 0.18f, 3, C(255, 255, 255), 2}); } burst(x, y, c, 6, 160, 3); break;
            case 3: burst(x, y, c2, 8, 200 * sc, 3, 2); ring(x, y, 6, 40 * sc, 0.2f, c, 3); break;
            case 4: ring(x, y, 8, 80 * sc, 0.35f, c, 5); burst(x, y, c, 12, 170 * sc, 5); burst(x, y, c2, 6, 120 * sc, 3); break;
            default: burst(x, y, c2, 8, 90 * sc, 4); ring(x, y, 6, 50 * sc, 0.4f, c, 3); break; } }
    // ---------------------------------------------------------------- event handling
    float delayFor(const Ev& e) {   // when the visual consequence of an event should land (sim time)
        if (e.src < 0 || e.aux == 1) return 0; const Unit& s = b.units[e.src]; if (uAtk[e.src] > 0 && uAtkMelee[e.src]) return ATK_DUR * 0.4f;   // blade connects at the strike frame
        if (uAtk[e.src] > 0) return 0.24f; if (uCast[e.src] > 0 && !s.ultAnim) return 0.22f; return 0; }
    void queue(const Ev& e) { float d = delayFor(e); if (d > 0 && !skipping) dly.push_back({d, e}); else handle(e); }
    void handle(const Ev& e) {
        float x = 0, y = 0;
        switch (e.t) {
        case EV_HIT: { if (e.dst < 0) break; pos(e.dst, x, y); Unit& d = b.units[e.dst]; if (e.aux == 1) { num(x, y, fmtNum(e.val), C(255, 150, 80), 20); break; }
            bool skill = e.src >= 0 && b.units[e.src].castT > 0 && !b.units[e.src].ultAnim; bool late = cine.released;
            Col nc = e.crit ? C(255, 220, 60) : (d.side == 0 ? C(255, 110, 110) : C(255, 255, 255)); num(x, y - 10, fmtNum(e.val) + (e.crit ? "!" : ""), nc, e.crit ? 36 : (skill || late ? 30 : 25));
            uFlash[e.dst] = 0.14f; uHit[e.dst] = 0.28f; uKb[e.dst] = (d.side == 0 ? -1.f : 1.f) * (e.crit ? 16.f : 8.f); bool mel = e.src >= 0 && uAtkMelee[e.src];
            if (e.src >= 0) { const Unit& s = b.units[e.src]; if (skill || late) skillImpact(s, x, y, late); else { Col c = ecol(s); float dir = s.side == 0 ? 1.f : -1.f;
                    for (int i = 0; i < (e.crit ? 5 : 3); i++) { float a = (float)(rand() % 100 - 50) / 100.f; parts.push_back({x, y, dir * cosf(a) * 380, sinf(a) * 380, 0.16f, 0.16f, 3, C(255, 255, 255), 2}); }
                    burst(x, y, e.crit ? C(255, 220, 90) : c, e.crit ? 11 : 5, e.crit ? 220 : 140, e.crit ? 5 : 3); (void)mel; } }
            if (e.crit) { ring(x, y, 6, 70, 0.3f, C(255, 230, 120), 6); flash = std::max(flash, 0.08f); flashC = C(255, 240, 180); shake = std::max(shake, 0.14f); camKick(0.025f); hitStop(0.07f); }
            else hitStop(late ? 0.0f : 0.025f);
            Audio::play(e.crit ? SFX_CRIT : SFX_HIT, e.crit ? 0.6f : 0.32f); break; }
        case EV_HEAL: { if (e.dst < 0) break; pos(e.dst, x, y); num(x, y, "+" + fmtNum(e.val * 0.5f), C(110, 240, 130), 24); ring(vx[e.dst], vy[e.dst] + 4, 8, 55, 0.5f, C(120, 255, 150), 3, true);
            for (int i = 0; i < 5 && parts.size() < 260; i++) parts.push_back({x + (float)(rand() % 50 - 25), y + 50, 0, -60, 0.9f, 0.9f, 4, C(150, 255, 170), 1}); Audio::play(SFX_HEAL, 0.3f); break; }
        case EV_SHIELD: if (e.dst < 0) break; pos(e.dst, x, y); num(x, y, "Shield", C(120, 190, 255), 20); ring(x, y + 40, 20, 62, 0.5f, C(130, 200, 255), 4); Audio::play(SFX_SHIELD, 0.3f); break;
        case EV_MISS: if (e.dst < 0) break; pos(e.dst, x, y); num(x, y, "Miss", C(200, 200, 220), 20); uKb[e.dst] = (b.units[e.dst].side == 0 ? 1.f : -1.f) * 18.f; break;
        case EV_TEXT: if (e.dst < 0) break; pos(e.dst, x, y); num(x, y - 20, e.text, C(255, 240, 150), 24); break;
        case EV_BUFF: if (e.dst >= 0) { pos(e.dst, x, y); ring(vx[e.dst], vy[e.dst] + 4, 10, 40, 0.4f, C(255, 230, 120), 2, true); } break;
        case EV_STATUS: { if (e.dst < 0) break; pos(e.dst, x, y); const char* nm[] = {"Burn", "Poison", "Bleed", "Stun", "Freeze", "Silence", "Taunt", "Regen"}; Col cs[] = {C(255, 130, 60), C(130, 220, 90), C(220, 60, 80), C(255, 240, 100), C(150, 220, 255), C(190, 150, 255), C(255, 170, 70), C(120, 240, 150)};
            int k = clampv(e.aux, 0, 7); num(x, y - 30, nm[k], cs[k], 18); burst(x, y, cs[k], 6, 90, 3); break; }
        case EV_ATTACK: { if (e.src < 0) break; Unit& s = b.units[e.src]; uAtk[e.src] = ATK_DUR; uAtkTgt[e.src] = e.dst; uAtkMelee[e.src] = s.melee ? 1 : 0; weaponSfx(s);
            if (!s.melee && e.dst >= 0) { float x1, y1, x0, y0; pos(e.src, x0, y0); pos(e.dst, x1, y1); std::string w = s.hd ? s.hd->weapon : "bolt"; int kind = (w == "bow" || w == "crossbow" || w == "firearm") ? 1 : 0;
                projs.push_back({x0 + (s.side == 0 ? 36 : -36), y0 + 14, x1, y1, -0.08f, 0.2f, ecol(s), kind}); } break; }
        case EV_CAST: { if (e.src < 0) break; Unit& s = b.units[e.src]; uCast[e.src] = CAST_DUR; pos(e.src, x, y); Col c = ecol(s); burst(x, y + 20, c, 12, 150, 4); ring(vx[e.src], vy[e.src] + 4, 10, 60, 0.45f, c, 3, true);
            if (s.side == 0 || s.boss) num(x, y - 44, e.text, c, 20); Audio::play(s.cls == 5 || s.cls == 6 ? SFX_BUFF : SFX_CAST, 0.45f); if (s.boss) { Audio::play(SFX_ROAR, 0.4f); shake = std::max(shake, 0.1f); } break; }
        case EV_ULT: { if (e.src < 0) break; Unit& s = b.units[e.src]; pos(e.src, x, y); Col c = ecol(s); uCast[e.src] = CAST_DUR * 1.6f; burst(x, y, c, 30, 260, 6); ring(x, y, 20, 220, 0.5f, c, 8); flash = std::max(flash, 0.3f); flashC = c; shake = std::max(shake, 0.3f);
            if (!cine.released) { banner = e.text; bannerSub = s.name; bannerT = 1.2f; bannerC = c; bannerHero = s.hd ? s.hd->idx : -1; } Audio::play(SFX_ULTHIT, 0.5f); break; }
        case EV_DEATH: { if (e.dst < 0) break; pos(e.dst, x, y); Unit& d = b.units[e.dst]; burst(x, y + 30, d.side == 0 ? C(200, 200, 230) : ecol(d), d.boss ? 60 : 18, d.boss ? 380 : 200, d.boss ? 7 : 5); ring(vx[e.dst], vy[e.dst], 10, d.boss ? 260 : 90, 0.5f, C(255, 255, 255), 5, true);
            Audio::play(d.boss ? SFX_BOOM : SFX_DEATH, d.boss ? 0.9f : 0.4f); hitStop(d.boss ? 0.4f : 0.06f); if (d.boss) { flash = 0.5f; flashC = C(255, 255, 255); shake = 0.5f; camKick(0.08f); } break; }
        case EV_SUMMON: if (e.dst >= 0) { pos(e.dst, x, y); burst(x, y + 30, C(190, 140, 255), 14, 120, 4); ring(vx[e.dst], vy[e.dst], 8, 50, 0.5f, C(190, 140, 255), 3, true); } break;
        case EV_PHASE: { phaseSay = e.text; phaseT = 2.4f; shake = 0.4f; flash = 0.3f; flashC = C(255, 90, 60); hitStop(0.3f); camKick(0.1f); Audio::play(SFX_ROAR, 0.7f);
            if (e.src >= 0) { pos(e.src, x, y); ring(x, y + 60, 20, 340, 0.8f, C(255, 80, 60), 10); burst(x, y + 40, C(255, 100, 60), 30, 300, 6); } break; }
        default: break; }
    }
    // ---------------------------------------------------------------- cinematic ultimates
    void startCine(const Ev& e, std::vector<Ev> held) {
        Unit& s = b.units[e.src]; cine = Cine(); cine.on = true; cine.src = e.src; cine.held = std::move(held); cine.name = e.text; cine.melee = s.cls == 0 || s.cls == 2; cine.support = s.cls == 5 || s.cls == 6;
        int fac = 0; if (s.hd) { auto it = DB.facIdx.find(s.hd->faction); if (it != DB.facIdx.end()) fac = it->second; }
        cine.st = makeUltStyle(s.cls, s.elem, fac, s.hd ? (uint32_t)s.hd->idx + 1 : (uint32_t)(s.ed ? s.ed->idx * 31 + 7 : 3)); V2 sp; cine.fo = centroid(cine.support ? s.side : 1 - s.side, sp); cine.sp = sp; cine.cs = {vx[s.id], vy[s.id]};
        float sc = cineMode() == 1 ? 0.5f : 1.f; sc /= (1.f + 0.55f * (speed - 1)); float base[US_COUNT] = {0.5f, 0.38f, 0.2f, 0.8f, 0.4f, 0.42f}; for (int i = 0; i < US_COUNT; i++) cine.dur[i] = base[i] * sc;
        if (cineMode() == 1) { cine.dur[US_BUILD] *= 0.6f; cine.dur[US_PREP] *= 0.6f; }
        bannerT = 0; banner = e.text; bannerSub = s.name; bannerC = ecol(s); bannerHero = s.hd ? s.hd->idx : -1; Audio::play(SFX_CHARGE, 0.55f); uCast[s.id] = 3.f; }
    void updateCine(float dt) {
        if (input.pressed(B_A) && cine.stage < US_IMPACT) { cine.stage = US_IMPACT; cine.k = 0; releaseHeld(); }
        cine.t += dt; cine.k += dt / std::max(0.01f, cine.dur[cine.stage]);
        if (cine.stage == US_PREP && cine.k < 0.05f) bannerT = std::max(bannerT, cine.dur[US_PREP] + cine.dur[US_ACT] + 0.2f);
        if (cine.k >= 1) { cine.k = 0; cine.stage++; if (cine.stage == US_ACT) { Audio::play(SFX_CAST, 0.6f); flash = std::max(flash, 0.2f); flashC = cine.st.c2; }
            if (cine.stage == US_IMPACT) releaseHeld(); if (cine.stage >= US_COUNT) { cine.on = false; cine.released = false; return; } }
    }
    void releaseHeld() { if (cine.released) return; cine.released = true; Audio::play(SFX_ULTHIT, 0.8f); flash = 0.45f; flashC = C(255, 255, 255); shake = 0.5f; camKick(0.06f); hitStop(0.14f);
        for (auto& e : cine.held) handle(e); cine.held.clear(); }
    bool cineCamera(float& tx, float& ty, float& tz) {
        if (!cine.on) return false; V2 cp{cine.cs.x, cine.cs.y - 90}; V2 fp{cine.fo.x, cine.fo.y - 60}; float k = cine.k;
        switch (cine.stage) { case US_BUILD: tx = 640 + (cp.x - 640) * 0.6f * k; ty = 360 + (cp.y - 360) * 0.6f * k; tz = 1 + 0.2f * k; break; case US_PREP: tx = 640 + (cp.x - 640) * 0.6f; ty = 360 + (cp.y - 360) * 0.6f; tz = 1.2f + 0.05f * k; break;
            case US_ACT: tx = cp.x; ty = cp.y; tz = 1.25f + 0.08f * k; break; case US_MAIN: tx = cp.x + (fp.x - cp.x) * (k * k * (3 - 2 * k)); ty = cp.y + (fp.y - cp.y) * (k * k * (3 - 2 * k)); tz = 1.33f - 0.2f * k; break;
            case US_IMPACT: tx = fp.x; ty = fp.y; tz = 1.13f + 0.1f * sinf(k * 3.14159f); break; default: tx = fp.x + (640 - fp.x) * k; ty = fp.y + (360 - fp.y) * k; tz = 1.13f - 0.13f * k; break; }
        return true; }
    // ---------------------------------------------------------------- update
    void processBatch() {
        std::vector<Ev> evs; evs.swap(b.events);
        for (size_t i = 0; i < evs.size(); i++) { const Ev& e = evs[i];
            if (e.t == EV_ULT && cineMode() != 2 && !skipping && !cine.on && e.src >= 0 && !showResult) { std::vector<Ev> rest(evs.begin() + i, evs.end()); for (auto& d : dly) handle(d.e); dly.clear(); startCine(e, rest); return; }
            if (e.t == EV_HIT || e.t == EV_MISS || e.t == EV_HEAL || e.t == EV_SHIELD) queue(e); else handle(e); } }
    void finish() {
        if (finished) return; finished = true; out = E::finish(enc, b);
        if (b.heroWin) Audio::play(SFX_WIN); else Audio::play(SFX_LOSE); showResult = true; R::checkAchievements(); app.save();
    }
    void ensureSize() { size_t n = b.units.size(); if (vx.size() == n) return; layout(); for (auto* v : {&uFlash, &uHit, &uKb, &uAtk, &uCast, &uWarn, &uWarnCool, &uDeathBurst}) v->resize(n, 0.f); uAtkTgt.resize(n, -1); uAtkMelee.resize(n, 1); }
    void tickUnits(float sdt) {
        for (size_t i = 0; i < b.units.size(); i++) { for (auto* v : {&uFlash, &uHit, &uAtk, &uCast, &uWarnCool}) (*v)[i] = std::max(0.f, (*v)[i] - sdt); uKb[i] *= std::max(0.f, 1 - 14 * sdt); }
        for (auto& d : dly) d.t -= sdt; for (size_t i = 0; i < dly.size();) { if (dly[i].t <= 0) { Ev e = dly[i].e; dly.erase(dly.begin() + i); handle(e); } else i++; } }
    void update(float dt) override {
        double t0 = SDL_GetPerformanceCounter(); ensureSize();
        if (showResult) { if (input.pressed(B_A) || input.pressed(B_B)) { Audio::play(SFX_OK); done = true; if (doneCb) doneCb(out); } return; }
        if (input.pressed(B_Y)) { speed = speed % 3 + 1; G.set.speed = speed; Audio::play(SFX_OK, 0.6f); }
        if (input.pressed(B_SELECT)) { G.set.skipFx = (cineMode() + 1) % 3; const char* nm[] = {"Cinematic ultimates: Full", "Cinematic ultimates: Short", "Cinematic ultimates: Off"}; ui::toast(nm[cineMode()], ui::cGold); }
        if (input.pressed(B_A) && !b.over && !cine.on) { skipping = true; b.record = false; b.manualUlt = false; b.runToEnd(1.f / 30); b.record = true; b.events.clear(); dly.clear(); finish(); return; }
        if (input.pressed(B_B) && !b.over) { app.push(makeConfirm("Retreat?", "Leave the battle? You will forfeit this attempt.", [this]() { b.over = true; b.heroWin = false; finished = true; out = Outcome(); out.lines.push_back("You retreated."); showResult = true; })); return; }
        if (manual() && !b.over && !cine.on) manualInput();
        float sdt = dt * speed;
        if (cine.on) { updateCine(dt); }
        else if (stopT > 0) { stopT -= dt; }
        else { acc += sdt; int guard = 0; while (acc >= 1.f / 30 && guard++ < 12 && !b.over) { acc -= 1.f / 30; b.step(1.f / 30); ensureSize(); tickUnits(1.f / 30); processBatch(); if (cine.on || stopT > 0) break; } }
        if (b.over) { endT += dt; if (endT > 1.4f && !cine.on) finish(); }
        // presentation-only updates (always run in real time)
        if (!cine.on && stopT > 0) {} 
        for (auto& p : parts) { p.life -= dt; p.x += p.vx * dt; p.y += p.vy * dt; if (p.kind == 0) p.vy += 300 * dt; } parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part& p) { return p.life <= 0; }), parts.end());
        for (auto& n : nums) { n.life -= dt; n.y += n.vy * dt; n.vy *= 0.95f; } nums.erase(std::remove_if(nums.begin(), nums.end(), [](const Num& n) { return n.life <= 0; }), nums.end());
        for (auto& p : rings) p.life -= dt; rings.erase(std::remove_if(rings.begin(), rings.end(), [](const RingFx& r) { return r.life <= 0; }), rings.end());
        for (auto& p : projs) p.t += dt * speed; projs.erase(std::remove_if(projs.begin(), projs.end(), [](const Proj& p) { return p.t >= p.dur; }), projs.end());
        shake = std::max(0.f, shake - dt); flash = std::max(0.f, flash - dt); bannerT = std::max(0.f, bannerT - dt); phaseT = std::max(0.f, phaseT - dt); punch = std::max(0.f, punch - dt * 0.25f);
        // telegraph audio
        for (auto& u : b.units) if (u.alive && u.boss && telegraphing(u) && uWarnCool[u.id] <= 0) { Audio::play(SFX_WARN, 0.45f); uWarnCool[u.id] = 2.5f; }
        // camera
        float tx = 640, ty = 360, tz = 1; bool cin = cineCamera(tx, ty, tz); camRate = cin ? 9.f : 5.f;
        if (!cin && phaseT > 1.4f) { for (auto& u : b.units) if (u.boss && u.alive) { tx = 640 + (vx[u.id] - 640) * 0.5f; ty = 360 + (vy[u.id] - 90 - 360) * 0.4f; tz = 1.12f; break; } }
        float a = clampv(camRate * dt, 0.f, 1.f); cx += (tx - cx) * a; cy += (ty - cy) * a; cz += (tz - cz) * a;
        float tDim = cine.on ? (cine.stage == US_IMPACT ? 90.f : (cine.stage == US_RECOVER ? 90.f * (1 - cine.k) : 150.f)) : 0.f; dimA += (tDim - dimA) * clampv(10 * dt, 0.f, 1.f); letter += ((cine.on ? 1.f : 0.f) - letter) * clampv(8 * dt, 0.f, 1.f);
        { float ms = (float)((SDL_GetPerformanceCounter() - t0) * 1000.0 / SDL_GetPerformanceFrequency()); perfUpd = perfUpd * 0.95f + 0.05f * ms; g_perf.add(0, ms); }
    }
    void manualInput() {
        std::vector<int> ready; for (auto& u : b.units) if (u.side == 0 && u.alive && !u.summoned && u.ult) ready.push_back(u.id); if (ready.empty()) return;
        sel = clampv(sel, 0, (int)ready.size() - 1); if (input.pressed(B_L)) sel = (sel + (int)ready.size() - 1) % (int)ready.size(); if (input.pressed(B_R)) sel = (sel + 1) % (int)ready.size();
        if (input.pressed(B_X)) { int id = ready[sel]; if (!b.ultReady(id)) { for (int r : ready) if (b.ultReady(r)) { id = r; break; } } if (b.ultReady(id)) { b.triggerUlt(id); processBatch(); } else Audio::play(SFX_ERROR, 0.5f); } }
    bool telegraphing(const Unit& u) { return u.alive && u.boss && u.stun <= 0 && u.freeze <= 0 && u.silence <= 0 && ((u.active && u.tier >= 1 && u.actT < 1.0f) || u.energy >= 90); }
    // ---------------------------------------------------------------- drawing
    Pose poseOf(const Unit& u) {
        Pose p; p.t = app.time; p.flip = u.side == 1; int i = u.id;
        if (!u.alive) { p.kind = 5; p.k = 1 - clampv(u.deathT / 0.6f, 0.f, 1.f); p.alpha = clampv(u.deathT / 0.6f, 0.f, 1.f); return p; }
        if (b.over && b.heroWin && u.side == 0) { p.kind = 4; return p; }
        if (uCast[i] > 0) { p.kind = 2; float d = u.ultAnim ? CAST_DUR * 1.6f : CAST_DUR; p.k = 1 - clampv(uCast[i] / d, 0.f, 1.f); if (cine.on && cine.src == i) p.k = clampv(cine.stage * 0.2f + cine.k * 0.2f, 0.f, 1.f); }
        else if (uAtk[i] > 0) { p.kind = 1; p.k = 1 - uAtk[i] / ATK_DUR; } else if (uHit[i] > 0) { p.kind = 3; p.k = 1 - uHit[i] / 0.28f; }
        if (uFlash[i] > 0) p.tint = 0.7f * (uFlash[i] / 0.14f); return p; }
    void unitPos(const Unit& u, float& x, float& y) {
        int i = u.id; x = vx[i] + uKb[i]; y = vy[i]; float dir = u.side == 0 ? 1.f : -1.f;
        if (u.alive && uAtk[i] > 0 && uAtkMelee[i] && uAtkTgt[i] >= 0) { float k = 1 - uAtk[i] / ATK_DUR; int t = uAtkTgt[i]; float tx = vx[t] - dir * 80 * vs[t], ty = vy[t]; float f; if (k < 0.3f) f = -0.06f * sinf(k / 0.3f * 1.57f); else if (k < 0.5f) { float q = (k - 0.3f) / 0.2f; f = -0.06f + 0.91f * q * q * (3 - 2 * q); } else { float q = (k - 0.5f) / 0.5f; f = 0.85f * (1 - q * q * (3 - 2 * q)); } x += (tx - x) * f; y += (ty - y) * f * 0.6f; }
        else if (u.alive && uCast[i] > 0 && u.dashAnim && !u.ultAnim) { float k = 1 - uCast[i] / CAST_DUR; x += dir * 170 * sinf(clampv(k, 0.f, 1.f) * 3.14159f); }
        if (cine.on && cine.src == i && cine.melee) { float f = cine.stage == US_MAIN || cine.stage == US_IMPACT ? 1.f : (cine.stage == US_RECOVER ? 1 - cine.k : (cine.stage == US_ACT ? cine.k : 0.f)); float tx = cine.fo.x - dir * (cine.sp.x + 70); x += (tx - x) * f; y += (cine.fo.y - y) * f * 0.5f; } }
    void drawBody(Unit& u) {
        float x, y; unitPos(u, x, y); float s = vs[u.id] * 1.12f; Pose p = poseOf(u); if (cine.on && cine.src == u.id && cine.stage == US_MAIN && cine.melee) { p.kind = 1; p.k = fmodf(cine.t * 3.2f, 1.f); }
        if (!u.alive && u.deathT <= 0) return;
        if (u.alive) { // ground shadow tied to depth + ult-ready ring
            if (!u.summoned && u.side == 0 && u.energy >= 100) { float pr = 0.5f + 0.5f * sinf(app.time * 6); gfx.ellipse(vx[u.id], vy[u.id] + 2, 54 * vs[u.id], 15 * vs[u.id], alpha(C(255, 220, 70), (int)(90 + 80 * pr))); } }
        if (u.alive && u.boss && u.phase > 0) { float pr = 0.5f + 0.5f * sinf(app.time * 8); gfx.ring(x, y - 130 * s, (120 + 10 * pr) * s, 4, alpha(C(255, 60, 40), (int)(120 + 100 * pr))); if (rand() % 3 == 0 && parts.size() < 260) parts.push_back({x + (float)(rand() % 160 - 80) * s, y - 20, 0, -120, 0.8f, 0.8f, 4, C(255, 90, 50), 1}); }
        if (u.alive && telegraphing(u)) { float pr = 0.5f + 0.5f * sinf(app.time * 14); gfx.circle(x, y - 130 * s, 150 * s, alpha(C(255, 60, 40), (int)(40 + 50 * pr))); }
        if (u.summoned) drawSummon(u.sm, x, y, s * 1.1f, p, elemColor(u.elem)); else if (u.hd) drawHero(*u.hd, x, y, s, p, G.heroes[u.heroIdx].awaken); else if (u.ed) drawEnemy(*u.ed, x, y, s, p);
    }
    void drawBars(Unit& u) {
        if (!u.alive || u.boss) { if (!u.alive) return; }
        float x, y; unitPos(u, x, y); float s = vs[u.id]; float bw = u.boss ? 0 : (u.summoned ? 44.f : 70.f); if (u.boss) { float hb = 190 * s * 1.0f; bw = 0; (void)hb; }
        float by = y + 10 * s + 4; if (bw > 0) { float bx = x - bw / 2; ui::bar(bx, by, bw, 8, (float)(u.hp / u.maxHp), u.side == 0 ? C(90, 220, 110) : C(230, 80, 80)); if (u.shield > 0) ui::bar(bx, by - 4, bw * clampv((float)(u.shield / u.maxHp), 0.f, 1.f), 3, 1, C(120, 190, 255), C(0, 0, 0, 0));
            if (!u.summoned) ui::bar(bx, by + 10, bw, 5, (float)(u.energy / 100.0), u.energy >= 100 ? C(255, 220, 70) : C(90, 150, 255)); }
        float ix = x - 40; float iy = y - (u.boss ? 330.f : 170.f) * s * (u.summoned ? 0.45f : 1.f); auto ic = [&](Col c, const char* t) { gfx.rrect(ix, iy, 16, 15, 3, c); gfx.text(t, ix + 8, iy, 13, C(10, 10, 20), AL_CENTER); ix += 18; };
        if (u.stun > 0) ic(C(255, 240, 100), "Z"); if (u.freeze > 0) ic(C(150, 220, 255), "F"); if (u.silence > 0) ic(C(190, 150, 255), "S"); if (u.taunt > 0) ic(C(255, 170, 70), "T");
        for (auto& d : u.dots) { if (d.kind == ST_BURN) { ic(C(255, 130, 60), "B"); break; } } for (auto& d : u.dots) { if (d.kind == ST_POISON) { ic(C(130, 220, 90), "P"); break; } } if (u.markT > 0) ic(C(255, 100, 100), "M");
        if (telegraphing(u)) { float pr = 0.5f + 0.5f * sinf(app.time * 14); gfx.text("!", x, iy - 34, 46 + 6 * pr, alpha(C(255, 70, 50), 255), AL_CENTER); }
        if (!u.summoned && u.side == 0) drawElemIcon(u.elem, x - bw / 2 - 10, by + 4, 8);
    }
    void drawWorld() {
        int reg = clampv(enc.region, 0, 9); float sx = shake > 0 ? (float)(rand() % 9 - 4) * shake * 4 : 0, sy = shake > 0 ? (float)(rand() % 9 - 4) * shake * 3 : 0;
        float z = cz + punch; float lim = SCR_W / 2.f / z; float ccx = clampv(cx, lim, SCR_W - lim), ccy = clampv(cy, SCR_H / 2.f / z, SCR_H - SCR_H / 2.f / z); gfx.camera(ccx, ccy, z, sx, sy);
        drawBattlefield(app.time, reg, cine.on ? 0.6f : 0.f); gfx.camera(ccx, ccy, z, sx, sy);
        // telegraph: danger zone on the hero side
        for (auto& u : b.units) if (u.boss && telegraphing(u)) { V2 sp; V2 c = centroid(0, sp); float pr = 0.5f + 0.5f * sinf(app.time * 14); gfx.ellipse(c.x, c.y + 14, sp.x + 90, sp.y + 50, alpha(C(255, 40, 30), (int)(50 + 60 * pr))); gfx.ring(c.x, c.y + 14, sp.x + 90, 3, alpha(C(255, 90, 60), 200)); for (int i = 0; i < 6; i++) { float a = i * 1.05f + app.time * 2; gfx.line(c.x + cosf(a) * (sp.x + 40), c.y + 14 + sinf(a) * (sp.y + 20), c.x + cosf(a) * (sp.x + 90), c.y + 14 + sinf(a) * (sp.y + 50), alpha(C(255, 200, 100), 200), 3); } break; }
        for (auto& r : rings) if (r.ground) { float k = 1 - r.life / r.max, rr = r.r0 + (r.r1 - r.r0) * k; gfx.ellipse(r.x, r.y, rr, rr * 0.3f, alpha(r.c, (int)(110 * (1 - k)))); }
        std::vector<int> order; for (auto& u : b.units) order.push_back(u.id); std::sort(order.begin(), order.end(), [&](int a, int c) { return vy[a] < vy[c]; });
        for (int i : order) drawBody(b.units[i]);
        if (dimA > 1) { gfx.cameraOff(); gfx.rect(0, 0, SCR_W, SCR_H, C(5, 0, 15, (int)dimA)); gfx.camera(ccx, ccy, z, sx, sy); if (cine.on && cine.src >= 0) drawBody(b.units[cine.src]); }
        if (cine.on) { UltStage st = (UltStage)clampv(cine.stage, 0, US_COUNT - 1); drawUltStage(cine.st, st, clampv(cine.k, 0.f, 1.f), cine.cs, cine.fo, cine.sp, app.time); }
        for (int i : order) drawBars(b.units[i]);
        for (auto& p : projs) { if (p.t < 0) continue; float k = p.t / p.dur; float x = p.x0 + (p.x1 - p.x0) * k, y = p.y0 + (p.y1 - p.y0) * k - sinf(k * 3.14159f) * (p.kind ? 6.f : 22.f); float ang = atan2f(p.y1 - p.y0, p.x1 - p.x0);
            if (p.kind == 1) { gfx.line(x - cosf(ang) * 34, y - sinf(ang) * 34, x, y, C(240, 235, 220), 3); gfx.tri(x, y, x - cosf(ang) * 8 - sinf(ang) * 4, y - sinf(ang) * 8 + cosf(ang) * 4, x - cosf(ang) * 8 + sinf(ang) * 4, y - sinf(ang) * 8 - cosf(ang) * 4, p.c); }
            else { for (int j = 4; j >= 1; j--) gfx.circle(x - cosf(ang) * j * 9, y - sinf(ang) * j * 9, 8 - j, alpha(p.c, 90 - j * 15)); gfx.circle(x, y, 9, alpha(p.c, 170)); gfx.circle(x, y, 5, C(255, 255, 255, 240)); } }
        for (auto& r : rings) if (!r.ground) { float k = 1 - r.life / r.max, rr = r.r0 + (r.r1 - r.r0) * k; gfx.ring(r.x, r.y, rr, r.th * (1 - k) + 1, alpha(r.c, (int)(240 * (1 - k)))); }
        for (auto& p : parts) { float a = clampv(p.life / p.max, 0.f, 1.f); if (p.kind == 2) gfx.line(p.x, p.y, p.x - p.vx * 0.04f, p.y - p.vy * 0.04f, alpha(p.c, 255), 2 + p.size * 0.5f); else gfx.circle(p.x, p.y, p.size * (0.5f + a * 0.5f), alpha(p.c, (int)(230 * a))); }
        for (auto& n : nums) { float a = clampv(n.life * 2, 0.f, 1.f); float pop = 1 + 0.35f * clampv((n.life - 0.8f) * 8, 0.f, 1.f); gfx.text(n.s, n.x + 2, n.y + 2, n.size * pop, C(0, 0, 0, (int)(190 * a)), AL_CENTER); gfx.text(n.s, n.x, n.y, n.size * pop, alpha(n.c, (int)(255 * a)), AL_CENTER); }
        gfx.cameraOff();
    }
    void drawHud() {
        gfx.grad(0, 0, SCR_W, 54, C(6, 6, 16, 230), C(6, 6, 16, 120)); gfx.textShadow(enc.title, SCR_W / 2.f, 6, 26, ui::cGold, AL_CENTER); if (!enc.subtitle.empty()) gfx.text(enc.subtitle, SCR_W / 2.f, 33, 15, ui::cDim, AL_CENTER);
        gfx.text(strf("Power %s", fmtNum(enc.teamPower).c_str()), 24, 8, 21, enc.teamPower >= enc.recPower ? ui::cGood : ui::cBad); gfx.text(strf("Enemy %s", fmtNum(enc.enemyPower).c_str()), SCR_W - 24, 8, 21, ui::cText, AL_RIGHT);
        gfx.text(strf("%d:%02d  x%d", (int)b.time / 60, (int)b.time % 60, speed), SCR_W - 24, 30, 17, ui::cDim, AL_RIGHT);
        if (!enc.modName.empty() && enc.modName != "No Restriction") { gfx.rrect(24, 34, 300, 24, 6, C(80, 20, 20, 220)); gfx.text(enc.modName + ": " + enc.modDesc, 32, 36, 15, C(255, 190, 150)); }
        for (auto& u : b.units) if (u.boss && u.alive) { float w = 560, x = (SCR_W - w) / 2, y = 62; gfx.rrect(x - 6, y - 4, w + 12, 34, 8, C(10, 5, 15, 210)); ui::bar(x, y + 14, w, 12, (float)(u.hp / u.maxHp), u.phase > 0 ? C(255, 80, 50) : C(220, 60, 70)); gfx.text(u.name, x, y - 4, 18, C(255, 200, 190)); if (u.ed) for (size_t i = 0; i < u.ed->phases.size(); i++) gfx.circle(x + w - 12 - i * 16, y + 4, 5, (int)i < u.phase ? C(255, 80, 50) : C(90, 60, 70)); break; }
        if (letter > 0.02f) { float h = 54 * letter; gfx.rect(0, 0, SCR_W, h, C(0, 0, 0, 255)); gfx.rect(0, SCR_H - h, SCR_W, h, C(0, 0, 0, 255)); }
        if (flash > 0) gfx.rect(0, 0, SCR_W, SCR_H, alpha(flashC, (int)clampv(flash * 300, 0.f, 110.f)));
        if (bannerT > 0) { float k = clampv(bannerT * 4, 0.f, 1.f) * clampv((cine.on ? 1.f : (1.2f - bannerT) * 6), 0.f, 1.f); float h = 110 * k; gfx.rect(0, 150, SCR_W, h, alpha(shade(bannerC, 0.35f), 200)); gfx.rect(0, 150, SCR_W, 3, alpha(bannerC, 255)); gfx.rect(0, 150 + h, SCR_W, 3, alpha(bannerC, 255));
            if (k > 0.8f) { if (bannerHero >= 0) drawPortrait(DB.heroes[bannerHero], 120, 120, 150, 170, false, app.time); gfx.textShadow(banner, 330, 170, 44, C(255, 255, 255)); gfx.text(bannerSub, 332, 222, 22, bannerC); } }
        if (phaseT > 0) { gfx.rrect(SCR_W / 2.f - 280, 110, 560, 44, 10, C(60, 10, 10, 220)); gfx.text("\"" + phaseSay + "\"", SCR_W / 2.f, 118, 26, C(255, 160, 140), AL_CENTER); }
        if (manual() && !showResult) drawManualStrip();
        if (G.set.showFps) gfx.text(strf("sim+fx %.2fms draw %.2fms", perfUpd, perfDraw), 24, 60, 14, C(160, 255, 160));
        if (!showResult) { if (cine.on) ui::hints({{B_A, "Skip cinematic"}, {B_SELECT, "Cinematics"}, {B_Y, "Speed"}}); else if (manual()) ui::hints({{B_X, "Ultimate"}, {B_L, "Prev"}, {B_R, "Next"}, {B_A, "Skip battle"}, {B_Y, "Speed"}, {B_SELECT, "Cinematics"}, {B_B, "Retreat"}}); else ui::hints({{B_A, "Skip"}, {B_Y, "Speed"}, {B_SELECT, "Cinematics"}, {B_B, "Retreat"}}); }
    }
    void drawManualStrip() {
        std::vector<int> ids; for (auto& u : b.units) if (u.side == 0 && u.alive && !u.summoned && u.ult) ids.push_back(u.id); float w = 74, x0 = (SCR_W - ids.size() * (w + 6)) / 2, y = SCR_H - 112; sel = clampv(sel, 0, std::max(0, (int)ids.size() - 1));
        for (size_t i = 0; i < ids.size(); i++) { Unit& u = b.units[ids[i]]; float x = x0 + i * (w + 6); bool rdy = b.ultReady(u.id), s = (int)i == sel; float pr = 0.5f + 0.5f * sinf(app.time * 8);
            gfx.rrect(x, y, w, 62, 8, C(10, 10, 24, 220)); if (rdy) gfx.rrect(x - 2, y - 2, w + 4, 66, 9, alpha(C(255, 220, 70), (int)(70 + 120 * pr))); if (s) gfx.rrectLine(x, y, w, 62, 8, ui::cGold, 3);
            if (u.hd) drawPortrait(*u.hd, x + 4, y + 3, w - 8, 40, !rdy, app.time); ui::bar(x + 4, y + 47, w - 8, 8, (float)(u.energy / 100.0), rdy ? C(255, 220, 70) : C(90, 150, 255)); if (rdy) gfx.text("X", x + w - 12, y + 1, 14, C(255, 230, 120), AL_CENTER); } }
    void draw() override {
        double t0 = SDL_GetPerformanceCounter(); drawWorld(); drawHud(); if (showResult) drawResult(); { float ms = (float)((SDL_GetPerformanceCounter() - t0) * 1000.0 / SDL_GetPerformanceFrequency()); perfDraw = perfDraw * 0.95f + 0.05f * ms; g_perf.add(1, ms); } }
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
