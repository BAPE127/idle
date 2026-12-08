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
        if (full) { gfx.textShadow(d.name, cx, cy + h * 0.17f, 30 * s + 6, rc, AL_CENTER); gfx.text(d.title, cx, cy + h * 0.17f + 40, 18, ui::cDim, AL_CENTER); ui::stars(cx - (d.rarity) * 8.8f, cy + h * 0.17f + 76, d.rarity + 1, 7, rc); gfx.text(CLS_NAMES[d.c] + std::string(" - ") + DB.factions[d.fac].shortName, cx, cy + h * 0.17f + 94, 16, ui::cDim, AL_CENTER); } }
    else { const ItemDef& d = DB.items[p.id]; drawItemIcon(d.slot, d.type, cx, cy - h * 0.12f, 150 * s, rc); if (full) { gfx.textShadow(d.name, cx, cy + h * 0.2f, 26 * s + 4, rc, AL_CENTER); gfx.text(SLOT_NAMES[d.slot], cx, cy + h * 0.2f + 34 * s + 4, 18, ui::cDim, AL_CENTER); ui::stars(cx - d.r * 11.f, cy + h * 0.2f + 64 * s, d.r + 1, 8, rc); } }
    if (full) { if (p.dupe) { gfx.text(p.kind == 0 ? strf("Duplicate  +%d shards", p.shards) : (p.ore ? strf("Duplicate -> %d ore", p.ore) : "Duplicate"), cx, cy + h / 2 - 28, 17, C(255, 210, 120), AL_CENTER); } else gfx.text("NEW!", cx, cy + h / 2 - 32, 22, ui::cGood, AL_CENTER); if (p.pity) gfx.text("Pity bonus", cx, cy - h / 2 - 22, 16, ui::cGold, AL_CENTER); }
}
struct Reveal : Screen {
    std::vector<Sm::Pull> res; int i = 0; float t = 0, shake = 0; int phase = 0; int maxR = 0; bool overlay() const override { return true; }
    void enter() override { for (auto& p : res) maxR = std::max(maxR, p.rarity); Audio::music(MUS_SUMMON); Audio::play(SFX_ORB, 0.8f); }
    void startItem() { phase = 2; t = 0; const Sm::Pull& p = res[i]; Audio::play((Sfx)(SFX_SUMMON + clampv(p.rarity, 0, 6)), 0.7f); shake = p.rarity >= 3 ? 0.25f + 0.05f * p.rarity : 0.f; }
    void update(float dt) override {
        t += dt; shake = std::max(0.f, shake - dt); float chargeT = res.size() > 1 ? 1.6f : 1.2f;
        if (phase == 0 && (t > chargeT || input.pressed(B_A))) { if (input.pressed(B_A) && t < 0.3f) return; i = 0; startItem(); return; }
        if (input.pressed(B_X) && phase < 3) { phase = 3; t = 0; return; }
        if (phase == 2 && input.pressed(B_A) && t > 0.25f) { if (i + 1 < (int)res.size()) { i++; startItem(); } else { phase = 3; t = 0; } return; }
        if (phase == 3 && t > 0.3f && (input.pressed(B_A) || input.pressed(B_B))) { Audio::play(SFX_OK); done = true; }
    }
    void draw() override {
        float sx = shake > 0 ? (float)(rand() % 9 - 4) * shake * 6 : 0, sy = shake > 0 ? (float)(rand() % 9 - 4) * shake * 6 : 0; gfx.camera(SCR_W / 2.f, SCR_H / 2.f, 1, sx, sy); gfx.rect(-40, -40, SCR_W + 80, SCR_H + 80, C(3, 2, 10, 252));
        if (phase == 0) { float k = clampv(t / 1.6f, 0.f, 1.f); Col c = rarFx(maxR); drawSigil(SCR_W / 2.f, 400, 120 + 260 * k, t * 2, 6, 10, c, 230); drawSigil(SCR_W / 2.f, 400, 60 + 140 * k, -t * 3, 4, 6, C(255, 255, 255), 200);
            for (int n = 0; n < 40; n++) { float ph = fmodf(t * 0.8f + n * 0.13f, 1.f), ang = n * 2.4f + t; float rr = (1 - ph) * 360; gfx.circle(SCR_W / 2.f + cosf(ang) * rr, 400 + sinf(ang) * rr * 0.45f - 40 * ph, 2 + 3 * ph, alpha(c, (int)(220 * ph))); }
            gfx.circle(SCR_W / 2.f, 360, 20 + 70 * k * k, alpha(c, (int)(60 + 160 * k))); gfx.text("Summoning...", SCR_W / 2.f, 600, 28, ui::cDim, AL_CENTER); }
        else if (phase == 2) { const Sm::Pull& p = res[i]; Col c = rarFx(p.rarity); float cx = SCR_W / 2.f, cy = 350; drawSigil(cx, 560, 220, t, 6, 8, alpha(c, 120), 120); rarityEffect(p.rarity, t, cx, cy);
            float flip = clampv(t / 0.35f, 0.f, 1.f); float sc = 0.4f + 0.6f * (flip * flip * (3 - 2 * flip)); if (t > 0.25f || p.rarity < 2) drawPullCard(p, cx, cy, sc * 1.0f, app.time, t > 0.5f); else gfx.rrect(cx - 120 * sc, cy - 170 * sc, 240 * sc, 340 * sc, 14, alpha(c, 200));
            if (t < 0.12f) gfx.rect(-40, -40, SCR_W + 80, SCR_H + 80, alpha(c, (int)(240 * (1 - t / 0.12f)))); gfx.text(strf("%d / %d", i + 1, (int)res.size()), SCR_W / 2.f, 64, 22, ui::cDim, AL_CENTER); }
        else { gfx.textShadow("Summon Results", SCR_W / 2.f, 30, 40, ui::cGold, AL_CENTER); int n = (int)res.size(); int cols = n > 5 ? 5 : n; float cw = 190, ch = 270, gx = 14, x0 = (SCR_W - (cols * (cw + gx) - gx)) / 2 + cw / 2, y0 = n > 5 ? 210 : 340;
            for (int k = 0; k < n; k++) { float a = clampv((t - k * 0.06f) / 0.25f, 0.f, 1.f); int r = k / cols, c = k % cols; float cx = x0 + c * (cw + gx), cy = y0 + r * (ch + 10); const Sm::Pull& p = res[k]; Col rc = rarFx(p.rarity); gfx.camera(SCR_W / 2.f, SCR_H / 2.f, 1, sx, sy);
                float s = 0.62f * (0.6f + 0.4f * a); drawPullCard(p, cx, cy, s, app.time, false); if (a >= 1) { std::string nm = pullName(p); gfx.text(nm.size() > 16 ? nm.substr(0, 15) + "." : nm, cx, cy + ch / 2 - 40 + 6, 14, rc, AL_CENTER); gfx.text(p.dupe ? "dupe" : "NEW", cx, cy + ch / 2 - 22 + 6, 13, p.dupe ? ui::cDim : ui::cGood, AL_CENTER); } } }
        gfx.cameraOff(); ui::hints(phase == 3 ? std::initializer_list<std::pair<Btn, const char*>>{{B_A, "Done"}} : std::initializer_list<std::pair<Btn, const char*>>{{B_A, "Next"}, {B_X, "Skip to summary"}});
    }
};
struct Summon : Screen {
    bool equip; int tab = 0; int heroPools[5] = {0, 1, 2, 3, 4}, eqPools[4] = {5, 6, 7, 8}; std::vector<std::string> names;
    int pool() const { return equip ? eqPools[tab] : heroPools[tab]; } int count() const { return equip ? 4 : 5; }
    int facPick() const { auto& m = equip ? G.facEquipPick : G.facPick; auto it = DB.facIdx.find(m); return it == DB.facIdx.end() ? 0 : it->second; }
    void enter() override { Audio::music(MUS_SUMMON); for (int i = 0; i < count(); i++) { std::string n = DB.pools[equip ? eqPools[i] : heroPools[i]].name; size_t p = n.find(" Summon"); if (p != std::string::npos) n = n.substr(0, p); names.push_back(n); } }
    void doPull(int n) {
        int p = pool(); if (!Sm::canAfford(p, n)) { ui::toast("Not enough " + std::string(CUR_NAMES[curByName(DB.pools[p].cur)]), ui::cBad); Audio::play(SFX_ERROR, 0.6f); return; }
        auto r = Sm::pull(p, n, DB.pools[p].mode == "faction" ? facPick() : -1); if (r.empty()) { ui::toast("Summon failed", ui::cBad); return; } app.save(); auto* rv = new Reveal; rv->res = r; app.push(rv); }
    void update(float) override {
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } if (input.pressed(B_R)) { tab = (tab + 1) % count(); Audio::play(SFX_MOVE); } if (input.pressed(B_L)) { tab = (tab + count() - 1) % count(); Audio::play(SFX_MOVE); }
        const PoolDef& P = DB.pools[pool()]; if (P.mode == "faction") { int f = facPick(); if (input.pressed(B_DOWN) || input.pressed(B_RIGHT)) f = (f + 1) % (int)DB.factions.size(); if (input.pressed(B_UP) || input.pressed(B_LEFT)) f = (f + (int)DB.factions.size() - 1) % (int)DB.factions.size(); (equip ? G.facEquipPick : G.facPick) = DB.factions[f].id; }
        if (input.pressed(B_A)) doPull(1); if (input.pressed(B_X)) doPull(P.cost10 > 0 ? 10 : 1); if (input.pressed(B_Y)) app.push(makeOdds(pool())); if (input.pressed(B_SELECT)) app.push(makeHistory());
        if (input.pressed(B_START) && equip) { G.set.autoConvert ^= 1; ui::toast(G.set.autoConvert ? "Duplicates auto-convert to ore" : "Duplicates kept", ui::cGold); }
    }
    void draw() override {
        int p = pool(); const PoolDef& P = DB.pools[p]; ui::background(app.time, -1, 0.25f); ui::header(equip ? "Forge" : "Summoning", names[tab]); ui::resBar(true); ui::tabs(names, tab, 300, 70, 680, 38);
        Col c = rarFx(equip ? 3 : (tab >= 3 ? 5 : (tab == 1 ? 3 : 2))); gfx.camera(SCR_W / 2.f, SCR_H / 2.f, 1); drawSigil(SCR_W / 2.f, 420, 230, app.time * 0.7f, 3 + tab * 2, 8, alpha(c, 220), 190); drawSigil(SCR_W / 2.f, 420, 140, -app.time * 1.1f, 5, 6, C(255, 255, 255), 130); gfx.cameraOff();
        for (int i = 0; i < 24; i++) elemParticle(4, SCR_W / 2.f + sinf(app.time * 0.6f + i * 1.3f) * (160 + i * 6), 560 - fmodf(app.time * (14 + i % 5 * 5) + i * 31, 380), app.time, 3, 120);
        gfx.circle(SCR_W / 2.f, 360, 54 + 5 * sinf(app.time * 2), alpha(c, 110)); gfx.circle(SCR_W / 2.f, 360, 34, alpha(C(255, 255, 255), 180));
        gfx.textShadow(P.name, SCR_W / 2.f, 122, 36, ui::cGold, AL_CENTER); gfx.wrap(P.desc, 340, 166, 600, 18, ui::cDim, 23, 3);
        // odds strip
        auto od = Sm::effectiveOdds(p); float x = 40, y = 540; for (int r = 6; r >= 0; r--) { if (od[r] <= 0.0001) continue; Col rc = ui::rar(r); gfx.rrect(x, y, 160, 26, 6, shade(rc, 0.3f)); gfx.text(strf("%s %.2f%%", DB.bal.rarNames[r].substr(0, 3).c_str(), od[r]), x + 80, y + 2, 17, rc, AL_CENTER); x += 168; if (x > 1100) break; }
        // pity
        float py = 330; for (size_t k = 0; k < P.pity.size(); k++) { int left = Sm::pityLeft(p, (int)k); gfx.text(strf("%s guaranteed in %d", DB.bal.rarNames[P.pity[k].r].c_str(), left), 40, py + k * 26, 19, ui::rar(P.pity[k].r)); }
        if (P.tenMin > 0) gfx.text(strf("10-pull: at least one %s or better", DB.bal.rarNames[P.tenMin].c_str()), 40, py + 70, 17, ui::cGood);
        if (P.mode == "faction") { int f = facPick(); gfx.rrect(SCR_W - 330, 180, 290, 70, 10, C(14, 14, 30, 230)); gfx.rrectLine(SCR_W - 330, 180, 290, 70, 10, fromArr(DB.factions[f].color), 3); gfx.text("Faction (D-pad)", SCR_W - 185, 184, 16, ui::cDim, AL_CENTER); gfx.text(DB.factions[f].name, SCR_W - 185, 208, 22, fromArr(DB.factions[f].color), AL_CENTER); }
        if (P.mode == "limited" && !equip) { int fh = Sm::featuredHero(); if (fh >= 0) { gfx.rrect(SCR_W - 330, 180, 290, 360, 10, C(14, 14, 30, 230)); gfx.rrectLine(SCR_W - 330, 180, 290, 360, 10, ui::cGold, 3); gfx.text("This week's feature", SCR_W - 185, 186, 18, ui::cGold, AL_CENTER); Pose po; po.t = app.time; gfx.clip(SCR_W - 326, 210, 282, 250); drawHero(DB.heroes[fh], SCR_W - 185, 440, 1.5f, po); gfx.unclip(); gfx.text(DB.heroes[fh].name, SCR_W - 185, 470, 22, ui::rar(DB.heroes[fh].rarity), AL_CENTER); gfx.text("boosted odds", SCR_W - 185, 500, 16, ui::cGood, AL_CENTER); } }
        // buttons
        int c1 = curByName(P.cur); float by = 620; for (int k = 0; k < 2; k++) { int n = k == 0 ? 1 : 10; if (k == 1 && P.cost10 <= 0) continue; float bx = SCR_W / 2.f - 270 + k * 280; bool ok = Sm::canAfford(p, n); gfx.rrect(bx, by - 20, 260, 56, 12, ok ? C(80, 60, 20, 240) : C(40, 30, 40, 220)); gfx.rrectLine(bx, by - 20, 260, 56, 12, ok ? ui::cGold : ui::cDim, 3);
            gfx.text(n == 1 ? "Summon x1" : "Summon x10", bx + 16, by - 14, 22, ui::cText); ui::cost(c1, Sm::cost(p, n), bx + 244, by + 8, 20, false); ui::glyph(k == 0 ? B_A : B_X, bx + 20, by + 26, 9); }
        ui::hints({{B_A, "x1"}, {B_X, "x10"}, {B_Y, "Odds"}, {B_SELECT, "History"}, {B_L, "Pool"}, {B_R, "Pool"}, {B_B, "Back"}}); if (equip) gfx.text(G.set.autoConvert ? "START: auto-convert dupes ON" : "START: auto-convert dupes OFF", SCR_W - 24, 640, 15, ui::cDim, AL_RIGHT);
    }
};
struct Odds : Screen {
    int pool = 0; bool overlay() const override { return true; }
    void update(float) override { if (input.pressed(B_B) || input.pressed(B_A) || input.pressed(B_Y)) { Audio::play(SFX_BACK); done = true; } }
    void draw() override {
        gfx.rect(0, 0, SCR_W, SCR_H, C(0, 0, 0, 200)); ui::panel(180, 80, 920, 560, ui::cGold, 248); const PoolDef& P = DB.pools[pool]; gfx.textShadow(P.name + " - Drop Rates", SCR_W / 2.f, 96, 32, ui::cGold, AL_CENTER); auto od = Sm::effectiveOdds(pool); float y = 154;
        for (int r = 6; r >= 0; r--) { Col rc = ui::rar(r); gfx.text(DB.bal.rarNames[r], 220, y, 22, rc); ui::bar(400, y + 4, 480, 18, (float)(od[r] / 100.0 * 4), rc); gfx.text(strf("%.3f%%", od[r]), 1060, y, 22, ui::cText, AL_RIGHT); y += 34; }
        y += 8; gfx.text("Guarantees (pity):", 220, y, 20, ui::cGold); y += 30; for (size_t k = 0; k < P.pity.size(); k++) { gfx.text(strf("A %s or better is guaranteed within %d pulls%s. Currently %d pulls left.", DB.bal.rarNames[P.pity[k].r].c_str(), P.pity[k].n, P.pity[k].feat ? " (the featured hero)" : "", Sm::pityLeft(pool, (int)k)), 220, y, 18, ui::cText); y += 26; }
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
