#include "combat.h"
static inline float mk(const Unit& u, int k) { return u.mech[k]; }
// Pacing constants: slow fights down so skills/ultimates matter and battles are watchable (~20-45s at parity).
static const double DMG_K = 0.34, HEAL_K = 0.5, SHIELD_K = 0.45;

void Battle::init(const BattleSetup& s) {
    S = s; rng.reseed(s.seed); units.clear(); units.reserve(64); events.clear(); time = 0; over = heroWin = timedOut = false;
    for (auto& i : s.units) {
        Unit u; u.id = (int)units.size(); u.side = i.side; u.slot = i.slot; u.heroIdx = i.heroIdx; u.hd = i.hd; u.ed = i.ed; u.name = i.name; u.cls = i.cls; u.elem = i.elem; u.rarity = i.rarity; u.level = i.level;
        u.maxHp = u.hp = std::max(1.0, i.st.hp); u.atk = i.st.atk; u.def = i.st.def; u.spd = i.st.spd; u.crit = i.crit; u.cdmg = i.cdmg; u.mods = i.mods; memcpy(u.mech, i.mech, sizeof u.mech);
        u.active = i.active; u.ult = i.ult; u.ultMult = i.ultMult; u.tier = i.tier; u.elite = i.elite; u.boss = i.boss; u.melee = i.melee;
        if (u.side == 1) { if (s.enemyHaste) u.spd *= 1.3; if (s.enemyArmor) u.def *= 1.4; if (s.enemyShield) u.shield = u.maxHp * 0.25; }
        else if (s.heroSlow) u.spd *= 0.8;
        u.energy = u.mods[M_START_ENERGY]; if (u.mech[MK_start_shield] > 0) u.shield += u.maxHp * u.mech[MK_start_shield] / 100.0;
        u.atkT = 0.4f + 0.12f * u.slot + (float)rng.uni() * 0.3f; u.actT = 2.0f + (u.active ? (float)(u.active->cd * 0.35) : 3.f) + (float)rng.uni();
        units.push_back(u);
    }
}
int Battle::aliveCount(int side, bool real) const { int n = 0; for (auto& u : units) if (u.alive && u.side == side && (!real || !u.summoned)) n++; return n; }
double Battle::sideHpFrac(int side) const { double h = 0, m = 0; for (auto& u : units) if (u.side == side && !u.summoned) { h += std::max(0.0, u.hp); m += u.maxHp; } return m > 0 ? h / m : 0; }
void Battle::emit(EvType t, int src, int dst, float val, bool crit, int aux, const std::string& txt) { if (!record) return; Ev e; e.t = t; e.src = src; e.dst = dst; e.val = val; e.crit = crit; e.aux = aux; e.text = txt; events.push_back(e); }
bool Battle::isAdv(int a, int b) const { return DB.bal.elemAdv[a] == b; }

double Battle::buffSum(const Unit& u, int stat) const { double v = 0; for (auto& b : u.buffs) if (b.stat == stat) v += b.v; return v; }
double Battle::effAtk(const Unit& u) const {
    double m = 1 + buffSum(u, BS_ATK) + u.auraAtk + u.bloodStacks * mk(u, MK_bloodlust) / 100.0 + u.vengStacks * mk(u, MK_vengeance) / 100.0;
    if (mk(u, MK_berserk) > 0) m += mk(u, MK_berserk) / 100.0 * (1 - clampv(u.hp / u.maxHp, 0.0, 1.0));
    return u.atk * clampv(m, 0.2, 6.0);
}
double Battle::effDef(const Unit& u) const { return u.def * clampv(1 + buffSum(u, BS_DEF) + u.auraDef, 0.1, 5.0); }
double Battle::effSpd(const Unit& u) const { return std::max(25.0, u.spd * clampv(1 + buffSum(u, BS_SPD) + u.auraSpd, 0.25, 3.0)); }
double Battle::effCrit(const Unit& u) const { return clampv(u.crit + buffSum(u, BS_CRIT), 0.0, 1.0); }

void Battle::refreshAuras() {
    for (auto& u : units) { u.auraAtk = u.auraDef = u.auraSpd = 0; }
    for (auto& a : units) { if (!a.alive) continue;
        float ka = mk(a, MK_aura_atk), kd = mk(a, MK_aura_def), ks = mk(a, MK_aura_spd); if (ka <= 0 && kd <= 0 && ks <= 0) continue;
        for (auto& b : units) if (b.alive && b.side == a.side) { b.auraAtk += ka / 100.f; b.auraDef += kd / 100.f; b.auraSpd += ks / 100.f; } }
}

std::vector<int> Battle::targets(Unit& u, Tgt t) {
    std::vector<int> out; int es = 1 - u.side; std::vector<int> en, al;
    for (auto& x : units) if (x.alive) { if (x.side == es) en.push_back(x.id); else al.push_back(x.id); }
    auto byslot = [&](int a, int b) { return units[a].slot < units[b].slot; };
    switch (t) {
    case T_E1: { for (int i : en) if (units[i].taunt > 0) { out.push_back(i); return out; } if (!en.empty()) out.push_back(*std::min_element(en.begin(), en.end(), byslot)); break; }
    case T_EB: { int best = -1; for (int i : en) if (!units[i].summoned && (best < 0 || units[i].slot > units[best].slot)) best = i; if (best < 0 && !en.empty()) best = en[0]; if (best >= 0) out.push_back(best); break; }
    case T_EA: out = en; break;
    case T_EF: { for (int i : en) if (units[i].slot < frontCount(es) || units[i].summoned) out.push_back(i); if (out.empty() && !en.empty()) { std::sort(en.begin(), en.end(), byslot); out.push_back(en[0]); if (en.size() > 1) out.push_back(en[1]); } break; }
    case T_ER: if (!en.empty()) out.push_back(en[rng.range((int)en.size())]); break;
    case T_EL: { int best = -1; for (int i : en) if (best < 0 || units[i].hp < units[best].hp) best = i; if (best >= 0) out.push_back(best); break; }
    case T_EH: { int best = -1; for (int i : en) if (!units[i].summoned && (best < 0 || units[i].atk > units[best].atk)) best = i; if (best < 0 && !en.empty()) best = en[0]; if (best >= 0) out.push_back(best); break; }
    case T_S: out.push_back(u.id); break;
    case T_AA: out = al; break;
    case T_AL: { int best = -1; for (int i : al) if (best < 0 || units[i].hp / units[i].maxHp < units[best].hp / units[best].maxHp) best = i; if (best >= 0) out.push_back(best); break; }
    case T_AR: if (!al.empty()) out.push_back(al[rng.range((int)al.size())]); break;
    case T_AH: { int best = -1; for (int i : al) if (best < 0 || units[i].atk > units[best].atk) best = i; if (best >= 0) out.push_back(best); break; }
    }
    return out;
}
int Battle::pickBasicTarget(Unit& u) {
    std::vector<int> en; for (auto& x : units) if (x.alive && x.side != u.side) en.push_back(x.id); if (en.empty()) return -1;
    for (int i : en) if (units[i].taunt > 0) return i;
    int c = u.cls;
    if (c == 2) { std::vector<int> t = targets(u, T_EB); return t.empty() ? -1 : t[0]; }                 // assassins strike the back line
    if (c == 3 && rng.chance(0.6)) { int b = en[0]; for (int i : en) if (units[i].hp < units[b].hp) b = i; return b; }   // rangers focus the weak
    if (c == 4 || c == 7) return en[rng.range((int)en.size())];                                          // casters pick freely
    std::vector<int> t = targets(u, T_E1); return t.empty() ? -1 : t[0];
}

void Battle::heal(Unit& s, Unit& t, double amt) {
    if (!t.alive || S.noHeal || amt <= 0) return;
    amt *= (1 + s.mods[M_HEAL_POW]) * HEAL_K; double room = t.maxHp - t.hp, real = std::min(room, amt); t.hp += real; s.healDone += real;
    double over = amt - real; if (over > 0 && mk(t, MK_overheal_shield) > 0) addShield(t, over * mk(t, MK_overheal_shield) / 100.0);
    emit(EV_HEAL, s.id, t.id, (float)amt);
}
void Battle::addShield(Unit& t, double a) { if (!t.alive) return; t.shield = std::min(t.shield + a * SHIELD_K, t.maxHp * 1.5); emit(EV_SHIELD, -1, t.id, (float)a); }
void Battle::addBuff(Unit& t, int stat, float v, float d) {
    if (!t.alive) return; if (v < 0 && t.boss) { v *= 0.6f; }
    for (auto& b : t.buffs) if (b.stat == stat && ((b.v > 0) == (v > 0))) { b.t = std::max(b.t, d); b.v = (v > 0) ? std::max(b.v, v) : std::min(b.v, v); return; }
    t.buffs.push_back({stat, v, d}); emit(EV_BUFF, -1, t.id, v, false, stat);
}
void Battle::addStatus(Unit& s, Unit& t, const Fx& f) {
    if (!t.alive) return;
    if (f.pr < 1 && !rng.chance(f.pr)) return; float d = f.d; if (t.boss && (f.st == ST_STUN || f.st == ST_FREEZE || f.st == ST_SILENCE)) d *= 0.4f;
    switch (f.st) {
    case ST_BURN: case ST_POISON: case ST_BLEED: { double dps = effAtk(s) * f.m * (1 + mk(s, MK_dot_amp) / 100.0); t.dots.push_back({f.st, dps, d, s.id}); emit(EV_STATUS, s.id, t.id, 0, false, f.st); break; }
    case ST_REGEN: t.dots.push_back({ST_REGEN, effAtk(s) * f.m * (1 + s.mods[M_HEAL_POW]), d, s.id}); emit(EV_STATUS, s.id, t.id, 0, false, ST_REGEN); break;
    case ST_STUN: t.stun = std::max(t.stun, d); emit(EV_STATUS, s.id, t.id, 0, false, ST_STUN); break;
    case ST_FREEZE: t.freeze = std::max(t.freeze, d); emit(EV_STATUS, s.id, t.id, 0, false, ST_FREEZE); break;
    case ST_SILENCE: t.silence = std::max(t.silence, d); emit(EV_STATUS, s.id, t.id, 0, false, ST_SILENCE); break;
    case ST_TAUNT: t.taunt = std::max(t.taunt, d); emit(EV_STATUS, s.id, t.id, 0, false, ST_TAUNT); break;
    }
}

double Battle::dealDamage(Unit& s, Unit& d, double mult, const DmgOpt& o) {
    if (!d.alive || !s.alive) return 0;
    double dodge = d.mods[M_DODGE] + mk(d, MK_dodge) / 100.0 + buffSum(d, BS_DODGE);
    if (o.canDodge && dodge > 0 && rng.chance(clampv(dodge, 0.0, 0.75))) { emit(EV_MISS, s.id, d.id); return 0; }
    double raw = effAtk(s) * mult; bool crit = o.forceCrit || rng.chance(effCrit(s));
    if (crit) raw *= s.cdmg;
    if (o.skill || o.ult) raw *= 1 + s.mods[M_SKILL_DMG]; if (o.ult) raw *= 1 + s.mods[M_ULT_DMG];
    if (mk(s, MK_execute) > 0 && d.hp / d.maxHp < 0.35) raw *= 1 + mk(s, MK_execute) / 100.0;
    if (o.ex > 0 && d.hp / d.maxHp < 0.35) raw *= 1 + o.ex;
    if (mk(s, MK_sniper) > 0 && !d.summoned && d.slot >= frontCount(d.side)) raw *= 1 + mk(s, MK_sniper) / 100.0;
    if (mk(s, MK_shield_break) > 0 && d.shield > 0) { raw *= 1 + mk(s, MK_shield_break) / 100.0; d.shield *= 0.7; }
    if (mk(s, MK_siege) > 0 && (d.boss || d.elite)) raw *= 1 + mk(s, MK_siege) / 100.0;
    if (d.markT > 0) raw *= 1 + d.markAmp;
    if (mk(s, MK_focus_fire) > 0) { if (s.focusTarget == d.id) s.focusStacks = std::min(8, s.focusStacks + 1); else { s.focusTarget = d.id; s.focusStacks = 0; } raw *= 1 + s.focusStacks * mk(s, MK_focus_fire) / 100.0; }
    if (mk(s, MK_assassin_opening) > 0 && !s.opened) { s.opened = true; raw *= 1 + mk(s, MK_assassin_opening) / 100.0; }
    if (mk(s, MK_berserk) > 0) {}  // handled in effAtk
    if (isAdv(s.elem, d.elem)) raw *= DB.bal.advMult * (1 + mk(s, MK_elem_mastery) / 100.0); else if (isAdv(d.elem, s.elem)) raw *= DB.bal.disMult;
    if (S.glass) raw *= 1.5;
    double pen = clampv((double)(o.pen + s.mods[M_PEN] + mk(s, MK_pierce) / 100.0), 0.0, 0.9);
    double A = effAtk(s), D = effDef(d) * (1 - pen); raw *= A / (A + D);
    raw *= 1 - clampv((double)(d.mods[M_DMG_RED] + mk(d, MK_damage_reduction) / 100.0), 0.0, 0.8);
    raw = std::max(1.0, raw * DMG_K);
    double absorbed = std::min(d.shield, raw); d.shield -= absorbed; double dmg = raw - absorbed; d.hp -= dmg; s.dmgDealt += raw; d.dmgTaken += dmg;
    d.flash = 0.18f; d.hitT = 0.25f; emit(EV_HIT, s.id, d.id, (float)raw, crit);
    double en = 1 + s.mods[M_ENERGY_GAIN] + mk(s, MK_ult_surge) / 100.0; double en2 = 1 + d.mods[M_ENERGY_GAIN] + mk(d, MK_ult_surge) / 100.0;
    if (o.basic) s.energy = std::min(100.0, s.energy + DB.bal.enPerHit * en);
    d.energy = std::min(100.0, d.energy + DB.bal.enPerHurt * en2);
    double ls = s.mods[M_LIFESTEAL] + mk(s, MK_lifesteal) / 100.0 + o.ls; if (ls > 0) heal(s, s, raw * ls);
    float th = mk(d, MK_thorns) / 100.f + (float)buffSum(d, BS_THORNS); if (th > 0 && s.alive && d.alive) { s.hp -= raw * th; s.flash = 0.12f; emit(EV_HIT, d.id, s.id, (float)(raw * th)); if (s.hp <= 0) kill(s, d.id); }
    if (o.basic && d.alive) {
        if (mk(d, MK_frost_armor) > 0) addBuff(s, BS_SPD, -mk(d, MK_frost_armor) / 100.f, 3);
        if (mk(d, MK_provoke) > 0 && rng.chance(mk(d, MK_provoke) / 100.0)) d.taunt = 2;
        if (mk(d, MK_counter) > 0 && !o.noCounter && s.alive && rng.chance(mk(d, MK_counter) / 100.0)) { DmgOpt c; c.basic = false; c.noCounter = true; c.canDodge = false; dealDamage(d, s, 0.8, c); }
    }
    if (d.hp <= 0 && d.alive) kill(d, s.id);
    if (crit && o.basic && mk(s, MK_crit_heal) > 0) { std::vector<int> t = targets(s, T_AL); if (!t.empty()) heal(s, units[t[0]], effAtk(s) * mk(s, MK_crit_heal) / 100.0); }
    return raw;
}
void Battle::kill(Unit& d, int killerId) {
    if (!d.alive) return;
    if (mk(d, MK_revive_once) > 0 && !d.reviveUsed) { d.reviveUsed = true; d.hp = d.maxHp * mk(d, MK_revive_once) / 100.0; d.dots.clear(); d.stun = d.freeze = 0; emit(EV_TEXT, d.id, d.id, 0, false, 1, "Undying!"); return; }
    if (d.ed && d.ed->revive && !d.reviveUsed) { d.reviveUsed = true; d.hp = d.maxHp * 0.5; d.dots.clear(); emit(EV_TEXT, d.id, d.id, 0, false, 1, "Reborn in flame!"); return; }
    d.alive = false; d.hp = 0; d.deathT = 0.6f; emit(EV_DEATH, killerId, d.id);
    Unit* k = ptr(killerId);
    if (k && k->alive && k->side != d.side) { k->kills++; if (mk(*k, MK_bloodlust) > 0) k->bloodStacks = std::min(k->bloodStacks + 1, 20);
        if (mk(*k, MK_soul_harvest) > 0) { heal(*k, *k, k->maxHp * mk(*k, MK_soul_harvest) / 100.0); k->energy = std::min(100.0, k->energy + 15); } }
    for (auto& a : units) if (a.alive && a.side == d.side && mk(a, MK_vengeance) > 0) a.vengStacks = std::min(a.vengStacks + 1, 10);
    if (mk(d, MK_summon_death) > 0 && !d.summoned) { Fx f; f.t = F_SUMMON; f.n = 1; f.sm = "spirit"; f.hp = mk(d, MK_summon_death) / 100.f; f.at = f.hp; f.d = 12; d.alive = true; spawn(d, f); d.alive = false; }
}
void Battle::spawn(Unit& o, const Fx& f) {
    int cnt = 0; for (auto& u : units) if (u.alive && u.summoned && u.side == o.side) cnt++;
    for (int i = 0; i < f.n && cnt < 5 && units.size() < 60; i++, cnt++) {
        Unit u; u.id = (int)units.size(); u.side = o.side; u.summoned = true; u.owner = o.id; u.sm = f.sm; u.name = f.sm; u.slot = 5 + cnt; u.cls = f.ranged ? 3 : 0; u.elem = o.elem; u.rarity = 0;
        u.maxHp = u.hp = std::max(10.0, o.maxHp * f.hp); u.atk = o.atk * f.at; u.def = o.def * 0.6; u.spd = o.spd * 0.9; u.crit = 0.05; u.cdmg = 1.5; u.melee = !f.ranged;
        u.life = f.d; u.tier = 0; u.atkT = 0.5f + 0.1f * i;
        int m = f.mech; if (m >= 0) u.mech[m] = m == MK_aura_heal ? 90.f : (m == MK_provoke ? 30.f : 12.f);
        units.push_back(u); emit(EV_SUMMON, o.id, u.id);
    }
}

void Battle::basicAttack(Unit& u) {
    int ti = pickBasicTarget(u); if (ti < 0) return; Unit& t = units[ti]; u.atkCount++;
    u.lungeTarget = ti; u.lunge = u.melee ? 0.28f : 0.12f; emit(EV_ATTACK, u.id, ti, 0, false, u.melee ? 1 : 0);
    DmgOpt o; o.basic = true; o.pen = 0; double mul = 1.0;
    double main = dealDamage(u, t, mul, o);
    if (main <= 0 && !t.alive) {}
    // mechanical on-hit effects ----------------------------------------------
    bool hitLanded = main > 0;
    if (hitLanded && t.alive) {
        float v;
        if ((v = mk(u, MK_burn_touch)) > 0) t.dots.push_back({ST_BURN, effAtk(u) * v / 100.0 * (1 + mk(u, MK_dot_amp) / 100.0), 3.f, u.id});
        if ((v = mk(u, MK_poison_touch)) > 0) t.dots.push_back({ST_POISON, effAtk(u) * v / 100.0 * (1 + mk(u, MK_dot_amp) / 100.0), 4.f, u.id});
        if ((v = mk(u, MK_bleed_touch)) > 0) t.dots.push_back({ST_BLEED, effAtk(u) * v / 100.0, 3.f, u.id});
        if (u.mods[M_BLEED_CH] > 0 && rng.chance(u.mods[M_BLEED_CH])) t.dots.push_back({ST_BLEED, effAtk(u) * 0.25, 3.f, u.id});
        if (rng.chance(mk(u, MK_stun_touch) / 100.0 + u.mods[M_STUN_CH])) { Fx f; f.st = ST_STUN; f.d = 1.0f; addStatus(u, t, f); }
        if ((v = mk(u, MK_slow_touch)) > 0) addBuff(t, BS_SPD, -v / 100.f, 3);
        if (mk(u, MK_silence_touch) > 0 && rng.chance(mk(u, MK_silence_touch) / 100.0)) { Fx f; f.st = ST_SILENCE; f.d = 2; addStatus(u, t, f); }
        if (mk(u, MK_thunder_stun) > 0 && u.atkCount % 4 == 0) { Fx f; f.st = ST_STUN; f.d = mk(u, MK_thunder_stun) / 10.f; addStatus(u, t, f); }
        if ((v = mk(u, MK_energy_siphon)) > 0) { double take = std::min(t.energy, (double)v); t.energy -= take; u.energy = std::min(100.0, u.energy + v); }
        if (mk(u, MK_mark_prey) > 0) { Unit* m = ptr(u.markTarget); if (!m || !m->alive || m->markT <= 0) { t.markT = 8; t.markAmp = mk(u, MK_mark_prey) / 100.f; u.markTarget = ti; } }
    }
    std::vector<int> others; for (auto& x : units) if (x.alive && x.side != u.side && x.id != ti) others.push_back(x.id);
    DmgOpt sec; sec.canDodge = false; sec.noCounter = true;
    if (mk(u, MK_cleave) > 0 && !others.empty()) { int best = -1; for (int i : others) if (units[i].slot > t.slot && (best < 0 || units[i].slot < units[best].slot)) best = i; if (best < 0) best = others[0]; dealDamage(u, units[best], mk(u, MK_cleave) / 100.0, sec); }
    float multi = mk(u, MK_multishot) / 100.f + u.mods[M_MULTI];
    if (multi > 0 && !others.empty()) for (int k = 0; k < 2 && !others.empty(); k++) { int i = others[rng.range((int)others.size())]; if (units[i].alive) dealDamage(u, units[i], multi, sec); }
    if (mk(u, MK_chain_arc) > 0 && !others.empty()) { int i = others[rng.range((int)others.size())]; if (units[i].alive) dealDamage(u, units[i], mk(u, MK_chain_arc) / 100.0, sec); }
    if (mk(u, MK_splash) > 0) for (int i : others) if (units[i].alive) dealDamage(u, units[i], mk(u, MK_splash) / 100.0, sec);
    if (mk(u, MK_double_strike) > 0 && rng.chance(mk(u, MK_double_strike) / 100.0)) u.atkT = 0.12f;
    if (mk(u, MK_crit_chain) > 0 && rng.chance(effCrit(u) * mk(u, MK_crit_chain) / 100.0 + 0.05)) u.atkT = 0.12f;
}

void Battle::applyFx(Unit& u, const std::vector<Fx>& fx, bool ult, float powMul) {
    for (auto& f : fx) {
        if (f.t == F_REVIVE) { Unit* best = nullptr; for (auto& a : units) if (!a.alive && a.side == u.side && !a.summoned && a.deathT <= 0.f && (!best || a.slot < best->slot)) best = &a; if (best && !S.noHeal) { best->alive = true; best->hp = best->maxHp * f.mh; best->stun = 1.0f; best->dots.clear(); emit(EV_TEXT, u.id, best->id, 0, false, 1, "Revived!"); } continue; }
        if (f.t == F_SUMMON) { spawn(u, f); continue; }
        if (f.t == F_ENERGY && f.tg >= T_E1 && f.tg <= T_EH) { for (int i : targets(u, f.tg)) units[i].energy = clampv(units[i].energy + f.v, 0.0, 100.0); continue; }
        std::vector<int> tg; int hits = 1;
        if (f.t == F_DMG) hits = std::max(1, f.n);
        for (int h = 0; h < hits; h++) {
            tg = targets(u, f.tg);
            for (int ti : tg) { Unit& t = units[ti]; if (!t.alive) continue;
                switch (f.t) {
                case F_DMG: { DmgOpt o; o.skill = !ult; o.ult = ult; o.pen = f.pen; o.ex = f.ex; o.ls = f.ls; o.forceCrit = f.cr; if (f.dash) { u.dashAnim = true; } dealDamage(u, t, f.m * powMul, o); break; }
                case F_HEAL: { double a = f.mh > 0 ? t.maxHp * f.mh * powMul : effAtk(u) * f.m * powMul; heal(u, t, a); break; }
                case F_SHIELD: addShield(t, effAtk(u) * f.m * powMul); break;
                case F_BUFF: addBuff(t, f.stat, f.v, f.d); break;
                case F_DEBUFF: addBuff(t, f.stat, -f.v, f.d); break;
                case F_STATUS: addStatus(u, t, f); break;
                case F_CLEANSE: { t.buffs.erase(std::remove_if(t.buffs.begin(), t.buffs.end(), [](const Unit::Buff& b) { return b.v < 0; }), t.buffs.end());
                    t.dots.erase(std::remove_if(t.dots.begin(), t.dots.end(), [](const Unit::Dot& d) { return d.kind != ST_REGEN; }), t.dots.end()); t.stun = t.freeze = t.silence = 0; break; }
                case F_ENERGY: t.energy = clampv(t.energy + f.v, 0.0, 100.0); break;
                default: break; }
            }
        }
    }
}
void Battle::cast(Unit& u, const Ability& a, bool ult) {
    u.castT = ult ? 0.9f : 0.5f; u.ultAnim = ult; u.dashAnim = false; emit(ult ? EV_ULT : EV_CAST, u.id, -1, 0, false, 0, a.name);
    float pm = ult ? u.ultMult : 1.f; applyFx(u, a.fx, ult, pm);
    bool boss = u.boss; (void)boss;
    if (!ult && mk(u, MK_echo_cast) > 0) applyFx(u, a.fx, false, mk(u, MK_echo_cast) / 100.f);
    if (!ult) { u.actT = a.cd; if (mk(u, MK_time_warp) > 0 && rng.chance(mk(u, MK_time_warp) / 100.0)) u.actT = 1.0f; } else u.energy = 0;
    for (auto& x : units) if (x.alive && x.side == u.side) {} // placeholder for future triggers
}

void Battle::act(Unit& u) {
    if (u.stun > 0 || u.freeze > 0) return;
    bool sil = u.silence > 0;
    if (u.energy >= 100 && !sil && u.ult && !u.summoned && u.tier >= 2 && !(manualUlt && u.side == 0)) { cast(u, *u.ult, true); u.atkT = std::max(u.atkT, 0.6f); return; }
    bool canActive = u.active && !sil && !u.summoned && u.tier >= 1 && !(S.noCast && u.side == 0);
    if (u.actT <= 0 && canActive) { cast(u, *u.active, false); u.atkT = std::max(u.atkT, 0.5f); return; }
    if (u.atkT <= 0) { basicAttack(u); u.atkT = (float)(1.5 / (effSpd(u) / 100.0)) ; }
}
bool Battle::ultReady(int id) const { if (id < 0 || id >= (int)units.size()) return false; const Unit& u = units[id]; return !over && u.alive && u.energy >= 100 && u.ult && !u.summoned && u.tier >= 2 && u.stun <= 0 && u.freeze <= 0 && u.silence <= 0; }
bool Battle::triggerUlt(int id) { if (!ultReady(id)) return false; Unit& u = units[id]; cast(u, *u.ult, true); u.atkT = std::max(u.atkT, 0.6f); return true; }
void Battle::applyPhase(Unit& u) {
    if (!u.ed || u.ed->phases.empty()) return;
    while (u.phase < (int)u.ed->phases.size() && u.hp / u.maxHp <= u.ed->phases[u.phase].hp) { const Phase& p = u.ed->phases[u.phase++]; emit(EV_PHASE, u.id, -1, 0, false, 0, p.say); u.castT = 0.8f; applyFx(u, p.fx, false, 1.f); }
}
void Battle::tick(Unit& u, float dt) {
    u.stun = std::max(0.f, u.stun - dt); u.freeze = std::max(0.f, u.freeze - dt); u.silence = std::max(0.f, u.silence - dt); u.taunt = std::max(0.f, u.taunt - dt); u.markT = std::max(0.f, u.markT - dt);
    u.lunge = std::max(0.f, u.lunge - dt); u.flash = std::max(0.f, u.flash - dt); u.castT = std::max(0.f, u.castT - dt); u.hitT = std::max(0.f, u.hitT - dt);
    for (size_t i = 0; i < u.buffs.size();) { u.buffs[i].t -= dt; if (u.buffs[i].t <= 0) u.buffs.erase(u.buffs.begin() + i); else i++; }
    if (u.stun <= 0 && u.freeze <= 0) { u.atkT -= dt; u.actT -= dt; }
    double dotDmg = 0;
    for (size_t i = 0; i < u.dots.size();) { auto& d = u.dots[i]; d.t -= dt;
        if (d.kind == ST_REGEN) { if (!S.noHeal) { double h = d.dps * dt * HEAL_K; u.hp = std::min(u.maxHp, u.hp + h); u.dotAcc -= (float)h * 0.0f; } }
        else dotDmg += d.dps * dt * DMG_K * (u.boss ? 0.8 : 1.0);
        if (d.t <= 0) u.dots.erase(u.dots.begin() + i); else i++; }
    if (S.poison && u.side == 0 && !u.summoned) dotDmg += u.maxHp * 0.015 * dt;
    if (dotDmg > 0) { double a = std::min(u.shield, dotDmg * 0.0); u.hp -= dotDmg - a; u.dotAcc += (float)dotDmg; u.dotAccT += dt; u.dmgTaken += dotDmg;
        if (u.dotAccT >= 0.5f) { emit(EV_HIT, -1, u.id, u.dotAcc, false, 1); u.dotAcc = 0; u.dotAccT = 0; u.flash = 0.1f; }
        if (u.hp <= 0) { int src = u.dots.empty() ? -1 : u.dots[0].src; kill(u, src); return; } }
    if (mk(u, MK_regen) > 0 && !S.noHeal) u.hp = std::min(u.maxHp, u.hp + u.maxHp * mk(u, MK_regen) / 1000.0 * dt * HEAL_K);
    if (mk(u, MK_aura_heal) > 0) { u.auraHealT -= dt; if (u.auraHealT <= 0) { u.auraHealT = 3; std::vector<int> t = targets(u, T_AL); if (!t.empty()) heal(u, units[t[0]], effAtk(u) * mk(u, MK_aura_heal) / 100.0); } }
    if (mk(u, MK_energy_aura) > 0) { u.auraEnT -= dt; if (u.auraEnT <= 0) { u.auraEnT = 10; for (auto& a : units) if (a.alive && a.side == u.side) a.energy = std::min(100.0, a.energy + mk(u, MK_energy_aura)); } }
    if (u.summoned) { u.life -= dt; if (u.life <= 0) { u.alive = false; u.deathT = 0.3f; emit(EV_DEATH, -1, u.id); return; } }
    if (u.boss) applyPhase(u);
}
void Battle::step(float dt) {
    if (over) return; time += dt; refreshAuras();
    for (auto& u : units) if (u.alive) tick(u, dt);
    for (auto& u : units) if (!u.alive && u.deathT > 0) u.deathT = std::max(0.f, u.deathT - dt);
    std::vector<int> order; for (auto& u : units) if (u.alive) order.push_back(u.id);
    std::sort(order.begin(), order.end(), [&](int a, int b) { return effSpd(units[a]) > effSpd(units[b]); });
    for (int id : order) { Unit& u = units[id]; if (u.alive && !over) act(u); }
    int ha = aliveCount(0), ea = aliveCount(1);
    if (ea == 0) { over = true; heroWin = true; } else if (ha == 0) { over = true; heroWin = false; }
    else if (time >= S.timeLimit) { over = true; heroWin = false; timedOut = true; }
}
void Battle::runToEnd(float dt) { bool rec = record; record = false; int guard = 0; while (!over && guard++ < 20000) step(dt); record = rec; }
