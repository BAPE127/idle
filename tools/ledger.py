"""The Ledger Pantheon: eleven accounting gods, their artifacts, signature weapons, enemies and the 24-level Ledger Realm.
Hand-authored (not template-composed) kits.  Built from gen_content.py via build(ctx); everything here lands in data/ as extra rows
(heroes appended after the original 120, a 12th faction, ledger.json for the realm's enemies and stages)."""
import kits
from kits import dmg, eff, heal, shield, cleanse, dispel, tm, extra, energy, cdr, revive, tdmg

FAC = dict(id="ledger", name="The Ledger Pantheon", short="Ledger", color=[110, 215, 150], color2=[245, 215, 110],
    blurb="Gods of account and consequence who keep the books of creation. Nothing is ever lost, only entered on the wrong side of the page.",
    strength="Precise; bonuses reward energy, skill damage and critical hits.", weakness="Summoned only by Ledger Seals, and slow to gather.",
    places=["the Vault of Eternal Ledgers", "the Counting-House of Dawn", "the Hall of Reconciliation", "the Red-Ink Spire", "the Court of Final Audit",
            "the Archive of Closed Books", "the Treasury Beneath the Moon", "the Marble Exchange"], adj="Audited")
FAC_BONUS = [dict(start_energy=10, crit=.04), dict(start_energy=20, crit=.07, skill_dmg=.10), dict(start_energy=30, crit=.10, skill_dmg=.18, cdmg=.20)]

# id-name | title | class | element | rarity | weapon | weapon item name | pull weight | art phrase
HEROES = [
 ("Jaevus Vegaron", "Thunder Lord of the Final Audit", "MAG", "storm", 6, "wand", "The Red-Ink Thunderbolt", 1.0,
  "stern thundergod in a charcoal three-piece suit and a white beard, crackling lightning crown, holding a glowing red fountain pen shaped like a lightning bolt, ledger pages swirling around him"),
 ("Kaelia Noevra", "Queen of the Open Books", "CLR", "nature", 6, "staff", "The Scepter of Open Ledgers", 1.0,
  "radiant laughing goddess queen in a flowing emerald and gold gown with peacock feather crown, holding a golden scepter topped with an open glowing ledger, coins like confetti around her"),
 ("Karolus Benjamarr Oberweisar", "The Tax Eternal", "MAG", "dark", 6, "staff", "The Codex of Inevitable Dues", 0.25,
  "inhuman cosmic deity of taxation, a towering robed figure with no face, a void of swirling violet nebula and stars where the head should be, many glowing golden eyes, a huge halo of floating ledger pages and golden runes, multiple ethereal arms, a giant floating glowing codex"),
 ("Hunterion Throckmorrow", "Keeper of the Red Tape", "GUA", "nature", 2, "hammer", "The Rubber Stamp of Approval", 1.0,
  "goofy portly bureaucrat knight in rumpled green armor with a tie, tangled red tape wrapped around his arms, carrying an oversized comical rubber stamp like a hammer"),
 ("Marcus Allenar", "Prodigy of Sums", "CLR", "light", 3, "relic", "The Abacus of Infinite Sums", 1.0,
  "eager young apprentice scholar in a bright white and gold vest with glowing floating numbers around him, holding a glowing golden abacus, nervous smile"),
 ("Nykara Shoemarque", "The Forensic Detective of Dusk", "RNG", "light", 4, "wand", "The Magnifier of Reconciliation", 1.0,
  "energetic female detective in a tweed deerstalker hat and cape, holding a huge glowing magnifying glass and a pipe, receipts and ledger pages floating around her, confident grin"),
 ("Stephaneth Rosskarn", "Professor of Failing Marks", "CTL", "dark", 5, "spear", "The Red Pen of Failing Marks", 1.0,
  "sinister female professor in black academic robes and a mortarboard, glowing red eyes, holding a giant blood-red pen like a spear, floating red-marked exam papers, cold smile"),
 ("Maren Kellowyn", "The Cost-Sage", "CTL", "water", 4, "staff", "The Cane of Marginal Cost", 1.0,
  "wise elderly female sage in blue and silver robes with round spectacles and white hair in a bun, leaning on a glowing cane topped with a brass scale, calm kind eyes"),
 ("Brandor Aterran", "Warden of the Balanced Books", "GUA", "water", 3, "shield", "The Trial Balance Aegis", 1.0,
  "dependable armored guardian in blue and silver plate with a ledger-page cape, holding a huge two-sided tower shield with a scale emblem, steady stance"),
 ("Janeth Jonaris", "The Dry Auditor", "ASN", "light", 5, "dagger", "The Letter Opener of Findings", 1.0,
  "calm deadpan female auditor in a crisp gray suit with a clipboard cape and glasses, holding a long glowing letter-opener dagger, one eyebrow raised, ledger pages as a cloak"),
 ("Drevan Thornleigh", "Counsel of the Sterile Oath", "CLR", "water", 5, "wand", "The Wand of Sterile Clauses", 1.0,
  "fastidious lawyer in a spotless white and silver three-piece suit with white gloves and a glowing face mask, holding a gleaming sanitizing wand, contract scrolls floating, immaculate"),
]

LORE = {
 "jaevus_vegaron": ("Where Jaevus Vegaron walks, every receipt in the room straightens itself. He has never once forgiven a discrepancy, and he has never once had to.",
   "Jaevus Vegaron sits on the Throne of Thunder above the Red-Ink Spire, where fraud is not punished so much as discovered, the way lightning discovers the tallest tree."),
 "kaelia_noevra": ("Kaelia Noevra keeps the Open Books, which are never closed on time and always, somehow, balance. Her feasts are legendary and fully reconciled.",
   "Queen Kaelia treats a budget like a banquet: the more generously it is spent, the more it seems to grow. Her laughter is the only sound the Vault of Ledgers has ever echoed back."),
 "karolus_benjamarr_oberweisar": ("Karolus Benjamarr Oberweisar was old when the first coin was struck. Death, as he is fond of noting, is due immediately; taxes are due eventually.",
   "Oberweisar reads the cosmos as a return that has been waiting for him to file it. No god has ever challenged his deductions. Those who tried found their exemptions denied."),
 "hunterion_throckmorrow": ("Hunterion Throckmorrow guards the Red Tape, and the Red Tape guards him back. He is not strong, but he is thorough, and he is extremely hard to get past.",
   "Every forgotten form in creation has passed over his desk at least once. He is much beloved and slightly lost, and he stamps everything, approved or not."),
 "marcus_allenar": ("Marcus Allenar can add a column of a thousand figures faster than the gods can blink. He double-checks it anyway, twice, and then once more.",
   "The youngest of the Ledger Pantheon, Marcus carries the one. He always carries the one, and the others have learned that this matters more than it sounds."),
 "nykara_shoemarque": ("Nykara Shoemarque follows a trail of rounded numbers like a bloodhound follows a coat. She has never once said 'coincidence' and meant it.",
   "She solves frauds the way other heroes fight: quickly, loudly, and with a stunning sense of timing. Her favorite sound is a receipt that does not match."),
 "stephaneth_rosskarn": ("Professor Stephaneth Rosskarn grades on a curve that bends only downward. Her exams are fair, her marks are final, and her red pen has never run dry.",
   "She lectures from the Lecture Hall of Reckoning, where the only seats are in the front row. Pupils who fail do not drop out. They are simply never seen again."),
 "maren_kellowyn": ("Maren Kellowyn has costed every war the gods ever fought and found all of them to be a poor use of resources. She is almost always right, and kind about it.",
   "She teaches that every decision has a price and every price has a reason, and that the cheapest option is usually a nap. She taps her cane twice when she is about to be correct."),
 "brandor_aterran": ("Brandor Aterran is the steadiest god in the Pantheon. Not the strongest, not the fastest, but his books have never once been late, and his shield has never once dropped.",
   "He stands at the Marble Exchange each dawn and each dusk and makes sure the day's figures close. Nothing slips by him. Nothing is allowed to try."),
 "janeth_jonaris": ("Janeth Jonaris has found fraud in the hearts of kings and in the margins of lullabies. She delivers her findings in the same flat tone every time.",
   "Her audits are quiet, exact and absolutely final. She does not raise her voice. She does not need to. The silence after the word 'noted' is usually enough."),
 "drevan_thornleigh": ("Drevan Thornleigh has not touched a doorknob since the Third Age. His contracts are airtight, his gloves are spotless, and his indemnity clauses have saved the Pantheon countless times.",
   "He will defend any god in court and then disinfect the courtroom. Nothing unclean has ever survived his clauses, and nothing sticky has ever survived his cleansing."),
}

# ---------------------------------------------------------------- hand-authored kits  (p = ability potency for the hero's rarity)
def ab(name, cd, tmode, anim, fx, cost=None):
    a = dict(name=name, cd=cd, cd0=max(0, cd - 2) if cd else 0, tm=tmode, anim=anim, fx=fx)
    if cost: a["cost"] = cost
    return a

def kit(h, p):
    """returns (abilities[4], passive_ab) for hero id"""
    k = h
    if k == "jaevus_vegaron": return ([
        ab("Citation Bolt", 0, "enemy", "bolt", [dmg(1.25 * p), eff("vuln", 2, "T", 0.35, v=0.10)]),
        ab("Forensic Thunderclap", 4, "aoe", "burst", [dmg(0.95 * p, "Ea", per=0.10), eff("stun", 1, "Ea", 0.40)]),
        ab("Seize Unreported Assets", 5, "enemy", "bolt", [dmg(1.7 * p, "T", ifd=0.5), dispel("T", 99), eff("def_down", 2, "T", 0.8, v=0.25)]),
        ab("Jaevus's Final Audit", 0, "aoe", "burst", [dmg(3.4 * p, "Ea", pen=0.25), eff("def_down", 3, "Ea", 1.0, v=0.30), eff("silence", 1, "Ea", 0.6)], 100)],
      dict(name="Zero Tolerance", trig="start", pr=1.0, fx=[eff("atk_up", 3, "Aa", 1.0, v=0.15), energy(20, "S")]))
    if k == "kaelia_noevra": return ([
        ab("Playful Tally", 0, "enemy", "bolt", [dmg(0.95 * p), heal("Al", m=0.32 * p)]),
        ab("Open Bar Budget", 4, "allies", "heal", [heal("Aa", mh=0.10), eff("hot", 3, "Aa", 1.0, m=round(0.22 * p, 2))]),
        ab("Write-Off Waltz", 5, "allies", "buff", [cleanse("Aa", 99), eff("spd_up", 2, "Aa", 1.0, v=0.18), tm(0.15, "Ao")]),
        ab("Kaelia's Grand Gala", 0, "allies", "heal", [heal("Aa", mh=0.30), shield("Aa", 0.14, 3), eff("atk_up", 3, "Aa", 1.0, v=0.28), energy(20, "Ao")], 100)],
      dict(name="Good Vibes", trig="turn", pr=1.0, fx=[heal("Al", mh=0.05)]))
    if k == "karolus_benjamarr_oberweisar": return ([
        ab("Levy", 0, "enemy", "dark", [dmg(1.35 * p, "T", ls=0.25)]),
        ab("Deduction of Souls", 3, "enemy", "dark", [dmg(1.8 * p, "T", pen=0.4), dispel("T", 2)]),
        ab("Exemption Aegis", 5, "allies", "buff", [shield("Aa", 0.20, 3), eff("nodebuff", 2, "Aa", 1.0), eff("immune", 1, "S", 1.0)]),
        ab("Karolus's Eternal Return", 0, "aoe", "dark", [dmg(3.7 * p, "Ea"), tdmg("Ea", 0.12), heal("Aa", mh=0.18), extra("S")], 100)],
      dict(name="Death and Taxes", trig="death", pr=1.0, fx=[revive(0.5, "S"), eff("immune", 1, "S", 1.0)]))
    if k == "hunterion_throckmorrow": return ([
        ab("Stamp of Approval", 0, "enemy", "heavy", [dmg(0.85 * p, "T")]),
        ab("Red Tape", 4, "aoe", "buff", [eff("spd_down", 2, "Ea", 0.75, v=0.20), tm(-0.10, "Ea")]),
        ab("Pending Approval", 5, "self", "buff", [shield("S", 0.25, 3), eff("taunt", 2, "S", 1.0)]),
        ab("Form 27-B Stroke 6", 0, "aoe", "heavy", [dmg(1.9 * p, "Ea"), eff("stun", 1, "Ea", 0.35), heal("Al", m=0.5 * p)], 100)],
      dict(name="Bureaucratic Delay", trig="hit", pr=0.25, fx=[tm(-0.15, "T")]))
    if k == "marcus_allenar": return ([
        ab("Quick Math", 0, "enemy", "bolt", [dmg(0.95 * p)]),
        ab("Carry the One", 4, "allies", "buff", [tm(0.35, "Ao"), eff("spd_up", 2, "Ao", 1.0, v=0.10)]),
        ab("Compound Interest", 4, "allies", "heal", [eff("hot", 4, "Aa", 1.0, m=round(0.20 * p, 2)), heal("Al", m=0.45 * p)]),
        ab("Sum of All Parts", 0, "allies", "heal", [heal("Aa", mh=0.22), eff("atk_up", 3, "Aa", 1.0, v=0.22), energy(25, "Aa")], 100)],
      dict(name="Double-Checked", trig="round", pr=1.0, fx=[heal("Al", mh=0.03), cleanse("Al", 1)]))
    if k == "nykara_shoemarque": return ([
        ab("Quick Deduction", 0, "enemy", "shoot", [dmg(1.1 * p), tm(0.05, "S")]),
        ab("Elementary!", 3, "enemy", "shoot", [dmg(1.9 * p, "T", cr=1)]),
        ab("Follow the Money", 4, "aoe", "shoot", [dmg(0.85 * p, "Er", n=4), eff("spd_up", 2, "S", 1.0, v=0.20)]),
        ab("The Game Is Afoot", 0, "enemy", "shoot", [dmg(3.3 * p, "T", cr=1, ex=0.5), eff("cr_up", 3, "S", 1.0, v=0.30), extra("S")], 100)],
      dict(name="Boundless Energy", trig="crit", pr=1.0, fx=[tm(0.15, "S"), energy(10, "S")]))
    if k == "stephaneth_rosskarn": return ([
        ab("Red Pen Slash", 0, "enemy", "stab", [dmg(1.1 * p), eff("def_down", 2, "T", 0.4, v=0.20)]),
        ab("Pop Quiz", 4, "aoe", "dark", [dmg(0.9 * p, "Ea"), eff("silence", 1, "Ea", 0.5)]),
        ab("Failing Grade", 5, "enemy", "dark", [dmg(1.4 * p, "T"), eff("def_down", 3, "T", 1.0, v=0.35), eff("atk_down", 3, "T", 1.0, v=0.30)]),
        ab("Final Examination", 0, "aoe", "dark", [dmg(3.0 * p, "Ea"), eff("stun", 1, "Ea", 0.5), eff("fear", 1, "Ea", 0.4), tm(-0.30, "Ea")], 100)],
      dict(name="Grading on a Curve", trig="attack", pr=0.3, fx=[eff("vuln", 2, "T", 1.0, v=0.15)]))
    if k == "maren_kellowyn": return ([
        ab("Marginal Cost", 0, "enemy", "bolt", [dmg(0.9 * p), heal("Al", m=0.25 * p)]),
        ab("Cost Allocation", 4, "allies", "buff", [cdr(-1, "Aa"), energy(15, "Aa")]),
        ab("Break-Even Point", 5, "allies", "buff", [shield("Aa", 0.15, 3), cleanse("Aa", 1)]),
        ab("Standard Costing", 0, "allies", "heal", [heal("Aa", mh=0.18), eff("def_up", 3, "Aa", 1.0, v=0.25), cdr(-2, "Aa"), energy(30, "Ao")], 100)],
      dict(name="Wisdom of Years", trig="start", pr=1.0, fx=[tm(0.25, "Ao")]))
    if k == "brandor_aterran": return ([
        ab("Balanced Strike", 0, "enemy", "heavy", [dmg(1.0 * p)]),
        ab("Trial Balance", 4, "allies", "buff", [shield("Aa", 0.12, 3), eff("def_up", 2, "Aa", 1.0, v=0.15)]),
        ab("Reconcile", 4, "allies", "heal", [heal("Al", m=0.9 * p), cleanse("Al", 1)]),
        ab("Closing Entries", 0, "aoe", "heavy", [dmg(2.2 * p, "Ea"), eff("taunt", 2, "S", 1.0), eff("def_up", 3, "S", 1.0, v=0.40), shield("Aa", 0.14, 3)], 100)],
      dict(name="Steady Books", trig="hit", pr=0.30, fx=[shield("S", 0.08, 2)]))
    if k == "janeth_jonaris": return ([
        ab("Marked Finding", 0, "enemy", "stab", [dmg(1.2 * p, "T", ifd=0.3)]),
        ab("Material Weakness", 3, "enemy", "stab", [dmg(1.8 * p, "T", pen=0.35), eff("def_down", 2, "T", 0.8, v=0.25)]),
        ab("Sample Testing", 4, "aoe", "stab", [dmg(0.95 * p, "Er", n=3, per=0.12)]),
        ab("Qualified Opinion", 0, "enemy", "stab", [dmg(4.4 * p, "T", ex=0.6), dispel("T", 99), tm(0.30, "S")], 100)],
      dict(name="Dry Wit", trig="kill", pr=1.0, fx=[heal("S", mh=0.12), tm(0.20, "S")]))
    if k == "drevan_thornleigh": return ([
        ab("Sterile Objection", 0, "enemy", "bolt", [dmg(0.9 * p), cleanse("S", 1)]),
        ab("Hand Sanitizer Clause", 3, "allies", "heal", [cleanse("Aa", 99), heal("Aa", mh=0.08)]),
        ab("Indemnity Agreement", 5, "allies", "buff", [shield("Aa", 0.15, 3), eff("nodebuff", 2, "Aa", 1.0), eff("immune", 1, "Al", 1.0)]),
        ab("Drevan's Quarantine Decree", 0, "allies", "holy", [cleanse("Aa", 99), heal("Aa", mh=0.28), eff("nodebuff", 3, "Aa", 1.0), eff("immune", 1, "Aa", 1.0), dispel("Ea", 99), eff("nobuff", 2, "Ea", 0.8)], 100)],
      dict(name="Obsessive Hygiene", trig="round", pr=1.0, fx=[cleanse("Al", 1), heal("Al", mh=0.03)]))
    raise KeyError(k)

# ---------------------------------------------------------------- artifacts: earned from the Ledger Realm (levels 2,4,...,22) and its three guardians
ARTS = [  # id, name, artifact rarity, flavor, mods, trig, pr, fx, req
 ("art_ledger_calc", "Calculator of Reckoning", 3, "It is never wrong. It is occasionally smug.", dict(atk_pct=0.04), "start", 1.0, [energy(15, "S")], None),
 ("art_ledger_visor", "Green Eyeshade", 3, "Worn by every accountant who ever found something.", dict(crit=0.04), "start", 1.0, [eff("cr_up", 3, "S", 1.0, v=0.15)], None),
 ("art_ledger_mercy", "Ledger of Small Mercies", 3, "Every write-off is a kindness, if you squint.", dict(heal_pow=0.06), "round", 1.0, [heal("Al", mh=0.03)], None),
 ("art_ledger_stamp", "Rubber Stamp of Authority", 4, "Approved, whether or not it should be.", dict(def_pct=0.05), "hit", 0.25, [tm(-0.15, "T")], None),
 ("art_ledger_abacus", "Abacus of Many Hands", 4, "The beads move on their own when nobody is counting.", dict(hp_pct=0.05), "start", 1.0, [shield("S", 0.20, 3)], None),
 ("art_ledger_pen", "Fountain Pen of Contracts", 4, "Whatever it signs, holds.", dict(acc=12), "attack", 0.3, [eff("vuln", 2, "T", 1.0, v=0.15)], None),
 ("art_ledger_lens", "Magnifier of Discrepancies", 5, "It finds the one number that does not belong.", dict(crit=0.05), "crit", 1.0, [eff("atk_up", 2, "S", 1.0, v=0.15), energy(10, "S")], None),
 ("art_ledger_key", "Vault Key of Accrual", 5, "It opens things before you have finished asking.", dict(spd_pct=0.05), "start", 1.0, [tm(0.20, "Aa")], dict(kind="kingdom", f=11, n=2)),
 ("art_ledger_seal", "The Golden Audit Seal", 5, "A mark that cannot be forged, because it was forged first.", dict(res=14), "death", 1.0, [revive(0.30, "S")], None),
 ("art_ledger_weight", "Paperweight of Eternity", 5, "Nothing on this desk has ever blown away.", dict(def_pct=0.06, hp_pct=0.05), "start", 1.0, [eff("def_up", 3, "Aa", 1.0, v=0.12), eff("immune", 1, "S", 1.0)], None),
 ("art_ledger_penfinal", "Pen of the Final Balance", 6, "When it writes the last line, everything else is already correct.", dict(atk_pct=0.06, hp_pct=0.06, crit=0.04), "round", 1.0, [energy(6, "Aa")], dict(kind="kingdom", f=11, n=3)),
]

# ---------------------------------------------------------------- enemies  id|name|role|element|art
ENEMIES = """rogue_spreadsheet|Rogue Spreadsheet|MAG|light|a glowing holographic spreadsheet table floating in the air, a grid of cells with numbers and red error cells, a flat panel object, no character, no body
shell_company|Shell Company|GUA|dark|hulking golem built from stacked empty filing boxes and padlocks with glowing yellow eyes
bad_debt_collector|Bad Debt Collector|WAR|dark|grim debt collector in a long dark coat and cracked top hat carrying a huge ledger book like a club
embezzler_imp|Embezzler Imp|ASN|dark|a small monstrous imp creature with pointed ears, horns and a tail, green eyeshade, stuffing glowing gold coins into a sack, not human, not a child
audit_wraith|Audit Wraith|CTL|light|pale ghost in a green visor holding a glowing checklist clipboard, translucent robes
ponzi_serpent|Ponzi Serpent|SUM|nature|a giant coiled snake made of folded green banknotes, golden coin eyes, pyramid-shaped head, a serpent with no arms and no legs, no person, no human
tax_collector_golem|Tax Collector Golem|GUA|fire|bronze golem with a coin slot for a mouth and tax form scrolls hanging from its arms
red_ink_elemental|Red Ink Elemental|MAG|fire|a living blob of dripping crimson ink with glowing eyes, ink tendrils holding flaming quill pens, a liquid monster, no skin, no human
paper_jam_poltergeist|Paper Jam Poltergeist|CTL|storm|a spiral tornado vortex of flying paper documents and crumpled sheets, office papers swirling, with two angry glowing eyes in the middle, no character, no body
calculator_construct|Calculator Construct|RNG|storm|clockwork robot with a calculator for a face shooting glowing numbers
liquidity_sprite|Liquidity Sprite|CLR|water|a tiny cheerful floating water spirit wearing a blue hooded robe, made of flowing blue water and gold coins, wisp-like with no legs, fully clothed, chibi"""
BOSSES = """boss_shellbaron|Baron Offshore, the Shell Company|dark|GUA|The baron who owns nothing and is owed everything. Every box he opens holds another box.|adds|towering baron in a black and gold tailcoat and top hat with a ring of floating empty filing cabinets, a padlock for a heart
boss_madameponzi|Madame Ponzi, Serpent of Returns|nature|SUM|She promises forty percent. She has promised forty percent to everyone, and so far everyone is still waiting.|regen|elegant giant serpent queen coiled around a pyramid of banknotes with a golden crown and coin scales
boss_auditorgeneral|The Auditor-General of the Final Balance|light|MAG|The one who reads the last page. He has never been wrong, and he intends to keep it that way.|judge|towering faceless judge in black and white robes with a halo of floating ledger pages, holding a glowing scale and a giant red stamp"""

BOSS_REGION = 6   # Cogspire palette (brass and gears) for the Ledger Realm backgrounds

# ---------------------------------------------------------------- the 24-level Ledger Realm
STAGE_NAMES = ["Ground Floor Filing", "The Reception Desk", "Petty Cash Alley", "The Mailroom", "Accounts Receivable", "The Expense Report", "Payroll Row", "The Offshore Vault",
               "Accounts Payable", "The Reconciliation Room", "Depreciation Hall", "The Tax Annex", "Deferred Revenue", "The Cooked Books", "Inventory Count", "Madame Ponzi's Pyramid",
               "The Audit Committee", "Variance Analysis", "The Compliance Corridor", "Material Weakness Wing", "Forensic Basement", "The Closing Entries", "Hall of Final Findings", "The Auditor-General's Chamber"]
def stages(rnd, enemy_roles, boss_ids):
    front = [e for e, r in enemy_roles if r in ("WAR", "GUA", "ASN")]; back = [e for e, r in enemy_roles if r not in ("WAR", "GUA", "ASN")]
    out = []
    for lv in range(1, 25):
        typ = "normal"
        if lv % 4 == 0: typ = "elite"
        if lv in (8, 16, 24): typ = "boss"
        if lv in (6, 14, 22): typ = "mini"
        cnt = 3 if lv <= 3 else (4 if lv <= 9 else 5); s = round(1 + (lv - 1) * 2.0, 1)
        ent = []
        if typ == "boss":
            ent.append([boss_ids[lv // 8 - 1], 1, 1.0]); ent.append([rnd.choice(front), 0, 1.0]); ent.append([rnd.choice(back), 2, 1.0]); ent.append([rnd.choice(back), 3, 1.0])
        else:
            nf = 2 if cnt >= 4 else 1; fr = rnd.sample(front, nf)
            ent += [[fr[k], k, 1.0] for k in range(nf)]
            for k in range(cnt - nf): ent.append([rnd.choice(back), 2 + k, 1.0])
            if typ == "elite":
                for e in ent: e[2] = 1.25
            if typ == "mini": ent[0][2] = 2.0
        out.append(dict(id=f"L{lv:02d}", n=lv, name=f"{lv}. {STAGE_NAMES[lv - 1]}", type=typ, s=s, tier=min(3, lv // 6), mod=("" if typ != "boss" else ["ward", "mortal", "dread"][lv // 8 - 1]), ent=ent,
                        seals=(3 + lv // 3) + (8 if typ == "boss" else (3 if typ in ("mini", "elite") else 0)), gold=1.0 + 0.08 * lv, exp=1.0, first_gems=(30 if typ == "boss" else 10)))
    return out
