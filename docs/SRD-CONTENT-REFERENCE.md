# SRD content reference

[Documentation index](OpenGoldBox-Guide.md)

This reference consolidates the three spell/class inventories. Their baseline versions, proposed triage and historical open questions are retained as source context. Every kept spell and feature is recorded as implemented in [final reconciliation](SRD-COVERAGE.md#final-reconciliation-185); [decisions](SRD-DECISIONS.md) determines approved exclusions. Tables describing an earlier missing implementation are not current bug reports.

## Contents

- [Spells through character level four](#spell-inventory)
- [Levels five through ten](#levels-5-10-inventory)
- [Levels eleven through fifteen](#levels-11-15-inventory)


<a id="spell-inventory"></a>
## Spells through character level four

Tracking issue: [#165](https://github.com/stdarg/OpenGoldBox/issues/165). Inventory
baseline: rules **0.6.21**, commit **1e89c1c**. It began as a work inventory;
as checked for the final reconciliation
([#185](https://github.com/stdarg/OpenGoldBox/issues/185), 2026-10-29), every
spell it lists is implemented, and the partial and missing counts below are its
history. Delivery then added the
[0.6.22 Wizard Poison Spray path](SPELLCASTING-GUIDE.md#poison-spray) and
[0.6.23 Cleric Sacred Flame path](SPELLCASTING-GUIDE.md#sacred-flame), and
[0.6.25 Wizard Ray of Frost path](SPELLCASTING-GUIDE.md#ray-of-frost), and
[0.6.37 level-one Warlock Eldritch Blast path](SPELLCASTING-GUIDE.md#eldritch-blast), and
[0.6.38 Wizard Shocking Grasp path](SPELLCASTING-GUIDE.md#shocking-grasp) below. Rules 0.6.39 adds
the [level-one Warlock Poison Spray route](SPELLCASTING-GUIDE.md#warlock-poison-spray) to an existing
partial spell; the distinct-spell count is unchanged. Rules 0.6.40 adds
[level-one Sorcerer access](SPELLCASTING-GUIDE.md#sorcerer-cantrips) to Fire Bolt, Poison Spray, Ray of
Frost and Shocking Grasp. Rules 0.6.44 adds the [Chill Touch class paths](SPELLCASTING-GUIDE.md#chill-touch),
bringing the count to twelve partial spells and 127 missing. On 2026-09-30,
decision [DM-1](SRD-DECISIONS.md#dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells)
removed 33 spells that need a DM to adjudicate (see
[Removed: needs a DM](SRD-CONTENT-REFERENCE.md#spell-inventory-removed-needs-a-dm)), leaving twelve partial and 94 missing.
Rules 0.6.64 implemented Inflict Wounds. On 2026-10-04, decision
[DM-3](SRD-DECISIONS.md#dm-3-2026-10-04-spells-a-crpg-cannot-use) removed 17 more
spells that need a DM or have nothing to act on in this game, leaving **89 spells:
twelve partial, one implemented and 76 missing**. GUIDE-1 then restored
Guidance. As the tables below stood on 2026-10-18, **89 of the 90 spells are
implemented** and Chill Touch is partial; Detect Magic and Identify came with
[#262](https://github.com/stdarg/OpenGoldBox/issues/262). Checked on 2026-10-28,
**all 90 are implemented**: Chill Touch's other routes (Magic Initiate, Pact of
the Tome and the High Elf through the class lists, the Chthonic Tiefling through
its lineage) and its progression to level 15 are in place.


<a id="spell-inventory-scope-and-counting"></a>
### Scope and counting

The milestone requires **90 distinct spells: 17 cantrips, 41 level-one spells
and 32 level-two spells** (106 before DM-3 removed 17, 139 before DM-1 removed 33;
GUIDE-1 restored Guidance). It covers all twelve SRD classes, their twelve SRD
subclasses, all nine species and their lineages, the four SRD backgrounds, and
eligible SRD feats through character level 4. The baseline has **six partial
playable paths and 133 missing spells**. With 0.6.22 this becomes **seven partial
playable paths and 132 missing spells**. With 0.6.23 there are **eight partial
playable paths and 131 missing spells**. With 0.6.25 there are **nine partial
playable paths and 130 missing spells**. With 0.6.37 there are **ten partial
playable paths and 129 missing spells**. With 0.6.38 there are **eleven partial
playable paths and 128 missing spells**. With 0.6.44 there are **twelve partial
playable paths and 127 missing spells**. After DM-1 there are **twelve partial
playable paths and 94 missing spells**. All 90 are now implemented.

Authority: [SRD 5.2.1](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf).
Each spell name below links to its description page. Class-list membership is
recorded separately from additional grant routes: being in a list does not mean
a particular character knows or has prepared the spell. Cantrip choice counts,
spellbooks, preparation, casting ability, acquisition level, free casts and
recharge must remain source-specific.

- Bard, Cleric, Druid, Sorcerer, Warlock and Wizard can access spell levels 0–2
  by class level 4. Paladin and Ranger normal spellcasting reaches only level 1
  in this milestone; their optional styles also grant cantrips.
- Barbarian/Berserker, Fighter/Champion, Monk/Open Hand and Rogue/Thief have no
  intrinsic spell list in this tier. Their species and feat routes still apply.
- Life, Land, Devotion, Draconic and Fiend grants are included at level 3.
  Evoker adds choices from its Wizard list. Lore's additional cross-list spells
  arrive at level 6; Hunter grants no extra spell list here.
- Species level-5 grants, invocations requiring Warlock level 5+, higher-level
  subclasses and Magical Secrets do not add spells to this milestone. Sorcerer
  slot conversion cannot create a level-3 slot before Sorcerer level 5.
  Metamagic still needs its applicable effect/upcasting interactions checked.
- No spell above level 2 is granted by these routes through character level 4.
  Unique level-two Paladin/Ranger spells unavailable through another included
  route came at Paladin level 5: Shining Smite is in the game; Find Steed is
  not ([CLOSE-1](SRD-DECISIONS.md#close-1-2026-10-29-the-last-srd-choices)).
- Scrolls, magic items, monster spellcasting and arbitrary campaign rewards can
  introduce other spells independently of character level. Those content and
  item inventories are separate; this is the class/species/background/feat
  entitlement inventory required by [#165](https://github.com/stdarg/OpenGoldBox/issues/165). Multiclassing ([#179](https://github.com/stdarg/OpenGoldBox/issues/179)–184) came later ([MULTI-1](SRD-DECISIONS.md#multi-1-2026-11-05-multiclassing)).

<a id="spell-inventory-normal-class-list-cross-check"></a>
#### Normal class-list cross-check

Counts below reproduce the printed class tables within the level-four limit,
less the spells DM-1 and DM-3 removed; they are not a character's selection allowance.
Description-only additions marked † in the inventory add Phantasmal Force to
Bard, Sorcerer and Wizard, and Mind Spike to Sorcerer. Thus the complete
inventories are 30 Bard, 43 Sorcerer and 47 Wizard entries after DM-3 (which also
removes Phantasmal Force); the other counts are
unchanged. See the source cautions below.

| Class | Cantrips | Level 1 | Level 2 | SRD list pages | Access integration |
| --- | ---: | ---: | ---: | --- | --- |
| Bard (B) | 3 | 15 | 12 | 33–34 | [#126](https://github.com/stdarg/OpenGoldBox/issues/126) |
| Cleric (C) | 3 | 11 | 9 | 38–39 | [#91](https://github.com/stdarg/OpenGoldBox/issues/91) |
| Druid (D) | 6 | 12 | 12 | 44 | [#152](https://github.com/stdarg/OpenGoldBox/issues/152) |
| Paladin (P) | 0 | 10 | 0 | 55–56 | [#138](https://github.com/stdarg/OpenGoldBox/issues/138) |
| Ranger (R) | 0 | 8 | 0 | 60 | [#145](https://github.com/stdarg/OpenGoldBox/issues/145) |
| Sorcerer (S) | 8 | 16 | 18 | 67–68 | [#132](https://github.com/stdarg/OpenGoldBox/issues/132) |
| Warlock (K) | 4 | 8 | 7 | 75 | [#160](https://github.com/stdarg/OpenGoldBox/issues/160) |
| Wizard (W) | 7 | 20 | 20 | 79–80 | [#97](https://github.com/stdarg/OpenGoldBox/issues/97), [#37](https://github.com/stdarg/OpenGoldBox/issues/37) |
| Barbarian, Fighter, Monk, Rogue | 0 | 0 | 0 | 28–30, 47–53, 61–64 | Species/feat sources below |


<a id="spell-inventory-additional-grant-routes"></a>
### Additional grant routes

A route tag in a spell row means that spell is eligible for that route; it is
not automatically granted when a feature offers a choice. The normal class
list column intentionally does not absorb subclass or species additions.

| Tag | Availability / grant | Authority (SRD pages) | Integration issue |
| --- | --- | --- | --- |
| MI | Magic Initiate: two cantrips and one level-one spell from the same chosen Cleric, Druid or Wizard list; selected ability, one free leveled cast per Long Rest and slot casting (delivered; level-up replacement not offered, see [Magic Initiate](MAGIC-INITIATE.md)) | 87 | [#75](https://github.com/stdarg/OpenGoldBox/issues/75), [#200](https://github.com/stdarg/OpenGoldBox/issues/200) |
| Tome | Pact of the Tome: three cantrips and two level-one Ritual-tagged spells from any class list, with the feature's preparation and book restrictions; ritual casting itself is removed by DM-1, so they use slots | 74 | [#161](https://github.com/stdarg/OpenGoldBox/issues/161), [#160](https://github.com/stdarg/OpenGoldBox/issues/160) |
| Thaum | Cleric's Thaumaturge Divine Order: one extra Cleric cantrip at level 1 | 37 | [#91](https://github.com/stdarg/OpenGoldBox/issues/91) |
| Magician | Druid's Magician Primal Order: one extra Druid cantrip at level 1 | 42 | [#152](https://github.com/stdarg/OpenGoldBox/issues/152) |
| Blessed | Paladin's Blessed Warrior option: two Cleric cantrips at level 2 (delivered) | 54 | [#140](https://github.com/stdarg/OpenGoldBox/issues/140) |
| DruidicWarrior | Ranger's Druidic Warrior option: two Druid cantrips at level 2 (delivered) | 59 | [#147](https://github.com/stdarg/OpenGoldBox/issues/147) |
| Smite | Paladin level 2 always prepares Divine Smite and gains its own free cast | 54 | [#141](https://github.com/stdarg/OpenGoldBox/issues/141), [#200](https://github.com/stdarg/OpenGoldBox/issues/200) |
| Favored | Ranger level 1 always prepares Hunter's Mark and gains limited free casts (delivered) | 57–58 | [#146](https://github.com/stdarg/OpenGoldBox/issues/146), [#200](https://github.com/stdarg/OpenGoldBox/issues/200) |
| Life | Cleric level 3: Aid, Bless, Cure Wounds, Lesser Restoration (delivered) | 40 | [#94](https://github.com/stdarg/OpenGoldBox/issues/94) |
| Arid | Land Druid level 3: Blur, Burning Hands, Fire Bolt | 46 | [#157](https://github.com/stdarg/OpenGoldBox/issues/157) |
| Polar | Land Druid level 3: Fog Cloud, Hold Person, Ray of Frost | 46 | [#157](https://github.com/stdarg/OpenGoldBox/issues/157) |
| Temperate | Land Druid level 3: Misty Step, Shocking Grasp, Sleep | 46 | [#157](https://github.com/stdarg/OpenGoldBox/issues/157) |
| Tropical | Land Druid level 3: Acid Splash, Ray of Sickness, Web | 46 | [#157](https://github.com/stdarg/OpenGoldBox/issues/157) |
| Devotion | Paladin level 3: Protection from Evil and Good, Shield of Faith (delivered, always prepared) | 56 | [#142](https://github.com/stdarg/OpenGoldBox/issues/142) |
| Draconic | Sorcerer level 3: Chromatic Orb, Command, Dragon's Breath (Alter Self removed by DM-3) | 70 | [#135](https://github.com/stdarg/OpenGoldBox/issues/135) |
| Fiend | Warlock level 3: Burning Hands, Command, Scorching Ray (Suggestion removed by DM-3) | 76 | [#163](https://github.com/stdarg/OpenGoldBox/issues/163) |
| Evoker | Level-3 Evocation Savant adds Wizard Evocation spellbook choices no higher than level 2; acquisition must follow the feature rather than automatic preparation | 82 | [#101](https://github.com/stdarg/OpenGoldBox/issues/101) |
| Shadows | Armor of Shadows: Mage Armor on self without a slot | 72 | [#161](https://github.com/stdarg/OpenGoldBox/issues/161) |
| Vigor | Fiendish Vigor at Warlock level 2: False Life on self without a slot, maximizing its die | 73 | [#161](https://github.com/stdarg/OpenGoldBox/issues/161) |
| Drow | Dancing Lights at character level 1; Faerie Fire at 3 | 84–85 | Not offered ([DROW-1](SRD-DECISIONS.md#drow-1-2026-10-14-no-drow-lineage-for-now)) |
| High | High Elf's Prestidigitation is removed by DM-1; it starts with a Wizard cantrip instead, replaceable at a Long Rest | 84–85 | [#67](https://github.com/stdarg/OpenGoldBox/issues/67) |
| HighFixed | High Elf gains Detect Magic at character level 3 | 84–85 | [#67](https://github.com/stdarg/OpenGoldBox/issues/67) |
| Wood | Longstrider at character level 3 (level-1 Druidcraft removed by DM-1) | 84–85 | [#67](https://github.com/stdarg/OpenGoldBox/issues/67) |
| Abyssal | Poison Spray at character level 1; Ray of Sickness at 3 | 86 | [#73](https://github.com/stdarg/OpenGoldBox/issues/73) |
| Chthonic | Chill Touch at character level 1; False Life at 3 | 86 | [#73](https://github.com/stdarg/OpenGoldBox/issues/73) |
| Infernal | Fire Bolt at character level 1; Hellish Rebuke at 3 | 86 | [#73](https://github.com/stdarg/OpenGoldBox/issues/73) |

Acolyte grants Magic Initiate (Cleric) and Sage grants Magic Initiate (Wizard);
Criminal and Soldier do not grant spells. Warlock's level-2 Lessons of the First
Ones and the level-four feat choice can also grant it (all four delivered);
Human's chosen Origin feat can too (#71). Its repeatability uses different
spell lists, not unrestricted duplication of free uses. See [#61](https://github.com/stdarg/OpenGoldBox/issues/61), [#63](https://github.com/stdarg/OpenGoldBox/issues/63), [#71](https://github.com/stdarg/OpenGoldBox/issues/71), [#75](https://github.com/stdarg/OpenGoldBox/issues/75),
[#82](https://github.com/stdarg/OpenGoldBox/issues/82) and [#161](https://github.com/stdarg/OpenGoldBox/issues/161). Dragonborn, Dwarf, Goliath, Halfling and Orc add no spell names in
this tier; their supernatural abilities are not spells merely because they
produce similar effects. Forest and Rock Gnome lineages and every Tiefling legacy's
Thaumaturgy granted only spells DM-1 removed, so those grants are gone; the
Druid's Druidic Speak with Animals, Wild Companion, Pact of the Chain, Mask of Many
Faces, Misty Visions and the Wizard's Ritual Adept are removed with them.
Elf/Tiefling leveled grants retain their own free use
and selected casting ability; [#200](https://github.com/stdarg/OpenGoldBox/issues/200) must preserve those sources independently.


<a id="spell-inventory-delivery-and-evidence"></a>
### Delivery and evidence

Every spell needs source-correct targets, casting time, resource
costs, range, duration, concentration, effects, defenses, upcasting where
available, grant access and ordinary playable controls. Relevant exploration
uses and camp/inn save continuation are part of completion. No spell is
missing; the approved adaptations (SPLIT-1, DEAF-1 and others) are in
[SRD-DECISIONS](SRD-DECISIONS.md).

This section records how the work was run; spells have had no components since
[CLASS-11](SRD-DECISIONS.md#class-11-2026-10-06-no-spell-components).
Every row depends on the applicable access work ([#36](https://github.com/stdarg/OpenGoldBox/issues/36) and the route issues
above) and component rules ([#39](https://github.com/stdarg/OpenGoldBox/issues/39); [#40](https://github.com/stdarg/OpenGoldBox/issues/40) wherever Materials apply). The Dependencies
column highlights further capabilities, not an exhaustive substitute for the
spell description. [#174](https://github.com/stdarg/OpenGoldBox/issues/174) includes ritual timing/exploration; [#35](https://github.com/stdarg/OpenGoldBox/issues/35) covers needed
conditions/effect semantics; [#43](https://github.com/stdarg/OpenGoldBox/issues/43) covers area targeting. These are capability
trackers: depend on the relevant bounded child, not completion of every spell
in the tracker. Avoid circular dependencies by choosing one representative
spell to prove each new capability.

**Partial** rows link to the existing code and tests below. **Missing** rows have
no spell implementation/conformance test yet. A **queue** entry remains assigned
to [#165](https://github.com/stdarg/OpenGoldBox/issues/165) for decomposition, not a runnable implementation batch. Create its
named batch checklist under the existing owner before coding: at most 3–5
straightforward spells using verified
mechanics, or one complex spell with explicit prerequisites. Separate tickets
are optional when they represent genuinely independent deliverables; see
[workflow](SRD-WORKFLOW.md). The first four
new single-spell children are [#202](https://github.com/stdarg/OpenGoldBox/issues/202)–205. Existing [#41](https://github.com/stdarg/OpenGoldBox/issues/41), [#141](https://github.com/stdarg/OpenGoldBox/issues/141), [#146](https://github.com/stdarg/OpenGoldBox/issues/146) and [#166](https://github.com/stdarg/OpenGoldBox/issues/166)–171
are reused rather than duplicated. Closing any one effect issue does not
complete its still-pending class/species/feat integrations.

| Partial spell | Implementation | Existing evidence | Remaining spell issue |
| --- | --- | --- | --- |
| Shocking Grasp | [scope](SPELLCASTING-GUIDE.md#shocking-grasp), [rules](../src/OpenGold.Rules.Srd5/src/srd5.cpp) | [native](../tests/shocking_grasp_tests.cpp), [creator](../tests/shocking_cantrip_view_tests.gd), [combat UI](../tests/shocking_view_tests.gd) | Complete through level 4 ([#223](https://github.com/stdarg/OpenGoldBox/issues/223)) |
| Eldritch Blast | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp), [scope](SPELLCASTING-GUIDE.md#eldritch-blast) | [native](../tests/eldritch_blast_tests.cpp), [creator](../tests/warlock_cantrip_view_tests.gd), [combat UI](../tests/eldritch_view_tests.gd) | Complete through level 4 ([#204](https://github.com/stdarg/OpenGoldBox/issues/204)) |
| Sacred Flame | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp), [scope](SPELLCASTING-GUIDE.md#sacred-flame) | [native](../tests/sacred_flame_tests.cpp), [creator](../tests/cleric_cantrip_view_tests.gd), [combat UI](../tests/sacred_view_tests.gd) | Complete through level 4 ([#203](https://github.com/stdarg/OpenGoldBox/issues/203)) |
| Poison Spray | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp), [scope](SPELLCASTING-GUIDE.md#poison-spray) | [native](../tests/poison_spray_tests.cpp), [creator](../tests/cantrip_view_tests.gd), [combat UI](../tests/poison_view_tests.gd) | Complete through level 4 for every route in the game ([#202](https://github.com/stdarg/OpenGoldBox/issues/202)) |
| Fire Bolt | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp) | [rules tests](../tests/rules_tests.cpp), [typed damage](../tests/damage_tests.cpp), [components](../tests/spell_component_tests.cpp) | Complete through level 4 ([Fire Bolt](SPELLCASTING-GUIDE.md#fire-bolt), [#166](https://github.com/stdarg/OpenGoldBox/issues/166)) |
| Cure Wounds | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp) | [rules tests](../tests/rules_tests.cpp), [components](../tests/spell_component_tests.cpp) | Complete through level 4 ([Healing spells](SPELLCASTING-GUIDE.md#healing-spells), [#167](https://github.com/stdarg/OpenGoldBox/issues/167)) |
| Magic Missile | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp) | [rules tests](../tests/rules_tests.cpp), [typed damage](../tests/damage_tests.cpp), [components](../tests/spell_component_tests.cpp) | Complete through level 4 ([SPLIT-1](SRD-DECISIONS.md#split-1-2026-10-13-aiming-darts-and-rays), [#168](https://github.com/stdarg/OpenGoldBox/issues/168)); level-3 slots #176 |
| Healing Word | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp) | [rules tests](../tests/rules_tests.cpp), [components](../tests/spell_component_tests.cpp) | Complete through level 4 ([Healing spells](SPELLCASTING-GUIDE.md#healing-spells), [#169](https://github.com/stdarg/OpenGoldBox/issues/169)) |
| Scorching Ray | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp) | [rules tests](../tests/rules_tests.cpp), [typed damage](../tests/damage_tests.cpp), [components](../tests/spell_component_tests.cpp) | Complete through level 4 ([SPLIT-1](SRD-DECISIONS.md#split-1-2026-10-13-aiming-darts-and-rays), [#170](https://github.com/stdarg/OpenGoldBox/issues/170)); level-3 slots #176 |
| Blindness/Deafness | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp), [effects](../src/OpenGold.Rules.Srd5/src/status_effects.cpp) | [status tests](../tests/status_effect_tests.cpp), [components](../tests/spell_component_tests.cpp) | Complete through level 4 ([DEAF-1](SRD-DECISIONS.md#deaf-1-2026-10-13-blindnessdeafness-without-deafness), [#171](https://github.com/stdarg/OpenGoldBox/issues/171)); higher-slot targets #176 |

Higher character levels and slots are delivered under [#176](https://github.com/stdarg/OpenGoldBox/issues/176)
([spell slots](SPELL-SLOTS.md)). Spells have no
components ([CLASS-11](SRD-DECISIONS.md#class-11-2026-10-06-no-spell-components)). These existing tests
are evidence of partial behavior, not certification of the full spell.


<a id="spell-inventory-cantrips"></a>
### Cantrips

| Spell / SRD page | Normal lists | Additional routes | Further dependencies | Status / work |
| --- | --- | --- | --- | --- |
| [Acid Splash](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=107) (p. 107) | S, W | MI, Tome, High, Tropical | [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](WIZARD.md#ray-of-sickness-ice-knife-chromatic-orb-and-acid-splash) |
| [Chill Touch](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=115) (p. 115) | S, K, W | MI, Tome, High, Chthonic | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented for Wizards, Sorcerers and Warlocks to level 15, Magic Initiate, Pact of the Tome, the High Elf and the Chthonic Tiefling; [Chill Touch](SPELLCASTING-GUIDE.md#chill-touch) |
| [Eldritch Blast](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=127) (p. 127) | K | Tome | Objects [#225](https://github.com/stdarg/OpenGoldBox/issues/225) | Implemented for Warlocks, levels 1–4; [Eldritch Blast](SPELLCASTING-GUIDE.md#eldritch-blast); also Pact of the Tome |
| [Fire Bolt](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=132) (p. 132) | S, W | MI, Tome, High, Arid, Infernal | — | Implemented for Wizards, Sorcerers, Arid Land and Magic Initiate; [Fire Bolt](SPELLCASTING-GUIDE.md#fire-bolt); also the High Elf, Infernal Tiefling and Pact of the Tome |
| [Guidance](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=138) (p. 138) | C, D | MI, Tome, Thaum, Blessed, Magician, DruidicWarrior | — (fights only, by choice) | Implemented for combat Athletics and Medicine checks ([GUIDE-1](SRD-DECISIONS.md#guide-1-2026-10-12-guidance-restored)); [Cleric](CLERIC.md#resistance-and-silence) |
| [Poison Spray](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=153) (p. 153) | D, S, K, W | MI, Tome, High, Magician, DruidicWarrior, Abyssal | — | Implemented for Wizards, Sorcerers, Warlocks, Druids, Druidic Warrior and Magic Initiate; [Poison Spray](SPELLCASTING-GUIDE.md#poison-spray-routes-through-level-4); also the High Elf, Abyssal Tiefling and Pact of the Tome |
| [Produce Flame](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=156) (p. 156) | D | MI, Tome, Magician, DruidicWarrior | [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Druid](DRUID.md#spellcasting-primal-order-and-the-circle-of-the-land) |
| [Ray of Frost](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=157) (p. 157) | S, W | MI, Tome, High, Polar | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented for Wizards, Sorcerers, Polar Land and Magic Initiate; [Ray of Frost](SPELLCASTING-GUIDE.md#ray-of-frost-routes-through-level-4); also the High Elf and Pact of the Tome |
| [Resistance](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=158) (p. 158) | C, D | MI, Tome, Thaum, Blessed, Magician, DruidicWarrior | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Cleric](CLERIC.md#resistance-and-silence) |
| [Sacred Flame](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=159) (p. 159) | C | MI, Tome, Thaum, Blessed | — | Implemented for every route; [Sacred Flame](SPELLCASTING-GUIDE.md#sacred-flame) |
| [Shillelagh](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=162) (p. 162) | D | MI, Tome, Magician, DruidicWarrior | — | Implemented; [Druid](DRUID.md#spellcasting-primal-order-and-the-circle-of-the-land) |
| [Shocking Grasp](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=162) (p. 162) | S, W | MI, Tome, High, Temperate | [#39](https://github.com/stdarg/OpenGoldBox/issues/39) | Implemented for Wizards, Sorcerers, Temperate Land and Magic Initiate; also the High Elf and Pact of the Tome ([#223](https://github.com/stdarg/OpenGoldBox/issues/223)) |
| [Sorcerous Burst](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=163) (p. 163) | S | Tome | — | Implemented; [Sorcerer](SORCERER.md#spellcasting-innate-sorcery-and-draconic-sorcery) |
| [Spare the Dying](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=163) (p. 163) | C, D | MI, Tome, Thaum, Blessed, Magician, DruidicWarrior | [#32](https://github.com/stdarg/OpenGoldBox/issues/32) | Implemented for Clerics (and Druid-list routes); [Cleric](CLERIC.md#guiding-bolt-bane-and-spare-the-dying) |
| [Starry Wisp](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=165) (p. 165) | B, D | MI, Tome, Magician, DruidicWarrior | [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Bard](BARD.md#spellcasting-jack-of-all-trades-and-the-college-of-lore) |
| [True Strike](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=171) (p. 171) | B, S, K, W | MI, Tome, High | — | Implemented; [Wizard](WIZARD.md#true-strike) |
| [Vicious Mockery](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=171) (p. 171) | B | Tome | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented; [Bard](BARD.md#spellcasting-jack-of-all-trades-and-the-college-of-lore) |


<a id="spell-inventory-level-one-spells"></a>
### Level-one spells

| Spell / SRD page | Normal lists | Additional routes | Further dependencies | Status / work |
| --- | --- | --- | --- | --- |
| [Bane](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=112) (p. 112) | B, C, K | MI | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Cleric](CLERIC.md#guiding-bolt-bane-and-spare-the-dying) |
| [Bless](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=113) (p. 113) | C, P | MI, Life | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Paladin](PALADIN.md#buffs-and-concentration) |
| [Burning Hands](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=114) (p. 114) | S, W | MI, Evoker, Arid, Fiend | [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](WIZARD.md#burning-hands-thunderwave-and-shatter) |
| [Charm Person](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=115) (p. 115) | B, D, S, K, W | MI | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented; [Wizard](WIZARD.md#charm-person) |
| [Chromatic Orb](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=115) (p. 115) | S, W | MI, Evoker, Draconic | — | Implemented; [Wizard](WIZARD.md#ray-of-sickness-ice-knife-chromatic-orb-and-acid-splash) |
| [Color Spray](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=116) (p. 116) | B, S, W | MI | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](WIZARD.md#sleep-hideous-laughter-and-color-spray) |
| [Command](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=116) (p. 116) | B, C, P | MI, Draconic, Fiend | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented for Clerics and Paladins, without Drop; [Paladin](PALADIN.md#buffs-and-concentration) |
| [Cure Wounds](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=121) (p. 121) | B, C, D, P, R | MI, Life | — | Implemented through level 4; [Healing spells](SPELLCASTING-GUIDE.md#healing-spells) |
| [Detect Magic](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=123) (p. 123) | B, C, D, P, R, S, K, W | MI, Tome, HighFixed | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | Implemented outside combat, from the Cast menu or Camp; a High Elf casts it from level 3. [MAGIC_ITEMS](MAGIC_ITEMS.md#in-opengoldbox) |
| [Dissonant Whispers](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=124) (p. 124) | B | — | — | Implemented; [Bard](BARD.md#spellcasting-jack-of-all-trades-and-the-college-of-lore) |
| [Divine Favor](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=125) (p. 125) | P | — | — | Implemented; [Paladin](PALADIN.md#buffs-and-concentration) |
| [Divine Smite](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=125) (p. 125) | P | Smite | — | Implemented; [Paladin](PALADIN.md#smites) |
| [Ensnaring Strike](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=128) (p. 128) | R | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Ranger](RANGER.md#ensnaring-strike-and-restrained) |
| [Entangle](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=128) (p. 128) | D, R | MI | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Ranger](RANGER.md#entangle-and-aiming-area-spells) |
| [Expeditious Retreat](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=129) (p. 129) | S, K, W | MI | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Wizard](WIZARD.md#mage-armor-false-life-and-expeditious-retreat) |
| [Faerie Fire](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=129) (p. 129) | B, D | MI, Drow | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Bard](BARD.md#spellcasting-jack-of-all-trades-and-the-college-of-lore) |
| [False Life](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=129) (p. 129) | S, W | MI, Vigor, Chthonic | [#34](https://github.com/stdarg/OpenGoldBox/issues/34) | Implemented; [Wizard](WIZARD.md#mage-armor-false-life-and-expeditious-retreat) |
| [Fog Cloud](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=133) (p. 133) | D, R, S, W | MI, Polar | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43), [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Ranger](RANGER.md#fog-cloud) |
| [Goodberry](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=137) (p. 137) | D, R | MI | [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | Implemented for Rangers as a camp heal (CLASS-6); [Ranger](RANGER.md#goodberry) |
| [Grease](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=137) (p. 137) | S, W | MI | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented; [Wizard](WIZARD.md#grease-and-web) |
| [Guiding Bolt](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=138) (p. 138) | C | MI | — | Implemented; [Cleric](CLERIC.md#guiding-bolt-bane-and-spare-the-dying) |
| [Healing Word](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=139) (p. 139) | B, C, D | MI | — | Implemented through level 4; [Healing spells](SPELLCASTING-GUIDE.md#healing-spells) |
| [Hellish Rebuke](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=140) (p. 140) | K | Infernal | [#41](https://github.com/stdarg/OpenGoldBox/issues/41) | Implemented; [Warlock](WARLOCK.md#pact-magic-hex-hellish-rebuke-and-magical-cunning) |
| [Heroism](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=140) (p. 140) | B, P | — | [#34](https://github.com/stdarg/OpenGoldBox/issues/34), [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Paladin](PALADIN.md#buffs-and-concentration) |
| [Hex](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=140) (p. 140) | K | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Warlock](WARLOCK.md#pact-magic-hex-hellish-rebuke-and-magical-cunning) |
| [Hideous Laughter](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=140) (p. 140) | B, K, W | MI | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Wizard](WIZARD.md#sleep-hideous-laughter-and-color-spray) |
| [Hunter’s Mark](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=141) (p. 141) | R | Favored | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Ranger](RANGER.md#favored-enemy-and-hunters-mark) |
| [Ice Knife](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=141) (p. 141) | D, S, W | MI | [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](WIZARD.md#ray-of-sickness-ice-knife-chromatic-orb-and-acid-splash) |
| [Identify](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=142) (p. 142) | B, W | MI, Tome | [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | Implemented outside combat, cast on an item from the inventory. [MAGIC_ITEMS](MAGIC_ITEMS.md#in-opengoldbox) |
| [Inflict Wounds](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=143) (p. 143) | C | MI | — | Implemented; [Inflict Wounds](INFLICT-WOUNDS.md) |
| [Longstrider](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=145) (p. 145) | B, D, R, W | MI, Wood | [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | Implemented; [Ranger](RANGER.md#longstrider) |
| [Mage Armor](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=145) (p. 145) | S, W | MI, Shadows | — | Implemented; [Wizard](WIZARD.md#mage-armor-false-life-and-expeditious-retreat) |
| [Magic Missile](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=146) (p. 146) | S, W | MI, Evoker | — | Implemented: darts aimed one by one ([SPLIT-1](SRD-DECISIONS.md#split-1-2026-10-13-aiming-darts-and-rays)) |
| [Protection from Evil and Good](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=157) (p. 157) | C, D, P, K, W | MI, Devotion | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented for Clerics, Paladins and Wizards, no holy water (CLASS-3); [Paladin](PALADIN.md#buffs-and-concentration) |
| [Ray of Sickness](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=158) (p. 158) | S, W | MI, Tropical, Abyssal | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented; [Wizard](WIZARD.md#ray-of-sickness-ice-knife-chromatic-orb-and-acid-splash) |
| [Sanctuary](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=159) (p. 159) | C | MI | — | Implemented; [Cleric](CLERIC.md#sanctuary-warding-bond-and-protection-from-poison) |
| [Searing Smite](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=160) (p. 160) | P | — | — | Implemented; [Paladin](PALADIN.md#smites) |
| [Shield](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=161) (p. 161) | S, W | MI | [#41](https://github.com/stdarg/OpenGoldBox/issues/41) | Implemented; [Wizard](WIZARD.md#shield) |
| [Shield of Faith](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=162) (p. 162) | C, P | MI, Devotion | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Paladin](PALADIN.md#buffs-and-concentration) |
| [Sleep](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=163) (p. 163) | B, S, W | MI, Temperate | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Wizard](WIZARD.md#sleep-hideous-laughter-and-color-spray) |
| [Thunderwave](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=169) (p. 169) | B, D, S, W | MI, Evoker | [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](WIZARD.md#burning-hands-thunderwave-and-shatter) |


<a id="spell-inventory-level-two-spells"></a>
### Level-two spells

| Spell / SRD page | Normal lists | Additional routes | Further dependencies | Status / work |
| --- | --- | --- | --- | --- |
| [Acid Arrow](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=107) (p. 107) | W | Evoker | — | Implemented; [Wizard](WIZARD.md#acid-arrow-mind-spike-and-ray-of-enfeeblement) |
| [Aid](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=107) (p. 107) | B, C, D | Life | — | Implemented; [Cleric](CLERIC.md#aid) |
| [Barkskin](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=112) (p. 112) | D | — | — | Implemented; [Druid](DRUID.md#spellcasting-primal-order-and-the-circle-of-the-land) |
| [Blindness/Deafness](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=113) (p. 113) | B, C, S, W | — | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented: blindness only ([DEAF-1](SRD-DECISIONS.md#deaf-1-2026-10-13-blindnessdeafness-without-deafness)); [Status effects](RECOVERY-GUIDE.md#status-effects) |
| [Blur](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=114) (p. 114) | S, W | Arid | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Wizard](WIZARD.md#blur-mirror-image-and-magic-weapon) |
| [Darkness](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=122) (p. 122) | S, K, W | Evoker | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43), [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Wizard](WIZARD.md#invisibility-see-invisibility-and-darkness) |
| [Dragon’s Breath](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=126) (p. 126) | S, W | Draconic | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](WIZARD.md#dragons-breath) |
| [Enlarge/Reduce](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=127) (p. 127) | B, D, S, W | — | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#44](https://github.com/stdarg/OpenGoldBox/issues/44) | Implemented; [Wizard](WIZARD.md#enlargereduce) |
| [Flame Blade](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=132) (p. 132) | D, S | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Druid](DRUID.md#flame-blade-moonbeam-spike-growth-and-heat-metal) |
| [Flaming Sphere](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=132) (p. 132) | D, S, W | Evoker | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](WIZARD.md#flaming-sphere) |
| [Gust of Wind](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=138) (p. 138) | D, S, W | Evoker | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](WIZARD.md#gust-of-wind) |
| [Heat Metal](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=139) (p. 139) | B, D | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; monsters by [creature equipment](CREATURE-EQUIPMENT.md); [Druid](DRUID.md#flame-blade-moonbeam-spike-growth-and-heat-metal) |
| [Hold Person](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=141) (p. 141) | B, C, D, S, K, W | Polar | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Cleric](CLERIC.md#hold-person-and-paralyzed) |
| [Invisibility](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=143) (p. 143) | B, S, K, W | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Wizard](WIZARD.md#invisibility-see-invisibility-and-darkness) |
| [Knock](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=143) (p. 143) | B, S, W | — | [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | Implemented; [Wizard](WIZARD.md#knock) |
| [Lesser Restoration](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=144) (p. 144) | B, C, D | Life | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented for Clerics (Blinded, Paralyzed, Poisoned; nothing deafens yet); [Cleric](CLERIC.md#life-domain-level-3) |
| [Magic Weapon](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=146) (p. 146) | S, W | — | — | Implemented; [Wizard](WIZARD.md#blur-mirror-image-and-magic-weapon) |
| [Mind Spike](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=149) (p. 149) | S†, K, W | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Wizard](WIZARD.md#acid-arrow-mind-spike-and-ray-of-enfeeblement) |
| [Mirror Image](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=150) (p. 150) | B, S, K, W | — | [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Wizard](WIZARD.md#blur-mirror-image-and-magic-weapon) |
| [Misty Step](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=150) (p. 150) | S, K, W | Temperate | — | Implemented; [Wizard](WIZARD.md#misty-step) |
| [Moonbeam](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=150) (p. 150) | D | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Druid](DRUID.md#flame-blade-moonbeam-spike-growth-and-heat-metal) |
| [Prayer of Healing](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=154) (p. 154) | C | — | [#30](https://github.com/stdarg/OpenGoldBox/issues/30), [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | Implemented for Clerics as a camp spell; [Cleric](CLERIC.md#prayer-of-healing) |
| [Protection from Poison](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=157) (p. 157) | C, D | — | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented; [Cleric](CLERIC.md#sanctuary-warding-bond-and-protection-from-poison) |
| [Ray of Enfeeblement](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=157) (p. 157) | K, W | — | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Wizard](WIZARD.md#acid-arrow-mind-spike-and-ray-of-enfeeblement) |
| [Scorching Ray](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=159) (p. 159) | S, W | Evoker, Fiend | — | Implemented: rays aimed one by one ([SPLIT-1](SRD-DECISIONS.md#split-1-2026-10-13-aiming-darts-and-rays)) |
| [See Invisibility](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=160) (p. 160) | B, S, W | — | [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Wizard](WIZARD.md#invisibility-see-invisibility-and-darkness) |
| [Shatter](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=161) (p. 161) | B, S, W | Evoker | [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](WIZARD.md#burning-hands-thunderwave-and-shatter) |
| [Silence](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=162) (p. 162) | B, C | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43), [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | Implemented; [Cleric](CLERIC.md#resistance-and-silence) |
| [Spike Growth](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=164) (p. 164) | D | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Druid](DRUID.md#flame-blade-moonbeam-spike-growth-and-heat-metal) |
| [Spiritual Weapon](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=165) (p. 165) | C | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Cleric](CLERIC.md#spiritual-weapon) |
| [Warding Bond](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=173) (p. 173) | C | — | — | Implemented; [Cleric](CLERIC.md#sanctuary-warding-bond-and-protection-from-poison) |
| [Web](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=174) (p. 174) | S, W | Tropical | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](WIZARD.md#grease-and-web) |


<a id="spell-inventory-source-cautions-and-verification"></a>
### Source cautions and verification

The class lists and spell descriptions must be checked together. Phantasmal
Force's description (p. 151) names Bard, Sorcerer and Wizard, but the spell is
missing from all three printed class tables. Mind Spike's description (p. 149)
names Sorcerer in addition to Warlock and Wizard, but the Sorcerer table omits
it. For this inventory, the explicit description grants are retained and marked
† rather than silently excluding them. These add one spell to the 138-name
printed-table union and four class memberships. This is a documented source
interpretation, not a gameplay adaptation or an implemented grant.

Flaming Sphere is labeled Evocation in the Druid/Sorcerer/Wizard lists but
Conjuration in its description (p. 132). This inventory does not silently
resolve that school discrepancy; its implementation child must record a
source-backed decision before school-dependent eligibility is coded.

Inventory verification compared all eight eligible printed class lists with
all level-zero, one and two spell-description headers. That independent pass
found the two class-membership omissions above. All 141 low-level spell
descriptions are accounted for: 106 in this milestone (90 after DM-3 and GUIDE-1), 33 removed by DM-1 and
Find Steed and Shining Smite, which arrive at Paladin level 5. Every named additional grant was checked
against the inventory; none adds another name. Every spell has a description
page and every partial spell has code/test evidence. Existing live component definitions independently
confirm the six partial spell IDs. Repository links and issue assignments were
checked; no runtime code or save schema is changed by this inventory.

[#165](https://github.com/stdarg/OpenGoldBox/issues/165) closed once every spell here was implemented, with its source routes,
tests and reviewed adaptations.


<a id="spell-inventory-removed-needs-a-dm"></a>
### Removed: needs a DM

Decision [DM-1](SRD-DECISIONS.md#dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells)
(2026-09-30) removed these spells as an intentional SRD exception. Their effects
are narrative, social or exploration-only and need a DM to adjudicate; this
scripted campaign has none. Ritual casting (including Wizard Ritual Adept) and
the invocations and features that exist only to cast them (Mask of Many Faces,
Misty Visions, Pact of the Chain, Wild Companion, Druidic's Speak with Animals)
are removed too. Spells with a combat, lighting, trap, item or encumbrance
effect stay.

- Cantrips (8): Druidcraft, Elementalism, Mage Hand, Mending, Message, Minor
  Illusion, Prestidigitation, Thaumaturgy. (Guidance was removed here too and
  restored by [GUIDE-1](SRD-DECISIONS.md#guide-1-2026-10-12-guidance-restored).)
- Level one (12): Alarm, Comprehend Languages, Create or Destroy Water, Detect
  Evil and Good, Detect Poison and Disease, Disguise Self, Find Familiar,
  Illusory Script, Purify Food and Drink, Silent Image, Speak with Animals,
  Unseen Servant.
- Level two (12): Animal Messenger, Arcane Lock, Arcanist’s Magic Aura, Augury,
  Detect Thoughts, Enhance Ability, Gentle Repose, Locate Animals or Plants,
  Locate Object, Magic Mouth, Rope Trick, Zone of Truth.

Enhance Ability returns only on the original's Strength scrolls, for Strength
checks
([MAGIC-6](SRD-DECISIONS.md#magic-6-2026-10-20-spell-scrolls)); it is on no
class list.


<a id="spell-inventory-removed-nothing-to-act-on-in-this-game"></a>
### Removed: nothing to act on in this game

Decision [DM-3](SRD-DECISIONS.md#dm-3-2026-10-04-spells-a-crpg-cannot-use)
(2026-10-04) removed 17 more spells: they need a DM, or depend on falling,
climbing, jumping, stealth, weight, light and darkness, traps or open-ended social
effects, none of which this game models. The Otherworldly Leap invocation, which
only casts Jump, is removed with them. Darkness and Fog Cloud stay because they
obscure areas in combat.

- Cantrips (2): Dancing Lights, Light.
- Level one (4): Animal Friendship, Feather Fall, Floating Disk, Jump.
- Level two (11): Alter Self, Calm Emotions, Continual Flame, Darkvision,
  Enthrall, Find Traps, Levitate, Pass without Trace, Phantasmal Force, Spider
  Climb, Suggestion.

Find Traps returns as a Cleric spell cast in camp, a stand-in for the
original's spell
([MAGIC-6](SRD-DECISIONS.md#magic-6-2026-10-20-spell-scrolls)).


<a id="spell-inventory-attribution"></a>
### Attribution

This work includes material from the System Reference Document 5.2.1 (“SRD 5.2.1”) by Wizards of the Coast LLC, available at https://www.dndbeyond.com/srd. The SRD 5.2.1 is licensed under the Creative Commons Attribution 4.0 International License, available at https://creativecommons.org/licenses/by/4.0/legalcode.

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#spell-inventory).

<a id="levels-5-10-inventory"></a>
## Levels five through ten

Planning inventory for raising the cap from level 4 to level 10 for the twelve
SRD classes and their twelve SRD subclasses ([plan](PROJECT-REFERENCE.md#levels-5-10), #176). It
is a factual extract plus a proposed spell triage. The triage itself is a
proposal; the decisions are recorded in [SRD-DECISIONS](SRD-DECISIONS.md).
[LEVELS-1](SRD-DECISIONS.md#levels-1-2026-10-14-levels-510) adopted it and kept
all nine UNSURE spells; later entries (LEVELS-2 to LEVELS-5) settled the rest.
Every kept spell is implemented
([final reconciliation](SRD-COVERAGE.md#final-reconciliation-185)). The
grep findings and open decisions below describe the code and questions as
they stood before that work.

**Sources.** [SRD 5.2.1](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf), extracted with `pdftotext`. Page numbers are
the printed page numbers in the page footers ("NN System Reference Document
5.2.1"). I checked them against the PDF: PDF page N carries footer N (pp. 107,
150 and 175 checked). The two-column layout mixes text in the extraction, so
every spell entry was re-read from a single-column (`pdftotext` reading-order
or column-cropped) extraction of the same PDF. Repo context: `docs/SRD-DECISIONS.md`
(DM-1, DM-2, DM-3, SCOPE-1, SCOPE-2, CLASS-2, CLASS-10, CLASS-11, COVER-1,
MELEE-1, HIDE-1), `docs/SRD-CONTENT-REFERENCE.md` and `docs/audits/srd-5.2.1-rules.md`
at `866be313`.

**Already decided upstream (no new approval needed):** DM-2 (2026-09-30)
already cuts these level 3–5 spells by name: Clairvoyance, Major Image,
Sending, Speak with Dead, Tongues (level 3); Divination, Hallucinatory Terrain
(level 4); Commune, Contact Other Plane, Dream, Geas, Legend Lore, Modify
Memory, Scrying, Seeming (level 5). That is 15 of the 42 proposed cuts. DM-2
also cuts features that exist only to cast such spells. It names the Warlock's
Contact Patron as an example.

---


<a id="levels-5-10-inventory-summary"></a>
### Summary

<a id="levels-5-10-inventory-spell-counts-levels-35"></a>
#### Spell counts (levels 3–5)

All **114** SRD spells of levels 3–5 (42 + 34 + 38) are on at least one of
the eight caster lists. Every one is reachable by level 10, because the full
casters and the Warlock all get level 3 slots at 5, level 4 slots at 7 and
level 5 slots at 9. Paladin and Ranger reach level 2 spells at 5 and level 3
spells at 9; they reach no level 4–5 spell by 10. The class-table union
matches the spell-description headers exactly. Unlike levels 0–2 (Phantasmal
Force, Mind Spike), there is no list/description mismatch at these levels.

| Spell level | KEEP | CUT | UNSURE | Total |
| --- | ---: | ---: | ---: | ---: |
| 3 | 22 | 16 | 4 | 42 |
| 4 | 24 | 9 | 1 | 34 |
| 5 | 17 | 17 | 4 | 38 |
| **All** | **63** | **42** | **9** | **114** |

UNSURE (9): Animate Dead, Magic Circle, Plant Growth, Tiny Hut (level 3);
Faithful Hound (level 4); Animate Objects, Mislead, Reincarnate, Telekinesis
(level 5).

<a id="levels-5-10-inventory-biggest-new-systems-needed"></a>
#### Biggest new systems needed

1. **Progression plumbing.** XP to 64,000; Proficiency Bonus +3 at 5 and +4
   at 9, reaching every derived number (the audit, G6, says +2 is hard-coded);
   spell slots of levels 3–5; Pact slots of levels 3–5; upcasting to those
   levels; a second ASI/feat (8, plus Fighter 6 and Rogue 10); cantrip
   upgrades at character level 5 (for example, Fire Bolt 2d10 on p. 132,
   Eldritch Blast two beams on p. 127).
2. **Extra Attack.** Barbarian, Fighter, Monk, Paladin and Ranger at 5. The
   Thirsting Blade invocation gives it too (Warlock 5+, Pact of the Blade).
   The repo has no Extra Attack code yet (a grep of `src` finds none). It must
   work with Weapon Mastery, Cleave, Horde Breaker, Flurry of Blows, Sneak
   Attack's once per turn and the Barbarian's Brutal Strike.
3. **Auras and moving emanations.** Paladin Aura of Protection (6), Aura of
   Devotion (7), Aura of Courage (10); Spirit Guardians, Aura of Life,
   Conjure Minor Elementals, Conjure Woodland Beings, Antilife Shell, Conjure
   Animals (a movable zone). These need on-enter, start-of-turn and
   end-of-turn triggers with "once per turn" limits. Moonbeam, Spike Growth,
   Web and Flaming Sphere suggest part of this exists.
4. **Persistent areas and walls.** Cloudkill (drifts), Insect Plague, Sleet
   Storm, Stinking Cloud, Black Tentacles, Guardian of Faith, Call Lightning;
   and walls with sides and line crossing: Wall of Fire, Wind Wall (deflects
   missiles), Wall of Stone, Wall of Force.
5. **Summons and controlled creatures.** Giant Insect, Summon Dragon, Animate
   Objects, Animate Dead and Find Steed (Paladin 5) are allies that act after
   the caster. Dominate Beast and Dominate Person need player control of an
   enemy. SCOPE-2 keeps "only spells that actually create creatures" in scope
   for companions (#173). A grep of `src` finds no summon code.
6. **Dispelling and countering.** Dispel Magic, Counterspell (a reaction to a
   creature beginning a cast, so monsters must cast), Remove Curse, Greater
   Restoration, Dispel Evil and Good. These need a per-target registry of
   ongoing spells and curses.
7. **New states and conditions.** Ethereal (Blink); banished (Banishment);
   sealed (Resilient Sphere); polymorphed others (Polymorph); Haste's extra
   action and lethargy; Slow's action limits; Confusion's behavior table;
   Exhaustion and Petrified (Greater Restoration removes them, and Tireless
   lowers Exhaustion; the grep finds neither); Stunned (Stunning Strike);
   Evasion.
8. **Resurrection** (kept by SCOPE-2, #175; the grep finds no code):
   Revivify within 1 minute (a combat use), Raise Dead (-4 to D20 Tests,
   recovering 1 per Long Rest), Reincarnate (UNSURE); Death Ward and Aura of
   Life as 0-HP protection.
9. **Long buffs that outlast a fight.** Death Ward (8 h), Stoneskin (Conc 1 h),
   Protection from Energy (Conc 1 h), Freedom of Movement (1 h), Fire Shield
   (10 min) and Contagion (up to 7 days). CLASS-2 currently ends Concentration
   when combat ends and tracks it in combat only.
10. **More reactions.** Barbarian Retaliation, Rogue Uncanny Dodge, Bard
    Countercharm, Counterspell; Fighter Indomitable and Fiend Dark One's Own
    Luck as post-roll choices. The memory note "no perfect-information
    automation" applies: prompt for them, or follow BARD-1's public-information
    pattern.

<a id="levels-5-10-inventory-features-that-cannot-work-without-systems-the-game-lacks"></a>
#### Features that cannot work without systems the game lacks

- **Mounts.** Paladin **Faithful Steed** (5, free Find Steed): a mount with
  mounted combat (SRD p. 130). SCOPE-1 dropped the mounted Lance rules. The
  steed's Fly Speed needs a level 4+ spell, so it never flies by level 10.
  Phantom Steed (level 3) is also a mount.
- **Flight.** The Fly spell (and Draconic Sorcery always prepares it at 5);
  Druid Wild Shape fly forms from level 8 (p. 42; SCOPE-2 says no fly forms);
  the Dragonborn's Draconic Flight at character level 5 (p. 84). Fly Speeds on
  the Giant Insect (wasp) and Draconic Spirit stat blocks go unused.
- **Movement modes the map lacks.** Monk Acrobatic Movement (9: walls and
  liquids; SCOPE-2 already cuts it); Ranger Roving's Climb and Swim Speeds (6;
  SCOPE-2 keeps only the +10 ft); Gift of the Depths; Water Walk, Water
  Breathing, Tree Stride, Meld into Stone, Gaseous Form, Passwall.
- **Telepathy and remote senses.** Telepathic Bond, Sending, Dream; the Gaze
  of Two Minds invocation; Arcane Eye and Visions of Distant Realms;
  Clairvoyance and Scrying. The Dominate spells' "telepathic link" can be
  treated as plain control.
- **DM-adjudicated features.** Contact Patron (Warlock 9; DM-2 cuts it by
  name), Whispers of the Grave (Speak with Dead), Ascendant Step (Levitate,
  cut by DM-3), Master of Myriad Forms (Alter Self, cut by DM-3) and Investment
  of the Chain Master (Pact of the Chain was removed by DM-1).
- **Cut by an earlier decision.** Wizard Evocation Savant's free spell at each
  new slot level (SCOPE-2), Rogue Supreme Sneak's "Three-Quarters Cover"
  condition (COVER-1 leaves only total cover), Arcane Hand's Grasping Hand
  (grappling dropped) and Interposing Hand (no Half Cover).

<a id="levels-5-10-inventory-open-decisions-this-inventory-surfaces"></a>
#### Open decisions this inventory surfaces

1. **Costly consumed components.** CLASS-11 removed all spell components. That
   makes Revivify (300 gp), Raise Dead (500 gp), Greater Restoration and
   Stoneskin (100 gp each), Glyph of Warding (200 gp) and Magic Circle (100 gp)
   free. Is free resurrection intended?
   Answered by LEVELS-1 (resurrection takes an offering) and COST-1 (the
   others stay free).
2. **Pre-fight buffs.** Should long buffs (Death Ward, Stoneskin, Protection
   from Energy, Freedom of Movement) cast in camp persist into the next fight?
   CLASS-2 ends Concentration at the end of combat.
   Answered by LEVELS-1: long buffs without Concentration last.
3. **Summons and control.** Approve one shared "allied creature takes its turn
   after its caster" system for Giant Insect, Summon Dragon, Animate Objects,
   Animate Dead and Dominate Beast/Person? Or defer some of them?
   Answered by LEVELS-1: one shared system for all of them.
4. **The nine UNSURE spells** (reasons in section 3).
   Answered by LEVELS-1: all nine are kept.
5. **More Expertise** at Rogue 6, Bard 9 and Ranger 9. SCOPE-2 says
   "Expertise … no further work; already implemented Expertise stays" and cuts
   Ranger Deft Explorer's Expertise. Does that cover the new picks?
   Answered by LEVELS-1: the new picks are implemented.
6. **Daylight.** It is cut with Light under DM-3, but it is the counter to
   Darkness (which the game keeps). Keep it for that?
   Answered by LEVELS-1: Daylight is cut; Dispel Magic also ends Darkness.
7. **Slow's 25% spell failure** applies to spells with a Somatic component,
   which CLASS-11 removed. Apply it to every spell, or drop it?
   Answered by LEVELS-1 and LEVELS-5: a Wisdom save instead of the chance.
8. **Banishment** of extraplanar creatures that never return: count them as
   defeated for XP and loot?
   Answered by LEVELS-1.

---


<a id="levels-5-10-inventory-1-shared-progression-for-levels-510"></a>
### 1. Shared progression for levels 5–10

<a id="levels-5-10-inventory-experience-and-proficiency-bonus-character-advancement-table-p-23"></a>
#### Experience and Proficiency Bonus (Character Advancement table, p. 23)

| Level | XP | Proficiency Bonus | Change |
| ---: | ---: | ---: | --- |
| 4 | 2,700 | +2 | (current cap) |
| 5 | 6,500 | +3 | PB rises |
| 6 | 14,000 | +3 | |
| 7 | 23,000 | +3 | |
| 8 | 34,000 | +3 | |
| 9 | 48,000 | +4 | PB rises |
| 10 | 64,000 | +4 | |

Fixed Hit Points per level (p. 23): Barbarian 7, Fighter/Paladin/Ranger 6,
Bard/Cleric/Druid/Monk/Rogue/Warlock 5, Sorcerer/Wizard 4, each + Con modifier.
A Constitution modifier increase raises maximum HP by 1 per level reached
(p. 23).

<a id="levels-5-10-inventory-full-casters-bard-cleric-druid-sorcerer-wizard"></a>
#### Full casters: Bard, Cleric, Druid, Sorcerer, Wizard

The five class tables are identical for slots (Bard p. 31, Cleric p. 36,
Druid p. 41, Sorcerer p. 65, Wizard p. 77).

| Level | 1st | 2nd | 3rd | 4th | 5th | New spell level |
| ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 5 | 4 | 3 | 2 | — | — | **3rd** |
| 6 | 4 | 3 | 3 | — | — | |
| 7 | 4 | 3 | 3 | 1 | — | **4th** |
| 8 | 4 | 3 | 3 | 2 | — | |
| 9 | 4 | 3 | 3 | 3 | 1 | **5th** |
| 10 | 4 | 3 | 3 | 3 | 2 | |

Sorcerer **Creating Spell Slots** (p. 66): a level 3 slot costs 5 Sorcery
Points (minimum Sorcerer level 5), level 4 costs 6 (level 7), level 5 costs 7
(level 9). No slot above level 5 can be created. Wizard Arcane Recovery
(p. 78) and Land Druid Natural Recovery (p. 46) recover combined levels up to
half the class level (round up), with no slot of level 6+. At level 10 that is
5 levels, so a level 5 slot can now be recovered.

<a id="levels-5-10-inventory-half-casters-paladin-p-53-and-ranger-p-58"></a>
#### Half casters: Paladin (p. 53) and Ranger (p. 58)

| Level | 1st | 2nd | 3rd | New spell level |
| ---: | ---: | ---: | ---: | --- |
| 5 | 4 | 2 | — | **2nd** |
| 6 | 4 | 2 | — | |
| 7 | 4 | 3 | — | |
| 8 | 4 | 3 | — | |
| 9 | 4 | 3 | 2 | **3rd** |
| 10 | 4 | 3 | 2 | |

New level 2 spells at 5 found only on these lists: **Find Steed** and
**Shining Smite** (Paladin). SPELL-INVENTORY.md already defers both "until
Paladin level 5".

<a id="levels-5-10-inventory-warlock-pact-magic-p-71"></a>
#### Warlock Pact Magic (p. 71)

| Level | Pact slots | Slot level | New spell level |
| ---: | ---: | ---: | --- |
| 5 | 2 | 3 | **3rd** |
| 6 | 2 | 3 | |
| 7 | 2 | 4 | **4th** |
| 8 | 2 | 4 | |
| 9 | 2 | 5 | **5th** |
| 10 | 2 | 5 | |

All Pact slots share one level, and lower spells are cast at that level
(p. 71). Slots recover on a Short or Long Rest. Magical Cunning (level 2)
restores up to half the maximum (round up), which is 1 slot.

<a id="levels-5-10-inventory-other-level-510-effects-shared-across-classes"></a>
#### Other level 5–10 effects shared across classes

- **Cantrip upgrades at character level 5** (each cantrip's "Cantrip
  Upgrade"): damage dice double (for example Acid Splash p. 107, Fire Bolt
  p. 132), and Eldritch Blast gains a second beam (p. 127). Next step at 11.
- **Ability Score Improvement** (General feat, p. 87): +2 to one score or +1
  to two, maximum 20. It is repeatable. Each class's ASI says "or another
  feat of your choice for which you qualify". The other SRD feats are the
  Origin feats (Alert, Magic Initiate, Savage Attacker, Skilled), Grappler
  (General, dropped by SCOPE-2) and the Fighting Style feats (with the
  Fighting Style feature). Epic Boons need level 19.
- **Species at character level 5** (pp. 84–86; not class features, listed for
  completeness): Dragonborn Breath Weapon 2d10 and Draconic Flight; Goliath
  Large Form (SCOPE-2 cuts it); the level 5 lineage/legacy spells: High Elf
  Misty Step, Wood Elf Pass without Trace (cut by DM-3), Drow Darkness (Drow
  not offered, DROW-1), Abyssal Tiefling Hold Person, Chthonic Ray of
  Enfeeblement, Infernal Darkness.

---


<a id="levels-5-10-inventory-2-class-and-subclass-features-at-levels-510"></a>
### 2. Class and subclass features at levels 5–10

"Choice" marks a feature where the player picks. "SCOPE-2" and similar tags
point to existing repo decisions that already affect the feature.

<a id="levels-5-10-inventory-barbarian-table-p-28--path-of-the-berserker-p-30"></a>
#### Barbarian (table p. 28) — Path of the Berserker (p. 30)

| Lvl | Feature | What it does | Page | Choice |
| ---: | --- | --- | ---: | --- |
| 5 | Extra Attack | Two attacks per Attack action. | 29 | |
| 5 | Fast Movement | +10 ft Speed without Heavy armor. | 29 | |
| 6 | Mindless Rage (Berserker) | Immune to Charmed and Frightened while raging; entering Rage ends them. | 30 | |
| 7 | Feral Instinct | Advantage on Initiative. | 29 | |
| 7 | Instinctive Pounce | Move up to half Speed as part of the Bonus Action that starts Rage. | 29 | |
| 8 | Ability Score Improvement | ASI feat or another feat. | 29 | Choice |
| 9 | Brutal Strike | With Reckless Attack, give up Advantage on one Strength attack: on a hit, +1d10 and either Forceful Blow (push 15 ft, then you may follow half your Speed without provoking) or Hamstring Blow (-15 ft Speed until your next turn). | 29–30 | Choice per use |
| 10 | Retaliation (Berserker) | Reaction: one melee attack against a creature within 5 ft that damaged you. | 30 | |

Table changes (p. 28): Rages 3 at 5, 4 from 6; Rage Damage +3 from 9; Weapon
Mastery kinds 4 at 10.

<a id="levels-5-10-inventory-bard-table-p-31--college-of-lore-p-35"></a>
#### Bard (table p. 31) — College of Lore (p. 35)

| Lvl | Feature | What it does | Page | Choice |
| ---: | --- | --- | ---: | --- |
| 5 | Font of Inspiration | Bardic Inspiration recovers on a Short or Long Rest; spend a spell slot (no action) to regain one use. | 32 | |
| 5 | Bardic die d8 | The die becomes a d8 (d10 at 10). | 32 | |
| 6 | Magical Discoveries (Lore) | Learn two spells from the Cleric, Druid or Wizard lists (cantrip or castable level), always prepared; swap one per Bard level. | 35 | Choice |
| 7 | Countercharm | Reaction: when you or a creature within 30 ft fails a save against Charmed or Frightened, it rerolls with Advantage. | 33 | |
| 8 | Ability Score Improvement | ASI feat or another feat. | 32 | Choice |
| 9 | Expertise | Expertise in two more skill proficiencies. | 32 | Choice |
| 10 | Magical Secrets | Each new prepared spell (and any replacement) may come from the Bard, Cleric, Druid or Wizard lists. | 33 | Choice |

Counts (p. 31): cantrips 3 (5–9), 4 at 10. Prepared spells 9, 10, 11, 12, 14,
15 (levels 5–10). Bard prepared spells change one per level gained (p. 32).

<a id="levels-5-10-inventory-cleric-table-p-36--life-domain-p-40"></a>
#### Cleric (table p. 36) — Life Domain (p. 40)

| Lvl | Feature | What it does | Page | Choice |
| ---: | --- | --- | ---: | --- |
| 5 | Sear Undead | Turn Undead also deals Radiant damage of (Wis modifier, min 1)d8 to each Undead that fails; the turn effect continues. | 37 | |
| 5 | Life Domain Spells | Always prepared: Mass Healing Word, Revivify. | 40 | |
| 6 | Blessed Healer (Life) | After a slot-cast spell heals others, you regain 2 + slot level HP. | 40 | |
| 7 | Blessed Strikes | Choose Divine Strike (once per turn +1d8 Necrotic or Radiant on a weapon hit) or Potent Spellcasting (+Wis modifier to Cleric cantrip damage). | 38 | Choice |
| 7 | Divine Spark 2d8 | Channel Divinity's Divine Spark rolls 2d8. | 37 | |
| 7 | Life Domain Spells | Always prepared: Aura of Life, Death Ward. | 40 | |
| 8 | Ability Score Improvement | ASI feat or another feat. | 37 | Choice |
| 9 | Life Domain Spells | Always prepared: Greater Restoration, Mass Cure Wounds. | 40 | |
| 10 | Divine Intervention | Magic action: cast any Cleric spell of level 5 or lower that is not a Reaction, without a slot or Material components; once per Long Rest. | 38 | Choice per use |

Counts (p. 36): Channel Divinity uses 2 at 5, 3 from 6. Cantrips 4 (5–9), 5 at
10. Prepared 9, 10, 11, 12, 14, 15. SPARK-1 (Radiant only) applies to the 2d8
Spark. Divine Intervention lists may include cut spells, so offer only kept
ones.

<a id="levels-5-10-inventory-druid-table-p-41--circle-of-the-land-p-46"></a>
#### Druid (table p. 41) — Circle of the Land (p. 46)

| Lvl | Feature | What it does | Page | Choice |
| ---: | --- | --- | ---: | --- |
| 5 | Wild Resurgence | Once per turn with no Wild Shape left, spend a slot to gain one use; once per Long Rest, spend a use to gain a level 1 slot. | 43 | |
| 5 | Circle Spells | Arid: Fireball. Polar: Sleet Storm. Temperate: Lightning Bolt. Tropical: Stinking Cloud. | 46 | Land chosen each Long Rest |
| 6 | Natural Recovery (Land) | Once per Long Rest, cast one prepared Circle spell without a slot; on a Short Rest recover slots totaling half Druid level (round up), none level 6+. | 46 | |
| 7 | Elemental Fury | Choose Potent Spellcasting (+Wis modifier to Druid cantrip damage) or Primal Strike (once per turn +1d8 Cold/Fire/Lightning/Thunder on a weapon or Beast-form hit). | 43 | Choice |
| 7 | Circle Spells | Arid: Blight. Polar: Ice Storm. Temperate: Freedom of Movement. Tropical: Polymorph. | 46 | |
| 8 | Ability Score Improvement | ASI feat or another feat. | 43 | Choice |
| 8 | Wild Shape forms | 8 known forms, maximum CR 1, Fly Speed allowed. | 42 | Choice |
| 9 | Circle Spells | Arid: Wall of Stone. Polar: Cone of Cold. Temperate: Tree Stride. Tropical: Insect Plague. | 46 | |
| 10 | Nature's Ward (Land) | Immune to Poisoned; Resistance by current land: Fire (arid), Cold (polar), Lightning (temperate), Poison (tropical). | 46 | |
| 10 | Land's Aid 3d6 | Land's Aid damage and healing rise to 3d6. | 46 | |

Counts (p. 41): Wild Shape uses 2 at 5, 3 from 6. Cantrips 3 (5–9), 4 at 10.
Prepared 9, 10, 11, 12, 14, 15. Repo notes: CLASS-10 limits forms to beasts
with combat art, SCOPE-2 says no fly forms, and WILD-1 ends forms with the
fight. Level 8's CR 1 and fly forms need art and a ruling.

<a id="levels-5-10-inventory-fighter-table-p-47--champion-p-49"></a>
#### Fighter (table p. 47) — Champion (p. 49)

| Lvl | Feature | What it does | Page | Choice |
| ---: | --- | --- | ---: | --- |
| 5 | Extra Attack | Two attacks per Attack action. | 48 | |
| 5 | Tactical Shift | When Second Wind is used as a Bonus Action, move up to half Speed without provoking. | 48 | |
| 6 | Ability Score Improvement | ASI feat or another feat (Fighter-only extra at 6). | 48 | Choice |
| 7 | Additional Fighting Style (Champion) | A second Fighting Style feat. | 49 | Choice |
| 8 | Ability Score Improvement | ASI feat or another feat. | 48 | Choice |
| 9 | Indomitable (one use) | Reroll a failed save with a bonus equal to Fighter level; once per Long Rest. | 48 | Choice per use |
| 9 | Tactical Master | On an attack with a mastered weapon, swap its mastery for Push, Sap or Slow. | 48 | Choice per use |
| 10 | Heroic Warrior (Champion) | In combat, gain Heroic Inspiration at the start of your turn if you lack it. | 49 | |

Counts (p. 47): Second Wind uses 3 (5–9), 4 at 10. Weapon Mastery kinds 4
(5–9), 5 at 10. Two Extra Attacks comes at 11. HEROIC-1's automatic use rule
would apply to Heroic Warrior.

<a id="levels-5-10-inventory-monk-table-p-50--warrior-of-the-open-hand-p-52"></a>
#### Monk (table p. 50) — Warrior of the Open Hand (p. 52)

| Lvl | Feature | What it does | Page | Choice |
| ---: | --- | --- | ---: | --- |
| 5 | Extra Attack | Two attacks per Attack action. | 51 | |
| 5 | Stunning Strike | Once per turn on a Monk weapon or Unarmed hit, 1 Focus: Con save or Stunned until your next turn; on a success, Speed halved and the next attack against it has Advantage. | 51 | Choice per use |
| 6 | Empowered Strikes | Unarmed Strikes may deal Force damage. | 51 | |
| 6 | Wholeness of Body (Open Hand) | Bonus Action: heal Martial Arts die + Wis modifier (min 1); uses = Wis modifier (min 1) per Long Rest. | 52 | |
| 7 | Evasion | Dex-save-for-half effects: no damage on success, half on failure (not while Incapacitated). | 51 | |
| 8 | Ability Score Improvement | ASI feat or another feat. | 51 | Choice |
| 9 | Acrobatic Movement | Move along vertical surfaces and across liquids without armor or shield. | 51 | |
| 10 | Heightened Focus | Flurry of Blows makes 3 strikes; Patient Defense with Focus grants Temporary HP of two Martial Arts dice; Step of the Wind with Focus can carry a willing adjacent creature. | 51–52 | |
| 10 | Self-Restoration | End Charmed, Frightened or Poisoned on yourself at the end of each turn; no Exhaustion from lack of food or drink. | 52 | |

Counts (p. 50): Martial Arts die 1d8 (5–10). Focus Points 5–10 (equal to
level). Unarmored Movement +10 ft at 5, +15 ft at 6–9, +20 ft at 10. The Open
Hand's next feature is at 11. SCOPE-2 already cuts Acrobatic Movement (wall
and water running).

<a id="levels-5-10-inventory-paladin-table-p-53--oath-of-devotion-p-56"></a>
#### Paladin (table p. 53) — Oath of Devotion (p. 56)

| Lvl | Feature | What it does | Page | Choice |
| ---: | --- | --- | ---: | --- |
| 5 | Extra Attack | Two attacks per Attack action. | 55 | |
| 5 | Faithful Steed | Find Steed always prepared; one free cast per Long Rest. | 55 | |
| 5 | Oath of Devotion Spells | Always prepared: Aid, Zone of Truth (Zone of Truth cut by DM-1). | 56 | |
| 6 | Aura of Protection | 10-ft emanation: you and allies add your Cha modifier (min +1) to saves; inactive while you are Incapacitated; one aura per creature. | 55 | |
| 7 | Aura of Devotion (Devotion) | You and allies in the aura are immune to Charmed. | 56 | |
| 8 | Ability Score Improvement | ASI feat or another feat. | 55 | Choice |
| 9 | Abjure Foes | Magic action, 1 Channel Divinity: up to Cha modifier (min 1) creatures within 60 ft, Wis save or Frightened for 1 min or until damaged; while Frightened they can only move, act or take a Bonus Action. | 55 | Targets |
| 9 | Oath of Devotion Spells | Always prepared: Beacon of Hope, Dispel Magic. | 56 | |
| 10 | Aura of Courage | You and allies in the aura are immune to Frightened. | 55 | |

Counts (p. 53): Channel Divinity 2 (5–10). Prepared spells 6, 6, 7, 7, 9, 9.
Weapon Mastery stays 2 kinds (p. 54). Find Steed (level 2 Conjuration,
p. 130) summons an Otherworldly Steed (AC 10 + 1 per spell level, HP 5 + 10
per spell level, Fly only with a level 4+ spell, slam 1d8 + spell level). It
is a controlled mount under the mounted combat rules.

<a id="levels-5-10-inventory-ranger-table-p-58--hunter-p-61"></a>
#### Ranger (table p. 58) — Hunter (p. 61)

| Lvl | Feature | What it does | Page | Choice |
| ---: | --- | --- | ---: | --- |
| 5 | Extra Attack | Two attacks per Attack action. | 59 | |
| 6 | Roving | +10 ft Speed without Heavy armor; Climb and Swim Speeds equal to Speed. | 59 | |
| 7 | Defensive Tactics (Hunter) | Choose Escape the Horde (Opportunity Attacks against you have Disadvantage) or Multiattack Defense (a creature that hits you has Disadvantage on its other attacks against you this turn); swap on a rest. | 61 | Choice |
| 8 | Ability Score Improvement | ASI feat or another feat. | 59 | Choice |
| 9 | Expertise | Expertise in two skills. | 59 | Choice |
| 10 | Tireless | Magic action: 1d8 + Wis modifier Temporary HP, uses = Wis modifier (min 1) per Long Rest; each Short Rest lowers Exhaustion by 1. | 59 | |

Counts (p. 58): Favored Enemy (free Hunter's Mark casts) 3 at 5–8, 4 at 9–10.
Prepared 6, 6, 7, 7, 9, 9. Weapon Mastery stays 2. SCOPE-2 already keeps only
Tireless from the exploration half and cuts climb and swim speeds. Hunter has
no always-prepared spells. Superior Hunter's Prey comes at 11.

<a id="levels-5-10-inventory-rogue-table-p-62--thief-p-64"></a>
#### Rogue (table p. 62) — Thief (p. 64)

| Lvl | Feature | What it does | Page | Choice |
| ---: | --- | --- | ---: | --- |
| 5 | Cunning Strike | When dealing Sneak Attack, forgo dice for an effect: Poison (1d6; needs a Poisoner's Kit; Con save or Poisoned 1 min), Trip (1d6; Dex save or Prone), Withdraw (1d6; move half Speed without provoking). Save DC 8 + Dex + PB. | 63 | Choice per use |
| 5 | Uncanny Dodge | Reaction: halve the damage of an attack that hits you, from an attacker you can see. | 63 | |
| 6 | Expertise | Expertise in two more skills. | 61 | Choice |
| 7 | Evasion | As the Monk's. | 63 | |
| 7 | Reliable Talent | Treat a d20 of 9 or lower as 10 on proficient checks. | 63 | |
| 8 | Ability Score Improvement | ASI feat or another feat. | 63 | Choice |
| 9 | Supreme Sneak (Thief) | New Cunning Strike, Stealth Attack (1d6): attacking does not end Hide's Invisible if you end the turn behind Three-Quarters or Total Cover. | 64 | |
| 10 | Ability Score Improvement | Rogue-only extra ASI at 10. | 63 | Choice |

Counts (p. 62): Sneak Attack 3d6 (5–6), 4d6 (7–8), 5d6 (9–10). Repo notes:
AUTO-1 applies Sneak Attack automatically, but Cunning Strike needs a choice
at that moment. DM-1 removed tools, which matters for Poison's Poisoner's Kit.
COVER-1 leaves only Total Cover for Supreme Sneak. Use Magic Device comes at 13.

<a id="levels-5-10-inventory-sorcerer-table-p-65--draconic-sorcery-pp-6970"></a>
#### Sorcerer (table p. 65) — Draconic Sorcery (pp. 69–70)

| Lvl | Feature | What it does | Page | Choice |
| ---: | --- | --- | ---: | --- |
| 5 | Sorcerous Restoration | On a Short Rest regain Sorcery Points up to half Sorcerer level (round down); once per Long Rest. | 66 | |
| 5 | Draconic Spells | Always prepared: Fear, Fly. | 70 | |
| 6 | Elemental Affinity (Draconic) | Choose Acid, Cold, Fire, Lightning or Poison: Resistance to it, and add Cha modifier to one damage roll of spells of that type. | 70 | Choice |
| 7 | Sorcery Incarnate | With no Innate Sorcery uses left, activate it for 2 Sorcery Points; while it is active, use up to two Metamagic options per spell. | 66 | |
| 7 | Draconic Spells | Always prepared: Arcane Eye, Charm Monster. | 70 | |
| 8 | Ability Score Improvement | ASI feat or another feat. | 66 | Choice |
| 9 | Draconic Spells | Always prepared: Legend Lore, Summon Dragon. | 70 | |
| 10 | Metamagic | Two more Metamagic options. | 66 | Choice |

Counts (p. 65): Sorcery Points 5–10 (equal to level). Cantrips 5 (5–9), 6 at
10. Prepared 9, 10, 11, 12, 14, 15. Metamagic options (pp. 66–67): Careful,
Distant, Empowered, Extended, Heightened, Quickened, Seeking, Subtle, Transmuted,
Twinned. Subtle is no longer offered (CLASS-11). Note: Draconic grants Fly,
Arcane Eye and Legend Lore, which this inventory proposes to cut (Legend Lore
is cut by DM-2), so levels 5, 7 and 9 would each grant only one usable spell.

<a id="levels-5-10-inventory-warlock-table-p-71--fiend-patron-p-76"></a>
#### Warlock (table p. 71) — Fiend Patron (p. 76)

| Lvl | Feature | What it does | Page | Choice |
| ---: | --- | --- | ---: | --- |
| 5 | Invocations 3 → 5 | Two new invocations; level 5+ prerequisites open (below). | 71–74 | Choice |
| 5 | Fiend Spells | Always prepared: Fireball, Stinking Cloud. | 76 | |
| 6 | Dark One's Own Luck (Fiend) | Add 1d10 to an ability check or save after seeing the roll; uses = Cha modifier (min 1) per Long Rest; once per roll. | 76 | Choice per use |
| 7 | Invocations 6 | One new invocation; level 7+ prerequisites open. | 71 | Choice |
| 7 | Fiend Spells | Always prepared: Fire Shield, Wall of Fire. | 76 | |
| 8 | Ability Score Improvement | ASI feat or another feat. | 72 | Choice |
| 9 | Contact Patron | Contact Other Plane always prepared; once per Long Rest free, auto-success on its save. | 72 | |
| 9 | Invocations 7 | One new invocation; level 9+ prerequisites open. | 71 | Choice |
| 9 | Fiend Spells | Always prepared: Geas, Insect Plague. | 76 | |
| 10 | Fiendish Resilience (Fiend) | On each Short or Long Rest choose a damage type other than Force; Resistance to it. | 76 | Choice |

Counts (p. 71): invocations 5, 5, 6, 6, 7, 7; cantrips 3 (5–9), 4 at 10;
prepared 6, 7, 8, 9, 10, 10. Contact Patron is cut by DM-2.

New invocation prerequisites in levels 5–10 (pp. 72–74):

| Invocation | Prereq | Effect | Note |
| --- | --- | --- | --- |
| Ascendant Step | 5 | Levitate on self at will | Levitate cut by DM-3, so this goes too |
| Eldritch Smite | 5, Pact of the Blade | Once per turn on a pact weapon hit, spend a Pact slot: +1d8 Force +1d8 per slot level, and Prone if Huge or smaller | KEEP candidate |
| Gaze of Two Minds | 5 | Perceive through a willing touched creature's senses | Remote senses; cut candidate |
| Gift of the Depths | 5 | Breathe underwater, Swim Speed, one free Water Breathing | Cut candidate |
| Investment of the Chain Master | 5, Pact of the Chain | Familiar upgrades | Pact of the Chain removed by DM-1 |
| Master of Myriad Forms | 5 | Alter Self at will | Alter Self cut by DM-3 |
| One with Shadows | 5 | Invisibility on self in Dim Light or Darkness | Cut by LEVELS-5: battle maps have no dark areas (LIGHT-1) |
| Thirsting Blade | 5, Pact of the Blade | Extra Attack with the pact weapon | KEEP candidate |
| Whispers of the Grave | 7 | Speak with Dead at will | Speak with Dead cut by DM-2 |
| Gift of the Protectors | 9, Pact of the Tome | Names on a page; the first named creature dropped to 0 HP (not killed outright) goes to 1 HP instead, once per Long Rest | KEEP candidate (TOME-1: book not modeled) |
| Lifedrinker | 9, Pact of the Blade | Once per turn on a pact weapon hit, +1d6 Necrotic/Psychic/Radiant and may spend a Hit Die to heal | KEEP candidate |
| Visions of Distant Realms | 9 | Arcane Eye at will | Arcane Eye proposed CUT |

<a id="levels-5-10-inventory-wizard-table-p-77--evoker-p-82"></a>
#### Wizard (table p. 77) — Evoker (p. 82)

| Lvl | Feature | What it does | Page | Choice |
| ---: | --- | --- | ---: | --- |
| 5 | Memorize Spell | On a Short Rest, swap one prepared level 1+ spell for another from the spellbook. | 79 | Choice |
| 5, 7, 9 | Evocation Savant (Evoker, recurring) | On gaining a new slot level, add one Evocation spell of that level to the spellbook free. | 82 | Choice (SCOPE-2 cut) |
| 6 | Sculpt Spells (Evoker) | On an Evocation spell, choose 1 + spell level visible creatures: they auto-succeed and take no damage instead of half. | 82 | Targets |
| 8 | Ability Score Improvement | ASI feat or another feat. | 79 | Choice |
| 10 | Empowered Evocation (Evoker) | Add Int modifier to one damage roll of a Wizard Evocation spell. | 82 | |

Counts (p. 77): cantrips 4 (5–9), 5 at 10. Prepared 9, 10, 11, 12, 14, 15.
Spellbook gains two Wizard spells per level, of a level the Wizard has slots
for (p. 78). SCOPE-2 keeps Sculpt Spells and Potent Cantrip and cuts
Evocation Savant. Sculpt Spells works like ADAPT-1's Careful Spell
(protected allies chosen for the player).

---


<a id="levels-5-10-inventory-3-spells-of-levels-35"></a>
### 3. Spells of levels 3–5

Lists: B Bard, C Cleric, D Druid, P Paladin, R Ranger, S Sorcerer, K Warlock,
W Wizard (the same letters SPELL-INVENTORY.md uses). "Feature routes" are
always-prepared grants at levels 5–10 with the character level, including
off-list grants (for example, Land Druids get Fireball and Lightning Bolt;
Devotion Paladins get Beacon of Hope). Bard Magical Secrets (10) and Lore
Magical Discoveries (6) open every Cleric, Druid and Wizard spell to Bards
and add no new names. "Conc" is Concentration. Summaries are paraphrased;
read the page before implementing.

Triage key: **KEEP** = resolvable in combat, camp or exploration as the game
stands or with the systems in the summary. **CUT** = needs a DM or a mechanic
the game lacks, using DM-1/DM-2/DM-3 categories. **UNSURE** = a real use
exists but depends on a design decision.

<a id="levels-5-10-inventory-level-3-spells-earliest-character-level-5"></a>
#### Level 3 spells (earliest character level: 5)

| Spell | p. | Lists | Feature routes | Summary | Triage | Reason / notes |
| --- | ---: | --- | --- | --- | --- | --- |
| Animate Dead | 108 | C, W | — | 1-minute cast: a Small/Medium Humanoid corpse or bones rises as a Zombie or Skeleton you command with a Bonus Action for 24 h; recasting keeps up to 4 under control; +2 undead per slot above 3. | **UNSURE** | Needs corpses on the map, controlled undead that persist between fights (companions, #173) and a 1-minute cast. |
| Beacon of Hope | 112 | C | Devotion 9 | Conc 1 min: any number of creatures within 30 ft get Advantage on Wisdom saves and Death Saving Throws, and all healing they receive is maximized. | **KEEP** | — |
| Bestow Curse | 112 | B, C, W | — | Touch, Wis save; Conc 1 min: one curse of the caster's choice (Disadvantage on one ability's checks and saves; Disadvantage on attacks against the caster; Wis save each turn or Dodge; +1d8 Necrotic from the caster's hits). Higher slots lengthen it and drop Concentration. | **KEEP** | — |
| Blink | 113 | S, W | — | 1 min: at the end of each of the caster's turns roll 1d6; on 4-6 the caster is on the Ethereal Plane (cannot affect or be affected) until the start of its next turn, then returns within 10 ft. | **KEEP** | Ethereal can be modeled as 'off the board' for a round. |
| Call Lightning | 114 | D | — | Conc 10 min: storm cloud overhead; a bolt hits a point within 120 ft, Dex save for 3d10 Lightning within 5 ft (half on success); repeat each turn as a Magic action. +1d10 if cast outdoors in a storm; +1d10 per slot above 3. | **KEEP** | The cloud 'above yourself' indoors and the storm bonus need a ruling (ignore weather). |
| Clairvoyance | 115 | B, C, S, W | — | 10-minute cast: invisible sensor up to 1 mile away for seeing or hearing a location. | **CUT** | Named in DM-2; remote scouting. |
| Conjure Animals | 117 | D, R | — | Conc 10 min: an intangible Large pack of spirit animals that moves 30 ft when the caster moves; creatures within 10 ft of it make a Dex save once per turn or take 3d10 Slashing; caster has Advantage on Str saves near it. +1d10 per slot above 3. | **KEEP** | A movable damage zone, not a creature. |
| Counterspell | 120 | S, K, W | — | Reaction when a creature within 60 ft casts: it makes a Con save or the spell fails (its slot is not spent). | **KEEP** | Needs monster casters and a 'casting begins' reaction window (#41). |
| Create Food and Water | 120 | C, P | — | 10-minute cast: 45 lb of food and 30 gallons of water. | **CUT** | No food or water needs; DM-1 cut Create or Destroy Water and Purify Food and Drink. |
| Daylight | 122 | C, D, P, R, S | — | 1 h: 60-ft-radius sphere (or emanation from an object) of sunlight; dispels overlapping Darkness of level 3 or lower. | **CUT** | Light and darkness (DM-3 cut Light and Continual Flame). Flag: ending Darkness is its one combat effect. |
| Dispel Magic | 124 | B, C, D, P, R, S, K, W | Devotion 9 | Ends every spell of level 3 or lower on one creature, object or effect within 120 ft; higher spells need a spellcasting check (DC 10 + level); a higher slot auto-ends spells up to its level. | **KEEP** | Needs a registry of ongoing spells per target. |
| Fear | 130 | B, S, K, W | Draconic 5 | Conc 1 min, 30-ft cone, Wis save: Frightened, drops what it holds, Dashes away by the safest route; saves again only when out of line of sight. | **KEEP** | Flight AI exists (Dissonant Whispers); the dropped item conflicts with SIMPLIFY-1. |
| Fireball | 131 | S, W | Land (arid) 5, Fiend 5 | 20-ft-radius sphere within 150 ft: Dex save, 8d6 Fire (half on success); +1d6 per slot above 3. | **KEEP** | — |
| Fly | 133 | S, K, W | Draconic 5 | Conc 10 min, touch: Fly Speed 60 ft and hover; falls when it ends; +1 target per slot above 3. | **CUT** | Flight and falling are not modeled (DM-3 falling; SCOPE-2 no fly forms). Note Draconic Sorcery always prepares it at 5. |
| Gaseous Form | 134 | S, K, W | — | Conc 1 h: willing creature becomes mist: Fly 10 ft, Resistance to B/P/S, Advantage on Str/Dex/Con saves, cannot attack, cast or handle objects; slips through cracks. | **CUT** | Exploration movement and flight; little combat use. |
| Glyph of Warding | 136 | B, C, W | — | 1-hour cast (200 gp consumed): an inscribed trap that, when its trigger is met, explodes for 5d8 (20-ft radius, Dex half) or releases a stored spell of level 3 or lower. | **CUT** | Traps and set-up triggers (DM-3). |
| Haste | 139 | S, W | — | Conc 1 min: Speed doubled, +2 AC, Advantage on Dex saves, one extra action (one attack, Dash, Disengage, Hide or Utilize); when it ends the target is Incapacitated with Speed 0 for a turn. | **KEEP** | — |
| Hypnotic Pattern | 141 | B, S, K, W | — | Conc 1 min, 30-ft cube within 120 ft, Wis save: Charmed, Incapacitated and Speed 0; ends on damage or when someone shakes the creature awake (action). | **KEEP** | — |
| Lightning Bolt | 144 | S, W | Land (temperate) 5 | 100-ft by 5-ft Line: Dex save, 8d6 Lightning (half on success); +1d6 per slot above 3. | **KEEP** | — |
| Magic Circle | 145 | C, P, K, W | — | 1-minute cast (100 gp consumed), 1 h: 10-ft-radius cylinder against chosen Celestials, Elementals, Fey, Fiends or Undead: they cannot enter nonmagically, have Disadvantage attacking into it and cannot charm, frighten or possess those inside; can be reversed into a prison. | **UNSURE** | Combat-resolvable, but a 1-minute cast needs pre-fight casting or ten rounds. |
| Major Image | 147 | B, S, K, W | — | Conc 10 min: a convincing moving illusion up to a 20-ft cube. | **CUT** | Named in DM-2. |
| Mass Healing Word | 148 | B, C | Life 5 | Bonus Action: up to six creatures within 60 ft regain 2d4 + modifier HP; +1d4 per slot above 3. | **KEEP** | — |
| Meld into Stone | 148 | C, D, R | — | 8 h: caster merges into stone, undetectable; damage to the stone expels it with Force damage. | **CUT** | Exploration hiding; stone surfaces are not modeled. |
| Nondetection | 151 | B, R, W | — | 8 h: a creature, place or object cannot be targeted by Divination or scrying sensors. | **CUT** | Nothing in the game scries. |
| Phantom Steed | 152 | W | — | 1-minute cast, 1 h: a quasi-real riding horse (Speed 100 ft, 13 miles per hour); ends if it takes damage. | **CUT** | Mounts and overland travel speed. |
| Plant Growth | 153 | B, D, R | — | Overgrowth (action): plants in a 100-ft-radius area cost 4 ft of movement per 1 ft. Enrichment (8 h): crops in a half-mile radius yield double for a year. | **UNSURE** | Overgrowth is a combat terrain effect but needs plants marked on battle maps; Enrichment is cut. |
| Protection from Energy | 157 | C, D, R, S, W | — | Conc 1 h, touch: Resistance to one of Acid, Cold, Fire, Lightning or Thunder. | **KEEP** | — |
| Remove Curse | 158 | C, P, K, W | — | Touch: ends all curses on a creature or object; breaks Attunement to a cursed item. | **KEEP** | Needs curses to track (Bestow Curse, monster curses); cursed items are unsupported (SHOP-1). |
| Revivify | 159 | C, D, P, R | Life 5 | Touch (300 gp diamond consumed): a creature dead no longer than 1 minute returns with 1 HP. | **KEEP** | Resurrection is kept (SCOPE-2, #175). CLASS-11 removed components, so the diamond cost needs a decision. |
| Sending | 161 | B, C, W | — | A 25-word message to a known creature at any distance, with a reply. | **CUT** | Named in DM-2. |
| Sleet Storm | 163 | D, S, W | Land (polar) 5 | Conc 1 min, 20-ft-radius cylinder: Heavily Obscured, Difficult Terrain, flames doused; entering or starting a turn there: Dex save or Prone and lose Concentration. | **KEEP** | — |
| Slow | 163 | B, S, W | — | Conc 1 min, up to six creatures in a 40-ft cube, Wis save: half Speed, -2 AC and Dex saves, no Reactions, action or Bonus Action (not both), one attack, 25% failure on Somatic spells; resave each turn. | **KEEP** | CLASS-11 removed Somatic components, so the 25% clause needs a ruling. |
| Speak with Dead | 164 | B, C, W | — | A corpse answers up to five questions. | **CUT** | Named in DM-2. |
| Speak with Plants | 164 | B, D, R | — | 10 min: question plants about the last day; toggle plant Difficult Terrain in a 30-ft emanation. | **CUT** | Talking to plants (like Speak with Animals, DM-1); the terrain toggle has little use. |
| Spirit Guardians | 164 | C | — | Conc 10 min, 15-ft emanation moving with the caster: other creatures' Speed halved; Wis save once per turn on entering/ending a turn there: 3d8 Radiant (Necrotic if evil), half on success; +1d8 per slot above 3. | **KEEP** | Needs a moving aura with triggers. |
| Stinking Cloud | 165 | B, S, W | Land (tropical) 5, Fiend 5 | Conc 1 min, 20-ft-radius sphere within 90 ft, Heavily Obscured; starting a turn inside: Con save or Poisoned and no action or Bonus Action that turn. | **KEEP** | — |
| Tiny Hut | 169 | B, W | — | 1-minute cast, 8 h: 10-ft dome nobody else can enter; spells of level 3 or lower cannot pass; comfortable inside. | **UNSURE** | Could make a camp rest uninterruptible, a design call; ritual casting is gone (DM-1), so it costs a slot. |
| Tongues | 169 | B, C, S, K, W | — | 1 h: target understands and is understood in any language. | **CUT** | Named in DM-2. |
| Vampiric Touch | 171 | S, K, W | — | Conc 1 min: melee spell attack for 3d6 Necrotic, caster heals half; repeat as a Magic action each turn; +1d6 per slot above 3. | **KEEP** | — |
| Water Breathing | 173 | D, R, S, W | Gift of the Depths invocation | 24 h: up to ten creatures breathe underwater. | **CUT** | No underwater play. |
| Water Walk | 173 | C, D, R, S | — | 1 h: up to ten creatures walk on liquids. | **CUT** | No liquid surfaces. |
| Wind Wall | 174 | D, R | — | Conc 1 min: wall up to 50 ft long, 15 ft high; Str save for 4d8 Bludgeoning when it appears; ordinary arrows and bolts through it miss; blocks gases and small fliers. | **KEEP** | Needs wall geometry and line-crossing tests for missiles. |

<a id="levels-5-10-inventory-level-4-spells-earliest-character-level-7"></a>
#### Level 4 spells (earliest character level: 7)

| Spell | p. | Lists | Feature routes | Summary | Triage | Reason / notes |
| --- | ---: | --- | --- | --- | --- | --- |
| Arcane Eye | 110 | W | Draconic 7; Visions of Distant Realms invocation (Warlock 9) | Conc 1 h: invisible scouting eye with 30-ft Darkvision, moved 30 ft per Bonus Action. | **CUT** | Scouting; the map has no hidden areas to reveal. |
| Aura of Life | 111 | C, P | Life 7 | Conc 10 min, 30-ft emanation: allies resist Necrotic and their HP maximum cannot be reduced; an ally at 0 HP starting its turn there regains 1 HP. | **KEEP** | — |
| Banishment | 112 | C, P, S, K, W | — | Conc 1 min, Cha save: target goes to a harmless demiplane (Incapacitated, gone); an extraplanar target does not come back if the spell lasts 1 minute; +1 target per slot above 4. | **KEEP** | Decide XP and loot for a creature that never returns. |
| Black Tentacles | 113 | W | — | Conc 1 min, 20-ft square: Difficult Terrain; Str save on cast, entering or ending a turn there: 3d6 Bludgeoning and Restrained; escape with Athletics vs DC. | **KEEP** | — |
| Blight | 113 | D, S, K, W | Land (arid) 7 | Con save, 8d8 Necrotic (half on success); Plant creatures fail; can wither a plant. | **KEEP** | — |
| Charm Monster | 114 | B, D, S, K, W | Draconic 7 | 1 h: any creature, Wis save (Advantage if fighting) or Charmed and Friendly until harmed; +1 target per slot above 4. | **KEEP** | Same handling as Charm Person, which the game has. |
| Compulsion | 117 | B | — | Conc 1 min: chosen creatures within 30 ft, Wis save or Charmed; a Bonus Action sets a direction they must move by the safest route, then they resave. | **KEEP** | — |
| Confusion | 117 | B, D, S, W | — | Conc 1 min, 10-ft-radius sphere, Wis save: no Bonus Actions or Reactions; d10 each turn: wander, do nothing, attack a random creature in reach, or act normally; resave each turn. | **KEEP** | — |
| Conjure Minor Elementals | 118 | D, W | — | Conc 10 min, 15-ft emanation: the caster's attacks against creatures in it deal +2d8 Acid/Cold/Fire/Lightning; Difficult Terrain for enemies; +1d8 per slot above 4. | **KEEP** | — |
| Conjure Woodland Beings | 118 | D, R | — | Conc 10 min, 10-ft emanation: Wis save once per turn for 5d8 Force (half on success); Disengage as a Bonus Action; +1d8 per slot above 4. | **KEEP** | — |
| Control Water | 119 | C, D, W | — | Conc 10 min: flood, part, redirect or whirlpool water in a 100-ft cube. | **CUT** | Bodies of water and vehicles are not modeled. |
| Death Ward | 122 | C, P | Life 7 | 8 h, touch: the first drop to 0 HP becomes 1 HP instead; also negates one instant-death effect. | **KEEP** | Needs buffs that last across fights. |
| Dimension Door | 123 | B, S, K, W | — | Teleport up to 500 ft, optionally with one willing adjacent creature; 4d6 Force and failure if the space is occupied. | **KEEP** | Combat use like Misty Step; teleporting through dungeon walls on the exploration map is a separate call. |
| Divination | 125 | C, D, W | — | Ask a deity one question about the next 7 days. | **CUT** | Named in DM-2. |
| Dominate Beast | 125 | D, R, S | — | Conc 1 min: a Beast, Wis save (Advantage if fighting) or Charmed; the caster commands it each turn; resave on damage. | **KEEP** | Needs player control of an enemy creature. |
| Fabricate | 129 | W | — | 10-minute cast: turns raw materials into finished objects. | **CUT** | Crafting needs a DM. |
| Faithful Hound | 129 | W | — | 8 h: an invisible, invulnerable watchdog; barks at intruders; at the start of each of the caster's turns bites one enemy within 5 ft (Dex save, 4d8 Force); a Magic action moves it 30 ft. | **UNSURE** | The biting half fits combat; the guard-dog half needs camp-interruption rules. |
| Fire Shield | 132 | D, S, W | Fiend 7 | 10 min: Resistance to Cold (warm) or Fire (chill); creatures within 5 ft that hit the caster in melee take 2d8 Fire or Cold. | **KEEP** | — |
| Freedom of Movement | 134 | B, C, D, R | Land (temperate) 7 | 1 h, touch: ignores Difficult Terrain; magic cannot reduce its Speed or Paralyze or Restrain it; escapes nonmagical restraints and grapples for 5 ft of movement; Swim Speed. | **KEEP** | Grapple and swim parts are moot (SCOPE-2). |
| Giant Insect | 135 | D | — | Conc 10 min: summons a giant centipede, spider or wasp ally (stat block scales with slot) that acts after the caster on its commands. | **KEEP** | Summon (SCOPE-2 keeps spells that create creatures); the wasp's Fly Speed goes unused. |
| Greater Invisibility | 137 | B, S, W | — | Conc 1 min, touch: Invisible for the duration (attacking does not end it). | **KEEP** | — |
| Guardian of Faith | 137 | C | — | 8 h: an invulnerable Large guardian; enemies that move within 10 ft of it or start a turn there make a Dex save for 20 Radiant (half); it vanishes after dealing 60 damage. | **KEEP** | — |
| Hallucinatory Terrain | 139 | B, D, K, W | — | 10-minute cast: natural terrain in a 150-ft cube looks like other terrain. | **CUT** | Named in DM-2. |
| Ice Storm | 141 | D, S, W | Land (polar) 7 | 20-ft-radius cylinder within 300 ft: Dex save, 2d10 Bludgeoning + 4d6 Cold (half); Difficult Terrain until the end of the caster's next turn. | **KEEP** | — |
| Locate Creature | 145 | B, C, D, P, R, W | — | Conc 1 h: sense the direction of a known creature or kind within 1,000 ft. | **CUT** | Exploration tracking; nothing to act on. |
| Phantasmal Killer | 152 | B, W | — | Conc 1 min: Wis save, 4d10 Psychic and Disadvantage on checks and attacks; repeats the damage on each failed end-of-turn save. | **KEEP** | — |
| Polymorph | 153 | B, D, S, W | Land (tropical) 7 | Conc 1 h: Wis save or a creature becomes a Beast of CR no higher than its own, with Temporary HP equal to the Beast's HP; cannot speak or cast. | **KEEP** | Reuse the Wild Shape form set (CLASS-10) for forms with combat art. |
| Private Sanctum | 156 | W | — | 10-minute cast, 24 h: an area blocks sound, sight, divination, teleportation and planar travel. | **CUT** | Nothing to act on. |
| Resilient Sphere | 158 | W | — | Conc 1 min: Dex save or a Large or smaller creature is sealed in an invulnerable sphere nothing passes through; it can roll the sphere at half Speed. | **KEEP** | — |
| Secret Chest | 160 | W | — | Hides a 5,000 gp chest on the Ethereal Plane, recallable at will. | **CUT** | Inventory storage; nothing to act on. |
| Stone Shape | 165 | C, D, W | — | Reshape stone up to 5 ft (open a passage, seal a door). | **CUT** | Map editing in exploration. |
| Stoneskin | 165 | D, R, S, W | — | Conc 1 h, touch (100 gp consumed): Resistance to Bludgeoning, Piercing and Slashing. | **KEEP** | — |
| Vitriolic Sphere | 172 | S, W | — | 20-ft-radius sphere within 150 ft: Dex save, 10d4 Acid now and 5d4 at the end of the next turn on a failure, half the initial damage on success; +2d4 per slot above 4. | **KEEP** | — |
| Wall of Fire | 172 | D, S, W | Fiend 7 | Conc 1 min: 60-ft opaque wall or 20-ft ring; Dex save 5d8 Fire when it appears; the chosen side burns creatures that end a turn within 10 ft or enter it (5d8). | **KEEP** | Needs wall geometry with a damaging side. |

<a id="levels-5-10-inventory-level-5-spells-earliest-character-level-9"></a>
#### Level 5 spells (earliest character level: 9)

| Spell | p. | Lists | Feature routes | Summary | Triage | Reason / notes |
| --- | ---: | --- | --- | --- | --- | --- |
| Animate Objects | 108 | B, S, W | — | Conc 1 min: animate nonmagical loose objects (count = spellcasting modifier) into Construct allies (AC 15, 10/20/40 HP, Slam) commanded by Bonus Action. | **UNSURE** | Battle maps have no loose objects; otherwise a summon. |
| Antilife Shell | 109 | D | — | Conc 1 h, 10-ft emanation: creatures other than Constructs and Undead cannot pass or reach through it; ends if the caster pushes it onto them. | **KEEP** | Very strong with adjacent-only melee (MELEE-1). |
| Arcane Hand | 110 | S, W | — | Conc 1 min: a Large force hand (AC 20, HP = caster's maximum); Bonus Action to move 60 ft and punch (5d8 Force), shove, grapple-and-crush (4d6 + mod) or give Half Cover. | **KEEP** | Fist and shove fit; grappling is dropped (SCOPE-2) and Half Cover does not exist (COVER-1). |
| Awaken | 111 | B, D | — | 8-hour cast (1,000 gp agate): a Beast or plant gains Intelligence 10 and speech. | **CUT** | Creates a narrative NPC. |
| Cloudkill | 116 | S, W | — | Conc 10 min, 20-ft-radius poison fog, Heavily Obscured, drifts 10 ft away from the caster each turn: Con save once per turn, 5d8 Poison (half); +1d8 per slot above 5. | **KEEP** | — |
| Commune | 116 | C | — | Three yes/no questions to a deity. | **CUT** | Named in DM-2. |
| Commune with Nature | 116 | D, R | — | Learn three facts about the land within 3 miles. | **CUT** | Exploration knowledge from the GM. |
| Cone of Cold | 117 | D, S, W | Land (polar) 9 | 60-ft cone: Con save, 8d8 Cold (half); +1d8 per slot above 5. | **KEEP** | — |
| Conjure Elemental | 118 | D, W | — | Conc 10 min: an intangible Large elemental spirit; a creature entering its space or starting a turn within 5 ft makes a Dex save or takes 8d8 and is Restrained, then 4d8 each turn until it saves. | **KEEP** | — |
| Contact Other Plane | 119 | K, W | Contact Patron (Warlock 9) | DC 15 Int save, then five one-word answers from an otherworldly entity; failure: 6d6 Psychic and Incapacitated until a Long Rest. | **CUT** | Named in DM-2 (Contact Patron goes with it). |
| Contagion | 119 | C, D | — | Touch, Con save: 11d8 Necrotic and Poisoned with Disadvantage on one ability's saves; three successes end it, three failures make it last 7 days. | **KEEP** | Effect outlasts the fight. |
| Creation | 121 | S, W | — | 1-minute cast: a temporary shadow-stuff object up to a 5-ft cube. | **CUT** | Object creation needs a DM. |
| Dispel Evil and Good | 124 | C, P | — | Conc 1 min: Celestials, Elementals, Fey, Fiends and Undead have Disadvantage attacking the caster; end it to free a creature from their charm, fear or possession, or to send one home (Cha save). | **KEEP** | — |
| Dominate Person | 126 | B, S, W | — | Conc 1 min: a Humanoid, Wis save (Advantage if fighting) or Charmed and commanded by the caster; resave on damage. | **KEEP** | Needs player control of an enemy creature. |
| Dream | 126 | B, K, W | — | 8 h: message a sleeping creature in a dream; can ruin its rest and deal 3d6 Psychic. | **CUT** | Named in DM-2. |
| Flame Strike | 132 | C | — | 10-ft-radius, 40-ft-high cylinder: Dex save, 5d6 Fire + 5d6 Radiant (half); +1d6 each per slot above 5. | **KEEP** | — |
| Geas | 135 | B, C, D, P, W | Fiend 9 | 30 days: Charmed into obeying a command; 5d10 Psychic for defiance. | **CUT** | Named in DM-2. |
| Greater Restoration | 137 | B, C, D, P, R | Life 9 | Touch (100 gp consumed): removes one of 1 Exhaustion level, Charmed or Petrified, a curse, an ability score reduction or an HP maximum reduction. | **KEEP** | Exhaustion and Petrified are not modeled yet. |
| Hallow | 138 | C | — | 24-hour cast (1,000 gp): a permanent 60-ft ward against chosen creature types plus one extra effect. | **CUT** | Location ward set up over a day; campaign-site magic. |
| Hold Monster | 140 | B, S, K, W | — | Conc 1 min: any creature, Wis save or Paralyzed, resave each turn; +1 target per slot above 5. | **KEEP** | — |
| Insect Plague | 143 | C, D, S | Land (tropical) 9, Fiend 9 | Conc 10 min, 20-ft-radius swarm within 300 ft: Lightly Obscured, Difficult Terrain; Con save on appearing/entering/ending a turn, 4d10 Piercing (half); +1d10 per slot above 5. | **KEEP** | — |
| Legend Lore | 144 | B, C, W | Draconic 9 | Learn lore about a famous person, place or object. | **CUT** | Named in DM-2. |
| Mass Cure Wounds | 147 | B, C, D | Life 9 | Up to six creatures in a 30-ft-radius sphere regain 5d8 + modifier HP; +1d8 per slot above 5. | **KEEP** | — |
| Mislead | 150 | B, K, W | — | Conc 1 h: the caster becomes Invisible (until it attacks, deals damage or casts) and gets a movable illusory double it can see and hear through. | **UNSURE** | The invisibility works; the decoy needs monsters that can be fooled (HIDE-1: monsters never guess). |
| Modify Memory | 150 | B, W | — | Conc 1 min: rewrite a creature's memory of a recent event. | **CUT** | Named in DM-2. |
| Passwall | 151 | W | — | 1 h: a 5 by 8 by 20 ft passage through wood, plaster or stone. | **CUT** | Exploration map editing. |
| Planar Binding | 152 | B, C, D, K, W | — | 1-hour cast (1,000 gp): binds a Celestial, Elemental, Fey or Fiend to service for 24 h. | **CUT** | Open-ended service of a summoned outsider. |
| Raise Dead | 157 | B, C, P | — | 1-hour cast (500 gp diamond): a creature dead no longer than 10 days returns with 1 HP and a -4 penalty to D20 Tests that drops by 1 per Long Rest. | **KEEP** | Resurrection is kept (#175); a camp/temple spell. Component cost: see CLASS-11 note. |
| Reincarnate | 158 | D | — | 1-hour cast (1,000 gp): a dead Humanoid (no longer than 10 days) returns in a new body of a random species (d10 table). | **UNSURE** | Resurrection is kept, but a mid-campaign species change (traits, portrait) is a design call. |
| Scrying | 160 | B, C, D, K, W | — | 10-minute cast: watch a creature or place through a sensor. | **CUT** | Named in DM-2. |
| Seeming | 160 | B, S, W | — | 8 h: change the appearance of chosen creatures. | **CUT** | Named in DM-2. |
| Summon Dragon | 166 | W | Draconic 9 | Conc 1 h (500 gp focus): a Draconic Spirit ally (AC 14 + level, 50+ HP, Rend attacks, 30-ft cone breath) that acts after the caster; the caster shares one of its resistances. | **KEEP** | Summon; its Fly Speed goes unused. |
| Telekinesis | 167 | S, W | — | Conc 10 min, Magic action each turn: Str save or move a Huge or smaller creature 30 ft and Restrain it until the next turn (lifted creatures fall); or move and manipulate objects. | **UNSURE** | A horizontal shove plus Restrained fits; lifting, falling and object use do not. |
| Telepathic Bond | 168 | B, W | — | 1 h: up to eight creatures share telepathic speech. | **CUT** | Communication; nothing to act on. |
| Teleportation Circle | 168 | B, S, K, W | — | 1-minute cast: a portal to a permanent circle whose sigils the caster knows. | **CUT** | Needs permanent circles in the campaign; travel the DM controls. |
| Tree Stride | 170 | D, R | Land (temperate) 9 | Conc 1 min: step into a tree and out of another of the same kind within 500 ft. | **CUT** | Needs trees on maps; exploration movement. |
| Wall of Force | 172 | W | — | Conc 10 min: an invisible, indestructible wall, dome or globe (ten 10-ft panels) nothing passes through; immune to Dispel Magic. | **KEEP** | Needs wall geometry; can split an encounter. |
| Wall of Stone | 173 | D, S, W | Land (arid) 9 | Conc 10 min: ten 10-ft stone panels (AC 15, 30 HP per inch); permanent after full Concentration; can bridge chasms. | **KEEP** | The combat wall fits; permanence and bridging are exploration. |

<a id="levels-5-10-inventory-always-prepared-and-free-spells-from-features-levels-510"></a>
#### Always-prepared and free spells from features, levels 5–10

| Source | Lvl | Spells (spell level) | Page | Proposed status |
| --- | ---: | --- | ---: | --- |
| Life Domain | 5 | Mass Healing Word (3), Revivify (3) | 40 | both KEEP |
| Life Domain | 7 | Aura of Life (4), Death Ward (4) | 40 | both KEEP |
| Life Domain | 9 | Greater Restoration (5), Mass Cure Wounds (5) | 40 | both KEEP |
| Land: arid | 5 / 7 / 9 | Fireball (3) / Blight (4) / Wall of Stone (5) | 46 | KEEP / KEEP / KEEP |
| Land: polar | 5 / 7 / 9 | Sleet Storm (3) / Ice Storm (4) / Cone of Cold (5) | 46 | KEEP / KEEP / KEEP |
| Land: temperate | 5 / 7 / 9 | Lightning Bolt (3) / Freedom of Movement (4) / Tree Stride (5) | 46 | KEEP / KEEP / CUT |
| Land: tropical | 5 / 7 / 9 | Stinking Cloud (3) / Polymorph (4) / Insect Plague (5) | 46 | KEEP / KEEP / KEEP |
| Oath of Devotion | 5 | Aid (2), Zone of Truth (2) | 56 | Aid kept; Zone of Truth cut (DM-1) |
| Oath of Devotion | 9 | Beacon of Hope (3), Dispel Magic (3) | 56 | both KEEP |
| Paladin Faithful Steed | 5 | Find Steed (2), one free cast per Long Rest | 55 | Needs mounts and summons (see summary) |
| Draconic Sorcery | 5 | Fear (3), Fly (3) | 70 | KEEP / CUT |
| Draconic Sorcery | 7 | Arcane Eye (4), Charm Monster (4) | 70 | CUT / KEEP |
| Draconic Sorcery | 9 | Legend Lore (5), Summon Dragon (5) | 70 | CUT (DM-2) / KEEP |
| Fiend Patron | 5 | Fireball (3), Stinking Cloud (3) | 76 | both KEEP |
| Fiend Patron | 7 | Fire Shield (4), Wall of Fire (4) | 76 | both KEEP |
| Fiend Patron | 9 | Geas (5), Insect Plague (5) | 76 | CUT (DM-2) / KEEP |
| Warlock Contact Patron | 9 | Contact Other Plane (5), free once per Long Rest | 72 | CUT (DM-2 names it) |
| Lore Magical Discoveries | 6 | Two chosen Cleric/Druid/Wizard spells (cantrip to level 3 at Bard 6) | 35 | Choice among kept spells |
| Bard Magical Secrets | 10 | New prepared spells may come from Cleric/Druid/Wizard lists | 33 | Choice among kept spells |
| Cleric Divine Intervention | 10 | Any Cleric spell of level 5 or lower, free, once per Long Rest | 38 | Offer kept spells only |
| Invocations (Warlock 5–9) | 5–9 | Levitate, Alter Self, Invisibility, Water Breathing, Speak with Dead, Arcane Eye (at will or free) | 72–74 | See the invocation table in section 2 |

<a id="levels-5-10-inventory-cross-checks-done"></a>
#### Cross-checks done

- Union of the eight printed class lists at levels 3–5: 114 names (42/34/38).
  Count of level 3–5 spell-description headers on pp. 107–175: 114. Every
  description's class tag matches the printed tables (Blight, Animate Dead and
  ten others were checked by hand from a column-cropped extraction because
  the reading-order extraction mixed their columns).
- The Paladin level 3 list (p. 56) is printed with six spells (Create Food and
  Water, Daylight, Dispel Magic, Magic Circle, Remove Curse, Revivify). It is
  confirmed complete in the layout text, not a column split. The Ranger level
  3 list (p. 60) has twelve.
- Text-extraction caveat: on p. 120 the reading-order text mixes Create Food
  and Water with Control Weather. The summary above uses only the Create Food
  and Water sentences. The Reincarnate table (p. 158) did not extract in
  reading order, so it was read from the layout text: 1 roll again,
  2 Dragonborn, 3 Dwarf, 4 Elf, 5 Gnome, 6 Goliath, 7 Halfling, 8 Human,
  9 Orc, 10 Tiefling.


<a id="levels-5-10-inventory-attribution"></a>
### Attribution

This work includes material from the System Reference Document 5.2.1 ("SRD
5.2.1") by Wizards of the Coast LLC, available at
https://www.dndbeyond.com/srd. The SRD 5.2.1 is licensed under the Creative
Commons Attribution 4.0 International License, available at
https://creativecommons.org/licenses/by/4.0/legalcode.

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#levels-5-10-inventory).

<a id="levels-11-15-inventory"></a>
## Levels eleven through fifteen

Planning inventory for raising the cap from level 10 to level 15 for the twelve
SRD classes and their twelve SRD subclasses: Berserker, Lore, Life, Land,
Champion, Open Hand, Devotion, Hunter, Thief, Draconic, Fiend and Evoker (the
same set as the [levels 5–10 inventory](SRD-CONTENT-REFERENCE.md#levels-5-10-inventory)). Level 15
is SCOPE-1's rules-library target. This file is a factual extract plus a
proposed triage. The triage and feature notes are proposals; the decisions
are recorded in [SRD-DECISIONS](SRD-DECISIONS.md), where
[LEVELS-2](SRD-DECISIONS.md#levels-2-2026-10-15-level-cap-15) and
[LEVELS-3](SRD-DECISIONS.md#levels-3-2026-10-15-the-open-decisions-of-levels-1115)
settled them: every UNSURE spell is kept but Clone, which is cut. Every kept
spell and feature is implemented
([final reconciliation](SRD-COVERAGE.md#final-reconciliation-185)).

**Sources.** [SRD 5.2.1](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf), extracted with `pdftotext` in reading order and
with `-layout`. Page numbers are the printed footer numbers, which match the
PDF page numbers (checked as in the 5–10 inventory). Class tables were read
from the layout text; features and spell entries from the reading-order text,
with headers the reading order mixed re-read from the layout text (see
"Cross-checks done"). Repo context: `docs/SRD-DECISIONS.md` (SCOPE-1, SCOPE-2,
DM-1, DM-2, DM-3, LEVELS-1, CAP-1, CLASS-2, CLASS-5, CLASS-8, CLASS-11,
COVER-1, DEAF-1, WILD-1, BARD-1, HEROIC-1, ADAPT-1, PUSH-1, FLEE-1) and the
levels 5–10 inventory, at `0f1c5aa9`.

**Feature note key.** **Existing** = works with a system the game has, or one
the approved levels 5–10 plan builds (LEVELS-1). **New system** = needs
something neither has. **Cut candidate** = nothing to act on under a named
earlier decision.

**Already decided upstream (no new approval needed):**

- DM-2 cuts four of these spells by name: Find the Path (level 6), Programmed
  Illusion (6), Magnificent Mansion (7) and Mirage Arcane (7). That is 4 of
  the 21 proposed cuts.
- DM-3 removed Suggestion; Mass Suggestion goes with it.
- LEVELS-1 rulings carry over: summoned and controlled creatures act right
  after their caster under player control; long buffs without Concentration
  last into later fights; a banished extraplanar creature counts as defeated;
  fallen enemies' corpses exist only during the fight; 1-minute casts can be
  made in a fight over 10 rounds (Magic Circle); Revivify and Raise Dead cost
  an offering of 300 gp × level; Indomitable is used without asking.
- CAP-1 (2026-10-14) limits the campaign to the original Training Hall:
  Fighter, Barbarian, Paladin and Ranger stop at 8; Rogue, Bard and Monk at 9;
  Cleric, Druid, Wizard, Sorcerer and Warlock at 6. LEVELS-2 (2026-10-15)
  raises the cap to 15 for every class and replaces CAP-1's limits with one
  for every class (open decision 1, answered).

---


<a id="levels-11-15-inventory-summary"></a>
### Summary

<a id="levels-11-15-inventory-spell-counts-levels-68"></a>
#### Spell counts (levels 6–8)

SRD 5.2.1 has **68** spells of levels 6–8 (31 + 20 + 17), and every one is on
at least one of the six full-caster or Warlock lists. Paladin and Ranger get
none: their spell levels stop at 4 by level 15. The full casters reach level 6
slots at 11, level 7 at 13 and level 8 at 15, one slot each. The Warlock never
gets Pact slots above level 5; it casts levels 6, 7 and 8 only through Mystic
Arcanum (one chosen spell per level, once per Long Rest), at the same class
levels. The class-list union matches the spell-description headers exactly.

| Spell level | KEEP | CUT | UNSURE | Total |
| --- | ---: | ---: | ---: | ---: |
| 6 | 18 | 10 | 3 | 31 |
| 7 | 10 | 7 | 3 | 20 |
| 8 | 11 | 4 | 2 | 17 |
| **All** | **39** | **21** | **8** | **68** |

UNSURE (8): Contingency, Magic Jar, Word of Recall (level 6); Reverse Gravity,
Simulacrum, Teleport (level 7); Clone, Tsunami (level 8).

Half casters at 11–15: Paladin and Ranger gain level 4 spells at 13, all
already triaged in the 5–10 inventory (section 3).

<a id="levels-11-15-inventory-feature-counts"></a>
#### Feature counts

Section 2 lists **52** feature rows across levels 11–15: 30 named class and
subclass features (Mystic Arcanum takes three rows), 13 Ability Score
Improvements (every class at 12, Fighter also at 14), four scaling steps
(Bardic die d12, Divine Spark 3d8, Land's Aid 4d6, Indomitable two uses), one
always-prepared spell grant (Devotion 13) and two invocation-count rows.

| Proposed note | Rows |
| --- | ---: |
| Existing | 49 |
| New system | 1 (Use Magic Device) |
| Cut candidate | 2 (Smite of Protection, Dragon Wings) |

One Existing row, Nature's Sanctuary, loses its Half Cover half to COVER-1.

<a id="levels-11-15-inventory-biggest-new-systems-needed"></a>
#### Biggest new systems needed

1. **Progression plumbing.** XP to 165,000; Proficiency Bonus +5 at 13,
   reaching every derived number; spell slots of levels 6–8 and upcasting into
   them; Mystic Arcanum as a per-spell free cast (free casts are kept by
   SCOPE-2, #200); an ASI or feat at 12 (Fighter also 14); the third cantrip
   step at character level 11 (Fire Bolt 3d10 p. 132, Eldritch Blast three
   beams p. 127, Sacred Flame 3d8, Dragonborn Breath Weapon 3d10 p. 84); three
   attacks per Attack action (Fighter 11, Devouring Blade invocation).
2. **Taking creatures off the board.** Maze, Forcecage (box), Hurl Through
   Hell, Divine Word's sending home, Prismatic Spray's violet ray. All can
   reuse the Banishment state the 5–10 work builds (gone, Incapacitated,
   returns to its space or the nearest free one).
3. **Antimagic and spell filters.** Antimagic Field (a moving zone that
   suppresses spells, Magic actions and ongoing effects), Globe of
   Invulnerability (blocks spells of level 5 or lower cast from outside). Both
   need 5–10's per-target registry of ongoing spells (Dispel Magic) and matter
   only against monster casters.
4. **Hit-Point thresholds and lasting harm.** Divine Word and Power Word Stun
   read the target's current HP; Petrified (Flesh to Stone, Prismatic Spray's
   indigo ray); Harm's HP-maximum reduction; Befuddlement's spell lock for 30
   days (ended by Heal or Greater Restoration); Disintegrate's dust, which
   only level 9 magic can revive (open decision 4).
5. **Larger and stranger areas.** Fire Storm (up to ten contiguous 10-ft
   cubes the caster arranges), Wall of Ice (panels with AC and HP that leave
   freezing air when broken), Blade Barrier (line or ring), Wall of Thorns
   (4 ft of movement per foot), Incendiary Cloud (drifts 10 ft a turn),
   Conjure Celestial (a pillar that moves with the caster and heals or burns
   each creature), Sunbeam (a line repeated each turn), Earthquake (100-ft
   radius, Prone and lost Concentration each turn), Holy Aura. These extend
   CLASS-5 aiming and 5–10's wall and moving-zone work.
6. **More controlled creatures.** Create Undead (Ghouls; Ghasts or Wights from
   a level 8 slot), Finger of Death's Zombie, Dominate Monster, Simulacrum
   (UNSURE) and Animal Shapes (allies turned into Beasts up to CR 4, which
   needs more beast forms with combat art). The first three use LEVELS-1's
   shared control system.
7. **Class-feature mechanics.** Two Cunning Strike effects on one Sneak
   Attack, plus Daze, Knock Out and Obscure; Staggering and Sundering Blow;
   Advantage after a miss (Studied Attacks); critical hits on 18–20; Radiant
   Strikes; Overchannel; proficiency in all saves (Disciplined Survivor) or
   Wisdom and Charisma saves (Slippery Mind); condition removal through Lay On
   Hands (Restoring Touch); a second Hunter's Mark target each turn (Superior
   Hunter's Prey); a reaction for Resistance (Superior Hunter's Defense).
8. **Magic items.** Use Magic Device (Thief 13: attunement, charges, Spell
   Scrolls) and Antimagic Field's item suppression. The game has no usable
   magic items yet, although the original's treasure generates scrolls and
   wands (`random_treasure.cpp`); Fast Hands and Detect Magic wait for them
   too.
9. **Resurrection, continued** (#175): Resurrection (dead up to a century,
   full HP, −4 to D20 Tests), Regenerate and Heal.

<a id="levels-11-15-inventory-features-that-cannot-work-without-systems-the-game-lacks"></a>
#### Features that cannot work without systems the game lacks

- **Flight.** Sorcerer Dragon Wings (Draconic 14: Fly Speed 60 ft); Wind Walk;
  Find Steed's Fly Speed from a level 4 slot (Paladin 13; the steed is already
  blocked by mounts).
- **Partial cover** (COVER-1). Devotion's Smite of Protection (15) only grants
  Half Cover; Nature's Sanctuary (Land 14) loses its Half Cover half; Blade
  Barrier's Three-Quarters Cover has nothing to act on.
- **Other planes and long-range travel.** Plane Shift, Etherealness, Transport
  via Plants, Demiplane; Teleport and Word of Recall are UNSURE.
- **Weather and falling.** Control Weather; Reverse Gravity (UNSURE) depends on
  falling, which DM-3 left unmodeled.
- **DM-adjudicated.** DM-2 names Find the Path, Programmed Illusion,
  Magnificent Mansion and Mirage Arcane. By the same test: Planar Ally
  (bargaining for service), Glibness (social checks), Mass Suggestion (DM-3's
  Suggestion), Antipathy/Sympathy, Guards and Wards, Forbiddance and Symbol
  (wards and traps set up in advance).
- **Ranges beyond the battlefield.** Improved Elemental Fury's Potent
  Spellcasting adds 300 ft to Druid cantrip range, which likely exceeds every
  battle map (check map sizes).

The numbered open decisions are in section 4.

---


<a id="levels-11-15-inventory-1-shared-progression-for-levels-1115"></a>
### 1. Shared progression for levels 11–15

<a id="levels-11-15-inventory-experience-and-proficiency-bonus-character-advancement-table-p-23"></a>
#### Experience and Proficiency Bonus (Character Advancement table, p. 23)

| Level | XP | Proficiency Bonus | Change |
| ---: | ---: | ---: | --- |
| 10 | 64,000 | +4 | (5–10 cap) |
| 11 | 85,000 | +4 | |
| 12 | 100,000 | +4 | |
| 13 | 120,000 | +5 | PB rises |
| 14 | 140,000 | +5 | |
| 15 | 165,000 | +5 | |

Fixed Hit Points per level are unchanged (p. 23): Barbarian 7,
Fighter/Paladin/Ranger 6, Bard/Cleric/Druid/Monk/Rogue/Warlock 5,
Sorcerer/Wizard 4, each plus the Constitution modifier.

<a id="levels-11-15-inventory-full-casters-bard-cleric-druid-sorcerer-wizard"></a>
#### Full casters: Bard, Cleric, Druid, Sorcerer, Wizard

Identical slot columns on all five tables (Bard p. 31, Cleric p. 36, Druid
p. 41, Sorcerer p. 65, Wizard p. 77). No level 9 slot before 17.

| Level | 1st | 2nd | 3rd | 4th | 5th | 6th | 7th | 8th | New spell level |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 10 | 4 | 3 | 3 | 3 | 2 | — | — | — | |
| 11 | 4 | 3 | 3 | 3 | 2 | 1 | — | — | **6th** |
| 12 | 4 | 3 | 3 | 3 | 2 | 1 | — | — | |
| 13 | 4 | 3 | 3 | 3 | 2 | 1 | 1 | — | **7th** |
| 14 | 4 | 3 | 3 | 3 | 2 | 1 | 1 | — | |
| 15 | 4 | 3 | 3 | 3 | 2 | 1 | 1 | 1 | **8th** |

Slot recovery limits (unchanged rules, new numbers):

- Sorcerer **Creating Spell Slots** (p. 66) still stops at level 5. Converting
  a slot into Sorcery Points works with any slot, so a level 6–8 slot yields
  6–8 points.
- Wizard **Arcane Recovery** (p. 78) and Land **Natural Recovery** (p. 46)
  recover combined levels up to half the class level, rounded up (6, 6, 7, 7,
  8 at levels 11–15), and never a slot of level 6 or higher.
- Bard **Font of Inspiration** (p. 32) can spend any slot, including 6–8.

<a id="levels-11-15-inventory-half-casters-paladin-p-53-and-ranger-p-58"></a>
#### Half casters: Paladin (p. 53) and Ranger (p. 58)

| Level | 1st | 2nd | 3rd | 4th | 5th | New spell level |
| ---: | ---: | ---: | ---: | ---: | ---: | --- |
| 10 | 4 | 3 | 2 | — | — | |
| 11 | 4 | 3 | 3 | — | — | |
| 12 | 4 | 3 | 3 | — | — | |
| 13 | 4 | 3 | 3 | 1 | — | **4th** |
| 14 | 4 | 3 | 3 | 1 | — | |
| 15 | 4 | 3 | 3 | 2 | — | |

Level 5 spells come at 17, outside the cap. A level 4 slot also raises
Divine Smite to 5d8 Radiant (2d8 plus 1d8 per level above 1), and upcasting
Hunter's Mark at 3–4 only lengthens a duration that CLASS-2 already ends with
the fight.

<a id="levels-11-15-inventory-warlock-pact-magic-and-mystic-arcanum-pp-7172"></a>
#### Warlock Pact Magic and Mystic Arcanum (pp. 71–72)

| Level | Pact slots | Slot level | Mystic Arcanum | Invocations |
| ---: | ---: | ---: | --- | ---: |
| 10 | 2 | 5 | — | 7 |
| 11 | 3 | 5 | **level 6 spell** | 7 |
| 12 | 3 | 5 | level 6 | 8 |
| 13 | 3 | 5 | level 6, **level 7 spell** | 8 |
| 14 | 3 | 5 | level 6, 7 | 8 |
| 15 | 3 | 5 | level 6, 7, **level 8 spell** | 9 |

Mystic Arcanum: choose one Warlock spell of the stated level; cast it once
without a slot, regained on a Long Rest; on each Warlock level gained, one
arcanum may be swapped for another of the same level. Magical Cunning
(level 2) restores half the Pact slots rounded up: now 2 of 3.

<a id="levels-11-15-inventory-other-level-1115-effects-shared-across-classes"></a>
#### Other level 11–15 effects shared across classes

- **Cantrip upgrades at character level 11:** the third damage step (for
  example Fire Bolt 3d10, Sacred Flame 3d8) and Eldritch Blast's third beam.
  The next step is at 17.
- **Ability Score Improvement at 12** for every class, plus Fighter 14
  (Fighter p. 48). Rogue's extra one was at 10. Epic Boons need level 19.
- **Species at character level 11:** Dragonborn Breath Weapon rises to 3d10
  (p. 84). No other species trait changes between 11 and 15.

---


<a id="levels-11-15-inventory-2-class-and-subclass-features-at-levels-1115"></a>
### 2. Class and subclass features at levels 11–15

"Choice" marks a feature where the player picks. Tags such as COVER-1 point to
existing repo decisions that affect the feature.

<a id="levels-11-15-inventory-barbarian-table-p-28--path-of-the-berserker-p-30"></a>
#### Barbarian (table p. 28) — Path of the Berserker (p. 30)

| Lvl | Feature | What it does | Page | Choice | Proposed note |
| ---: | --- | --- | ---: | --- | --- |
| 11 | Relentless Rage | Dropping to 0 HP (not killed outright) while raging allows a DC 10 Con save; success sets HP to twice the Barbarian level. Each later use adds 5 to the DC until a Short or Long Rest. | 30 | | **Existing.** A 0-HP intercept like the Orc's Relentless Endurance; automatic, no hidden information. |
| 12 | Ability Score Improvement | ASI feat or another feat. | 29 | Choice | **Existing.** |
| 13 | Improved Brutal Strike | Two more Brutal Strike effects: Staggering Blow (Disadvantage on the target's next save, and no Opportunity Attacks until your next turn) and Sundering Blow (the next attack by someone else against the target gets +5, before your next turn). | 30 | Choice per use | **Existing.** Two more A-cycle options; Sundering needs a one-shot +5 marker on the target. |
| 14 | Intimidating Presence (Berserker) | Bonus Action: chosen creatures in a 30-ft emanation make a Wis save (DC 8 + Str + PB) or are Frightened for 1 minute, resaving each turn. Once per Long Rest, or restore it by spending a Rage use. | 30 | Targets | **Built 2026-10-15** with the game's first Frightened condition (the inventory first said it existed; it did not). |
| 15 | Persistent Rage | Once per Long Rest, regain all Rage uses when rolling Initiative. Rage lasts 10 minutes with no upkeep and ends early only on Unconscious or donning Heavy armor. | 30 | Choice (at Initiative) | **Existing.** Ten minutes outlasts any fight, so only the dropped upkeep matters. Propose automatic use when a Rage use is spent (open decision 7). |

Counts (p. 28): Rages 4 at 11, 5 at 12–15. Rage Damage +3 (rises at 16).
Weapon Mastery 4. Improved Brutal Strike's second step (two effects, 2d10) is
at 17.

<a id="levels-11-15-inventory-bard-table-p-31--college-of-lore-p-35"></a>
#### Bard (table p. 31) — College of Lore (p. 35)

| Lvl | Feature | What it does | Page | Choice | Proposed note |
| ---: | --- | --- | ---: | --- | --- |
| 12 | Ability Score Improvement | ASI feat or another feat. | 32 | Choice | **Existing.** |
| 14 | Peerless Skill (Lore) | After failing an ability check or attack roll, spend a Bardic Inspiration use to add the die to the d20; the use is not spent if the roll still fails. | 35 | Choice per use | **Existing.** Fits BARD-1's automatic pattern: apply it to a failed roll the die could fix (open decision 7). |
| 15 | Bardic die d12 | Bardic Inspiration die becomes a d12. | 32 | | **Existing.** |

Counts (p. 31): no class feature at 11 or 13. Cantrips 4. Prepared spells 16,
16, 17, 17, 18 (levels 11–15). Magical Secrets (10) and Magical Discoveries
(6) now reach level 6–8 spells from the Cleric, Druid and Wizard lists.

<a id="levels-11-15-inventory-cleric-table-p-36--life-domain-p-40"></a>
#### Cleric (table p. 36) — Life Domain (p. 40)

| Lvl | Feature | What it does | Page | Choice | Proposed note |
| ---: | --- | --- | ---: | --- | --- |
| 12 | Ability Score Improvement | ASI feat or another feat. | 37 | Choice | **Existing.** |
| 13 | Divine Spark 3d8 | Channel Divinity's Divine Spark rolls 3d8. | 37 | | **Existing.** SPARK-1 (Radiant only) applies. |
| 14 | Improved Blessed Strikes | Divine Strike rises to 2d8; or Potent Spellcasting also grants Temporary HP of twice the Wis modifier to you or a creature within 60 ft when a Cleric cantrip damages someone. | 38 | Target per use | **Existing.** The Potent half needs a target choice for the Temporary HP (open decision 7). |

Counts (p. 36): Channel Divinity 3. Cantrips 5. Prepared 16, 16, 17, 17, 18.
The Life Domain has no feature and no domain spell at 11–15 (its table ends
at 9; Supreme Healing is at 17). Divine Intervention still casts only spells
of level 5 or lower.

<a id="levels-11-15-inventory-druid-table-p-41--circle-of-the-land-p-46"></a>
#### Druid (table p. 41) — Circle of the Land (p. 46)

| Lvl | Feature | What it does | Page | Choice | Proposed note |
| ---: | --- | --- | ---: | --- | --- |
| 12 | Ability Score Improvement | ASI feat or another feat. | 43 | Choice | **Existing.** |
| 14 | Nature's Sanctuary (Land) | Magic action, one Wild Shape use: a 15-ft cube of spectral trees within 120 ft for 1 minute; you and allies inside have Half Cover, and allies share your current Nature's Ward Resistance. Bonus Action: move it 60 ft. | 46 | Placement | **Existing, half cut.** A movable zone (5–10 auras work); the Half Cover half has nothing to act on (COVER-1); the Resistance half works. |
| 14 | Land's Aid 4d6 | Land's Aid damage and healing rise to 4d6. | 46 | | **Existing.** |
| 15 | Improved Elemental Fury | Primal Strike rises to 2d8; or Potent Spellcasting adds 300 ft to the range of Druid cantrips with a range of 10 ft or more. | 43 | | **Existing.** The range half likely exceeds every battle map. |

Counts (p. 41): no feature at 11 or 13. Wild Shape uses 3; known forms (8)
and maximum CR (1) unchanged since 8. Cantrips 4. Prepared 16, 16, 17, 17,
18. No Circle spells past level 9.

<a id="levels-11-15-inventory-fighter-table-p-47--champion-p-49"></a>
#### Fighter (table p. 47) — Champion (p. 49)

| Lvl | Feature | What it does | Page | Choice | Proposed note |
| ---: | --- | --- | ---: | --- | --- |
| 11 | Two Extra Attacks | Three attacks per Attack action. | 48 | | **Existing.** Extra Attack with a count of 3. |
| 12 | Ability Score Improvement | ASI feat or another feat. | 48 | Choice | **Existing.** |
| 13 | Indomitable (two uses) | Indomitable usable twice per Long Rest. | 48 | | **Existing.** Used without asking (LEVELS-1). |
| 13 | Studied Attacks | After missing a creature with an attack roll, Advantage on your next attack roll against it before the end of your next turn. | 48 | | **Existing.** A small per-target marker. |
| 14 | Ability Score Improvement | Fighter-only extra ASI. | 48 | Choice | **Existing.** |
| 15 | Superior Critical (Champion) | Weapon and Unarmed Strike attack rolls crit on 18–20. | 49 | | **Existing.** Improved Critical's threshold moves from 19 to 18. |

Counts (p. 47): Second Wind 4. Weapon Mastery 5 (6 at 16). Action Surge's
second use is at 17.

<a id="levels-11-15-inventory-monk-table-p-50--warrior-of-the-open-hand-p-52"></a>
#### Monk (table p. 50) — Warrior of the Open Hand (p. 52)

| Lvl | Feature | What it does | Page | Choice | Proposed note |
| ---: | --- | --- | ---: | --- | --- |
| 11 | Fleet Step (Open Hand) | After any Bonus Action other than Step of the Wind, you may also use Step of the Wind right away (still paying its Focus Point). | 52 | Choice per use | **Existing.** Offer Step of the Wind after another Bonus Action. |
| 12 | Ability Score Improvement | ASI feat or another feat. | 51 | Choice | **Existing.** |
| 13 | Deflect Energy | Deflect Attacks works against any damage type, not only Bludgeoning, Piercing and Slashing. | 52 | | **Existing.** Drop the damage-type filter. |
| 14 | Disciplined Survivor | Proficiency in every saving throw; after failing a save, spend 1 Focus Point to reroll it (the new roll stands). | 52 | Choice per use | **Existing.** The reroll is a post-roll resource choice (open decision 7). |
| 15 | Perfect Focus | On rolling Initiative without using Uncanny Metabolism, Focus Points rise to 4 if 3 or fewer. | 52 | | **Existing.** Apply after the existing Initiative offer of Uncanny Metabolism is declined. |

Counts (p. 50): Martial Arts die 1d10 from 11. Focus Points 11–15 (equal to
level). Unarmored Movement +20 ft (11–13), +25 ft (14–15).

<a id="levels-11-15-inventory-paladin-table-p-53--oath-of-devotion-p-56"></a>
#### Paladin (table p. 53) — Oath of Devotion (p. 56)

| Lvl | Feature | What it does | Page | Choice | Proposed note |
| ---: | --- | --- | ---: | --- | --- |
| 11 | Radiant Strikes | Every hit with a melee weapon or Unarmed Strike deals +1d8 Radiant. | 55 | | **Existing.** A passive damage rider. |
| 12 | Ability Score Improvement | ASI feat or another feat. | 55 | Choice | **Existing.** |
| 13 | Oath of Devotion Spells | Always prepared: Freedom of Movement, Guardian of Faith (both level 4; neither is on the Paladin list). | 56 | | **Existing.** Both KEEP in the 5–10 inventory. |
| 14 | Restoring Touch | Lay On Hands can also remove Blinded, Charmed, Deafened, Frightened, Paralyzed or Stunned, at 5 pool points each (not also healing). | 55 | Choice per use | **Existing.** Deafened has no effect in this game (DEAF-1). |
| 15 | Smite of Protection (Devotion) | Casting Divine Smite gives you and allies in your Aura of Protection Half Cover until your next turn. | 56 | | **Cut candidate (COVER-1).** Half Cover does not exist (open decision 5). |

Counts (p. 53): Channel Divinity 3 from 11. Prepared spells 10, 10, 11, 11,
12. Weapon Mastery stays 2. Devotion's next spells (Commune, Flame Strike) are
at 17.

<a id="levels-11-15-inventory-ranger-table-p-58--hunter-p-61"></a>
#### Ranger (table p. 58) — Hunter (p. 61)

| Lvl | Feature | What it does | Page | Choice | Proposed note |
| ---: | --- | --- | ---: | --- | --- |
| 11 | Superior Hunter's Prey (Hunter) | Once per turn, damaging a creature marked by your Hunter's Mark also deals the mark's extra damage to another creature you can see within 30 ft of it. | 61 | Target per use | **Existing.** Needs a second-target choice; ADAPT-1's Horde Breaker shows the pattern (open decision 7). |
| 12 | Ability Score Improvement | ASI feat or another feat. | 59 | Choice | **Existing.** |
| 13 | Relentless Hunter | Damage cannot break your Concentration on Hunter's Mark. | 59 | | **Existing.** |
| 14 | Nature's Veil | Bonus Action: Invisible until the end of your next turn; uses = Wis modifier (min 1) per Long Rest. | 59 | | **Existing.** The Invisible condition exists (Invisibility). |
| 15 | Superior Hunter's Defense (Hunter) | Reaction on taking damage: Resistance to that damage and any more of the same type until the end of the turn. | 61 | Choice per use | **Existing.** React/Decline, like Uncanny Dodge. |

Counts (p. 58): Favored Enemy (free Hunter's Mark casts) 4 at 11–12, 5 at
13–15. Prepared 10, 10, 11, 11, 12. Weapon Mastery stays 2. Hunter has no
always-prepared spells.

<a id="levels-11-15-inventory-rogue-table-p-62--thief-p-64"></a>
#### Rogue (table p. 62) — Thief (p. 64)

| Lvl | Feature | What it does | Page | Choice | Proposed note |
| ---: | --- | --- | ---: | --- | --- |
| 11 | Improved Cunning Strike | Up to two Cunning Strike effects on one Sneak Attack, paying both die costs. | 63 | Choice per use | **Existing.** The A cycle must offer pairs of effects within the Sneak Attack dice. |
| 12 | Ability Score Improvement | ASI feat or another feat. | 63 | Choice | **Existing.** |
| 13 | Use Magic Device (Thief) | Attune up to four items; a 6 on 1d6 saves a used charge; use any Spell Scroll with Intelligence (cantrip and level 1 reliably, higher ones after an Arcana check of DC 10 + spell level, or the scroll is lost). | 64 | | **New system.** Needs magic items, charges and scrolls (SCOPE-2 keeps the feature; open decision 8). |
| 14 | Devious Strikes | New Cunning Strike effects: Daze (2d6; Con save or only one of move, action or Bonus Action next turn), Knock Out (6d6; Con save or Unconscious for 1 minute or until damaged, resaving each turn), Obscure (3d6; Dex save or Blinded until the end of its next turn). | 63 | Choice per use | **Existing.** Daze matches Slow's one-of limit; Unconscious-until-damaged matches Sleep and Eyebite. |
| 15 | Slippery Mind | Proficiency in Wisdom and Charisma saves. | 63 | | **Existing.** |

Counts (p. 62): Sneak Attack 6d6 (11–12), 7d6 (13–14), 8d6 (15). Cunning
Strike save DC stays 8 + Dex + PB. Poison needs a carried Poisoner's Kit
(#233).

<a id="levels-11-15-inventory-sorcerer-table-p-65--draconic-sorcery-p-70"></a>
#### Sorcerer (table p. 65) — Draconic Sorcery (p. 70)

| Lvl | Feature | What it does | Page | Choice | Proposed note |
| ---: | --- | --- | ---: | --- | --- |
| 12 | Ability Score Improvement | ASI feat or another feat. | 66 | Choice | **Existing.** |
| 14 | Dragon Wings (Draconic) | Bonus Action: wings give a Fly Speed of 60 ft for 1 hour; once per Long Rest, or restore it for 3 Sorcery Points. | 70 | | **Cut candidate (flight).** SCOPE-2 allows no fly forms and the 5–10 triage cut Fly (open decision 6). |

Counts (p. 65): no feature at 11, 13 or 15. Sorcery Points 11–15 (equal to
level). Cantrips 6. Prepared 16, 16, 17, 17, 18. No new Metamagic until 17.
Draconic Sorcery grants no spells past level 9.

<a id="levels-11-15-inventory-warlock-table-p-71--fiend-patron-p-76"></a>
#### Warlock (table p. 71) — Fiend Patron (p. 76)

| Lvl | Feature | What it does | Page | Choice | Proposed note |
| ---: | --- | --- | ---: | --- | --- |
| 11 | Mystic Arcanum (level 6) | One level 6 Warlock spell, cast once per Long Rest without a slot. | 72 | Choice | **Existing.** The free-cast pattern (SCOPE-2, #200); needs the level 6 spells. |
| 12 | Ability Score Improvement | ASI feat or another feat. | 72 | Choice | **Existing.** |
| 12 | Invocations 8 | One new invocation; level 12+ prerequisites open (below). | 71 | Choice | **Existing.** |
| 13 | Mystic Arcanum (level 7) | Add one level 7 Warlock spell on the same terms. | 72 | Choice | **Existing.** |
| 14 | Hurl Through Hell (Fiend) | Once per turn on a hit with an attack roll: Cha save or the target vanishes, takes 8d10 Psychic (unless a Fiend) and is Incapacitated until the end of your next turn, then returns to its space or the nearest free one. Once per Long Rest, or restore it by spending a Pact slot. | 76 | Choice per use | **Existing.** Reuses the Banishment state from the 5–10 work. |
| 15 | Mystic Arcanum (level 8) | Add one level 8 Warlock spell on the same terms. | 72 | Choice | **Existing.** |
| 15 | Invocations 9 | One new invocation; level 15+ prerequisites open (below). | 71 | Choice | **Existing.** |

Counts (p. 71): invocations 7, 8, 8, 8, 9; cantrips 4; prepared 11, 11, 12,
12, 13; Pact slots 3 of level 5. The Fiend grants no spells past level 9.

New invocation prerequisites in levels 11–15 (pp. 72–74):

| Invocation | Prereq | Effect | Note |
| --- | --- | --- | --- |
| Devouring Blade | 12, Thirsting Blade | Thirsting Blade's Extra Attack becomes two extra attacks (three in all). | KEEP candidate; same as Two Extra Attacks. |
| Witch Sight | 15 | Truesight 30 ft. | KEEP candidate; extends See Invisibility, which the game has. |

<a id="levels-11-15-inventory-wizard-table-p-77--evoker-p-82"></a>
#### Wizard (table p. 77) — Evoker (p. 82)

| Lvl | Feature | What it does | Page | Choice | Proposed note |
| ---: | --- | --- | ---: | --- | --- |
| 12 | Ability Score Improvement | ASI feat or another feat. | 79 | Choice | **Existing.** |
| 14 | Overchannel (Evoker) | When casting a damaging Wizard spell with a level 1–5 slot, deal maximum damage that turn. Free the first time per Long Rest; each repeat deals 2d12 Necrotic per slot level to you (+1d12 per level for each further repeat), ignoring Resistance and Immunity. | 82 | Choice per use | **Existing.** A cast-time toggle; the self-damage warning comes from public numbers. |

Counts (p. 77): no feature at 11, 13 or 15. Cantrips 5. Prepared 16, 16, 17,
18, 19. The spellbook still gains two Wizard spells per level. Evocation
Savant stays cut (SCOPE-2), so no free level 6–8 Evocation spells.

---


<a id="levels-11-15-inventory-3-spells-of-levels-68"></a>
### 3. Spells of levels 6–8

Lists: B Bard, C Cleric, D Druid, S Sorcerer, K Warlock (Mystic Arcanum
only), W Wizard. No level 6–8 spell is on the Paladin or Ranger list, and no
subclass grants one. Bard Magical Secrets (10) and Lore Magical Discoveries
(6) open every Cleric, Druid and Wizard spell to Bards and add no new names.
"Conc" is Concentration. Summaries are paraphrased; read the page before
implementing.

Triage key, as in the 5–10 inventory: **KEEP** = resolvable in combat, camp
or exploration as the game stands or with the systems in the summary.
**CUT** = needs a DM or a mechanic the game lacks, under DM-1/DM-2/DM-3 or
SCOPE-1/SCOPE-2. **UNSURE** = a real use exists but depends on a design
decision; the question is in the notes.

<a id="levels-11-15-inventory-level-6-spells-castable-at-class-level-11-full-casters-by-slot-warlock-by-mystic-arcanum"></a>
#### Level 6 spells (castable at class level 11: full casters by slot, Warlock by Mystic Arcanum)

| Spell | p. | Lists | Summary | Triage | Reason / notes |
| --- | ---: | --- | --- | --- | --- |
| Blade Barrier | 113 | C | Conc 10 min: a wall of whirling force blades (line up to 100 ft, or a ring 60 ft across; 20 ft high, 5 ft thick), Difficult Terrain with Three-Quarters Cover; a creature in it, entering it or ending its turn there makes a Dex save once per turn for 6d10 Force (half on success). | **KEEP** | Wall geometry (5–10); its cover has nothing to act on (COVER-1). |
| Chain Lightning | 114 | S, W | One target within 150 ft plus up to three others within 30 ft of it, each struck once: Dex save, 10d8 Lightning (half); +1 extra target per slot above 6. | **KEEP** | CLASS-2 target clicks. |
| Circle of Death | 115 | S, K, W | 60-ft-radius sphere within 150 ft: Con save, 8d8 Necrotic (half); +2d8 per slot above 6. | **KEEP** | The 500 gp pearl is not consumed (CLASS-8). |
| Conjure Fey | 118 | D | Conc 10 min: a Medium fey spirit appears and makes a melee spell attack for 3d12 + modifier Psychic, leaving the target Frightened until your next turn; each later turn a Bonus Action teleports it 30 ft and attacks again; +1d12 per slot above 6. | **KEEP** | A movable attacker driven by the caster's Bonus Action, not a creature with its own turn. |
| Contingency | 119 | W | 10-minute cast, 10 days (1,500 gp statuette): stores a self-affecting spell of level 5 or lower with an action cast; it takes effect the first time a trigger you describe occurs. One at a time. | **UNSURE** | The free-text trigger needs a DM. Offer a fixed trigger menu (for example "when I drop to half HP", "when a fight starts"), or cut? |
| Create Undead | 121 | C, K, W | 1-minute cast, at night only: up to three Small or Medium Humanoid corpses within 10 ft become Ghouls you command with a Bonus Action for 24 h; recasting keeps control; a level 8 slot makes five Ghouls or two Ghasts or Wights. | **KEEP** | Follows LEVELS-1's Animate Dead rulings (fight corpses, shared control system, 10-round cast). "Night only" needs the campaign's time of day; how long the undead last is open decision 10. |
| Disintegrate | 124 | S, W | Dex save or 10d6 + 40 Force; a creature reduced to 0 HP turns to dust and only True Resurrection or Wish can revive it; also destroys a nonmagical object or a force creation (such as Wall of Force); +3d6 per slot above 6. | **KEEP** | Monster casters can dust a party member for good under a level 15 cap (open decision 4). |
| Eyebite | 129 | B, S, K, W | Conc 1 min: each turn (Magic action) one creature within 60 ft makes a Wis save or is Asleep (Unconscious until damaged or shaken), Panicked (Frightened, Dashes away) or Sickened (Poisoned); a creature that saves cannot be chosen again. | **KEEP** | The flee AI exists (Fear, Dissonant Whispers). |
| Find the Path | 131 | B, C, D | Concentration up to a day: sense the most direct route to a familiar place. | **CUT** | Named in DM-2. |
| Flesh to Stone | 133 | D, S, W | Conc 1 min: Con save or Restrained (Speed 0 for a turn on success); three failed end-of-turn saves Petrify it for the duration, three successes end the spell; held for the full minute, the Petrification lasts until Greater Restoration. | **KEEP** | Needs Petrified, already listed for the 5–10 Greater Restoration. |
| Forbiddance | 133 | C | 10-minute cast, 1 day (1,000 gp, kept): a large area warded against teleport and planar travel; chosen creature types take 5d10 Radiant or Necrotic entering or ending a turn there. | **CUT** | A site ward set up in advance, like Hallow (cut in 5–10). |
| Freezing Sphere | 134 | S, W | 60-ft-radius sphere within 300 ft: Con save, 10d6 Cold (half); can freeze water, or be kept as a throwable globe for a minute; +1d6 per slot above 6. | **KEEP** | Water freezing and the held globe are left out. |
| Globe of Invulnerability | 136 | S, W | Conc 1 min, 10-ft emanation: spells of level 5 or lower cast from outside have no effect inside; +1 level blocked per slot above 6. | **KEEP** | Matters only against monster casters. |
| Guards and Wards | 137 | B, W | 1-hour cast, 24 h: wards a building's floor area (fogged, misleading corridors; locked or hidden doors; webbed stairs; one more effect). | **CUT** | Defending a site set up over an hour; nothing for the party to defend. |
| Harm | 139 | C | Con save: 14d6 Necrotic and the HP maximum drops by the damage taken (not below 1); half damage and no reduction on a success. | **KEEP** | Needs HP-maximum reduction (Greater Restoration removes it). |
| Heal | 139 | C, D | A creature within 60 ft regains 70 HP and is cured of Blinded, Deafened and Poisoned; +10 HP per slot above 6. | **KEEP** | Deafened has no effect (DEAF-1). |
| Heroes' Feast | 140 | B, C, D | 10-minute cast (1,000 gp bowl consumed) and an hour of eating: up to twelve creatures gain, for 24 h, Poison Resistance, immunity to Frightened and Poisoned, and +2d10 HP maximum (healed by that much). | **KEEP** | A camp buff that lasts into later fights (LEVELS-1 long buffs). Component cost: open decision 3. |
| Instant Summons | 143 | W | 1-minute cast: mark an object; crush the sapphire later to bring it to your hand from anywhere. | **CUT** | Object targeting was dropped (SCOPE-2, #225); inventory recall. |
| Irresistible Dance | 143 | B, W | Conc 1 min, Wis save: on failure Charmed and dancing in place (no movement, Disadvantage on attacks and Dex saves, attackers have Advantage), resaving as an action; on success dances (no movement) until the end of its next turn. | **KEEP** | — |
| Magic Jar | 146 | W | 1-minute cast: your body goes catatonic and your soul enters a container, from which it can possess a Humanoid within 100 ft (Cha save), taking its HP and physical scores while its soul is trapped; risky returns. | **UNSURE** | Resolvable as Dominate plus a helpless caster body, but complex. Worth building? |
| Mass Suggestion | 148 | B, S, W | Up to twelve creatures, Wis save or Charmed and follow a 25-word suggestion for 24 h. | **CUT** | DM-3 removed Suggestion; the mass version needs the same DM judgment. |
| Move Earth | 151 | D, S, W | Conc 2 h: reshape dirt, sand or clay in a 40-ft area, each change taking 10 minutes. | **CUT** | Exploration map editing, like Stone Shape. |
| Planar Ally | 152 | C | 10-minute cast: an otherworldly patron sends a Celestial, Elemental or Fiend that serves only if you agree a price. | **CUT** | Bargaining for service needs a GM, like Planar Binding. |
| Programmed Illusion | 156 | B, W | An illusion that plays when a set condition occurs. | **CUT** | Named in DM-2. |
| Sunbeam | 166 | C, D, S, W | Conc 1 min: a 60-ft line, Con save, 6d8 Radiant and Blinded until your next turn (half and not Blinded on success); a Magic action fires a new line each turn; you shed sunlight. | **KEEP** | The sunlight matters for monsters with Sunlight Sensitivity. |
| Transport via Plants | 170 | D | Link a Large plant to any plant you have seen; for 1 minute creatures step from one to the other. | **CUT** | Long-range travel between plants, like Tree Stride. |
| True Seeing | 171 | B, C, S, K, W | Touch, 1 h (25 gp consumed): Truesight 120 ft. | **KEEP** | Extends See Invisibility, implemented for Wizards. |
| Wall of Ice | 172 | W | Conc 10 min: a dome, globe or ten 10-ft panels 1 ft thick; creatures in its path are pushed aside and make a Dex save for 10d6 Cold (half); each section has AC 12 and 30 HP and is vulnerable to Fire; a broken section leaves freezing air (Con save, 5d6 Cold, first pass each turn); higher slots add 2d6 and 1d6. | **KEEP** | Wall geometry with breakable sections. |
| Wall of Thorns | 173 | D | Conc 10 min: a 60-ft wall or 20-ft ring that blocks sight; Dex save, 7d8 Piercing as it appears; moving through costs 4 ft per foot, and entering or ending a turn in it is a Dex save for 7d8 Slashing once per turn; +1d8 per slot above 6. | **KEEP** | — |
| Wind Walk | 174 | D | 1-minute cast, 8 h: you and up to ten creatures become clouds with a 300-ft Fly Speed, able only to Dash or start a 1-minute reversion. | **CUT** | Overland flight (SCOPE-2 no fly forms). |
| Word of Recall | 175 | C | You and up to five willing creatures within 5 ft teleport to a sanctuary prepared earlier with this spell. | **UNSURE** | A party escape to a chosen temple in Phlan. Should a dungeon be escapable instantly? |

<a id="levels-11-15-inventory-level-7-spells-castable-at-class-level-13"></a>
#### Level 7 spells (castable at class level 13)

| Spell | p. | Lists | Summary | Triage | Reason / notes |
| --- | ---: | --- | --- | --- | --- |
| Arcane Sword | 110 | B, W | Conc 1 min: a spectral sword makes a melee spell attack for 4d12 + modifier Force; each later turn a Bonus Action moves it 30 ft and attacks again. | **KEEP** | The 250 gp sword is not consumed (CLASS-8). |
| Conjure Celestial | 118 | C | Conc 10 min: a 10-ft-radius pillar of light; each creature in it either regains 4d12 + modifier HP or makes a Dex save for 6d12 Radiant (half); it moves up to 30 ft when you move and affects creatures it moves onto, that enter it or end a turn there, once per turn; +1d12 per slot above 7. | **KEEP** | A moving zone (5–10 auras); propose heal for allies and harm for enemies without asking. |
| Delayed Blast Fireball | 122 | S, W | Conc 1 min: a bead explodes when the spell ends: 20-ft radius, Dex save, 12d6 Fire plus 1d6 for each of your turns it waited (half); a creature touching it may set it off or throw it; +1d6 per slot above 7. | **KEEP** | Needs a way to end Concentration on purpose; touching and throwing the bead left out. |
| Divine Word | 125 | C | Bonus Action: chosen creatures within 30 ft make a Cha save; on a failure, by current HP: 20 or fewer die, 21–30 Blinded, Deafened and Stunned for 1 h, 31–40 Blinded and Deafened for 10 min, 41–50 Deafened for 1 min; failing Celestials, Elementals, Fey and Fiends are also sent home for 24 h. | **KEEP** | Reads current HP; sent-home creatures count as defeated, as Banishment does (LEVELS-1). |
| Etherealness | 128 | B, C, S, K, W | Up to 8 h in the Border Ethereal: unseen and untouchable, moving through walls and vertically; +3 willing creatures per slot above 7. | **CUT** | Exploration movement through walls; in a fight it amounts to leaving the battlefield, which fleeing already covers (FLEE-1). |
| Finger of Death | 131 | S, K, W | Con save, 7d8 + 30 Necrotic (half); a Humanoid it kills rises at the start of your next turn as a Zombie that obeys you. | **KEEP** | The Zombie uses the shared control system; how long it lasts is open decision 10. |
| Fire Storm | 132 | C, D, S | Up to ten contiguous 10-ft cubes within 150 ft, arranged freely: Dex save, 7d10 Fire (half). | **KEEP** | Needs a multi-cube shape tool for CLASS-5 aiming (or preset shapes). |
| Forcecage | 134 | B, K, W | Conc 1 h (1,500 gp consumed): an invisible immobile prison, a 20-ft cage of bars or a solid 10-ft box; creatures inside cannot leave except by teleport after a Cha save; immune to Dispel Magic. | **KEEP** | Blocking squares; the box takes creatures out of the fight. Component cost: open decision 3. |
| Magnificent Mansion | 147 | B, W | A door to a furnished extradimensional dwelling for 24 h. | **CUT** | Named in DM-2. |
| Mirage Arcane | 149 | B, D, W | Terrain up to a mile square looks and feels like other terrain for 10 days. | **CUT** | Named in DM-2. |
| Plane Shift | 153 | C, D, S, K, W | You and up to eight willing creatures go to another plane. | **CUT** | The campaign has no other planes. |
| Prismatic Spray | 154 | B, S, W | 60-ft cone, Dex save; each creature gets a random ray: 12d6 Fire, Acid, Lightning, Poison or Cold (half); indigo (Restrained; three failed Con saves Petrify, three successes end it); violet (Blinded, then a Wis save or sent to another plane); or two rays. | **KEEP** | Violet's plane sending counts as defeated (Banishment); needs Petrified. |
| Project Image | 156 | B, W | Conc up to a day: an illusory double up to 500 miles away that you see and hear through. | **CUT** | Remote senses, like Arcane Eye and Clairvoyance. |
| Regenerate | 158 | B, C, D | 1-minute cast, touch: 4d8 + 15 HP, then 1 HP at the start of each of the target's turns for 1 hour; lost body parts regrow. | **KEEP** | In camp it amounts to a full heal over the hour; in a fight the cast takes 10 rounds (Magic Circle precedent). |
| Resurrection | 158 | B, C | 1-hour cast (1,000 gp diamond consumed): a creature dead up to a century (not of old age, not Undead) returns with full HP, cured of poison, missing parts restored; −4 to D20 Tests, easing by 1 per Long Rest; reviving one dead a year or more drains the caster until a Long Rest. | **KEEP** | Resurrection is kept (#175). Offering: open decision 3. |
| Reverse Gravity | 159 | D, S, W | Conc 1 min, 50-ft-radius, 100-ft-high cylinder: unanchored creatures fall upward (a Dex save grabs something fixed), hitting a ceiling as in a fall or hovering at the top, then fall when it ends. | **UNSURE** | Falling is not modeled (DM-3). Resolve it as fall damage on the PUSH-1 scale, out of melee reach while lifted, and damage again at the end? |
| Sequester | 161 | W | Until dispelled (5,000 gp consumed): an object or willing creature becomes invisible and undetectable, a creature in suspended animation, until a set condition. | **CUT** | Nothing to act on, like Secret Chest. |
| Simulacrum | 162 | W | 12-hour cast (1,500 gp consumed): a snow copy of a Beast or Humanoid that stayed within 10 ft the whole time; half its HP maximum, obeys you, acts on your turn, cannot gain levels or rest, repaired at 100 gp per HP; one at a time. | **UNSURE** | A permanent extra party member (for example a copy of the party's Fighter). Does the roster allow a controlled creature outside a summon's duration? |
| Symbol | 167 | B, C, D, W | 1-minute cast (1,000 gp consumed): a hidden glyph with a set trigger; when triggered, creatures in 60 ft suffer Death, Discord, Fear, Pain, Sleep or Stunning for 10 minutes. | **CUT** | A trap with a set trigger, like Glyph of Warding (cut in 5–10, DM-3 traps). |
| Teleport | 168 | B, S, W | You and up to eight willing creatures (or one object) go to a destination on the same plane; how well you know it sets the chance of a mishap, a similar place, off target or on target. | **UNSURE** | Fast travel to places the party has visited. Offer only "very familiar" destinations (visited towns), or cut with Teleportation Circle? |

<a id="levels-11-15-inventory-level-8-spells-castable-at-class-level-15"></a>
#### Level 8 spells (castable at class level 15)

| Spell | p. | Lists | Summary | Triage | Reason / notes |
| --- | ---: | --- | --- | --- | --- |
| Animal Shapes | 108 | D | 24 h: any number of willing creatures become Large or smaller Beasts of CR 4 or lower, keeping their own HP and mental scores, with Temporary HP equal to the form's HP and no spellcasting; a Magic action changes forms. | **KEEP** | Reuse the Wild Shape and Polymorph form set; needs CR 2–4 beasts with art. Duration across fights: open decision 9. |
| Antimagic Field | 109 | C, W | Conc 1 h, 10-ft emanation around you: no spells, Magic actions or magical effects inside; magic items stop working; ongoing spells are suppressed; no teleport in or out. | **KEEP** | Needs the 5–10 ongoing-spell registry plus suppression; it also blocks the caster's own spells. |
| Antipathy/Sympathy | 109 | B, D, W | 1-hour cast, 10 days: a creature or object repels (Frightened) or attracts (Charmed) a named kind of creature that fails a Wis save within 120 ft. | **CUT** | A lure or ward set up over an hour; where the creatures go needs a DM. |
| Befuddlement | 112 | B, D, K, W | Int save: 10d12 Psychic and no spellcasting or Magic actions, resaving every 30 days; Greater Restoration, Heal or Wish end it; half damage only on a success. | **KEEP** | A lasting effect like Contagion; Heal and Greater Restoration end it. |
| Clone | 115 | W | 1-hour cast (1,000 gp diamond consumed, 2,000 gp vessel): an inert copy grows for 120 days; if the original dies after that, its soul moves into the copy, without equipment. | **CUT** (LEVELS-3) | Resurrection insurance (#175). Needs a stored vessel and 120 days of campaign time. Worth it under the cap? |
| Control Weather | 120 | C, D, W | 10-minute cast outdoors, Conc 8 h: shift precipitation, temperature and wind within 5 miles. | **CUT** | Weather is not modeled. |
| Demiplane | 122 | S, K, W | 1 h: a door to an empty 30-ft room, new or made earlier. | **CUT** | Storage and hiding; Tiny Hut already gives an uninterruptible rest (LEVELS-1). |
| Dominate Monster | 125 | B, S, K, W | Conc 1 h: any creature, Wis save (Advantage if fighting you) or Charmed and commanded; resaves when damaged. | **KEEP** | LEVELS-1's shared control system. |
| Earthquake | 127 | C, D, S | Conc 1 min, 100-ft radius: Difficult Terrain; on casting and at the end of each of your turns, creatures on the ground make a Dex save or fall Prone and lose Concentration; also opens fissures and damages or collapses structures. | **KEEP** | The tremor only; fissures and collapsing buildings need elevation and structure HP, left out as Wall of Stone's bridging was. |
| Glibness | 136 | B, K | 1 h: treat Charisma check rolls as 15; truth-detecting magic reads you as truthful. | **CUT** | Social checks (DM-1; campaign skill checks dropped, SCOPE-2). |
| Holy Aura | 141 | C | Conc 1 min, 30-ft emanation: chosen creatures have Advantage on all saves and attackers have Disadvantage against them; a Fiend or Undead that hits one in melee makes a Con save or is Blinded until the end of its next turn. | **KEEP** | Moving aura (5–10). |
| Incendiary Cloud | 142 | D, S, W | Conc 1 min, 20-ft-radius Heavily Obscured cloud within 150 ft: Dex save, 10d8 Fire (half) on appearing and when it moves onto, is entered or ends a turn on a creature, once per turn; drifts 10 ft away from you each turn. | **KEEP** | Drifts like Cloudkill. |
| Maze | 148 | W | Conc 10 min, no save: the target is lost in a maze demiplane and escapes only with a DC 20 Intelligence (Investigation) check as a Study action; it returns to its space. | **KEEP** | The Banishment off-board state. |
| Mind Blank | 149 | B, W | Touch, 24 h: Immunity to Psychic damage and Charmed; mind reading, scrying and mind control fail. | **KEEP** | A long buff that lasts into later fights (LEVELS-1); the anti-divination half has nothing to act on. |
| Power Word Stun | 154 | B, S, K, W | A creature with 150 HP or fewer is Stunned, ending it with a Con save at the end of each of its turns; above 150, its Speed is 0 until your next turn. | **KEEP** | Reads current HP. |
| Sunburst | 167 | C, D, S, W | 60-ft-radius sphere within 150 ft: Con save, 12d6 Radiant and Blinded for 1 minute, resaving each turn (half and not Blinded on success); dispels spell Darkness in the area. | **KEEP** | — |
| Tsunami | 171 | D | 1-minute cast, Conc 6 rounds: a wall of water up to 300 ft long and high and 50 ft thick; Str save, 6d10 Bludgeoning; each turn it moves 50 ft away, sweeping creatures (Str save, 5d10, 1d10 less each round) and losing 50 ft of height; caught creatures must swim. | **UNSURE** | Larger than any battle map, a 1-minute cast and swimming (SCOPE-2). Keep as a moving damage-and-push wall, or cut? |

<a id="levels-11-15-inventory-level-35-spells-newly-reachable-by-half-casters-at-1115"></a>
#### Level 3–5 spells newly reachable by half casters at 11–15

Paladin and Ranger gained level 3 spells at 9 (in the 5–10 inventory). At
11–15 their only new spell level is 4, at class level 13; level 5 comes at 17.
Every spell below was already triaged in the 5–10 inventory.

| Spell (level 4) | p. | Paladin | Ranger | 5–10 triage |
| --- | ---: | --- | --- | --- |
| Aura of Life | 111 | 13 | — | KEEP |
| Banishment | 112 | 13 | — | KEEP |
| Conjure Woodland Beings | 118 | — | 13 | KEEP |
| Death Ward | 122 | 13 | — | KEEP |
| Dominate Beast | 125 | — | 13 | KEEP |
| Freedom of Movement | 134 | Devotion 13 (always prepared, off-list) | 13 | KEEP |
| Guardian of Faith | 137 | Devotion 13 (always prepared, off-list) | — | KEEP |
| Locate Creature | 145 | 13 | 13 | CUT |
| Stoneskin | 165 | — | 13 | KEEP |

<a id="levels-11-15-inventory-always-prepared-and-free-spells-from-features-levels-1115"></a>
#### Always-prepared and free spells from features, levels 11–15

| Source | Lvl | Spells (spell level) | Page | Proposed status |
| --- | ---: | --- | ---: | --- |
| Oath of Devotion | 13 | Freedom of Movement (4), Guardian of Faith (4) | 56 | both KEEP |
| Warlock Mystic Arcanum | 11 | One of Circle of Death, Create Undead, Eyebite, True Seeing (6) | 72, 75 | all four KEEP |
| Warlock Mystic Arcanum | 13 | One of Etherealness, Finger of Death, Forcecage, Plane Shift (7) | 72, 75 | Finger of Death and Forcecage KEEP; the other two CUT |
| Warlock Mystic Arcanum | 15 | One of Befuddlement, Demiplane, Dominate Monster, Glibness, Power Word Stun (8) | 72, 76 | three KEEP; Demiplane and Glibness CUT |
| Bard Magical Secrets / Lore Magical Discoveries | 11–15 | Cleric, Druid and Wizard spells up to level 8 | 33, 35 | Choice among kept spells |
| Thief Use Magic Device | 13 | Any Spell Scroll, cast with Intelligence | 64 | Waits for magic items |
| Life, Land, Draconic, Fiend, Hunter | — | None at 11–15 | 40, 46, 70, 76, 61 | — |

<a id="levels-11-15-inventory-cross-checks-done"></a>
#### Cross-checks done

- Union of the six printed class lists at levels 6–8: 68 names (31/20/17).
  Count of level 6–8 spell-description headers on pp. 108–175: 31, 20 and 17.
  Each description's class tag matches the printed lists (Bard pp. 34–35,
  Cleric pp. 39–40, Druid p. 45, Sorcerer p. 69, Warlock pp. 75–76, Wizard
  pp. 81–82).
- The Paladin level 4 list (p. 56: Aura of Life, Banishment, Death Ward,
  Locate Creature) and Ranger level 4 list (p. 60: Conjure Woodland Beings,
  Dominate Beast, Freedom of Movement, Locate Creature, Stoneskin) were read
  from the layout text. The Devotion table (p. 56) gives Freedom of Movement
  and Guardian of Faith at 13.
- Class-table rows for 11–16 were read from each table's layout text, with
  column headers checked for Barbarian, Fighter, Monk, Paladin, Ranger, Rogue,
  Sorcerer and Warlock.
- Text-extraction caveat: the reading-order text lost or mixed the headers of
  Antipathy/Sympathy, Control Weather, Earthquake, Regenerate, Reverse Gravity
  and Sunbeam; their casting time, duration and text were taken from the
  layout text of pp. 109, 120, 127, 158, 159 and 166. Programmed Illusion's
  body runs onto p. 157 and was not summarized, since DM-2 cuts it by name.

---


<a id="levels-11-15-inventory-4-open-decisions-this-inventory-surfaces"></a>
### 4. Open decisions this inventory surfaces

1. **CAP-1 vs levels 11–15.** Answered by LEVELS-2: the cap is 15 for every
   class, and the Training Hall's limit is one level for every class.
2. **The eight UNSURE spells** (questions in section 3): Contingency, Magic
   Jar, Word of Recall, Reverse Gravity, Simulacrum, Teleport, Clone, Tsunami.
   Answered by [LEVELS-3](SRD-DECISIONS.md#levels-3-2026-10-15-the-open-decisions-of-levels-1115): all kept but Clone.
3. **Costly consumed components.** CLASS-11 makes them free, and LEVELS-1
   priced only Revivify and Raise Dead. Should Resurrection (1,000 gp diamond)
   take the same 300 gp × level offering? And Heroes' Feast (1,000 gp),
   Forcecage (1,500 gp), Simulacrum (1,500 gp), Clone (1,000 gp) and True
   Seeing (25 gp): free, or charged? Answered by LEVELS-3: only Resurrection
   pays the offering.
4. **Disintegrate's dust.** Only True Resurrection or Wish (level 9, beyond
   the cap) revive a disintegrated creature, so a party member dusted by a
   monster caster is gone for good. Accept that, or let Resurrection work?
   Answered by LEVELS-3: Resurrection works.
5. **Smite of Protection** (Devotion 15) only grants Half Cover, which COVER-1
   removed, so the Devotion Paladin would get nothing at 15. Answered by
   LEVELS-2: it gives Half Cover's +2 AC and +2 to Dexterity saves instead.
   (Nature's Sanctuary keeps its Resistance half.)
6. **Dragon Wings** (Draconic 14): cut with flight, as Fly was? Draconic
   Sorcery then has no usable feature at 14. Answered by LEVELS-3: the wings
   let the Sorcerer ignore Difficult Terrain and move through enemies.
7. **Timing and post-roll choices.** Proposed: Peerless Skill applies on its
   own (BARD-1); Disciplined Survivor's Focus reroll is used without asking,
   like Indomitable (LEVELS-1); Persistent Rage triggers at Initiative when a
   Rage use is spent; Perfect Focus applies after Uncanny Metabolism is
   declined; Superior Hunter's Defense uses React/Decline like Uncanny Dodge;
   Superior Hunter's Prey and Improved Blessed Strikes' Temporary HP pick
   their target by click. Approve?
   Answered by LEVELS-2: approved as proposed.
8. **Use Magic Device** (Thief 13) needs magic items, charges and Spell
   Scrolls, which the game lacks though the original's treasure has scrolls
   and wands. Defer it until magic items exist, or build scrolls with it?
   Answered by LEVELS-2: granted, and working since scrolls and wands came
   (MAGIC-3, MAGIC-6).
9. **Animal Shapes** lasts 24 hours without Concentration. Do its forms end
   with the fight, as Wild Shape does (WILD-1), or last into later fights like
   other long buffs (LEVELS-1)? It also needs CR 2–4 beast forms with art.
   Answered by LEVELS-3: they end with the fight.
10. **Raised undead.** Do Create Undead's Ghouls and Finger of Death's Zombie
    stay as companions between fights, or end with the fight in which their
    corpses were raised (as LEVELS-1 limits Animate Dead's corpses)?
    Answered by LEVELS-3: they end with the fight.


<a id="levels-11-15-inventory-attribution"></a>
### Attribution

This work includes material from the System Reference Document 5.2.1 ("SRD
5.2.1") by Wizards of the Coast LLC, available at
https://www.dndbeyond.com/srd. The SRD 5.2.1 is licensed under the Creative
Commons Attribution 4.0 International License, available at
https://creativecommons.org/licenses/by/4.0/legalcode.

[Historical decisions and verification](DOCUMENTATION-HISTORY.md#levels-11-15-inventory).
