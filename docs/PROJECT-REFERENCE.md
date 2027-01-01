# Project and developer reference

[Documentation index](../README.md#documentation)

This guide covers the current build, architecture, tools and contributor workflow. The opening requirement and issue-group tables are retained from the original implementation plan. Their status columns describe that planning baseline, not today’s backlog. [Coverage](RECOVERY-GUIDE.md#docs-srd-coverage) records delivery; [decisions](SRD-CONTENT-REFERENCE.md#docs-srd-decisions) records approved changes, and [workflow](PROJECT-REFERENCE.md#docs-srd-workflow) governs current execution. Old session assignments and next-task instructions are omitted.

## Contents

- [Build and package the game](#docs-build)
- [Install development prerequisites](#docs-install)
- [Technical architecture](#docs-tech)
- [Tests and localization](#docs-testing)
- [Contributor workflow](#docs-srd-workflow) and [repository map](#docs-srd-repo-map)
- [Creature editor change log](#rules-and-combat)
- [Documentation audit](#documentation-audit)
- [Original requirement inventory](#srd-implementation)
- [Requirement grouping and issue index](#srd-batching-review)
- [Level-cap milestones](#levels-5-10)


<a id="srd-implementation"></a>
## Original requirement inventory

<a id="srd-implementation-first-milestone-correct-the-existing-implementation"></a>
### First milestone: correct the existing implementation

These eight increments are concrete enough to schedule now, in this order.
The first increment also opens the coverage ledger with the audit finding IDs;
later increments update it as part of their own work.

| ID | Bounded change | Completion check |
| --- | --- | --- |
| I01 | Correct Rogue/Monk weapon proficiency using weapon properties and class grants (E5). Add the Light property needed by this calculation; other Light combat mechanics come later. | Shortsword/Scimitar attacks include the owed proficiency bonus; equipment notes agree; unrelated classes remain unchanged; save/reload works. |
| I02 | Correct initial death-save processing and reset counters on stabilization (E2/E3). Use one turn-entry path. | An unstable first actor rolls exactly once; natural-20 recovery permits its turn; Stable clears both counters; checkpoint restore adds no roll. |
| I03 | Correct HP history and retroactive Constitution increases (E1), including profile validation and migration. | The audit's low-Constitution example reaches 9 maximum HP; normal growth and Dwarf HP still work; current deficits and unconscious state survive migration/reload. |
| I04 | Separate background and level-up ability adjustments (E4). Reconstruct provenance where existing history permits and correct current modifier explanations. | Background +2 and level-4 feat +2 remain separate, total correctly, and survive saves; no new layout is required for the text correction. |
| I05 | Preserve remaining turn resources after attacks and damaging spells. Update combat flow and AI turn completion to respect remaining choices. | Attack then move and attack then Second Wind work; a spent action cannot be reused; explicit End Turn still works; enemies finish their turns; pending reactions remain ordered. |
| I06 | Remove facing-based opportunity reactions while preserving actual SRD leave-reach reactions. Keep facing as presentation state. | Turning in place causes no reaction; leaving reach interrupts at the correct point; Disengage, visibility and spent reactions still apply; saved pending reactions migrate consistently. |
| I07 | Permit movement through allied occupied spaces. Update path planning, execution and checkpoint validation together. | Allied transit has the correct cost, stopping in an occupied cell stays restricted, terrain and diagonal walls still apply, and saved movement resumes correctly. Other size/incapacitation transit cases join the later creature-state increment. |
| I08 | Implement Versatile grip and damage, removing the four forced two-hand exceptions. Confirm the grip control before implementation. | Legal one-handed use works with a shield; two-handed melee uses the alternate die and requires available hands; grip, equipment and save state agree; incompatible changes are atomic. |

**Milestone exit:** E1–E5 are closed, the four approved policy changes work
through normal game flows, and documentation no longer describes the old
behavior as current. This milestone does not claim complete class support.


<a id="srd-implementation-shared-mechanics-deliver-each-through-a-real-feature"></a>
### Shared mechanics: deliver each through a real feature

These are subsequent increment templates, with explicit scope limits. They
are interleaved with the character/class work below as prerequisites permit.
Rows are acceptance boundaries that may share a delivery batch. Do not build
every abstraction before delivering additional character behavior.

| ID | Scope and first use | Acceptance boundary / split rule |
| --- | --- | --- |
| F01 | Persist acquired feature/feat IDs, source and choices; migrate the existing Soldier and advancement feats. | Creation grants no longer depend on the level-four feat count; duplicate/prerequisite rules are validated; totals and saves remain stable. Adding new feats is separate. |
| F02 | Skills with source grants and choice validation (tools and languages removed by DM-1). | Exercise one real class/background package, a duplicate grant and Expertise. Campaign skill checks are not planned (SCOPE-2). |
| F03 | Resource pools and Short Rests, using Fighter Second Wind and spendable Hit Dice. | Selected Hit Dice spending, partial recharge, Long Rest recovery and individual eligibility persist. Other class pools are added with their own feature. |
| F04 | Death saves and stable natural recovery continue outside combat. | Time partitioning, reserves, save/reload and encounter transitions agree. Add stabilization/Medicine as its own small follow-up if its controls or check flow are not yet available. |
| F05 | Typed damage and resistance/vulnerability/immunity, verified with an actual species resistance. | Mixed damage, rounding, overlapping grants and zero damage resolve correctly. Temporary HP and its replacement choice form F05b, a separate increment. |
| F06 | Extend conditions and source-based modifiers only for the next concrete feature. | One condition or closely coupled condition family per increment, including duration, removal, stacking and saves. Repeat until the coverage ledger is complete. |
| F07 | Persist spell grants, cantrips, books and prepared lists, starting with the existing Wizard spells. | [F07a #199](https://github.com/stdarg/OpenGoldBox/issues/199) separates Wizard cantrips/book/preparation; [F07c #200](https://github.com/stdarg/OpenGoldBox/issues/200) adds source-specific free casts with a real granting feature. Both are complete and parent #36 is closed. Wizard learning/preparation controls are #37; adapting Cleric and each other preparation policy is separate. |
| F08 | Concentration, exercised by one representative, commonly cast low-level spell (not Silence; SCOPE-2). | Replacement, damage saves, incapacitation, voluntary release and save/reload work; one spell is enough to prove the mechanism. |
| F09 | Spell components and casting eligibility. | Existing spells exercise V/S and hand availability; costly or consumed material components form a separate F09b increment using named spells. Non-costly materials, focus hands and speech-blocking sources are not pursued (SCOPE-1). |
| F10 | Spell reaction windows, starting with Shield. | Trigger selection, decline, resource expenditure, one-slot-per-turn handling and checkpoint resumption are correct. Other reaction features are separate work. |
| F11 | Multiple targets using Magic Missile and Scorching Ray. | Legal allocation, dead/invalid targets, resource use and deterministic damage work through the reviewed targeting controls. |
| F12 | Area targeting and effect resolution using one simple spell. | Bounds, target eligibility, cover/line of effect, saves and persistence work. New shapes or ongoing areas are separate increments when they add distinct mechanics. |
| F13 | Multi-square creature footprints (#45), delivered as [FOOT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills): the campaign has trolls, giants, ettins and a small dragon. | Movement, reach, occupancy, targeting and saves use the whole footprint, proven with one actual large creature. Remaining Tiny/size-difference transit cases are not planned (SCOPE-2). |
| F14 | Darkvision and light, only where the campaign marks dark areas. | Closed by [LIGHT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-light-1-2026-10-26-no-dark-areas): as in the original, no area is dark. Nonvisual senses (#47) are not planned (SCOPE-2). |

The coverage ledger records dependencies between instantiated increments. For
example, Shield follows spell grants and reaction support; Rage follows typed
damage/resources; lineage spells follow spell grants; Wild Shape follows size,
forms, resources and Temporary HP. Add prerequisite work before exposing a
choice that cannot yet function.


<a id="srd-implementation-creation-origins-and-equipment"></a>
### Creation, origins and equipment

These queues close the creation portions of G2/G3/G9. Each entry below is a
series of small increments, not one combined delivery.

| Queue | Increment boundary | Completion gate |
| --- | --- | --- |
| Equipment | Armor catalog/training; missing weapon definitions; Heavy/Loading behavior; unlimited ranged ammunition (approved exception; see [policy](FEATS-GUIDE.md#docs-ammunition)); thrown inventory; Light attacks; individual mastery properties. Split any new control flow from unrelated properties. | Every ordinary SRD equipment option required by class/background packages is usable, with correct prerequisites, hands, damage, resources and persistent inventory. |
| Feats | One feat per increment, or a small group sharing already-proven mechanics. Start with Origin feats and Fighter level-one Fighting Styles, then General feats (Grappler is not planned; SCOPE-2). | Actual entitlement, choice, prerequisites, repeatability and effects work; a label in the sheet is insufficient. Epic Boons (level 19+) are outside the level-15 cap. |
| Backgrounds | One complete background package at a time, after its feat and proficiency dependencies. | All four packages grant their skills/feat and reviewed starting equipment/wealth policy; duplicate choices are handled. |
| Species | One species' passive traits, then one active trait or lineage per increment. | All nine species and their SRD choices work through creation, derived statistics, actions, recovery and saves. Include Human's extra Origin feat and level-dependent traits in the ledger. Not planned (SCOPE-2): Elf Trance, Goliath Powerful Build and Large Form, Dragonborn Draconic Flight, Dwarf Stonecunning and the emptied Gnome lineages. |
| Starting class choices | One class's proficiency/equipment/spell-choice integration at a time. | A normally created character receives every level-one entitlement; fixed fixtures cannot substitute for the ordinary creation path. |

Starting equipment is settled by [START-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-start-1-2026-10-11-starting-gold-as-the-original-game-gave-it):
a new character starts with the original game's gold and buys its gear, so no
SRD equipment package or starting wealth is granted.
Before species/feat/class selectors are implemented, obtain the required UI
layout and control decisions. Those questions do not reopen the four already
approved rules changes.


<a id="srd-implementation-class-features-through-level-4"></a>
### Class features through level 4

For each row, treat the semicolon-separated groups as candidate increments.
Split a group further when it introduces separate state machines, targeting
flows or adaptations. The audit's class table and the SRD tables remain the
complete inventory: these groups organize the work rather than omit unlisted
entitlements. The level-four integration check is its own final increment for
each class.

| Class | Proposed feature increments, after shared prerequisites |
| --- | --- |
| Fighter | Level-one styles and mastery grants; Action Surge; Tactical Mind; Champion features; level-four choices/resource integration. |
| Cleric | Preparation/cantrip rules and Divine Order choices; Channel Divinity/Divine Spark; Turn Undead; Life Domain healing features and domain spells; level-four integration. |
| Wizard | Spellbook learning and preparation (no copying or book loss); Arcane Recovery; Scholar; Evoker Potent Cantrip and Sculpt Spells (no Evocation Savant); level-four integration. |
| Barbarian | Rage activation/duration/recharge; Rage effects; Reckless Attack/Danger Sense; Primal Knowledge (extra skill only); Berserker features; level-four integration. |
| Rogue | Starting choices (existing Expertise kept, no further Expertise work); Sneak Attack and its timing; Cunning Action and Hide; Steady Aim; Thief Fast Hands and Use Magic Device (no Second-Story Work); level-four integration. |
| Monk | Martial Arts and eligible weapon/unarmed use; Focus and its individual action options; Unarmored Movement and recovery features (no wall or water running); Deflect Attacks; Open Hand techniques; level-four integration. Slow Fall is not planned. |
| Bard | Spell access/preparation policy; Bardic Inspiration; Jack of All Trades (it adds to Initiative; Expertise not pursued); Lore features and Cutting Words; level-four integration. |
| Sorcerer | Spell access and Innate Sorcery; Sorcery Points and slot conversion; individual Metamagic options; Draconic features/spells; level-four integration. |
| Paladin | Level-one spellcasting; Lay On Hands; mastery/style choices; Smite trigger and casting; Channel Divinity/Devotion features and spells; level-four integration. |
| Ranger | Level-one spellcasting; Hunter's Mark/free-cast grants; mastery/style choices; Hunter features; level-four integration. Deft Explorer keeps only Tireless (level 10). |
| Druid | Spell access/Primal Order choices; Wild Shape uses as a resource (Land's Aid, Wild Resurgence) plus a small set of combat forms, no swim or fly forms; Land features/spells; level-four integration. |
| Warlock | Pact Magic; individual invocations, including their prerequisites; Magical Cunning; Fiend features/spells; level-four integration. |

Suggested order is Fighter, Cleric and Wizard to exercise existing paths, then
Barbarian/Rogue/Monk, Bard/Sorcerer, Paladin/Ranger and Druid/Warlock. Prerequisites
can justify reordering. Every class is mandatory for the milestone; completing
the first three does not close it.


<a id="srd-implementation-spells-and-exploration-a-continuing-queue"></a>
### Spells and exploration: a continuing queue

Spell implementation runs alongside class features and is required before a
class/level is marked complete. First inventory every SRD spell accessible in
the target tier, including species, feats and subclass grants. The inventory
must link each spell to its implementation, tests and any reviewed adaptation.

The [level-four spell inventory](SRD-CONTENT-REFERENCE.md#spell-inventory) records 90 distinct spells
(106 before DM-3 removed 17, 139 before DM-1 removed 33 DM-adjudicated spells),
their class and additional grant routes, dependencies and current evidence.
It reconciles the printed class lists with spell descriptions, including
Phantasmal Force and Sorcerer access to Mind Spike. Current counts and delivery evidence live in the coverage ledger; do not
maintain another status snapshot here. #165 is closed: all 90 spells are
implemented. The first new single-spell children are #202–205; rows still marked
as queued require a named bounded batch checklist before coding, linked to #165;
a new issue is needed only for a genuinely separate deliverable.

- A batch contains at most three to five straightforward spells using already
  verified mechanics. Name the spells and expected behaviors before starting.
- A spell introducing a new mechanic gets its own increment and any explicit
  prerequisites. Summoning, forms and open-ended effects are not grouped into
  a routine spell batch.
- Complete the six existing spell paths first as dependencies become ready,
  including split targeting, components and Blindness/Deafness choices.
- Include exploration uses, duration, concentration, upcasting, targeting,
  material costs and recovery as applicable. A combat button alone is not
  completion.
- Divide companions, the few kept noncombat spells (Light, Detect Magic,
  Identify, Knock, Find Traps) and later resurrection into one capability per
  increment. Summons cover only spells that create creatures. When the levels
  5–15 spells are inventoried, leave out DM-adjudicated spells (DM-2). Propose any authored adaptation before
  implementation; expose its actual supported behavior in the ledger.

**All-class level-four milestone:** each class passes ordinary creation,
equipment, combat, rewards, confirmed advancement, rest, another encounter and
save/reload at every level through 4. Required species/background/feat choices
and all available SRD spells/features for that tier are functional, or have a
specifically reviewed adaptation. Run mixed parties to verify interactions.


<a id="srd-implementation-higher-levels-and-multiclassing"></a>
### Higher levels and multiclassing

Progression stops at level 15, the rules-library target and the campaign's
playable cap ([SCOPE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-1-2026-09-30-level-cap-deferrals-and-rare-situations)).
Levels 16–20, Epic Boons and level 17–20 capstones are not planned. Use levels
5–10 and 11–15 as review milestones. Inside them, implement one level transition
and its features in separate bounded increments:

1. Add the shared progression change, such as proficiency or cantrip scaling,
   with independent boundary tests. Do not expose incomplete higher levels.
2. Add each class's newly acquired feature/resource/subclass changes, one
   feature family per increment. A complex feature is split further.
3. Add the spells/feats/species progression required at that level through the
   same small queues above.
4. Integrate and verify that class's level transition, then close the level
   across all twelve classes before declaring it complete.

This keeps Extra Attack, additional feats and subclass schedules tied to their
actual grants. It does not apply one generic table to all classes.

<a id="srd-implementation-multiclassing"></a>
#### Multiclassing

Multiclassing was deferred
([SCOPE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-1-2026-09-30-level-cap-deferrals-and-rare-situations))
and delivered on 2026-11-05 ([MULTI-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-multi-1-2026-11-05-multiclassing),
[advancement](FEATS-GUIDE.md#docs-advancement-multiclassing)) in these six increments:

| ID | Scope | Completion check |
| --- | --- | --- |
| M01 | Acquired class levels/history and entry prerequisites. | Total/class levels remain distinct; single-class saves round-trip; illegal entry is rejected atomically. |
| M02 | Entry proficiencies, mixed Hit Dice and source grants. | Starting-class benefits differ from later entry; duplicate grants and rest spending remain correct. |
| M03 | Combined Spellcasting slots versus per-class access. | Slot level does not grant unauthorized known/prepared spells; multiple casting abilities remain correct. |
| M04 | Pact Magic, free casts and later special spell resources. | Their independent recharge and casting interactions match explicit conformance cases. |
| M05 | Nonstacking and competing class features. | AC formulas, Extra Attack and other overlapping grants resolve without double counting. |
| M06 | Normal creation/advancement controls and combination acceptance. | Representative martial/caster/Pact combinations work through the full campaign lifecycle and saves; remaining interaction gaps stay explicit. |

Final closure reconciles every audit finding and every class/species/feat/spell
ledger entry within the level-15 scope. Passing a representative party test does
not prove all spell interactions; targeted checks remain attached to their rules.

F09's [spell component definitions and Somatic hands
(#201)](https://github.com/stdarg/OpenGoldBox/issues/201) were delivered, then
removed: spells have no components
([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)), so
[#40](https://github.com/stdarg/OpenGoldBox/issues/40) and #39 are not planned. See [spell components](SPELLCASTING-GUIDE.md#docs-spell-components).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#srd-implementation).

<a id="srd-batching-review"></a>
## Requirement grouping and issue index

<a id="srd-batching-review-grouped-backlog"></a>
### Grouped backlog

The appendix preserves every issue title and primary assignment. These groups
organize the current backlog; they do not create 24 new GitHub issues.

| Group | Work family | Open issues |
| --- | --- | --- |
| T | Cross-cutting acceptance and inventory trackers | [#8](https://github.com/stdarg/OpenGoldBox/issues/8), [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#48](https://github.com/stdarg/OpenGoldBox/issues/48), [#49](https://github.com/stdarg/OpenGoldBox/issues/49), [#50](https://github.com/stdarg/OpenGoldBox/issues/50), [#51](https://github.com/stdarg/OpenGoldBox/issues/51), [#52](https://github.com/stdarg/OpenGoldBox/issues/52), [#165](https://github.com/stdarg/OpenGoldBox/issues/165), [#185](https://github.com/stdarg/OpenGoldBox/issues/185), [#186](https://github.com/stdarg/OpenGoldBox/issues/186) |
| B01 | Origin packages and training completion | [#29](https://github.com/stdarg/OpenGoldBox/issues/29), [#61](https://github.com/stdarg/OpenGoldBox/issues/61), [#62](https://github.com/stdarg/OpenGoldBox/issues/62), [#63](https://github.com/stdarg/OpenGoldBox/issues/63), [#64](https://github.com/stdarg/OpenGoldBox/issues/64), [#71](https://github.com/stdarg/OpenGoldBox/issues/71), [#74](https://github.com/stdarg/OpenGoldBox/issues/74), [#77](https://github.com/stdarg/OpenGoldBox/issues/77), [#189](https://github.com/stdarg/OpenGoldBox/issues/189) |
| B02 | Rest, stabilization and campaign HP | [#30](https://github.com/stdarg/OpenGoldBox/issues/30), [#32](https://github.com/stdarg/OpenGoldBox/issues/32), [#34](https://github.com/stdarg/OpenGoldBox/issues/34), [#192](https://github.com/stdarg/OpenGoldBox/issues/192), [#193](https://github.com/stdarg/OpenGoldBox/issues/193) |
| B03 | Weapon actions, equipment and fighting styles | [#56](https://github.com/stdarg/OpenGoldBox/issues/56), [#57](https://github.com/stdarg/OpenGoldBox/issues/57), [#58](https://github.com/stdarg/OpenGoldBox/issues/58), [#59](https://github.com/stdarg/OpenGoldBox/issues/59), [#60](https://github.com/stdarg/OpenGoldBox/issues/60), [#78](https://github.com/stdarg/OpenGoldBox/issues/78), [#79](https://github.com/stdarg/OpenGoldBox/issues/79), [#80](https://github.com/stdarg/OpenGoldBox/issues/80), [#81](https://github.com/stdarg/OpenGoldBox/issues/81), [#83](https://github.com/stdarg/OpenGoldBox/issues/83), [#198](https://github.com/stdarg/OpenGoldBox/issues/198) |
| B04 | Fighter progression and Champion | [#82](https://github.com/stdarg/OpenGoldBox/issues/82), [#84](https://github.com/stdarg/OpenGoldBox/issues/84), [#85](https://github.com/stdarg/OpenGoldBox/issues/85), [#87](https://github.com/stdarg/OpenGoldBox/issues/87), [#88](https://github.com/stdarg/OpenGoldBox/issues/88), [#89](https://github.com/stdarg/OpenGoldBox/issues/89) |
| B05 | Spatial rules, senses and hiding | [#44](https://github.com/stdarg/OpenGoldBox/issues/44), [#45](https://github.com/stdarg/OpenGoldBox/issues/45), [#46](https://github.com/stdarg/OpenGoldBox/issues/46), [#47](https://github.com/stdarg/OpenGoldBox/issues/47), [#219](https://github.com/stdarg/OpenGoldBox/issues/219) |
| B06 | Species traits and lineages | [#65](https://github.com/stdarg/OpenGoldBox/issues/65), [#66](https://github.com/stdarg/OpenGoldBox/issues/66), [#67](https://github.com/stdarg/OpenGoldBox/issues/67), [#68](https://github.com/stdarg/OpenGoldBox/issues/68), [#69](https://github.com/stdarg/OpenGoldBox/issues/69), [#70](https://github.com/stdarg/OpenGoldBox/issues/70), [#72](https://github.com/stdarg/OpenGoldBox/issues/72), [#73](https://github.com/stdarg/OpenGoldBox/issues/73) |
| B07 | Spell access, preparation and free casts | [#36](https://github.com/stdarg/OpenGoldBox/issues/36), [#37](https://github.com/stdarg/OpenGoldBox/issues/37), [#75](https://github.com/stdarg/OpenGoldBox/issues/75), [#97](https://github.com/stdarg/OpenGoldBox/issues/97), [#200](https://github.com/stdarg/OpenGoldBox/issues/200) |
| B08 | Concentration, components and persistent areas | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#39](https://github.com/stdarg/OpenGoldBox/issues/39), [#40](https://github.com/stdarg/OpenGoldBox/issues/40), [#43](https://github.com/stdarg/OpenGoldBox/issues/43), [#171](https://github.com/stdarg/OpenGoldBox/issues/171), [#208](https://github.com/stdarg/OpenGoldBox/issues/208), [#209](https://github.com/stdarg/OpenGoldBox/issues/209) |
| B09 | Reaction casting and split targets | [#41](https://github.com/stdarg/OpenGoldBox/issues/41), [#42](https://github.com/stdarg/OpenGoldBox/issues/42), [#168](https://github.com/stdarg/OpenGoldBox/issues/168), [#170](https://github.com/stdarg/OpenGoldBox/issues/170) |
| B10 | Complete existing spell families and object targets | [#166](https://github.com/stdarg/OpenGoldBox/issues/166), [#167](https://github.com/stdarg/OpenGoldBox/issues/167), [#169](https://github.com/stdarg/OpenGoldBox/issues/169), [#202](https://github.com/stdarg/OpenGoldBox/issues/202), [#203](https://github.com/stdarg/OpenGoldBox/issues/203), [#204](https://github.com/stdarg/OpenGoldBox/issues/204), [#205](https://github.com/stdarg/OpenGoldBox/issues/205), [#223](https://github.com/stdarg/OpenGoldBox/issues/223), [#225](https://github.com/stdarg/OpenGoldBox/issues/225) |
| B11 | Wizard class completion | [#96](https://github.com/stdarg/OpenGoldBox/issues/96), [#98](https://github.com/stdarg/OpenGoldBox/issues/98), [#99](https://github.com/stdarg/OpenGoldBox/issues/99), [#100](https://github.com/stdarg/OpenGoldBox/issues/100), [#101](https://github.com/stdarg/OpenGoldBox/issues/101), [#102](https://github.com/stdarg/OpenGoldBox/issues/102) |
| B12 | Cleric class completion | [#90](https://github.com/stdarg/OpenGoldBox/issues/90), [#91](https://github.com/stdarg/OpenGoldBox/issues/91), [#92](https://github.com/stdarg/OpenGoldBox/issues/92), [#93](https://github.com/stdarg/OpenGoldBox/issues/93), [#94](https://github.com/stdarg/OpenGoldBox/issues/94), [#95](https://github.com/stdarg/OpenGoldBox/issues/95) |
| B13 | Barbarian class completion | [#103](https://github.com/stdarg/OpenGoldBox/issues/103), [#104](https://github.com/stdarg/OpenGoldBox/issues/104), [#105](https://github.com/stdarg/OpenGoldBox/issues/105), [#106](https://github.com/stdarg/OpenGoldBox/issues/106), [#107](https://github.com/stdarg/OpenGoldBox/issues/107), [#108](https://github.com/stdarg/OpenGoldBox/issues/108), [#109](https://github.com/stdarg/OpenGoldBox/issues/109) |
| B14 | Rogue class completion | [#110](https://github.com/stdarg/OpenGoldBox/issues/110), [#111](https://github.com/stdarg/OpenGoldBox/issues/111), [#112](https://github.com/stdarg/OpenGoldBox/issues/112), [#113](https://github.com/stdarg/OpenGoldBox/issues/113), [#114](https://github.com/stdarg/OpenGoldBox/issues/114), [#115](https://github.com/stdarg/OpenGoldBox/issues/115), [#116](https://github.com/stdarg/OpenGoldBox/issues/116), [#220](https://github.com/stdarg/OpenGoldBox/issues/220), [#221](https://github.com/stdarg/OpenGoldBox/issues/221) |
| B15 | Monk class completion | [#117](https://github.com/stdarg/OpenGoldBox/issues/117), [#118](https://github.com/stdarg/OpenGoldBox/issues/118), [#119](https://github.com/stdarg/OpenGoldBox/issues/119), [#120](https://github.com/stdarg/OpenGoldBox/issues/120), [#121](https://github.com/stdarg/OpenGoldBox/issues/121), [#122](https://github.com/stdarg/OpenGoldBox/issues/122), [#123](https://github.com/stdarg/OpenGoldBox/issues/123), [#124](https://github.com/stdarg/OpenGoldBox/issues/124) |
| B16 | Bard class completion | [#125](https://github.com/stdarg/OpenGoldBox/issues/125), [#126](https://github.com/stdarg/OpenGoldBox/issues/126), [#127](https://github.com/stdarg/OpenGoldBox/issues/127), [#128](https://github.com/stdarg/OpenGoldBox/issues/128), [#129](https://github.com/stdarg/OpenGoldBox/issues/129), [#130](https://github.com/stdarg/OpenGoldBox/issues/130) |
| B17 | Sorcerer class completion | [#131](https://github.com/stdarg/OpenGoldBox/issues/131), [#132](https://github.com/stdarg/OpenGoldBox/issues/132), [#133](https://github.com/stdarg/OpenGoldBox/issues/133), [#134](https://github.com/stdarg/OpenGoldBox/issues/134), [#135](https://github.com/stdarg/OpenGoldBox/issues/135), [#136](https://github.com/stdarg/OpenGoldBox/issues/136) |
| B18 | Paladin class completion | [#137](https://github.com/stdarg/OpenGoldBox/issues/137), [#138](https://github.com/stdarg/OpenGoldBox/issues/138), [#139](https://github.com/stdarg/OpenGoldBox/issues/139), [#140](https://github.com/stdarg/OpenGoldBox/issues/140), [#141](https://github.com/stdarg/OpenGoldBox/issues/141), [#142](https://github.com/stdarg/OpenGoldBox/issues/142), [#143](https://github.com/stdarg/OpenGoldBox/issues/143) |
| B19 | Ranger class completion | [#144](https://github.com/stdarg/OpenGoldBox/issues/144), [#145](https://github.com/stdarg/OpenGoldBox/issues/145), [#146](https://github.com/stdarg/OpenGoldBox/issues/146), [#147](https://github.com/stdarg/OpenGoldBox/issues/147), [#148](https://github.com/stdarg/OpenGoldBox/issues/148), [#149](https://github.com/stdarg/OpenGoldBox/issues/149), [#150](https://github.com/stdarg/OpenGoldBox/issues/150) |
| B20 | Druid class completion | [#151](https://github.com/stdarg/OpenGoldBox/issues/151), [#152](https://github.com/stdarg/OpenGoldBox/issues/152), [#153](https://github.com/stdarg/OpenGoldBox/issues/153), [#154](https://github.com/stdarg/OpenGoldBox/issues/154), [#155](https://github.com/stdarg/OpenGoldBox/issues/155), [#156](https://github.com/stdarg/OpenGoldBox/issues/156), [#157](https://github.com/stdarg/OpenGoldBox/issues/157), [#158](https://github.com/stdarg/OpenGoldBox/issues/158) |
| B21 | Warlock class completion | [#159](https://github.com/stdarg/OpenGoldBox/issues/159), [#160](https://github.com/stdarg/OpenGoldBox/issues/160), [#161](https://github.com/stdarg/OpenGoldBox/issues/161), [#162](https://github.com/stdarg/OpenGoldBox/issues/162), [#163](https://github.com/stdarg/OpenGoldBox/issues/163), [#164](https://github.com/stdarg/OpenGoldBox/issues/164) |
| B22 | Campaign checks, companions and exploration magic | [#172](https://github.com/stdarg/OpenGoldBox/issues/172), [#173](https://github.com/stdarg/OpenGoldBox/issues/173), [#174](https://github.com/stdarg/OpenGoldBox/issues/174) |
| B23 | Later single-class levels and recovery magic | [#175](https://github.com/stdarg/OpenGoldBox/issues/175), [#176](https://github.com/stdarg/OpenGoldBox/issues/176), [#177](https://github.com/stdarg/OpenGoldBox/issues/177), [#178](https://github.com/stdarg/OpenGoldBox/issues/178) |
| B24 | Multiclassing | [#179](https://github.com/stdarg/OpenGoldBox/issues/179), [#180](https://github.com/stdarg/OpenGoldBox/issues/180), [#181](https://github.com/stdarg/OpenGoldBox/issues/181), [#182](https://github.com/stdarg/OpenGoldBox/issues/182), [#183](https://github.com/stdarg/OpenGoldBox/issues/183), [#184](https://github.com/stdarg/OpenGoldBox/issues/184) |


<a id="srd-batching-review-complete-issue-to-group-index"></a>
### Complete issue-to-group index

Snapshot of all 168 open labeled issues. Each has one primary group above;
this index is a completeness check, not another independently maintained backlog.

| Issue | Current title | Group |
| --- | --- | --- |
| [#8](https://github.com/stdarg/OpenGoldBox/issues/8) | Complete all twelve SRD classes through level 4 | T |
| [#29](https://github.com/stdarg/OpenGoldBox/issues/29) | SRD F02: Represent skill, tool and language grants | B01 |
| [#30](https://github.com/stdarg/OpenGoldBox/issues/30) | SRD F03: Implement Short Rests, Hit Dice and resource recharge | B02 |
| [#32](https://github.com/stdarg/OpenGoldBox/issues/32) | SRD F04b: Add Help/Medicine stabilization | B02 |
| [#34](https://github.com/stdarg/OpenGoldBox/issues/34) | SRD F05b: Implement Temporary HP and replacement choices | B02 |
| [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | SRD F06: Complete conditions in bounded feature-driven increments | T |
| [#36](https://github.com/stdarg/OpenGoldBox/issues/36) | SRD F07: Separate spell grants, spellbooks and prepared lists | B07 |
| [#37](https://github.com/stdarg/OpenGoldBox/issues/37) | SRD F07b: Integrate Wizard spell learning and preparation controls | B07 |
| [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | SRD F08: Implement concentration lifecycle | B08 |
| [#39](https://github.com/stdarg/OpenGoldBox/issues/39) | SRD F09: Enforce verbal and somatic casting requirements | B08 |
| [#40](https://github.com/stdarg/OpenGoldBox/issues/40) | SRD F09b: Enforce spell materials, foci and consumed costs | B08 |
| [#41](https://github.com/stdarg/OpenGoldBox/issues/41) | SRD F10: Implement spell reactions starting with Shield | B09 |
| [#42](https://github.com/stdarg/OpenGoldBox/issues/42) | SRD F11: Support split-target Magic Missile and Scorching Ray | B09 |
| [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | SRD F12: Implement area targeting with one representative spell | B08 |
| [#44](https://github.com/stdarg/OpenGoldBox/issues/44) | SRD F13: Complete creature-size and occupied-space transit rules | B05 |
| [#45](https://github.com/stdarg/OpenGoldBox/issues/45) | SRD F13b: Implement multi-square creature footprints | B05 |
| [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | SRD F14: Implement light and visual senses | B05 |
| [#47](https://github.com/stdarg/OpenGoldBox/issues/47) | SRD F14b: Implement nonvisual senses through a real trait | B05 |
| [#48](https://github.com/stdarg/OpenGoldBox/issues/48) | SRD Q01: Complete equipment coverage | T |
| [#49](https://github.com/stdarg/OpenGoldBox/issues/49) | SRD Q02: Complete feats coverage | T |
| [#50](https://github.com/stdarg/OpenGoldBox/issues/50) | SRD Q03: Complete backgrounds coverage | T |
| [#51](https://github.com/stdarg/OpenGoldBox/issues/51) | SRD Q04: Complete species coverage | T |
| [#52](https://github.com/stdarg/OpenGoldBox/issues/52) | SRD Q05: Complete starting class choices coverage | T |
| [#56](https://github.com/stdarg/OpenGoldBox/issues/56) | SRD EQ04: Loading weapon limits | B03 |
| [#57](https://github.com/stdarg/OpenGoldBox/issues/57) | SRD EQ05: Ammunition use and recovery | B03 |
| [#58](https://github.com/stdarg/OpenGoldBox/issues/58) | SRD EQ06: Thrown weapon inventory | B03 |
| [#59](https://github.com/stdarg/OpenGoldBox/issues/59) | SRD EQ07: Light weapon extra attacks | B03 |
| [#60](https://github.com/stdarg/OpenGoldBox/issues/60) | SRD EQ08: Weapon mastery properties | B03 |
| [#61](https://github.com/stdarg/OpenGoldBox/issues/61) | SRD BG01: Complete Acolyte background package | B01 |
| [#62](https://github.com/stdarg/OpenGoldBox/issues/62) | SRD BG02: Complete Criminal background package | B01 |
| [#63](https://github.com/stdarg/OpenGoldBox/issues/63) | SRD BG03: Complete Sage background package | B01 |
| [#64](https://github.com/stdarg/OpenGoldBox/issues/64) | SRD BG04: Complete Soldier background package | B01 |
| [#65](https://github.com/stdarg/OpenGoldBox/issues/65) | SRD SP01: Complete Dragonborn species traits and choices | B06 |
| [#66](https://github.com/stdarg/OpenGoldBox/issues/66) | SRD SP02: Complete Dwarf species traits and choices | B06 |
| [#67](https://github.com/stdarg/OpenGoldBox/issues/67) | SRD SP03: Complete Elf species traits and choices | B06 |
| [#68](https://github.com/stdarg/OpenGoldBox/issues/68) | SRD SP04: Complete Gnome species traits and choices | B06 |
| [#69](https://github.com/stdarg/OpenGoldBox/issues/69) | SRD SP05: Complete Goliath species traits and choices | B06 |
| [#70](https://github.com/stdarg/OpenGoldBox/issues/70) | SRD SP06: Complete Halfling species traits and choices | B06 |
| [#71](https://github.com/stdarg/OpenGoldBox/issues/71) | SRD SP07: Complete Human species traits and choices | B01 |
| [#72](https://github.com/stdarg/OpenGoldBox/issues/72) | SRD SP08: Complete Orc species traits and choices | B06 |
| [#73](https://github.com/stdarg/OpenGoldBox/issues/73) | SRD SP09: Complete Tiefling species traits and choices | B06 |
| [#74](https://github.com/stdarg/OpenGoldBox/issues/74) | SRD FT01: Complete Alert feat | B01 |
| [#75](https://github.com/stdarg/OpenGoldBox/issues/75) | SRD FT02: Complete Magic Initiate feat | B07 |
| [#77](https://github.com/stdarg/OpenGoldBox/issues/77) | SRD FT04: Complete Skilled feat | B01 |
| [#78](https://github.com/stdarg/OpenGoldBox/issues/78) | SRD FT05: Complete Archery feat | B03 |
| [#79](https://github.com/stdarg/OpenGoldBox/issues/79) | SRD FT06: Complete Defense feat | B03 |
| [#80](https://github.com/stdarg/OpenGoldBox/issues/80) | SRD FT07: Complete Great Weapon Fighting feat | B03 |
| [#81](https://github.com/stdarg/OpenGoldBox/issues/81) | SRD FT08: Complete Two-Weapon Fighting feat | B03 |
| [#82](https://github.com/stdarg/OpenGoldBox/issues/82) | SRD FT09: Complete Ability Score Improvement feat | B04 |
| [#83](https://github.com/stdarg/OpenGoldBox/issues/83) | SRD FT10: Complete Grappler feat | B03 |
| [#84](https://github.com/stdarg/OpenGoldBox/issues/84) | SRD FTR00: Integrate Fighter starting choices | B04 |
| [#85](https://github.com/stdarg/OpenGoldBox/issues/85) | SRD FTR01: Fighter — Level-one styles and mastery grants | B04 |
| [#87](https://github.com/stdarg/OpenGoldBox/issues/87) | SRD FTR03: Fighter — Tactical Mind | B04 |
| [#88](https://github.com/stdarg/OpenGoldBox/issues/88) | SRD FTR04: Fighter — Champion features | B04 |
| [#89](https://github.com/stdarg/OpenGoldBox/issues/89) | SRD FTR05: Fighter — level-four choices/resource integration | B04 |
| [#90](https://github.com/stdarg/OpenGoldBox/issues/90) | SRD CLR00: Integrate Cleric starting choices | B12 |
| [#91](https://github.com/stdarg/OpenGoldBox/issues/91) | SRD CLR01: Cleric — Preparation/cantrip rules and Divine Order choices | B12 |
| [#92](https://github.com/stdarg/OpenGoldBox/issues/92) | SRD CLR02: Cleric — Channel Divinity/Divine Spark | B12 |
| [#93](https://github.com/stdarg/OpenGoldBox/issues/93) | SRD CLR03: Cleric — Turn Undead | B12 |
| [#94](https://github.com/stdarg/OpenGoldBox/issues/94) | SRD CLR04: Cleric — Life Domain healing features and domain spells | B12 |
| [#95](https://github.com/stdarg/OpenGoldBox/issues/95) | SRD CLR05: Cleric — level-four integration | B12 |
| [#96](https://github.com/stdarg/OpenGoldBox/issues/96) | SRD WIZ00: Integrate Wizard starting choices | B11 |
| [#97](https://github.com/stdarg/OpenGoldBox/issues/97) | SRD WIZ01: Wizard — Spellbook learning/copying and preparation | B07 |
| [#98](https://github.com/stdarg/OpenGoldBox/issues/98) | SRD WIZ02: Wizard — Ritual Adept | B11 |
| [#99](https://github.com/stdarg/OpenGoldBox/issues/99) | SRD WIZ03: Wizard — Arcane Recovery | B11 |
| [#100](https://github.com/stdarg/OpenGoldBox/issues/100) | SRD WIZ04: Wizard — Scholar | B11 |
| [#101](https://github.com/stdarg/OpenGoldBox/issues/101) | SRD WIZ05: Wizard — Evoker features and spell grants | B11 |
| [#102](https://github.com/stdarg/OpenGoldBox/issues/102) | SRD WIZ06: Wizard — level-four integration | B11 |
| [#103](https://github.com/stdarg/OpenGoldBox/issues/103) | SRD BBN00: Integrate Barbarian starting choices | B13 |
| [#104](https://github.com/stdarg/OpenGoldBox/issues/104) | SRD BBN01: Barbarian — Rage activation/duration/recharge | B13 |
| [#105](https://github.com/stdarg/OpenGoldBox/issues/105) | SRD BBN02: Barbarian — Rage effects | B13 |
| [#106](https://github.com/stdarg/OpenGoldBox/issues/106) | SRD BBN03: Barbarian — Reckless Attack/Danger Sense | B13 |
| [#107](https://github.com/stdarg/OpenGoldBox/issues/107) | SRD BBN04: Barbarian — Primal Knowledge | B13 |
| [#108](https://github.com/stdarg/OpenGoldBox/issues/108) | SRD BBN05: Barbarian — Berserker features | B13 |
| [#109](https://github.com/stdarg/OpenGoldBox/issues/109) | SRD BBN06: Barbarian — level-four integration | B13 |
| [#110](https://github.com/stdarg/OpenGoldBox/issues/110) | SRD ROG00: Integrate Rogue starting choices | B14 |
| [#111](https://github.com/stdarg/OpenGoldBox/issues/111) | SRD ROG01: Rogue — Expertise and starting choices | B14 |
| [#112](https://github.com/stdarg/OpenGoldBox/issues/112) | SRD ROG02: Rogue — Sneak Attack and its timing | B14 |
| [#113](https://github.com/stdarg/OpenGoldBox/issues/113) | SRD ROG03: Rogue — Cunning Action | B14 |
| [#114](https://github.com/stdarg/OpenGoldBox/issues/114) | SRD ROG04: Rogue — Steady Aim | B14 |
| [#115](https://github.com/stdarg/OpenGoldBox/issues/115) | SRD ROG05: Rogue — Thief features, separated where exploration/item actions need support | B14 |
| [#116](https://github.com/stdarg/OpenGoldBox/issues/116) | SRD ROG06: Rogue — level-four integration | B14 |
| [#117](https://github.com/stdarg/OpenGoldBox/issues/117) | SRD MNK00: Integrate Monk starting choices | B15 |
| [#118](https://github.com/stdarg/OpenGoldBox/issues/118) | SRD MNK01: Monk — Martial Arts and eligible weapon/unarmed use | B15 |
| [#119](https://github.com/stdarg/OpenGoldBox/issues/119) | SRD MNK02: Monk — Focus and its individual action options | B15 |
| [#120](https://github.com/stdarg/OpenGoldBox/issues/120) | SRD MNK03: Monk — movement/recovery features | B15 |
| [#121](https://github.com/stdarg/OpenGoldBox/issues/121) | SRD MNK04: Monk — Deflect Attacks | B15 |
| [#122](https://github.com/stdarg/OpenGoldBox/issues/122) | SRD MNK05: Monk — Slow Fall | B15 |
| [#123](https://github.com/stdarg/OpenGoldBox/issues/123) | SRD MNK06: Monk — Open Hand techniques | B15 |
| [#124](https://github.com/stdarg/OpenGoldBox/issues/124) | SRD MNK07: Monk — level-four integration | B15 |
| [#125](https://github.com/stdarg/OpenGoldBox/issues/125) | SRD BRD00: Integrate Bard starting choices | B16 |
| [#126](https://github.com/stdarg/OpenGoldBox/issues/126) | SRD BRD01: Bard — Spell access/preparation policy | B16 |
| [#127](https://github.com/stdarg/OpenGoldBox/issues/127) | SRD BRD02: Bard — Bardic Inspiration | B16 |
| [#128](https://github.com/stdarg/OpenGoldBox/issues/128) | SRD BRD03: Bard — Expertise/Jack of All Trades | B16 |
| [#129](https://github.com/stdarg/OpenGoldBox/issues/129) | SRD BRD04: Bard — Lore features and Cutting Words | B16 |
| [#130](https://github.com/stdarg/OpenGoldBox/issues/130) | SRD BRD05: Bard — level-four integration | B16 |
| [#131](https://github.com/stdarg/OpenGoldBox/issues/131) | SRD SOR00: Integrate Sorcerer starting choices | B17 |
| [#132](https://github.com/stdarg/OpenGoldBox/issues/132) | SRD SOR01: Sorcerer — Spell access and Innate Sorcery | B17 |
| [#133](https://github.com/stdarg/OpenGoldBox/issues/133) | SRD SOR02: Sorcerer — Sorcery Points and slot conversion | B17 |
| [#134](https://github.com/stdarg/OpenGoldBox/issues/134) | SRD SOR03: Sorcerer — individual Metamagic options | B17 |
| [#135](https://github.com/stdarg/OpenGoldBox/issues/135) | SRD SOR04: Sorcerer — Draconic features/spells | B17 |
| [#136](https://github.com/stdarg/OpenGoldBox/issues/136) | SRD SOR05: Sorcerer — level-four integration | B17 |
| [#137](https://github.com/stdarg/OpenGoldBox/issues/137) | SRD PAL00: Integrate Paladin starting choices | B18 |
| [#138](https://github.com/stdarg/OpenGoldBox/issues/138) | SRD PAL01: Paladin — Level-one spellcasting | B18 |
| [#139](https://github.com/stdarg/OpenGoldBox/issues/139) | SRD PAL02: Paladin — Lay On Hands | B18 |
| [#140](https://github.com/stdarg/OpenGoldBox/issues/140) | SRD PAL03: Paladin — mastery/style choices | B18 |
| [#141](https://github.com/stdarg/OpenGoldBox/issues/141) | SRD PAL04: Paladin — Smite trigger and casting | B18 |
| [#142](https://github.com/stdarg/OpenGoldBox/issues/142) | SRD PAL05: Paladin — Channel Divinity/Devotion features and spells | B18 |
| [#143](https://github.com/stdarg/OpenGoldBox/issues/143) | SRD PAL06: Paladin — level-four integration | B18 |
| [#144](https://github.com/stdarg/OpenGoldBox/issues/144) | SRD RNG00: Integrate Ranger starting choices | B19 |
| [#145](https://github.com/stdarg/OpenGoldBox/issues/145) | SRD RNG01: Ranger — Level-one spellcasting | B19 |
| [#146](https://github.com/stdarg/OpenGoldBox/issues/146) | SRD RNG02: Ranger — Hunter's Mark/free-cast grants | B19 |
| [#147](https://github.com/stdarg/OpenGoldBox/issues/147) | SRD RNG03: Ranger — mastery/style choices | B19 |
| [#148](https://github.com/stdarg/OpenGoldBox/issues/148) | SRD RNG04: Ranger — Deft Explorer | B19 |
| [#149](https://github.com/stdarg/OpenGoldBox/issues/149) | SRD RNG05: Ranger — Hunter features | B19 |
| [#150](https://github.com/stdarg/OpenGoldBox/issues/150) | SRD RNG06: Ranger — level-four integration | B19 |
| [#151](https://github.com/stdarg/OpenGoldBox/issues/151) | SRD DRU00: Integrate Druid starting choices | B20 |
| [#152](https://github.com/stdarg/OpenGoldBox/issues/152) | SRD DRU01: Druid — Spell access/Druidic/Primal Order choices | B20 |
| [#153](https://github.com/stdarg/OpenGoldBox/issues/153) | SRD DRU02: Druid — Wild Shape form catalog | B20 |
| [#154](https://github.com/stdarg/OpenGoldBox/issues/154) | SRD DRU03: Druid — transformation and retained statistics | B20 |
| [#155](https://github.com/stdarg/OpenGoldBox/issues/155) | SRD DRU04: Druid — form actions/reversion | B20 |
| [#156](https://github.com/stdarg/OpenGoldBox/issues/156) | SRD DRU05: Druid — Wild Companion | B20 |
| [#157](https://github.com/stdarg/OpenGoldBox/issues/157) | SRD DRU06: Druid — Land features/spells | B20 |
| [#158](https://github.com/stdarg/OpenGoldBox/issues/158) | SRD DRU07: Druid — level-four integration | B20 |
| [#159](https://github.com/stdarg/OpenGoldBox/issues/159) | SRD WLK00: Integrate Warlock starting choices | B21 |
| [#160](https://github.com/stdarg/OpenGoldBox/issues/160) | SRD WLK01: Warlock — Pact Magic | B21 |
| [#161](https://github.com/stdarg/OpenGoldBox/issues/161) | SRD WLK02: Warlock — individual invocations, including their prerequisites | B21 |
| [#162](https://github.com/stdarg/OpenGoldBox/issues/162) | SRD WLK03: Warlock — Magical Cunning | B21 |
| [#163](https://github.com/stdarg/OpenGoldBox/issues/163) | SRD WLK04: Warlock — Fiend features/spells | B21 |
| [#164](https://github.com/stdarg/OpenGoldBox/issues/164) | SRD WLK05: Warlock — level-four integration | B21 |
| [#165](https://github.com/stdarg/OpenGoldBox/issues/165) | SRD S01: Inventory every spell needed through character level 4 | T |
| [#166](https://github.com/stdarg/OpenGoldBox/issues/166) | SRD S02: Complete existing Fire Bolt spell path | B10 |
| [#167](https://github.com/stdarg/OpenGoldBox/issues/167) | SRD S03: Complete existing Cure Wounds spell path | B10 |
| [#168](https://github.com/stdarg/OpenGoldBox/issues/168) | SRD S04: Complete existing Magic Missile spell path | B09 |
| [#169](https://github.com/stdarg/OpenGoldBox/issues/169) | SRD S05: Complete existing Healing Word spell path | B10 |
| [#170](https://github.com/stdarg/OpenGoldBox/issues/170) | SRD S06: Complete existing Scorching Ray spell path | B09 |
| [#171](https://github.com/stdarg/OpenGoldBox/issues/171) | SRD S07: Complete existing Blindness/Deafness spell path | B08 |
| [#172](https://github.com/stdarg/OpenGoldBox/issues/172) | SRD X01: Integrate campaign uses of skills | B22 |
| [#173](https://github.com/stdarg/OpenGoldBox/issues/173) | SRD X02: Integrate companions and summons | B22 |
| [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | SRD X03: Integrate exploration and open-ended magic | B22 |
| [#175](https://github.com/stdarg/OpenGoldBox/issues/175) | SRD X04: Integrate resurrection and later recovery magic | B23 |
| [#176](https://github.com/stdarg/OpenGoldBox/issues/176) | SRD H01: Complete all-class levels 5–10 | B23 |
| [#177](https://github.com/stdarg/OpenGoldBox/issues/177) | SRD H02: Complete all-class levels 11–16 | B23 |
| [#178](https://github.com/stdarg/OpenGoldBox/issues/178) | SRD H03: Complete all-class levels 17–20 | B23 |
| [#179](https://github.com/stdarg/OpenGoldBox/issues/179) | SRD M01: Acquired class levels/history and entry prerequisites | B24 |
| [#180](https://github.com/stdarg/OpenGoldBox/issues/180) | SRD M02: Entry proficiencies, mixed Hit Dice and source grants | B24 |
| [#181](https://github.com/stdarg/OpenGoldBox/issues/181) | SRD M03: Combined Spellcasting slots versus per-class access | B24 |
| [#182](https://github.com/stdarg/OpenGoldBox/issues/182) | SRD M04: Pact Magic, free casts and later special spell resources | B24 |
| [#183](https://github.com/stdarg/OpenGoldBox/issues/183) | SRD M05: Nonstacking and competing class features | B24 |
| [#184](https://github.com/stdarg/OpenGoldBox/issues/184) | SRD M06: Normal creation/advancement controls and combination acceptance | B24 |
| [#185](https://github.com/stdarg/OpenGoldBox/issues/185) | SRD CLOSE: Reconcile final SRD coverage and acceptance | T |
| [#186](https://github.com/stdarg/OpenGoldBox/issues/186) | SRD implementation plan: issue index and completion tracker | T |
| [#189](https://github.com/stdarg/OpenGoldBox/issues/189) | SRD F02c: Complete missing training choices in existing characters | B01 |
| [#192](https://github.com/stdarg/OpenGoldBox/issues/192) | SRD F03c: Integrate Short Rest and Hit Dice controls | B02 |
| [#193](https://github.com/stdarg/OpenGoldBox/issues/193) | SRD F03d: Implement rest interruptions and Long Rest resumption | B02 |
| [#198](https://github.com/stdarg/OpenGoldBox/issues/198) | SRD EQ09: Armor donning and shield Utilize actions | B03 |
| [#200](https://github.com/stdarg/OpenGoldBox/issues/200) | SRD F07c: Persist and spend source-specific free spell casts | B07 |
| [#202](https://github.com/stdarg/OpenGoldBox/issues/202) | SRD S08: Implement Poison Spray through level 4 | B10 |
| [#203](https://github.com/stdarg/OpenGoldBox/issues/203) | SRD S09: Implement Sacred Flame through level 4 | B10 |
| [#204](https://github.com/stdarg/OpenGoldBox/issues/204) | SRD S10: Implement Eldritch Blast through level 4 | B10 |
| [#205](https://github.com/stdarg/OpenGoldBox/issues/205) | SRD S11: Implement Ray of Frost through level 4 | B10 |
| [#208](https://github.com/stdarg/OpenGoldBox/issues/208) | SRD F08b/F09c: Integrate Silence areas, concentration and player casting | B08 |
| [#209](https://github.com/stdarg/OpenGoldBox/issues/209) | SRD F08c/X03: Carry Silence and concentration through campaign play | B08 |
| [#219](https://github.com/stdarg/OpenGoldBox/issues/219) | SRD ROG03b: Cunning Action Hide and hidden-state lifecycle | B05 |
| [#220](https://github.com/stdarg/OpenGoldBox/issues/220) | SRD ROG02a: Sneak Attack for playable Rogue levels one and two | B14 |
| [#221](https://github.com/stdarg/OpenGoldBox/issues/221) | SRD ROG02b: Sneak Attack level-three/four progression and integration | B14 |
| [#223](https://github.com/stdarg/OpenGoldBox/issues/223) | SRD S12: Implement Shocking Grasp through level 4 | B10 |
| [#225](https://github.com/stdarg/OpenGoldBox/issues/225) | SRD: Targetable objects for Eldritch Blast and other spells | B10 |

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#srd-batching-review).

<a id="levels-5-10"></a>
## Level-cap milestones

The level 4 → 10 → 15 progression work is delivered. Current class behavior is documented in the class pages, [advancement](FEATS-GUIDE.md#docs-advancement), and [coverage](RECOVERY-GUIDE.md#docs-srd-coverage). The retained content inventory below records spell and feature requirements; approved exclusions remain in [the decision register](SRD-CONTENT-REFERENCE.md#docs-srd-decisions).

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#levels-5-10).

## Consolidated topics

- [Reference demos](#demos-readme)
- [Building OpenGoldBox and the demos](#docs-build)
- [C++ coding style](#docs-coding_style)
- [Combat demo](#docs-combat-demo)
- [C++ antipatterns](#docs-cpp_antipatterns)
- [Development installation](#docs-install)
- [Translation and language support](#docs-localization)
- [ECL decoding and execution](#docs-scripts)
- [SRD model routing policy](#docs-srd-model-routing)
- [SRD repository map](#docs-srd-repo-map)
- [SRD implementation workflow](#docs-srd-workflow)
- [Technical architecture](#docs-tech)
- [Native coverage and fuzz testing](#docs-testing)
- [OpenGoldBox UI themes](#docs-ui_godot_themes)
- [Test fixtures](#tests-fixtures-readme)


<a id="demos-readme"></a>
## Reference demos

These are the existing OpenGoldBox demos and research views, preserved for
reference while the game is developed. They are not the game's entry point.
Change these files only when maintaining or explicitly working on a demo.

- `demos/godot/`: demo project, scenes, scripts, shaders, and theme.
- `demos/src/OpenGold.Godot/`: C++ GDExtension for the research tools (sprite, equipment
  and sound-board demos).
- `demos/build-rolf.cmd`: builds the demo extension and runs the native tests.
- `demos/review-*.cmd`: launch the character/party, combat, Rolf/town, art, map, sound,
  equipment sprite, combat sprite scale and combat body demos
  ([the launchers](PROJECT-REFERENCE.md#docs-build-launch-a-demo)).
  The character, combat and Rolf launchers open the game's own scenes in
  `src/OpenGoldBox/godot`; build the game first with `build-opengoldbox.cmd`.

From PowerShell at the repository root:

```powershell
.\build-opengoldbox.cmd
.\demos\review-character.cmd
```

The other launchers work the same way. Map inspection also needs the native
exporter built by `.\build.cmd`. Open `demos/godot/project.godot` for editor use.

The demos reuse the engine and rules in the root `src/`, authored assets in
`art/` and `data/`, and tests in `tests/`. Native inspection utilities remain in
`tools/`. Build output remains in `build/godot/`; the demo DLL and imported
portrait copies go to `demos/godot/bin/`. Captures and isolated test profiles
remain under the root `user-data/`. The demos find the original game files as
the game does ([Technical architecture](PROJECT-REFERENCE.md#docs-tech-finding-the-games-folders));
`OPENGOLD_GAME_DIR` names a folder to look in first.

The demos share the game's code in [src/OpenGoldBox](PROJECT-REFERENCE.md#src-opengoldbox-readme) rather than keeping a copy.
See the root [README](../README.md) and
[feature documentation](PROJECT-REFERENCE.md#docs-character-creation) for demo limitations.

The [combat sprite scale demo](../dev_tools/combat_sprite_catalog/README.md#docs-sprite-demo) runs in this demo project.
Launch it with `bash demos/review-sprites.sh` on macOS/Linux or
`demos\review-sprites.cmd` on Windows after building the demo extension.

<a id="demos-readme-equipment-sprite-demo"></a>
#### Equipment sprite demo

Run `.\demos\review-equipment.cmd` from PowerShell after building the demo
extension. Double-click a weapon in the left list (or press Enter) to equip it.
Use the separate **Shield: On/Off** button to toggle the shield.
The **Equip** / **Unequip** buttons also remain available;
the enlarged **Ready** and **Action** previews update immediately. Arrow keys
select items, and Tab/Enter reach and activate the buttons.

The temporary inventory contains one of all 47 weapon types in the artwork
catalog (including Wand) and one Shield. Unequip the weapon for Unarmed or
shield-only previews. Equipping another weapon replaces the current weapon;
two-handed weapons and shields cannot be equipped together, in either order.
Compatible shields stay equipped during weapon swaps. A rejected swap leaves
the previous weapon, shield, and both previews unchanged.
The demo creates a temporary real `CampaignParty`. Its buttons call the same
`CampaignParty::equip` / `unequip` operations as the game, including SRD weapon
metadata, transactional swaps, hand limits, and profile validation. All 47
reviewer weapon types have rules conversions. The initial fixture inventory is
populated before joining the party, so the shop's 16-item purchase limit does
not restrict this review. No player saves or artwork assignments are changed.

Equipment rendering preserves the saved head, torso, clothing, legs, colors,
and size. The catalog supplies weapon-appropriate arms and equipment, not a
replacement character body. The game party preview, campaign/training combat,
combat showcase and this demo all call `ResolvedCombatAppearance::icon`.

The demo finds the original game files as the game does. Missing/deleted artwork mappings visibly report an unarmed fallback on the
saved body. Different weapons may share equipment artwork. Close with Windows X or Ctrl+X.

`opengold_godot_equipment_demo` tests all weapons and shield combinations with
authored fixtures. To check the real local artwork and capture the screen:

```powershell
godot --path demos/godot --script "$PWD/tests/equipment_sprite_demo_tests.gd" -- --original --capture
```

Use an absolute script path if launching outside the repository root. Captures
are written to `build/equipment-demo-screenshots/` and remain untracked.

<a id="demos-readme-relocation-validation"></a>
### Relocation validation

The demo build and all 12 native tests pass. Headless character, training combat,
map inspector, and sound-board checks pass from this directory.
The standalone Rolf `--tour-check` starts and passes.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/demos/README.md).

<a id="docs-ai"></a>
### Combat AI

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/AI.md).

<a id="docs-architecture-review"></a>
### Architecture review — 2026-11-25

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/ARCHITECTURE-REVIEW.md).

<a id="docs-art"></a>
### Original game artwork

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/ART.md).

<a id="docs-buck-rogers"></a>
### The Buck Rogers games

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/BUCK-ROGERS.md).

<a id="docs-build"></a>
## Building OpenGoldBox and the demos

This guide covers the three separate builds in this repository: the native core
and its tests, the OpenGoldBox game, and the reference demos. Install the
prerequisites in [Development installation](PROJECT-REFERENCE.md#docs-install) first.

| Build | Windows | macOS and Linux | Build tree | Output |
| --- | --- | --- | --- | --- |
| Native core and tests | `.\build.cmd` | `./build.sh default` | `build/` | libraries, tests, `opengold_maps` |
| Game | `.\build-opengoldbox.cmd` | `./build.sh` | `build/game/` (Windows), `build/macos-universal/` (macOS), `build/linux/` (Linux) | `win-package/opengoldbox.exe`, `mac-package/OpenGoldBox.app`, `linux-package/opengoldbox.x86_64` |
| Demos | `.\demos\build-rolf.cmd` | see [the demos](PROJECT-REFERENCE.md#docs-build-the-demos) | `build/godot/` | `demos/godot/bin/opengold_godot.dll` |

On macOS and Linux, `./build.sh` with no options builds the game and re-exports
it, and runs no tests. Run it after every change you want to see in the app: the
app carries its own copy of the scenes, so it does not change until it is
exported again.

Keep the game and demo trees separate. The demos' `build_profile.json` trims the
generated Godot bindings and removes classes the game needs, so one tree cannot
serve both.

Project-owned C++ targets treat compiler warnings as errors, including the
standalone creature editor, combat tester and party tester. Dependencies retain
their own compiler flags. Build entry points also stop on CMake developer and
deprecation warnings; a failed configuration or compilation never runs tests or
launches an older executable.

The checkout's folder may have any name and live anywhere. CMake writes a build
folder's full path into its `CMakeCache.txt` and refuses to use the folder from
another path, so a checkout that is renamed or moved cannot reuse its build
folders. Every launcher (`build.sh`, `build.cmd`, `build-opengoldbox.cmd`, the
`play-opengoldbox` scripts and the dev tools' `run.sh`) runs
`cmake/remove_moved_build_dir.cmake` before it configures: a build folder made at
another path is deleted, with a message saying so, and built again from scratch.
Running `cmake --preset` yourself skips that check; delete the old build folder
first.

<a id="docs-build-before-you-build"></a>
### Before you build

On Windows, the helper scripts expect Visual Studio Build Tools at
`C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools`. They load its
developer environment and use its bundled CMake, so they run from a plain
PowerShell or VS Code terminal. With another installation, run the equivalent
`cmake` commands below from a Visual Studio Developer PowerShell.

The Godot builds also need Git and Python 3.8+ (the first configure fetches and
generates [godot-cpp](https://github.com/godotengine/godot-cpp)), and Godot 4.7.2
([What to install](PROJECT-REFERENCE.md#docs-install-what-to-install)) on `PATH`; on macOS
CMake also finds it in `/Applications/Godot.app` or `/Applications/Godot_mono.app`.
On Windows the `python` on `PATH` may be a Microsoft Store stub; install
a real interpreter with `winget install --id Python.Python.3.12 -e`, or pass
`-DPython3_EXECUTABLE=C:/path/to/python.exe` when configuring.

Optionally install [ccache](https://ccache.dev) (`winget install --id Ccache.Ccache -e`
on Windows, `brew install ccache` on macOS). When CMake finds it, compiled objects
are cached across build directories and worktrees, so a fresh checkout reuses
what another one already compiled. Open a new terminal after installing so
`ccache` is on `PATH`. Test sources that embed their checkout path
(`OPENGOLD_SOURCE_DIR`) still recompile in each worktree.

Original game files are never built or copied into the repository. Anything that
reads them finds each game's folder by its files, upward from the checkout to
the home folder ([Technical architecture](PROJECT-REFERENCE.md#docs-tech-finding-the-games-folders)); the
`OPENGOLD_GAME_DIR` environment variable adds a folder to look in first, such as
the directory containing the DAX files:

```powershell
$env:OPENGOLD_GAME_DIR = 'C:\Games\POOLRAD'
```

<a id="docs-build-native-core-and-tests"></a>
### Native core and tests

The native build compiles the formats, core, rules interface, the Original rules
(`opengold_original_systems` and `opengold_rules_original`, the default rules)
and the SRD module as C++20, plus the native test suite, the `opengold_maps`
exporter and the other native tools (`opengold_creatures`,
`opengold_import_edits`, `opengold_census`, `opengold_scripts`,
`opengold_magic_items`, `opengold_campaign_sim`, `opengold_encounter_balance`).
It needs neither Godot nor Python.

Windows:

```powershell
.\build.cmd
```

macOS and Linux:

```bash
./build.sh default --test
```

`build.cmd` configures the `default` preset (RelWithDebInfo, Ninja), builds,
then runs every test in parallel; only a failed configuration or build stops it
before the tests. `build.sh`
builds the preset it is given, or the platform's game preset with none, and
runs tests only when asked:

| `build.sh` option | Effect |
| --- | --- |
| *(none)* | Build the game and re-export it: `mac-package/OpenGoldBox.app` on macOS; `linux-package/` and [the package for players](PROJECT-REFERENCE.md#docs-build-the-package-for-players-2) on Linux. No tests. |
| `--test` | After building, run the native tests (everything except the Godot runtime checks). |
| `--test-all` | After building, run every test, including the Godot runtime checks. |
| `--test=NAME[,NAME...]` | After building, run only the named tests, to check a failing test without the whole suite: `./build.sh --test=town_services,localization_check`. A name may leave out its `opengold_` or `opengold_godot_` prefix, and also runs the numbered checks a test is divided into (`town_services` runs `opengold_godot_town_services_0` to `_2`); a name that matches no test stops the run before any test runs. The setup a test needs, such as the Godot project's import, runs with it. |
| `--package` | macOS: also write [the disk image players download](PROJECT-REFERENCE.md#docs-build-the-package-for-players-1). |
| `default`, `debug`, `macos-universal`, `linux` | Build that preset instead of the platform default. |
| `linux-release` | The Linux package for players, built against glibc 2.28. Run it through `tools/linux_release_build.sh`, which builds it in its container (see [the package for players](PROJECT-REFERENCE.md#docs-build-the-package-for-players-2)). |

`build.sh` runs the `cmake` named by the `CMAKE` environment variable, if set,
and builds with as many jobs as `JOBS` says, or one per processor; the macOS CI job runs
`JOBS=3 ./build.sh --package`. Before a push to main, run the game's suite with
`tools/prepush_tests.py`, which leaves out the tests labelled `playthrough` when
a change cannot affect them
([the full suite](PROJECT-REFERENCE.md#docs-testing-the-full-suite-including-godot-and-localization)).

Both scripts always build the checkout they live in, whatever the current
directory, and never run tests after a failed build. The equivalent manual
commands are:

```powershell
cmake --preset default
cmake --build --preset default
ctest --preset default
```

The `debug` preset builds an unoptimized tree in `build/debug`. Its tests take
15 to 20 minutes rather than under one, mostly because MSVC's debug library
checks every container access, so use it for occasional deeper checks rather
than every change:

```powershell
.\build.cmd debug
```

```bash
./build.sh debug --test
```

The project's own targets build at a high warning level: `-Wall -Wextra` with
Clang and GCC (plus `-Wshadow` on both, which reports the hidden names MSVC
rejects, and `-Wshorten-64-to-32` on Clang, which reports the narrowing MSVC
warns about) and `/W4 /permissive-` with MSVC. Every warning in them is an
error, in the native core, the game, the demo and the dev tools alike. Fetched
code such as godot-cpp keeps its own flags. To build past a warning while
investigating it, configure with `--compile-no-warning-as-error`. The
[cross-platform guide](CROSS-PLATFORM-GUIDE.md) lists the warnings MSVC reports
that Clang and GCC let through, and what to write instead.

When running these by hand, check the build output for errors before trusting
`ctest`: a target that fails to relink leaves its previous binary in place, and
`ctest` then reports a pass against stale code.

<a id="docs-build-the-game"></a>
### The game

The game is a Godot GDExtension plus a Godot export. See
[docs/PROJECT-REFERENCE.md](PROJECT-REFERENCE.md#src-opengoldbox-readme) for launch options,
settings and game-specific checks.

<a id="docs-build-windows"></a>
#### Windows

Install the Windows x64 debug export template that matches your Godot editor at
`build/export-templates/windows_debug_x86_64.exe`, with
`windows_debug_x86_64_console.exe` from the same archive beside it, or pass its
location to the helper:

```powershell
.\build-opengoldbox.cmd
.\build-opengoldbox.cmd -DOPENGOLDBOX_DEBUG_TEMPLATE=C:/path/to/windows_debug_x86_64.exe
```

The helper configures `build/game` with `OPENGOLD_BUILD_GAME=ON` in
`RelWithDebInfo`, builds, runs the native and headless Godot tests, and fills
`win-package/` with the executable, CMD launcher, PCK, GDExtension DLL, rules
data and runtime DLLs. Keep that folder together. Run the game with:

```powershell
.\win-package\opengoldbox.exe
```

From `cmd.exe`, use `win-package\opengoldbox.console.exe`, which waits for the
game, returns its exit code and then restores the prompt.

To pull the latest, build without the tests and start the game in one step, run
`play-opengoldbox.cmd`. It is meant for a desktop shortcut: point one at
the script in your checkout (Target `C:\path\to\OpenGold\play-opengoldbox.cmd`,
Start in the checkout's folder). It configures `build/game` the first time,
and its window stays open only when the pull or the build fails. After a
failed pull it can go on with the copy you have.

To rebuild only the game target after configuring:

```powershell
cmake --build build/game --target OpenGoldBox
```

<a id="docs-build-the-package-for-players"></a>
##### The package for players

Ordinary repository builds include the in-game testing tools with any CMake
build type. Configure with `-DPRODUCTION_BUILD=ON` to compile out the tools
and their shortcut for a public package. On macOS use
`./build.sh --package --production`. On Linux use
`tools/linux_release_build.sh --production`. On Windows pass
`-DPRODUCTION_BUILD=ON` to `build-opengoldbox.cmd`.
The public tag workflow and `tools/release.py` enable the flag on all three
platforms. To reuse a production build directory for development, configure it
with `-DPRODUCTION_BUILD=OFF`.


`win-package/` also collects development leftovers, so every build stages the
package players get in `build/game/package/OpenGoldBox/` and zips it as
`build/game/OpenGoldBox-<version>-windows-x86_64.zip`. It holds only the executables, the
PCK, the DLLs, `data/`, `LICENSE.txt` and `THIRD-PARTY-NOTICES.txt`, and none
of the new art, which is a separate download ([`asset-pack`](../dev_tools/replacement_art_creator/README.md#asset-pack-readme)); the
notices for the Godot Engine and its third-party components are written by the
Godot that built the export, so they match it. The build fails if the package
holds any file the original game's MD5 manifest names, any `.DAX`, a
`settings.cfg`, a `.TMP` file or any of the new art. Players unzip it anywhere, including a
read-only folder: settings and saves go to
`%APPDATA%\OpenGold` (see
[configuration](CAMPAIGN-GUIDE.md#docs-configuration)). The package uses the debug export
template, so `opengoldbox.console.exe` shows the engine's messages when a
player reports a problem. The executable carries the app icon and the version,
which comes from `project()` in the top-level `CMakeLists.txt`.

The build also writes `build/game/OpenGoldBox-<version>-windows-symbols.zip`, for
you: keep it with the release. It reads
[crash reports](CAMPAIGN-GUIDE.md#docs-configuration-crash-reports) down to functions.

The executables and DLLs import only each other, the bundled Visual C++ runtime
and libraries that ship with Windows 10 and later, so the package needs no
Redistributable installed. Windows 10 is the oldest version it expects.

`opengold_windows_package_smoke`, a ctest check that copies the Pool of Radiance
folder the game finder locates (`OPENGOLD_GAME_DIR`, `OPENGOLD_GOLDBOX_DIR` or
[the usual places](PROJECT-REFERENCE.md#docs-tech-finding-the-games-folders)) and skips when it finds none,
installs the package under `Program Files Prüfung 冒険` and a copy of the
original files under `Pool of Radiance Daten ü 冒険`, makes both read-only, and
runs the packaged game with a fresh profile, a `PATH` of only the Windows
folders and no `OPENGOLD_*` overrides. It checks that the first launch waits in
setup without writing settings, then plays character creation, shops, combat
and recovery, saves, restarts and restores the saves. It also runs two copies at
once and crashes the game on purpose to check the report, and that nothing was
written into the install. Run it alone with:

```powershell
ctest --test-dir build/game -R windows_package_smoke --output-on-failure
```

On a clean Windows machine or VM, which that check cannot stand in for, unzip
the package and check by hand:

1. `opengoldbox.exe` starts with no Visual C++ Redistributable or Godot
   installed, and asks for the language, then the game folder.
2. A wrong folder, an empty one and one missing a `.DAX` return to folder
   selection with a message; a copy whose files differ shows the MD5 warning.
3. After **Continue**, quit and start again: setup is not asked again, and a
   saved campaign loads.

Last run on 2026-10-30: Windows 10 Home 10.0.19043, Godot 4.7.2-stable
(official) with its debug export template, MSVC 19.51.36256, godot-cpp
e83fd0904c13356ed1d4c3d09f8bb9132bdc6b77. The smoke check passed; the clean
machine steps have not been run yet.

<a id="docs-build-macos"></a>
#### macOS

Install the Godot macOS export templates matching your editor, then:

```bash
./build.sh
open mac-package/OpenGoldBox.app
```

To build without the tests and start the game in one step, open
`play-opengoldbox.command`. It is meant for a desktop shortcut: make one with
`ln -s "$PWD/play-opengoldbox.command" ~/Desktop/OpenGoldBox` in the checkout,
then double-click it. Terminal shows the build and closes once the game
starts (the first time, macOS asks whether Terminal may control Terminal, to
close its window); it stays open only when something goes wrong.

Quit the game before building again. The export stops with "The game is
running from ..." while it runs, because Godot reads each scene from the
game's `.pck` when it needs one: a running game handed a rewritten `.pck` can
no longer open its screens. Begin Adventuring, for one, then does nothing
until the game is restarted. Linux's export checks the same; on Windows the
running game holds its files.

Add `--test` for the native tests or `--test-all` for every test, including the
Godot checks. The script runs these commands:

```bash
cmake --preset macos-universal
cmake --build --preset macos-universal
ctest --preset macos-universal
```

This builds a universal (`arm64` and `x86_64`) app bundle, ad hoc signed for
local testing. The preset uses Ninja, which compiles on every core; a tree
configured earlier with Unix Makefiles must be deleted once
(`rm -rf build/macos-universal`) before it configures again.

<a id="docs-build-the-package-for-players-1"></a>
##### The package for players

```bash
./build.sh --package
```

This also writes two files in `build/macos-universal/`:

- `OpenGoldBox-<version>-macos.dmg`, for players: the app (about 220 MB, without
  the new art, which is a separate download) and a
  link to Applications to drag it onto. The build opens the finished image,
  verifies the app's signature and starts it once.
- `OpenGoldBox-<version>-macos-symbols.zip`, for you: keep it with the release.
  It reads [crash reports](CAMPAIGN-GUIDE.md#docs-configuration-crash-reports) down to source lines.

Each build of the app adds `LICENSE.txt` and `THIRD-PARTY-NOTICES.txt` to its
`Contents/Resources`, and fails if the bundle holds any file the original game's
MD5 manifest names, any `.DAX`, a `settings.cfg`, a `.TMP` file or any of the
new art. As on Windows,
the app uses the debug export template, so a crash leaves a full backtrace. The
version comes from `project()` in the top-level `CMakeLists.txt`; raise it for a
release, since it is the only thing in a crash report that names the build.

The app is ad hoc signed, not notarized, because that takes an Apple Developer ID
certificate. macOS therefore refuses to open a downloaded copy at first. The
player opens it once, sees the refusal, then chooses **Open Anyway** in System
Settings > Privacy & Security.

`opengold_macos_package_smoke`, a ctest check that copies the Pool of Radiance
folder the game finder locates (`OPENGOLD_GAME_DIR`, `OPENGOLD_GOLDBOX_DIR` or
[the usual places](PROJECT-REFERENCE.md#docs-tech-finding-the-games-folders)) and skips when it finds none,
installs the app under `Programme Prüfung 冒険` and a copy of the original files
under `Pool of Radiance Daten ü 冒険`, makes both read-only, and runs the app with
a fresh home folder, a `PATH` of only the system's tools and no `OPENGOLD_*`
overrides. It checks that the first launch waits in setup without writing
settings, then plays character creation, shops, combat and recovery, saves,
restarts and restores the saves. It also runs two copies at once and crashes the
game on purpose to check the report; that crash exits quietly once the engine has
logged it, so it leaves macOS no crash report and no "quit unexpectedly" box.
Nothing may be written into the app. Run it
alone with:

```bash
OPENGOLD_GAME_DIR=/path/to/POOLRAD ctest --preset macos-universal -R macos_package_smoke --output-on-failure
```

On another Mac, or a clean user account, which that check cannot stand in for,
download the image from a browser and check by hand:

1. Drag the app to Applications. Opening it is refused once, and **Open Anyway**
   starts it, with no Godot or developer tools installed.
2. It asks for the language, then the game folder. A folder in Documents or on an
   external drive brings up macOS's permission request, and the game reads it.
3. After **Continue**, quit and start again: setup is not asked again, and a saved
   campaign loads.

Checked automatically on 2026-10-30: macOS 26.6.2 on Apple silicon, and the Intel
build started under Rosetta, Godot 4.7.2-stable (official) with its debug export
template. The hand steps have not been run yet.

<a id="docs-build-linux"></a>
#### Linux

Install the Godot Linux export templates matching your editor (see
[Development installation](PROJECT-REFERENCE.md#docs-install-linux-bazzite-and-ubuntu)). The first configure needs a
GCC that has the static libstdc++, which godot-cpp links into the game library
so that it does not depend on the player's libstdc++. Bazzite's own GCC lacks
it, so use Homebrew's there; CMake remembers the compiler afterwards:

```bash
CC=gcc-16 CXX=g++-16 ./build.sh
./linux-package/opengoldbox.x86_64
```

The script runs `cmake --preset linux` and `cmake --build --preset linux`, and
`ctest --preset linux` with `--test` or `--test-all`. The export is laid out as
on Windows: the executable, `opengoldbox.pck` and `opengoldbox_game.so` side by
side, with `data/` next to them.

<a id="docs-build-the-package-for-players-2"></a>
##### The package for players

Every build also writes two files in `build/linux/`:

- `OpenGoldBox-<version>-linux-x86_64.tar.gz`, for players, without the new art,
  which is a separate download: an
  `OpenGoldBox` folder to unpack anywhere and start with `opengoldbox.x86_64`.
  Its game library has its debug information stripped.
- `OpenGoldBox-<version>-linux-symbols.tar.gz`, for you: the unstripped library,
  to keep with the release. It reads [crash reports](CAMPAIGN-GUIDE.md#docs-configuration-crash-reports)
  down to source lines.

As on the other systems, the package gets `LICENSE.txt` and
`THIRD-PARTY-NOTICES.txt`, uses the debug export template, and the build fails
if it holds any original game file, a `settings.cfg`, a `.TMP` file or any of
the new art.

<a id="docs-build-which-linux-systems-it-runs-on"></a>
###### Which Linux systems it runs on

glibc tags each function it exports with the glibc version that introduced it,
and the linker records the newest tag the build machine's glibc offers. A
system whose glibc lacks one of those tags refuses to load the game. So a
package runs only on systems whose glibc is at least as new as the build
machine's: one built on Bazzite 44 needs glibc 2.43, newer than Ubuntu 24.04's.

The package for players is therefore built in an AlmaLinux 8 container, whose
glibc is 2.28, the same Godot's own Linux export templates need:

```bash
tools/linux_release_build.sh --test-all
```

The first run creates the [distrobox](https://distrobox.it) container
`opengold-alma8` (Bazzite ships distrobox; elsewhere install it and podman) and
installs GCC 14 from `gcc-toolset-14`, CMake, Ninja, ccache, Python 3.11 and
the libraries Godot needs; ccache lets later runs reuse the compiled objects.
Every run then builds the `linux-release` preset into
`build/linux-release/` and `linux-package/`, with the same options as
`./build.sh`. The container shares your home folder, so Godot, its export
templates and `OPENGOLD_GAME_DIR` are the host's, and the package smoke check
runs on glibc 2.28. The preset sets `OPENGOLD_MAX_GLIBC` to 2.28, and the
package step then fails if the executable or the game library needs a newer
glibc, naming the functions that do.

Such a package runs on x86_64 distributions with glibc 2.28 or newer: RHEL,
AlmaLinux and Rocky 8, Debian 10, Ubuntu 20.04, Fedora 29, SteamOS 3 and
anything later. It does not run on musl distributions such as Alpine, and
there is no ARM build. godot-cpp links libstdc++ into the game library, so the
player's libstdc++ version does not matter.

GCC 14 warns about a few things GCC 16 does not; the build turns its warnings
into errors as everywhere, except `maybe-uninitialized`, which GCC before 15
reports falsely for `std::optional` and which GCC 16 still checks.

`opengold_linux_package_smoke`, a ctest check that copies the Pool of Radiance
folder the game finder locates (`OPENGOLD_GAME_DIR`, `OPENGOLD_GOLDBOX_DIR` or
[the usual places](PROJECT-REFERENCE.md#docs-tech-finding-the-games-folders)) and skips when it finds none,
runs the same steps as the macOS check: the package and a copy of the original
files under non-ASCII folder names, both read-only, a fresh home folder, a `PATH`
of only the system's tools and no `OPENGOLD_*` or `XDG_*` overrides. It also
starts the game once in a real window, which needs a desktop session: the
graphics driver then loads the system's libstdc++ into the game, which headless
runs never do. Run it alone with:

```bash
ctest --preset linux -R linux_package_smoke --output-on-failure
```

Checked automatically on 2026-11-07: Bazzite 44 (x86_64), GCC 16.2 from
Homebrew, Godot 4.7.2-stable (official) with its debug export template. It has
not been run on another distribution yet.

<a id="docs-build-releasing-on-github"></a>
### Releasing on GitHub

`tools/release.py` builds this platform's package for players and uploads it to
a draft GitHub release, on macOS, Linux and Windows. Run it from a clean
checkout of `main` that matches `origin/main`, with the GitHub CLI logged in
(`gh auth login`) and `OPENGOLD_GAME_DIR` set:

```bash
tools/release.py
```

On Windows, from PowerShell:

```powershell
python tools\release.py
```

It runs `./build.sh --test-all --package` on macOS,
`tools/linux_release_build.sh --test-all` on Linux, or
`build-opengoldbox.cmd` on Windows, so nothing untested is uploaded and the
Linux package runs on glibc 2.28 and newer ([which systems](PROJECT-REFERENCE.md#docs-build-which-linux-systems-it-runs-on)).
It then uploads the disk image, the `.tar.gz` or the `.zip` to the draft release
`v<version>`, the version being `project()`'s in `CMakeLists.txt`. The first
platform creates the draft at the current commit; the next one, built from the
same commit, adds its package to it. It refuses a published release and a draft
made from another commit, so raise the version for each release.

It does not upload the new art, which is a separate download
([`asset-pack`](../dev_tools/replacement_art_creator/README.md#asset-pack-readme)).

It never publishes. A draft is visible only to people who can push to the
repository: check its files on GitHub, write the notes, then publish it there,
which creates the tag. The debug symbols archive stays with you; the script
prints where it is.

<a id="docs-build-github-actions"></a>
#### GitHub Actions

Native and CMake pull requests to main run `native-pr.yml` on x64 MSVC
and AlmaLinux 8 with GCC 14 and GNU ld. Both link the UA session and
original class facts tests and run only the asset-free class facts test.
The Windows job also builds the game's extension (`opengoldbox_game`), so code
Visual Studio's compiler rejects there stops the pull request. Its check,
**Windows game build**, must pass before a pull request can merge into `main`; a
pull request without native changes skips it, which counts as a pass.

The workflow in `.github/workflows/build.yml` builds the three packages for
players on GitHub's own machines, with Godot 4.7.2 and its export templates
downloaded from Godot's releases:

- **Windows:** `windows-2025` with Visual Studio's compiler, the `build/game`
  tree of `build-opengoldbox.cmd`. It produces the `.zip` and its symbols.
- **macOS:** `macos-15`, `./build.sh --package`. It produces the disk image and its
  symbols.
- **Linux:** the `linux-release` preset in an AlmaLinux 8 container, as
  `tools/linux_release_build.sh` builds it, so the `.tar.gz` runs on glibc 2.28
  and newer. Its tests run as an ordinary user, since root reads even the locked
  folders the game finder must pass over.

On a tag or a run by hand, each then runs every test. The original game files
are never on GitHub, so the checks that need them skip themselves; everything
else must pass. The packages and the symbols archives are kept with the run,
under **Artifacts**.

It runs in three cases:

- **A push to `main`** that touches the code, data, art, tests, tools or build
  files. Only the Windows job runs: it builds and packages the game and compiles
  its tests, but does not run them or keep the package. It reports every file
  Visual Studio's compiler rejects, so check it after pushing from macOS or
  Linux. Pushes take turns, and only the newest waiting one is built.
- **A version tag.** Pushing `v<version>` (the version in `CMakeLists.txt`'s
  `project()`) builds the tag and attaches the three packages to its release.
  If the tag has no release yet, the workflow creates one as a draft. A package
  the release already holds, such as one `tools/release.py` uploaded after the
  full tests with the game files, is kept. A tag that does not match the
  version fails, and nothing is uploaded.
- **By hand.** On GitHub, **Actions > Build > Run workflow** builds any branch,
  or from a terminal: `gh workflow run build.yml --ref main`. A run started by
  hand attaches nothing to a release.

A full run takes about 25 to 35 minutes: Linux finishes first, then Windows, then
macOS, whose universal app is compiled twice. Watch it under **Actions** on
GitHub, or with `gh run watch`.

The [Godot timing workflow](../.github/workflows/godot-timing.yml) runs on
relevant pull requests and pushes to `main`. It builds the demo extension on
macOS, prepares the project, then repeats the sprite cadence, body review,
and equipment demo checks ten times each with one busy worker per logical CPU.
The repetition step has an eight-minute limit, and each of the three checks a
60-second one: the Intel runner's speed varies widely from run to run.
It uses the Intel runner `macos-15-intel`: GitHub often has no free arm64 macOS
runner and then fails the job after 15 minutes without running it. GitHub plans to
retire its Intel macOS runners in 2027, so the job must move again by then.
Run it on demand with `gh workflow run godot-timing.yml --ref main`.

<a id="docs-build-making-a-release-with-it"></a>
##### Making a release with it

1. Raise the version in `project()` in the top-level `CMakeLists.txt`, for
   example to `0.2.0`, and push the commit to `main`. Each release needs a new
   version: it is the only thing in a crash report that names the build.
   The version follows [Semantic Versioning](https://semver.org) and started
   at `0.0.1`: raise the third number for fixes, the second for new features
   and the first for incompatible changes, such as saves that no longer load.
   It is three numbers only, since CMake accepts no suffix such as `-beta`.
2. Tag that commit and push the tag:

   ```bash
   git tag v0.2.0
   git push origin v0.2.0
   ```

3. Wait for the run the tag starts to finish (Actions > Build). If any
   platform fails, nothing is uploaded; fix it on `main`, then move the tag to
   the fixed commit and push it again (`git tag -f v0.2.0`,
   `git push -f origin v0.2.0`).
4. Open the draft release under **Releases** on GitHub. Check that it holds the
   `.zip`, the `.dmg` and the `.tar.gz`, write the notes, and publish it.

To also ship packages tested with the original game files, run
`tools/release.py` on each system between steps 1 and 2. Its draft then
already holds those packages, and the workflow keeps them.

<a id="docs-build-moving-to-another-godot-version"></a>
##### Moving to another Godot version

The workflow downloads the Godot named in two lines near its top:

```yaml
GODOT_VERSION: 4.7.2
GODOT_RELEASE: https://github.com/godotengine/godot/releases/download/4.7.2-stable
```

Change both to the new version, which must be one Godot publishes on
[its releases page](https://github.com/godotengine/godot/releases), and keep it
the same as the Godot used for local builds, so CI checks what players get. Then
start a run by hand to check it before tagging a release.

The workflows check each Godot download against `.github/godot-sha512.txt` and
stop if it differs. Replace its four lines with the same files' lines from the new
release's `SHA512-SUMS.txt`.

The packages are not signed. macOS refuses the downloaded app until the player
chooses **Open Anyway**, as described under [the macOS package](PROJECT-REFERENCE.md#docs-build-the-package-for-players-1),
and Windows SmartScreen warns before the first start.

<a id="docs-build-the-demos"></a>
### The demos

The demos are reference scenes in `demos/godot/`, backed by the C++ extension in
`demos/src/OpenGold.Godot/`. That extension holds only research tools (sprites,
equipment, sound board); the character, combat and Rolf launchers open the
game's own scenes in `src/OpenGoldBox/godot`, so they need the game build. See
[docs/PROJECT-REFERENCE.md](PROJECT-REFERENCE.md#demos-readme) for what each one shows.

<a id="docs-build-build-the-demo-extension"></a>
#### Build the demo extension

Windows:

```powershell
.\demos\build-rolf.cmd
```

This configures `build/godot` (RelWithDebInfo, `OPENGOLD_BUILD_GODOT=ON`) on every
run, so configuration warnings stay fatal, builds it, runs its tests, and writes
the extension to `demos/godot/bin/`. Any arguments are passed to CMake when it
configures (for example `-DPython3_EXECUTABLE=...`). Close any running demo
before rebuilding, or Windows will not let the DLL be replaced.

The equivalent commands in a developer environment are:

```powershell
cmake -S . -B build/godot -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo -DOPENGOLD_BUILD_GODOT=ON
cmake --build build/godot
ctest --test-dir build/godot --output-on-failure -j 8
```

macOS (see [Combat sprite scale demo](../dev_tools/combat_sprite_catalog/README.md#docs-sprite-demo); only the sprite demo has been
checked on macOS):

```bash
cmake -S . -B build/sprite-demo -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DOPENGOLD_BUILD_GODOT=ON -DOPENGOLD_BUILD_GAME=OFF
cmake --build build/sprite-demo -j 8 \
  --target opengold_godot opengold_combat_sprite_catalog opengold_census
ctest --test-dir build/sprite-demo -L demo --output-on-failure
```

<a id="docs-build-launch-a-demo"></a>
#### Launch a demo

Each Windows launcher refreshes the Godot import cache, then opens its scene.
Each requires the game build or the demo extension, as listed; the map inspector instead requires
`build/opengold_maps.exe` from `.\build.cmd`.

| Demo | Windows launcher | Scene | Requires | Documentation |
| --- | --- | --- | --- | --- |
| Character creation and party | `demos\review-character.cmd` | `character_creation.tscn` | game | [Character creation](PROJECT-REFERENCE.md#docs-character-creation) |
| Combat | `demos\review-combat.cmd` | `combat_demo.tscn` | game | [Combat module and encounter fixtures](CAMPAIGN-GUIDE.md#rules), [Combat demo](PROJECT-REFERENCE.md#docs-combat-demo) |
| Rolf's tour and New Phlan | `demos\review-rolf.cmd` | `rolf_tour.tscn` | game | [Rolf’s tour](CAMPAIGN-GUIDE.md#rolf), [New Phlan](CAMPAIGN-GUIDE.md#phlan) |
| Sound board | `demos\review-sounds.cmd` | `sound_board.tscn` | extension | [Pool of Radiance PC sound data](PROJECT-REFERENCE.md#docs-sound-format) |
| Equipment sprites | `demos\review-equipment.cmd` | `equipment_sprite_demo.tscn` | extension | [docs/PROJECT-REFERENCE.md](PROJECT-REFERENCE.md#demos-readme-equipment-sprite-demo) |
| Combat sprite scale | `demos\review-sprites.cmd` | `combat_sprite_demo.tscn` | builds extension itself | [Combat sprite scale demo](../dev_tools/combat_sprite_catalog/README.md#docs-sprite-demo) |
| Combat body review | `demos\review-combat-bodies.cmd` | `combat_body_review.tscn` | builds extension itself | [Combat artwork assignments](../dev_tools/combat_sprite_catalog/README.md#docs-combat-body-assignments) |
| Map inspector | `demos\review-maps.cmd` | `map_inspector.tscn` | `opengold_maps` | [Maps, wall artwork, and movement](PROJECT-REFERENCE.md#docs-maps) |
| Monster art review | `demos\review-art.cmd` | `monster_art_review.tscn` | — | [Monster-to-art mapping investigation](PROJECT-REFERENCE.md#docs-monster-art-mapping) |

A typical session from PowerShell at the repository root:

```powershell
$env:OPENGOLD_GAME_DIR = 'C:\Games\POOLRAD'
.\build-opengoldbox.cmd
.\demos\review-combat.cmd
```

On macOS, the sprite demo has a bash launcher, `bash demos/review-sprites.sh`.
Any other scene can be opened directly with Godot after building the extension:

```bash
godot --headless --editor --path demos/godot --import --quit
godot --path demos/godot res://scenes/sound_board.tscn
```

Opening `demos/godot/project.godot` in the Godot editor runs the graphics
comparison scene by default.

<a id="docs-build-other-checks"></a>
### Other checks

- **Godot tests registered?** The Godot checks are added only when the tree was
  configured with a Godot option *and* CMake found Godot. Missing checks look
  like a clean run; confirm with `ctest -N` in the build tree.
- **Localization:** `python tools/localization.py --check` runs as the ctest
  `opengold_localization_check` in the game build's tests; the native `default`
  preset does not run it. See [Translation and language support](PROJECT-REFERENCE.md#docs-localization).
- **Before a push:** `tools/prepush_tests.py` runs the game's suite and leaves
  out the `playthrough` tests when a change cannot affect them; see
  [the full suite](PROJECT-REFERENCE.md#docs-testing-the-full-suite-including-godot-and-localization).
- **Tests needing original data** find each game's folder by its files
  ([Technical architecture](PROJECT-REFERENCE.md#docs-tech-finding-the-games-folders)) and skip a game not found. See
  [Native coverage and fuzz testing](PROJECT-REFERENCE.md#docs-testing) and the game README.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/BUILD.md).

<a id="docs-campaigns"></a>
### Campaign guides

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/CAMPAIGNS.md).

<a id="docs-character-creation"></a>
### Character creation

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/CHARACTER-CREATION.md).

<a id="docs-coding_style"></a>
## C++ coding style

<a id="docs-coding_style-scope"></a>
### Scope

Use this style for project-owned C++ source and headers. Preserve the C++20,
Godot 4.x, and GDExtension architecture described in [Technical architecture](PROJECT-REFERENCE.md#docs-tech).
Exclude third-party, generated, build, and packaged files from formatting.
For design and correctness mistakes to avoid, see
[C++ antipatterns](PROJECT-REFERENCE.md#docs-cpp_antipatterns).

This document records the agreed style and the tools that apply it:
**clang-format** for layout and **clang-tidy** for the one rule a formatter
cannot apply safely, required braces. Both come from the same LLVM release;
pin one release in editors and automated checks.

The whole project-owned tree follows this style: every tracked C++ file was
formatted with clang-format 23.1.0 (80a5f503) and every `if`, `else` and loop
body braced with clang-tidy (938a1a9b), each in a commit of its own. Keep it
that way: format every change, and keep large formatting passes in separate
commits.

<a id="docs-coding_style-layout-and-readability"></a>
### Layout and readability

- Indent with four spaces; do not use tabs.
- Use a 100-column line limit. Let the formatter wrap expressions and argument
  lists; indivisible tokens and strings may exceed the limit.
- Put opening and closing braces on their own lines (Allman style).
- Require braces around every `if`, `else`, and loop body, including one-statement
  bodies. An `else if` chain may remain a chain.
- Write one statement per line. Expand short functions and conditionals instead
  of compressing them onto one line.
- Put spaces around binary operators and after commas. Use a space between
  control keywords and their opening parentheses: `if (condition)`.
- Remove trailing whitespace.
- Keep existing naming conventions. Formatting is not a reason to rename symbols.
- Preserve include order; the formatter does not sort includes, to avoid
  introducing include-order problems.
- Put a blank line before and after every function, class, struct, enum and
  namespace definition.
- Put a blank line before and after every other block: an `if`/`else` chain, a
  loop, a `switch`, a `try`/`catch` and a bare `{ }` scope. A block that comes
  first or last in its enclosing block needs none on that side: no blank line
  goes just inside a brace, and clang-format removes one there.

For example:

```cpp
bool attack_hits(int natural, int bonus, int ac) noexcept
{
    if (natural == 20)
    {
        return true;
    }

    return natural != 1 && static_cast<std::int64_t>(natural) + bonus >= ac;
}
```

<a id="docs-coding_style-engineering-rules"></a>
### Engineering rules

- Use C++20, not compiler-specific "latest" language modes.
- Use RAII for every owned resource.
- Prefer values and standard RAII containers. When pointer ownership is needed,
  use `std::unique_ptr` by default; reserve `std::shared_ptr` for genuine shared
  ownership. Raw pointers and references are non-owning views only.
- Preserve architectural boundaries: SRD mechanics belong in
  `opengold_rules_srd5`; Core depends on rules interfaces and owns campaign
  orchestration and transactions; the application injects the rules implementation.
- Keep formatting changes separate from behavioral changes and refactoring.

clang-format handles layout, and clang-tidy checks braces. No tool puts blank
lines around control-flow blocks (clang-format has no option for it, and
neither adds nor removes them), so that rule is checked in review, as are
architectural correctness and ownership.

<a id="docs-coding_style-tools"></a>
### Tools

Use **clang-format** and **clang-tidy** from one LLVM release. The repository
root holds their configuration, and each file's comments give the reason for
its less obvious options:

- `.clang-format`: layout. It never sorts includes, never splits string
  literals (tools/localization.py reads message templates straight out of the
  sources and would lose a split one), and never adds or removes braces.
- `.clang-tidy`: enables only `readability-braces-around-statements`, with
  one-statement bodies included. clang-tidy works from the compiled code, so
  unlike a formatter it knows which identifiers are macros and can add braces
  safely.

Validated with LLVM 23.1.0. Install that release, or another 23.x, and make
`clang-format`, `git-clang-format` and `clang-tidy` available on `PATH`:

- macOS: `brew install llvm`, then add `$(brew --prefix llvm)/bin` to `PATH`.
- Debian/Ubuntu: the `clang-format-23` and `clang-tidy-23` packages from
  [apt.llvm.org](https://apt.llvm.org/).
- Windows: `winget install LLVM.LLVM`, or a release from
  [github.com/llvm/llvm-project/releases](https://github.com/llvm/llvm-project/releases).

Check `clang-format --version` before formatting. Do not rely on a version
bundled with an editor: clang-format's output changes between major releases.
Upgrade deliberately, in a formatting-only change.

<a id="docs-coding_style-formatting"></a>
### Formatting

Format what a change touches. `git clang-format` reformats the lines that
differ from a commit:

```
git clang-format --diff HEAD     # preview the staged and unstaged changes
git clang-format HEAD            # apply it
git diff --check
```

To format a whole file, or check one without editing it (a nonzero exit code
means it differs):

```
clang-format -i src/OpenGold.Rules.Srd5/src/srd5.cpp
clang-format --dry-run -Werror src/OpenGold.Rules.Srd5/src/srd5.cpp
```

Name the files explicitly. Never run the formatter recursively over the working
tree: it would reach godot-cpp and other third-party, generated and build files.

Reformatting moves source lines, so run `python tools/localization.py` and
`python tools/localization.py --check` after formatting, as after any source
change.

<a id="docs-coding_style-checking-braces"></a>
### Checking braces

clang-tidy reads the compile commands of a configured build. The top-level
CMakeLists.txt asks CMake to write `compile_commands.json` into the build
directory (Ninja and Makefile generators; Visual Studio does not write one).
Check a file, or let clang-tidy add the braces:

```
clang-tidy -p build src/OpenGold.Core/src/training_hall.cpp
clang-tidy -p build --fix src/OpenGold.Core/src/training_hall.cpp
```

On macOS, Homebrew's clang-tidy does not find Apple's SDK headers by itself;
add `--extra-arg=-isysroot$(xcrun --show-sdk-path)`. `.clang-tidy` sets
`FormatStyle: file`, so inserted braces follow `.clang-format` (Allman). Review
brace fixes on their own, separately from a formatting pass.

<a id="docs-coding_style-pre-commit-hook"></a>
### Pre-commit hook

`tools/git-hooks/pre-commit` applies both tools to the C++ files a commit
stages, and `tools/git-hooks/commit-msg` refuses a message with a
`Co-Authored-By` line naming Claude or Anthropic: every commit is Edmond
Meinfelder's alone. Turn them on once per clone; worktrees share the setting:

```
git config core.hooksPath tools/git-hooks
```

On each commit that stages C++ files it:

1. Stops if `clang-format` or `git-clang-format` is missing, or is not LLVM 23,
   since another major release would reformat lines nobody changed.
2. Formats the staged lines of the staged C++ files only
   (`git clang-format --staged -- <files>`), so staged JSON is left alone, and
   stages the result. If a file to format also has unstaged changes, re-staging
   it would commit those too, so instead it shows the formatting and stops; run
   the command it names, stage the result and commit again.
3. Runs clang-tidy on each staged file and stops on a missing brace. It uses
   the first of `build`, `build/game`, `build/debug`, `build/macos-universal`
   and `build/linux` that has a `compile_commands.json`. Without clang-tidy or such a build, and
   for a header that only compiles inside the file including it, it says the
   braces were not checked and lets the commit through.

`git commit --no-verify` skips the hook for one commit.

<a id="docs-coding_style-editor-integration"></a>
### Editor integration

Point the editor at the pinned clang-format binary and the repository's
`.clang-format` rather than a bundled copy: in VS Code, set
`C_Cpp.clang_format_path` (C/C++ extension) or `clangd.path`; CLion and Xcode
plug-ins take the same binary. Since the tree is already in the style,
format-on-save is safe.

<a id="docs-coding_style-whole-tree-passes"></a>
### Whole-tree passes

A pass over every file, such as a clang-format upgrade, goes in a commit of its
own over the tracked files (`git ls-files '*.cpp' '*.h'`). Review the diff, run
`git diff --check`, rebuild the game, demo and dev-tool targets, and run the
tests and the localization check.

For a whole-tree clang-tidy fix, give it the compile commands of every target
(the game and demo builds together cover them all). Do not let
`run-clang-tidy -fix` fix headers in the same run as the source files: a
header reached through two include paths (`archive_io.h` and
`../src/OpenGold.Core/src/archive_io.h`) gets the same fix applied more than
once, nesting braces. Fix the source files with `-header-filter='^$'`, then
each header once, from one file that includes it, with a header filter naming
only that header. Afterwards, check that comments heading an `else` branch did
not move into the block before it.

The [pre-commit hook](PROJECT-REFERENCE.md#docs-coding_style-pre-commit-hook) keeps each commit in the style; there
is no CI check.

<a id="docs-coding_style-references"></a>
### References

- [clang-format style options](https://clang.llvm.org/docs/ClangFormatStyleOptions.html)
- [clang-tidy](https://clang.llvm.org/extra/clang-tidy/) and
  [readability-braces-around-statements](https://clang.llvm.org/extra/clang-tidy/checks/readability/braces-around-statements.html)

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/CODING_STYLE.md).

<a id="docs-combat-demo"></a>
## Combat demo

The combat demo is part of the game, so build the game as
[Building OpenGoldBox and the demos](PROJECT-REFERENCE.md#docs-build-the-game) describes for your system (it lists the
prerequisites, including Godot and its export templates), then start it with
`--combat-demo` after `--`. Run these from the checkout's root.

Windows, from PowerShell:

```powershell
.\build-opengoldbox.cmd
.\win-package\opengoldbox.exe -- --combat-demo
```

macOS:

```bash
./build.sh
./mac-package/OpenGoldBox.app/Contents/MacOS/OpenGoldBox -- --combat-demo
```

Linux (see [Building OpenGoldBox and the demos](PROJECT-REFERENCE.md#docs-build-linux) for the GCC the first configure needs):

```bash
./build.sh
./linux-package/opengoldbox.x86_64 -- --combat-demo
```

`build-opengoldbox.cmd` also runs the tests; `build.sh` runs none unless given
`--test` or `--test-all`. Quit the game before building again on macOS and
Linux. The other flags below go after the same `--`; every option the game
reads is listed in [Command-line options](CAMPAIGN-GUIDE.md#docs-configuration-command-line-options).

The normal language and game-folder setup runs first. The demo then opens the
same campaign combat screen and encounter handoff with six level-one heroes:
Fighter, Paladin, Cleric,
Ranger, Rogue, and Bard. The Fighter is a Goliath. Each hero has a class-trained
weapon and armor equipped. Fourteen Kobolds occupy every square of the outer
ring around the compact party formation. The demo uses the SRD 5.2.1 combat
rules, the portable `combat_zoom` setting, and art decoded at runtime from the
player's installed Pool of Radiance files. No original assets are included in
the repository or package.

Use the existing combat buttons and click highlighted targets. Every class's
level 1-4 features are available: class actions are in the A-key action cycle
and the Bonus Action dropdown, and Space uses the selected action.
Open Cast (C) for the acting character's spells, including cantrips. Inventory
(I) opens the selected character's items and U opens the acting character's.
Choose an item with the mouse or arrow keys. Enter offers its available
actions. Use starts targeting when the item needs a target. Equip and Unequip
apply immediately when the rules allow them. Below the controls, the
prompt and the turn's status head the log panel and stay in view; the log under
them follows its newest lines unless the player scrolls back. The prompt says what finishes
the selected action. In Move, left-click a reachable square to follow a path
there or an enemy to attack with the equipped weapon. If the weapon cannot
reach, the character stays put. Click a highlighted creature to target a
spell, or hover over a square to preview an area and left-click to cast.
For Fire Storm, click each cube and finish with Cast spell or Enter.
Right-click the battlefield to cancel reversible targeting. Under Original
rules, a spell with a casting time asks for its target first and then goes off
by itself when its caster's initiative comes up again. Choose **Choose the
target when the spell goes off** in Spell options to aim it then, as the
original does. If the chosen target is gone by then, the game asks for another.
Use **Abort the spell** explicitly to give up a spell already being
cast. Press Space for an action without a target.
**Options > Interface > Show available moves** starts on. White-bordered dots
mark legal destinations. Green means a weapon attack against an enemy is
available from there, yellow means movement only. An interruption along the
way can change the outcome. Turning dots off leaves the raised gray square
under the acting party member and the gold outline on a different member
selected for inspection.
Clicking another party member shows it ("It is not ...'s turn"); choosing an
action returns to the character whose turn it is, so the next click acts.
**Quick** (beside Flee) hands the member whose turn it is to the computer, as
the original did, until **Take control** or Space. Q puts the selected member
on Quick, Shift+Q puts the whole party on Quick, and M switches Quick magic during Quick turns
(whether Quick members cast spells)
([QUICK-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-quick-1-2026-10-09-quick-combat-as-the-original-game-had-it)).
`python3 tools/playtest.py quick` plays it on the campaign screen with screenshots.
Moving a party member off the edge of the field with an arrow key flees the
fight, as in the original; whether it gets away depends on the enemies' speed
([FLEE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-flee-1-2026-10-08-fleeing-a-fight-as-the-original-game-did)).
**Flee**, at the right of End turn's row, hands the whole party to the game AI:
those who can run for the nearest edge and off it; the rest fight on.

<a id="docs-combat-demo-playing-the-whole-campaign-in-the-window"></a>
### Playing the whole campaign in the window

`python3 tools/playtest.py campaign` plays the campaign from New Phlan to
Tyranthraxus's fall in the game window, with the game's controls. It takes
several hours; `-- --from=STAGE --to=STAGE` or `-- --only=6,17` plays a part,
and `--reuse-route --out FOLDER` plays a route already recorded there.

`opengold_expedition_tests --record-route FOLDER` records the route from the
expedition test: moves, the story's answers, camps and purchases. Wherever that
run changes the party by hand (its levels and healing) it cuts a segment and
writes a save, and `tests/playtest_campaign.gd` loads each save through the Load
screen. So the window play shares the test's party between segments, not its
own. Between them it walks with the arrow keys, answers from the recording, puts
the party on Quick with spells on, and plays as a person would when that is not
enough: it takes control and goes after an enemy Quick cannot see, camps when
hurt, and uses Knock on a door that relocked when its area loaded.

Above Easy each load brings new dice, so a retry can go differently; it also holds
some members back at first or turns Quick magic off, which is what varies a retry
on Easy, where the same moves lose the same way. The report
(`report.txt`) names every fault, lost fight, stuck screen and skipped move, and
`godot.log` holds the game's own errors.

<a id="docs-combat-demo-play-testing-a-chosen-party"></a>
### Play-testing a chosen party

Two optional flags replace the six showcase heroes with up to six pool
characters of chosen classes, in their starting kits, at a chosen level (1-4):

```sh
opengoldbox -- --combat-demo --combat-demo-party=druid,warlock,sorcerer,monk,barbarian,bard --combat-demo-level=4
```

A repeated class takes that class's next pool character.

`tests/playtest_capture.gd` plays such a demo without a person: on each party
member's first turn it saves a screenshot and lists the Bonus Action dropdown,
the Spell dropdown and the A-key action cycle in `report.txt`; it also tries a
Druid's Wolf form and screenshots the first reaction prompt. It needs a window
(not `--headless`) and the original game folder:

```sh
OPENGOLD_GAME_DIR=/path/to/POOLRAD godot --path src/OpenGoldBox/godot \
    --script ../../../tests/playtest_capture.gd -- --combat-demo \
    --combat-demo-party=wizard,cleric,paladin,ranger,fighter,rogue \
    --combat-demo-level=4 --playtest-out=/tmp/playtest
```

Two more flags set up gear play-tests: `--combat-demo-enemies=troll,ogre`
replaces the kobold ring with those combat definitions (in a row east of the
party, with their original Slums icons), and
`--combat-demo-gear=oil,alchemists_fire,acid` gives each member one of each.

`tests/playtest_morale.gd` plays morale, fleeing and bandaging from the
`morale-panic`, `morale-surrender`, `bandage` and `flee` saves: Kobolds whose
encounter morale breaks at the first wound flee in panic beside a Fighter and
surrender beside a faster Monk, a dying ally is bandaged when the fight is won,
and Flee hands the party to the AI. It reports the log lines and what hovering
each enemy shows, with screenshots.

`tools/playtest.py` runs any of these play-tests (`actions`, `gear`, `morale`,
`slums`) in the game window with saves freshly written by the game build and a
scratch home folder, then prints the report. Saves carry the rules version; a
play-test whose save does not load stops with a FAILED line rather than
playing the demo's own fight. Arguments after `--` go to the script:

```sh
python3 tools/playtest.py morale
python3 tools/playtest.py gear -- --campaign --combat-demo --combat-demo-party=fighter,wizard
```

`tests/playtest_gear.gd` plays the gear added against trolls
([GEAR-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-gear-1-2026-10-08-fire-and-acid-for-every-party)):
from the `gear-torch`, `gear-flasks` and `gear-bow` saves it strikes with a
Torch, throws Oil, Alchemist's Fire and Acid, takes off a shield and shoots.
With `--campaign` and the flags above it plays the real campaign screen
instead, throws Alchemist's Fire at the troll and checks that hovering over the
troll shows it Burning:

```sh
godot --path src/OpenGoldBox/godot --script ../../../tests/playtest_gear.gd -- \
    --playtest-fixtures=$PWD/build/macos-universal/playtest-fixtures \
    --playtest-out=/tmp/playtest-gear
OPENGOLD_GAME_DIR=/path/to/POOLRAD godot --path src/OpenGoldBox/godot \
    --script ../../../tests/playtest_gear.gd -- --combat-demo \
    --combat-demo-party=fighter,fighter,wizard,cleric --combat-demo-level=4 \
    --combat-demo-enemies=troll,ogre --combat-demo-gear=oil,alchemists_fire,acid \
    --campaign --playtest-out=/tmp/playtest-gear-campaign
```

The hover panel lists a creature's conditions (Burning, Prone and the rest)
under its weapon.

`tests/playtest_actions.gd` plays aimed and targeted actions through the same
controls, using saves that `opengold_playtest_fixtures` writes to
`build/<preset>/playtest-fixtures`: Moonbeam (aim, cast, move), Spike Growth,
Land's Aid, Produce Flame and its hurl, Flame Blade, Heat Metal and its
repeat, and Bardic Inspiration from the Bonus Action dropdown. It screenshots
each step and reports what the combat log shows:

```sh
godot --path src/OpenGoldBox/godot --script ../../../tests/playtest_actions.gd -- \
    --playtest-fixtures=$PWD/build/macos-universal/playtest-fixtures \
    --playtest-out=/tmp/playtest-actions
```

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/COMBAT-DEMO.md).

<a id="docs-complexity-review"></a>
### Complexity review — 2026-09-18

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/COMPLEXITY-REVIEW.md).

<a id="docs-cpp_antipatterns"></a>
## C++ antipatterns

These are habits to avoid in project-owned C++. Each entry names the
antipattern, why it causes trouble, and what to write instead. Where one
exists, the matching rule in the
[C++ Core Guidelines](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines)
is given in parentheses; the project follows those guidelines.

This list is about design and correctness. Layout and formatting are covered
by [C++ coding style](PROJECT-REFERENCE.md#docs-coding_style), and the architectural boundaries by
[Technical architecture](PROJECT-REFERENCE.md#docs-tech).

<a id="docs-cpp_antipatterns-ownership-and-lifetime"></a>
### Ownership and lifetime

- **Calling `new` and `delete` directly.** Every path that skips the `delete`,
  including an exception, leaks; a second `delete` corrupts memory. Use values,
  standard containers, or `std::make_unique`. (R.11)
- **Owning raw pointers.** A `T*` that must be deleted by its holder looks
  identical to one that must not. Raw pointers and references only borrow; an
  owner is a value, a container or a `std::unique_ptr`. (R.3, I.11)
- **`std::shared_ptr` by default.** Shared ownership hides who controls a
  lifetime, costs an atomic count and invites reference cycles. Use
  `std::unique_ptr` unless ownership is genuinely shared. (R.21)
- **Smart pointers as ordinary parameters.** A function that only uses an
  object should take `T&` or `T*`, not `const std::unique_ptr<T>&` or a
  `std::shared_ptr<T>` copy. Take a smart pointer only to transfer or share
  ownership. (F.7, R.30)
- **Heap allocation without a reason.** `auto widget = std::make_unique<Widget>()`
  for an object that lives in one scope adds an allocation and an indirection.
  Declare a local. (R.5)
- **Returning a pointer or reference to a local.** The object is gone when the
  function returns. This includes a `std::string_view` or span of a local
  string or vector. (F.43)
- **Lambdas that capture by reference and outlive the scope.** A callback
  stored in a signal, a container or another thread still refers to locals
  that no longer exist. Capture by value, or capture a handle whose lifetime
  is managed. (F.53)
- **Keeping a reference, pointer or iterator into a container that is being
  changed.** Inserting into a `std::vector` can move every element.
  Re-find the element after the change, or store an index or ID.
- **Manual cleanup instead of RAII.** Paired calls such as open/close and
  lock/unlock break on early returns and exceptions. Wrap the resource in an
  object whose destructor releases it. (E.6, CP.20)

<a id="docs-cpp_antipatterns-classes"></a>
### Classes

- **Writing copy, move or destructor functions that the members already
  provide.** Each hand-written special member is code that can drift from the
  members it manages. Let the compiler generate them (the rule of zero). If
  one must be written, define or delete all five. (C.20, C.21)
- **A public base class without a virtual destructor.** Deleting a derived
  object through a base pointer is then undefined behavior. Make the
  destructor public and virtual, or protected and non-virtual. (C.35)
- **Overrides without `override`.** A misspelled name or a changed signature
  silently becomes a new function. Write `override` (or `final`) and only one
  of `virtual`, `override` and `final`. (C.128)
- **Calling virtual functions from constructors or destructors.** The derived
  part does not exist yet (or any longer), so the base version runs. (C.82)
- **Copying polymorphic objects by value.** Copying a derived object into a
  base object slices off the derived part. Suppress public copying in
  polymorphic bases. (C.67)
- **Implicit single-argument constructors.** A constructor such as
  `Distance(int feet)` lets any `int` turn into a `Distance` without notice.
  Mark it `explicit`. (C.46)
- **`const` or reference data members in a copyable type.** They make
  assignment impossible or surprising. Keep members mutable and the interface
  `const`-correct. (C.12)
- **Getters and setters for every member.** If any value is valid, the type is
  a plain `struct`. If there is an invariant, the class should offer
  operations that keep it, not raw access. (C.2, C.131)
- **Members that start uninitialized.** Give each member a default initializer
  where it is declared so every constructor starts from a valid state. (C.48)

<a id="docs-cpp_antipatterns-functions-and-interfaces"></a>
### Functions and interfaces

- **Output parameters.** `void compute(const Input&, Result& out)` hides what
  the function produces and forces a default-constructed `Result` first.
  Return the value; return a `struct` for several values. (F.20, F.21)
- **Passing large objects by value or small ones by `const&` without
  thought.** Pass cheap-to-copy types by value and others by `const&`; take
  by value and move only when the function keeps its own copy. (F.16)
- **Adjacent parameters of the same type.** `attack(int bonus, int armor_class)`
  compiles with its arguments swapped. Use distinct types, a parameter
  `struct`, or a different order. (I.24)
- **Long parameter lists.** More than about four parameters usually means a
  missing type or a function doing two jobs. (I.23)
- **Boolean flags that select behavior.** `refresh(true, false)` is unreadable
  at the call site. Use two functions or a scoped enum.
- **Functions that do several unrelated things.** A function should keep one
  promise that a reader can see quickly. Split it. (F.2, F.3)
- **Ignoring a result the caller must handle.** Mark functions whose result
  matters `[[nodiscard]]`, and do not discard such results with a cast without
  a comment saying why.
- **`return std::move(local);`** It blocks copy elision and is never faster.
  Write `return local;`. (F.48)
- **Returning `const T` by value.** It prevents moving from the result. (F.49)
- **A test with its own `check()` or `rejects()`.** Every test takes them from
  `tests/test_support.h`, so a better failure message or a counter there
  reaches every test. `tools/static_tables.py` (the ctest
  `opengold_static_tables`) fails on a test file that defines either.

<a id="docs-cpp_antipatterns-types-and-expressions"></a>
### Types and expressions

- **Plain `enum` and `#define` constants.** They leak names into the enclosing
  scope and convert to integers silently. Use `enum class` and `constexpr`.
  (Enum.1, Enum.3, ES.31)
- **Function-like macros.** They ignore scope and types and evaluate their
  arguments more than once. Use functions, templates or `constexpr`. (ES.31)
- **C-style casts.** `(int)value` can silently become a `reinterpret_cast` or
  cast away `const`. Avoid casts; when one is needed, use a named cast.
  (ES.48, ES.49)
- **Casting away `const`.** Writing through it is undefined behavior if the
  object really is `const`. Fix the interface instead. (ES.50)
- **Mixing signed and unsigned arithmetic.** `size() - 1` on an empty vector
  wraps to a huge number. Use signed types for arithmetic and compare sizes
  with `std::ssize` or `std::cmp_less`. (ES.100, ES.102, ES.106)
- **Narrowing conversions.** `int total = 2.7 * bonus;` truncates without a
  warning. Use `{}` initialization, which rejects narrowing, and convert
  explicitly where loss is intended. (ES.23, ES.46)
- **Uninitialized variables.** Declare a variable where its value is known.
  An immediately invoked lambda can initialize a `const` value that needs
  several steps. (ES.20)
- **`0` or `NULL` for pointers.** Use `nullptr`. (ES.47)
- **Magic numbers.** An unexplained `14` or `0.85` in logic hides its meaning
  and is changed in one place but not another. Name it with `constexpr`. For
  presentation values, see [Godot boundary](PROJECT-REFERENCE.md#docs-cpp_antipatterns-godot-boundary). (ES.45)
- **Reusing one variable for unrelated purposes, or shadowing names in an
  inner scope.** Both make the reader track which meaning is current.
  (ES.12, ES.26)
- **Expressions whose evaluation order matters but is unspecified.**
  `f(++count, count)` has no defined result. Split the statement. (ES.43)
- **Hand-written index loops where a range `for` or algorithm says it
  better.** Off-by-one errors live in index arithmetic. Prefer a range `for`
  or a named standard algorithm, but not a dense one-liner a reader cannot
  follow. (ES.71)
- **Unnamed RAII guards.** `std::lock_guard<std::mutex>{mutex};` locks and
  unlocks on the same line. Give the guard a name. (ES.84)
- **Mutable global state.** Non-`const` globals and function-local statics
  create hidden coupling and order-of-initialization bugs. Pass the state
  explicitly. (I.2, I.22)
- **A function-local `constexpr` table that is not `static`.** MSVC gives a
  lambda its own copy of a plain `constexpr` local array, so
  `find(table, x) != table.end()` inside the lambda compares iterators into two
  different arrays and gets the wrong answer. Clang and GCC share one array, so
  the bug shows only on Windows. Declare the table `static constexpr`, which
  gives it one address on every compiler; a `constexpr` function cannot hold a
  `static` local and is exempt. `tools/static_tables.py` (the ctest
  `opengold_static_tables`) lists each such table, and `--fix` adds the
  `static`.

<a id="docs-cpp_antipatterns-error-handling"></a>
### Error handling

- **Throwing built-in types or strings.** `throw 42;` carries no meaning. Throw
  a `std::exception`-derived type, and catch by `const&`. (E.14, E.15)
- **Catching everything and continuing.** `catch (...) {}` turns a broken
  invariant into later, harder-to-trace damage. Catch what can be handled; log
  and report the rest.
- **Destructors, `swap` and move operations that can throw.** Throwing from a
  destructor during stack unwinding terminates the program. Mark them
  `noexcept` and make them unable to fail. (E.16, C.66)
- **Error handling for situations that cannot happen.** Code for impossible
  states hides the real invariants. State the invariant once, with an
  assertion or a check at the boundary where bad input can arrive.

<a id="docs-cpp_antipatterns-headers"></a>
### Headers

- **`using namespace` in a header.** It changes name lookup in every file that
  includes it. (SF.7)
- **Anonymous namespaces in a header.** Each including file gets its own
  copy. (SF.21)
- **Member definitions in an included `.h` slice.** A header that holds a
  class's out-of-class member bodies and is textually included into a `.cpp`
  compiles alone nowhere and breaks the one-definition rule the moment a
  second file includes it. Member definitions live in `.cpp` files; a large
  class gets themed `.cpp` files that share its header (`session.h` and
  `session_*.cpp` in the SRD module). (SF.10, SF.11)
- **Including more than the header needs.** Extra includes slow builds and
  couple modules. Forward-declare where a declaration suffices, and keep
  implementation details in the `.cpp`. Every header has an include guard.
  (SF.8)

<a id="docs-cpp_antipatterns-concurrency"></a>
### Concurrency

- **`volatile` for synchronization.** It does not make access atomic or
  ordered. Use `std::atomic` or a mutex. (CP.8)
- **Calling `lock()` and `unlock()` by hand.** Use `std::scoped_lock` or
  `std::lock_guard`. (CP.20)
- **Sharing data between threads without synchronization.** Any data race is
  undefined behavior. (CP.2)

<a id="docs-cpp_antipatterns-godot-boundary"></a>
### Godot boundary

These are specific to this project's GDExtension code in `src/OpenGoldBox`.

- **Letting an exception escape into Godot.** Godot calls signal handlers and
  virtual methods through the GDExtension C interface, which a C++ exception
  must not cross. Connect handlers through `presentation::guarded()`
  (`guarded_handlers.h`), which logs the failure and shows it through the view.
- **Treating node pointers as owners.** Nodes in the scene tree are owned by
  their parent. A pointer from `get_node` or `required_node` only borrows;
  never `delete` it or keep it in a `std::unique_ptr`. Remove nodes with
  `queue_free()`. A detached node is owned by `godot_nodes.h` until it is
  added as a child (see [Technical architecture](PROJECT-REFERENCE.md#docs-tech)).
- **Keeping node pointers across scene changes.** A cached pointer dangles once
  its node is freed. Look the node up again, or check
  `UtilityFunctions::is_instance_valid` for a node that may have been freed.
- **Holding `RefCounted` resources by raw pointer.** Textures, images and
  other resources are reference-counted. Hold them in `godot::Ref<T>`.
- **Layout, colors and sizes in C++.** Positions belong in the `.tscn` scenes
  and their layout animations; colors, font sizes and spacing belong in the
  theme (`OpenGoldPalette`, `OpenGoldMetrics` and variations). C++ supplies
  data. See [OpenGoldBox UI themes](PROJECT-REFERENCE.md#docs-ui_godot_themes).
- **Building player-facing text from English fragments.** Joined fragments
  cannot be translated, because word order differs between languages.
  Translate whole messages and insert values with `i18n::format()` and named
  arguments; mark static strings with `N_()`. See
  [Translation and language support](PROJECT-REFERENCE.md#docs-localization).
- **Godot types or game rules in the wrong layer.** Core and rules code must
  not include Godot headers. SRD mechanics belong in `opengold_rules_srd5`,
  not in a view. A rule computed in the presentation layer is untested by the
  native tests and duplicated wherever else it is needed.
- **Copying game code into a demo.** The demos exist to exercise the game's
  code. A demo that needs a game view opens the game's scene or compiles the
  game's source.
- **Drawing random numbers outside the rules' dice.** The SRD module shares one
  deterministic dice implementation so saved games and combat checkpoints
  replay exactly. Calling `std::rand`, `std::random_device` or Godot's `randi`
  in rules or combat code makes results unrepeatable.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/CPP_ANTIPATTERNS.md).

<a id="docs-default-parties"></a>
### Default parties

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DEFAULT-PARTIES.md).

<a id="docs-developer-reference"></a>
### Developer tools and reference demos

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DEVELOPER-REFERENCE.md).

<a id="docs-developers"></a>
### Developer guide

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DEVELOPERS.md).

<a id="docs-deviations"></a>
## Rules and combat

This is the live change log used by the Creature Stats Editor. Its importer,
[`tools/creature_edits.cpp`](../tools/creature_edits.cpp), requires this exact
heading, appends the reason for each applied edit, and replaces earlier entries
with the same `<!-- creature-edit ... -->` marker. Preserve those markers.
The importer also updates the SRD identity reported in the campaign guide.

Original rules are the default; Pool of Radiance additionally offers SRD 5.2.1.
Current mechanics and adaptations are described in [the campaign guide](CAMPAIGN-GUIDE.md),
[the character guide](FEATS-GUIDE.md) and [approved SRD decisions](SRD-CONTENT-REFERENCE.md#docs-srd-decisions).
See [Pool of Radiance Deviations](POOL-OF-RADIANCE-DEVIATIONS.md) for the campaign's documented departures from DOS.

<a id="docs-documentation-history"></a>
### Documentation consolidation records

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md).

<a id="docs-ecl-coverage"></a>
### ECL command coverage

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/ECL-COVERAGE.md).

<a id="docs-ending-films"></a>
### Ending films

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/ENDING-FILMS.md).

<a id="docs-install"></a>
## Development installation

This guide sets up a machine to work on OpenGoldBox: the tools to install, the
project's git hooks, the original game files and every developer tool in
`dev_tools/`. When it is done, [Building OpenGoldBox and the demos](PROJECT-REFERENCE.md#docs-build) covers the builds
themselves.

| System | What builds there today |
| --- | --- |
| macOS | Everything: native core and tests, the game, the demos, every dev tool. |
| Windows | Native core and tests, the game, the demos, most dev tools (see [the dev tools](PROJECT-REFERENCE.md#docs-install-developer-tools)). |
| Linux (Bazzite, Ubuntu) | Native core and tests, the game and its package (x86_64), and most dev tools (see [the dev tools](PROJECT-REFERENCE.md#docs-install-developer-tools)). |

The macOS tools and versions match the development Mac, which runs the .NET
Godot build. The Windows hook check has not been run yet. The Linux steps were
run on Bazzite 44 on 2026-11-07, where the native core and its tests build with
the system's GCC 16.1, and the game with Homebrew's GCC 16.2.

<a id="docs-install-what-to-install"></a>
### What to install

| Tool | Version | Used for |
| --- | --- | --- |
| C++20 compiler | Apple Clang (Xcode Command Line Tools), MSVC from Visual Studio Build Tools 2026 (version 18), or GCC | everything |
| CMake | 3.24 or newer | every build |
| Ninja | any recent | every CMake preset, the dev tools |
| Python | 3.8 or newer, standard library only | generating godot-cpp, `tools/*.py`, localization checks |
| Git | any recent | the repository, fetching godot-cpp, the hooks |
| LLVM | 23.x (`clang-format`, `git-clang-format`, `clang-tidy`) | the pre-commit hook and [the coding style](PROJECT-REFERENCE.md#docs-coding_style) |
| Godot | 4.7.2, the standard build (not .NET), and its export templates | the game, the demos, the Godot checks, the dev tools |
| ccache | optional | reusing compiled objects across build directories and worktrees |
| distrobox and podman | any recent, Linux only | [the Linux package for players](PROJECT-REFERENCE.md#docs-build-which-linux-systems-it-runs-on), built in an AlmaLinux 8 container |
| cage | any recent, Linux only, optional | the windowed Godot checks [without a screen](PROJECT-REFERENCE.md#docs-testing); Bazzite ships it, `sudo apt-get install cage` on Ubuntu |

The project has no C# code, so the standard Godot build is enough. The .NET
build also works if it is already installed.

The pre-commit hook refuses any clang-format other than major version 23,
because another release lays code out differently.

<a id="docs-install-macos"></a>
### macOS

1. Install Apple's compiler:

   ```bash
   xcode-select --install
   ```

2. Install [Homebrew](https://brew.sh), then the tools:

   ```bash
   brew install cmake ninja python git llvm ccache
   ```

3. Homebrew keeps LLVM off `PATH` (it would hide Apple's clang). Add its tools
   at the end of `PATH`, so Apple's compiler still builds the code, in
   `~/.zprofile`:

   ```bash
   export PATH="$PATH:$(brew --prefix llvm)/bin"
   ```

   Homebrew's `llvm` follows the newest release. When LLVM 24 ships, install
   `llvm@23` instead and point `PATH` at `$(brew --prefix llvm@23)/bin`.

4. Install Godot 4.7.2: download `Godot_v4.7.2-stable_macos.universal.zip` from
   [the 4.7.2 release](https://github.com/godotengine/godot/releases/tag/4.7.2-stable)
   and move `Godot.app` to `/Applications`. CMake finds it there. The dev
   tools look for `GODOT_BIN`, then `godot` on `PATH`, then the .NET app's
   path, and three of them skip `PATH`, so set `GODOT_BIN` in `~/.zprofile`:

   ```bash
   export GODOT_BIN=/Applications/Godot.app/Contents/MacOS/Godot
   ```

5. Install the export templates the app build needs: open Godot, then
   **Editor > Manage Export Templates > Download and Install**. They land in
   `~/Library/Application Support/Godot/export_templates/4.7.2.stable/`.

6. Turn on [the git hooks](PROJECT-REFERENCE.md#docs-install-git-hooks) and [point at the game files](PROJECT-REFERENCE.md#docs-install-original-game-files).

7. Check the setup with a full build and every test:

   ```bash
   ./build.sh --test-all
   ```

<a id="docs-install-windows"></a>
### Windows

1. Install [Visual Studio Build Tools 2026](https://visualstudio.microsoft.com/downloads/)
   (version 18) with the **Desktop development with C++** workload. The helper
   scripts expect it at
   `C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools` and use its
   bundled CMake and Ninja, so they run from a plain PowerShell or VS Code
   terminal.

2. Install Git (with Git Bash), Python, LLVM and ccache:

   ```powershell
   winget install --id Git.Git -e
   winget install --id Python.Python.3.12 -e
   winget install --id LLVM.LLVM -e --version <a 23.x version>
   winget install --id Ccache.Ccache -e
   ```

   `winget show LLVM.LLVM --versions` lists the versions to pick from. Add
   `C:\Program Files\LLVM\bin` to `PATH` if the installer did not. The `python`
   on `PATH` may be the Microsoft Store stub, which builds cannot use; the
   install above replaces it, or pass `-DPython3_EXECUTABLE=C:/path/to/python.exe`
   when configuring. Open a new terminal afterwards so every tool is on `PATH`.

3. Install Godot 4.7.2: download `Godot_v4.7.2-stable_win64.exe.zip` from
   [the 4.7.2 release](https://github.com/godotengine/godot/releases/tag/4.7.2-stable)
   and unzip it into a folder of its own, such as `C:\Tools\Godot`. CMake looks
   for `godot_console`, `godot` or `Godot` on `PATH`, so rename the two
   executables to `godot.exe` and `godot_console.exe` and add the folder to
   `PATH`. For the dev tools, also set `GODOT_BIN` to `C:\Tools\Godot\godot.exe`.

4. Install the export templates: download
   `Godot_v4.7.2-stable_export_templates.tpz` from the same release (it is a
   zip). Copy `windows_debug_x86_64.exe` and `windows_debug_x86_64_console.exe`
   from its `templates` folder into `build\export-templates\` in the checkout,
   where the game build looks for them.

5. Install the VS Code extensions `.vscode/extensions.json` recommends.

6. Turn on [the git hooks](PROJECT-REFERENCE.md#docs-install-git-hooks) and [point at the game files](PROJECT-REFERENCE.md#docs-install-original-game-files).

7. Check the setup:

   ```powershell
   .\build.cmd
   .\build-opengoldbox.cmd
   ```

   `build.cmd` builds and tests the native core; `build-opengoldbox.cmd`
   builds the game into `win-package\` and runs its tests.

<a id="docs-install-linux-bazzite-and-ubuntu"></a>
### Linux: Bazzite and Ubuntu

One set of steps covers both, with every tool from
[Homebrew](https://brew.sh). Bazzite ships Homebrew; on Ubuntu, step 1
installs it.

1. Ubuntu only: install Homebrew's own requirements, then Homebrew, as its
   install page says:

   ```bash
   sudo apt-get install build-essential procps curl file git
   /bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
   ```

   Then follow the installer's last lines, which add `brew shellenv` to
   `~/.bashrc`.

2. Install the tools:

   ```bash
   brew install gcc cmake ninja python git llvm ccache
   ```

3. Homebrew keeps LLVM off `PATH`. Add its tools at the end of `PATH` in
   `~/.bashrc`, so GCC still builds the code:

   ```bash
   export PATH="$PATH:$(brew --prefix llvm)/bin"
   ```

   As on macOS, use `llvm@23` once LLVM 24 ships.

4. Check that the compiler builds a C++20 program against the system's
   headers. This is the step most likely to differ on Bazzite, whose base
   image carries no development packages:

   ```bash
   printf '#include <cstdio>\n#include <span>\nint main(){std::puts("ok");}\n' > /tmp/check.cpp
   g++ -std=c++20 /tmp/check.cpp -o /tmp/check && /tmp/check
   ```

   It prints `ok`. Report any other result before going on. On Bazzite 44
   the system's own `g++` (GCC 16.1) passes, and CMake builds the native core
   with it rather than Homebrew's `g++-16`. The game needs Homebrew's: see
   step 7.

5. Install Godot 4.7.2: download `Godot_v4.7.2-stable_linux.x86_64.zip` from
   [the 4.7.2 release](https://github.com/godotengine/godot/releases/tag/4.7.2-stable),
   unzip it, and put the executable on `PATH` as `godot`:

   ```bash
   mkdir -p ~/.local/bin
   mv Godot_v4.7.2-stable_linux.x86_64 ~/.local/bin/godot
   chmod +x ~/.local/bin/godot
   ```

   CMake and the dev tools run Godot from the command line, which needs an
   executable on `PATH` rather than a Flatpak or Steam copy. Set `GODOT_BIN`
   in `~/.bashrc` too, for the tools that skip `PATH`:

   ```bash
   export GODOT_BIN="$HOME/.local/bin/godot"
   ```

   For the game, install the Linux export templates: download
   `Godot_v4.7.2-stable_export_templates.tpz` from the same release (a zip of
   about 1.3 GB) and unpack its two x86_64 Linux templates where Godot looks
   for them:

   ```bash
   templates=~/.local/share/godot/export_templates/4.7.2.stable
   mkdir -p "$templates"
   unzip -j Godot_v4.7.2-stable_export_templates.tpz \
       'templates/linux_*.x86_64' templates/version.txt -d "$templates"
   ```

6. Turn on [the git hooks](PROJECT-REFERENCE.md#docs-install-git-hooks) and [point at the game files](PROJECT-REFERENCE.md#docs-install-original-game-files).

7. Check the setup with the native core and its tests:

   ```bash
   ./build.sh default --test
   ```

   Then build the game and its package. The first configure picks the compiler,
   and the game needs one with the static libstdc++, which Bazzite's own GCC
   lacks, so name Homebrew's that once:

   ```bash
   CC=gcc-16 CXX=g++-16 ./build.sh --test-all
   ```

8. To make the package for players, which runs on older distributions too,
   build it in its AlmaLinux 8 container. It needs
   [distrobox](https://distrobox.it) and podman, which Bazzite ships; on
   Ubuntu 24.04, `sudo apt-get install distrobox podman`. The first run creates the
   container and installs its tools:

   ```bash
   tools/linux_release_build.sh --test-all
   ```

   See [which Linux systems the package runs on](PROJECT-REFERENCE.md#docs-build-which-linux-systems-it-runs-on).

<a id="docs-install-git-hooks"></a>
### Git hooks

`tools/git-hooks/` holds two hooks. Turn them on once per clone; every
worktree of the clone shares the setting:

```bash
git config core.hooksPath tools/git-hooks
```

- `pre-commit` formats the staged C++ lines with `git clang-format` and
  re-stages them, then runs `clang-tidy` on each staged C++ file and refuses a
  missing brace. It needs `clang-format` and `git-clang-format` from LLVM 23 on
  `PATH`, and stops the commit without them. Braces are checked only when
  `clang-tidy` is on `PATH` and one of `build`, `build/game`, `build/debug`,
  `build/macos-universal` or `build/linux` holds a `compile_commands.json` (any configure with
  Ninja writes one); otherwise it says so and lets the commit through.
- `commit-msg` refuses a `Co-Authored-By` line naming Claude or Anthropic.

The hooks are shell scripts. On Windows, Git runs them with the `sh` that Git
for Windows bundles, so they work from PowerShell, VS Code or Git Bash.

Check the hook's tools from the shell Git uses (Git Bash on Windows):

```bash
clang-format --version      # must say version 23
git clang-format -h         # must print usage, not "not a git command"
clang-tidy --version
```

On Windows, if `git clang-format` is "not a git command", the LLVM install did
not put `git-clang-format` on Git Bash's `PATH`; this has not been checked on
Windows yet. [C++ coding style](PROJECT-REFERENCE.md#docs-coding_style-pre-commit-hook) describes
everything the hook does.

<a id="docs-install-original-game-files"></a>
### Original game files

Nothing in the repository holds the original Pool of Radiance files. To name
the folder with the `.DAX` files, or one above it, set `OPENGOLD_GAME_DIR` in
the shell profile (`~/.zprofile`, `~/.bashrc`):

```bash
export OPENGOLD_GAME_DIR="$HOME/POOLRAD"
```

or for Windows, persistently:

```powershell
setx OPENGOLD_GAME_DIR "C:\Games\POOLRAD"
```

The game, the dev tools and the tests find the files without it when they are
near the checkout or in your home folder, by their files, whatever the folder
is called ([Technical architecture](PROJECT-REFERENCE.md#docs-tech-finding-the-games-folders)); the variable names a
folder to look in first. Tests that need the files skip only when they are not
found.

Do not commit original SSI game files or derived assets. Keep local copies in
ignored directories such as `testdata/local/` or `user-data/`.

<a id="docs-install-new-art"></a>
### New art

The new art (walls, close-ups, monster poses and portraits) is in the
repository's [`asset-pack`](../dev_tools/replacement_art_creator/README.md#asset-pack-readme), which players get as a
separate download. A game run from a checkout shows only the original art until
you install a pack under **Options → Interface → Manage asset packs**, use
**Add local pack** to choose that folder, or
set `OPENGOLD_NEW_ART_DIR` to it ([configuration](CAMPAIGN-GUIDE.md#docs-configuration)). The game's
tests set it for themselves, and the Party and Combat testers use the
repository's `asset-pack` unless it is set. The developer tools that make new
art publish it there.

<a id="docs-install-developer-tools"></a>
### Developer tools

Each tool builds what it needs on first launch; none needs the game build
first, except the creature edits importer, which is part of it. Run the
commands from the repository root. Every launcher is a bash script: on Windows,
run them from Git Bash. Each tool finds Pool of Radiance's files as the game
does; a folder given as its first argument, or `OPENGOLD_GAME_DIR`, is looked
in first. Godot comes from `GODOT_BIN`. The [dev tools index](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DEVELOPERS.md#readme) says what each
one does.

On Windows, start Git Bash inside the Visual Studio build environment, so that
CMake finds the compiler and Ninja, and set `GODOT_BIN`:

```bat
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\Tools\VsDevCmd.bat" -arch=x64
set GODOT_BIN=C:/bin/godot.exe
"C:\Program Files\Git\bin\bash.exe"
```

| Tool | macOS | Windows | Linux |
| --- | --- | --- | --- |
| Tile Art Viewer | yes | Git Bash | yes |
| Replacement Art Creator | yes | Git Bash | yes |
| Combat Sprite Catalog | yes | Git Bash | extension lists Linux, launch not documented |
| Shop & Temple Manager | yes | Git Bash | extension lists Linux, launch not documented |
| Party tester | yes | Git Bash | yes, with `GODOT_BIN` set |
| Combat tester | yes | Git Bash | yes, with `GODOT_BIN` set |
| Creature Stats Editor | yes | Git Bash | yes, with `GODOT_BIN` set |
| Creature edits importer | yes | yes | yes: part of the game build |
| AI lab | yes | Git Bash | not documented |
| DOS probe | yes | not documented | not documented |

<a id="docs-install-tile-art-viewer"></a>
#### Tile Art Viewer

Needs CMake, Ninja, Python, Git and Godot. Builds into `build/tile-art-viewer`.

```bash
./dev_tools/tile_art_viewer/run.sh [FOLDER_HOLDING_POOL_OF_RADIANCE]
```

The first run imports the Godot project headless; Godot may crash as that
import exits, which is harmless. Checks, such as
`godot --headless --path dev_tools/tile_art_viewer/godot -- --viewer-check=/tmp/opengold-waterfront.png`,
are in its [README](../dev_tools/tile_art_viewer/README.md).

<a id="docs-install-replacement-art-creator"></a>
#### Replacement Art Creator

Same needs as the Tile Art Viewer, and shares its build
(`build/tile-art-viewer`). The game files are optional: only the Reference tab
reads them.

```bash
./dev_tools/replacement_art_creator/run.sh [FOLDER_HOLDING_POOL_OF_RADIANCE]
```

Checks, including `python3 dev_tools/replacement_art_creator/assign_used_art.py --check-pack`,
are in its [README](../dev_tools/replacement_art_creator/README.md).

<a id="docs-install-combat-sprite-catalog"></a>
#### Combat Sprite Catalog

Builds into `build/combat-sprite-catalog` and needs the game files.

```bash
./dev_tools/combat_sprite_catalog/run.sh [FOLDER_HOLDING_POOL_OF_RADIANCE]
```

Check: `godot --headless --path dev_tools/combat_sprite_catalog/godot -- --catalog-check`;
more in its
[README](../dev_tools/combat_sprite_catalog/README.md).

<a id="docs-install-shop--temple-manager"></a>
#### Shop & Temple Manager

Needs CMake, Ninja and Godot, shares `build/tile-art-viewer`, and needs the
game files.

```bash
./dev_tools/shop_manager/run.sh [FOLDER_HOLDING_POOL_OF_RADIANCE]
```

Check, after launching it once:
`godot --headless --path dev_tools/shop_manager/godot -- --shop-check`. See its [README](../dev_tools/shop_manager/README.md).

<a id="docs-install-party-tester"></a>
#### Party tester

Compiles the game's own code into `build/party-tester`, which takes a few
minutes the first time. Git Bash has no `rsync`, so on Windows the launcher
copies with `cp`.

```bash
dev_tools/party_tester/run.sh
dev_tools/party_tester/check.sh      # headless; passes on "Party tester passed"
```

See its [README](../dev_tools/party_tester/README.md) for the sweep and its
settings.

<a id="docs-install-combat-tester"></a>
#### Combat tester

Like the party tester: the game's code in `build/combat-tester`.

```bash
dev_tools/combat_tester/run.sh
```

Its headless checks run against the staged project after one launch; see its
[README](../dev_tools/combat_tester/README.md).

<a id="docs-install-creature-stats-editor"></a>
#### Creature Stats Editor

Builds godot-cpp and the game's creature data into
`build/creature-stats-editor` on first run, which takes a few minutes.

```bash
dev_tools/creature_stats_editor/run.sh
dev_tools/creature_stats_editor/check.sh    # headless
```

See [the editor's guide](../dev_tools/combat_sprite_catalog/README.md#dev_tools-docs-creature-stats-editor).

<a id="docs-install-creature-edits-importer"></a>
#### Creature edits importer

Part of the game build: `opengold_import_edits` lands in the game's build
tree.

```bash
build/macos-universal/opengold_import_edits --check
build/game/opengold_import_edits.exe --check            # Windows
cmake --build build/macos-universal --target opengoldbox_import_edits
```

See [creature edits](../dev_tools/combat_sprite_catalog/README.md#dev_tools-docs-creature-edits-import).

<a id="docs-install-ai-lab"></a>
#### AI lab

A command-line tool with its own Release build in `build/ai-lab`. The first
run makes a scenario pack from the game files, about a minute and a half;
replays after that need no game files.

```bash
dev_tools/ai_lab/run.sh --list
dev_tools/ai_lab/run.sh --party-of 0026 --min-foes 4 --seeds 16
```

See [the AI lab guide](../dev_tools/ai_lab/README.md#ai-lab).

<a id="docs-install-dos-probe"></a>
#### DOS probe

A command-line emulator for the original game, with its own CPU and EGA
emulation: no DOSBox needed. It builds into `build-probe`:

```bash
cmake -S . -B build-probe -G Ninja -DCMAKE_BUILD_TYPE=Release -DOPENGOLD_BUILD_DOS_PROBE=ON
cmake --build build-probe --target opengold_dos_probe opengold_dos_probe_tests
./build-probe/dev_tools/dos_probe/opengold_dos_probe "$OPENGOLD_GAME_DIR" scenario.txt out/
```

See [the DOS probe guide](../dev_tools/dos_probe/README.md#dos-probe).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/INSTALL.md).

<a id="docs-krynn"></a>
### The Krynn games

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/KRYNN.md).

<a id="docs-localization"></a>
## Translation and language support

OpenGoldBox uses Godot's TranslationServer and UTF-8 gettext PO catalogs.
The game supports English (`en`), Español (`es`) and Français (`fr`).
The implementation belongs to the game in `src/OpenGoldBox`; the demos keep
their existing entry points and presentation.

<a id="docs-localization-choosing-the-language"></a>
### Choosing the language

From **cmd.exe**:

```bat
win-package\opengoldbox.exe --reset-lang
```

`--reset-lang` opens a centered language dialog before the title screens.
Select **English**, **Español** or **Français** with the mouse or arrow keys,
then press Enter or the confirmation button (**Continuer** in French). Highlighting a language
immediately translates the dialog title, instructions, button and any error into
that language. Language names remain in their native form. Previewing does not
save a preference; confirmation saves the choice and immediately applies it to
startup and the game. A missing language preference also opens this dialog,
before any game-folder selection or checksum validation. Otherwise startup uses the saved choice
or `OPENGOLD_LANG` override. A language value is not required after
the flag. Closing this dialog with X or Ctrl+X exits through the normal graceful
shutdown path. If the preference cannot be saved, the dialog displays
an error in the highlighted language and remains open.

You can also select **Français** in **Options → Interface → Language**.
The game uses this choice the next time it starts.

Both the game path and language live in `settings.cfg` in the player's user data folder.
See [First-run setup and configuration](CAMPAIGN-GUIDE.md#docs-configuration) for first-run setup, `--reset-game-path`,
environment overrides and MD5 compatibility warnings. `--lang` is removed.

After the language, OpenGoldBox's translated title fades in, then the main
menu follows. From interactive CMD, run
`win-package\opengoldbox.console.exe` with the same flags to wait for the game
to exit.

<a id="docs-localization-files-and-workflow"></a>
### Files and workflow

| File | Purpose |
| --- | --- |
| `src/OpenGoldBox/godot/locale/messages.pot` | Generated source template and code/scene references |
| `src/OpenGoldBox/godot/locale/en.po` | English source wording |
| `src/OpenGoldBox/godot/locale/es.po` | Spanish interface and rules messages |
| `src/OpenGoldBox/godot/locale/fr.po` | French interface and rules messages |
| `src/OpenGoldBox/godot/locale/dynamic_sources.json` | Source messages supplied dynamically by native APIs |
| `src/OpenGoldBox/godot/locale/campaign.{es,fr}.po` | Separate campaign translation overrides; initially empty |
| `src/OpenGoldBox/localization.h` | Native presentation helpers |
| `src/OpenGold.Rules/include/opengold/message.h` | Engine-independent message template and argument values |
| `tools/localization.py` | Standard-library Python extraction, catalog merge and validation |

From **cmd.exe**, with Python on `PATH`:

```bat
python tools\localization.py
python tools\localization.py --check
build-opengoldbox.cmd
```

Edit French or Spanish `msgstr` values in a text editor or a gettext editor. Preserve
`{named}` placeholders and BBCode tags; reorder the placeholders as needed for
the target language. Plural entries have separate singular and plural
translations. French uses the singular form for both zero and one.
The checker rejects missing/fuzzy entries, missing or changed placeholders, and
changed BBCode tags. The English catalog is regenerated from source wording.
For French character creation, equipment and spell names, see the
[French terminology attribution](../data/rules/srd-5.2.1/FRENCH-TERMINOLOGY.txt).
The campaign catalog is maintained separately and is never overwritten by the
interface extractor. Regeneration refuses to drop a message that is in
`messages.pot` but no longer extracted, and lists it: a reformat or a
concatenated template can hide a message from the extractor, and regenerating
would silently delete its translations. When the removal is intended, rerun
with `--allow-removals`. Run the build to import changed PO files and rebuild the
Windows package.

The extractor scans marked game C++ messages, scene text properties, creation
and advancement data tables, structured rules messages and the dynamic-source
manifest. It does **not** extract every arbitrary C++ string or scan original
game files. When adding a new native API message, mark its presentation use or
add its source wording to the manifest. Do not add identifiers merely because
they are strings.

<a id="docs-localization-architecture"></a>
### Architecture

- Translate whole sentences before inserting values. Use `i18n::format()` with
  named arguments instead of joining English sentence fragments.
- Use `i18n::plural()` for counts. `N_("message")` marks a static source string
  for extraction without translating it when the program initializes.
- `i18n::prepare_ui()` translates scene-authored text once and disables Godot's
  automatic translation on that native-owned UI. Native refresh methods then
  supply translated strings explicitly. This avoids translating a player name
  or formatting a message twice during pseudo-localization.
- Rules emit `rules::Message` values containing a source template and named
  arguments. An argument is explicitly either literal data or a translatable
  display label. The rules module never depends on Godot or on the current
  locale. Character explanations and new combat log events use this boundary.
- When one English source must read differently in different places, give
  the message a `context` (`{.source = "Withdraw", .context = "vault"}`). The
  extractor writes it as the entry's `msgctxt`, and `i18n::render()` looks it
  up there, falling back to the plain source. Gateway's vault's Withdraw
  ("Retirar", takes money out) and the Buck Rogers ship combat's Withdraw
  ("Retirarse", retreats) are one English word with two Spanish ones.
- Keep race/class IDs, resource IDs, command verbs, portrait metadata and saved
  character names unchanged. Portrait filters match metadata, not translated
  labels. Names and save-slot names are literal user data, even when they match
  an English class name. Substitution examines the template once; braces in a
  name are never interpreted as placeholders. Rich-text character names are
  escaped before presentation.
- Language preference is application configuration (`settings.cfg` in the user data folder,
  section `interface`, key `language`), not campaign state. On startup the saved
  supported language takes precedence over the system language; otherwise use
  the supported system language, falling back to English.

<a id="docs-localization-campaign-text-and-compatibility"></a>
### Campaign text and compatibility

Original ECL dialogue remains locally decoded from the player's game files.
The presentation layer looks up a translation using the decoded text as `msgid`
and a stable resource context as `msgctxt`:

```text
por/area/<area_id>/script/<script_id>/dialogue
por/area/<area_id>/script/<script_id>/choices
por/combat/dialogue
```

Place campaign-specific entries in `campaign.es.po` or `campaign.fr.po`. Choice indices,
script variables and source text used by the native scheduler are unchanged;
only their displayed text is translated. Missing entries retain the original
text. The French and Spanish interface catalogs cover engine-authored text.
Do not commit decoded original dialogue or modify/redistribute DAX files as part
of catalog generation.

The existing checkpoint format and English diagnostic log are preserved. New
combat events have structured translated presentation. Historical log lines
loaded from older checkpoints have only their original wording and fall back
to it when no exact translation exists. Some native diagnostics and original
item descriptions can likewise fall back to their source wording.

<a id="docs-localization-splash-artwork"></a>
### Splash artwork

Both screens in all three languages share **one** unchanged background:
`art/OpenGoldBoxSplashBackground.png`.

| Language | Engine lettering | Game lettering |
| --- | --- | --- |
| English | `art/OpenGoldBoxEngineLettering.png` | `art/OpenGoldBoxGameLettering.png` |
| Español | `art/OpenGoldBoxEngineLettering.es.png` | `art/OpenGoldBoxGameLettering.es.png` |
| Français | `art/OpenGoldBoxEngineLettering.fr.png` | `art/OpenGoldBoxGameLettering.fr.png` |

The build copies these files into `res://bin/splashes/`. The chosen locale
selects the lettering texture. The French overlays keep the names **OpenGoldBox**
and **Pool of Radiance** and translate the captions and disclaimer. Spanish uses the approved
title **Estanque de Resplandor**. These are transparent 1672 × 941 source PNGs,
displayed proportionally in the 1920 × 1080 viewport, without warping or local
resampling. Like the existing splash PNGs, they are committed, force-added past the
repository's PNG ignore rule. See
[Spanish splash provenance and prompts](../dev_tools/replacement_art_creator/README.md#art-opengoldboxscreensspanish-prompts).

<a id="docs-localization-validation"></a>
### Validation

`tests/language_dialog_tests.gd` checks `--reset-lang`, keyboard and button
confirmation, preference persistence, and that the confirming key does not
also pass the title. Its `--language-restore` mode verifies the saved Spanish choice
in a fresh process; `--language-close` and `--language-ctrl-x` check scene teardown.
`--language-capture=<absolute-directory>` captures the selector and Spanish
splashes and compares the background pixels with lettering hidden.

French checks cover startup, character creation, plurals and the distinction
between roster, ship and inventory actions. The ship combat test exercises
the French pilot and crew menus at 1120 × 800 and 1920 × 1080.

Run `tests/localization_tests.gd` against the game project. It checks Spanish
choices and prerequisites, portrait filtering by stable metadata, complete
character creation, literal names with braces/BBCode, translated sheets and
rule explanations, singular/plural forms, English reload and source fallback.
Its optional `--localization-capture=<absolute-directory>` argument captures
Spanish screens and an accented pseudo-localized English screen for visual
review. Pseudo-localization is a development check, not a player language.

Check accented letters and ligatures, including ñ, ç, é and œ.
Check every new translation at the standard 1920 × 1080 viewport and at the
1120 × 800 minimum window. Prefer natural concise labels; do not clip essential
instructions to accommodate longer wording.

Reference: [Godot's gettext workflow](https://docs.godotengine.org/en/stable/tutorials/i18n/localization_using_gettext.html).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/LOCALIZATION.md).

<a id="docs-maps"></a>
### Maps, wall artwork, and movement

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/MAPS.md).

<a id="docs-outdoor-areas"></a>
### Pool of Radiance areas: outdoor or indoor battles (for Plant Growth's Overgrowth)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/OUTDOOR-AREAS.md).

<a id="docs-opengoldbox-guide"></a>
### OpenGoldBox documentation

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/OpenGoldBox-Guide.md).

<a id="docs-playability"></a>
### Installed-game playability verification

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/PLAYABILITY.md).

<a id="docs-player-overview"></a>
### Playing OpenGoldBox

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/PLAYER-OVERVIEW.md).

<a id="docs-players"></a>
### Player guide

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/PLAYERS.md).

<a id="docs-portraits"></a>
### Portraits in the view window

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/PORTRAITS.md).

<a id="docs-prd"></a>
### Product Requirements Document: OpenGoldBox

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/PRD.md).

<a id="docs-project"></a>
### Project decisions and plans

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/PROJECT.md).

<a id="docs-scripts"></a>
## ECL decoding and execution

<a id="docs-scripts-implemented-api"></a>
### Implemented API

- [`ecl.h`](../src/OpenGold.Formats/include/opengold/ecl.h): shared immutable
  `EclProgram`, instruction/operand types, packed-text decoder and opcode metadata.
- [`ecl_machine.h`](../src/OpenGold.Core/include/opengold/ecl_machine.h):
  `EclCatalog`, `EclMachine`, typed requests, and validated replies.
- [`scripts.cpp`](../tools/scripts.cpp): catalog, disassembler and console runner.
  Link `opengold_core` to embed the runtime.

```cpp
#include <opengold/ecl_machine.h>

void prepare_script(const std::filesystem::path& directory)
{
    using namespace opengold::por;
    const auto catalog = EclCatalog::load(directory);
    const auto program = catalog.find({"ECL2.DAX", 20});
    if (!program) return;
    EclMachine machine(program);
    machine.bind_variable(ecl_cell_event, 1); // Explicit research input: event byte.
    machine.seed_random(1234);                // Reproducible OpenGoldBox sequence.
    // Bind all other required variables and provide real engine services.
    if (!machine.start(1)) return;
    const auto result = machine.run(1000);
    // running: budget yielded; call run() on a later update.
    // waiting: dispatch result.request once, retaining machine between updates.
    // completed/faulted: finish or inspect diagnostic and trace().
}
```


<a id="docs-scripts-vm-operations"></a>
### VM operations

The [source audit](PROJECT-REFERENCE.md#docs-script-source-audit) records references, corrections,
contradictions, and the remaining compatibility questions. These are the current
implementation's behaviors, tested with hand-authored bytecode:

| Operations | Runtime behavior |
| --- | --- |
| EXIT, GOTO, GOSUB, RETURN | Direct control flow and bounded stack; empty RETURN falls through. |
| COMPARE and six IF operations | Unsigned numeric or string comparison; false IF skips one decoded instruction. Flags initially all false. |
| COMPARE AND, AND, OR | Equality/inequality flags; ordering flags become false. Bitwise results compare against zero. |
| ADD, SUBTRACT, MULTIPLY, DIVIDE | Unsigned 16-bit arithmetic; SUBTRACT is second minus first. DIVIDE stores the quotient and faults before writing on zero divisor. Pool of Radiance's DIVIDE stores no remainder; every later game's leaves it in a cell of its own, as its original does: 7F3Fh, or 29h in the 256-color games and The Dark Queen of Krynn. |
| RANDOM | Seedable MT19937 with portable rejection sampling. The range is 0 through the byte-valued argument, with the increment saturated at 255 (argument 255 therefore yields at most 254). This is not the DOS RNG sequence. |
| SAVE, GETTABLE, SAVE TABLE | Numeric writes, embedded or bound-variable table access, and inline string writes. Table offsets advance one logical address; overflow faults. GETTABLE currently preserves condition flags, pending the source discrepancy in the audit. |
| PRINT, PRINTCLEAR, PRINT RETURN, CLEAR BOX | Text requests; PRINT RETURN emits a blank line and continues. CLEAR BOX requests clearing without adding text. |
| VERTICAL MENU, HORIZONTAL MENU | Zero-based choices; empty menus fault. |
| ON GOTO, ON GOSUB | Zero-based byte selector; selectors at least the list count fall through. |
| PARLAY | Five choices; stores the selected operand value. |
| INPUT NUMBER, INPUT STRING | Resumable validated input, using PC limits of 6 digits and 40 characters. Numbers must fit uint16; empty string input becomes one space. |
| SPELL; unrecognized CALL/PROGRAM service IDs | Explicit PoR no-op behavior. Known CALL/PROGRAM services require a host. |

Operand roles matter. Numeric tags 1/3 read logical cells; encoded addresses in
branch, table-base and destination roles are not dereferenced. String operands
in numeric roles supply their encoded length/address. Text roles expand inline
packed strings (`128`) or bounded NUL-terminated string references (`129`).
`SAVE` with inline text writes the decoded characters and terminator. A string
reference copied into a string destination copies its text, including the
terminator; a reference in a numeric destination supplies its encoded address.
The Slums encounter descriptions exercise the string-to-string case.

`bind_variable()` and `bind_string()` establish research state while idle or
completed. Addresses are `EclAddress` values, never bare numbers, so an address
and the value stored there cannot be swapped; `ecl_address.h` names the cells the
engine itself uses, such as `ecl_cell_event`. Program bytes have a private writable copy per machine, including
embedded tables; fetches observe changes and affected instruction spans are
invalidated. The shared catalog remains unchanged. Script space is bounded to
`0x9900..0xB6FF` and the loaded image's actual length. Its cells and the five map
cells `0xC04B..0xC04F` have byte width; other explicit bindings hold 16-bit logical
values. This is not a flat byte array. Reads/writes outside bound or loaded data
fault; string writes validate every destination before changing any of them.

Bindings and RNG state survive completed invocations. `start()` clears the stack
and condition flags and rereads the selected entry from the private script
image. String buffers are at most 255 characters plus a terminator. Budgets limit
work per update, with hard caps of one million instructions per invocation, 256
call frames, and a 64-address trace. Faulted machines require deliberate
reconstruction. Successful earlier instructions are not rolled back after a fault.


<a id="docs-scripts-engine-request-contract"></a>
### Engine request contract

Every supported engine opcode requires `enable_host(opcode)` before execution.
Without it the VM faults with the opcode name and source PC. Enabling a capability
is the application's promise that it implements that operation; it does not
install a combat system, renderer, or engine-memory adapter.

An `EclRequestKind::host` request carries the original instruction and resolved
`EclHostArgument` values. Each argument is explicitly a number, encoded address,
or text. Opcode-role byte conversions happen before dispatch; raw operand tags
remain available in `instruction`. The host reads implicit fields with
`variable()` and supplies bound-memory changes in `EclHostReply::writes`.

```cpp
// Configure only services actually implemented by this application:
machine.enable_host(0x1D); // PARTY STRENGTH
// After starting/running, for that pending request:
EclHostReply reply;
reply.writes.push_back({request.arguments[0].value, calculated_party_strength});
const bool accepted = machine.resume_host(request.id, reply);
```

`resume(id)` acknowledges text; `resume(id, choice)` answers a menu;
`resume_input(id, text)` answers number/string input. `resume_host(id, reply)`
validates all writes before applying them. Wrong IDs, wrong reply types,
duplicate destinations, missing declared output addresses, and unbound writes
leave the pending request and VM state unchanged. `FIND ITEM` requires its six
condition flags; only the equality pair may be set. Other host replies must not
replace flags. A subsequent `run()` resumes after the completed operation.

`NEW ECL` requires a resolved `next_program` in the reply. It replaces the private
image, clears stack/flags and bound local flags `0x4A00..0x4A1F`, preserves other
bindings, and completes the old invocation. The host supplies previous-script
and world-state changes, then explicitly starts slot 4. It must not resume the
old script after a transition. Program resolution must use the current resource
bank; a numeric script ID alone is insufficient.

The table lists Pool of Radiance's 26 host commands. Later engines keep or
renumber them and add their own, such as Curse of the Azure Bonds' DUMP,
FIND SPECIAL and DESTROY ITEMS, Secret of the Silver Blades' AWARD
EXPERIENCE, and the later engines' YES NO and ACTION MENU; each game's table
is in `src/OpenGold.Formats/src/ecl.cpp` (`curse_opcodes`, `secret_opcodes`,
`darkness_opcodes`, `buck_rogers_opcodes` and others).
All 26 commands below have request/continuation support. The game's campaign
host now implements them for the supported areas; [ECL command coverage](PROJECT-REFERENCE.md#docs-ecl-coverage)
records, per command and service variant, what is implemented, what a
synthetic script tests, what an original event checks, and what is still
refused.

| Opcode (hex) | Command | Host responsibility |
| --- | --- | --- |
| 0A | LOAD CHARACTER | Select the character/monster and expose its live fields through mapped reads/writes. |
| 0B | LOAD MONSTER | Resolve the creature bank and create the requested group, retaining separate combat-icon selection. |
| 0C | SETUP MONSTER | Set up encounter presentation and resolve the visible distance. |
| 0D | APPROACH | Advance the presented encounter toward the party. |
| 0E | PICTURE | Display the selected picture/composite/animation, or restore the map view. |
| 1C | CLEAR MONSTERS | Apply encounter-flag and treasure cleanup; do not assume this deletes every creature. |
| 1D | PARTY STRENGTH | Calculate and write the party-strength result. |
| 1E | CHECK PARTY | Query the requested attribute/effect and supply all four output values. For movement: lowest, highest, average and (an assumption; the Slums' Run after a parley reads it as the party's speed) lowest again. |
| 20 | NEW ECL | Resolve and supply the replacement program, update resource context, and schedule its initial entry. |
| 21 | LOAD FILES | Load the requested map/resources and refresh the view without implicitly replacing ECL. |
| 22 | PARTY SURPRISE | Initialize party surprise modifiers from the real party. |
| 23 | SURPRISE | Resolve surprise and publish the script-visible result. |
| 24 | COMBAT | Route to combat, shop, or temple according to mapped state; return the resulting state changes. |
| 27 | TREASURE | Accumulate the requested money/items for the appropriate encounter/service. |
| 28 | ROB | Apply money and inventory losses to the selected targets. |
| 29 | ENCOUNTER MENU | Run encounter choices and monster responses; write the resolution code. |
| 2D | CALL | Interpret the engine routines the game's CALL names; never invoke a native pointer. Pool of Radiance's are 2C90, 8000, 8001, BA03, C018 and C01E; each game has its own `EclEngineRoutines` (`ecl_engine_routines` in `ecl.cpp`). |
| 2E | DAMAGE | Resolve attacks, saving throws, HP changes and resulting party status. |
| 31 | SPRITE OFF | Remove the encounter sprite presentation. |
| 32 | FIND ITEM | Search actual party inventory and return the comparison flags. |
| 36 | ADD NPC | Recruit the requested NPC with the correct live state and allegiance. |
| 37 | LOAD PIECES | Load the three wall-set slots' artwork; see [the operand contract](PROJECT-REFERENCE.md#docs-scripts-reverse-engineering-load-pieces-0x37). |
| 38 | PROGRAM | 0 opens a training hall's services and 9 the inn's paid rest; 8, the victory after Tyranthraxus (`ECL5:7`), wins the game ([Valjevo Castle](PROJECT-REFERENCE.md#docs-audits-valjevo-castle)). |
| 39 | WHO | Present character selection and change the selected character. |
| 3A | DELAY | Provide presentation pacing without blocking the game update loop. |
| 3C | PROTECTION | Display the requested rune text through the appropriate presentation service. |

`EclMachine` itself has no live mapping between engine fields and selected
creatures, party position, time, and inventory; the game's campaign host supplies
it, writing the selected character's record (its name in capitals, as the
original's scripts compare it), the party's position and the clock. Updating
a binding alone does not move a party or modify a `CreatureInstance`. Hosts must
validate world mutations before committing and keep VM/world state synchronized.
`0x1F` remains an explicit execution fault. `ECL CLOCK` passes time for its
operand's steps in campaign play ([nomad camp](PROJECT-REFERENCE.md#docs-audits-nomad-camp)); without a
campaign host it still faults.


<a id="docs-scripts-reverse-engineering-load-pieces-0x37"></a>
### Reverse-engineering LOAD PIECES (0x37)

The investigation is done. LOAD PIECES is implemented in
`src/OpenGold.Core/src/area_loading.cpp` (`load_pieces_banks` in
`area_loading.h`; commit `a3a07bea5`, November 2026). The contract:

- The three operands fill **three ordered wall-set slots** in encoded order.
  Each slot holds five wall appearances, which the map's directional wall IDs
  use.
- An operand names a `WALLDEF` bank. A bank of one 780-byte block fills one
  slot, with its tiles in the `8X8D` record of the same ID. A bank of several
  blocks fills that many slots from its own, block n's tiles in record
  `id * 10 + n`, n counting from 1 (the original's LoadWallSet; Valhingen
  Graveyard's `LOAD PIECES 21,22,20`).
- The view draws every slot from one space of symbols: blank, the shared 45
  tiles (`8X8D1.DAX` record 203), then each slot's 70.
- 255 loads nothing: that slot's five appearances stay blank. 127 in the
  second or third slot is treated as 255 (Secret of the Silver Blades' EclLoadFiles).
  `127,127,127`, which the wilderness's sites run before NEW ECL, changes
  nothing.
- Death Knights of Krynn loads each slot's bank on its own, from the record of
  the same ID, and leaves a slot of 127 or 255 blank.

The rest of this section is the historical plan, recorded September 6, 2026.
Its working hypothesis was that the three operands select three ordered
wall-art sets.

<a id="docs-scripts-evidence-and-its-limits"></a>
#### Evidence and its limits

Stephen S. Lee's [PC 1.3 guide](https://gamefaqs.gamespot.com/c64/578753-pool-of-radiance/faqs/73869)
identifies the first operand as a wall-definition file ID and leaves the other
two as unnamed variables. Gold Box Explorer supplies a more specific lead at
pinned revision `eac30abaa6ee66aea6f5d65ebe6d676b10015a8f`:

- Its [map loader](https://github.com/bsimser/Gold-Box-Explorer/blob/eac30abaa6ee66aea6f5d65ebe6d676b10015a8f/src/Common/Plugins/GeoDax/GeoDaxFile.cs#L92)
  recognizes three immediate operands and stores them as wall-set IDs in encoded
  order: `(a, b, c)`. It scans raw byte patterns and keeps the first valid
  candidate; this is not proof that the command executes. OpenGoldBox's inventory
  should use decoded instruction paths, since embedded data can resemble opcodes.
- Its [wall renderer](https://github.com/bsimser/Gold-Box-Explorer/blob/eac30abaa6ee66aea6f5d65ebe6d676b10015a8f/src/Common/Plugins/GeoDax/GeoDaxFileViewer.cs#L634)
  assigns successive groups of wall types to those sets. It derives each group's
  size from that set's bitmap count divided by ten, rather than assuming five
  wall types per set. It also substitutes the current map record ID for values
  `127` and `255`. Both rules are viewer behavior to investigate, not confirmed
  PoR rules.
- Its [ECL disassembler](https://github.com/bsimser/Gold-Box-Explorer/blob/eac30abaa6ee66aea6f5d65ebe6d676b10015a8f/src/Common/Plugins/DaxEcl/Commands.cs#L277)
  prints LOAD PIECES operands in **reverse encoded order**. Number operands from
  the tagged bytecode and OpenGoldBox decoder, not from that textual listing.

Explorer supports multiple games and is not an execution oracle. These findings
support a testable hypothesis; they do not close the compatibility gap.

<a id="docs-scripts-investigation-sequence"></a>
#### Investigation sequence

1. **Inventory decoded calls and available resources.** Record ECL archive and
   record ID, instruction PC, all operand tags and values in encoded order,
   candidate map and resource-bank context, and the control-flow path that reaches
   the call. Compare candidate IDs with available WALLDEF records. Keep indirect
   operands unresolved until their runtime values are known, and distinguish
   static candidates from calls actually observed executing.

2. **Start with a pair that changes only the second operand.** Static inspection
   of the installed `ECL8.DAX:16` found these immediate operands (all tags are 0):

   | Instruction PC | Operand 1 | Operand 2 | Operand 3 |
   | --- | --- | --- | --- |
   | `0x9C1B` | 9 | 20 | 23 |
   | `0xAA41` | 9 | 20 | 23 |
   | `0x9D6C` | 9 | 17 | 23 |

   The `(9,20,23)` and `(9,17,23)` calls suggest a useful experiment, but their
   original execution contexts may differ. In an isolated copy of the game,
   restore the same initial save, map, party position, facing and resource state;
   change only operand 2 at the **same instruction site** from 20 to 17. Confirm
   that the instruction executes and compare resource loads, memory and rendered
   wall types. Repeat with known valid alternatives for operands 1 and 3. Keep
   original assets and saves intact.

3. **Trace each operand through the original handler.** Lee's guide lists
   `19B5:0C74..0DEE` as the shared handler for LOAD FILES (`0x21`) and LOAD PIECES
   (`0x37`). Locate the equivalent routine in the actual executable/overlay
   version; the published segment is not necessarily a literal runtime address.
   Follow the `0x37` branch and track each decoded operand into resource lookups,
   destination buffers and persistent fields. Record archive names **and DAX
   record IDs**, since several sets can share an archive. Capture geometry and
   party state before and after as well as graphics changes, to detect additional
   side effects instead of assuming the command is entirely visual.

4. **Test ordering, group boundaries and special values.** Swap two distinct valid
   operands while preserving the other inputs. Check whether the corresponding
   groups of wall types exchange artwork. Exercise wall IDs on both sides of each
   proposed group boundary and view them at several distances and orientations.
   Test `127` and `255` in the isolated copy if the handler supports a meaningful
   special-value interpretation. An unchanged screenshot is inconclusive when
   the visible walls do not use the affected set.

<a id="docs-scripts-completion-criteria-and-implementation"></a>
#### Completion criteria and implementation

For each operand, document its resource role, bank-resolution rules, order and
wall-type range, special values, and load/cache/redraw effects. Preserve the
executable version and hashes, script PC, initial state, operand changes,
resource/memory traces and before/after views with the findings. Require agreement
between handler dataflow and controlled observations before treating the contract
as confirmed; record any cases that remain untested.

Then implement the verified selection in the concrete host, with regression
fixtures for operand order, group boundaries and confirmed special values, plus
an original-event comparison. Keep original game data out of the repository.
Preloading art is compatible with this design: the command can select already
loaded sets if that preserves the original state changes and rendering behavior.

The selection is now implemented; the contract is at the start of this
section.


<a id="docs-scripts-components-and-ownership"></a>
### Components and ownership

This table is the original design, kept as a historical record. `ScriptId`,
`EclCatalog`, `EclProgram` and `EclMachine` exist (`opengold/ecl_machine.h`).
The other proposed types were never written; the last column names the code
that does that work now.

| Proposed type | Responsibility | Now |
| --- | --- | --- |
| `ScriptId` | Canonical archive filename plus record ID; never assume record IDs identify scripts across banks. | `ScriptId` |
| `EclCatalog` | Load immutable program records from an installation and retain source hashes and diagnostics. | `EclCatalog` |
| `EclProgram` | Own original record bytes, entry table, typed instruction data, and address-to-offset translation. | `EclProgram` |
| `OpcodeSpec` | Pool-specific operand grammar, control-flow behavior, and execution support status for each opcode. | `EclOpcode`, one table per game (`ecl.h`, `ecl.cpp`) |
| `EclMachine` | Instruction position, return stack, comparisons, script memory, pending request, and bounded execution. | `EclMachine` |
| `PorScriptMemory` | Checked reads/writes of virtual addresses; explicit bindings to party, map, and engine fields. | `EclMachine`'s variable bindings, which `RolfTourSession` sets |
| `PorScriptHost` | Apply typed gameplay requests through world, encounter, resource, and party services. | `RolfTourSession` (`rolf_tour.h`) and its script hosts `EncounterHost`, `VgaHost`, `BuckRogersHost` and `DoorHost`, which reach it through `TourHost` ([`OpenGold.Core`](#docs-tech-opengoldcore)) |
| `ScriptScheduler` | Deliver triggers, advance the active machine, and resume it after a matching result. | `RolfTourSession` |

Programs are immutable and genuinely shared by catalogs, active machines, and
debugger views through `std::shared_ptr<const EclProgram>`. A campaign session owns
its scheduler, world state, and host by value or `std::unique_ptr`. Stacks,
operands, queues, and memory use standard RAII containers. No owned raw pointers
or file handles survive loading. References to host services are borrowed and
must not outlive the session.

Use one active exploration script invocation per session initially. UI callbacks
enqueue results on the game thread; they never recursively call the interpreter.
Nested ECL subroutine calls use the VM stack. A second machine or nested script
invocation requires evidence that the original behavior needs it.

```mermaid
flowchart LR
    DAX[Original ECL archives] --> Catalog[EclCatalog / EclProgram]
    GEO[Map and party state] --> Scheduler[RolfTourSession]
    Catalog --> VM[EclMachine]
    Scheduler --> VM
    VM -->|Typed request| Host[Script hosts]
    Host --> World[World and combat services]
    Host -->|Presentation request| UI[Godot]
    UI -->|Choice or acknowledgement| Scheduler
    World -->|Operation result| Scheduler
```


<a id="docs-scripts-loading-and-decoding"></a>
### Loading and decoding

1. Discover ECL archives case-insensitively, retaining canonical names and bank
   identity. Reject ambiguous filenames, malformed DAX containers, and duplicate
   record IDs. Bound file sizes and allocations as in the existing catalogs.
2. Retain the complete decompressed record. The current PoR decoder removes a
   two-byte prefix and uses virtual code origin `0x9900`. Verify the prefix's
   length convention against installed records before enforcing exact equality.
3. Decode the five initial jump instructions as an entry table. Keep numeric
   entry slots in the format layer; give them gameplay names only in the adapter.
4. Decode reachable instructions and retain undecoded bytes as data. Preserve
   opcode, operand encoding tags, raw virtual addresses, byte spans, and source
   record offsets for diagnostics. Never search arbitrary bytes for opcodes.
5. Validate operand bounds and branch destinations. A target cannot point into
   the middle of a known instruction or operand. A dynamically resolved target
   must be checked and decoded before execution, not assumed to have appeared in
   the static graph. Reject conflicting code/data interpretations in the initial
   implementation and report any original script that requires an exception.

Use one opcode specification for the native decoder, disassembler, and VM.
Separate statuses such as `grammar_known`, `execution_supported`, and
`runtime_verified`. An inspection catalog may retain programs with diagnostics;
execution may proceed only through instructions whose grammar and semantics are
supported. Do not label an entire program compatible merely because it parses.

The current inspection decoder recognizes tags `0`, `1`, `2`, `3`, `0x80`, and
`0x81`, including inline packed six-bit text and address-bearing operands. Its
coarse `memory` label is insufficient for execution: preserve distinctions among
tags and resolve operands according to each opcode's role. In particular, a jump
address must not be accidentally dereferenced as a variable. Specify byte/word
width, signedness, endianness, string bounds, and writable destination rules.

Menus and indexed branches have variable operand lists. Validate their count
encoding independently of execution. Dynamic lengths not yet understood remain
unsupported rather than desynchronizing the instruction stream. Likewise,
conditional skips must advance over one complete decoded instruction, including
variable operands, rather than a fixed number of bytes.

There are known reference discrepancies: our Pool decoder/tests use one operand
for `ECL CLOCK` (`0x34`), while the inspected GBE command registration uses two.
Keep a per-opcode evidence ledger with record offsets, reference revision, tested
grammar, and unresolved semantics. Do not copy another game's table wholesale.


<a id="docs-scripts-virtual-memory-and-game-state"></a>
### Virtual memory and game state

ECL addresses are integers in a virtual address space. Storage must distinguish
8-bit script/map cells from 16-bit logical variable cells; it cannot be a plain
64 KiB byte array with uniform addressing. The current implementation uses a
private script image and explicit variable bindings. The future mapped adapter
must retain checked regions and diagnostics for unknown addresses.

Mapped reads and writes go through the PoR adapter. Maintain one authoritative
value for party position, selected character, time, quest state, and similar
fields. Do not maintain an unsynchronized copy in both the VM and world model.
Raw backing bytes may preserve unexplained data for inspection but must not imply
that its gameplay effects have been implemented.

Specify and test arithmetic width, overflow, division by zero, comparison flags,
random bounds, table stride, and string termination before enabling the relevant
operation. Implement explicit integer operations rather than relying on C++
signed overflow. Inject a deterministic RNG; save its algorithm/version and state.

The shared catalog is read-only. The implemented per-machine writable image
supports embedded table writes and invalidates affected instruction spans.
Original self-modifying script behavior still needs differential validation;
working private-image fetches alone do not establish full compatibility.


<a id="docs-scripts-execution-and-suspension"></a>
### Execution and suspension

The following is an API sketch, not a compilable declaration or committed ABI:

```cpp
StartResult start(EntrySlot entry, TriggerContext context);
RunResult run(std::size_t instruction_budget);
ResumeResult resume(RequestId request, HostResult result);
MachineSnapshot snapshot() const;
```

`RunResult` is a tagged value containing one of:

| Result | Scheduler behavior |
| --- | --- |
| `Completed` | Invocation ended; process the next permitted trigger. |
| `AwaitingHost` | Dispatch a typed request once and wait for its result. |
| `BudgetExhausted` | Preserve state and continue on a later update. |
| `Fault` | Stop this invocation and show source context and the execution trace. |

Machine states are idle, running, waiting, completed, and faulted. Each update has
an instruction budget; stack depth, string sizes, request sizes, and trigger queue
length also have bounds. A repeated budget yield keeps the UI responsive and is
not itself a fault. A configurable total invocation limit detects runaway loops
and records a diagnostic rather than hanging forever.

For a host operation, first resolve and validate operands, then store its request
ID and continuation, and suspend. The continuation includes the next instruction
and any validated result destination. Calling `run()` while waiting must not
redispatch or reapply the operation. `resume()` validates the request ID and result
type; duplicate, stale, or mismatched replies leave state unchanged. The current
API separates `resume`, `resume_input`, and `resume_host` for these reply families.

The host validates a mutation before committing it and returns a result in the
original script's value convention. Apply that result exactly once before
continuing. Unsupported opcodes and calls fault with script ID, virtual address,
record offset, raw operands, stack, and trigger context. Previous successful
instructions remain committed: the VM is not an automatic whole-event rollback
system. Debugger replay uses an isolated snapshot to avoid repeating rewards.


<a id="docs-scripts-host-requests-and-godot-integration"></a>
### Host requests and Godot integration

Requests and results are typed value objects, preferably `std::variant`, with no
Godot node references inside the VM.

| Request family | Host behavior |
| --- | --- |
| Text, pictures, sprite setup, clear display | Update presentation in script order; acknowledgement semantics are opcode-specific. |
| Choice, number, string, character selection | Pause for input; validate range, encoding, cancellation behavior, and result destination. |
| Resource loading and script replacement | Resolve bank context, stage assets, then commit the requested change. |
| Monster setup and combat | Build encounter definitions, run combat, and return the validated result code. |
| NPC recruitment, inventory, treasure, damage | Delegate to party/world rules, retaining script-visible results. |
| Delay and time queries | Use the game clock, separating game-time advancement from presentation delay. |
| Built-in `CALL` / program operations | Dispatch recognized services through an explicit, versioned table. Missing implementations of known services fault; unrecognized IDs retain the documented PoR no-op behavior. |

`SAVE` and `SAVE TABLE` instruction names must not be confused with saving a game:
their actual variable/table write semantics belong in the opcode specification.

The game's GDExtension view `RolfTourView` (`src/OpenGoldBox/rolf_tour_view.h`)
owns the session (an `ExplorationSession` holding the `RolfTourSession`),
advances and resumes it, and draws its read-only
snapshots (`tour_snapshot.h`). Keep the command-line interpreter harness for
tests and research. The map demo's one-shot JSON subprocess is suitable for
inspection, but should not become the per-instruction gameplay transport.


<a id="docs-scripts-map-triggers-and-transitions"></a>
### Map triggers and transitions

An event number is not an ECL record ID or instruction address. The active area's
script can dispatch through branches or tables and can inspect coordinates,
facing, flags, and party state. Several cells may share an event number while
behaving differently.

The reference entry table suggests normal movement/update, search, pre-camp,
camp-interruption, and startup roles. Preserve that as evidence, not proof of the
exact scheduling conditions. Resolve entry roles and movement timing with a
trace of the original PoR release before connecting general gameplay dispatch.

The proposed flow is: validate a move, commit the appropriate position/time
changes, construct trigger context, invoke the verified entry slot, then process
the resulting requests. The precise order, blocked-move behavior, repeat checks,
and whether an entry runs every exploration update remain adapter policies to
verify. A completed script does not automatically consume or clear a map event.

The proposed `TriggerContext` (never written as a type) carries map ID, old/new position, facing, trigger kind, raw cell
byte, low-seven-bit event ID, and relevant state revision. Bit 7 has evidence for
an indoor flag; never use it as event-enabled or event-completed state. Event zero
does not justify skipping all area logic. See [Maps, wall artwork, and movement](PROJECT-REFERENCE.md#docs-maps).

While an invocation waits for a menu or combat, pause exploration commands rather
than accumulating clicks as future movement. Queue only explicitly permitted
engine triggers. Validate queued contexts against world/area revisions before
dispatch; discard stale old-area events after a transition.

For `LOAD FILES`, `LOAD PIECES`, and `NEW ECL`, keep map, script, graphics, and
monster-bank context distinct. Do not infer that all record IDs or banks match.
Stage and validate replacement resources before committing a transition. Define
which variables and call frames survive each opcode through evidence; do not
assume a script replacement behaves like a returning subroutine call. Run startup
only where the validated transition rules require it.


<a id="docs-scripts-creature-integration"></a>
### Creature integration

`LOAD MONSTER` supplies separate creature, count, and combat-icon operands in the
existing inspection model. Resolve the creature's archive bank through current
resource context, then call `CreatureFactory::create` for each instance. Store art
selection separately from `CreatureId`, since script-selected artwork can differ.
Stage the whole group before adding it so missing definitions do not create a
partial encounter. Bound counts and diagnose unresolved resource references.

HP generation, surprise, hostility, combat formation, and turn allowances belong
to encounter/combat rules. The factory's stored-max-HP default is not proof of
original encounter HP generation. `SETUP MONSTER`, combat monster loading, and
`ADD NPC` have different purposes; do not assume one automatically performs the
others. Recruitment must resolve which existing or new instance is transferred
to party ownership and preserve its live state according to validated behavior.


<a id="docs-scripts-persistence-and-debugging"></a>
### Persistence and debugging

The game's campaign host now implements [versioned idle-boundary campaign saves](CAMPAIGN-GUIDE.md#docs-saves) in every area. Pending-request serialization remains future work. The broader design below describes those extensions.

A session snapshot includes asset identities/hashes, compatibility-profile
version, active program, PC, return stack, comparison state, mutable VM regions,
resource context, pending request/continuation, trigger context/queue, RNG state,
and persistent world/party/encounter state. Store IDs and values, never native
pointers. Restore only against matching assets and supported snapshot versions.

Permit saves initially at defined boundaries: idle or waiting on a supported
serializable request. An interrupted combat is not resumable until combat state
has its own snapshot contract. Pending UI requests are reconstructed on load;
completed mutations are not reissued. This provides OpenGoldBox saves, not automatic
compatibility with original DOS save files.

Extend the map review tool with a read-only script inspector: candidate programs
that reference a map, decoded entry points, relevant branch/table evidence, and
dialogue previews. Clearly distinguish proven dispatch from static candidates.
Then add an explicit isolated-session runner with step, continue, breakpoints,
memory watches, and a bounded trace. Clicking a cell must not silently execute
its script against the user's campaign state.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/SCRIPTS.md).

<a id="docs-srd-model-routing"></a>
## SRD model routing policy

Adopted at the user's request. Applies to the SRD goal and survives task changes
through AGENTS.md, the workflow batch card and the handoff. This is an execution
rule, not authorization to resume a paused goal, expand scope, create tasks or
spawn agents. Existing authorization boundaries still apply.

<a id="docs-srd-model-routing-required-selection-before-implementation"></a>
### Required selection before implementation

At every batch start, after a context reset, and before any authorized delegation:

1. Read this policy and the current handoff; check existing approvals rather than
   reconstructing them from conversational memory.
2. Classify the work using the table. Record the exact requested model, reasoning
   effort, reason and escalation conditions in the batch card.
3. Report the selection visibly before implementation. Distinguish the intended
   model from the model actually configured. Never claim a switch occurred just
   because the instructions name a model.
4. Check that the model and effort are supported by the execution mechanism.
   If unavailable or unchangeable, report the mismatch and obtain a user choice
   before substituting another model for that assignment.

| Work | Model | Initial reasoning effort |
| --- | --- | --- |
| Bounded repetitive changes following an existing example: catalog entries, straightforward grants, documentation | `gpt-6-luna` | `low` |
| Normal implementation batches using established rules interfaces and approved controls | `gpt-6-sol` | `medium` |
| Complex rule interactions, save format changes, architecture, or difficult escalations | `gpt-6-astra` | `high` |

These are starting assignments to evaluate against actual delivery, not a claim
of guaranteed savings. Classify by the hardest required decision, not issue title
or patch size. A seemingly small spell can require Astra if its interactions or
persistence are unresolved. Do not reduce acceptance or testing for a smaller model.

The coordinator cannot change its own running model by writing a prompt or editing
this file. Use the user's model selection for the current task, or an explicitly
authorized delegation mechanism with a supported model override. Do not build
new orchestration tools or change global/project model settings for this policy.

<a id="docs-srd-model-routing-work-packet-and-ownership"></a>
### Work packet and ownership

Keep one implementation owner. Start sequentially; parallel agents and new tasks
still require explicit authorization. This policy does not grant that permission.
For an authorized handoff/delegation, send a compact packet containing:

- Exact outcome, issue IDs, acceptance criteria and exclusions.
- Applicable AGENTS.md instructions and links to workflow/routing policy.
- Relevant SRD references, existing approvals and unresolved decisions.
- Relevant files and one established implementation example.
- Required focused checks and final regression scope.
- Selected model/effort, elapsed time, checkpoint and escalation conditions.

Provide relevant source excerpts when necessary; do not forward the entire
conversation or ask the worker to rediscover the design. Require the worker to
honor scope, static-library boundaries, pause status and visible/audible questions.
The coordinator retains responsibility for acceptance, integration and delivery.

<a id="docs-srd-model-routing-escalation-and-review"></a>
### Escalation and review

Escalate after two unsuccessful fixes of the same failure, or immediately when
an unresolved architectural decision, rules interaction or save format change exceeds the
assigned tier. Move Luna to Sol for ordinary implementation difficulty; use Astra
for complex decisions or persistent failures. Preserve the patch, reproduction,
failed attempts, logs and remaining acceptance. Do not restart investigation.
Record and announce the new assignment. If no authorized mechanism can execute
the escalation, report the blocker and request the necessary user action.

A model escalation does not approve new scope. Out-of-scope dependencies still
require explicit user approval before implementation. Do not reset the batch's
60-minute checkpoint (90-minute maximum) on escalation.

Use stronger-model review selectively for consequential rules interactions,
save format changes and architecture. Review the diff and evidence; do not repeat a full
repository audit. Routine data changes need no automatic second-model review.

<a id="docs-srd-model-routing-measurement-and-continuity"></a>
### Measurement and continuity

At delivery/checkpoint record actual model(s), effort, completed player outcomes,
elapsed time, repeated fixes and review overhead. Include tokens/cost only when
available; otherwise mark unavailable. Evaluate total cost per accepted feature,
including failed attempts and review, rather than per-token price alone.

Retain the routing decision and escalation history in the current handoff until
delivery. After context reset, resume from that record; do not silently fall back
to a default model. Update these assignments only with user authorization or an
explicitly reported, already-authorized escalation. No unmeasured speedup claims.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/SRD-MODEL-ROUTING.md).

<a id="docs-srd-repo-map"></a>
## SRD repository map

Navigation reference, originally verified 2026-09-24; movement entry refreshed
2026-11-16, combat entry 2026-11-29. Use symbols rather than stale line
numbers. Update affected entries when ownership moves; this is not a second
architecture document or completion ledger. See [TECH](PROJECT-REFERENCE.md#docs-tech) for boundaries.

| Concern | Implementation entry points | Focused evidence / target |
| --- | --- | --- |
| Character creation, scores, class choices | `src/OpenGold.Rules.Srd5/src/character_rules.cpp`; Core `character_creator.cpp`, `character.cpp`, `character_pool.cpp` | `opengold_character_tests`, `opengold_training_tests` |
| Feature/feat provenance | `src/OpenGold.Rules.Srd5/src/feature_grants.cpp` | `opengold_feature_grant_tests` |
| Skills, tools, languages, starting styles | `src/OpenGold.Rules.Srd5/src/training.cpp` | `opengold_training_tests`; [training](FEATS-GUIDE.md#docs-training) |
| Cantrips, books, preparation, source validation | `src/OpenGold.Rules.Srd5/src/spell_access.cpp` | `opengold_spell_access_tests`; per-spell tests |
| Combat, legal commands, profiles, progression, saved-state validation | `src/OpenGold.Rules.Srd5/src/`: `character_definition.cpp` (`character_definition`), `session_commands.cpp` (`Session::legal_commands`), `module.cpp` (`character_profile`), `feature_grants.cpp` (`detail::validate_grants`), `session_checkpoint.cpp` (`Session::restore`) | `opengold_rules_tests`; affected feature tests |
| Status lifecycles and codecs | `src/OpenGold.Rules.Srd5/src/status_effects.cpp` | `opengold_status_effect_tests` |
| Movement/occupancy | `src/OpenGold.Rules/src/movement_grid.cpp`; SRD alias in `src/OpenGold.Rules.Srd5/src/combat_grid.h` | `opengold_combat_grid_tests`; [transit](RECOVERY-GUIDE.md#unconscious-transit) |
| Spell table and weapon/armor rules | `src/OpenGold.Rules.Srd5/src/spell_table.h`, `weapons.h`, `armor.h` | `opengold_spell_component_tests`, `opengold_weapon_catalog_tests`, `opengold_armor_catalog_tests` |
| Thrown weapons | SRD `Session::throw_weapon` | `opengold_thrown_weapon_tests`, `opengold_godot_thrown`; [packet](FEATS-GUIDE.md#thrown-weapons) |
| Campaign handoff, resources and saves | `src/OpenGold.Core/src/campaign_party.cpp`, `campaign_rest.cpp`, `campaign_save.cpp`, `combat_demo.cpp` | `opengold_campaign_rest_tests`, `opengold_rest_resource_tests`, `opengold_save_tests` |
| Creator and training controls | `src/OpenGoldBox/character_creation_view.cpp` (the wizard and party panel); its pages `creation_race_page.cpp`, `creation_class_page.cpp`, `creation_alignment_page.cpp`, `creation_attributes.cpp`; the Character sheet step `creation_sheet.cpp` and `creation_sheet_model.cpp`; `training_control.h`, `cantrip_control.h` | `opengold_creation_sheet_tests`, `tests/srd_creation_view_tests.gd`, asset-backed `tests/*cantrip_view_tests.gd`; [training](FEATS-GUIDE.md#docs-training) |
| Combat UI and decisions | `src/OpenGoldBox/combat_view.cpp` | `tests/*view_tests.gd`; registered targets in `src/OpenGoldBox/CMakeLists.txt` |
| Advancement and sheets | `src/OpenGoldBox/level_up_view.cpp`; the original rules' sheet `character_sheet_model.cpp` and `character_sheet_data.cpp`, drawn by `godot/scenes/character_sheet.gd` | `opengold_character_sheet_tests`, `tests/pool_sheet_view_tests.gd`, `tests/party_sheet_view_tests.gd`; feature-specific player-path checks and advancement checks |
| Demo research tools | `demos/src/OpenGold.Godot/` (sprite, equipment and sound-board demos only; the character, combat and Rolf views are the game's) | Build `opengold_godot` with `OPENGOLD_BUILD_GODOT=ON` in its own build directory |
| Localization | `src/OpenGoldBox/godot/locale/dynamic_sources.json`, `en.po`, `es.po`, `fr.po`; `tools/localization.py` | `python3 tools/localization.py --check` |
| Test registration and save checks | Root `CMakeLists.txt`, `src/OpenGoldBox/CMakeLists.txt`, `docs/PROJECT-REFERENCE.md` | Current-writer round-trips, supported-version migration, exact continuation and unsupported-version rejection; see [saves](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration) |

Core paths in the table are relative to `src/OpenGold.Core/src/` where shortened.
Rules own SRD semantics; Core owns campaign orchestration; Godot presents queries
and commands. C++20/RAII throughout; no new stack or general rules framework.

<a id="docs-srd-repo-map-local-build-environment"></a>
### Local build environment

- Windows, macOS and Linux are supported. The `default` preset (`build`)
  builds the native core and its tests only. The game and its Godot tests
  build in `build/macos-universal` (macOS) or `build/linux` (Linux), the
  presets `./build.sh` picks, and in `build/game` on Windows
  (`build-opengoldbox.cmd`). Demo build `build/godot` (Windows) or
  `build/sprite-demo` (macOS).
- Godot is found on `PATH` as `godot_console`, `godot` or `Godot`, or in the
  standard macOS application bundles (`find_program` in
  `src/OpenGoldBox/CMakeLists.txt`).
- Main project `src/OpenGoldBox/godot`; original assets in `OPENGOLD_GAME_DIR`.
- Prepare `opengoldbox_test_project` after final native/scene/localization edits.
  Only then use `--fixture-exclude-setup godot_project` for affected Godot tests.
- Godot tests run serially because they share user-data checkpoint paths.
- Asset-backed creator checks need `OPENGOLD_GAME_DIR` set to the original game folder;
  they are not all registered in the asset-free CTest suite. Use
  `tests/run_godot_test.cmake`, which detects script failures as well as exit codes.
- Creator training appears in `Description`; modifier details use `ModifiersModal`.
  Back/Next refreshes creator locale-dependent text.

Use [workflow](PROJECT-REFERENCE.md#docs-srd-workflow) for commands/check selection and
[coverage](RECOVERY-GUIDE.md#docs-srd-coverage) for delivery evidence. Discover target names with
`ctest --test-dir <build directory> -N` or targeted CMake searches; do not assume a
previous build contains newly added targets.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/SRD-REPO-MAP.md).

<a id="docs-tools"></a>
### Developer tools

The native tools build in every build directory (`build/opengold_maps`, or
`build/macos-universal/…`). `GAME_DIR` is an original game's folder. Run the
scripts from the repository root.

| Tool | Purpose | How to run |
| --- | --- | --- |
| `tools/screenshot.py` | Asks a running game for PNG screenshots and prints their paths. The game watches its screenshots folder, normally `OpenGold/screenshots` in the user-data folder; `OPENGOLD_SCREENSHOT_DIR` (an absolute path) moves it. `tests/screenshot_tool_tests.py` (`opengold_screenshot_tool_tests`) checks it without Godot. | `python3 tools/screenshot.py [--directory DIR] [--timeout SECONDS]`; pass `--directory` when the game was started with `OPENGOLD_SCREENSHOT_DIR`. |
| `tools/static_tables.py` | Finds function-local `constexpr` tables that are not `static` (MSVC gives a lambda its own copy), and test files that define their own `check()` or `rejects()`. CTest runs it as `opengold_static_tables`. | `python3 tools/static_tables.py [--fix] PATH...` |
| `tools/research_ecl_art.gd` | Research: decodes Pool of Radiance's ECL scripts to `user-data/ecl-art-research.json`, and writes static evidence of the art they use to `user-data/art-script-evidence.json` and `unresolved-art-evidence.md`. | `godot --headless --path demos/godot --script ../../tools/research_ecl_art.gd`, with the demos' extension built. |
| `tools/research_monster_art.gd` | Research: lists Pool of Radiance's monsters and their same-ID `CPIC` art candidates, writing reports to `user-data/`. Matching IDs are not proof of the game's choice. | `godot --headless --path demos/godot --script ../../tools/research_monster_art.gd`, with the demos' extension built. |
| `dev_tools/rsync_fallback.sh` | Defines an `rsync` that copies with `cp` where none is installed (Git for Windows), for the options the launchers use. | Sourced by `dev_tools/combat_tester/run.sh` and `dev_tools/party_tester/run.sh`. |
| `opengold_encounter_balance` (`tools/encounter_balance.cpp`) | Replays the Slums' roaming encounters through the campaign combat path to compare creature conversions and encounter challenge settings. | `opengold_encounter_balance GAME_DIR [SEEDS [CONTENT_PACK]]` (40 seeds and the SRD content pack by default) |
| `opengold_scripts` (`tools/scripts.cpp`) | Lists, disassembles and runs a game's ECL scripts. | `opengold_scripts --list GAME_DIR`, `--inspect GAME_DIR ARCHIVE RECORD`, `--run GAME_DIR ARCHIVE RECORD ENTRY [ADDRESS=VALUE ...]` or `--demo` |
| `opengold_maps` | Exports a game's maps for the map inspector; other modes print battlefields and fight formations. | [Maps, wall artwork, and movement](PROJECT-REFERENCE.md#docs-maps); [launching a demo](PROJECT-REFERENCE.md#docs-build-launch-a-demo) |
| `opengold_census` | Counts what the decoders read of each game's files, and finds the games' folders. | [Finding the games' folders](PROJECT-REFERENCE.md#docs-tech-finding-the-games-folders) |
| `opengold_import_edits` | Imports the Creature Stats Editor's edits into the game's data. | [Creature edits importer](PROJECT-REFERENCE.md#docs-install-creature-edits-importer) |
| `opengold_creatures` | Prints a game's creatures, or one by its exact name, or their equipment rows (`--equipment`). | [Deriving the rows](RECOVERY-GUIDE.md#docs-creature-equipment-deriving-the-rows) |
| `opengold_magic_items` | Prints every magic item in the item lists. | [Regenerating the list](FEATS-GUIDE.md#docs-magic_items-regenerating-the-list) |
| `opengold_campaign_sim` | Estimates how often a party gets through the Slums and then Kuto's Well. | [Campaign-arc simulator](../dev_tools/ai_lab/README.md#docs-campaign-sim) |

<a id="docs-srd-workflow"></a>
## SRD implementation workflow

Use [coverage](RECOVERY-GUIDE.md#docs-srd-coverage) as the entry point and as completion evidence, and
[the issue index](https://github.com/stdarg/OpenGoldBox/issues/186) as the backlog. Keep the
[full implementation plan](PROJECT-REFERENCE.md#srd-implementation), all twelve classes and later
level/multiclass milestones intact. Efficiency changes execution, not acceptance.

<a id="docs-srd-workflow-one-delivery-batch-cycle"></a>
### One delivery batch cycle

1. Read the short handoff, check branch/worktree state, then inspect the active
   issues and relevant comments. Use the repository map to locate code. Read
   TECH and relevant requirements once per context; re-read only changed or
   uncertain sections. Full backlog snapshots are for planning/reconciliation,
   not every implementation turn.
2. Fill the handoff card before coding: named outcome, original issues, immutable
   acceptance rows, source/level matrix, real dependencies, decisions and checks.
   Select a bounded package from the batching review, not an entire work family.
   Each requirement has one implementation owner; related tickets share evidence.
   Freeze included outcomes and exclusions. Prefer several features using an
   existing rules mechanism and approved controls over a broad infrastructure
   project. Selecting a batch does not authorize expanding its requirements.
3. Resolve related UI/policy questions together using the decision register.
   Existing approval is reusable only within its recorded scope. Keep dependent
   work pending when an answer is required; do useful independent work inside
   the batch. A new dependency outside accepted scope requires explicit approval
   before implementation; otherwise defer it. At most one approved prerequisite
   may be active with a return path. Do not ask again for routine choices or
   controls already covered by a recorded approval.
4. Plan persistence across the batch. Distinguish schema changes, semantic
   changes and data additions. Reuse valid records. A change to what a save holds
   raises the save version and commits its layout. Preserve every supported reader,
   add the required migration and retain a fixture from the previous writer.
   Tests check round-trips, supported migrations and unsupported-version rejection. See
   [saves](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration).
5. Implement a real player path, including all named grants/routes. No speculative
   helper or abstraction without an immediate consumer. A separate state machine
   may warrant a reviewable substep, not automatically another GitHub issue.
6. Finish the current edits before building; never modify inputs of a running
   build. Run focused checks as implementation evolves. Run required broader checks on
   the final integrated tree. Repeat after relevant changes/failures or unresolved
   risk, not routinely. Build before testing; record the tested revision/tree and
   commands. Save full logs locally and return concise results/failure excerpts.
7. Review every acceptance row, architecture, scope and diff. Record delivery
   once in [SRD coverage](RECOVERY-GUIDE.md#docs-srd-coverage) with links to durable tests/feature evidence; feature docs
   explain behavior, issue updates link to it, and handoff retains only next state.
   Commit owned work, then close only issues whose full acceptance is proven.
   Administrative consolidation is not functional completion.
8. At the review checkpoint report elapsed effort, delivered original requirements,
   player paths, blockers and new scope. Do not silently reset an unsuccessful
   trial. A checkpoint is a report boundary, not permission to skip checks, kill
   a live verification process or independently change goal status.

This batch policy supersedes old one-issue and mandatory-child-ticket execution
instructions in planning documents and issue boilerplate. Exact rule requirements,
new UI approvals, distinct state-machine review and all-class scope remain binding.
Do not mass-edit historical issues or close consolidation candidates just to
reduce counts. When an issue enters a batch, reconcile its execution note with
this policy without removing acceptance criteria.

<a id="docs-srd-workflow-scope-gate-and-compact-batch-card"></a>
### Scope gate and compact batch card

Fill this in the handoff before the next authorized implementation batch. It is
an execution record, not a requirement to re-approve already authorized work.

- **Authorization / status:** user instruction; active or paused.
- **Player outcome / issues:** bounded behavior and existing issue IDs.
- **Acceptance / exclusions:** fixed requirements; explicit deferred boundaries.
- **Reuse:** existing rules mechanism, components and approval IDs.
- **Model routing:** requested and actual model/effort, reason, execution mechanism,
  escalation conditions and failed-attempt count. Apply
  [the routing policy](PROJECT-REFERENCE.md#docs-srd-model-routing) and announce the selection before work.
- **Verification:** focused checks and one appropriate final regression pass.
- **Timing:** observed start, checkpoint (60 minutes; maximum 90), phase times.
- **Delivery:** completed player requirements / planned requirements; commits,
  issue closures, elapsed time, remaining work and blockers.

Record discoveries as short deferred notes in this card, not new implementation
or automatic GitHub issues. If an out-of-scope discovery blocks delivery, explain
what is blocked, the smallest additional work and its cost/uncertainty. Obtain
explicit approval before that work; continue independent in-scope work meanwhile.
Do not turn a blocked batch into unrelated work or reset its clock.

At the checkpoint, report the delivered result or the concrete reason for an
overrun and remaining work. Distinguish playable delivery from infrastructure
and administrative issue changes. Do not invent token or time savings. The next
batch after resumption is a measured trial of these rules; its checkpoint must
compare actual delivery and elapsed time with the fixed card. A checkpoint does
not automatically pause a goal or authorize scope expansion.

<a id="docs-srd-workflow-read-build-and-token-discipline"></a>
### Read, build and token discipline

- Use the map, `rg -n` and bounded `sed` ranges rather than whole large files.
  If output truncates, narrow the next query instead of repeating the same dump.
- Cache a backlog snapshot for the planning session. Refresh only affected issue
  bodies/comments at batch start, before closure, or when new evidence arrives.
- Batch independent reads; keep dependent edits, checks and approvals sequential.
- Avoid rewriting unchanged files: timestamp churn can trigger unnecessary builds.
- Do not reconfigure unchanged CMake or regenerate bindings without a cause.
  Adding a real target can require reconfiguration; measure that cost rather
  than avoiding a necessary test. Never build concurrently in the same directory.
- Build only the required targets; do not trigger app packaging/export for a
  rules-only change unless that packaging is part of acceptance.
- Poll a known live handle with useful waits; do not restart because observation
  timed out. Record handles in handoff before yielding long-running work.
- Optimize a build bottleneck only after timings identify repeated cost and a
  bounded fix is likely to repay its own effort. No new tooling project by default.

<a id="docs-srd-workflow-effort-and-checkpoint-record"></a>
### Effort and checkpoint record

Use UTC clock/tool timestamps. Set a delivery checkpoint 60 minutes after starting
a batch; it must occur no later than 90 minutes unless the user sets another limit. Exclude user-paused
intervals; label unknown timing rather than reconstructing it from memory.
Record coarse phase transitions, not per-command bookkeeping:

| Phase | Start/end UTC | Wall time | Evidence / outcome |
| --- | --- | --- | --- |
| Investigation/decisions | observed timestamps | measured or unknown | requirements and blocker |
| Implementation | observed timestamps | measured | changed paths |
| Build | observed timestamps | measured | log and configuration cause |
| Verification | observed timestamps | measured | tests, revision, results |
| Delivery | observed timestamps | measured | commit/push/issues |

Parallel phase durations overlap: report elapsed time separately and do not sum
it as unique effort. Report token deltas only if the runtime supplies comparable
start/end usage; otherwise mark unavailable. Never infer token savings from fewer
commits. At checkpoints compare accepted requirements delivered, original issue
closures, WIP, added scope and build/test time with the batch's baseline.

<a id="docs-srd-workflow-verification-selection"></a>
### Verification selection

Run `build.cmd` (Windows) or `./build.sh default --test` (macOS, Linux) for
the native suite; the targeted commands below are for development loops.
Native tests exist in every build directory. The game's tests
(`opengoldbox_test_project`, `opengold_godot_*`) exist only in a game build:
`build/macos-universal` on macOS, `build/linux` on Linux (both from
`./build.sh`) and `build/game` on Windows (`build-opengoldbox.cmd`). The
examples below use `$BUILD` for that directory; the `default` preset's `build`
serves for native tests only.
Build changed test targets before running them; `ctest` alone can run stale binaries.
Discover names with `ctest --test-dir $BUILD -N` when needed.

| Change | Minimum relevant evidence |
| --- | --- |
| Documentation/configuration | Diff/links and configuration parsing; no game rebuild. |
| Local rule or grant | Feature test plus affected grant/access/advancement tests. |
| Combat budgets, effects or movement | Feature plus rules/grid/effects tests as affected; shared changes also get native regression suite. |
| Serialization or campaign handoff | Feature, save and campaign continuation tests; supported-version migration, unsupported-version rejection and native regression suite. |
| Controls or presentation | Affected Godot runtime tests and neighboring shared input/layout checks; rendered checks for affected supported languages (English, Spanish and French) at 1120×800, 1600×1000 and 1920×1080, with 100% and 200% text ([UI style guide](UI-STYLE-GUIDE.md#13-review-at-playing-size)). |

Example focused build and test (replace names for the selected issue):

```bash
BUILD=build/macos-universal   # build/linux on Linux, build/game on Windows
cmake --build $BUILD --target opengold_action_surge_tests -j6
ctest --test-dir $BUILD --output-on-failure -R '^opengold_action_surge_tests$'
```

For game changes, prepare once after the last native/scene/localization changes:

```bash
cmake --build $BUILD --target opengoldbox_test_project -j6
ctest --test-dir $BUILD --output-on-failure -R '^opengold_godot_surge$' --fixture-exclude-setup godot_project
```

Fixture exclusion is valid only after successful preparation of the current
changes. CTest still runs the selected test's native fixture prerequisites.
Run Godot tests serially: internal test checkpoints share a user-data path.
Do not build concurrently in the same build directory. Avoid reconfiguring an
unchanged CMake setup; it can regenerate the Godot bindings unnecessarily.
Use `python3 tools/localization.py --check` after message changes.

For shared rules/persistence changes, build the affected native targets and run:

```bash
ctest --test-dir $BUILD --output-on-failure -E '^opengold_godot_' -j6
```

See [testing](PROJECT-REFERENCE.md#docs-testing) for new-machine setup, sanitizers and fuzzing; use those
when warranted by the change, not as a repeated gate for documentation or UI text.

<a id="docs-srd-workflow-reasoning-and-fresh-tasks"></a>
### Reasoning and fresh tasks

The [model routing policy](PROJECT-REFERENCE.md#docs-srd-model-routing) governs assignment: Luna/low
for bounded repetition, Sol/medium for normal batches, Astra/high for complex
rules, save format changes, architecture and escalations. Record actual execution settings;
repository prose cannot switch a running model. This policy takes precedence over
using the project default below as the intended effort for every task.

`.codex/config.toml` selects `low` for routine project work without changing the
model or global preferences. Use `high` for rule interactions, state machines,
save format changes and difficult debugging. Explicit task settings can override
the project default. Existing tasks may retain their selected setting; wording
in a prompt does not dynamically switch reasoning effort.

In the desktop app, select effort when starting the task. For a CLI task:

```bash
codex -C . -c 'model_reasoning_effort="high"'
```

This follows the [official configuration precedence and override guidance](https://learn.chatgpt.com/docs/config-file/config-advanced).
Do not change models or enable parallel agents as an incidental optimization.

At a completed major milestone, use a fresh task when user-authorized. Pass only
the next issue/milestone, repository, handoff link, constraints and done criteria;
do not fork the full conversation. Preserve the overarching goal and its status.
Only one task should own implementation at a time, and pausing must not launch
replacement work. A fresh task does not inherit an active goal automatically.

Suggested starting message after explicit resumption:

> Read AGENTS.md and docs/RECOVERY-GUIDE.md. Implement the named next milestone using
> docs/PROJECT-REFERENCE.md, preserving the full SRD scope and recorded approvals.
> Verify current repository/issue state, complete the issue's acceptance checks,
> commit and push owned changes, and update the coverage ledger.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/SRD-WORKFLOW.md).

<a id="docs-tech"></a>
## Technical architecture

<a id="docs-tech-4-chosen-stack"></a>
### 4. Chosen Stack

<a id="docs-tech-runtime-and-language"></a>
#### Runtime and Language

- `Godot 4.x` for desktop presentation, input, scenes, UI, shaders, and packaging
- `C/C++` as the primary implementation language across the project
- a native C/C++ toolchain for the engine, tools, and tests

<a id="docs-tech-c-engineering-guidelines"></a>
#### C++ Engineering Guidelines

- use `C++20` as the project language standard; do not depend on
  compiler-specific `C++ latest` behavior
- employ RAII for all owned resources so cleanup is deterministic and tied to
  object lifetime
- bias toward smart pointers when pointer ownership is required: prefer
  `std::unique_ptr` for exclusive ownership and use `std::shared_ptr` only when
  ownership is genuinely shared
- prefer value types and standard RAII containers, such as `std::vector` and
  `std::string`, over heap allocation when pointer semantics are unnecessary
- do not express ownership with raw pointers; raw pointers and references may
  be used only as non-owning views with lifetimes made clear by the API
- maintain separation of concerns between file-format decoding, engine and game
  rules, campaign-specific behavior, and Godot presentation code

Shared implementation boundaries:

- `OpenGold.Core/save_file` owns bounded file reads and verified, durable save
  replacement. Campaign serialization and the game's combat view use this service;
  neither duplicates platform file handling. Temporary files and native handles
  have scoped owners, including failed writes.
- `CombatDemo` holds a scoped campaign edit lock. A failed initial snapshot
  validation releases the lock before returning an error; completing or destroying
  combat releases it as well.
- The game's `godot_nodes.h` owns detached nodes until Godot accepts them as
  children. Returned node pointers borrow from the parent. `godot_images.h`
  centralizes conversion from engine RGBA images to Godot resources.
- The rules interface (`opengold/rules.h`) is one abstract class per concern:
  `CombatRules` (identity, fights and their options), `EquipmentRules` (items
  and coins), `CheckRules` (ability checks outside a fight),
  `AdvancementRules` (profile, spells, experience, levels and training),
  `RestRules` (the vital state outside a fight: rests, time, Hit Points,
  hazards) and `CampMagicRules` (camp actions, potions, scrolls, exploration
  spells, the temple). `RulesModule` inherits them all; a Core function that
  uses one concern takes that concern, not the module. The rest resources only
  the SRD offers (Hit Dice, temporary Hit Points, Short Rest choices, training
  a rest replaces, reading scrolls) are `RestResourceRules`, which a module
  hands out through `RulesModule::rest_resources()`: the SRD module returns
  itself, the original rules null, and Core tests the pointer instead of
  catching an exception. In the same way, `RulesModule::sheet_display()`
  hands out `SheetDisplayRules` (`opengold/sheet_display.h`, #862): read-only
  answers a character sheet shows, such as how the Armor Class and THAC0 add
  up, each weapon's attack, the saving throws, movement, each class's next
  level, thief skills and memorized spells. The original rules return it;
  the SRD module returns null.
- The SRD module shares one deterministic dice implementation across character
  creation, combat, and temple healing, preserving saved random sequences.
- The SRD module's private `MovementGrid` centralizes movement-step legality and
  cost for planning, execution, and checkpoint validation. A single Dijkstra
  search supplies all legal destinations. Pure grid helpers and staged checkpoint
  validation are documented in the [complexity review](PROJECT-REFERENCE.md#docs-complexity-review),
  including correctness arguments and exhaustive small-grid checks.

<a id="docs-tech-status-effects-and-game-time"></a>
#### Status Effects and Game Time

The SRD module owns one value-based effect model for PCs, recruited NPCs and
monsters. Base statistics remain authoritative; current effects contribute
contextual modifiers through shared sight, attack and saving-throw queries.
Each application records its own ID, scoped source, original save DC, duration
and recovery schedule. Source references are identifiers, never actor pointers.

`status_effects.h/.cpp` contains the testable lifecycle, save resolver and codec.
Combat owns participating actors' mutable effects. The campaign receives their
opaque rules continuation and updates reserve members separately. A snapshot's
elapsed-time delta is applied once, preventing duplicate recovery rolls.
Six-second rounds are partitioned across fixed initiative slots; exploration
steps advance the game's step time (a minute, ten searching, as the
originals; [First-run setup and configuration](CAMPAIGN-GUIDE.md#docs-configuration)). Rendering, menus and wall-clock waiting do not
advance effects. Campaign time retains milliseconds within each minute, including
rest-completion precision. Effect processing orders simultaneous events by entity
and application ID so different time-update sizes preserve RNG continuation.

Rules 0.5.0 adds Blinded through the blindness option of Blindness/Deafness.
The combat checkpoint (`OGCOMBAT 77`) stores all effect applications, timers, presentation
facing, pending movement reactions, involuntary allied overlap, remaining Hit Dice, mortality recovery clocks and sourced Temporary HP.
Movement queues retain their saved progress; future weapon attacks use
the corrected [Heavy requirements](FEATS-GUIDE.md#docs-heavy-weapons). The
[weapon catalog](FEATS-GUIDE.md#docs-weapon-catalog) contains all 38 SRD weapons while retaining
original campaign conversions and prices. The [armor catalog](FEATS-GUIDE.md#docs-armor)
uses shared category definitions for equipment, AC and starting-class training;
equipped ability checks combine these penalties with character skill/tool grants.
Core only collects equipped IDs and delegates the query to the rules module. The campaign
save (`OPENGOLD-CAMPAIGN 64`, one save version for every game) stores the clock, encounter scopes, rules-owned effect state and
acquired feature/feat grants with source IDs, acquisition levels and choices.
It also stores training selections and source grants, completed Short Rest
spending tickets and individual eligibility records.
The current writer uses version 64 (`save_version.h`); readers migrate
versions 59–63 and load 64 (`readable_version` in `campaign_save.cpp`).
Unsupported versions are rejected; see the
[save version](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration). Core owns campaign clock advancement
and transactional commits; the rules module owns rest qualification, timing,
completion benefits and resource arithmetic. A rest completes in one step or is
interrupted and grants nothing
([SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation)).
See [training](FEATS-GUIDE.md#docs-training),
[rest resources](RECOVERY-GUIDE.md#rest-resources), [recovery clocks](RECOVERY-GUIDE.md#docs-recovery-clocks) and [status effects](RECOVERY-GUIDE.md#status-effects) for
mechanics, scope, persistence and tests.

Campaign saves store Wizard choice history. Core replays spell
edits at their attained level between advancement records; SRD validates learning,
preparation and cantrip replacement. A completed Long Rest creates a once-only
choice window for eligible members before campaign actions resume. Profiles
record replacement provenance. See
[Wizard spell choices](SPELLCASTING-GUIDE.md#wizard-spell-choices) for the bounded catalog.

Rules 0.6.19 derives [Wizard spell access](SPELLCASTING-GUIDE.md#spell-access) from sourced grants,
separating known cantrips and retained book entries from current preparation.
Profile recipes validate casting access against those grants. Full selection controls and source-specific free
casts came later.
[The Savage Attacker decision](FEATS-GUIDE.md#docs-savage-attacker) retains a value-based pending
hit until a legal player choice resolves damage and any interrupted movement.
Snapshots expose display values; rules validate choices and Godot owns the dialog.

Rules 0.6.21 adds [Somatic hand eligibility](SPELLCASTING-GUIDE.md#docs-spell-components) to the existing
spell command query. Spell components were later removed
([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)); speech-blocking sources are not pursued.

Rules 0.6.23 adds [Sacred Flame](SPELLCASTING-GUIDE.md#sacred-flame) through the shared spell-access,
saving-throw and typed-damage services. The class-driven Godot cantrip control
now supports Clerics and hides stale choices when the class changes. PC12
validates the grant/casting mask; Core remains independent of spell mechanics.

Rules 0.6.24 keeps the ordinary and Action Surge allowances in a rules-owned
`ActionBudget` value. Magic eligibility consumes only the ordinary action;
other actions spend the restricted allowance first. Existing legal-command
and recovery-pool queries expose the feature without SRD parsing in Core/UI.
See [Action Surge](RECOVERY-GUIDE.md#action-surge) for persistence boundaries.

<a id="docs-tech-why-this-stack"></a>
#### Why This Stack

`C/C++` fits the project because it supports a portable native engine with direct integration into Godot:

- binary format parsing
- rules processing
- combat state
- scripting/event execution
- save/load behavior
- compatibility quirks
- automated testing

`Godot` is used as the shell around that engine because it gives the project:

- fast UI iteration
- scene composition
- built-in 2D rendering
- shader support
- input abstraction
- desktop export targets


<a id="docs-tech-5-high-level-architecture"></a>
### 5. High-Level Architecture

OpenGoldBox is a small set of clearly separated modules:

```text
src/
  OpenGold.Core/                  engine behavior; Pool of Radiance code in opengold::por
  OpenGold.Rules/
  OpenGold.Rules.Srd5/
  OpenGold.Rules.Original/        the original games' systems and their rules module
  OpenGold.Formats/
  OpenGoldBox/                    the game: GDExtension and Godot project
demos/src/OpenGold.Godot/         the reference demos' GDExtension
data/                             OpenGoldBox's own game data: encounters, monsters, shops,
                                  companions, default parties, art tables, SRD rules content
art/                              OpenGoldBox's own logo, lettering, icon and heads
cmake/                            CMake helper scripts
docs/                             the guides; save-schema/ holds the save layouts
tools/                            native command-line tools and Python/GDScript helper scripts
dev_tools/                        developer tools: Godot tools, the native dos_probe,
                                  shared/ C++ code and rsync_fallback.sh
tests/                            native and Godot checks
```

The per-game adapter described below as `OpenGold.Game.PoolOfRadiance` has
no module of its own: the code for every game lives in `OpenGold.Core`, much
of it under the `opengold::por` namespace, a name kept from when Pool of
Radiance was the only game. The presentation layer described as
`OpenGold.Godot` is the game's `src/OpenGoldBox`.

<a id="docs-tech-opengoldformats"></a>
#### `OpenGold.Formats`

Responsible for reading and decoding original game data:

- DAX containers
- maps
- portraits
- combat sprites
- wall and scene art
- items
- monsters
- characters
- save structures used for analysis or import
- ECL script data

This layer converts raw files into typed structures. It should not contain gameplay rules or UI logic.

<a id="docs-tech-opengoldcore"></a>
#### `OpenGold.Core`

Responsible for engine behavior implemented by OpenGoldBox:

- world state
- party state
- campaign-to-combat adaptation through `OpenGold.Rules`
- exploration movement and encounter setup
- inventory/equipment logic
- event dispatch
- compatibility behaviors

This layer must have no dependency on Godot. It should be runnable directly under the native test suite.

The town session, `RolfTourSession` (`rolf_tour.h`), hosts every Gold Box
game's scripts: the events, encounters, doors, travel and clock. Each town
service is a class of its own, with its own header, that owns its state and
the visit in progress: `HallService` (training halls), `TempleService`,
`ShopService` (the shops' stock and the open shop), `TreasureService` (loot
waiting for room, the script's staged treasure and the treasure pile),
`VaultService` (Dark Queen's vault), `CampService` (a camp's rest, its
interruption rolls and the wait for spells), `ShipService` (Buck Rogers'
ship fight) and `BuckRogersMenuService` (Buck Rogers' booty, shop, team and
rest menus). The session holds one of each and forwards to it. A service
reaches the session only through `TownServiceHost`
(`town_service_host.h`), which the session implements and lends it for one
call, so a service keeps no pointer into a session that is copied or moved,
and a test can serve a service from a host of its own. The session's own
types live beside it: what the view shows in `tour_snapshot.h`, the areas it
loads in `phlan_resources.h`, and the records it keeps of its events (the
event checkpoint, Word of Recall's sanctuary, a Teleport's arrival, the
hidden entrances) in `tour_records.h`.

The session's script hosts are classes of their own too, each owning its
state: `EncounterHost` (`encounter_host.h`: the monsters a script stages,
SETUP MONSTER, LOAD MONSTER, the encounter menu, COMBAT's fight and its
end, the Buck Rogers games' fights among them), `VgaHost` (`vga_host.h`: the
256-color engine's commands, Treasures' overland, Fix, crown and romance,
Pools of Darkness's area map), `BuckRogersHost` (`buck_rogers_host.h`: the
Buck Rogers games' commands, the character record their scripts read and
write, and the solar map) and `DoorHost` (`door_host.h`: locked doors,
OpenGoldBox's hidden shop entrances and the Wand of Secrets). They reach the
session only through `TourHost` (`tour_host.h`), which extends
`TownServiceHost` with what a script host needs (the loaded map, the
picture shown, the clock, the other services) and which the session also
implements and lends for one call. The session dispatches each script
command to its host and forwards its public calls.

<a id="docs-tech-opengoldrules-and-opengoldrulessrd5"></a>
#### `OpenGold.Rules` and `OpenGold.Rules.Srd5`

The C++20 rules interface provides encounter creation, immutable display
snapshots, legal commands, validated submission, outcomes and versioned
checkpoints. The SRD 5.2.1 implementation owns combat turns, movement/targeting,
attacks, spell resources, HP, dice and serialization. It depends on the interface
and standard library, not Godot, ECL or original creature file formats. The
application injects a module into the campaign adapter. See [Combat module and encounter fixtures](CAMPAIGN-GUIDE.md#rules).

<a id="docs-tech-opengoldrulesoriginal"></a>
#### `OpenGold.Rules.Original`

Two libraries share this folder:

- `opengold_original_systems`: the original games' systems, what their
  records, tables and subsystems are. A game's identity under its original
  rules (`original_game.h`), characters' numbers, races and classes
  (`original_rules.h`), spells (`original_spells.h`), combatants made from
  records (`original_combat.h`), the Krynn games' tables, and Buck Rogers'
  skills, upkeep, ship combat and solar map. It depends on `OpenGold.Formats`
  and the rules interface only.
- `opengold_rules_original`: the original rules as a rules module, character
  creation and advancement, rest and camp magic, and the combat session. Its
  entry points are in `original.h` (`rules_module`, `character_rules`,
  `design_character_rules`). It depends on the systems library.

`OpenGold.Core` builds on the systems library and reaches either rules module
only through the rules interface: it links neither module and includes neither
module's header (`original.h`, `srd5.h`); `CMakeLists.txt` refuses a build
that does. The game, the tools and the tests that make a module link it
themselves.

<a id="docs-tech-opengoldgamepoolofradiance"></a>
#### `OpenGold.Game.PoolOfRadiance`

The original plan's module for Pool of Radiance-specific configuration and
adapters:

- campaign bootstrap
- title-specific content wiring
- title-specific compatibility workarounds
- mappings between decoded data and engine concepts

It was never split out. `OpenGold.Core` now plays every Gold Box game: a game
is a `GoldBoxGame` (`opengold/gold_box_game.h`), `identify_game`
(`game_census.h`) tells which one a folder holds, and per-game differences are
chosen by that value, such as each game's script commands in `ecl.cpp`.

<a id="docs-tech-opengoldgodot"></a>
#### `OpenGold.Godot`

Responsible for presentation and interaction:

- scene composition
- rendering
- input mapping
- UI layout
- audio hooks
- animation hooks
- filter selection
- user-facing installation/import flow

This project should consume the engine rather than define it.


<a id="docs-tech-6-data-flow"></a>
### 6. Data Flow

The intended runtime flow is:

```text
User selects a Gold Box game's installation
        ↓
OpenGoldBox identifies the game and validates required files
        ↓
OpenGold.Formats decodes DAX/ECL/maps/items/graphics
        ↓
OpenGold.Core maps that game's data into engine inputs
        ↓
OpenGold.Core simulates gameplay
        ↓
OpenGold.Godot renders state and collects player input
```

The original SSI executable never runs. OpenGoldBox interprets game data through its own code.


<a id="docs-tech-7-reverse-engineering-approach"></a>
### 7. Reverse Engineering Approach

The project should follow a clean-room-compatible discipline even if one developer performs multiple roles:

- prefer published format documentation and black-box observation first
- inspect binary behavior only when needed to answer a specific compatibility question
- document findings as specifications, not code translations
- implement from specification, not from copied routines

Record new findings in the existing guides in `docs/` (the campaign, feats,
recovery and spellcasting guides, this reference, the SRD content reference,
the UI style guide and the Easter eggs list); do not add new guides.
Use [ECL decoding and execution](#docs-scripts) for script behavior,
[the campaign guide](CAMPAIGN-GUIDE.md) for game behavior, and the source-record
links in this guide for earlier format investigations. Current readers live in
[`src/OpenGold.Formats`](../src/OpenGold.Formats); do not create the separate
format Markdown files proposed by the original architecture plan.

The key rule is that repository artifacts should describe file formats and observed behavior, not reproduce original source or decompiled logic.


<a id="docs-tech-8-content-and-asset-strategy"></a>
### 8. Content and Asset Strategy

OpenGoldBox must not ship copyrighted Pool of Radiance assets or data. The application should:

- prompt the user to locate a valid game installation
- verify required files are present
- decode assets locally at runtime
- optionally cache derived textures on the user's machine

It must not:

- include extracted original sprites in the repository
- ship original maps, text, portraits, or music
- convert copyrighted assets into distributable project content

This keeps the distribution limited to OpenGoldBox-authored code, UI, shaders, and documentation.


<a id="docs-tech-9-graphics-and-rendering-design"></a>
### 9. Graphics and Rendering Design

The rendering strategy should separate original artwork from modern UI.

<a id="docs-tech-original-art-layer"></a>
#### Original Art Layer

This layer renders decoded game assets such as:

- combat sprites
- portraits
- map tiles
- wall textures
- scene illustrations

<a id="docs-tech-vga-colour-levels"></a>
##### VGA colour levels

The games store a colour as three 6-bit levels, 0 to 63, and the game widens
each to 8 bits by exact scaling, `level * 255 / 63`: the full-scale analog
output of the VGA's digital-to-analog converter, so 0 is black and 63 is full
white. Every decoder (Gateway, the 256-color games, the UA kit's pictures and
its exploration view) goes through `format::widen_vga_level`, so one level is
one colour whichever game drew it. Decided 2026-11-25 (issue #418) over bit
replication (`level << 2 | level >> 4`, at most 1 apart in 30 of the 64 levels)
and DOSBox's `level << 2` (63 shows as 252). The UA kit's palette files hold
8-bit values of its own making, `level * 4 + 3` (0 for 0); `narrow_vga_level`
takes the top six bits, which gives back both those and every widened level,
where rounding `value * 63 / 255` would misread the kit's level 1 (7) as 2.

<a id="docs-tech-exploration-map-knowledge"></a>
#### Exploration Map Knowledge

Normal overhead maps show only cells the party has occupied or seen in the
first-person exploration view. Unknown cells are solid black, with no grid,
walls, or doors. Known cells stay revealed after moving or turning away. The
full/visited map toggle is removed. `--no-fog` reveals the whole overhead map
for inspection; it changes presentation only and is never saved as exploration.

`TourSnapshot` keeps distinct 256-bit `visited` and `seen` sets. An occupied
cell is always in both; merely seeing a cell does not mark it visited. The
session retains each district's history when switching maps. Restarting the
campaign clears both histories, and failed event rollback restores both.

`render_exploration_view` produces the 88×88 image and visible-cell mask together.
Each pixel records its source cell as walls are painted from far to near.
Opaque foreground pixels replace the previous owner; transparent openings
preserve the surface behind them. The featureless floor is assigned cells in
the same far/middle/near projection bands, bounded to the renderer's two cells
ahead. Sky and the horizon reveal no distant map cells; map edges do not wrap.
A candidate pixel owner also needs a clear sightline across map edges. Both
faces of an edge can block discovery, even if the painter leaves some distant
pixels outside the foreground wall silhouette. Artwork openings and known
passages can admit sight. Door interaction flags alone do not admit sight.

`RolfTourSession::observe_view` merges that mask into persistent knowledge when
the game composes its exploration image. Encounter pictures do not discover a
new sightline. An opening script must publish its starting pose before discovery
can occur. The core owns all history without depending on Godot. Campaign saves
store per-district seen masks. See
[campaign saves](CAMPAIGN-GUIDE.md#docs-saves).

<a id="docs-tech-goliath-combat-sprites-and-draw-order"></a>
#### Goliath Combat Sprites and Draw Order

Approved rendering decision, 2026-09-18: use the **stretched** Goliath treatment
selected in the [combat sprite demo](../dev_tools/combat_sprite_catalog/README.md#docs-sprite-demo).

- A Goliath occupies **one square**, the lower square under its feet. Its
  position, movement, pathfinding, collision, targeting, and selection refer to
  that square. Sprite dimensions never create additional occupied cells.
- Its visible artwork is exactly **one square wide and 1.25 squares tall**.
  Scale the axes independently using the nontransparent bounds, center it
  horizontally, and align its visible feet to the bottom of the occupied square.
  This makes it extend into the bottom 25% of the square above. Ignore transparent
  source padding when fitting and anchoring each rendered pose.
- **Monsters may occupy the square above the Goliath.** The overhanging pixels
  do not reserve that square or redirect a click there to the Goliath.
- Render combat sprites **from the bottom of the screen toward the top**:
  descending battlefield Y, because Godot Y increases downward. This always
  applies to monsters. Players share the same pass so a monster in the upper
  square is drawn after the Goliath below and covers its overlapping pixels.
  Break same-row ties by ascending X and then entity ID for deterministic output.
  Sort a separate draw list; retain the rules snapshot's initiative order.
- Terrain and cell markers render before sprites; health bars render afterward.
  Panning and zooming preserve this ordering. Dead/unconscious figures retain the
  same rendering order and existing tint treatment.

The game draws a character this way when its combat icon size is **Large**, the
size character creation gives Goliaths.

A creature that fills more than one square
([FOOT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills)),
such as a troll filling two one above the other, is drawn over all of them:
an original icon fitted to those squares, exported art at the catalog's scale
standing on their bottom edge. It is drawn in the row of its lowest square,
and a click on any of its squares picks it.
The game battlefield fits sprites in `combat_battlefield.gd`; the demo preview uses
`combat_sprite_canvas.gd`. Godot checks verify size, padding, anchoring, and zoom;
the native draw-order check verifies row order. Party
tests verify a monster can move into the square above a Goliath and retain that
position through save/restore. Combat input continues using logical cells.

<a id="docs-tech-modern-ui-layer"></a>
#### Modern UI Layer

This layer replaces the original interface with native presentation:

- modern fonts
- tooltips
- combat log
- party panel
- action bars
- character sheets
- inventory screens
- journal and map views

The UI should be drawn natively in Godot rather than by scaling the original text interface.

<a id="docs-tech-filter-pipeline"></a>
#### Filter Pipeline

Not implemented: this is a plan for later. The source has no filter service,
xBR or Scale2x code.

The chat strongly favored `xBR`-style enhancement as the first upscale path. The preferred architecture is:

```text
Decoded original image
        ↓
Graphics filter service
        ├── Original
        ├── Nearest
        ├── Scale2x
        ├── xBR
        └── optional CRT/post effects
        ↓
Godot texture output
```

Important constraints:

- do not embed GPL `xBRZ` source directly unless the repository license strategy explicitly changes to allow that
- prefer permissively licensed shader implementations or an original implementation
- treat AI-assisted upscaling as optional and post-1.0
- never ship AI-derived versions of original assets as bundled content

<a id="docs-tech-texture-cache"></a>
#### Texture Cache

The game keeps no art cache on disk. Two caches in memory, both in
`src/OpenGold.Core/src/`, keep it from reading and converting the same files
again:

- `ArchiveLoader` (`archive_loader.h`) keeps every DAX archive it decodes and
  every folder listing it reads for the life of the process, shared and
  read-only. It reads a file or folder again when its size or time of change
  differs, and keeps nothing changed within the last second. It is safe to use
  from several threads.
- `Memo` (`memo.h`) keeps converted art, such as pictures, animations and wall
  sets in `area_loading.cpp`, keyed by the archives it was made from, so a
  changed archive makes a new key. Each memo holds at most 128 results and
  drops the least recently used (commit `6349d17d0`); a caller still holding a
  dropped result can keep using it.

A disk cache of filtered textures was planned for the filter pipeline above,
but is not implemented:

```text
user-data/
  cache/
    por/
      xbr4/
      nearest/
```

Such a cache would be a local optimization, not a distributed asset pack.


<a id="docs-tech-10-scripting-and-event-execution"></a>
### 10. Scripting and Event Execution

The ECL system is a critical part of the design.

OpenGoldBox should:

- decode ECL resources into typed instruction data
- execute those instructions in an OpenGoldBox-owned runtime
- let original scripts drive progression and event behavior where practical

Target flow:

```text
ECL*.DAX
   ↓
EclDecoder
   ↓
Instruction stream / IR
   ↓
OpenGoldBox ECL runtime
   ↓
Core state changes, encounters, dialogs, flags, transitions
```

This is preferable to rewriting campaign progression as hand-authored C/C++ scene logic because it keeps the engine reusable and preserves original behavior more faithfully.


<a id="docs-tech-11-rules-and-compatibility"></a>
### 11. Rules and Compatibility

The game has two rule sets, and a new game's first question picks one.
`OpenGold.Rules.Original` plays each game by its own original rules (AD&D
attack calculations, initiative, spell memorization, class restrictions, and
the Buck Rogers games' skills). It is the default for a new game
(`new_game_rules` in `src/OpenGoldBox/game_rules.h`). Unlimited Adventures,
both Buck Rogers games and The Dark Queen of Krynn offer only the original
rules: the SRD does not supply their native monsters and character records
(`StartupView` in `startup_view.cpp`). See [the original rules](CAMPAIGN-GUIDE.md#docs-original-rules).

**SRD 5.2.1** (`OpenGold.Rules.Srd5`, approved 2026-09-06) is the optional
alternative for the other games, using standard turns and spell slots. Open5E
is a content source, not a rules engine. A versioned offline snapshot and
curated profiles avoid a runtime API dependency. The 2026-09-06 decision made
the SRD the only baseline and dropped the plan to reconstruct original AD&D
rules; that is historical, since the original rules module was later built
alongside it.

Campaign adapters preserve original encounter identities/counts and script-visible
results. They explicitly select converted combat definitions without rewriting
raw `CreatureCatalog` data. Original maps, dialogue, quest flags and progression
remain reverse-engineering targets. Campaign combat uses the original tactical
geometry ([Exploration and encounter conversion](CAMPAIGN-GUIDE.md#expedition)); the first combat milestone used an
approved authored arena and fixed party.

The UI and demonstration AI submit commands offered by the selected rules
module. They do not calculate hit chances, damage or resource costs. Saves bind
to module and content identities; unknown definitions and incompatible saves
fail explicitly. Replacement currently occurs at C++ composition/build time,
not through a dynamic plugin ABI. The demo UI knows its presented action verbs.

Document unimplemented SRD mechanics and conversion choices in [Combat module and encounter fixtures](CAMPAIGN-GUIDE.md#rules).
The first playable subset is not a claim of full SRD or campaign compatibility.


<a id="docs-tech-12-testing-strategy"></a>
### 12. Testing Strategy

Testing is a first-class architectural concern.

<a id="docs-tech-automated-tests"></a>
#### Automated Tests

The project should maintain a compatibility-heavy test suite covering:

- parser correctness
- rule calculations
- combat edge cases
- spell behavior
- event/runtime execution
- state serialization

Parameter-heavy rule verification is one reason a strongly typed C/C++ implementation was preferred. The project should select one consistent native testing framework early.

Native checks must remain active when `NDEBUG` is defined; use explicit failures
instead of C `assert` for test expectations. Synthetic fixtures exercise malformed
sprite dimensions, in-memory SRD content parsing, campaign encounter placement,
and checkpoint failure recovery without an installed original game.
`srd5::parse_content` owns the parsed definitions and shares validation and content
identity calculation with the filesystem loader.

The [native coverage and fuzzing guide](PROJECT-REFERENCE.md#docs-testing) documents synthetic art and
effect contracts, deterministic mutation checks in CTest, and optional isolated
Clang libFuzzer builds with ASan/UBSan. Accepted combat checkpoints must remain
saveable after legal commands; mutation tests verify round trips, deterministic
continuation, and rejected-command atomicity.

Game builds also register headless Godot checks with CTest. Their fixture builds
the extension, copies the pinned rules, and imports the game project without an
export or original game data. Each script must exit successfully and print its
completion marker within a timeout. See the [game test commands](PROJECT-REFERENCE.md#docs-testing-running-the-suite-use-buildcmd)
and [the full suite](PROJECT-REFERENCE.md#docs-testing-the-full-suite-including-godot-and-localization).

Runtime screenshots belong to the Godot presentation boundary. The native
`ScreenshotService` autoload captures completed renderer frames and owns no
campaign state. Global input routes Ctrl+S to that service, including input from
dialog windows; a local request file exposes the same capture operation to tools.
Godot references and scene ownership manage images, file handles, and notification
nodes. The service continues processing while paused and bounds waits for frames.

<a id="docs-tech-behavioral-oracle-testing"></a>
#### Behavioral Oracle Testing

The original game should be used as an observation oracle:

- construct repeatable scenarios
- record outcomes from the original game
- encode expectations as tests

High-value cases include:

- spells
- surprise and initiative
- ranged combat
- condition timing
- resting
- fleeing
- event triggers

<a id="docs-tech-differential-format-testing"></a>
#### Differential Format Testing

For uncertain binary structures:

- create small controlled differences in original saves or game state
- diff the resulting data
- map offsets to meaning
- encode findings in parser tests


<a id="docs-tech-13-ui-design-constraints"></a>
### 13. UI Design Constraints

The technical design assumes a modern mouse-first desktop UI with keyboard support.

<a id="docs-tech-display-baseline"></a>
#### Display baseline

The game has one **1920 × 1080 (Full HD, 16:9)** logical canvas and requests
that default client size on launch. The window remains resizable and can be
smaller than the canvas. Godot fits the canvas to the window uniformly and
centers it. Other aspect ratios leave letterbox or pillarbox space. Use
`--fullscreen` to fit the display without changing its mode.

The tactical map reserves 1490/1920 of the reference width and up to
765/1080 of its height. Its zoom changes the logical tile size independently
of the window size and screen density. More physical pixels make the same
area larger. Turn commands and enlarged text can take vertical space, and
the view scrolls when the map exceeds the battlefield.

Players choose **Text size** at first launch or in **Options → Interface**.
The setting ranges from 100% through 200% in steps of 25, takes effect at
once, and is stored under `interface/text_size` in application settings.
The display theme measures text at the selected size. Menus, action rows and
long forms wrap or scroll to fit it.

Text sizes are measured in logical pixels and scale with the entire canvas.
The same distance-field font is used at every window size. The 100% to 200%
text setting applies before window scale, so it can improve readability
without changing the pointer mapping. At larger text sizes a layout may wrap,
stack, or scroll to fit the larger text.

The two startup screens share one static texture,
`art/OpenGoldBoxSplashBackground.png`. It is loaded once; advancing the sequence
changes only a transparent lettering texture containing the title and supporting text. The background's
pixels, placement, and sampling remain identical across both screens.
The lettering textures reproduce the reference's textured metallic gold faces,
beveled rims, shadows, and slender ivory serif supporting text. Godot displays
them with aspect-preserving `TextureRect` fitting over the shared backdrop;
no installed font is required. Both overlays have genuine alpha transparency.

The generator returned a 1672 x 941 background despite the requested Full HD
canvas. It remains unmodified. Godot applies a uniform aspect-preserving fit;
at 1920 x 1080 this leaves about one pixel of total horizontal margin. Other
aspect ratios use black letterboxing. The generated lettering layers also remain at their original 1672 x 941 size. The two 1920 x 1080 PNG screen previews in `art/` are captured from
Godot's final rendering; the runtime uses the shared backdrop and transparent lettering layers.

Startup shows the engine's lettering (OpenGoldBox's title) for 2 seconds after
the language, then the main menu; picking *Pool of Radiance* shows its
lettering (its title) for 5 seconds before its menu. The background appears
immediately. Each lettering layer fades linearly from transparent to opaque
over 0.6 seconds, using C++ `_process` delta time. Any key or click passes a
title; key releases and held-key repeats do not, and Escape goes back.
Only the lettering opacity animates; the shared background remains unchanged
([GAMES](CAMPAIGN-GUIDE.md#docs-games), phase 2, step 7).
The build copies the local shared backdrop from `art/` into the game package.
See `dev_tools/replacement_art_creator/README.md` for artwork sources and prompts.
The rendered startup check compares both backgrounds byte for byte with the
text hidden, in addition to verifying the selected overlay, its alpha transparency, and navigation behavior.

<a id="docs-tech-localization"></a>
#### Localization

The game uses Godot TranslationServer with English, Spanish and French gettext catalogs.
Native presentation translates complete messages with named arguments; the
C++20 rules modules emit engine-independent message templates and literal values.
Stable identifiers, saved names and campaign state do not depend on language.
Scene-authored text is translated once before native refresh methods take over.

`--reset-lang` opens a centered modal before the titles, with English,
Español and Français rows, mouse/arrow-key selection and Enter or the translated Continue button
to confirm. Highlighting a row previews the dialog text in that language while
language names retain their native spelling. Only confirmation changes the
active language and saves it in `settings.cfg` in the user data folder. Later launches
use the saved value or environment override; a missing value prompts again.
Initial setup follows the system language, with English fallback.
Closing the selector follows the global graceful exit path.
Spanish and French splash lettering use `.es.png` and `.fr.png` variants over
the shared background. Spanish uses the title Estanque de Resplandor; French
retains Pool of Radiance. Original campaign dialogue supports separate
context-keyed overrides and retains source text when untranslated.
See [Translation and language support](PROJECT-REFERENCE.md#docs-localization) for catalog maintenance, artwork and coverage.

`application_settings` resolves the original-game path for all game views and
save identity checks. `settings.cfg` in the user data folder, beside the saves, stores the
path and language; missing/invalid values prompt before splashes, language first.
The development editor uses an ignored project-local config. `--reset-game-path`
and `--reset-lang` force selection without deleting prior values
([all command-line options](CAMPAIGN-GUIDE.md#docs-configuration-command-line-options)). `OPENGOLD_LANG`
overrides the language; explicit selections and reset flags take precedence for
the current run. A game's folder, when none is saved, is found by its files
(below). MD5 checks against a bundled
PC 1.3 manifest produce a Quit/Continue warning on mismatches. Missing files
must be corrected. See [First-run setup and configuration](CAMPAIGN-GUIDE.md#docs-configuration) for full semantics.

<a id="docs-tech-finding-the-games-folders"></a>
#### Finding the games' folders

A game is known by its files, never by its folder's name or place:
`opengold::identify_game` (`src/OpenGold.Core/src/game_census.cpp`) tells each
game by a file only it has. `opengold::find_game_folder`
(`src/OpenGold.Core/include/opengold/game_finder.h`) looks for a game's folder in
this order; the game, the tools and the tests all use it (user's decision,
2026-11-19):

1. The folder the player chose in the game, saved in `settings.cfg` (`[game]
   path` for Pool of Radiance, `[games] <NAME>` for the others, NAME as
   `game_folder` gives it), while `identify_game` still says it holds that
   game. A saved folder that has gone, or now holds other files, is passed
   over as if none were saved (user's decision, 2026-11-20).
2. The folders `OPENGOLD_GAME_DIR` and `OPENGOLD_GOLDBOX_DIR` name, in that
   order: each folder itself, then its children and grandchildren, whichever
   holds the game's files.
3. An upward search from the game's own folder: its parent, then the parent's
   parent and so on, up to and including the home folder (`HOME`;
   `USERPROFILE` on Windows). At each it looks at the children and
   grandchildren, so `~/POOLRAD` and `~/GoldBox/CURSE` are both found. A nearer
   folder wins; among folders as near, the first in sorted path order. When the
   game's own folder is not under home (`/Applications`), only home is
   searched.

The game's own folder is the source checkout (the nearest folder holding
`.git`) in a developer's or a check's run, else the folder holding the program
(on macOS, the folder holding `OpenGoldBox.app`). The search never lists a
hidden folder or home's `Desktop`, `Documents`, `Downloads`, `Library`,
`Music`, `Pictures` or `Movies` (iCloud's folders are under `Library`; the
Music, Photos and TV libraries under the last three): macOS asks the player
before a program reads them. It passes over folders it cannot read and links back up the tree.
It only lists folders, three levels at each place (so
`~/GoldBox/game_files/<GAME>` is found; user's decision, 2026-11-29), and the game looks once per
run.

`opengold::locate_game_folder` also says where the folder came from, chosen
or found, and startup acts on that the same way for every game (user's
decision, 2026-11-20): a chosen folder is played from; a found one is shown in
a question naming the game and the folder, **Use this folder** saving it, so
the player is asked once, and **Choose another folder** opening the folder
dialog, empty, whose choice is saved; with neither, the folder dialog opens.
Escape or the window's X goes back, as in the folder dialog. Until the player
confirms it, a found folder is not saved, though the game's screens and its
checks play from it. Loading another game's save in play asks the same
questions, from the same windows (`GameFolderQuestions`,
`src/OpenGoldBox/game_folder_questions.h`, which startup and the game scene
both hold), before that game plays from a folder the player has not chosen;
going back returns to the load screen. Bringing characters in from an
earlier game's save (`EarlierGameDialog`) asks them too, once a save is
chosen and before it is read, for the earlier game's folder and then the
campaign's own, whose item lists the characters' items are matched against;
going back returns to the import with no characters listed. `--reset-game-path` opens Pool of Radiance's folder
dialog straight away, filled in with the folder it has.

Native checks get a game's folder from `tests/installed_games.h`. A Godot
check's CMake script includes `tests/find_games.cmake` before it gives its game
a home folder of its own: it runs `opengold_census --find`, passes Pool of
Radiance's folder on as `OPENGOLD_GAME_DIR` and writes the other games' into
the check's `settings.cfg`. GDScript checks ask the game,
`StartupView.game_folder("CURSE")`. `opengold_census --find` prints what the game
would find, one `NAME<TAB>FOLDER` line per game; `tools/playtest.py` and
`tools/ui_snapshots.py` ask it. The demos and the dev tools whose Godot
extensions do not hold the game (the Combat Sprite Catalog, Tile Art Viewer,
Replacement Art Creator, Shop Manager, Creature Stats Editor) look the same
way from their project's checkout, `presentation::tool_game_folder` in C++ and
`GameFinder.game_folder("POOLRAD")` in GDScript
(`src/OpenGoldBox/tool_game_finder.h`); the Party and Combat testers, which run
the game's code, ask `settings::Settings::game_path`. Their launchers' optional folder
argument is passed on as `OPENGOLD_GAME_DIR`.

<a id="docs-tech-screen-structure"></a>
#### Screen structure

Primary Godot-driven screens include:

- exploration
- combat
- character sheet
- inventory
- spellbook
- journal
- onboarding/import

The UI should support both a faithful and enhanced presentation model:

- `Classic`: original mechanics and conservative visual treatment
- `Enhanced`: optional quality-of-life overlays such as movement range, spell radius, combat detail, and quick-save affordances


<a id="docs-tech-14-platform-targets"></a>
### 14. Platform Targets

The repository builds desktop packages for Windows, macOS and Linux. The
[build workflow](../.github/workflows/build.yml) covers all three platforms;
[platform build instructions](#docs-build) describe their toolchains and outputs.

Web export is not part of the primary design. That aligns with the game’s desktop-oriented workflow and keeps the initial platform scope focused.

<a id="docs-tech-141-windows-and-macos-are-both-first-class-for-development"></a>
#### 14.1 Windows and macOS are both first-class for development

**The project must configure, build and test on both Windows and macOS.** This
is a requirement on the repository, not a preference: work that only builds on
the machine it was written on cannot be verified by anyone else, and a check
that cannot run is not a passed check.

Concretely:

- **Do not hard-code a developer's paths, build directory or host tools.** A
  build directory name that encodes a platform (`build/mac-check`) belongs in a
  personal note, not in a document that tells the next contributor how to
  verify. Refer to the CMake presets instead; add a preset when a platform
  genuinely needs different cache variables.
- **Do not put host-specific commands in shared instructions.** `afplay`,
  `/usr/bin/…` and `/Users/<name>/…` are macOS-only and break the Windows
  workflow silently — the command simply fails and the step gets skipped.
- **Assume nothing about auxiliary tooling, and state the install step.** On
  Windows the `python` on `PATH` may be a Microsoft Store stub that cannot run or
  install anything, so `tools/localization.py --check` silently has no host;
  `winget install --id Python.Python.3.12 -e` provides a real one, and
  `winget install LLVM.LLVM` provides the pinned clang-format and clang-tidy (see
  [C++ coding style](PROJECT-REFERENCE.md#docs-coding_style)). A procedure that depends on a tool must
  name how to get it, and a check that cannot run is recorded as unverified,
  never as passed.
- **A check that does not register is not a check that passed.** The game's
  Godot runtime tests are only added when `OPENGOLD_BUILD_GAME` is on; the
  demos' need `OPENGOLD_BUILD_GODOT` *and* `find_program` locating Godot. These
  failures are silent: `ctest` reports a clean
  run over the tests that exist. Confirm with `ctest -N` before claiming Godot
  coverage. Search paths must cover every supported platform — listing only
  macOS bundles is what hid these checks on Windows.
- **Keep the entry points symmetrical.** `build.cmd` is the Windows path
  (vcvars, configure, build, `ctest`, with `errorlevel` checked between steps).
  On macOS and Linux, `./build.sh default --test` is the native-suite equivalent.
  Bare `./build.sh` builds the platform's game package and runs no tests;
  `./build.sh --test-all` includes the configured game and Godot checks.
- **Say which platform a check belongs to.** The Godot runtime tests and the
  rendered localization layout reviews require a Godot install; the native
  CTest suite does not. A coverage claim should record where it ran, so a
  missing toolchain shows up as a gap instead of an assumed pass.

<a id="docs-tech-142-portability-rules-for-code"></a>
#### 14.2 Portability rules for code

- Prefer the C++20 standard library over platform APIs; use
  `std::filesystem::path` rather than string concatenation with separators.
- Never assume a path separator, a case-sensitive filesystem, or a line ending.
  Original DOS game data is upper-case and case-insensitive; the repository is
  developed on both a case-insensitive (Windows, default macOS) and a
  case-sensitive filesystem, so file lookups must not depend on the difference.
- Keep MSVC and Clang both warning-clean. They disagree on enough of C++20 that
  code compiled against only one regularly fails on the other; designated
  initialisers, aggregate initialisation and `constexpr` evaluation limits are
  the usual culprits.
- Text written for later parsing is UTF-8 without a BOM and with `\n`, on every
  platform. On Windows, PowerShell's `Set-Content` and `Out-File` do not default
  to that; pass the encoding explicitly.
- CI should build both platforms. Until it does, a change that touches the build
  system, file IO or tooling is unverified on the platform it was not written on,
  and should say so.


<a id="docs-tech-15-dependency-policy"></a>
### 15. Dependency Policy

Dependency selection should follow the licensing posture described in the source chat:

- preferred: `MIT`, `BSD-2`, `BSD-3`, `Apache-2.0`, `MPL-2.0`
- review carefully: `LGPL`
- avoid incorporation by default: `GPL`, `AGPL`

Reference implementations may still be studied, but source incorporation must respect license boundaries.

Examples from the source chat:

- `Gold Box Explorer` is a good implementation reference because it is MIT licensed and focused on data extraction
- `Dungeon Craft` is useful as a behavioral reference, but its GPL license makes direct code reuse undesirable under the current project direction


<a id="docs-tech-static-srd-library-boundary"></a>
### Static SRD library boundary

`opengold_rules_srd5` is a C++20 static library. Its only project-library dependency
is `opengold_rules`, the engine-independent interface/value types. It does not
link Core, original game formats, or Godot. `opengold_core` links the interface,
not the SRD implementation. The application selects/loads SRD at composition time
and injects a `RulesModule`; presentation calls Core or the rules interfaces.

SRD rest rules live in `OpenGold.Rules.Srd5/src/module.cpp` behind the
`RulesModule` rest policies and recovery calls. Core applies the returned
benefits transactionally. Core retains member IDs, tickets, campaign clocks and
save serialization. Save fields and existing SRD behavior remain unchanged. Character
preset ability priorities are queried from `CharacterRules`, not inferred from
class names in Core.

`alternate_rules_boundary` in `campaign_rest_tests.cpp` supplies intentionally
non-SRD rest policies and completion benefits. It
checks that Core follows the injected implementation. Existing SRD activity and
save fixtures verify that this separation preserves game behavior. Original game
content IDs, art mappings and authored demo parties remain campaign content;
they are not rules calculations.


Wizard Scholar uses generic advancement training groups with acquired-level
metadata. Core stores those choices in advancement history and replays isolated
candidates, preserving live vitals. The static SRD module owns eligibility, level-two source validation and
Expertise arithmetic; PC33 validates combat provenance. Godot presents the
approved dropdown/checkbox controls without SRD decisions. See [Scholar](FEATS-GUIDE.md#scholar).

Rules 0.6.53 adds [Fighting Style routes](FEATS-GUIDE.md#fighting-style-routes). The static
SRD library owns class entitlements, Fighter replacement, feat nonrepeatability
and damage eligibility. Core stores the optional class choice separately in
the campaign save and replays ordinary advancement; it contains no style
rules. Main/demo controls present rules-provided options. PC36 validates its
provenance.


<a id="docs-tech-diagnostic-log"></a>
### Diagnostic log

The game keeps a record of its key decisions, every die rolled and the errors it
meets, for working out afterwards why something happened. Each session writes
`logs/opengold-<date>.log` in the user data folder, beside the engine's logs, and the
newest five are kept (`game_log.cpp`). `OPENGOLD_LOG=<file>` names another file
instead, and turns the log on for the tests and tools, where it is off otherwise and
costs nothing. Add to it through `log_diagnostic` (`opengold/diagnostic_log.h`)
rather than adding prints to debug and taking them out again.

Every die goes through `roll_die` (`opengold/dice.h`), which tells the log of each one
as a `debug dice` line. A `RollPurpose` names what the dice rolled while it lives are
for: a fight's command names its actor, verb and target, and the town's rolls say
what they are, such as a member's search for a secret door. The original scripts'
random numbers are logged as `script random`. Every line of a fight's log follows
its dice as an `info fight` line, with the dice behind each damage total:

    2026-11-03T20:09:12.401Z opengold[41301] debug dice: d6 2 for TROLL 2: melee at Cora
    2026-11-03T20:09:12.402Z opengold[41301] info fight: TROLL 2 -> Cora: d20 19 + 7 vs AC 18 hits for 9 damage (2d6: 2 + 3, + 4 = 9).

Errors go in at `err`: the engine's and GDScript's errors and warnings (an engine
`Logger`, `game_log.h`), which include a handler a screen could not finish and an
uncaught exception; a save that could not be written or loaded; and an event stopped
or rolled back. A message of several lines is folded onto one, with " / ".

So that a report can be reproduced, the log also holds:

- **The session**, at its head (`notice session`): the game's version and the commit
  it was built from, with "with local changes" when the tree had any, the engine,
  the system, the game files' folder, the language and every gameplay setting. A
  setting changed later is a `notice settings` line, and each save written or
  loaded a `notice save` line with its file.
- **The player's actions**: each button pressed, list item chosen and answer typed
  (`info ui`, with the control's place in the scene and its text), and each step,
  turn, choice, answer, purchase, camp and spell outside fights (`info player`,
  with the party's area, square and facing before it).
- **Each fight**: the rules' version and everyone's square, Hit Points and AC as
  it begins, then every command the player or the computer gives (`info command`,
  such as "TROLL 2: move from 25,11 to 27,11"), each before its dice and lines.

A crash report holds the last 400 lines of both the engine's log and this one.

    2026-11-01T18:10:03.123Z opengold[4242] info event: script 26 begins in area 26 at 15,1

Each line has a UTC timestamp, the process and a syslog priority (`err`, `warning`,
`notice`, `info`, `debug`). Where the system has `syslog(3)` the lines also go there,
as facility `LOG_USER`, ident `opengold`. It also records events beginning and rolling
back with their reason, what each script asks of the host and the hit points in the
record it holds, script changes to a member's hit points, fights' seeds and
outcomes, and new dice after a load.

`OPENGOLD_FIGHT_SEED_OFFSET=N` moves every fight's seed in
`opengold_expedition_tests`, to measure how often the route holds on other dice.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/TECH.md).

<a id="docs-testing"></a>
## Native coverage and fuzz testing

### Native C++ coverage report

Use Clang or AppleClang with matching `llvm-profdata` and `llvm-cov` tools.
From the repository root, configure with the compiler for your platform:

```sh
# macOS
cmake --preset coverage -DCMAKE_CXX_COMPILER="$(xcrun --find clang++)"
# Linux
cmake --preset coverage
```

Then build and run the coverage target:

```sh
OPENGOLD_GOLDBOX_DIR="$HOME/GoldBox" cmake --build --preset coverage
```

The build preset runs the `coverage` target, which builds the instrumented
native tests and runs CTest with the `playthrough` label excluded. CTest
still adds any fixtures required by selected tests. Configure with
`-DOPENGOLD_COVERAGE_PLAYTHROUGHS=ON` to include all native playthroughs.
The target refreshes
`build/coverage/coverage-report/` on each run. Read `summary.txt` for per-file
line, function, region, and branch counts, or open `html/index.html` to see
execution counts and missed branches alongside the source. Check CTest's
output for failures and skips when interpreting the report.

The report covers the Core, Formats, and Rules archives, including compiled
functions that no test links. Godot integration, platform-specific code
excluded from this build, and development-tool code are outside its scope.
Execution counts measure which code ran. Use assertions in focused tests
to verify the behavior of each path you add.

<a id="docs-testing-running-the-suite-use-buildcmd"></a>
### Running the suite: use `build.cmd`

Run verification through the repository script, not hand-written `cmake` and
`ctest` calls:

```
build.cmd          # Windows: vcvars, configure, build, then ctest
build.cmd debug    # the same with the unoptimized Debug preset
```

On macOS and Linux, `build.sh` builds the game's preset (`macos-universal` or
`linux`; name another preset, such as `default`, to build that) and runs the
tests asked for:

```
./build.sh --test               # the suite without the Godot checks (opengold_godot_*)
./build.sh --test-all           # every test, the Godot checks included
./build.sh --test=NAME[,NAME…]  # only the named tests and their numbered parts; opengold_ and opengold_godot_ may be left out
./build.sh default --test       # the native core and its tests only, in build/
```

Bare `./build.sh` builds and exports the game and runs no tests.

Both scripts stop at a failed step, so a compile failure stops them before
any test runs. The default preset is optimized (RelWithDebInfo), and tests run
in parallel: the suite takes under a minute. The Debug preset takes 15 to 20
minutes, almost all of it `opengold_status_effect_tests` under MSVC's checked
iterators; run it occasionally, not for every change. No test relies on
`assert()`, so the optimized build loses no checks.

While iterating, build and run only the affected targets (below), then run the
whole suite once before pushing.

**Why this is mandatory rather than a convenience.** `ctest` executes whatever
binary is already on disk. If a target fails to compile, the previous binary is
still there and `ctest` reports it as passing. On 2026-09-26 a hand-rolled
`cmake --build` / `ctest` pair reported "100% tests passed, 50/50" while one test
target had failed to compile. Any "all N checks pass" claim produced without
checking the build result first may be a stale-binary pass.

If you must run the steps separately — to build one target during development —
inspect the build output for `error` and `FAILED` before believing `ctest`:

```
cmake --build build --target <one_target> -j6
ctest --test-dir build --output-on-failure -R '^<one_target>$'
```

`build` holds the native targets only. For a game target, such as
`opengold_godot_*`, use the game's build directory instead:
`build/macos-universal`, `build/linux` or `build/game`.


<a id="docs-testing-the-full-suite-including-godot-and-localization"></a>
### The full suite, including Godot and localization

`build.cmd` and `./build.sh default --test` use the `default` preset, which leaves
`OPENGOLD_BUILD_GODOT` **off**. That is the fast native gate, not the whole
suite. Running only that and reporting "all checks passed" hides every Godot
runtime check — the failure mode is silence, not an error.

Before a push to main, run the game's suite with `tools/prepush_tests.py`. The
playthrough tests carry the CTest label `playthrough`: the campaign routes, the
walks of every map and the earned endings, about 40 native tests that take most
of a full run's time. They depend only on the campaign and rules code and the
game data, so the script leaves them out (`ctest --label-exclude playthrough`)
when a change touches none of that, and runs every test otherwise. `--full`
runs everything; `CLAUDE.md`, section 5, lists the paths that count. It runs
one test per processor at a time; `--jobs N` sets another count.

The script only runs `ctest`; it never builds, so build first (`./build.sh`
or `build-opengoldbox.cmd`), or it tests stale binaries. It runs the tests in
`build/<preset>`, and `--preset` defaults to `macos-universal`: on Linux pass
`--preset linux`, and on Windows `--preset game` (the `build/game` folder
`build-opengoldbox.cmd` makes). `--base` names the branch the change is
compared with (default `origin/main`); arguments after `--` go to `ctest`.

For the demos' Godot checks, configure a second build directory with them enabled:

```
cmake -S . -B build-godot -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo ^
      -DOPENGOLD_BUILD_TESTS=ON -DOPENGOLD_BUILD_GODOT=ON
cmake --build build-godot -j6
ctest --test-dir build-godot -R "^opengold_(demo_prepare|godot_)"
```

The game's Godot checks run in the game's build: `build/game` on Windows,
which `build-opengoldbox.cmd` configures with `OPENGOLD_BUILD_GAME=ON`, and
`build/macos-universal` or `build/linux`, whose presets `./build.sh` uses; see [Building OpenGoldBox and the demos](PROJECT-REFERENCE.md#docs-build).

For the demos, Godot is located by `find_program`, which searches `PATH` and the usual install
locations on each platform. If it is not found, CMake prints a status line and
the checks are simply **not registered** — confirm they exist with
`ctest -N` rather than assuming a clean run covered them. Set
`OPENGOLD_DEMO_GODOT` to override. The demo checks share a project and
user-data path, so each holds a CTest `RESOURCE_LOCK`; `ctest -j` runs them one
at a time while native tests run alongside. The game's Godot checks run side by
side: each gets its own user data and `settings.cfg` (`OPENGOLD_SETTINGS_FILE`,
see [First-run setup and configuration](CAMPAIGN-GUIDE.md#docs-configuration-environment-overrides)), and they share
only the imported project, which `opengold_godot_prepare` makes before any of
them starts. No check changes files in the project folder: the Slums
encounter check keeps its stand-in troll art in its own user data. One that
had to would run with `RUN_SERIAL`, alone.
Checks drawn in a real window (`GRAPHICAL=ON`, and the package smoke check's
windowed run) draw in an invisible display of their own
([virtual_display.cmake](../tests/virtual_display.cmake)), so they pass with
the screen asleep or no monitor attached, and no test window appears on the
desktop. On Linux that display comes from `cage`, a small Wayland compositor
drawing with the graphics card, and each check gets its own, so they run side by
side. Where there is no `cage`, as in the AlmaLinux 8 release container, they
use `xvfb-run`, which draws in software and can give two checks started together
the same display, so there they share `RESOURCE_LOCK godot_window` and run one
at a time. With neither, they draw on the desktop, which must then stay awake:
run the suite under `kde-inhibit --power --screenSaver` on KDE. A new windowed
check is listed with the others in `src/OpenGoldBox/CMakeLists.txt` for that
lock.

On macOS the checks run a copy of the installed Godot that stays out of the
player's way, made at configure time in the build folder's `godot-out-of-dock`
([godot_out_of_dock.cmake](../cmake/godot_out_of_dock.cmake)). It starts with
`tools/godot_out_of_dock/no_dock.c` loaded: Godot never shows in the Dock,
never takes focus, and its windows go behind the player's with the app hidden,
as if minimized but with no thumbnail in the Dock. A hidden Godot still draws
every frame, so the checks that read the screen see real images. Exports,
packaging and the developer tools' own windows use the installed Godot.

<a id="docs-testing-known-pre-existing-godot-failures"></a>
#### Historical Godot failures (resolved)

As of 2026-09-26, on Windows, two game-side Godot checks fail at the commit that
first ran them here, and at the earlier baseline `b6def55`. They are recorded so
a future change is not blamed for them:

| Check | Assertion |
| --- | --- |
| `opengold_godot_adrenaline` | Saving pending choice does not refund or reroll |
| `opengold_godot_rogue_attack` | UI use matches native continuation exactly |

Both compare a UI-driven save against a native one, so both are candidates for a
platform difference in how the checkpoint is written or read rather than a rules
defect at that revision. Both subsequently passed in the recorded 2026-10-25
Windows run of 239 CTest checks with original game data. They are historical
results, not current failing-test exemptions.

Localization is a separate gate and needs Python:

```
python tools/localization.py --check
```

It scrapes string literals out of the C++ sources, so it catches two things the
compiler cannot: a message template built by concatenation (the extractor sees
the fragments, not the message) and missing Spanish or French translations. On Windows the
`python` on `PATH` may be a Microsoft Store stub that cannot run or install
anything; `winget install --id Python.Python.3.12 -e` provides a real one.
clang-format and clang-tidy, the pinned C++ formatter and brace check (see
[C++ coding style](PROJECT-REFERENCE.md#docs-coding_style)), come from `winget install LLVM.LLVM` or a
release at [github.com/llvm/llvm-project/releases](https://github.com/llvm/llvm-project/releases).


<a id="docs-testing-normal-tests"></a>
### Normal tests

Use the existing CMake/CTest workflow:

```bash
cmake -S . -B build/native -DOPENGOLD_BUILD_TESTS=ON
cmake --build build/native -j 6
ctest --test-dir build/native --output-on-failure
```

`opengold_fuzz_smoke_tests` is registered with a 60-second timeout and the
`fuzz` and `native` labels. Assertions remain active in release builds.
Installed-data tests find each game's folder by its files, as the game does
([Technical architecture](PROJECT-REFERENCE.md#docs-tech-finding-the-games-folders)): in `OPENGOLD_GAME_DIR` and
`OPENGOLD_GOLDBOX_DIR` when set, else upward from the checkout to the home
folder. A test whose game is not found skips. To run without the original
files, unset both and give ctest an empty home:
`env -u OPENGOLD_GAME_DIR -u OPENGOLD_GOLDBOX_DIR HOME="$(mktemp -d)" ctest ...`. Game builds
also include the [Godot integration checks](PROJECT-REFERENCE.md#docs-testing-the-full-suite-including-godot-and-localization).

#### Fight records

Story route tests can search many combat attempts for the best outcome, which
can take most of an hour, so a route's winning tries are committed in
`tests/fight-records/` and CTest replays them and nothing else. The committed
files contain, for each fight, its first dice seed, the winning attempt, its
score, and a fingerprint of how the fight played out (the outcome, the round,
and where each combatant stands with what hit points and status).

A change to how fights play can leave a committed record stale. The route then
stops at the first fight that does not replay as recorded and its test fails,
naming the fight: it does not search. Renew the record in the same change:

```sh
OPENGOLD_FIGHT_RECORD_RENEW=1 ctest --test-dir build/macos-universal -R '^opengold_dark_queen_earned_ending$'
cp build/macos-universal/fight-records/opengold_dark_queen_earned_ending.fights tests/fight-records/
```

A renewing run searches each fight the records do not settle and writes the
result atomically into the build's `fight-records/` directory, never into the
checkout. It starts with the committed winners when the build has no record or
its record predates the committed one, and tries the other file's winner
before it searches, so a run that was stopped goes on where it left off.
Review the build's record before copying it over the committed one, then run
the test again without the variable: it passes only from the committed file.

In a renewing run, a replay whose score or fingerprint changes triggers a
search for that fight, because two attempts can score the same and leave the
party differently. A record made before fingerprints is replayed, kept where
its score still holds, and written with its fingerprint. A rules change can
leave both intact even when another attempt would now do better. To search a
whole route from scratch, run its test executable with `OPENGOLD_FIGHT_RECORD`
pointing to a fresh writable path and leave `OPENGOLD_FIGHT_RECORD_SEED`
unset; a route with no committed record searches the same way. Diagnostic
overrides such as `OPENGOLD_FIGHT_TRIES`, `OPENGOLD_FIGHT_TACTIC` and
`OPENGOLD_FIGHT_KEEP` bypass record reads and writes. `opengold_fight_record`
runs a short route through a fresh search, a replay, a record with a stale
score, a stale committed record (which stops the route, and is searched again
when renewing), a record whose fingerprint no longer matches, one made before
fingerprints (replayed, or searched again where its score is stale), and
forced attempts that must leave the record as it was.


<a id="docs-testing-sanitizer-fuzzing"></a>
### Sanitizer fuzzing

Fuzzing is appropriate at byte-oriented decoder and serialized-state boundaries.
It complements the existing exhaustive small-grid tests and rules examples.

`OPENGOLD_BUILD_FUZZERS` defaults to `OFF`. Enabling it requires Clang with
libFuzzer, AddressSanitizer, and UndefinedBehaviorSanitizer. Use a separate
native build directory; CMake rejects combining this option with Godot or game
builds. Both the harnesses and their native libraries receive instrumentation.
Undefined behavior is fatal so it produces a reproducible failure artifact.

Set `CLANG_CXX` to the path of a `clang++` that has libFuzzer. Apple's Clang
does not; on macOS install LLVM (for example `brew install llvm`) and use its
`clang++`.

```bash
cmake -S . -B build/fuzz \
  -DCMAKE_CXX_COMPILER="$CLANG_CXX" \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DOPENGOLD_BUILD_FUZZERS=ON -DOPENGOLD_BUILD_TESTS=ON \
  -DOPENGOLD_BUILD_GAME=OFF -DOPENGOLD_BUILD_GODOT=OFF
cmake --build build/fuzz -j 6
env -u OPENGOLD_GAME_DIR ctest --test-dir build/fuzz --output-on-failure
build/fuzz/opengold_fuzz_smoke_tests --write-corpus build/fuzz/corpus
mkdir -p build/fuzz/artifacts/formats build/fuzz/artifacts/checkpoint

build/fuzz/opengold_formats_fuzzer build/fuzz/corpus/formats \
  -max_total_time=45 -timeout=5 -rss_limit_mb=2048 -max_len=4096 \
  -seed=20260918 -artifact_prefix=build/fuzz/artifacts/formats/
build/fuzz/opengold_checkpoint_fuzzer build/fuzz/corpus/checkpoint \
  -max_total_time=45 -timeout=5 -rss_limit_mb=2048 -max_len=65537 \
  -seed=20260920 -artifact_prefix=build/fuzz/artifacts/checkpoint/
```

| Target | Invariants beyond crash detection |
| --- | --- |
| Formats | DAX failure is atomic; record IDs are unique; decoded dimensions match owned buffers; EGA alpha is binary; indexed art stays within its palette; sound expansion and sequencing remain bounded; copied ECL machines execute deterministically within 64 instructions. |
| Checkpoint | Accepted saves round-trip exactly; rejected commands preserve state and RNG; offered commands succeed; two restored sessions continue identically through three commands and can be saved/restored again. |

The first formats byte selects DAX/images, picture/character components, ECL,
sound executable unpacking, or sound sequencing. Checkpoint inputs are the
unchanged textual checkpoint format, bound to the synthetic rules module in
`tests/fuzz/fuzz_cases.cpp`. Decoder runtime errors are expected rejections;
invariant failures and exceptions after an accepted restore escape the harness.

Seeds are generated from authored C++ fixtures. Keep discovered corpora and
artifacts under ignored `build/`; do not include original game assets. Fuzzing
extends the on-disk corpus, so a fixed seed alone does not reproduce an entire
campaign across different corpora, compilers, or time limits. Replay the failure
file instead:

```bash
build/native/opengold_fuzz_smoke_tests --replay-checkpoint path/to/crash-file
build/native/opengold_fuzz_smoke_tests --replay-formats path/to/crash-file
```

Minimize a failure, identify its violated contract, and add an ordinary focused
regression test before fixing it. The same harness runs under CTest and
libFuzzer, so replay does not require sanitizer tooling.

<a id="docs-testing-verification-performed-initial-coverage-review"></a>
#### Verification performed (initial coverage review)

- All 16 native tests passed without original assets, including under ASan/UBSan.
- All 25 tests in the macOS game build passed, including Godot integration and
  installed-data checks with the local original files.
- Formats: 1,433,172 inputs in a bounded campaign; no failure found.
- Checkpoint: after fixing and replaying the discovered failures, a fresh
  campaign completed 547,370 inputs without another failure.

These short campaigns establish useful regression coverage, not an exhaustive
proof over all possible inputs. The harness bounds input sizes, VM steps, sound
ticks, and continuation length deliberately. Broader campaign-state and content
parser fuzz targets remain future opportunities.

<a id="docs-testing-saving-throws-and-conditions-verification"></a>
#### Saving throws and conditions verification

- All 27 tests in the macOS build passed with the local original files.
- Status effects, combat rules, party state, campaign saves and mutation smoke
  tests passed under ASan/UBSan (five suites).
- A bounded checkpoint campaign completed 329,718 inputs without a failure, using
  fresh seeds that include active and overlapping blindness applications.
- The native effect suite checks maximum-size effect collections, precise rest
  eligibility, campaign encounter source identities and time-update equivalence.
- The graphical condition check exercises the actual spell button, target click,
  roster/log updates and save/load controls at the supported window sizes.

See [status effects](RECOVERY-GUIDE.md#status-effects) for the implementation and review command.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/TESTING.md).

<a id="docs-ui-audit"></a>
### UI audit

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/UI-AUDIT.md).

<a id="docs-ui_godot_themes"></a>
## OpenGoldBox UI themes

The game project uses Godot's built-in Theme resource at `src/OpenGoldBox/godot/themes/opengold.tres`. `src/OpenGoldBox/godot/project.godot` assigns it as `gui/theme/custom`, so controls in every game scene inherit it. Theme edits are resource edits: they do not require recompiling the C++ GDExtension. Restart a running game after changing a `.tres` or `.tscn` file; in the Godot editor, saved resource edits can be previewed there.

Read [the UI style guide](UI-STYLE-GUIDE.md) before changing a screen or the
theme. Its [color list](UI-STYLE-GUIDE.md#81-colors) names every theme color
and its job, and its rule is: "Do not add a color, change one or give one a
new job without the project owner's approval."

<a id="docs-ui_godot_themes-what-goes-where"></a>
### What goes where

| Change | Edit |
| --- | --- |
| Control location, width, height, anchors, or visibility | The corresponding `src/OpenGoldBox/godot/scenes/*.tscn` scene. See [Layout](PROJECT-REFERENCE.md#docs-ui_godot_themes-layout) for how a converted screen places its controls. |
| Shared colors, font sizes, spacing, borders, padding, and control states | `src/OpenGoldBox/godot/themes/opengold.tres`. |
| A player preference such as combat zoom | Application settings, not the theme. |
| Character swatch colors | `OpenGoldPalette/colors/character_palette_0` through `_15` in the theme. The sprite art itself keeps the original game palette. |

The theme defines normal, hover, pressed, disabled, selected, and keyboard focus styles for standard buttons and lists. Preserve all of these states when changing a control family. Give custom variations the same clear state coverage so buttons remain visibly actionable and keyboard focus remains visible.

<a id="docs-ui_godot_themes-layout"></a>
### Layout

Screens are being converted from controls placed by pixel offsets to
controls placed by Godot containers (rows, columns, grids and margins), so the
scene tree says where everything goes. The exploration screen
(`rolf_tour.tscn`) is converted. These are laid out by containers too: the
ship combat screen (`ship_combat.tscn`), the character sheet
(`character_sheet.tscn`) and the exploration screen's member sheet
(`tour_member_sheet.tscn`), character creation's Character sheet step
(`creation_sheet.tscn`) and Attributes step (`creation_attributes.tscn`), the
portrait dialog (`portrait_dialog.tscn`) and the Options screen's rows. The
other screens, including the rest of character creation
(`character_creation.tscn`), still use offsets until their turn.

In a converted screen:

- **Order and nesting decide position.** A control's place in its row or
  column, and which box it sits in, put it on screen. Moving a control is
  moving its node.
- **Sizes come from minimum sizes, expand flags and stretch ratios.** A
  control's `custom_minimum_size` sets its least size, and
  `size_flags_horizontal`/`size_flags_vertical` set to expand share the space
  left over by their stretch ratios.
- **Gaps and margins come from theme variations**: `VBoxContainerGap8`,
  `HBoxContainerGap24`, `GridContainerGap6x4`, `MarginTourPage` and so on, each
  named by its spacing.
- **`scenes/rule_box.gd`** is a row or column with two size rules set as
  metadata on a child, for what plain boxes cannot express. `aspect` (width /
  height) gives a child a fixed shape, as large as fits: the exploration
  screen's 5:6 view and square map. `share`, with `min_length` and
  `max_length`, makes a child a percentage of the box within limits: the
  exploration screen's side column is 28% of the page, 336 to 430 pixels.
- **Code finds controls by scene-unique name** (`%Continue`), wherever they
  sit in the tree, so moving a control does not break the C++ or the tests.
  The game log names a pressed control the same way
  (`CampaignTown/%Continue`). A control that code or tests reach needs
  `unique_name_in_owner = true`.
- **What changes during play stays small and in Godot scripts.** The
  exploration screen's `tour_layout.gd` makes the dialogue box taller in a
  shop and stands the party's cards two to a row when they fit, sized so four
  rows fill the list.
  `tour_dialogue_box.gd` holds each kind of prompt's arrangement (a menu's list
  beside Continue, a shop's list above its buttons) as a table, and puts a
  shop's news beside its header when it fits.
- **Panels that open over a screen are their own scenes**, such as
  `tour_inventory_panel.tscn` and `tour_cast_panel.tscn`, placed over the
  window by anchors.

<a id="docs-ui_godot_themes-theme-variations"></a>
### Theme variations

Scenes set `theme_type_variation` on controls. For example, the level-up scene uses `LabelText24` for its title and `VBoxContainerGap10` for grouped rows. `DialogSurface` supplies the background through a themed `Panel`. The character creation and combat scenes use the same shared variations for matching text sizes and surfaces.

Choose an existing variation when a control should change with its peers. Add a new named variation when its meaning or treatment differs. A variation declares its `base_type` and only the theme items it changes; Godot falls back to the base control's theme items for the rest. Keep scene-level `theme_override_*` properties out of shared styling, because they take precedence over the project theme and prevent a central change from affecting that control.

The `OpenGoldPalette/colors/*` entries supply named colors for custom drawing and state-dependent text. `OpenGoldMetrics/constants/*` holds sizes used by swatches, combat party rows, and character-sheet text. Combat and map canvases request colors by name; changing a palette entry changes the next game launch without recompilation. `scenes/combat_battlefield.gd`, `scenes/tour_visuals.gd`, and `scenes/creation_canvas.gd` calculate their drawing geometry in Godot. `scenes/combat_party_rows.gd` places the party display using scene bounds and theme metrics; C++ supplies character data and art. `scenes/themed_rich_text.gd` resolves semantic score and HP colors, character-sheet font sizes and table header spacing from the theme (`sheet_header_pad_chars`), and applies semantic text emphasis with the theme bold font. `SelectedMemberRow`, `ScoreNormal`, and `ScoreUnmet` are state-dependent variations selected by Godot scripts.

The separate review project at `demos/godot` has its own `themes/opengold.tres`, including variations for review-only scenes. The playable game's theme is the copy under `src/OpenGoldBox/godot`; the character, combat and Rolf demo launchers open the game's own scenes, so they use the game theme. The review project's sprite, equipment, and sound controls get their rectangles from its scenes and attached Godot scripts. For example, `demos/godot/scenes/combat_sprite_canvas.gd` sizes art previews from theme metrics. Edit those resources to adjust the review UI without recompiling the extension.

Choice groups created when a character's options change use scenes in the game's `scenes/control_templates` directory. `spell_rows.tscn`, `spell_group.tscn`, `training_group.tscn`, and `training_replacement_rows.tscn` hold their container layout and label wrapping. Other rows built while the game runs come from the same directory, which sets their sizes: the ship combat screen's system rows, crew icons and answers (`ship_*.tscn`), the Buck Rogers creation pages' buttons and weapon names (`buck_rogers_*.tscn`), the Options' monster ability rows (`ability_row.tscn`) and the game picker's headings and buttons (`game_picker_*.tscn`). The party list's dragged portrait takes its tint from `OpenGoldPalette/colors/drag_preview`.

Character appearance swatches use the theme's 16 `character_palette_*` entries, initially matched to the EGA art palette. `scenes/creation_swatch.gd` also reads border, disabled, padding, and text contrast settings from the theme. `scenes/creation_score.gd` reads score colors from the theme. `scenes/startup_fade.gd` applies the theme tint and fade duration. Edit those resources to change the styling without recompiling.

<a id="docs-ui_godot_themes-editing-and-checking-a-change"></a>
### Editing and checking a change

1. Open `src/OpenGoldBox/godot/project.godot` in Godot and edit `themes/opengold.tres`, or edit the text resource directly. Change one theme item or variation at a time.
2. For position and size, edit the control's `.tscn` scene ([Layout](PROJECT-REFERENCE.md#docs-ui_godot_themes-layout)). Inspect its attached Godot layout script or animation if a scene value changes during play. Combat tiles, sprites, and the exploration map's cells calculate runtime positions in Godot scripts from scene bounds and theme metrics. Dialog root rectangles set window size through `dialog_window_size.gd`.
3. Save, restart the game or demo scene, and check normal, hover, pressed, disabled, selected, and keyboard focus states where relevant. Check long Spanish labels as well as English.
4. Run the project's relevant Godot UI checks from the repository root in the game's build directory (`build/macos-universal` on macOS, `build/linux` on Linux, `build/game` on Windows), for example `ctest --test-dir build/game --output-on-failure -R '^opengold_godot_(ui_audit|level_up_lab|screenshots|creation_character|combat_demo_scene|startup)$'`. Set `OPENGOLD_GAME_DIR=/path/to/POOLRAD` for checks that need the original assets. Use `ctest --test-dir <build directory> -N` to see the exact configured names. The full UI audit is described in `docs/PROJECT-REFERENCE.md` in the repository.

For review scenes, build `opengold_godot` in a demo-enabled CMake build, then launch the relevant `.tscn` under `demos/godot/scenes`. The review project's tests include `tests/combat_sprite_demo_tests.gd` and `tests/equipment_sprite_demo_tests.gd`; the sound board also exposes `--sound-check`. This review project has its own theme, so edit its copy for those screens.

The theme is part of the game project and is included with the game's Godot resources. If using an exported build, rebuild the export to package revised resource files; the native C++ library need not be recompiled for a theme-only change.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/UI_GODOT_THEMES.md).

<a id="docs-verification"></a>
### Verification records

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/VERIFICATION.md).

<a id="docs-asset-source-audit"></a>
### Asset identification: external source audit

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/asset-source-audit.md).

<a id="docs-audits-cadorna-textile-house"></a>
### Cadorna Textile House audit (2026-10-24)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/cadorna-textile-house.md).

<a id="docs-audits-central-wilderness"></a>
### Central Wilderness audit (2026-10-24)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/central-wilderness.md).

<a id="docs-audits-cluebook-check"></a>
### Cluebook check (2026-10-08)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/cluebook-check.md).

<a id="docs-audits-curse-cluebook"></a>
### Curse of the Azure Bonds: cluebook audit (2026-11-30)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/curse-cluebook.md).

<a id="docs-audits-eastern-wilderness"></a>
### Eastern wilderness audit (2026-10-25)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/eastern-wilderness.md).

<a id="docs-audits-gateway-cluebook"></a>
### Gateway to the Savage Frontier: cluebook audit (2026-12-02)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/gateway-cluebook.md).

<a id="docs-audits-issue13-first-adventure"></a>
### First adventure audit — issue #13

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/issue13-first-adventure.md).

<a id="docs-audits-kobold-caves"></a>
### Kobold caves audit (2026-10-25)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/kobold-caves.md).

<a id="docs-audits-kovel-mansion"></a>
### Kovel Mansion audit (2026-10-24)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/kovel-mansion.md).

<a id="docs-audits-kutos-well"></a>
### Kuto's Well audit (2026-10-08)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/kutos-well.md).

<a id="docs-audits-lizard-keep"></a>
### Lizard men's keep audit (2026-10-25)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/lizard-keep.md).

<a id="docs-audits-mendors-library"></a>
### Mendor's Library audit (2026-10-24)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/mendors-library.md).

<a id="docs-audits-monsters-without-shots"></a>
### Monsters without a shot: who lost it, and what it did to the fights

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/monsters-without-shots.md).

<a id="docs-audits-nomad-camp"></a>
### Nomad camp audit (2026-10-24)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/nomad-camp.md).

<a id="docs-audits-podol-plaza"></a>
### Podol Plaza audit (2026-10-22)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/podol-plaza.md).

<a id="docs-audits-pool-cluebook"></a>
### Pool of Radiance: cluebook audit (2026-11-30)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/pool-cluebook.md).

<a id="docs-audits-pyramid"></a>
### Pyramid audit (2026-10-24)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/pyramid.md).

<a id="docs-audits-secret-cluebook"></a>
### Secret of the Silver Blades: cluebook audit (2026-11-30)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/secret-cluebook.md).

<a id="docs-audits-slums-encounter-balance"></a>
### Slums encounter balance audit

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/slums-encounter-balance.md).

<a id="docs-audits-sokal-keep"></a>
### Sokal Keep audit (2026-10-24)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/sokal-keep.md).

<a id="docs-audits-srd-521-rules"></a>
### SRD 5.2.1 rules audit and completion plan

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/srd-5.2.1-rules.md).

<a id="docs-audits-stojanow-gate"></a>
### Stojanow Gate audit (2026-10-25)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/stojanow-gate.md).

<a id="docs-audits-temple-of-bane"></a>
### Temple of Bane audit (2026-10-24)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/temple-of-bane.md).

<a id="docs-audits-valhingen-graveyard"></a>
### Valhingen Graveyard audit (2026-10-25)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/valhingen-graveyard.md).

<a id="docs-audits-valjevo-castle"></a>
### Valjevo Castle audit (2026-10-25)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/valjevo-castle.md).

<a id="docs-audits-valjevo-old-town"></a>
### Valjevo old town audit (2026-10-25)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/valjevo-old-town.md).

<a id="docs-audits-western-sites"></a>
### Western wilderness sites audit (2026-10-25)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/western-sites.md).

<a id="docs-audits-western-wilderness"></a>
### Western wilderness audit (2026-10-25)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/western-wilderness.md).

<a id="docs-audits-whole-map"></a>
### The whole map with one party (2026-10-25)

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/audits/whole-map.md).

<a id="docs-combat-geometry"></a>
### Original dungeon combat geometry

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/combat-geometry.md).

<a id="docs-creature-catalog"></a>
### Pool of Radiance creature statistics

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/creature-catalog.md).

<a id="docs-games-champions"></a>
### Champions of Krynn

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/games/champions.md).

<a id="docs-games-countdown"></a>
### Buck Rogers: Countdown to Doomsday

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/games/countdown.md).

<a id="docs-games-curse"></a>
### Curse of the Azure Bonds: how its files differ

In Curse's script record, 73h gives the current class. C9h adds earlier
magic-user levels once the new class passes the level at the change
(`eclmenu.pas`, `SpecialReadZ1`).

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/games/curse.md).

<a id="docs-games-dark-queen"></a>
### The Dark Queen of Krynn

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/games/dark-queen.md).

<a id="docs-games-darkness"></a>
### Pools of Darkness: how its files differ

#### Measuring the finale (#351)

At 77e389ab6 and again at a683669be the recorded route won on event attempt 32.
The scroll reader fell on ten attempts, three ended in earlier fights
and 18 ended in defeat against Gothmenes. The limit is 80 reloads.
The earlier approach supplies Bless, Prayer, Mind Blank, Haste, Globe
of Invulnerability and Mirror Image. Once the servants attack, the
script chains the fights without a camp or a choice of order.

To repeat the experiment, set `OPENGOLD_ROUTE_SAVES` to a file prefix
and `OPENGOLD_ROUTE_SAVE_AT=finale` when running the Darkness route.
Set `OPENGOLD_ROUTE_RESUME` to the resulting save (beat 2613 here),
`OPENGOLD_ROUTE_SINGLE_ATTEMPT=1` to disable fight retries and
`OPENGOLD_FINALE_SEED` to the combat stream index (first die seed
7 + 10,000 times the index). Read the finale result in the log.

With streams 1 through 100 the normal party lost 90 times to the
servants and once in the second fight. Six more lost the reader and
three lost the final battle. None won outright. Moving the reader to
each other position (`OPENGOLD_READER_POSITION` 1 through 5) also gave
no wins per 100 streams. With the original order, both automatic
casting plans (`OPENGOLD_FIGHT_TACTIC` 0 and 1) lost all 100 opening
fights each. Reading the protection scroll before the servants
reduced opening losses to 82, but Xoham defeated ten parties and
Gothmenes defeated the other eight. The scroll protects only its
reader. Only the magic-user could retrieve the crystal with this party.

The player now prefers a victory over Xoham that leaves the archers
hasted. Slow cancels Haste, and the next battle bars spells. When
comparing wins, losing Haste counts like losing 50 hit points on an
archer, twice that on the scroll reader. All three penalties together
still weigh less than losing a member even with the party's full
780 hit points of damage. This changes the choice among retries.
Starting with no saved choices for the three finale fights, the full
route won on event attempt **1**, using zero-based tries 131, 95 and
246. All 601 chosen fights replay on the recorded route. With individual
fight retries disabled the result remained 0/100, with the same loss
counts as before. A separate check of streams 1–8 with normal individual
fight retries but no whole-event reload won on streams 2 and 3. Five
ended in defeat and one lost the scroll reader. This small sample is
a preliminary check on the tactic across dice streams.

On 2026-12-23 the corrected item and spell rules changed the fights on the
way, and paladin 1, who bears no crossbow, reached the finale with 30 magic
arrows instead of 50. With normal individual fight retries that party lost
all 61 streams played, and lost the first eight under the old rules too; the
earlier party still won one of eight under the new ones. The bearers of a
crossbow now each give paladin 1 their best stack of arrows before the finale
(`RouteBeat::arrows_to`). Of streams 0 through 37 the party then won stream
25, lost the scroll reader on six and was defeated on the rest.

**Area spell check.** In the 100-stream sample, Delayed Blast Fireball
on stream 3 had gains of 6.014 and 3.624 against a weighted party cost
of 0.621 each. The forecasts permitted light friendly damage under the
default limits. A separate AI bug appeared on streams 65 and 92.
Meteor Swarm resolved after the last able foe fell, with zero enemy
gain, party costs of 1.299 and 2.015 and a forecast chance of ending
the fight of 1.0. With no able enemies left, the forecast counted all
of them as down and passed the 0.75 exception for severe party harm.
The route uses unchanged rules and limits.

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/games/darkness.md).

<a id="docs-games-death-knights"></a>
### Death Knights of Krynn

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/games/death-knights.md).

<a id="docs-games-gateway"></a>
### Gateway to the Savage Frontier: how its files differ

The Card of Counting flag at 4C32h controls the locked-door messages
in Silverymoon (script 4) and Neverwinter (6). Yartar (1) has a direct
vault entry. All three set 4CFCh before COMBAT and share the saved
campaign's money and items.

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/games/gateway.md).

<a id="docs-games-later-sound"></a>
### The later games' music and digitized sounds

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/games/later-sound.md).

<a id="docs-games-matrix-cubed"></a>
### Buck Rogers: Matrix Cubed

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/games/matrix-cubed.md).

<a id="docs-games-secret"></a>
### Secret of the Silver Blades: how its files differ

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/games/secret.md).

<a id="docs-games-treasure"></a>
### Treasures of the Savage Frontier: how its files differ

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/games/treasure.md).

<a id="docs-games-ua"></a>
### Unlimited Adventures: its files

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/games/ua.md).

<a id="docs-graphics-format"></a>
### Pool of Radiance EGA encounter and combat images

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/graphics-format.md).

<a id="docs-monster-art-mapping"></a>
### Monster-to-art mapping investigation

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/monster-art-mapping.md).

<a id="docs-npc-art-identification"></a>
### NPC art identification

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/npc-art-identification.md).

<a id="docs-phlan-wall-art"></a>
### Phlan wall artwork

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/phlan-wall-art.md).

<a id="docs-script-source-audit"></a>
### PoR script execution source audit

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/script-source-audit.md).

<a id="docs-sound-format"></a>
### Pool of Radiance PC sound data

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/sound-format.md).

<a id="movies-fr_opengoldbox_opening"></a>
### OpenGoldBox Opening

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/movies/FR_OpenGoldBox_Opening.md).

<a id="movies-fr_party_has_died"></a>
### Failure Cinematic Prompt

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/movies/FR_party_has_died.md).

<a id="src-opengoldbox-readme"></a>
### OpenGoldBox game source

[Detailed source record at the consolidation baseline](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/src/OpenGoldBox/README.md).

<a id="tests-fixtures-readme"></a>
## Test fixtures

These files are independent reference data. They contain no original game
assets.

`weapons-srd-5.2.1.tsv` is a separate, source-verified table of all 38 weapons
from SRD 5.2.1 p.91. Tests compare every definition/property, including exact
quarter-pound/copper units, without reading expected values from implementation.

`armor-srd-5.2.1.tsv` is an independent transcription of the SRD 5.2.1 p. 92
table. Its thirteen rows cover twelve suits and Shield. Times are seconds;
Shield's zero times denote a Utilize action, not a free equipment change.

`spell-offer-baseline.txt` records the spell offers each class sees. The spell
table test writes it when it is missing and otherwise compares against it.

`creation_clicks.log` is a player's character-creation session, the `ui:`
lines of the game log: characters made one after another on one screen, a Goliath among
them. `opengold_godot_creation_replay` repeats the clicks on the real screen
and fails when one does not stick or shows an error (stuck Giant Ancestry,
Elven Lineage and Divine Order radios, before ff0d39bb).

<a id="tests-fixtures-readme-save-migration-fixtures"></a>
### Save migration fixtures

`v59-buck.ogs` and `v59-vault.ogs` are frozen output of the version 59 writer.
They contain a synthetic Countdown warrior with 4 HP, 4,567 credits, three
items of type 15, two alternate items of type 31, and a separate vault with
57 platinum. `opengold_save_tests` checks the migrated records and second-save
round trip without installed games.

`v60-champions.ogs` is frozen output of the version 60 writer, with a knight,
a fighter and seven pooled denominations. The Champions outpost regression
checks how the version 59 and 60 readers distribute those holdings and how
the current writer preserves them.

`buck-ground-checkpoint-32.inc` is a real format 32 original-rules combat
checkpoint (`OGORIGINALCOMBAT 32`), written at `bb05fae62` before ground
combat had terrain, with two synthetic Buck Rogers fighters. It is a C++
string literal that `tests/countdown_tests.cpp` includes. The test restores it
under the current writer and checks that it saves back byte for byte, with no
terrain and every move cost 1.

The committed save layouts `docs/save-schema/v56.txt` to `v64.txt` sit outside
this folder. `opengold_save_tests` (`schema_matches_its_version` in
`tests/save_tests.cpp`) generates the current version's layout and fails when
it differs from `v<save_version>.txt`; see
[save versions and migration](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration).

`mt19937-libstdcxx-5489-1000.txt` is the text `std::mt19937` writes from
libstdc++ (GCC 13) after seed 5489 and 1,000 draws: 624 words and the
position, the form the project's own script dice save in.
`opengold_mersenne_twister_tests` reads it and writes it again.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/tests/fixtures/README.md).

## Documentation audit

### 2026-12-18

Audited again on 2026-12-18 against `ef9922f62`, 189 commits after the previous
audit. It covers the 22 tracked Markdown files, the eight guides in `docs/`
(Easter eggs and the UI style guide are new), the `opengoldbox-ui` skill files,
and the launcher scripts and package notices that point into the guides. Every
relative link and anchor resolved before and after.

| Documentation | Corrections |
| --- | --- |
| Root README | SRD 5.2.1 offered for every game but *Unlimited Adventures*, *Buck Rogers* and *Dark Queen*; Original rules the default; Easter eggs indexed |
| AGENTS, CLAUDE and UI skill | `tools/prepush_tests.py` builds nothing and needs `--preset` off macOS; push to main from a worktree branch; question numbers keep increasing across a session |
| Campaign guide | New-game rules and Aging question, Original creation steps, non-binary gender, Krynn SRD scope, missing keys (quest items, STING, Buck Rogers solar map and ship combat, sheets, party cards), Text size and Gateway's money settings, Buck Rogers-only Modify character, exploration HP colours and credits |
| Feats guide | Original-rules class facts and training; SRD-only scope of the Level up button, magic-item conversion, ammunition and starting packages; French |
| Spellcasting, Recovery and SRD content | Save writer 64; Cleric cantrips from level 10; MAGIC-6 stand-ins; Action Surge and codec versions; superseded Silence questions; missing `combat.rules` creatures |
| Project reference | Two rule sets; save writer 64; game test directories per platform; Godot 4.7.2; Linux dev tools; in-memory caches; LOAD PIECES contract; per-game ECL routines; session board; developer tools table; `static constexpr` and `test_support.h` rules |
| Dev tool READMEs | Importer outputs, frozen area audits, combat tester's folder argument, a creature stats editor README |

Scripts corrected with it: the Windows launchers' pointer to the removed
`docs\INSTALL.md`, the pre-commit hook's `build/game` folder, `static_tables.py`
on Python 3.8, the package smoke checks' game folder, and the SRD attribution,
which the packages' `THIRD-PARTY-NOTICES.txt` lacked after `NOTICE.md` moved
into the README.

### 2026-12-11

Audited on 2026-12-11 against repository baseline `c9b35f3a0`. The audit covers
all 17 retained Markdown files and preserves the six guides in `docs/`.
Current instructions were checked against source, scripts, configuration and
tracked data; dated implementation plans, decision records and old test results
remain historical evidence, with superseded instructions identified explicitly.

| Documentation | Current evidence checked |
| --- | --- |
| Root README | Platform launchers, package paths, six-guide index, SRD and shader attribution paths |
| AGENTS and CLAUDE | Current guide locations, generation rules path and section anchors; existing contributor policies retained |
| Campaign guide | Save writer 63 and readers 59–63, rules-module validation, Original/SRD scope, NPC conversion and standalone demo boundaries |
| Feats guide | Level-15/multiclass feature and species tests; thrown weapons remain in inventory in the SRD module, while thrown gear is consumed |
| Spellcasting guide | Arcane Recovery allocations through level 15, shared rest UI, spell tables, component policy and campaign compatibility |
| Recovery guide | Rest-resource and save checks; current finding-status table separated from historical partial deliveries |
| SRD content reference | Current coverage issue states, implemented progression, and the later save-migration policy distinguished from September's cutoff |
| AI lab README | Launcher and CLI options, 4,000-command stall limit, original-data discovery |
| Combat sprite catalog README | Generation script and rules, current handoff flags, pending-art exception, exported boulder-action hash, vampire review hashes, creature-importer contract |
| Combat tester README | Launcher, staged-project checks, 15 presets with six members each, game-data discovery |
| DOS probe README | Direct game-directory argument, Pool of Radiance executable, supported key names and build target |
| Party tester README | Launcher/check/sweep entry points, level-up path and icon generator location |
| Replacement art creator README | Launcher/export paths, generation provenance scope and local-data discovery |
| Shop manager README | Launcher, editable data format, unlimited nonzero stock behavior, Original versus SRD temple services |
| Tile art viewer README | Launcher/import procedure, CSV fields, 2,100 pieces: 1,552 visible and 548 unused in the recorded inspection profiles |

Corrections include stale save-rejection instructions, Arcane Recovery's obsolete
level-four limit, French-language omissions in the architecture section, moved
file references, completed sprite handoffs still phrased as future work, and
outdated installed-image hashes. The creature importer requires the literal
`## Rules and combat` heading; restoring it in this guide makes its existing
regression tests pass without adding another Markdown file or changing code.

Verification used a fresh native build with `OPENGOLD_GOLDBOX_DIR="$HOME/GoldBox"`:
`opengold_creature_edits_tests`, `opengold_save_tests`,
`opengold_rest_resource_tests`, `opengold_arcane_recovery_tests`,
`opengold_thrown_weapon_tests`, `opengold_spell_table_tests`,
`opengold_multiclass_tests`, `opengold_feature_grant_tests` and
`opengold_species_tests` all passed. Localization validation, relative links,
section anchors, immutable historical source links, the exact Markdown inventory
and GitHub Markdown rendering were also checked.

This was a source-and-targeted-test audit, not a fresh playthrough of every game,
a new visual acceptance of artwork, or a rerun of all historical GUI and platform
checks. Old benchmark timings and dated test counts are not current performance
or coverage claims. The current save reader and implementation remain the source
of truth when adding later changes.
