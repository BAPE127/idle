// Turn manager + turn meter. Turn meter runs 0..100; each unit fills at its Speed; the first to reach 100 acts. Ties: higher meter, then lower id.
#include "combat.h"

void Battle::say(const std::string& s) { if (!record) return; log.push_back(s); if (log.size() > 240) log.erase(log.begin(), log.begin() + 60); }
void Battle::emit(EvType t, int src, int dst, float val, bool crit, int aux, const std::string& txt) { if (!record) return; Ev e; e.t = t; e.src = src; e.dst = dst; e.val = val; e.crit = crit; e.aux = aux; e.text = txt; if (dst >= 0 && dst < (int)units.size()) e.hp = (float)std::max(0.0, units[dst].alive || t == EV_REVIVE ? units[dst].hp : 0.0); events.push_back(e); }
int Battle::aliveCount(int side, bool real) const { int n = 0; for (auto& u : units) if (u.alive && u.side == side && (!real || !u.summoned)) n++; return n; }
double Battle::sideHpFrac(int side) const { double h = 0, m = 0; for (auto& u : units) if (u.side == side && !u.summoned) { h += std::max(0.0, u.hp); m += u.maxHp; } return m > 0 ? h / m : 0; }
std::vector<int> Battle::enemiesOf(const Unit& u) const { std::vector<int> o; for (auto& x : units) if (x.alive && x.side != u.side) o.push_back(x.id); return o; }
std::vector<int> Battle::alliesOf(const Unit& u) const { std::vector<int> o; for (auto& x : units) if (x.alive && x.side == u.side) o.push_back(x.id); return o; }

// ---- derived stats (effects are multiplicative-additive on the base stat)
double Battle::effAtk(const Unit& u) const { double m = 1 + u.strength(EF_ATK_UP) - u.strength(EF_ATK_DOWN); return u.atk * clampv(m, 0.3, 4.0); }
double Battle::effDef(const Unit& u) const { double m = 1 + u.strength(EF_DEF_UP) - u.strength(EF_DEF_DOWN); return u.def * clampv(m, 0.2, 4.0); }
double Battle::effSpd(const Unit& u) const { double m = 1 + u.strength(EF_SPD_UP) - u.strength(EF_SPD_DOWN); return std::max(20.0, u.spd * clampv(m, 0.4, 2.5)); }
double Battle::effCrit(const Unit& u) const { return clampv(u.crit + u.strength(EF_CR_UP), 0.0, 1.0); }
double Battle::effCdmg(const Unit& u) const { return u.cdmg + u.strength(EF_CD_UP); }
double Battle::effAcc(const Unit& u) const { return u.acc + 100.0 * (u.strength(EF_ACC_UP) - u.strength(EF_ACC_DOWN)); }
double Battle::effRes(const Unit& u) const { return u.res; }
int Battle::elemRel(int a, int d) const { if (a < 0 || d < 0 || a > 5 || d > 5) return 0; if (DB.bal.elemAdv[a][d]) return 1; if (DB.bal.elemAdv[d][a]) return -1; return 0; }

void Battle::init(const BattleSetup& s) {
    S = s; rng.reseed(s.seed); units.clear(); units.reserve(64); events.clear(); log.clear(); time = 0; over = heroWin = timedOut = false; pending = false; actor = -1; roundDone = 0; passiveDepth = 0; extraQ.clear(); turnCount = 0;
    for (auto& i : s.units) {
        Unit u; u.id = (int)units.size(); u.side = i.side; u.slot = i.slot; u.heroIdx = i.heroIdx; u.hd = i.hd; u.ed = i.ed; u.name = i.name; u.cls = i.cls; u.elem = i.elem; u.rarity = i.rarity; u.level = i.level;
        u.maxHp = u.hp = std::max(1.0, i.st.hp); u.atk = i.st.atk; u.def = i.st.def; u.spd = i.st.spd; u.crit = i.crit; u.cdmg = i.cdmg; u.acc = i.acc; u.res = i.res; u.mods = i.mods;
        u.abil = i.abil; u.sig = i.sig; u.art = i.art; u.hasArt = i.hasArt; u.artRar = i.artRar; u.ultMult = i.ultMult; u.tier = i.tier; u.elite = i.elite; u.boss = i.boss; u.melee = i.melee; u.rot = i.rot; u.weak = i.weak; u.reviveFlag = i.revive;
        if (u.side == 1) { if (s.enemyHaste) u.spd *= 1.3; if (s.enemyArmor) u.def *= 1.4; if (s.enemyShield) { u.shield = u.maxHp * 0.25; u.shieldT = 99; } }
        else if (s.heroSlow) u.spd *= 0.8;
        u.energy = std::min(100.0, (double)u.mods[M_START_ENERGY]) * (u.side == 0 ? s.energyMul * s.energyMul : 1.0);
        for (size_t k = 0; k < u.abil.size() && k < 8; k++) u.cdLeft[k] = u.abil[k] ? u.abil[k]->cd0 : 0;
        units.push_back(u);
    }
    if (s.wardTurns > 0) for (auto& u : units) if (u.side == 1) addEffect(u, EF_NODEBUFF, s.wardTurns, 0, 0, -1);
    setupPassives();
}

int Battle::nextActor() {
    int best = -1; double bt = 1e18;
    for (auto& u : units) if (u.alive) {
        double need = std::max(0.0, (100.0 - u.tm) / effSpd(u));
        if (best < 0 || need < bt - 1e-9 || (fabs(need - bt) <= 1e-9 && u.tm > units[best].tm + 1e-9)) { best = u.id; bt = need; }
    }
    if (best < 0) return -1;
    for (auto& u : units) if (u.alive) u.tm = std::min(100.0, u.tm + bt * effSpd(u));
    units[best].tm = 100; time += bt;
    while (roundDone < (int)time) { roundDone++; for (auto& u : units) if (u.alive) firePassive(u, TR_ROUND, nullptr);
        if (S.purgeEvery > 0 && roundDone % S.purgeEvery == 0) { bool any = false; for (auto& u : units) if (u.alive && u.side == 0) { for (auto& e : u.fx) if (effIsBuff(e.kind)) any = true; dispelUnit(u, 99); } if (any) { emit(EV_TEXT, -1, -1, 0, false, 4, "Dispel Pulse!"); say("A dispel pulse strips your heroes' buffs."); } } }
    return best;
}

std::vector<OrderEntry> Battle::turnOrder(int count) const {
    std::vector<OrderEntry> out; std::vector<double> tmv(units.size()), sp(units.size()); std::vector<char> al(units.size());
    for (auto& u : units) { tmv[u.id] = u.tm; sp[u.id] = effSpd(u); al[u.id] = u.alive; }
    double t = 0;
    for (int k = 0; k < count; k++) {
        int best = -1; double bt = 1e18;
        for (size_t i = 0; i < units.size(); i++) if (al[i]) { double need = std::max(0.0, (100.0 - tmv[i]) / sp[i]); if (best < 0 || need < bt - 1e-9 || (fabs(need - bt) <= 1e-9 && tmv[i] > tmv[best] + 1e-9)) { best = (int)i; bt = need; } }
        if (best < 0) break;
        for (size_t i = 0; i < units.size(); i++) if (al[i]) tmv[i] = std::min(100.0, tmv[i] + bt * sp[i]);
        t += bt; tmv[best] = 0; out.push_back({best, t});
    }
    return out;
}

void Battle::checkEnd() {
    if (over) return;
    int ha = aliveCount(0), ea = aliveCount(1);
    if (ea == 0) { over = true; heroWin = true; pending = false; } else if (ha == 0) { over = true; heroWin = false; pending = false; }
}

bool Battle::beginTurn(Unit& u) {      // returns true when the unit may take an action
    u.tm = 0; u.turns++; turnCount++; if (u.extraCool > 0) u.extraCool--;
    emit(EV_TURN, u.id, -1);
    tickStart(u);
    if (!u.alive) { checkEnd(); return false; }
    firePassive(u, TR_TURN, nullptr); if (!u.alive) { checkEnd(); return false; }
    if (u.summoned) { u.life--; if (u.life < 0) { u.alive = false; emit(EV_DEATH, -1, u.id); return false; } }
    for (size_t k = 0; k < u.abil.size() && k < 8; k++) if (u.cdLeft[k] > 0) u.cdLeft[k]--;
    for (auto& e : u.fx) if (e.kind == EF_TAUNT && e.grace) {}  // grace flags are cleared by tickEnd
    if (u.has(EF_FREEZE) || u.has(EF_STUN) || u.has(EF_SLEEP)) {
        int k = u.has(EF_STUN) ? EF_STUN : (u.has(EF_FREEZE) ? EF_FREEZE : EF_SLEEP);
        say(u.name + " is " + (k == EF_STUN ? "stunned" : (k == EF_FREEZE ? "frozen" : "asleep")) + " and loses the turn.");
        emit(EV_TEXT, u.id, u.id, 0, false, k, std::string(EFF_LABEL[k]) + "!");
        if (u.charging >= 0) { u.charging = -1; for (auto it = u.fx.begin(); it != u.fx.end();) if (it->kind == EF_CHARGE) it = u.fx.erase(it); else ++it; say(u.name + "'s charged attack is interrupted!"); emit(EV_TEXT, u.id, u.id, 0, false, 1, "Interrupted!"); }
        return false;
    }
    return true;
}

void Battle::endTurn(Unit& u) {
    if (u.alive) tickEnd(u);
    if (u.extraPending && u.alive && !over) { u.extraPending = false; extraQ.push_back(u.id); }
    checkEnd();
    if (!over && time >= S.timeLimit) { over = true; heroWin = false; timedOut = true; pending = false; }
}

bool Battle::step() {
    if (over || pending) return false;
    int id;
    if (!extraQ.empty()) { id = extraQ.front(); extraQ.erase(extraQ.begin()); if (!units[id].alive) return true; }
    else id = nextActor();
    if (id < 0) { checkEnd(); if (!over) { over = true; heroWin = false; } return false; }
    Unit& u = units[id]; actor = id;
    bool can = beginTurn(u);
    if (over) return false;
    if (!u.alive || !can) { endTurn(u); return !over; }
    bool human = u.side == 0 && !u.summoned && !autoHeroes && !u.has(EF_FEAR) && u.charging < 0;
    if (human) { pending = true; return false; }
    runTurnAI(u); endTurn(u); return !over;
}
void Battle::advance() { int guard = 0; while (guard++ < 400000 && step()) {} if (!over && !pending && time >= S.timeLimit) { over = true; heroWin = false; timedOut = true; } }

void Battle::runToEnd() { bool a = autoHeroes, rec = record; autoHeroes = true; record = false; pending = false; advance(); autoHeroes = a; record = rec; }

bool Battle::canUse(const Unit& u, int idx, std::string* why) const {
    auto no = [&](const char* w) { if (why) *why = w; return false; };
    if (idx < 0 || idx >= (int)u.abil.size() || !u.abil[idx]) return no("No such ability");
    const Ability& a = *u.abil[idx];
    if (u.cdLeft[idx] > 0) { if (why) *why = strf("Cooldown: %d turn%s", u.cdLeft[idx], u.cdLeft[idx] == 1 ? "" : "s"); return false; }
    if (a.cost > 0 && u.energy + 1e-9 < a.cost) { if (why) *why = strf("Needs %d energy", a.cost); return false; }
    if (idx != 0 && u.has(EF_SILENCE)) return no("Silenced");
    if (u.side == 1 && !u.boss) { int need = idx == 0 ? 0 : (a.cost > 0 ? 2 : 1); if (u.tier < need) return no("Too weak to use it"); }
    if (u.side == 0 && S.noCast && idx != 0 && a.cost == 0) return no("Skills sealed this floor");
    if (a.tm == TM_DEAD) { bool any = false; for (auto& x : units) if (!x.alive && x.side == u.side && !x.summoned) any = true; if (!any) return no("No fallen ally"); }
    return true;
}
bool Battle::ready(int unit, int cmd, std::string* why) const {
    const Unit* u = cptr(unit); if (!u || !u->alive || over) return false; if (cmd == CMD_DEFEND) return true; return canUse(*u, cmd, why);
}
std::vector<int> Battle::targetsFor(int unit, int cmd) const {
    std::vector<int> out; const Unit* u = cptr(unit); if (!u || cmd == CMD_DEFEND || cmd < 0 || cmd >= (int)u->abil.size() || !u->abil[cmd]) return out;
    TargetMode tm = u->abil[cmd]->tm;
    if (tm == TM_ENEMY) { std::vector<int> en = enemiesOf(*u); std::vector<int> taunt; for (int i : en) if (units[i].has(EF_TAUNT)) taunt.push_back(i); return taunt.empty() ? en : taunt; }
    if (tm == TM_ALLY) return alliesOf(*u);
    if (tm == TM_DEAD) { for (auto& x : units) if (!x.alive && x.side == u->side && !x.summoned) out.push_back(x.id); }
    return out;
}
bool Battle::choose(int cmd, int target) {
    if (!pending || over || actor < 0) return false; Unit& u = units[actor]; std::string why;
    if (!ready(actor, cmd, &why)) return false;
    if (cmd != CMD_DEFEND) { TargetMode tm = u.abil[cmd]->tm; if (tm == TM_ENEMY || tm == TM_ALLY || tm == TM_DEAD) { std::vector<int> t = targetsFor(actor, cmd); if (std::find(t.begin(), t.end(), target) == t.end()) return false; } }
    pending = false; execute(u, cmd, target); endTurn(u); return true;
}
void Battle::autoAct() { if (!pending || over) return; Unit& u = units[actor]; pending = false; runTurnAI(u); endTurn(u); }
