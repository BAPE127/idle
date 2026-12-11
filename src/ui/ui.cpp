#include "ui.h"
App app;
namespace ui {
Col cText = Col{240, 236, 225, 255}, cDim = Col{150, 150, 170, 255}, cGold = Col{240, 200, 90, 255}, cGood = Col{110, 225, 130, 255}, cBad = Col{240, 95, 95, 255}, cPanel = Col{18, 18, 36, 255}, cLine = Col{70, 70, 110, 255};
Col rar(int r) { auto& a = DB.bal.rarColors[clampv(r, 0, 6)]; return C(a[0], a[1], a[2]); }
Col elem(int e) { Col cs[6] = {C(255, 120, 50), C(70, 160, 255), C(90, 200, 90), C(255, 230, 70), C(255, 250, 200), C(170, 90, 230)}; return cs[clampv(e, 0, 5)]; }
Col fac(int f) { return fromArr(DB.factions[clampv(f, 0, (int)DB.factions.size() - 1)].color); }
std::string heroTitle(const HeroDef& d) { return d.name; }
std::string statStr(const std::string& k, float v) { if (k == "start_energy") return strf("+%d", (int)v); return strf("%+.1f%%", v * 100); }

void background(float t, int region, float dark) {
    Col top = C(14, 14, 40), bot = C(42, 24, 68);
    if (region >= 0) { top = shade(fromArr(DB.regions[region].sky), 0.8f); bot = shade(fromArr(DB.regions[region].ground), 0.9f); }
    gfx.grad(0, 0, SCR_W, SCR_H, top, bot);
    Col ac = region >= 0 ? fromArr(DB.regions[region].accent) : C(200, 160, 255);
    for (int i = 0; i < 26; i++) { float sp = 8 + (i % 5) * 5; float x = fmodf(i * 211.f + t * sp * 0.4f, SCR_W + 40) - 20, y = fmodf(i * 97.f + t * sp, SCR_H); float tw = 0.5f + 0.5f * sinf(t * 2 + i); gfx.circle(x, SCR_H - y, 1.5f + (i % 3), alpha(ac, 40 + (int)(60 * tw))); }
    float hz = SCR_H * 0.66f; gfx.grad(0, hz, SCR_W, SCR_H - hz, alpha(shade(bot, 0.6f), 255), shade(bot, 0.3f));
    for (int i = 0; i < 6; i++) { float bx = i * 260 - 40 + sinf(t * 0.1f + i) * 6; float bh = 70 + (i * 53 % 90); float p[8] = {bx, hz, bx + 90, hz - bh, bx + 180, hz, bx, hz}; gfx.poly(p, 3, shade(top, 0.5f)); }
    if (dark > 0) gfx.rect(0, 0, SCR_W, SCR_H, C(0, 0, 0, (int)(255 * dark)));
}
void panel(float x, float y, float w, float h, Col accent, int a) { gfx.rrect(x + 3, y + 4, w, h, 12, C(0, 0, 0, 110)); gfx.rrect(x, y, w, h, 12, C(18, 18, 38, a)); gfx.rrectLine(x, y, w, h, 12, alpha(accent, 200), 2); gfx.rrect(x + 3, y + 3, w - 6, 5, 3, alpha(accent, 40)); }
void header(const std::string& title, const std::string& sub) { gfx.grad(0, 0, SCR_W, 62, C(8, 8, 20, 245), C(18, 14, 36, 230)); gfx.rect(0, 62, SCR_W, 2, alpha(cGold, 180)); gfx.textShadow(title, 28, 12, 34, cGold); if (!sub.empty()) { float sx = 28 + gfx.textW(title, 34) + 18, room = 900 - sx, sz = 20; std::string t = sub;   // keep the subtitle clear of the currency bar (shrink, then truncate)
        if (gfx.textW(t, sz) > room) sz = std::max(14.f, sz * room / gfx.textW(t, sz)); while (t.size() > 6 && gfx.textW(t, sz) > room) { t.resize(t.size() - 4); t += "..."; } gfx.text(t, sx, 24 + (20 - sz) / 2, sz, cDim); } }
void glyph(Btn b, float x, float y, float r) {
    const char* nm[] = {"^", "v", "<", ">", "A", "B", "X", "Y", "L", "R", "ST", "SE", "L2", "R2"}; Col cs[] = {cDim, cDim, cDim, cDim, C(90, 200, 110), C(230, 90, 90), C(90, 150, 240), C(240, 200, 70), C(150, 150, 190), C(150, 150, 190), C(190, 190, 210), C(190, 190, 210), C(150, 150, 190), C(150, 150, 190)};
    if (b == B_L || b == B_R || b == B_START || b == B_SELECT || b == B_L2 || b == B_R2) { float w = r * 2.5f; gfx.rrect(x - w / 2, y - r * 0.8f, w, r * 1.6f, r * 0.7f, cs[b]); gfx.text(nm[b], x, y - r * 0.55f, r * 1.2f, C(20, 20, 30), AL_CENTER); }
    else { gfx.circle(x, y, r, cs[b]); gfx.text(nm[b], x, y - r * 0.62f, r * 1.3f, C(15, 15, 25), AL_CENTER); }
}
void hints(std::initializer_list<std::pair<Btn, const char*>> h) {
    gfx.grad(0, SCR_H - 40, SCR_W, 40, C(8, 8, 20, 200), C(8, 8, 20, 245)); float x = 24;
    for (auto& p : h) { float gw = (p.first >= B_L ? 34.f : 26.f); glyph(p.first, x + gw / 2, SCR_H - 20, 12); x += gw + 6; gfx.text(p.second, x, SCR_H - 32, 20, cText); x += gfx.textW(p.second, 20) + 26; }
}
void curIcon(int c, float x, float y, float s) {
    Col cs[] = {C(255, 210, 60), C(120, 200, 255), C(190, 110, 255), C(230, 220, 190), C(110, 190, 255), C(255, 150, 200), C(200, 170, 120), C(255, 190, 110), C(180, 190, 200), C(255, 140, 90), C(255, 240, 160), C(250, 210, 90), C(170, 90, 220), C(100, 200, 100), C(220, 150, 60), C(240, 240, 255), C(60, 200, 200), C(255, 120, 255)};
    Col col = cs[clampv(c, 0, 17)]; float r = s / 2;
    if (c >= C_ESS0 && c <= C_ESS11) { int fi = c - C_ESS0; if (fi < (int)DB.factions.size()) col = C(DB.factions[fi].color[0], DB.factions[fi].color[1], DB.factions[fi].color[2]); }   // each essence wears its faction colour
    else if (c == C_CRYSTALS) col = C(120, 230, 255);
    if (c == C_GOLD) { gfx.circle(x, y, r, shade(col, 0.7f)); gfx.circle(x, y, r * 0.75f, col); gfx.rect(x - r * 0.12f, y - r * 0.5f, r * 0.24f, r, shade(col, 0.7f)); }
    else if (c == C_GEMS) { gfx.quad(x - r * 0.7f, y - r * 0.2f, x, y - r, x + r * 0.7f, y - r * 0.2f, x, y + r, col); gfx.tri(x - r * 0.7f, y - r * 0.2f, x + r * 0.7f, y - r * 0.2f, x, y - r * 0.5f, lerpC(col, C(255, 255, 255), 0.5f)); }
    else if (c == C_EXP) { gfx.rrect(x - r * 0.8f, y - r * 0.8f, r * 1.6f, r * 1.6f, 3, col); gfx.rect(x - r * 0.5f, y - r * 0.4f, r, 2, C(30, 50, 90)); gfx.rect(x - r * 0.5f, y, r * 0.8f, 2, C(30, 50, 90)); }
    else if (c == C_SCROLL_STD || c == C_SCROLL_ADV || c == C_SIGIL) { gfx.rrect(x - r * 0.6f, y - r, r * 1.2f, r * 2, 4, col); gfx.circle(x, y, r * 0.35f, shade(col, 0.5f)); gfx.rect(x - r * 0.8f, y - r, r * 1.6f, 3, shade(col, 0.6f)); gfx.rect(x - r * 0.8f, y + r - 3, r * 1.6f, 3, shade(col, 0.6f)); }
    else if (c == C_TOK_EQUIP || c == C_TOK_EQUIP_ADV) { gfx.circle(x, y, r, shade(col, 0.6f)); gfx.circle(x, y, r * 0.78f, col); drawWeaponIcon("sword", x, y, s * 0.7f, shade(col, 0.4f)); }
    else if (c == C_ORE) { float p[10] = {x - r, y + r * 0.6f, x - r * 0.5f, y - r * 0.7f, x + r * 0.2f, y - r, x + r, y - r * 0.1f, x + r * 0.6f, y + r * 0.7f}; gfx.poly(p, 5, col); }
    else if (c == C_STONES) { gfx.circle(x, y, r * 0.9f, shade(col, 0.6f)); gfx.star(x, y, r * 0.8f, col, 4); }
    else if (c == C_PRESTIGE) { gfx.star(x, y, r, col, 6); }
    else if (c == C_SOUL) { gfx.circle(x, y, r * 0.9f, alpha(col, 70)); gfx.quad(x, y - r, x + r * 0.62f, y, x, y + r, x - r * 0.62f, y, col); gfx.quad(x, y - r, x + r * 0.62f, y, x, y, x - r * 0.25f, y - r * 0.3f, C(255, 255, 255, 150)); }
    else if (c == C_ESS11) { gfx.rrect(x - r * 0.75f, y - r * 0.9f, r * 1.5f, r * 1.8f, 3, shade(col, 0.55f)); gfx.rrect(x - r * 0.6f, y - r * 0.75f, r * 1.2f, r * 1.5f, 2, col); for (int i = 0; i < 3; i++) gfx.rect(x - r * 0.4f, y - r * 0.4f + i * r * 0.4f, r * 0.8f, 2, shade(col, 0.45f)); gfx.rect(x - r * 0.75f, y - r * 0.9f, r * 0.2f, r * 1.8f, shade(col, 0.4f)); }
    else if (c >= C_ESS0 && c <= C_ESS10) { gfx.circle(x, y, r * 0.85f, shade(col, 0.6f)); gfx.circle(x, y, r * 0.55f, col); gfx.circle(x - r * 0.15f, y - r * 0.2f, r * 0.15f, C(255, 255, 255, 180)); }
    else { gfx.star(x, y, r, col, 8); }
}
void cost(int c, i64 need, float x, float y, float size, bool left) {
    bool ok = G.cur[c] >= need; std::string s = fmtNum((double)need); float w = gfx.textW(s, size) + size * 1.2f; float sx = left ? x : x - w; curIcon(c, sx + size * 0.5f, y + size * 0.55f, size * 0.95f); gfx.text(s, sx + size * 1.2f, y, size, ok ? cText : cBad);
}
void resBar(bool all) {
    int list[] = {C_GOLD, C_EXP, C_GEMS, C_SCROLL_STD, C_SCROLL_ADV, C_TOK_EQUIP}; float x = 920;
    int n = all ? 6 : 3; { float tw = 20; for (int i = 0; i < n; i++) tw += gfx.textW(fmtNum((double)G.cur[list[i]]), 21) + 40; gfx.grad(SCR_W - tw, 0, tw, 38, C(6, 6, 16, 235), C(14, 12, 28, 210)); } x = SCR_W - 18; for (int i = n - 1; i >= 0; i--) { std::string s = fmtNum((double)G.cur[list[i]]); float w = gfx.textW(s, 21) + 34; x -= w; curIcon(list[i], x + 12, 20, 20); gfx.text(s, x + 28, 7, 21, cText); x -= 6; }
}
void bar(float x, float y, float w, float h, float f, Col c, Col bg) { gfx.rrect(x, y, w, h, h / 2, bg); f = clampv(f, 0.f, 1.f); if (f > 0.01f) { gfx.rrect(x, y, std::max(h, w * f), h, h / 2, c); gfx.rrect(x + 2, y + 1, std::max(h - 4, w * f - 4), h * 0.35f, h / 4, C(255, 255, 255, 50)); } }
struct Toast { std::string s; Col c; float t; }; static std::vector<Toast> toasts;
void toast(const std::string& s, Col c) { toasts.push_back({s, c, 2.6f}); if (toasts.size() > 4) toasts.erase(toasts.begin()); }
void drawToasts(float dt) { float y = 78; for (size_t i = 0; i < toasts.size();) { Toast& t = toasts[i]; t.t -= dt; if (t.t <= 0) { toasts.erase(toasts.begin() + i); continue; } float a = clampv(t.t * 3, 0.f, 1.f); float w = gfx.textW(t.s, 22) + 40; gfx.rrect(SCR_W / 2 - w / 2, y, w, 38, 10, C(10, 10, 24, (int)(235 * a))); gfx.rrectLine(SCR_W / 2 - w / 2, y, w, 38, 10, alpha(t.c, (int)(220 * a)), 2); gfx.text(t.s, SCR_W / 2, y + 7, 22, alpha(t.c, (int)(255 * a)), AL_CENTER); y += 44; i++; } }
void stars(float x, float y, int n, float r, Col c) { for (int i = 0; i < n; i++) gfx.star(x + i * r * 2.1f, y, r, c, 5); }
void rarityBadge(float x, float y, int r, float w) { Col c = rar(r); gfx.rrect(x, y, w, 24, 6, shade(c, 0.35f)); gfx.rrectLine(x, y, w, 24, 6, c, 2); gfx.text(DB.bal.rarNames[r], x + w / 2, y + 2, 18, c, AL_CENTER); }
void tabs(const std::vector<std::string>& names, int sel, float x, float y, float w, float h) {
    float tw = w / names.size(); for (size_t i = 0; i < names.size(); i++) { bool s = (int)i == sel; gfx.rrect(x + i * tw + 2, y, tw - 4, h, 8, s ? C(70, 55, 20, 240) : C(24, 24, 44, 220)); gfx.rrectLine(x + i * tw + 2, y, tw - 4, h, 8, s ? cGold : cLine, 2); gfx.text(names[i], x + i * tw + tw / 2, y + h / 2 - 11, 20, s ? cGold : cDim, AL_CENTER); }
}
void card(const HeroDef& d, int owned, int level, float x, float y, float w, float h, bool sel, float t, bool dim) {
    Col rc = rar(d.rarity); gfx.rrect(x, y, w, h, 8, C(14, 14, 28, 235)); gfx.grad(x + 3, y + 3, w - 6, h * 0.6f, alpha(shade(rc, 0.5f), 200), alpha(shade(rc, 0.12f), 30));
    drawPortrait(d, x + 4, y + 4, w - 8, h - 36, !owned, t + d.idx);
    gfx.rrect(x, y + h - 32, w, 32, 6, C(8, 8, 18, 230)); gfx.text(d.name.size() > 15 ? d.name.substr(0, 14) + "." : d.name, x + w / 2, y + h - 31, 15, owned ? cText : cDim, AL_CENTER);
    if (owned) gfx.text(strf("Lv %d", level), x + w / 2, y + h - 17, 14, cGold, AL_CENTER); else gfx.text("Not owned", x + w / 2, y + h - 17, 14, cDim, AL_CENTER);
    gfx.rrectLine(x, y, w, h, 8, sel ? C(255, 255, 255) : rc, sel ? 4 : 2); drawElemIcon(d.elem, x + 15, y + 15, 10); drawClassIcon(d.c, x + w - 15, y + 15, 10, rc);
    stars(x + 8, y + h - 44, d.rarity + 1, 4.5f, rc); (void)dim;
}
void bigText(const std::string& s, float x, float y, float size, Col c, Align a) { gfx.textShadow(s, x, y, size, c, a); }
void statRow(const std::string& l, const std::string& v, float x, float y, float w, Col c, float size) { gfx.text(l, x, y, size, cDim); gfx.text(v, x + w, y, size, c, AL_RIGHT); }
int nav(int sel, int count, int cols, bool wrap) {
    int s = sel; if (count <= 0) return 0;
    if (input.rep(B_RIGHT)) { if (s + 1 < count) s++; else if (wrap) s = 0; }
    if (input.rep(B_LEFT)) { if (s > 0) s--; else if (wrap) s = count - 1; }
    if (input.rep(B_DOWN)) { if (s + cols < count) s += cols; else if (wrap) s = s % cols; else if (cols > 1 && (s / cols) < (count - 1) / cols) s = count - 1; }
    if (input.rep(B_UP)) { if (s - cols >= 0) s -= cols; else if (wrap) s = count - 1; }
    if (s != sel) Audio::play(SFX_MOVE, 0.7f); return s;
}
std::string prettyDesc(std::string s) {
    static const std::pair<const char*, const char*> rep[] = {{"atk_pct", "ATK"}, {"hp_pct", "HP"}, {"def_pct", "DEF"}, {"spd_pct", "SPD"}, {"cdmg", "Crit damage"}, {"heal_pow", "healing power"}, {"dmg_red", "damage reduction"}, {"energy_gain", "energy gain"}, {"start_energy", "starting energy"}, {"skill_dmg", "skill damage"}, {"ult_dmg", "ultimate damage"}, {"stun_ch", "stun chance"}, {"bleed_ch", "bleed chance"}, {"lifesteal", "lifesteal"}, {"crit", "crit chance"}, {"pen", "armor pierce"}, {"multi", "multi-hit"}};
    for (auto& r : rep) { size_t p = 0; std::string k = r.first; while ((p = s.find(k, p)) != std::string::npos) { bool ok = (p == 0 || !isalpha((unsigned char)s[p - 1])) && (p + k.size() >= s.size() || !(isalpha((unsigned char)s[p + k.size()]) || s[p + k.size()] == '_')); if (ok) { s.replace(p, k.size(), r.second); p += strlen(r.second); } else p += k.size(); } } return s; }
std::vector<std::string> modLines(const Mods& m, int maxLines) {
    static const char* nm[M_COUNT] = {"Max HP", "Attack", "Defense", "Speed", "Crit chance", "Crit damage", "Healing power", "Damage reduction", "Lifesteal", "Energy gain", "Start energy", "Skill damage", "Ultimate damage", "Armor pierce", "Dodge", "Multi-hit", "Stun chance", "Bleed chance", "Accuracy", "Resistance"};
    std::vector<std::string> out; for (int i = 0; i < M_COUNT && (int)out.size() < maxLines; i++) if (fabsf(m.v[i]) > 1e-4f) out.push_back(i == M_START_ENERGY || i == M_ACC || i == M_RES ? strf("+%d %s", (int)m.v[i], nm[i]) : strf("%+.1f%% %s", m.v[i] * 100, nm[i])); return out; }
std::string costLine(const R::Cost& c, int fac) {
    std::string s; auto add = [&](const char* n, int64_t v) { if (v > 0) { if (!s.empty()) s += ", "; s += strf("%s %s", n, fmtNum((double)v).c_str()); } };
    add("Gold", c.gold); add("EXP", c.exp); add("Shards", c.shards); add("Stones", c.stones); add(fac >= 0 ? DB.factions[fac].shortName.c_str() : "Essence", c.ess); add("Crystals", c.crystals); add("Ore", c.ore); return s; }
void particles(float t, Col c, float cx, float cy, float r, int n) { for (int i = 0; i < n; i++) { float a = t * (0.6f + (i % 4) * 0.2f) + i * 6.283f / n, rr = r * (0.5f + 0.5f * sinf(t * 1.3f + i * 1.7f)); gfx.circle(cx + cosf(a) * rr, cy + sinf(a) * rr * 0.6f, 2 + (i % 3), alpha(c, 90 + (int)(100 * sinf(t * 3 + i)))); } }
}

// ------------------------------------------------------------------ app
void App::push(Screen* s) { st.emplace_back(s); s->enter(); }
void App::pop() { if (!st.empty()) st.pop_back(); if (!st.empty()) st.back()->resume(); }
void App::replaceTop(Screen* s) { if (!st.empty()) st.pop_back(); push(s); }
void App::popTo(int depth) { while ((int)st.size() > depth) st.pop_back(); if (!st.empty()) st.back()->resume(); }
void App::save(bool manual) { G.lastWall = nowSec(); if (!io.save(G, true)) { LOGF("SAVE FAILED"); ui::toast("Save failed!", ui::cBad); } else if (manual) ui::toast("Game saved", ui::cGood); }
bool g_noTips = false;   // set for scripted/dev runs so screenshots and tests are not interrupted
void App::frame(float dt) {
    time += dt; clockT += dt; saveT += dt; G.playSec += 0;   // playSec accumulated below in whole seconds
    static float secAcc = 0; secAcc += dt; while (secAcc >= 1) { secAcc -= 1; G.playSec++; R::idleAdvance(1.0); }
    if (saveT > 30) { saveT = 0; save(); }
    if (st.empty()) { running = false; return; }
    Screen* top = st.back().get(); top->age += dt; top->update(dt);
    // remove finished screens
    for (size_t i = 0; i < st.size();) { if (st[i]->done) { bool wasTop = i + 1 == st.size(); st.erase(st.begin() + i); if (wasTop && !st.empty()) st.back()->resume(); } else i++; }
    if (st.empty()) { running = false; return; }
    if (!g_noTips && !st.empty() && G.cleared < 20 && !G.flags.count("tips_off")) { Screen* t = st.back().get(); int tp = t->tipTopic(); if (tp >= 0 && t->age > 0.3f && !t->overlay()) { std::string fl = "tut_" + std::to_string(tp); if (!G.flags.count(fl)) { G.flags.insert(fl); push(makeTutorial(tp, true)); } } }
    int first = (int)st.size() - 1; while (first > 0 && st[first]->overlay()) first--;
    for (int i = first; i < (int)st.size(); i++) { gfx.tlayer = i; st[i]->draw(); }
    gfx.tlayer = 99; ui::drawToasts(dt);
}

// ------------------------------------------------------------------ modals
namespace {
struct Confirm : Screen {
    std::string title, body; std::function<void()> yes; std::string label; bool overlay() const override { return true; }
    void update(float) override { if (input.pressed(B_A)) { Audio::play(SFX_OK); done = true; if (yes) yes(); } else if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; } }
    void draw() override { gfx.rect(0, 0, SCR_W, SCR_H, C(0, 0, 0, 160)); float w = 640, h = 260, x = (SCR_W - w) / 2, y = (SCR_H - h) / 2; ui::panel(x, y, w, h); gfx.textShadow(title, SCR_W / 2.f, y + 18, 30, ui::cGold, AL_CENTER); gfx.wrap(body, x + 30, y + 70, w - 60, 21, ui::cText, 27, 5); ui::glyph(B_A, x + w / 2 - 120, y + h - 34, 13); gfx.text(label, x + w / 2 - 100, y + h - 46, 21, ui::cText); ui::glyph(B_B, x + w / 2 + 40, y + h - 34, 13); gfx.text("Cancel", x + w / 2 + 60, y + h - 46, 21, ui::cText); }
};
struct Message : Screen {
    std::string title; std::vector<std::string> lines; Col accent; bool overlay() const override { return true; }
    void update(float) override { if (input.pressed(B_A) || input.pressed(B_B)) { Audio::play(SFX_OK); done = true; } }
    void draw() override { gfx.rect(0, 0, SCR_W, SCR_H, C(0, 0, 0, 160)); float w = 720, h = 120 + lines.size() * 30; float x = (SCR_W - w) / 2, y = (SCR_H - h) / 2; ui::panel(x, y, w, h, accent); gfx.textShadow(title, SCR_W / 2.f, y + 16, 32, accent, AL_CENTER); for (size_t i = 0; i < lines.size(); i++) gfx.text(lines[i], SCR_W / 2.f, y + 66 + i * 30, 22, ui::cText, AL_CENTER); ui::glyph(B_A, SCR_W / 2.f - 40, y + h - 26, 12); gfx.text("OK", SCR_W / 2.f - 22, y + h - 37, 21, ui::cText); }
};
struct RewardPopup : Screen {
    std::string title; R::Reward rw; std::vector<std::string> extra; std::function<void()> cb; bool overlay() const override { return true; }
    void enter() override { Audio::play(SFX_WIN); }
    void update(float) override { if (age > 0.25f && (input.pressed(B_A) || input.pressed(B_B))) { Audio::play(SFX_OK); done = true; if (cb) cb(); } }
    void draw() override {   // long lists (idle collects pay up to ~20 kinds) flow into two columns so the popup always fits
        gfx.rect(0, 0, SCR_W, SCR_H, C(0, 0, 0, 170)); struct E { int c; std::string v; int item; Col col; }; std::vector<E> es;
        for (auto& p : rw.res) { int c = curByName(p.first); if (c >= 0) es.push_back({c, "+" + fmtNum((double)p.second), 0, ui::cGold}); }
        if (!rw.items.empty()) { int best = 0; for (int i : rw.items) best = std::max(best, DB.items[i].r); es.push_back({-1, strf("%d equipment drop%s", (int)rw.items.size(), rw.items.size() > 1 ? "s" : ""), 1, ui::rar(best)}); }
        int cols = es.size() > 7 ? 2 : 1, per = ((int)es.size() + cols - 1) / cols; float rowH = es.size() > 7 ? 32.f : 36.f, w = cols == 2 ? 940.f : 640.f, h = 100 + extra.size() * 34 + per * rowH + 60, x = (SCR_W - w) / 2, y = std::max(8.f, (SCR_H - h) / 2);
        ui::panel(x, y, w, h); ui::bigText(title, SCR_W / 2.f, y + 14, 38, ui::cGold); float yy = y + 70; for (auto& l : extra) { gfx.text(l, SCR_W / 2.f, yy, 22, ui::cGood, AL_CENTER); yy += 34; }
        float colW = (w - 60) / cols; for (size_t k = 0; k < es.size(); k++) { int cc = (int)k / per, rr = (int)k % per; float cx = x + 30 + cc * colW, ry = yy + rr * rowH; auto& e = es[k];
            if (e.c >= 0) { ui::curIcon(e.c, cx + 20, ry + 13, 26); gfx.text(CUR_NAMES[e.c], cx + 46, ry, 21, ui::cText); gfx.text(e.v, cx + colW - 24, ry, 21, e.col, AL_RIGHT); } else gfx.text(e.v, cx + 46, ry, 21, e.col); }
        ui::glyph(B_A, SCR_W / 2.f - 50, y + h - 26, 12); gfx.text("Collect", SCR_W / 2.f - 30, y + h - 37, 21, ui::cText);
    }
};
}
Screen* makeConfirm(const std::string& t, const std::string& b, std::function<void()> y, const char* l) { auto* s = new Confirm; s->title = t; s->body = b; s->yes = y; s->label = l; return s; }
Screen* makeMessage(const std::string& t, const std::vector<std::string>& l, Col a) { auto* s = new Message; s->title = t; s->lines = l; s->accent = a; return s; }
Screen* makeRewardPopup(const std::string& t, const R::Reward& r, const std::vector<std::string>& e, std::function<void()> d) { auto* s = new RewardPopup; s->title = t; s->rw = r; s->extra = e; s->cb = d; return s; }
