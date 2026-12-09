// Enemy / auto-battle AI. Same rules as the player: it only uses what canUse() allows.
// Level 0 random, 1 damage-greedy, 2 + simple support/CC awareness, 3 full scoring (elements, kills, healers, CC value, buff upkeep). Bosses follow a data rotation.
#include "combat.h"

static double ccValue(int k) { switch (k) { case EF_STUN: case EF_FREEZE: case EF_SLEEP: return 26; case EF_FEAR: return 18; case EF_SILENCE: return 12; default: return 0; } }
static double debuffValue(int k, double v) {
    if (effIsCC(k) || k == EF_SILENCE) return ccValue(k);
    switch (k) { case EF_POISON: case EF_BURN: case EF_BLEED: return 15; case EF_DEF_DOWN: return 14; case EF_VULN: return 14; case EF_ATK_DOWN: return 11; case EF_SPD_DOWN: return 9; case EF_ACC_DOWN: return 7; case EF_HEAL_DOWN: return 6; case EF_NOBUFF: return 6; case EF_NOHEAL: return 6; default: return 5; }
}
static double buffValue(int k, double v, const Unit& t) {
    double hpf = t.hp / t.maxHp;
    switch (k) { case EF_ATK_UP: return 13 + 20 * v; case EF_DEF_UP: return 9 + 12 * v; case EF_SPD_UP: return 12 + 15 * v; case EF_CR_UP: case EF_CD_UP: return 8 + 10 * v; case EF_ACC_UP: return 4; case EF_REGEN: case EF_HOT: return 10 + 20 * (1 - hpf);
        case EF_IMMUNE: return 6 + 40 * (1 - hpf); case EF_COUNTER: return 9; case EF_REFLECT: return 8; case EF_NODEBUFF: return 7; case EF_TAUNT: return t.cls == 1 ? 14 : 3; case EF_GUARD: return 4; default: return 4; }
}

double Battle::scoreAbility(Unit& u, int idx, int target, int lvl) const {
    const Ability& a = *u.abil[idx]; Battle* self = const_cast<Battle*>(this); bool ult = a.cost > 0; double s = 0;
    std::vector<int> en = enemiesOf(u), al = alliesOf(u); double avgAtk = 1; for (int i : en) avgAtk += units[i].atk; avgAtk /= std::max<size_t>(1, en.size());
    for (auto& f : a.fx) {
        std::vector<int> tg; double share = 1;
        if (f.tg == T_ER) { tg = en; share = 1.0 / std::max<size_t>(1, en.size()); } else if (f.tg == T_AR) { tg = al; share = 1.0 / std::max<size_t>(1, al.size()); }
        else tg = self->resolve(u, f.tg, target);
        switch (f.t) {
        case F_DMG: for (int ti : tg) { const Unit& t = units[ti]; double hits = std::max(1, f.n) * share * (f.tg == T_ER ? 1.0 : 1.0); if (f.tg == T_ER) hits = std::max(1, f.n) * share;
                double est = estimateDamage(u, t, f, ult) / std::max(1, f.n) * hits * u.ultMult * (ult ? 1.0 : 1.0); double eff = std::min(est, t.hp + t.shield);
                double v = 100.0 * eff / t.maxHp; if (lvl >= 3) { if (est >= t.hp + t.shield && !t.summoned) v += 22; v *= 1 + 0.25 * (t.atk / avgAtk - 1); if (t.cls == 5) v *= 1.15; if (t.boss) v *= 1.3; if (t.summoned) v *= 0.12; } s += v; } break;
        case F_HEAL: for (int ti : tg) { const Unit& t = units[ti]; double amt = (f.mh > 0 ? t.maxHp * f.mh : effAtk(u) * f.m) * (1 + u.mods[M_HEAL_POW]) * g_healK * u.ultMult; double real = std::min(amt * share, t.maxHp - t.hp);
                double v = 110.0 * real / t.maxHp; if (lvl >= 3 && t.hp / t.maxHp < 0.4) v *= 1.6; s += v; } break;
        case F_SHIELD: if (lvl < 2) break; for (int ti : tg) { const Unit& t = units[ti]; s += 55.0 * f.mh * (t.shield > 0 ? 0.4 : 1.0) * (t.hp / t.maxHp < 0.8 ? 1.3 : 1.0); } break;
        case F_EFF: { if (lvl < 2) break; double k = lvl >= 3 ? 1.0 : 0.6;
            for (int ti : tg) { const Unit& t = units[ti]; if (t.has(f.e)) continue; if (effIsDebuff(f.e)) { if (t.side == u.side) { s -= 20; continue; }
                    double v = debuffValue(f.e, f.v) * f.pr * share; if (effIsCC(f.e) && lvl >= 3) v *= 1 + 0.4 * (t.atk / avgAtk - 0.8); if (t.boss && effIsCC(f.e)) v *= 0.4; s += v * k; }
                else if (t.side == u.side) s += buffValue(f.e, f.v, t) * share * k; } break; }
        case F_CLEANSE: if (lvl < 2) break; for (int ti : tg) s += 9.0 * std::min(units[ti].debuffs(), std::max(1, f.n)); break;
        case F_DISPEL: if (lvl < 2) break; for (int ti : tg) s += 8.0 * std::min(units[ti].buffs(), std::max(1, f.n)); break;
        case F_TM: if (lvl < 2) break; for (int ti : tg) { const Unit& t = units[ti]; double v = f.v * 38 * share * (1 + (t.atk / avgAtk) * 0.3); s += t.side == u.side ? v : -v; } break;
        case F_EXTRA: if (lvl < 2) break; s += 30; break;
        case F_ENERGY: if (lvl < 2) break; for (int ti : tg) s += f.v * 0.22 * (units[ti].side == u.side ? 1 : -1); break;
        case F_SUMMON: if (lvl < 2) break; { int cnt = 0; for (auto& x : units) if (x.alive && x.summoned && x.side == u.side) cnt++; s += cnt >= 4 ? 0 : 22.0 * f.n; } break;
        case F_REVIVE: s += 70; break;
        default: break; }
    }
    return s;
}

Battle::Choice Battle::aiChoose(Unit& u) {
    Choice best; int lvl = u.side == 0 || u.boss ? 3 : clampv(u.tier, 0, 3);
    std::vector<int> ready; for (size_t i = 0; i < u.abil.size(); i++) if (canUse(u, (int)i)) ready.push_back((int)i);
    if (ready.empty()) { best.cmd = CMD_DEFEND; best.score = 0; return best; }
    auto pickTarget = [&](int idx, double& sc) { const Ability& a = *u.abil[idx]; int bt = -1; sc = -1e9;
        if (a.tm == TM_ENEMY || a.tm == TM_ALLY || a.tm == TM_DEAD) { for (int t : targetsFor(u.id, idx)) { double v = scoreAbility(u, idx, t, lvl); if (a.tm == TM_DEAD) v = 70; if (a.tm == TM_ALLY && lvl >= 3) v += 6.0 * (1 - units[t].hp / units[t].maxHp); if (v > sc + 1e-9) { sc = v; bt = t; } } }
        else { sc = scoreAbility(u, idx, -1, lvl); bt = a.tm == TM_SELF ? u.id : -1; }
        return bt; };
    if (lvl == 0) { int idx = ready[rng.range((int)ready.size())]; std::vector<int> t = targetsFor(u.id, idx); best.cmd = idx; best.target = t.empty() ? -1 : t[rng.range((int)t.size())]; if (u.abil[idx]->tm == TM_SELF) best.target = u.id; return best; }
    if (u.boss && !u.rot.empty()) {   // scripted boss: ultimate when ready, otherwise the rotation
        int ui = u.ultIdx(); if (ui >= 0 && canUse(u, ui)) { double sc; best.cmd = ui; best.target = pickTarget(ui, sc); return best; }
        for (size_t k = 0; k < u.rot.size(); k++) { int idx = u.rot[(u.rotPos + k) % u.rot.size()]; if (idx < (int)u.abil.size() && canUse(u, idx)) { double sc; u.rotPos = (int)((u.rotPos + k + 1) % u.rot.size()); best.cmd = idx; best.target = pickTarget(idx, sc); return best; } }
    }
    for (int idx : ready) { double sc; int t = pickTarget(idx, sc); if (lvl < 3) sc += (double)rng.range(1000) / 1000.0 * 14; if (idx == 0) sc *= 0.92; if (sc > best.score) { best.score = sc; best.cmd = idx; best.target = t; } }
    return best;
}

void Battle::runTurnAI(Unit& u) {
    if (u.has(EF_FEAR)) { std::vector<int> al; for (int i : alliesOf(u)) if (i != u.id) al.push_back(i); int t = al.empty() ? u.id : al[rng.range((int)al.size())]; emit(EV_TEXT, u.id, u.id, 0, false, EF_FEAR, "Terrified!"); say(u.name + " lashes out in fear!"); execute(u, 0, t); return; }
    if (u.charging >= 0) { int idx = u.charging; u.charging = -1; for (auto it = u.fx.begin(); it != u.fx.end();) if (it->kind == EF_CHARGE) it = u.fx.erase(it); else ++it; if (u.has(EF_SILENCE) || !u.abil[idx]) idx = 0; execute(u, idx, idx == 0 ? aiChoose(u).target : -1); return; }
    Choice ch = aiChoose(u);
    if (ch.cmd == CMD_DEFEND) { execute(u, CMD_DEFEND, -1); return; }
    const Ability& a = *u.abil[ch.cmd];
    if (a.tele && u.side == 1) { u.charging = ch.cmd; addEffect(u, EF_CHARGE, 2, 0, 0, u.id); u.cdLeft[ch.cmd] = a.cd; emit(EV_WARN, u.id, -1, 0, false, ch.cmd, a.name); say(u.name + " is charging " + a.name + "!"); return; }
    execute(u, ch.cmd, ch.target);
}
