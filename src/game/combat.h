#pragma once
// Turn-based battle engine (docs/TURNBASED.md).  Files: combat_core (turn manager + turn meter), combat_dmg (damage/heal/shield),
// combat_fx (status-effect manager, targeting, ability resolution), combat_passive, combat_ai.  Deterministic for a given seed.
#include "../data/defs.h"
struct UnitInit {
    int side = 0, slot = 0, heroIdx = -1; const HeroDef* hd = nullptr; const EnemyDef* ed = nullptr; std::string name;
    int cls = 0, elem = 0, rarity = 0, level = 1; Stats st; double crit = 0.05, cdmg = 1.5, acc = 50, res = 40; Mods mods;
    std::vector<const Ability*> abil; const PassiveAb* sig = nullptr; float ultMult = 1; int tier = 3; bool elite = false, boss = false, melee = true;
    std::vector<int> rot; std::vector<Phase> const* phases = nullptr; int weak = -1; bool revive = false;
    PassiveAb art; bool hasArt = false; int artRar = 4;   // equipped artifact (already scaled to its level)
};
struct BattleSetup {
    std::vector<UnitInit> units; int frontHero = 2, frontEnemy = 2; double timeLimit = 40; uint64_t seed = 1;
    float healMul = 1, energyMul = 1; int purgeEvery = 0, wardTurns = 0;   // modifiers: hero healing x, hero energy gain x (0.5 also zeroes starting energy), enemy buff-strip period, enemy debuff immunity
    bool noHeal = false, enemyHaste = false, enemyShield = false, heroSlow = false, enemyArmor = false, poison = false, noCast = false, glass = false;
};
struct Effect { int kind = 0, turns = 0; float v = 0; double dot = 0; int src = -1; bool grace = false; };
constexpr int CMD_DEFEND = 100;
extern double g_dmgK, g_healK;   // global pacing constants (tunable by the balance tool)
struct Unit {
    int id = 0, side = 0, slot = 0, heroIdx = -1; bool alive = true, summoned = false, melee = true, elite = false, boss = false; int life = 0; std::string sm;
    const HeroDef* hd = nullptr; const EnemyDef* ed = nullptr; std::string name; int cls = 0, elem = 0, rarity = 0, level = 1, tier = 3, owner = -1;
    double maxHp = 1, hp = 1, atk = 1, def = 1, spd = 100, crit = 0.05, cdmg = 1.5, acc = 50, res = 40; Mods mods;
    std::vector<const Ability*> abil; const PassiveAb* sig = nullptr; bool sigOn = false; PassiveAb art; bool hasArt = false, artOn = false, artDeathUsed = false; int artRar = 4; float ultMult = 1; std::vector<int> rot; int rotPos = 0; int weak = -1; bool reviveFlag = false;
    double shield = 0, energy = 0, tm = 0; int shieldT = 0; int cdLeft[8] = {0}; std::vector<Effect> fx;
    int charging = -1, phase = 0, turns = 0, kills = 0, extraCool = 0; bool lowUsed = false, deathUsed = false, extraPending = false;
    double dmgDealt = 0, healDone = 0, dmgTaken = 0; int ultsCast = 0;
    const Ability* ult() const { for (auto* a : abil) if (a && a->cost > 0) return a; return nullptr; }
    int ultIdx() const { for (size_t i = 0; i < abil.size(); i++) if (abil[i] && abil[i]->cost > 0) return (int)i; return -1; }
    bool has(int kind) const { for (auto& e : fx) if (e.kind == kind) return true; return false; }
    float strength(int kind) const { float v = 0; for (auto& e : fx) if (e.kind == kind) v = std::max(v, e.v); return v; }
    int turnsOf(int kind) const { int t = 0; for (auto& e : fx) if (e.kind == kind) t = std::max(t, e.turns); return t; }
    int count(int kind) const { int n = 0; for (auto& e : fx) if (e.kind == kind) n++; return n; }
    int debuffs() const { int n = 0; for (auto& e : fx) if (effIsDebuff(e.kind)) n++; return n; }
    int buffs() const { int n = 0; for (auto& e : fx) if (effIsBuff(e.kind)) n++; return n; }
};
enum EvType { EV_TURN, EV_ACT, EV_HIT, EV_HEAL, EV_SHIELD, EV_MISS, EV_EFFECT, EV_RESIST, EV_TM, EV_DEATH, EV_SUMMON, EV_PHASE, EV_TEXT, EV_WARN, EV_REVIVE, EV_CLEAR };
// EV_ACT: src=actor dst=primary target aux=ability index crit=ultimate text=name | EV_HIT: val=damage crit aux=1 for damage-over-time, 2 for reflect/counter
// EV_EFFECT: dst aux=effect kind val=turns | EV_RESIST: dst aux=effect kind | EV_TM: dst val=meter delta
struct Ev { EvType t; int src = -1, dst = -1; float val = 0; bool crit = false; int aux = 0; std::string text; float hp = -1; };   // hp: target HP after the event (presentation keeps bars in sync)
struct OrderEntry { int id; double eta; };

class Battle {
public:
    std::vector<Unit> units; std::vector<Ev> events; std::vector<std::string> log; double time = 0; bool over = false, heroWin = false, timedOut = false, record = true;
    bool autoHeroes = false;               // heroes are driven by the AI (auto-battle); otherwise their turns wait for choose()
    int actor = -1; bool pending = false;  // pending: waiting for the player to pick a command for `actor`
    BattleSetup S; Rng rng; int turnCount = 0;
    void init(const BattleSetup& s);
    void advance();                        // run turns until the player must choose, or the battle ends
    bool step();                           // resolve exactly one unit turn (false when blocked on input or over); the battle screen plays each turn's events in order
    bool needsInput() const { return pending && !over; }
    void autoAct();                        // let the AI play the pending hero turn (auto-battle toggled on mid-turn)
    bool choose(int cmd, int target);      // cmd: ability index or CMD_DEFEND; target: unit id (ignored for self / all-target abilities)
    void runToEnd();                       // both sides AI-driven (simulation / skip)
    bool ready(int unit, int cmd, std::string* why = nullptr) const;
    std::vector<int> targetsFor(int unit, int cmd) const;                // units that may be selected as the target
    std::vector<int> affected(int unit, int cmd, int target) const;      // units the ability will hit (for AoE preview)
    std::vector<OrderEntry> turnOrder(int count) const;                  // meter-only forecast (no randomness)
    int aliveCount(int side, bool real = true) const; double sideHpFrac(int side) const;
    double effAtk(const Unit& u) const; double effDef(const Unit& u) const; double effSpd(const Unit& u) const; double effCrit(const Unit& u) const; double effCdmg(const Unit& u) const; double effAcc(const Unit& u) const; double effRes(const Unit& u) const;
    struct Preview { int id; double dmg = 0, heal = 0; int rel = 0; };
    std::vector<Preview> preview(int unit, int cmd, int target) const;   // per-target damage / healing estimate for the target-select UI
    int elemRel(int a, int d) const;       // +1 advantage, -1 disadvantage, 0 neutral
    double estimateDamage(const Unit& s, const Unit& d, const Fx& f, bool ult) const;   // for UI / AI previews (average, no crit roll)
private:
    int roundDone = 0, passiveDepth = 0; std::vector<int> extraQ;
    // combat_core
    int nextActor(); bool beginTurn(Unit& u); void endTurn(Unit& u); void checkEnd(); void runTurnAI(Unit& u);
    // combat_dmg
    struct Ctx { bool ult = false, basic = false, skill = false, noCounter = false, single = false, forceCrit = false; float powMul = 1; int srcAbility = 0; };
    double dealDamage(Unit& s, Unit& d, const Fx& f, const Ctx& c);
    void dealFixed(Unit& s, Unit& d, double amount, bool crit, int aux);
    void healUnit(Unit& s, Unit& t, double amt); void addShield(Unit& t, double amt, int turns);
    void kill(Unit& d, int killerId); void checkPhase(Unit& u);
    // combat_fx
    void execute(Unit& u, int cmd, int target); void applyFx(Unit& u, const std::vector<Fx>& fx, int target, const Ctx& c);
    std::vector<int> resolve(const Unit& u, Tgt t, int target);
    bool tryApply(Unit& src, Unit& dst, const Fx& f, bool forceLand = false); void addEffect(Unit& dst, int kind, int turns, float v, double dot, int src);
    void tickStart(Unit& u); void tickEnd(Unit& u); void cleanseUnit(Unit& u, int n); void dispelUnit(Unit& u, int n);
    void spawn(Unit& owner, const Fx& f); void reviveUnit(Unit& u, double frac);
    Unit* ptr(int id) { return id >= 0 && id < (int)units.size() ? &units[id] : nullptr; }
    const Unit* cptr(int id) const { return id >= 0 && id < (int)units.size() ? &units[id] : nullptr; }
    void emit(EvType t, int src, int dst, float val = 0, bool crit = false, int aux = 0, const std::string& txt = std::string());
    void say(const std::string& s);
    // combat_passive
    void firePassive(Unit& o, Trig t, Unit* other); void runPassive(Unit& o, const PassiveAb& p, Unit* other, bool artifact = false); bool reqMet(const Unit& u, const PassiveAb& p) const; bool fireDeathPassives(Unit& d); void setupPassives();
    // combat_ai
    struct Choice { int cmd = 0, target = -1; double score = -1e9; };
    Choice aiChoose(Unit& u); double scoreAbility(Unit& u, int idx, int target, int lvl) const;
    bool canUse(const Unit& u, int idx, std::string* why = nullptr) const;
    std::vector<int> enemiesOf(const Unit& u) const; std::vector<int> alliesOf(const Unit& u) const;
    mutable Ability defendAb, minionAb;
};
