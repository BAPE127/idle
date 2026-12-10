// Passive abilities: data-driven triggers (start of battle, own turn, being hit, attacking, crits, kills, ally deaths, low HP, death, every round).
// Every unit has up to two: its signature passive and the equipped artifact's passive (same machinery, own requirement check).
#include "combat.h"

bool Battle::reqMet(const Unit& u, const PassiveAb& p) const {
    if (p.reqKind == 0) return true; int n = 0, kc[16] = {0}, kinds = 0;
    for (auto& a : units) if (a.side == u.side && !a.summoned) {
        if (a.hd) { if (!kc[a.hd->fac & 15]++) kinds++; }
        if (a.id == u.id) { if (p.reqKind == 3 && u.hd && u.hd->fac == p.reqC) n++; continue; }
        if (p.reqKind == 1 && u.hd && a.hd && a.hd->fac == u.hd->fac) n++;
        if ((p.reqKind == 2 || p.reqKind == 6) && a.cls == p.reqC) n++;
        if (p.reqKind == 3 && a.hd && a.hd->fac == p.reqC) n++;
    }
    switch (p.reqKind) { case 4: return kinds >= p.reqN; case 5: return kinds <= p.reqN; case 6: return n == 0; default: return n >= p.reqN; }
}
void Battle::setupPassives() {
    for (auto& u : units) {
        u.sigOn = u.sig != nullptr && reqMet(u, *u.sig);
        u.artOn = u.hasArt && reqMet(u, u.art);
    }
    for (auto& u : units) if (u.alive) firePassive(u, TR_START, nullptr);
}
void Battle::runPassive(Unit& o, const PassiveAb& p, Unit* other, bool artifact) {
    if (p.pr < 1 && !rng.chance(p.pr)) return;
    passiveDepth++; if (artifact) emit(EV_TEXT, o.id, o.id, (float)o.artRar, false, 6, p.name); else emit(EV_TEXT, o.id, o.id, 0, false, 4, p.name);   // aux 6 = artifact trigger (own animation)
    std::vector<Fx> fxs; for (auto& f : p.fx) { if (f.tg == T_T && !other) continue; fxs.push_back(f); }
    Ctx c; c.noCounter = true; applyFx(o, fxs, other ? other->id : -1, c); passiveDepth--;
}
void Battle::firePassive(Unit& o, Trig t, Unit* other) {
    if (t == TR_DEATH || !o.alive || passiveDepth >= 2) return;
    if (o.sig && o.sigOn && o.sig->trig == t) runPassive(o, *o.sig, other);
    if (o.alive && o.hasArt && o.artOn && o.art.trig == t) runPassive(o, o.art, other, true);
}
bool Battle::fireDeathPassives(Unit& d) {   // once-per-battle "on death" effects (they may revive the unit)
    if (d.sig && d.sig->trig == TR_DEATH && d.sigOn && !d.deathUsed) { d.deathUsed = true; applyFx(d, d.sig->fx, d.id, Ctx()); if (d.hp > 0) return true; }
    if (d.hasArt && d.art.trig == TR_DEATH && d.artOn && !d.artDeathUsed) { d.artDeathUsed = true; applyFx(d, d.art.fx, d.id, Ctx()); if (d.hp > 0) return true; }
    return false;
}
