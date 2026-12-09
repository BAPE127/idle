// Status-effect manager, targeting and ability resolution.
#include "combat.h"

static Ability& minionAbility() { static Ability a; if (a.fx.empty()) { a.name = "Strike"; a.anim = "slash"; a.tm = TM_ENEMY; Fx f; f.t = F_DMG; f.tg = T_T; f.m = 1.0f; a.fx.push_back(f); } return a; }

std::vector<int> Battle::resolve(const Unit& u, Tgt t, int target) {
    std::vector<int> out; int es = 1 - u.side;
    auto side = [&](int sd, bool skipSelf, int skipId) { for (auto& x : units) if (x.alive && x.side == sd && !(skipSelf && x.id == u.id) && x.id != skipId) out.push_back(x.id); };
    switch (t) {
    case T_T: if (target >= 0 && target < (int)units.size() && units[target].alive) out.push_back(target); break;
    case T_EA: side(es, false, -1); break;
    case T_EO: side(es, false, target); break;
    case T_ER: { std::vector<int> en = enemiesOf(u); if (!en.empty()) out.push_back(en[rng.range((int)en.size())]); break; }
    case T_S: out.push_back(u.id); break;
    case T_AA: side(u.side, false, -1); break;
    case T_AO: side(u.side, true, -1); break;
    case T_AL: { int best = -1; double bf = 2; for (auto& x : units) if (x.alive && x.side == u.side) { double f = x.hp / x.maxHp; if (f < bf - 1e-9) { bf = f; best = x.id; } } if (best >= 0) out.push_back(best); break; }
    case T_AR: { std::vector<int> al = alliesOf(u); if (!al.empty()) out.push_back(al[rng.range((int)al.size())]); break; }
    default: break; }
    return out;
}
std::vector<int> Battle::affected(int unit, int cmd, int target) const {
    std::vector<int> out; const Unit* u = cptr(unit); if (!u || cmd < 0 || cmd >= (int)u->abil.size() || !u->abil[cmd]) return out;
    Battle* self = const_cast<Battle*>(this); Rng saved = rng; const Ability& a = *u->abil[cmd];
    for (auto& f : a.fx) { if (f.t == F_SUMMON || f.t == F_REVIVE) continue; if (f.tg == T_ER || f.tg == T_AR) { for (int i : self->enemiesOf(*u)) if (std::find(out.begin(), out.end(), i) == out.end() && f.tg == T_ER) out.push_back(i); continue; }
        for (int i : self->resolve(*u, f.tg, target)) if (std::find(out.begin(), out.end(), i) == out.end()) out.push_back(i); }
    self->rng = saved; return out;
}

std::vector<Battle::Preview> Battle::preview(int unit, int cmd, int target) const {
    std::vector<Preview> out; const Unit* u = cptr(unit); if (!u || cmd < 0 || cmd >= (int)u->abil.size() || !u->abil[cmd]) return out; const Ability& a = *u->abil[cmd]; bool ult = a.cost > 0;
    Battle* self = const_cast<Battle*>(this); Rng saved = rng; auto slot = [&](int id) -> Preview& { for (auto& p : out) if (p.id == id) return p; Preview p; p.id = id; p.rel = elemRel(u->elem, units[id].elem); out.push_back(p); return out.back(); };
    int tgt = a.tm == TM_SELF ? unit : (a.tm == TM_AOE || a.tm == TM_ALLIES ? -1 : target);
    for (auto& f : a.fx) {
        if (f.t == F_SUMMON || f.t == F_REVIVE) continue; std::vector<int> t; double share = 1;
        if (f.tg == T_ER) { t = self->enemiesOf(*u); share = 1.0 / std::max<size_t>(1, t.size()); } else if (f.tg == T_AR) { t = self->alliesOf(*u); share = 1.0 / std::max<size_t>(1, t.size()); } else t = self->resolve(*u, f.tg, tgt);
        for (int id : t) { Preview& p = slot(id); const Unit& x = units[id];
            if (f.t == F_DMG && x.side != u->side) p.dmg += estimateDamage(*u, x, f, ult) * (f.tg == T_ER ? 1.0 : 1.0) * (ult ? u->ultMult : 1.0) * share;
            else if (f.t == F_HEAL) p.heal += (f.mh > 0 ? x.maxHp * f.mh : effAtk(*u) * f.m) * (1 + u->mods[M_HEAL_POW]) * g_healK * (ult ? u->ultMult : 1.0) * share; }
    }
    self->rng = saved; return out;
}
void Battle::addEffect(Unit& dst, int kind, int turns, float v, double dot, int src) {
    if (!dst.alive || turns <= 0) return;
    bool grace = (src == dst.id && actor == dst.id);
    if (effIsDot(kind)) { int n = 0, first = -1; for (size_t i = 0; i < dst.fx.size(); i++) if (dst.fx[i].kind == kind) { n++; if (first < 0) first = (int)i; } if (n >= 8) dst.fx.erase(dst.fx.begin() + first); }
    else for (auto& e : dst.fx) if (e.kind == kind) { e.turns = std::max(e.turns, turns); e.v = std::max(e.v, v); if (dot > e.dot) e.dot = dot; if (grace) e.grace = true; emit(EV_EFFECT, src, dst.id, (float)e.turns, false, kind); return; }
    Effect e; e.kind = kind; e.turns = turns; e.v = v; e.dot = dot; e.src = src; e.grace = grace; dst.fx.push_back(e);
    emit(EV_EFFECT, src, dst.id, (float)turns, false, kind); say(strf("%s is afflicted with %s.", dst.name.c_str(), EFF_LABEL[kind]) );
    if (effIsBuff(kind)) { if (!log.empty() && record) log.back() = dst.name + " gains " + EFF_LABEL[kind] + "."; }
}
bool Battle::tryApply(Unit& src, Unit& dst, const Fx& f, bool forceLand) {
    int k = f.e; if (!dst.alive || k < 0) return false; bool debuff = effIsDebuff(k), buff = effIsBuff(k);
    if (debuff && dst.has(EF_NODEBUFF)) { emit(EV_RESIST, src.id, dst.id, 0, false, k, "Immune"); return false; }
    if (buff && dst.has(EF_NOBUFF)) { emit(EV_RESIST, src.id, dst.id, 0, false, k, "Blocked"); return false; }
    if (debuff && src.side != dst.side && !forceLand) {
        int rel = elemRel(src.elem, dst.elem); double diff = effAcc(src) + (rel > 0 ? 15 : (rel < 0 ? -15 : 0)) - effRes(dst); if (dst.weak == k) diff += 25;
        double p = f.pr * clampv(1 + diff / 100.0, 0.1, 1.5); if (dst.boss && effIsCC(k)) p *= 0.5;
        p = clampv(p, 0.03, 0.97);
        if (!rng.chance(p)) { emit(EV_RESIST, src.id, dst.id, (float)p, false, k, "Resisted"); say(dst.name + " resists " + EFF_LABEL[k] + "."); return false; }
    } else if (f.pr < 1 && !forceLand && !rng.chance(f.pr)) return false;
    double dot = 0;
    if (effIsDot(k)) dot = effAtk(src) * f.m * g_dmgK * (k == EF_BURN ? 1.1 : (k == EF_BLEED ? 0.9 : 1.0)) * (dst.weak == k ? 1.5 : 1.0);
    else if (k == EF_HOT) dot = effAtk(src) * f.m * g_healK * (1 + src.mods[M_HEAL_POW]);
    addEffect(dst, k, f.d, f.v, dot, src.id); return true;
}
void Battle::cleanseUnit(Unit& u, int n) { for (auto it = u.fx.begin(); it != u.fx.end() && n > 0;) if (effIsDebuff(it->kind)) { emit(EV_CLEAR, -1, u.id, 0, false, it->kind); it = u.fx.erase(it); n--; } else ++it; }
void Battle::dispelUnit(Unit& u, int n) { for (auto it = u.fx.begin(); it != u.fx.end() && n > 0;) if (effIsBuff(it->kind)) { emit(EV_CLEAR, -1, u.id, 0, false, it->kind); it = u.fx.erase(it); n--; } else ++it; }

void Battle::tickStart(Unit& u) {
    std::vector<Effect> fxs = u.fx;
    for (auto& e : fxs) { if (!u.alive) return; Unit* src = ptr(e.src); Unit& s = src ? *src : u;
        if (effIsDot(e.kind)) { if (e.dot > 0) dealFixed(s, u, e.dot * (u.boss ? 0.85 : 1.0), false, 1); }
        else if (e.kind == EF_REGEN) healUnit(u, u, u.maxHp * e.v);
        else if (e.kind == EF_HOT) healUnit(s, u, e.dot);
    }
    if (u.alive && S.poison && u.side == 0 && !u.summoned) dealFixed(u, u, u.maxHp * 0.015, false, 1);
}
void Battle::tickEnd(Unit& u) {
    for (auto it = u.fx.begin(); it != u.fx.end();) { if (it->grace) { it->grace = false; ++it; continue; } if (--it->turns <= 0) { if (it->kind != EF_CHARGE) emit(EV_CLEAR, -1, u.id, 0, false, it->kind); it = u.fx.erase(it); } else ++it; }
    if (u.shieldT > 0 && --u.shieldT <= 0) { u.shield = 0; }
}

void Battle::spawn(Unit& owner, const Fx& f) {
    int cnt = 0; for (auto& u : units) if (u.alive && u.summoned && u.side == owner.side) cnt++;
    for (int i = 0; i < f.n && cnt < 5 && units.size() < 60; i++, cnt++) {
        Unit u; u.id = (int)units.size(); u.side = owner.side; u.summoned = true; u.owner = owner.id; u.sm = f.sm; u.name = f.sm; if (!u.name.empty()) u.name[0] = (char)toupper(u.name[0]); u.slot = 5 + cnt; u.cls = f.sm == "wolf" ? 2 : 0; u.elem = owner.elem; u.rarity = 0;
        u.maxHp = u.hp = std::max(10.0, owner.maxHp * f.hp); u.atk = owner.atk * f.at; u.def = owner.def * 0.6; u.spd = owner.spd * 0.9; u.crit = 0.05; u.cdmg = 1.5; u.acc = owner.acc; u.res = owner.res * 0.5; u.melee = f.sm != "spirit";
        u.life = std::max(2, f.d); u.tier = 3; u.abil = {&minionAbility()}; u.tm = 35 + 10 * i; u.boss = false; u.weak = -1;
        units.push_back(u); emit(EV_SUMMON, owner.id, u.id, 0, false, 0, f.sm); say(owner.name + " summons a " + f.sm + ".");
    }
}
void Battle::reviveUnit(Unit& u, double frac) {
    if (u.alive && u.hp > 0) return; u.alive = true; u.hp = std::max(1.0, u.maxHp * frac); u.fx.clear(); u.shield = 0; u.tm = 25; u.charging = -1;
    emit(EV_REVIVE, -1, u.id, 0, false, 0, "Revived!"); say(u.name + " is revived."); for (size_t k = 0; k < u.abil.size() && k < 8; k++) u.cdLeft[k] = std::max(u.cdLeft[k], 1);
}

void Battle::applyFx(Unit& u, const std::vector<Fx>& fx, int target, const Ctx& c) {
    for (auto& f : fx) {
        if (over) return;
        switch (f.t) {
        case F_DMG: {
            if (f.mh > 0) { for (int ti : resolve(u, f.tg, target)) { Unit& t = units[ti]; if (t.alive) dealFixed(u, t, t.maxHp * f.mh * c.powMul, false, 5); } break; }   // true damage: % of the target's max HP, ignores DEF (healer / cleanse pressure)
            if (f.tg == T_ER) { for (int h = 0; h < std::max(1, f.n); h++) { std::vector<int> t = resolve(u, T_ER, target); if (t.empty()) break; dealDamage(u, units[t[0]], f, c); if (!u.alive) break; } break; }
            std::vector<int> tg = resolve(u, f.tg, target); Ctx cc = c; cc.single = c.single && f.tg == T_T;
            for (int ti : tg) for (int h = 0; h < std::max(1, f.n); h++) { Unit& t = units[ti]; if (!t.alive) break; dealDamage(u, t, f, cc); if (!u.alive) break; }
            break; }
        case F_HEAL: for (int ti : resolve(u, f.tg, target)) { Unit& t = units[ti]; double a = f.mh > 0 ? t.maxHp * f.mh : effAtk(u) * f.m; healUnit(u, t, a * c.powMul); } break;
        case F_SHIELD: for (int ti : resolve(u, f.tg, target)) { Unit& t = units[ti]; addShield(t, t.maxHp * f.mh * c.powMul, std::max(1, f.d)); } break;
        case F_EFF: for (int ti : resolve(u, f.tg, target)) tryApply(u, units[ti], f); break;
        case F_CLEANSE: for (int ti : resolve(u, f.tg, target)) cleanseUnit(units[ti], f.n); break;
        case F_DISPEL: for (int ti : resolve(u, f.tg, target)) dispelUnit(units[ti], f.n); break;
        case F_TM: for (int ti : resolve(u, f.tg, target)) { Unit& t = units[ti]; if (f.v < 0 && t.boss) { t.tm = clampv(t.tm + f.v * 100 * 0.6, 0.0, 100.0); } else t.tm = clampv(t.tm + f.v * 100, 0.0, 100.0); emit(EV_TM, u.id, ti, f.v); } break;
        case F_EXTRA: for (int ti : resolve(u, f.tg, target)) { Unit& t = units[ti]; if (t.extraCool > 0 || t.extraPending) continue; t.extraCool = 3; if (ti == u.id) t.extraPending = true; else extraQ.push_back(ti); emit(EV_TEXT, u.id, ti, 0, false, 5, "Extra turn!"); say(t.name + " gains an extra turn."); } break;
        case F_ENERGY: for (int ti : resolve(u, f.tg, target)) units[ti].energy = clampv(units[ti].energy + f.v, 0.0, 100.0); break;
        case F_CD: for (int ti : resolve(u, f.tg, target)) { Unit& t = units[ti]; for (size_t k = 1; k < t.abil.size() && k < 8; k++) if (t.abil[k] && t.abil[k]->cost == 0) t.cdLeft[k] = std::max(0, t.cdLeft[k] + (int)f.m); } break;
        case F_SUMMON: spawn(u, f); break;
        case F_REVIVE: { if (f.tg == T_S) { reviveUnit(u, f.mh); break; } if (target >= 0 && target < (int)units.size() && !units[target].alive && units[target].side == u.side && !S.noHeal) reviveUnit(units[target], f.mh); break; }
        default: break; }
    }
}

void Battle::execute(Unit& u, int cmd, int target) {
    Ctx c;
    if (cmd == CMD_DEFEND) { addEffect(u, EF_GUARD, 1, 0.5f, 0, u.id); u.energy = std::min(100.0, u.energy + 12); emit(EV_ACT, u.id, u.id, 0, false, CMD_DEFEND, "Defend"); say(u.name + " defends."); return; }
    const Ability& a = *u.abil[cmd]; bool ult = a.cost > 0;
    if (a.tm == TM_SELF) target = u.id; if (a.tm == TM_AOE || a.tm == TM_ALLIES) target = -1;
    if (ult) { u.energy = std::max(0.0, u.energy - a.cost); u.ultsCast++; c.ult = true; c.powMul = u.ultMult; } else if (cmd == 0) c.basic = true; else c.skill = true;
    if (cmd != 0 && !ult) u.cdLeft[cmd] = a.cd;
    emit(EV_ACT, u.id, target, 0, ult, cmd, a.name); say(u.name + " uses " + a.name + ".");
    c.single = a.tm == TM_ENEMY; c.srcAbility = cmd;
    applyFx(u, a.fx, target, c);
    if (c.basic && u.alive) {
        Unit* t = target >= 0 ? ptr(target) : nullptr;
        if (t && t->alive) { Fx f; if (u.mods[M_STUN_CH] > 0 && rng.chance(u.mods[M_STUN_CH])) { f.e = EF_STUN; f.d = 1; f.pr = 1; tryApply(u, *t, f); }
            if (t->alive && u.mods[M_BLEED_CH] > 0 && rng.chance(u.mods[M_BLEED_CH])) { Fx b; b.e = EF_BLEED; b.d = 2; b.m = 0.25f; b.pr = 1; tryApply(u, *t, b); } }
        if (u.mods[M_MULTI] > 0 && rng.chance(u.mods[M_MULTI])) { std::vector<int> en = enemiesOf(u); if (!en.empty()) { Fx f; f.t = F_DMG; f.m = 0.5f; f.fixed = false; Ctx cc; cc.noCounter = true; dealDamage(u, units[en[rng.range((int)en.size())]], f, cc); } }
    }
    if (u.alive && !ult) u.energy = std::min(100.0, u.energy + DB.bal.enPerHit * (cmd == 0 ? 1.0 : 0.7) * (1 + u.mods[M_ENERGY_GAIN]) * (u.side == 0 ? S.energyMul : 1.f));
}
