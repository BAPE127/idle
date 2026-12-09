#include "teamcheck.h"
#include "artifacts.h"
static void scan(const std::vector<Fx>& fx, bool& heal, bool& cleanse, bool& tank, bool& control, bool& debuff, bool& tmv) {
    for (auto& f : fx) {
        if (f.t == F_HEAL || f.t == F_REVIVE) heal = true; if (f.t == F_CLEANSE) cleanse = true;
        if (f.t == F_TM && (f.v > 0 ? (f.tg == T_S || f.tg == T_AA || f.tg == T_AO || f.tg == T_AL || f.tg == T_AR) : (f.tg != T_S))) tmv = true;
        if (f.t == F_EXTRA) tmv = true;
        if (f.t == F_EFF) { bool onEnemy = f.tg == T_T || f.tg == T_EA || f.tg == T_ER || f.tg == T_EO;
            if (f.e == EF_TAUNT || f.e == EF_GUARD) tank = true; if (f.e == EF_SPD_UP && !onEnemy) tmv = true;
            if (onEnemy && (f.e == EF_STUN || f.e == EF_FREEZE || f.e == EF_SLEEP || f.e == EF_FEAR || f.e == EF_SILENCE)) control = true;
            if (onEnemy && effIsDebuff(f.e)) debuff = true; }
    }
}
std::vector<RoleChip> teamRoles(const TeamSave& t) {
    bool heal = false, cleanse = false, tank = false, control = false, debuff = false, tmv = false;
    for (int i = 0; i < 5; i++) { int h = t.slot[i]; if (h < 0) continue; const HeroDef& d = DB.heroes[h]; if (d.c == 1) tank = true;
        for (int k = 0; k < 4; k++) scan(d.abil[k].fx, heal, cleanse, tank, control, debuff, tmv); scan(d.sig.fx, heal, cleanse, tank, control, debuff, tmv); }
    return {{"Healer", heal, "Bosses punish teams that cannot sustain"}, {"Cleanse", cleanse, "Debuffs will pile up"}, {"Tank", tank, "Nobody draws or absorbs hits"},
            {"Control", control, "No stun / freeze / sleep"}, {"Debuffs", debuff, "No DEF / ATK / poison pressure"}, {"Turn meter", tmv, "No speed or turn-meter play"}};
}
std::vector<ArtNote> teamArtifactNotes(const TeamSave& t) {
    std::vector<ArtNote> out; int kc[16] = {0}, kinds = 0, cc[8] = {0}; for (int i = 0; i < 5; i++) { int h = t.slot[i]; if (h < 0) continue; if (!kc[DB.heroes[h].fac & 15]++) kinds++; cc[DB.heroes[h].c & 7]++; }
    for (int i = 0; i < 5; i++) { int h = t.slot[i]; if (h < 0) continue; const HeroState& hs = G.heroes[h]; if (hs.art.empty() || !G.arts.count(hs.art)) continue; const ArtifactDef& a = DB.artifacts[DB.artIdx[hs.art]]; if (!a.hasPas) continue;
        const PassiveAb& p = a.pas; int fac = DB.heroes[h].fac; bool ok = true; std::string why;
        switch (p.reqKind) {
        case 0: break;
        case 1: ok = kc[fac & 15] - 1 >= p.reqN; if (!ok) why = strf("needs %d other %s heroes (has %d)", p.reqN, DB.factions[fac].shortName.c_str(), kc[fac & 15] - 1); break;
        case 2: ok = cc[p.reqC & 7] - (DB.heroes[h].c == p.reqC ? 1 : 0) >= p.reqN; if (!ok) why = strf("needs %d %s ally", p.reqN, CLS_NAMES[p.reqC & 7]); break;
        case 3: ok = kc[p.reqC & 15] >= p.reqN; if (!ok) why = strf("needs %d %s heroes (has %d)", p.reqN, DB.factions[p.reqC % DB.factions.size()].shortName.c_str(), kc[p.reqC & 15]); break;
        case 4: ok = kinds >= p.reqN; if (!ok) why = strf("needs %d different kingdoms (has %d)", p.reqN, kinds); break;
        case 5: ok = kinds <= p.reqN; if (!ok) why = strf("needs at most %d kingdoms (has %d)", p.reqN, kinds); break;
        case 6: ok = cc[p.reqC & 7] - (DB.heroes[h].c == p.reqC ? 1 : 0) == 0; if (!ok) why = strf("only works with no %s in the team", CLS_NAMES[p.reqC & 7]); break; }
        out.push_back({a.name + " (" + DB.heroes[h].name + "): " + (ok ? "active" : why), ok}); }
    return out;
}
