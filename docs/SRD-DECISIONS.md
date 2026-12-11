# SRD decision register

Authoritative working register of user decisions; updated 2026-09-24 from the
conversation and feature/handoff records. These entries summarize approved scope,
not verbatim transcripts. Preserve question IDs. If exact missing wording matters,
retrieve it before coding; do not reconstruct an approval from a summary.
A reply resolves only its question and does not resume a paused goal.

## 2026-09-30 simplification

On 2026-09-30 the user reviewed which SRD 5.2.1 mechanics are worth their cost
in this scripted, DM-less computer RPG and approved six decisions. They
supersede the older entries they name below.

- [DM-1](#dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells): tool
  proficiencies, languages and spells that need a DM are removed.
- [AUTO-1](#auto-1-2026-09-30-automatic-choices-with-logging): Savage Attacker,
  Sneak Attack, Hit Dice spending and Versatile grip are automatic and logged.
- [SIMPLIFY-1](#simplify-1-2026-09-30-tabletop-time-and-body-simulation): no
  natural sleep in combat, no dropped gear, no rest resumption, death saves
  outside combat resolved at once, and Thrown weapons that work like ammunition.
- [SCOPE-1](#scope-1-2026-09-30-level-cap-deferrals-and-rare-situations): level
  cap 15, multiclassing deferred, the pre-1.0 save cutoff, and rare-situation
  features not pursued.
- [DM-2](#dm-2-2026-09-30-dm-adjudicated-spells-at-levels-38): DM-1 extends to
  the spell levels a level-15 cap brings in.
- [SCOPE-2](#scope-2-2026-09-30-exploration-halves-and-marginal-features):
  grappling dropped, exploration-only feature halves cut, marginal issues
  closed; Hide and multi-square creatures stay.

On 2026-10-02 [MON-1](#mon-1-2026-10-02-original-monsters-as-srd-stat-blocks)
made original monsters SRD stat blocks and sized their encounters by an XP budget.

## Current execution agreement

The SRD goal resumed on 2026-09-25 for #193. Earlier workflow maintenance did
not itself authorize resumption. The user requires no silent scope expansion: defer new
work, or obtain explicit approval if an out-of-scope dependency blocks delivery.
Use fixed batches, approved controls, targeted reads, edits completed before
builds, focused checks and one appropriate final regression pass. Report actual
player outcomes and elapsed time at a 60-minute checkpoint (90-minute maximum).
See [workflow](SRD-WORKFLOW.md) for the batch card and enforcement steps.
Questions remain numbered, visible in conversation and preceded by sound.

The [pre-1.0 save cutoff](SAVES.md#save-versions-and-migration) supersedes every
old-save clause below: older saves are rejected, not migrated. Old-save training
choices (Q22 and the old-save entry), Q28's Review Training dialog, Q41's
old-Fighter replay, SCHOLAR-1's Review Training completion and WIZCHOICE's
Spellbook button/pending knowledge dialog no longer apply; the Workflow adoption
row's save-compatibility limit is lifted. Their gameplay scope still stands.

## Model routing adoption

The user explicitly requested a durable model routing policy for this goal.
[SRD-MODEL-ROUTING.md](SRD-MODEL-ROUTING.md) defines assignments, mandatory visible
selection, compact work packets, escalation after two unsuccessful fixes and
measurement of actual delivery cost. Creating the policy does not resume the goal
or authorize spawning agents/new tasks. Preserve the existing scope and approval
rules; do not silently change model settings.

## Rest workflow approval

Q29–31 are approved by the user's “Yes to all. Get to work.” This authorizes the
rest picker, sequential Hit Die controls and resumption dialog. The resumption
dialog and Q31–Q35/Q37 below are superseded by [SIMPLIFY-1](#simplify-1-2026-09-30-tabletop-time-and-body-simulation) as marked. Current run status
is recorded in the handoff; these control approvals remain valid.
Future questions must be written directly in the conversation, not only in a
question widget, and preceded by the audible Glass alert.

| ID | Decision | Approved scope |
| --- | --- | --- |
| Q29 | #30/#192/#193 Rest picker | Camp [C] opens centered Short/Long dropdown, party eligibility/HP/dice/recharge list, Start/Cancel; preserve camping restrictions and paid inn Long Rest flow; keyboard. Approved; user confirmed all three controls. |
| Q30 | #192 sequential spending | **Per-die spending superseded by [AUTO-1](#auto-1-2026-09-30-automatic-choices-with-logging).** Character list, Spend 1 Hit Die, committed roll/healing result, Finish; camp/inn-only Save game through existing dialog; close finishes without undo. Approved; user confirmed all three controls. |
| Q31 | #193 resumption | **Superseded by [SIMPLIFY-1](#simplify-1-2026-09-30-tabletop-time-and-body-simulation).** Same dialog after interruption resolves: retained progress, extra time, Resume/End; recheck permission; retain earned benefits/time/resources; camp/inn save preserves decision, no combat saving. Approved; user confirmed all three controls. |
| Q33 | #193 natural sleep wake-up policy | **Superseded by [SIMPLIFY-1](#simplify-1-2026-09-30-tabletop-time-and-body-simulation).** Damage wakes recipient; adjacent ally may spend an Action to wake; explicit campaign loud-noise event wakes affected sleepers; initiative alone does not wake. Approved by the user's “33. Yes.” on 2026-09-25. |
| Q34 | #193 Wake ally control | **Superseded by [SIMPLIFY-1](#simplify-1-2026-09-30-tabletop-time-and-body-simulation).** Standard button at right end of existing Cunning Action row; visible for natural sleepers, keyboard/action cycle, highlight adjacent sleeping allies, Action to wake, Escape cancels; disabled off-turn or without Action. Approved by the user's “34. Yes.” on 2026-09-25. |
| Q35 | #193 missing Unconscious prerequisites | **Held-item dropping/recovery, Ground item and Pick up superseded by [SIMPLIFY-1](#simplify-1-2026-09-30-tabletop-time-and-body-simulation); Prone and Stand up stand.** Approved by the user on 2026-09-25: persistent Prone and held-item dropping/recovery as one prerequisite; new row below Cunning Action/Wake ally with Stand up (half Speed), Ground item dropdown and Pick up (shown object-interaction/action cost), keyboard access and disabled illegal actions. Requires shared combat/save-state changes. Q33–34 remain approved. User reply: “35. Approved.” |

| Q36 | #193 safe cleanup | Superseded by Q37. |
| Q37 | #193 safe recovery | **Superseded by [SIMPLIFY-1](#simplify-1-2026-09-30-tabletop-time-and-body-simulation).** Approved: after victory or safe camping completion, cancellation, or obeying the city watch, able characters stand and collect reachable dropped party equipment. Return items to original owner, or a surviving companion if dead. Waking during combat retains Prone and ground equipment; normal standing/pickup costs remain. |

## Chill Touch recovery approval

| ID | Issue / decision | Approved scope |
| --- | --- | --- |
| Q40 | #165 Chill Touch natural recovery | **Exploration part moot under [SIMPLIFY-1](#simplify-1-2026-09-30-tabletop-time-and-body-simulation): Chill Touch expires within seconds, long before a Stable deadline; the deferral remains for combat.** APPROVED by “40. Yes”: if the already-rolled Stable recovery deadline arrives during healing prevention, defer its 1 HP recovery until prevention expires without another d4-hour roll; damage still cancels Stable/recovery. |

## Medicine and Tactical Mind controls

| ID | Issue / decision | Approved scope |
| --- | --- | --- |
| Q38 | #32 Medicine stabilization control | Stabilize beside Wake ally in a compacted Cunning Action row; highlight living unstable creatures at 0 HP within 5 feet/clear path, including enemies; Help Action and DC 10 Wisdom (Medicine), training applies; success stabilizes without healing/waking, failure still spends Action; keyboard, Escape cancel and disabled illegal use. APPROVED 2026-09-25: user answered Yes / Approve Tactical Mind dialog. |
| Q39 | #87 Tactical Mind decision | centered eligible-failed-check dialog shows roll/modifier/total/DC/Second Wind uses; Use Tactical Mind or Keep failed check; add 1d10, no healing, spend Second Wind only on resulting success; original Action stays spent, other actions wait, keyboard, no combat-save controls. APPROVED 2026-09-25: user answered Yes / Approve Tactical Mind dialog. |

## Champion approvals

| ID | Issue / decision | Approved scope |
| --- | --- | --- |
| Q41 | #88 Champion acquisition | APPROVED 2026-09-25: existing level-three Fighter confirmation names Champion and grants features on Confirm; old level-three/four Fighters gain the same fixed grants through replay, preserving choices/wounds/equipment/resources. Alternative is explicit subclass selection, including old saves. |
| Q42 | #88 critical free movement | APPROVED 2026-09-25: battlefield highlights, arrows/clicks, up to half Speed without opportunity attacks or normal movement cost; temporary Finish free move label replaces End Turn, that button/Escape declines remainder; other actions wait, original budgets stay spent and interrupted enemy movement resumes. Game/demo, no combat saving. |

## Unlimited ranged ammunition — approved exception

**AMMO-UNLIMITED, 2026-09-25:** user answered AMMO-1: “Let's do away with
ammunition for ranged weapons and assume, if they have the weapon, they also
have the ammunition.” AMMO-2 refers to that answer. Ranged ammunition supply is
unlimited: no required inventory stock, selection, expenditure, recovery or
recovery time/dialog. This supersedes #57's original expenditure/recovery scope
and withdraws AMMO-1/AMMO-2. Preserve current ranged behavior and existing saved
inventory records. This is an intentional SRD exception, not an unfinished
ammunition simulation. Thrown weapons still use their actual weapon inventory;
other weapon properties remain separate. See [ammunition](AMMUNITION.md).
[SIMPLIFY-1](#simplify-1-2026-09-30-tabletop-time-and-body-simulation) later extends
the same treatment to Thrown weapons: throwing no longer spends the weapon.

**No ammunition items, 2026-10-23:** the user: "We're not dealing with ammo. You
buy darts and you have them. You buy a bow, but not arrows. Keep javelins and
darts, but all other ammo should be removed from the game." Arrows and quarrels,
plain, silver or magic, are gone: no shop sells them, no treasure list, monster
or random roll gives them (a random roll for them is rolled again), and no
starting kit holds them. A carried bow is drawn without them. A shot has the
bow's own magic, so Arrow +1 is gone and Protection From Normal Missiles stops a
shot from a bow without magic. Darts and javelins stay as thrown weapons.
Campaign format 38 drops older saves, which could hold arrows.

**AR-1 — APPROVED, #99, 2026-09-25, visible question 1:** add Arcane Recovery
dropdown and Recover slots in existing Rest dialog above Result, shortening the
scrollable Info area. Selected eligible Wizard sees legal combinations after
completed Short Rest. Use immediately commits recovered slots and spends the
once-per-Long-Rest use; Finish/Escape without use preserves it. Keyboard support,
existing camp/inn saves preserve committed state. Applies to shared main/demo
rest dialog. User approved visible question 1 and instructed continuation on 2026-09-25 at 19:42 UTC. [Frozen packet](SPELLCASTING-GUIDE.md#arcane-recovery).

**SCHOLAR-1 — APPROVED, #100, 2026-09-25, visible question 1:** reuse the disabled
ability-points area at Wizard level-two advancement for a labeled Scholar
Expertise dropdown; require one eligible proficient skill before Confirm.
Existing level-two through level-four Wizards retain missing choices pending
in Review Training's existing checkbox groups. Earlier selections remain locked;
Cancel discards edits; keyboard access, wounds/resources and window dimensions
remain. User replied “1. Approved.” [Frozen scope](FEATS-GUIDE.md#scholar).

## Wizard spell choices

**WIZCHOICE-1/2/3 — APPROVED, #37/#97, 2026-09-25, visible questions 1–3:**
User replied “1. Approved. 2. Approved. 3. Approved.” Creation/advancement spell
choice groups, Spellbook button/pending knowledge dialog, and completed Long Rest
preparation/one-cantrip replacement are approved exactly as described in the
[packet](SPELLCASTING-GUIDE.md#wizard-spell-choices-approved-layoutcontrol-behavior).
The Spellbook button/pending knowledge dialog was removed by the 2026-09-30 save cutoff.


## Rogue attacks

**ROGUE-1/2/3 — APPROVED, #112/#114/#116, 2026-09-25, visible questions 1–3:**
Sneak Attack hit dialog (replaces Q25 proposal), Steady Aim in the existing
Bonus Action row, and ordinary Rogue3/4 advancement using the existing dialog.
[Exact controls and preserved exclusions](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/ROGUE-ATTACKS.md#approved-controls).
User answered the new Rogue questions “1. Approved. 2. Approved. 3. Approved.”
This supersedes Q25; earlier Wizard approvals remain independently recorded.
The ROGUE-1 Sneak Attack dialog is itself superseded by
[AUTO-1](#auto-1-2026-09-30-automatic-choices-with-logging); ROGUE-2/3 stand.

**ROGUE-DEMO-1 — APPROVED 2026-09-26:** User answered “1. yes.” New demo Bonus Action row below battlefield and above
Wake/Stabilize, as specified in [the packet](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/ROGUE-ATTACKS.md#demo-placement-discovery--rogue-demo-1-approved).
This separate approval authorizes the new placement and shared keyboard/disabled behavior.

**STYLE-1/2 — APPROVED 2026-09-26:** User replied “1. Yes. 2. yes.”
[Fighting Style routes](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/FIGHTING-STYLE-ROUTES.md#approved-decisions) records the
exact main/demo controls and source routes. STYLE-1 supersedes Q23 and selects
automatic beneficial die replacement; STYLE-2 approves the Training/Review
Training additions and the separate advancement dropdown.

LIGHT-1/2/3 APPROVED2026-09-26: the user approved2/3 with “2. Yes. 3. Yes”
and then1 with “1. Yes.” [Exact scope](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/LIGHT-ATTACKS.md#approved-controls)
covers the equipment hand-choice dialog, Weapon/Light combat controls, and
TWF selectors/automatic benefit. Do not ask these again.

## Pending — do not implement dependent choices


| ID | Issue / decision | Recorded scope |
| --- | --- | --- |
| Q19 | #208 Silence geometry | Proposed flat grid, square center within 120 feet, circular 20-foot radius; whole occupied square determines full containment, walls block spread, preview distinguishes partial/full containment; no height model. Pending. |
| Q20 | #208 Silence controls | Proposed prepared level-two Silence in Spell dropdown; area preview, arrows/Enter/click, free Escape cancel; new End concentration row with duration, free release for selected owner outside its turn. Pending. |
| Q21 | #208/#209 Cleric preparation | **Superseded by [CLERIC-1](#cleric-1-2026-10-02-cleric-preparation-and-divine-order).** Proposed current level 3–4 limits/confirmation, explicit Silence selection, existing saved preparations unchanged. |
| Q43 | #58 Thrown controls | **Stowing and quantities superseded by [SIMPLIFY-1](#simplify-1-2026-09-30-tabletop-time-and-body-simulation); the dropdown and Throw button stand.** Proposed Thrown weapon dropdown/Throw row below Ground item/Pick up; held/carried quantities, legal target highlighting, keyboard/mouse, explicit necessary stowing before confirmation, free cancellation; proper SRD hand/action costs. APPROVED 2026-09-25 by “43. Approved.”. |
| Q44 | #58 landing policy | **Superseded by [SIMPLIFY-1](#simplify-1-2026-09-30-tabletop-time-and-body-simulation).** Proposed target square on hit/miss, no embedding/breakage/scatter; ground item, ordinary pickup and approved Q37 safe recovery. SRD-unspecified policy. APPROVED 2026-09-25 by “44. Approved.”. |

## Approved patterns and policies

| Reference | Scope that may be reused | Limit / evidence |
| --- | --- | --- |
| Initial four decisions | Preserve remaining turn resources; SRD opportunity triggers without facing reactions; allied transit; Versatile grip/damage/shield behavior | [Implementation plan](PROJECT-REFERENCE.md#srd-implementation); these do not settle unrelated campaign policies. |
| Q1 / Grip | **Superseded by [AUTO-1](#auto-1-2026-09-30-automatic-choices-with-logging).** Labeled one/two-hand dropdown with actual dice, keyboard, immediate persistence; two hands unavailable with shield | [Implementation plan](PROJECT-REFERENCE.md#srd-implementation). |
| Old-save training / Q9–10 | Keep missing choices pending; approved Training step after Class and before Name; Back keeps valid choices, invalid choices pruned; presets pre-generate their training | [Training](TRAINING.md). Q11 superseded by approved Q28. |
| Q5–7 / HP, Adrenaline and saving | HP colors/source tooltips and separate Temporary HP; Adrenaline Rush beside Dash; **player saves only at camp/inn** (saving superseded by [SAVE-1](#save-1-2026-10-25-save-wherever-exploration-is-idle)) | [Temporary HP](RECOVERY-GUIDE.md#temporary-hp). Internal combat checkpoint tests permitted; no player combat Save/Load controls. |
| Q8 | **Superseded by [AUTO-1](#auto-1-2026-09-30-automatic-choices-with-logging).** Two-stage Savage Attacker hit/damage-choice dialog, keyboard, action/reaction retained as spent | [Savage Attacker](SAVAGE-ATTACKER.md). Does not approve Sneak Attack's new decision order. |
| Q12–16 | Wizard/Cleric Spell Choices; supported selections, counts, Back, pending catalog choices, preset choices; approved casting row | [Cantrip controls](CANTRIP-CONTROLS.md), [Sacred Flame](SPELLCASTING-GUIDE.md#sacred-flame). |
| Q17 | Action Surge beside Adrenaline Rush, remaining uses, disabled when unavailable, keyboard | [Action Surge](RECOVERY-GUIDE.md#action-surge). |
| Q18 | Shared labeled Spell dropdown and Cast in existing combat row; known cantrips, legal target preview, keyboard and A/Space cycle | [Cantrip controls](CANTRIP-CONTROLS.md). Replaces individual spell buttons; adding fixed data in this pattern needs no repeated layout question. |
| Q22 | Fighter starting Fighting Style dropdown in Training, initially Archery/Defense; required selection, Back, keyboard, presets, old missing choice pending | [Fighter styles](FIGHTER-STYLES.md). Not blanket approval of future independent selectors. |
| Q24 | Rogue level-two Cunning Action row below combat buttons: dropdown and Use Bonus Action; Dash/Disengage initially, keyboard, turn/budget restrictions | [Cunning Action](CUNNING-ACTION.md). Hide requires its actual rule/target behavior. |
| Q26 | Warlock existing Spell Choices pattern and Spell/Cast; presets, retained old selections | [Eldritch Blast](SPELLCASTING-GUIDE.md#eldritch-blast), [Warlock Poison Spray](SPELLCASTING-GUIDE.md#warlock-poison-spray). |
| Q32 | **Superseded by [SIMPLIFY-1](#simplify-1-2026-09-30-tabletop-time-and-body-simulation).** Repeated Long Rest interruptions grant Short Rest benefits only for a fresh uninterrupted segment of at least one hour; earlier credited time cannot qualify again. Each interruption adds one required hour. | Approved for #193; 70-minute/10-minute/60-minute example in user reply. |
| Q28 | #29/#189 Review Training button beside Grip below inventory, visible for missing training; centered dialog reuses checkbox groups and Fighting Style dropdown, fixed grants, counts and keyboard; locks prior choices; Apply requires all supported choices; Cancel/Escape discards; combat blocks edits; preserve wounds/resources/equipment/advancement | Approved; supersedes pending Q11. The dialog was removed by the 2026-09-30 save cutoff. |
| Q27 | Sorcerer existing Spell Choices and Spell/Cast with four supported cantrips, Charisma, presets, old selections pending | [Sorcerer cantrips](SPELLCASTING-GUIDE.md#sorcerer-cantrips). |
| Workflow adoption | User authorized efficiency implementation after backlog review | Batch workflow adopted; later pause takes precedence. #192 is closed; #30/#193 remained open then and were later delivered. No authorization to discard save compatibility, create a fresh task or spawn agents. |

Before a new question, check this register and the relevant feature doc. Ask a
numbered question only for a material undecided layout/control/policy choice,
with concrete options. Play `/usr/bin/afplay /System/Library/Sounds/Glass.aiff`.
Append new decisions here once; other documents should link to this register.

User instruction 2026-09-25: restart visible question numbering at 1 for each new set. Existing Q identifiers remain historical references; new durable entries use topic-specific identifiers to avoid collisions.

STYLE-1/2 APPROVED2026-09-26: user replied “1. Yes. 2. yes.”
Implementation continues in the frozen batch; no repeated approval needed.

MASTERY-1–4 APPROVED2026-09-26: user replied “1. Yes. 2. Yes. 3. Yes. 4. Yes.” [exact proposed controls](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/WEAPON-MASTERY.md#approved-controls)
cover Training/fourth Fighter choice, completed Long Rest replacement, optional
combat mastery decisions and Nick attack. All four proposals are explicitly approved.

MASTERY-5–7 APPROVED2026-09-26: user replied “1. Approved. 2. Approved.
3. Approved.” MASTERY-5 approves the simultaneous Champion/mastery Resolve next
selector, separate Cleave critical movement entitlements, and enemy-turn ordering.
MASTERY-6 approves Graze's ability-modifier cap after typed defenses, including
Vulnerability. MASTERY-7 approves the rest-window Save game button and return to
the same pending choice. See [combat proposals](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/WEAPON-MASTERY.md#additional-combat-decisions-approved)
and [rest proposal](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/WEAPON-MASTERY.md#long-rest-implementation-evidence-wip).
These decisions resolve the recorded approval blockers; do not ask again.

## ALERT-1 — approved2026-09-26

User reply: “1. Approved”. Approves the centered640×360 pre-turn Alert dialog
in main/demo, Ally and conditional Resolve next dropdowns, current totals,
Swap initiative / Keep initiative, Escape decline, keyboard/mouse and action
blocking. Enemy AI keeps rolls. See [frozen scope](FEATS-GUIDE.md#alert). No other scope added.

## DM-1 (2026-09-30): tools, languages and DM-adjudicated spells

Tools, languages and DM-adjudicated spells are removed as intentional SRD
exceptions. The user approved this on 2026-09-30 for this scripted campaign,
which has no DM to adjudicate them. Skills and Expertise stay.

- **Tool proficiencies:** all of them, including Rogue and Criminal Thieves'
  Tools, the Bard's three instruments, the Monk's tool or instrument, the Druid's
  Herbalism Kit, the Soldier's Gaming Set and Sage/Acolyte Calligrapher's
  Supplies. Skilled offers skills only, and ability checks take no tool.
- **Languages:** Common, the two chosen standard languages, the Rogue's Thieves'
  Cant and extra language, and Druidic.
- **Spells:** the 33 narrative-only spells listed in
  [Removed: needs a DM](SRD-CONTENT-REFERENCE.md#spell-inventory-removed-needs-a-dm) (Guidance was
  later restored by [GUIDE-1](#guide-1-2026-10-12-guidance-restored)), plus ritual
  casting (Ritual Adept) and the features that exist only to cast removed spells:
  Mask of Many Faces, Misty Visions, Pact of the Chain, Wild Companion, the Forest
  and Rock Gnome lineage spells, Tiefling Thaumaturgy and High Elf
  Prestidigitation. The High Elf takes a Wizard cantrip instead.

## AUTO-1 (2026-09-30): automatic choices with logging

The user approved on 2026-09-30 that four choices with only one sensible answer
are made automatically, and that the result is shown to the player in the
combat log or the rest dialog. This supersedes Q8, the ROGUE-1 Sneak Attack
dialog, Q30's per-die Hit Die spending and Q1 / Grip.

- **Savage Attacker:** on the once-per-turn eligible weapon hit, weapon damage
  is rolled twice and the higher total is kept. The log shows both totals and
  the kept one. See [Savage Attacker](SAVAGE-ATTACKER.md).
- **Sneak Attack:** applied to the first eligible hit each turn, under the
  unchanged eligibility rules. The log shows the extra dice and damage. Steady
  Aim and Cunning Action are unchanged. See [Sneak Attack](SNEAK-ATTACK.md).
- **Hit Dice:** after a Short Rest, one **Heal with Hit Dice** action per
  character spends dice one at a time until the character is at full HP or out
  of dice; no die is spent at full HP. The rest dialog lists every roll and its
  healing. See [Rest resources](RECOVERY-GUIDE.md#rest-resources).
- **Versatile grip:** there is no grip control and no stored grip. A Versatile
  melee weapon is wielded two-handed when the other hand is empty (no shield or
  second weapon), otherwise one-handed. The damage line of a Versatile melee hit
  names the grip used. A two-handed Versatile grip frees the other hand between
  attacks, so it never blocks a Somatic component; a shield or second weapon
  still does. See [Party](https://github.com/stdarg/OpenGoldBox/blob/3c91d5c7902a8d350f7a257a6c1907f2b679087b/docs/PARTY.md#versatile-grip) and
  [Spell components](SPELL-COMPONENTS.md).

## SIMPLIFY-1 (2026-09-30): tabletop time and body simulation

The user approved on 2026-09-30 five simplifications of tabletop time and body
bookkeeping that a computer game resolves better in the background. What
happens automatically is shown in the combat log or the exploration text.
This supersedes Q31, Q32, Q33, Q34, Q35's held-item part, Q37, the exploration
part of Q40, and Q43's stowing and Q44's landing policy. Q35's Stand up and
Prone, Q38/Q39 and the rest of Q43 stand.

- **Sleep in combat:** there is no sleeping combatant and no Wake ally action.
  A character resting when an encounter interrupts the rest starts the combat
  awake and Prone, and the log says "{name} wakes up prone." Prone and Stand up
  (half Speed) are unchanged. Prone does not outlast combat: everyone stands
  when a fight is won. See [Status effects](RECOVERY-GUIDE.md#status-effects).
- **Downed characters keep their gear:** falling to 0 HP drops nothing, and
  there is no ground item, Ground item dropdown, Pick up control or post-combat
  and camp recovery of dropped gear. Resting never unequips gear. See
  [Unconscious transit](RECOVERY-GUIDE.md#unconscious-transit).
- **Rest interruption:** an interrupted rest simply ends. It grants nothing,
  earns no partial Short Rest, adds no extra hour and leaves nothing to resume;
  the party rests again. The city watch's interruption says "The rest was
  interrupted. Rest again to recover." Camp and inn restrictions and the paid
  inn Long Rest are unchanged. See [Rest resources](RECOVERY-GUIDE.md#rest-resources).
- **Death saves outside combat:** when a fight is won, each character still
  dying is bandaged and becomes Stable, as in the original game, where anyone
  who survived a fight while dying was assumed bandaged afterward (the user,
  2026-10-09, replacing the first rule, which rolled the remaining death saves
  at once). Outside combat a dying character rolls its remaining death saves at
  once the moment campaign time passes. Stable still recovers 1 HP after 1d4 hours. Combat
  death saves are unchanged. See [Recovery clocks](RECOVERY-CLOCKS.md).
- **Thrown weapons work like ammunition:** throwing never removes or drops the
  weapon, which stays held or carried. There is no landing square, ground item,
  quantity spent, pickup or stowing. The Thrown weapon dropdown and Throw
  button remain so a carried Thrown weapon can still be thrown. See
  [Thrown weapons](FEATS-GUIDE.md#thrown-weapons) and [Ammunition](AMMUNITION.md).

## SCOPE-1 (2026-09-30): level cap, deferrals and rare situations

The user approved on 2026-09-30 the following scope limits.

- **Level cap 15:** level 15 is both the rules-library target and the campaign's
  playable cap. Levels 16–20, Epic Boons and the level 17–20 capstones are not
  planned. Progression then stopped at level 4; levels 5–10 and 11–15 were
  delivered later (LEVELS-1, LEVELS-2). See [the plan](PROJECT-REFERENCE.md#srd-implementation-higher-levels-and-multiclassing).
- **Multiclassing deferred:** M01–M06 are not part of the current plan.
  Superseded on 2026-11-05 by [MULTI-1](#multi-1-2026-11-05-multiclassing).
- **Pre-1.0 save compatibility:** a hard cutoff. Each save kind has one current
  format; older saves are rejected with a clear message and are not migrated.
  See [Saves](SAVES.md#save-versions-and-migration).
- **Rare-situation features not pursued:** Wizard spellbook copying and book
  loss (the copying part of #97; learning and preparation stay), the mounted
  Lance rules, armor don/doff timing (#198), non-costly material components and
  focus hands (#40; costly or consumed material components still counted
  until [CLASS-11](#class-11-2026-10-06-no-spell-components) removed all
  components), and speech-blocking sources (#39).

## DM-2 (2026-09-30): DM-adjudicated spells at levels 3–8

The user approved on 2026-09-30 extending DM-1 to the spell levels reachable
under the level-15 cap. When the levels 5–15 spell inventory is made, leave out
spells whose effect needs a DM, including Tongues, Sending, Speak with Dead,
Clairvoyance, Scrying, Legend Lore, Commune, Contact Other Plane, Divination,
Find the Path, Major Image, Seeming, Dream, Geas, Modify Memory, Mirage Arcane,
Programmed Illusion, Hallucinatory Terrain and Magnificent Mansion. Features
that exist only to cast such spells (for example the Warlock's Contact Patron)
go with them. #174 is narrowed to kept spells with a campaign use: Light,
Detect Magic, Identify, Knock and Find Traps.

## SCOPE-2 (2026-09-30): exploration halves and marginal features

The user approved on 2026-09-30 the following, after reviewing the open SRD
issues for features with little value in this computer RPG.

- **Dropped:** grappling and the Grappler feat (#83; removed from the
  level-four feat list), campaign skill checks (#172; at most, original script
  ability checks may map to SRD checks), Silence as the representative
  concentration/area spell (#208/#209; concentration #38 and areas #43 are
  delivered through commonly cast spells, Silence later as an ordinary spell),
  object targeting (#225), Monk Slow Fall (#122), nonvisual senses (#47) and the
  remaining size-difference transit cases (#44).
- **Kept, exploration half cut:**
  - Rogue Thief (#115): Fast Hands and Use Magic Device stay; Second-Story Work
    goes.
  - Ranger Deft Explorer (#148): only Tireless stays; Expertise, languages and
    climb/swim speeds go.
  - Monk movement (#120): Unarmored Movement stays; wall and water running goes.
  - Barbarian Primal Knowledge (#107): the extra skill stays; Strength-based
    skill checks while raging go.
  - Rogue and Bard Expertise (#111/#128), Reliable Talent: no further work;
    already implemented Expertise stays. Jack of All Trades stays because it
    adds to Initiative.
  - Wizard Evoker (#101): Potent Cantrip and Sculpt Spells stay; Evocation
    Savant goes.
  - Druid Wild Shape (#153–#155): uses as a resource (Land's Aid, Wild
    Resurgence) plus a small set of combat forms; no full beast catalog, no
    swim or fly forms.
  - Companions and summons (#173): only spells that actually create creatures.
  - Species (#65–#73): combat traits stay; Elf Trance, Goliath Large Form,
    Dragonborn Draconic Flight, Dwarf Stonecunning and the emptied Gnome
    lineages go. (Goliath Powerful Build came back with carrying capacity on
    2026-11-05; see [CARRY-1](#carry-1-2026-11-05-carrying-capacity-by-weight).)
  - Light and sight (#46): Darkvision only matters where the campaign marks
    dark areas.
- **Kept:** Hide (#219), multi-square creature footprints (#45; the campaign
  has trolls, giants, ettins and a small dragon), resurrection (#175), free
  casts (#200), spell reactions (#41), split targets (#42), area targeting
  (#43) and all class combat features.

## MON-1 (2026-10-02): original monsters as SRD stat blocks

The user decided on 2026-10-01 and 2026-10-02 how original Pool of Radiance
monsters become SRD creatures and how their encounters are sized. It replaces
the earlier authored Slums conversions.

- **Stat blocks:** monsters are SRD stat blocks, unchanged. In the Slums: Kobold
  Warrior, Goblin Warrior and Bugbear Warrior (SRD 5.2.1). The 2024 SRD has no
  orc, so orcs are the SRD 5.1 Orc (the user: orcs are tougher than goblins).
  In Kuto's Well (2026-10-08): Giant Lizard and Gnoll Warrior (SRD 5.2.1) and,
  as the 2024 SRD has none, the SRD 5.1 Lizardfolk, unchanged at the user's
  choice. Lizardfolk Multiattack is two melee attacks. Norris the Gray is the
  SRD 5.2.1 Bandit Captain at its own AC 15, matching his portrait's leather
  rather than his record's chain mail and shield (the user, 2026-10-08).
  The Slums' set encounters (2026-10-08): Hobgoblin Warrior (its leaders the
  same, as their records ready no armor), Ogre and Troll (SRD 5.2.1). The user
  chose the Troll's full Regeneration, then (the same day) to kill trolls as the
  original game does: the fight ends once every enemy is down and downed
  trolls stay dead. On 2026-10-10 the user chose the original's timing too: a
  downed troll gets back up, with all its Hit Points, only once 3d6 rounds have
  passed since it fell, and Acid or Fire on it keeps it down for good. As in
  the original engine, someone standing on its square keeps it down; it gets up
  on its first turn after the delay with its square clear. Standing, it
  regenerates as the SRD says. The Hobgoblin's poisoned arrows as
  written, and, as SRD 5.2.1 has no apprentice mage, a level-3 Wizard profile
  for the magic-user defending Ohlo. The Troll's Charge came later
  (MONSTER-3); its Loathsome Limbs are left out (MONSTER-3).
- **Script hazards and robbery (Kuto's Well, the user, 2026-10-08):** an
  original `DAMAGE` arrow volley is one SRD attack roll per arrow, at +4 (the
  hidden archers are Norris's kobolds, as the SRD Kobold Warrior; corrected
  from +3 for bandits after checking the original cluebook), against a random conscious
  member, for the original dice as Piercing damage. A member it drops rolls
  death saves at once, as any dying member outside combat does. Surrendering to Norris (`ROB`) takes
  the money the script names but no items.
- **Leaders** are their base stat block wearing the armor their original record
  readies. A leader shoots a bow only when its combat art shows one; otherwise
  its better gear is loot. Of the Slums icons only the orc leader's (CPIC2 5)
  shows a bow.
- **Simplifications:** goblins have no Nimble Escape. Kobolds had no Sunlight
  Sensitivity until 2026-10-24, when the user asked that every creature with
  it keep it ([CADORNA-1](#cadorna-1-2026-10-24-the-cadorna-textile-house)). The Bugbear's Grab hits an adjacent character for its damage
  with no grapple (consistent with [SCOPE-2](#scope-2-2026-09-30-exploration-halves-and-marginal-features)).
  Aggressive adds the orc's speed as a bonus action; only monsters have it, so
  "toward a hostile creature" is left to the monster's policy. The Lizardfolk's
  bite and club both deal piercing damage, and the Gnoll Warrior has no Rampage.
  Norris has no Pistol (out of place in Phlan); since 2026-10-25 he has his
  Parry reaction, as every Bandit Captain, Warrior Veteran and Knight does.
- **Encounter size:** when an original encounter is too strong, it is scaled
  back. The `[combat] encounter_challenge` setting in `settings.cfg` (0–200,
  default 33) is a percentage of the SRD 5.2.1 Moderate XP budget (p. 202). An
  encounter over its budget, or with more creatures than living characters,
  shrinks every group by one factor, keeping at least one of each. Encounters
  never grow. The user left the rest to the implementation's discretion; the
  default and the one-creature-per-character limit were then chosen by
  measurement: the SRD budget alone left mobs untrimmed, and the party
  currently has no leveled cleric healing (#91). See the
  [balance audit](audits/slums-encounter-balance.md).
- **Rewards:** experience and loot remain those of the original encounter,
  however many monsters fought. The user will later tie challenge to difficulty
  and to experience and treasure gain, and add a visible slider.
- **Held weapons (2026-10-24, [#274](https://github.com/stdarg/OpenGoldBox/issues/274)):**
  a human-shaped monster or NPC (one the Combat Sprite Catalog draws at a
  humanoid height) hits with the weapon it holds: the weapon's SRD dice, damage
  type and enchantment replace its stat block's, which keeps its own attack and
  damage bonuses. It swings its readied melee weapon, else its first. A ranged
  weapon replaces the stat block's ranged attack only when readied, or as an
  archer's bow; a stat block without one shoots with its melee bonuses. Reach
  stays 5 feet (MELEE-1). Other creatures keep their natural attacks. The user
  said "humanoid" in the everyday sense, so the SRD creature type does not
  matter: kobolds (Dragon) and goblins (Fey) hold weapons too.

## CLERIC-1 (2026-10-02): Cleric preparation and Divine Order

The user answered four questions for [#91](https://github.com/stdarg/OpenGoldBox/issues/91),
each with the recommended option.

1. **Divine Order** is chosen at creation in the Training step, with the same
   single-selection dropdown as Fighting Style. It is a training grant
   (`order:protector` or `order:thaumaturge`, source `class:cleric:divine_order`)
   and cannot be changed later.
2. **Preparation** reuses the Wizard controls: a counted "Prepared spells" group
   in the Spell Choices step, the level-up spell page (earlier preparations
   locked, the level-four cantrip as a learning group) instead of the old
   four-checkbox block, and the shared Long Rest dialog titled "Prepared
   spells", with no spellbook and no cantrip replacement at rest.
3. **Spells not yet implemented** leave their places pending, as Cleric cantrips
   already did. Nothing is invented; the missing spells come with
   [#165](https://github.com/stdarg/OpenGoldBox/issues/165).
4. **Inflict Wounds**' SRD conformance and combat button are a separate issue,
   [#230](https://github.com/stdarg/OpenGoldBox/issues/230).

Replacing a cantrip on gaining a Cleric level waits for a second implemented
Cleric cantrip; Sacred Flame is the only one, so there is nothing to replace it
with. The Slums [balance audit](audits/slums-encounter-balance.md) was measured
again with prepared Cleric healing; the `encounter_challenge` default is
unchanged.

## SHOP-1 (2026-10-02): shop armor and unusable stock

For [#18](https://github.com/stdarg/OpenGoldBox/issues/18) the user chose the
recommended answers:

1. Original armor converts to the SRD armor of the same name: Padded, Studded
   Leather, Ring Mail, Scale Mail, Splint Mail and Plate Mail. Banded Mail, which
   SRD 5.2.1 lacks, converts to Splint (same AD&D AC 4). Magic or cursed items
   stay unsupported.
2. Stock that still has no conversion stays for sale and is marked "cannot be
   equipped" in the shop list. No new controls.

## DM-3 (2026-10-04): spells a CRPG cannot use

The user set the spell policy for finishing levels 1–4 for every class
([#8](https://github.com/stdarg/OpenGoldBox/issues/8)): every spell relevant to a
computer role-playing game like Pool of Radiance is in the game, and anything
that needs a DM is not. Applying it, the user removed 17 spells and asked that
they not be supported: Suggestion, Phantasmal Force, Enthrall, Feather Fall,
Jump, Spider Climb, Pass without Trace, Levitate, Floating Disk, Light, Dancing
Lights, Continual Flame, Darkvision, Animal Friendship, Calm Emotions, Find
Traps and Alter Self. The Otherworldly Leap invocation, which only casts Jump,
goes with them. They are not learnable, preparable or granted by any route; see
the [spell inventory](SRD-CONTENT-REFERENCE.md#spell-inventory-removed-nothing-to-act-on-in-this-game).

## CLASS-1 (2026-10-04): finishing levels 1–4 for all classes

For [#8](https://github.com/stdarg/OpenGoldBox/issues/8) the user approved:

1. **One control pattern** instead of a question per feature. In combat, each
   class action joins the A cycle and a class-action dropdown with a Use button,
   like Cunning Action; reactions use the existing React/Decline prompt; targets
   are clicked as now. Creation and level-up choices use the existing Training
   dropdowns and checkboxes and the Spell Choices groups. A question is still
   asked when a feature does not fit, such as Wild Shape's form picker.
2. **Class by class**, each finished to level 4 before the next: Paladin,
   Ranger, then the Cleric, Wizard and Rogue subclasses, Barbarian, Monk, Bard,
   Sorcerer, Warlock and Druid. Spells come with the class that first needs them.
3. **Sequential work**, committed and pushed per class when its tests pass.

## CLASS-2 (2026-10-04): choosing several targets

For spells that affect several creatures, such as Bless, the user chose
click-to-select: after choosing the spell, each click on a legal creature adds
or removes it, and the spell is cast when the maximum is reached or earlier with
the existing Use button or Space; Escape cancels without spending anything.

Concentration is tracked in combat only and ends when the combat ends, an
implementation adaptation recorded with the first Concentration spells (Shield
of Faith, Heroism).

## CLASS-3 (2026-10-05): holy water and casting outside combat

Protection from Evil and Good needs no holy water: like arrows, the consumed
component is not tracked, so the spell costs only its slot.

Features and spells that matter outside combat (Lay On Hands, healing spells,
later Detect Magic and Identify) will be used from the Camp/Rest dialog, in a
"Cast / Use" section: choose a party member, then the spell or feature, then the
member it affects.

## CLASS-4 (2026-10-05): Divine Sense

The Paladin's Divine Sense is left out, as DM-3 left out spells: in combat every
creature is already visible, so it has no effect in this game. Channel Divinity's
uses go to Sacred Weapon.

## CLASS-5 (2026-10-05): aiming area spells

Area spells (Entangle, Fog Cloud, later Burning Hands, Thunderwave and others)
are aimed on the battlefield after choosing the spell: a left click on a cell,
or the arrow keys, moves a preview of the affected squares; a right click, Space
or Enter casts at the previewed spot; Escape cancels without spending anything.

## CLASS-6 (2026-10-05): Goodberry

Goodberry is a camp heal: cast from the Camp dialog's Cast / Use row, the chosen
member eats the ten berries at once and regains up to 10 Hit Points. No berries
are carried, so none reach combat.

## CLASS-7 (2026-10-05): choosing Resistance's damage type

The Resistance cantrip is offered once per damage type in the A cycle
("Resistance: Fire", "Resistance: Slashing", ...), like Command's options; the
player then clicks the creature.

## CLASS-8 (2026-10-05): costly components that are not consumed

A spell's costly component that the spell does not consume, such as Warding
Bond's two 50 gp rings or Identify's 100 gp pearl, is not required: like
CLASS-3's holy water, the spell costs only its slot.

## CLASS-9 (2026-10-05): Sanctuary

A creature that targets a creature warded by Sanctuary with an attack or a
harmful spell and fails its Wisdom save loses that attack or spell; it does not
choose another target.

## CLASS-10 (2026-10-06): Wild Shape forms and Heat Metal

- **Wild Shape forms** are the Beasts the game has combat art for that the SRD
  allows a Druid of levels 2-4 (CR 1/4, or 1/2 from level 4, and no Fly
  Speed): Wolf, Boar (the game's Wild Boar), Giant Lizard and Giant Snake (the
  SRD Constrictor Snake). Giant Snake is kept although it has a Swim Speed,
  which goes unused; this replaces the earlier "no swim forms" for it. Every
  Druid knows all of them, and the form is picked from the Bonus Action
  dropdown.
- **Heat Metal** targets only a creature wearing metal armor. Monsters' armor
  comes from `equipment` rows in combat.rules, derived from the armor their
  original records ready ([#231](https://github.com/stdarg/OpenGoldBox/issues/231);
  [creature equipment](CREATURE-EQUIPMENT.md)). The user chose rows in the
  rules file over a separate JSON file on 2026-10-07.

## CLASS-11 (2026-10-06): no spell components

The user removed spell components for all casters. Spells have no Verbal,
Somatic or Material components and need no spellcasting focus: a weapon, wand or
shield in hand never blocks casting, and Silence no longer stops spells (it
still protects from Thunder damage). Subtle Spell, which only removed
components, is no longer offered. Untrained armor, Rage and Wild Shape still
prevent casting. See [spell components](SPELL-COMPONENTS.md).

## GEAR-1 (2026-10-08): Fire and Acid for every party

SRD trolls stay down only after Acid or Fire, and the user chose to give every
party those rather than design the trolls fight around standing on a downed
troll (a rule kept from the original game that players cannot easily know).

- **Torch:** a Simple Melee weapon that can be equipped; a hit deals 1 Fire
  damage (SRD 5.2.1 adventuring gear). Every starting kit carries one, as the
  SRD's starting packs do.
- **Acid, Alchemist's Fire and Oil:** thrown in place of one attack at a
  creature within 20 feet, which makes a Dexterity save (DC 8 + Dexterity
  modifier + Proficiency Bonus). Acid deals 2d6 Acid, Alchemist's Fire 1d4 Fire
  and Burning, and Oil covers the target so its next Fire damage deals 5 more.
  Each throw uses one up. Oil is the original's Flask of Oil; Acid and
  Alchemist's Fire are added to New Phlan's general store at SRD prices, and
  Torches are sold ten for 1 gp.
- **Simulated parties** set a standing troll Burning with Alchemist's Fire
  (its Fire each turn stops Regeneration), oiling it first when anyone on the
  side can follow with Alchemist's Fire (before a Fire spell or a Torch, an
  action spent on Oil is worth less than a second attack). At a standing troll
  whose Regeneration nothing has stopped this round, a character casts a Fire
  spell (Fire Bolt rather than Magic Missile) or, beside it, strikes with its
  Torch. They finish a downed troll with a Fire or Acid spell, a Torch or a
  flask, in that order. A character that sees no enemy steps to the nearest
  square with a clear line to one; one with a ranged attack cantrip does so
  before walking up to the enemy. A Wild Shape form uses no gear. A character who cannot get closer to an
  enemy draws a carried bow or crossbow and shoots, taking off its shield
  first (an action) when the bow needs both hands and no enemy is beside it.

## MELEE-1 (2026-10-08): adjacent-only melee

The user chose to keep melee as the original game had it: a melee attack
reaches adjacent squares only. SRD 5.2.1's 10-foot reach (the Glaive, Halberd,
Lance, Pike and Whip, and monsters such as the Troll) is not used; the weapon
catalog keeps the SRD's Reach property as data. This restores the original's
tactic, which the cluebook recommends against trolls, of a front rank in melee
with archers one square behind it. The Troll's `reach` row is removed.

## LEADER-1 (2026-10-08): a party leader speaks for the party

The original asks which character speaks each time the party parleys. The user
chose a standing leader instead: the first member until another is made leader
with **Make leader** on a character's sheet (exploration) or under the party
roster. The leader's name shows with a gold star. The leader parleys: the
original's reaction score for its Charisma goes into the scripts' reaction
rolls (variable `0x6DCF`): 0 for Charisma 3, then 5 a point up to 25 at 8 to
12, 30, 35 and 40 at 13 to 15, 50 at 16, 55 at 17 and 60 at 18 or more. Until
2026-11-08 the original's table was unknown and twice Charisma stood in for
it; the user chose the original's table once its source was found
([the source](https://github.com/talonius/pool-of-radiance), `eclmenu.pas`).
The leader is the
first buyer in a shop unless the script has just asked which member acts. A
leader who is down hands the parley to the next conscious member. As in the
original, Parley replaces Advance once the monsters are adjacent and on the
wilderness map, the monsters answer each choice as the original's table does
(since 2026-11-08; before, a flight always tested the party's speed and
waiting beside some monsters started a fight), and a meeting
that ends without a fight says so ("The monsters go on their way.", "You get
away.").

## FLEE-1 (2026-10-08): fleeing a fight, as the original game did

Fleeing follows the original manual. A party member flees by moving off the
edge of the battlefield (an arrow key from an open edge square; there is no
separate command). Faster than every conscious enemy, it gets away; as fast as
the fastest enemy, it has an even chance, and on a failure it must stay until
the fight ends; slower than any enemy, it cannot leave. Leaving an enemy's
reach provokes an opportunity attack as any move does. One who got away is out
of the fight and rejoins the party after it. When no party member is left on
the field and someone got away, the party has fled: everyone left on the field
is lost for good (dead and out of the party), the treasure stays, and the
original script receives its "fled" result (129; a party wiped out is 128, as
the original engine wrote them; corrected on 2026-10-22, docs/audits/podol-plaza.md).
Experience comes from the monsters the party killed (the user's ruling): a
flight earns the experience of those it killed, and members who fled share
the experience of a fight the rest went on to win. This is the SRD's rule
only: under the original rules a flight from Pool of Radiance's fights earns
nothing, as the original pays experience only for a fight won (postcbt.pas,
DetermineCombatResults; 2026-11-30).

The user added a **Flee** button beside End turn (not in the original): it
hands every party member to the game AI until the fight ends. A member who can
flee (no conscious enemy is faster and it has not failed a flight) runs for
the nearest open edge, around walls and Dashing when it must, whatever
opportunity attacks it provokes, and steps off; the rest fight on as the AI
would. Keys and clicks no longer act for the party; the prompt says "Your party
is fleeing." Once no member on the field can still flee (each has failed a
flight or is outpaced), the player takes the party back and the prompt says
"No one else can get away. Your party fights on." (the user, 2026-10-09).

## MORALE-1 (2026-10-09): monster morale, as the original game had it

Monsters check morale at the start of each of their turns, following the Gold
Box engine (read from the original data, the Curse of the Azure Bonds engine
reimplementation as reference, and the original's own messages; no code
copied). The encounter's morale is what the original script stores in `0x6DC6`
before COMBAT (0 to 101 across the game, mostly 50 to 100; 100 never breaks). A creature's own
morale is its record byte `0x84` (`(byte & 0x7F) * 2` from `0x80` up; above
102 it has none): most Pool of Radiance monsters have none, and nine never
break. A creature with its own morale holds while it has lost no more of its
Hit Points, in percent, than that morale; otherwise it holds while its side
keeps at least 100 less the encounter's morale percent of its Hit Points
(rounded down to 5). Broken, it flees in panic when no living opponent is
faster: it runs for an edge away from the party and off the field by the same
rule as the party (FLEE-1), and may rally on a later turn; one that cannot get
away charges (MORALE-2).
When an opponent is faster, a creature with Intelligence above 5 surrenders,
leaving the fight counted as defeated; a witless one fights on. A monster that
gets away is worth neither experience nor treasure; the fight is won when none
is left on the field. Hovering a panicked monster lists "Fleeing in panic"
among its conditions (the user, 2026-10-09). Not adopted: Curse's
Bless/Curse/charm morale modifiers
(unconfirmed for Pool) and morale for allied NPCs (ours are player-controlled).



## MORALE-2 (2026-11-01): a broken monster that cannot get away charges in panic

No fight stands still (the user, 2026-11-01). A monster fleeing in panic tries to
get off the field, by the even chance of MORALE-1, once each turn; a failed try ends
its movement for that turn. When it has failed for two turns, or when two of its
turns pass with the edge no nearer because it is walled in, it charges in panic until
it rallies or falls. It runs at the nearest enemy, however far and whether or not it
perceives one, and:

- attacks a random creature in reach, friend or foe, as a Confused creature does;
- has Disadvantage on its attack rolls, and attack rolls against it have Advantage;
- has no Bonus Actions or Reactions, and casts no spells and uses no items.

It does not roll Confusion's d10: a turn spent standing about would leave the fight
as it was. The Disadvantage and Advantage are our choice of the debuffs the user
asked for.

## QUICK-1 (2026-10-09): Quick combat, as the original game had it

The original let the computer play any party member in combat (Quick), and
kept playing it in later fights until the player took over; a key set the
whole party to Quick, Space while the computer was moving a member returned
every member to the player, and a Magic toggle decided whether Quick members
cast spells (read from the original manual and cluebook; no text copied).
OpenGoldBox follows it, with the layout the user approved on 2026-10-09:

- On a member's turn, **Quick** (beside Flee) hands it to the computer at once.
  Q puts the whole party on Quick.
- While the computer plays a member, its action controls are hidden, **Take
  control** stands where End turn does and the prompt says so; Take control
  or Space returns every member to the player. The highlight follows the
  member acting. Each Quick member's card carries a gold QUICK tag.
- **Quick magic** (Off unless switched on with M, as the original's Magic
  appears to start) decides whether the computer casts spells, cantrips
  included, for Quick members; the button shows while the computer plays,
  where Flee stands, and M works on any turn.
- The campaign party keeps who is on Quick and Quick magic between fights and
  in saves (campaign format 25). Since 2026-11-07 a fight's end returns every
  member to the player unless the Options screen's Keep Quick after a fight
  is on (the user's choice; [DEVIATIONS](DEVIATIONS.md)); Quick magic stays
  as set. The computer plays a Quick member as the
  automated demo policy does, described in [AI.md](AI.md).

## PLACE-1 (2026-10-10): starting positions, as the original game had them

The user chose (2026-10-10) to start every scripted fight with the monsters
placed as the original Gold Box engine placed them, instead of the authored
stand-in that always stood them one exploration square ahead of the party. The
rules were read from the Curse of the Azure Bonds engine reimplementation (coab)
as reference; Pool of Radiance's START.EXE carries the same placement tables. No
code was copied.

- The encounter distance is the script's. SETUP MONSTER and ENCOUNTER MENU set
  it to their maximum, but no further than the party can see ahead (at most two
  squares, stopping at a wall or door); APPROACH and Advance bring it one square
  closer, and COMBAT caps it by the view ahead once more. The approaching
  monster's picture and the menu follow the same distance.
- Each side is one group facing the other, standing in the back half of its
  exploration square: the party in its own square, the monsters in the square
  that many squares ahead. At distance 0 they share the party's square and the
  two front ranks touch.
- A group forms ranks from its front centre backwards, each rank filling
  outwards from the centre, alternately to the group's right and left. The first
  rank holds half the group (rounded up); later ranks run to the square's edge.
  A party facing east or west leaves the rank behind its first empty when it has
  a square to spill into. Obstacles and taken squares are skipped.
- A group too big for its square spills into the square behind it, then into
  the squares to its sides, each filled from the edge it shares with the
  group's square. A solid wall (a doorway is not one) closes a square off. The
  groups never surround each other.
- Where the original found no room at all for a monster, it left the monster
  out, and the user chose (2026-10-10) to do the same. A monster left out never
  fights: it gives no experience or treasure, and the band's morale counts only
  the monsters that fight. It is not held back for later; whether the band
  meets the party again is the script's, as for any fight. The original could
  leave out a whole band and start an empty fight that the party won at once
  for nothing; OpenGoldBox keeps the band's first monster instead, on the nearest
  free square the party can reach. A party member with no room takes that
  nearest free square too.
- Checked against the running original with the
  [DOS probe](../dev_tools/dos_probe/README.md#dos-probe-findings) (2026-10-24): the
  squares match in sixteen Slums fights of 1 to 30 monsters.

## START-1 (2026-10-11): starting gold, as the original game gave it

The user chose (2026-10-11) that player characters start with gold and buy
their starting equipment, as in Pool of Radiance, instead of receiving the SRD
class and background equipment packages or their gold alternatives.

- A newly created character gets 3d6 × 10 gp (30 to 180 gp), the range the
  original manual gives for every class. It is rolled together with the ability
  scores, so rerolling all six rolls the gold again. It replaces the flat 250 gp
  the party preview used to grant.
- The original's START.EXE also holds AD&D's per-class starting-money dice
  (Cleric and Druid 3d6, Fighter, Paladin, Ranger and Monk 5d4, Thief 2d6,
  Magic-User 2d4, each × 10 gp); the coab reimplementation of the next Gold Box
  game keeps the same table unused. Its use in Pool of Radiance was not
  confirmed, and four SRD classes have no original counterpart, so the user
  chose the manual's single 3d6 × 10 for everyone.
- Gear comes from the shops at the original prices; the SRD's starting
  packages and their 50 gp background alternative are not granted.
- The Character Pool's ready-made characters follow the same rule, since the
  original game had only the characters a player created (2026-10-12): each
  brings 3d6 x 10 gp, rolled from the party's saved random state when it joins,
  and no equipment. The combat demo and the campaign simulator still give their
  parties a class kit so they can fight at once.

## GUIDE-1 (2026-10-12): Guidance restored

Clerics owe more cantrips than the three DM-1 and DM-3 left them (Sacred Flame,
Spare the Dying and Resistance): four at level 4, and a Thaumaturge one more.
The user restored Guidance, the cut cantrip with a use in this game.

- SRD 5.2.1 (p. 138): an Action, touch, Concentration up to 1 minute; the
  creature adds 1d4 to ability checks with the chosen skill.
- In a fight it is offered, like Resistance (CLASS-7), once for each skill the
  game checks there: "Guidance: Athletics" (escaping Ensnaring Strike, Entangle
  and Web) and "Guidance: Medicine" (stabilizing a dying creature). The 1d4 is
  rolled with the check and logged.
- It is a Cleric and Druid cantrip, so Blessed and Druidic Warriors may learn
  it too. A level-four Thaumaturge still has one cantrip choice left pending.
- Bashing or picking a locked door, the other checks the game makes, happen
  outside combat at the door menu. The user chose (2026-10-12) to keep
  Guidance to fights; the door menu does not offer it.

## SACRED-1 (2026-10-12): Sacred Weapon's damage is the player's choice

SRD 5.2.1 lets the Paladin deal the weapon's own damage or Radiant on each hit.
The game used to choose Radiant only when the target resisted the weapon's type
more, reading resistances the player cannot see. The user chose instead that
the player picks when imbuing the weapon: the A cycle offers "Sacred Weapon"
(the weapon's own damage) and "Sacred Weapon (Radiant)", and the choice holds
for its 10 minutes. The party's computer-played members take the weapon's own
damage.


## DEAF-1 (2026-10-13): Blindness/Deafness without Deafness

Deafened makes a creature fail ability checks that need hearing (SRD 5.2.1
p. 178). Nothing in this game asks for hearing, so the Deafness option would
do nothing. The user agreed to drop it, as
[DM-3](#dm-3-2026-10-04-spells-a-crpg-cannot-use) dropped spells with nothing
to act on: Blindness/Deafness always blinds. The SRD gives the spell no early
dismissal, and its extra targets from higher slots arrive with level-three
slots at character level 5 ([#176](https://github.com/stdarg/OpenGoldBox/issues/176)).

## SPLIT-1 (2026-10-13): aiming darts and rays

The user approved, from screenshots of the real combat screen, aiming Magic
Missile's darts and Scorching Ray's rays one click at a time
([#42](https://github.com/stdarg/OpenGoldBox/issues/42)). It extends
[CLASS-2](#class-2-2026-10-04-choosing-several-targets): each click on a foe
aims the next dart or ray, the same foe again if wanted; the spell is cast once
all are aimed (Cast spell stays greyed out until then); Escape cancels for
nothing. Only foes the spell could hit alone are offered. Each foe takes its
darts as one simultaneous hit, with one Shield question; rays are separate
attacks in the order aimed. A ray aimed at a foe already down turns to the
next aimed foe still standing, else to the nearest foe it could have been aimed
at, and is lost only when there is none (the user's choice on 2026-10-14; the
SRD leaves it open; rules 0.6.173). A ray may also be aimed at a downed but
living creature, such as a party member at 0 Hit Points: each hit is a failed
death save (the user's choice on 2026-10-14, as the SRD allows; rules 0.6.174).
Darts and other attacks still pass over the downed, and the computer's casters
aim at standing foes first. The
battlefield does not mark aimed foes (the prompt lists them), and there is no
shortcut that sends the remaining darts at one foe.

## WILD-1 (2026-10-13): Wild Shape lasts until the fight ends

A departure from SRD 5.2.1, approved by the user for simplicity. The SRD's form
lasts hours equal to half the Druid level, but fights last minutes, and the
game offers Wild Shape only in fights. A form now ends when the fight ends
(victory, defeat or flight) and when its Druid flees the battlefield, as
Concentration does ([CLASS-2](#class-2-2026-10-04-choosing-several-targets));
it is never carried into the next fight. It still ends earlier on Leave Wild
Shape, another Wild Shape, 0 Hit Points, or a turn begun Incapacitated.

## BARD-1 (2026-10-13): Bardic Inspiration and Cutting Words without asking

Approved by the user, replacing the React/Decline question that both used to
ask. Asking after every failed roll interrupted play, and could not reach the
saves rolled outside a command, such as the repeated save at the end of a turn.
Both now apply on their own, and the combat log shows the die and its result:

- An inspired creature adds its die to the first failed attack roll, save or
  check that the die could turn into a success. A roll short by more than the
  die's sides keeps the die.
- A Lore Bard's Cutting Words subtracts the die from an enemy's attack roll
  that hit by less than the die's sides, so that it could miss. Only the first
  Bard able to react does so.

As with [AUTO-1](#auto-1-2026-09-30-automatic-choices-with-logging), neither
uses information the player lacks: the roll, its bonus and the target number
are already in the log.

## TOME-1 (2026-10-13): Pact of the Tome without rituals

Approved by the user. The SRD's Pact of the Tome grants three cantrips and two
level-1 spells with the Ritual tag. Every ritual spell was removed with DM-3 as
needing a Dungeon Master, so the two level-1 spells are any the game has, from
any class's list, none of which needs one. They are cast as prepared Warlock
spells with Pact Magic slots, as the cantrips are cast with Charisma; nothing
is cast as a ritual. The Book of Shadows as an object is not modeled.

## COVER-1 (2026-10-14): no half or three-quarters cover

The user decided that the game has no partial cover, as Pool of Radiance had
none. The battlefield knows open, difficult and blocking squares only: a wall
or obstacle between two creatures is total cover (no line of sight, so no
attack or targeted spell), and nothing grants half (+2) or three-quarters (+5)
cover to AC or Dexterity saves. Rules that refer to partial cover, such as
Sacred Flame ignoring it, have nothing to act on.

## HIDE-1 (2026-10-14): finding hidden creatures

SRD 5.2.1 leaves finding a hidden creature to the DM, apart from the Search
action. The user decided:

- **Passive Perception finds.** Whenever a hidden creature is in an enemy's
  clear view (line of sight, neither square Heavily Obscured, the enemy
  conscious and not Blinded), an enemy whose Passive Perception (10 + its
  Perception bonus) reaches the Stealth total finds it at once, without a
  roll. The Search action (a Wisdom (Perception) check against the Stealth
  total) finds each hidden enemy in the searcher's clear view.
- **Monsters never guess.** The AI does not target or approach a hidden
  creature; with no other enemy left it takes the Search action.
- **Any spell ends hiding.** Spells have no components (CLASS-11), so
  "casting a spell with a Verbal component" becomes casting any spell. An attack
  roll ends hiding as the SRD says, and so does a Breath Weapon (a sound louder
  than a whisper).

See [Hide](HIDE.md).

## ADAPT-1 (2026-10-14): Sorcerer and Ranger adaptations approved

The user approved five adaptations already in the game:

- **Empowered Spell:** the rerolled damage dice are chosen for the player: the
  lowest dice below their average, up to the Charisma modifier (at least one).
- **Careful Spell:** the protected allies are chosen for the player.
- **Hunter's Mark:** the free cast (Favored Enemy) is not offered while a
  living creature still carries the Ranger's mark; Move Hunter's Mark moves it.
- **Horde Breaker:** only the turn's first weapon target is excluded, not
  every creature attacked that turn.
- **Ensnaring Strike:** only the Restrained creature may try the Strength
  (Athletics) check to escape, not a creature beside it.

See [Sorcerer](SORCERER.md) and [Ranger](RANGER.md).

## DROW-1 (2026-10-14): no Drow lineage for now

The user decided not to offer the Drow elven lineage at this time. An Elf
chooses High Elf or Wood Elf. (The Drow's Dancing Lights was removed by DM-3,
its Darkvision matters only where the campaign marks dark areas, and only its
level-3 Faerie Fire would have had an effect.)

## HEROIC-1 (2026-10-14): Heroic Inspiration without asking

The user approved that a Human's Heroic Inspiration (Resourceful) is used
without asking, as Bardic Inspiration is (BARD-1): the first failed attack
roll, saving throw or ability check (escaping Restraints, hiding) that a 20
could turn into a success has its d20 rolled again, and the new roll stands;
the log says so. A Human gains it on finishing a Long Rest, so a new character
has none until its first. The new roll replaces the d20 that counted, also
under Advantage or Disadvantage. Repeated saves at the end of a turn and death
saves (made unconscious) do not use it.

Versatile (the same day): a Human picks an Origin feat other than its
background's on the race page; Skilled's three skills are checked there too,
and Magic Initiate's spells are chosen on the spell page. Skilled is offered
first, so it is the creator's suggestion.

## SPARK-1 (2026-10-14): Divine Spark always Radiant

The user decided that Divine Spark always deals Radiant damage to an enemy;
the SRD's choice of Necrotic is not offered. The game used to pick whichever
type the target took more of after its resistances, which the player cannot
see. This may change later (a choice in the A cycle, as True Strike offers).

## SKILL-1 (2026-10-14): no repeated skill picks

The user chose that a later skill list leaves out the skills the character
already has, as the level-4 Skilled feat already did, so no pick is wasted on
a repeat. Creation lists them in this order, each leaving out what comes
before: the background's two skills, Keen Senses, Skillful, Versatile's
Skilled, then the class's list. Rogue Expertise may take any of them.

- If the class's list has fewer skills left than it chooses (a Human Acolyte
  Cleric whose Skillful and Skilled took History, Medicine and Persuasion),
  it offers every skill not held instead, so creation can always finish.
- [Class skills](CLASS-SKILLS.md), [Species](SPECIES.md#choices-at-creation).

## INITIATE-1 (2026-10-14): Magic Initiate learns the cantrips left

The game has four Cleric cantrips (Guidance, Resistance, Sacred Flame and
Spare the Dying; DM-1 and DM-3 removed Light, Mending and Thaumaturgy). A Cleric
learns three at level 1, so an Acolyte Cleric's Magic Initiate (Cleric) has one
left of the two it should learn. The user agreed that it learns as many as
remain. Likewise, when the feat's picks are made first, a Thaumaturge's class
cantrips are the ones left. Either way the character knows every Cleric cantrip
in the game. The level-up lab, which filled every group to its full count,
could not make an Acolyte Cleric before this.

## CUT-1 (2026-10-14): Cutting Words against lethal damage

Cutting Words may also lessen a damage roll (SRD 5.2.1). As with attack rolls
and checks ([BARD-1](#bard-1-2026-10-13-bardic-inspiration-and-cutting-words-without-asking)),
the user chose that it is used without asking, and only when the roll would
drop a member of the Bard's side to 0 Hit Points and the d6 could keep it
standing. The damage roll is shown before it is dealt, as at a table, so the
choice reads nothing hidden. See [Bard](BARD.md#bardic-inspiration-and-cutting-words).

## AID-1 (2026-10-14): Aid in camp chooses its targets

Pool of Radiance asks for one target when a spell needs one, and never for
several: its group spells pick their own, as Bless affects every member not
in melee (Manual pp. 20, 23). The user chose (2026-10-14) to follow that, so
Aid cast from the Camp dialog picks its three targets as Prayer of Healing
picks its five: the members with the lowest Hit Point maximum who are not
already aided, the caster included. In a fight the player
still clicks Aid's targets ([CLASS-2](#class-2-2026-10-04-choosing-several-targets)).
See [Cleric](CLERIC.md#aid).

## LEVELS-1 (2026-10-14): levels 5–10

The user approved the [levels 5–10 plan](PROJECT-REFERENCE.md#levels-5-10): shared progression,
then Extra Attack, then the classes one at a time (Fighter, Barbarian, Rogue,
Monk, Paladin, Ranger, Cleric, Wizard, Sorcerer, Warlock, Bard, Druid). A
class's cap rises to 10 only when its features work. Decisions on the
[inventory](SRD-CONTENT-REFERENCE.md#levels-5-10-inventory):

- **Spell triage:** the proposed KEEP and CUT lists stand, and all nine
  UNSURE spells are kept, working as below.
- **Daylight** is cut, as Light was; Dispel Magic also ends Darkness.
- **Revivify and Raise Dead** need an offering of 300 gp × the revived
  character's level, paid from the party's money.
- **Long buffs** without Concentration (Death Ward) last into later fights, as
  Aid does; Concentration still ends with each fight.
- **Summoned and controlled creatures** (Giant Insect, Summon Dragon, Dominate
  Beast, Dominate Person, Animate Dead, Animate Objects) share one system: the
  creature acts right after its caster, controlled by the player.
- **Banishment:** an extraplanar creature banished for the full minute counts
  as defeated, for XP and loot.
- **Expertise:** the new picks at Rogue 6, Bard 9 and Ranger 9 are
  implemented, replacing SCOPE-2's "no further Expertise work" for them.
- **Reliable Talent** (Rogue 7) is implemented too, replacing SCOPE-2's cut.
- **Cunning Strike's Poison** is offered to a Rogue carrying a Poisoner's Kit
  (#233); the user decided on 2026-10-22 that carrying it is enough, with no
  tool proficiency. A Rogue's shop will sell it
  ([#271](https://github.com/stdarg/OpenGoldBox/issues/271)).
- **Supreme Sneak:** the game has no cover, so a Thief's Stealth Attack keeps
  it hidden whenever it is hidden.
- **Adrenaline Rush** is also offered in the Camp dialog's Cast / Use list
  (#34), besides the combat button.
- **Magic Circle** works both ways: cast in a fight over 10 rounds of
  Concentration, or in camp, where those creature types cannot interrupt the
  rest.
- **Tiny Hut:** a rest inside it cannot be interrupted.
- **Animate Objects:** every battlefield has enough loose debris; the caster
  animates as many objects as its spellcasting modifier.
- **Mislead:** a monster that cannot see the caster attacks the double as if
  it were the caster; the attack passes through, revealing it, and the monster
  ignores it after.
- **Reincarnate:** the species and its traits change, the player makes the new
  species' choices and may change the portrait; class, level, ability scores,
  other skills and items stay.
- **Telekinesis:** moves a creature along the ground only; object uses are
  left out. A creature driven into a wall takes damage (amount still open).
- **Plant Growth's Overgrowth** affects only battle squares that come from map
  squares open to the sky (the original's per-square interior flag; see
  [outdoor areas](OUTDOOR-AREAS.md)). The Scoured Lands are barren, with no
  Overgrowth, until Yarash is defeated.
- **Corpses** of fallen enemies are cleaned up when the fight ends, so
  Animate Dead raises them only during the fight. A dead party member keeps
  its time of death for Revivify and Raise Dead.
- **Indomitable** (Fighter 9) is used without asking, like Heroic Inspiration
  ([HEROIC-1](#heroic-1-2026-10-14-heroic-inspiration-without-asking)).
- **Faithful Hound** moves 50 feet, half again a human's 30 feet, rounded
  up; how it is moved is settled when the Wizard is built.
- **Slow's spell failure:** the user does not want a random 25% chance; a
  slowed caster's spells fail through a saving throw instead, settled by
  [LEVELS-5](#levels-5-2026-10-16-the-last-open-spells).

## CAP-1 (2026-10-14): the original Training Hall's limits

Pool of Radiance's manual (p. 6) says Phlan's Training Hall trains up to "8th
level fighter, 9th level thief, and 6th level cleric and magic-user". The
user chose to keep those limits. A character stops at its class group's
limit (the hall that trains it, [TRAINING-HALL](TRAINING-HALL.md)): Fighter,
Barbarian, Paladin and Ranger at 8; Rogue, Bard and Monk at 9; Cleric, Druid,
Wizard, Sorcerer and Warlock at 6. The rules still carry each class to its own
cap ([LEVELS-1](#levels-1-2026-10-14-levels-510)); this limits the campaign,
in place of [SCOPE-1](#scope-1-2026-09-30-level-cap-deferrals-and-rare-situations)'s
playable cap of 15. [LEVELS-2](#levels-2-2026-10-15-level-cap-15) replaces the
three limits with level 15 for every class.

## LEVELS-2 (2026-10-15): level cap 15

The user raised the level cap to 15 for every class: each class is built to
15 (the facts are in the [levels 11–15 inventory](SRD-CONTENT-REFERENCE.md#levels-11-15-inventory)).
The Training Hall trains every class to 15, the game's maximum, in place of
[CAP-1](#cap-1-2026-10-14-the-original-training-halls-limits)'s three limits.
At first the hall stopped at 10; the user then set the game's maximum at 15.
A class reaches only the levels whose features are built, so a class still
being built stops at its own cap until its work is done. Decisions taken with
it:

- **Empowered Strikes** (Monk 6): Unarmed Strikes always deal Force damage.
- **Stunning Strike** is also offered on Flurry of Blows.
- **Rolls:** a feature that changes a roll is used automatically when it can
  change the result, and the combat log shows it with the roll (Disciplined
  Survivor's Focus reroll, as Indomitable and Heroic Inspiration).
- **Improved Cunning Strike** (Rogue 11): the A cycle offers each pair of
  Cunning Strike effects the Sneak Attack dice can pay for, besides the single
  effects.
- **Heightened Focus** (Monk 10): Step of the Wind with Focus can carry an
  adjacent ally, offered as more A-cycle entries.
- **Use Magic Device** (Thief 13) is granted and waits for magic items
  ([#234](https://github.com/stdarg/OpenGoldBox/issues/234)), as Fast Hands does.
- **Aura of Protection** in the combat log: each save line names the aura's
  share of the bonus ("+ 5 (Aura of Protection +3)").
- **Revivify** reaches 10 feet, the adjacent square and one more (the
  original's squares are 10 feet, see [DEVIATIONS](DEVIATIONS.md#rules-and-combat)),
  in place of the SRD's touch. It is cast in a fight, or in camp right after
  one while the death is less than a minute old.
- **Magic Circle**: one A-cycle entry per creature type, aimed at a square,
  standing after 10 rounds of Concentration; in camp, the same choice from
  the Cast / Use list wards the rest.
- **Remove Curse** is built now; Hex is its curse until others come.
- **Smite of Protection** (Devotion 15): the game has no cover (COVER-1), so
  in place of Half Cover the Paladin and its allies in the Aura of Protection
  gain what Half Cover gives: +2 AC and +2 to Dexterity saves, until the start
  of the Paladin's next turn.
- **Controlled creatures** come with the Ranger: LEVELS-1's shared system for
  summoned and controlled creatures arrives with Dominate Beast (Ranger 13),
  and the Druid builds on it. The Ranger's Conjure Animals and Conjure
  Woodland Beings conjure spirits that only deal damage around a point or the
  caster, not creatures.
- **Superior Hunter's Prey** (Ranger 11): the second creature is picked by
  click, as Horde Breaker's is. **Superior Hunter's Defense** (Ranger 15) is a
  React/Decline prompt when the Ranger takes damage, as Uncanny Dodge is.
- **Ranger prepared spells** follow the SRD table (p. 58), 5 at level 4.
- **Expertise** at Rogue 6, Bard 9 and Ranger 9 stands as LEVELS-1 decided.

## LEVELS-4 (2026-10-16): Wizard spells, Antimagic Field and summons

The user answered the questions the Wizard's levels 5–8 raised:

- **Faithful Hound:** a Magic action moves it up to 50 feet (LEVELS-1) beside
  an enemy the Wizard can see; it bites at the start of the Wizard's turns
  and cannot be harmed.
- **Conjure Minor Elementals:** the extra damage type is chosen once, when the
  spell is cast (one entry per type, as Protection from Energy has); the SRD
  chooses it at each hit.
- **Antimagic Field** stops every spell and every Magic action in it, and
  magic items do not work there.
- **Polymorph:** creature stat blocks carry no Challenge Rating, so the limit
  to a Beast no stronger than the creature is not checked.
- **Summoned creatures** (Summon Dragon's Draconic Spirit, Animate Objects'
  objects, Mislead's double) join the fight as new combatants that act right
  after their caster, controlled by the player (LEVELS-1), drawn with the
  closest existing art (the game's dragon for the spirit).
- **Confirmed:** Confusion's wandering provokes no Opportunity Attacks; Wall of
  Fire hides creatures in it as fog does without blocking sight beyond it;
  Divine Word, Holy Aura and Conjure Celestial choose foes or allies
  automatically; Fire Storm's cubes lie on a 10-foot grid.

## LEVELS-5 (2026-10-16): the last open spells

The user answered the questions left after every class reached level 15:

- **Slow:** the SRD gives no save for its spell failure, only a 25 percent
  chance for spells with a Somatic component. A slowed caster instead makes
  a Wisdom save, Slow's own save, against Slow's DC; on a failure the spell
  fails and its slot is spent. Slow's "creatures of your choice" are the
  caster's enemies in the Cube, up to six, the nearest to its centre first.
- **Summon Dragon:** one damage type chosen at the casting sets both the
  spirit's breath and the Resistance it shares; the SRD chooses them
  separately. The spirit wears Tyranthraxus's combat icon.
- **Wall of Force and Wall of Ice:** a creature in the wall's line is pushed
  to the nearest free square; the SRD lets the caster pick its side.
- **Befuddlement** lasts until the fight ends, with no 30-day saves.
- **Simulacrum:** the copy carries none of the original's gear, and it is
  repaired from the Camp dialog at any time, not only during a Long Rest.
- **Gift of the Protectors:** every party member counts as written in the
  Book of Shadows, which is not modeled (TOME-1).
- **One with Shadows** is cut: battle maps have no light levels.
- **Tsunami** is cast with an Action instead of in a minute, and its wall is
  10 feet thick instead of 50.
- **Reincarnate** reuses the character-creation species page for the new
  body, and takes the same offering as Raise Dead, 300 gp × the character's
  level. The SRD leaves its Hit Points open: the new body has all of them,
  without Raise Dead's penalty. A Human body whose Versatile feat is Magic
  Initiate picks its spells on the next page. A species skill the character
  built Expertise on stays with the new body, though the SRD takes the old
  species' traits away.

## LEVELS-3 (2026-10-15): the open decisions of levels 11–15

The user answered the [levels 11–15 inventory](SRD-CONTENT-REFERENCE.md#levels-11-15-inventory)'s
open decisions, with two questions the work on every class to 15 raised:

- **Walls** (Wind Wall; later Wall of Fire, Wall of Force, Wall of Stone, Wall
  of Ice, Wall of Thorns and Blade Barrier) are straight lines of squares
  centred on the aimed square. More A-cycle entries pick the direction:
  horizontal, vertical or either diagonal. A spell that allows a ring also
  gets a ring entry. The SRD lets the caster shape a wall freely.
- **Bard Expertise at level 2** is built too, replacing SCOPE-2's skip for it.
- **Costly components:** Resurrection takes the same offering as Raise Dead,
  300 gp × the revived character's level. Heroes' Feast, Forcecage, True
  Seeing and Simulacrum stay free, as CLASS-11 made components.
- **Animal Shapes** and the undead of Create Undead and Finger of Death end
  with the fight, as Wild Shape (WILD-1) and Animate Dead's corpses do.
- **Disintegrate:** Resurrection can revive a creature turned to dust; Raise
  Dead and Revivify cannot. The SRD needs level-9 magic, beyond the cap.
- **Dragon Wings** (Draconic Sorcerer 14): flight is cut, so while the wings
  are out the Sorcerer ignores Difficult Terrain and may move through
  enemies' squares, for the hour the wings last (once per Long Rest, or for 3
  Sorcery Points).
- **The UNSURE spells:** kept, working as below; Clone is cut.
  - **Contingency:** the stored spell fires on a trigger picked from a fixed
    menu (dropping to half Hit Points, a fight starting, dropping to 0).
  - **Magic Jar:** works as Dominate Person on a Humanoid while the caster's
    body lies helpless on the battlefield.
  - **Word of Recall:** the party returns from anywhere to a temple in New
    Phlan prepared earlier with the spell.
  - **Teleport:** fast travel, without mishaps, to towns and areas the party
    has visited.
  - **Reverse Gravity:** falling damage on the PUSH-1 scale; lifted creatures
    are out of melee reach until it ends, then take falling damage again.
  - **Simulacrum:** a lasting copy of a Beast or Humanoid with half its Hit
    Points that joins the party as a controlled creature.
  - **Tsunami:** a wall of water that moves across the battlefield, with
    Strength saves, damage and a push each round.
- **Fire Storm** is aimed cube by cube: the player clicks up to ten 10-foot
  cubes, each touching another, then casts, as the SRD lets the caster
  arrange them.
- **Create Undead** works at any hour: the SRD's night-only limit is dropped.
- **Word of Recall** is cast outside fights, from the Camp dialog's Cast / Use
  list, and takes the whole party back to the prepared temple; the SRD takes
  the caster and five others.

## PUSH-1 (2026-10-14): pushed into a wall

The SRD gives no damage for a push that a wall stops. The user approved one,
on the scale of the SRD's falling damage: a creature pushed into a wall, an
obstacle or another creature takes 1d6 Bludgeoning damage for each 10 feet, or
part of it, the push could not cover, up to 3d6. It applies to every push in
the game: Thunderwave, Repelling Blast, Gust of Wind, the Open Hand's push,
the Push mastery (when the creature is pushed as far as it can go) and, when
built, Telekinesis. The battlefield's edge is open ground, not a wall.

## MAGIC-1 (2026-10-17): the original's enchanted weapons and armor

The user chose how the original's enchanted weapons, armor and shields
([MAGIC_ITEMS.md](MAGIC_ITEMS.md#weapons), issue
[#261](https://github.com/stdarg/OpenGoldBox/issues/261)) work:

- **+N as the original has it.** A weapon's bonus adds to its attack and
  damage rolls; armor's and a shield's add to Armor Class. The original's +4
  and +5 items (Tyranthraxus's Long Sword +5, the buccaneer captain's Long
  Sword +4, the Leather Armor +4 in Kovel Mansion) keep their bonus, although
  SRD 5.2.1 stops at +3.
- **Long Sword +2 Flame Tongue** works as the SRD's Flame Tongue on top of its
  +2: a Bonus Action lights or douses the blade, and while lit it deals an
  extra 2d6 Fire damage on a hit. It needed attunement until 2026-10-20, when
  attunement left the game
  ([MAGIC-4](#magic-4-2026-10-20-no-attunement)).
- **Two-Handed Sword +1, +3 vs Undead** has +1, or +3 against an Undead
  target, to attack and damage rolls.
- **Cursed Broad Sword -2** follows the original: -2 to attack and damage
  rolls, and a character wielding it cannot put it down until Remove Curse is
  cast on them. Put down, it is lost: Remove Curse cast in camp takes it away
  at once, and cast in a fight, when the fight ends (the user, 2026-10-18).

## MAGIC-2 (2026-10-18): identifying magic items

The user chose how found magic items are identified (issue
[#262](https://github.com/stdarg/OpenGoldBox/issues/262),
[MAGIC_ITEMS.md](MAGIC_ITEMS.md#in-opengoldbox)):

- **Hidden names as the original has them.** Until it is identified, an item
  shows only the name words its record does not hide ("Long Sword", "Chain
  Mail", "Potion"). Its bonus and powers work regardless, and its numbers on
  the character sheet already count them. Since 2026-11-05 the name also says the item is
  magic: "Long Sword (unidentified magic)"
  ([EQUIP-1](#equip-1-2026-11-05-auto-equip-better-gear)).
- **The shop's ID**, 200 gp per item, as in the original. Any item can be
  submitted; one with nothing hidden still costs the fee.
- **The SRD's Identify spell** reveals one item's name. As CLASS-8 says, it
  needs no pearl. When any member can cast it, the inventory offers it on the
  selected item (the user, 2026-10-18), on every item, so the offer does not
  give away which items are magic.
- **A Cast menu** on the exploration screen casts spells and uses features
  outside combat, the same ones Camp's Cast / Use offers (the user,
  2026-10-18).
- **No Short Rest study.** The SRD's way of learning an item over a Short Rest
  is left out.
- **Detect Magic** can be cast in camp or at any time outside combat. For ten
  minutes of game time, item lists mark each magic item with "* ".
- **Flame Tongue unidentified.** Its wielder can light it before it is
  identified. (Attuning to it revealed its name until attunement left the game,
  [MAGIC-4](#magic-4-2026-10-20-no-attunement).)
- **Cursed items** give no warning before they are equipped. Once one is, the
  refusal to unequip it says that it is cursed.

## MAGIC-3 (2026-10-19): wands, potions and other charged items

The user chose how the original's charged and single-use items work (issue
[#263](https://github.com/stdarg/OpenGoldBox/issues/263),
[MAGIC_ITEMS.md](MAGIC_ITEMS.md#wands)):

- **SRD 5.2.1 effects, the original's charges.** Each item does what its SRD
  counterpart does, but keeps the charges or uses its record holds (a Wand of
  Magic Missiles has 20 to 67), and nothing recharges.
  - Wand of Magic Missiles: Magic Missile for each charge.
  - Wand of Lightning and Wand of Lightning Bolt: the SRD's Wand of Lightning
    Bolts, 8d6 Lightning in a line, Dexterity save DC 15 for half.
  - Wand of Paralyzation: the SRD's Wand of Paralysis, a Constitution save DC
    15 or Paralyzed for up to a minute, saving again at the end of each turn.
  - Potion of Healing: 2d4 + 2.
  - Potion Extra Healing: its three doses are three Potions of Greater Healing,
    4d4 + 4 each.
  - Potion of Speed: Haste for a minute, without Concentration.
  - Potion of Giant Strength: Strength 21 for an hour.
  - Dust of Disappearance: the party is Invisible for 2d4 minutes.
- **Necklace of Missiles** keeps its original name and its six missiles; each
  explodes as the SRD's Fireball, 8d6 Fire damage, Dexterity save DC 15 for
  half (the SRD's Necklace of Fireballs is the same item).
- **No attunement.** No wand or other charged item needs attunement; anyone
  can use them.
- **Javelin of Lightning** works as the SRD's: once a day its throw becomes a
  bolt of lightning, and the javelin is kept.
- **Empty items are gone.** A wand or potion disappears when its last charge or
  dose is used, as in the original.
- **Manual of Bodily Health**: +2 Constitution and +2 to its maximum, with Hit
  Points adjusted to match. It is read in camp from the inventory, without the
  SRD's 48 hours of study, and its magic is then spent.
- **Efreeti Bottle** stays the original's scripted quest item.
- **Using items.** Potions are drunk from the inventory, without equipping
  them, as a Bonus Action. A wand must be equipped, and using it takes the
  Magic action. A Thief's Fast Hands uses either as a Bonus Action.
- **Quick combat** follows the original: members on Quick always use their
  equipped magic items, whether or not Quick magic is on, when the item makes
  sense (an attack needs a target in range, healing needs a wounded ally, and
  an area effect is skipped when it could catch an ally). The full
  specification of the AI is [#266](https://github.com/stdarg/OpenGoldBox/issues/266).

## MAGIC-4 (2026-10-20): no attunement

The user decided that OpenGoldBox has no attunement at all (issue
[#264](https://github.com/stdarg/OpenGoldBox/issues/264)). This changes SRD 5.2.1,
where many magic items need a creature attuned to them and a creature is
attuned to at most three items:

- **No item needs attunement.** Every magic item works for whoever wields,
  wears or uses it, as in the original, which had no attunement.
- **No limit.** A character may use any number of magic items, within the
  slots each kind of item has.
- **Flame Tongue** lights for anyone who wields it, and a rest no longer
  reveals its name.
- **Use Magic Device** keeps only its charge rule; its fourth attunement slot
  has nothing to do.

## MAGIC-5 (2026-10-20): rings, bracers and other worn items

The user chose how the original's worn items
([MAGIC_ITEMS.md](MAGIC_ITEMS.md#rings-and-worn-items), issue
[#264](https://github.com/stdarg/OpenGoldBox/issues/264)) work:

- **Slots as the original has them.** A character wears two rings and one
  each of bracers, a cloak, gauntlets and a necklace. Worn items need no hand.
- **Ring of Protection +1 to +3** adds its bonus to Armor Class and to saving
  throws. Only the better of two counts, as in the original, and it stacks
  with magic armor, as in the SRD.
- **Bracers**, as the original's: Armor Class is 10 + the bracers' improvement
  + the Dexterity modifier, worn instead of armor (the better of the two
  counts), and a shield still adds. The nomad shaman's "Bracers AC 2" have the
  same improvement as AC 4 bracers, as in the original.
- **Cloak of Displacement**, as the original's: +2 Armor Class, and the first
  attack roll against the wearer in each fight misses. A natural 1 misses
  anyway and leaves the cloak's miss for a later attack.
- **Gauntlets of Ogre Power**, as the SRD's: Strength 19 unless it is higher.
- **Ring of Fire Resistance**, as the original's: ordinary fire (a Torch,
  Alchemist's Fire, burning oil) deals no damage; magical fire deals 2 less
  per damage die, but at least 1 per die, and saves against it gain +4.
- **Ring of Feather Falling** can be worn and does nothing, as in the original,
  which has no falls.
- **Cursed Necklace**, as the original's: -5 to Armor Class and to every saving
  throw. Once worn it cannot be taken off until Remove Curse; then it is lost,
  like the cursed sword (MAGIC-1).
- **The alignment-bound swords** the same research found wait for
  [#267](https://github.com/stdarg/OpenGoldBox/issues/267).

## MAGIC-6 (2026-10-20): spell scrolls

The user chose how the original's scrolls
([MAGIC_ITEMS.md](MAGIC_ITEMS.md#scrolls), issue
[#265](https://github.com/stdarg/OpenGoldBox/issues/265)) work:

- **Spells as SRD 5.2.1 spells.** Each of the original's 56 spells becomes an
  SRD spell: Restoration is Greater Restoration, Cause Disease is Contagion,
  Cure Blindness and Cure Disease are Lesser Restoration, Cause Blindness is
  Blindness, Detect Invisibility is See Invisibility, Spiritual Hammer is
  Spiritual Weapon, Enlarge and Reduce are Enlarge/Reduce, Curse is Bane, Cure
  and Cause Light Wounds are Cure and Inflict Wounds, Resist Fire and Resist
  Cold are Protection from Energy, Slow Poison is Protection from Poison,
  Prayer is Bless, Invisibility 10' Radius is Invisibility from a 3rd-level
  slot (two creatures), the 10' Radius protections are Magic Circle, and
  Strength is Enhance Ability for Strength. The others keep their names.
- **Stand-ins** for the five spells SRD 5.2.1 lacks, working as the original's:
  - **Friends**: cast in camp, 2d4 more Charisma for the caster, to at most
    25, for six minutes; the spokesman's Charisma sets the reaction to a parley.
  - **Read Magic**: cast in camp, it reveals the caster's scrolls.
  - **Find Traps**: cast in camp, it lasts 30 minutes. The original's trap
    scripts in Kovel Mansion and the Kobold Caves ask for it; until those areas
    run, it has nothing to find.
  - **Snake Charm**: the caster's current Hit Points are a pool, and each snake
    or scorpion, in turn order, whose Hit Points still fit is Incapacitated for
    the fight, its Hit Points leaving the pool; a hit slays one. No save.
  - **Protection From Normal Missiles**: for an hour, cast in camp or a fight
    on a creature within 5 feet, an attack from more than 5 feet away with a
    bow, crossbow or thrown weapon without magic misses.
  The stand-ins are on the class lists of the original's casters: Friends,
  Read Magic and Protection From Normal Missiles are Wizard spells, Find Traps
  and Snake Charm Cleric spells, which Wizards learn and copy and Clerics
  prepare (the user, 2026-10-20). Enhance Ability stays on no class list, as
  DM-1 removed it; only scrolls hold it.
- **Readers as the original's**: arcane scrolls (the original's magic-user
  scrolls) for Bards, Sorcerers, Warlocks and Wizards; divine scrolls (cleric
  scrolls) for Clerics, Druids, Paladins and Rangers (the user, 2026-10-20). A
  reader casts any spell
  on a scroll of its kind, whatever the spell's level, with no check, as in
  the original.
- **The SRD's scroll DC**: 13 for spells of level 1 or 2, 15 for 3 or 4, 17 for
  5 or 6; a spell attack adds the DC less 8.
- **Scrolls must be identified** (the shop's ID, Identify or Read Magic) before
  their spells can be read or copied.
- **Multi-spell scrolls stay one item**, as in the original; reading a spell
  erases only that spell, and an empty scroll is gone.
- **In a fight**, a scroll's spell is read from the Items menu, without
  equipping the scroll, with the spell's own casting time. Outside combat the
  inventory's Use opens the Cast menu with the scroll's spells that work
  outside combat.
- **Copying**: a Wizard copies an arcane scroll's spell of a level it can
  prepare into its spellbook, beyond the book's usual choices: 1000 gp and two
  hours for each spell level (the user, 2026-10-21; the SRD asks 50 gp). The
  gold is **Magic Ink**, a new item (the user, 2026-10-20). Each bottle has a
  level, from 1 to the highest spell level the game has (8), and costs 1000 gp
  a level; it serves a spell of its level or lower (the user, 2026-10-21). The
  general store sells every level until a magic shop does. Copying erases the spell from the scroll, as in the
  original.
- **Writing a scroll** (the user, 2026-10-21): any caster writes a scroll of
  one spell it can cast, in camp (the Camp dialog), with a bottle of Magic Ink
  of the spell's level or higher, in two hours a spell level, spending no
  spell slot. The SRD's scribing takes days and gold instead; the original
  had no scroll writing. No cantrip scrolls: ink has no level 0.
- **Use Magic Device** (Thief 13), as the SRD's: the Thief reads any scroll,
  with Intelligence as its spellcasting ability. A spell above level 1 needs an
  Intelligence (Arcana) check, DC 10 + the spell's level; on a failure the
  spell is lost from the scroll (the SRD's single-spell scroll disintegrates).
- **Quick members read scrolls** (the user, 2026-10-20), whether or not Quick
  magic is on, as they use their other magic items: a healing spell for a
  creature at half its Hit Points or lower, a spell at an enemy, an area only
  where no ally can be caught. Spells that help an ally otherwise wait for the
  player. Monsters carry no items into a fight yet
  ([#268](https://github.com/stdarg/OpenGoldBox/issues/268)).



## MAGIC-7 (2026-10-22): alignment-bound swords

The original binds three swords to an alignment: the Long Sword +2 in
Valhingen Graveyard's knight's tomb to Lawful Good (15 damage) and the two Long
Swords +3 behind the altar in Valjevo Castle SW to Lawful Evil (5 damage). A
wielder of another alignment who readied one lost it from the hand and took
magic damage. The user decided on 2026-10-22 (#267):

- **The original's damage**, as Force damage, each time a member of another
  alignment equips the sword, which stays in the pack.
- **Good or evil only**: the Lawful Good sword serves any Good member, the
  Lawful Evil swords any Evil member; a member Neutral on that half is burned.
- **Its note says so once identified**; until then it reads as its plain +N.
## AI-1 (2026-10-21): computer play, as the original game had it

How the computer plays monsters and Quick members is described in
[AI.md](AI.md); the user decided its open questions on 2026-10-21 (#266),
following the original Gold Box engine (read from coab; no code copied):

- **Targets**: a creature keeps attacking its target while it can reach it,
  otherwise an enemy at random, not the weakest.
- **Sight**: a creature that sees no enemy holds its ground until one comes
  into view, even when no one on the field sees anyone (the user,
  2026-10-21); a fight the computer plays alone then waits for the player. Since
  2026-10-31 a creature also hears enemies within 100 feet, walls or not.
- **Magic-users stay back**: an unarmored Wizard or Sorcerer, or a monster
  magic-user, never closes in.
- **Spells by priority**: the original's 1d7 roll over each spell's priority
  (1 to 7), the strongest first; area spells are cast where they catch no ally;
  a spell that needs Concentration waits while the caster holds one.
- **Ranged weapons**: with no enemy beside it, a creature shoots when its
  ranged weapon rates more than half its melee weapon (the original's rating,
  counting attacks a turn).
- **Healing** goes to the most wounded ally at half its Hit Points or lower,
  the same line for spells, features and items.
- **Shield** is cast only when +5 AC turns the hit into a miss; the prompt
  shows the attack's total and the AC to the player too.
- **A Champion's free move** is taken toward the enemy.
- **Flee mode** obeys Quick magic for members who cannot flee.
- **Features it had never used** (the user, 2026-10-21, #269): Light and Nick
  extra attacks follow the Attack action at the same target; a thrown weapon is
  rated and thrown as the original's were; Action Surge once the Action is
  spent with an enemy in view; a smite that costs a slot only on a Critical
  Hit, from the lowest slot; Steady Aim when it can attack without moving;
  Cunning Action's Dash or Adrenaline Rush when its target is out of reach even
  with all its movement; Disengage before running from an enemy beside it;
  Dodge instead of ending its turn with the Action unused beside an enemy;
  Breath Weapon and Dragon's Breath's exhale where they catch an enemy and no
  ally; Dragon's Breath cast as a helpful spell of priority 3; putting out
  flames at half Hit Points or lower; Wholeness of Body at half Hit Points or
  lower. Hide is left to the player.

## DIFF-1 (2026-10-21): difficulty, and monsters that use their items

The original had no difficulty setting: its Alter menu offers only Order, Drop,
Speed, Icon and Pics. The user decided on 2026-10-21 (#268):

- **Five levels**, easiest first: Easy, Normal, Hard, Nightmare, Infernal.
  Normal is the default. The setting is `[game] difficulty` in `settings.cfg`
  ([CONFIGURATION.md](CONFIGURATION.md)); the Settings screen will show it
  later. For now it decides only whether monsters use their items.
- **Monsters use their potions, wands and scrolls on Hard and above**, not on
  Normal and below. A monster brings the ones its original record carries into
  the fight and uses them by the same rules as Quick members (AI.md §5):
  healing at half its Hit Points or lower, Speed and Giant Strength on itself,
  a wand or scroll at an enemy. A monster needs no hand free for its wand.
  The original's monsters used their readied wands at every level and never a
  potion or scroll.
- **Only a monster that casts spells reads a scroll**, of either kind: a
  monster has no class list.
- **What a monster uses is gone from the loot**, as in the original: spent
  charges, drunk potions and read spells.

So far the one such monster the game meets is the Slums magic-user, whose
Wand of Magic Missiles it zaps on Hard.

## TEMPLE-1 (2026-10-22): temple services

The original's temples cast nine clerical spells for a price, the same at every
temple; only Cure Light Wounds was in the game, as Cure Wounds for 100 gp. The
user decided on 2026-10-22:

- **Each service casts an SRD 5.2.1 spell** under the original's name, as a
  temple cleric with Wisdom +3:

  | Service | Spell | Helps |
  |---|---|---|
  | Cure Light Wounds | Cure Wounds, level-1 slot (2d8 + 3) | a wounded living member |
  | Cure Serious Wounds | Cure Wounds, level-3 slot (6d8 + 3) | a wounded living member |
  | Cure Critical Wounds | Cure Wounds, level-5 slot (10d8 + 3) | a wounded living member |
  | Cure Blindness | Lesser Restoration | a Blinded member |
  | Cure Disease | Lesser Restoration | a member with Contagion's disease |
  | Neutralize Poison | Lesser Restoration | a Poisoned member, other than by disease |
  | Remove Curse | Remove Curse | a cursed member, or one holding a cursed item, which is lost |
  | Stone to Flesh | Greater Restoration | a Petrified member, or one turning to stone |
  | Raise Dead | Raise Dead (1 Hit Point, −4 to D20 Tests easing by 1 a Long Rest) | a member dead up to ten days, not turned to dust |
  | Resurrection | Resurrection (all its Hit Points) | a member Raise Dead cannot help |

- **The price is the whole cost**: Raise Dead's 5,500 gp includes the offering
  camp revival takes (300 gp × level).
- **Resurrection is offered only on Easy and Normal**, at 11,000 gp. On Hard
  and above, the Raise Dead list shows a member it cannot help with the reason,
  and the temple cannot bring that member back.
- **Prices come from the Shop & Temple Manager's files** in
  [`data/shops/`](../data/shops/README.md), which start at the original's
  prices; each temple's prices and **Offered** switches apply where its service
  opens. A temple the files do not name charges the original's prices.
- **The Heal list** works like the training hall's: choosing a service lists
  the members it would help, and choosing a member asks to confirm the price, as
  the original did. The party may buy several services before leaving.
- **The party's money is always pooled**, so the original's Take, Pool and
  Share commands are not needed (#232).

## PODOL-1 (2026-10-22): Podol Plaza

The user decided on 2026-10-22 how Podol Plaza's original events that SRD
5.2.1 or the engine cannot copy work
([audit](audits/podol-plaza.md)):

- **The Pitt's buccaneer** (MON1CHA 41, a 4th-level fighter in the original)
  is the SRD 5.2.1 **Pirate** (CR 1, 200 XP), so a single member of level 3-5
  can survive his duel. His Long Sword +1 and Chain Mail +1 are still the
  loot.
- **Wizard-locked doors** (door code 3): Knock always opens one; Bash and Pick
  need DC 35, where an ordinary lock is DC 15.
- **Robbery** takes coins only, as in Kuto's Well: the bribe (10%) and the
  drunken stupor (all coins) take no items.
- **The tavern free-for-all**: all its goblins, hobgoblins and ogres are
  ordinary enemies of the party; none fights on the party's side, as 21 of
  them did in the original (the audit then took them for berserk). This
  covers the SRD rules only: since 2026-11-30 the original rules field the
  21 on the party's side, as the original does, and under both rules they
  never break (morale 100).
- **The cancelled auction**: when no roaming group was rolled this visit, the
  crowd that attacks is a freshly rolled plaza group, not whatever group
  another area left behind.

## LOCK-1 (2026-10-24): Thieves' Tools double the chance to pick a lock

The user decided on 2026-10-24 that Thieves' Tools are not needed to pick a
lock, but double the chance. Tool proficiencies stay gone (DM-1), so any Rogue
can still pick a lock, as in the original.

- **Who picks:** each conscious Rogue in party order, as before, with a
  Dexterity (Sleight of Hand) check.
- **With Thieves' Tools:** the DC drops until twice as many d20 rolls (1 to 20)
  succeed, to at most all twenty. A Rogue with +2 who needs 13 (8 rolls) needs 5
  (16 rolls) with them; one who already succeeds on more than half the rolls
  always succeeds. The log names the tools and shows the lowered DC.
- A lock no roll can open (a wizard lock's DC 35 for most Rogues) stays shut.
- **The item:** SRD 5.2.1 Thieves' Tools, authored item 214, carried gear at
  25 gp. No shop sells it by default; the Shop & Temple Manager can add it
  ([#271](https://github.com/stdarg/OpenGoldBox/issues/271)).

## CADORNA-1 (2026-10-24): the Cadorna Textile House

The user decided on 2026-10-24 how the Cadorna Textile House's original
monsters and events that SRD 5.2.1 cannot copy work
([audit](audits/cadorna-textile-house.md)):

- **Monsters** are SRD 5.2.1 stat blocks: Skeleton, Zombie, Ghoul, Giant Frog,
  Giant Scorpion, Priest (Grishnak) and Tough (Skullcrusher as a foe). The
  original's monster stays the creature its art shows; only its numbers come
  from the stat block.
  - **Wight:** the SRD Wight with the original's 23 Hit Points (the SRD's has
    82). Life Drain as written: on a failed Constitution save it deals
    Necrotic damage and lowers the target's Hit Point maximum by as much until
    a Long Rest. A slain humanoid does not rise as a Zombie.
  - **Large Scorpion:** the Giant Scorpion's stat block with the original's
    10 Hit Points.
  - **Giant Scorpion:** two Claws, then the Sting with its Poison; the Claws'
    grapple is left out.
  - **Giant Frog:** its Bite, without the Grapple and Swallow.
  - **Grishnak** casts the Priest's spells: Spirit Guardians once a day and
    Divine Aid (Bless, Dispel Magic, Healing Word or Lesser Restoration) three
    times a day.
- **Sunlight Sensitivity:** every creature that has it keeps it (the Wight,
  and the Slums' and Kuto's Well's kobolds). It applies on a square open to
  the sky (the map's own interior flag, as for Plant Growth) during a fight by
  day, 06:00 to 17:59 on the campaign clock.
- **Skullcrusher as a companion:** a level-4 Fighter built from his record's
  scores (Strength 18, Dexterity 16, Constitution 18, Intelligence 10, Wisdom
  8, Charisma 12), unarmored and unarmed as found, played like any member.
- **Climbing the dry well:** a Rogue wearing no armor or Light armor climbs
  down with a Strength (Athletics) check against DC 15; anyone else falls, as
  in the original. The check's chance becomes the original's climbing chance,
  which the script rolls. The fall is the original's 15d6 Bludgeoning.
- **Cadorna's payment:** the clerk pays reward slot 18 (20 gems) for the
  family treasure brought back sealed. Corrected 2026-11-30: this is the
  original's own payment (the watch at New Phlan's west gate takes the box
  and sends the party to the clerk), not a change; the game's earlier
  shortcut, which marked it due on entering City Hall and could pay it
  twice, is gone.


## MENDOR-1 (2026-10-24): Mendor's Library

Claude chose these on 2026-10-24 while making the map playable area by area,
following CADORNA-1's precedents; they await the user's review
([audit](audits/mendors-library.md)):

- **Monsters** are SRD 5.2.1 stat blocks with the original's Hit Points, as
  the user chose for the Wight and the Large Scorpion:
  - **Spectre:** the Specter with 38 Hit Points (the SRD's has 22). Life Drain
    lowers the target's Hit Point maximum by the damage taken on every hit,
    until a Long Rest. It flies (Difficult Terrain does not slow it), moves
    through creatures and walls as through Difficult Terrain without stopping
    inside them, has its Resistances and Immunities, and Sunlight Sensitivity.
  - **Basilisk:** the Basilisk with 31 Hit Points (the SRD's has 52). Its
    Petrifying Gaze is a Bonus Action, Recharge 4-6: each other creature in a
    30-foot Cone makes a DC 12 Constitution save or is Restrained, and a
    second failure at the end of its next turn Petrifies it until Greater
    Restoration (or the temple's Stone to Flesh). The reflection clause is
    left out: no mirrors are carried.
  - **Mad Man as a foe:** the Guard (Spear, thrown 20/60) with 7 Hit Points.
- **Condition immunities** are kept: a creature immune to a condition shakes
  off any effect that imposes it (the Specter's Restrained, Prone and seven
  more).
- **The mad fighter as a companion:** a level-1 Fighter with his record's
  Strength 17 and 10 in every other score, unarmored and unarmed as found.
- **Script damage with a saving throw** (the original's `DAMAGE` to a random
  member): the original's save types become SRD saving throws (paralysis,
  poison or death and petrification: Constitution; rods, staves and wands and
  breath: Dexterity; spells: Wisdom) against DC 13 less the script's save
  bonus. A success avoids the damage, as in the original. Each call's damage
  type is chosen by what the text describes: the garden's green slime is Acid.
- **Look** runs the area's search with the original's search flag at 1, so
  finds that need searching (the jar, the buried book) are found by looking.

## SOKAL-1 (2026-10-24): Sokal Keep

Claude chose these on 2026-10-24 while making the map playable area by area;
they await the user's review ([audit](audits/sokal-keep.md)):

- **Monsters** keep the conversions already chosen for the same original
  records: the Slums' orcs and hobgoblins, and the Cadorna Textile House's
  Skeleton, Zombie, Giant Frog and Giant Scorpion. **Ferran Martinez**, whose
  record matches the Spectre's, is the Specter with 38 Hit Points
  (MENDOR-1).
- **The elf's scroll** shows its three words translated (LUX, SAMOSUD,
  SHESTNI), where the original showed elvish runes for the box's code wheel to
  translate: the remake has no code wheel. The same holds wherever a script
  shows runes.

## OVERLAND-1 (2026-10-24): the wilderness map

Claude chose these on 2026-10-24 while making the map playable area by area;
they await the user's review ([audit](audits/central-wilderness.md)):

- **The wilderness map** follows the original: its grid and tiles from the
  user's START.EXE and SQRPACI, eight directions, half a day a step, the
  original's impassable squares and the poisoned rivers. The three movement
  buttons step west, north and east there, and the arrow keys, Home, Page Up,
  End and Page Down (or the keypad) step in all eight directions.
- **Its fights** are on the field the original grows from the terrain under
  the party, facing the step ([PLACE-2](#place-2-2026-10-25-wilderness-fights-face-the-step)).
- **Monsters** keep the original's Hit Points on SRD stat blocks, as in
  MENDOR-1: the Drider (with Magic of the Spider Queen and Web Walker), the
  Stirge (its Proboscis attaches and drains; a creature next to it pulls it
  off with an action), the Bandit for bandits, nomads and merchants, and the
  Bandit Captain for their aides, without its Pistol as for Norris the Gray
  (with its Parry since 2026-10-25). Mutant lizard men are the Lizardfolk with their 18 Hit Points.
- **The displacer beast**, which SRD 5.2.1 lacks, keeps its art and name on
  the Owlbear's stat block (two Rends, CR 3), the nearest in strength to the
  original's.

## KOVEL-1 (2026-10-24): Kovel Mansion

Claude chose these on 2026-10-24 while making the map playable area by area;
they await the user's review ([audit](audits/kovel-mansion.md)):

- **Thief skills the scripts roll.** Where Kovel Mansion's lock and traps roll
  the original's thief skills (picking locks, finding and removing traps), the
  chance is a conscious Rogue's DC 15 Dexterity (Sleight of Hand) check,
  doubled with Thieves' Tools, as for locked doors (LOCK-1); anyone else has
  none, as the original's non-thieves had none.
- **Find Traps** in effect is the original's magic that sees a trap.
- **Cast Knock** on a locked cabinet needs a member who can cast Knock, and
  spends it. The original's spell check looked only at the first member's
  memorized spells, by a slip in its code (`eclvm.pas` EclSpell); every member
  is checked here (the user's choice, 2026-11-08).
- **Traps that hurt the whole party** roll each member's damage and saving
  throw (Constitution, DC 13, as MENDOR-1's) on their own. The original rolled
  the damage once for everyone.
- **The thieves** keep the original's Hit Points on SRD stat blocks, as in
  MENDOR-1: a 1st-level thief is the Bandit (4 Hit Points) and a 6th-level
  thief the Spy (28 Hit Points), with its Cunning Action and poisoned blades.

## BANE-1 (2026-10-24): the Temple of Bane

Claude chose these on 2026-10-24 while making the map playable area by area;
they await the user's review ([audit](audits/temple-of-bane.md)):

- **Dirten** joins as a level-5 Cleric with his record's scores, an
  Acolyte, wearing a Chain Shirt for his chain armor: SRD Clerics are not
  trained in Chain Mail, and without training he could not cast. He carries
  his Mace.
- **The half-orc cleric** is the SRD Priest with the original's 25 Hit
  Points, as Grishnak is; the orc archers are the Orc shooting a Shortbow;
  the Ogre Leader is the Ogre, with a leader's double experience.

## NOMAD-1 (2026-10-24): the nomad camp

Claude chose these on 2026-10-24 while making the map playable area by area;
they await the user's review ([audit](audits/nomad-camp.md)):

- **The nomads** keep the original's Hit Points on SRD stat blocks: Hassad is
  the Warrior Veteran, his guards the Bandit Captain, the shaman the Slums
  magic-user's Wizard profile at level 4 (the highest a creature row takes),
  and the nomads the Bandit. Hassad and his guards have their Parry since
  2026-10-25.
- **The script's clock:** when a script sets the hour, as the feast does,
  time moves on to it.
- **The lodging** opens the camp, as the original's camp menu did; its rest
  is broken when the script says the kobolds come.

## PYRAMID-1 (2026-10-24): the Pyramid

Claude chose these on 2026-10-24 while making the map playable area by area;
they await the user's review ([audit](audits/pyramid.md)):

- **Yarash** is the SRD Mage with the original's 27 Hit Points: three Arcane
  Bursts, Fireball and Invisibility twice a day, Cone of Cold once, Misty Step
  three times as a Bonus Action, and Protective Magic (Counterspell or Shield
  as a Reaction) three times a day since 2026-10-25 ([MONSTER-2](#monster-2-2026-10-25-legendary-actions-and-monster-riders)). The game has no
  Fly.
- **The minotaurs** are the Minotaur of Baphomet with 33 Hit Points and its
  Abyssal Glaive; its Gore with the charge is not modeled yet.
- **The souls Yarash keeps** keep the original's Hit Points: fighters as the
  Warrior Veteran, the cleric as the Priest Acolyte, the thieves as the Spy
  and Diane's elves as the level-4 Wizard profile.
- **Search mode** follows the original's Search command (the S key, and the
  Search button beside Cast since 2026-10-26): each step searches and takes
  ten minutes more.
- **The healed valley** opens its rivers; the original also recoloured 36
  valley tiles, which keep their art here for now.

## WEST-1 (2026-10-25): the western wilderness

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](audits/western-wilderness.md)):

- **Monsters** keep the original's Hit Points on SRD stat blocks. Where SRD
  5.2.1 has no such creature, the nearest in strength stands in under the
  original's name and art: quicklings as the Sprite, giant mantises on the
  Giant Scorpion's two Claws, thri-kreen as the Warrior Veteran.
- **Not modeled yet:** the Centaur Trooper's Trampling Charge. The Sprite's
  bow charmed until 2026-10-30, when the quicklings lost it, and the Ankheg sprays acid since 2026-10-25 ([MONSTER-2](#monster-2-2026-10-25-legendary-actions-and-monster-riders)); the computer
  casts no Invisibility, and the Ankheg's grapple is dropped with grappling
  (SCOPE-2).

## EAST-1 (2026-10-25): the eastern wilderness

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](audits/eastern-wilderness.md)):

- **Monsters** keep the original's Hit Points on SRD stat blocks: the
  Hippogriff, the Wyvern and the Phase Spider.
- **Not modeled yet:** the Phase Spider's Ethereal Jaunt and paralysing
  poison. The Hippogriff's Flyby and the Wyvern's poisoning Sting are modeled
  since 2026-10-25 ([MONSTER-2](#monster-2-2026-10-25-legendary-actions-and-monster-riders)).

## KOBOLD-1 (2026-10-25): the kobold caves

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](audits/kobold-caves.md)):

- **Princess Fatima** joins as a level-4 Fighter with her record's scores and
  gear.
- **The efreeti** is the SRD Efreeti with the original's 55 Hit Points and
  Magic Resistance (since 2026-10-25, [MONSTER-2](#monster-2-2026-10-25-legendary-actions-and-monster-riders)); the computer casts none of its
  spells.
- **A member robbed alone** (the pool) costs the party that member's share of
  its purse, since the party shares one; as for the whole party (Kuto's
  Well), only money is taken.
- **A fight of more than 56 monsters** takes the first 56.

## LIZARD-1 (2026-10-25): the lizard men's keep

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](audits/lizard-keep.md)):

- **Drythh** is the Lizardfolk with the original's 18 Hit Points, the row the
  Central Wilderness's mutant lizard men use.
- **The anti-magic shell** the entry announces is the original's spell ban
  (corrected 2026-11-30: the keep's script sets it as the party enters,
  ECL8:16 0x9BEE). In the keep and its lower level no one casts a spell in
  camp or uses an item, and in its fights no one casts a spell or uses a
  magic item, as if an Antimagic Field covered the battlefield. Leaving lifts
  it.

## GRAVE-1 (2026-10-25): Valhingen Graveyard

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](audits/valhingen-graveyard.md)):

- **Monsters** keep the original's Hit Points on SRD stat blocks: the Wraith;
  the Minotaur Skeleton for the giant skeleton; the Ogre Zombie, Medium, for
  the juju zombie, which the SRD lacks; the Mummy; the Vampire, with 15 Hit
  Points once its coffin is sanctified; and the Wolf.
- **The mystic** joins as a level-6 Wizard with his record's scores and his
  Ring of Protection +2.
- **Not modeled yet:** the Minotaur Skeleton's charging Gore. Since
  2026-10-25 the Mummy glares and its Rotting Fist curses (no Hit Points
  regained, the maximum 3d6 lower each day until Remove Curse, dust at 0); the
  Vampire charms (Recharge 5-6) and bites (a creature it has Charmed or that
  is Incapacitated or Restrained, as it cannot grapple: SCOPE-2) and has its
  Legendary Actions and Legendary Resistance; and the Wraith raises specters
  ([MONSTER-2](#monster-2-2026-10-25-legendary-actions-and-monster-riders)).
- **Samir Ahwahl** fights beside a party carrying his bottle as the computer
  plays him, as the original's quick fight did; the player does not command
  him.

## GATE-1 (2026-10-25): Stojanow Gate

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](audits/stojanow-gate.md)):

- **Monsters** keep the original's Hit Points on SRD stat blocks: the Hill
  Giant and the Ettin; the gate's magic-users, aides, fighter and bugbears
  reuse earlier areas' rows.
- **The Hill Giant's Trash Lob** poisons and **the Ettin's Morningstar**
  gives Disadvantage on the next attack roll since 2026-10-25; only the
  Ettin's Battleaxe knocks Prone
  ([MONSTER-2](#monster-2-2026-10-25-legendary-actions-and-monster-riders)).

## TOWN-1 (2026-10-25): Valjevo's old town

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](audits/valjevo-old-town.md)):

- **Monsters** keep the original's Hit Points on SRD stat blocks: the Fire
  Giant, and the temple's priest as the Temple of Bane's Priest.
- **Alignment** reaches the scripts in the original's order: the SRD's nine
  alignments map one to one.
- **The Fire Giant's Hammer Throw** pushes 15 feet and gives Disadvantage on
  the next attack roll since 2026-10-25
  ([MONSTER-2](#monster-2-2026-10-25-legendary-actions-and-monster-riders)).

## CASTLE-1 (2026-10-25): Valjevo Castle

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](audits/valjevo-castle.md)):

- **Tyranthraxus** possesses an ancient bronze dragon: the SRD Adult Bronze
  Dragon (the Ancient's breath would kill a party outright) with the
  original's 80 Hit Points, three Rends, and its Lightning Breath (a monster's
  `breath` row since 2026-10-25, Recharge 5-6).
- **Monsters** keep the original's Hit Points on SRD stat blocks: the Medusa;
  the Knight for the elite guards; the Warrior Veteran for the false
  Tyranthraxus; the nomad shaman's Wizard profile for Al-Hyam Dazid and
  Genheeris.
- **Genheeris** joins as a level-6 Wizard with his record's scores.
- **The victory** heals no one, as in the original (the user's choice,
  2026-11-08; from 2026-10-25 it restored every member, as Curse of the Azure
  Bonds's engine does, which was taken for the original's).
- **Since 2026-10-25** the Knight parries, the Medusa bites with its Snake
  Hair, and Tyranthraxus has the dragon's Repulsion Breath, Legendary Actions
  and Legendary Resistance
  ([MONSTER-2](#monster-2-2026-10-25-legendary-actions-and-monster-riders)).
  Of its spells only Guiding Bolt, through Guiding Light, does anything in a
  fight.
- **The trap door over the medusa** (the user, 2026-12-02): the member who
  looks down makes a Constitution saving throw against DC 13, the Medusa's
  own gaze, and on a failure is Petrified until Greater Restoration. The
  script's d20 is read against 13 less the member's Constitution save bonus
  (record byte 0x9B), so it plays as the original's petrification save does.

## SITES-1 (2026-10-25): the western wilderness sites

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](audits/western-sites.md)):

- **Monsters** keep the original's Hit Points on SRD stat blocks: the Pirate
  for the buccaneers, the Warrior Veteran for their mates, the Pirate Captain
  for their captain, the Guard for the outpost's guards and the Guard Captain
  for its commandant.
- **The Pirate Captain** has Captain's Charm, Riposte and the Rapier's
  Advantage since 2026-10-25
  ([MONSTER-2](#monster-2-2026-10-25-legendary-actions-and-monster-riders)).

## MONSTER-2 (2026-10-25): legendary actions and monster riders

The user asked on 2026-10-25 for Legendary Actions and for the missing
monster abilities, each easy to turn off. Claude chose how the computer uses
them; they await the user's review:

- **A switch for each ability:** an `off` row in `combat.rules` leaves out an
  ability's rows, for every creature (`off legendary`) or one
  (`off legendary vampire`); the [rules README](../data/rules/srd-5.2.1/README.md)
  lists the abilities it takes. The user chose on 2026-10-25 that they be game
  options: `settings.cfg`'s `[monsters]` section gives each ability the lowest
  difficulty it is on at, or `never` ([CONFIGURATION](CONFIGURATION.md)), and
  the game switches them off without changing the rules' identity, so saves
  still load.
- **Legendary Actions are off on Easy and Normal** and on from Hard, the
  user's choice on 2026-10-25 for Tyranthraxus; the vampire's follow the same
  option. The tests play with every ability on.
- **Legendary Actions** come one at a time right after each other creature's
  turn while a use is left, three a round, regained as the monster's own turn
  starts; neither monster fights in a lair, so neither gets a fourth. The
  computer prefers a Thunderclap that catches two enemies or more and none of
  its allies, then a strike at an enemy beside it (Pounce, Deathless Strike),
  then Beguile, then Guiding Light. It strikes without moving: the move is
  optional, and moving would draw Opportunity Attacks between turns. A turn
  that ends outside a command (a creature fleeing the field or dropping on its
  own turn) is followed by none.
- **Beguile** casts Command's Grovel, once a round. **Guiding Light** is the
  level-2 Guiding Bolt at +9: the stat block's DC 17 and +10 disagree, and the
  DC is kept.
- **Thunderclap** deals its 3d6 Thunder; its Deafened has nothing to act on
  (DEAF-1).
- **Repulsion Breath** replaces Tyranthraxus's third Rend when its Cone
  catches two enemies or more and none of his allies.
- **Legendary Resistance** is always used on a failed save while a use is
  left, three a day.
- **Captain's Charm** is the Pirate Captain's Bonus Action on the creature its
  Attack action targets, when it sees it within 30 feet.
- **Create Specter** raises any Humanoid corpse within 10 feet that died in
  the fight (the SRD's minute), as the SRD Specter with 22 Hit Points; the
  computer does it before attacking.
- **The Wyvern's Sting** poisons until the start of its next turn, as the SRD
  says; its Poisoned was not modeled before.
- **Protective Magic** casts Shield only when its +5 turns a hit into a miss,
  and Counterspell only on a spell of level 1 or higher, never a cantrip.
- **Magic Resistance** counts a spell while it is being cast; a lingering
  spell's area (Spirit Guardians, Moonbeam) gives no Advantage on later saves.
- **The Sprite's Enchanting Bow** charmed on every hit, no save, as the SRD
  says, until the quicklings lost it on 2026-10-30: the original's carry
  nothing, so they strike bare-handed with the Needle Sword's numbers.
- **Spells the computer never casts** (Invisibility, Wall of Fire, the
  efreeti's others) are left out of the stat blocks, as they would do nothing.


## RUSH-1 (2026-10-25): Adrenaline Rush outside combat

The user chose to let an Orc use Adrenaline Rush outside combat, from the Camp
dialog's Cast / Use list and the Cast menu. It takes no game time, spends a
use and gives Temporary Hit Points equal to the Proficiency Bonus, which last
until a Long Rest. An Orc who already has Temporary Hit Points chooses between
keeping them and taking the new ones; keeping them still spends the use. See
[Temporary HP](RECOVERY-GUIDE.md#temporary-hp).

## COST-1 (2026-10-25): costly components stay free

The user chose to keep Greater Restoration, Stoneskin and Magic Circle free,
although SRD 5.2.1 has each use up 100 gp of materials: [CLASS-11](#class-11-2026-10-06-no-spell-components)
removed spell components. Only the resurrection spells take an offering from
the party purse ([LEVELS-1](#levels-1-2026-10-14-levels-510)).

## PLACE-2 (2026-10-25): wilderness fights face the step

The DOS probe's wilderness experiment (dev_tools/dos_probe/README.md) showed that
the original faces a fight on the wilderness map the way the party stepped and
stands the monsters as at distance 2, whatever SETUP MONSTER asked; in ten
fights stepping north, east, south and west every combatant started where
[PLACE-1](#place-1-2026-10-10-starting-positions-as-the-original-game-had-them)'s
formation then puts it. OpenGoldBox now does the same; before, its wilderness
fights faced north at the script's distance. The probe could not make the
original step diagonally, so the user chose (2026-10-25) that a diagonal step
faces the direction to its left: north-east faces north, south-east east,
south-west south and north-west west.

## SAVE-1 (2026-10-25): save wherever exploration is idle

The user chose that a player saves the campaign from the party roster or
whenever exploration is idle, anywhere on the map, as the game has done since
2026-09-08 ([saves](SAVES.md)). This replaces the saving clause of Q5–7, which
allowed saves only while camping or at an inn. Saving during combat or an
unfinished event stays refused; combat checkpoints remain internal.

## FOOT-1 (2026-10-26): creatures fill the squares their art fills

The DOS probe (dev_tools/dos_probe/README.md) showed that the original fills
combat squares by a creature's art: byte 108 of its MONnCHA record names the
art's shape (1 one square, 2 two squares one above the other, 3 two side by
side, 4 two by two) and its occupancy map holds the creature on all of them.
The creature's position is the top-left square, and it moves with every square
together. The user chose (2026-10-26) to follow the original rather than the
SRD's Large 2 by 2 and Huge 3 by 3 spaces
([#45](https://github.com/stdarg/OpenGoldBox/issues/45)):

- **Every creature fills what its art fills.** Ogres, trolls, hill and fire
  giants, giant skeletons, ettins, minotaurs, efreet and gnolls fill two
  squares one above the other; displacer beasts, centaurs, driders,
  hippogriffs, ankhegs, giant mantises, tigers, giant snakes and lizards,
  wolves, basilisks, wild boars, phase spiders and the large and huge
  scorpions two side by side; Tyranthraxus and the wyvern two by two. The
  bugbear's art fills one. Gnolls, wolves, basilisks and boars are Medium in
  the SRD but still fill two squares, as in the original.
- **Every ogre fills two squares one above the other.** The ogre leader's
  record says one square, but its art stands as tall as the other ogres';
  the user chose (2026-10-29) that all ogres fill 1 by 2. The probe never
  staged an ogre leader.
- **Wild Shape and Polymorph forms and summoned creatures too.** The Beast
  forms (wolf, boar, giant lizard, giant snake, tiger) and Giant Insect fill
  two squares side by side; Summon Dragon's spirit two by two.
- **Fights start as the original placed them.** Each monster takes the first
  place in PLACE-1's order where all its squares are open and free; the probe
  found the original's starting squares and footprints for gnolls, trolls,
  basilisks, minotaurs and displacer beasts in 12 fights. The 2 by 2 footprint
  is the art's (48 by 48 pixels) and the record's; no probed fight held one.

The rules use the whole footprint: distance and reach run between the nearest
squares, so a creature beside either of a troll's squares can strike it and
leaving its reach provokes it; no one enters or stops on any of its squares;
an area that covers any of its squares catches it; sight runs from any of its
squares; and pushes, Telekinesis and teleports move or place every square.
Choices the original and the SRD leave open, made by OpenGoldBox:

- A step costs what its dearest square costs (Difficult Terrain under either
  square slows it).
- A creature whose new form fills more squares than it has room for takes the
  nearest space with room, staying put when it fits (approved by the user,
  2026-10-26).
- An area a creature casts or breathes starts from its square nearest the
  aim, and its range is measured from there; its emanations (Spirit
  Guardians and the like) centre on its top-left square.

## LIGHT-1 (2026-10-26): no dark areas

SCOPE-2 kept Darkvision and light only where the campaign marks dark areas.
The original has no light rules: "dark" appears only in the text of the two
wilderness cave lairs (GEO6:25, GEO8:27) and Skullcrusher's cell in the
Cadorna Textile House. The user chose (2026-10-26) to follow the original:
no area is dark, so Darkvision, Dim Light and a Torch's light have no effect,
and [#46](https://github.com/stdarg/OpenGoldBox/issues/46) is closed. Magical
Darkness and Fog Cloud still hide what they cover.

## MONSTER-3 (2026-10-28): the last monster abilities

The user asked on 2026-10-28 for the monster abilities MONSTER-2 left out.
Each is a game option, like MONSTER-2's ([CONFIGURATION](CONFIGURATION.md)),
on at every difficulty by default. Claude chose how the computer uses them;
they await the user's review:

- **A Ghoul's Claw** replaces its two Bites at a creature it can paralyze: a
  Constitution save (DC 10) or Paralyzed until the end of the target's next
  turn. Undead, elves and creatures immune to Paralyzed are bitten instead.
  The paralysis is no magic, so Freedom of Movement does not keep it off;
  Lesser Restoration and Restoring Touch end it.
- **A Minotaur's Gore** follows a charge: 20 feet straight at the target for
  the Minotaur Skeleton (2d8 more), 10 feet for the Minotaur of Baphomet (3d6
  more), and a Large or smaller target falls Prone. Without the run they
  Slam or swing the Abyssal Glaive, which deal more.
- **A Phase Spider's Bite** that drops a creature to 0 Hit Points leaves it
  Stable, and Poisoned and Paralyzed for an hour. Its **Ethereal Jaunt** is
  its Bonus Action after its attacks; it comes back as its next turn starts,
  which takes that turn's Bonus Action, so it then stays within reach until
  its following turn. It does not move on the Ethereal Plane first.
- **A Troll's Charge** is its Bonus Action toward an enemy in view, taken as
  the Orc's Aggressive is: "straight toward an enemy" is the computer's way
  of spending it, not enforced.
- **A Troll's Loathsome Limbs are left out:** the user decided on
  2026-10-29 that severed limbs never become monsters that fight. With them
  went the Exhaustion they gave the Troll; nothing in the game gives
  Exhaustion.
- **A Gnoll Warrior's Rampage**, once a day: dealing damage to a creature
  already Bloodied on its turn, it spends its Bonus Action on moving up to
  half its Speed and one Rend at once; the computer closes in to use it.
- **A Centaur Trooper's Trampling Charge** (Bonus Action, Recharge 5-6)
  follows its attacks when a straight run of up to its Speed tramples two
  enemies or more and no ally. The run passes through Medium or smaller
  creatures, draws no Opportunity Attacks and ends in an open square; each
  creature it enters makes a Strength save (DC 14) or takes 1d6 + 4
  Bludgeoning and falls Prone. The computer only charges in straight lines.

## MONSTER-4 (2026-10-28): monster abilities by difficulty

The user asked on 2026-10-28 for Claude's best guess of the difficulty each
monster ability is on from. Each stays a game option
([CONFIGURATION](CONFIGURATION.md)); these are the defaults:

- **From Hard:** Legendary Actions (the user's choice, MONSTER-2) and
  Legendary Resistance, which belongs with them.
- **From Normal**, so off on Easy: what takes a character out of the fight
  for long or leaves a harm that outlasts it, and what adds foes or keeps a
  monster out of reach. Petrifying Gaze, the Ghoul's Claw and the Phase
  Spider's venom; Life Drain, the draining hits and the Vampire's Bite
  (Hit Point maximum); the Rotting Fist's curse; Create Specter; Dreadful
  Glare, Captain's Charm and Enthralling Panache; Repulsion
  Breath, Trampling Charge, Rampage and Riposte; the Ethereal Jaunt; and the
  Mage's Protective Magic.
- **Always:** the rest, which are how a stat block fights rather than a
  setback for the party: Multiattack riders, breath weapons, Parry, Pack
  Tactics, Regeneration, Undead Fortitude, flying and the charges, and the
  weaknesses (Sunlight Sensitivity), which help the party.

Normal plays as before except that Legendary Resistance now waits for Hard
with the Legendary Actions.

## DIFF-2 (2026-11-02): each level changes the fights, not only the tactics

Smarter monsters alone hardly moved the party's wins, so the user decided on
2026-11-02 that a level also sets the monsters' number and strength. Normal plays as
before. The table is `monster_strengths` in `difficulty.h`, tuned with the AI lab for
the route's party of fight 26, played on Quick. The user first approved win rates of
97, as Normal is, 75, 60 and 45; on 2026-11-03 they chose a middle setting with fewer
fights the party cannot win (see the cap below), which wins about 97, 94, 81, 73 and
60%:

| | Easy | Normal | Hard | Nightmare | Infernal |
|---|---|---|---|---|---|
| Share of the encounter challenge | 60% | 100% | 175% | 200% | 225% |
| Creatures per living member | 1, one fewer overall | 1 | 1.5 | 2 | 2 |
| At most Normal's creatures times | 1 | 1 | 1.6 | 1.65 | 1.7 |
| Monster Hit Points | 60% | 100% | 240% | 280% | 320% |
| Monster weapon attack rolls | −2 | 0 | +2 | +3 | +4 |
| Monster morale | −30 | 0 | 0 | +15 | +30 |

- Monsters on the party's side are left alone. An encounter never grows beyond the
  original band, and morale that never breaks stays so.
- **Rewards are the same at every level** (the user): experience and treasure remain
  the original encounter's.
- **Easy's safety net** (the user): a flight always succeeds, from a fight or from
  an encounter's menu, even from a faster enemy; a member dead or down after a fight
  the party won gets back up with 1 Hit Point. Easy monsters already attack only
  standing characters.
- **Above Normal, a level comes on as the party grows** (Claude's decision): a party
  of average level 1 meets half the extra strength, and level 2 and up meets all of
  it, since a party that cannot win its first fights has no way to grow.
- **Small numbers, large Hit Points** (Claude's decision): larger fights left too
  many that the computer playing the party could not win, so the levels reach their
  win rates mostly through Hit Points.
- **Few fights the party cannot win** (the user, 2026-11-03): with the computer
  playing both sides, a fight is nearly always won or nearly always lost, and the
  ones lost were mostly small fights whose band let them double or triple. A fight
  now has at most the multiple of Normal's creatures in the table. Lower win rates
  only come with more such fights, so the user chose a middle setting over the
  first targets. Playing each fight with the party the route had by then, it won at
  most 1 of 8 tries in 16 of 219 fights on Infernal (34 before the cap), 4 on
  Nightmare and 2 on Hard. Not measured for a player, who can rest, choose spells
  and avoid fights.

## TELEPORT-1 (2026-10-29): Teleport to a map's central spot

LEVELS-3 kept Teleport as fast travel without mishaps to places the party has
visited. The user chose on 2026-10-29 how it works:

- **Cast anywhere outside fights**, from the Cast menu or the Camp dialog, by
  a Bard, Sorcerer or Wizard with a level-7 slot; it takes the whole party.
- **One known spot on each map**: each of the game's 29 maps, the several
  maps of one place (Valjevo Castle's quarters and tower, the Pyramid's two
  floors, Kuto's Well's plaza and catacombs) each with its own. The wilderness
  map has none.
- **Only maps the party has been on**; the spots are not marked on the map.
- The spot is the open square nearest the map's center with no event of its
  own, joined to the rest of the map ([teleport.h](../src/OpenGold.Core/include/opengold/teleport.h)).
  The map's own way in runs, as when the party walks in, and the party then
  stands on the spot, facing north.
- A refused Teleport spends nothing.

## SECRET-1 (2026-10-29): the Rogue's Shop and its secret door

The user chose on 2026-10-29 where the Rogue's Shop is and how the party gets
in ([#271](https://github.com/stdarg/OpenGoldBox/issues/271)):

- **The shop is New Phlan's (4,13)**, the back half of the inn whose front is
  (4,12). A wall closes it from the inn, and the inn's event no longer runs
  on (4,13).
- **Its way in is a secret door in its south wall**, from the alley at
  (4,14). Until found it is the wall it hides in.
- **Finding it** follows the original's search for its secret doors as Kuto's
  Well's and the kobold caves' scripts roll it (the Pyramid's give one more
  chance in six): after a step or a Look in the alley, each conscious member
  in party order (the original rolls for every living one) rolls a d6 and
  finds the door on a 1 while the party searches (Look, or a step in Search
  mode), an elf on a 1 or 2. Without searching only an elf can find it, on a
  1. The rolls stop at the first find and show in the log; SRD 5.2.1 has no
  half-elf.
- **The door is locked.** The "Locked." menu offers Pick, for a conscious
  Rogue as at every lock (DC 15, Thieves' Tools doubling the chance, LOCK-1),
  and Knock, but no Bash. A party with neither cannot get in.
- **Once found the door stays found, and once open it stays open**, in saves
  too.
- **The shop sells** Thieves' Tools (25 gp), the Poisoner's Kit (50 gp) and
  Basic Poison (100 gp), edited, with its shopkeeper's portrait, in the Shop &
  Temple Manager, which draws the shop's new wall and secret door. The game
  opens the shop itself when the party steps or looks on its square, and
  sells its items identified.
- **Its magic items**, at the SRD's prices (400 gp uncommon, half for an item
  used up):
  - **Magic Lock Picks** (50 gp), OpenGoldBox's own: a Rogue picking a lock
    with them has Advantage, and each Pick uses up a set.
  - The original's **Dagger +1, Short Sword +1 and Short Bow +1** (400 gp)
    and **Dust of Disappearance** (200 gp), sold from the item lists that
    hold them.
  - **Leather Armor +1** (4,000 gp, the SRD's price for Armor +1, which is
    rare): the armory's Leather Armor with +1, as no original list holds one.
  - A **Wand of Secrets** (400 gp): 3 charges. Used from the pack while
    exploring, a charge each time, it points out the hidden secret door or
    armed trap nearest the party within 60 feet, six of the map's ten-foot
    squares counted as the SRD counts squares.
    - **Doors:** the door is found. The wand knows the Rogue's Shop's door
      and the original's doors that scripts keep shut until found: the
      Pyramid's and the one in Kuto's Well's catacombs. The kobold caves'
      door is left out, as its script keeps it shut even once found.
    - **Traps** (the user, 2026-10-30): the original's traps whose scripts
      ask for Find Traps, Kovel Mansion's (its doorways, two cabinets, the
      caskets and the weapons) and the kobold caves' (the pit, the deadfall,
      the net and the spikes). On the trap's square its script sees the trap
      as Find Traps would ("YOUR MAGIC DETECTS A TRAP!"), and the party may
      avoid or disarm it. A trap counts as armed until its script records it
      sprung, disarmed or its treasure taken.
    - A spent wand stays in the pack, and each Long Rest, in place of the
      SRD's dawn (the user, 2026-10-30), gives it back 1d3 charges, up to 3.
    - Campaign format 43 saves the traps it pointed out.
  - **Boots of Elvenkind** and a **Cloak of Elvenkind** (400 gp): Advantage
    on Stealth checks; against the cloak's hidden wearer Passive Perception
    counts 5 less and a search rolls with Disadvantage.
  - A **Stone of Good Luck** (400 gp): +1 to ability checks, Initiative
    included, and saving throws, while it is anywhere in the member's pack
    (the user, 2026-10-30). A second stone adds nothing.
- `data/shops/locations.json` records the way in: the side of the secret
  door, the map's wall that draws it as a door once found, and the walls
  that close the square's other open sides.

## CLOSE-1 (2026-10-29): the last SRD choices

The final SRD reconciliation
([#185](https://github.com/stdarg/OpenGoldBox/issues/185)) found choices no
earlier decision covered. The user decided on 2026-10-29:

- **Find Steed and Faithful Steed** (Paladin 5) stay out of the game. The
  docs had cited SCOPE-1, which cut only the mounted Lance rules.
- **Gaze of Two Minds** (Warlock invocation) is not implemented: the whole
  party is always in view, so seeing through an ally's senses adds nothing.
- **The High Elf's cantrip** changes after a Long Rest, in the rest window
  with the other choices a rest can change.
- **Shillelagh's Force damage:** a "Melee attack (Force)" command, as the
  pact weapon offers its damage types.
- **Defeat when every party member is down**, even with none dead, stays.
- **Any target:** attacks and healing may target any creature, a party
  member or one at 0 Hit Points included. A hit on a downed creature within 5
  feet is a Critical Hit, as the SRD's Unconscious condition has it. Divine
  Spark splits into "Divine Spark", which heals, and "Divine Spark (Radiant)",
  which harms. The newly opened targets are offered after the others.
  (Changed 2026-11-01, by the user: the computer on Nightmare and Infernal no
  longer finishes a downed character first. It strikes one only when no standing
  enemy can be struck that turn, since downing the party ends the fight. See
  [AI.md](AI.md) section 2.)
- **Monsters, NPCs and Quick party members target by difficulty.** Above
  Normal they go after the weakest enemy, the one with the fewest Hit Points
  and then the lowest AC: on Hard once their own target drops, on Nightmare
  and Infernal at once, every creature turning on the same weakest enemy
  until it falls. On those two levels they also finish downed characters. The
  computer never attacks its own side or heals a foe.
- **`supported_features()`** is removed from the rules interface: nothing in
  the game read it, and its list had stopped matching the rules.

## CARRY-1 (2026-11-05): carrying capacity by weight

The user decided on 2026-11-05 that what a character can carry is limited by
weight and Strength, not by a count of items (the 16-item limit is gone):

- **Capacity** is the SRD's: Strength times 15 pounds. A Goliath's
  **Powerful Build** comes back and counts it one size larger, Strength times
  30 pounds.
- **Limit only.** Up to its capacity a character carries at full Speed; there
  is no slowdown below it, as the SRD has none. An item that would take a
  character past it is refused, in a shop, at a treasure and when buying, as
  the original refused an overloaded character.
- **Weights** are the SRD's for weapons, armor, shields and adventuring gear;
  an item the SRD gives no weight, such as a magic item, weighs what its
  original record says, ten coins to the pound. Coins weigh nothing (the
  2026-10-22 decision in [DEVIATIONS](DEVIATIONS.md#money)).

## EQUIP-1 (2026-11-05): auto-equip better gear

The user asked that a character put on gear better than what it wears when the
gear is gained, and decided on 2026-11-04 and 2026-11-05:

- **A setting**, "Automatically equip items better than currently equipped
  items", on the Options screen's Gameplay page, On by default. Any time a
  weapon, armor, shield or worn item reaches a character's pack (bought in a
  shop, or found as treasure), it goes on when it is better; what it replaces
  goes to the pack.
- **Weapons** are better when their expected damage over a round of attacks
  is higher: the chance to hit with the character's attack bonus for that
  weapon (proficiency counts toward it, it is not a condition), times the
  weapon's average damage with its magic, against Armor Class 13. Critical
  Hits, Extra Attack, Great Weapon Fighting, a Finesse weapon's Sneak Attack
  and the off-hand attack of two Light weapons count. Holding two weapons, a
  better one replaces the weaker.
- **Bows and crossbows** stay in the pack: a fight draws the carried one.
- **Armor and shields** are better when the character's Armor Class with them
  is higher. Armor or a shield the character is not trained with, and armor
  whose Strength the character lacks, stays in the pack; equipping by hand
  keeps the SRD's rules for them.
- **Worn items** (2026-11-07): rings, the necklace, bracers, cloaks,
  gauntlets and boots ([MAGIC-5](#magic-5-2026-10-20-rings-bracers-and-other-worn-items))
  are better when the character's Armor Class or damage is higher with them,
  as a Ring of Protection, Bracers or Gauntlets of Ogre Power make it. One
  goes on in a free place (two rings, one of each other kind) unless it makes
  either worse, since a Ring of Fire Resistance or Boots of Elvenkind help in
  ways the comparison does not measure; it replaces a worn one only when
  better.
- **Maximize defense or Maximize damage**: each character's own setting, on
  its sheet while auto-equip is on (Maximize defense at first). It settles
  every choice between a shield and a second hand on the weapon (a
  two-handed weapon, or a Versatile one held in both hands): the higher Armor
  Class first, or the higher damage first.
- **Magic items are seen to be magic.** An unidentified magic item is named
  "Long Sword (unidentified magic)" until identified, a change from the
  original and from the SRD ([MAGIC-2](#magic-2-2026-10-18-identifying-magic-items)).
  Auto-equip judges it by its plain stats, its bonus still unknown. A second
  setting, "Do not equip unidentified magic items", shown while auto-equip is
  on and On by default, leaves them in the pack.
- **A cursed item** the party knows to be cursed stays in the pack. An
  unidentified alignment-bound sword that refuses its taker burns them as
  equipping it by hand would, and stays in the pack.
- The shop or the treasure message says what each character equipped and
  what went to the pack.

## SELL-1 (2026-11-05): selling and dropping items

The user asked that every item a character carries can be sold in a shop or
dropped, unless it is cursed, and that a dropped item vanishes. As in the
original's Sell and Drop:

- **Sell**, in the inventory while the party is in any shop: the first press
  shows the shop's offer (see [the sale price](#the-sale-price) below); the
  second press sells the item and the gold goes to the party purse. A stack
  partly used up (potions, flasks of oil) sells for its share of the price.
  An item with no original record, such as a scroll a member wrote, sells for
  nothing. The shop does not add what it buys to its stock, as the original's
  shops let it go at once.
- **Drop**, in the inventory anywhere outside a fight: the first press warns
  that the item will be gone for good, the second drops it. It cannot be picked
  up again.
- Each takes the whole entry, a stack at once, and takes it off first when it
  is equipped.
- **A cursed item**, worn or still in the pack, identified or not, can be
  neither sold nor dropped. A worn one goes only when Remove Curse is cast on
  its wielder ([MAGIC-1](#magic-1-2026-10-17-the-originals-enchanted-weapons-and-armor)).
  Coins, gems and jewelry are in the party purse, not an inventory, and are not
  sold this way.

### The sale price

The user set the price on 2026-11-07, replacing the first version's half of
each item's own stored value, which made a monster's Short Sword worth 0 or
1 gp:

- **Half what the shops sell the item for.** New Phlan's shops ask the same
  for the same item, so the price is the shop's own when it sells the item,
  and another shop's otherwise. A plain Short Sword fetches half of 8 gp,
  whoever carried it before.
- **Magic gear no shop sells**, such as a Long Sword +2, goes by half its own
  stored value, which is far higher.
- **Charisma bargains.** The higher Charisma modifier of the seller and the
  party's leader adds or takes 10% of that half for each point:

  | Charisma | 3 | 4–5 | 6–7 | 8–9 | 10–11 | 12–13 | 14–15 | 16–17 | 18–19 | 20–21 | 22–23 | 24–25 | 26–27 | 28–29 | 30 |
  | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
  | Share of the shop's price | 30% | 35% | 40% | 45% | 50% | 55% | 60% | 65% | 70% | 75% | 80% | 85% | 90% | 95% | 100% |

  At Charisma 30 an item sells for what the shop asks, so buying and selling
  never makes money.
- **A shop that sells nothing of the item's base type pays 25% less**: the
  general store for a Short Sword, an armory for a flask of oil. The base type
  is the original's item type, so the armory, selling Short Swords, pays in
  full for a Silver Short Sword, priced at the silversmith's 80 gp.
- **An item not yet identified could be cursed**: the shop pays half what it
  would for the item's unenchanted version, the one its visible name words
  name. An unidentified Long Sword fetches half of a plain Long Sword's 7 gp.
  One with no unenchanted version in any shop, such as an unidentified ring,
  potion, wand or scroll, fetches nothing.
- The offer is rounded down once, after every share.

## MULTI-1 (2026-11-05): multiclassing

The user approved multiclassing as SRD 5.2.1 has it (pp. 24–25 and each
class's "As a Multiclass Character"), replacing the deferral in
[SCOPE-1](#scope-1-2026-09-30-level-cap-deferrals-and-rare-situations), and
answered the proposal's five questions on 2026-11-05:

1. **The SRD's way, not the original's.** A character takes level 1 in a new
   class in place of its next level in a current one. Pool of Radiance's
   multi-class characters chose their classes at creation and split every
   experience award between them, which fits AD&D's table for each class but
   not the SRD's single table.
2. **Every species** may multiclass; the original allowed only non-humans.
3. **The SRD's prerequisite:** 13 in the primary ability of the new class and
   of each class the character already has.
4. **The level-up dialog's Class row** chooses: it starts on the current class
   at its next level, then lists every other class at level 1, those whose 13
   is not met greyed out with the missing score named.
5. **Any hall** of any of the character's classes sells it experience sessions
   and skill lessons.

The rest follows the SRD: one experience pool with thresholds and Proficiency
Bonus by total level, capped at total level 15
([LEVELS-2](#levels-2-2026-10-15-level-cap-15)); the new class's per-level
average HP; Hit Dice kept by die type; each class's partial entry training;
class features and the subclass at that class's own levels; Extra Attack that
does not stack; the higher of two Armor Class formulas applied automatically
([AUTO-1](#auto-1-2026-09-30-automatic-choices-with-logging)); spells prepared
for each class with its own ability, slots from the Multiclass Spellcaster
table, Pact Magic slots beside them, cantrips scaling by total level. The
original scripts see a character as each of its classes.

Where the SRD leaves a choice to the player, the game makes the best one
automatically, as [AUTO-1](#auto-1-2026-09-30-automatic-choices-with-logging)
does:

- **Hit Point Dice** are spent largest first; a Long Rest gives all of them back.
- **Channel Divinity**: a Cleric / Paladin has one pool with the higher of the
  two classes' uses.
- **A spell on two of the character's class lists** is cast with the better of
  those classes' abilities; a cantrip with the class that taught it.
- **Pact Magic slots** join the other slots of their level; a Short Rest gives
  back as many of that level as Pact Magic has.
- **Arcane Recovery** comes before a Land Druid's Natural Recovery when a
  character has both.

Each class keeps its own resource counts (Lay On Hands and Sorcery Points, Rage
and Wild Shape, Action Surge and Focus and the like). A later class's prepared
spells are recorded with its name ("fireball@sorcerer"), and a rest prepares
each class's spells in its own section.
