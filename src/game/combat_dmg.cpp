// Damage, healing, shields, death, boss phases.
#include "combat.h"
double g_dmgK = 1.0, g_healK = 1.0;

static double scaleStat(const Battle& b, const Unit& s, int sc) { return sc == 1 ? s.maxHp * 0.12 : (sc == 2 ? b.effDef(s) : b.effAtk(s)); }

double Battle::estimateDamage(const Unit& s, const Unit& d, const Fx& f, bool ult) const {
    double base = scaleStat(*this, s, f.sc) * f.m * std::max(1, f.n); int rel = elemRel(s.elem, d.elem);
    double cc = clampv(effCrit(s) + (rel > 0 ? 0.15 : (rel < 0 ? -0.10 : 0)), 0.0, 1.0); if (f.cr) cc = 1; base *= 1 + cc * (effCdmg(s) - 1);
    if (f.ex > 0 && d.hp / d.maxHp < 0.35) base *= 1 + f.ex; if (f.ifd > 0 && d.debuffs() > 0) base *= 1 + f.ifd; if (f.per > 0) base *= 1 + f.per * std::min(d.debuffs(), 6);
    base *= 1 + d.strength(EF_VULN); if (ult) base *= 1 + s.mods[M_ULT_DMG]; base *= 1 + s.mods[M_SKILL_DMG];
    base *= rel > 0 ? DB.bal.advMult : (rel < 0 ? DB.bal.disMult : 1.0);
    double pen = clampv((double)(f.pen + s.mods[M_PEN]), 0.0, 0.9), A = effAtk(s), D = effDef(d) * (1 - pen); base *= A / (A + D);
    base *= 1 - clampv((double)d.mods[M_DMG_RED], 0.0, 0.8); return std::max(1.0, base * g_dmgK);
}

double Battle::dealDamage(Unit& s, Unit& d, const Fx& f, const Ctx& c) {
    if (!d.alive || !s.alive) return 0;
    if (d.has(EF_IMMUNE)) { emit(EV_TEXT, s.id, d.id, 0, false, 2, "Immune"); return 0; }
    double dodge = d.mods[M_DODGE]; if (!f.fixed && dodge > 0 && rng.chance(clampv(dodge, 0.0, 0.6))) { emit(EV_MISS, s.id, d.id); say(d.name + " evades " + s.name + "."); return 0; }
    int rel = elemRel(s.elem, d.elem);
    double base = scaleStat(*this, s, f.sc) * f.m * c.powMul;
    double cc = clampv(effCrit(s) + (rel > 0 ? 0.15 : (rel < 0 ? -0.10 : 0)), 0.0, 1.0); bool crit = c.forceCrit || f.cr || rng.chance(cc); if (crit) base *= effCdmg(s);
    if (f.ex > 0 && d.hp / d.maxHp < 0.35) base *= 1 + f.ex;
    if (f.ifd > 0 && d.debuffs() > 0) base *= 1 + f.ifd;
    if (f.per > 0) base *= 1 + f.per * std::min(d.debuffs(), 6);
    base *= 1 + d.strength(EF_VULN);
    if (c.skill || c.ult) base *= 1 + s.mods[M_SKILL_DMG]; if (c.ult) base *= 1 + s.mods[M_ULT_DMG];
    if (rel > 0) base *= DB.bal.advMult; else if (rel < 0) base *= DB.bal.disMult;
    if (S.glass) base *= 1.5;
    double pen = clampv((double)(f.pen + s.mods[M_PEN]), 0.0, 0.9), A = effAtk(s), D = effDef(d) * (1 - pen); base *= A / (A + D);
    double red = clampv((double)d.mods[M_DMG_RED], 0.0, 0.8) + (d.has(EF_GUARD) ? d.strength(EF_GUARD) : 0); base *= 1 - clampv(red, 0.0, 0.85);
    double raw = std::max(1.0, base * g_dmgK);
    double absorbed = std::min(d.shield, raw); d.shield -= absorbed; if (d.shield <= 0.5) { d.shield = 0; d.shieldT = 0; }
    double dealt = raw - absorbed; d.hp -= dealt; s.dmgDealt += raw; d.dmgTaken += dealt;
    emit(EV_HIT, s.id, d.id, (float)raw, crit, rel > 0 ? 3 : (rel < 0 ? 4 : 0));
    say(strf("%s hits %s for %.0f%s%s.", s.name.c_str(), d.name.c_str(), raw, crit ? " (critical)" : "", rel > 0 ? " [advantage]" : (rel < 0 ? " [resisted]" : "")));
    if (d.has(EF_SLEEP)) { for (auto it = d.fx.begin(); it != d.fx.end();) if (it->kind == EF_SLEEP) it = d.fx.erase(it); else ++it; say(d.name + " wakes up."); }
    d.energy = std::min(100.0, d.energy + DB.bal.enPerHurt * (1 + d.mods[M_ENERGY_GAIN]));
    double ls = s.mods[M_LIFESTEAL] + f.ls; if (ls > 0 && s.alive) healUnit(s, s, raw * ls);
    if (d.has(EF_REFLECT) && !c.noCounter && s.alive && s.id != d.id) { double r = raw * d.strength(EF_REFLECT); if (r >= 1) dealFixed(d, s, r, false, 2); }
    if (d.hp <= 0) kill(d, s.id);
    else { if (d.hp / d.maxHp < 0.3 && !d.lowUsed) { d.lowUsed = true; firePassive(d, TR_LOWHP, &s); } if (d.boss) checkPhase(d); }
    if (d.alive && c.single && !c.noCounter && d.has(EF_COUNTER) && s.alive && d.side != s.side && !d.has(EF_STUN) && !d.has(EF_FREEZE) && !d.has(EF_SLEEP)) {
        Fx cf; cf.t = F_DMG; cf.m = 0.8; for (auto& x : d.abil[0]->fx) if (x.t == F_DMG) { cf = x; break; } cf.n = 1; Ctx cc2; cc2.noCounter = true; emit(EV_TEXT, d.id, d.id, 0, false, 3, "Counter!"); dealDamage(d, s, cf, cc2); }
    if (d.alive) firePassive(d, TR_HIT, &s);
    if (s.alive && !f.fixed) { if (crit) firePassive(s, TR_CRIT, &d); firePassive(s, TR_ATTACK, &d); }
    return raw;
}
void Battle::dealFixed(Unit& s, Unit& d, double amount, bool crit, int aux) {   // damage over time / reflected damage: ignores defense and shields
    if (!d.alive) return; amount = std::max(1.0, amount); d.hp -= amount; s.dmgDealt += amount; d.dmgTaken += amount; emit(EV_HIT, s.id, d.id, (float)amount, crit, aux);
    if (aux == 1) say(strf("%s suffers %.0f damage over time.", d.name.c_str(), amount)); else say(strf("%s takes %.0f reflected damage.", d.name.c_str(), amount));
    if (d.hp <= 0) kill(d, s.id); else if (d.boss) checkPhase(d);
}
void Battle::healUnit(Unit& s, Unit& t, double amt) {
    if (!t.alive || S.noHeal || amt <= 0) return;
    if (t.has(EF_NOHEAL)) { emit(EV_TEXT, s.id, t.id, 0, false, 2, "Heal blocked"); return; }
    amt *= (1 + s.mods[M_HEAL_POW]) * g_healK; if (t.has(EF_HEAL_DOWN)) amt *= 1 - std::min(0.8f, t.strength(EF_HEAL_DOWN));
    double real = std::min(t.maxHp - t.hp, amt); if (real < 0.5) return; t.hp += real; s.healDone += real; emit(EV_HEAL, s.id, t.id, (float)real); say(strf("%s restores %.0f HP to %s.", s.name.c_str(), real, t.name.c_str()));
}
void Battle::addShield(Unit& t, double amt, int turns) {
    if (!t.alive || amt <= 0) return; if (t.has(EF_NOBUFF)) { emit(EV_RESIST, -1, t.id, 0, false, EF_NOBUFF); return; }
    t.shield = std::min(t.shield + amt, t.maxHp * 1.2); t.shieldT = std::max(t.shieldT, turns); emit(EV_SHIELD, -1, t.id, (float)amt);
}
void Battle::kill(Unit& d, int killerId) {
    if (!d.alive) return;
    if (d.sig && d.sig->trig == TR_DEATH && d.sigOn && !d.deathUsed) { d.deathUsed = true; applyFx(d, d.sig->fx, d.id, Ctx()); if (d.hp > 0) return; }
    if (d.reviveFlag && !d.deathUsed) { d.deathUsed = true; d.hp = d.maxHp * 0.5; d.fx.clear(); emit(EV_TEXT, d.id, d.id, 0, false, 1, "Reborn in flame!"); say(d.name + " rises again!"); return; }
    d.alive = false; d.hp = 0; d.fx.clear(); d.shield = 0; d.charging = -1; emit(EV_DEATH, killerId, d.id); say(d.name + " is defeated.");
    for (auto& m : units) if (m.alive && m.summoned && m.owner == d.id) { m.alive = false; m.hp = 0; emit(EV_DEATH, -1, m.id); }
    Unit* k = ptr(killerId); if (k && k->alive && k->side != d.side) { k->kills++; firePassive(*k, TR_KILL, &d); }
    for (auto& a : units) if (a.alive && a.side == d.side && !d.summoned) firePassive(a, TR_ALLYDIE, &d);
    checkEnd();
}
void Battle::checkPhase(Unit& u) {
    if (!u.ed || u.ed->phases.empty() || !u.alive) return;
    while (u.phase < (int)u.ed->phases.size() && u.hp / u.maxHp <= u.ed->phases[u.phase].hp) {
        const Phase& p = u.ed->phases[u.phase++]; emit(EV_PHASE, u.id, -1, 0, false, u.phase, p.say); say(u.name + ": \"" + p.say + "\"");
        Ctx c; c.powMul = 1; applyFx(u, p.fx, -1, c); if (!u.alive) break;
    }
}
