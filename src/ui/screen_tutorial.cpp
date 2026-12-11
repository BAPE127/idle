#include "ui.h"
// How to Play: paged lessons (first-run intro, one-time contextual tips, and a topic browser under Menu).
namespace {
enum Vis { V_NONE, V_CONTROLS, V_ELEMENTS, V_TURNBAR, V_STEPS };
struct Page { std::string title; std::vector<std::string> lines; Vis vis = V_NONE; };
struct Topic { const char* name; std::vector<Page> pages; };

const std::vector<Topic>& topics() {
    static const std::vector<Topic> T = {
        {"Welcome", {
            {"Welcome, Summoner", {"Ten kingdoms each guard a Genesis Gem. Recover them by defeating each kingdom's guardian.",
                                   "Build a team of up to five heroes and push the campaign, 400 stages in three acts.",
                                   "Your heroes keep earning gold, EXP and materials while you are away. Collect them any time with Y on the home screen."}},
            {"Controls", {}, V_CONTROLS},
            {"Your first steps", {}, V_STEPS},
        }},
        {"Battle", {
            {"Turn order", {"Every hero and enemy has Speed. Speed fills a turn meter, and whoever fills it first acts next.",
                            "The TURN bar at the top shows who acts next. Skills that move the turn meter, boost Speed or stun are very strong."}, V_TURNBAR},
            {"Your turn", {"D-pad picks a skill, A confirms, then choose a target. Skills have cooldowns, shown on the button.",
                           "Defend guards you and gains energy. Heroes also gain energy by attacking and being hit.",
                           "At 100 energy the Ultimate unlocks. It hits hardest and plays a short cinematic."}},
            {"Battle controls", {"X inspects any unit's stats and effects. Y changes speed (1x, 2x, 3x). R fast-forwards animations.",
                                 "START toggles Auto-battle (good for farming stages you already beat). SELECT turns cinematics on or off.",
                                 "B retreats. If you lose, the defeat screen tells you what went wrong, such as no healer or a bad element match."}},
        }},
        {"Elements and Effects", {
            {"Elements", {"Fire beats Nature. Nature beats Water and Storm. Water beats Fire. Storm beats Water.",
                          "Light and Dark beat each other. An advantage boosts damage and accuracy; a disadvantage weakens you.",
                          "The target list shows who you have an advantage against."}, V_ELEMENTS},
            {"Buffs and debuffs", {"Buffs help: Attack Up, Shield, Regeneration, Counterattack, Damage Immunity and more. Debuffs hurt: Poison, Burn, Bleed, Stun, Freeze, Sleep, Fear and more.",
                                   "Stunned, frozen or sleeping units lose their turn. Poison, burn and bleed deal damage over time.",
                                   "Accuracy against Resistance decides whether a debuff lands. Bring cleansers for your team and debuffers for tough bosses."}},
        }},
        {"Heroes and Growth", {
            {"Making heroes stronger", {"Level up with EXP and gold on the hero's Upgrade tab (A: +1 level, X: +10).",
                                        "Ascend to raise the level cap and stats. It costs hero shards, stones, your kingdom's essence and gold.",
                                        "Awaken (from Ascension 6) with crystals to boost the ultimate. Prestige (Rebirth) resets levels for permanent stats."}},
            {"Shortages", {"Short on hero shards? Soul Dust fills the gap 1 for 1. You earn it from idle time, the campaign, the tower and boss hunts.",
                           "Short on one kingdom's essence? Other kingdoms' essence converts at 2 for 1.",
                           "Stones, essence and crystals come from the campaign, tower, trials and boss hunts."}},
        }},
        {"Summoning", {
            {"Calling heroes", {"Scrolls summon heroes. Premium and Featured summons use Aether Gems. A 10-pull always includes a better hero.",
                                "Pity counters guarantee a Legendary or better after enough pulls. The Odds screen (Y) shows every rate.",
                                "Duplicates give hero shards plus Soul Dust and essence."}},
            {"Featured banners", {"Each Legendary+ hero has a permanent banner on the Featured tab. Press LEFT or RIGHT to pick one.",
                                  "New banners unlock as you clear campaign stages. Half of the pulls at that rarity are the featured hero.",
                                  "Each banner keeps its own pity counter, so switching banners never wastes your progress."}},
        }},
        {"Gear and Artifacts", {
            {"Equipment", {"Heroes wear weapons and armor. Equip them in the Equipment screen or a hero's Equipment tab.",
                           "Auto-Equip picks the best gear for you. Gear comes from the Forge, stages and trials.",
                           "Enhance gear with ore. Extra copies can be dismantled into ore."}},
            {"Artifacts", {"Each hero can hold one artifact. It gives small stats plus a passive that depends on your team, such as having a healer.",
                           "Guardians and boss hunts drop them. Find them under Menu > Artifacts.",
                           "Some stages carry rules (for example reduced healing). The stage screen lists them, so plan your team."}},
        }},
        {"Team Building", {
            {"Building a team", {"A good team has a tank, a healer and damage dealers. The team screen (SELECT) shows missing roles in red.",
                                 "Matching kingdoms give bonuses at 3, 4 and 5 heroes. Some class pairs also give bonuses.",
                                 "Front and back rows matter. Try different formations, and save up to five teams."}},
        }},
        {"Modes and Idle", {
            {"Other ways to play", {"Tower: climb floors. Arena: endless waves. Boss Hunts: tough bosses for gems and materials.",
                                    "Faction Trials need heroes from one kingdom. Dungeons give crystals, stones and essence.",
                                    "The Ledger Realm is an always-open accounting dungeon of 24 levels. It pays Ledger Seals, used on the Ledger tab of the summon screen.",
                                    "Daily tasks and the login calendar give extra rewards."}},
            {"Idle rewards", {"You earn rewards even when the game is closed, up to a storage cap (12 hours to start; Eternity perks raise it).",
                              "Collect with Y on the home screen. Better campaign progress means faster idle rewards.",
                              "Use auto-battle to farm cleared stages while you do something else."}},
        }},
        {"World Map", {
            {"The world", {"Each kingdom is a location on the map. Move with the D-pad and press A to travel to its chapter.",
                           "Beat a kingdom's guardian to recover its Genesis Gem. Each gem permanently strengthens your whole roster.",
                           "After stage 160 the kingdoms return corrupted (Act II). Press Y to switch between Act I and Act II. At stage 320 the Outer Reaches open."}},
        }},
    };
    return T;
}
const int TOPIC_WORLD = 8;

struct Tutorial : Screen {
    int topic, pg = 0; bool browse, contextual, picking; int sel = 0;
    Tutorial(int t, bool ctx) : topic(t), browse(t < 0), contextual(ctx), picking(t < 0) { topic = clampv(t, 0, (int)topics().size() - 1); }
    bool overlay() const override { return true; }
    void enter() override { Audio::play(SFX_OK, 0.6f); }
    const Topic& tp() const { return topics()[topic]; }
    void update(float) override {
        int nT = (int)topics().size();
        if (picking) {
            if (input.pressed(B_B) || input.pressed(B_START)) { Audio::play(SFX_BACK); done = true; return; }
            sel = ui::nav(sel, nT, 1, true);
            if (input.pressed(B_A)) { Audio::play(SFX_OK); topic = sel; pg = 0; picking = false; }
            if (input.pressed(B_X)) { if (G.flags.count("tips_off")) G.flags.erase("tips_off"); else G.flags.insert("tips_off"); Audio::play(SFX_MOVE); }
            return;
        }
        int n = (int)tp().pages.size();
        if (input.pressed(B_RIGHT) && pg + 1 < n) { pg++; Audio::play(SFX_MOVE); }
        if (input.pressed(B_LEFT) && pg > 0) { pg--; Audio::play(SFX_MOVE); }
        if (input.pressed(B_A)) { if (pg + 1 < n) { pg++; Audio::play(SFX_MOVE); } else if (browse) { picking = true; Audio::play(SFX_BACK); } else { Audio::play(SFX_OK); done = true; } }
        if (input.pressed(B_B)) { Audio::play(SFX_BACK); if (browse) picking = true; else done = true; }
        if (contextual && input.pressed(B_Y)) { G.flags.insert("tips_off"); ui::toast("Tips turned off. Re-enable in Menu > How to Play.", ui::cGold); done = true; }
    }
    void visual(Vis v, float x, float y, float w) {
        float t = app.time;
        if (v == V_CONTROLS) {
            struct R_ { Btn b; const char* a; } rows[] = {{B_UP, "D-pad: move and choose"}, {B_A, "Confirm / open"}, {B_B, "Back / cancel"}, {B_X, "Extra actions (shown at the bottom of each screen)"}, {B_L, "L / R: switch tabs and pools"}, {B_START, "START: menu (save, settings, how to play)"}, {B_SELECT, "SELECT: edit your team"}};
            for (int i = 0; i < 7; i++) { float yy = y + i * 44; ui::glyph(rows[i].b, x + 24, yy + 18, 16); gfx.text(rows[i].a, x + 64, yy + 4, 23, ui::cText); }
        } else if (v == V_STEPS) {
            const char* st[] = {"Open the World Map and win Stage 1.", "Summon new heroes with your free scrolls.", "Level up your heroes on the Heroes screen.", "Forge or equip gear for your team.", "Collect idle rewards with Y on the home screen."};
            for (int i = 0; i < 5; i++) { float yy = y + i * 50; gfx.circle(x + 20, yy + 18, 16, ui::cGold); gfx.text(strf("%d", i + 1), x + 20, yy + 6, 22, C(20, 14, 6), AL_CENTER); gfx.text(st[i], x + 52, yy + 6, 24, ui::cText); }
            gfx.text("A glowing arrow on the home screen always points at your next step.", x, y + 262, 20, ui::cGood);
        } else if (v == V_ELEMENTS) {
            float cx = x + w - 170, cy = y + 90, R = 80; float px[6], py[6];
            for (int i = 0; i < 6; i++) { float a = -1.5708f + i * 1.0472f; px[i] = cx + cosf(a) * R; py[i] = cy + sinf(a) * R; }
            for (int a = 0; a < 6; a++) for (int d = 0; d < 6; d++) if (DB.bal.elemAdv[a][d]) {
                float dx = px[d] - px[a], dy = py[d] - py[a], L = sqrtf(dx * dx + dy * dy); dx /= L; dy /= L; float sx = px[a] + dx * 20, sy = py[a] + dy * 20, ex = px[d] - dx * 22, ey = py[d] - dy * 22;
                gfx.line(sx, sy, ex, ey, alpha(ui::elem(a), 200), 3); gfx.tri(ex + dx * 8, ey + dy * 8, ex - dy * 6, ey + dx * 6, ex + dy * 6, ey - dx * 6, alpha(ui::elem(a), 230)); }
            for (int i = 0; i < 6; i++) { gfx.circle(px[i], py[i], 20, C(14, 14, 30)); drawElemIcon(i, px[i], py[i], 15); gfx.text(DB.bal.elements[i], px[i], py[i] + 24, 15, ui::elem(i), AL_CENTER); }
        } else if (v == V_TURNBAR) {
            float yy = y + 8; gfx.rrect(x, yy, 640, 54, 8, C(8, 8, 20, 230)); gfx.text("TURN", x + 10, yy + 18, 16, ui::cDim);
            for (int i = 0; i < 8; i++) { bool ally = (i % 3) != 2; float bx = x + 70 + i * 70; float sc = i == 0 ? 1.1f : 1.f; gfx.rrect(bx, yy + 6, 52 * sc, 42, 6, ally ? C(40, 80, 160) : C(150, 50, 50)); gfx.rrectLine(bx, yy + 6, 52 * sc, 42, 6, i == 0 ? ui::cGold : C(255, 255, 255, 120), i == 0 ? 3 : 1); gfx.text(i == 0 ? "NOW" : strf("%d", i + 1), bx + 26 * sc, yy + 16, 18, C(255, 255, 255), AL_CENTER); }
            float pr = 0.5f + 0.5f * sinf(t * 3); gfx.text("Blue = your heroes, red = enemies", x, yy + 70, 18, ui::cDim); gfx.rect(x, yy + 98, 300, 10, C(20, 20, 40)); gfx.rect(x, yy + 98, 300 * fmodf(t * 0.35f, 1.f), 10, alpha(ui::cGold, 220)); gfx.text("Turn meter fills faster with higher Speed", x + 316, yy + 92, 18, ui::cDim); (void)pr;
        }
    }
    void draw() override {
        gfx.rect(0, 0, SCR_W, SCR_H, C(0, 0, 0, 175)); float w = 1000, h = 560, x = (SCR_W - w) / 2, y = 70; ui::panel(x, y, w, h, ui::cGold, 245);
        if (picking) {
            ui::bigText("How to Play", SCR_W / 2.f, y + 14, 38, ui::cGold); int nT = (int)topics().size();
            for (int i = 0; i < nT; i++) { bool s = i == sel; float yy = y + 74 + i * 42; if (s) gfx.rrect(x + 150, yy - 2, w - 300, 38, 8, C(80, 60, 20, 230)); gfx.text(topics()[i].name, SCR_W / 2.f, yy + 3, 26, s ? ui::cGold : ui::cText, AL_CENTER); bool seen = G.flags.count("tut_" + std::to_string(i)) > 0; if (seen) gfx.text("seen", x + w - 180, yy + 8, 16, ui::cDim); }
            gfx.text(G.flags.count("tips_off") ? "Pop-up tips: OFF  (X to turn on)" : "Pop-up tips: ON  (X to turn off)", SCR_W / 2.f, y + h - 44, 20, G.flags.count("tips_off") ? ui::cBad : ui::cGood, AL_CENTER);
            ui::hints({{B_A, "Open"}, {B_X, "Tips on/off"}, {B_B, "Close"}}); return; }
        const Page& p = tp().pages[pg]; int n = (int)tp().pages.size();
        gfx.text(tp().name, x + 28, y + 14, 18, ui::cDim); ui::bigText(p.title, SCR_W / 2.f, y + 34, 42, ui::cGold);
        float ty = y + 112;
        if (p.vis == V_CONTROLS || p.vis == V_STEPS) visual(p.vis, x + 80, ty + 10, w - 160);
        else { int used = 0; float by = ty; for (auto& l : p.lines) { float lw = (p.vis == V_ELEMENTS) ? w - 380 : w - 100; used += gfx.wrap("- " + l, x + 50, by + used * 30, lw, 24, ui::cText, 30, 6); by += 14; }
               if (p.vis == V_ELEMENTS) visual(p.vis, x + 50, y + 112, w - 100); else if (p.vis == V_TURNBAR) visual(p.vis, x + 50, by + used * 30 + 20, w - 100); }
        for (int i = 0; i < n; i++) gfx.circle(SCR_W / 2.f - (n - 1) * 12 + i * 24, y + h - 30, i == pg ? 7 : 5, i == pg ? ui::cGold : C(120, 120, 140));
        if (pg > 0) gfx.text("<", x + 30, y + h - 44, 30, ui::cGold); if (pg + 1 < n) gfx.text(">", x + w - 44, y + h - 44, 30, ui::cGold);
        if (contextual) ui::hints({{B_A, pg + 1 < n ? "Next" : "Got it"}, {B_LEFT, "Back"}, {B_Y, "Turn off tips"}, {B_B, "Close"}}); else ui::hints({{B_A, pg + 1 < n ? "Next" : "Topics"}, {B_LEFT, "Back"}, {B_B, "Topics"}});
    }
};
}
Screen* makeTutorial(int topic, bool contextual) { return new Tutorial(topic, contextual); }
int tutorialWorldTopic() { return TOPIC_WORLD; }

// Next-step guide shown on the home screen: returns text and the tile to highlight (-1 when finished).
bool tutorialGoal(std::string& text, int& tile) {
    if (G.flags.count("guide_off") || G.cleared >= 12) return false;
    int bestLv = 0; for (int i = 0; i < 5; i++) { int h = G.teams[G.activeTeam].slot[i]; if (h >= 0) bestLv = std::max(bestLv, G.heroes[h].level); }
    if (G.stat("battles_won") == 0) { text = "Next: open the World Map and win Stage 1"; tile = 0; return true; }
    if (G.stat("hero_pulls") == 0 && (G.cur[C_SCROLL_STD] > 0 || G.cur[C_SCROLL_ADV] > 0)) { text = "Next: summon new heroes with your free scrolls"; tile = 3; return true; }
    if (bestLv < 12) { text = "Next: level up your heroes (Heroes > Upgrade)"; tile = 1; return true; }
    if (G.stat("equip_pulls") == 0 && G.cur[C_TOK_EQUIP] > 0) { text = "Next: forge gear in Summoning > Forge, then equip it"; tile = 3; return true; }
    if (G.stat("idle_collects") == 0) { text = "Next: collect idle rewards (press Y)"; tile = 5; return true; }
    text = "Next: keep pushing the campaign to recover the Genesis Gems"; tile = 0; return true;
}
