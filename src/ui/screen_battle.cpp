// Turn-based battle screen: turn-order bar, ability/target selection, cinematic ultimates, event-driven 2.5D animation.
// The simulation (game/combat_*.cpp) resolves one unit turn at a time; this file only plays back the recorded events
// (all timing is presentation-only, so outcomes are identical with animations on, skipped, or in auto-battle).
#include "ui.h"
#include "vfx.h"
#include "battlefield.h"
namespace {
struct Part { float x, y, vx, vy, life, max, size; Col c; int kind; };
struct Num { float x, y, vy, life; std::string s; Col c; float size; };
struct Proj { float x0, y0, x1, y1, t, dur; Col c; int kind; };
struct RingFx { float x, y, r0, r1, life, max, th; Col c; bool ground; };
struct ArtFx { float x, y, t, life; Col c; };   // artifact trigger: a relic gem rises from the wearer in its rarity colour
struct Dly { float t; Ev e; };
struct Sched { float t; Ev e; };
struct Cine { bool on = false; int stage = 0; float k = 0, t = 0; int src = -1; UltStyle st; std::vector<Ev> held; bool released = false; V2 cs{0, 0}, fo{0, 0}, sp{80, 40}; std::string name; bool melee = false, support = false; float dur[US_COUNT]; };
const float ATK_DUR = 0.34f, CAST_DUR = 0.55f;
enum Mode { M_WATCH, M_ABIL, M_TARGET, M_INSPECT };
const char* EFF_CODE[EF_COUNT] = {"A+","D+","S+","C+","K+","X+","Rg","Hl","Im","Ct","Rf","Ni","Ta","Gd","Po","Bu","Bl","Fr","St","Sl","Fe","Si","A-","D-","S-","X-","H-","Nb","Nh","Vu","!!"};

struct BattleScreen : Screen {
    int tipTopic() const override { return 1; }
    Encounter enc; std::function<void(const Outcome&)> doneCb; Battle b; float endT = 0, shake = 0, flash = 0, stopT = 0; Col flashC = C(255, 255, 255);
    bool finished = false, showResult = false, chain = false, bossFight = false, autoMode = false, animSkip = false; Outcome out; int speed = 1; std::vector<std::string> tips;
    std::vector<Part> parts; std::vector<ArtFx> artfx; std::vector<Num> nums; std::vector<Proj> projs; std::vector<RingFx> rings; std::vector<Dly> dly; std::vector<Sched> sched; float sceneT = 0, sceneEnd = 0; bool sceneActive = false;
    std::vector<float> vx, vy, vs, uFlash, uHit, uKb, uAtk, uCast, uWarnCool, uDeath, dispHp; std::vector<char> vAlive; bool skipping = false, sawWarn = false; Mode inspectBack = M_ABIL; std::vector<int> uAtkTgt, actKind; std::vector<char> uAtkMelee, uDash;
    std::string banner, bannerSub, phaseSay; float bannerT = 0, phaseT = 0; Col bannerC = C(255, 255, 255); int bannerHero = -1;
    // camera
    float cx = SCR_W / 2.f, cy = SCR_H / 2.f, cz = 1, punch = 0; float tcx = SCR_W / 2.f, tcy = SCR_H / 2.f, tcz = 1, camRate = 6;
    Cine cine; float dimA = 0, letter = 0; float perfUpd = 0, perfDraw = 0;
    // turn-based control state
    Mode mode = M_WATCH; int cmdSel = 1, tgtSel = -1, inspectId = -1, curActor = -1, lastTgt = -1; std::vector<int> tgtList; std::vector<Battle::Preview> prev; float modeT = 0;

    int cineMode() const { return clampv(G.set.skipFx, 0, 2); }            // 0 full, 1 short, 2 off
    void enter() override {
        b.record = true; b.init(enc.setup); speed = clampv(G.set.speed, 1, 3); autoMode = !G.set.manualBattle; animSkip = G.set.animSkip != 0; b.autoHeroes = autoMode; if (g_devUlt) { cmdSel = 3; for (auto& u : b.units) if (u.side == 0) u.energy = 100; }
        bossFight = enc.kind == EK_HUNT; for (auto& u : enc.setup.units) if (u.boss) bossFight = true;
        Audio::music(bossFight ? MUS_BOSS : MUS_BATTLE); layout(); ensureSize();
        for (auto& u : b.units) { dispHp[u.id] = (float)u.hp; vAlive[u.id] = u.summoned ? 0 : 1; }
        banner = enc.title; bannerSub = enc.subtitle; bannerT = 1.4f; bannerC = ui::cGold; bannerHero = -1;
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
                    vx[v[i]] = side == 0 ? x + stag : SCR_W - x - stag; vy[v[i]] = y; vs[v[i]] = (0.95f + (y - 380) / 600.f) * sc; } };
            place(fr, 500, 395, 500, 1.0f); place(bk, 290, 390, 510, 0.9f); place(sm, 610, 410, 490, 0.9f);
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
    // ---------------------------------------------------------------- event handling (visual consequence of one engine event)
    static Col effCol(int k) { if (effIsBuff(k)) return C(120, 235, 150); switch (k) { case EF_POISON: return C(130, 220, 90); case EF_BURN: return C(255, 130, 60); case EF_BLEED: return C(220, 60, 80); case EF_FREEZE: return C(150, 220, 255); case EF_STUN: return C(255, 240, 100); case EF_SLEEP: return C(170, 150, 255); case EF_FEAR: return C(200, 120, 220); case EF_SILENCE: return C(190, 150, 255); case EF_CHARGE: return C(255, 80, 60); default: return C(255, 120, 130); } }
    void handle(const Ev& e) {
        float x = 0, y = 0; size_t n = b.units.size();
        switch (e.t) {
        case EV_TURN: curActor = e.src; break;
        case EV_ACT: { if (e.src < 0 || e.src >= (int)n) break; Unit& s = b.units[e.src]; actKind[e.src] = e.crit ? 2 : (e.aux == 0 ? 0 : 1); uWarnCool[e.src] = 0; pos(e.src, x, y); Col c = ecol(s);
            if (e.aux == CMD_DEFEND) { uCast[e.src] = CAST_DUR * 0.8f; ring(vx[e.src], vy[e.src] + 4, 10, 64, 0.5f, C(150, 190, 255), 4, true); num(x, y - 44, "Defend", C(150, 200, 255), 20); Audio::play(SFX_SHIELD, 0.4f); break; }
            const Ability* a = (e.aux >= 0 && e.aux < (int)s.abil.size()) ? s.abil[e.aux] : nullptr; std::string an = a ? a->anim : "slash"; bool single = a && a->tm == TM_ENEMY && e.dst >= 0 && e.dst < (int)n;
            bool meleeAnim = an == "slash" || an == "stab" || an == "heavy", rangedAnim = an == "shoot" || an == "bolt";
            if (single && s.melee && meleeAnim && e.aux >= 0) { uAtk[e.src] = ATK_DUR; uAtkTgt[e.src] = e.dst; uAtkMelee[e.src] = 1; weaponSfx(s); }
            else if (single && rangedAnim) { uAtk[e.src] = ATK_DUR; uAtkTgt[e.src] = e.dst; uAtkMelee[e.src] = 0; weaponSfx(s); float x1, y1; pos(e.dst, x1, y1); std::string w = s.hd ? s.hd->weapon : "bolt"; int kind = (w == "bow" || w == "crossbow" || w == "firearm" || an == "shoot") ? 1 : 0;
                projs.push_back({x + (s.side == 0 ? 36 : -36), y + 14, x1, y1, -0.08f, 0.2f, c, kind}); }
            else { uCast[e.src] = e.crit ? CAST_DUR * 1.6f : CAST_DUR; if (s.melee && meleeAnim) uDash[e.src] = 1; burst(x, y + 20, c, 12, 150, 4); ring(vx[e.src], vy[e.src] + 4, 10, 60, 0.45f, c, 3, true); Audio::play(s.cls == 5 || s.cls == 6 ? SFX_BUFF : SFX_CAST, 0.45f); }
            if (e.aux > 0 && !e.crit) num(x, y - 50, e.text, c, 19); if (s.boss) { Audio::play(SFX_ROAR, 0.4f); shake = std::max(shake, 0.1f); }
            if (e.crit && !cine.released) { burst(x, y, c, 30, 260, 6); ring(x, y, 20, 220, 0.5f, c, 8); flash = std::max(flash, 0.3f); flashC = c; shake = std::max(shake, 0.3f); banner = e.text; bannerSub = s.name; bannerT = 1.2f; bannerC = c; bannerHero = s.hd ? s.hd->idx : -1; Audio::play(SFX_ULTHIT, 0.5f); }
            break; }
        case EV_HIT: { if (e.dst < 0 || e.dst >= (int)n) break; pos(e.dst, x, y); Unit& d = b.units[e.dst]; if (e.hp >= 0) dispHp[e.dst] = e.hp;
            if (e.aux == 1 || e.aux == 2) { num(x, y, fmtNum(e.val), e.aux == 1 ? C(255, 150, 80) : C(220, 140, 255), 20); uFlash[e.dst] = 0.1f; break; }
            int ak = e.src >= 0 && e.src < (int)n ? actKind[e.src] : 0; bool skill = ak >= 1;
            Col nc = e.crit ? C(255, 220, 60) : (d.side == 0 ? C(255, 110, 110) : C(255, 255, 255)); if (e.aux == 3) nc = lerpC(nc, C(255, 160, 60), 0.4f); if (e.aux == 4) nc = lerpC(nc, C(150, 160, 190), 0.5f);
            num(x, y - 10, fmtNum(e.val) + (e.crit ? "!" : ""), nc, e.crit ? 36 : (skill ? 30 : 25)); if (e.aux == 3) num(x + 30, y - 40, "Weak", C(255, 190, 80), 16); if (e.aux == 4) num(x + 30, y - 40, "Resist", C(150, 170, 200), 16);
            uFlash[e.dst] = 0.14f; uHit[e.dst] = 0.28f; uKb[e.dst] = (d.side == 0 ? -1.f : 1.f) * (e.crit ? 16.f : 8.f);
            if (e.src >= 0 && e.src < (int)n) { const Unit& s = b.units[e.src]; if (skill) skillImpact(s, x, y, ak == 2); else { Col c = ecol(s); float dir = s.side == 0 ? 1.f : -1.f;
                    for (int i = 0; i < (e.crit ? 5 : 3); i++) { float a = (float)(rand() % 100 - 50) / 100.f; parts.push_back({x, y, dir * cosf(a) * 380, sinf(a) * 380, 0.16f, 0.16f, 3, C(255, 255, 255), 2}); }
                    burst(x, y, e.crit ? C(255, 220, 90) : c, e.crit ? 11 : 5, e.crit ? 220 : 140, e.crit ? 5 : 3); } }
            if (e.crit) { ring(x, y, 6, 70, 0.3f, C(255, 230, 120), 6); flash = std::max(flash, 0.08f); flashC = C(255, 240, 180); shake = std::max(shake, 0.14f); camKick(0.025f); hitStop(0.07f); } else hitStop(skill ? 0.03f : 0.025f);
            Audio::play(e.crit ? SFX_CRIT : SFX_HIT, e.crit ? 0.6f : 0.32f); break; }
        case EV_HEAL: { if (e.dst < 0 || e.dst >= (int)n) break; pos(e.dst, x, y); if (e.hp >= 0) dispHp[e.dst] = e.hp; num(x, y, "+" + fmtNum(e.val), C(110, 240, 130), 24); ring(vx[e.dst], vy[e.dst] + 4, 8, 55, 0.5f, C(120, 255, 150), 3, true);
            for (int i = 0; i < 5 && parts.size() < 260; i++) parts.push_back({x + (float)(rand() % 50 - 25), y + 50, 0, -60, 0.9f, 0.9f, 4, C(150, 255, 170), 1}); Audio::play(SFX_HEAL, 0.3f); break; }
        case EV_SHIELD: if (e.dst < 0) break; pos(e.dst, x, y); num(x, y, "Shield", C(120, 190, 255), 20); ring(x, y + 40, 20, 62, 0.5f, C(130, 200, 255), 4); Audio::play(SFX_SHIELD, 0.3f); break;
        case EV_MISS: if (e.dst < 0) break; pos(e.dst, x, y); num(x, y, "Miss", C(200, 200, 220), 20); uKb[e.dst] = (b.units[e.dst].side == 0 ? 1.f : -1.f) * 18.f; break;
        case EV_TEXT: if (e.aux == 6 && e.dst >= 0 && e.dst < (int)n) { pos(e.dst, x, y); Col rc = ui::rar(clampv((int)e.val, 0, 6)); if (artfx.size() < 8) artfx.push_back({vx[e.dst], vy[e.dst] - 40, 0.f, 1.05f, rc});
            ring(vx[e.dst], vy[e.dst] + 4, 10, 80, 0.55f, rc, 5, true); ring(x, y + 20, 6, 52, 0.45f, C(255, 240, 190), 3); burst(x, y + 20, rc, 12, 150, 3, 1); burst(x, y + 30, C(255, 245, 200), 6, 90, 2, 1);
            num(x, y - 96, e.text, lerpC(rc, C(255, 255, 255), 0.35f), 17); Audio::play(SFX_COIN, 0.25f); break; }
        if (e.dst < 0 || e.aux == 4) { if (e.dst >= 0 && e.aux == 4) { pos(e.dst, x, y); num(x, y - 70, e.text, C(200, 170, 255), 15); } break; } pos(e.dst, x, y); num(x, y - 20, e.text, C(255, 240, 150), 22); break;
        case EV_EFFECT: { if (e.dst < 0 || e.dst >= (int)n) break; pos(e.dst, x, y); int k = clampv(e.aux, 0, EF_COUNT - 1); Col c = effCol(k); num(x, y - 30, (effIsBuff(k) ? "+" : "") + std::string(EFF_LABEL[k]), c, 17);
            if (effIsBuff(k)) ring(vx[e.dst], vy[e.dst] + 4, 10, 40, 0.4f, c, 2, true); else burst(x, y, c, 6, 90, 3); if (effIsCC(k)) Audio::play(SFX_BLUNT, 0.3f); break; }
        case EV_RESIST: { if (e.dst < 0 || e.dst >= (int)n) break; pos(e.dst, x, y); num(x, y - 30, e.text.empty() ? "Resisted" : e.text, C(190, 195, 215), 17); break; }
        case EV_TM: { if (e.dst < 0 || e.dst >= (int)n) break; pos(e.dst, x, y); num(x, y - 24, strf("%s%.0f%% turn meter", e.val >= 0 ? "+" : "", e.val * 100), e.val >= 0 ? C(130, 200, 255) : C(255, 140, 120), 16); break; }
        case EV_DEATH: { if (e.dst < 0 || e.dst >= (int)n) break; dispHp[e.dst] = 0; pos(e.dst, x, y); Unit& d = b.units[e.dst]; burst(x, y + 30, d.side == 0 ? C(200, 200, 230) : ecol(d), d.boss ? 60 : 18, d.boss ? 380 : 200, d.boss ? 7 : 5); ring(vx[e.dst], vy[e.dst], 10, d.boss ? 260 : 90, 0.5f, C(255, 255, 255), 5, true);
            Audio::play(d.boss ? SFX_BOOM : SFX_DEATH, d.boss ? 0.9f : 0.4f); hitStop(d.boss ? 0.4f : 0.06f); uDeath[e.dst] = 0.6f; if (d.boss) { flash = 0.5f; flashC = C(255, 255, 255); shake = 0.5f; camKick(0.08f); } break; }
        case EV_REVIVE: if (e.dst >= 0 && e.dst < (int)n) { dispHp[e.dst] = e.hp; pos(e.dst, x, y); burst(x, y + 30, C(255, 240, 160), 20, 140, 4); ring(vx[e.dst], vy[e.dst], 8, 70, 0.6f, C(255, 240, 160), 4, true); num(x, y - 30, "Revived!", C(255, 240, 160), 22); Audio::play(SFX_HEAL, 0.5f); } break;
        case EV_SUMMON: if (e.dst >= 0 && e.dst < (int)n) { dispHp[e.dst] = (float)b.units[e.dst].hp; pos(e.dst, x, y); burst(x, y + 30, C(190, 140, 255), 14, 120, 4); ring(vx[e.dst], vy[e.dst], 8, 50, 0.5f, C(190, 140, 255), 3, true); } break;
        case EV_WARN: { if (e.src < 0) break; sawWarn = true; pos(e.src, x, y); uWarnCool[e.src] = 99; phaseSay = e.text + " is charging!"; phaseT = 1.6f; Audio::play(SFX_WARN, 0.6f); shake = std::max(shake, 0.1f); ring(x, y + 60, 20, 200, 0.7f, C(255, 80, 60), 8); break; }
        case EV_PHASE: { phaseSay = e.text; phaseT = 2.4f; shake = 0.4f; flash = 0.3f; flashC = C(255, 90, 60); hitStop(0.3f); camKick(0.1f); Audio::play(SFX_ROAR, 0.7f);
            if (e.src >= 0) { pos(e.src, x, y); ring(x, y + 60, 20, 340, 0.8f, C(255, 80, 60), 10); burst(x, y + 40, C(255, 100, 60), 30, 300, 6); } break; }
        default: break; }
    }
    // ---------------------------------------------------------------- scene scheduling: one engine turn -> a timeline of presentation events
    float gapAfter(const Ev& e, const Ev* nx) {
        switch (e.t) { case EV_TURN: return 0.12f; case EV_ACT: return e.crit ? 0.f : (b.units[e.src].melee && e.aux > 0 ? 0.32f : 0.26f);
            case EV_HIT: if (e.aux == 1) return 0.22f; if (nx && nx->t == EV_HIT && nx->dst == e.dst) return 0.14f; return 0.09f;
            case EV_TEXT: return e.aux == 6 ? 0.36f : 0.1f; case EV_HEAL: case EV_SHIELD: case EV_MISS: case EV_RESIST: return 0.1f; case EV_EFFECT: case EV_TM: return 0.05f; case EV_DEATH: return 0.3f; case EV_PHASE: return 0.9f; case EV_WARN: return 0.8f; case EV_REVIVE: case EV_SUMMON: return 0.3f; default: return 0.f; } }
    void loadScene() {
        std::vector<Ev> evs; evs.swap(b.events); ensureSize(); sched.clear(); sceneT = 0; float t = 0;
        for (size_t i = 0; i < evs.size(); i++) { Ev& e = evs[i]; const Ev* nx = i + 1 < evs.size() ? &evs[i + 1] : nullptr; sched.push_back({animSkip ? 0.f : t, e}); if (!animSkip) t += gapAfter(e, nx); }
        sceneEnd = animSkip ? 0.f : t + 0.28f; sceneActive = !sched.empty(); }
    void releaseHeld() { if (cine.released) return; cine.released = true; Audio::play(SFX_ULTHIT, 0.8f); flash = 0.45f; flashC = C(255, 255, 255); shake = 0.5f; camKick(0.06f); hitStop(0.14f);
        float t = 0; for (size_t i = 0; i < cine.held.size(); i++) { const Ev& e = cine.held[i]; const Ev* nx = i + 1 < cine.held.size() ? &cine.held[i + 1] : nullptr; dly.push_back({t, e}); t += gapAfter(e, nx) * 0.8f; } cine.held.clear(); }
    void playScene(float sdt) {
        sceneT += sdt;
        while (!sched.empty() && sched[0].t <= sceneT && !cine.on) { Ev e = sched[0].e; sched.erase(sched.begin());
            if (e.t == EV_ACT && e.crit && cineMode() != 2 && !animSkip && e.src >= 0 && !showResult) { std::vector<Ev> rest; for (auto& s : sched) rest.push_back(s.e); sched.clear(); startCine(e, rest); break; }
            handle(e); }
        if (sched.empty() && !cine.on && dly.empty() && sceneT >= sceneEnd && stopT <= 0) sceneActive = false;
        if (sched.empty() && !cine.on && sceneT > sceneEnd + 4) { for (auto& d : dly) handle(d.e); dly.clear(); sceneActive = false; }
    }
    // ---------------------------------------------------------------- cinematic ultimates
    void startCine(const Ev& e, std::vector<Ev> held) {
        Unit& s = b.units[e.src]; cine = Cine(); cine.on = true; cine.src = e.src; cine.held = std::move(held); cine.name = e.text; cine.melee = s.cls == 0 || s.cls == 2; cine.support = s.cls == 5 || s.cls == 6;
        int fac = 0; if (s.hd) { auto it = DB.facIdx.find(s.hd->faction); if (it != DB.facIdx.end()) fac = it->second; }
        cine.st = makeUltStyle(s.cls, s.elem, fac, s.hd ? (uint32_t)s.hd->idx + 1 : (uint32_t)(s.ed ? s.ed->idx * 31 + 7 : 3)); V2 sp; cine.fo = centroid(cine.support ? s.side : 1 - s.side, sp); cine.sp = sp; cine.cs = {vx[s.id], vy[s.id]};
        float sc = cineMode() == 1 ? 0.5f : 1.f; sc /= (1.f + 0.55f * (speed - 1)); float base[US_COUNT] = {0.5f, 0.38f, 0.2f, 0.8f, 0.4f, 0.42f}; for (int i = 0; i < US_COUNT; i++) cine.dur[i] = base[i] * sc;
        if (cineMode() == 1) { cine.dur[US_BUILD] *= 0.6f; cine.dur[US_PREP] *= 0.6f; }
        bannerT = 0; banner = e.text; bannerSub = s.name; bannerC = ecol(s); bannerHero = s.hd ? s.hd->idx : -1; Audio::play(SFX_CHARGE, 0.55f); uCast[s.id] = 3.f; actKind[s.id] = 2; }
    void updateCine(float dt) {
        if (input.pressed(B_A) && cine.stage < US_IMPACT) { cine.stage = US_IMPACT; cine.k = 0; releaseHeld(); }
        cine.t += dt; cine.k += dt / std::max(0.01f, cine.dur[cine.stage]);
        if (cine.stage == US_PREP && cine.k < 0.05f) bannerT = std::max(bannerT, cine.dur[US_PREP] + cine.dur[US_ACT] + 0.2f);
        if (cine.k >= 1) { cine.k = 0; cine.stage++; if (cine.stage == US_ACT) { Audio::play(SFX_CAST, 0.6f); flash = std::max(flash, 0.2f); flashC = cine.st.c2; }
            if (cine.stage == US_IMPACT) releaseHeld(); if (cine.stage >= US_COUNT) { uCast[cine.src] = 0.35f; cine.on = false; cine.released = false; return; } }
    }
    bool cineCamera(float& tx, float& ty, float& tz) {
        if (!cine.on) return false; V2 cp{cine.cs.x, cine.cs.y - 90}; V2 fp{cine.fo.x, cine.fo.y - 60}; float k = cine.k;
        switch (cine.stage) { case US_BUILD: tx = 640 + (cp.x - 640) * 0.6f * k; ty = 360 + (cp.y - 360) * 0.6f * k; tz = 1 + 0.2f * k; break; case US_PREP: tx = 640 + (cp.x - 640) * 0.6f; ty = 360 + (cp.y - 360) * 0.6f; tz = 1.2f + 0.05f * k; break;
            case US_ACT: tx = cp.x; ty = cp.y; tz = 1.25f + 0.08f * k; break; case US_MAIN: tx = cp.x + (fp.x - cp.x) * (k * k * (3 - 2 * k)); ty = cp.y + (fp.y - cp.y) * (k * k * (3 - 2 * k)); tz = 1.33f - 0.2f * k; break;
            case US_IMPACT: tx = fp.x; ty = fp.y; tz = 1.13f + 0.1f * sinf(k * 3.14159f); break; default: tx = fp.x + (640 - fp.x) * k; ty = fp.y + (360 - fp.y) * k; tz = 1.13f - 0.13f * k; break; }
        return true; }
    // ---------------------------------------------------------------- housekeeping
    void ensureSize() {
        size_t n = b.units.size(); if (vx.size() == n && dispHp.size() == n) return; size_t old = dispHp.size(); layout();
        for (auto* v : {&uFlash, &uHit, &uKb, &uAtk, &uCast, &uWarnCool, &uDeath}) v->resize(n, 0.f); dispHp.resize(n, 0.f); uAtkTgt.resize(n, -1); actKind.resize(n, 0); uAtkMelee.resize(n, 1); uDash.resize(n, 0); vAlive.resize(n, 0);
        for (size_t i = old; i < n; i++) { dispHp[i] = (float)b.units[i].hp; vAlive[i] = b.units[i].summoned ? 0 : 1; } }
    bool shown(const Unit& u) const { return vAlive[u.id] || uDeath[u.id] > 0; }
    bool telegraphing(const Unit& u) const { return u.alive && u.charging >= 0; }
    void tickUnits(float sdt) {
        for (size_t i = 0; i < b.units.size(); i++) { for (auto* v : {&uFlash, &uHit, &uAtk, &uCast, &uWarnCool, &uDeath}) (*v)[i] = std::max(0.f, (*v)[i] - sdt); uKb[i] *= std::max(0.f, 1 - 14 * sdt);
            if (uAtk[i] <= 0) uAtkTgt[i] = -1; if (uCast[i] <= 0) uDash[i] = 0;
            float tgt = vAlive[i] ? (float)b.units[i].hp : 0.f; if (dispHp[i] > tgt) dispHp[i] = std::max(tgt, dispHp[i] - (float)b.units[i].maxHp * 1.6f * sdt); else dispHp[i] = tgt; }   // bars drain smoothly; events set exact values
        for (auto& d : dly) d.t -= sdt; for (size_t i = 0; i < dly.size();) { if (dly[i].t <= 0) { Ev e = dly[i].e; dly.erase(dly.begin() + i); handle(e); } else i++; } }
    void flushScene() { for (auto& s : sched) { if (s.e.t == EV_ACT && s.e.crit) { actKind[s.e.src] = 2; continue; } handle(s.e); } sched.clear(); for (auto& d : dly) handle(d.e); dly.clear(); sceneActive = false; stopT = 0; uCast.assign(uCast.size(), 0.f); uAtk.assign(uAtk.size(), 0.f); }
    void finish() {
        if (finished) return; finished = true; out = E::finish(enc, b); if (!b.heroWin) buildTips();
        Audio::play(b.heroWin ? SFX_WIN : SFX_LOSE); showResult = true; R::checkAchievements(); app.save(); }
    void buildTips() {   // useful feedback after a defeat: why it went wrong and what to change
        tips.clear(); int heroes = 0, healers = 0, disadv = 0; double minSpd = 1e9, maxEnemySpd = 0; std::string disEl;
        for (auto& u : b.units) { if (u.summoned) continue; if (u.side == 0) { heroes++; if (u.cls == 5 || u.cls == 6) healers++; minSpd = std::min(minSpd, u.spd); } else maxEnemySpd = std::max(maxEnemySpd, u.spd); }
        for (auto& u : b.units) if (u.side == 0 && !u.summoned) for (auto& e : b.units) if (e.side == 1 && !e.summoned && b.elemRel(e.elem, u.elem) > 0) { disadv++; disEl = ELEM_NAMES[e.elem]; break; }
        if (b.timedOut) tips.push_back("Round limit reached - bring more damage, or use Skill/Ultimate sooner.");
        if (enc.teamPower < enc.recPower) tips.push_back(strf("Team power %s is below the recommended %s - level, ascend or equip.", fmtNum(enc.teamPower).c_str(), fmtNum(enc.recPower).c_str()));
        if (sawWarn) tips.push_back("The boss charged a heavy attack - Stun, Freeze or Sleep it, use shields, or Defend.");
        if (healers == 0 && heroes >= 3) tips.push_back("No healer or support in the team - a healer/shielder keeps squishy heroes alive.");
        if (disadv >= 2) tips.push_back(strf("%d of your heroes are weak to %s enemies - swap in elements that counter them.", disadv, disEl.c_str()));
        if (maxEnemySpd > minSpd * 1.25) tips.push_back("Enemies outspeed part of your team - speed buffs, turn-meter pushes and stuns help.");
        if (tips.empty()) tips.push_back("Close fight - focus the dangerous enemy first, and cleanse debuffs/stuns on your carry.");
        if (tips.size() > 3) tips.resize(3); }
    // ---------------------------------------------------------------- turn control
    const Unit* actorUnit() const { return b.actor >= 0 && b.actor < (int)b.units.size() ? &b.units[b.actor] : nullptr; }
    int curCmd() const { return cmdSel < 4 ? cmdSel : CMD_DEFEND; }
    void enterAbil() {
        const Unit* u = actorUnit(); if (!u) return; mode = M_ABIL; curActor = u->id; modeT = 0; int nAb = std::min<int>(4, (int)u->abil.size());
        if (cmdSel >= nAb && cmdSel != 4) cmdSel = 1; if (!b.ready(u->id, curCmd())) { for (int i = nAb - 1; i >= 0; i--) if (b.ready(u->id, i)) { cmdSel = i; break; } } }
    void beginTarget() {
        const Unit* u = actorUnit(); if (!u) return; int cmd = curCmd(); tgtList.clear(); tgtSel = -1;
        if (cmd != CMD_DEFEND) { tgtList = b.targetsFor(u->id, cmd); std::sort(tgtList.begin(), tgtList.end(), [&](int a, int c) { return vx[a] != vx[c] ? vx[a] < vx[c] : vy[a] < vy[c]; });
            if (!tgtList.empty()) { tgtSel = tgtList[0]; if (std::find(tgtList.begin(), tgtList.end(), lastTgt) != tgtList.end() && b.units[lastTgt].side == b.units[tgtSel].side) tgtSel = lastTgt;
                else if (u->abil[cmd]->tm == TM_ALLY) { double best = 2; for (int id : tgtList) { double f = b.units[id].hp / b.units[id].maxHp; if (f < best) { best = f; tgtSel = id; } } } } }
        refreshPreview(); mode = M_TARGET; modeT = 0; }
    void refreshPreview() { const Unit* u = actorUnit(); prev.clear(); if (!u) return; int cmd = curCmd(); if (cmd == CMD_DEFEND) return; prev = b.preview(u->id, cmd, tgtList.empty() ? -1 : tgtSel); }
    void confirm() {
        int cmd = curCmd(); int t = tgtList.empty() ? -1 : tgtSel; if (cmd != CMD_DEFEND && !tgtList.empty() && t < 0) return;
        if (b.choose(cmd, t)) { if (t >= 0) lastTgt = t; mode = M_WATCH; Audio::play(SFX_OK, 0.5f); } else Audio::play(SFX_ERROR, 0.5f); }
    void setAuto(bool a) { autoMode = a; b.autoHeroes = a; G.set.manualBattle = a ? 0 : 1; ui::toast(a ? "Auto-battle ON" : "Manual battle", ui::cGold); Audio::play(SFX_OK, 0.6f); if (a && b.pending) { mode = M_WATCH; } }
    void controlInput() {
        const Unit* u = actorUnit(); if (!u || !b.pending) { mode = M_WATCH; return; } modeT += 0.016f;
        if (mode == M_INSPECT) { std::vector<int> ids; for (auto& x : b.units) if (shown(x) && vAlive[x.id]) ids.push_back(x.id); if (ids.empty()) { mode = M_ABIL; return; }
            int k = (int)(std::find(ids.begin(), ids.end(), inspectId) - ids.begin()); if (k >= (int)ids.size()) k = 0;
            if (input.pressed(B_LEFT) || input.pressed(B_L) || input.pressed(B_UP)) { k = (k + (int)ids.size() - 1) % (int)ids.size(); Audio::play(SFX_MOVE, 0.4f); } if (input.pressed(B_RIGHT) || input.pressed(B_R) || input.pressed(B_DOWN)) { k = (k + 1) % (int)ids.size(); Audio::play(SFX_MOVE, 0.4f); }
            inspectId = ids[k]; if (input.pressed(B_B) || input.pressed(B_X) || input.pressed(B_A)) { mode = inspectBack; Audio::play(SFX_BACK, 0.5f); } return; }
        if (input.pressed(B_X)) { inspectBack = mode; inspectId = mode == M_TARGET && tgtSel >= 0 ? tgtSel : u->id; mode = M_INSPECT; Audio::play(SFX_OK, 0.5f); return; }
        if (mode == M_ABIL) { int nAb = std::min<int>(4, (int)u->abil.size());
            int pos = cmdSel == 4 ? nAb : cmdSel, cnt = nAb + 1; bool mv = false;
            if (input.pressed(B_RIGHT) || input.pressed(B_DOWN)) { pos = (pos + 1) % cnt; mv = true; } if (input.pressed(B_LEFT) || input.pressed(B_UP)) { pos = (pos + cnt - 1) % cnt; mv = true; }
            if (mv) { cmdSel = pos == nAb ? 4 : pos; Audio::play(SFX_MOVE, 0.4f); }
            if (input.pressed(B_A)) { std::string why; int cmd = curCmd(); if (cmd != CMD_DEFEND && !b.ready(u->id, cmd, &why)) { ui::toast(why.empty() ? "Not available" : why, ui::cBad); Audio::play(SFX_ERROR, 0.5f); } else if (cmd == CMD_DEFEND) { tgtList.clear(); tgtSel = -1; confirm(); } else beginTarget(); }
            if (input.pressed(B_B)) retreat(); }
        else if (mode == M_TARGET) {
            if (!tgtList.empty()) { int k = (int)(std::find(tgtList.begin(), tgtList.end(), tgtSel) - tgtList.begin()); int n = (int)tgtList.size(); bool ch = false;
                if (input.pressed(B_LEFT) || input.pressed(B_UP)) { k = (k + n - 1) % n; ch = true; } if (input.pressed(B_RIGHT) || input.pressed(B_DOWN)) { k = (k + 1) % n; ch = true; }
                if (ch) { tgtSel = tgtList[k]; refreshPreview(); Audio::play(SFX_MOVE, 0.4f); } }
            if (input.pressed(B_A)) confirm(); if (input.pressed(B_B)) { mode = M_ABIL; Audio::play(SFX_BACK, 0.5f); } }
    }
    void retreat() { app.push(makeConfirm("Retreat?", "Leave the battle? You will forfeit this attempt.", [this]() { b.over = true; b.heroWin = false; finished = true; out = Outcome(); out.lines.push_back("You retreated."); showResult = true; })); }
    // ---------------------------------------------------------------- update
    void update(float dt) override {
        double t0 = SDL_GetPerformanceCounter(); ensureSize();
        if (showResult) { if (input.pressed(B_A) || input.pressed(B_B)) { Audio::play(SFX_OK); done = true; if (doneCb) doneCb(out); } return; }
        if (input.pressed(B_Y)) { speed = speed % 3 + 1; G.set.speed = speed; ui::toast(strf("Battle speed x%d", speed), ui::cGold); Audio::play(SFX_OK, 0.6f); }
        if (input.pressed(B_SELECT)) { G.set.skipFx = (cineMode() + 1) % 3; const char* nm[] = {"Cinematic ultimates: Full", "Cinematic ultimates: Short", "Cinematic ultimates: Off"}; ui::toast(nm[cineMode()], ui::cGold); }
        if (input.pressed(B_START) && !b.over && mode != M_INSPECT) setAuto(!autoMode);
        if (input.pressed(B_R) && mode != M_INSPECT && !b.over && !cine.on) { animSkip = !animSkip; G.set.animSkip = animSkip; ui::toast(animSkip ? "Animations: skipped" : "Animations: on", ui::cGold); if (animSkip && sceneActive) flushScene(); }
        if (input.pressed(B_L) && mode != M_INSPECT && !b.over && autoMode && !cine.on) { skipping = true; b.record = false; b.runToEnd(); b.record = true; b.events.clear(); ensureSize(); flushScene(); for (auto& v : vAlive) v = 0; for (auto& u : b.units) vAlive[u.id] = u.alive; dispHp.assign(dispHp.size(), 0.f); for (auto& u : b.units) dispHp[u.id] = (float)u.hp; skipping = false; finish(); return; }
        if (input.pressed(B_A) && (sceneActive || cine.on) && !b.over && mode == M_WATCH && !cine.on) flushScene();
        float sdt = dt * speed;
        if (cine.on) updateCine(dt); else if (stopT > 0) stopT -= dt;
        tickUnits(sdt);
        if (sceneActive && !cine.on && stopT <= 0) playScene(sdt);
        // drive the engine: one unit turn at a time, each turn played back before the next is resolved
        if (!sceneActive && !cine.on && stopT <= 0) {
            if (!b.pending && !b.over) { b.step(); ensureSize(); if (!b.events.empty()) loadScene(); }
            if (!b.over && !b.pending && b.time >= b.S.timeLimit) { b.over = true; b.heroWin = false; b.timedOut = true; }
            if (b.pending && !sceneActive) { if (autoMode) { b.autoAct(); ensureSize(); if (!b.events.empty()) loadScene(); } else if (mode == M_WATCH) enterAbil(); } }
        if (!b.over && b.pending && !sceneActive && !autoMode && mode != M_WATCH && !cine.on) controlInput(); else if (b.pending && autoMode) mode = M_WATCH;
        if (b.over && !sceneActive && !cine.on) { endT += dt; if (endT > 1.3f) finish(); }
        // presentation-only updates (always real time)
        for (auto& p : parts) { p.life -= dt; p.x += p.vx * dt; p.y += p.vy * dt; if (p.kind == 0) p.vy += 300 * dt; } parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Part& p) { return p.life <= 0; }), parts.end());
        for (auto& a : artfx) a.t += dt; artfx.erase(std::remove_if(artfx.begin(), artfx.end(), [](const ArtFx& a) { return a.t >= a.life; }), artfx.end());
        for (auto& n : nums) { n.life -= dt; n.y += n.vy * dt; n.vy *= 0.95f; } nums.erase(std::remove_if(nums.begin(), nums.end(), [](const Num& n) { return n.life <= 0; }), nums.end());
        for (auto& p : rings) p.life -= dt; rings.erase(std::remove_if(rings.begin(), rings.end(), [](const RingFx& r) { return r.life <= 0; }), rings.end());
        for (auto& p : projs) p.t += dt * speed; projs.erase(std::remove_if(projs.begin(), projs.end(), [](const Proj& p) { return p.t >= p.dur; }), projs.end());
        shake = std::max(0.f, shake - dt); flash = std::max(0.f, flash - dt); bannerT = std::max(0.f, bannerT - dt); phaseT = std::max(0.f, phaseT - dt); punch = std::max(0.f, punch - dt * 0.25f);
        float tx = 640, ty = 360, tz = 1; bool cin = cineCamera(tx, ty, tz); camRate = cin ? 9.f : 5.f;
        if (!cin && phaseT > 1.4f) { for (auto& u : b.units) if (u.boss && u.alive) { tx = 640 + (vx[u.id] - 640) * 0.5f; ty = 360 + (vy[u.id] - 90 - 360) * 0.4f; tz = 1.12f; break; } }
        float a = clampv(camRate * dt, 0.f, 1.f); cx += (tx - cx) * a; cy += (ty - cy) * a; cz += (tz - cz) * a;
        float tDim = cine.on ? (cine.stage == US_IMPACT ? 90.f : (cine.stage == US_RECOVER ? 90.f * (1 - cine.k) : 150.f)) : 0.f; dimA += (tDim - dimA) * clampv(10 * dt, 0.f, 1.f); letter += ((cine.on ? 1.f : 0.f) - letter) * clampv(8 * dt, 0.f, 1.f);
        { float ms = (float)((SDL_GetPerformanceCounter() - t0) * 1000.0 / SDL_GetPerformanceFrequency()); perfUpd = perfUpd * 0.95f + 0.05f * ms; g_perf.add(0, ms); }
    }
    // ---------------------------------------------------------------- drawing
    Pose poseOf(const Unit& u) {
        Pose p; p.t = app.time; p.flip = u.side == 1; int i = u.id;
        if (!vAlive[i]) { p.kind = 5; float k = clampv(uDeath[i] / 0.6f, 0.f, 1.f); p.k = 1 - k; p.alpha = k; return p; }
        if (b.over && b.heroWin && u.side == 0 && !sceneActive) { p.kind = 4; return p; }
        if (uCast[i] > 0) { p.kind = 2; float d = actKind[i] == 2 ? CAST_DUR * 1.6f : CAST_DUR; p.k = 1 - clampv(uCast[i] / d, 0.f, 1.f); if (cine.on && cine.src == i) p.k = clampv(cine.stage * 0.2f + cine.k * 0.2f, 0.f, 1.f); }
        else if (uAtk[i] > 0) { p.kind = 1; p.k = 1 - uAtk[i] / ATK_DUR; } else if (uHit[i] > 0) { p.kind = 3; p.k = 1 - uHit[i] / 0.28f; }
        if (uFlash[i] > 0) p.tint = 0.7f * (uFlash[i] / 0.14f); return p; }
    void unitPos(const Unit& u, float& x, float& y) {
        int i = u.id; x = vx[i] + uKb[i]; y = vy[i]; float dir = u.side == 0 ? 1.f : -1.f;
        if (vAlive[i] && uAtk[i] > 0 && uAtkMelee[i] && uAtkTgt[i] >= 0) { float k = 1 - uAtk[i] / ATK_DUR; int t = uAtkTgt[i]; float tx = vx[t] - dir * 80 * vs[t], ty = vy[t]; float f; if (k < 0.3f) f = -0.06f * sinf(k / 0.3f * 1.57f); else if (k < 0.5f) { float q = (k - 0.3f) / 0.2f; f = -0.06f + 0.91f * q * q * (3 - 2 * q); } else { float q = (k - 0.5f) / 0.5f; f = 0.85f * (1 - q * q * (3 - 2 * q)); } x += (tx - x) * f; y += (ty - y) * f * 0.6f; }
        else if (vAlive[i] && uCast[i] > 0 && uDash[i] && actKind[i] != 2) { float k = 1 - uCast[i] / CAST_DUR; x += dir * 170 * sinf(clampv(k, 0.f, 1.f) * 3.14159f); }
        if (cine.on && cine.src == i && cine.melee) { float f = cine.stage == US_MAIN || cine.stage == US_IMPACT ? 1.f : (cine.stage == US_RECOVER ? 1 - cine.k : (cine.stage == US_ACT ? cine.k : 0.f)); float tx = cine.fo.x - dir * (cine.sp.x + 70); x += (tx - x) * f; y += (cine.fo.y - y) * f * 0.5f; } }
    void drawBody(Unit& u) {
        float x, y; unitPos(u, x, y); float s = vs[u.id] * 1.12f; Pose p = poseOf(u); if (cine.on && cine.src == u.id && cine.stage == US_MAIN && cine.melee) { p.kind = 1; p.k = fmodf(cine.t * 3.2f, 1.f); }
        if (!shown(u)) return;
        if (vAlive[u.id]) { bool act = u.id == curActor && b.pending && !autoMode && !sceneActive; float pr = 0.5f + 0.5f * sinf(app.time * 6);
            if (act) { gfx.ellipse(vx[u.id], vy[u.id] + 2, 62 * vs[u.id], 17 * vs[u.id], alpha(C(255, 230, 120), (int)(110 + 100 * pr))); gfx.ring(vx[u.id], vy[u.id] + 2, 66 * vs[u.id], 3, alpha(C(255, 245, 190), 230)); }
            else if (!u.summoned && u.side == 0 && u.energy >= 100) gfx.ellipse(vx[u.id], vy[u.id] + 2, 54 * vs[u.id], 15 * vs[u.id], alpha(C(255, 220, 70), (int)(70 + 70 * pr))); }
        if (vAlive[u.id] && u.boss && u.phase > 0) { float pr = 0.5f + 0.5f * sinf(app.time * 8); gfx.ring(x, y - 130 * s, (120 + 10 * pr) * s, 4, alpha(C(255, 60, 40), (int)(120 + 100 * pr))); if (rand() % 3 == 0 && parts.size() < 260) parts.push_back({x + (float)(rand() % 160 - 80) * s, y - 20, 0, -120, 0.8f, 0.8f, 4, C(255, 90, 50), 1}); }
        if (vAlive[u.id] && telegraphing(u)) { float pr = 0.5f + 0.5f * sinf(app.time * 14); gfx.circle(x, y - 130 * s, 150 * s, alpha(C(255, 60, 40), (int)(40 + 50 * pr))); }
        if (u.has(EF_FREEZE) && vAlive[u.id]) gfx.circle(x, y - 80 * s, 70 * s, alpha(C(150, 220, 255), 70));
        if (u.summoned) drawSummon(u.sm, x, y, s * 1.1f, p, elemColor(u.elem)); else if (u.hd) drawHero(*u.hd, x, y, s, p, G.heroes[u.heroIdx].awaken); else if (u.ed) drawEnemy(*u.ed, x, y, s, p);
    }
    void drawBars(Unit& u) {
        if (!vAlive[u.id]) return; float x, y; unitPos(u, x, y); float s = vs[u.id]; float bw = u.boss ? 0.f : (u.summoned ? 44.f : 74.f); float by = y + 8 * s + 4;
        if (bw > 0) { float bx = x - bw / 2; ui::bar(bx, by, bw, 8, clampv(dispHp[u.id] / (float)u.maxHp, 0.f, 1.f), u.side == 0 ? C(90, 220, 110) : C(230, 80, 80));
            if (u.shield > 0) ui::bar(bx, by - 4, bw * clampv((float)(u.shield / u.maxHp), 0.f, 1.f), 3, 1, C(120, 190, 255), C(0, 0, 0, 0));
            if (!u.summoned) { ui::bar(bx, by + 10, bw, 4, clampv((float)(u.tm / 100.0), 0.f, 1.f), C(255, 255, 255, 200), C(0, 0, 0, 120)); if (u.side == 0) ui::bar(bx, by + 16, bw, 4, (float)(u.energy / 100.0), u.energy >= 100 ? C(255, 220, 70) : C(90, 150, 255)); } }
        // status icons (one per kind, with remaining turns)
        float headY = y - (u.boss ? 330.f : 176.f) * s * (u.summoned ? 0.45f : 1.f), iy = u.boss ? headY : std::min(by + (u.summoned ? 14.f : 24.f), 524.f), ix = x - (u.boss ? 60.f : 40.f); int shownN = 0; /* allies/enemies: badges sit under the bars so floating numbers never cross them */ bool seen[EF_COUNT] = {false};
        if (!u.boss) { int kinds = 0; bool sk[EF_COUNT] = {false}; for (auto& e : u.fx) if (!sk[e.kind] && kinds < 4) { sk[e.kind] = true; kinds++; } ix = x - kinds * 17.5f; }
        for (auto& e : u.fx) { if (seen[e.kind] || shownN >= (u.boss ? 6 : 4)) continue; seen[e.kind] = true; shownN++; Col c = effCol(e.kind); gfx.rrect(ix, iy, 33, 17, 3, alpha(c, 235)); gfx.text(EFF_CODE[e.kind], ix + 2, iy + 1, 11, C(10, 10, 20)); gfx.text(strf("%d", e.turns), ix + 31, iy + 3, 11, C(255, 255, 255), AL_RIGHT); ix += 35; }
        if (telegraphing(u)) { float pr = 0.5f + 0.5f * sinf(app.time * 14); gfx.text("!", x, headY - 40, 46 + 6 * pr, C(255, 70, 50), AL_CENTER); }
        if (!u.summoned) drawElemIcon(u.elem, x - bw / 2 - 10, by + 4, 8);
    }
    void drawWorld() {
        int reg = clampv(enc.region, 0, (int)DB.regions.size() - 1); float sx = shake > 0 ? (float)(rand() % 9 - 4) * shake * 4 : 0, sy = shake > 0 ? (float)(rand() % 9 - 4) * shake * 3 : 0;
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
        for (auto& f : artfx) { float k = f.t / f.life, rise = 1 - (1 - k) * (1 - k), cy = f.y - 80 * rise, sc = k < 0.25f ? 0.4f + 2.4f * k : 1.0f, al = k > 0.7f ? 1 - (k - 0.7f) / 0.3f : 1.f, r = 15 * sc;
            gfx.circle(f.x, cy, r * 2.2f, alpha(f.c, (int)(55 * al))); gfx.star(f.x, cy, r * 1.9f, alpha(C(255, 245, 210), (int)(190 * al)), 4);
            Col dk = shade(f.c, 0.5f), hi = lerpC(f.c, C(255, 255, 255), 0.65f); float top[8] = {f.x - r * 0.7f, cy - r * 0.35f, f.x - r * 0.35f, cy - r, f.x + r * 0.35f, cy - r, f.x + r * 0.7f, cy - r * 0.35f};
            gfx.poly(top, 4, alpha(f.c, (int)(255 * al))); gfx.tri(f.x - r * 0.7f, cy - r * 0.35f, f.x + r * 0.7f, cy - r * 0.35f, f.x, cy + r, alpha(dk, (int)(255 * al))); gfx.tri(f.x - r * 0.35f, cy - r, f.x, cy - r * 0.35f, f.x - r * 0.7f, cy - r * 0.35f, alpha(hi, (int)(255 * al))); }
        for (auto& n : nums) { float a = clampv(n.life * 2, 0.f, 1.f); float pop = 1 + 0.35f * clampv((n.life - 0.8f) * 8, 0.f, 1.f); gfx.text(n.s, n.x + 2, n.y + 2, n.size * pop, C(0, 0, 0, (int)(190 * a)), AL_CENTER); gfx.text(n.s, n.x, n.y, n.size * pop, alpha(n.c, (int)(255 * a)), AL_CENTER); }
        gfx.cameraOff();
    }
    // ---- turn-order strip: next actors, with their forecast order
    void drawTurnOrder() {
        std::vector<OrderEntry> ord = b.turnOrder(8); if (b.pending && b.actor >= 0) ord.insert(ord.begin(), OrderEntry{b.actor, 0.0}); if (ord.empty()) return; float tw = 50, gap = 6, w = ord.size() * (tw + gap) + 76, x0 = (SCR_W - w) / 2, y = 58;
        gfx.rrect(x0, y - 4, w, tw + 24, 10, C(8, 8, 20, 190)); gfx.text("TURN", x0 + 8, y + 8, 15, ui::cDim); float x = x0 + 62;
        for (size_t k = 0; k < ord.size(); k++) { const Unit& u = b.units[ord[k].id]; bool me = k == 0 && b.pending && u.id == b.actor; float yy = y + (me ? -2 : 2); float sz = me ? tw + 4 : tw - 2; Col side = u.side == 0 ? C(90, 170, 255) : C(255, 90, 90);
            gfx.rrect(x, yy, sz, sz, 6, C(14, 14, 30, 235)); if (u.hd) drawPortrait(*u.hd, x + 2, yy + 2, sz - 4, sz - 4, false, app.time);
            else { Col c = u.ed ? fromArr(u.ed->color) : C(190, 150, 120); gfx.circle(x + sz / 2, yy + sz / 2, sz / 2 - 6, c); gfx.text(u.name.substr(0, 1), x + sz / 2, yy + sz / 2 - 11, 22, C(15, 15, 25), AL_CENTER); }
            gfx.rrectLine(x, yy, sz, sz, 6, me ? ui::cGold : side, me ? 3 : 2); if (u.boss) gfx.text("B", x + sz - 8, yy - 1, 13, C(255, 120, 100), AL_CENTER);
            if (k > 0 && ord[k].id == ord[k - 1].id) {} gfx.text(strf("%d", (int)k + 1), x + 4, yy + sz - 14, 12, C(255, 255, 255, 220)); x += tw + gap; } }
    // ---- command panel for the active hero
    std::string fit(const std::string& s, float w, float size) { if (gfx.textW(s, size) <= w) return s; std::string t = s; while (t.size() > 2 && gfx.textW(t + "..", size) > w) t.pop_back(); return t + ".."; }
    static const char* tmName(TargetMode m) { switch (m) { case TM_ENEMY: return "One enemy"; case TM_ALLY: return "One ally"; case TM_SELF: return "Self"; case TM_AOE: return "All enemies"; case TM_ALLIES: return "All allies"; case TM_DEAD: return "Fallen ally"; } return ""; }
    void drawCommandPanel() {
        const Unit* up = actorUnit(); if (!up || !b.pending || autoMode || sceneActive || mode == M_WATCH) return; const Unit& u = *up; float py = 546, ph = 134; ui::panel(8, py, SCR_W - 16, ph, ui::cGold);
        if (u.hd) drawPortrait(*u.hd, 20, py + 10, 92, 88, false, app.time); gfx.text(fit(u.name, 150, 19), 120, py + 8, 19, ui::cText); drawElemIcon(u.elem, 122, py + 40, 9); gfx.text(CLS_NAMES[clampv(u.cls, 0, 7)], 138, py + 31, 15, ui::cDim);
        ui::bar(120, py + 56, 130, 10, clampv(dispHp[u.id] / (float)u.maxHp, 0.f, 1.f), C(90, 220, 110)); gfx.text(fmtNum(u.hp), 254, py + 52, 15, ui::cText); ui::bar(120, py + 70, 130, 8, (float)(u.energy / 100.0), u.energy >= 100 ? C(255, 220, 70) : C(90, 150, 255));
        gfx.text(u.energy >= 100 ? "Ultimate ready" : strf("Energy %d%%", (int)u.energy), 120, py + 80, 14, u.energy >= 100 ? C(255, 220, 90) : ui::cDim); gfx.text(strf("SPD %d  ATK %s", (int)b.effSpd(u), fmtNum(b.effAtk(u)).c_str()), 120, py + 98, 14, ui::cDim);
        int nAb = std::min<int>(4, (int)u.abil.size()); float cw = 148, cx0 = 318, ch = 52; static const char* slot[] = {"Basic", "Skill 1", "Skill 2", "Ultimate"};
        for (int i = 0; i <= nAb; i++) { int idx = i == nAb ? 4 : i; bool sel = idx == cmdSel; float x = cx0 + i * (cw + 6); std::string why; bool ok = idx == 4 ? true : b.ready(u.id, idx, &why); const Ability* a = idx == 4 ? nullptr : u.abil[idx];
            gfx.rrect(x, py + 8, cw, ch, 8, ok ? C(26, 28, 56, 240) : C(18, 18, 30, 240)); if (a && a->cost > 0 && ok) gfx.rrectLine(x - 1, py + 7, cw + 2, ch + 2, 9, alpha(C(255, 220, 70), (int)(120 + 90 * (0.5f + 0.5f * sinf(app.time * 7)))), 2); if (sel) gfx.rrectLine(x, py + 8, cw, ch, 8, ui::cGold, 3);
            Col tc = ok ? ui::cText : C(120, 120, 140); gfx.text(idx == 4 ? "Defend" : fit(a->name, cw - 12, 16), x + 8, py + 11, 16, tc);
            std::string st = idx == 4 ? "Guard + energy" : (ok ? std::string(slot[idx]) + (a->cost > 0 ? " - READY" : (a->cd > 0 ? strf(" - CD %d", a->cd) : "")) : why); gfx.text(fit(st, cw - 12, 14), x + 8, py + 34, 14, ok ? (a && a->cost > 0 ? C(255, 220, 90) : ui::cDim) : C(255, 140, 120)); }
        // description of the highlighted ability
        const Ability* a = cmdSel < 4 && cmdSel < (int)u.abil.size() ? u.abil[cmdSel] : nullptr; float dy = py + 58;
        if (a) { gfx.text(a->name + "  [" + tmName(a->tm) + (a->cd ? strf(", cooldown %d", a->cd) : std::string()) + "]", cx0, dy, 16, ui::cGold); gfx.wrap(a->desc, cx0, dy + 19, 770, 14, ui::cText, 15, 4); }
        else gfx.wrap("Skip the attack: take a defensive stance (damage taken reduced until your next turn) and gain a little energy.", cx0, dy + 19, 770, 14, ui::cText, 15, 4);
        // right column: target / preview
        float rx = 1100; gfx.rect(rx - 8, py + 8, 2, ph - 16, C(255, 255, 255, 40));
        if (mode == M_TARGET && tgtSel >= 0) { const Unit& t = b.units[tgtSel]; gfx.text(fit(t.name, 160, 17), rx, py + 10, 17, t.side == 0 ? C(120, 190, 255) : C(255, 140, 130)); drawElemIcon(t.elem, rx + 6, py + 40, 8); gfx.text(strf("%s  HP %d%%", ELEM_NAMES[t.elem], (int)(100 * t.hp / t.maxHp)), rx + 20, py + 32, 14, ui::cDim);
            for (auto& p : prev) if (p.id == tgtSel) { if (p.dmg > 0) gfx.text("~" + fmtNum(p.dmg) + " dmg", rx, py + 52, 17, C(255, 200, 120)); if (p.heal > 0) gfx.text("~+" + fmtNum(p.heal) + " heal", rx, py + 52, 17, C(120, 240, 150)); if (p.rel > 0) gfx.text("Elemental advantage", rx, py + 74, 14, C(255, 190, 80)); else if (p.rel < 0) gfx.text("Elemental disadvantage", rx, py + 74, 14, C(150, 170, 220)); } }
        else if (mode == M_TARGET && !prev.empty()) { gfx.text("Hits:", rx, py + 10, 17, ui::cText); int n = 0; for (auto& p : prev) { if (n++ >= 4) break; gfx.text(fit(b.units[p.id].name, 100, 14) + (p.dmg > 0 ? " ~" + fmtNum(p.dmg) : (p.heal > 0 ? " +" + fmtNum(p.heal) : std::string())), rx, py + 30 + (n - 1) * 17, 14, b.units[p.id].side == 0 ? C(150, 210, 255) : C(255, 190, 180)); } }
        else gfx.text("Press A to select", rx, py + 14, 15, ui::cDim);
        if (mode == M_TARGET) { std::string why = tgtList.empty() ? "A: confirm" : "A: attack target"; gfx.text(why, rx, py + ph - 26, 14, ui::cDim); } }
    void drawTargetMarkers() {
        if (mode != M_TARGET || sceneActive) return;
        for (auto& p : prev) { if (p.id < 0 || p.id >= (int)b.units.size()) continue; float x, y; pos(p.id, x, y); bool sel = p.id == tgtSel || tgtList.empty(); float bob = 4 * sinf(app.time * 8); Col c = b.units[p.id].side == 0 ? C(120, 230, 150) : C(255, 120, 100); if (sel) c = ui::cGold; float my = y - 118 * vs[p.id] - 20 + bob;
            gfx.tri(x - 12, my, x + 12, my, x, my + 18, c); if (p.dmg > 0) gfx.textShadow("~" + fmtNum(p.dmg), x, my - 24, 18, C(255, 220, 140), AL_CENTER); else if (p.heal > 0) gfx.textShadow("+" + fmtNum(p.heal), x, my - 24, 18, C(140, 255, 170), AL_CENTER);
            if (p.rel != 0) gfx.tri(x + 20, my + (p.rel > 0 ? 10 : 2), x + 32, my + (p.rel > 0 ? 10 : 2), x + 26, my + (p.rel > 0 ? 0 : 12), p.rel > 0 ? C(120, 255, 140) : C(120, 150, 255)); }
        if (tgtSel >= 0 && !tgtList.empty()) { float x, y; pos(tgtSel, x, y); gfx.ring(vx[tgtSel], vy[tgtSel] + 2, 58 * vs[tgtSel] + 4 * sinf(app.time * 8), 3, ui::cGold); (void)x; (void)y; } }
    void drawInspect() {
        if (mode != M_INSPECT || inspectId < 0) return; const Unit& u = b.units[inspectId]; float w = 640, h = u.hasArt ? 500 : 420, x = (SCR_W - w) / 2, y = 60; gfx.rect(0, 0, SCR_W, SCR_H, C(0, 0, 0, 150)); ui::panel(x, y, w, h, u.side == 0 ? C(120, 190, 255) : C(255, 130, 120));
        if (u.hd) drawPortrait(*u.hd, x + 16, y + 16, 110, 120, false, app.time); gfx.textShadow(u.name, x + 140, y + 14, 28, ui::cText); drawElemIcon(u.elem, x + 150, y + 62, 10); gfx.text(strf("%s  %s  Lv %d%s", ELEM_NAMES[u.elem], CLS_NAMES[clampv(u.cls, 0, 7)], u.level, u.boss ? "  BOSS" : ""), x + 168, y + 52, 17, ui::cDim);
        ui::bar(x + 140, y + 84, 240, 12, clampv((float)(u.hp / u.maxHp), 0.f, 1.f), u.side == 0 ? C(90, 220, 110) : C(230, 80, 80)); gfx.text(strf("%s / %s", fmtNum(u.hp).c_str(), fmtNum(u.maxHp).c_str()), x + 390, y + 80, 16, ui::cText);
        ui::bar(x + 140, y + 102, 240, 8, clampv((float)(u.tm / 100.0), 0.f, 1.f), C(255, 255, 255, 210)); gfx.text("Turn meter", x + 390, y + 98, 14, ui::cDim);
        const char* nm[] = {"ATK", "DEF", "SPD", "Crit Rate", "Crit Dmg", "Accuracy", "Resistance"}; std::string vv[] = {fmtNum(b.effAtk(u)), fmtNum(b.effDef(u)), strf("%d", (int)b.effSpd(u)), strf("%d%%", (int)(b.effCrit(u) * 100)), strf("%d%%", (int)(b.effCdmg(u) * 100)), strf("%d", (int)b.effAcc(u)), strf("%d", (int)b.effRes(u))};
        for (int i = 0; i < 7; i++) { float cx2 = x + 20 + (i % 4) * 150, cy2 = y + 150 + (i / 4) * 24; gfx.text(nm[i], cx2, cy2, 15, ui::cDim); gfx.text(vv[i], cx2 + 130, cy2, 16, ui::cText, AL_RIGHT); }
        gfx.text("Effects", x + 20, y + 206, 16, ui::cGold); float ex = x + 20, ey = y + 228; int n = 0; for (auto& e : u.fx) { if (n++ >= 10) break; Col c = effCol(e.kind); gfx.rrect(ex, ey, 112, 20, 4, alpha(c, 70)); gfx.text(fit(std::string(EFF_LABEL[e.kind]), 74, 14) + strf(" %d", e.turns), ex + 6, ey + 1, 14, c); ex += 118; if (ex > x + w - 130) { ex = x + 20; ey += 24; } }
        if (u.fx.empty()) gfx.text("None", x + 20, ey, 15, ui::cDim); float ay = y + 290; if (u.shield > 0) gfx.text(strf("Shield %s", fmtNum(u.shield).c_str()), x + 440, y + 206, 15, C(130, 200, 255));
        for (int i = 0; i < (int)u.abil.size() && i < 5; i++) { if (!u.abil[i]) continue; std::string cd = u.cdLeft[i] > 0 ? strf(" (CD %d)", u.cdLeft[i]) : ""; gfx.text(fit(u.abil[i]->name + cd, 300, 15), x + 20 + (i % 2) * 310, ay + (i / 2) * 22, 15, u.cdLeft[i] > 0 ? ui::cDim : ui::cText); }
        if (u.sig && !u.sig->name.empty()) gfx.text("Passive: " + fit(u.sig->name, 240, 15), x + 20, ay + 70, 15, C(190, 160, 255)); if (u.sig) gfx.wrap(u.sig->desc, x + 20, ay + 90, w - 40, 14, ui::cDim, 16, 2);
        if (u.hasArt) { gfx.text(std::string("Artifact: ") + fit(u.art.name, 260, 15) + (u.artOn ? "  (active)" : "  (inactive - team condition not met)"), x + 20, ay + 128, 15, u.artOn ? C(255, 210, 110) : ui::cBad); gfx.wrap(u.art.desc, x + 20, ay + 148, w - 40, 14, ui::cDim, 16, 3); } }
    // ---- enemy roster (spec: enemy team, HP and status effects at the top of the screen)
    void drawEnemyRoster() {
        std::vector<int> ids; for (auto& u : b.units) if (u.side == 1 && vAlive[u.id] && !u.boss) ids.push_back(u.id); std::sort(ids.begin(), ids.end(), [&](int a, int c) { return b.units[a].slot < b.units[c].slot; }); if (ids.size() > 6) ids.resize(6);
        float x = SCR_W - 164, y = 64; bool tgt = mode == M_TARGET && !sceneActive;
        for (int id : ids) { const Unit& u = b.units[id]; bool sel = tgt && id == tgtSel; gfx.rrect(x, y, 156, 40, 6, C(10, 8, 22, 190)); if (sel) gfx.rrectLine(x, y, 156, 40, 6, ui::cGold, 2); gfx.text(fit(u.name, 128, 13), x + 6, y + 1, 13, ui::cText); drawElemIcon(u.elem, x + 144, y + 9, 5);
            ui::bar(x + 6, y + 17, 144, 6, clampv(dispHp[id] / (float)u.maxHp, 0.f, 1.f), C(230, 80, 80)); float ix = x + 6; bool seen[EF_COUNT] = {false}; int n = 0; for (auto& e : u.fx) { if (seen[e.kind] || n >= 5) continue; seen[e.kind] = true; n++; gfx.rrect(ix, y + 25, 25, 13, 3, alpha(effCol(e.kind), 230)); gfx.text(EFF_CODE[e.kind], ix + 12, y + 24, 11, C(10, 10, 20), AL_CENTER); ix += 28; }
            y += 44; } }
    void drawHud() {
        gfx.grad(0, 0, SCR_W, 54, C(6, 6, 16, 230), C(6, 6, 16, 120)); gfx.textShadow(enc.title, SCR_W / 2.f, 6, 26, ui::cGold, AL_CENTER); if (!enc.subtitle.empty()) gfx.text(fit(enc.subtitle, 520, 15), SCR_W / 2.f, 33, 15, ui::cDim, AL_CENTER);
        gfx.text(strf("Power %s", fmtNum(enc.teamPower).c_str()), 24, 8, 21, enc.teamPower >= enc.recPower ? ui::cGood : ui::cBad); gfx.text(strf("Enemy %s", fmtNum(enc.enemyPower).c_str()), SCR_W - 24, 8, 21, ui::cText, AL_RIGHT);
        gfx.text(strf("Round %d/%d  x%d  %s%s", std::min((int)b.time + 1, (int)b.S.timeLimit), (int)b.S.timeLimit, speed, autoMode ? "AUTO" : "MANUAL", animSkip ? "  FAST" : ""), SCR_W - 24, 30, 16, autoMode ? ui::cGold : ui::cDim, AL_RIGHT);
        if (!enc.modName.empty() && enc.modName != "No Restriction") { std::string mt = enc.modName + ": " + enc.modDesc; float mw = std::min(330.f, gfx.textW(mt, 15) + 16); gfx.rrect(24, 34, mw, 24, 6, C(80, 20, 20, 220)); gfx.text(fit(mt, (int)mw - 12, 15), 32, 36, 15, C(255, 190, 150)); }
        if (!cine.on) { drawTurnOrder(); drawEnemyRoster(); }
        for (auto& u : b.units) if (u.boss && u.alive) { float w = 560, x = (SCR_W - w) / 2, y = 138; gfx.rrect(x - 6, y - 4, w + 12, 34, 8, C(10, 5, 15, 210)); ui::bar(x, y + 14, w, 12, (float)(u.hp / u.maxHp), u.phase > 0 ? C(255, 80, 50) : C(220, 60, 70)); gfx.text(u.name, x, y - 4, 18, C(255, 200, 190)); if (u.ed) for (size_t i = 0; i < u.ed->phases.size(); i++) gfx.circle(x + w - 12 - i * 16, y + 4, 5, (int)i < u.phase ? C(255, 80, 50) : C(90, 60, 70)); break; }
        drawTargetMarkers();
        if (letter > 0.02f) { float h = 54 * letter; gfx.rect(0, 0, SCR_W, h, C(0, 0, 0, 255)); gfx.rect(0, SCR_H - h, SCR_W, h, C(0, 0, 0, 255)); }
        if (flash > 0) gfx.rect(0, 0, SCR_W, SCR_H, alpha(flashC, (int)clampv(flash * 300, 0.f, 110.f)));
        if (bannerT > 0) { float k = clampv(bannerT * 4, 0.f, 1.f) * clampv((cine.on ? 1.f : (1.2f - bannerT) * 6), 0.f, 1.f); float h = 110 * k; gfx.rect(0, 150, SCR_W, h, alpha(shade(bannerC, 0.35f), 200)); gfx.rect(0, 150, SCR_W, 3, alpha(bannerC, 255)); gfx.rect(0, 150 + h, SCR_W, 3, alpha(bannerC, 255));
            if (k > 0.8f) { if (bannerHero >= 0) drawPortrait(DB.heroes[bannerHero], 120, 120, 150, 170, false, app.time); gfx.textShadow(banner, 330, 170, 44, C(255, 255, 255)); gfx.text(bannerSub, 332, 222, 22, bannerC); } }
        if (phaseT > 0) { gfx.rrect(SCR_W / 2.f - 280, 186, 560, 44, 10, C(60, 10, 10, 220)); gfx.text("\"" + phaseSay + "\"", SCR_W / 2.f, 194, 26, C(255, 160, 140), AL_CENTER); }
        if (!cine.on && !showResult) drawCommandPanel(); drawInspect();
        if (G.set.showFps) gfx.text(strf("sim+fx %.2fms draw %.2fms", perfUpd, perfDraw), 24, 60, 14, C(160, 255, 160));
        if (!showResult) { if (cine.on) ui::hints({{B_A, "Skip cinematic"}, {B_SELECT, "Cinematics"}, {B_Y, "Speed"}});
            else if (mode == M_INSPECT) ui::hints({{B_LEFT, "Prev"}, {B_RIGHT, "Next"}, {B_B, "Close"}});
            else if (b.pending && !autoMode && !sceneActive) { if (mode == M_TARGET) ui::hints({{B_LEFT, "Target"}, {B_A, "Confirm"}, {B_B, "Back"}, {B_X, "Inspect"}, {B_Y, "Speed"}, {B_START, "Auto"}}); else ui::hints({{B_LEFT, "Choose"}, {B_A, "Select"}, {B_X, "Inspect"}, {B_Y, "Speed"}, {B_R, "Fast"}, {B_START, "Auto"}, {B_SELECT, "Cinematics"}, {B_B, "Retreat"}}); }
            else if (autoMode) ui::hints({{B_A, "Skip turn anim"}, {B_Y, "Speed"}, {B_R, "Fast"}, {B_START, "Manual"}, {B_L, "Skip battle"}, {B_SELECT, "Cinematics"}}); else ui::hints({{B_A, "Skip turn anim"}, {B_Y, "Speed"}, {B_R, "Fast"}, {B_START, "Auto"}, {B_SELECT, "Cinematics"}}); }
    }
    void draw() override {
        double t0 = SDL_GetPerformanceCounter(); g_enemyTint = enc.nightmare ? 1.f : 0.f; drawWorld(); g_enemyTint = 0; drawHud(); if (showResult) drawResult(); { float ms = (float)((SDL_GetPerformanceCounter() - t0) * 1000.0 / SDL_GetPerformanceFrequency()); perfDraw = perfDraw * 0.95f + 0.05f * ms; g_perf.add(1, ms); } }
    void drawResult() {
        gfx.rect(0, 0, SCR_W, SCR_H, C(0, 0, 0, 150)); bool win = b.heroWin; float w = 780, h = win ? 400 : 560, x = (SCR_W - w) / 2, y = win ? 120 : 60; ui::panel(x, y, w, h, win ? ui::cGold : ui::cBad);
        ui::bigText(win ? "VICTORY" : (b.timedOut ? "TIME UP" : "DEFEAT"), SCR_W / 2.f, y + 14, 60, win ? ui::cGold : ui::cBad); float yy = y + 90;
        for (auto& l : out.lines) { gfx.text(l, SCR_W / 2.f, yy, 22, ui::cGood, AL_CENTER); yy += 30; }
        int rows = 0; for (auto& p : out.rw.res) { int c = curByName(p.first); if (c < 0) continue; if (rows++ >= (win ? 7 : 4)) break; ui::curIcon(c, x + 190, yy + 13, 26); gfx.text(CUR_NAMES[c], x + 220, yy, 21, ui::cText); gfx.text("+" + fmtNum((double)p.second), x + w - 190, yy, 21, ui::cGold, AL_RIGHT); yy += 29; }
        if (!out.rw.items.empty()) { int best = 0; for (int i : out.rw.items) best = std::max(best, DB.items[i].r); gfx.text(strf("%d equipment drop(s) - best: %s", (int)out.rw.items.size(), DB.bal.rarNames[best].c_str()), SCR_W / 2.f, yy, 21, ui::rar(best), AL_CENTER); yy += 30; }
        if (!win) { yy += 8; gfx.rect(x + 30, yy, w - 60, 2, C(255, 255, 255, 50)); yy += 8; gfx.text("What went wrong", x + 40, yy, 20, ui::cGold); yy += 28; for (auto& t : tips) { int ln = gfx.wrap("- " + t, x + 40, yy, w - 80, 17, ui::cText, 20, 2); yy += 20.f * ln + 6; } }
        ui::glyph(B_A, SCR_W / 2.f - 60, y + h - 28, 13); gfx.text("Continue", SCR_W / 2.f - 38, y + h - 40, 22, ui::cText);
    }
};
}
Screen* makeBattle(const Encounter& e, std::function<void(const Outcome&)> done, bool chain) { auto* s = new BattleScreen; s->enc = e; s->doneCb = done; s->chain = chain; return s; }
void startBattle(const Encounter& e, std::function<void(const Outcome&)> done) {
    if (!e.valid) { ui::toast(e.whyInvalid.empty() ? "Cannot start battle" : e.whyInvalid, ui::cBad); Audio::play(SFX_ERROR); return; }
    app.push(makeBattle(e, done));
}
