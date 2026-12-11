// Equipment inventory (enhance / dismantle / lock / convert duplicates) and the per-slot equipment picker with comparison.
#include "ui.h"
namespace {
void itemCard(const ItemInst& it, float x, float y, float w, bool showOwner) {
    const ItemDef& d = DB.items[it.def]; Col rc = ui::rar(d.r); gfx.text(d.name, x, y, gfx.fitSize(d.name, 26, w), rc); ui::rarityBadge(x, y + 34, d.r, 110); gfx.text(strf("%s  -  %s", SLOT_NAMES[d.slot], d.type.c_str()), x + 124, y + 36, 18, ui::cDim);
    gfx.text(strf("Enhancement +%d / %d", it.lvl, R::enhanceMax(d)), x, y + 72, 20, ui::cText); if (it.lock) gfx.text("[LOCKED]", x + w, y + 72, 18, ui::cGold, AL_RIGHT);
    auto ml = ui::modLines(R::itemMods(it, false), 8); float yy = y + 104; for (auto& m : ml) { gfx.text(m, x, yy, 19, ui::cGood); yy += 24; }
    Mods fx = d.fx; auto fl = ui::modLines(fx, 4); if (!fl.empty()) { gfx.text("Special", x, yy + 4, 17, ui::cGold); yy += 28; for (auto& m : fl) { gfx.text(m, x, yy, 18, C(255, 220, 140)); yy += 24; } }
    if (!d.desc.empty()) { gfx.wrap(d.desc, x, yy + 6, w, 16, ui::cDim, 20, 4); }
    if (d.facIdx >= 0) gfx.text("Faction set: " + DB.factions[d.facIdx].shortName, x, y + 330, 17, fromArr(DB.factions[d.facIdx].color)); if (d.heroIdx >= 0) gfx.text("Signature of " + DB.heroes[d.heroIdx].name, x, y + 354, 17, ui::cGold);
    if (showOwner && it.owner >= 0) gfx.text("Equipped by " + DB.heroes[it.owner].name, x, y + 380, 18, ui::cGood);
}
struct Equipment : Screen {
    int tipTopic() const override { return 5; }
    int slotF = -1; Pager pg; std::vector<int> list; float msgT = 0; std::string msg; Col msgC = ui::cGood;
    void rebuild() { int keep = pg.sel < (int)list.size() ? list[pg.sel] : -1; list.clear(); for (auto& it : G.inv) if (slotF < 0 || DB.items[it.def].slot == slotF) list.push_back(it.uid);
        std::sort(list.begin(), list.end(), [](int a, int b) { auto *x = R::findItem(a), *y = R::findItem(b); const ItemDef &dx = DB.items[x->def], &dy = DB.items[y->def]; if (dx.r != dy.r) return dx.r > dy.r; if (x->lvl != y->lvl) return x->lvl > y->lvl; return dx.name < dy.name; });
        pg.sel = 0; for (size_t i = 0; i < list.size(); i++) if (list[i] == keep) pg.sel = (int)i; }
    void enter() override { Audio::music(MUS_MENU); rebuild(); } void resume() override { rebuild(); }
    void say(const std::string& s, bool ok) { msg = s; msgC = ok ? ui::cGood : ui::cBad; msgT = 2.4f; }
    void update(float dt) override {
        msgT = std::max(0.f, msgT - dt); if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; }
        if (input.pressed(B_R)) { slotF = slotF + 1 >= SL_COUNT ? -1 : slotF + 1; rebuild(); Audio::play(SFX_MOVE); } if (input.pressed(B_L)) { slotF = slotF < 0 ? SL_COUNT - 1 : slotF - 1; rebuild(); Audio::play(SFX_MOVE); }
        pg.sel = ui::nav(pg.sel, (int)list.size(), 1); pg.fix((int)list.size(), 1, 12);
        if (input.pressed(B_START)) { app.push(makeSummon(true)); return; }
        if (input.pressed(B_SELECT)) { int ore = R::convertDuplicates(); say(ore > 0 ? strf("Converted duplicates into %d ore", ore) : "No unequipped duplicates to convert", ore > 0); rebuild(); return; }
        if (list.empty()) return; ItemInst* it = R::findItem(list[pg.sel]); if (!it) return;
        if (input.pressed(B_A)) { std::string m; bool ok = R::enhance(it->uid, &m); if (ok) { Audio::play(SFX_LEVEL, 0.6f); G.bump("enhances"); } else Audio::play(SFX_ERROR, 0.5f); say(m.empty() ? (ok ? "Enhanced!" : "Cannot enhance") : m, ok); }
        if (input.pressed(B_Y)) { it->lock = !it->lock; say(it->lock ? "Item locked" : "Item unlocked", true); Audio::play(SFX_OK, 0.6f); }
        if (input.pressed(B_X)) { if (it->lock) { say("Unlock the item first", false); Audio::play(SFX_ERROR, 0.5f); } else if (it->owner >= 0) { say("Unequip it first", false); Audio::play(SFX_ERROR, 0.5f); } else { int uid = it->uid; int v = R::dismantleValue(*it); app.push(makeConfirm("Dismantle?", strf("Break this item down for %d enhancement ore?", v), [this, uid, v]() { R::dismantle(uid); G.bump("dismantled"); say(strf("+%d ore", v), true); rebuild(); }, "Dismantle")); } }
    }
    void draw() override {
        ui::background(app.time, -1, 0.4f); ui::header("Equipment", strf("%d items", (int)G.inv.size())); ui::resBar(true);
        gfx.text(slotF < 0 ? "All slots" : SLOT_NAMES[slotF], 28, 72, 22, ui::cGold); gfx.text(strf("Ore %s   Gold %s", fmtNum((double)G.cur[C_ORE]).c_str(), fmtNum((double)G.cur[C_GOLD]).c_str()), 380, 74, 19, ui::cText);
        ui::panel(18, 104, 560, 560, ui::cLine, 190); const int rows = 12; if (list.empty()) gfx.text("No equipment. Summon more at the Forge or win drops.", 40, 140, 20, ui::cDim);
        for (int r = 0; r < rows; r++) { int i = pg.top + r; if (i >= (int)list.size()) break; ItemInst* it = R::findItem(list[i]); if (!it) continue; const ItemDef& d = DB.items[it->def]; float y = 114 + r * 45; bool sel = i == pg.sel; Col rc = ui::rar(d.r);
            gfx.rrect(26, y, 544, 41, 7, sel ? C(70, 58, 24, 235) : C(22, 22, 40, 210)); gfx.rrect(26, y, 6, 41, 3, rc); if (sel) gfx.rrectLine(26, y, 544, 41, 7, ui::cGold, 2); drawItemIcon(d.slot, d.type, 54, y + 21, 30, rc);
            gfx.text(gfx.fit(d.name, 19, 385), 78, y + 2, 19, rc); gfx.text(strf("%s%s", it->lvl ? strf("+%d ", it->lvl).c_str() : "", SLOT_NAMES[d.slot]), 78, y + 22, 14, ui::cDim); if (it->lock) gfx.text("L", 520, y + 10, 18, ui::cGold); if (it->owner >= 0) gfx.text(DB.heroes[it->owner].name.substr(0, 10), 560, y + 10, 15, ui::cGood, AL_RIGHT); }
        if (!list.empty()) { ui::panel(590, 104, 672, 560, ui::cLine, 190); ItemInst* it = R::findItem(list[pg.sel]); if (it) { itemCard(*it, 612, 118, 620, true); R::Cost c = R::enhanceCost(*it); gfx.text(R::enhanceMax(DB.items[it->def]) > it->lvl ? "Enhance cost: " + ui::costLine(c, -1) : "Fully enhanced", 612, 612, 19, R::canPay(c, -1, -1) ? ui::cGood : ui::cBad); } }
        if (msgT > 0) { float w = gfx.textW(msg, 22) + 40; gfx.rrect(SCR_W / 2.f - w / 2, 640, w, 34, 8, C(10, 10, 24, 240)); gfx.text(msg, SCR_W / 2.f, 645, 22, msgC, AL_CENTER); }
        ui::hints({{B_A, "Enhance"}, {B_X, "Dismantle"}, {B_Y, "Lock"}, {B_L, "Slot"}, {B_R, "Slot"}, {B_SELECT, "Convert dupes"}, {B_START, "Forge"}, {B_B, "Back"}});
    }
};
struct Picker : Screen {
    int hero = 0, slot = 0; std::vector<int> list; Pager pg; float msgT = 0; std::string msg;
    void rebuild() { list.clear(); for (auto& it : G.inv) { const ItemDef& d = DB.items[it.def]; if (d.slot == slot && R::itemFits(d, hero)) list.push_back(it.uid); } std::sort(list.begin(), list.end(), [&](int a, int b) { return R::itemScore(*R::findItem(a), hero) > R::itemScore(*R::findItem(b), hero); }); }
    void enter() override { rebuild(); } bool overlay() const override { return true; }
    void update(float dt) override {
        msgT = std::max(0.f, msgT - dt); if (input.pressed(B_B)) { Audio::play(SFX_BACK); done = true; return; } pg.sel = ui::nav(pg.sel, (int)list.size(), 1); pg.fix((int)list.size(), 1, 9);
        if (input.pressed(B_Y)) { R::unequip(hero, slot); msg = "Unequipped"; msgT = 2; Audio::play(SFX_OK, 0.6f); rebuild(); }
        if (input.pressed(B_A) && !list.empty()) { if (R::equip(hero, list[pg.sel])) { Audio::play(SFX_OK); done = true; } else { Audio::play(SFX_ERROR, 0.5f); msg = "Cannot equip this item"; msgT = 2; } } }
    void draw() override {
        gfx.rect(0, 0, SCR_W, SCR_H, C(0, 0, 0, 190)); ui::panel(60, 60, 1160, 600, ui::cGold, 245); gfx.textShadow(strf("%s - %s", DB.heroes[hero].name.c_str(), SLOT_NAMES[slot]), 90, 74, 30, ui::cGold);
        if (list.empty()) gfx.text("You have nothing compatible for this slot.", 90, 140, 22, ui::cDim);
        HeroState& hs = G.heroes[hero]; ItemInst* cur = hs.eq[slot] ? R::findItem(hs.eq[slot]) : nullptr; double curScore = cur ? R::itemScore(*cur, hero) : 0;
        for (int r = 0; r < 9; r++) { int i = pg.top + r; if (i >= (int)list.size()) break; ItemInst* it = R::findItem(list[i]); const ItemDef& d = DB.items[it->def]; float y = 124 + r * 58; bool sel = i == pg.sel; Col rc = ui::rar(d.r); gfx.rrect(80, y, 500, 52, 8, sel ? C(70, 58, 24, 240) : C(22, 22, 40, 220)); if (sel) gfx.rrectLine(80, y, 500, 52, 8, ui::cGold, 2); drawItemIcon(slot, d.type, 114, y + 26, 36, rc);
            gfx.text(gfx.fit(d.name + (it->lvl ? strf(" +%d", it->lvl) : ""), 20, 560), 146, y + 4, 20, rc); double sc = R::itemScore(*it, hero), dl = sc - curScore; gfx.text(it->owner >= 0 && it->owner != hero ? "worn by " + DB.heroes[it->owner].name : (hs.eq[slot] == it->uid ? "equipped" : ""), 146, y + 28, 14, ui::cDim);
            if (hs.eq[slot] != it->uid) gfx.text(strf("%+.0f", dl), 570, y + 14, 20, dl >= 0 ? ui::cGood : ui::cBad, AL_RIGHT); }
        if (!list.empty()) { ItemInst* it = R::findItem(list[pg.sel]); itemCard(*it, 620, 124, 560, true); }
        if (cur && !list.empty()) gfx.text("Current: " + DB.items[cur->def].name, 620, 560, 18, ui::cDim);
        if (msgT > 0) gfx.text(msg, 640, 620, 20, ui::cBad, AL_CENTER); ui::hints({{B_A, "Equip"}, {B_Y, "Unequip"}, {B_B, "Cancel"}});
    }
};
}
Screen* makeEquipment() { return new Equipment; }
Screen* makeEquipPicker(int hero, int slot) { auto* s = new Picker; s->hero = hero; s->slot = slot; return s; }
