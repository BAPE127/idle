#include "defs.h"
#include <fstream>
#include <sstream>
#include <nlohmann/json.hpp>
using nlohmann::json;
Database DB;
const char* MOD_NAMES[M_COUNT] = {"hp_pct","atk_pct","def_pct","spd_pct","crit","cdmg","heal_pow","dmg_red","lifesteal","energy_gain","start_energy","skill_dmg","ult_dmg","pen","dodge","multi","stun_ch","bleed_ch","acc","res"};
const char* EFF_KEYS[EF_COUNT] = {"atk_up","def_up","spd_up","cr_up","cd_up","acc_up","regen","hot","immune","counter","reflect","nodebuff","taunt","guard","poison","burn","bleed","freeze","stun","sleep","fear","silence","atk_down","def_down","spd_down","acc_down","heal_down","nobuff","noheal","vuln","charge"};
const char* EFF_LABEL[EF_COUNT] = {"ATK Up","DEF Up","SPD Up","Crit Rate Up","Crit Dmg Up","ACC Up","Regeneration","Continuous Heal","Damage Immunity","Counterattack","Reflect Damage","Debuff Immunity","Taunt","Guard",
    "Poison","Burn","Bleed","Freeze","Stun","Sleep","Fear","Silence","ATK Down","DEF Down","SPD Down","ACC Down","Heal Reduction","Block Buffs","Block Healing","Vulnerable","Charging"};
int effFromKey(const std::string& s) { for (int i = 0; i < EF_COUNT; i++) if (s == EFF_KEYS[i]) return i; return -1; }
const char* SLOT_NAMES[SL_COUNT] = {"Main Hand","Off Hand","Helmet","Chest","Gloves","Boots","Accessory","Trinket"};
const char* CLS_SHORT[8] = {"WAR","GUA","ASN","RNG","MAG","CLR","SUM","CTL"};
const char* CLS_NAMES[8] = {"Warrior","Guardian","Assassin","Ranger","Mage","Cleric","Summoner","Controller"};
const char* ELEM_NAMES[6] = {"Fire","Water","Nature","Storm","Light","Dark"};
const char* clsName(int c) { return CLS_NAMES[clampv(c, 0, 7)]; }
int modFromName(const std::string& s) { for (int i = 0; i < M_COUNT; i++) if (s == MOD_NAMES[i]) return i; return -1; }

static int clsIdx(const std::string& s) { for (int i = 0; i < 8; i++) if (s == CLS_SHORT[i]) return i; return 0; }
static int elemIdx(const std::string& s) { for (int i = 0; i < 6; i++) { std::string e = ELEM_NAMES[i]; for (auto& ch : e) ch = tolower(ch); if (e == s) return i; } return 0; }
static void col(const json& j, uint8_t* o) { for (int i = 0; i < 3; i++) o[i] = (uint8_t)j[i].get<int>(); }
static Mods mods(const json& j) { Mods m; for (auto it = j.begin(); it != j.end(); ++it) { int k = modFromName(it.key()); if (k >= 0) m[k] = it.value().get<float>(); else LOGF("unknown mod %s", it.key().c_str()); } return m; }
static std::vector<Fx> parseFx(const json& arr) {
    std::vector<Fx> out;
    static const char* tn[] = {"dmg","heal","shield","eff","cleanse","dispel","tm","extra","energy","cd","summon","revive"};
    static const char* tg[] = {"T","Ea","Er","Eo","S","Aa","Ao","Al","Ar"};
    static const char* sc[] = {"atk","hp","def"};
    for (auto& e : arr) {
        Fx f; std::string t = e["t"]; bool ok = false; for (int i = 0; i < F_TYPES; i++) if (t == tn[i]) { f.t = (FxType)i; ok = true; }
        if (!ok) throw std::runtime_error("bad fx type " + t);
        std::string g = e["tg"]; ok = false; for (int i = 0; i < T_COUNT; i++) if (g == tg[i]) { f.tg = (Tgt)i; ok = true; }
        if (!ok) throw std::runtime_error("bad fx target " + g);
        auto gf = [&](const char* k, float def) { return e.contains(k) ? e[k].get<float>() : def; };
        f.m = gf("m", 0); f.mh = gf("mh", 0); f.v = gf("v", 0); f.pen = gf("pen", 0); f.ex = gf("ex", 0); f.ls = gf("ls", 0); f.pr = gf("pr", 1); f.ifd = gf("ifd", 0); f.per = gf("per", 0); f.hp = gf("hp", 0); f.at = gf("at", 0);
        f.n = e.contains("n") ? e["n"].get<int>() : 1; f.d = e.contains("d") ? e["d"].get<int>() : 0; f.cr = e.contains("cr"); f.fixed = e.contains("fixed");
        if (e.contains("sc")) { std::string s = e["sc"]; for (int i = 0; i < 3; i++) if (s == sc[i]) f.sc = i; }
        if (e.contains("e")) { f.e = effFromKey(e["e"].get<std::string>()); if (f.e < 0) throw std::runtime_error("bad effect " + e["e"].get<std::string>()); }
        if (e.contains("sm")) f.sm = e["sm"];
        if (f.t == F_CD) f.m = gf("v", 0);
        out.push_back(f);
    }
    return out;
}
static Ability parseAb(const json& j) {
    Ability a; a.name = j["name"]; a.desc = j["desc"]; a.anim = j["anim"]; a.cd = j["cd"]; a.cd0 = j["cd0"]; a.cost = j.contains("cost") ? j["cost"].get<int>() : 0; a.tele = j.contains("tele");
    std::string t = j["tm"]; static const char* tm[] = {"enemy","ally","self","aoe","allies","dead"}; for (int i = 0; i < 6; i++) if (t == tm[i]) a.tm = (TargetMode)i;
    a.fx = parseFx(j["fx"]); return a;
}
static PassiveAb parsePassive(const json& j) {
    PassiveAb p; p.name = j["name"]; p.desc = j["desc"]; p.pr = j["pr"]; p.fx = parseFx(j["fx"]); std::string t = j["trig"];
    static const char* tn[] = {"start","turn","hit","attack","crit","kill","allydie","lowhp","death","round"}; p.trig = TR_NONE; for (int i = 0; i < 10; i++) if (t == tn[i]) p.trig = (Trig)i;
    if (p.trig == TR_NONE) throw std::runtime_error("bad passive trigger " + t);
    if (j.contains("req")) { std::string k = j["req"]["kind"]; p.reqKind = k == "fac" ? 1 : k == "kingdom" ? 3 : k == "diverse" ? 4 : k == "mono" ? 5 : k == "nocls" ? 6 : 2; p.reqN = j["req"]["n"]; if (j["req"].contains("c")) p.reqC = j["req"]["c"]; if (j["req"].contains("f")) p.reqC = j["req"]["f"]; }
    return p;
}
static Stats stats(const json& j) { Stats s; s.hp = j["hp"]; s.atk = j["atk"]; s.def = j["def"]; s.spd = j["spd"]; return s; }
static json readJ(const std::string& p) { std::ifstream f(p); if (!f) throw std::runtime_error("cannot open " + p); return json::parse(f); }

bool Database::load(const std::string& dir, std::string& err) {
    try {
        json b = readJ(dir + "/balance.json"); const json& B = b["balance"];
        Balance& x = bal; const json& R = B["rarity"];
        for (auto& n : R["names"]) x.rarNames.push_back(n);
        for (auto& c : R["colors"]) x.rarColors.push_back({c[0], c[1], c[2]});
        x.rarStatMult = R["stat_mult"].get<std::vector<double>>(); x.itemMult = R["item_mult"].get<std::vector<double>>();
        x.levelCap = R["level_cap"].get<std::vector<int>>(); x.dupeShards = R["dupe_shards"].get<std::vector<int>>(); x.dismantleOre = R["dismantle_ore"].get<std::vector<int>>();
        const json& A = B["asc"]; x.ascMax = A["max"]; x.ascLabels = A["labels"].get<std::vector<std::string>>(); x.ascShards = A["shards"].get<std::vector<int>>();
        x.ascStones = A["stones"].get<std::vector<int>>(); x.ascEss = A["essence"].get<std::vector<int>>(); x.ascGold = A["gold"].get<std::vector<double>>(); x.capPerRank = A["cap_per_rank"]; x.statPerRank = A["stat_per_rank"];
        const json& W = B["awaken"]; x.awMax = W["max"]; x.awReqAsc = W["req_asc"].get<std::vector<int>>(); x.awCrystals = W["crystals"].get<std::vector<int>>(); x.awShards = W["shards"].get<std::vector<int>>();
        x.awGold = W["gold"].get<std::vector<double>>(); x.awUlt = W["ult_mult"].get<std::vector<double>>(); x.awMech = W["mech_mult"].get<std::vector<double>>(); x.awStat = W["stat"];
        const json& P = B["prestige"]; x.prReqAsc = P["req_asc"]; x.prCapBonus = P["cap_bonus"]; x.prStat = P["stat_per_tier"]; x.prRefund = P["refund"]; x.prMax = P["max_tier"]; x.prBase = P["points_base"];
        x.lvExpA = B["level"]["exp"][0]; x.lvExpB = B["level"]["exp"][1]; x.lvGoldA = B["level"]["gold"][0]; x.lvGoldB = B["level"]["gold"][1]; x.stepStat = B["level"]["step_stat"];
        const json& E = B["enhance"]; x.enhMax = E["max"]; x.enhOreA = E["ore"][0]; x.enhOreB = E["ore"][1]; x.enhGoldA = E["gold"][0]; x.enhGoldB = E["gold"][1]; x.enhPer = E["per_level"];
        const json& I = B["idle"]; x.idleCapH = I["base_cap_h"]; x.idleGold = I["gold_per_min"]; x.idleExp = I["exp_per_min"]; x.idleOre = I["ore_per_hr"]; x.idleStone = I["stone_per_hr"];
        x.idleEss = I["ess_per_hr"]; x.idleSoul = I.value("soul_per_hr", 4.0); x.idleScroll = I["scroll_per_hr"]; x.idleItem = I["item_per_hr"]; x.idleGrowth = I["growth"];
        if (B.contains("stage_knots")) for (auto& k : B["stage_knots"]) x.knots.push_back({k[0].get<double>(), k[1].get<double>()}); x.kingdoms = B.value("kingdoms", 10); x.stageK = B["stage_k"]; x.critDmg = B["crit_dmg"]; x.enPerHit = B["energy"]["per_hit"]; x.enPerHurt = B["energy"]["per_hurt"]; x.battleTime = B["battle_time"]; if (B.contains("boss_hp")) x.bossHp = B["boss_hp"]; if (B.contains("boss_atk")) x.bossAtk = B["boss_atk"]; if (B.contains("boss_def")) x.bossDef = B["boss_def"]; if (B.contains("boss_atk_cap")) x.bossAtkCap = B["boss_atk_cap"];
        const json& EL = b["elements"]; for (auto& n : EL["names"]) x.elements.push_back(n);
        memset(x.elemAdv, 0, sizeof x.elemAdv); for (int i = 0; i < 6; i++) for (auto& t : EL["adv"][x.elements[i]]) x.elemAdv[i][elemIdx(t.get<std::string>())] = true;
        x.advMult = EL["adv_mult"]; x.disMult = EL["dis_mult"];
        for (auto& f : b["factions"]) { FactionDef d; d.id = f["id"]; d.name = f["name"]; d.shortName = f["short"]; d.blurb = f["blurb"]; d.strength = f["strength"]; d.weakness = f["weakness"]; col(f["color"], d.color); col(f["color2"], d.color2); factions.push_back(d); }
        for (size_t i = 0; i < factions.size(); i++) { facIdx[factions[i].id] = (int)i; for (auto& m : b["faction_bonus"][factions[i].id]) factions[i].bonus.push_back(mods(m)); }
        for (auto& s : b["synergies"]) { Synergy y; y.id = s["id"]; y.name = s["name"]; y.desc = s["desc"]; for (auto& n : s["need"]) y.need.push_back(clsIdx(n)); y.mods = mods(s["mods"]); synergies.push_back(y); }
        for (auto& f : b["formations"]) { FormationDef d; d.id = f["id"]; d.name = f["name"]; d.desc = f["desc"]; d.front = f["front"]; d.mods = mods(f["mods"]); formations.push_back(d); }
        for (auto& p : b["perks"]) { PerkDef d; d.id = p["id"]; d.name = p["name"]; d.desc = p["desc"]; d.max = p["max"]; d.cost = p["cost"].get<std::vector<int>>(); perks.push_back(d); }
        for (auto& p : readJ(dir + "/pools.json")) { PoolDef d; d.id = p["id"]; d.kind = p["kind"]; d.name = p["name"]; d.desc = p["desc"]; d.cur = p["cur"]; d.mode = p["mode"]; d.cost1 = p["cost1"]; d.cost10 = p["cost10"]; d.tenMin = p["ten_min"];
            for (int i = 0; i < 7; i++) d.odds[i] = p["odds"][i];
            for (auto& q : p["pity"]) { PoolPity pp; pp.n = q["n"]; if (q.contains("r")) pp.r = q["r"]; if (q.contains("feat")) pp.feat = true; d.pity.push_back(pp); } pools.push_back(d); }
        { json lg = readJ(dir + "/legacy_heroes.json"); for (auto it = lg.begin(); it != lg.end(); ++it) legacyHero[it.key()] = it.value().get<std::string>(); }
        for (auto& r : readJ(dir + "/regions.json")) { RegionDef d; d.id = r["id"]; d.name = r["name"]; d.lore = r["lore"]; d.faction = r["faction"]; d.boss = r["boss"]; d.kingdom = r["kingdom"]; d.gem = r["gem"]; d.gemLore = r["gem_lore"]; d.gemMods = mods(r["gem_bonus"]); col(r["sky"], d.sky); col(r["ground"], d.ground); col(r["accent"], d.accent); regions.push_back(d); }
        for (auto& a : readJ(dir + "/artifacts.json")) {
            ArtifactDef d; d.id = a["id"]; d.name = a["name"]; d.flavor = a["flavor"]; d.desc = a["desc"]; d.rarity = a["rarity"]; d.src = a["src"]; d.srcN = a["src_n"]; d.mods = mods(a["mods"]);
            if (a.contains("passive")) { d.pas = parsePassive(a["passive"]); d.hasPas = true; } artIdx[d.id] = (int)artifacts.size(); artifacts.push_back(d);
        }
        for (auto& h : readJ(dir + "/heroes.json")) {
            HeroDef d; d.id = h["id"]; d.name = h["name"]; d.title = h["title"]; d.faction = h["faction"]; d.cls = h["cls"]; d.element = h["element"]; d.weapon = h["weapon"]; d.roleTag = h.value("role_tag", std::string());
            d.lore = h["lore"]; d.story = h["story"]; d.c = clsIdx(h["c"]); d.fac = facIdx[d.faction]; d.elem = elemIdx(d.element); d.rarity = h["rarity"]; d.base = stats(h["base"]); d.growth = stats(h["growth"]);
            d.crit = h["crit"]; d.shardScale = h["shard_scale"]; d.pullW = h.value("pull_w", 1.0f); d.melee = h["melee"]; d.weapons = h["weapons"].get<std::vector<std::string>>();
            for (auto& p : h["passives"]) { Passive q; q.name = p["name"]; q.desc = p["desc"]; q.unlock = p["unlock"]; q.mods = mods(p["mods"]); d.passives.push_back(q); }
            if (h["abilities"].size() != 4) throw std::runtime_error("hero " + d.id + " needs 4 abilities");
            for (int i = 0; i < 4; i++) d.abil[i] = parseAb(h["abilities"][i]);
            d.sig = parsePassive(h["passive_ab"]); d.acc = h["acc"]; d.res = h["res"];
            const json& L = h["look"]; Look& l = d.look; l.body = L["body"]; l.head = L["head"]; l.ext = L["ext"]; l.wpn = L["wpn"]; l.size = L["size"]; l.hs = L["hs"]; l.aura = L["aura"]; l.cape = L["cape"];
            col(L["skin"], l.skin); col(L["hair"], l.hair); col(L["c1"], l.c1); col(L["c2"], l.c2); col(L["c3"], l.c3);
            d.idx = (int)heroes.size(); heroIdx[d.id] = d.idx; heroes.push_back(d);
        }
        auto loadEnemies = [&](const json& arr, bool boss, bool isLedger) {
            for (auto& e : arr) {
                EnemyDef d; d.id = e["id"]; d.name = e["name"]; d.role = e["role"]; d.c = clsIdx(e["c"]); d.element = e["element"]; d.elem = elemIdx(d.element); d.region = e["region"];
                d.shape = e["shape"]; col(e["color"], d.color); d.base = stats(e["base"]); d.crit = e["crit"]; d.melee = e["melee"]; d.boss = boss; d.ledger = isLedger;
                d.acc = e["acc"]; d.res = e["res"]; for (auto& a : e["abilities"]) d.abil.push_back(parseAb(a));
                if (boss) { d.hunt = e["hunt"]; d.blurb = e["blurb"]; d.revive = e["revive"].get<int>() != 0; d.sig = parsePassive(e["passive_ab"]); d.weak = effFromKey(e["weak"].get<std::string>()); d.rot = e["rot"].get<std::vector<int>>();
                    for (auto& p : e["phases"]) { Phase ph; ph.hp = p["hp"]; ph.say = p["say"]; ph.fx = parseFx(p["fx"]); d.phases.push_back(ph); } }
                d.idx = (int)enemies.size(); enemyIdx[d.id] = d.idx; enemies.push_back(d);
            }
        };
        loadEnemies(readJ(dir + "/enemies.json"), false, false); loadEnemies(readJ(dir + "/bosses.json"), true, false);
        { json L = readJ(dir + "/ledger.json"); loadEnemies(L["enemies"], false, true); loadEnemies(L["bosses"], true, true);
          for (auto& s : L["stages"]) { StageDef d; d.id = s["id"]; d.name = s["name"]; d.type = s["type"]; d.s = (int)std::lround(s["s"].get<double>()); d.region = 6; d.n = s["n"]; d.tier = s["tier"]; d.chapter = 0; d.kind = 0;
              for (auto& e : s["ent"]) d.ent.push_back({enemyIdx.at(e[0].get<std::string>()), e[1].get<int>(), e[2].get<float>()});
              d.mod = s.value("mod", std::string()); d.gold = s["gold"]; d.exp = s["exp"]; d.firstGems = s["first_gems"]; ledgerStages.push_back(d); ledgerSeals.push_back(s["seals"].get<int>()); }
          ledgerArtLevels = L["art_levels"].get<std::vector<int>>(); }
        for (auto& r : regions) r.bossIdx = enemyIdx[r.boss];
        for (auto& e : enemies) if (e.hunt) hunts.push_back(e.idx);
        for (auto& i : readJ(dir + "/items.json")) {
            ItemDef d; d.id = i["id"]; d.name = i["name"]; d.type = i["type"]; d.desc = i["desc"]; d.r = i["r"]; d.stats = mods(i["stats"]); d.fx = mods(i["fx"]);
            std::string s = i["slot"]; const char* sl[] = {"main","off","helm","chest","gloves","boots","acc","art"}; for (int k = 0; k < 8; k++) if (s == sl[k]) d.slot = k;
            if (!i["fac"].is_null()) { d.fac = i["fac"]; d.facIdx = facIdx[d.fac]; }
            if (!i["hero"].is_null()) { d.hero = i["hero"]; d.heroIdx = heroIdx[d.hero]; }
            d.idx = (int)items.size(); itemIdx[d.id] = d.idx; items.push_back(d);
        }
        for (auto& s : readJ(dir + "/stages.json")) {
            StageDef d; d.id = s["id"]; d.name = s["name"]; d.type = s["type"]; d.s = s["s"]; d.region = s["region"]; d.n = s["n"]; d.tier = s["tier"]; d.chapter = s["chapter"]; d.kind = s["kind"];
            for (auto& e : s["ent"]) d.ent.push_back({enemyIdx.at(e[0].get<std::string>()), e[1].get<int>(), e[2].get<float>()});
            d.mod = s.value("mod", std::string()); d.gold = s["reward"]["gold"]; d.exp = s["reward"]["exp"]; d.firstGems = s["reward"]["first_gems"]; stages.push_back(d);
        }
        for (auto& c : readJ(dir + "/chapters.json")) { ChapterDef d; d.id = c["id"]; d.name = c["name"]; d.shortName = c["short"]; d.lore = c["lore"]; d.boss = c["boss"]; d.act = c["act"]; d.kind = c["kind"]; d.region = c["region"]; d.gem = c["gem"]; chapters.push_back(d); }
        json m = readJ(dir + "/modes.json");
        for (auto& t : m["tower_mods"]) towerMods.push_back({t["id"], t["name"], t["desc"]});
        for (auto& t : m["stage_mods"]) stageMods.push_back({t["id"], t["name"], t["desc"]}); huntMods = m["hunt_mods"].get<std::vector<std::string>>();
        for (auto& t : m["trials"]) { TrialDef d; d.id = t["id"]; d.faction = t["faction"]; d.facIdx = facIdx[d.faction]; d.lv = t["lv"]; d.name = t["name"]; d.need = t["need"]; for (auto it = t["rewards"].begin(); it != t["rewards"].end(); ++it) d.rewards[it.key()] = it.value(); trials.push_back(d); }
        for (auto& t : m["dungeons"]) { DungeonDef d; d.id = t["id"]; d.name = t["name"]; d.desc = t["desc"]; d.levels = t["levels"]; d.reward = t["reward"]; dungeons.push_back(d); }
        for (auto& t : m["daily_tasks"]) { DailyTask d; d.id = t["id"]; d.desc = t["desc"]; d.stat = t["stat"]; d.n = t["n"]; for (auto it = t["reward"].begin(); it != t["reward"].end(); ++it) d.reward[it.key()] = it.value(); dailyTasks.push_back(d); }
        for (auto& t : m["login_rewards"]) { std::map<std::string, int> r; for (auto it = t.begin(); it != t.end(); ++it) r[it.key()] = it.value(); loginRewards.push_back(r); }
        for (auto& t : m["achievements"]) { AchDef d; d.id = t["id"]; d.name = t["name"]; d.desc = t["desc"]; d.stat = t["stat"]; d.n = t["n"]; for (auto it = t["reward"].begin(); it != t["reward"].end(); ++it) d.reward[it.key()] = it.value(); achs.push_back(d); }
    } catch (std::exception& e) { err = e.what(); return false; }
    return true;
}
