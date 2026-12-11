// Summoning (hero pools and equipment forges): charge-up circle, rarity-specific reveal effects, summary, odds and history screens.
#include "ui.h"
#include "vfx.h"
namespace {
Col rarFx(int r) { static const Col c[7] = {C(200, 200, 210), C(120, 230, 120), C(100, 170, 255), C(200, 110, 255), C(255, 190, 60), C(255, 80, 100), C(255, 250, 200)}; return c[clampv(r, 0, 6)]; }
std::string pullName(const Sm::Pull& p) { return p.kind == 0 ? DB.heroes[p.id].name : DB.items[p.id].name; }
// one reveal effect per rarity tier, each visibly different in structure (not recolours): rings -> rays -> pillars -> vortex -> shockwave rainbow
void rarityEffect(int r, float t, float cx, float cy) {
    Col c = rarFx(r); float k = clampv(t / 1.2f, 0.f, 1.f); int a = (int)(255 * (1 - k));
    gfx.ring(cx, cy, 30 + 260 * k, 6 * (1 - k) + 1, alpha(c, a)); if (r == 0) return;
    if (r >= 1) gfx.ring(cx, cy, 20 + 160 * k, 4 * (1 - k) + 1, alpha(C(255, 255, 255), a));
    if (r >= 2) for (int i = 0; i < 8 + r * 2; i++) { float ang = i * 6.2832f / (8 + r * 2) + t * (r >= 4 ? 0.8f : 0.2f); gfx.line(cx + cosf(ang) * 60, cy + sinf(ang) * 60, cx + cosf(ang) * (120 + 380 * k), cy + sinf(ang) * (120 + 380 * k), alpha(c, a * 3 / 4), 3 + r); }
    if (r >= 3) for (int i = 0; i < 20; i++) { float ph = fmodf(t * 0.9f + i * 0.17f, 1.f); elemParticle(4, cx + (i - 10) * 26 + sinf(t * 3 + i) * 10, cy + 260 - ph * 520, t, 3 + (i % 3), (int)(230 * sinf(ph * 3.14159f))); }
    if (r >= 4) { for (int s = -1; s <= 1; s += 2) { float w = 36 * (1 - k * 0.4f); gfx.gradH(cx + s * 300 - w, 0, w, SCR_H, alpha(c, 0), alpha(c, (int)(150 * (1 - k)))); gfx.gradH(cx + s * 300, 0, w, SCR_H, alpha(c, (int)(150 * (1 - k))), alpha(c, 0)); } gfx.star(cx, cy, 80 + 160 * k, alpha(C(255, 255, 255), a / 2), 8); }
    if (r >= 5) for (int arm = 0; arm < 3; arm++) for (int i = 0; i < 26; i++) { float ang = arm * 2.0944f + i * 0.22f + t * 3, rr = 20 + i * 11 * (0.4f + k); gfx.circle(cx + cosf(ang) * rr, cy + sinf(ang) * rr * 0.7f, 5 - i * 0.14f, alpha(i % 2 ? c : C(255, 220, 120), (int)(220 * (1 - k * 0.6f)))); }
    if (r >= 6) for (int i = 0; i < 3; i++) { float kk = clampv(k * 1.3f - i * 0.15f, 0.f, 1.f); for (int j = 0; j < 36; j++) { float ang = j * 0.1745f; float hue = fmodf(j / 36.f + t, 1.f); Col rc = C((int)(127 + 127 * sinf(hue * 6.28f)), (int)(127 + 127 * sinf(hue * 6.28f + 2.1f)), (int)(127 + 127 * sinf(hue * 6.28f + 4.2f))); gfx.circle(cx + cosf(ang) * (40 + 520 * kk), cy + sinf(ang) * (40 + 400 * kk), 5, alpha(rc, (int)(200 * (1 - kk)))); } }
}
void drawPullCard(const Sm::Pull& p, float cx, float cy, float s, float t, bool full) {
    Col rc = rarFx(p.rarity); float w = 300 * s, h = 420 * s; gfx.rrect(cx - w / 2 - 4, cy - h / 2 - 4, w + 8, h + 8, 16, alpha(rc, 90)); gfx.rrect(cx - w / 2, cy - h / 2, w, h, 14, C(12, 12, 28, 250)); gfx.grad(cx - w / 2 + 4, cy - h / 2 + 4, w - 8, h * 0.62f, alpha(shade(rc, 0.55f), 230), alpha(shade(rc, 0.1f), 20)); gfx.rrectLine(cx - w / 2, cy - h / 2, w, h, 14, rc, 4);
    if (p.kind == 0) { const HeroDef& d = DB.heroes[p.id]; gfx.clip(cx - w / 2 + 4, cy - h / 2 + 4, w - 8, h * 0.66f); Pose po; po.t = t; drawHero(d, cx, cy + h * 0.2f, 1.45f * s, po, 0); gfx.unclip();
        drawElemIcon(d.elem, cx - w / 2 + 24 * s, cy - h / 2 + 24 * s, 14 * s); drawClassIcon(d.c, cx + w / 2 - 24 * s, cy - h / 2 + 24 * s, 14 * s, rc);
        if (full) { gfx.textShadow(d.name, cx, cy + h * 0.17f, gfx.fitSize(d.name, 30 * s + 6, w - 20), rc, AL_CENTER); gfx.text(d.title, cx, cy + h * 0.17f + 40, 18, ui::cDim, AL_CENTER); ui::stars(cx - (d.rarity) * 8.8f, cy + h * 0.17f + 76, d.rarity + 1, 7, rc); gfx.text(CLS_NAMES[d.c] + std::string(" - ") + DB.factions[d.fac].shortName, cx, cy + h * 0.17f + 88, 16, ui::cDim, AL_CENTER); } }
    else { const ItemDef& d = DB.items[p.id]; drawItemIcon(d.slot, d.type, cx, cy - h * 0.12f, 150 * s, rc); if (full) { gfx.textShadow(d.name, cx, cy + h * 0.2f, gfx.fitSize(d.name, 26 * s + 4, w - 20), rc, AL_CENTER); gfx.text(SLOT_NAMES[d.slot], cx, cy + h * 0.2f + 34 * s + 4, 18, ui::cDim, AL_CENTER); ui::stars(cx - d.r * 11.f, cy + h * 0.2f + 64 * s, d.r + 1, 8, rc); } }
    if (full) { if (p.dupe) { gfx.text(p.kind == 0 ? strf("Duplicate  +%d shards", p.shards) : (p.ore ? strf("Duplicate -> %d ore", p.ore) : "Duplicate"), cx, cy + h / 2 - 22, 17, C(255, 210, 120), AL_CENTER); } else gfx.text("NEW!", cx, cy + h / 2 - 26, 22, ui::cGood, AL_CENTER); if (p.pity) gfx.text("Pity bonus", cx, cy - h / 2 - 22, 16, ui::cGold, AL_CENTER); }
}
static float rf() { return rand() / (float)RAND_MAX; }
static float easeOut(float t) { t = clampv(t, 0.f, 1.f); return 1 - (1 - t) * (1 - t) * (1 - t); }
static float easeBack(float t) { t = clampv(t, 0.f, 1.f); const float c1 = 1.70158f, c3 = c1 + 1; return 1 + c3 * powf(t - 1, 3) + c1 * powf(t - 1, 2); }
static const char* RAR_BANNER[7] = {"COMMON", "UNCOMMON", "RARE", "EPIC", "LEGENDARY", "MYTHIC", "ASCENDED"};
struct Spark { float x, y, vx, vy, life, max, sz; Col c; int kind; };   // kind 0 dot, 1 star, 2 confetti (falls)
struct Reveal : Screen {
    std::vector<Sm::Pull> res; int i = 0; float t = 0, shake = 0, hit = 0, flash = 0; int phase = 0; int maxR = 0; bool tickA = false, tickB = false; std::vector<Spark> sp; std::vector<char> landed, orbLit; bool overlay() const override { return true; }
    void enter() override { for (auto& p : res) maxR = std::max(maxR, p.rarity); landed.assign(res.size(), 0); orbLit.assign(res.size(), 0); Audio::music(MUS_SUMMON); Audio::play(SFX_ORB, 0.8f); Audio::play(SFX_CHARGE, 0.5f); }
    void burst(float cx, float cy, int n, Col c, float speed, int kind) { for (int k = 0; k < n && sp.size() < 240; k++) { float ang = rf() * 6.2832f, v = speed * (0.35f + rf() * 0.8f); Col cc = kind == 2 ? C(120 + rand() % 135, 120 + rand() % 135, 120 + rand() % 135) : (rand() % 3 ? c : C(255, 240, 200)); sp.push_back({cx, cy, cosf(ang) * v, sinf(ang) * v - (kind == 2 ? 200.f : 0.f), 0.f, 0.9f + rf() * 0.9f, 2.f + rf() * 4.f, cc, kind}); } }
    void startItem() { phase = 2; t = 0; const Sm::Pull& p = res[i]; int r = p.rarity; Audio::play((Sfx)(SFX_SUMMON + clampv(r, 0, 6)), 0.7f); if (r >= 4) Audio::play(SFX_BOOM, 0.5f); if (r >= 5) Audio::play(SFX_ULT, 0.35f);
        shake = r >= 3 ? 0.25f + 0.05f * r : 0.f; hit = r >= 4 ? 0.3f : (r >= 3 ? 0.16f : 0.f); flash = 1.f; Col c = rarFx(r); burst(SCR_W / 2.f, 350, 14 + r * 16, c, 260 + r * 70, 1); if (r >= 4) burst(SCR_W / 2.f, 200, 40 + (r - 4) * 30, c, 380, 2); }
    void update(float dtRaw) override {
        float dt = dtRaw * (hit > 0 ? 0.3f : 1.f); hit = std::max(0.f, hit - dtRaw); t += dt; shake = std::max(0.f, shake - dtRaw); flash = std::max(0.f, flash - dtRaw * 2.5f);
        for (auto& q : sp) { q.life += dt; q.x += q.vx * dt; q.y += q.vy * dt; if (q.kind == 2) { q.vy += 420 * dt; q.vx *= 0.99f; } else { q.vx *= 0.985f; q.vy *= 0.985f; } } sp.erase(std::remove_if(sp.begin(), sp.end(), [](const Spark& q) { return q.life >= q.max; }), sp.end());
        float chargeT = res.size() > 1 ? 2.3f : 1.7f;
        if (phase == 0) { float k = t / chargeT; if (rand() % 100 < 55 && sp.size() < 200) { float ang = rf() * 6.2832f, rr = 420 + rf() * 120; Col c = k > 0.55f ? rarFx(maxR) : C(255, 255, 255); sp.push_back({SCR_W / 2.f + cosf(ang) * rr, 380 + sinf(ang) * rr * 0.6f, -cosf(ang) * rr * 1.5f, -sinf(ang) * rr * 0.9f, 0.f, 0.75f, 2.f + rf() * 3, c, 0}); }
            int n = (int)res.size(); for (int o = 0; o < n; o++) if (!orbLit[o] && k > 0.12f + 0.62f * o / std::max(1, n)) { orbLit[o] = 1; if (n > 1) Audio::play(res[o].rarity >= 3 ? SFX_LEVEL : SFX_MOVE, res[o].rarity >= 3 ? 0.35f : 0.18f); }
            if (!tickA && k > 0.55f) { tickA = true; Audio::play(SFX_CHARGE, 0.45f); }
            shake = std::max(shake, k * k * 0.12f);
            if ((t > chargeT) || (input.pressed(B_A) && t > 0.3f)) { i = 0; startItem(); } return; }
        if (input.pressed(B_X) && phase < 3) { phase = 3; t = 0; return; }
        if (phase == 2) { if (res[i].rarity >= 3 && t > 0.5f && sp.size() < 200 && rand() % 100 < 30) { sp.push_back({SCR_W / 2.f + (rf() - 0.5f) * 420, 560.f, (rf() - 0.5f) * 30, -(60 + rf() * 90), 0.f, 1.6f, 2.f + rf() * 3, rarFx(res[i].rarity), 1}); }
            if (res[i].rarity >= 4 && t > 0.6f && sp.size() < 200 && rand() % 100 < 22) sp.push_back({rf() * SCR_W, -10.f, (rf() - 0.5f) * 60, 80.f, 0.f, 2.6f, 3.f + rf() * 3, C(120 + rand() % 135, 120 + rand() % 135, 120 + rand() % 135), 2});
            if (input.pressed(B_A) && t > 0.45f) { if (i + 1 < (int)res.size()) { i++; startItem(); } else { phase = 3; t = 0; sp.clear(); Audio::play(SFX_COIN, 0.4f); } } return; }
        if (phase == 3 && t > 0.3f && (input.pressed(B_A) || input.pressed(B_B))) { Audio::play(SFX_OK); done = true; }
    }
    void draw() override {
        float sx = shake > 0 ? (float)(rand() % 9 - 4) * shake * 6 : 0, sy = shake > 0 ? (float)(rand() % 9 - 4) * shake * 6 : 0; float cx = SCR_W / 2.f; int n = (int)res.size();
        float zoom = (phase == 2 && res[i].rarity >= 3) ? 1.f + 0.10f * std::max(0.f, 1.f - t / 0.35f) : (phase == 0 ? 1.f + 0.05f * clampv(t / 1.7f, 0.f, 1.f) : 1.f);
        gfx.camera(SCR_W / 2.f, SCR_H / 2.f, zoom, sx, sy); gfx.rect(-60, -60, SCR_W + 120, SCR_H + 120, C(3, 2, 10));
        if (phase == 0) { float chargeT = n > 1 ? 2.3f : 1.7f, k = clampv(t / chargeT, 0.f, 1.f); Col best = rarFx(maxR); Col oc = k > 0.55f ? best : (((int)(t * 14)) % 2 ? C(255, 255, 255) : rarFx((int)(t * 9) % (maxR + 1)));
            for (int g = 4; g >= 1; g--) gfx.circle(cx, 380, 40 + g * 45 * (0.4f + k), alpha(oc, (int)(14 + 18 * k)));
            drawSigil(cx, 420, 120 + 260 * k, t * (2 + 6 * k), 6, 10, k > 0.55f ? best : C(190, 170, 255), 230); drawSigil(cx, 420, 60 + 140 * k, -t * (3 + 6 * k), 4, 6, C(255, 255, 255), 200);
            for (auto& q : sp) { float u = q.life / q.max; gfx.circle(q.x, q.y, q.sz * (0.6f + u), alpha(q.c, (int)(230 * (0.3f + 0.7f * u)))); }
            float orbR = 18 + 60 * k * k + 4 * sinf(t * 18); gfx.circle(cx, 380, orbR * 1.8f, alpha(oc, 50)); gfx.circle(cx, 380, orbR, alpha(oc, 190)); gfx.circle(cx, 380, orbR * 0.55f, alpha(C(255, 255, 255), 230));
            if (n > 1) for (int o = 0; o < n; o++) { float ang = -1.5708f + o * 6.2832f / n, rr = 170 + 40 * k; float ox = cx + cosf(ang) * rr * 1.3f, oy = 400 + sinf(ang) * rr * 0.7f; bool lit = orbLit[o]; Col lc = lit ? rarFx(res[o].rarity) : C(70, 70, 90); if (lit) gfx.circle(ox, oy, 26, alpha(lc, 70)); gfx.circle(ox, oy, 12, lc); if (lit && res[o].rarity >= 3) gfx.ring(ox, oy, 18 + 6 * sinf(t * 10 + o), 2, alpha(C(255, 255, 255), 200)); }
            gfx.text(n > 1 ? "Gathering power..." : "Summoning...", cx, 612, 26, ui::cDim, AL_CENTER); }
        else if (phase == 2) { const Sm::Pull& p = res[i]; Col c = rarFx(p.rarity); int r = p.rarity; float cy = 340;
            for (int g = 5; g >= 1; g--) gfx.circle(cx, cy, 60 + g * 70, alpha(c, 10 + (r >= 3 ? 8 : 3)));
            if (r >= 3) for (int b = 0; b < 14; b++) { float ang = b * 0.4488f + t * 0.35f, w = 18 + (b % 3) * 8; gfx.line(cx + cosf(ang) * 60, cy + sinf(ang) * 60, cx + cosf(ang) * 760, cy + sinf(ang) * 760, alpha(c, 26 + (r >= 5 ? 18 : 0)), w); }
            drawSigil(cx, 560, 220, t, 6, 8, alpha(c, 120), 120); rarityEffect(r, t, cx, cy);
            float unf = easeOut(t / 0.45f), sc = 0.5f + 0.5f * easeBack(t / 0.6f), bob = t > 0.7f ? sinf(app.time * 2.f) * 6.f : 0.f, w = 300 * sc, h = 420 * sc, cyy = cy + bob;
            if (unf < 1.f) { float bw = 8 + 30 * (1 - unf); gfx.rect(cx - bw / 2, cyy - h / 2 - 20, bw, h + 40, alpha(C(255, 255, 255), 230)); gfx.rect(cx - bw * 1.6f, cyy - h / 2 - 20, bw * 3.2f, h + 40, alpha(c, 90)); }
            if (unf > 0.02f) { gfx.clip(cx - w / 2 * unf - 6, cyy - h / 2 - 8, w * unf + 12, h + 16); drawPullCard(p, cx, cyy, sc, app.time, t > 0.5f); gfx.unclip(); }
            if (t > 0.75f && r >= 2) { float u = fmodf((t - 0.75f) / 1.6f, 1.6f); if (u < 1.f) { gfx.clip(cx - w / 2, cyy - h / 2, w, h); float gx = cx - w / 2 - 120 + u * (w + 240); gfx.line(gx, cyy - h / 2, gx + 110, cyy + h / 2, alpha(C(255, 255, 255), (int)(70 * sinf(u * 3.14159f))), 30); gfx.unclip(); } }
            for (auto& q : sp) { float u = q.life / q.max; int al = (int)(230 * (1 - u)); if (q.kind == 1) gfx.star(q.x, q.y, q.sz * 2.2f * (1 - u * 0.5f), alpha(q.c, al), 4); else if (q.kind == 2) gfx.rect(q.x, q.y, q.sz, q.sz * 1.6f, alpha(q.c, al)); else gfx.circle(q.x, q.y, q.sz, alpha(q.c, al)); }
            if (t > 0.25f) { float u = clampv((t - 0.25f) / 0.28f, 0.f, 1.f); float sz = r >= 3 ? 40 + 70 * (1 - easeOut(u)) : 28; int al = (int)(255 * easeOut(u * 1.6f)); float by = 66; if (r >= 4) gfx.gradH(0, by - 4, SCR_W, 60, alpha(c, 0), alpha(c, (int)(60 * u))); gfx.textShadow(RAR_BANNER[clampv(r, 0, 6)], cx, by, sz, alpha(c, al), AL_CENTER); }
            for (int d = 0; d < n; d++) { float dx = cx + (d - (n - 1) / 2.f) * 22; gfx.circle(dx, 660, d == i ? 7 : 4, alpha(rarFx(res[d].rarity), d == i ? 255 : (d < i ? 110 : 190))); }
            if (n > 1) gfx.text(strf("%d / %d", i + 1, n), SCR_W - 24, 20, 22, ui::cDim, AL_RIGHT); }
        else { gfx.textShadow("Summon Results", cx, 22, 40, ui::cGold, AL_CENTER); int cols = n > 5 ? 5 : n; float cw = 190, ch = 270, gx = 14, x0 = (SCR_W - (cols * (cw + gx) - gx)) / 2 + cw / 2, y0 = n > 5 ? 205 : 335; int newN = 0, shards = 0, ore = 0;
            for (int k = 0; k < n; k++) { const Sm::Pull& p = res[k]; newN += !p.dupe; shards += p.shards; ore += p.ore; float a = clampv((t - k * 0.075f) / 0.5f, 0.f, 1.f); int rr = k / cols, c = k % cols; float ex = x0 + c * (cw + gx), ey = y0 + rr * (ch + 10); float e = easeBack(a); float px = cx + (ex - cx) * e, py = 360 + (ey - 360) * e; Col rc = rarFx(p.rarity);
                if (a >= 1 && !landed[k]) { landed[k] = 1; burst(ex, ey, 6 + p.rarity * 4, rc, 150 + p.rarity * 30, 1); if (k < 12) Audio::play(p.rarity >= 3 ? SFX_COIN : SFX_MOVE, p.rarity >= 3 ? 0.35f : 0.15f); }
                if (a <= 0.f) continue; float s = 0.3f + 0.32f * easeOut(a * 1.1f);
                if (p.rarity >= 3 && a >= 1) { float pul = 0.5f + 0.5f * sinf(app.time * 3 + k); gfx.rrect(ex - 100, ey - 138, 200, 276, 18, alpha(rc, (int)(40 + 50 * pul))); if (p.rarity == maxR) for (int b = 0; b < 8; b++) { float ang = b * 0.785f + app.time * 0.6f; gfx.line(ex, ey, ex + cosf(ang) * 150, ey + sinf(ang) * 150, alpha(rc, 38), 12); } }
                drawPullCard(p, px, py, s, app.time, false); if (a >= 1) { std::string nm = pullName(p); gfx.text(nm.size() > 16 ? nm.substr(0, 15) + "." : nm, ex, ey + ch / 2 - 40, 14, rc, AL_CENTER); gfx.text(p.dupe ? "dupe" : "NEW", ex, ey + ch / 2 - 23, 13, p.dupe ? ui::cDim : ui::cGood, AL_CENTER); } }
            for (auto& q : sp) { float u = q.life / q.max; int al = (int)(230 * (1 - u)); if (q.kind == 1) gfx.star(q.x, q.y, q.sz * 2.f, alpha(q.c, al), 4); else gfx.circle(q.x, q.y, q.sz, alpha(q.c, al)); }
            if (t > 0.9f) { float u = clampv((t - 0.9f) / 0.4f, 0.f, 1.f); std::string line = strf("%d new", newN) + (shards ? strf("   +%d shards", shards) : std::string()) + (ore ? strf("   +%d ore", ore) : std::string()) + "   Best: " + RAR_BANNER[clampv(maxR, 0, 6)]; gfx.text(line, cx, 648, 20, alpha(rarFx(maxR), (int)(255 * u)), AL_CENTER); } }
        if (flash > 0.01f) gfx.rect(-60, -60, SCR_W + 120, SCR_H + 120, alpha(phase == 2 ? rarFx(res[i].rarity) : C(255, 255, 255), (int)(235 * flash * flash)));
        gfx.cameraOff(); ui::hints(phase == 3 ? std::initializer_list<std::pair<Btn, const char*>>{{B_A, "Done"}} : std::initializer_list<std::pair<Btn, const char*>>{{B_A, "Next"}, {B_X, "Skip to summary"}});
    }
};
struct Summon : Screen {
    int tipTopic() const override { return equip ? 5 : 4; }
    bool equip; int tab = 0; float pendT = -1; int pendN = 0; float pressA = 0, pressX = 0; int heroPools[6] = {0, 1, 2, 3, 4, 9}, eqPools[4] = {5, 6, 7, 8}; std::vector<std::string> names;
    int pool() const { return equip ? eqPools[tab] : heroPools[tab]; } int count() const { return equip ? 4 : 6; }
    int facPick() const { auto& m = equip ? G.facEquipPick : G.facPick; auto it = DB.facIdx.find(m); return it == DB.facIdx.end() ? 0 : it->second; }
    void enter() override { Audio::music(MUS_SUMMON); for (int i = 0; i < count(); i++) { std::string n = DB.pools[equip ? eqPools[i] : heroPools[i]].name; size_t p = n.find(" Summon"); if (p == std::string::npos) p = n.find(" Forge"); if (p != std::string::npos) n = n.substr(0, p); names.push_back(n); } }
    void doPull(int n) {
        int p = pool(); if (!Sm::canAfford(p, n)) { ui::toast("Not enough " + std::string(CUR_NAMES[curByName(DB.pools[p].cur)]), ui::cBad); Audio::play(SFX_ERROR, 0.6f); return; }
        auto r = Sm::pull(p, n, DB.pools[p].mode == "faction" ? facPick() : -1); if (r.empty()) { ui::toast("Summon failed", ui::cBad); return; } app.save(); auto* rv = new Reveal; rv->res = r; app.push(rv); }
    void startPull(int n) { int p = pool(); if (!Sm::canAfford(p, n)) { doPull(n); return; } pendT = 0.4f; pendN = n; (n == 1 ? pressA : pressX) = 1.f; Audio::play(SFX_CHARGE, 0.6f); Audio::play(SFX_ORB, 0.5f); }
    void update(float dt) override {
        pressA = std::max(0.f, pressA - dt * 3); pressX = std::max(0.f, pressX - dt * 3);
        if (pendT >= 0) { pendT -= dt; if (pendT < 0) { pendT = -1; doPull(pendN); } return; }
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } if (input.pressed(B_R)) { tab = (tab + 1) % count(); Audio::play(SFX_MOVE); } if (input.pressed(B_L)) { tab = (tab + count() - 1) % count(); Audio::play(SFX_MOVE); }
        const PoolDef& P = DB.pools[pool()]; if (P.mode == "faction") { int f = facPick(); if (input.pressed(B_DOWN) || input.pressed(B_RIGHT)) f = (f + 1) % (int)DB.factions.size(); if (input.pressed(B_UP) || input.pressed(B_LEFT)) f = (f + (int)DB.factions.size() - 1) % (int)DB.factions.size(); if (!equip && DB.factions[f].id == "ledger") f = (input.pressed(B_DOWN) || input.pressed(B_RIGHT)) ? 0 : (int)DB.factions.size() - 2;   /* the Ledger Pantheon has its own banner */
            (equip ? G.facEquipPick : G.facPick) = DB.factions[f].id; }
        if (P.mode == "limited" && !equip) { int d = (input.pressed(B_RIGHT) ? 1 : 0) - (input.pressed(B_LEFT) ? 1 : 0); if (d && Sm::bannersUnlocked() > 1) { Sm::stepBanner(d); Audio::play(SFX_MOVE); } }
        if (input.pressed(B_A)) startPull(1); if (input.pressed(B_X)) startPull(P.cost10 > 0 ? 10 : 1); if (input.pressed(B_Y)) app.push(makeOdds(pool())); if (input.pressed(B_SELECT)) app.push(makeHistory());
        if (input.pressed(B_START) && equip) { G.set.autoConvert ^= 1; ui::toast(G.set.autoConvert ? "Duplicates auto-convert to ore" : "Duplicates kept", ui::cGold); }
    }
    void draw() override {
        int p = pool(); const PoolDef& P = DB.pools[p]; ui::background(app.time, -1, 0.25f); ui::header(equip ? "Forge" : "Summoning", names[tab]); ui::resBar(true); if (equip) ui::tabs(names, tab, 290, 70, 760, 38); else ui::tabs(names, tab, 150, 70, 980, 38);
        Col c = rarFx(equip ? 3 : (tab >= 3 ? 5 : (tab == 1 ? 3 : 2))); float chg = pendT >= 0 ? 1.f - pendT / 0.4f : 0.f; float cs = app.time * 0.7f + chg * chg * 8.f; gfx.camera(SCR_W / 2.f, SCR_H / 2.f, 1.f + 0.06f * chg, chg > 0 ? (float)(rand() % 5 - 2) * chg * 2 : 0, chg > 0 ? (float)(rand() % 5 - 2) * chg * 2 : 0);
        drawSigil(SCR_W / 2.f, 420, 230 + 30 * chg, cs, 3 + tab * 2, 8, alpha(c, 220), 190); drawSigil(SCR_W / 2.f, 420, 140 + 20 * chg, -cs * 1.6f, 5, 6, C(255, 255, 255), 130); gfx.cameraOff();
        for (int i = 0; i < 24; i++) { float ph = fmodf(app.time * (14 + i % 5 * 5) + i * 31, 380); float px = SCR_W / 2.f + sinf(app.time * 0.6f + i * 1.3f) * (160 + i * 6) * (1 - 0.7f * chg), py = 560 - ph; elemParticle(4, px, py, app.time, 3, 120 + (int)(100 * chg)); }
        float pul = 5 * sinf(app.time * 2), orbR = 54 + pul + 70 * chg * chg; for (int g = 3; g >= 1; g--) gfx.circle(SCR_W / 2.f, 360, orbR * (1.0f + g * 0.55f), alpha(c, 16 + 10 * (4 - g)));
        gfx.circle(SCR_W / 2.f, 360, orbR, alpha(c, 130 + (int)(100 * chg))); gfx.circle(SCR_W / 2.f, 360, 34 + 26 * chg, alpha(C(255, 255, 255), 190)); for (int o = 0; o < 4; o++) { float ang = app.time * (1.4f + o * 0.35f) + o * 1.57f; gfx.circle(SCR_W / 2.f + cosf(ang) * (orbR + 18), 360 + sinf(ang) * (orbR + 18) * 0.5f, 4, alpha(C(255, 255, 255), 220)); }
        if (chg > 0.7f) gfx.rect(0, 0, SCR_W, SCR_H, alpha(C(255, 255, 255), (int)(200 * (chg - 0.7f) / 0.3f)));
        gfx.textShadow(P.name, SCR_W / 2.f, 122, 36, ui::cGold, AL_CENTER); gfx.wrap(P.desc, 340, 166, 600, 18, ui::cDim, 23, 3);
        // odds strip
        auto od = Sm::effectiveOdds(p); float x = 40, y = 540; for (int r = 6; r >= 0; r--) { if (od[r] <= 0.0001) continue; Col rc = ui::rar(r); gfx.rrect(x, y, 160, 26, 6, shade(rc, 0.3f)); gfx.text(strf("%s %.2f%%", DB.bal.rarNames[r].substr(0, 3).c_str(), od[r]), x + 80, y + 2, 17, rc, AL_CENTER); x += 168; if (x > 1100) break; }
        // pity
        float py = 330; for (size_t k = 0; k < P.pity.size(); k++) { int left = Sm::pityLeft(p, (int)k); int need = std::max(1, P.pity[k].n); float fr = clampv(1.f - left / (float)need, 0.f, 1.f); bool ft = P.pity[k].feat || P.pity[k].r < 0; Col rc = ft ? C(255, 215, 90) : ui::rar(P.pity[k].r); gfx.text(ft ? strf("Featured hero in %d", left) : strf("%s guaranteed in %d", DB.bal.rarNames[clampv(P.pity[k].r, 0, (int)DB.bal.rarNames.size() - 1)].c_str(), left), 40, py + k * 38, 19, rc); ui::bar(40, py + k * 38 + 25, 230, 7, fr, rc); if (left <= 5) gfx.text("SOON!", 280, py + k * 38 + 20, 14, C(255, 230, 120)); }
        py += (P.pity.empty() ? 0 : (float)P.pity.size() * 38 - 70) ; if (P.tenMin > 0) gfx.text(strf("10-pull: at least one %s or better", DB.bal.rarNames[P.tenMin].c_str()), 40, py + 70, 17, ui::cGood);
        if (P.mode == "faction") { int f = facPick(); gfx.rrect(SCR_W - 330, 180, 290, 70, 10, C(14, 14, 30, 230)); gfx.rrectLine(SCR_W - 330, 180, 290, 70, 10, fromArr(DB.factions[f].color), 3); gfx.text("Faction (D-pad)", SCR_W - 185, 184, 16, ui::cDim, AL_CENTER); gfx.text(DB.factions[f].name, SCR_W - 185, 208, 22, fromArr(DB.factions[f].color), AL_CENTER); }
        if (P.mode == "limited" && !equip) { int fh = Sm::featuredHero(); if (fh >= 0) { gfx.rrect(SCR_W - 330, 180, 290, 360, 10, C(14, 14, 30, 230)); gfx.rrectLine(SCR_W - 330, 180, 290, 360, 10, ui::cGold, 3); gfx.text(strf("Banner %d / %d  %s", Sm::bannerSel() + 1, Sm::bannersUnlocked(), Sm::bannersUnlocked() > 1 ? "<  >" : ""), SCR_W - 185, 186, 18, ui::cGold, AL_CENTER); Pose po; po.t = app.time; gfx.clip(SCR_W - 326, 210, 282, 250); drawHero(DB.heroes[fh], SCR_W - 185, 440, 1.5f, po); gfx.unclip(); gfx.text(DB.heroes[fh].name, SCR_W - 185, 470, 22, ui::rar(DB.heroes[fh].rarity), AL_CENTER); gfx.text("boosted odds", SCR_W - 185, 494, 16, ui::cGood, AL_CENTER); int nb = Sm::bannersUnlocked(); gfx.text(nb < Sm::bannerCount() ? strf("Next banner: clear stage %d", Sm::bannerUnlockStage(nb)) : "All banners unlocked", SCR_W - 185, 516, 15, ui::cDim, AL_CENTER); } }
        // buttons
        int c1 = curByName(P.cur); float by = 620; for (int k = 0; k < 2; k++) { int n = k == 0 ? 1 : 10; if (k == 1 && P.cost10 <= 0) continue; float bx = SCR_W / 2.f - 270 + k * 280; bool ok = Sm::canAfford(p, n); float pr = k == 0 ? pressA : pressX; if (ok) gfx.rrect(bx - 5 - 6 * pr, by - 25 - 6 * pr, 270 + 12 * pr, 66 + 12 * pr, 15, alpha(ui::cGold, (int)(30 + 25 * sinf(app.time * 3 + k) + 120 * pr))); gfx.rrect(bx, by - 20, 260, 56, 12, ok ? C(80, 60, 20, 240) : C(40, 30, 40, 220)); gfx.rrectLine(bx, by - 20, 260, 56, 12, ok ? ui::cGold : ui::cDim, 3);
            gfx.text(n == 1 ? "Summon x1" : "Summon x10", bx + 16, by - 14, 22, ui::cText); ui::cost(c1, Sm::cost(p, n), bx + 244, by + 8, 20, false); ui::glyph(k == 0 ? B_A : B_X, bx + 20, by + 26, 9); }
        if (P.mode == "limited" && !equip) ui::hints({{B_A, "x1"}, {B_X, "x10"}, {B_LEFT, "Banner"}, {B_Y, "Odds"}, {B_L, "Pool"}, {B_R, "Pool"}, {B_B, "Back"}}); else ui::hints({{B_A, "x1"}, {B_X, "x10"}, {B_Y, "Odds"}, {B_SELECT, "History"}, {B_L, "Pool"}, {B_R, "Pool"}, {B_B, "Back"}}); if (equip) gfx.text(G.set.autoConvert ? "START: auto-convert dupes ON" : "START: auto-convert dupes OFF", SCR_W - 24, 640, 15, ui::cDim, AL_RIGHT);
    }
};
struct Odds : Screen {
    int pool = 0; bool overlay() const override { return true; }
    void update(float) override { if (input.pressed(B_B) || input.pressed(B_A) || input.pressed(B_Y)) { Audio::play(SFX_BACK); done = true; } }
    void draw() override {
        gfx.rect(0, 0, SCR_W, SCR_H, C(0, 0, 0, 200)); ui::panel(180, 80, 920, 560, ui::cGold, 248); const PoolDef& P = DB.pools[pool]; gfx.textShadow(P.name + " - Drop Rates", SCR_W / 2.f, 96, 32, ui::cGold, AL_CENTER); auto od = Sm::effectiveOdds(pool); float y = 154;
        for (int r = 6; r >= 0; r--) { Col rc = ui::rar(r); gfx.text(DB.bal.rarNames[r], 220, y, 22, rc); ui::bar(400, y + 4, 480, 18, (float)(od[r] / 100.0 * 4), rc); gfx.text(strf("%.3f%%", od[r]), 1060, y, 22, ui::cText, AL_RIGHT); y += 34; }
        y += 8; gfx.text("Guarantees (pity):", 220, y, 20, ui::cGold); y += 30; for (size_t k = 0; k < P.pity.size(); k++) { bool ft = P.pity[k].feat || P.pity[k].r < 0; gfx.text(ft ? strf("The featured hero is guaranteed within %d pulls. Currently %d pulls left.", P.pity[k].n, Sm::pityLeft(pool, (int)k)) : strf("A %s or better is guaranteed within %d pulls. Currently %d pulls left.", DB.bal.rarNames[clampv(P.pity[k].r, 0, (int)DB.bal.rarNames.size() - 1)].c_str(), P.pity[k].n, Sm::pityLeft(pool, (int)k)), 220, y, 18, ui::cText); y += 26; }
        if (P.tenMin > 0) { gfx.text(strf("Every 10-pull contains at least one %s or better.", DB.bal.rarNames[P.tenMin].c_str()), 220, y, 18, ui::cGood); y += 26; } gfx.text("Duplicates become hero shards (heroes) or enhancement ore (equipment). Odds shown are the exact rates used.", 220, y + 6, 16, ui::cDim);
        ui::hints({{B_B, "Close"}}); }
};
struct History : Screen {
    Pager pg; void update(float) override { if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } pg.sel = ui::nav(pg.sel, (int)G.history.size(), 1); pg.fix((int)G.history.size(), 1, 13); }
    void draw() override {
        ui::background(app.time, -1, 0.4f); ui::header("Summon History", strf("%d recorded", (int)G.history.size())); ui::panel(40, 76, 1200, 590, ui::cLine, 200); if (G.history.empty()) gfx.text("No summons yet.", 70, 120, 24, ui::cDim);
        for (int r = 0; r < 13; r++) { int i = pg.top + r; if (i >= (int)G.history.size()) break; const HistEntry& h = G.history[i]; float y = 88 + r * 43; Col rc = ui::rar(h.rarity); gfx.rrect(52, y, 1176, 38, 6, i == pg.sel ? C(60, 50, 24, 230) : C(22, 22, 40, 200)); gfx.rrect(52, y, 6, 38, 3, rc);
            std::string nm = h.kind == 0 ? DB.heroes[h.id].name : DB.items[h.id].name; gfx.text(nm, 74, y + 6, 22, rc); gfx.text(DB.bal.rarNames[h.rarity], 540, y + 8, 18, rc); gfx.text(DB.pools[h.pool].name, 700, y + 8, 18, ui::cDim); if (h.dupe) gfx.text("duplicate", 1010, y + 8, 18, ui::cDim);
            i64 ago = std::max<i64>(0, nowSec() - h.ts); gfx.text(ago < 90 ? "just now" : (ago < 5400 ? strf("%lldm ago", (long long)ago / 60) : (ago < 129600 ? strf("%lldh ago", (long long)ago / 3600) : strf("%lldd ago", (long long)ago / 86400))), 1216, y + 8, 17, ui::cDim, AL_RIGHT); }
        ui::hints({{B_UP, "Scroll"}, {B_B, "Back"}});
    }
};
}
Screen* makeSummon(bool equip) { auto* s = new Summon; s->equip = equip; return s; }
Screen* makeOdds(int pool) { auto* s = new Odds; s->pool = clampv(pool, 0, (int)DB.pools.size() - 1); return s; }
Screen* makeHistory() { return new History; }
