#include "ui/ui.h"
#include "game/artifacts.h"
#include <csignal>
#include <unistd.h>
#include <libgen.h>
static volatile sig_atomic_t g_sig = 0; static void onSig(int) { g_sig = 1; }
static std::string exeDir() { char buf[1024]; ssize_t n = readlink("/proc/self/exe", buf, sizeof buf - 1); if (n <= 0) return "."; buf[n] = 0; return dirname(buf); }
static bool exists(const std::string& p) { return access(p.c_str(), R_OK) == 0; }

extern std::string g_rigRoot;
int main(int argc, char** argv) {
    std::string openName, base = exeDir(), data, assets, saveDir, script, shotDir; bool windowed = false, soft = false, noAudio = false; int maxFrames = -1;
    if (getenv("ED_HOME")) base = getenv("ED_HOME");
    for (int i = 1; i < argc; i++) { std::string a = argv[i]; auto nx = [&]() { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
        if (a == "--data") data = nx(); else if (a == "--save") saveDir = nx(); else if (a == "--windowed") windowed = true; else if (a == "--software") soft = true; else if (a == "--no-audio") noAudio = true;
        else if (a == "--textcheck") gfx.trecord = true; else if (a == "--script") { script = nx(); g_noTips = true; } else if (a == "--shots") shotDir = nx(); else if (a == "--frames") maxFrames = atoi(nx().c_str()); else if (a == "-v") g_verbose = true; else if (a == "--ultdemo") g_devUlt = true; else if (a == "--open") openName = nx(); else if (a == "--cleared") g_devCleared = atoi(nx().c_str()); }
    if (data.empty()) { for (std::string d : {base + "/data", base + "/../data", std::string("data")}) if (exists(d + "/balance.json")) { data = d; break; } }
    assets = data.empty() ? "assets" : data + "/../assets"; if (!exists(assets + "/font.bmp")) for (std::string d : {base + "/assets", std::string("assets")}) if (exists(d + "/font.bmp")) { assets = d; break; }
    if (saveDir.empty()) saveDir = getenv("ED_SAVE") ? getenv("ED_SAVE") : base + "/save";
    LOGF("boot: Eternal Dominion starting (data=%s, save=%s)", data.c_str(), saveDir.c_str()); fflush(stderr);
    std::string err; if (data.empty() || !DB.load(data, err)) { LOGF("Cannot load game data (%s): %s", data.c_str(), err.c_str()); return 2; }
    LOGF("boot: game data loaded (%d heroes, %d enemies, %d stages)", (int)DB.heroes.size(), (int)DB.enemies.size(), (int)DB.stages.size());
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK) != 0) { LOGF("SDL_Init failed: %s", SDL_GetError()); return 3; }
    { const char* vd = SDL_GetCurrentVideoDriver(); LOGF("boot: SDL initialised (video driver %s, SDL_VIDEODRIVER=%s)", vd ? vd : "?", getenv("SDL_VIDEODRIVER") ? getenv("SDL_VIDEODRIVER") : "(unset)"); }
    if (!gfx.init(!windowed && shotDir.empty(), soft, assets, err)) { LOGF("Graphics init failed: %s", err.c_str()); return 4; }
    LOGF("boot: window and renderer ready"); SDL_ShowCursor(SDL_DISABLE); input.init(); if (!noAudio) Audio::init(); signal(SIGTERM, onSig); signal(SIGINT, onSig);
    LOGF("boot: input and audio ready"); g_rigRoot = data; app.dataDir = data; app.saveDir = saveDir; app.io.dir = saveDir;
    std::string info; if (!app.io.load(G, info)) { G.init(); LOGF("starting a new game (%s)", info.c_str()); } else LOGF("save: %s", info.c_str());
    if (g_devCleared >= 0) G.cleared = g_devCleared; input.swapAB = G.set.swapAB; Audio::setVolumes(G.set.music, G.set.sfx);
    // offline progression: reliable even if the device clock was reset (negative deltas are ignored)
    i64 now = nowSec(), away = G.lastWall > 0 && now > G.lastWall ? now - G.lastWall : 0; if (G.lastWall > now) LOGF("clock moved backwards (%lld s); ignoring", (long long)(G.lastWall - now));
    int artSync = Art::syncProgress(); if (artSync > 0) LOGF("granted %d artifacts for earlier progress", artSync); double before = G.idleSec; R::idleAdvance((double)away); R::dailyRollover(); G.lastWall = now; double gained = G.idleSec - before; R::checkAchievements();
    if (getenv("ED_OWNALL")) { for (int i = 0; i < 10; i++) G.flags.insert("seen_region_" + std::to_string(i)); for (auto& h : G.heroes) { h.owned = true; h.level = 40; } for (int i = 0; i < 40; i++) { std::string l; Art::grant(DB.artifacts[i].id, &l); } for (size_t i = 0; i < DB.items.size(); i += 5) R::addItem((int)i); for (size_t i = 0; i < DB.heroes.size() && i < 30; i++) R::autoEquip((int)i); G.cur[C_SCROLL_STD] = 200; G.cur[C_SCROLL_ADV] = 100; G.cur[C_TOK_EQUIP] = 100; G.cur[C_GEMS] = 100000; }
    if (getenv("ED_DEVART")) { for (int i = 0; i < 5; i++) { int h = G.teams[G.activeTeam].slot[i]; if (h < 0) continue; const char* ids[] = {"art_ember", "art_ward", "art_lonewolf", "art_pearl", "art_prism"}; G.arts[ids[i]] = 2; G.heroes[h].art = ids[i]; if (getenv("ED_DEVLV")) G.heroes[h].level = 300; } }
    if (getenv("ED_DESCCHECK")) {   // developer: report descriptions that would be cut off by the fixed line limits of the UI
        int bad = 0; auto chk = [&](const std::string& who, const std::string& d, float w, float sz, int maxL, const char* where) { int n = gfx.wrap(d, 0, 0, w, sz, C(255, 255, 255), sz * 1.2f, 99, false); if (n > maxL) { printf("%s: %s needs %d lines (limit %d): %s\n", where, who.c_str(), n, maxL, d.substr(0, 40).c_str()); bad++; } };
        for (auto& h : DB.heroes) { for (int i = 0; i < 4; i++) chk(h.abil[i].name, h.abil[i].desc, 770, 14, 4, "command panel"); chk(h.sig.name, h.sig.desc, 600, 14, 2, "inspect passive"); }
        for (auto& e : DB.enemies) for (auto& a : e.abil) chk(a.name, a.desc, 770, 14, 4, "command panel(enemy)");
        for (auto& a : DB.artifacts) chk(a.name, a.hasPas ? a.pas.desc : a.desc, 600, 14, 3, "inspect artifact"); printf("%d description(s) over a limit\n", bad); return 0; }
    if (!openName.empty() || getenv("ED_NOTIPS")) g_noTips = true; if (getenv("ED_TIPS")) g_noTips = false;
    app.push(makeHub()); if (G.flags.count("new")) { G.flags.erase("new"); if (!g_noTips) { G.flags.insert("tut_0"); app.push(makeTutorial(0, true)); } }
    if (!openName.empty()) {   // developer shortcut for screenshots/tests: --open <screen>
        G.flags.insert("seen_region_0"); while (app.st.size() > 1) app.st.pop_back();
        struct N { const char* n; std::function<Screen*()> f; }; std::vector<int> all; for (size_t i = 0; i < DB.heroes.size(); i++) all.push_back((int)i);
        std::vector<N> tbl = {{"heroes", [] { return makeHeroes(); }}, {"detail", [&] { return makeHeroDetail(all, 0, 0); }}, {"skills", [&] { return makeHeroDetail(all, 0, 1); }}, {"upgrade", [&] { return makeHeroDetail(all, 0, 2); }}, {"herogear", [&] { return makeHeroDetail(all, 0, 3); }}, {"lore", [&] { return makeHeroDetail(all, 0, 4); }},
            {"equipment", [] { return makeEquipment(); }}, {"summon", [] { return makeSummon(false); }}, {"forge", [] { return makeSummon(true); }}, {"idle", [] { return makeIdle(false); }}, {"welcome", [] { return makeIdle(true); }}, {"modes", [] { return makeModes(); }}, {"tower", [] { return makeTower(); }}, {"arena", [] { return makeArena(); }},
            {"hunt", [] { return makeBossHunt(); }}, {"trials", [] { return makeTrials(); }}, {"dungeon", [] { return makeDungeon(); }}, {"ledger", [] { return makeLedger(); }}, {"daily", [] { return makeDaily(0); }}, {"login", [] { return makeDaily(1); }}, {"gems", [] { return makeGems(); }}, {"artifacts", [] { for (int i = 0; i < 4; i++) Art::grantSource("guardian", i, nullptr); Art::grantSource("hunt", 0, nullptr); Art::grantSource("tower", 20, nullptr); G.arts["art_pearl"] = 3; G.heroes[0].owned = true; Art::equip(0, "art_aegis", nullptr); G.cur[C_ORE] = 5000; G.cur[C_GOLD] = 1e6; return makeArtifacts(); }}, {"profile", [] { return makeProfile(); }}, {"stats", [] { return makeStats(); }},
            {"settings", [] { return makeSettings(); }}, {"team", [] { return makeTeam(); }}, {"perks", [] { return makePerks(); }}, {"achievements", [] { return makeAchievements(); }}, {"odds", [] { return makeOdds(0); }}, {"history", [] { return makeHistory(); }}, {"campaign", [] { return makeCampaign(); }}, {"howto", [] { return makeTutorial(-1, false); }}, {"tutorial", [] { return makeTutorial(0, true); }}, {"tutorial1", [] { return makeTutorial(1, true); }}, {"tutorial2", [] { return makeTutorial(2, true); }}, {"world", [] { return makeWorld(); }}};
        for (auto& e : tbl) if (openName == e.n) { app.push(e.f()); break; } }
    else if (away >= 60 && gained > 30) app.push(makeIdle(true));
    else if (G.loginClaimedDay != G.dayKeyV) app.push(makeDaily(1));
    // optional scripted run (for automated screenshots / smoke tests)
    struct Step { std::string tok; int n; }; std::vector<Step> steps; { size_t p = 0; while (p < script.size()) { size_t q = script.find(',', p); if (q == std::string::npos) q = script.size(); steps.push_back({script.substr(p, q - p), 0}); p = q + 1; } } size_t si = 0; int wait = 0, frame = 0, hold = 0; Btn heldB = B_COUNT;
    auto btnFrom = [](const std::string& s, Btn& b) { const char* n[] = {"UP", "DOWN", "LEFT", "RIGHT", "A", "B", "X", "Y", "L", "R", "START", "SELECT", "L2", "R2"}; for (int i = 0; i < B_COUNT; i++) if (s == n[i]) { b = (Btn)i; return true; } return false; };
    i64 last = ticksMs(); int exitCode = 0;
    while (app.running && !input.quit && !g_sig) {
        i64 t = ticksMs(); float dt = clampv((t - last) / 1000.f, 0.001f, 0.1f); last = t; if (!script.empty()) dt = 1.f / 30;
        if (!script.empty()) { input.resetInject(); if (hold > 0) { input.inject(heldB, true); hold--; } else if (wait > 0) wait--; else if (si < steps.size()) { std::string s = steps[si++].tok; Btn b; if (btnFrom(s, b)) { heldB = b; hold = 3; wait = 4; input.inject(b, true); } else if (s[0] == 'W') wait = atoi(s.c_str() + 1); else if (s[0] == 'S') { /* screenshot after this frame is drawn */ steps[si - 1].n = 1; } }
        }
        if (frame == 0) { LOGF("boot: first frame"); fflush(stderr); } else if (frame == 60) LOGF("boot: 60 frames rendered, running normally");
        { Uint64 f0 = SDL_GetPerformanceCounter(); input.poll(dt); gfx.begin(C(0, 0, 0)); app.frame(dt); gfx.end(); g_perf.add(2, (SDL_GetPerformanceCounter() - f0) * 1000.0 / SDL_GetPerformanceFrequency()); }
        if (!script.empty() && si > 0 && steps[si - 1].n == 1 && steps[si - 1].tok[0] == 'S') { steps[si - 1].n = 2; gfx.begin(C(0, 0, 0)); gfx.trects.clear(); app.frame(0.0001f); if (gfx.trecord) { int nb = gfx.textReport(steps[si - 1].tok.substr(1)); printf("[%s] text check: %d issue(s)\n", steps[si - 1].tok.substr(1).c_str(), nb); } std::string f = shotDir + "/" + steps[si - 1].tok.substr(1) + ".bmp"; gfx.saveShot(f); gfx.end(); }
        if (input.screenshot) gfx.saveShot("shot_" + std::to_string(frame) + ".bmp");
        frame++; if (maxFrames > 0 && frame >= maxFrames) break; if (!script.empty() && si >= steps.size() && wait == 0 && hold == 0) break;
        if (script.empty() && !soft) { i64 spent = ticksMs() - t; if (spent < 8) SDL_Delay(8 - (Uint32)spent); } else if (script.empty()) { i64 spent = ticksMs() - t; if (spent < 16) SDL_Delay(16 - (Uint32)spent); }
    }
    app.save(); LOGF("exit after %d frames", frame); { extern long g_stat[3]; if (getenv("ED_PERF") && frame) fprintf(stderr, "PERF per frame: polys=%ld body rects=%ld edge rects=%ld\n", g_stat[0] / frame, g_stat[1] / frame, g_stat[2] / frame); }
    if (getenv("ED_PERF")) { const char* nm[3] = {"sim+fx", "draw", "whole frame (incl. present)"}; for (int k = 0; k < 3; k++) if (g_perf.n[k]) fprintf(stderr, "PERF %s: frames=%ld avg=%.2fms max=%.2fms\n", nm[k], g_perf.n[k], g_perf.sum[k] / g_perf.n[k], g_perf.mx[k]); }
    input.shutdown(); Audio::shutdown(); gfx.shutdown(); SDL_Quit(); return exitCode;
}
