# SRD content reference

[Documentation index](../README.md#documentation)

This reference consolidates the three spell/class inventories. Their baseline versions, proposed triage and historical open questions are retained as source context. Every kept spell and feature is recorded as implemented in [final reconciliation](RECOVERY-GUIDE.md#docs-srd-coverage-final-reconciliation-185); [decisions](SRD-CONTENT-REFERENCE.md#docs-srd-decisions) determines approved exclusions. Tables describing an earlier missing implementation are not current bug reports.

## Contents

- [Spells through character level four](#spell-inventory)
- [Levels five through ten](#levels-5-10-inventory)
- [Levels eleven through fifteen](#levels-11-15-inventory)


<a id="spell-inventory"></a>
## Spells through character level four

Tracking issue: [#165](https://github.com/stdarg/OpenGoldBox/issues/165). Inventory
baseline: rules **0.6.21**, commit **3518c1c**. It began as a work inventory;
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
decision [DM-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells)
removed 33 spells that need a DM to adjudicate (see
[Removed: needs a DM](SRD-CONTENT-REFERENCE.md#spell-inventory-removed-needs-a-dm)), leaving twelve partial and 94 missing.
Rules 0.6.64 implemented Inflict Wounds. On 2026-10-04, decision
[DM-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-dm-3-2026-10-04-spells-a-crpg-cannot-use) removed 17 more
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
playable paths and 94 missing spells**. All 90 are now implemented. The class
lists also hold five spells SRD 5.2.1 lacks, outside these counts; see
[Non-SRD stand-ins](#spell-inventory-non-srd-stand-ins-magic-6).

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
  not ([CLOSE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-close-1-2026-10-29-the-last-srd-choices)).
- Scrolls, magic items, monster spellcasting and arbitrary campaign rewards can
  introduce other spells independently of character level. Those content and
  item inventories are separate; this is the class/species/background/feat
  entitlement inventory required by [#165](https://github.com/stdarg/OpenGoldBox/issues/165). Multiclassing ([#179](https://github.com/stdarg/OpenGoldBox/issues/179)–184) came later ([MULTI-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-multi-1-2026-11-05-multiclassing)).

<a id="spell-inventory-normal-class-list-cross-check"></a>
#### Normal class-list cross-check

Counts below reproduce the printed class tables within the level-four limit,
less the spells DM-1 and DM-3 removed and with Guidance, which GUIDE-1 restored;
they are not a character's selection allowance.
Description-only additions marked † in the inventory add Phantasmal Force to
Bard, Sorcerer and Wizard, and Mind Spike to Sorcerer. Thus the complete
inventories are 30 Bard, 43 Sorcerer and 47 Wizard entries after DM-3 (which also
removes Phantasmal Force); the other counts are
unchanged. See the source cautions below.

| Class | Cantrips | Level 1 | Level 2 | SRD list pages | Access integration |
| --- | ---: | ---: | ---: | --- | --- |
| Bard (B) | 3 | 15 | 12 | 33–34 | [#126](https://github.com/stdarg/OpenGoldBox/issues/126) |
| Cleric (C) | 4 | 11 | 9 | 38–39 | [#91](https://github.com/stdarg/OpenGoldBox/issues/91) |
| Druid (D) | 7 | 12 | 12 | 44 | [#152](https://github.com/stdarg/OpenGoldBox/issues/152) |
| Paladin (P) | 0 | 10 | 0 | 55–56 | [#138](https://github.com/stdarg/OpenGoldBox/issues/138) |
| Ranger (R) | 0 | 8 | 0 | 60 | [#145](https://github.com/stdarg/OpenGoldBox/issues/145) |
| Sorcerer (S) | 8 | 16 | 18 | 67–68 | [#132](https://github.com/stdarg/OpenGoldBox/issues/132) |
| Warlock (K) | 4 | 8 | 7 | 75 | [#160](https://github.com/stdarg/OpenGoldBox/issues/160) |
| Wizard (W) | 7 | 20 | 20 | 79–80 | [#97](https://github.com/stdarg/OpenGoldBox/issues/97), [#37](https://github.com/stdarg/OpenGoldBox/issues/37) |
| Barbarian, Fighter, Monk, Rogue | 0 | 0 | 0 | 28–30, 47–53, 61–64 | Species/feat sources below |

<a id="spell-inventory-non-srd-stand-ins-magic-6"></a>
#### Non-SRD stand-ins (MAGIC-6)

[MAGIC-6](#docs-srd-decisions-magic-6-2026-10-20-spell-scrolls) put five
stand-ins for the original's spells on the class lists
(`class_spell_lists.cpp`): Friends and Read Magic (level 1), and Protection
From Normal Missiles (level 3), on the Wizard list; Find Traps and Snake Charm
(level 2) on the Cleric list. They are not SRD spells and are not in this
inventory or the counts above. Counting them, the Wizard list has 22 level-one
spells and the Cleric list 11 level-two spells, and levels 0–2 hold 94 spells,
not 90; Protection From Normal Missiles, above level 2, makes 95.


<a id="spell-inventory-additional-grant-routes"></a>
### Additional grant routes

A route tag in a spell row means that spell is eligible for that route; it is
not automatically granted when a feature offers a choice. The normal class
list column intentionally does not absorb subclass or species additions.

| Tag | Availability / grant | Authority (SRD pages) | Integration issue |
| --- | --- | --- | --- |
| MI | Magic Initiate: two cantrips and one level-one spell from the same chosen Cleric, Druid or Wizard list; selected ability, one free leveled cast per Long Rest and slot casting (delivered; level-up replacement not offered, see [Magic Initiate](FEATS-GUIDE.md#docs-magic-initiate)) | 87 | [#75](https://github.com/stdarg/OpenGoldBox/issues/75), [#200](https://github.com/stdarg/OpenGoldBox/issues/200) |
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
| Drow | Dancing Lights at character level 1; Faerie Fire at 3 | 84–85 | Not offered ([DROW-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-drow-1-2026-10-14-no-drow-lineage-for-now)) |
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
[SRD-DECISIONS](SRD-CONTENT-REFERENCE.md#docs-srd-decisions).

This section records how the work was run; spells have had no components since
[CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components).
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
[workflow](PROJECT-REFERENCE.md#docs-srd-workflow). The first four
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
| Magic Missile | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp) | [rules tests](../tests/rules_tests.cpp), [typed damage](../tests/damage_tests.cpp), [components](../tests/spell_component_tests.cpp) | Complete through level 4 ([SPLIT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-split-1-2026-10-13-aiming-darts-and-rays), [#168](https://github.com/stdarg/OpenGoldBox/issues/168)); level-3 slots #176 |
| Healing Word | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp) | [rules tests](../tests/rules_tests.cpp), [components](../tests/spell_component_tests.cpp) | Complete through level 4 ([Healing spells](SPELLCASTING-GUIDE.md#healing-spells), [#169](https://github.com/stdarg/OpenGoldBox/issues/169)) |
| Scorching Ray | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp) | [rules tests](../tests/rules_tests.cpp), [typed damage](../tests/damage_tests.cpp), [components](../tests/spell_component_tests.cpp) | Complete through level 4 ([SPLIT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-split-1-2026-10-13-aiming-darts-and-rays), [#170](https://github.com/stdarg/OpenGoldBox/issues/170)); level-3 slots #176 |
| Blindness/Deafness | [srd5.cpp](../src/OpenGold.Rules.Srd5/src/srd5.cpp), [effects](../src/OpenGold.Rules.Srd5/src/status_effects.cpp) | [status tests](../tests/status_effect_tests.cpp), [components](../tests/spell_component_tests.cpp) | Complete through level 4 ([DEAF-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-deaf-1-2026-10-13-blindnessdeafness-without-deafness), [#171](https://github.com/stdarg/OpenGoldBox/issues/171)); higher-slot targets #176 |

Higher character levels and slots are delivered under [#176](https://github.com/stdarg/OpenGoldBox/issues/176)
([spell slots](SPELLCASTING-GUIDE.md#docs-spell-slots)). Spells have no
components ([CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)). These existing tests
are evidence of partial behavior, not certification of the full spell.


<a id="spell-inventory-cantrips"></a>
### Cantrips

| Spell / SRD page | Normal lists | Additional routes | Further dependencies | Status / work |
| --- | --- | --- | --- | --- |
| [Acid Splash](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=107) (p. 107) | S, W | MI, Tome, High, Tropical | [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-ray-of-sickness-ice-knife-chromatic-orb-and-acid-splash) |
| [Chill Touch](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=115) (p. 115) | S, K, W | MI, Tome, High, Chthonic | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented for Wizards, Sorcerers and Warlocks to level 15, Magic Initiate, Pact of the Tome, the High Elf and the Chthonic Tiefling; [Chill Touch](SPELLCASTING-GUIDE.md#chill-touch) |
| [Eldritch Blast](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=127) (p. 127) | K | Tome | Objects [#225](https://github.com/stdarg/OpenGoldBox/issues/225) | Implemented for Warlocks, levels 1–4; [Eldritch Blast](SPELLCASTING-GUIDE.md#eldritch-blast); also Pact of the Tome |
| [Fire Bolt](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=132) (p. 132) | S, W | MI, Tome, High, Arid, Infernal | — | Implemented for Wizards, Sorcerers, Arid Land and Magic Initiate; [Fire Bolt](SPELLCASTING-GUIDE.md#fire-bolt); also the High Elf, Infernal Tiefling and Pact of the Tome |
| [Guidance](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=138) (p. 138) | C, D | MI, Tome, Thaum, Blessed, Magician, DruidicWarrior | — (fights only, by choice) | Implemented for combat Athletics and Medicine checks ([GUIDE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-guide-1-2026-10-12-guidance-restored)); [Cleric](FEATS-GUIDE.md#docs-cleric-resistance-and-silence) |
| [Poison Spray](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=153) (p. 153) | D, S, K, W | MI, Tome, High, Magician, DruidicWarrior, Abyssal | — | Implemented for Wizards, Sorcerers, Warlocks, Druids, Druidic Warrior and Magic Initiate; [Poison Spray](SPELLCASTING-GUIDE.md#poison-spray-routes-through-level-4); also the High Elf, Abyssal Tiefling and Pact of the Tome |
| [Produce Flame](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=156) (p. 156) | D | MI, Tome, Magician, DruidicWarrior | [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Druid](FEATS-GUIDE.md#docs-druid-spellcasting-primal-order-and-the-circle-of-the-land) |
| [Ray of Frost](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=157) (p. 157) | S, W | MI, Tome, High, Polar | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented for Wizards, Sorcerers, Polar Land and Magic Initiate; [Ray of Frost](SPELLCASTING-GUIDE.md#ray-of-frost-routes-through-level-4); also the High Elf and Pact of the Tome |
| [Resistance](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=158) (p. 158) | C, D | MI, Tome, Thaum, Blessed, Magician, DruidicWarrior | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Cleric](FEATS-GUIDE.md#docs-cleric-resistance-and-silence) |
| [Sacred Flame](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=159) (p. 159) | C | MI, Tome, Thaum, Blessed | — | Implemented for every route; [Sacred Flame](SPELLCASTING-GUIDE.md#sacred-flame) |
| [Shillelagh](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=162) (p. 162) | D | MI, Tome, Magician, DruidicWarrior | — | Implemented; [Druid](FEATS-GUIDE.md#docs-druid-spellcasting-primal-order-and-the-circle-of-the-land) |
| [Shocking Grasp](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=162) (p. 162) | S, W | MI, Tome, High, Temperate | [#39](https://github.com/stdarg/OpenGoldBox/issues/39) | Implemented for Wizards, Sorcerers, Temperate Land and Magic Initiate; also the High Elf and Pact of the Tome ([#223](https://github.com/stdarg/OpenGoldBox/issues/223)) |
| [Sorcerous Burst](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=163) (p. 163) | S | Tome | — | Implemented; [Sorcerer](FEATS-GUIDE.md#docs-sorcerer-spellcasting-innate-sorcery-and-draconic-sorcery) |
| [Spare the Dying](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=163) (p. 163) | C, D | MI, Tome, Thaum, Blessed, Magician, DruidicWarrior | [#32](https://github.com/stdarg/OpenGoldBox/issues/32) | Implemented for Clerics (and Druid-list routes); [Cleric](FEATS-GUIDE.md#docs-cleric-guiding-bolt-bane-and-spare-the-dying) |
| [Starry Wisp](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=165) (p. 165) | B, D | MI, Tome, Magician, DruidicWarrior | [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Bard](FEATS-GUIDE.md#docs-bard-spellcasting-jack-of-all-trades-and-the-college-of-lore) |
| [True Strike](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=171) (p. 171) | B, S, K, W | MI, Tome, High | — | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-true-strike) |
| [Vicious Mockery](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=171) (p. 171) | B | Tome | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented; [Bard](FEATS-GUIDE.md#docs-bard-spellcasting-jack-of-all-trades-and-the-college-of-lore) |


<a id="spell-inventory-level-one-spells"></a>
### Level-one spells

| Spell / SRD page | Normal lists | Additional routes | Further dependencies | Status / work |
| --- | --- | --- | --- | --- |
| [Bane](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=112) (p. 112) | B, C, K | MI | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Cleric](FEATS-GUIDE.md#docs-cleric-guiding-bolt-bane-and-spare-the-dying) |
| [Bless](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=113) (p. 113) | C, P | MI, Life | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Paladin](FEATS-GUIDE.md#docs-paladin-buffs-and-concentration) |
| [Burning Hands](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=114) (p. 114) | S, W | MI, Evoker, Arid, Fiend | [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-burning-hands-thunderwave-and-shatter) |
| [Charm Person](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=115) (p. 115) | B, D, S, K, W | MI | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-charm-person) |
| [Chromatic Orb](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=115) (p. 115) | S, W | MI, Evoker, Draconic | — | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-ray-of-sickness-ice-knife-chromatic-orb-and-acid-splash) |
| [Color Spray](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=116) (p. 116) | B, S, W | MI | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-sleep-hideous-laughter-and-color-spray) |
| [Command](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=116) (p. 116) | B, C, P | MI, Draconic, Fiend | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented for Clerics and Paladins, without Drop; [Paladin](FEATS-GUIDE.md#docs-paladin-buffs-and-concentration) |
| [Cure Wounds](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=121) (p. 121) | B, C, D, P, R | MI, Life | — | Implemented through level 4; [Healing spells](SPELLCASTING-GUIDE.md#healing-spells) |
| [Detect Magic](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=123) (p. 123) | B, C, D, P, R, S, K, W | MI, Tome, HighFixed | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | Implemented outside combat, from the Cast menu or Camp; a High Elf casts it from level 3. [MAGIC_ITEMS](FEATS-GUIDE.md#docs-magic_items-in-opengoldbox) |
| [Dissonant Whispers](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=124) (p. 124) | B | — | — | Implemented; [Bard](FEATS-GUIDE.md#docs-bard-spellcasting-jack-of-all-trades-and-the-college-of-lore) |
| [Divine Favor](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=125) (p. 125) | P | — | — | Implemented; [Paladin](FEATS-GUIDE.md#docs-paladin-buffs-and-concentration) |
| [Divine Smite](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=125) (p. 125) | P | Smite | — | Implemented; [Paladin](FEATS-GUIDE.md#docs-paladin-smites) |
| [Ensnaring Strike](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=128) (p. 128) | R | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Ranger](FEATS-GUIDE.md#docs-ranger-ensnaring-strike-and-restrained) |
| [Entangle](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=128) (p. 128) | D, R | MI | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Ranger](FEATS-GUIDE.md#docs-ranger-entangle-and-aiming-area-spells) |
| [Expeditious Retreat](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=129) (p. 129) | S, K, W | MI | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-mage-armor-false-life-and-expeditious-retreat) |
| [Faerie Fire](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=129) (p. 129) | B, D | MI, Drow | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Bard](FEATS-GUIDE.md#docs-bard-spellcasting-jack-of-all-trades-and-the-college-of-lore) |
| [False Life](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=129) (p. 129) | S, W | MI, Vigor, Chthonic | [#34](https://github.com/stdarg/OpenGoldBox/issues/34) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-mage-armor-false-life-and-expeditious-retreat) |
| [Fog Cloud](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=133) (p. 133) | D, R, S, W | MI, Polar | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43), [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Ranger](FEATS-GUIDE.md#docs-ranger-fog-cloud) |
| [Goodberry](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=137) (p. 137) | D, R | MI | [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | Implemented for Rangers as a camp heal (CLASS-6); [Ranger](FEATS-GUIDE.md#docs-ranger-goodberry) |
| [Grease](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=137) (p. 137) | S, W | MI | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-grease-and-web) |
| [Guiding Bolt](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=138) (p. 138) | C | MI | — | Implemented; [Cleric](FEATS-GUIDE.md#docs-cleric-guiding-bolt-bane-and-spare-the-dying) |
| [Healing Word](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=139) (p. 139) | B, C, D | MI | — | Implemented through level 4; [Healing spells](SPELLCASTING-GUIDE.md#healing-spells) |
| [Hellish Rebuke](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=140) (p. 140) | K | Infernal | [#41](https://github.com/stdarg/OpenGoldBox/issues/41) | Implemented; [Warlock](FEATS-GUIDE.md#docs-warlock-pact-magic-hex-hellish-rebuke-and-magical-cunning) |
| [Heroism](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=140) (p. 140) | B, P | — | [#34](https://github.com/stdarg/OpenGoldBox/issues/34), [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Paladin](FEATS-GUIDE.md#docs-paladin-buffs-and-concentration) |
| [Hex](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=140) (p. 140) | K | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Warlock](FEATS-GUIDE.md#docs-warlock-pact-magic-hex-hellish-rebuke-and-magical-cunning) |
| [Hideous Laughter](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=140) (p. 140) | B, K, W | MI | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-sleep-hideous-laughter-and-color-spray) |
| [Hunter’s Mark](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=141) (p. 141) | R | Favored | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Ranger](FEATS-GUIDE.md#docs-ranger-favored-enemy-and-hunters-mark) |
| [Ice Knife](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=141) (p. 141) | D, S, W | MI | [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-ray-of-sickness-ice-knife-chromatic-orb-and-acid-splash) |
| [Identify](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=142) (p. 142) | B, W | MI, Tome | [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | Implemented outside combat, cast on an item from the inventory. [MAGIC_ITEMS](FEATS-GUIDE.md#docs-magic_items-in-opengoldbox) |
| [Inflict Wounds](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=143) (p. 143) | C | MI | — | Implemented; [Inflict Wounds](SPELLCASTING-GUIDE.md#docs-inflict-wounds) |
| [Longstrider](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=145) (p. 145) | B, D, R, W | MI, Wood | [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | Implemented; [Ranger](FEATS-GUIDE.md#docs-ranger-longstrider) |
| [Mage Armor](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=145) (p. 145) | S, W | MI, Shadows | — | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-mage-armor-false-life-and-expeditious-retreat) |
| [Magic Missile](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=146) (p. 146) | S, W | MI, Evoker | — | Implemented: darts aimed one by one ([SPLIT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-split-1-2026-10-13-aiming-darts-and-rays)) |
| [Protection from Evil and Good](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=157) (p. 157) | C, D, P, K, W | MI, Devotion | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented for Clerics, Paladins and Wizards, no holy water (CLASS-3); [Paladin](FEATS-GUIDE.md#docs-paladin-buffs-and-concentration) |
| [Ray of Sickness](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=158) (p. 158) | S, W | MI, Tropical, Abyssal | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-ray-of-sickness-ice-knife-chromatic-orb-and-acid-splash) |
| [Sanctuary](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=159) (p. 159) | C | MI | — | Implemented; [Cleric](FEATS-GUIDE.md#docs-cleric-sanctuary-warding-bond-and-protection-from-poison) |
| [Searing Smite](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=160) (p. 160) | P | — | — | Implemented; [Paladin](FEATS-GUIDE.md#docs-paladin-smites) |
| [Shield](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=161) (p. 161) | S, W | MI | [#41](https://github.com/stdarg/OpenGoldBox/issues/41) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-shield) |
| [Shield of Faith](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=162) (p. 162) | C, P | MI, Devotion | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Paladin](FEATS-GUIDE.md#docs-paladin-buffs-and-concentration) |
| [Sleep](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=163) (p. 163) | B, S, W | MI, Temperate | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-sleep-hideous-laughter-and-color-spray) |
| [Thunderwave](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=169) (p. 169) | B, D, S, W | MI, Evoker | [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-burning-hands-thunderwave-and-shatter) |


<a id="spell-inventory-level-two-spells"></a>
### Level-two spells

| Spell / SRD page | Normal lists | Additional routes | Further dependencies | Status / work |
| --- | --- | --- | --- | --- |
| [Acid Arrow](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=107) (p. 107) | W | Evoker | — | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-acid-arrow-mind-spike-and-ray-of-enfeeblement) |
| [Aid](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=107) (p. 107) | B, C, D | Life | — | Implemented; [Cleric](FEATS-GUIDE.md#docs-cleric-aid) |
| [Barkskin](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=112) (p. 112) | D | — | — | Implemented; [Druid](FEATS-GUIDE.md#docs-druid-spellcasting-primal-order-and-the-circle-of-the-land) |
| [Blindness/Deafness](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=113) (p. 113) | B, C, S, W | — | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented: blindness only ([DEAF-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-deaf-1-2026-10-13-blindnessdeafness-without-deafness)); [Status effects](RECOVERY-GUIDE.md#status-effects) |
| [Blur](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=114) (p. 114) | S, W | Arid | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-blur-mirror-image-and-magic-weapon) |
| [Darkness](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=122) (p. 122) | S, K, W | Evoker | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43), [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-invisibility-see-invisibility-and-darkness) |
| [Dragon’s Breath](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=126) (p. 126) | S, W | Draconic | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-dragons-breath) |
| [Enlarge/Reduce](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=127) (p. 127) | B, D, S, W | — | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#44](https://github.com/stdarg/OpenGoldBox/issues/44) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-enlargereduce) |
| [Flame Blade](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=132) (p. 132) | D, S | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Druid](FEATS-GUIDE.md#docs-druid-flame-blade-moonbeam-spike-growth-and-heat-metal) |
| [Flaming Sphere](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=132) (p. 132) | D, S, W | Evoker | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-flaming-sphere) |
| [Gust of Wind](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=138) (p. 138) | D, S, W | Evoker | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-gust-of-wind) |
| [Heat Metal](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=139) (p. 139) | B, D | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; monsters by [creature equipment](RECOVERY-GUIDE.md#docs-creature-equipment); [Druid](FEATS-GUIDE.md#docs-druid-flame-blade-moonbeam-spike-growth-and-heat-metal) |
| [Hold Person](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=141) (p. 141) | B, C, D, S, K, W | Polar | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Cleric](FEATS-GUIDE.md#docs-cleric-hold-person-and-paralyzed) |
| [Invisibility](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=143) (p. 143) | B, S, K, W | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-invisibility-see-invisibility-and-darkness) |
| [Knock](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=143) (p. 143) | B, S, W | — | [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-knock) |
| [Lesser Restoration](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=144) (p. 144) | B, C, D | Life | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented for Clerics (Blinded, Paralyzed, Poisoned; nothing deafens yet); [Cleric](FEATS-GUIDE.md#docs-cleric-life-domain-level-3) |
| [Magic Weapon](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=146) (p. 146) | S, W | — | — | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-blur-mirror-image-and-magic-weapon) |
| [Mind Spike](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=149) (p. 149) | S†, K, W | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-acid-arrow-mind-spike-and-ray-of-enfeeblement) |
| [Mirror Image](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=150) (p. 150) | B, S, K, W | — | [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-blur-mirror-image-and-magic-weapon) |
| [Misty Step](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=150) (p. 150) | S, K, W | Temperate | — | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-misty-step) |
| [Moonbeam](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=150) (p. 150) | D | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Druid](FEATS-GUIDE.md#docs-druid-flame-blade-moonbeam-spike-growth-and-heat-metal) |
| [Prayer of Healing](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=154) (p. 154) | C | — | [#30](https://github.com/stdarg/OpenGoldBox/issues/30), [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | Implemented for Clerics as a camp spell; [Cleric](FEATS-GUIDE.md#docs-cleric-prayer-of-healing) |
| [Protection from Poison](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=157) (p. 157) | C, D | — | [#35](https://github.com/stdarg/OpenGoldBox/issues/35) | Implemented; [Cleric](FEATS-GUIDE.md#docs-cleric-sanctuary-warding-bond-and-protection-from-poison) |
| [Ray of Enfeeblement](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=157) (p. 157) | K, W | — | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-acid-arrow-mind-spike-and-ray-of-enfeeblement) |
| [Scorching Ray](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=159) (p. 159) | S, W | Evoker, Fiend | — | Implemented: rays aimed one by one ([SPLIT-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-split-1-2026-10-13-aiming-darts-and-rays)) |
| [See Invisibility](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=160) (p. 160) | B, S, W | — | [#46](https://github.com/stdarg/OpenGoldBox/issues/46) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-invisibility-see-invisibility-and-darkness) |
| [Shatter](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=161) (p. 161) | B, S, W | Evoker | [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-burning-hands-thunderwave-and-shatter) |
| [Silence](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=162) (p. 162) | B, C | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43), [#174](https://github.com/stdarg/OpenGoldBox/issues/174) | Implemented; [Cleric](FEATS-GUIDE.md#docs-cleric-resistance-and-silence) |
| [Spike Growth](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=164) (p. 164) | D | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Druid](FEATS-GUIDE.md#docs-druid-flame-blade-moonbeam-spike-growth-and-heat-metal) |
| [Spiritual Weapon](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=165) (p. 165) | C | — | [#38](https://github.com/stdarg/OpenGoldBox/issues/38) | Implemented; [Cleric](FEATS-GUIDE.md#docs-cleric-spiritual-weapon) |
| [Warding Bond](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=173) (p. 173) | C | — | — | Implemented; [Cleric](FEATS-GUIDE.md#docs-cleric-sanctuary-warding-bond-and-protection-from-poison) |
| [Web](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf#page=174) (p. 174) | S, W | Tropical | [#35](https://github.com/stdarg/OpenGoldBox/issues/35), [#38](https://github.com/stdarg/OpenGoldBox/issues/38), [#43](https://github.com/stdarg/OpenGoldBox/issues/43) | Implemented; [Wizard](FEATS-GUIDE.md#docs-wizard-grease-and-web) |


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

Decision [DM-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells)
(2026-09-30) removed these spells as an intentional SRD exception. Their effects
are narrative, social or exploration-only and need a DM to adjudicate; this
scripted campaign has none. Ritual casting (including Wizard Ritual Adept) and
the invocations and features that exist only to cast them (Mask of Many Faces,
Misty Visions, Pact of the Chain, Wild Companion, Druidic's Speak with Animals)
are removed too. Spells with a combat, lighting, trap, item or encumbrance
effect stay.

- Cantrips (8): Druidcraft, Elementalism, Mage Hand, Mending, Message, Minor
  Illusion, Prestidigitation, Thaumaturgy. (Guidance was removed here too and
  restored by [GUIDE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-guide-1-2026-10-12-guidance-restored).)
- Level one (12): Alarm, Comprehend Languages, Create or Destroy Water, Detect
  Evil and Good, Detect Poison and Disease, Disguise Self, Find Familiar,
  Illusory Script, Purify Food and Drink, Silent Image, Speak with Animals,
  Unseen Servant.
- Level two (12): Animal Messenger, Arcane Lock, Arcanist’s Magic Aura, Augury,
  Detect Thoughts, Enhance Ability, Gentle Repose, Locate Animals or Plants,
  Locate Object, Magic Mouth, Rope Trick, Zone of Truth.

Enhance Ability returns only on the original's Strength scrolls, for Strength
checks
([MAGIC-6](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-6-2026-10-20-spell-scrolls)); it is on no
class list.


<a id="spell-inventory-removed-nothing-to-act-on-in-this-game"></a>
### Removed: nothing to act on in this game

Decision [DM-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-dm-3-2026-10-04-spells-a-crpg-cannot-use)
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
([MAGIC-6](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-6-2026-10-20-spell-scrolls)).


<a id="spell-inventory-attribution"></a>
### Attribution

This work includes material from the System Reference Document 5.2.1 (“SRD 5.2.1”) by Wizards of the Coast LLC, available at https://www.dndbeyond.com/srd. The SRD 5.2.1 is licensed under the Creative Commons Attribution 4.0 International License, available at https://creativecommons.org/licenses/by/4.0/legalcode.

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#spell-inventory).

<a id="levels-5-10-inventory"></a>
## Levels five through ten

Planning inventory for raising the cap from level 4 to level 10 for the twelve
SRD classes and their twelve SRD subclasses ([plan](PROJECT-REFERENCE.md#levels-5-10), #176). It
is a factual extract plus a proposed spell triage. The triage itself is a
proposal; the decisions are recorded in [SRD-DECISIONS](SRD-CONTENT-REFERENCE.md#docs-srd-decisions).
[LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510) adopted it and kept
all nine UNSURE spells; later entries (LEVELS-2 to LEVELS-5) settled the rest.
Every kept spell is implemented
([final reconciliation](RECOVERY-GUIDE.md#docs-srd-coverage-final-reconciliation-185)). The
grep findings and open decisions below describe the code and questions as
they stood before that work.

**Sources.** [SRD 5.2.1](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf), extracted with `pdftotext`. Page numbers are
the printed page numbers in the page footers ("NN System Reference Document
5.2.1"). I checked them against the PDF: PDF page N carries footer N (pp. 107,
150 and 175 checked). The two-column layout mixes text in the extraction, so
every spell entry was re-read from a single-column (`pdftotext` reading-order
or column-cropped) extraction of the same PDF. Repo context: `docs/SRD-CONTENT-REFERENCE.md`
(DM-1, DM-2, DM-3, SCOPE-1, SCOPE-2, CLASS-2, CLASS-10, CLASS-11, COVER-1,
MELEE-1, HIDE-1), `docs/SRD-CONTENT-REFERENCE.md` and `docs/PROJECT-REFERENCE.md`
at `cac3d9fa`.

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

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#levels-5-10-inventory).

<a id="levels-11-15-inventory"></a>
## Levels eleven through fifteen

Planning inventory for raising the cap from level 10 to level 15 for the twelve
SRD classes and their twelve SRD subclasses: Berserker, Lore, Life, Land,
Champion, Open Hand, Devotion, Hunter, Thief, Draconic, Fiend and Evoker (the
same set as the [levels 5–10 inventory](SRD-CONTENT-REFERENCE.md#levels-5-10-inventory)). Level 15
is SCOPE-1's rules-library target. This file is a factual extract plus a
proposed triage. The triage and feature notes are proposals; the decisions
are recorded in [SRD-DECISIONS](SRD-CONTENT-REFERENCE.md#docs-srd-decisions), where
[LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15) and
[LEVELS-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-3-2026-10-15-the-open-decisions-of-levels-1115)
settled them: every UNSURE spell is kept but Clone, which is cut. Every kept
spell and feature is implemented
([final reconciliation](RECOVERY-GUIDE.md#docs-srd-coverage-final-reconciliation-185)).

**Sources.** [SRD 5.2.1](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf), extracted with `pdftotext` in reading order and
with `-layout`. Page numbers are the printed footer numbers, which match the
PDF page numbers (checked as in the 5–10 inventory). Class tables were read
from the layout text; features and spell entries from the reading-order text,
with headers the reading order mixed re-read from the layout text (see
"Cross-checks done"). Repo context: `docs/SRD-CONTENT-REFERENCE.md` (SCOPE-1, SCOPE-2,
DM-1, DM-2, DM-3, LEVELS-1, CAP-1, CLASS-2, CLASS-5, CLASS-8, CLASS-11,
COVER-1, DEAF-1, WILD-1, BARD-1, HEROIC-1, ADAPT-1, PUSH-1, FLEE-1) and the
levels 5–10 inventory, at `18e7e7bb`.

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
   Answered by [LEVELS-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-3-2026-10-15-the-open-decisions-of-levels-1115): all kept but Clone.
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

[Historical decisions and verification](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DOCUMENTATION-HISTORY.md#levels-11-15-inventory).

## Consolidated topics

- [SRD 5.2.1 demonstration content](#data-rules-srd-521-readme)
- [Approved decision register](#docs-srd-decisions)


<a id="data-rules-srd-521-readme"></a>
## SRD 5.2.1 demonstration content

`combat.rules` is a small, offline, curated combat pack, revision
`srd-5.2.1-demo.2`. The runtime validates it directly; it makes no HTTP requests.
Open5E provides reference data, while OpenGoldBox implements executable behavior.

`open5e-bandit.json` is the complete Open5E response fetched on 2026-09-06 from:

https://api.open5e.com/v2/creatures/?document__key=srd-2024&name__iexact=Bandit

The document filter deliberately excludes other editions and third-party
sources. Open5E labels this source "System Reference Document 5.2"; the curated
fields and implemented mechanics target the official 5.2.1 PDF. Original
download SHA-256:

`02B3D648E395CCEABDD238CE8AA1199B5C5B205A2F9F83E3A2DA93F97386EEEB`

The Bandit profile retains AC 12, HP 11, initiative +1, speed 30, scimitar +3
for 1d6+1, and light crossbow +3 for 1d8+1 at 80/320 feet. Damage types in
this response require checking the action text: the structured primary type is
null while the extra-damage-type field contains the type. The pack's
`damage_types` rows record each attack's type, and the module resolves it.

<a id="data-rules-srd-521-readme-slums-monsters"></a>
### Slums monsters

The original Slums monsters are SRD stat blocks
([MON-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-mon-1-2026-10-02-original-monsters-as-srd-stat-blocks)).
Each Open5E response was fetched on 2026-10-02 and is retained here:

| Rows | Stat block | Source | Response | SHA-256 |
| --- | --- | --- | --- | --- |
| `slums-kobold*` | Kobold Warrior | SRD 5.2 (`srd-2024`) | `open5e-kobold-warrior.json` | `9929C60A397A73A5D61E75DC50FD9FECFF42EF6F299C6267B210F2B76D16B6B6` |
| `slums-goblin*` | Goblin Warrior | SRD 5.2 (`srd-2024`) | `open5e-goblin-warrior.json` | `8FCFA3B9263B1CF4BC1CD6F7B36AC0892FAFCFFA8A4A2FB48EDC18DD2FC1E2D3` |
| `slums-orc*` | Orc | SRD 5.1 (`srd-2014`) | `open5e-orc.json` | `8AD2F367656EBB0AC1DADE6C28D619FEB6FE16F844699D4208C78D3B3E3CEE54` |
| `slums-bugbear` | Bugbear Warrior | SRD 5.2 (`srd-2024`) | `open5e-bugbear-warrior.json` | `4FEE28307486692A34C1583EC70757337D21BD929911950BC241592F4A10F994` |
| `slums-hobgoblin` | Hobgoblin Warrior | SRD 5.2.1 | none | none |
| `ogre` | Ogre | SRD 5.2.1 | none | none |
| `troll`, `gnoll-warrior` | Troll, Gnoll Warrior | SRD 5.2 (`srd-2024`) | in the [MONSTER-3 table](#data-rules-srd-521-readme-valjevo-castle-monsters) | (below) |
| `slums-magic-user` | a level-3 Wizard profile | authored | none | none |

Queries: `https://api.open5e.com/v2/creatures/?document__key=<source>&name__iexact=<name>`.
The 2024 SRD has no orc, so the Orc is an exception to this pack's 5.2.1
source; the Lizardfolk ([Kuto's Well](#data-rules-srd-521-readme-kutos-well-monsters))
is the other. Rows keep each block's AC, HP, initiative, speed, attacks, saving
throws, damage types and size. Supplemental rows add the supported traits:
`pack_tactics` (Kobold Warrior), `advantage_damage` (Goblin Warrior's extra
1d4) and `aggressive` (Orc). By decision, Sunlight Sensitivity and Nimble Escape
are omitted, and the Bugbear's Grab is a 5-foot attack without a grapple, its
Light Hammer a thrown attack without the grappled Advantage.

A `-leader` row is its base stat block wearing the armor its original record
readies (AC 16 for kobold, goblin and orc leaders; `slums-kobold-leader-sword`,
record 11, readies only studded leather and keeps AC 14). Only
`slums-orc-leader-archer`, for the orc leader whose combat icon shows a bow,
replaces the Javelin with a Longbow (+3, 1d8+1, 150/600).

The last four rows are the Slums' set encounters
([audit](PROJECT-REFERENCE.md#docs-audits-slums-encounter-balance)). Hobgoblin
leaders use the Hobgoblin Warrior row, as their record readies no armor. The
Troll's three Rends, Regeneration and Charge are rows; its Loathsome Limbs are
left out (MONSTER-3). The magic-user defending Ohlo is a level-3 Wizard (SRD
5.2.1 has no apprentice mage): Fire Bolt and Magic Missile with four level-one
slots, Intelligence 16 and a dagger. No Open5E response is saved for the
Hobgoblin Warrior or the Ogre. The hobgoblin and ogre records also fight in
Podol Plaza, the Cadorna Textile House and the Temple of Bane, and the
hobgoblins in Sokal Keep.

<a id="data-rules-srd-521-readme-kutos-well-monsters"></a>
### Kuto's Well monsters

Kuto's Well's monsters ([audit](PROJECT-REFERENCE.md#docs-audits-kutos-well)):

| Rows | Stat block | Source | Response | SHA-256 |
| --- | --- | --- | --- | --- |
| `lizardfolk` | Lizardfolk | SRD 5.1 | none | none |
| `giant-lizard` | Giant Lizard | SRD 5.2.1 | none | none |
| `gnoll-warrior` | Gnoll Warrior | SRD 5.2 (`srd-2024`) | `open5e-gnoll-warrior.json` | (below) |
| `norris-the-gray` | Bandit Captain | SRD 5.2 (`srd-2024`) | `open5e-bandit-captain.json` | (below) |

SRD 5.2.1 has no Lizardfolk, so it comes from SRD 5.1, as the Orc does (see
the [attribution](../README.md)): two melee attacks a turn and a javelin at
range. The Gnoll Warrior has its once-a-day Rampage. Norris the Gray wears his
studded leather (AC 15) and keeps the Scimitar and its Parry; the stat block's
Pistol is omitted. Each has its stat block's Hit Points. No Open5E response is
saved for the Lizardfolk or the Giant Lizard. The lizardfolk, giant lizard and
gnoll records also fight in the eastern wilderness, and the lizardfolk and
giant lizard in the lizard men's keep.

<a id="data-rules-srd-521-readme-podol-plaza-monsters"></a>
### Podol Plaza monsters

Podol Plaza's buccaneer in the Pitt
([audit](PROJECT-REFERENCE.md#docs-audits-podol-plaza),
[PODOL-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-podol-1-2026-10-22-podol-plaza)):

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `buccaneer` | Pirate | `open5e-pirate.json` | (below) |

It has the stat block's Hit Points: two Dagger attacks, thrown 20/60, one of
them traded for Enthralling Panache. The plaza's other monsters are Slums rows.

<a id="data-rules-srd-521-readme-cadorna-textile-house-monsters"></a>
### Cadorna Textile House monsters

The Cadorna Textile House's monsters are SRD 5.2.1 stat blocks
([audit](PROJECT-REFERENCE.md#docs-audits-cadorna-textile-house),
[CADORNA-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-cadorna-1-2026-10-24-the-cadorna-textile-house)).
Each Open5E response was fetched on 2026-10-24 (`srd-2024`) and is retained here:

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `skeleton` | Skeleton | `open5e-skeleton.json` | `943A7325C9A0F8149737A2FD8934404383441A8FFF1998574F459545D190A1D5` |
| `giant-frog` | Giant Frog | `open5e-giant-frog.json` | `098AABC1C09555D238C17AB17A6E0DFCE7994DA2CA52F25AEC008FF5C1C5CD4C` |
| `giant-scorpion`, `large-scorpion` | Giant Scorpion | `open5e-giant-scorpion.json` | `A6074EE3FDAAA4CF1A85513F576AA83734D9CD124DC84F13541D99729BD99530` |
| `wight` | Wight | `open5e-wight.json` | `E6EDD76FB2CAE5880136D6E000F14C7EB85173A93962A4199500D7C90B7017B8` |
| `grishnak` | Priest | `open5e-priest.json` | `5BFA33E9EE1713A6BBBCEA57B48164694FB71A227D8EAE06093567D6E7AE1DBC` |
| `skullcrusher` | Tough | `open5e-tough.json` | `91473AABCF59135925AD6A3EB286CD25152B1A49A6C2A22A06433E8A1F0E6372` |

The responses leave damage vulnerabilities, resistances and immunities and the
Priest's daily uses empty; those come from the SRD 5.2.1 PDF: the Skeleton's
Vulnerability to Bludgeoning and Immunity to Poison, the Wight's Resistance to
Necrotic and Immunity to Poison, and the Priest's Spirit Guardians once a day
and Divine Aid three times a day. By decision the Wight and the Large Scorpion
keep the original's Hit Points (23 and 10), the Giant Frog has no Grapple or
Swallow, and the Giant Scorpion's Claws no grapple. New rows: `last_attack`
(the Multiattack's last attack, the Sting), `multiattack_ranged`, `life_drain`,
`sunlight_sensitivity` (also on the kobolds), `innate` (daily spell pools) and
`evil`.

<a id="data-rules-srd-521-readme-mendors-library-monsters"></a>
### Mendor's Library monsters

Mendor's Library's monsters are SRD 5.2.1 stat blocks
([audit](PROJECT-REFERENCE.md#docs-audits-mendors-library),
[MENDOR-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-mendor-1-2026-10-24-mendors-library)).
Each Open5E response was fetched on 2026-10-24 (`srd-2024`) and is retained here:

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `specter` | Specter | `open5e-specter.json` | `A104A532C248E82A811C10A8B4A125963C7F359D7C144799CF799378B91FA5AB` |
| `basilisk` | Basilisk | `open5e-basilisk.json` | `C87406EC4020A6F07E81464F88F51ABABC43D648BC5C142438C38B13BDEAF354` |
| `mad-man` | Guard | `open5e-guard.json` | `62B49565F6250D60D710E60003CEAF78B7EF44153BAEE2F7064D23D1EB80C18C` |

The Specter's Resistances, Immunities and condition Immunities come from the
SRD 5.2.1 PDF. Each keeps the original's Hit Points (38, 31 and 7). New rows:
`life_drain_attack`, `flies`, `incorporeal`, `condition_immunity` (SRD
condition names) and `petrifying_gaze creature dc recharge`.

<a id="data-rules-srd-521-readme-central-wilderness-monsters"></a>
### Central Wilderness monsters

The Central Wilderness's monsters are SRD 5.2.1 stat blocks
([audit](PROJECT-REFERENCE.md#docs-audits-central-wilderness),
[OVERLAND-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-overland-1-2026-10-24-the-wilderness-map)).
Each Open5E response was fetched on 2026-10-24 (`srd-2024`) and is retained here:

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `drider` | Drider | `open5e-drider.json` | `CF516165FDACEDFE5BDD07FC6F15C55E84163880F9BC858BD029E602F9D693A2` |
| `stirge` | Stirge | `open5e-stirge.json` | `FC86A8852699B6511D775069B4897EE299E738F61DA3C948667838EFA36560A2` |
| `bandit-captain` | Bandit Captain | `open5e-bandit-captain.json` | `755DEF9D6872843EA75FC6551D60B475AD40AF0018D3A4E68C3793DD2CF3CA38` |
| `displacer-beast` | Owlbear | `open5e-owlbear.json` | `A2454F0E7DA6BD3A3ADB6EE074D9C0A32D2384E3EF8A311403746B590BB1B4CF` |
| `wilderness-bandit` | Bandit | `open5e-bandit.json` | (above) |
| `mutant-lizardfolk` | Lizardfolk (SRD 5.1) | none | none |

Each keeps the original's Hit Points. The mutant lizard men are the Kuto's
Well Lizardfolk with 18 Hit Points; the lizard men's keep's Drythh
([LIZARD-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-lizard-1-2026-10-25-the-lizard-mens-keep))
and the Pyramid's laboratories use the same row. New rows: `attach creature count sides
type` (the drain while attached), `web_walker`, and `innate` uses
`rechargeN`.

<a id="data-rules-srd-521-readme-kovel-mansion-monsters"></a>
### Kovel Mansion monsters

Kovel Mansion's thieves are SRD 5.2.1 stat blocks
([audit](PROJECT-REFERENCE.md#docs-audits-kovel-mansion),
[KOVEL-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-kovel-1-2026-10-24-kovel-mansion)).
The Open5E response was fetched on 2026-10-24 (`srd-2024`) and is retained here:

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `kovel-thief` | Bandit | `open5e-bandit.json` | (above) |
| `kovel-master-thief` | Spy | `open5e-spy.json` | `38C5CE5513F9CC469DA515529B923B4C88708AF06E9D706E83CC6BDEFF35E762` |

Each keeps the original's Hit Points (4 and 28). New row: `cunning_action
creature`, the Rogue's Cunning Action. Since 2026-12-10 the same rows, with
`zhent-corporal` (record 54), also fight New Phlan's tavern brawl (records 45
and 51).

<a id="data-rules-srd-521-readme-temple-of-bane-monsters"></a>
### Temple of Bane monsters

The Temple of Bane's monsters reuse retained responses
([audit](PROJECT-REFERENCE.md#docs-audits-temple-of-bane),
[BANE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-bane-1-2026-10-24-the-temple-of-bane)):

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `bane-cleric` | Priest | `open5e-priest.json` | (above) |
| `bane-orc-archer` | Orc (SRD 5.1) | `open5e-orc.json` | (above) |

The cleric keeps the original's 25 Hit Points; the archers shoot a Shortbow
(+3, 1d6 + 1 Piercing, 80/320 feet) in place of the Orc's Javelin.

<a id="data-rules-srd-521-readme-nomad-camp-monsters"></a>
### Nomad camp monsters

The nomad camp's monsters ([audit](PROJECT-REFERENCE.md#docs-audits-nomad-camp),
[NOMAD-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-nomad-1-2026-10-24-the-nomad-camp)).
The Warrior Veteran's Open5E response was fetched on 2026-10-24 (`srd-2024`):

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `hassad` | Warrior Veteran | `open5e-warrior-veteran.json` | `6AED9B1464F18369A80638420B2ECFCECB209832D5E437659B7F2A20D4622257` |
| `nomad-guard` | Bandit Captain | `open5e-bandit-captain.json` | (above) |
| `nomad-shaman` | the `slums-magic-user` Wizard profile | none | none |

Each keeps the original's Hit Points (45, 30 and 20).

<a id="data-rules-srd-521-readme-pyramid-monsters"></a>
### Pyramid monsters

The Pyramid's monsters ([audit](PROJECT-REFERENCE.md#docs-audits-pyramid),
[PYRAMID-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-pyramid-1-2026-10-24-the-pyramid)).
Each Open5E response was fetched on 2026-10-24 (`srd-2024`):

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `minotaur` | Minotaur of Baphomet | `open5e-minotaur-of-baphomet.json` | `5F861981DC0B7F5ADCC823BD38483EB118C93D563F81E0A344CEF7993EBE01AA` |
| `trapped-acolyte` | Priest Acolyte | `open5e-priest-acolyte.json` | `44D66C1471AD22E6CFAF646187B62AA689AA671ACDA27740CACF7AC40AB87041` |
| `yarash` | Mage | `open5e-mage.json` | `2742260A80AAA1BD26AEF3A445FE230F91BD93EDE94A2D11638D839469B338C2` |
| `trapped-fighter`, `trapped-veteran` | Warrior Veteran | `open5e-warrior-veteran.json` | (above) |

Each keeps the original's Hit Points (33, 8, 27, 45 and 50). The Minotaur's
Gore, and the Mage's Fly and Protective Magic, are not modeled.

<a id="data-rules-srd-521-readme-wilderness-window-monsters"></a>
### Wilderness window monsters

The western and eastern wilderness windows' monsters
([west](PROJECT-REFERENCE.md#docs-audits-western-wilderness),
[east](PROJECT-REFERENCE.md#docs-audits-eastern-wilderness)). Each Open5E response was
fetched on 2026-10-25 (`srd-2024`):

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `quickling` | Sprite | `open5e-sprite.json` | `F84D181922F983953E081C78947FB4BB3794BBE3AA73D6678AAB33A9E07CFA80` |
| `ankheg` | Ankheg | `open5e-ankheg.json` | `9656358FB2D77D4090876B514763BF3DECDE5BE0D8550C2D904FD7B171E75054` |
| `centaur` | Centaur Trooper | `open5e-centaur-trooper.json` | `0EDB6E44FCB9820868911176F8340C288974BE2933AC0495AC242D5B0800970B` |
| `venomous-snake` | Giant Venomous Snake | `open5e-giant-venomous-snake.json` | `05E93CF9FE16A5C9379D7738A555BA2DC0F020655FA3C554339A65710F5F764D` |
| `tiger` | Tiger | `open5e-tiger.json` | `541CD5AC63B5C32675B863ED283BC618F06E1523C45B09DD04E66A9F6A67AE6D` |
| `wild-boar` | Boar | `open5e-boar.json` | `375BDCEBEE3D8516BBE05E94281F4D578975542E743363AF9770E400D6D8570F` |
| `hippogriff` | Hippogriff | `open5e-hippogriff.json` | `862C3FA8A3B91CD45DCBC7D20C5A613294487E12E34049AA20BF74C0A306948C` |
| `wyvern` | Wyvern | `open5e-wyvern.json` | `27F3EC5A4E09EFE8F1609901413FBD418E3605B7C885992CBEEABC3818251F95` |
| `phase-spider` | Phase Spider | `open5e-phase-spider.json` | `E3C63FF10C063B2C08E55772FF0AAD6F6A6987AB57139AB25022C3E9FEE9CD5E` |
| `zhent-corporal` | Guard | `open5e-guard.json` | (above) |
| `giant-mantis` | Giant Scorpion's Claws | `open5e-giant-scorpion.json` | (above) |
| `thri-kreen` | Warrior Veteran | `open5e-warrior-veteran.json` | (above) |

Each keeps the original's Hit Points. New rows: `bloodied_fury`, `charge`,
`prone_on_hit`, `prone_large` and `nimble_escape`.

<a id="data-rules-srd-521-readme-kobold-caves-monsters"></a>
### Kobold caves monsters

The kobold caves' efreeti ([audit](PROJECT-REFERENCE.md#docs-audits-kobold-caves)). The
Open5E response was fetched on 2026-10-25 (`srd-2024`):

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `efreeti` | Efreeti | `open5e-efreeti.json` | `B753821A4C618D2DBC9E9D43B17FDF11F7DAA88BAABEF9AFE7E2CED90C0CE763` |

It keeps the original's 55 Hit Points.

<a id="data-rules-srd-521-readme-valhingen-graveyard-monsters"></a>
### Valhingen Graveyard monsters

Valhingen Graveyard's undead and wolves
([audit](PROJECT-REFERENCE.md#docs-audits-valhingen-graveyard)). Each Open5E response was
fetched on 2026-10-25 (`srd-2024`):

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `wraith` | Wraith | `open5e-wraith.json` | `0485B8649AC9463F89314E1B34A0F0E872C2B98374EFF4B8043D8D3789C0E98E` |
| `giant-skeleton` | Minotaur Skeleton | `open5e-minotaur-skeleton.json` | `03C0A26E0750667E63B8018B94ED52FC057080A2EB9A05D1F4CF13103E87487E` |
| `juju-zombie` | Ogre Zombie | `open5e-ogre-zombie.json` | `79F55B379EFB00AE68C88DE72F1206DDC2FA1116E54DC55BAD38451E6EAF48E0` |
| `mummy` | Mummy | `open5e-mummy.json` | `BF89F266789B7D87E2E913500169B0DA28DE46FE3D0E4FE36552732026987B25` |
| `vampire`, `weakened-vampire` | Vampire | `open5e-vampire.json` | `97A9678B91671AFC175FD86925C1BB53CB7413BBD01441CA5185942E6668E02C` |
| `wolf` | Wolf | `open5e-wolf.json` | `F68A8D97592A10620F342A2CA97CD449F62D18C8D338098EBABE594B08E434B8` |
| `risen-specter` | Specter | `open5e-specter.json` | (above) |
| `graveyard-mystic` | the `nomad-shaman` level-4 Wizard profile | none | none |

Each keeps the original's Hit Points, but `risen-specter`, the Specter the
Wraith's Create Specter raises, has the stat block's 22. Stojanow Gate's
record 24 also uses the mystic's row. Where this response and the SRD 5.2.1
PDF differ, the rows follow the PDF: the Wraith's Bludgeoning, Piercing and
Slashing Resistances, the Minotaur Skeleton's Bludgeoning Vulnerability and
the Mummy's Fire Vulnerability.

New rows (2026-10-25): `dreadful_glare creature dc range`, a Mummy's Dreadful
Glare with its Multiattack; `rotting_curse creature`, whose melee hits curse
as the Mummy's Rotting Fist does; and `bite creature dc count sides bonus
count sides`, a Vampire's Bite, its Piercing then its Necrotic dice. The vampire's
Charm is an `innate` Charm Person (DC 17).

<a id="data-rules-srd-521-readme-stojanow-gate-monsters"></a>
### Stojanow Gate monsters

Stojanow Gate's giants ([audit](PROJECT-REFERENCE.md#docs-audits-stojanow-gate)). Each
Open5E response was fetched on 2026-10-25 (`srd-2024`):

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `hill-giant` | Hill Giant | `open5e-hill-giant.json` | `E80F67FCB3E710E1E448478462D794079D704E6C91F0DEC0FB1D9256F45BBC7D` |
| `ettin` | Ettin | `open5e-ettin.json` | `B566FCA1D317770D6DE4262C105B995073FE97E54577752716E307ADE21B8862` |

Each keeps the original's Hit Points.

<a id="data-rules-srd-521-readme-valjevo-old-town-monsters"></a>
### Valjevo old town monsters

The old town's fire giants ([audit](PROJECT-REFERENCE.md#docs-audits-valjevo-old-town)).
The Open5E response was fetched on 2026-10-25 (`srd-2024`):

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `fire-giant` | Fire Giant | `open5e-fire-giant.json` | `AB2611D8384D2FCD65DA9667CD5B6E3D1E35EB384661CB1B5B4CE020B27BA31A` |
| `bane-priest` | Priest | `open5e-priest.json` | (above) |

Each keeps the original's Hit Points (59 and 29). `bane-priest` is the
temple's priest, the Temple of Bane's Priest; New Phlan's record 83 uses it too.

<a id="data-rules-srd-521-readme-valjevo-castle-monsters"></a>
### Valjevo Castle monsters

Valjevo Castle's medusa, guards and Tyranthraxus
([audit](PROJECT-REFERENCE.md#docs-audits-valjevo-castle)). Each Open5E response was
fetched on 2026-10-25 (`srd-2024`):

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `medusa` | Medusa | `open5e-medusa.json` | `21E6748CA7AB45E535562DDF8600CD5F01E030BE89752A45DDA9A5C880BAF63A` |
| `tyranthraxus` | Adult Bronze Dragon | `open5e-adult-bronze-dragon.json` | `E99FDAE6AE9825FCCC6F5722B94152315C0EDF45B3B4CC9692B670C126E75116` |
| `castle-knight` | Knight | `open5e-knight.json` | `A89C498B0F6B71AAFAE4FBEB291F7D50E3780E6D6D6C258269A5709D47585276` |
| `impostor` | Warrior Veteran | `open5e-warrior-veteran.json` | (above) |
| `castle-mage` | the `nomad-shaman` level-4 Wizard profile | none | none |

Each keeps the original's Hit Points, but the Knight has its own 52 rather
than the original's 87. `impostor` is Tyranthraxus's impostor, and
`castle-mage` his mages; the Zhentil outpost's record 86 also uses
`castle-mage`. New rows: `breath creature spell dc
recharge`, a monster's breath weapon (Tyranthraxus's `lightning_breath`), and
`parry creature bonus`, the AC a monster's Reaction adds against a melee hit
(the Bandit Captain's, Warrior Veteran's and Knight's 2).

Monster ability rows (2026-10-25,
[MONSTER-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-2-2026-10-25-legendary-actions-and-monster-riders)):
`legendary creature uses option...`, Legendary Actions (`beguile`,
`deathless_strike`, `guiding_light`, `pounce`, `thunderclap`);
`legendary_resistance creature uses`; `repulsion_breath creature dc`, in place
of the Multiattack's last attack; `hampering creature melee|ranged|last` and
`poisoning creature melee|ranged|last [own_turn]`, hit riders (`last` is the
`last_attack` row's attack, whose extra damage dice may now be `0 0 type`);
`pushing creature melee|ranged feet`; `hit_advantage creature`;
`captains_charm creature dc range`; `riposte creature bonus`, a Parry that
strikes back; `create_specter creature limit undead`; `flyby creature`; `magic_resistance creature`; and
`protective_magic creature uses`.

Monster ability rows (2026-10-28,
[MONSTER-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-3-2026-10-28-the-last-monster-abilities)):
`paralyzing_claw creature dc bonus count sides modifier type`, a Ghoul's Claw
in place of its Multiattack at a creature it can paralyze; `gore creature
feet charge_count charge_sides bonus count sides modifier type`, a Minotaur's
Gore after a charge; `paralyzing_venom creature`; `ethereal_jaunt creature`;
`bonus_charge creature`, a Troll's Charge; `rampage creature`; and
`trampling_charge creature dc count sides modifier recharge`. Their stat
blocks' Open5E responses were fetched on 2026-10-28 (`srd-2024`):

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `troll` | Troll | `open5e-troll.json` | `E8216613425FA9EEDE12CCB4B9ADEA271D3484B3A46A77BC7F62BB6FAD7868C5` |
| `gnoll-warrior` | Gnoll Warrior | `open5e-gnoll-warrior.json` | `DAAEA4C66E97C6A625BE9FA1F62CBCF0F01574C2C3666EAF05CEF098363B899D` |
| `ghoul` | Ghoul | `open5e-ghoul.json` | `D304321AA9404C622D397358CBCB97696A3A7765130633A935574905A5FA9195` |

Query: `https://api.open5e.com/v2/creatures/?key=srd-2024_<name>&depth=1`.

`innate_ranged creature [boulder]` marks a ranged attack that is no carried
weapon, a spell or a thrown rock, so a human-shaped creature from
[data/monsters](../dev_tools/combat_sprite_catalog/README.md#data-monsters-readme) keeps it without a ranged weapon;
`boulder` is drawn flying. Every other human-shaped creature shoots only with a
ranged weapon in its gear.

`off ability [creature]` leaves out an ability's rows, every creature's or one
creature's, to switch it off. The game's options (`settings.cfg`'s
`[monsters]`) switch the same abilities by difficulty without editing this
file. It takes these abilities: `advantage_damage`,
`attach`, `bite`, `bloodied_fury`, `bonus_charge`, `breath`, `captains_charm`,
`charge`, `create_specter`, `cunning_action`, `dreadful_glare`,
`enthralling_panache`, `ethereal_jaunt`, `flyby`, `gore`, `hampering`,
`hit_advantage`, `incorporeal`, `innate`, `last_attack`, `legendary`,
`legendary_resistance`, `life_drain`, `life_drain_attack`, `magic_resistance`,
`nimble_escape`, `pack_tactics`, `paralyzing_claw`, `paralyzing_venom`, `parry`, `petrifying_gaze`, `poisoning`, `prone_large`,
`prone_on_hit`, `protective_magic`, `pushing`, `rampage`, `regeneration`,
`repulsion_breath`, `riposte`, `rotting_curse`, `sunlight_sensitivity`,
`trampling_charge`, `undead_fortitude` and `web_walker`.

<a id="data-rules-srd-521-readme-western-wilderness-sites-monsters"></a>
### Western wilderness sites' monsters

The Buccaneers' base and the Zhentil outpost
([audit](PROJECT-REFERENCE.md#docs-audits-western-sites)). Each Open5E response was
fetched on 2026-10-25 (`srd-2024`):

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `pirate-captain` | Pirate Captain | `open5e-pirate-captain.json` | `D844B5DCC01395A9685CF39AF01C8849C9D618B3092700486B2664F65FFD8FA0` |
| `commandant` | Guard Captain | `open5e-guard-captain.json` | `566EF8910B5C58D1C203B18AE1E82CB781F77201E0F79D74F07B04491D8DD2AF` |
| `buccaneer-raider` | Pirate | `open5e-pirate.json` | `A4D01E2D3F75DDC3849B253B471A5EF8CE99A945456970F792EBE429C973E3D8` |
| `buccaneer-mate` | Warrior Veteran | `open5e-warrior-veteran.json` | (above) |
| `outpost-guard` | Guard | `open5e-guard.json` | (above) |

Each keeps the original's Hit Points.

<a id="data-rules-srd-521-readme-summoned-creatures"></a>
### Summoned creatures

The creatures spells bring into a fight
([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510),
[LEVELS-4](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-4-2026-10-16-wizard-spells-antimagic-field-and-summons))
are SRD 5.2.1 stat blocks from the PDF; no Open5E response is saved for them:

| Rows | Stat block | Response | SHA-256 |
| --- | --- | --- | --- |
| `zombie` | Zombie (Animate Dead) | none | none |
| `draconic-spirit-5` … `-9` | Draconic Spirit (Summon Dragon, p. 166), one row per spell level | none | none |
| `animated-object-5` … `-9` | Medium Animated Object (Animate Objects, p. 108), one row per spell level | none | none |
| `illusory-double` | Mislead's double (authored) | none | none |
| `giant-insect-centipede-4` … `-8`, `giant-insect-spider-4` … `-8`, `giant-insect-wasp-4` … `-8` | Giant Insect's centipede, spider and wasp (p. 135), one row per slot level | none | none |

Each has its stat block's Hit Points for the level. The Zombie has its Slam,
Poison Immunity and Undead Fortitude; the original's zombies (record 35 in the
Cadorna Textile House, Sokal Keep and Valhingen Graveyard) use the same row.
A Draconic Spirit, Animated Object or Giant Insect attacks with its summoner's
spell attack bonus, set when it appears. Mislead's double is intangible and
never fights.

<a id="data-rules-srd-521-readme-fixtures"></a>
### Fixtures

`vanguard`, `scout`, `adept`, and `healer` are authored combat fixtures, not
complete SRD class builds. None of these profiles claims to be an imported
Open5E monster stat block. The party casters deliberately carry only two
level-1 slots for this standalone example. Shared campaign characters instead
use [manual advancement to level 15](FEATS-GUIDE.md#docs-advancement), including
level-two slots and selected supported spells/feats.

To update content, fetch an explicitly filtered source, retain the response and
provenance, compare supported fields with the official SRD, revise the curated
pack, and run the native tests. Unknown mechanics need implementation or an
explicitly authored fixture; they must not disappear silently in an importer.
The first milestone does not include a general importer or database dependency.

The header defines a format version and content revision. Each `creature` line
has the fields listed in the pack comment. `casting_bonus` includes proficiency
2 for these level-1–4 fixtures. Spell mask bits are Fire Bolt=1, Cure Wounds=2,
Magic Missile=4. Optional `saves <key> <STR> <DEX> <CON> <INT> <WIS> <CHA>`
rows supply explicit saving throw bonuses. Optional `spellcasting <key>
<level-two-slots> <spell-mask>` rows add level-two casting; the additional mask
bits are Healing Word=8, Scorching Ray=16 and Blindness=32. Rows must follow the
creature they extend and may occur only once per kind. `blindness-adept` is the
authored existing-scene condition fixture. These supplemental rows preserve
loading of legacy authored packs, whose omitted save bonuses default to zero.
The module identity includes a fingerprint of the whole pack
after CRLF normalization; changing definitions invalidates old checkpoints.

See [NOTICE.md](../README.md#data-rules-srd-521-notice) for the required attribution. SRD-derived content is
CC BY 4.0; the repository's code license does not replace that attribution.

Sources: [official SRD](https://www.dndbeyond.com/srd),
[SRD 5.2.1 PDF](https://media.dndbeyond.com/compendium-images/srd/5.2/SRD_CC_v5.2.1.pdf),
[Open5E API documentation](https://open5e.com/api-docs).

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/data/rules/srd-5.2.1/README.md).

<a id="docs-srd-decisions"></a>
## Approved decision register

Authoritative working register of user decisions; begun 2026-09-24 from the
conversation and feature/handoff records, with later entries under their own
dates. These entries summarize approved scope, not verbatim transcripts. Preserve question IDs. If exact missing wording matters,
retrieve it before coding; do not reconstruct an approval from a summary.
A reply resolves only its question and does not resume a paused goal.

<a id="docs-srd-decisions-2026-09-30-simplification"></a>
### 2026-09-30 simplification

On 2026-09-30 the user reviewed which SRD 5.2.1 mechanics are worth their cost
in this scripted, DM-less computer RPG and approved six decisions. They
supersede the older entries they name below.

- [DM-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells): tool
  proficiencies, languages and spells that need a DM are removed.
- [AUTO-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-auto-1-2026-09-30-automatic-choices-with-logging): Savage Attacker,
  Sneak Attack, Hit Dice spending and Versatile grip are automatic and logged.
- [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation): no
  natural sleep in combat, no dropped gear, no rest resumption, death saves
  outside combat resolved at once, and Thrown weapons that work like ammunition.
- [SCOPE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-1-2026-09-30-level-cap-deferrals-and-rare-situations): level
  cap 15, multiclassing deferred, the pre-1.0 save cutoff, and rare-situation
  features not pursued.
- [DM-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-dm-2-2026-09-30-dm-adjudicated-spells-at-levels-38): DM-1 extends to
  the spell levels a level-15 cap brings in.
- [SCOPE-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-2-2026-09-30-exploration-halves-and-marginal-features):
  grappling dropped, exploration-only feature halves cut, marginal issues
  closed; Hide and multi-square creatures stay.

On 2026-10-02 [MON-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-mon-1-2026-10-02-original-monsters-as-srd-stat-blocks)
made original monsters SRD stat blocks and sized their encounters by an XP budget.

<a id="docs-srd-decisions-current-execution-agreement"></a>
### Execution agreement (2026-09-25, historical)

Note (2026-12-18): #193 closed on 2026-09-25; this records the agreement it ran
under.

The SRD goal resumed on 2026-09-25 for #193. Earlier workflow maintenance did
not itself authorize resumption. The user requires no silent scope expansion: defer new
work, or obtain explicit approval if an out-of-scope dependency blocks delivery.
Use fixed batches, approved controls, targeted reads, edits completed before
builds, focused checks and one appropriate final regression pass. Report actual
player outcomes and elapsed time at a 60-minute checkpoint (90-minute maximum).
See [workflow](PROJECT-REFERENCE.md#docs-srd-workflow) for the batch card and enforcement steps.
Questions remain numbered, visible in conversation and preceded by sound.

The historical pre-1.0 cutoff removed the old incomplete-choice repair flows.
Current [save compatibility](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration)
loads version 64 and migrates versions 59–63; it does not reject a campaign merely
because its rules version changed. Old-save training
choices (Q22 and the old-save entry), Q28's Review Training dialog, Q41's
old-Fighter replay, SCHOLAR-1's Review Training completion and WIZCHOICE's
Spellbook button/pending knowledge dialog no longer apply; the Workflow adoption
row's save-compatibility limit is lifted. Their gameplay scope still stands.

<a id="docs-srd-decisions-model-routing-adoption"></a>
### Model routing adoption

The user explicitly requested a durable model routing policy for this goal.
[SRD model routing policy](PROJECT-REFERENCE.md#docs-srd-model-routing) defines assignments, mandatory visible
selection, compact work packets, escalation after two unsuccessful fixes and
measurement of actual delivery cost. Creating the policy does not resume the goal
or authorize spawning agents/new tasks. Preserve the existing scope and approval
rules; do not silently change model settings.

<a id="docs-srd-decisions-rest-workflow-approval"></a>
### Rest workflow approval

Q29–31 are approved by the user's “Yes to all. Get to work.” This authorizes the
rest picker, sequential Hit Die controls and resumption dialog. The resumption
dialog and Q31–Q35/Q37 below are superseded by [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation) as marked. Current run status
is recorded in the handoff; these control approvals remain valid.
Future questions must be written directly in the conversation, not only in a
question widget, and preceded by the audible Glass alert.

| ID | Decision | Approved scope |
| --- | --- | --- |
| Q29 | #30/#192/#193 Rest picker | Camp [C] opens centered Short/Long dropdown, party eligibility/HP/dice/recharge list, Start/Cancel; preserve camping restrictions and paid inn Long Rest flow; keyboard. Approved; user confirmed all three controls. |
| Q30 | #192 sequential spending | **Per-die spending superseded by [AUTO-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-auto-1-2026-09-30-automatic-choices-with-logging).** Character list, Spend 1 Hit Die, committed roll/healing result, Finish; camp/inn-only Save game through existing dialog; close finishes without undo. Approved; user confirmed all three controls. |
| Q31 | #193 resumption | **Superseded by [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation).** Same dialog after interruption resolves: retained progress, extra time, Resume/End; recheck permission; retain earned benefits/time/resources; camp/inn save preserves decision, no combat saving. Approved; user confirmed all three controls. |
| Q33 | #193 natural sleep wake-up policy | **Superseded by [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation).** Damage wakes recipient; adjacent ally may spend an Action to wake; explicit campaign loud-noise event wakes affected sleepers; initiative alone does not wake. Approved by the user's “33. Yes.” on 2026-09-25. |
| Q34 | #193 Wake ally control | **Superseded by [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation).** Standard button at right end of existing Cunning Action row; visible for natural sleepers, keyboard/action cycle, highlight adjacent sleeping allies, Action to wake, Escape cancels; disabled off-turn or without Action. Approved by the user's “34. Yes.” on 2026-09-25. |
| Q35 | #193 missing Unconscious prerequisites | **Held-item dropping/recovery, Ground item and Pick up superseded by [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation); Prone and Stand up stand.** Approved by the user on 2026-09-25: persistent Prone and held-item dropping/recovery as one prerequisite; new row below Cunning Action/Wake ally with Stand up (half Speed), Ground item dropdown and Pick up (shown object-interaction/action cost), keyboard access and disabled illegal actions. Requires shared combat/save-state changes. Q33–34 remain approved. User reply: “35. Approved.” |

| Q36 | #193 safe cleanup | Superseded by Q37. |
| Q37 | #193 safe recovery | **Superseded by [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation).** Approved: after victory or safe camping completion, cancellation, or obeying the city watch, able characters stand and collect reachable dropped party equipment. Return items to original owner, or a surviving companion if dead. Waking during combat retains Prone and ground equipment; normal standing/pickup costs remain. |

<a id="docs-srd-decisions-chill-touch-recovery-approval"></a>
### Chill Touch recovery approval

| ID | Issue / decision | Approved scope |
| --- | --- | --- |
| Q40 | #165 Chill Touch natural recovery | **Exploration part moot under [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation): Chill Touch expires within seconds, long before a Stable deadline; the deferral remains for combat.** APPROVED by “40. Yes”: if the already-rolled Stable recovery deadline arrives during healing prevention, defer its 1 HP recovery until prevention expires without another d4-hour roll; damage still cancels Stable/recovery. |

<a id="docs-srd-decisions-medicine-and-tactical-mind-controls"></a>
### Medicine and Tactical Mind controls

| ID | Issue / decision | Approved scope |
| --- | --- | --- |
| Q38 | #32 Medicine stabilization control | Stabilize beside Wake ally in a compacted Cunning Action row; highlight living unstable creatures at 0 HP within 5 feet/clear path, including enemies; Help Action and DC 10 Wisdom (Medicine), training applies; success stabilizes without healing/waking, failure still spends Action; keyboard, Escape cancel and disabled illegal use. APPROVED 2026-09-25: user answered Yes / Approve Tactical Mind dialog. |
| Q39 | #87 Tactical Mind decision | centered eligible-failed-check dialog shows roll/modifier/total/DC/Second Wind uses; Use Tactical Mind or Keep failed check; add 1d10, no healing, spend Second Wind only on resulting success; original Action stays spent, other actions wait, keyboard, no combat-save controls. APPROVED 2026-09-25: user answered Yes / Approve Tactical Mind dialog. |

<a id="docs-srd-decisions-champion-approvals"></a>
### Champion approvals

| ID | Issue / decision | Approved scope |
| --- | --- | --- |
| Q41 | #88 Champion acquisition | APPROVED 2026-09-25: existing level-three Fighter confirmation names Champion and grants features on Confirm; old level-three/four Fighters gain the same fixed grants through replay, preserving choices/wounds/equipment/resources. Alternative is explicit subclass selection, including old saves. |
| Q42 | #88 critical free movement | APPROVED 2026-09-25: battlefield highlights, arrows/clicks, up to half Speed without opportunity attacks or normal movement cost; temporary Finish free move label replaces End Turn, that button/Escape declines remainder; other actions wait, original budgets stay spent and interrupted enemy movement resumes. Game/demo, no combat saving. |

<a id="docs-srd-decisions-unlimited-ranged-ammunition--approved-exception"></a>
### Unlimited ranged ammunition — approved exception

**AMMO-UNLIMITED, 2026-09-25:** user answered AMMO-1: “Let's do away with
ammunition for ranged weapons and assume, if they have the weapon, they also
have the ammunition.” AMMO-2 refers to that answer. Ranged ammunition supply is
unlimited: no required inventory stock, selection, expenditure, recovery or
recovery time/dialog. This supersedes #57's original expenditure/recovery scope
and withdraws AMMO-1/AMMO-2. Preserve current ranged behavior and existing saved
inventory records. This is an intentional SRD exception, not an unfinished
ammunition simulation. Thrown weapons still use their actual weapon inventory;
other weapon properties remain separate. See [ammunition](FEATS-GUIDE.md#docs-ammunition).
[SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation) later extends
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
This holds under SRD rules. Original Rules permit finite enchanted ammunition
stacks and supply ordinary shots automatically. [Original Rules ammunition](CAMPAIGN-GUIDE.md#ammunition-in-original-rules)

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

<a id="docs-srd-decisions-wizard-spell-choices"></a>
### Wizard spell choices

**WIZCHOICE-1/2/3 — APPROVED, #37/#97, 2026-09-25, visible questions 1–3:**
User replied “1. Approved. 2. Approved. 3. Approved.” Creation/advancement spell
choice groups, Spellbook button/pending knowledge dialog, and completed Long Rest
preparation/one-cantrip replacement are approved exactly as described in the
[packet](SPELLCASTING-GUIDE.md#wizard-spell-choices-approved-layoutcontrol-behavior).
The Spellbook button/pending knowledge dialog was removed by the 2026-09-30 save cutoff.


<a id="docs-srd-decisions-rogue-attacks"></a>
### Rogue attacks

**ROGUE-1/2/3 — APPROVED, #112/#114/#116, 2026-09-25, visible questions 1–3:**
Sneak Attack hit dialog (replaces Q25 proposal), Steady Aim in the existing
Bonus Action row, and ordinary Rogue3/4 advancement using the existing dialog.
[Exact controls and preserved exclusions](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/ROGUE-ATTACKS.md#approved-controls).
User answered the new Rogue questions “1. Approved. 2. Approved. 3. Approved.”
This supersedes Q25; earlier Wizard approvals remain independently recorded.
The ROGUE-1 Sneak Attack dialog is itself superseded by
[AUTO-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-auto-1-2026-09-30-automatic-choices-with-logging); ROGUE-2/3 stand.

**ROGUE-DEMO-1 — APPROVED 2026-09-26:** User answered “1. yes.” New demo Bonus Action row below battlefield and above
Wake/Stabilize, as specified in [the packet](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/ROGUE-ATTACKS.md#demo-placement-discovery--rogue-demo-1-approved).
This separate approval authorizes the new placement and shared keyboard/disabled behavior.

**STYLE-1/2 — APPROVED 2026-09-26:** User replied “1. Yes. 2. yes.”
[Fighting Style routes](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/FIGHTING-STYLE-ROUTES.md#approved-decisions) records the
exact main/demo controls and source routes. STYLE-1 supersedes Q23 and selects
automatic beneficial die replacement; STYLE-2 approves the Training/Review
Training additions and the separate advancement dropdown.

LIGHT-1/2/3 APPROVED2026-09-26: the user approved2/3 with “2. Yes. 3. Yes”
and then1 with “1. Yes.” [Exact scope](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/LIGHT-ATTACKS.md#approved-controls)
covers the equipment hand-choice dialog, Weapon/Light combat controls, and
TWF selectors/automatic benefit. Do not ask these again.

<a id="docs-srd-decisions-pending--do-not-implement-dependent-choices"></a>
### Pending — do not implement dependent choices

Note (2026-12-18): nothing here is still pending; each row records its outcome.

| ID | Issue / decision | Recorded scope |
| --- | --- | --- |
| Q19 | #208 Silence geometry | Proposed flat grid, square center within 120 feet, circular 20-foot radius; whole occupied square determines full containment, walls block spread, preview distinguishes partial/full containment; no height model. **Superseded: #208 was closed as not planned on 2026-10-01 under [SCOPE-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-2-2026-09-30-exploration-halves-and-marginal-features); Silence is an ordinary spell ([Concentration](SPELLCASTING-GUIDE.md#docs-concentration)).** |
| Q20 | #208 Silence controls | Proposed prepared level-two Silence in Spell dropdown; area preview, arrows/Enter/click, free Escape cancel; new End concentration row with duration, free release for selected owner outside its turn. **Superseded with Q19.** |
| Q21 | #208/#209 Cleric preparation | **Superseded by [CLERIC-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-cleric-1-2026-10-02-cleric-preparation-and-divine-order).** Proposed current level 3–4 limits/confirmation, explicit Silence selection, existing saved preparations unchanged. |
| Q43 | #58 Thrown controls | **Stowing and quantities superseded by [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation); the dropdown and Throw button stand.** Proposed Thrown weapon dropdown/Throw row below Ground item/Pick up; held/carried quantities, legal target highlighting, keyboard/mouse, explicit necessary stowing before confirmation, free cancellation; proper SRD hand/action costs. APPROVED 2026-09-25 by “43. Approved.”. |
| Q44 | #58 landing policy | **Superseded by [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation).** Proposed target square on hit/miss, no embedding/breakage/scatter; ground item, ordinary pickup and approved Q37 safe recovery. SRD-unspecified policy. APPROVED 2026-09-25 by “44. Approved.”. |

<a id="docs-srd-decisions-approved-patterns-and-policies"></a>
### Approved patterns and policies

| Reference | Scope that may be reused | Limit / evidence |
| --- | --- | --- |
| Initial four decisions | Preserve remaining turn resources; SRD opportunity triggers without facing reactions; allied transit; Versatile grip/damage/shield behavior | [Implementation plan](PROJECT-REFERENCE.md#srd-implementation); these do not settle unrelated campaign policies. |
| Q1 / Grip | **Superseded by [AUTO-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-auto-1-2026-09-30-automatic-choices-with-logging).** Labeled one/two-hand dropdown with actual dice, keyboard, immediate persistence; two hands unavailable with shield | [Implementation plan](PROJECT-REFERENCE.md#srd-implementation). |
| Old-save training / Q9–10 | Keep missing choices pending; approved Training step after Class and before Name; Back keeps valid choices, invalid choices pruned; presets pre-generate their training | [Training](FEATS-GUIDE.md#docs-training). Q11 superseded by approved Q28. |
| Q5–7 / HP, Adrenaline and saving | HP colors/source tooltips and separate Temporary HP; Adrenaline Rush beside Dash; **player saves only at camp/inn** (saving superseded by [SAVE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-save-1-2026-10-25-save-wherever-exploration-is-idle)) | [Temporary HP](RECOVERY-GUIDE.md#temporary-hp). Internal combat checkpoint tests permitted; no player combat Save/Load controls. |
| Q8 | **Superseded by [AUTO-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-auto-1-2026-09-30-automatic-choices-with-logging).** Two-stage Savage Attacker hit/damage-choice dialog, keyboard, action/reaction retained as spent | [Savage Attacker](FEATS-GUIDE.md#docs-savage-attacker). Does not approve Sneak Attack's new decision order. |
| Q12–16 | Wizard/Cleric Spell Choices; supported selections, counts, Back, pending catalog choices, preset choices; approved casting row | [Cantrip controls](SPELLCASTING-GUIDE.md#docs-cantrip-controls), [Sacred Flame](SPELLCASTING-GUIDE.md#sacred-flame). |
| Q17 | Action Surge beside Adrenaline Rush, remaining uses, disabled when unavailable, keyboard | [Action Surge](RECOVERY-GUIDE.md#action-surge). |
| Q18 | Shared labeled Spell dropdown and Cast in existing combat row; known cantrips, legal target preview, keyboard and A/Space cycle | [Cantrip controls](SPELLCASTING-GUIDE.md#docs-cantrip-controls). Replaces individual spell buttons; adding fixed data in this pattern needs no repeated layout question. |
| Q22 | Fighter starting Fighting Style dropdown in Training, initially Archery/Defense; required selection, Back, keyboard, presets, old missing choice pending | [Fighter styles](FEATS-GUIDE.md#docs-fighter-styles). Not blanket approval of future independent selectors. |
| Q24 | Rogue level-two Cunning Action row below combat buttons: dropdown and Use Bonus Action; Dash/Disengage initially, keyboard, turn/budget restrictions | [Cunning Action](FEATS-GUIDE.md#docs-cunning-action). Hide requires its actual rule/target behavior. |
| Q26 | Warlock existing Spell Choices pattern and Spell/Cast; presets, retained old selections | [Eldritch Blast](SPELLCASTING-GUIDE.md#eldritch-blast), [Warlock Poison Spray](SPELLCASTING-GUIDE.md#warlock-poison-spray). |
| Q32 | **Superseded by [SIMPLIFY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation).** Repeated Long Rest interruptions grant Short Rest benefits only for a fresh uninterrupted segment of at least one hour; earlier credited time cannot qualify again. Each interruption adds one required hour. | Approved for #193; 70-minute/10-minute/60-minute example in user reply. |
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

MASTERY-1–4 APPROVED2026-09-26: user replied “1. Yes. 2. Yes. 3. Yes. 4. Yes.” [exact proposed controls](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/WEAPON-MASTERY.md#approved-controls)
cover Training/fourth Fighter choice, completed Long Rest replacement, optional
combat mastery decisions and Nick attack. All four proposals are explicitly approved.

MASTERY-5–7 APPROVED2026-09-26: user replied “1. Approved. 2. Approved.
3. Approved.” MASTERY-5 approves the simultaneous Champion/mastery Resolve next
selector, separate Cleave critical movement entitlements, and enemy-turn ordering.
MASTERY-6 approves Graze's ability-modifier cap after typed defenses, including
Vulnerability. MASTERY-7 approves the rest-window Save game button and return to
the same pending choice. See [combat proposals](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/WEAPON-MASTERY.md#additional-combat-decisions-approved)
and [rest proposal](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/WEAPON-MASTERY.md#long-rest-implementation-evidence-wip).
These decisions resolve the recorded approval blockers; do not ask again.

<a id="docs-srd-decisions-alert-1--approved2026-09-26"></a>
### ALERT-1 — approved2026-09-26

User reply: “1. Approved”. Approves the centered640×360 pre-turn Alert dialog
in main/demo, Ally and conditional Resolve next dropdowns, current totals,
Swap initiative / Keep initiative, Escape decline, keyboard/mouse and action
blocking. Enemy AI keeps rolls. See [frozen scope](FEATS-GUIDE.md#alert). No other scope added.

<a id="docs-srd-decisions-dm-1-2026-09-30-tools-languages-and-dm-adjudicated-spells"></a>
### DM-1 (2026-09-30): tools, languages and DM-adjudicated spells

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
  later restored by [GUIDE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-guide-1-2026-10-12-guidance-restored)), plus ritual
  casting (Ritual Adept) and the features that exist only to cast removed spells:
  Mask of Many Faces, Misty Visions, Pact of the Chain, Wild Companion, the Forest
  and Rock Gnome lineage spells, Tiefling Thaumaturgy and High Elf
  Prestidigitation. The High Elf takes a Wizard cantrip instead.

<a id="docs-srd-decisions-auto-1-2026-09-30-automatic-choices-with-logging"></a>
### AUTO-1 (2026-09-30): automatic choices with logging

The user approved on 2026-09-30 that four choices with only one sensible answer
are made automatically, and that the result is shown to the player in the
combat log or the rest dialog. This supersedes Q8, the ROGUE-1 Sneak Attack
dialog, Q30's per-die Hit Die spending and Q1 / Grip.

- **Savage Attacker:** on the once-per-turn eligible weapon hit, weapon damage
  is rolled twice and the higher total is kept. The log shows both totals and
  the kept one. See [Savage Attacker](FEATS-GUIDE.md#docs-savage-attacker).
- **Sneak Attack:** applied to the first eligible hit each turn, under the
  unchanged eligibility rules. The log shows the extra dice and damage. Steady
  Aim and Cunning Action are unchanged. See [Sneak Attack](FEATS-GUIDE.md#docs-sneak-attack).
- **Hit Dice:** after a Short Rest, one **Heal with Hit Dice** action per
  character spends dice one at a time until the character is at full HP or out
  of dice; no die is spent at full HP. The rest dialog lists every roll and its
  healing. See [Rest resources](RECOVERY-GUIDE.md#rest-resources).
- **Versatile grip:** there is no grip control and no stored grip. A Versatile
  melee weapon is wielded two-handed when the other hand is empty (no shield or
  second weapon), otherwise one-handed. The damage line of a Versatile melee hit
  names the grip used. A two-handed Versatile grip frees the other hand between
  attacks, so it never blocks a Somatic component; a shield or second weapon
  still does. See [Party](https://github.com/stdarg/OpenGoldBox/blob/ebf180e7d50527e4b993d6fb47306e9775bb4a71/docs/PARTY.md#versatile-grip) and
  [Spell components](SPELLCASTING-GUIDE.md#docs-spell-components).

<a id="docs-srd-decisions-simplify-1-2026-09-30-tabletop-time-and-body-simulation"></a>
### SIMPLIFY-1 (2026-09-30): tabletop time and body simulation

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
  death saves are unchanged. See [Recovery clocks](RECOVERY-GUIDE.md#docs-recovery-clocks).
- **Thrown weapons work like ammunition:** throwing never removes or drops the
  weapon, which stays held or carried. There is no landing square, ground item,
  quantity spent, pickup or stowing. The Thrown weapon dropdown and Throw
  button remain so a carried Thrown weapon can still be thrown. See
  [Thrown weapons](FEATS-GUIDE.md#thrown-weapons) and [Ammunition](FEATS-GUIDE.md#docs-ammunition).

<a id="docs-srd-decisions-scope-1-2026-09-30-level-cap-deferrals-and-rare-situations"></a>
### SCOPE-1 (2026-09-30): level cap, deferrals and rare situations

The user approved on 2026-09-30 the following scope limits.

- **Level cap 15:** level 15 is both the rules-library target and the campaign's
  playable cap. Levels 16–20, Epic Boons and the level 17–20 capstones are not
  planned. Progression then stopped at level 4; levels 5–10 and 11–15 were
  delivered later (LEVELS-1, LEVELS-2). See [the plan](PROJECT-REFERENCE.md#srd-implementation-higher-levels-and-multiclassing).
- **Multiclassing deferred:** M01–M06 are not part of the current plan.
  Superseded on 2026-11-05 by [MULTI-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-multi-1-2026-11-05-multiclassing).
- **Pre-1.0 save compatibility:** a hard cutoff. Each save kind has one current
  format; older saves are rejected with a clear message and are not migrated.
  **Historical cutoff:** this clause described pre-release saves in September.
  The current supported readers and migrations are listed in
  [save compatibility](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration).
  See [Saves](CAMPAIGN-GUIDE.md#docs-saves-save-versions-and-migration).
- **Rare-situation features not pursued:** Wizard spellbook copying and book
  loss (the copying part of #97; learning and preparation stay), the mounted
  Lance rules, armor don/doff timing (#198), non-costly material components and
  focus hands (#40; costly or consumed material components still counted
  until [CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components) removed all
  components), and speech-blocking sources (#39).

<a id="docs-srd-decisions-dm-2-2026-09-30-dm-adjudicated-spells-at-levels-38"></a>
### DM-2 (2026-09-30): DM-adjudicated spells at levels 3–8

The user approved on 2026-09-30 extending DM-1 to the spell levels reachable
under the level-15 cap. When the levels 5–15 spell inventory is made, leave out
spells whose effect needs a DM, including Tongues, Sending, Speak with Dead,
Clairvoyance, Scrying, Legend Lore, Commune, Contact Other Plane, Divination,
Find the Path, Major Image, Seeming, Dream, Geas, Modify Memory, Mirage Arcane,
Programmed Illusion, Hallucinatory Terrain and Magnificent Mansion. Features
that exist only to cast such spells (for example the Warlock's Contact Patron)
go with them. #174 is narrowed to kept spells with a campaign use: Light,
Detect Magic, Identify, Knock and Find Traps.

<a id="docs-srd-decisions-scope-2-2026-09-30-exploration-halves-and-marginal-features"></a>
### SCOPE-2 (2026-09-30): exploration halves and marginal features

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
    2026-11-05; see [CARRY-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-carry-1-2026-11-05-carrying-capacity-by-weight).)
  - Light and sight (#46): Darkvision only matters where the campaign marks
    dark areas.
- **Kept:** Hide (#219), multi-square creature footprints (#45; the campaign
  has trolls, giants, ettins and a small dragon), resurrection (#175), free
  casts (#200), spell reactions (#41), split targets (#42), area targeting
  (#43) and all class combat features.

<a id="docs-srd-decisions-mon-1-2026-10-02-original-monsters-as-srd-stat-blocks"></a>
### MON-1 (2026-10-02): original monsters as SRD stat blocks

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
  it keep it ([CADORNA-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-cadorna-1-2026-10-24-the-cadorna-textile-house)). The Bugbear's Grab hits an adjacent character for its damage
  with no grapple (consistent with [SCOPE-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-2-2026-09-30-exploration-halves-and-marginal-features)).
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
  [balance audit](PROJECT-REFERENCE.md#docs-audits-slums-encounter-balance).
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

<a id="docs-srd-decisions-cleric-1-2026-10-02-cleric-preparation-and-divine-order"></a>
### CLERIC-1 (2026-10-02): Cleric preparation and Divine Order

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
with. The Slums [balance audit](PROJECT-REFERENCE.md#docs-audits-slums-encounter-balance) was measured
again with prepared Cleric healing; the `encounter_challenge` default is
unchanged.

<a id="docs-srd-decisions-shop-1-2026-10-02-shop-armor-and-unusable-stock"></a>
### SHOP-1 (2026-10-02): shop armor and unusable stock

For [#18](https://github.com/stdarg/OpenGoldBox/issues/18) the user chose the
recommended answers:

1. Original armor converts to the SRD armor of the same name: Padded, Studded
   Leather, Ring Mail, Scale Mail, Splint Mail and Plate Mail. Banded Mail, which
   SRD 5.2.1 lacks, converts to Splint (same AD&D AC 4). Magic or cursed items
   stay unsupported.
2. Stock that still has no conversion stays for sale and is marked "cannot be
   equipped" in the shop list. No new controls.

<a id="docs-srd-decisions-dm-3-2026-10-04-spells-a-crpg-cannot-use"></a>
### DM-3 (2026-10-04): spells a CRPG cannot use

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

<a id="docs-srd-decisions-class-1-2026-10-04-finishing-levels-14-for-all-classes"></a>
### CLASS-1 (2026-10-04): finishing levels 1–4 for all classes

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

<a id="docs-srd-decisions-class-2-2026-10-04-choosing-several-targets"></a>
### CLASS-2 (2026-10-04): choosing several targets

For spells that affect several creatures, such as Bless, the user chose
click-to-select: after choosing the spell, each click on a legal creature adds
or removes it, and the spell is cast when the maximum is reached or earlier with
the existing Use button or Space; Escape cancels without spending anything.

Concentration is tracked in combat only and ends when the combat ends, an
implementation adaptation recorded with the first Concentration spells (Shield
of Faith, Heroism).

<a id="docs-srd-decisions-class-3-2026-10-05-holy-water-and-casting-outside-combat"></a>
### CLASS-3 (2026-10-05): holy water and casting outside combat

Protection from Evil and Good needs no holy water: like arrows, the consumed
component is not tracked, so the spell costs only its slot.

Features and spells that matter outside combat (Lay On Hands, healing spells,
later Detect Magic and Identify) will be used from the Camp/Rest dialog, in a
"Cast / Use" section: choose a party member, then the spell or feature, then the
member it affects.

<a id="docs-srd-decisions-class-4-2026-10-05-divine-sense"></a>
### CLASS-4 (2026-10-05): Divine Sense

The Paladin's Divine Sense is left out, as DM-3 left out spells: in combat every
creature is already visible, so it has no effect in this game. Channel Divinity's
uses go to Sacred Weapon.

<a id="docs-srd-decisions-class-5-2026-10-05-aiming-area-spells"></a>
### CLASS-5 (2026-10-05): aiming area spells

Area spells (Entangle, Fog Cloud, later Burning Hands, Thunderwave and others)
are aimed on the battlefield after choosing the spell. Updated 2026-12-22
(questions 6-12): hover to preview the affected squares and left-click to cast.
Right-click cancels reversible targeting, including creature selection. For Fire Storm,
left-click to place each cube, then use Cast spell or Enter. The keyboard still
starts aiming with Space or Enter, moves with arrows, casts with Space or Enter
and cancels with Escape.

<a id="docs-srd-decisions-class-6-2026-10-05-goodberry"></a>
### CLASS-6 (2026-10-05): Goodberry

Goodberry is a camp heal: cast from the Camp dialog's Cast / Use row, the chosen
member eats the ten berries at once and regains up to 10 Hit Points. No berries
are carried, so none reach combat.

<a id="docs-srd-decisions-class-7-2026-10-05-choosing-resistances-damage-type"></a>
### CLASS-7 (2026-10-05): choosing Resistance's damage type

The Resistance cantrip is offered once per damage type in the A cycle
("Resistance: Fire", "Resistance: Slashing", ...), like Command's options; the
player then clicks the creature.

<a id="docs-srd-decisions-class-8-2026-10-05-costly-components-that-are-not-consumed"></a>
### CLASS-8 (2026-10-05): costly components that are not consumed

A spell's costly component that the spell does not consume, such as Warding
Bond's two 50 gp rings or Identify's 100 gp pearl, is not required: like
CLASS-3's holy water, the spell costs only its slot.

<a id="docs-srd-decisions-class-9-2026-10-05-sanctuary"></a>
### CLASS-9 (2026-10-05): Sanctuary

A creature that targets a creature warded by Sanctuary with an attack or a
harmful spell and fails its Wisdom save loses that attack or spell; it does not
choose another target.

<a id="docs-srd-decisions-class-10-2026-10-06-wild-shape-forms-and-heat-metal"></a>
### CLASS-10 (2026-10-06): Wild Shape forms and Heat Metal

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
  [creature equipment](RECOVERY-GUIDE.md#docs-creature-equipment)). The user chose rows in the
  rules file over a separate JSON file on 2026-10-07.

<a id="docs-srd-decisions-class-11-2026-10-06-no-spell-components"></a>
### CLASS-11 (2026-10-06): no spell components

The user removed spell components for all casters. Spells have no Verbal,
Somatic or Material components and need no spellcasting focus: a weapon, wand or
shield in hand never blocks casting, and Silence no longer stops spells (it
still protects from Thunder damage). Subtle Spell, which only removed
components, is no longer offered. Untrained armor, Rage and Wild Shape still
prevent casting. See [spell components](SPELLCASTING-GUIDE.md#docs-spell-components).

<a id="docs-srd-decisions-gear-1-2026-10-08-fire-and-acid-for-every-party"></a>
### GEAR-1 (2026-10-08): Fire and Acid for every party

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

<a id="docs-srd-decisions-melee-1-2026-10-08-adjacent-only-melee"></a>
### MELEE-1 (2026-10-08): adjacent-only melee

The user chose to keep melee as the original game had it: a melee attack
reaches adjacent squares only. SRD 5.2.1's 10-foot reach (the Glaive, Halberd,
Lance, Pike and Whip, and monsters such as the Troll) is not used; the weapon
catalog keeps the SRD's Reach property as data. This restores the original's
tactic, which the cluebook recommends against trolls, of a front rank in melee
with archers one square behind it. The Troll's `reach` row is removed.

<a id="docs-srd-decisions-leader-1-2026-10-08-a-party-leader-speaks-for-the-party"></a>
### LEADER-1 (2026-10-08): a party leader speaks for the party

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

<a id="docs-srd-decisions-flee-1-2026-10-08-fleeing-a-fight-as-the-original-game-did"></a>
### FLEE-1 (2026-10-08): fleeing a fight, as the original game did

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
the original engine wrote them; corrected on 2026-10-22, docs/PROJECT-REFERENCE.md).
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

<a id="docs-srd-decisions-morale-1-2026-10-09-monster-morale-as-the-original-game-had-it"></a>
### MORALE-1 (2026-10-09): monster morale, as the original game had it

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



<a id="docs-srd-decisions-morale-2-2026-11-01-a-broken-monster-that-cannot-get-away-charges-in-panic"></a>
### MORALE-2 (2026-11-01): a broken monster that cannot get away charges in panic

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

<a id="docs-srd-decisions-quick-1-2026-10-09-quick-combat-as-the-original-game-had-it"></a>
### QUICK-1 (2026-10-09): Quick combat, as the original game had it

The original let the computer play any party member in combat (Quick), and
kept playing it in later fights until the player took over; a key set the
whole party to Quick, Space while the computer was moving a member returned
every member to the player, and a Magic toggle decided whether Quick members
cast spells (read from the original manual and cluebook; no text copied).
OpenGoldBox follows it, with the layout the user approved on 2026-10-09:

- On a member's turn, **Quick** (beside Flee) hands it to the computer at once.
  Q puts the selected member on Quick. Shift+Q puts the whole party on Quick
  (updated in #1146).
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
  is on (the user's choice; [DEVIATIONS](PROJECT-REFERENCE.md#docs-deviations)); Quick magic stays
  as set. The computer plays a Quick member as the
  automated demo policy does, described in [Combat AI](PROJECT-REFERENCE.md#docs-ai).

<a id="docs-srd-decisions-place-1-2026-10-10-starting-positions-as-the-original-game-had-them"></a>
### PLACE-1 (2026-10-10): starting positions, as the original game had them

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

<a id="docs-srd-decisions-start-1-2026-10-11-starting-gold-as-the-original-game-gave-it"></a>
### START-1 (2026-10-11): starting gold, as the original game gave it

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

<a id="docs-srd-decisions-guide-1-2026-10-12-guidance-restored"></a>
### GUIDE-1 (2026-10-12): Guidance restored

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

<a id="docs-srd-decisions-sacred-1-2026-10-12-sacred-weapons-damage-is-the-players-choice"></a>
### SACRED-1 (2026-10-12): Sacred Weapon's damage is the player's choice

SRD 5.2.1 lets the Paladin deal the weapon's own damage or Radiant on each hit.
The game used to choose Radiant only when the target resisted the weapon's type
more, reading resistances the player cannot see. The user chose instead that
the player picks when imbuing the weapon: the A cycle offers "Sacred Weapon"
(the weapon's own damage) and "Sacred Weapon (Radiant)", and the choice holds
for its 10 minutes. The party's computer-played members take the weapon's own
damage.


<a id="docs-srd-decisions-deaf-1-2026-10-13-blindnessdeafness-without-deafness"></a>
### DEAF-1 (2026-10-13): Blindness/Deafness without Deafness

Deafened makes a creature fail ability checks that need hearing (SRD 5.2.1
p. 178). Nothing in this game asks for hearing, so the Deafness option would
do nothing. The user agreed to drop it, as
[DM-3](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-dm-3-2026-10-04-spells-a-crpg-cannot-use) dropped spells with nothing
to act on: Blindness/Deafness always blinds. The SRD gives the spell no early
dismissal, and its extra targets from higher slots arrive with level-three
slots at character level 5 ([#176](https://github.com/stdarg/OpenGoldBox/issues/176)).

<a id="docs-srd-decisions-split-1-2026-10-13-aiming-darts-and-rays"></a>
### SPLIT-1 (2026-10-13): aiming darts and rays

The user approved, from screenshots of the real combat screen, aiming Magic
Missile's darts and Scorching Ray's rays one click at a time
([#42](https://github.com/stdarg/OpenGoldBox/issues/42)). It extends
[CLASS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-2-2026-10-04-choosing-several-targets): each click on a foe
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

<a id="docs-srd-decisions-wild-1-2026-10-13-wild-shape-lasts-until-the-fight-ends"></a>
### WILD-1 (2026-10-13): Wild Shape lasts until the fight ends

A departure from SRD 5.2.1, approved by the user for simplicity. The SRD's form
lasts hours equal to half the Druid level, but fights last minutes, and the
game offers Wild Shape only in fights. A form now ends when the fight ends
(victory, defeat or flight) and when its Druid flees the battlefield, as
Concentration does ([CLASS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-2-2026-10-04-choosing-several-targets));
it is never carried into the next fight. It still ends earlier on Leave Wild
Shape, another Wild Shape, 0 Hit Points, or a turn begun Incapacitated.

<a id="docs-srd-decisions-bard-1-2026-10-13-bardic-inspiration-and-cutting-words-without-asking"></a>
### BARD-1 (2026-10-13): Bardic Inspiration and Cutting Words without asking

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

As with [AUTO-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-auto-1-2026-09-30-automatic-choices-with-logging), neither
uses information the player lacks: the roll, its bonus and the target number
are already in the log.

<a id="docs-srd-decisions-tome-1-2026-10-13-pact-of-the-tome-without-rituals"></a>
### TOME-1 (2026-10-13): Pact of the Tome without rituals

Approved by the user. The SRD's Pact of the Tome grants three cantrips and two
level-1 spells with the Ritual tag. Every ritual spell was removed with DM-3 as
needing a Dungeon Master, so the two level-1 spells are any the game has, from
any class's list, none of which needs one. They are cast as prepared Warlock
spells with Pact Magic slots, as the cantrips are cast with Charisma; nothing
is cast as a ritual. The Book of Shadows as an object is not modeled.

<a id="docs-srd-decisions-cover-1-2026-10-14-no-half-or-three-quarters-cover"></a>
### COVER-1 (2026-10-14): no half or three-quarters cover

The user decided that the game has no partial cover, as Pool of Radiance had
none. The battlefield knows open, difficult and blocking squares only: a wall
or obstacle between two creatures is total cover (no line of sight, so no
attack or targeted spell), and nothing grants half (+2) or three-quarters (+5)
cover to AC or Dexterity saves. Rules that refer to partial cover, such as
Sacred Flame ignoring it, have nothing to act on.

<a id="docs-srd-decisions-hide-1-2026-10-14-finding-hidden-creatures"></a>
### HIDE-1 (2026-10-14): finding hidden creatures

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

See [Hide](FEATS-GUIDE.md#docs-hide).

<a id="docs-srd-decisions-adapt-1-2026-10-14-sorcerer-and-ranger-adaptations-approved"></a>
### ADAPT-1 (2026-10-14): Sorcerer and Ranger adaptations approved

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

See [Sorcerer](FEATS-GUIDE.md#docs-sorcerer) and [Ranger](FEATS-GUIDE.md#docs-ranger).

<a id="docs-srd-decisions-drow-1-2026-10-14-no-drow-lineage-for-now"></a>
### DROW-1 (2026-10-14): no Drow lineage for now

The user decided not to offer the Drow elven lineage at this time. An Elf
chooses High Elf or Wood Elf. (The Drow's Dancing Lights was removed by DM-3,
its Darkvision matters only where the campaign marks dark areas, and only its
level-3 Faerie Fire would have had an effect.)

<a id="docs-srd-decisions-heroic-1-2026-10-14-heroic-inspiration-without-asking"></a>
### HEROIC-1 (2026-10-14): Heroic Inspiration without asking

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

<a id="docs-srd-decisions-spark-1-2026-10-14-divine-spark-always-radiant"></a>
### SPARK-1 (2026-10-14): Divine Spark always Radiant

The user decided that Divine Spark always deals Radiant damage to an enemy;
the SRD's choice of Necrotic is not offered. The game used to pick whichever
type the target took more of after its resistances, which the player cannot
see. This may change later (a choice in the A cycle, as True Strike offers).

<a id="docs-srd-decisions-skill-1-2026-10-14-no-repeated-skill-picks"></a>
### SKILL-1 (2026-10-14): no repeated skill picks

The user chose that a later skill list leaves out the skills the character
already has, as the level-4 Skilled feat already did, so no pick is wasted on
a repeat. Creation lists them in this order, each leaving out what comes
before: the background's two skills, Keen Senses, Skillful, Versatile's
Skilled, then the class's list. Rogue Expertise may take any of them.

- If the class's list has fewer skills left than it chooses (a Human Acolyte
  Cleric whose Skillful and Skilled took History, Medicine and Persuasion),
  it offers every skill not held instead, so creation can always finish.
- [Class skills](FEATS-GUIDE.md#docs-class-skills), [Species](FEATS-GUIDE.md#docs-species-choices-at-creation).

<a id="docs-srd-decisions-initiate-1-2026-10-14-magic-initiate-learns-the-cantrips-left"></a>
### INITIATE-1 (2026-10-14): Magic Initiate learns the cantrips left

The game has four Cleric cantrips (Guidance, Resistance, Sacred Flame and
Spare the Dying; DM-1 and DM-3 removed Light, Mending and Thaumaturgy). A Cleric
learns three at level 1, so an Acolyte Cleric's Magic Initiate (Cleric) has one
left of the two it should learn. The user agreed that it learns as many as
remain. Likewise, when the feat's picks are made first, a Thaumaturge's class
cantrips are the ones left. Either way the character knows every Cleric cantrip
in the game. The level-up lab, which filled every group to its full count,
could not make an Acolyte Cleric before this.

<a id="docs-srd-decisions-cut-1-2026-10-14-cutting-words-against-lethal-damage"></a>
### CUT-1 (2026-10-14): Cutting Words against lethal damage

Cutting Words may also lessen a damage roll (SRD 5.2.1). As with attack rolls
and checks ([BARD-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-bard-1-2026-10-13-bardic-inspiration-and-cutting-words-without-asking)),
the user chose that it is used without asking, and only when the roll would
drop a member of the Bard's side to 0 Hit Points and the d6 could keep it
standing. The damage roll is shown before it is dealt, as at a table, so the
choice reads nothing hidden. See [Bard](FEATS-GUIDE.md#docs-bard-bardic-inspiration-and-cutting-words).

<a id="docs-srd-decisions-aid-1-2026-10-14-aid-in-camp-chooses-its-targets"></a>
### AID-1 (2026-10-14): Aid in camp chooses its targets

Pool of Radiance asks for one target when a spell needs one, and never for
several: its group spells pick their own, as Bless affects every member not
in melee (Manual pp. 20, 23). The user chose (2026-10-14) to follow that, so
Aid cast from the Camp dialog picks its three targets as Prayer of Healing
picks its five: the members with the lowest Hit Point maximum who are not
already aided, the caster included. In a fight the player
still clicks Aid's targets ([CLASS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-2-2026-10-04-choosing-several-targets)).
See [Cleric](FEATS-GUIDE.md#docs-cleric-aid).

<a id="docs-srd-decisions-levels-1-2026-10-14-levels-510"></a>
### LEVELS-1 (2026-10-14): levels 5–10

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
  [outdoor areas](PROJECT-REFERENCE.md#docs-outdoor-areas)). The Scoured Lands are barren, with no
  Overgrowth, until Yarash is defeated.
- **Corpses** of fallen enemies are cleaned up when the fight ends, so
  Animate Dead raises them only during the fight. A dead party member keeps
  its time of death for Revivify and Raise Dead.
- **Indomitable** (Fighter 9) is used without asking, like Heroic Inspiration
  ([HEROIC-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-heroic-1-2026-10-14-heroic-inspiration-without-asking)).
- **Faithful Hound** moves 50 feet, half again a human's 30 feet, rounded
  up; how it is moved is settled when the Wizard is built.
- **Slow's spell failure:** the user does not want a random 25% chance; a
  slowed caster's spells fail through a saving throw instead, settled by
  [LEVELS-5](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-5-2026-10-16-the-last-open-spells).

<a id="docs-srd-decisions-cap-1-2026-10-14-the-original-training-halls-limits"></a>
### CAP-1 (2026-10-14): the original Training Hall's limits

Pool of Radiance's manual (p. 6) says Phlan's Training Hall trains up to "8th
level fighter, 9th level thief, and 6th level cleric and magic-user". The
user chose to keep those limits. A character stops at its class group's
limit (the hall that trains it, [TRAINING-HALL](RECOVERY-GUIDE.md#docs-training-hall)): Fighter,
Barbarian, Paladin and Ranger at 8; Rogue, Bard and Monk at 9; Cleric, Druid,
Wizard, Sorcerer and Warlock at 6. The rules still carry each class to its own
cap ([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510)); this limits the campaign,
in place of [SCOPE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-1-2026-09-30-level-cap-deferrals-and-rare-situations)'s
playable cap of 15. [LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15) replaces the
three limits with level 15 for every class.

<a id="docs-srd-decisions-levels-2-2026-10-15-level-cap-15"></a>
### LEVELS-2 (2026-10-15): level cap 15

The user raised the level cap to 15 for every class: each class is built to
15 (the facts are in the [levels 11–15 inventory](SRD-CONTENT-REFERENCE.md#levels-11-15-inventory)).
The Training Hall trains every class to 15, the game's maximum, in place of
[CAP-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-cap-1-2026-10-14-the-original-training-halls-limits)'s three limits.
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
  original's squares are 10 feet, see [DEVIATIONS](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DEVIATIONS.md#rules-and-combat)),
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

<a id="docs-srd-decisions-levels-4-2026-10-16-wizard-spells-antimagic-field-and-summons"></a>
### LEVELS-4 (2026-10-16): Wizard spells, Antimagic Field and summons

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

<a id="docs-srd-decisions-levels-5-2026-10-16-the-last-open-spells"></a>
### LEVELS-5 (2026-10-16): the last open spells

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

<a id="docs-srd-decisions-levels-3-2026-10-15-the-open-decisions-of-levels-1115"></a>
### LEVELS-3 (2026-10-15): the open decisions of levels 11–15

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

<a id="docs-srd-decisions-push-1-2026-10-14-pushed-into-a-wall"></a>
### PUSH-1 (2026-10-14): pushed into a wall

The SRD gives no damage for a push that a wall stops. The user approved one,
on the scale of the SRD's falling damage: a creature pushed into a wall, an
obstacle or another creature takes 1d6 Bludgeoning damage for each 10 feet, or
part of it, the push could not cover, up to 3d6. It applies to every push in
the game: Thunderwave, Repelling Blast, Gust of Wind, the Open Hand's push,
the Push mastery (when the creature is pushed as far as it can go) and, when
built, Telekinesis. The battlefield's edge is open ground, not a wall.

A push follows the line from its source's center through the creature's, by the
square nearest that line at each 5 feet. Until 2026-12-23 it took one of eight
directions, so a creature slightly off a row went diagonally.

<a id="docs-srd-decisions-magic-1-2026-10-17-the-originals-enchanted-weapons-and-armor"></a>
### MAGIC-1 (2026-10-17): the original's enchanted weapons and armor

The user chose how the original's enchanted weapons, armor and shields
([Original magic items](FEATS-GUIDE.md#docs-magic_items-weapons), issue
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
  ([MAGIC-4](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-4-2026-10-20-no-attunement)).
- **Two-Handed Sword +1, +3 vs Undead** has +1, or +3 against an Undead
  target, to attack and damage rolls.
- **Cursed Broad Sword -2** follows the original: -2 to attack and damage
  rolls, and a character wielding it cannot put it down until Remove Curse is
  cast on them. Put down, it is lost: Remove Curse cast in camp takes it away
  at once, and cast in a fight, when the fight ends (the user, 2026-10-18).

<a id="docs-srd-decisions-magic-2-2026-10-18-identifying-magic-items"></a>
### MAGIC-2 (2026-10-18): identifying magic items

The user chose how found magic items are identified (issue
[#262](https://github.com/stdarg/OpenGoldBox/issues/262),
[Original magic items](FEATS-GUIDE.md#docs-magic_items-in-opengoldbox)):

- **Hidden names as the original has them.** Until it is identified, an item
  shows only the name words its record does not hide ("Long Sword", "Chain
  Mail", "Potion"). Its bonus and powers work regardless, and its numbers on
  the character sheet already count them. Since 2026-11-05 the name also says the item is
  magic: "Long Sword (unidentified magic)"
  ([EQUIP-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-equip-1-2026-11-05-auto-equip-better-gear)).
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
  [MAGIC-4](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-4-2026-10-20-no-attunement).)
- **Cursed items** give no warning before they are equipped. Once one is, the
  refusal to unequip it says that it is cursed.

<a id="docs-srd-decisions-magic-3-2026-10-19-wands-potions-and-other-charged-items"></a>
### MAGIC-3 (2026-10-19): wands, potions and other charged items

The user chose how the original's charged and single-use items work (issue
[#263](https://github.com/stdarg/OpenGoldBox/issues/263),
[Original magic items](FEATS-GUIDE.md#docs-magic_items-wands)):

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
  - Potion of Speed: Haste for a minute, without Concentration or its lethargy
    afterwards.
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

<a id="docs-srd-decisions-magic-4-2026-10-20-no-attunement"></a>
### MAGIC-4 (2026-10-20): no attunement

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

<a id="docs-srd-decisions-magic-5-2026-10-20-rings-bracers-and-other-worn-items"></a>
### MAGIC-5 (2026-10-20): rings, bracers and other worn items

The user chose how the original's worn items
([Original magic items](FEATS-GUIDE.md#docs-magic_items-rings-and-worn-items), issue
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

<a id="docs-srd-decisions-magic-6-2026-10-20-spell-scrolls"></a>
### MAGIC-6 (2026-10-20): spell scrolls

The user chose how the original's scrolls
([Original magic items](FEATS-GUIDE.md#docs-magic_items-scrolls), issue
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
- **The later games' spells** (2026-12-23) follow the same way, chosen in the
  code and not yet by the user. Cure and Cause Serious and Critical Wounds are
  Cure and Inflict Wounds at level 3 and 5; Neutralize Poison is Lesser
  Restoration and Stone to Flesh Greater Restoration, as at a temple (TEMPLE-1);
  Feeblemind is Befuddlement, Death Spell Circle of Death, the Minor Globe the
  Globe of Invulnerability, Charm Person or Mammal is Charm Person, Protection
  from Fire is Protection from Energy, Mass Invisibility is Invisibility at
  level 7, and Mass Charm and Power Word Blind are Charm Monster and Blindness
  at level 8. The rest keep their names, or have no SRD counterpart
  ([the list](FEATS-GUIDE.md#docs-magic_items-in-opengoldbox)).
- **Stand-ins** for the five spells SRD 5.2.1 lacks, working as the original's:
  - **Friends**: cast in camp, 2d4 more Charisma for the caster, to at most
    25, for six minutes; the spokesman's Charisma sets the reaction to a parley.
  - **Read Magic**: cast in camp, it reveals the caster's scrolls.
  - **Find Traps**: cast in camp, it lasts 30 minutes. The original's trap
    scripts in Kovel Mansion and the Kobold Caves ask for it; until those areas
    run, it has nothing to find. (2026-12-18: both areas now run, and their
    trap scripts see it; see
    [SECRET-1](#docs-srd-decisions-secret-1-2026-10-29-the-rogues-shop-and-its-secret-door).)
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
  5 or 6, 18 for 7 or 8; a spell attack adds the DC less 8.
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



<a id="docs-srd-decisions-magic-7-2026-10-22-alignment-bound-swords"></a>
### MAGIC-7 (2026-10-22): alignment-bound swords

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
<a id="docs-srd-decisions-magic-8-2026-12-23-the-later-games-items"></a>
### MAGIC-8 (2026-12-23): the later games' items

The items of the games after Pool of Radiance that did nothing under the SRD
rules (#1085). These choices were made in the code from the original's effects
and SRD 5.2.1, and not yet by the user:

- **Arms**: a Staff Sling is a Sling, the Dart of the Hornet's Nest a Dart, drow
  arms a Mace or a Longsword, a hoopak a Quarterstaff, Solamnic Plate a Plate
  Armor, each with its enchantment. The Vorpal Sword, the Maces of Disruption
  and the Staff of Striking are the weapon beneath their power.
- **Elfin and drow chain mail** is Elven Chain: Chain Mail, at least +1, that
  whoever wears it is trained with.
- **A Dragonlance** is a Pike whose hits deal a Dragon 3d6 more, as the SRD's
  Dragon Slayer.
- **Wands and rods** cast Fireball, Ice Storm, Cone of Cold (the Rod of Cold) and
  Blight (Defoliation) at DC 15; the Rod of Stone to Flesh undoes Petrified, in a
  fight, and nothing else Greater Restoration ends.
- **Used up**: the Potion of Invisibility (an hour, no Concentration), Keoghtum's
  as the SRD's Restorative Ointment (2d8 + 2 and the end of Poisoned, five
  doses), and the scrolls of protection, which anyone reads with the Magic
  action: Paralyzation casts Freedom of Movement, Dragon Breath gives an hour's
  Resistance to Acid, Cold, Fire, Lightning and Poison. A scroll whose record
  holds no charge, which the original never used up, is read once.
- **Armor Class and saves**: the Cloak and the Belt of Protection add their
  bonus, beside a ring's; the Ring of Vulnerability subtracts 3. The Helm of
  Cold Resistance (Northhelm) adds to Armor Class alone.
- **Scores**: a Girdle of Giant Strength gives 18 and its bonus; Gauntlets of
  Dexterity add the original's 4, 2 or 1; Ioun Stones add 2, to at most 20, and
  three may be worn. The cursed gauntlets take 2 from Dexterity, the Hat of
  Stupidity leaves Intelligence 7, and the Robe of Powerlessness leaves Strength
  and Intelligence 3. The uses a rest gives back keep to the character's own
  scores.
- **Spells and powers**: the Ring of Invisibility, up to 15 times in a fight; once in
  each fight, Blink, the Eyes of Charming's Charm Person (DC 13) and the Periapt
  of Health's 2d4 + 2. The Ring of Wizardry, which doubled the spells of its
  levels, casts one prepared Wizard spell of them (1 to 3, or 5) in each fight
  without a slot. The Robe of Vermin's wearer casts nothing.
- **Wards**: cold, lightning, poison (the Girdle of the Dwarves' Resistance and
  Advantage, the Periapt of Proof's Immunity), Protection from Evil's
  Disadvantage, and a readied mirror against a petrifying gaze. Boots of Speed
  double Speed, and Gloves of Thievery add 5 to Sleight of Hand.
- **Nothing on purpose**: Blessed Bolts, which are ammunition, a plain helm, and
  Elixirs of Youth, since no rule ages anyone.

Smites, Ensnaring Strike and Revivify, which are offered apart from the other
spells, are now read from a scroll in a fight too.
<a id="docs-srd-decisions-ai-1-2026-10-21-computer-play-as-the-original-game-had-it"></a>
### AI-1 (2026-10-21): computer play, as the original game had it

How the computer plays monsters and Quick members is described in
[Combat AI](PROJECT-REFERENCE.md#docs-ai); the user decided its open questions on 2026-10-21 (#266),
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

<a id="docs-srd-decisions-diff-1-2026-10-21-difficulty-and-monsters-that-use-their-items"></a>
### DIFF-1 (2026-10-21): difficulty, and monsters that use their items

The original had no difficulty setting: its Alter menu offers only Order, Drop,
Speed, Icon and Pics. The user decided on 2026-10-21 (#268):

- **Five levels**, easiest first: Easy, Normal, Hard, Nightmare, Infernal.
  Normal is the default. The setting is `[game] difficulty` in `settings.cfg`
  ([First-run setup and configuration](CAMPAIGN-GUIDE.md#docs-configuration)); the Settings screen will show it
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

<a id="docs-srd-decisions-temple-1-2026-10-22-temple-services"></a>
### TEMPLE-1 (2026-10-22): temple services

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
  [`data/shops/`](../dev_tools/shop_manager/README.md#data-shops-readme), which start at the original's
  prices; each temple's prices and **Offered** switches apply where its service
  opens. A temple the files do not name charges the original's prices.
- **The Heal list** works like the training hall's: choosing a service lists
  the members it would help, and choosing a member asks to confirm the price, as
  the original did. The party may buy several services before leaving.
- **The party's money is always pooled**, so the original's Take, Pool and
  Share commands are not needed (#232).

<a id="docs-srd-decisions-podol-1-2026-10-22-podol-plaza"></a>
### PODOL-1 (2026-10-22): Podol Plaza

The user decided on 2026-10-22 how Podol Plaza's original events that SRD
5.2.1 or the engine cannot copy work
([audit](PROJECT-REFERENCE.md#docs-audits-podol-plaza)):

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

<a id="docs-srd-decisions-lock-1-2026-10-24-thieves-tools-double-the-chance-to-pick-a-lock"></a>
### LOCK-1 (2026-10-24): Thieves' Tools double the chance to pick a lock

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

<a id="docs-srd-decisions-cadorna-1-2026-10-24-the-cadorna-textile-house"></a>
### CADORNA-1 (2026-10-24): the Cadorna Textile House

The user decided on 2026-10-24 how the Cadorna Textile House's original
monsters and events that SRD 5.2.1 cannot copy work
([audit](PROJECT-REFERENCE.md#docs-audits-cadorna-textile-house)):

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


<a id="docs-srd-decisions-mendor-1-2026-10-24-mendors-library"></a>
### MENDOR-1 (2026-10-24): Mendor's Library

Claude chose these on 2026-10-24 while making the map playable area by area,
following CADORNA-1's precedents; they await the user's review
([audit](PROJECT-REFERENCE.md#docs-audits-mendors-library)):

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

<a id="docs-srd-decisions-sokal-1-2026-10-24-sokal-keep"></a>
### SOKAL-1 (2026-10-24): Sokal Keep

Claude chose these on 2026-10-24 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-sokal-keep)):

- **Monsters** keep the conversions already chosen for the same original
  records: the Slums' orcs and hobgoblins, and the Cadorna Textile House's
  Skeleton, Zombie, Giant Frog and Giant Scorpion. **Ferran Martinez**, whose
  record matches the Spectre's, is the Specter with 38 Hit Points
  (MENDOR-1).
- **The elf's scroll** shows its three words translated (LUX, SAMOSUD,
  SHESTNI), where the original showed elvish runes for the box's code wheel to
  translate: the remake has no code wheel. The same holds wherever a script
  shows runes.

<a id="docs-srd-decisions-overland-1-2026-10-24-the-wilderness-map"></a>
### OVERLAND-1 (2026-10-24): the wilderness map

Claude chose these on 2026-10-24 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-central-wilderness)):

- **The wilderness map** follows the original: its grid and tiles from the
  user's START.EXE and SQRPACI, eight directions, half a day a step, the
  original's impassable squares and the poisoned rivers. The three movement
  buttons step west, north and east there, and the arrow keys, Home, Page Up,
  End and Page Down (or the keypad) step in all eight directions.
- **Its fights** are on the field the original grows from the terrain under
  the party, facing the step ([PLACE-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-place-2-2026-10-25-wilderness-fights-face-the-step)).
- **Monsters** keep the original's Hit Points on SRD stat blocks, as in
  MENDOR-1: the Drider (with Magic of the Spider Queen and Web Walker), the
  Stirge (its Proboscis attaches and drains; a creature next to it pulls it
  off with an action), the Bandit for bandits, nomads and merchants, and the
  Bandit Captain for their aides, without its Pistol as for Norris the Gray
  (with its Parry since 2026-10-25). Mutant lizard men are the Lizardfolk with their 18 Hit Points.
- **The displacer beast**, which SRD 5.2.1 lacks, keeps its art and name on
  the Owlbear's stat block (two Rends, CR 3), the nearest in strength to the
  original's.

<a id="docs-srd-decisions-kovel-1-2026-10-24-kovel-mansion"></a>
### KOVEL-1 (2026-10-24): Kovel Mansion

Claude chose these on 2026-10-24 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-kovel-mansion)):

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

<a id="docs-srd-decisions-bane-1-2026-10-24-the-temple-of-bane"></a>
### BANE-1 (2026-10-24): the Temple of Bane

Claude chose these on 2026-10-24 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-temple-of-bane)):

- **Dirten** joins as a level-5 Cleric with his record's scores, an
  Acolyte, wearing a Chain Shirt for his chain armor: SRD Clerics are not
  trained in Chain Mail, and without training he could not cast. He carries
  his Mace.
- **The half-orc cleric** is the SRD Priest with the original's 25 Hit
  Points, as Grishnak is; the orc archers are the Orc shooting a Shortbow;
  the Ogre Leader is the Ogre, with a leader's double experience.

<a id="docs-srd-decisions-nomad-1-2026-10-24-the-nomad-camp"></a>
### NOMAD-1 (2026-10-24): the nomad camp

Claude chose these on 2026-10-24 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-nomad-camp)):

- **The nomads** keep the original's Hit Points on SRD stat blocks: Hassad is
  the Warrior Veteran, his guards the Bandit Captain, the shaman the Slums
  magic-user's Wizard profile at level 4 (the highest a creature row takes),
  and the nomads the Bandit. Hassad and his guards have their Parry since
  2026-10-25.
- **The script's clock:** when a script sets the hour, as the feast does,
  time moves on to it.
- **The lodging** opens the camp, as the original's camp menu did; its rest
  is broken when the script says the kobolds come.

<a id="docs-srd-decisions-pyramid-1-2026-10-24-the-pyramid"></a>
### PYRAMID-1 (2026-10-24): the Pyramid

Claude chose these on 2026-10-24 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-pyramid)):

- **Yarash** is the SRD Mage with the original's 27 Hit Points: three Arcane
  Bursts, Fireball and Invisibility twice a day, Cone of Cold once, Misty Step
  three times as a Bonus Action, and Protective Magic (Counterspell or Shield
  as a Reaction) three times a day since 2026-10-25 ([MONSTER-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-2-2026-10-25-legendary-actions-and-monster-riders)). The game has no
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

<a id="docs-srd-decisions-west-1-2026-10-25-the-western-wilderness"></a>
### WEST-1 (2026-10-25): the western wilderness

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-western-wilderness)):

- **Monsters** keep the original's Hit Points on SRD stat blocks. Where SRD
  5.2.1 has no such creature, the nearest in strength stands in under the
  original's name and art: quicklings as the Sprite, giant mantises on the
  Giant Scorpion's two Claws, thri-kreen as the Warrior Veteran.
- **Not modeled yet:** the Centaur Trooper's Trampling Charge. The Sprite's
  bow charmed until 2026-10-30, when the quicklings lost it, and the Ankheg sprays acid since 2026-10-25 ([MONSTER-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-2-2026-10-25-legendary-actions-and-monster-riders)); the computer
  casts no Invisibility, and the Ankheg's grapple is dropped with grappling
  (SCOPE-2).

<a id="docs-srd-decisions-east-1-2026-10-25-the-eastern-wilderness"></a>
### EAST-1 (2026-10-25): the eastern wilderness

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-eastern-wilderness)):

- **Monsters** keep the original's Hit Points on SRD stat blocks: the
  Hippogriff, the Wyvern and the Phase Spider.
- **Not modeled yet:** the Phase Spider's Ethereal Jaunt and paralysing
  poison. The Hippogriff's Flyby and the Wyvern's poisoning Sting are modeled
  since 2026-10-25 ([MONSTER-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-2-2026-10-25-legendary-actions-and-monster-riders)).

<a id="docs-srd-decisions-kobold-1-2026-10-25-the-kobold-caves"></a>
### KOBOLD-1 (2026-10-25): the kobold caves

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-kobold-caves)):

- **Princess Fatima** joins as a level-4 Fighter with her record's scores and
  gear.
- **The efreeti** is the SRD Efreeti with the original's 55 Hit Points and
  Magic Resistance (since 2026-10-25, [MONSTER-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-2-2026-10-25-legendary-actions-and-monster-riders)); the computer casts none of its
  spells.
- **A member robbed alone** (the pool) costs the party that member's share of
  its purse, since the party shares one; as for the whole party (Kuto's
  Well), only money is taken.
- **A fight of more than 56 monsters** takes the first 56.

<a id="docs-srd-decisions-lizard-1-2026-10-25-the-lizard-mens-keep"></a>
### LIZARD-1 (2026-10-25): the lizard men's keep

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-lizard-keep)):

- **Drythh** is the Lizardfolk with the original's 18 Hit Points, the row the
  Central Wilderness's mutant lizard men use.
- **The anti-magic shell** the entry announces is the original's spell ban
  (corrected 2026-11-30: the keep's script sets it as the party enters,
  ECL8:16 0x9BEE). In the keep and its lower level no one casts a spell in
  camp or uses an item, and in its fights no one casts a spell or uses a
  magic item, as if an Antimagic Field covered the battlefield. Leaving lifts
  it.

<a id="docs-srd-decisions-grave-1-2026-10-25-valhingen-graveyard"></a>
### GRAVE-1 (2026-10-25): Valhingen Graveyard

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-valhingen-graveyard)):

- **Monsters** keep the original's Hit Points on SRD stat blocks: the Wraith;
  the Minotaur Skeleton for the giant skeleton; the Ogre Zombie, Medium, for
  the juju zombie, which the SRD lacks; the Mummy; the Vampire, with 15 Hit
  Points once its coffin is sanctified; and the Wolf.
- **The mystic** joins as a level-6 Wizard with his record's scores and his
  Ring of Protection +2.
- **Not modeled yet:** the Minotaur Skeleton's charging Gore. Since
  2026-10-25 the Mummy glares and its Rotting Fist curses (no Hit Points
  regained, the maximum 3d6 lower each day until Remove Curse, dust when that
  maximum reaches 0). Decided 2026-12-22: a blow of the Rotting Fist that drops
  its victim to 0 Hit Points does not turn it to dust, though the SRD's does. No
  original game's mummy does that: *Pool of Radiance*'s rot stops healing and
  kills over months (`effhndlr.pas`, lines 1433 and 1838). The
  Vampire charms (Recharge 5-6) and bites (a creature it has Charmed or that
  is Incapacitated or Restrained, as it cannot grapple: SCOPE-2) and has its
  Legendary Actions and Legendary Resistance; and the Wraith raises specters
  ([MONSTER-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-2-2026-10-25-legendary-actions-and-monster-riders)).
- **Samir Ahwahl** fights beside a party carrying his bottle as the computer
  plays him, as the original's quick fight did; the player does not command
  him.

<a id="docs-srd-decisions-gate-1-2026-10-25-stojanow-gate"></a>
### GATE-1 (2026-10-25): Stojanow Gate

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-stojanow-gate)):

- **Monsters** keep the original's Hit Points on SRD stat blocks: the Hill
  Giant and the Ettin; the gate's magic-users, aides, fighter and bugbears
  reuse earlier areas' rows.
- **The Hill Giant's Trash Lob** poisons and **the Ettin's Morningstar**
  gives Disadvantage on the next attack roll since 2026-10-25; only the
  Ettin's Battleaxe knocks Prone
  ([MONSTER-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-2-2026-10-25-legendary-actions-and-monster-riders)).

<a id="docs-srd-decisions-town-1-2026-10-25-valjevos-old-town"></a>
### TOWN-1 (2026-10-25): Valjevo's old town

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-valjevo-old-town)):

- **Monsters** keep the original's Hit Points on SRD stat blocks: the Fire
  Giant, and the temple's priest as the Temple of Bane's Priest.
- **Alignment** reaches the scripts in the original's order: the SRD's nine
  alignments map one to one.
- **The Fire Giant's Hammer Throw** pushes 15 feet and gives Disadvantage on
  the next attack roll since 2026-10-25
  ([MONSTER-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-2-2026-10-25-legendary-actions-and-monster-riders)).

<a id="docs-srd-decisions-castle-1-2026-10-25-valjevo-castle"></a>
### CASTLE-1 (2026-10-25): Valjevo Castle

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-valjevo-castle)):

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
  ([MONSTER-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-2-2026-10-25-legendary-actions-and-monster-riders)).
  Of its spells only Guiding Bolt, through Guiding Light, does anything in a
  fight.
- **The trap door over the medusa** (the user, 2026-12-02): the member who
  looks down makes a Constitution saving throw against DC 13, the Medusa's
  own gaze, and on a failure is Petrified until Greater Restoration. The
  script's d20 is read against 13 less the member's Constitution save bonus
  (record byte 0x9B), so it plays as the original's petrification save does.

<a id="docs-srd-decisions-sites-1-2026-10-25-the-western-wilderness-sites"></a>
### SITES-1 (2026-10-25): the western wilderness sites

Claude chose these on 2026-10-25 while making the map playable area by area;
they await the user's review ([audit](PROJECT-REFERENCE.md#docs-audits-western-sites)):

- **Monsters** keep the original's Hit Points on SRD stat blocks: the Pirate
  for the buccaneers, the Warrior Veteran for their mates, the Pirate Captain
  for their captain, the Guard for the outpost's guards and the Guard Captain
  for its commandant.
- **The Pirate Captain** has Captain's Charm, Riposte and the Rapier's
  Advantage since 2026-10-25
  ([MONSTER-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-monster-2-2026-10-25-legendary-actions-and-monster-riders)).

<a id="docs-srd-decisions-monster-2-2026-10-25-legendary-actions-and-monster-riders"></a>
### MONSTER-2 (2026-10-25): legendary actions and monster riders

The user asked on 2026-10-25 for Legendary Actions and for the missing
monster abilities, each easy to turn off. Claude chose how the computer uses
them; they await the user's review:

- **A switch for each ability:** an `off` row in `combat.rules` leaves out an
  ability's rows, for every creature (`off legendary`) or one
  (`off legendary vampire`); the [rules README](SRD-CONTENT-REFERENCE.md#data-rules-srd-521-readme)
  lists the abilities it takes. The user chose on 2026-10-25 that they be game
  options: `settings.cfg`'s `[monsters]` section gives each ability the lowest
  difficulty it is on at, or `never` ([CONFIGURATION](CAMPAIGN-GUIDE.md#docs-configuration)), and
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


<a id="docs-srd-decisions-rush-1-2026-10-25-adrenaline-rush-outside-combat"></a>
### RUSH-1 (2026-10-25): Adrenaline Rush outside combat

The user chose to let an Orc use Adrenaline Rush outside combat, from the Camp
dialog's Cast / Use list and the Cast menu. It takes no game time, spends a
use and gives Temporary Hit Points equal to the Proficiency Bonus, which last
until a Long Rest. An Orc who already has Temporary Hit Points chooses between
keeping them and taking the new ones; keeping them still spends the use. See
[Temporary HP](RECOVERY-GUIDE.md#temporary-hp).

<a id="docs-srd-decisions-cost-1-2026-10-25-costly-components-stay-free"></a>
### COST-1 (2026-10-25): costly components stay free

The user chose to keep Greater Restoration, Stoneskin and Magic Circle free,
although SRD 5.2.1 has each use up 100 gp of materials: [CLASS-11](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-class-11-2026-10-06-no-spell-components)
removed spell components. Only the resurrection spells take an offering from
the party purse ([LEVELS-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-1-2026-10-14-levels-510)).

<a id="docs-srd-decisions-place-2-2026-10-25-wilderness-fights-face-the-step"></a>
### PLACE-2 (2026-10-25): wilderness fights face the step

The DOS probe's wilderness experiment (dev_tools/dos_probe/README.md) showed that
the original faces a fight on the wilderness map the way the party stepped and
stands the monsters as at distance 2, whatever SETUP MONSTER asked; in ten
fights stepping north, east, south and west every combatant started where
[PLACE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-place-1-2026-10-10-starting-positions-as-the-original-game-had-them)'s
formation then puts it. OpenGoldBox now does the same; before, its wilderness
fights faced north at the script's distance. The probe could not make the
original step diagonally, so the user chose (2026-10-25) that a diagonal step
faces the direction to its left: north-east faces north, south-east east,
south-west south and north-west west.

<a id="docs-srd-decisions-save-1-2026-10-25-save-wherever-exploration-is-idle"></a>
### SAVE-1 (2026-10-25): save wherever exploration is idle

The user chose that a player saves the campaign from the party roster or
whenever exploration is idle, anywhere on the map, as the game has done since
2026-09-08 ([saves](CAMPAIGN-GUIDE.md#docs-saves)). This replaces the saving clause of Q5–7, which
allowed saves only while camping or at an inn. Saving during combat or an
unfinished event stays refused; combat checkpoints remain internal.

<a id="docs-srd-decisions-foot-1-2026-10-26-creatures-fill-the-squares-their-art-fills"></a>
### FOOT-1 (2026-10-26): creatures fill the squares their art fills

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

<a id="docs-srd-decisions-light-1-2026-10-26-no-dark-areas"></a>
### LIGHT-1 (2026-10-26): no dark areas

SCOPE-2 kept Darkvision and light only where the campaign marks dark areas.
The original has no light rules: "dark" appears only in the text of the two
wilderness cave lairs (GEO6:25, GEO8:27) and Skullcrusher's cell in the
Cadorna Textile House. The user chose (2026-10-26) to follow the original:
no area is dark, so Darkvision, Dim Light and a Torch's light have no effect,
and [#46](https://github.com/stdarg/OpenGoldBox/issues/46) is closed. Magical
Darkness and Fog Cloud still hide what they cover.

<a id="docs-srd-decisions-monster-3-2026-10-28-the-last-monster-abilities"></a>
### MONSTER-3 (2026-10-28): the last monster abilities

The user asked on 2026-10-28 for the monster abilities MONSTER-2 left out.
Each is a game option, like MONSTER-2's ([CONFIGURATION](CAMPAIGN-GUIDE.md#docs-configuration)),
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

<a id="docs-srd-decisions-monster-4-2026-10-28-monster-abilities-by-difficulty"></a>
### MONSTER-4 (2026-10-28): monster abilities by difficulty

The user asked on 2026-10-28 for Claude's best guess of the difficulty each
monster ability is on from. Each stays a game option
([CONFIGURATION](CAMPAIGN-GUIDE.md#docs-configuration)); these are the defaults:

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

<a id="docs-srd-decisions-diff-2-2026-11-02-each-level-changes-the-fights-not-only-the-tactics"></a>
### DIFF-2 (2026-11-02): each level changes the fights, not only the tactics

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

<a id="docs-srd-decisions-teleport-1-2026-10-29-teleport-to-a-maps-central-spot"></a>
### TELEPORT-1 (2026-10-29): Teleport to a map's central spot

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

<a id="docs-srd-decisions-secret-1-2026-10-29-the-rogues-shop-and-its-secret-door"></a>
### SECRET-1 (2026-10-29): the Rogue's Shop and its secret door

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

<a id="docs-srd-decisions-close-1-2026-10-29-the-last-srd-choices"></a>
### CLOSE-1 (2026-10-29): the last SRD choices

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
  [Combat AI](PROJECT-REFERENCE.md#docs-ai) section 2.)
- **Monsters, NPCs and Quick party members target by difficulty.** Above
  Normal they go after the weakest enemy, the one with the fewest Hit Points
  and then the lowest AC: on Hard once their own target drops, on Nightmare
  and Infernal at once, every creature turning on the same weakest enemy
  until it falls. On those two levels they also finish downed characters. The
  computer never attacks its own side or heals a foe.
- **`supported_features()`** is removed from the rules interface: nothing in
  the game read it, and its list had stopped matching the rules.

<a id="docs-srd-decisions-carry-1-2026-11-05-carrying-capacity-by-weight"></a>
### CARRY-1 (2026-11-05): carrying capacity by weight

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
  2026-10-22 decision in [DEVIATIONS](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/DEVIATIONS.md#money)).

<a id="docs-srd-decisions-equip-1-2026-11-05-auto-equip-better-gear"></a>
### EQUIP-1 (2026-11-05): auto-equip better gear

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
  gauntlets and boots ([MAGIC-5](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-5-2026-10-20-rings-bracers-and-other-worn-items))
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
  original and from the SRD ([MAGIC-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-2-2026-10-18-identifying-magic-items)).
  Auto-equip judges it by its plain stats, its bonus still unknown. A second
  setting, "Do not equip unidentified magic items", shown while auto-equip is
  on and On by default, leaves them in the pack.
- **A cursed item** the party knows to be cursed stays in the pack. An
  unidentified alignment-bound sword that refuses its taker burns them as
  equipping it by hand would, and stays in the pack.
- The shop or the treasure message says what each character equipped and
  what went to the pack.

<a id="docs-srd-decisions-sell-1-2026-11-05-selling-and-dropping-items"></a>
### SELL-1 (2026-11-05): selling and dropping items

The user asked that every item a character carries can be sold in a shop or
dropped, unless it is cursed, and that a dropped item vanishes. As in the
original's Sell and Drop:

- **Sell**, in the inventory while the party is in any shop: the first press
  shows the shop's offer (see [the sale price](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-the-sale-price) below); the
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
  its wielder ([MAGIC-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-magic-1-2026-10-17-the-originals-enchanted-weapons-and-armor)).
  Coins, gems and jewelry are in the party purse, not an inventory, and are not
  sold this way.

<a id="docs-srd-decisions-the-sale-price"></a>
#### The sale price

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

<a id="docs-srd-decisions-multi-1-2026-11-05-multiclassing"></a>
### MULTI-1 (2026-11-05): multiclassing

The user approved multiclassing as SRD 5.2.1 has it (pp. 24–25 and each
class's "As a Multiclass Character"), replacing the deferral in
[SCOPE-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-scope-1-2026-09-30-level-cap-deferrals-and-rare-situations), and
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
([LEVELS-2](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-levels-2-2026-10-15-level-cap-15)); the new class's per-level
average HP; Hit Dice kept by die type; each class's partial entry training;
class features and the subclass at that class's own levels; Extra Attack that
does not stack; the higher of two Armor Class formulas applied automatically
([AUTO-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-auto-1-2026-09-30-automatic-choices-with-logging)); spells prepared
for each class with its own ability, slots from the Multiclass Spellcaster
table, Pact Magic slots beside them, cantrips scaling by total level. The
original scripts see a character as each of its classes.

Where the SRD leaves a choice to the player, the game makes the best one
automatically, as [AUTO-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-auto-1-2026-09-30-automatic-choices-with-logging)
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

A later class learns its level-one cantrips when it is taken. A save from before
that was offered (2026-12-23) keeps the character without them; its next level,
in any class, asks for every cantrip its classes still owe.

[Source and dated verification record](https://github.com/stdarg/OpenGoldBox/blob/f76394242c2bd60934dc5280acf12a42b0df4586/docs/SRD-DECISIONS.md).

<a id="docs-srd-decisions-script-1-2026-12-23-scripts-damage-types"></a>
### SCRIPT-1 (2026-12-23): the damage types of scripts' harm

Claude chose these while fixing scripted damage that stopped every game after
Pool of Radiance with "Unable to continue" under the SRD rules. The original's
`DAMAGE` names no damage type, and Pool of Radiance's calls alone had one.

- **Each call's type follows its story text**
  (`src/OpenGold.Core/src/script_damage.cpp`, by game, script and address).
  Where the text leaves room: a Blade Barrier and unnamed magical energy are
  Force; a gas, tainted air or poisoned food is Poison; an explosion is Fire
  unless its text says energy; evil energy, Bane's crystal and a ghost's deadly
  wail are Necrotic; an illusion's harm and the gelt's gaze are Psychic.
- **A call the list does not know** (another release's scripts may hold it at
  another address) deals Bludgeoning damage, a volley Piercing: the story goes
  on.
- **Saving throws** in the 256-color games follow
  [MENDOR-1](SRD-CONTENT-REFERENCE.md#docs-srd-decisions-mendor-1-2026-10-24-mendors-library)
  as the others' do, and their volleys strike at the hidden archers' +4.
