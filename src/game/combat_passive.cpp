// Passive abilities: data-driven triggers (start of battle, own turn, being hit, attacking, crits, kills, ally deaths, low HP, death, every round).
#include "combat.h"

void Battle::setupPassives() {
    for (auto& u : units) {
        u.sigOn = u.sig != nullptr; if (!u.sig || u.sig->reqKind == 0) continue; int n = 0;
        for (auto& a : units) if (a.side == u.side && a.id != u.id && !a.summoned) {
            if (u.sig->reqKind == 1 && u.hd && a.hd && a.hd->fac == u.hd->fac) n++;
            if (u.sig->reqKind == 2 && a.cls == u.sig->reqC) n++; }
        u.sigOn = n >= u.sig->reqN;
    }
    for (auto& u : units) if (u.alive) firePassive(u, TR_START, nullptr);
}
void Battle::firePassive(Unit& o, Trig t, Unit* other) {
    if (!o.sig || !o.sigOn || o.sig->trig != t || t == TR_DEATH || !o.alive || passiveDepth >= 2) return;
    if (o.sig->pr < 1 && !rng.chance(o.sig->pr)) return;
    passiveDepth++; emit(EV_TEXT, o.id, o.id, 0, false, 4, o.sig->name);
    std::vector<Fx> fxs; for (auto& f : o.sig->fx) { if (f.tg == T_T && !other) continue; fxs.push_back(f); }
    Ctx c; c.noCounter = true; applyFx(o, fxs, other ? other->id : -1, c); passiveDepth--;
}
