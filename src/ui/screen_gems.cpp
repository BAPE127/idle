// Genesis Gems: the ten shards of the Worldheart, one guarded by each kingdom's ruler. Recovering one grants a permanent bonus.
#include "ui.h"
namespace {
void drawGem(float cx, float cy, float r, Col c, bool lit, float t) {
    Col dark = lit ? shade(c, 0.45f) : C(40, 40, 58), mid = lit ? c : C(62, 62, 84), hi = lit ? lerpC(c, C(255, 255, 255), 0.65f) : C(84, 84, 108);
    if (lit) { gfx.circle(cx, cy, r * (1.35f + 0.06f * sinf(t * 2.5f)), alpha(c, 28)); }
    float top[8] = {cx - r * 0.7f, cy - r * 0.35f, cx - r * 0.35f, cy - r, cx + r * 0.35f, cy - r, cx + r * 0.7f, cy - r * 0.35f};
    gfx.poly(top, 4, mid);
    gfx.tri(cx - r * 0.7f, cy - r * 0.35f, cx + r * 0.7f, cy - r * 0.35f, cx, cy + r, dark);
    gfx.tri(cx - r * 0.7f, cy - r * 0.35f, cx - r * 0.12f, cy - r * 0.35f, cx - r * 0.2f, cy + r * 0.55f, mid);
    gfx.tri(cx - r * 0.35f, cy - r, cx, cy - r * 0.35f, cx - r * 0.7f, cy - r * 0.35f, hi);
    gfx.line(cx - r * 0.7f, cy - r * 0.35f, cx + r * 0.7f, cy - r * 0.35f, alpha(C(255, 255, 255), lit ? 160 : 50), 1.5f);
    if (lit) gfx.star(cx + r * 0.45f, cy - r * 0.6f, r * 0.2f, C(255, 255, 255), 4);
}
struct Gems : Screen {
    int sel = 0;
    void update(float) override {
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; }
        int n = DB.bal.kingdoms; int o = sel;
        if (input.rep(B_RIGHT)) sel = (sel + 1) % n; if (input.rep(B_LEFT)) sel = (sel + n - 1) % n;
        if (input.rep(B_DOWN)) sel = (sel + 5) % n; if (input.rep(B_UP)) sel = (sel + n - 5) % n;
        if (o != sel) Audio::play(SFX_MOVE, 0.7f);
    }
    void draw() override {
        ui::background(app.time, sel, 0.35f); int have = R::gemsCollected(); ui::header("Genesis Gems", strf("%d / %d recovered", have, DB.bal.kingdoms)); ui::resBar();
        for (int i = 0; i < DB.bal.kingdoms; i++) {
            const RegionDef& r = DB.regions[i]; bool lit = i < have, s = i == sel; float x = 54 + (i % 5) * 238, y = 96 + (i / 5) * 150, w = 222, h = 138; Col ac = fromArr(r.accent);
            ui::panel(x, y, w, h, s ? ui::cGold : (lit ? ac : ui::cLine), s ? 240 : 200);
            drawGem(x + 34, y + 48, 20, ac, lit, app.time); gfx.text(lit ? r.gem : "???", x + 66, y + 10, 14, lit ? ui::cGold : ui::cDim);
            gfx.text(DB.factions[i].shortName, x + 66, y + 34, 14, lit ? ui::cText : ui::cDim); gfx.text(lit ? "Recovered" : strf("Stage %d-%d", i + 1, STAGES_PER_REGION), x + 66, y + 58, 15, lit ? ui::cGood : ui::cBad);
            std::vector<std::string> ml = ui::modLines(r.gemMods, 2); for (size_t k = 0; k < ml.size(); k++) gfx.text(ml[k], x + 14, y + 94 + k * 20, 15, lit ? ui::cGood : ui::cDim);
        }
        const RegionDef& r = DB.regions[sel]; float px = 54, py = 410, pw = 1172, ph = 210; ui::panel(px, py, pw, ph, fromArr(r.accent), 225);
        bool lit = sel < have; gfx.textShadow(lit ? r.gem : "Unknown Gem", px + 24, py + 14, 32, ui::cGold); gfx.text(strf("%s   -   guarded by %s", r.kingdom.c_str(), DB.enemies[r.bossIdx].name.c_str()), px + 24, py + 56, 20, ui::cDim);
        gfx.wrap(lit ? r.gemLore : r.lore, px + 24, py + 92, pw - 48, 21, ui::cText, 28, 3);
        std::string total; { Mods m; for (int g = 0; g < have; g++) m.add(DB.regions[g].gemMods); auto ml = ui::modLines(m, 6); for (size_t k = 0; k < ml.size(); k++) total += (k ? ",  " : "") + ml[k]; }
        { std::string tb_ = have ? "Total bonus: " + total : "Defeat each kingdom's guardian to recover its gem."; gfx.text(tb_, px + 24, py + ph - 40, gfx.fitSize(tb_, 18, pw - 48), ui::cGood); }
        ui::hints({{B_UP, "Select"}, {B_B, "Back"}});
    }
};
}
Screen* makeGems() { return new Gems; }
