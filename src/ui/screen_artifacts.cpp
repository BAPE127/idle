// Artifacts: 43 fixed relics earned from guardians, hunts, the tower, dungeons and trials.  One per hero; their passives reward specific team builds.
#include "ui.h"
#include "../game/artifacts.h"
namespace {
struct Artifacts : Screen {
    Pager pg; int forHero = -1;   // forHero >= 0: picking an artifact for that hero (A equips and returns)
    static Col rcol(const ArtifactDef& a) { return ui::rar(clampv(a.rarity, 0, 6)); }
    void update(float) override {
        int n = (int)DB.artifacts.size(); int o = pg.sel;
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; }
        pg.sel = ui::nav(pg.sel, n, 1, true); if (input.rep(B_L)) pg.sel = std::max(0, pg.sel - 8); if (input.rep(B_R)) pg.sel = std::min(n - 1, pg.sel + 8);
        pg.fix(n, 1, 11); if (o != pg.sel) Audio::play(SFX_MOVE, 0.7f);
        const ArtifactDef& a = DB.artifacts[pg.sel]; int lv = Art::level(a.id);
        if (input.pressed(B_A)) { if (!lv) { ui::toast("Not found yet - see its source", ui::cBad); return; }
            if (forHero >= 0) { std::string m; if (Art::equip(forHero, a.id, &m)) { Audio::play(SFX_OK); ui::toast(DB.heroes[forHero].name + " now wears " + a.name, ui::cGood); app.save(); done = true; } return; }
            std::string id = a.id; Audio::play(SFX_OK); app.push(makeHeroes(0, [id](int h) { std::string m; if (Art::equip(h, id, &m)) { ui::toast(DB.heroes[h].name + " now wears " + DB.artifacts[DB.artIdx[id]].name, ui::cGood); app.save(); } })); }
        if (input.pressed(B_X) && lv) { std::string m; if (Art::upgrade(a.id, &m)) { Audio::play(SFX_OK); ui::toast(a.name + ": " + m, ui::cGood); app.save(); } else ui::toast(m, ui::cBad); }
        if (input.pressed(B_Y) && lv) { int h = Art::holder(a.id); if (h >= 0) { Art::unequip(h); ui::toast("Unequipped", ui::cText); app.save(); } }
    }
    void draw() override {
        ui::background(app.time, 8, 0.4f); int n = (int)DB.artifacts.size(), have = (int)G.arts.size(); ui::header("Artifacts", strf("%d / %d found", have, n)); ui::resBar();
        ui::panel(40, 96, 540, 530, ui::cLine, 220);
        for (int r = 0; r < 11; r++) { int i = pg.top + r; if (i >= n) break; const ArtifactDef& a = DB.artifacts[i]; int lv = Art::level(a.id); bool s = i == pg.sel; float y = 106 + r * 46;
            if (s) gfx.rrect(48, y, 524, 42, 8, C(80, 60, 20, 230));
            Col c = lv ? rcol(a) : C(80, 80, 100); gfx.circle(70, y + 21, 9, c); gfx.text(lv ? a.name : "???", 92, y + 5, 21, lv ? (s ? ui::cGold : ui::cText) : ui::cDim);
            if (lv) { int h = Art::holder(a.id); gfx.text(strf("Lv%d", lv), 560, y + 5, 19, ui::cGold, AL_RIGHT); if (h >= 0) gfx.text(DB.heroes[h].name, 560, y + 24, 14, ui::cGood, AL_RIGHT); else gfx.text(a.hasPas ? "unequipped" : "stat relic", 560, y + 24, 14, ui::cDim, AL_RIGHT); }
            else gfx.text("locked", 560, y + 12, 17, ui::cDim, AL_RIGHT); }
        if (n > 11) { float th = 500.f * 11 / n, ty = 112 + (500.f - th) * pg.top / std::max(1, n - 11); gfx.rrect(574, ty, 4, th, 2, C(240, 200, 80, 150)); }
        const ArtifactDef& a = DB.artifacts[pg.sel]; int lv = Art::level(a.id); float px = 600, py = 96, pw = 640, ph = 530; ui::panel(px, py, pw, ph, lv ? rcol(a) : ui::cLine, 225);
        if (!lv) { gfx.textShadow("Undiscovered", px + 24, py + 16, 32, ui::cDim); gfx.text("How to find it:", px + 24, py + 70, 20, ui::cDim); gfx.wrap(Art::sourceText(a), px + 24, py + 98, pw - 48, 24, ui::cGold, 26, 3);
            gfx.text(a.hasPas ? "It carries a passive that changes how a team plays." : "A plain stat relic.", px + 24, py + 190, 18, ui::cDim); ui::hints({{B_UP, "Select"}, {B_L, "Page"}, {B_B, "Back"}}); return; }
        gfx.textShadow(a.name, px + 24, py + 14, 32, ui::cGold); ui::rarityBadge(px + pw - 130, py + 20, clampv(a.rarity, 0, 6), 106);
        gfx.text(a.flavor, px + 24, py + 58, 18, ui::cDim); float y = py + 96; float k = Art::scale(lv);
        gfx.text(strf("Level %d / %d    effects x%.1f", lv, Art::MAX_LV, k), px + 24, y, 21, ui::cText); ui::stars(px + pw - 120, y + 12, lv, 9, ui::cGold); y += 34;
        Mods sm; sm.addScaled(a.mods, k); for (auto& l : ui::modLines(sm, 4)) { gfx.text(l, px + 24, y, 20, ui::cGood); y += 26; }
        if (a.hasPas) { y += 8; gfx.text("Passive", px + 24, y, 18, ui::cDim); y += 26; y += gfx.wrap(a.pas.desc, px + 24, y, pw - 48, 21, ui::cText, 28, 6) + 8; }
        y = py + ph - 140; gfx.text("Source: " + Art::sourceText(a), px + 24, y, 17, ui::cDim); y += 26; int h = Art::holder(a.id);
        gfx.text(h >= 0 ? "Worn by " + DB.heroes[h].name : "Not equipped", px + 24, y, 19, h >= 0 ? ui::cGood : ui::cDim); y += 30;
        if (lv < Art::MAX_LV) { R::Cost c = Art::upgradeCost(lv); bool ok = R::canPay(c, -1, -1); gfx.text("Upgrade: " + ui::costLine(c, 0), px + 24, y, 19, ok ? ui::cGood : ui::cBad); } else gfx.text("Maximum level", px + 24, y, 19, ui::cGold);
        ui::hints({{B_UP, "Select"}, {B_A, forHero >= 0 ? "Wear" : "Equip"}, {B_X, "Upgrade"}, {B_Y, "Unequip"}, {B_B, "Back"}});
    }
};
}
Screen* makeArtifacts(int forHero) { auto* s = new Artifacts; s->forHero = forHero; return s; }
