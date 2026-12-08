#pragma once
#include "../data/defs.h"
struct UnitInit {
    int side = 0, slot = 0, heroIdx = -1; const HeroDef* hd = nullptr; const EnemyDef* ed = nullptr;
    std::string name; int cls = 0, elem = 0, rarity = 0, level = 1; Stats st; double crit = 0.05, cdmg = 1.5; Mods mods; float mech[MK_COUNT];
    const Ability* active = nullptr; const Ability* ult = nullptr; float ultMult = 1; int tier = 3; bool elite = false, boss = false, melee = true;
    UnitInit() { memset(mech, 0, sizeof mech); }
};
struct BattleSetup {
    std::vector<UnitInit> units; int frontHero = 2, frontEnemy = 2; double timeLimit = 90; uint64_t seed = 1;
    bool noHeal = false, enemyHaste = false, enemyShield = false, heroSlow = false, enemyArmor = false, poison = false, noCast = false, glass = false;
};
struct Unit {
    int id = 0, side = 0, slot = 0, heroIdx = -1; bool alive = true, summoned = false, melee = true, elite = false, boss = false; float life = 0; std::string sm;
    const HeroDef* hd = nullptr; const EnemyDef* ed = nullptr; std::string name; int cls = 0, elem = 0, rarity = 0, level = 1, tier = 3, owner = -1;
    double maxHp = 1, hp = 1, atk = 1, def = 1, spd = 100, crit = 0.05, cdmg = 1.5; Mods mods; float mech[MK_COUNT];
    const Ability* active = nullptr; const Ability* ult = nullptr; float ultMult = 1;
    double shield = 0, energy = 0; float atkT = 0.5f, actT = 4.0f, stun = 0, freeze = 0, silence = 0, taunt = 0, markT = 0, markAmp = 0, auraAtk = 0, auraDef = 0, auraSpd = 0;
    struct Dot { int kind; double dps; float t; int src; }; std::vector<Dot> dots;
    struct Buff { int stat; float v; float t; }; std::vector<Buff> buffs;
    int atkCount = 0, focusTarget = -1, focusStacks = 0, bloodStacks = 0, vengStacks = 0, phase = 0, kills = 0, markTarget = -1; bool reviveUsed = false, opened = false;
    float regenT = 0, auraHealT = 3, auraEnT = 10, dotAcc = 0, dotAccT = 0; double dmgDealt = 0, healDone = 0, dmgTaken = 0;
    // presentation state (read by the battle screen)
    float lunge = 0, flash = 0, castT = 0, hitT = 0, deathT = 0; int lungeTarget = -1; bool dashAnim = false, ultAnim = false;
    Unit() { memset(mech, 0, sizeof mech); }
};
enum EvType { EV_HIT, EV_HEAL, EV_SHIELD, EV_CAST, EV_ULT, EV_DEATH, EV_SUMMON, EV_TEXT, EV_PROJ, EV_STATUS, EV_PHASE, EV_BUFF, EV_MISS, EV_ATTACK };
struct Ev { EvType t; int src = -1, dst = -1; float val = 0; bool crit = false; int aux = 0; std::string text; };

class Battle {
public:
    std::vector<Unit> units; std::vector<Ev> events; double time = 0; bool over = false, heroWin = false, timedOut = false, record = true, manualUlt = false;   // manualUlt: hero-side ultimates wait for triggerUlt()
    BattleSetup S; Rng rng;
    void init(const BattleSetup& s);
    void step(float dt);
    void runToEnd(float dt = 1.0f / 20);           // used by skip + headless sims
    bool ultReady(int id) const; bool triggerUlt(int id);
    int aliveCount(int side, bool real = true) const;
    double sideHpFrac(int side) const;
private:
    int frontCount(int side) const { return side == 0 ? S.frontHero : S.frontEnemy; }
    void tick(Unit& u, float dt); void act(Unit& u);
    void basicAttack(Unit& u); void cast(Unit& u, const Ability& a, bool ult);
    void applyFx(Unit& u, const std::vector<Fx>& fx, bool ult, float powMul = 1.f);
    std::vector<int> targets(Unit& u, Tgt t);
    int pickBasicTarget(Unit& u);
    struct DmgOpt { bool basic = false, skill = false, ult = false, canDodge = true, forceCrit = false, noCounter = false; float pen = 0, ex = 0, ls = 0; };
    double dealDamage(Unit& s, Unit& d, double mult, const DmgOpt& o);
    void heal(Unit& s, Unit& t, double amt); void addShield(Unit& t, double a);
    void addBuff(Unit& t, int stat, float v, float d); void addStatus(Unit& s, Unit& t, const Fx& f);
    void kill(Unit& d, int killer); void spawn(Unit& owner, const Fx& f); void applyPhase(Unit& u);
    double effAtk(const Unit& u) const; double effDef(const Unit& u) const; double effSpd(const Unit& u) const; double effCrit(const Unit& u) const; double buffSum(const Unit& u, int stat) const;
    void refreshAuras(); void emit(EvType t, int src, int dst, float val = 0, bool crit = false, int aux = 0, const std::string& txt = std::string());
    bool isAdv(int a, int b) const; Unit* ptr(int id) { return id >= 0 && id < (int)units.size() ? &units[id] : nullptr; }
};
