# SRD requirements and backlog reference

[Documentation index](OpenGoldBox-Guide.md)

These are the retained requirement and issue-group tables from the original implementation plan. Their status columns describe the planning baseline, not today’s backlog. [Coverage](SRD-COVERAGE.md) records delivery; [decisions](SRD-DECISIONS.md) records approved changes, and [workflow](SRD-WORKFLOW.md) governs current execution. Old session assignments and next-task instructions are omitted.

## Contents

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
| F13 | Multi-square creature footprints (#45), delivered as [FOOT-1](SRD-DECISIONS.md#foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills): the campaign has trolls, giants, ettins and a small dragon. | Movement, reach, occupancy, targeting and saves use the whole footprint, proven with one actual large creature. Remaining Tiny/size-difference transit cases are not planned (SCOPE-2). |
| F14 | Darkvision and light, only where the campaign marks dark areas. | Closed by [LIGHT-1](SRD-DECISIONS.md#light-1-2026-10-26-no-dark-areas): as in the original, no area is dark. Nonvisual senses (#47) are not planned (SCOPE-2). |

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
| Equipment | Armor catalog/training; missing weapon definitions; Heavy/Loading behavior; unlimited ranged ammunition (approved exception; see [policy](AMMUNITION.md)); thrown inventory; Light attacks; individual mastery properties. Split any new control flow from unrelated properties. | Every ordinary SRD equipment option required by class/background packages is usable, with correct prerequisites, hands, damage, resources and persistent inventory. |
| Feats | One feat per increment, or a small group sharing already-proven mechanics. Start with Origin feats and Fighter level-one Fighting Styles, then General feats (Grappler is not planned; SCOPE-2). | Actual entitlement, choice, prerequisites, repeatability and effects work; a label in the sheet is insufficient. Epic Boons (level 19+) are outside the level-15 cap. |
| Backgrounds | One complete background package at a time, after its feat and proficiency dependencies. | All four packages grant their skills/feat and reviewed starting equipment/wealth policy; duplicate choices are handled. |
| Species | One species' passive traits, then one active trait or lineage per increment. | All nine species and their SRD choices work through creation, derived statistics, actions, recovery and saves. Include Human's extra Origin feat and level-dependent traits in the ledger. Not planned (SCOPE-2): Elf Trance, Goliath Powerful Build and Large Form, Dragonborn Draconic Flight, Dwarf Stonecunning and the emptied Gnome lineages. |
| Starting class choices | One class's proficiency/equipment/spell-choice integration at a time. | A normally created character receives every level-one entitlement; fixed fixtures cannot substitute for the ordinary creation path. |

Starting equipment is settled by [START-1](SRD-DECISIONS.md#start-1-2026-10-11-starting-gold-as-the-original-game-gave-it):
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
playable cap ([SCOPE-1](SRD-DECISIONS.md#scope-1-2026-09-30-level-cap-deferrals-and-rare-situations)).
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
([SCOPE-1](SRD-DECISIONS.md#scope-1-2026-09-30-level-cap-deferrals-and-rare-situations))
and delivered on 2026-11-05 ([MULTI-1](SRD-DECISIONS.md#multi-1-2026-11-05-multiclassing),
[advancement](ADVANCEMENT.md#multiclassing)) in these six increments:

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
([CLASS-11](SRD-DECISIONS.md#class-11-2026-10-06-no-spell-components)), so
[#40](https://github.com/stdarg/OpenGoldBox/issues/40) and #39 are not planned. See [spell components](SPELL-COMPONENTS.md).

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#srd-implementation).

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

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#srd-batching-review).

<a id="levels-5-10"></a>
## Level-cap milestones

The level 4 → 10 → 15 progression work is delivered. Current class behavior is documented in the class pages, [advancement](ADVANCEMENT.md), and [coverage](SRD-COVERAGE.md). The retained content inventory below records spell and feature requirements; approved exclusions remain in [the decision register](SRD-DECISIONS.md).

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#levels-5-10).
